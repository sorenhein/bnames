#!/usr/bin/env python3
"""Plots the masterpoint curve of a national list or a WBF ranking.

x: percentile among the players with a value > 0 (0 weakest, 100 top),
   tied players sharing the middle of their ranks, as in the C++
   rankStrengths;
y: the value as a percentage of the top player's.

The steep top is fitted with a stretched exponential in q, the top
percentage (100 - percentile):
   y = Y0 * exp(-(q / q0)^beta),
by least squares on log y over the top PCT% (default 5). A third panel
shows the top 2*PCT% with the fit.

Usage: plot_strength.py <country dir> [field] [output.png] [--fit-top PCT]
       plot_strength.py /home/shein/data/Countries/Data/germany MPcurrent
The field is looked up in fields.txt (players.txt section).

       plot_strength.py --wbf LIST <wbf.txt> [output.png] [--fit-top PCT]
       plot_strength.py --wbf open /home/shein/data/EBL/wbf.txt
plots the MP of a WBF ranking (open, mixed, senior or women) from its
WBF_<LIST> lines, by default into rankings/<list>_MP_curve.png next to
wbf.txt.

--fit-top 0 leaves out the fit.
"""

import os
import sys

import matplotlib
import numpy as np
matplotlib.use("Agg")
import matplotlib.pyplot as plt

# Reference palette: categorical slot 1 and the light-surface inks.
SERIES = "#257de0"
FIT = "#e0662b"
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


def read_wbf_values(wbf_file, ranking):
    """The MP of the WBF_<RANKING> lines: date|rank|title|MP|PP."""
    tag = "WBF_" + ranking.upper() + " "
    values = []
    with open(wbf_file, encoding="utf-8") as f:
        for line in f:
            if line.startswith(tag):
                values.append(float(line.rstrip("\n").split("|")[3]))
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


def fit_top(xs, ys, top_pct):
    """Fits y = Y0 * exp(-(q / q0)^beta) to the points with q <= top_pct.

    Returns (Y0, q0, beta, rms of log y, median relative error, number of
    points), or None if there are too few points.  For each beta on a
    grid, log y is linear in q^beta, so the rest is a straight-line fit.
    """
    q = 100.0 - np.asarray(xs)
    y = np.asarray(ys)
    m = (q <= top_pct) & (q > 0)
    if m.sum() < 5:
        return None
    q, logy = q[m], np.log(y[m])
    best = None
    for beta in np.linspace(0.1, 1.5, 1401):
        slope, icept = np.polyfit(q ** beta, logy, 1)
        if slope >= 0:
            continue
        rms = np.sqrt(np.mean((logy - (icept + slope * q ** beta)) ** 2))
        if best is None or rms < best[0]:
            best = (rms, beta, slope, icept)
    if best is None:
        return None
    rms, beta, slope, icept = best
    y0, q0 = np.exp(icept), (-1.0 / slope) ** (1.0 / beta)
    err = np.median(np.abs(y0 * np.exp(-(q / q0) ** beta) / y[m] - 1))
    return y0, q0, beta, rms, err, int(m.sum())


def fit_value(params, q):
    y0, q0, beta = params[:3]
    return y0 * np.exp(-(np.asarray(q) / q0) ** beta)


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


def style_percentile(ax):
    style(ax)
    ax.set_xlim(0, 100)
    ax.set_xlabel("Percentile among ranked players", color=TEXT_2,
                  fontsize=10)


def parse_args(argv):
    args, top_pct, ranking = [], 5.0, None
    i = 0
    while i < len(argv):
        if argv[i] == "--fit-top" and i + 1 < len(argv):
            top_pct = float(argv[i + 1])
            i += 2
        elif argv[i] == "--wbf" and i + 1 < len(argv):
            ranking = argv[i + 1].lower()
            i += 2
        else:
            args.append(argv[i])
            i += 1
    return args, top_pct, ranking


def main():
    args, top_pct, ranking = parse_args(sys.argv[1:])
    if not args:
        sys.exit(__doc__)
    if ranking:
        if ranking not in ("open", "mixed", "senior", "women"):
            sys.exit(f"Unknown WBF ranking {ranking}")
        wbf_file = args[0]
        field = "MP"
        source = f"WBF {ranking}"
        out = (args[1] if len(args) > 1 else
               os.path.join(os.path.dirname(os.path.abspath(wbf_file)),
                            "rankings", f"{ranking}_MP_curve.png"))
        values = read_wbf_values(wbf_file, ranking)
    else:
        country_dir = args[0].rstrip("/")
        field = args[1] if len(args) > 1 else "MPcurrent"
        source = os.path.basename(country_dir).capitalize()
        out = (args[2] if len(args) > 2 else
               os.path.join(country_dir, f"{field}_curve.png"))
        values = read_values(country_dir, field)

    xs, ys, n, total, top = curve(values)
    median = ys[len(ys) // 2]
    params = fit_top(xs, ys, top_pct) if top_pct > 0 else None

    if params:
        fig, (lin, log, zoom) = plt.subplots(1, 3, figsize=(16, 4.6),
                                             dpi=150)
    else:
        fig, (lin, log) = plt.subplots(1, 2, figsize=(11, 4.6), dpi=150)
    fig.patch.set_facecolor(SURFACE)

    for ax in (lin, log):
        style_percentile(ax)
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

    title = (f"{source}: {field} by percentile "
             f"({n:,} ranked of {total:,} players, top {top:.2f})")
    if params:
        y0, q0, beta, rms, err, count = params
        formula = f"y = {y0:.1f}% · exp(−(q / {q0:.4f})^{beta:.3f})"
        span = 2 * top_pct
        q = np.array([100.0 - x for x in xs])
        m = q <= span
        style(zoom)
        zoom.plot(q[m], np.array(ys)[m], color=SERIES, linewidth=2,
                  solid_capstyle="round", label=field)
        qq = np.linspace(span / 2000, span, 600)
        zoom.plot(qq, fit_value(params, qq), color=FIT, linewidth=2,
                  linestyle="--", label=f"fit on the top {top_pct:g}%")
        zoom.axvline(top_pct, color=TEXT_2, linewidth=0.8)
        zoom.set_xlim(0, span)
        zoom.set_yscale("log")
        zoom.set_xlabel("Top q% of ranked players", color=TEXT_2,
                        fontsize=10)
        zoom.set_title(f"Top {span:g}%, log scale", color=TEXT, fontsize=11,
                       loc="left")
        zoom.legend(frameon=False, fontsize=9, labelcolor=TEXT)
        title += f";  top {top_pct:g}% fit: {formula}"

    fig.suptitle(title, color=TEXT, fontsize=12, x=0.01, ha="left")
    fig.tight_layout()
    fig.savefig(out, facecolor=SURFACE)
    print(f"{out}: {n} ranked of {total}, top {top}, median {median:.2f}%")
    if params:
        print(f"Top {top_pct:g}% ({count} players): {formula}, "
              f"q = top percent; in {field}: "
              f"{y0 * top / 100:.1f} · exp(−(q / {q0:.4f})^{beta:.3f}); "
              f"rms log {rms:.3f}, median error {100 * err:.1f}%")


if __name__ == "__main__":
    main()
