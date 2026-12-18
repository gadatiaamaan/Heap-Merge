#include "../SkewHeap.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

int failures = 0;

void check(bool passed, const std::string& name) {
    std::cout << (passed ? "pass  " : "FAIL  ") << name << "\n";
    failures += passed ? 0 : 1;
}

template <typename T, typename Less>
std::vector<T> drain(SkewHeap<T, Less>& heap) {
    std::vector<T> values;
    while (!heap.isEmpty()) {
        values.push_back(heap.pop());
    }
    return values;
}

SkewHeap<int> heapOf(const std::vector<int>& values) {
    SkewHeap<int> heap;
    for (const int value : values) {
        heap.push(value);
    }
    return heap;
}

void testBasics() {
    SkewHeap<int> heap;
    check(heap.isEmpty() && heap.isValid(), "starts empty");
    heap.push(5);
    heap.push(3);
    heap.push(8);
    check(heap.top() == 3 && heap.size() == 3, "the smallest value is on top");
    check(drain(heap) == std::vector<int>({3, 5, 8}) && heap.isEmpty(), "values come out in order");
    int errors = 0;
    try {
        heap.top();
    } catch (const std::out_of_range&) {
        ++errors;
    }
    try {
        heap.pop();
    } catch (const std::out_of_range&) {
        ++errors;
    }
    check(errors == 2, "an empty heap has no top value");
}

void testMerging() {
    SkewHeap<int> a = heapOf({4, 19, 8, 27, 20, 12, 43, 15, 25});
    SkewHeap<int> b = heapOf({6, 8, 7, 14});
    a.merge(std::move(b));
    check(a.isValid() && a.size() == 13, "merges two heaps");
    check(b.isEmpty() && b.isValid(), "the other heap is empty afterwards");
    b.push(1);
    check(b.top() == 1 && a.top() == 4, "the other heap can be used again");
    check(drain(a) == std::vector<int>({4, 6, 7, 8, 8, 12, 14, 15, 19, 20, 25, 27, 43}), "keeps every value, including repeats");

    SkewHeap<int> c = heapOf({2, 1});
    c.merge(SkewHeap<int>());
    SkewHeap<int> d;
    d.merge(std::move(c));
    check(d.isValid() && d.size() == 2, "merges with an empty heap");
    d.merge(std::move(d));
    check(d.isValid() && drain(d) == std::vector<int>({1, 2}), "merging a heap with itself changes nothing");
}

// Random changes to four heaps, comparing each with std::multiset
void testRandomChanges() {
    std::mt19937 random(42);
    std::array<SkewHeap<int>, 4> heaps;
    std::array<std::multiset<int>, 4> expected;
    bool passed = true;
    for (int i = 0; i < 50000 && passed; ++i) {
        const std::size_t h = random() % 4;
        const std::size_t other = random() % 4;
        const unsigned action = random() % 100;
        if (action < 55) {
            const int value = static_cast<int>(random() % 1000);
            heaps[h].push(value);
            expected[h].insert(value);
        } else if (action < 98) {
            if (!expected[h].empty()) {
                passed = heaps[h].pop() == *expected[h].begin();
                expected[h].erase(expected[h].begin());
            }
        } else if (h != other) {
            heaps[h].merge(std::move(heaps[other]));
            expected[h].merge(expected[other]);
        }
        for (const std::size_t changed : {h, other}) {
            passed = passed && heaps[changed].isValid() && heaps[changed].size() == expected[changed].size();
        }
    }
    for (std::size_t h = 0; h < 4; ++h) {
        passed = passed && drain(heaps[h]) == std::vector<int>(expected[h].begin(), expected[h].end());
    }
    check(passed, "agrees with std::multiset through 50,000 random changes and merges");
}

// Values that arrive in order make the tree as deep as it can be
void testDeepTrees() {
    const int count = 1000000;
    bool passed = true;
    for (const bool ascending : {true, false}) {
        SkewHeap<int> heap;
        for (int i = 0; i < count; ++i) {
            heap.push(ascending ? i : -i);
        }
        passed = passed && heap.isValid() && heap.pop() == (ascending ? 0 : 1 - count);
        heap.clear();
        passed = passed && heap.isEmpty() && heap.isValid();
    }
    check(passed, "handles a million values in order");
}

void testSpeed() {
    const std::size_t count = 100000;
    std::size_t comparisons = 0;
    const auto less = [&comparisons](int left, int right) {
        ++comparisons;
        return left < right;
    };
    std::mt19937 random(7);
    bool passed = true;
    for (const bool shuffled : {true, false}) {
        SkewHeap<int, std::function<bool(int, int)>> heap(less);
        comparisons = 0;
        for (std::size_t i = 0; i < count; ++i) {
            heap.push(shuffled ? static_cast<int>(random() % 1000000) : static_cast<int>(i));
        }
        while (!heap.isEmpty()) {
            heap.pop();
        }
        // The proven limit for a skew heap is about 3 log2(n) steps for each operation
        const double limit = 2.0 * static_cast<double>(count) * 3.0 * std::log2(static_cast<double>(count));
        passed = passed && static_cast<double>(comparisons) < limit;
    }
    check(passed, "stays within the expected number of comparisons");
}

void testOtherTypes() {
    SkewHeap<int, std::greater<int>> largest;
    for (const int value : {3, 9, 5}) {
        largest.push(value);
    }
    check(drain(largest) == std::vector<int>({9, 5, 3}), "can put the largest value on top");

    const auto less = [](const std::unique_ptr<int>& left, const std::unique_ptr<int>& right) { return *left < *right; };
    SkewHeap<std::unique_ptr<int>, decltype(less)> pointers(less);
    pointers.push(std::make_unique<int>(2));
    pointers.push(std::make_unique<int>(1));
    check(*pointers.pop() == 1, "works with values that can't be copied");

    SkewHeap<std::string> words;
    words.push("pear");
    words.push("fig");
    SkewHeap<std::string> moved = std::move(words);
    words = SkewHeap<std::string>();
    words.push("plum");
    check(moved.size() == 2 && moved.top() == "fig" && words.top() == "plum", "can be moved, and works with text");
}

void testPrinting() {
    std::ostringstream out;
    heapOf({1, 2, 3}).print(out);
    check(out.str() == "┌── 2\n1\n└── 3\n", "draws the tree");
}

}  // namespace

int main() {
    testBasics();
    testMerging();
    testRandomChanges();
    testDeepTrees();
    testSpeed();
    testOtherTypes();
    testPrinting();
    std::cout << (failures == 0 ? "\nAll tests passed\n" : "\nSome tests failed\n");
    return failures == 0 ? 0 : 1;
}
