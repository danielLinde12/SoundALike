# Interface spec

The plan for SoundAlike's interface: what it does, how it talks to the C++ code, and
who builds what. **AI tools: read this file and `CLAUDE.md` before writing interface code.**

## The split

The k-d tree and brute-force search must stay in our own C++ (assignment rule). So:

| Part | Language | Owner | What it does |
| --- | --- | --- | --- |
| `soundalike` program (`src/main.cpp`) | C++ | Daniel | Takes one song and a language, runs the k-d tree AND brute force, prints JSON |
| Interface (`interface/app.py`) | Python + Streamlit | Kevin | Lets a user find a song, calls `soundalike`, shows the results |

The interface does **no** similarity math. It only finds songs by name (to get a
`track_id`), runs the C++ program, and displays the JSON it prints.

## How the interface calls the C++ program

Built with `make soundalike`, run from the repo root:

```
./soundalike <track_id> [--language <Language|All>] [--k <number>]
```

- `track_id`: the chosen song's ID from `data/songs.csv`.
- `--language`: search only songs in this language (`English`, `Hindi`, `Tamil`,
  `Telugu`, `Malayalam`, `Korean`), or `All` (default). Each language has its own k-d tree.
- `--k`: how many similar songs to return (default 10).
- The chosen song itself is never included in its own results.

In Python:

```python
import json, subprocess
out = subprocess.run(["./soundalike", track_id, "--language", language, "--k", str(k)],
                     capture_output=True, text=True)
data = json.loads(out.stdout)
if out.returncode != 0:
    show_error(data["error"])
```

## The JSON it prints

`interface/sample_result.json` is a real example (Blinding Lights → Korean songs), made from
`data/songs.csv`. **Build the interface against that file first**, before `soundalike` exists.
Only the timing and distance-count numbers in the sample are placeholders.

```
{
  "query":    { "track_id", "name", "artist", "language", "features": { 6 values, 0-1 } },
  "language": "Korean" or "All",
  "k":        10,
  "results":  [ { same fields as query, plus "distance" }, ... ]   // closest first
  "songs_searched": number of songs in the searched language,
  "timing_ms":          { "kd_tree": ms, "brute_force": ms },
  "distances_computed": { "kd_tree": n,  "brute_force": n }
}
```

On an error (unknown track_id, unknown language), it exits with code 1 and prints
`{ "error": "message" }`.

Features (all scaled 0-1): `danceability, energy, valence, acousticness, tempo, loudness`.
`distance` is plain Euclidean distance over those 6 features (smaller = more similar).

## What the interface must do (in priority order)

1. **Find a song:** a search box that matches song or artist names in `data/songs.csv`
   (read it with pandas) and lets the user pick one result. Show name, artist, language.
2. **Choose a language** to search in (`All` + the six languages) and **k** (5-20).
3. **Show the similar songs:** a table with rank, name, artist, language, distance.
4. **Show why they matched:** a bar chart comparing the 6 features of the chosen song
   with one selected result, side by side.
5. **Show the speed:** k-d tree time vs brute-force time, and distances computed by each
   ("checked 212 of 5,385 songs"). This is the point of the project, so make it visible.

Stretch (only if 1-5 work): a 2D map of songs, a "random song" button.

## Rules

- Keep it simple and readable: one file (`interface/app.py`) is fine. We must be able to
  explain every line at the showcase.
- Run with `streamlit run interface/app.py` from the repo root. Add needed packages to
  `interface/requirements.txt`.
- Work on a branch (e.g. `interface`), small commits, pull request when it works.
- Log AI help in `AI_USAGE.md`; add anything the AI got wrong to the Mistake tally.
- Add good demo ideas to `docs/SHOWCASE_NOTES.md`.

## Timeline

- **By Sun Dec 6:** Daniel finishes `soundalike`. Kevin has steps 1-3 working with the sample JSON.
- **By Wed Dec 9:** the interface calls the real `soundalike`; steps 4-5 done.
- **By Sun Dec 13:** polished, merged, and practiced for the Dec 18 showcase.
