// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 17: Indexing Structures for Files and Physical Database Design
// Section 17.3.1: Search Trees and B-Trees
//
// Implemented (namespace dbbook::btree):
//   - B-tree of order p, definition conditions 1-7 (p. 620)      -> BTree, BTree::checkInvariants
//   - Search by the search-tree rule, condition 3 (p. 620,
//     Figure 17.10(a), p. 621), counting block accesses           -> BTree::search
//   - Insertion with node splitting; the middle entry moves to the
//     parent and splitting can propagate to the root, creating a
//     new level (p. 620; Figure 17.10(b), p. 621)                  -> BTree::insert
//   - Deletion: a node that becomes less than half full is
//     combined with its neighbours, which can propagate to the
//     root and reduce the number of levels (p. 621). The book
//     defers details to Ramakrishnan & Gehrke; here: redistribute
//     with the left sibling, else the right sibling, else merge.    -> BTree::remove
//   - Order p of a B-tree node from block size B and the sizes of
//     tree pointer P, data pointer Pr and search key V
//     (node contents p. 621; "left to the reader" p. 624)          -> orderFromBlockSize
//   - Example 5 (pp. 621-622): average fan-out at 69% occupancy
//     and the number of nodes / key entries / pointers per level   -> averageTreePointers,
//                                                                     capacityByLevel, averageEntries
//   - Level-by-level printable representation                      -> BTree::toString
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace btree {

// Order p of a B-tree node that fits in one block (pp. 621, 624):
//   (p * P) + ((p - 1) * (Pr + V)) <= B - headerBytes
// Each node holds p tree pointers, p - 1 data pointers and p - 1 search values.
// headerBytes is the space reserved for node bookkeeping such as the entry count q
// and a parent pointer, which the book says should be subtracted from B first (p. 621).
// Returns the largest p satisfying the inequality.
inline std::size_t orderFromBlockSize(std::size_t B, std::size_t P, std::size_t Pr, std::size_t V,
                                      std::size_t headerBytes = 0) {
    if (headerBytes >= B) throw std::invalid_argument("header does not fit in the block");
    return (B - headerBytes + Pr + V) / (P + Pr + V);
}

// Example 5 (p. 621): "Each node, on the average, will have p * 0.69 ... or approximately
// 16 pointers". Rounded to the nearest integer.
inline std::size_t averageTreePointers(std::size_t p, double occupancy) {
    return static_cast<std::size_t>(std::lround(static_cast<double>(p) * occupancy));
}

// One row of the Example 5 table (p. 622).
struct LevelCapacity {
    std::size_t level;         // root = level 0 (p. 617)
    std::size_t nodes;         // number of nodes at this level
    std::size_t keyEntries;    // search values (each with a data pointer) at this level
    std::size_t treePointers;  // tree pointers leaving this level (0 at the deepest level: leaves)
};

// Example 5 (pp. 621-622): average nodes, key entries and pointers per level for a B-tree
// of order p whose nodes are `occupancy` full. Levels 0..deepestLevel are listed; the book
// lists Root, Level 1, Level 2, Level 3 (deepestLevel = 3). The number of key entries at a
// level is the number of pointers of the previous level times (fan-out - 1).
inline std::vector<LevelCapacity> capacityByLevel(std::size_t p, double occupancy, std::size_t deepestLevel) {
    const std::size_t fo = averageTreePointers(p, occupancy);  // average fan-out
    std::vector<LevelCapacity> rows;
    std::size_t nodes = 1;
    for (std::size_t level = 0; level <= deepestLevel; ++level) {
        const std::size_t pointers = level < deepestLevel ? nodes * fo : 0;
        rows.push_back(LevelCapacity{level, nodes, nodes * (fo - 1), pointers});
        nodes *= fo;
    }
    return rows;
}

// Example 5 (p. 622): total entries held on average. The book calls the tree with levels
// 0..2 a "two-level B-tree" (4,095 entries) and levels 0..3 a "three-level B-tree"
// (65,535 entries), i.e. it counts the levels below the root; deepestLevel follows that.
inline std::size_t averageEntries(std::size_t p, double occupancy, std::size_t deepestLevel) {
    std::size_t total = 0;
    for (const LevelCapacity& row : capacityByLevel(p, occupancy, deepestLevel)) total += row.keyEntries;
    return total;
}

// B-tree of order p (Section 17.3.1, p. 620). Each node is
//   <P1, <K1, Pr1>, P2, <K2, Pr2>, ..., <Kq-1, Prq-1>, Pq>,  q <= p
// Key is the search key field type (needs operator<, and operator<< for toString);
// Value is the data pointer Pr (record or block address).
template <class Key, class Value>
class BTree {
    struct Node {
        std::vector<Key> keys;                        // K1 .. Kq-1
        std::vector<Value> dataPointers;              // Pr1 .. Prq-1
        std::vector<std::unique_ptr<Node>> children;  // P1 .. Pq (empty: leaf, all Pi are NULL)
        bool isLeaf() const { return children.empty(); }
    };

public:
    struct SearchResult {
        bool found = false;
        Value dataPointer{};           // Pri of the entry with Ki = K, if found
        std::size_t blockAccesses = 0;  // tree nodes (blocks) read
    };

    // A B-tree starts with a single root node, which is also a leaf, at level 0 (p. 620).
    explicit BTree(std::size_t p) : p_(p), root_(std::make_unique<Node>()) {
        if (p < 3) throw std::invalid_argument("B-tree order p must be at least 3");
    }

    std::size_t order() const { return p_; }
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // Condition 5 (p. 620): at least ceil(p/2) tree pointers in a nonroot node.
    std::size_t minTreePointers() const { return (p_ + 1) / 2; }

    // Number of levels (root alone = 1). All leaves are at the same level (condition 7).
    std::size_t height() const {
        std::size_t h = 1;
        for (const Node* n = root_.get(); !n->isLeaf(); n = n->children.front().get()) ++h;
        return h;
    }

    // Search using condition 3 (p. 620): in node <P1, K1, ..., Kq-1, Pq>, stop if K = Ki,
    // otherwise follow Pi with Ki-1 < K < Ki. Every node visited is one block read.
    SearchResult search(const Key& K) const {
        SearchResult r;
        const Node* n = root_.get();
        while (true) {
            ++r.blockAccesses;  // read block n
            const std::size_t i = lowerBound(n->keys, K);  // first i with K <= K(i+1) (1-based)
            if (i < n->keys.size() && equal(n->keys[i], K)) {
                r.found = true;
                r.dataPointer = n->dataPointers[i];
                return r;
            }
            if (n->isLeaf()) return r;
            n = n->children[i].get();
        }
    }

    bool contains(const Key& K) const { return search(K).found; }

    // Insertion (p. 620). The entry <K, Pr> is inserted into the leaf where the search ends.
    // "When a nonroot node is full and a new entry is inserted into it, that node is split
    // into two nodes at the same level, and the middle entry is moved to the parent node
    // along with two pointers to the new split nodes. If the parent node is full, it is
    // also split. Splitting can propagate all the way to the root node, creating a new
    // level if the root is split." Returns false if K is already present (key field).
    bool insert(const Key& K, const Value& Pr) {
        std::vector<std::pair<Node*, std::size_t>> stack;  // parents and the pointer followed
        Node* n = root_.get();
        while (true) {
            const std::size_t i = lowerBound(n->keys, K);
            if (i < n->keys.size() && equal(n->keys[i], K)) return false;  // search values are unique
            if (n->isLeaf()) {
                n->keys.insert(n->keys.begin() + static_cast<std::ptrdiff_t>(i), K);
                n->dataPointers.insert(n->dataPointers.begin() + static_cast<std::ptrdiff_t>(i), Pr);
                break;
            }
            stack.push_back({n, i});
            n = n->children[i].get();
        }
        ++size_;

        // Overflow: a node with p search values (p + 1 tree pointers) violates condition 4.
        while (n->keys.size() > p_ - 1) {
            // Middle entry. For odd p this is the exact middle of the p values; for even p the
            // book leaves the choice open: we take the lower middle, m = floor((p-1)/2)
            // (0-based), the same position as j = floor((p+1)/2) in Algorithm 17.3.
            const std::size_t m = (p_ - 1) / 2;
            const auto mi = static_cast<std::ptrdiff_t>(m);
            auto right = std::make_unique<Node>();
            right->keys.assign(n->keys.begin() + mi + 1, n->keys.end());
            right->dataPointers.assign(n->dataPointers.begin() + mi + 1, n->dataPointers.end());
            if (!n->isLeaf()) {
                for (std::size_t c = m + 1; c < n->children.size(); ++c)
                    right->children.push_back(std::move(n->children[c]));
                n->children.erase(n->children.begin() + mi + 1, n->children.end());
            }
            Key upKey = n->keys[m];
            Value upPr = n->dataPointers[m];
            n->keys.erase(n->keys.begin() + mi, n->keys.end());
            n->dataPointers.erase(n->dataPointers.begin() + mi, n->dataPointers.end());

            if (stack.empty()) {
                // The root splits into two nodes one level down; only the middle value is
                // kept in the (new) root (p. 620).
                auto newRoot = std::make_unique<Node>();
                newRoot->keys.push_back(upKey);
                newRoot->dataPointers.push_back(upPr);
                newRoot->children.push_back(std::move(root_));
                newRoot->children.push_back(std::move(right));
                root_ = std::move(newRoot);
                break;
            }
            Node* parent = stack.back().first;
            const auto at = static_cast<std::ptrdiff_t>(stack.back().second);
            stack.pop_back();
            parent->keys.insert(parent->keys.begin() + at, upKey);
            parent->dataPointers.insert(parent->dataPointers.begin() + at, upPr);
            parent->children.insert(parent->children.begin() + at + 1, std::move(right));
            n = parent;  // the parent may now overflow in turn
        }
        return true;
    }

    // Deletion (p. 621): "If deletion of a value causes a node to be less than half full,
    // it is combined with its neighboring nodes, and this can also propagate all the way
    // to the root. Hence, deletion can reduce the number of tree levels."
    // Details the book leaves open (it refers to Ramakrishnan & Gehrke), chosen as the
    // simplest deterministic option:
    //   - an entry in an internal node is replaced by its in-order predecessor (the
    //     rightmost entry of subtree Pi), which is then deleted from its leaf; this mirrors
    //     the B+-tree rule "the value to its left ... must replace it" (p. 629);
    //   - underflow: redistribute with the left sibling if it has a spare entry, else with
    //     the right sibling, else merge with the left sibling (or the right one if there is
    //     no left sibling), pulling the separating entry down from the parent;
    //   - when the root loses its last entry its only child becomes the root.
    // Returns false if K is not in the tree.
    bool remove(const Key& K) {
        std::vector<std::pair<Node*, std::size_t>> path;  // ancestors and the pointer followed
        Node* n = root_.get();
        std::size_t i = 0;
        while (true) {
            i = lowerBound(n->keys, K);
            if (i < n->keys.size() && equal(n->keys[i], K)) break;
            if (n->isLeaf()) return false;
            path.push_back({n, i});
            n = n->children[i].get();
        }
        if (n->isLeaf()) {
            n->keys.erase(n->keys.begin() + static_cast<std::ptrdiff_t>(i));
            n->dataPointers.erase(n->dataPointers.begin() + static_cast<std::ptrdiff_t>(i));
        } else {
            // Replace <Ki, Pri> by the rightmost entry in the subtree to its left.
            Node* holder = n;
            path.push_back({n, i});
            Node* m = n->children[i].get();
            while (!m->isLeaf()) {
                path.push_back({m, m->children.size() - 1});
                m = m->children.back().get();
            }
            holder->keys[i] = m->keys.back();
            holder->dataPointers[i] = m->dataPointers.back();
            m->keys.pop_back();
            m->dataPointers.pop_back();
            n = m;
        }
        --size_;
        fixUnderflow(n, path);
        return true;
    }

    // Entries in key order (in-order traversal).
    std::vector<Key> keysInOrder() const {
        std::vector<Key> out;
        collect(root_.get(), out);
        return out;
    }

    // Printable representation, level by level from the root:
    //   levels are separated by " | ", nodes within a level by a space (left to right),
    //   each node is its search values in brackets.
    // Figure 17.10(b) prints as "[5 8] | [1 3] [6 7] [9 12]"; an empty tree as "[]".
    std::string toString() const {
        std::ostringstream os;
        std::vector<const Node*> level{root_.get()};
        bool firstLevel = true;
        while (!level.empty()) {
            if (!firstLevel) os << " | ";
            firstLevel = false;
            std::vector<const Node*> next;
            for (std::size_t j = 0; j < level.size(); ++j) {
                if (j > 0) os << ' ';
                os << '[';
                for (std::size_t k = 0; k < level[j]->keys.size(); ++k) {
                    if (k > 0) os << ' ';
                    os << level[j]->keys[k];
                }
                os << ']';
                for (const auto& c : level[j]->children) next.push_back(c.get());
            }
            level.swap(next);
        }
        return os.str();
    }

    // Checks the B-tree definition (p. 620):
    //   condition 2: K1 < K2 < ... < Kq-1 within each node;
    //   condition 3: Ki-1 < X < Ki for every X in subtree Pi;
    //   condition 4: at most p tree pointers (p - 1 values);
    //   condition 5: nonroot nodes have at least ceil(p/2) tree pointers; an internal root
    //                has at least two. Condition 5 literally exempts leaves, but the book
    //                also says every node is kept at least half full (pp. 617, 622) and a
    //                leaf with q - 1 = 0 values would be useless, so leaves are held to
    //                the same bound, at least ceil(p/2) - 1 values;
    //   condition 6: q tree pointers <-> q - 1 values and q - 1 data pointers;
    //   condition 7: all leaves at the same level;
    // and that the number of entries equals size().
    bool checkInvariants() const {
        std::size_t leafDepth = 0;
        bool leafSeen = false;
        std::size_t count = 0;
        if (!checkNode(root_.get(), nullptr, nullptr, 0, true, leafDepth, leafSeen, count)) return false;
        return count == size_;
    }

private:
    static bool equal(const Key& a, const Key& b) { return !(a < b) && !(b < a); }

    static std::size_t lowerBound(const std::vector<Key>& keys, const Key& K) {
        return static_cast<std::size_t>(std::lower_bound(keys.begin(), keys.end(), K) - keys.begin());
    }

    // Underflow handling, bottom-up along the recorded path (p. 621).
    void fixUnderflow(Node* n, std::vector<std::pair<Node*, std::size_t>>& path) {
        const std::size_t minKeys = minTreePointers() - 1;
        while (!path.empty() && n->keys.size() < minKeys) {
            Node* parent = path.back().first;
            const std::size_t i = path.back().second;  // n == parent->children[i]
            path.pop_back();
            Node* left = i > 0 ? parent->children[i - 1].get() : nullptr;
            Node* right = i + 1 < parent->children.size() ? parent->children[i + 1].get() : nullptr;

            if (left && left->keys.size() > minKeys) {
                // Redistribute with the left sibling: the separating entry moves down to the
                // front of n and the left sibling's last entry moves up to the parent.
                n->keys.insert(n->keys.begin(), parent->keys[i - 1]);
                n->dataPointers.insert(n->dataPointers.begin(), parent->dataPointers[i - 1]);
                parent->keys[i - 1] = left->keys.back();
                parent->dataPointers[i - 1] = left->dataPointers.back();
                left->keys.pop_back();
                left->dataPointers.pop_back();
                if (!left->isLeaf()) {
                    n->children.insert(n->children.begin(), std::move(left->children.back()));
                    left->children.pop_back();
                }
                return;
            }
            if (right && right->keys.size() > minKeys) {
                // Redistribute with the right sibling (mirror image).
                n->keys.push_back(parent->keys[i]);
                n->dataPointers.push_back(parent->dataPointers[i]);
                parent->keys[i] = right->keys.front();
                parent->dataPointers[i] = right->dataPointers.front();
                right->keys.erase(right->keys.begin());
                right->dataPointers.erase(right->dataPointers.begin());
                if (!right->isLeaf()) {
                    n->children.push_back(std::move(right->children.front()));
                    right->children.erase(right->children.begin());
                }
                return;
            }
            // Combine with a neighbour: the parent loses one entry and one tree pointer.
            mergeChildren(parent, left ? i - 1 : i);
            n = parent;
        }
        // The root has no lower bound, but an internal root without values is removed and
        // its only child becomes the root: the tree loses a level.
        if (root_->keys.empty() && !root_->isLeaf()) {
            std::unique_ptr<Node> child = std::move(root_->children.front());
            root_ = std::move(child);
        }
    }

    // Merge parent->children[j] and parent->children[j+1] with the separating entry j.
    static void mergeChildren(Node* parent, std::size_t j) {
        const auto jj = static_cast<std::ptrdiff_t>(j);
        Node* a = parent->children[j].get();
        Node* b = parent->children[j + 1].get();
        a->keys.push_back(parent->keys[j]);
        a->dataPointers.push_back(parent->dataPointers[j]);
        a->keys.insert(a->keys.end(), b->keys.begin(), b->keys.end());
        a->dataPointers.insert(a->dataPointers.end(), b->dataPointers.begin(), b->dataPointers.end());
        for (auto& c : b->children) a->children.push_back(std::move(c));
        parent->keys.erase(parent->keys.begin() + jj);
        parent->dataPointers.erase(parent->dataPointers.begin() + jj);
        parent->children.erase(parent->children.begin() + jj + 1);  // frees b
    }

    static void collect(const Node* n, std::vector<Key>& out) {
        for (std::size_t i = 0; i < n->keys.size(); ++i) {
            if (!n->isLeaf()) collect(n->children[i].get(), out);
            out.push_back(n->keys[i]);
        }
        if (!n->isLeaf()) collect(n->children.back().get(), out);
    }

    bool checkNode(const Node* n, const Key* lo, const Key* hi, std::size_t depth, bool isRoot,
                   std::size_t& leafDepth, bool& leafSeen, std::size_t& count) const {
        const std::size_t values = n->keys.size();
        if (n->dataPointers.size() != values) return false;                       // condition 6
        if (!n->isLeaf() && n->children.size() != values + 1) return false;        // condition 6
        if (values + 1 > p_) return false;                                         // condition 4
        if (!isRoot && values + 1 < minTreePointers()) return false;               // condition 5
        if (isRoot && !n->isLeaf() && n->children.size() < 2) return false;        // condition 5
        for (std::size_t k = 0; k < values; ++k) {
            if (k > 0 && !(n->keys[k - 1] < n->keys[k])) return false;             // condition 2
            if (lo && !(*lo < n->keys[k])) return false;                           // condition 3
            if (hi && !(n->keys[k] < *hi)) return false;                           // condition 3
        }
        count += values;
        if (n->isLeaf()) {                                                         // condition 7
            if (!leafSeen) {
                leafSeen = true;
                leafDepth = depth;
            }
            return depth == leafDepth;
        }
        for (std::size_t c = 0; c < n->children.size(); ++c) {
            const Key* clo = c > 0 ? &n->keys[c - 1] : lo;
            const Key* chi = c < values ? &n->keys[c] : hi;
            if (!checkNode(n->children[c].get(), clo, chi, depth + 1, false, leafDepth, leafSeen, count))
                return false;
        }
        return true;
    }

    std::size_t p_;
    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};

}  // namespace btree
}  // namespace dbbook
