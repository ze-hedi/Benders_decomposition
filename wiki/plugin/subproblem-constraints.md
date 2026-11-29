# Subproblem constraints

**Summary:** The support classes of the micro-iterations plugin: `CouplingMapGenerator`
derives each subproblem's constraints-file name, `SolverRowExtractor` reads a row out of a
solver by name, and `SubproblemConstraintsManager` adds that row to the subproblem solver.
The row operations on `SubproblemSolver` exist for them.

**Main code:** `src/include/plugin/CouplingMapGenerator.h`, `src/plugin/CouplingMapGenerator.cpp`, `src/include/solvers/SolverRowExtractor.h`, `src/solvers/SolverRowExtractor.cpp`, `src/include/solvers/SolverRepresentedRows.h`, `src/include/plugin/SubproblemConstraintsManager.h`, `src/plugin/SubproblemConstraintsManager.cpp`

**Parent:** [Plugin](index.md)
**Related:** [Micro-iterations](micro-iterations.md), [Subproblem solver](../solvers/subproblem-solver.md), [MathOpt solver](../solvers/mathopt-solver.md)

## Purpose

The micro-iterations library returns constraint *names*. These classes turn a name into a row
of the subproblem: the row is read from a dedicated constraints MPS file (which has the
subproblem's columns in the same order) and appended to the subproblem solver.

## How it works

### Naming the constraints files

`CouplingMapGenerator::BuildSubProblemConstraintMap()` derives the file name from the
subproblem name. A subproblem named `"<prefix>_<num>.<ext>"` (for example `sub_0.mps`) maps to
`"constraints/constraints_<num>.<ext>"`; the master entry is skipped. It fills a
`SubProblemConstraintMap` (subproblem name to constraints file) and a `CouplingMap` keyed by
constraints file. The naming is heavily dependent on the coupling-map file format.

### Reading a row

`SolverRowExtractor` wraps a `SolverMathOpt`:

- `GetRow(name)` resolves the name to a row index (`std::invalid_argument` when there is no
  such row) and returns the row with its name.
- The static `GetRow(solver, row_pos)` reads one row by position and returns it without a name
  (`std::out_of_range` for a bad position).

Both return a `SolverRepresentedRows`: Xpress-style sparse row storage (`mstart`, `mclind`,
`dmatval`, `qrtype_p`, `rhs`, `row_names`), the same shape xpansion's extractor returns and
`SubproblemSolver::AddRow` consumes.

### Adding and removing rows on the subproblem

`SubproblemConstraintsManager` couples a row extractor (built on the constraints file's
`SolverMathOpt`) with the subproblem worker:

- `FromConstraintsFile(path, solver_type, log_file, worker)` loads the constraints MPS into a
  `SolverMathOpt` and builds the manager.
- `AddRows(row_name)` extracts the row and calls `SubproblemSolver::AddRow`.
- `GetSubSolution()` forwards to `SubproblemSolver::get_solution()`.
- `GetVariableIndexInSub(name)` forwards to `SubproblemSolver::get_variable_index()`.
- `DeleteAddedRows(base_size)` calls `SubproblemSolver::delete_rows(base_size)`, dropping every
  row from `base_size` to the last one.

### The `SubproblemSolver` row operations

Added for micro-iterations, with the names and behavior of xpansion's `SubproblemWorker`:

- `get_solution()` — the value of each column after the last solve, in column order (all zeros
  when the last solve had no primal feasible solution). Throws `GenericSolverException` if
  `solve()` was never called.
- `get_variable_index(name)` — the column of a variable, `-1` when absent.
- `delete_rows(start_pos)` — deletes rows `start_pos` to the end, none when `start_pos ==
  nrows()`; throws `std::out_of_range` outside `[0, nrows()]`.
- `get_problem_row_num()` — the current row count.
- `AddRow(row)` — appends the rows of a `SolverRepresentedRows`, converting each row type to
  bounds through `solver_utils::row_type_to_bounds`; column indices in the row refer to the
  subproblem's columns. Throws `std::invalid_argument` when `rhs` or `row_names` do not have
  one entry per row.

## Key components

| Name | Location | Role |
|---|---|---|
| `CouplingMapGenerator` | `CouplingMapGenerator.h` / `.cpp` | Constraints-file naming |
| `SolverRepresentedRows` | `SolverRepresentedRows.h` | Sparse row storage struct |
| `SolverRowExtractor` | `SolverRowExtractor.h` / `.cpp` | Reads rows by name or position |
| `SubproblemConstraintsManager` | `SubproblemConstraintsManager.h` / `.cpp` | Adds/removes rows on the subproblem |

## Edge cases and unusual behavior

- The constraints file must have the subproblem's columns in the same order, because extracted
  column indices are used directly against the subproblem solver.
- Unlike xpansion, there is no SVF naming: problems are always MPS files here.
