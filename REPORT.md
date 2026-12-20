# SoundAlike: Finding Similar Songs with a k-d Tree

CSC 212 Final Project, Fall 2026

## 1. Project overview

**Team members**

- Daniel Linde — daniel.linde@uri.edu
- Kevin Chen — kevin.chen5@uri.edu

**TA or instructor consultation**

TA Gyanko Yussif, on October 26, 2026 (over Zoom), before we submitted the proposal.

**GitHub repository**

https://github.com/danielLinde12/SoundALike (build and run instructions are in `README.md`)

## 2. Problem

SoundAlike answers one question: _given a song you like, which songs sound most like it?_
You pick a song, optionally choose a language, and it returns the most similar songs,
for example the Korean songs that sound most like an English song.

Music services answer this with AI models running on large server farms, and they usually
accept approximate answers ("close enough") in exchange for speed. We are not competing with
that. Our question is narrower: **how can one ordinary laptop find the _exact_ most similar
songs, quickly?** This matters whenever there is no server to rely on, such as an app
running offline on a personal music library.

**For whom:** anyone exploring music across languages, and as a case study in when a
spatial data structure beats checking everything.

### Data

We use the Kaggle "Spotify Tracks Dataset" (gauthamvijayaraj), which lists audio features
and a language for each track. Our cleaning script (`data/clean_data.py`) keeps six features
(danceability, energy, valence, acousticness, tempo, loudness), drops missing, invalid
(`-1`) and duplicate rows, caps each feature at its 1st and 99th percentile so one extreme
song can't squash the scale, and scales every feature to 0–1. The result is **34,561 songs**:
English 14,596 · Tamil 10,125 · Korean 5,385 · Hindi 3,917 · Telugu 298 · Malayalam 240.

Each song becomes a point in 6-dimensional space, and two songs are similar when their
points are close (Euclidean distance). Finding similar songs is therefore a
**k-nearest-neighbor search**.

**The obvious approach** (our baseline) is brute force: measure the distance to every song
and keep the k closest. It is always correct, but every search costs n distance calculations.

## 3. Design

### The k-d tree

A k-d tree is a binary search tree for points with several coordinates. Each node holds one
song and splits the remaining songs on **one feature**: smaller-or-equal values go left,
larger-or-equal go right. The feature cycles with depth: danceability at the root, energy one
level down, and so on, wrapping around after the sixth.

Unlike a BST, whose key is always the same number, a k-d tree compares a different coordinate
at each level, which cuts the space into smaller and smaller boxes of similar songs.

**Example** (`testSmall2D` in `tests/test_kd_tree.cpp`): seven songs with two features (x, y).

```
                    (4,1)              depth 0: split on x
                  /       \
            (3,6)           (7,5)      depth 1: split on y
           /     \         /     \
       (2,3)   (1,9)   (6,2)   (5,8)   depth 2: leaves
```

### Key operations

**Build** (`KDTree::build`). At each node, pick the axis (`depth % features`), move the
**median** song on that axis into the middle with `std::nth_element`, make it the node, and
build the left and right halves recursively. Choosing the median keeps the tree perfectly
balanced (seven songs give height 3; 34,561 give height 16). `nth_element` only partly sorts:
everything before the middle is ≤ the median and everything after is ≥, which is exactly
what a split needs, in O(n) instead of a full sort's O(n log n).

**Search** (`KDTree::search`). The search keeps a sorted list of the k best songs so far.
At each node it:

1. measures the distance to that node's song and keeps it if it beats the worst kept song;
2. searches the side of the split the query is on first, where the best matches probably are;
3. searches the other side **only if the split line is closer than the worst kept song.**
   Every song across the line is at least that far away, so otherwise the whole subtree is
   skipped. This skip is the entire speedup.

On the 7-song tree, a search for (6.5, 3) visits (4,1), (7,5) and (6,2), then skips (5,8)
(its split line is 2 away, and 2² = 4 > 1.25) and the whole left subtree (6.25 > 1.25):
**3 of 7 songs checked.**

**Exact answers, including ties.** We compare squared distances (skipping the square root
keeps the same order). When two songs are equally far away, the one listed first wins, in
both brute force and the tree, so results can be compared song by song. This matters: 1,450
real songs share identical features with another song. The skip test uses `<=` rather than
`<`, so a tied song lying exactly on a split line is still checked.

### Around the tree

- **One tree per language** (`src/song_index.*`). Language is a label, not a number, so it
  can't be a coordinate. Instead each language gets its own tree, plus one for all songs.
  To find Korean songs similar to an English song, we search the Korean tree with the English
  song's features. Each group is held by `unique_ptr` so it never moves in memory, because a
  tree keeps a reference to its group's song list.
- **The `soundalike` program** (`src/main.cpp`) takes a song and a language and prints the
  results as JSON, running **both** the k-d tree and brute force on every search and stopping
  with an error if they ever disagree.
