# Benchmark runner

**Summary:** `run_benchmark.py` runs the Benders CLI across combinations from a JSON configuration. It prepares per-run directories without linking known generated outputs back into the input study, then records run summaries and traces.
**Main code:** `benchmark/run_benchmark.py`, `benchmark/config.json`
**Parent:** [Benchmark](index.md)
**Related:** [Solve statistics](solve-statistics.md), [Plots](plots.md)

## Purpose

The runner makes solver comparisons repeatable by using one configuration for studies, solver pairs, process counts, repeats, timeout, and shared options. Each invocation stores its configuration and outputs in a results directory.

## How it works

1. `main()` parses `--config` and optional `--output`, reads JSON, and checks that the configured Benders executable is executable.
2. It creates a timestamp-named results directory by default and copies the configuration there. It builds the run plan as the product of studies, solver pairs, process counts, and repeats.
3. Each run receives a named directory. `prepare_run_dir()` symlinks study entries except known output names and per-process log/text patterns, reads the study's `options.json`, and writes a merged options file in the run directory. Forced settings route the CLI's input/output roots and trace/JSON outputs into that directory.
4. `build_command()` invokes the executable directly for one process, or prefixes `mpirun -np ... --oversubscribe` when process count exceeds one. In the latter case the runner sets `ALGORITHM` to `MPI`.
5. `run_one()` captures stdout/stderr and wall time, kills timed-out commands via the subprocess timeout, and extracts summary fields from `out.json` when present. A nonzero exit records the first reported error line, or the last available output line.
6. The runner writes `runs.csv`; if any trace rows exist it also writes `trace.csv`. `results/latest` is updated to point to this results directory.

## Configuration

`benchmark/config.json` supplies the executable, study folder paths, master/subproblem solver pairs, process counts, repeats, timeout in seconds, and options overlaid on each study's options. Relative paths resolve from the repository root. `--config` selects a different configuration; `--output` selects a results directory, which must not already exist.

The default configuration lists two study paths, five solver pairs, one process count, one repeat, a timeout, and `LOG_LEVEL` override. The benchmark README notes that these default studies are small pipeline checks, not large enough to draw performance conclusions.

## Results

- `runs.csv` contains solver/run keys, return code and problem status, measured wall time, reported run duration, iteration count, costs, and error text.
- `trace.csv`, when at least one run emits trace data, combines per-run trace rows with the run keys.
- `runs/` contains individual run directories including captured `stdout.log` and `stderr.log`.
- The copied `config.json` records the settings used. Plot scripts write figures under `figures/` by default.

The benchmark README also describes `results/latest` as the latest-run link. Results are under the benchmark results directory, which `.gitignore` excludes.

## Edge cases and unusual behavior

- A failed run is recorded and does not abort the remaining plan.
- A run can have no JSON summary or no trace file; absent JSON fields stay empty, and absent trace data contributes no rows.
- A timeout has a `None` return code and stores the timeout message as stderr.
- Solver names are uppercased before being passed through options and used in run keys.
- For an MPI invocation, the configured process count is passed to `mpirun`; the run directory remains one per combination/repeat.
