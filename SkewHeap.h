#ifndef SKEW_HEAP_H
#define SKEW_HEAP_H

#include <cstddef>
#include <functional>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// A priority queue that can be merged with another one quickly. The smallest
// value is always on top, or the first one according to Less.
//
// It's a binary tree where no value is smaller than its parent. Everything is
// done with a merge: adding a value merges a heap of one, and removing the top
// merges its two sides. Each takes O(log n) steps on average over any series of
// operations (amortized), although a single one can take longer.
//
// Nothing here is recursive apart from print, because the tree can be as deep
// as the number of values.
template <typename T, typename Less = std::less<T>>
class SkewHeap {
public:
    explicit SkewHeap(Less less = Less()) : less_(std::move(less)) {}
    ~SkewHeap() { clear(); }

    // Can be moved but not copied. Assigning to a heap keeps its own Less.
    SkewHeap(SkewHeap&& other) noexcept
        : less_(other.less_), root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {}

    SkewHeap& operator=(SkewHeap&& other) noexcept {
        if (this != &other) {
            clear();
            root_ = std::move(other.root_);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }

    std::size_t size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }

    const T& top() const {
        requireValue();
        return root_->value;
    }

    void push(T value) {
        root_ = join(std::move(root_), std::make_unique<Node>(std::move(value)));
        ++size_;
    }

    // Removes the top value and returns it
    T pop() {
        requireValue();
        const Link top = std::move(root_);
        root_ = join(std::move(top->left), std::move(top->right));
        --size_;
        return std::move(top->value);
    }

    // Moves every value from the other heap into this one, leaving it empty:
    // a.merge(std::move(b))
    void merge(SkewHeap other) {
        root_ = join(std::move(root_), std::move(other.root_));
        size_ += std::exchange(other.size_, 0);
    }

    void clear() {
        // Deleting the root would delete its children, then theirs, and could
        // run out of stack space. Instead, this turns the tree until the root
        // has no left child, and deletes one node at a time.
        while (root_) {
            if (root_->left) {
                Link child = std::move(root_->left);
                root_->left = std::move(child->right);
                child->right = std::move(root_);
                root_ = std::move(child);
            } else {
                Link next = std::move(root_->right);
                root_ = std::move(next);
            }
        }
        size_ = 0;
    }

    // Draws the tree on its side, with the top value on the left. Meant for small heaps.
    void print(std::ostream& out) const { print(out, root_, "", Side::root); }

    // Whether the values are in heap order and the size is right. Used by the tests.
    bool isValid() const {
        std::vector<const Node*> waiting;
        if (root_) {
            waiting.push_back(root_.get());
        }
        std::size_t count = 0;
        while (!waiting.empty()) {
            const Node* const node = waiting.back();
            waiting.pop_back();
            ++count;
            for (const Node* const child : {node->left.get(), node->right.get()}) {
                if (child != nullptr) {
                    if (less_(child->value, node->value)) {
                        return false;
                    }
                    waiting.push_back(child);
                }
            }
        }
        return count == size_;
    }

private:
    struct Node;
    using Link = std::unique_ptr<Node>;

    struct Node {
        explicit Node(T newValue) : value(std::move(newValue)) {}
        T value;
        Link left;
        Link right;
    };

    enum class Side { root, left, right };

    void requireValue() const {
        if (!root_) {
            throw std::out_of_range("The heap is empty");
        }
    }

    // Walks down both heaps, taking the smaller top each time and continuing
    // with its right side. Each node it passes swaps its two sides. That moves
    // the path just used to the left, so the next merge goes a different way,
    // which is what keeps the paths short on average.
    Link join(Link first, Link second) const {
        Link result;
        Link* end = &result;
        while (first && second) {
            if (less_(second->value, first->value)) {
                std::swap(first, second);
            }
            Link rest = std::move(first->right);
            first->right = std::move(first->left);
            *end = std::move(first);
            end = &(*end)->left;
            first = std::move(rest);
        }
        *end = first ? std::move(first) : std::move(second);
        return result;
    }

    static void print(std::ostream& out, const Link& link, const std::string& indent, Side side) {
        if (!link) {
            return;
        }
        // A line continues past a node only on the side that faces its parent
        const std::string space = side == Side::root ? "" : "    ";
        const std::string line = side == Side::root ? "" : "│   ";
        print(out, link->right, indent + (side == Side::left ? line : space), Side::right);
        out << indent << (side == Side::root ? "" : side == Side::right ? "┌── " : "└── ") << link->value << "\n";
        print(out, link->left, indent + (side == Side::right ? line : space), Side::left);
    }

    Less less_;
    Link root_;
    std::size_t size_ = 0;
};

#endif
