"""Loading and plotting helpers shared by the benchmark plot scripts."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import pandas as pd  # noqa: E402

RESULTS_ROOT = Path(__file__).resolve().parents[1] / "results"

# Categorical slots, assigned in this fixed order to the solver pairs of config.json, so a
# pair keeps its color whether its runs failed or not. A 9th pair folds into OTHER_COLOR
SERIES_COLORS = [
    "#2a78d6",
    "#eb6834",
    "#1baf7a",
    "#eda100",
    "#e87ba4",
    "#008300",
    "#6250d6",
    "#e34948",
]
OTHER_COLOR = "#8a8984"
SURFACE = "#fcfcfb"
TEXT_PRIMARY = "#0b0b0b"
TEXT_SECONDARY = "#52514e"
GRID = "#e4e3df"

# Counters of the CSV trace, by the algorithm that makes them grow
ITERATION_METRICS = {
    "simplexiter": "Simplex iterations",
    "barrier_iter": "Barrier iterations",
    "first_order_iter": "First-order iterations",
    "node_count": "Branch-and-bound nodes",
}


def parse_args(description: str) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument(
        "results",
        nargs="?",
        type=Path,
        default=RESULTS_ROOT / "latest",
        help="benchmark results directory (default results/latest)",
    )
    parser.add_argument(
        "--output", type=Path, help="figures directory (default <results>/figures)"
    )
    parser.add_argument("--show", action="store_true", help="also open the figures")
    return parser.parse_args()


def pair_label(master: str, subproblem: str) -> str:
    return f"{master} / {subproblem}"


class Results:
    """runs.csv and trace.csv of a benchmark, with a 'solvers' column 'MASTER / SUB'."""

    def __init__(self, results_dir: Path):
        self.dir = results_dir.resolve()
        self.runs = pd.read_csv(self.dir / "runs.csv")
        trace_file = self.dir / "trace.csv"
        self.trace = pd.read_csv(trace_file) if trace_file.is_file() else pd.DataFrame()
        with open(self.dir / "config.json") as file:
            config = json.load(file)
        self.pairs = [
            pair_label(pair["master"].upper(), pair["subproblem"].upper())
            for pair in config["solvers"]
        ]
        for frame in (self.runs, self.trace):
            if not frame.empty:
                frame["solvers"] = [
                    pair_label(m, s)
                    for m, s in zip(frame["master_solver"], frame["subproblem_solver"])
                ]
        self.studies = list(dict.fromkeys(self.runs["study"]))

    @property
    def succeeded(self) -> pd.DataFrame:
        return self.runs[self.runs["return_code"] == 0]

    def master(self) -> pd.DataFrame:
        return self.trace[self.trace["Worker"] == "Master"] if not self.trace.empty else self.trace

    def subproblems(self) -> pd.DataFrame:
        if self.trace.empty:
            return self.trace
        return self.trace[self.trace["Worker"] == "Subproblem"]

    def color(self, pair: str) -> str:
        index = self.pairs.index(pair) if pair in self.pairs else len(SERIES_COLORS)
        return SERIES_COLORS[index] if index < len(SERIES_COLORS) else OTHER_COLOR

    def ordered_pairs(self, frame: pd.DataFrame) -> list[str]:
        """The pairs present in frame, in config order."""
        present = set(frame["solvers"]) if not frame.empty else set()
        return [pair for pair in self.pairs if pair in present]


def apply_style() -> None:
    plt.rcParams.update(
        {
            "figure.facecolor": SURFACE,
            "axes.facecolor": SURFACE,
            "savefig.facecolor": SURFACE,
            "axes.edgecolor": GRID,
            "axes.labelcolor": TEXT_SECONDARY,
            "axes.titlecolor": TEXT_PRIMARY,
            "axes.titlesize": 11,
            "axes.labelsize": 9,
            "axes.spines.top": False,
            "axes.spines.right": False,
            "axes.grid": True,
            "axes.axisbelow": True,
            "grid.color": GRID,
            "grid.linewidth": 0.6,
            "xtick.color": TEXT_SECONDARY,
            "ytick.color": TEXT_SECONDARY,
            "xtick.labelsize": 8,
            "ytick.labelsize": 8,
            "legend.frameon": False,
            "legend.fontsize": 8,
            "lines.linewidth": 2,
            "lines.markersize": 5,
            "font.size": 9,
        }
    )


def study_axes(studies: list[str], title: str, width: float = 5.5, height: float = 3.6):
    """One subplot per study, side by side."""
    figure, axes = plt.subplots(
        1, len(studies), figsize=(width * len(studies), height), squeeze=False
    )
    figure.suptitle(title, color=TEXT_PRIMARY, fontsize=12, x=0.01, ha="left")
    return figure, dict(zip(studies, axes[0]))


def legend_below(figure, results: Results, pairs: list[str]) -> None:
    handles = [
        plt.Line2D([], [], color=results.color(pair), marker="o", label=pair) for pair in pairs
    ]
    figure.legend(
        handles=handles,
        loc="lower center",
        ncol=min(len(pairs), 5),
        title="master / subproblem solver",
        title_fontsize=8,
    )


def boxplot_by_pair(axis, results: Results, frame: pd.DataFrame, column: str) -> None:
    """One box per solver pair of the column, with the pair's color."""
    pairs = results.ordered_pairs(frame)
    data = [frame.loc[frame["solvers"] == pair, column].dropna() for pair in pairs]
    if not pairs:
        axis.text(0.5, 0.5, "no data", ha="center", va="center", transform=axis.transAxes)
        return
    boxes = axis.boxplot(
        data,
        patch_artist=True,
        widths=0.55,
        medianprops={"color": TEXT_PRIMARY, "linewidth": 1.5},
        whiskerprops={"color": TEXT_SECONDARY},
        capprops={"color": TEXT_SECONDARY},
        flierprops={"marker": "o", "markersize": 3, "markeredgecolor": TEXT_SECONDARY},
    )
    for patch, pair in zip(boxes["boxes"], pairs):
        patch.set_facecolor(results.color(pair))
        patch.set_alpha(0.85)
        patch.set_edgecolor(SURFACE)
    axis.set_xticks(range(1, len(pairs) + 1), pairs, rotation=20, ha="right")
    axis.grid(axis="x", visible=False)


def save(figure, output_dir: Path, name: str, show: bool) -> Path:
    output_dir.mkdir(parents=True, exist_ok=True)
    path = output_dir / f"{name}.png"
    figure.savefig(path, dpi=150, bbox_inches="tight")
    if show:
        plt.show()
    plt.close(figure)
    print(f"Wrote {path}")
    return path


def load(description: str) -> tuple[Results, Path, bool]:
    """Parses the command line, loads the results and sets the style."""
    args = parse_args(description)
    results = Results(args.results)
    apply_style()
    return results, args.output or results.dir / "figures", args.show
