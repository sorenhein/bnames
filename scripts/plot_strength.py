#!/usr/bin/env python3
"""Plots the masterpoint curve of a national list.

x: percentile among the players with a value > 0 (0 weakest, 100 top),
   tied players sharing the middle of their ranks, as in the C++
   rankStrengths;
y: the value as a percentage of the top player's.

Usage: plot_strength.py <country dir> [field] [output.png]
       plot_strength.py /home/shein/data/Countries/Data/germany MPcurrent
The field is looked up in fields.txt (players.txt section).
"""

import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

# Reference palette: categorical slot 1 and the light-surface inks.
SERIES = "#257de0"
SURFACE = "#ffffff"
TEXT = "#191919"
TEXT_2 = "#666666"
GRID = "#e6e6e6"


def player_fields(country_dir):
    """The field names of players.txt, from fields.txt."""
    names, inside = [], False
    with open(os.path.join(country_dir, "fields.txt"), encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                inside = False
            elif line == "players.txt:":
                inside = True
            elif inside:
                names.append(line.split()[0])
    return names


def read_values(country_dir, field):
    names = player_fields(country_dir)
    col = names.index(field)
    values = []
    with open(os.path.join(country_dir, "players.txt"), encoding="utf-8") as f:
        for line in f:
            parts = line.rstrip("\n").split("|")
            if len(parts) != len(names):
                continue
            try:
                values.append(float(parts[col]))
            except ValueError:
                pass
    return values


def curve(values):
    """(percentile, percent of max) per ranked player, ascending."""
    ranked = sorted(v for v in values if v > 0)
    n = len(ranked)
    top = ranked[-1]
    xs, ys = [], []
    i = 0
    while i < n:
        j = i
        while j + 1 < n and ranked[j + 1] == ranked[i]:
            j += 1
        pct = 100.0 if n == 1 else 100.0 * ((i + j) / 2) / (n - 1)
        for k in range(i, j + 1):
            xs.append(pct)
            ys.append(100.0 * ranked[k] / top)
        i = j + 1
    return xs, ys, n, len(values), top


def style(ax):
    ax.set_facecolor(SURFACE)
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(TEXT_2)
        ax.spines[side].set_linewidth(0.8)
    ax.tick_params(colors=TEXT_2, labelsize=9)
    ax.grid(True, color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)
    ax.set_xlim(0, 100)
    ax.set_xlabel("Percentile among ranked players", color=TEXT_2,
                  fontsize=10)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    country_dir = sys.argv[1].rstrip("/")
    field = sys.argv[2] if len(sys.argv) > 2 else "MPcurrent"
    country = os.path.basename(country_dir)
    out = (sys.argv[3] if len(sys.argv) > 3 else
           os.path.join(country_dir, f"{field}_curve.png"))

    xs, ys, n, total, top = curve(read_values(country_dir, field))
    median = ys[len(ys) // 2]

    fig, (lin, log) = plt.subplots(1, 2, figsize=(11, 4.6), dpi=150)
    fig.patch.set_facecolor(SURFACE)

    for ax in (lin, log):
        style(ax)
        ax.plot(xs, ys, color=SERIES, linewidth=2, solid_capstyle="round")
        ax.set_ylabel("% of the top player's " + field, color=TEXT_2,
                      fontsize=10)

    lin.set_ylim(0, 100)
    lin.set_title("Linear scale", color=TEXT, fontsize=11, loc="left")

    log.set_yscale("log")
    log.set_ylim(min(ys) * 0.8, 130)
    log.set_title("Log scale", color=TEXT, fontsize=11, loc="left")

    # One selective label: the median player.
    for ax in (lin, log):
        ax.plot([50], [median], marker="o", markersize=6, color=SERIES,
                markeredgecolor=SURFACE, markeredgewidth=2, zorder=3)
    log.annotate(f"median: {median:.2f}%", (50, median), xytext=(-10, 12),
                 textcoords="offset points", color=TEXT, fontsize=9,
                 ha="right")

    fig.suptitle(f"{country.capitalize()}: {field} by percentile "
                 f"({n:,} ranked of {total:,} players, top {top:.2f})",
                 color=TEXT, fontsize=12, x=0.01, ha="left")
    fig.tight_layout()
    fig.savefig(out, facecolor=SURFACE)
    print(f"{out}: {n} ranked of {total}, top {top}, median {median:.2f}%")


if __name__ == "__main__":
    main()
