"""Overview: run time of each solver pair, split between master and subproblems.

    python3 benchmark/scripts/plot_overview.py [results_dir] [--output dir] [--show]
"""

import numpy as np
from matplotlib.patches import Patch
from common import GRID, SURFACE, TEXT_PRIMARY, TEXT_SECONDARY, load, save, study_axes


def plot_run_duration(results, output_dir, show):
    """Benders run duration (out.json), mean over the repeats; failed pairs are marked."""
    figure, axes = study_axes(results.studies, "Benders run duration", height=4)
    for study, axis in axes.items():
        runs = results.runs[results.runs["study"] == study]
        pairs = results.ordered_pairs(runs)
        for position, pair in enumerate(pairs):
            ok = runs[(runs["solvers"] == pair) & (runs["return_code"] == 0)]
            if ok.empty:
                axis.annotate("failed", (position, 0), textcoords="offset points",
                              xytext=(0, 6), ha="center", va="bottom", fontsize=8,
                              color=TEXT_SECONDARY)
                continue
            value = ok["run_duration"].mean()
            axis.bar(position, value, width=0.6, color=results.color(pair), edgecolor=SURFACE,
                     linewidth=2)
            iterations = int(ok["iterations"].mean())
            axis.annotate(f"{value:.2f} s\n{iterations} it", (position, value),
                          textcoords="offset points", xytext=(0, 3), ha="center",
                          va="bottom", fontsize=7, color=TEXT_PRIMARY)
        axis.set_xticks(range(len(pairs)), pairs, rotation=20, ha="right")
        axis.grid(axis="x", visible=False)
        axis.margins(y=0.2)
        axis.set_title(study)
        axis.set_ylabel("run duration (s)")
    figure.tight_layout(rect=(0, 0, 1, 0.95))
    save(figure, output_dir, "run_duration", show)


def plot_time_split(results, output_dir, show):
    """Total solver time of the master and of the subproblems, stacked, per pair."""
    trace = results.trace
    figure, axes = study_axes(
        results.studies, "Solver time split: master vs subproblems (sum over the run)", height=4
    )
    for study, axis in axes.items():
        rows = trace[trace["study"] == study]
        pairs = results.ordered_pairs(rows)
        totals = (
            rows.groupby(["solvers", "repeat", "Worker"])["solver_time"].sum()
            .groupby(["solvers", "Worker"]).mean().unstack(fill_value=0)
        )
        positions = np.arange(len(pairs))
        master = np.array([totals.loc[pair].get("Master", 0) for pair in pairs])
        subproblems = np.array([totals.loc[pair].get("Subproblem", 0) for pair in pairs])
        colors = [results.color(pair) for pair in pairs]
        # Subproblems in the pair's color, master in the same color hatched on top
        axis.bar(positions, subproblems, width=0.6, color=colors, edgecolor=SURFACE,
                 linewidth=2, label="subproblems")
        axis.bar(positions, master, bottom=subproblems, width=0.6, color=SURFACE,
                 edgecolor=colors, hatch="////", linewidth=1.2, label="master")
        for position, (top, master_time) in enumerate(zip(subproblems + master, master)):
            share = master_time / top if top else 0
            axis.annotate(f"master {share:.1%}", (position, top), textcoords="offset points",
                          xytext=(0, 3), ha="center", va="bottom", fontsize=7,
                          color=TEXT_PRIMARY)
        axis.set_xticks(positions, pairs, rotation=20, ha="right")
        axis.grid(axis="x", visible=False)
        axis.margins(y=0.15)
        axis.set_title(study)
        axis.set_ylabel("solver time (s)")
    legend_handles = [
        Patch(facecolor=TEXT_SECONDARY, edgecolor=SURFACE, label="subproblems"),
        Patch(facecolor=SURFACE, edgecolor=TEXT_SECONDARY, hatch="////", label="master"),
    ]
    figure.legend(handles=legend_handles, loc="lower center", ncol=2)
    for axis in axes.values():
        axis.spines["bottom"].set_color(GRID)
    figure.tight_layout(rect=(0, 0.08, 1, 0.95))
    save(figure, output_dir, "solver_time_split", show)


def main():
    results, output_dir, show = load(__doc__.splitlines()[0])
    plot_run_duration(results, output_dir, show)
    if not results.trace.empty:
        plot_time_split(results, output_dir, show)


if __name__ == "__main__":
    main()
