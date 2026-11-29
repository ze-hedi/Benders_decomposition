"""Master problem: solve time and solver work per Benders iteration, by solver pair.

    python3 benchmark/scripts/plot_master.py [results_dir] [--output dir] [--show]
"""

from common import ITERATION_METRICS, legend_below, load, save, study_axes


def plot_per_iteration(results, output_dir, show, column, ylabel, title, name):
    master = results.master()
    figure, axes = study_axes(results.studies, title)
    for study, axis in axes.items():
        rows = master[master["study"] == study]
        for pair in results.ordered_pairs(rows):
            # The mean over the repeats, per iteration
            series = rows[rows["solvers"] == pair].groupby("Ite")[column].mean()
            axis.plot(series.index, series.values, marker="o", color=results.color(pair))
        axis.set_title(study)
        axis.set_xlabel("Benders iteration")
        axis.set_ylabel(ylabel)
        axis.xaxis.get_major_locator().set_params(integer=True)
    legend_below(figure, results, results.ordered_pairs(master))
    figure.tight_layout(rect=(0, 0.14, 1, 0.95))
    save(figure, output_dir, name, show)


def main():
    results, output_dir, show = load(__doc__.splitlines()[0])
    if results.master().empty:
        raise SystemExit("No trace in the results: every run failed")

    plot_per_iteration(
        results,
        output_dir,
        show,
        "solver_time",
        "solver time (s)",
        "Master solve time per iteration (as the solver reports it)",
        "master_solver_time",
    )
    plot_per_iteration(
        results,
        output_dir,
        show,
        "time",
        "wall time (s)",
        "Master wall time per iteration (model build + solve + post-processing)",
        "master_wall_time",
    )
    # Only the counters some solver made grow: simplex, barrier, or branch and bound nodes
    master = results.master()
    for column, label in ITERATION_METRICS.items():
        if master[column].fillna(0).gt(0).any():
            plot_per_iteration(
                results,
                output_dir,
                show,
                column,
                label.lower(),
                f"Master {label.lower()} per iteration",
                f"master_{column}",
            )


if __name__ == "__main__":
    main()
