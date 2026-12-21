# AI usage log

Notes on where we used AI tools, what they got wrong, and what we changed or rejected.
This feeds the "AI usage" section of REPORT.md.

| Date | Who | Tool | What it helped with | What we checked / changed |
|------|-----|------|---------------------|---------------------------|
| 2026-11-05 | Daniel | Claude Code | Drafted the CSV format (`data/README.md`), a sample CSV, and the `Song` struct (`src/song.h`). | Kevin confirmed the column names and format against the real Kaggle file when he ran the cleaning script on it (2026-11-29). |
| 2026-11-05 | Daniel | Claude Code | Wrote the CSV loader (`src/csv_loader.*`) and its tests. | Its first version had a bug: the 0–1 range check (`value < 0 \|\| value > 1`) let `"nan"` through, because comparisons with NaN are always false. Caught in review and changed to `!(value >= 0 && value <= 1)`. |
| 2026-11-05 | Daniel | Claude Code | Wrote brute-force k-nearest search (`src/brute_force.*`) and hand-checkable tests. | Ties are broken by smaller index so brute force and the k-d tree have one exact answer to compare. We kept the rule: it turned out to matter, since 1,450 real songs share identical features with another song. |
| 2026-11-08 | Kevin | Claude (chat) | Wrote the data cleaning script (`data/clean_data.py`): keeps the columns from `data/README.md`, drops missing/duplicate/bad rows, keeps the six languages, and min-max scales the six features to 0–1. | Its first draft guessed the output format before reading `data/README.md` (wrong column names, no language column), so it was rewritten to match the spec. The script was first tested only on made-up data; the real Kaggle column names are now confirmed by running it against the downloaded CSV. |
| 2026-11-29 | Kevin | Copilot | Updated the cleaner to normalize language capitalization, drop Kaggle's `-1` unavailable-feature values, and cap each feature at its 1st–99th percentile before scaling; generated `data/songs.csv` from the real Kaggle CSV. | Verified the expected columns against the real file, checked that all six supported languages were retained, and ran focused checks for lowercase language values, `-1` sentinels, and percentile capping. |
| 2026-12-14 | Kevin | Copilot | Started `interface/app.py` with song and artist search, language and k controls, C++ executable/subprocess handling, sample JSON fallback, and a closest-match table. | Checked the interface against `docs/INTERFACE_SPEC.md` and `interface/sample_result.json`; kept all similarity math in C++ and used pandas only for searching/displaying catalog rows. |
| 2026-11-18 | Daniel | Claude (chat) | Wrote the k-d tree build (`src/kd_tree.cpp`), nearest-song search, and `tests/test_kd_tree.cpp`. | Checked the tests by breaking the code on purpose (wrong median, swapped search sides, no skipping, `<` instead of `<=`). The `<` change was not caught at first; see mistake #6. |
| 2026-12-02 | Daniel | Claude (chat) | Wrote the `Makefile`, `benchmarks/benchmark.cpp` (Experiments 1 and 2), and `benchmarks/plot.py`. | The benchmark checks every k-d tree answer against brute force and stops if they ever disagree. Plots were viewed for overlapping labels before committing. |
| 2026-12-03 | Daniel | Claude (chat) | Wrote `src/song_index.*` (one k-d tree per language), `src/main.cpp` (the `soundalike` program that prints JSON), and `tests/test_song_index.cpp`. | Every search also runs brute force and throws if they disagree; 245 real-data searches in the tests and 693 program runs all matched. The program's top 10 for Blinding Lights → Korean matched the sample file computed separately in Python. |
| 2026-12-14 | Daniel | Claude (chat) | Finished `interface/app.py`: speed panel, "why they matched" feature chart, results kept in `st.session_state`, clear error when `soundalike` isn't built, small fixes. | Ran the interface end to end with Streamlit's test runner (search, language, slider, picking a match, Tamil text, program missing). Rejected an AI change that averaged repeated identical searches; see mistake #9. |

## Mistake tally

Every mistake an AI tool made that we caught, so the report can say how often AI was wrong and how.
Add a row whenever review, a test, or a teammate finds one. "Found by" is how we noticed it.

**Kinds of mistakes:** Bug (code did the wrong thing) · Wrong assumption (guessed something it
should have checked) · Missing case (didn't handle an input) · Design (worked, but a poor choice)

| # | Date | Where | Kind | What the AI got wrong | Found by | Fix |
|---|------|-------|------|------------------------|----------|-----|
| 1 | 2026-11-05 | `src/csv_loader.cpp` | Bug | The 0-1 range check (`value < 0 \|\| value > 1`) let `"nan"` through, because comparisons with NaN are always false. | Code review | Changed to `!(value >= 0 && value <= 1)`. |
| 2 | 2026-11-08 | `data/clean_data.py` | Wrong assumption | First draft invented its own output format (wrong column names, no language column) instead of reading `data/README.md`. | Kevin, reading the output | Rewritten to match the spec. |
| 3 | 2026-11-08 | `data/clean_data.py` | Wrong assumption | Raw Kaggle column names were guessed (`ALIASES`) instead of checked against the real file. | Kevin | Ran the cleaner on the Kaggle CSV; the expected columns were present. |
| 4 | 2026-11-12 | `data/clean_data.py` | Missing case | Language filter was case-sensitive, so a song labeled `english` was silently dropped. | Review test with a fake raw file | Normalize capitalization with `.str.title()` before filtering. |
| 5 | 2026-11-12 | `data/clean_data.py` | Design | Plain min-max scaling lets one outlier squash a feature: a single -40 dB song pushed every other song's loudness into 0.79-1.0. | Kevin flagged it; review test confirmed it | Cap every feature at its 1st–99th percentile before min-max scaling. |
| 6 | 2026-11-18 | `tests/test_kd_tree.cpp` | Missing case | The first search tests had no tie exactly on a split line, so changing the skip test from `<=` to `<` (which breaks brute-force tie matching) still passed. Also drew the tree with `\` at line ends, which C++ treats as continuing the comment. | Breaking the code on purpose (mutation testing) | Added `testTieAcrossSplit`; moved the drawing into a `/* */` comment. |
| 7 | 2026-12-14 | `interface/app.py` | Design | When the C++ program wasn't built, the interface silently showed the sample's Blinding Lights → Korean results for *any* song and language, with no warning. | Running the interface without `./soundalike` | Show an error telling the user to run `make soundalike`. |
| 8 | 2026-12-14 | `interface/app.py` | Missing case | Results only existed on the run where the button was clicked; Streamlit reruns the whole script on every interaction, so moving the slider made the table vanish. | Running the interface and moving the slider | Save results in `st.session_state`. |
| 9 | 2026-12-14 | `src/song_index.cpp` | Design | To steady the demo's timings, the AI repeated the *same* search 25 times and averaged. That keeps one path of the tree in the fastest memory and inflated the speedup to about 26x, versus 6.6x in the benchmarks. | Comparing against the benchmark results | Reverted. The interface shows one search's real time, says times vary, and points to the benchmark averages. |

**Running totals** (update when adding rows): 9 mistakes. Bug 1 · Wrong assumption 2 · Missing case 3 · Design 3. Still open: 0.