- **The interface** (`interface/app.py`, Python + Streamlit) finds songs by name, runs
  `soundalike`, and shows the matches, a feature-by-feature bar chart, and the speed
  comparison. All similarity math stays in our C++.

## 4. Complexity analysis

n = number of songs, d = number of features (6), k = number of results (10).

| Operation                 | k-d tree                                                                                       | Brute force          |
| ------------------------- | ---------------------------------------------------------------------------------------------- | -------------------- |
| Build                     | **O(n log n)**: `nth_element` is O(n) per level, over log n levels                             | none                 |
| Search, average (small d) | about **O(log n)** nodes visited, plus O(k) per kept song                                      | **O(n·d + n log k)** |
| Search, worst case        | **O(n·d)**: every node visited                                                                 | O(n·d + n log k)     |
| Space                     | **O(n)** nodes; our per-language index stores each song twice (its language + All), still O(n) | O(1) extra           |

The tree's average cost depends on how many branches the skip test removes. With few
features most branches are skipped; as d grows, a query's search region touches more split
lines, the skip test fails more often, and the search drifts toward visiting every node.
Roughly, the work grows exponentially with d (the "curse of dimensionality"), which
Experiment 2 measures directly.

Build is fast in practice: **7.0 ms** for all 34,561 songs, paid once when the program starts.

## 5. Evaluation

**Correctness.** `make test` runs four test files: the CSV loader, brute force, the k-d tree
(11 test groups: hand-checked trees, balance, duplicates, ties on a split line, and 1,000
random searches compared with brute force in 2, 6 and 10 dimensions), and the per-language
index (hand-checked cases plus 245 real-data searches across every language). We checked that
the tests catch real bugs by breaking the code on purpose: using the first song instead of the
median failed 14 tests; searching the wrong side first failed 5; and changing `<=` to `<`
in the skip test failed the tie test (after we added it; see the AI usage section).

**Method.** `benchmarks/benchmark.cpp` times 500 searches (k = 10) per data point, using
randomly chosen songs as queries, and checks every answer against brute force. All speedups
below are for **exact** answers. Measured on a 13-inch MacBook Air (Apple M3, 8-core CPU, 16 GB RAM), macOS 26.7, compiled
with Apple clang 21.0 at `-O2`.

### Experiment 1: number of songs (real data, 6 features)

![Search time vs number of songs](benchmarks/results/experiment1_time.png)

| Songs  | k-d tree (µs) | Brute force (µs) | Speedup  | Songs checked by tree |
| ------ | ------------- | ---------------- | -------- | --------------------- |
| 1,000  | 4.9           | 5.2              | 1.05×    | 303 (30%)             |
| 5,000  | 12.0          | 17.2             | 1.4×     | 540 (11%)             |
| 10,000 | 16.5          | 33.5             | 2.0×     | 733 (7%)              |
| 20,000 | 19.4          | 63.7             | 3.3×     | 840 (4%)              |
| 34,561 | 28.2          | 114.6            | **4.1×** | 1,026 (**3%**)        |

Brute force grows in a straight line with the number of songs; the k-d tree grows slowly.
At 1,000 songs there is almost no gain (1.05×): the tree's extra bookkeeping costs about as
much as it saves. The
gap widens with every song added, and at the full dataset the tree checks only 3% of songs.

![Distances computed vs number of songs](benchmarks/results/experiment1_distances.png)

### Experiment 2: number of features (34,561 songs)

![Speedup vs number of features](benchmarks/results/experiment2_speedup.png)

The real data has only six features, so it covers 2–6 (using the first d features); random
uniform data with the same number of songs covers 2–10.

| Features | Speedup (real) | Speedup (random) | Songs checked by tree (random) |
| -------- | -------------- | ---------------- | ------------------------------ |
| 2        | 31.4×          | 33.2×            | 49                             |
| 4        | 12.5×          | 17.4×            | 225                            |
| 6        | 4.7×           | 4.6×             | 1,036                          |
| 8        | n/a            | 1.07×            | 3,544                          |
| 9        | n/a            | **0.66×**        | 7,415                          |
| 10       | n/a            | **0.34×**        | 16,123                         |

The speedup falls with every added feature: at eight features the two are about even, and from
nine features on the tree is **slower than brute force**. Real and random songs follow almost the same line. Six features is still
comfortably in the range where a k-d tree pays off, but adding many more features (or
using a richer description of each song) would call for a different structure, such as a
ball tree, or for approximate search.

### Discussion

- **The tree wins where we need it.** On our real data it returns identical answers about
  4× faster on average while checking only 3% of songs, and the advantage grows with the library.
- **It is not free.** It needs a build step, extra memory for the per-language trees, and
  enough songs to pay off (almost no gain at 1,000).
- **Times are noisy; songs checked are not.** One search takes microseconds, so even averages
  over 500 searches wobble: in our run, brute force measured faster with 8 features than with 7,
  which can't really be true. The number of songs checked depends only on the algorithm and
  gives the same story without the noise, which is why we report both. Repeating the _same_
  query many times is not a fair way to steady the timings: it keeps that path of the tree in
  the fastest memory and inflated the speedup about 4× in our test, so we did not use it.
