# Plugin interface

**Summary:** `BendersPlugin` is a callback interface invoked at fixed points of the Benders
loop. `BendersBase` builds one through `BendersPluginFactory`: `Benders_MICRO_ITERS` when
`MICRO_ITERATIONS` is set, `NoOperationPlugin` otherwise, so the algorithm code always calls
the hooks without checking.

**Main code:** `src/include/plugin/BendersPlugin.h`, `src/include/plugin/BendersPluginFactory.h`, `src/plugin/BendersPluginFactory.cpp`, `src/include/plugin/NoOperationPlugin.h`, `src/plugin/NoOperationPlugin.cpp`, `src/implementations/BendersBase.cpp`

**Parent:** [Plugin](index.md)
**Related:** [Micro-iterations](micro-iterations.md), [Benders base](../implementations/benders-base.md), [Subproblems manager](../benders-managers/subproblems-manager.md)

## Purpose

Port of xpansion's plugin mechanism: it lets an optional feature (today only
[micro-iterations](micro-iterations.md)) hook into the algorithm without changing the loop
code. When the feature is off, `NoOperationPlugin` provides empty hooks.

## How it works

### The hooks

`BendersPlugin` declares the callback points:

- `OnBendersStart(subproblem_map, options, solver_log_file)` — once, after the problems are
  initialized, before `Run()`. The subproblem map is empty unless `CACHE_PROBLEMS` is
  `NO_CACHE`.
- `OnBendersEnd()` — once, after `Run()`, before the outputs are finalized.
- `OnBendersIterationStart()` / `OnBendersIterationEnd()` — around one iteration of the loop.
- `OnBendersMasterResolutionStart()` — just before solving the master.
- `OnBendersMasterResolutionEnd(master_out, num_iter)` — just after solving the master; the
  plugin can read the master solution.
- `OnBendersSubResolutionStart(sub_worker, sub_name)` / `OnBendersSubResolutionEnd()` — around
  the solve of each subproblem.
- `OnBendersMicroIterationStart()` / `OnBendersMicroIterationEnd(sub_name, added_rows,
  solve_time, num_master_iter, num_micro_iter)` — around each micro-iteration inside one
  subproblem resolution. `added_rows` is an output: true means solve the subproblem again.
- `ShouldRestoreSubproblemBasis()` — whether the cached basis may be restored onto a
  subproblem before solving it.

### Call sites

- `BendersBase`'s constructor calls `set_input_map(coupling_map)` and then builds
  `benders_plugin_` through `BendersPluginFactory(_options).CreatePlugin(...)`, passing the
  coupling map, `MICRO_ITERATIONS`, the communication strategy's `Communicator()` (nullptr in
  sequential), and the logger.
- `BendersSequential::launch()` calls `OnBendersStart` after `InitializeProblems()` and
  `OnBendersEnd` after the run; `Run()` calls the iteration and master hooks around the loop
  body. `BendersMpi` calls the same hooks at the same points.
- `BendersSubProblemsManager` calls the sub-resolution and micro-iteration hooks around each
  subproblem solve, and honors `ShouldRestoreSubproblemBasis()`. See
  [Subproblems manager](../benders-managers/subproblems-manager.md).

### The factory

`BendersPluginFactory::CreatePlugin(coupling_map, micro_iter, world, logger)` returns:

- a `Benders_MICRO_ITERS` when `micro_iter` is true, with the subproblem names from the
  coupling map (the master entry excluded) passed through `SetSubProblemIDs()`;
- a `NoOperationPlugin` otherwise.

`NoOperationPlugin` implements every hook as empty and returns `true` from
`ShouldRestoreSubproblemBasis()`.

## Key components

| Name | Location | Role |
|---|---|---|
| `BendersPlugin` | `BendersPlugin.h` | The callback interface |
| `BendersPluginFactory` | `BendersPluginFactory.h` / `.cpp` | Chooses and builds the plugin |
| `NoOperationPlugin` | `NoOperationPlugin.h` / `.cpp` | Empty default implementation |
| `benders_plugin_` | `BendersBase.h` | The plugin owned by the base class |

## Edge cases and unusual behavior

- Thread-safety: the sub-resolution and micro-iteration hooks may be called concurrently for
  different subproblems, because subproblems can be solved with a parallel execution policy.
  With `MICRO_ITERATIONS` set, the subproblems manager forces a sequential loop, so the
  micro-iterations plugin does not need to be thread-safe (documented on `BendersPlugin`).
- `NoOperationPlugin::OnBendersMicroIterationEnd` never sets `added_rows`, but that hook is
  only reached when `MICRO_ITERATIONS` is set, which builds the other plugin.
