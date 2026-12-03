# Solve statistics

**Summary:** `SolveStats` captures the work reported by MathOpt for one solve: solver time, simplex iterations, barrier iterations, first-order iterations, and branch-and-bound node count. The Benders trace records master statistics for its solve and sums subproblem statistics across solves in an iteration, including micro-iterations.
**Main code:** `src/include/solvers/SolveStats.h`, `src/include/solvers/Solver.h`, `src/solvers/Solver.cpp`, `src/include/utilities/common/BendersStructsDatas.h`, `src/include/utilities/benders_managers_utilities/SubproblemCut.h`, `src/benders_managers/BendersMasterManager.cpp`, `src/include/benders_managers/BendersSubProblemsManager.hxx`, `src/implementations/BendersBase.cpp`, `src/benders_managers/BendersOutputManager.cpp`
**Parent:** [Benchmark](index.md)
**Related:** [Solver base](../solvers/solver.md), [Subproblems manager](../benders-managers/subproblems-manager.md), [Output manager](../benders-managers/output-manager.md), [Data structures](../utilities/data-structures.md), [Runner](runner.md)

## Purpose

Solver timing and algorithm counters help compare backends beyond whole-run duration. `SolveStats` keeps these values in a shared data type, allowing the manager and trace code to carry them through sequential and MPI data exchange.

## How it works

1. `Solver::solve_stats()` reads `last_result("solve_stats").solve_stats` and returns the solver-reported elapsed time converted to seconds and the available counters. Access before a solve goes through `last_result()` and throws `GenericSolverException`.
2. `BendersMasterManager::SolveMaster()` stores the latest master solve's statistics in `MasterData`. `BendersBase::FillWorkerMasterData()` copies them into the iteration trace record.
3. `SolveSubproblem()` resets the per-subproblem statistic aggregate before solving. Each successful `SolveAndCheckStatus()` adds that solve's statistics. Thus, when micro-iterations cause repeated solves, their statistics are added for that subproblem's iteration. `SubProblemData` serializes the statistics along with its other result fields for MPI exchange.
4. `BendersOutputManager` adds `solver_time`, `barrier_iter`, `first_order_iter`, and `node_count` columns to the CSV trace. The existing `simplexiter` column carries simplex iterations: for the master row it is populated from the master solve statistics; subproblem rows use the subproblem's existing simplex iteration field.
5. `benchmark/run_benchmark.py` combines each run's trace rows into `trace.csv`, tagged with study, solver pair, process count, and repeat. Plotting helpers use `solver_time` and the counters.

```text
Solver::solve_stats()
  -> MasterData / PlainData::SubProblemData
  -> WorkerMasterData / MPI exchange
  -> BendersOutputManager CSV trace
  -> benchmark trace.csv and plot scripts
```

## Key components

| Name | Location | Role |
|---|---|---|
| `SolveStats` | `src/include/solvers/SolveStats.h` | Reported time and solver-specific counters; `operator+=` sums them |
| `Solver::solve_stats()` | `src/solvers/Solver.cpp` | Reads statistics from the last MathOpt result |
| `MasterData::solve_stats` | `BendersStructsDatas.h` | Statistics from the latest master solve |
| `SubProblemData::solve_stats` | `SubproblemCut.h` | Aggregate statistics for a subproblem's iteration solves |
| `print_solve_stats_csv()` | `BendersOutputManager.cpp` | Writes solver time and non-simplex counters to trace columns |

## Edge cases and unusual behavior

- A counter is only useful for the solver algorithms that report it; other counters can remain zero.
- The CSV's `simplexiter` value for a subproblem is written from `SubProblemData::simplex_iter`, whereas the other statistics come from its accumulated `SolveStats`.
- The CSV `time` field is the Benders-side wall timer around the solve/cut processing, while `solver_time` is the time reported by the solver. They are different measurements.
- The runner's measured process wall time is separate from both the CLI's reported `run_duration` and per-solve trace times.
