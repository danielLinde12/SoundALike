import copy
import json
import subprocess
from pathlib import Path

import pandas as pd
import streamlit as st


REPO_ROOT = Path(__file__).resolve().parents[1]
SONGS_PATH = REPO_ROOT / "data" / "songs.csv"
SAMPLE_PATH = REPO_ROOT / "interface" / "sample_result.json"
LANGUAGES = ["All", "English", "Hindi", "Tamil", "Telugu", "Malayalam", "Korean"]
FEATURE_COLUMNS = [
    "danceability",
    "energy",
    "valence",
    "acousticness",
    "tempo",
    "loudness",
]


@st.cache_data
def load_songs():
    """Load the cleaned song catalog from the data CSV."""
    return pd.read_csv(SONGS_PATH)


@st.cache_data
def load_sample_result():
    """Load demo C++ output until the executable is built or available."""
    with SAMPLE_PATH.open("r", encoding="utf-8") as file:
        return json.load(file)


def selected_features(song):
    """Read the six numeric features for the selected CSV row."""
    return {feature: float(song[feature]) for feature in FEATURE_COLUMNS}


def run_soundalike(track_id, language, k):
    """Run the C++ program, or use sample JSON while it is unavailable."""
    executable = REPO_ROOT / "soundalike"
    if (REPO_ROOT / "soundalike.exe").exists():
        executable = REPO_ROOT / "soundalike.exe"

    if executable.exists():
        out = subprocess.run(
            [
                str(executable),
                track_id,
                "--language",
                language,
                "--k",
                str(k),
            ],
            cwd=REPO_ROOT,
            capture_output=True,
            text=True,
        )
        data = json.loads(out.stdout)
        if out.returncode != 0:
            return None, data.get("error", "SoundAlike returned an error.")
        return data, None

    # The sample is real C++ output for Blinding Lights. Until the executable
    # exists, it lets us test the rest of the interface without changing C++.
    data = copy.deepcopy(load_sample_result())
    songs = load_songs()
    selected = songs.loc[songs["track_id"] == track_id]
    if not selected.empty:
        row = selected.iloc[0]
        data["query"] = {
            "track_id": str(row["track_id"]),
            "name": str(row["track_name"]),
            "artist": str(row["artist_name"]),
            "language": str(row["language"]),
            "features": selected_features(row),
        }
    data["language"] = language
    data["k"] = k
    data["results"] = data["results"][:k]
    return data, None


st.set_page_config(page_title="SoundAlike", page_icon=":musical_note:", layout="wide")
st.title("SoundAlike")
st.write("Find songs that have similar audio features.")

songs = load_songs()

search_text = st.text_input("Search for a song or artist")

if search_text.strip():
    search = search_text.strip().lower()
    matches = songs[
        songs["track_name"].fillna("").str.lower().str.contains(search, regex=False)
        | songs["artist_name"].fillna("").str.lower().str.contains(search, regex=False)
    ].head(30)

    if matches.empty:
        st.info("No matching songs found.")
        selected_track_id = None
    else:
        match_labels = [
            f"{row['track_name']} - {row['artist_name']} ({row['language']})"
            for _, row in matches.iterrows()
        ]
        selected_label = st.selectbox("Choose a song", match_labels)
        selected_index = match_labels.index(selected_label)
        selected_row = matches.iloc[selected_index]
        selected_track_id = str(selected_row["track_id"])

        st.caption(
            f"{selected_row['track_name']} by {selected_row['artist_name']} "
            f"- {selected_row['language']}"
        )
else:
    st.caption("Start typing a song title or artist name.")
    selected_track_id = None

language = st.selectbox("Language to search", LANGUAGES, index=0)
k = st.slider("Number of similar songs", min_value=5, max_value=20, value=10)

find_clicked = st.button(
    "Find similar songs",
    type="primary",
    disabled=selected_track_id is None,
)

if find_clicked:
    data, error = run_soundalike(selected_track_id, language, k)
    if error:
        st.error(error)
    else:
        st.subheader("Closest matches")
        table_rows = []
        for rank, song in enumerate(data["results"], start=1):
            table_rows.append(
                {
                    "Rank": rank,
                    "Name": song["name"],
                    "Artist": song["artist"],
                    "Language": song["language"],
                    "Distance": round(song["distance"], 4),
                }
            )

        if table_rows:
            st.dataframe(
                pd.DataFrame(table_rows),
                hide_index=True,
                use_container_width=True,
            )
            st.caption(
                f'Searched {data["songs_searched"]} songs for '
                f'{data["query"]["name"]} by {data["query"]["artist"]}.'
            )
        else:
            st.info("No similar songs were returned.")
