# SoundAlike — project context for Claude Code

SoundAlike is our CSC 212 (Data Structures and Abstractions, URI, Fall 2026) final project.
You pick a song, and the program finds the songs that sound most similar to it, optionally in a
different language (e.g., "Korean songs that sound like this English song").

Team: Daniel Linde and Kevin Chen (2 people).
Repo: github.com/danielLinde12/SoundALike

## The core idea

- Each song is described by numeric audio features (e.g., energy, danceability, valence,
  acousticness, tempo, loudness), each scaled to 0–1.
- Each song is a point in d-dimensional space (~6 features). Similar songs = closest points
  (Euclidean distance).
- We implement a **k-d tree** ourselves in C++ to find the k nearest songs quickly.
- **Baseline:** brute force — compute the distance to every song and keep the k closest.
- **Problem framing (approved by our TA):** we are not competing with Spotify's AI/server-farm
  recommendations, which return approximate results. Our goal is finding the *exact* most similar
  songs quickly on one ordinary laptop. The k-d tree must always return exactly the same songs as
  brute force.

## Language feature

- Dataset: Kaggle "Spotify Tracks Dataset (Updated Every Week)" by gauthamvijayaraj, ~60k tracks
  with audio features and a `language` column (English, Hindi, Tamil, Telugu, Malayalam, Korean).
- Language is a label, not a feature, so it does NOT go into the k-d tree's coordinates.
- Design: build **one k-d tree per language**. To find Korean songs similar to an English song,
  search the Korean tree using the English song's feature vector.

## Hard requirements from the assignment (do not violate)

- The core data structure (k-d tree) and the brute-force baseline must be **written by us in C++**.
  Do not use a library k-d tree, nearest-neighbor library, or similar in the core.
- Other languages/libraries are fine for everything around the core: data cleaning (Python),
  plotting, and the interface (likely Python, e.g. Streamlit, calling our C++ program).
- **Tests** must check the structure's correctness on its own (hand-checkable small cases, plus
  randomized tests comparing k-d tree results to brute force).
- **Benchmarks** with plots of time vs. input size (like Lab 1):
  - Experiment 1: search time and number of distance calculations vs. number of songs.
  - Experiment 2: fixed number of songs, number of features varied from 2 to 10, to show where
    the k-d tree stops helping.
- We must be able to **explain every line** at the showcase. Prefer clear, readable,
  well-commented code over clever code. When writing code, briefly explain how it works and why.
- The commit history is graded per person: make small, frequent commits with clear messages.
- The final report (REPORT.md) needs an **AI usage** section: where AI was used, what it got
  wrong, and what we fixed or rejected. Log notable AI help in `AI_USAGE.md` as we go.
  When review or a test finds a mistake in AI-written code, add a row to the **Mistake tally**
  in `AI_USAGE.md` and update its running totals.

## Repository layout

```
src/          C++ source (Song struct, CSV loader, brute force, k-d tree)
tests/        Correctness tests
benchmarks/   Timing experiments (C++) and plotting scripts (Python)
data/         Cleaning script and cleaned dataset (songs.csv)
interface/    Streamlit app that runs ./soundalike and shows the results
docs/         Team workflow and interface spec
```

Build and test with the Makefile: `make test`, `make benchmark`, `make soundalike`.

Use C++17.

## Roles

- **Daniel:** k-d tree (build, search, tests), Song struct and CSV loader, brute-force baseline,
  benchmarks and plots, per-language index and `soundalike` program, finishing the interface.
- **Kevin:** data cleaning script and dataset, first version of the interface.
- **Both:** design decisions, report, showcase.

## Stretch goals (not done)

Genre filter, 2D song map (PCA computed in Python, for display only), and a ball tree to compare
against the k-d tree with many features.

## Interface

See `docs/INTERFACE_SPEC.md` for the plan: a C++ `soundalike` program (Daniel) prints JSON,
and a Python + Streamlit app in `interface/` (Kevin) displays it.