- **Data quirks.** Telugu and Malayalam have under 300 songs each, so their trees are small.
  Kaggle labels language by artist, so a few songs are labeled by the artist's language
  rather than the song's (a K-pop group's Russian-titled song is labeled Korean).

## 6. AI usage

We used AI tools throughout: Claude (chat and Claude Code) for most of the C++ code, tests,
benchmarks, documentation and planning, and GitHub Copilot and Claude for the data-cleaning
script and the first version of the interface. Every notable use is logged in `AI_USAGE.md`,
with a **mistake tally** of every AI error we caught.

**How we checked AI output:** every k-d tree answer is compared with brute force (in tests,
benchmarks and the live program); we broke the code on purpose to confirm the tests catch
bugs; we ran the interface end to end rather than only reading it; and we looked at every plot.

**What AI got wrong:** we caught **9 mistakes** (Bug 1 · Wrong assumption 2 · Missing case 3 ·
Design 3), all fixed or rejected. Examples by kind:

| Kind             | Example                                                                                                  | How we caught it                                |
| ---------------- | -------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| Bug              | A range check (`value < 0 \|\| value > 1`) let `"nan"` through, since every comparison with NaN is false | Code review                                     |
| Wrong assumption | The cleaning script invented its own output format and guessed the Kaggle column names                   | Reading its output; running it on the real file |
| Missing case     | Language filter was case-sensitive; no test had a tie on a split line, so a tie-breaking bug passed      | A fake test file; breaking the code on purpose  |
| Design           | Plain min-max scaling let one -40 dB song squash every other song's loudness into 0.79–1.0               | Kevin noticed; a test confirmed it              |
| Design           | The first interface silently showed sample results for _any_ song when the C++ program wasn't built      | Running the interface without the program       |
| Missing case     | Interface results vanished on any click, because Streamlit reruns the script                             | Running the interface                           |
| Design           | Averaging repeated identical searches for the demo inflated the speedup about 4×                         | Comparing against the benchmark results         |

**What we fixed or rejected:** all of the above were fixed. We rejected the repeated-search
timing outright, because it would have contradicted our own benchmarks.

**TODO (both of us): a few sentences in our own words on what we learned from using AI, e.g.,
where it saved time, and why "it compiles and the tests pass" wasn't enough.**

**Daniel:** AI was a helpful tutor and mentor for this project, especially with expanding off of ideas that I didn't know were possible. Coming into this project I was new to GitHub and creating any sort of application. Now I feel that I can confidently move around repositories and make changes within my own projects without feeling lost. Any topic that was new for me I made sure to have the AI stop whatever step we were on and do a full debrief until I got the rough concept of it. A good example of this was when I first implemented our data structure (a k-d tree). I had no prior knowledge of how this data structure functions and now I can confidently explain not only how it works for our specific project, but also how it can be helpful for certain data sets and applications. AI is not always perfect, but its mistakes helped me learn. The AI's biggest mistake was suggesting and implementing a timing method that inflated the speedup about 4x. Comparing it against our benchmark results caught this right away, so there was no real setback. The thing that surprised me the most about the AI's mistakes was when it sometimes caught them itself. For example, the AI wrote tests for our k-d tree and then broke the code on purpose to check them. One of those deliberate bugs still passed every test, which showed the tests had missed a tie-breaking case. The AI caught this and added the missing test before we had to step in. The AI didn't do this frequently so each time I went in and checked myself, but the fixes held up when I checked them. What I learned from this was that checking the output the AI gives even when it corrects its past mistakes is still crucial when building applications with AI.

**Kevin**: AI was the most useful to me as a fast way to get a first working version of something I have never built before. I had never written a data-cleaning script or a Streamlit interface, and being able to see a complete version of the code and then reviewing the lines that it created taught me the concepts quickly. One lesson that I learned came from the interface where the first version showed sample results for any song when the C++ program was not built, and results disappeared on every click because Streamlit reruns the script. The problem did not show up in code review and was only found after running the app. From this problem, I learned that AI is great at making a draft, but checking the result is still something that you have to do to ensure the quality of the code.

## 7. Team contributions

|                  | Main work                                                                                                                                                                                                                                                                                |
| ---------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Daniel Linde** | Project setup, GitHub workflow, `Song` struct and CSV loader, brute-force baseline, k-d tree (build, search, tests), benchmarks and plots, per-language index and `soundalike` program, finishing the interface (speed panel, feature chart, bug fixes), reviews of Kevin's work, report |
| **Kevin Chen**   | Data-cleaning script and the cleaned dataset (including the outlier capping and `-1` handling he found), first version of the interface (search, language and k controls, results table, calling `soundalike`)                                                                           |
| **Both**         | Proposal, design decisions, showcase                                                                                                                                                                                                                                                     |

The commit history and pull requests on GitHub show who did what, week by week.
