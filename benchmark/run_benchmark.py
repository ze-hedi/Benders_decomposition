"""Run the Benders CLI on studies with several master / subproblem solver pairs.

Each run gets its own directory, where the study files are symlinked and options.json is
rewritten with the solvers of the run, so the study itself is never modified. The results
go to benchmark/results/<timestamp>/:

- runs.csv  : one row per run (status, wall time, iterations, costs, error)
- trace.csv : the CSV trace of every run (one Master row and one row per subproblem per
              iteration, with the solver statistics), tagged with the run keys
- runs/     : the run directories, with the CLI output and logs

results/latest points to the last benchmark. Usage:

    python3 benchmark/run_benchmark.py [--config benchmark/config.json]
"""

import argparse
import csv
import json
import os
import shutil
import subprocess
import time
from datetime import datetime
from pathlib import Path

BENCHMARK_ROOT = Path(__file__).resolve().parent
REPO_ROOT = BENCHMARK_ROOT.parent
RESULTS_ROOT = BENCHMARK_ROOT / "results"

# Options forced on every run, so that the outputs are where this script reads them
FORCED_OPTIONS = {
    "INPUTROOT": ".",
    "OUTPUTROOT": ".",
    "TRACE": True,
    "CSV_NAME": "benders_output_trace",
    "JSON_FILE": "out.json",
    "LAST_ITERATION_JSON_FILE": "last_iteration.json",
}

# Outputs a previous run may have left in the study: they are not linked into the run
# directory, else the run would write through the links into the study
STUDY_OUTPUTS = {
    "options.json",
    "results_benders",
    "benders_output_trace.csv",
    "benders_solver.log",
    "reportbenders.txt",
    "master_last_basis.bss",
    "master_last_iteration.mps",
    "added_constraints",
    "max_constraints",
}
STUDY_OUTPUT_PATTERNS = ["*_proc_*.log", "*_proc_*.txt"]

RUN_KEYS = ["run", "study", "master_solver", "subproblem_solver", "processes", "repeat"]
RUN_COLUMNS = RUN_KEYS + [
    "return_code",
    "problem_status",
    "wall_time",
    "run_duration",
    "iterations",
    "overall_cost",
    "investment_cost",
    "operational_cost",
    "error",
]


def resolve(path: str) -> Path:
    """A path of the config, relative to the repository root."""
    candidate = Path(path)
    return candidate if candidate.is_absolute() else REPO_ROOT / candidate


def prepare_run_dir(run_dir: Path, study: Path, options: dict) -> None:
    """Symlinks the study files into run_dir and writes its options.json."""
    run_dir.mkdir(parents=True)
    for entry in study.iterdir():
        if entry.name in STUDY_OUTPUTS or any(entry.match(p) for p in STUDY_OUTPUT_PATTERNS):
            continue
        (run_dir / entry.name).symlink_to(entry)
    with open(study / "options.json") as file:
        study_options = json.load(file)
    study_options.update(options)
    with open(run_dir / "options.json", "w") as file:
        json.dump(study_options, file, indent=4)


def build_command(benders: Path, processes: int) -> list[str]:
    command = [] if processes <= 1 else ["mpirun", "-np", str(processes), "--oversubscribe"]
    return command + [str(benders), "."]


def first_error_line(*texts: str) -> str:
    """The first line that reports an error, else the last line of the first non-empty text."""
    lines = [line.strip() for text in texts for line in text.splitlines() if line.strip()]
    for line in lines:
        if "error" in line.lower() or "exception" in line.lower():
            return line
    return lines[-1] if lines else ""


