// main.cpp
// The soundalike program: the bridge between our C++ search and the Python
// interface. It finds the songs most similar to one chosen song and prints the
// answer as JSON (format: docs/INTERFACE_SPEC.md, example:
// interface/sample_result.json).
//
// Build and run from the repo root:
//   make soundalike
//   ./soundalike <track_id> [--language <Language|All>] [--k <number>] [--data <csv>]
//
// On an error it prints {"error": "..."} and exits with code 1.

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "csv_loader.h"
#include "song_index.h"

// ---------------------------------------------------------------------------
// JSON helpers
// ---------------------------------------------------------------------------

// Puts text in quotes for JSON. Quotes and backslashes inside the text get a
// backslash in front, and control characters (like a tab) become \u00XX.
// Everything else, including Korean or Hindi letters, is copied as-is: JSON
// allows UTF-8 text.
static std::string quote(const std::string& text) {
    std::string out = "\"";
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += (char)c;
        } else if (c < 0x20) {
            const char* hex = "0123456789abcdef";
            out += "\\u00";
            out += hex[c >> 4];
            out += hex[c & 0xF];
        } else {
            out += (char)c;
        }
    }
    return out + "\"";
}

// A number with up to `digits` decimal places, e.g. 0.123456 -> "0.1235".
static std::string number(double value, int digits) {
    std::ostringstream out;
    out.setf(std::ios::fixed);
    out.precision(digits);
    out << value;
    std::string s = out.str();
    // Trim trailing zeros ("0.5000" -> "0.5") to keep the output readable.
    if (s.find('.') != std::string::npos) {
        s.erase(s.find_last_not_of('0') + 1);
        if (s.back() == '.') {
            s.pop_back();
        }
    }
    return s;
}

// The names of the feature columns (every column after "language").
static std::vector<std::string> featureNames(const std::string& csvPath) {
    std::ifstream file(csvPath);
    std::string header;
    std::getline(file, header);
    std::vector<std::string> columns = splitCsvLine(header);
    return std::vector<std::string>(columns.begin() + 4, columns.end());
}

// One song as a JSON object. `distance` < 0 means "don't include it".
static std::string songJson(const Song& song, const std::vector<std::string>& names,
                            double distance) {
    std::string out = "{\"track_id\": " + quote(song.id) + ", \"name\": " + quote(song.name) +
                      ", \"artist\": " + quote(song.artist) +
                      ", \"language\": " + quote(song.language) + ", \"features\": {";
    for (size_t i = 0; i < names.size(); i++) {
        out += (i ? ", " : "") + quote(names[i]) + ": " + number(song.features[i], 4);
    }
    out += "}";
    if (distance >= 0) {
        out += ", \"distance\": " + number(distance, 4);
    }
    return out + "}";
}

static int fail(const std::string& message) {
    std::cout << "{\"error\": " << quote(message) << "}\n";
    return 1;
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main(int argc, char** argv) {
    // Read the arguments.
    std::string trackId, language = "All", dataPath = "data/songs.csv";
    long k = 10;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        bool hasValue = i + 1 < argc;
        if (arg == "--language" && hasValue) {
            language = argv[++i];
        } else if (arg == "--k" && hasValue) {
            try {
                k = std::stol(argv[++i]);
            } catch (const std::exception&) {
                return fail("--k must be a whole number");
            }
        } else if (arg == "--data" && hasValue) {
            dataPath = argv[++i];
        } else if (arg.rfind("--", 0) == 0) {
            return fail("unknown or incomplete option: " + arg);
        } else if (trackId.empty()) {
            trackId = arg;
        } else {
            return fail("only one track_id is allowed");
        }
    }
    if (trackId.empty()) {
        return fail("usage: soundalike <track_id> [--language <Language|All>] [--k <number>]");
    }
    if (k < 1 || k > 100) {
        return fail("--k must be between 1 and 100");
    }

    try {
        SongIndex index(loadSongs(dataPath));
        std::vector<std::string> names = featureNames(dataPath);
        size_t chosen = index.findTrack(trackId);
        SearchResult r = index.search(chosen, language, (size_t)k);

        // Print the JSON, one field per line like interface/sample_result.json.
        std::cout << "{\n";
        std::cout << "  \"query\": " << songJson(index.songs()[chosen], names, -1) << ",\n";
        std::cout << "  \"language\": " << quote(language) << ",\n";
        std::cout << "  \"k\": " << k << ",\n";
        std::cout << "  \"results\": [";
        for (size_t i = 0; i < r.neighbors.size(); i++) {
            const Neighbor& n = r.neighbors[i];
            std::cout << (i ? ",\n    " : "\n    ")
                      << songJson(index.songs()[n.index], names, std::sqrt(n.squaredDistance));
        }
        std::cout << (r.neighbors.empty() ? "],\n" : "\n  ],\n");
        std::cout << "  \"songs_searched\": " << r.songsSearched << ",\n";
        std::cout << "  \"timing_ms\": {\"kd_tree\": " << number(r.treeMs, 4)
                  << ", \"brute_force\": " << number(r.bruteMs, 4) << "},\n";
        std::cout << "  \"distances_computed\": {\"kd_tree\": " << r.treeDistances
                  << ", \"brute_force\": " << r.bruteDistances << "}\n";
        std::cout << "}\n";
    } catch (const std::exception& e) {
        return fail(e.what());
    }
    return 0;
}
