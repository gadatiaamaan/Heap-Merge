# Heap Merge at a Glance

**A priority queue that can absorb another one in a handful of steps, even when each holds a million items. Written from scratch in C++17.**

---

## In plain terms

A priority queue is a waiting line where the most urgent item always goes first, like patients in an emergency room. Computers use them to schedule tasks, plan routes, and handle events in order.

Now imagine that one emergency room closes, and its patients move to another. With the usual design, the whole line has to be sorted out again. With this one, the two lines combine almost at once: in one test, merging two queues of a million numbers took 21 comparisons instead of 3.7 million.

The program lets you:

- **Build two heaps** and draw them.
- **Merge them** and see how the trees combine.
- **Count the work** with the `compare` command.

## For engineers

A templated **skew heap** in a single **C++17** header.

- **Fast merging:** push, pop, and merge all take O(log n) amortized steps.
- **Simple by design:** one merge function does all the work, and nodes store no balancing information.
- **Safe at any depth:** merging and cleanup use loops instead of recursion, so a tree a million levels deep can't overflow the stack.
- **Flexible:** takes any comparison, and works with types that can only be moved, such as `std::unique_ptr`.
- **Tested:** four heaps go through 50,000 random changes and merges, compared with `std::multiset`.

---

## A two-minute tour

Start it with `make run`, then try these in order:

| Enter | What it shows |
|---|---|
| `sample` | Two heaps, with the smallest value at the root of each |
| `merge` | Both combined into one tree |
| `pop` | The smallest number, removed from the top |
| `drain` | Everything else, in order |
| `compare 1000000` | How little work a merge takes, next to the usual kind of heap |

---

## Questions and answers

**When does fast merging matter?**
When separate queues have to be combined, such as moving the tasks of a failed server to another one. Some graph algorithms also merge heaps again and again.

**Why swap the two sides at every step?**
A merge always goes down the right side. Swapping moves the path it just used to the left, so the next merge takes a different one. No single operation is guaranteed to be fast, but a slow one always leaves the tree in better shape, so the average stays low.

**What was the hardest problem?**
Depth. If values arrive in order, the tree can become one long chain. Simply deleting the first node then deletes the next one inside it, and so on, until the program runs out of stack space. The heap instead rearranges the tree as it goes and deletes one node at a time, with no extra memory.

**Why rebuild it?**
The first version merged correctly, but only worked on two lists fixed in the code, and printed the result out of order. Copying a heap crashed the program, and so did a million values in descending order.

**What are its limits?**
It uses more memory than an array, because each value needs two pointers. A single operation can be slow, so it doesn't suit systems that need every step to be fast. It isn't safe to change from several threads at once.

---

## Key facts

| | |
|---|---|
| **Stack** | C++17 and Make, with no other dependencies |
| **Data structure** | Skew heap, a self-adjusting mergeable heap |
| **Speed** | O(log n) amortized to push, pop, or merge |
| **Tests** | 17 checks, including a million values in order: `make test` |
| **Setup** | One command: `make run` |

## Links

- **Source code:** [github.com/gadatiaamaan/Heap-Merge](https://github.com/gadatiaamaan/Heap-Merge)
- **Run it, and use the heap in your own code:** [README.md](../README.md)
