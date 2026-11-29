# Solver benchmark

Runs the Benders CLI on a set of studies with several master / subproblem solver pairs, and
plots the solve time and the solver work of the master and of each subproblem.

## Folder layout

```
benchmark/
├── README.md
├── config.json             # studies, solver pairs, processes, repeats, options
├── run_benchmark.py        # runs every combination, writes results/<timestamp>/
├── scripts/
│   ├── common.py           # loading of the results, style, colors, shared plot helpers
│   ├── plot_overview.py    # run duration, master vs subproblems time split
│   ├── plot_master.py      # master metrics per iteration
│   ├── plot_subproblems.py # subproblem metrics, all solves
│   └── plot_all.py         # every figure
└── results/                # git ignored: one folder per benchmark, latest -> last one
```

## Where the metrics come from

The CLI writes them in its CSV trace (`benders_output_trace.csv`, `TRACE` option, forced on by
the runner). After each solve, `Solver::solve_stats()` (`src/include/solvers/SolveStats.h`)
reads MathOpt's `solve_stats`: the time spent in the solver and its simplex, barrier,
first-order and branch-and-bound counters. The master keeps the statistics of its solve; a
subproblem sums them over the solves of the iteration.

## Default studies

| Study | Subproblems | Iterations | Overall cost |
|---|---|---|---|
| `tests/e_2_e_infra/e_2_e_study_cases/ieee96_10-25_65inc_67mon` (small CI study) | 8 | 2 | 0 |
| `tests/e_2_e_infra/data_test/ieee96_base` | 3 | 4 | 1.63 |

Both run in 1 to 3 s: they check the pipeline, they are too small for conclusions. Add larger
studies to `studies` in `config.json`, by absolute path or relative to the repository root.

## Run

```bash
cmake --build build                      # the benchmark runs build/benders
python3 benchmark/run_benchmark.py       # uses benchmark/config.json
python3 benchmark/scripts/plot_all.py    # figures of results/latest
```

`run_benchmark.py --config my_config.json` takes another config; the plot scripts take a
results directory (`plot_all.py benchmark/results/20261129-211411`), `--output <dir>` and
`--show`. They need `matplotlib` and `pandas`.

## Config

| Key | Meaning |
|---|---|
| `benders` | the CLI, relative to the repository root |
| `studies` | study folders (with `options.json`, `structure.txt`, the MPS files) |
| `solvers` | the `{"master", "subproblem"}` pairs, by `SolverType` name |
| `processes` | process counts; above 1 the run uses `mpirun` and `ALGORITHM` `MPI` |
| `repeats` | runs of each combination; the plots show the mean |
| `timeout` | seconds before a run is killed |
| `options` | options set on every run, over the study's |

Each run gets its own directory where the study files are symlinked and `options.json` is
rewritten, so the studies are never modified. A run that fails (missing license, solver not
built in OR-Tools, unsupported pair) is recorded in `runs.csv` with its error and shown as
`failed`; it does not stop the benchmark.

Solver notes: the master is a MIP with the `integer` formulation, so GLOP and PDLP can only be
subproblem solvers; PDLP is rejected as a subproblem solver because it gives no basis.

## Results

`benchmark/results/<timestamp>/` (git ignored, `results/latest` points to the last one):

- `runs.csv`: one row per run with its status, wall time, `run_duration`, iterations, costs
  and error.
- `trace.csv`: the CSV trace of every run, tagged with the run keys. Per iteration it has one
  `Master` row and one `Subproblem` row per subproblem, with these columns:

  | Column | Meaning |
  |---|---|
  | `time` | wall time around the solve (model build, solve, cut data) |
  | `solver_time` | time spent in the solver, as it reports it |
  | `simplexiter` | simplex iterations |
  | `barrier_iter` | barrier (interior point) iterations |
  | `first_order_iter` | first-order iterations (PDLP) |
  | `node_count` | branch-and-bound nodes (MIP master) |

  For a subproblem, the statistics are summed over the solves of the iteration (several with
  micro-iterations).
- `runs/`: the run directories, with `stdout.log`, `stderr.log` and the CLI outputs.
- `figures/`: the plots.

## Figures

| Script | Figures |
|---|---|
| `plot_overview.py` | `run_duration` (per pair, with iterations, failed pairs marked), `solver_time_split` (master vs subproblems) |
| `plot_master.py` | master `solver_time` and wall `time` per iteration, and each iteration counter that some solver made grow (`master_simplexiter`, `master_node_count`, ...) |
| `plot_subproblems.py` | distribution over all solves of `solver_time`, wall `time` and each non-zero counter; total subproblem solver time per iteration; mean solver time of each subproblem |
| `plot_all.py` | all of the above |

A pair keeps the same color in every figure: colors follow the order of `solvers` in the
config.
