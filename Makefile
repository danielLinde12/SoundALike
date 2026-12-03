# Build everything from the repo root:
#   make          build the tests and the benchmark
#   make test     build and run every test
#   make benchmark && ./benchmark    run the timing experiments
#   make soundalike                  the program the interface runs
#   make clean    delete the built programs

CXX ?= c++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Isrc

SRC = src/csv_loader.cpp src/brute_force.cpp src/kd_tree.cpp src/song_index.cpp
TESTS = test_loader test_brute_force test_kd_tree test_song_index

all: $(TESTS) benchmark soundalike

test_%: tests/test_%.cpp $(SRC) src/*.h
	$(CXX) $(CXXFLAGS) $< $(SRC) -o $@

benchmark: benchmarks/benchmark.cpp $(SRC) src/*.h
	$(CXX) $(CXXFLAGS) $< $(SRC) -o $@

soundalike: src/main.cpp $(SRC) src/*.h
	$(CXX) $(CXXFLAGS) $< $(SRC) -o $@

test: $(TESTS)
	./test_loader && ./test_brute_force && ./test_kd_tree && ./test_song_index

clean:
	rm -f $(TESTS) benchmark soundalike

.PHONY: all test clean
