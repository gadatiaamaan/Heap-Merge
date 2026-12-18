CXX ?= g++
CXXFLAGS ?= -O2
override CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion

.PHONY: all run test sanitize leakcheck clean

all: heap_merge

heap_merge: main.cpp SkewHeap.h
	$(CXX) $(CXXFLAGS) main.cpp -o $@

test_skew_heap: tests/test_skew_heap.cpp SkewHeap.h
	$(CXX) $(CXXFLAGS) tests/test_skew_heap.cpp -o $@

run: heap_merge
	./heap_merge

test: test_skew_heap
	./test_skew_heap

# Runs the tests with checks for memory errors and undefined behavior
sanitize:
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined -fno-sanitize-recover=all tests/test_skew_heap.cpp -o test_sanitize
	./test_sanitize

# Needs Valgrind, which is available on Linux
leakcheck: test_skew_heap
	valgrind --leak-check=full --error-exitcode=1 ./test_skew_heap

clean:
	rm -f heap_merge test_skew_heap test_sanitize
