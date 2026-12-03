# Build everything from the repo root:
#   make          build the tests and the benchmark
#   make test     build and run every test
#   make benchmark && ./benchmark    run the timing experiments
#   make clean    delete the built programs

CXX ?= c++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Isrc

SRC = src/csv_loader.cpp src/brute_force.cpp src/kd_tree.cpp
TESTS = test_loader test_brute_force test_kd_tree

all: $(TESTS) benchmark

test_%: tests/test_%.cpp $(SRC) src/*.h
	$(CXX) $(CXXFLAGS) $< $(SRC) -o $@

benchmark: benchmarks/benchmark.cpp $(SRC) src/*.h
	$(CXX) $(CXXFLAGS) $< $(SRC) -o $@

test: $(TESTS)
	./test_loader && ./test_brute_force && ./test_kd_tree

clean:
	rm -f $(TESTS) benchmark

.PHONY: all test clean
