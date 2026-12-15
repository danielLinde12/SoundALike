"""
app.py - the SoundAlike interface (Python + Streamlit).

Lets a user find a song, pick a language, and see the most similar songs.
All similarity math happens in our C++ program `./soundalike` (the k-d tree);
this file only finds songs by name, runs that program, and shows its JSON.
See docs/INTERFACE_SPEC.md.

Run from the repo root:
    make soundalike
    streamlit run interface/app.py
"""

import json
import subprocess
from pathlib import Path

import pandas as pd
import streamlit as st

REPO_ROOT = Path(__file__).resolve().parents[1]
SONGS_PATH = REPO_ROOT / "data" / "songs.csv"
LANGUAGES = ["All", "English", "Hindi", "Tamil", "Telugu", "Malayalam", "Korean"]
FEATURES = ["danceability", "energy", "valence", "acousticness", "tempo", "loudness"]
CHOSEN_COLOR = "#257de0"  # blue: the song the user picked
MATCH_COLOR = "#f47230"   # orange: the result it's compared with


@st.cache_data
def load_songs():
    """Load the cleaned song catalog (only used to search by name)."""
    return pd.read_csv(SONGS_PATH)


def find_executable():
    """Path to the built soundalike program, or None if it hasn't been built."""
    for name in ["soundalike", "soundalike.exe"]:
        path = REPO_ROOT / name
        if path.exists():
            return path
    return None


def run_soundalike(track_id, language, k):
    """Run the C++ program. Returns (data, None) on success or (None, error message)."""
    executable = find_executable()
    if executable is None:
        return None, "The search program isn't built yet. Run `make soundalike` in the repo folder, then try again."

    out = subprocess.run(
        [str(executable), track_id, "--language", language, "--k", str(k)],
        cwd=REPO_ROOT, capture_output=True, text=True,
    )
    try:
        data = json.loads(out.stdout)
    except json.JSONDecodeError:
        # The program crashed or printed something that isn't JSON.
        return None, f"soundalike did not return a result. {out.stderr.strip()}"
    if out.returncode != 0:
        return None, data.get("error", "soundalike returned an error.")
    return data, None


def microseconds(ms):
    """Searches take well under a millisecond, so show microseconds (µs)."""
    return f"{ms * 1000:,.0f} µs"


# ---------------------------------------------------------------------------
# Page: choose a song
# ---------------------------------------------------------------------------
st.set_page_config(page_title="SoundAlike", page_icon=":musical_note:", layout="wide")
st.title("SoundAlike")
st.write("Pick a song and find the songs that sound most like it, in any language.")

songs = load_songs()
selected_track_id = None

search_text = st.text_input("Search for a song or artist")
if search_text.strip():
    search = search_text.strip().lower()
    matches = songs[
        songs["track_name"].fillna("").str.lower().str.contains(search, regex=False)
        | songs["artist_name"].fillna("").str.lower().str.contains(search, regex=False)
    ].head(30)

    if matches.empty:
        st.info("No matching songs found.")
    else:
        # The selectbox holds row positions; format_func turns them into labels.
        position = st.selectbox(
            "Choose a song",
            range(len(matches)),
            format_func=lambda i: (f"{matches.iloc[i]['track_name']} - "
                                   f"{matches.iloc[i]['artist_name']} ({matches.iloc[i]['language']})"),
        )
        selected_track_id = str(matches.iloc[position]["track_id"])
else:
    st.caption("Start typing a song title or artist name.")

col1, col2 = st.columns(2)
language = col1.selectbox("Language to search", LANGUAGES)
k = col2.slider("Number of similar songs", min_value=5, max_value=20, value=10)

if st.button("Find similar songs", type="primary", disabled=selected_track_id is None):
    data, error = run_soundalike(selected_track_id, language, k)
    # Streamlit reruns this whole file on every click, so the result is saved
    # in session_state; otherwise it would vanish as soon as anything changes.
    st.session_state["result"] = data
    st.session_state["error"] = error

if st.session_state.get("error"):
    st.error(st.session_state["error"])

data = st.session_state.get("result")
if data is None:
    st.stop()  # nothing searched yet: the rest of the page needs a result

query = data["query"]
results = data["results"]

st.divider()
st.subheader(f'Songs like "{query["name"]}" by {query["artist"]}')
st.caption(f'Searched {data["language"]} songs ({data["songs_searched"]:,} of them).')

if not results:
    st.info("No other songs in that language to compare with.")
    st.stop()

# ---------------------------------------------------------------------------
# Speed: the point of the project
# ---------------------------------------------------------------------------
tree_ms = data["timing_ms"]["kd_tree"]
brute_ms = data["timing_ms"]["brute_force"]
tree_checked = data["distances_computed"]["kd_tree"]
brute_checked = data["distances_computed"]["brute_force"]

m1, m2, m3 = st.columns(3)
m1.metric("k-d tree search", microseconds(tree_ms))
m2.metric("Brute-force search", microseconds(brute_ms))
m3.metric("Songs checked by the tree", f"{tree_checked / brute_checked:.0%}")
st.caption(
    f"The k-d tree checked {tree_checked:,} of {brute_checked:,} songs "
    f"({tree_checked / brute_checked:.0%}); brute force checks every one. "
    "Both found exactly the same songs. Times are for this one search and vary from run "
    "to run; the benchmark plots in benchmarks/results/ show averages over 500 searches."
)

# ---------------------------------------------------------------------------
# Results table
# ---------------------------------------------------------------------------
table = pd.DataFrame([
    {"Rank": rank, "Name": s["name"], "Artist": s["artist"],
     "Language": s["language"], "Distance": round(s["distance"], 4)}
    for rank, s in enumerate(results, start=1)
])
st.dataframe(table, hide_index=True, width="stretch")
st.caption("Distance is how far apart the two songs' features are: smaller means more alike.")

# ---------------------------------------------------------------------------
# Why they matched: features side by side
# ---------------------------------------------------------------------------
st.subheader("Why they matched")
pick = st.selectbox(
    "Compare with",
    range(len(results)),
    format_func=lambda i: f"#{i + 1}: {results[i]['name']} - {results[i]['artist']}",
)
match = results[pick]
chart = pd.DataFrame({
    "Chosen song": [query["features"][f] for f in FEATURES],
    "Match": [match["features"][f] for f in FEATURES],
}, index=FEATURES)
st.bar_chart(chart, stack=False, color=[CHOSEN_COLOR, MATCH_COLOR], y_label="Value (0 to 1)")
st.caption(f'Blue: "{query["name"]}". Orange: "{match["name"]}". '
           "Every feature is scaled from 0 to 1.")
