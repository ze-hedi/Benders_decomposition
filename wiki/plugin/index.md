# Plugin

**Parent:** [Entry](../entry.md)

## Overview

The plugin layer ports xpansion's Benders callback mechanism. `BendersBase` always owns a
`BendersPlugin`, built by `BendersPluginFactory` from the options: `NoOperationPlugin` (empty
hooks) in a normal run, `Benders_MICRO_ITERS` when `MICRO_ITERATIONS` is set. The algorithm
loop and the subproblems manager call the hooks at fixed points without knowing which plugin
is active. The micro-iterations plugin loads a user-provided dynamic library that can add
constraints to a subproblem between micro-iterations; the constraints support classes handle
the naming, row extraction, and row insertion.

## Summary

| Page | What it covers | Read it when |
|---|---|---|
| [Plugin interface](plugin-interface.md) | `BendersPlugin` hooks, factory, `NoOperationPlugin`, call sites | You add a new plugin or want to know where the hooks fire |
| [Micro-iterations](micro-iterations.md) | `Benders_MICRO_ITERS`, the dynamic library, warm start | You enable `MICRO_ITERATIONS` or work on the library interface |
| [Subproblem constraints](subproblem-constraints.md) | Constraints files, row extraction, row add/delete | You work on how micro-iterations rows reach the subproblem |
