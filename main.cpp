#include "SkewHeap.h"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {

using Heap = SkewHeap<long long>;

constexpr std::size_t kMaxShown = 100;  // Larger heaps aren't drawn
constexpr long long kMaxCompared = 1000000;

void showHelp() {
    std::cout << "  a 4 19 8       add numbers to heap A\n"
              << "  b 6 14 7       add numbers to heap B\n"
              << "  merge          move everything from B into A\n"
              << "  pop            remove the smallest number from A\n"
              << "  drain          remove every number from A, smallest first\n"
              << "  show           draw both heaps\n"
              << "  sample         start again with two sample heaps\n"
              << "  compare 1000   merge two heaps of 1000 and count the steps\n"
              << "  clear          empty both heaps\n"
              << "  help           show this list\n"
              << "  quit           stop\n";
}

void show(const std::string& name, const Heap& heap) {
    std::cout << "Heap " << name << ": " << heap.size() << (heap.size() == 1 ? " number\n" : " numbers\n");
    if (heap.size() <= kMaxShown) {
        heap.print(std::cout);
    }
}

// Reads the rest of the line as whole numbers. Explains the problem and returns
// nothing if there are none, or if any of them isn't a whole number.
std::vector<long long> readNumbers(std::istringstream& words, const std::string& example) {
    std::vector<long long> numbers;
    std::string word;
    while (words >> word) {
        long long number = 0;
        const char* const end = word.data() + word.size();
        const auto [stop, error] = std::from_chars(word.data(), end, number);
        if (error == std::errc::result_out_of_range) {
            std::cout << word << " is too large.\n";
            return {};
        }
        if (error != std::errc() || stop != end) {
            std::cout << word << " isn't a whole number.\n";
            return {};
        }
        numbers.push_back(number);
    }
    if (numbers.empty()) {
        std::cout << "Please enter it like this: " << example << "\n";
    }
    return numbers;
}

void add(Heap& heap, const std::vector<long long>& numbers) {
    for (const long long number : numbers) {
        heap.push(number);
    }
    if (!numbers.empty()) {
        std::cout << "Size: " << heap.size() << ", smallest: " << heap.top() << "\n";
    }
}

void drain(Heap& heap) {
    if (heap.isEmpty()) {
        std::cout << "Heap A is empty.\n";
        return;
    }
    std::cout << heap.pop();
    while (!heap.isEmpty()) {
        std::cout << " " << heap.pop();
    }
    std::cout << "\n";
}

struct CountingLess {
    std::size_t* count;
    bool operator()(long long left, long long right) const {
        ++*count;
        return left < right;
    }
};

// Merges two heaps of random numbers, and does the same with the usual kind of
// heap, which is stored in an array and has to be rebuilt
void compare(long long size, std::mt19937_64& random) {
    if (size < 1 || size > kMaxCompared) {
        std::cout << "Please choose from 1 to " << kMaxCompared << ".\n";
        return;
    }
    std::size_t count = 0;
    const CountingLess less{&count};
    SkewHeap<long long, CountingLess> first(less);
    SkewHeap<long long, CountingLess> second(less);
    std::vector<long long> array;
    std::uniform_int_distribution<long long> number(0, 10 * size);
    for (long long i = 0; i < size; ++i) {
        for (auto* const heap : {&first, &second}) {
            const long long value = number(random);
            heap->push(value);
            array.push_back(value);
        }
    }

    count = 0;
    first.merge(std::move(second));
    std::cout << "Skew heap:   " << count << " comparisons\n";
    count = 0;
    std::make_heap(array.begin(), array.end(), less);
    std::cout << "Array heap:  " << count << " comparisons\n";
}

}  // namespace

int main() {
    std::cout << "Heaps that merge quickly\n";
    showHelp();

    Heap a;
    Heap b;
    std::mt19937_64 random(std::random_device{}());
    std::string line;
    while (std::cout << "\n> " << std::flush && std::getline(std::cin, line)) {
        std::istringstream words(line);
        std::string command;
        words >> command;

        if (command == "quit") {
            return 0;
        } else if (command == "a") {
            add(a, readNumbers(words, "a 4 19 8"));
        } else if (command == "b") {
            add(b, readNumbers(words, "b 6 14 7"));
        } else if (command == "merge") {
            a.merge(std::move(b));
            show("A", a);
        } else if (command == "pop") {
            if (a.isEmpty()) {
                std::cout << "Heap A is empty.\n";
            } else {
                std::cout << a.pop() << "\n";
            }
        } else if (command == "drain") {
            drain(a);
        } else if (command == "show") {
            show("A", a);
            show("B", b);
        } else if (command == "sample") {
            a.clear();
            b.clear();
            for (const long long number : {4, 19, 8, 27, 20, 12, 43, 15, 25}) {
                a.push(number);
            }
            for (const long long number : {6, 8, 7, 14}) {
                b.push(number);
            }
            show("A", a);
            show("B", b);
        } else if (command == "compare") {
            const std::vector<long long> sizes = readNumbers(words, "compare 1000");
            if (!sizes.empty()) {
                compare(sizes[0], random);
            }
        } else if (command == "clear") {
            a.clear();
            b.clear();
            std::cout << "Both heaps are empty.\n";
        } else if (command == "help") {
            showHelp();
        } else if (!command.empty()) {
            std::cout << "Unknown command: " << command << ". Enter help to see the list.\n";
        }
    }
    std::cout << "\n";
    return 0;
}
