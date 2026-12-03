# Benchmark plots

**Summary:** Plot scripts load `runs.csv`, `trace.csv`, and the copied configuration, then produce overview, master, and subproblem figures. Shared helpers preserve solver-pair color ordering from the configuration and aggregate repeats where a chart reports means.
**Main code:** `benchmark/scripts/common.py`, `benchmark/scripts/plot_all.py`, `benchmark/scripts/plot_overview.py`, `benchmark/scripts/plot_master.py`, `benchmark/scripts/plot_subproblems.py`
**Parent:** [Benchmark](index.md)
**Related:** [Runner](runner.md), [Solve statistics](solve-statistics.md)

## Purpose

The scripts turn benchmark CSV outputs into figures for comparing Benders run duration and solver work. They use the configuration stored with the result set to maintain consistent solver-pair labels and colors.

## How it works

`common.py` parses the result directory (defaulting to `benchmark/results/latest`), optional output directory and `--show`. `Results` reads the CSVs and configuration, creates a `MASTER / SUBPROBLEM` label, and exposes master-only and subproblem-only trace frames. The plotting scripts call the shared styling, axes, aggregation, and save helpers; figures go to `<results>/figures` by default.

- `plot_overview.py` plots mean reported Benders run duration over successful repeats and marks pairs with no successful run as failed. When trace data is available, it also stacks aggregate solver time for subproblems and master.
- `plot_master.py` plots master solver time and wall time by iteration, plus counters when they have nonzero values.
- `plot_subproblems.py` plots distributions of subproblem solver and wall times and nonzero counters, along with per-iteration total solver time and mean solve time per subproblem.
- `plot_all.py` invokes the available figure-producing scripts.

The benchmark README documents the script outputs and notes that it needs `matplotlib` and `pandas` (the overview script also imports NumPy).

## Running

```text
python3 benchmark/scripts/plot_all.py [results_dir] [--output dir] [--show]
```

The individual scripts accept the same result-directory and optional flags through `common.py`. `--show` additionally opens generated figures. Plots use the result folder's configuration to determine pair order and study names.

## Edge cases and unusual behavior

- If trace is absent, master and subproblem accessors return an empty frame; overview duration remains available from `runs.csv`.
- A pair not in configured solver pairs receives the fallback color.
- The palette has eight explicit colors; additional pairs use the shared `OTHER_COLOR`.
- The overview's solver-time split is only plotted when trace rows exist.
