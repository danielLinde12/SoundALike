#!/usr/bin/env python3
"""
plot.py - turn the benchmark CSVs into plots for the report and showcase.

Run from the repo root, after ./benchmark:
    python3 benchmarks/plot.py

Reads  benchmarks/results/experiment1_songs.csv and experiment2_features.csv
Writes benchmarks/results/*.png
"""

import csv
import matplotlib

matplotlib.use("Agg")  # write files only; no window needed
import matplotlib.pyplot as plt

RESULTS = "benchmarks/results/"

# Colors: one per method, used the same way in every plot.
TREE = "#257de0"    # blue   - k-d tree
BRUTE = "#f47230"   # orange - brute force
RANDOM = "#00b894"  # aqua   - random data (Experiment 2)
INK = "#191919"     # main text
QUIET = "#666666"   # axis labels, notes
GRID = "#e7e7e7"
AXIS = "#c2c2c2"

plt.rcParams.update({
    "font.size": 11,
    "axes.edgecolor": AXIS,
    "axes.labelcolor": QUIET,
    "axes.titlecolor": INK,
    "axes.titlesize": 13,
    "axes.titleweight": "bold",
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.color": GRID,
    "grid.linewidth": 0.8,
    "xtick.color": QUIET,
    "ytick.color": QUIET,
    "legend.frameon": False,
    "lines.linewidth": 2,
    "lines.markersize": 7,
})


def read(name):
    with open(RESULTS + name, newline="") as f:
        return list(csv.DictReader(f))


def column(rows, key):
    return [float(r[key]) for r in rows]


def label_end(ax, x, y, text, color):
    """Write a series name just right of its last point (a direct label)."""
    ax.annotate(text, (x[-1], y[-1]), xytext=(8, 0), textcoords="offset points",
                va="center", color=INK, fontsize=11,
                bbox=dict(boxstyle="round,pad=0.15", fc="white", ec="none"))


def save(fig, name):
    fig.tight_layout()
    fig.savefig(RESULTS + name, dpi=200)
    plt.close(fig)
    print("wrote", RESULTS + name)


# ---------------------------------------------------------------------------
# Experiment 1: number of songs
# ---------------------------------------------------------------------------
exp1 = read("experiment1_songs.csv")
songs = column(exp1, "songs")
thousands = [n / 1000 for n in songs]

# 1a. Search time
fig, ax = plt.subplots(figsize=(7.5, 4.5))
brute_ms = [v * 1000 for v in column(exp1, "brute_ms_per_search")]  # ms -> microseconds
tree_ms = [v * 1000 for v in column(exp1, "tree_ms_per_search")]
ax.plot(thousands, brute_ms, "o-", color=BRUTE, label="Brute force")
ax.plot(thousands, tree_ms, "o-", color=TREE, label="k-d tree")
label_end(ax, thousands, brute_ms, "Brute force", BRUTE)
label_end(ax, thousands, tree_ms, "k-d tree", TREE)
speedup = brute_ms[-1] / tree_ms[-1]
ax.set_title(f"At {songs[-1]:,.0f} songs, the k-d tree searches {speedup:.1f}x faster", loc="left")
ax.set_xlabel("Number of songs (thousands)")
ax.set_ylabel("Time per search (microseconds)")
ax.set_ylim(bottom=0)
ax.set_xlim(0, thousands[-1] * 1.18)
ax.legend(loc="upper left")
save(fig, "experiment1_time.png")

# 1b. Distances computed (no timing noise)
fig, ax = plt.subplots(figsize=(7.5, 4.5))
brute_d = column(exp1, "brute_distances")
tree_d = column(exp1, "tree_distances")
ax.plot(thousands, brute_d, "o-", color=BRUTE, label="Brute force")
ax.plot(thousands, tree_d, "o-", color=TREE, label="k-d tree")
label_end(ax, thousands, brute_d, "Brute force", BRUTE)
label_end(ax, thousands, tree_d, f"k-d tree ({tree_d[-1]:,.0f})", TREE)
ax.set_title(f"The k-d tree checks {tree_d[-1] / brute_d[-1]:.0%} of songs per search", loc="left")
ax.set_xlabel("Number of songs (thousands)")
ax.set_ylabel("Distances computed per search")
ax.set_ylim(bottom=0)
ax.set_xlim(0, thousands[-1] * 1.28)
ax.yaxis.set_major_formatter(matplotlib.ticker.StrMethodFormatter("{x:,.0f}"))
ax.legend(loc="upper left")
save(fig, "experiment1_distances.png")

# ---------------------------------------------------------------------------
# Experiment 2: number of features
# ---------------------------------------------------------------------------
exp2 = read("experiment2_features.csv")
real = [r for r in exp2 if r["dataset"] == "real"]
rand = [r for r in exp2 if r["dataset"] == "random"]

fig, ax = plt.subplots(figsize=(7.5, 4.5))
ax.axhline(1, color=QUIET, linewidth=1, linestyle="--")
ax.annotate("Same speed as brute force", (2, 1), xytext=(0, -14), textcoords="offset points",
            color=QUIET, fontsize=10)
rx, ry = column(rand, "features"), column(rand, "speedup")
ex, ey = column(real, "features"), column(real, "speedup")
ax.plot(rx, ry, "o-", color=RANDOM, label="Random songs")
ax.plot(ex, ey, "o-", color=TREE, label="Real songs (6 features max)")
label_end(ax, rx, ry, "Random songs", RANDOM)
label_end(ax, ex, ey, "Real songs", TREE)
ax.set_yscale("log")
ax.set_yticks([0.5, 1, 2, 5, 10, 20, 50])
ax.yaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:g}x"))
ax.minorticks_off()
ax.set_xticks(range(2, 11))
ax.set_xlim(1.6, 11.8)
n = int(float(rand[0]["songs"]))
ax.set_title("The k-d tree's advantage shrinks with each added feature", loc="left")
ax.set_xlabel(f"Number of features ({n:,} songs)")
ax.set_ylabel("Speedup over brute force (log scale)")
ax.legend(loc="upper right")
save(fig, "experiment2_speedup.png")
