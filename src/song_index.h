// song_index.h
// Holds every song and one k-d tree per language (plus one for all songs),
// so "find Korean songs that sound like this English song" searches only the
// Korean tree.

#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "brute_force.h"
#include "kd_tree.h"
#include "song.h"

// The result of one search, with everything the interface shows.
struct SearchResult {
    // Closest first. Each index is a position in SongIndex::songs(), and the
    // chosen song itself is never included.
    std::vector<Neighbor> neighbors;
    size_t songsSearched = 0;       // how many songs are in the searched group
    double treeMs = 0;              // k-d tree search time
    double bruteMs = 0;             // brute-force search time (same search)
    size_t treeDistances = 0;       // distances the k-d tree computed
    size_t bruteDistances = 0;      // distances brute force computed (= songsSearched)
};

class SongIndex {
public:
    // Builds one k-d tree per language found in `songs`, plus one named "All".
    explicit SongIndex(std::vector<Song> songs);

    const std::vector<Song>& songs() const { return all_; }

    // Position of the song with this track_id, or throws std::invalid_argument.
    size_t findTrack(const std::string& trackId) const;

    // The language names that can be searched ("All" first, then A-Z).
    std::vector<std::string> languages() const;

    // Finds the k songs in `language` most similar to songs()[songIndex].
    // Runs the k-d tree AND brute force on the same group: the results must
    // match (throws std::logic_error if they don't), and both are timed.
    // Throws std::invalid_argument for an unknown language.
    SearchResult search(size_t songIndex, const std::string& language, size_t k) const;

private:
    // One searchable group: its own copy of its songs, a k-d tree over that
    // copy, and where each of its songs sits in all_.
    // Groups are held by unique_ptr so they never move in memory: the tree
    // keeps a reference to `songs`, which must stay put.
    struct Group {
        std::vector<Song> songs;
        std::vector<size_t> positionInAll;  // songs[i] is all_[positionInAll[i]]
        std::unique_ptr<KDTree> tree;
    };

    std::vector<Song> all_;
    std::map<std::string, std::unique_ptr<Group>> groups_;  // by language name
};
