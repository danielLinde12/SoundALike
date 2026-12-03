// test_song_index.cpp
// Checks per-language search on data/sample_songs.csv (6 hand-made songs:
// t001-t003 English, t004-t005 Korean, t006 Hindi). Distances below are
// squared and worked out by hand from the CSV.
//
// Build and run from the repo root:
//   make test_song_index && ./test_song_index

#include <iostream>
#include <stdexcept>
#include <string>

#include "csv_loader.h"
#include "song_index.h"

static int failures = 0;

static void check(bool condition, const std::string& description) {
    if (!condition) {
        std::cout << "FAIL: " << description << "\n";
        failures++;
    }
}

// Track IDs of a result, in order, e.g. "t005,t006".
static std::string ids(const SongIndex& index, const SearchResult& r) {
    std::string out;
    for (const Neighbor& n : r.neighbors) {
        out += (out.empty() ? "" : ",") + index.songs()[n.index].id;
    }
    return out;
}

int main() {
    SongIndex index(loadSongs("data/sample_songs.csv"));
    size_t morningRun = index.findTrack("t001");  // English

    // Languages: "All" first, then A-Z.
    auto langs = index.languages();
    check(langs.size() == 4 && langs[0] == "All" && langs[1] == "English" &&
              langs[2] == "Hindi" && langs[3] == "Korean",
          "languages are All, English, Hindi, Korean");

    // Across languages: from t001, Korean t005 is 0.0225 away, t004 is 2.035.
    SearchResult korean = index.search(morningRun, "Korean", 1);
    check(ids(index, korean) == "t005", "closest Korean song to t001 is t005");
    check(korean.songsSearched == 2, "Korean group has 2 songs");

    // Same language: the chosen song must not appear in its own results.
    SearchResult english = index.search(morningRun, "English", 2);
    check(ids(index, english) == "t002,t003", "English results skip t001 itself");

    // All songs: t005 (0.0225), then t006 (0.385), then t002 (0.4325).
    SearchResult all = index.search(morningRun, "All", 3);
    check(ids(index, all) == "t005,t006,t002", "All: t005, t006, t002 in order");
    check(all.songsSearched == 6 && all.bruteDistances == 6, "All searches 6 songs");

    // A language with only the chosen song in it: nothing else to return.
    SearchResult hindi = index.search(index.findTrack("t006"), "Hindi", 5);
    check(hindi.neighbors.empty(), "only song in its language returns nothing");

    // Asking for more songs than exist returns what there is.
    check(index.search(morningRun, "All", 50).neighbors.size() == 5,
          "k bigger than the group returns the other 5 songs");

    // Errors.
    bool threw = false;
    try { index.search(morningRun, "Klingon", 1); } catch (const std::invalid_argument&) { threw = true; }
    check(threw, "unknown language throws");
    threw = false;
    try { index.findTrack("nope"); } catch (const std::invalid_argument&) { threw = true; }
    check(threw, "unknown track_id throws");

    // On the real dataset, every language's tree must agree with brute force.
    // (search() throws if they ever disagree.)
    SongIndex real(loadSongs("data/songs.csv"));
    size_t checked = 0;
    try {
        for (const std::string& lang : real.languages()) {
            for (size_t i = 0; i < real.songs().size(); i += 997) {  // ~35 songs each
                real.search(i, lang, 10);
                checked++;
            }
        }
    } catch (const std::exception& e) {
        check(false, std::string("real data search failed: ") + e.what());
    }
    check(checked == real.languages().size() * ((real.songs().size() + 996) / 997),
          "all real-data searches ran");

    if (failures == 0) {
        std::cout << "All song index tests passed (" << checked << " real searches matched brute force).\n";
        return 0;
    }
    std::cout << failures << " test(s) failed.\n";
    return 1;
}
