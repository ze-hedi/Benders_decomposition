"""Draws every benchmark figure: overview, master and subproblems.

    python3 benchmark/scripts/plot_all.py [results_dir] [--output dir] [--show]
"""

import plot_master
import plot_overview
import plot_subproblems


def main():
    # Each script reads the same command line
    for module in (plot_overview, plot_master, plot_subproblems):
        module.main()


if __name__ == "__main__":
    main()
