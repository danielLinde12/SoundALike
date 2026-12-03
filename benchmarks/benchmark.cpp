// benchmark.cpp
// Times the k-d tree against brute force and writes the results as CSV files
// in benchmarks/results/. benchmarks/plot.py turns them into plots.
//
// Build and run from the repo root:
//   make benchmark
//   ./benchmark
//
// Experiment 1: how search time grows with the number of songs (real data).
// Experiment 2: how the k-d tree's advantage changes with the number of
//               features (2 to 10), with the number of songs held fixed.
//
// Every search is also checked against brute force: the benchmark stops with
// an error if the two ever disagree, so the speedups are for exact answers.

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "brute_force.h"
#include "csv_loader.h"
#include "kd_tree.h"

using Clock = std::chrono::steady_clock;

static const size_t K = 10;             // songs returned per search, like the demo
static const size_t NUM_QUERIES = 500;  // searches averaged per data point
static const unsigned SEED = 2026;      // fixed seed: same results every run

static double millisecondsSince(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

// One row of results.
struct Result {
    size_t songs;
    size_t features;
    double buildMs;             // time to build the tree once
    double treeMsPerSearch;     // average k-d tree search time
    double bruteMsPerSearch;    // average brute-force search time
    double treeDistances;       // average distances computed per k-d tree search
    double bruteDistances;      // always equal to the number of songs
};

// Builds a tree over `songs`, runs the same queries through the tree and
// brute force, checks that the answers match, and returns the averages.
static Result measure(const std::vector<Song>& songs,
                      const std::vector<std::vector<double>>& queries) {
    Result r{};
    r.songs = songs.size();
    r.features = songs[0].features.size();

    auto start = Clock::now();
    KDTree tree(songs);
    r.buildMs = millisecondsSince(start);

    // Run all tree searches, then all brute-force searches, saving answers.
    std::vector<std::vector<Neighbor>> treeAnswers, bruteAnswers;
    size_t totalDistances = 0;

    start = Clock::now();
    for (const auto& q : queries) {
        size_t count = 0;
        treeAnswers.push_back(tree.kNearest(q, K, &count));
        totalDistances += count;
    }
    r.treeMsPerSearch = millisecondsSince(start) / queries.size();

    start = Clock::now();
    for (const auto& q : queries) {
        bruteAnswers.push_back(bruteForceKNearest(songs, q, K));
    }
    r.bruteMsPerSearch = millisecondsSince(start) / queries.size();

    // Exactness check: same songs, same order, every time.
    for (size_t i = 0; i < queries.size(); i++) {
        for (size_t j = 0; j < K; j++) {
            if (treeAnswers[i][j].index != bruteAnswers[i][j].index) {
                throw std::runtime_error("k-d tree and brute force disagree on query " +
                                         std::to_string(i));
            }
        }
    }

    r.treeDistances = (double)totalDistances / queries.size();
    r.bruteDistances = (double)songs.size();
    return r;
}

// Queries are songs picked at random from `songs`, like a user picking a song.
static std::vector<std::vector<double>> pickQueries(const std::vector<Song>& songs,
                                                    std::mt19937& rng) {
    std::uniform_int_distribution<size_t> pick(0, songs.size() - 1);
    std::vector<std::vector<double>> queries;
    for (size_t i = 0; i < NUM_QUERIES; i++) {
        queries.push_back(songs[pick(rng)].features);
    }
    return queries;
}

// n random songs with `dims` features, each uniform in 0-1.
static std::vector<Song> randomSongs(size_t n, size_t dims, std::mt19937& rng) {
    std::uniform_real_distribution<double> value(0.0, 1.0);
    std::vector<Song> songs(n);
    for (Song& s : songs) {
        for (size_t d = 0; d < dims; d++) {
            s.features.push_back(value(rng));
        }
    }
    return songs;
}

static void writeHeader(std::ofstream& out) {
    out << "dataset,songs,features,build_ms,tree_ms_per_search,brute_ms_per_search,"
           "tree_distances,brute_distances,speedup\n";
}

static void writeRow(std::ofstream& out, const std::string& dataset, const Result& r) {
    out << dataset << "," << r.songs << "," << r.features << "," << r.buildMs << ","
        << r.treeMsPerSearch << "," << r.bruteMsPerSearch << "," << r.treeDistances << ","
        << r.bruteDistances << "," << r.bruteMsPerSearch / r.treeMsPerSearch << "\n";
}

static void printRow(const std::string& dataset, const Result& r) {
    std::cout << "  " << dataset << ": " << r.songs << " songs, " << r.features
              << " features | tree " << r.treeMsPerSearch << " ms, brute "
              << r.bruteMsPerSearch << " ms (" << r.bruteMsPerSearch / r.treeMsPerSearch
              << "x) | distances " << r.treeDistances << " vs " << r.bruteDistances << "\n";
}

int main(int argc, char** argv) {
    std::string dataPath = argc > 1 ? argv[1] : "data/songs.csv";
    std::vector<Song> all = loadSongs(dataPath);
    std::cout << "Loaded " << all.size() << " songs from " << dataPath << "\n";

    std::mt19937 rng(SEED);
    // Shuffle once so "the first n songs" is a fair random sample, not just
    // whichever language happens to come first in the file.
    std::shuffle(all.begin(), all.end(), rng);

    // ---- Experiment 1: number of songs (real data, all 6 features) ----
    std::cout << "\nExperiment 1: search time vs. number of songs\n";
    std::ofstream exp1("benchmarks/results/experiment1_songs.csv");
    writeHeader(exp1);
    for (size_t n : {1000, 2000, 5000, 10000, 20000}) {
        std::vector<Song> subset(all.begin(), all.begin() + n);
        Result r = measure(subset, pickQueries(subset, rng));
        writeRow(exp1, "real", r);
        printRow("real", r);
    }
    {
        Result r = measure(all, pickQueries(all, rng));  // the full dataset
        writeRow(exp1, "real", r);
        printRow("real", r);
    }

    // ---- Experiment 2: number of features, songs held fixed ----
    // Real data only has 6 features, so it covers 2-6 (using the first d
    // features). Random data with the same number of songs covers 2-10.
    std::cout << "\nExperiment 2: search time vs. number of features\n";
    std::ofstream exp2("benchmarks/results/experiment2_features.csv");
    writeHeader(exp2);
    for (size_t d = 2; d <= 6; d++) {
        std::vector<Song> trimmed = all;
        for (Song& s : trimmed) {
            s.features.resize(d);
        }
        Result r = measure(trimmed, pickQueries(trimmed, rng));
        writeRow(exp2, "real", r);
        printRow("real", r);
    }
    for (size_t d = 2; d <= 10; d++) {
        std::vector<Song> random = randomSongs(all.size(), d, rng);
        Result r = measure(random, pickQueries(random, rng));
        writeRow(exp2, "random", r);
        printRow("random", r);
    }

    std::cout << "\nAll searches matched brute force. Results written to benchmarks/results/\n";
    return 0;
}
