# SoundAlike

Pick a song, and SoundAlike finds the songs that sound most similar to it.

This is our final project for CSC 212 (Data Structures and Abstractions) at the University of Rhode Island, Fall 2026.

**Team:** Daniel Linde, Kevin Chen

## What it does

Each song in our dataset is described by a few numbers, like energy, danceability, tempo, and how happy it sounds. We treat every song as a point in space, so songs that are close together sound alike.

To find the closest songs quickly, we built a **k-d tree** in C++. We compare it against a brute-force search that checks every song, and measure how much faster the tree is as the library grows.

## Project status

🚧 In progress. Planned milestones:

- [x] Choose and clean the song dataset
- [x] Brute-force search (baseline)
- [x] k-d tree: build and nearest-song search
- [x] Tests comparing the k-d tree to brute force
- [x] Benchmarks and plots
- [x] Interface for searching songs

## Repository layout

```
src/          C++ source code (k-d tree, brute-force search)
tests/        Correctness tests
benchmarks/   Timing experiments and plotting scripts
data/         Song dataset (see "Data" below)
```

## How to build and run

Requirements: a C++17 compiler (`g++` or `clang++`), `make`, and Python 3 with
`pandas` and `matplotlib` (only for data cleaning and plots).

From the repo root:

```
make test                    # build and run every correctness test
make benchmark && ./benchmark   # time the k-d tree vs brute force (about 2 seconds)
python3 benchmarks/plot.py   # turn the results into plots in benchmarks/results/
make soundalike              # the search program the interface runs
./soundalike <track_id> --language Korean --k 10
```

To run the interface, use a Python virtual environment (newer Macs refuse
system-wide `pip install`):

```
python3 -m venv .venv                       # once
source .venv/bin/activate                   # each new terminal
pip install -r interface/requirements.txt   # once
make soundalike
streamlit run interface/app.py
```

The cleaned dataset `data/songs.csv` is already in the repo. To rebuild it from the raw
Kaggle file: `python3 data/clean_data.py path/to/raw.csv data/songs.csv`.

## Example

**Search from the command line.** Which Korean songs sound most like *Blinding Lights*?

```
./soundalike 04948IGlqY1vSh7AHbueiQ --language Korean --k 3
```

Output (shortened: each song also lists its six feature values):

```
{
  "query": {"name": "Blinding Lights", "artist": "The Weeknd", "language": "English"},
  "language": "Korean",
  "results": [
    {"name": "Like That", "artist": "ATEEZ", "language": "Korean", "distance": 0.0658},
    {"name": "I GOT YOU (Instrumental)", "artist": "TWICE", "language": "Korean", "distance": 0.0941},
    {"name": "I GOT YOU (Original) (Instrumental)", "artist": "TWICE", "language": "Korean", "distance": 0.0941}
  ],
  "songs_searched": 5385,
  "distances_computed": {"kd_tree": 298, "brute_force": 5385}
}
```

The k-d tree checked 298 of 5,385 Korean songs; brute force checks all of
them, and both return the same three songs. The full output also includes `timing_ms` for
both searches (well under a millisecond each; it varies by machine).

**Or use the interface** (`streamlit run interface/app.py`): search "Blinding Lights", pick
Korean, and click **Find similar songs** to see the matches, a feature-by-feature comparison,
and the speed of both searches.

## Data

We use the Kaggle dataset **"Spotify Tracks Dataset (Updated every week)"** by gauthamvijayaraj,
which lists audio features and a language for each track. The cleaned version used by everything
in this repo is `data/songs.csv` (34,561 songs, six features scaled to 0-1); `data/README.md`
describes its format and `data/clean_data.py` rebuilds it from the raw Kaggle file.

## Report

Our full report, including design, analysis, and benchmark results, is in [REPORT.md](REPORT.md).
