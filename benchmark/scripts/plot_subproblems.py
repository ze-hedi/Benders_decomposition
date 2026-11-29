"""Subproblems: solve time and solver work of each subproblem solve, by solver pair.

    python3 benchmark/scripts/plot_subproblems.py [results_dir] [--output dir] [--show]
"""

from common import (
    ITERATION_METRICS,
    boxplot_by_pair,
    legend_below,
    load,
    save,
    study_axes,
)


def plot_distribution(results, output_dir, show, column, ylabel, title, name):
    """Distribution over every subproblem solve of every iteration."""
    subproblems = results.subproblems()
    figure, axes = study_axes(results.studies, title, height=4)
    for study, axis in axes.items():
        boxplot_by_pair(axis, results, subproblems[subproblems["study"] == study], column)
        axis.set_title(study)
        axis.set_ylabel(ylabel)
    figure.tight_layout(rect=(0, 0, 1, 0.95))
    save(figure, output_dir, name, show)


def plot_total_per_iteration(results, output_dir, show):
    """Sum of the subproblem solver times of each iteration."""
    subproblems = results.subproblems()
    figure, axes = study_axes(
        results.studies, "Subproblem solver time per iteration (sum over the subproblems)"
    )
    for study, axis in axes.items():
        rows = subproblems[subproblems["study"] == study]
        for pair in results.ordered_pairs(rows):
            per_run = rows[rows["solvers"] == pair].groupby(["repeat", "Ite"])["solver_time"].sum()
            series = per_run.groupby("Ite").mean()
            axis.plot(series.index, series.values, marker="o", color=results.color(pair))
        axis.set_title(study)
        axis.set_xlabel("Benders iteration")
        axis.set_ylabel("solver time (s)")
        axis.xaxis.get_major_locator().set_params(integer=True)
    legend_below(figure, results, results.ordered_pairs(subproblems))
    figure.tight_layout(rect=(0, 0.14, 1, 0.95))
    save(figure, output_dir, "subproblems_solver_time_per_iteration", show)


def plot_per_subproblem(results, output_dir, show):
    """Mean solver time of each subproblem, one line per pair, to spot the hard ones."""
    subproblems = results.subproblems()
    figure, axes = study_axes(
        results.studies, "Mean solver time of each subproblem", width=7, height=3.8
    )
    for study, axis in axes.items():
        rows = subproblems[subproblems["study"] == study]
        order = rows.groupby("Id")["Problem"].first().sort_index()
        for pair in results.ordered_pairs(rows):
            series = rows[rows["solvers"] == pair].groupby("Id")["solver_time"].mean()
            axis.plot(series.index, series.values, marker="o", color=results.color(pair))
        axis.set_title(study)
        axis.set_xticks(order.index, [name.split("/")[-1] for name in order], rotation=45,
                        ha="right")
        axis.set_ylabel("solver time (s)")
    legend_below(figure, results, results.ordered_pairs(subproblems))
    figure.tight_layout(rect=(0, 0.14, 1, 0.95))
    save(figure, output_dir, "subproblems_solver_time_per_subproblem", show)


def main():
    results, output_dir, show = load(__doc__.splitlines()[0])
    subproblems = results.subproblems()
    if subproblems.empty:
        raise SystemExit("No trace in the results: every run failed")

    plot_distribution(
        results,
        output_dir,
        show,
        "solver_time",
        "solver time (s)",
        "Subproblem solve time (as the solver reports it), all solves",
        "subproblems_solver_time",
    )
    plot_distribution(
        results,
        output_dir,
        show,
        "time",
        "wall time (s)",
        "Subproblem wall time (fix + solve + subgradient), all solves",
        "subproblems_wall_time",
    )
    # The work counter of each algorithm: simplex for HiGHS / GLOP / Xpress dual simplex,
    # barrier for interior point, first order for PDLP; only those some solver made grow
    for column, label in ITERATION_METRICS.items():
        if subproblems[column].fillna(0).gt(0).any():
            plot_distribution(
                results,
                output_dir,
                show,
                column,
                label.lower(),
                f"Subproblem {label.lower()}, all solves",
                f"subproblems_{column}",
            )
    plot_total_per_iteration(results, output_dir, show)
    plot_per_subproblem(results, output_dir, show)


if __name__ == "__main__":
    main()