def run_one(benders: Path, run_dir: Path, processes: int, timeout: float) -> dict:
    """Runs the CLI in run_dir, returns its return code, wall time and outputs."""
    start = time.perf_counter()
    try:
        process = subprocess.run(
            build_command(benders, processes),
            cwd=run_dir,
            capture_output=True,
            text=True,
            errors="replace",
            timeout=timeout,
        )
        return_code, stdout, stderr = process.returncode, process.stdout, process.stderr
    except subprocess.TimeoutExpired as error:
        return_code = None
        stdout = error.stdout.decode(errors="replace") if error.stdout else ""
        stderr = f"timeout after {timeout} s"
    wall_time = time.perf_counter() - start
    (run_dir / "stdout.log").write_text(stdout)
    (run_dir / "stderr.log").write_text(stderr)

    result = {"return_code": return_code, "wall_time": wall_time, "error": ""}
    if return_code != 0:
        result["error"] = first_error_line(stderr, stdout)

    output_file = run_dir / FORCED_OPTIONS["JSON_FILE"]
    if output_file.is_file():
        with open(output_file) as file:
            output = json.load(file)
        solution = output.get("solution", {})
        result.update(
            problem_status=solution.get("problem_status", ""),
            run_duration=output.get("run_duration", ""),
            iterations=len(output.get("iterations", {})),
            overall_cost=solution.get("overall_cost", ""),
            investment_cost=solution.get("investment_cost", ""),
            operational_cost=solution.get("operational_cost", ""),
        )
    return result


def read_trace(run_dir: Path) -> list[dict]:
    """Rows of the run's CSV trace, without the empty column of the trailing ';'."""
    trace_file = run_dir / (FORCED_OPTIONS["CSV_NAME"] + ".csv")
    if not trace_file.is_file():
        return []
    with open(trace_file, newline="") as file:
        return [
            {key: value for key, value in row.items() if key}
            for row in csv.DictReader(file, delimiter=";")
        ]


def update_latest_link(results_dir: Path) -> None:
    latest = RESULTS_ROOT / "latest"
    if latest.is_symlink():
        latest.unlink()
    if not latest.exists():
        latest.symlink_to(results_dir.name)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--config", default=BENCHMARK_ROOT / "config.json", type=Path)
    parser.add_argument(
        "--output", type=Path, help="results directory (default results/<timestamp>)"
    )
    args = parser.parse_args()

    with open(args.config) as file:
        config = json.load(file)
    benders = resolve(config.get("benders", "build/benders"))
    if not os.access(benders, os.X_OK):
        raise SystemExit(f"Benders executable not found: {benders} (build it first)")

    results_dir = args.output or RESULTS_ROOT / datetime.now().strftime("%Y%m%d-%H%M%S")
    results_dir.mkdir(parents=True, exist_ok=False)
    shutil.copy(args.config, results_dir / "config.json")

    runs, traces = [], []
    plan = [
        (resolve(study), solvers, processes, repeat)
        for study in config["studies"]
        for solvers in config["solvers"]
        for processes in config.get("processes", [1])
        for repeat in range(config.get("repeats", 1))
    ]
    for index, (study, solvers, processes, repeat) in enumerate(plan, start=1):
        master, subproblem = solvers["master"].upper(), solvers["subproblem"].upper()
        keys = {
            "run": f"{study.name}__{master}-{subproblem}__np{processes}__r{repeat}",
            "study": study.name,
            "master_solver": master,
            "subproblem_solver": subproblem,
            "processes": processes,
            "repeat": repeat,
        }
        run_dir = results_dir / "runs" / keys["run"]
        options = {
            **config.get("options", {}),
            **FORCED_OPTIONS,
            "MASTER_SOLVER": master,
            "SUBPROBLEM_SOLVER": subproblem,
        }
        if processes > 1:
            options["ALGORITHM"] = "MPI"
        prepare_run_dir(run_dir, study, options)

        print(f"[{index}/{len(plan)}] {keys['run']} ...", end=" ", flush=True)
        result = run_one(benders, run_dir, processes, config.get("timeout", 1800))
        status = result.get("problem_status") or f"failed ({result['return_code']})"
        print(f"{status} in {result['wall_time']:.2f} s")

        runs.append({**keys, **result})
        traces.extend({**keys, **row} for row in read_trace(run_dir))

    with open(results_dir / "runs.csv", "w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=RUN_COLUMNS, extrasaction="ignore")
        writer.writeheader()
        writer.writerows(runs)
    if traces:
        trace_columns = RUN_KEYS + [key for key in traces[0] if key not in RUN_KEYS]
        with open(results_dir / "trace.csv", "w", newline="") as file:
            writer = csv.DictWriter(file, fieldnames=trace_columns, extrasaction="ignore")
            writer.writeheader()
            writer.writerows(traces)

    update_latest_link(results_dir)
    print(f"Results in {results_dir}")


if __name__ == "__main__":
    main()
