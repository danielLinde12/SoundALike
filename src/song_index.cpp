// song_index.cpp
// See song_index.h.

#include "song_index.h"

#include <algorithm>
#include <chrono>
#include <stdexcept>

SongIndex::SongIndex(std::vector<Song> songs) : all_(std::move(songs)) {
    // Sort every song into its language's group, and into "All".
    for (size_t i = 0; i < all_.size(); i++) {
        for (const std::string& name : {all_[i].language, std::string("All")}) {
            std::unique_ptr<Group>& group = groups_[name];
            if (!group) {
                group = std::make_unique<Group>();
            }
            group->songs.push_back(all_[i]);
            group->positionInAll.push_back(i);
        }
    }
    // Build each tree only after its group's song list is complete, so the
    // list never grows (and moves) under the tree.
    for (auto& entry : groups_) {
        Group& group = *entry.second;
        group.tree = std::make_unique<KDTree>(group.songs);
    }
}

size_t SongIndex::findTrack(const std::string& trackId) const {
    for (size_t i = 0; i < all_.size(); i++) {
        if (all_[i].id == trackId) {
            return i;
        }
    }
    throw std::invalid_argument("no song with track_id " + trackId);
}

std::vector<std::string> SongIndex::languages() const {
    std::vector<std::string> names = {"All"};
    for (const auto& entry : groups_) {  // std::map keeps names sorted A-Z
        if (entry.first != "All") {
            names.push_back(entry.first);
        }
    }
    return names;
}

// Turns group positions into positions in all_, drops the chosen song, and
// keeps at most k results.
static std::vector<Neighbor> toAllPositions(const std::vector<Neighbor>& found,
                                            const std::vector<size_t>& positionInAll,
                                            size_t songIndex, size_t k) {
    std::vector<Neighbor> result;
    for (const Neighbor& n : found) {
        size_t inAll = positionInAll[n.index];
        if (inAll != songIndex && result.size() < k) {
            result.push_back({inAll, n.squaredDistance});
        }
    }
    return result;
}

SearchResult SongIndex::search(size_t songIndex, const std::string& language, size_t k) const {
    auto found = groups_.find(language);
    if (found == groups_.end()) {
        throw std::invalid_argument("unknown language: " + language);
    }
    if (songIndex >= all_.size()) {
        throw std::invalid_argument("song index out of range");
    }
    const Group& group = *found->second;
    const std::vector<double>& query = all_[songIndex].features;

    // Ask for one extra song: if the chosen song is in this group, it finds
    // itself (distance 0), and we drop it below.
    size_t ask = k + 1;
    using Clock = std::chrono::steady_clock;

    SearchResult r;
    r.songsSearched = group.songs.size();

    auto start = Clock::now();
    std::vector<Neighbor> fromTree = group.tree->kNearest(query, ask, &r.treeDistances);
    r.treeMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();

    start = Clock::now();
    std::vector<Neighbor> fromBrute = bruteForceKNearest(group.songs, query, ask);
    r.bruteMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    r.bruteDistances = group.songs.size();

    // The whole project rests on these being identical.
    if (fromTree.size() != fromBrute.size()) {
        throw std::logic_error("k-d tree and brute force returned different counts");
    }
    for (size_t i = 0; i < fromTree.size(); i++) {
        if (fromTree[i].index != fromBrute[i].index) {
            throw std::logic_error("k-d tree and brute force disagree");
        }
    }

    r.neighbors = toAllPositions(fromTree, group.positionInAll, songIndex, k);
    return r;
}
