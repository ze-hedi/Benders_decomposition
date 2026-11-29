# Micro-iterations plugin

**Summary:** `Benders_MICRO_ITERS` is the `BendersPlugin` built when `MICRO_ITERATIONS` is
set. It loads a user-provided dynamic library (written in Julia in xpansion) and, after each
subproblem solve, asks it for extra constraints to add to that subproblem, re-solving until the
library has nothing more to add.

**Main code:** `src/include/plugin/Benders_MICRO_ITERS.h`, `src/plugin/Benders_MICRO_ITERS.cpp`

**Parent:** [Plugin](index.md)
**Related:** [Plugin interface](plugin-interface.md), [Subproblem constraints](subproblem-constraints.md), [Subproblems manager](../benders-managers/subproblems-manager.md), [Configuration](../configuration.md)

## Purpose

Micro-iterations refine one subproblem inside a single Benders iteration: an external library
inspects the subproblem solution and returns the names of constraints (stored in per-subproblem
constraints files) that must be added before re-solving. The added rows can persist across
Benders iterations (warm start) or be dropped at the end of each iteration.

## How it works

### Construction

The constructor (`Benders_MICRO_ITERS.cpp`):

1. Rejects `CacheProblems::COMPACT` with `std::invalid_argument`.
2. Builds the subproblem-to-constraints-file maps with
   [`CouplingMapGenerator`](subproblem-constraints.md).
3. Reads `<INPUTROOT>/micro_iterations_config.json` (see Configuration below).
4. Reads `<INPUTROOT>/variable_names.txt`: the names of the *variables to follow*, one per
   non-empty line.
5. Loads the plugin library: `dlopen` (or `LoadLibraryW` on Windows) of
   `<INPUTROOT>/<plugin_lib_path>`, then resolves the ten exported `extern "C"` functions
   (`OnBendersStart`, `OnBendersEnd`, `OnBendersIterationStart/End`,
   `OnBendersMasterResolutionStart/End`, `OnBendersMicroIterationStart/End`,
   `OnBendersSubResolutionStart/End`). A missing library or symbol throws
   `MicroIterationsPluginError`.

The MPI communicator pointer is handed to the library as in xpansion; only the pointer crosses
the library boundary, so the library does not need Boost.MPI.

### Run-time flow

- `OnBendersStart()` records the initial row count of a subproblem
  (`InitialSubProblemSolverSize_`, taken from the first map entry, assuming every subproblem
  has the same base structure), builds one
  [`SubproblemConstraintsManager`](subproblem-constraints.md) per subproblem in `NO_CACHE`
  mode, maps each followed variable to its column index, and calls the library's
  `OnBendersStart` with `INPUTROOT`, `OUTPUTROOT`, `warm_start`, the communicator, and
  `LOG_LEVEL`.
- `OnBendersSubResolutionStart()` is where `PER_SUB` mode works instead: the subproblem solver
  is rebuilt from disk each iteration, so the constraints manager is rebuilt here from the
  constraints file, the variable indices are filled once, and the persisted constraints are
  replayed (see warm start below). Then the library hook runs.
- `OnBendersMicroIterationEnd()` reads the subproblem solution through the constraints
  manager, calls the library's `OnBendersMicroIterationEnd` with the solution, the followed
  variables' names and indices, and the iteration numbers, and receives back
  `constraints_to_add_vec`. Each named constraint is added to the subproblem through
  `SubproblemConstraintsManager::AddRows()`, and `added_rows` tells the subproblems manager to
  loop.
- `OnBendersEnd()` calls the library's end hook and closes the library handle.
- The remaining hooks forward directly to the library functions.

### Warm start and constraint persistence

`ShouldRestoreSubproblemBasis()` returns `warm_start_`: restoring a cached basis only makes
sense when the subproblem still has the rows the basis was cached from.

- **Warm start on**: added constraints persist. In `NO_CACHE` the rows stay on the persistent
  solver; in `PER_SUB` `TrackAddedConstraint()` records each added row name per subproblem and
  `ReplayPersistedConstraints()` re-adds them on the freshly rebuilt solver in
  `OnBendersSubResolutionStart`, so the row count matches the cached warm-start basis.
- **Warm start off**: at `OnBendersIterationEnd()`, the `NO_CACHE` managers physically delete
  the added rows (`DeleteAddedRows(InitialSubProblemSolverSize_)`) and the tracking lists are
  cleared. `PER_SUB` needs no deletion because the solver is rebuilt from disk anyway.

## Configuration

`micro_iterations_config.json` (in the study folder):

| Key | Required | Effect |
|---|---|---|
| `warm_start` | no | Boolean; missing or non-boolean falls back to `false` with a warning |
| `plugin_lib_path` | yes | Path of the dynamic library, relative to `INPUTROOT`; missing or non-string throws |

Unknown keys are logged, not rejected. The `MICRO_ITERATIONS` option in `options.json`
enables the whole mechanism (see [Configuration](../configuration.md)).

## Key components

| Name | Location | Role |
|---|---|---|
| `Benders_MICRO_ITERS` | `Benders_MICRO_ITERS.h` / `.cpp` | The plugin implementation |
| `MicroIterationsPluginError` | `Benders_MICRO_ITERS.h` | Error type for invalid inputs or library |
| `load_plugin_library()` | `Benders_MICRO_ITERS.cpp` | `dlopen` + symbol resolution |
| `OnBendersMicroIterationEnd()` | `Benders_MICRO_ITERS.cpp` | The add-rows loop driver |
| `TrackAddedConstraint()` / `ReplayPersistedConstraints()` | `Benders_MICRO_ITERS.cpp` | Warm-start persistence |

## Edge cases and unusual behavior

- The initial row count is read from the first subproblem of the map, under the documented
  assumption that every subproblem shares the same base structure.
- Where xpansion exits or aborts the MPI world on invalid inputs, this port throws
  `MicroIterationsPluginError`, so the Benders run can report the error.
- With warm start off and `MICRO_ITERATIONS` set, `ShouldRestoreSubproblemBasis()` returns
  false, so the subproblems manager skips the cached-basis restore entirely.
