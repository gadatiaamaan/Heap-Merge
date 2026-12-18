# Heap Merge

[![CI](https://github.com/gadatiaamaan/Heap-Merge/actions/workflows/ci.yml/badge.svg)](https://github.com/gadatiaamaan/Heap-Merge/actions/workflows/ci.yml)

A priority queue in C++17 that can be merged with another one almost instantly. It's a skew heap, a self-adjusting binary tree, with a small program to explore it and no dependencies.

**The short version:** the [Overview](docs/OVERVIEW.md) covers what it does and how it's built, in two minutes.

```
> a 5 1 9
Size: 3, smallest: 1

> b 4 2
Size: 2, smallest: 2

> merge
Heap A: 5 numbers
┌── 9
1
│   ┌── 4
└── 2
    └── 5

> drain
1 2 4 5 9
```

The tree is drawn on its side, with the smallest value on the left.

## Run it

You need `make` and a C++17 compiler.

```sh
make run        # build and start the program
make test       # run the tests
make sanitize   # run the tests with memory and undefined behavior checks
make leakcheck  # run the tests under Valgrind (Linux)
```

Enter `sample` to load two heaps, or `help` to see every command.

## Use the heap

`SkewHeap.h` is all you need.

```cpp
#include "SkewHeap.h"

SkewHeap<int> a;
SkewHeap<int> b;
a.push(5);
b.push(2);

a.merge(std::move(b));  // b is now empty
a.pop();                // 2
a.top();                // 5
```

Use `SkewHeap<int, std::greater<int>>` to keep the largest value on top.

## Why not `std::priority_queue`?

The usual heap is stored in an array. It's fast, but merging two of them means rebuilding the whole array. A skew heap only follows one path down each tree. Enter `compare 1000000` to count the comparisons for yourself. One run gave:

| Merging two heaps of | Skew heap | Array heap |
| --- | --- | --- |
| 1,000 random numbers | 17 | 3,730 |
| 1,000,000 random numbers | 21 | 3,762,843 |

When nothing needs merging, the array heap is the better choice, because it uses less memory.

## How it works

Everything is a merge. Adding a value merges a heap that holds only that value. Removing the top merges its two sides.

To merge, walk down the right side of both trees, always taking the smaller value next. At each step, swap the left and right sides of the node. Without the swap, the right side would keep getting longer. With it, each operation takes O(log n) steps on average over any series of them.

## Files

| File | Contents |
| --- | --- |
| `SkewHeap.h` | The heap |
| `main.cpp` | The program for exploring it |
| `tests/test_skew_heap.cpp` | The tests |
