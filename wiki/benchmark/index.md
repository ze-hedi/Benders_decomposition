# Solver benchmark

**Parent:** [Entry](../entry.md)

## Overview

The `benchmark/` tools run the Benders executable over configured studies, solver pairs, process counts, and repeats. They collect run outputs and CSV trace rows, then provide scripts for plotting run and solver metrics.

## Main flow

1. Read the benchmark configuration. See [Runner](runner.md).
2. Create isolated directories for each study/solver/process/repeat combination and run the CLI.
3. Collect run summaries and solver trace rows. See [Solve statistics](solve-statistics.md).
4. Load benchmark result files and write plots. See [Plots](plots.md).

## Summary
| Page | What it covers | Read it when |
|---|---|---|
| [Runner](runner.md) | Configuration, run planning, execution, and results files | You need to run comparisons or change how runs are prepared |
| [Solve statistics](solve-statistics.md) | Statistics captured by `Solver`, stored in iteration data, and written to the trace | You need to add or interpret solver work metrics |
| [Plots](plots.md) | Shared results loader and plot scripts | You need to change figures or understand how they aggregate results |

## Where to start
- To configure and launch a benchmark, read [Runner](runner.md).
- To understand metric values in `trace.csv`, read [Solve statistics](solve-statistics.md).
- To change benchmark figures, read [Plots](plots.md).
