// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 17: Indexing Structures for Files and Physical Database Design
// Section 17.3.2: B+-Trees
//
// Implemented (namespace dbbook::bplus):
//   - B+-tree with internal order p and leaf order p_leaf: internal node and leaf node
//     structure, conditions 1-6 / 1-5 (pp. 622-623, Figure 17.11)  -> BPlusTree, BPlusTree::checkInvariants
//   - Example 6 (p. 624): order p of an internal node and p_leaf of a leaf node from the
//     block size                                                     -> internalOrder, leafOrder
//   - Example 7 (p. 625): average entries per level of a B+-tree at 69% occupancy
//                                                                    -> averageTreePointers, capacityByLevel,
//                                                                       averageRecordPointers
//   - Algorithm 17.2 (pp. 625-626): search for a record with search key K, counting
//     block accesses                                                 -> BPlusTree::search
//   - Range search over the leaf chain Pnext (p. 624)                -> BPlusTree::rangeSearch
//   - Algorithm 17.3 (pp. 626-627): insertion with leaf split (keep ceil((p_leaf+1)/2),
//     copy Kj up), internal split (keep up to Pj with j = floor((p+1)/2), move Kj up) and
//     root split (new root); p. 629 and Figure 17.12 (p. 628)       -> BPlusTree::insert
//   - Deletion (p. 629, Figure 17.13 p. 630): remove from the leaf, replace the internal
//     copy by the value to its left, redistribute with the left then the right sibling,
//     otherwise merge, propagate underflow, reduce the height       -> BPlusTree::remove
//   - Level-by-level printable representation                       -> BPlusTree::toString
//   - Loading a tree drawn level by level (to start from the tree of Figure 17.13,
//     which the book does not build by insertions)                   -> BPlusTree::fromLevels
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace bplus {

// Example 6 (p. 624), internal node: p tree pointers and p - 1 search values fit in a block,
//   (p * P) + ((p - 1) * V) <= B - headerBytes.
// The book simplifies this to (15 * p) <= 512 for P = 6, V = 9, B = 512; the exact form
// gives 15 * p <= 521. Both give p = 34. headerBytes is the bookkeeping space (node type,
// entry count, parent/sibling pointers) to subtract first (pp. 624-625); default 0 as in
// the example. Returns the largest p.
inline std::size_t internalOrder(std::size_t B, std::size_t P, std::size_t V, std::size_t headerBytes = 0) {
    if (headerBytes >= B) throw std::invalid_argument("header does not fit in the block");
    return (B - headerBytes + V) / (P + V);
}

// Example 6 (p. 624), leaf node: p_leaf <K, Pr> pairs plus the Pnext block pointer,
//   (p_leaf * (Pr + V)) + P <= B - headerBytes.
inline std::size_t leafOrder(std::size_t B, std::size_t Pr, std::size_t V, std::size_t P,
                             std::size_t headerBytes = 0) {
    if (headerBytes + P >= B) throw std::invalid_argument("header does not fit in the block");
    return (B - headerBytes - P) / (Pr + V);
}

// Example 7 (p. 625): 34 * 0.69 "or approximately 23 pointers", 0.69 * 31 "or approximately
// 21 data record pointers". Rounded to the nearest integer.
inline std::size_t averageTreePointers(std::size_t order, double occupancy) {
    return static_cast<std::size_t>(std::lround(static_cast<double>(order) * occupancy));
}

// One row of the Example 7 table (p. 625).
struct LevelCapacity {
    std::size_t level;         // root = level 0 (p. 617); the last row is the leaf level
    std::size_t nodes;
    std::size_t keyEntries;    // search values (internal) or <K, Pr> entries (leaf)
    std::size_t treePointers;  // 0 at the leaf level (Pnext is not counted)
    std::size_t dataPointers;  // record pointers; only leaves have them
};

// Example 7 (p. 625): rows for levels 0 .. leafLevel - 1 (internal) and leafLevel (leaves).
// The book's "three-level B+-tree" has Root, Level 1, Level 2 and the leaf level, i.e.
// leafLevel = 3.
inline std::vector<LevelCapacity> capacityByLevel(std::size_t p, std::size_t pLeaf, double occupancy,
                                                  std::size_t leafLevel) {
    const std::size_t fo = averageTreePointers(p, occupancy);        // 23 for p = 34
    const std::size_t leafFill = averageTreePointers(pLeaf, occupancy);  // 21 for p_leaf = 31
    std::vector<LevelCapacity> rows;
    std::size_t nodes = 1;
    for (std::size_t level = 0; level < leafLevel; ++level) {
        rows.push_back(LevelCapacity{level, nodes, nodes * (fo - 1), nodes * fo, 0});
        nodes *= fo;
    }
    rows.push_back(LevelCapacity{leafLevel, nodes, nodes * leafFill, 0, nodes * leafFill});
    return rows;
}

// Example 7 (p. 625): "a three-level B+-tree holds up to 255,507 record pointers".
inline std::size_t averageRecordPointers(std::size_t p, std::size_t pLeaf, double occupancy,
                                         std::size_t leafLevel) {
    return capacityByLevel(p, pLeaf, occupancy, leafLevel).back().dataPointers;
}

// B+-tree on a key field (Section 17.3.2).
//   Internal node of order p:  <P1, K1, P2, K2, ..., Pq-1, Kq-1, Pq>,  q <= p
//   Leaf node of order p_leaf: <<K1, Pr1>, <K2, Pr2>, ..., <Kq-1, Prq-1>, Pnext>,
//                              at most p_leaf data pointers (p. 624)
// Search rule (condition 3, p. 623, following Knuth): Ki-1 < X <= Ki in subtree Pi.
// Key needs operator< (and operator<< for toString); Value is the data pointer Pr.
template <class Key, class Value>
class BPlusTree {
    struct Node {
        explicit Node(bool isLeaf) : leaf(isLeaf) {}
        bool leaf;
        std::vector<Key> keys;                        // K1 .. Kq-1
        std::vector<std::unique_ptr<Node>> children;  // internal: P1 .. Pq
        std::vector<Value> dataPointers;              // leaf: Pr1 .. Prq-1
        Node* next = nullptr;                         // leaf: Pnext (non-owning)
    };

public:
    struct SearchResult {
        bool found = false;
        Value dataPointer{};            // Pri with Ki = K, if found
        std::size_t blockAccesses = 0;  // "read block n" steps of Algorithm 17.2
    };
    struct RangeResult {
        std::vector<std::pair<Key, Value>> entries;
        std::size_t blockAccesses = 0;
    };

    // The root starts as the only node, so it is also a leaf (p. 627).
    BPlusTree(std::size_t p, std::size_t pLeaf) : p_(p), pLeaf_(pLeaf), root_(std::make_unique<Node>(true)) {
        if (p < 3) throw std::invalid_argument("B+-tree internal order p must be at least 3");
        if (pLeaf < 2) throw std::invalid_argument("B+-tree leaf order p_leaf must be at least 2");
    }

    std::size_t order() const { return p_; }
    std::size_t leafNodeOrder() const { return pLeaf_; }  // p_leaf
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // Internal condition 5 (p. 623): a nonroot internal node has at least ceil(p/2) pointers.
    std::size_t minTreePointers() const { return (p_ + 1) / 2; }
    // Leaf condition 4 (p. 623): "Each leaf node has at least ceil(p/2) values". For leaves
    // the order is p_leaf, so the bound used is ceil(p_leaf/2); the root leaf is exempt.
    std::size_t minLeafEntries() const { return (pLeaf_ + 1) / 2; }

    // Number of levels, root alone = 1. Every search of Algorithm 17.2 reads exactly this
    // many tree blocks.
    std::size_t height() const {
        std::size_t h = 1;
        for (const Node* n = root_.get(); !n->leaf; n = n->children.front().get()) ++h;
        return h;
    }

    // Algorithm 17.2 (pp. 625-626): Searching for a record with search key field value K.
    // The final "read data file block with address Pri" is not counted: blockAccesses counts
    // B+-tree nodes only.
    SearchResult search(const Key& K) const {
        SearchResult r;
        const Node* n = root_.get();  // n <- block containing root node of B+-tree
        ++r.blockAccesses;            // read block n
        while (!n->leaf) {
            n = n->children[chooseSubtree(n, K)].get();
            ++r.blockAccesses;        // read block n
        }
        // search block n for entry (Ki, Pri) with K = Ki (search leaf node)
        const std::size_t i = lowerBound(n->keys, K);
        if (i < n->keys.size() && equal(n->keys[i], K)) {
            r.found = true;
            r.dataPointer = n->dataPointers[i];
        }
        return r;
    }

    bool contains(const Key& K) const { return search(K).found; }

    // Range search lo <= K <= hi: descend as in Algorithm 17.2 with K = lo, then traverse
    // the leaves as a linked list via Pnext (p. 624). Stops reading leaves as soon as a
    // leaf's last value is >= hi (no later leaf can qualify).
    RangeResult rangeSearch(const Key& lo, const Key& hi) const {
        RangeResult r;
        const Node* n = root_.get();
        ++r.blockAccesses;
        while (!n->leaf) {
            n = n->children[chooseSubtree(n, lo)].get();
            ++r.blockAccesses;
        }
        while (n) {
            for (std::size_t i = 0; i < n->keys.size(); ++i) {
                if (n->keys[i] < lo) continue;
                if (hi < n->keys[i]) return r;
                r.entries.emplace_back(n->keys[i], n->dataPointers[i]);
            }
            if (n->keys.empty() || !(n->keys.back() < hi) || !n->next) return r;
            n = n->next;
            ++r.blockAccesses;
        }
        return r;
    }

    // Algorithm 17.3 (pp. 626-627): Inserting a record with search key field value K in a
    // B+-tree of order p. Returns false if K is already in the file ("cannot insert").
    bool insert(const Key& Kin, const Value& Pr) {
        Node* n = root_.get();      // n <- block containing root node; read block n
        std::vector<Node*> S;       // stack S of parent nodes needed in case of split
        while (!n->leaf) {
            S.push_back(n);
            n = n->children[chooseSubtree(n, Kin)].get();
        }
        // search block n for entry (Ki, Pri) with K = Ki
        const std::size_t pos = lowerBound(n->keys, Kin);
        if (pos < n->keys.size() && equal(n->keys[pos], Kin)) return false;  // already in file
        ++size_;
        const auto ppos = static_cast<std::ptrdiff_t>(pos);

        if (n->keys.size() < pLeaf_) {
            // leaf node n is not full: insert entry (K, Pr) in correct position
            n->keys.insert(n->keys.begin() + ppos, Kin);
            n->dataPointers.insert(n->dataPointers.begin() + ppos, Pr);
            return true;
        }

        // Leaf node n is full with p_leaf record pointers; it is split.
        std::vector<Key> tempK(n->keys);           // temp: oversize leaf node
        std::vector<Value> tempPr(n->dataPointers);
        tempK.insert(tempK.begin() + ppos, Kin);   // temp now holds p_leaf + 1 entries
        tempPr.insert(tempPr.begin() + ppos, Pr);
        auto newNode = std::make_unique<Node>(true);  // new <- a new empty leaf node
        newNode->next = n->next;                      // new.Pnext <- n.Pnext
        const std::size_t j = (pLeaf_ + 2) / 2;       // j <- ceil((p_leaf + 1) / 2)
        const auto jj = static_cast<std::ptrdiff_t>(j);
        n->keys.assign(tempK.begin(), tempK.begin() + jj);  // n <- first j entries in temp
        n->dataPointers.assign(tempPr.begin(), tempPr.begin() + jj);
        n->next = newNode.get();                            // n.Pnext <- new
        newNode->keys.assign(tempK.begin() + jj, tempK.end());  // new <- remaining entries
        newNode->dataPointers.assign(tempPr.begin() + jj, tempPr.end());
        Key K = tempK[j - 1];                               // K <- Kj (copied up, p. 629)

        // Now move (K, new) and insert it in the parent internal node; if the parent is
        // full, the split may propagate.
        while (true) {
            if (S.empty()) {
                // No parent node: a new root node is created, root <- <n, K, new>.
                auto root = std::make_unique<Node>(false);
                root->children.push_back(std::move(root_));
                root->keys.push_back(K);
                root->children.push_back(std::move(newNode));
                root_ = std::move(root);
                return true;
            }
            n = S.back();  // n <- pop stack S
            S.pop_back();
            const auto at = static_cast<std::ptrdiff_t>(upperBound(n->keys, K));
            if (n->children.size() < p_) {
                // Parent node not full: insert (K, new) in correct position; no split.
                n->keys.insert(n->keys.begin() + at, K);
                n->children.insert(n->children.begin() + at + 1, std::move(newNode));
                return true;
            }
            // Internal node n is full with p tree pointers: overflow, node is split.
            std::vector<Key> tK(n->keys);                       // temp: oversize internal node
            std::vector<std::unique_ptr<Node>> tP;
            for (auto& c : n->children) tP.push_back(std::move(c));
            tK.insert(tK.begin() + at, K);
            tP.insert(tP.begin() + at + 1, std::move(newNode));  // temp has p + 1 tree pointers
            n->keys.clear();
            n->children.clear();
            auto created = std::make_unique<Node>(false);       // new <- a new empty internal node
            const std::size_t ji = (p_ + 1) / 2;                // j <- floor((p + 1) / 2)
            // n <- <P1, K1, ..., Pj-1, Kj-1, Pj>
            for (std::size_t c = 0; c < ji; ++c) n->children.push_back(std::move(tP[c]));
            n->keys.assign(tK.begin(), tK.begin() + static_cast<std::ptrdiff_t>(ji - 1));
            // new <- <Pj+1, Kj+1, ..., Pp+1>
            for (std::size_t c = ji; c < tP.size(); ++c) created->children.push_back(std::move(tP[c]));
            created->keys.assign(tK.begin() + static_cast<std::ptrdiff_t>(ji), tK.end());
            K = tK[ji - 1];  // K <- Kj, moved (not replicated) to the parent (p. 629)
            newNode = std::move(created);
        }
    }

    // Deletion (p. 629, Figure 17.13). "When an entry is deleted, it is always removed from
    // the leaf level. If it happens to occur in an internal node, it must also be removed
    // from there. In the latter case, the value to its left in the leaf node must replace it
    // in the internal node because that value is now the rightmost entry in the subtree."
    // Underflow: "try to redistribute entries with the left sibling; if this is not
    // possible, an attempt to redistribute with the right sibling is made. If this is also
    // not possible, the three nodes are merged into two leaf nodes" - implemented as
    // merging the node into its left sibling (or absorbing the right sibling when there is
    // no left one), so that left, node, right become two nodes. Siblings are nodes with the
    // same parent (the simplest deterministic reading). Internal nodes are handled the
    // same way, rotating or pulling down the separating value of the parent. An internal
    // root left with one tree pointer is removed (the tree loses a level).
    // Returns false if K is not in the tree.
    bool remove(const Key& K) {
        std::vector<std::pair<Node*, std::size_t>> path;  // ancestors and the pointer followed
        Node* n = root_.get();
        while (!n->leaf) {
            const std::size_t c = chooseSubtree(n, K);
            path.push_back({n, c});
            n = n->children[c].get();
        }
        const std::size_t pos = lowerBound(n->keys, K);
        if (pos >= n->keys.size() || !equal(n->keys[pos], K)) return false;
        const bool wasRightmost = pos + 1 == n->keys.size();
        n->keys.erase(n->keys.begin() + static_cast<std::ptrdiff_t>(pos));
        n->dataPointers.erase(n->dataPointers.begin() + static_cast<std::ptrdiff_t>(pos));
        --size_;

        // A value occurs in an internal node only as the rightmost value of the subtree to
        // its left (p. 627), so only a leaf's rightmost value can have internal copies, and
        // they lie on the search path. Replace them by the value to the left of K at the
        // leaf level (the new last value of this leaf, or of the previous leaf if this one
        // became empty).
        if (wasRightmost) {
            std::optional<Key> pred;
            if (!n->keys.empty()) pred = n->keys.back();
            else pred = predecessorLeftOfPath(path);
            if (pred) {
                for (auto& step : path) {
                    Node* a = step.first;
                    if (step.second < a->keys.size() && equal(a->keys[step.second], K))
                        a->keys[step.second] = *pred;
                }
            }
        }

        if (path.empty() || n->keys.size() >= minLeafEntries()) return true;  // no underflow

        // Leaf underflow.
        Node* parent = path.back().first;
        const std::size_t i = path.back().second;
        path.pop_back();
        Node* left = i > 0 ? parent->children[i - 1].get() : nullptr;
        Node* right = i + 1 < parent->children.size() ? parent->children[i + 1].get() : nullptr;
        if (left && left->keys.size() > minLeafEntries()) {
            // Redistribute with the left sibling: its last entry moves to n; the separator
            // becomes the new rightmost value of the left sibling.
            n->keys.insert(n->keys.begin(), left->keys.back());
            n->dataPointers.insert(n->dataPointers.begin(), left->dataPointers.back());
            left->keys.pop_back();
            left->dataPointers.pop_back();
            parent->keys[i - 1] = left->keys.back();
            return true;
        }
        if (right && right->keys.size() > minLeafEntries()) {
            // Redistribute with the right sibling: its first entry moves to n; the separator
            // becomes the new rightmost value of n.
            n->keys.push_back(right->keys.front());
            n->dataPointers.push_back(right->dataPointers.front());
            right->keys.erase(right->keys.begin());
            right->dataPointers.erase(right->dataPointers.begin());
            parent->keys[i] = n->keys.back();
            return true;
        }
        if (left) {
            // Merge n into the left sibling; the leaf chain skips n.
            left->keys.insert(left->keys.end(), n->keys.begin(), n->keys.end());
            left->dataPointers.insert(left->dataPointers.end(), n->dataPointers.begin(), n->dataPointers.end());
            left->next = n->next;
            parent->keys.erase(parent->keys.begin() + static_cast<std::ptrdiff_t>(i - 1));
            parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(i));  // frees n
        } else {
            // No left sibling: absorb the right sibling into n.
            n->keys.insert(n->keys.end(), right->keys.begin(), right->keys.end());
            n->dataPointers.insert(n->dataPointers.end(), right->dataPointers.begin(), right->dataPointers.end());
            n->next = right->next;
            parent->keys.erase(parent->keys.begin() + static_cast<std::ptrdiff_t>(i));
            parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(i + 1));
        }

        // One fewer tree pointer and search value in the parent: underflow may propagate.
        Node* m = parent;
        while (true) {
            if (path.empty()) {
                // m is the root: if only one tree pointer is left, the tree loses a level.
                if (m->children.size() == 1) {
                    std::unique_ptr<Node> child = std::move(m->children.front());
                    root_ = std::move(child);
                }
                return true;
            }
            if (m->children.size() >= minTreePointers()) return true;
            Node* g = path.back().first;
            const std::size_t gi = path.back().second;  // m == g->children[gi]
            path.pop_back();
            Node* l = gi > 0 ? g->children[gi - 1].get() : nullptr;
            Node* r = gi + 1 < g->children.size() ? g->children[gi + 1].get() : nullptr;
            if (l && l->children.size() > minTreePointers()) {
                // Redistribute with the left sibling: its last subtree moves to m, the
                // parent's separator moves down and the left sibling's last value moves up.
                m->keys.insert(m->keys.begin(), g->keys[gi - 1]);
                m->children.insert(m->children.begin(), std::move(l->children.back()));
                l->children.pop_back();
                g->keys[gi - 1] = l->keys.back();
                l->keys.pop_back();
                return true;
            }
            if (r && r->children.size() > minTreePointers()) {
                // Redistribute with the right sibling (mirror image).
                m->keys.push_back(g->keys[gi]);
                m->children.push_back(std::move(r->children.front()));
                r->children.erase(r->children.begin());
                g->keys[gi] = r->keys.front();
                r->keys.erase(r->keys.begin());
                return true;
            }
            if (l) {
                // Merge m into the left sibling, pulling the separator down.
                l->keys.push_back(g->keys[gi - 1]);
                l->keys.insert(l->keys.end(), m->keys.begin(), m->keys.end());
                for (auto& c : m->children) l->children.push_back(std::move(c));
                g->keys.erase(g->keys.begin() + static_cast<std::ptrdiff_t>(gi - 1));
                g->children.erase(g->children.begin() + static_cast<std::ptrdiff_t>(gi));  // frees m
            } else {
                m->keys.push_back(g->keys[gi]);
                m->keys.insert(m->keys.end(), r->keys.begin(), r->keys.end());
                for (auto& c : r->children) m->children.push_back(std::move(c));
                g->keys.erase(g->keys.begin() + static_cast<std::ptrdiff_t>(gi));
                g->children.erase(g->children.begin() + static_cast<std::ptrdiff_t>(gi + 1));
            }
            m = g;
        }
    }

    // Keys in the order given by the leaf chain: start at the leftmost leaf and follow Pnext.
    std::vector<Key> leafChainKeys() const {
        std::vector<Key> out;
        for (const Node* l = leftmostLeaf(); l; l = l->next)
            out.insert(out.end(), l->keys.begin(), l->keys.end());
        return out;
    }

    // Printable representation, level by level from the root (level 0) to the leaves:
    //   levels are separated by " | ", nodes within a level by a space (left to right),
    //   each node is written as its search values in brackets (data pointers omitted).
    // The final tree of Figure 17.12 prints as
    //   "[5] | [3] [7 8] | [1 3] [5] [6 7] [8] [9 12]"; an empty tree as "[]".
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

    // Build a tree from a drawing: levels[0] is the root level, levels.back() the leaves;
    // each node is a list of search values; an internal node with k values takes the next
    // k + 1 nodes of the level below, left to right. Data pointers come from dataPointerOf.
    // Throws std::invalid_argument if the drawing does not describe a valid B+-tree.
    static BPlusTree fromLevels(std::size_t p, std::size_t pLeaf,
                                const std::vector<std::vector<std::vector<Key>>>& levels,
                                const std::function<Value(const Key&)>& dataPointerOf) {
        if (levels.empty() || levels.back().empty()) throw std::invalid_argument("no leaf level");
        BPlusTree t(p, pLeaf);
        std::vector<std::unique_ptr<Node>> below;
        for (const auto& keys : levels.back()) {
            auto l = std::make_unique<Node>(true);
            l->keys = keys;
            for (const Key& k : keys) l->dataPointers.push_back(dataPointerOf(k));
            t.size_ += keys.size();
            below.push_back(std::move(l));
        }
        for (std::size_t j = 0; j + 1 < below.size(); ++j) below[j]->next = below[j + 1].get();
        for (std::size_t lv = levels.size() - 1; lv-- > 0;) {
            std::vector<std::unique_ptr<Node>> current;
            std::size_t c = 0;
            for (const auto& keys : levels[lv]) {
                auto n = std::make_unique<Node>(false);
                n->keys = keys;
                for (std::size_t k = 0; k <= keys.size(); ++k) {
                    if (c >= below.size()) throw std::invalid_argument("too few nodes below");
                    n->children.push_back(std::move(below[c++]));
                }
                current.push_back(std::move(n));
            }
            if (c != below.size()) throw std::invalid_argument("too many nodes below");
            below = std::move(current);
        }
        if (below.size() != 1) throw std::invalid_argument("root level must have one node");
        t.root_ = std::move(below.front());
        if (!t.checkInvariants()) throw std::invalid_argument("not a valid B+-tree");
        return t;
    }

    // Checks the definition (pp. 622-623) plus the property stated on p. 627:
    //   internal 2/leaf 2: values strictly increasing within a node (key field);
    //   internal 3: Ki-1 < X <= Ki for every X in subtree Pi;
    //   internal 4-6: at most p tree pointers, at least ceil(p/2) except the root, an
    //                 internal root has at least 2; q pointers <-> q - 1 values;
    //   leaf 1, 4: at most p_leaf entries, at least ceil(p_leaf/2) unless the leaf is the root;
    //   leaf 5: all leaves at the same level;
    //   p. 627: every value in an internal node is the rightmost value at the leaf level
    //           of the subtree to its left;
    //   p. 624: the Pnext chain visits all leaves left to right, so it covers all keys in
    //           increasing order; the number of entries equals size().
    bool checkInvariants() const {
        std::size_t leafDepth = 0;
        bool leafSeen = false;
        std::size_t count = 0;
        std::vector<const Node*> leaves;
        if (!checkNode(root_.get(), nullptr, nullptr, 0, true, leafDepth, leafSeen, count, leaves)) return false;
        if (count != size_) return false;
        const Node* l = leftmostLeaf();
        for (const Node* expected : leaves) {
            if (l != expected) return false;
            l = l->next;
        }
        if (l != nullptr) return false;
        const std::vector<Key> chain = leafChainKeys();
        for (std::size_t k = 1; k < chain.size(); ++k)
            if (!(chain[k - 1] < chain[k])) return false;
        return chain.size() == size_;
    }

private:
    static bool equal(const Key& a, const Key& b) { return !(a < b) && !(b < a); }

    static std::size_t lowerBound(const std::vector<Key>& keys, const Key& K) {
        return static_cast<std::size_t>(std::lower_bound(keys.begin(), keys.end(), K) - keys.begin());
    }
    static std::size_t upperBound(const std::vector<Key>& keys, const Key& K) {
        return static_cast<std::size_t>(std::upper_bound(keys.begin(), keys.end(), K) - keys.begin());
    }

    // The navigation step of Algorithms 17.2 and 17.3, returning the 0-based index of the
    // tree pointer to follow. (Algorithm 17.3 prints "else if K <- n.Kq-1"; this is the
    // same test K > n.Kq-1 as in Algorithm 17.2.)
    static std::size_t chooseSubtree(const Node* n, const Key& K) {
        const std::size_t q = n->children.size();      // q <- number of tree pointers in n
        if (!(n->keys.front() < K)) return 0;          // if K <= n.K1 then n <- n.P1
        if (n->keys.back() < K) return q - 1;          // else if K > n.Kq-1 then n <- n.Pq
        // else search node n for an entry i such that n.Ki-1 < K <= n.Ki; n <- n.Pi
        for (std::size_t c = 1; c + 1 < q; ++c)
            if (n->keys[c - 1] < K && !(n->keys[c] < K)) return c;
        return q - 1;  // not reached when the values are sorted
    }

    const Node* leftmostLeaf() const {
        const Node* n = root_.get();
        while (!n->leaf) n = n->children.front().get();
        return n;
    }

    // Rightmost value at the leaf level strictly left of the search path: go to the deepest
    // ancestor where the path did not take the first pointer, step one subtree left and
    // descend to its rightmost leaf.
    static std::optional<Key> predecessorLeftOfPath(const std::vector<std::pair<Node*, std::size_t>>& path) {
        for (std::size_t s = path.size(); s-- > 0;) {
            if (path[s].second == 0) continue;
            const Node* m = path[s].first->children[path[s].second - 1].get();
            while (!m->leaf) m = m->children.back().get();
            if (m->keys.empty()) return std::nullopt;
            return m->keys.back();
        }
        return std::nullopt;
    }

    static const Key* maxKey(const Node* n) {
        while (!n->leaf) n = n->children.back().get();
        return n->keys.empty() ? nullptr : &n->keys.back();
    }

    bool checkNode(const Node* n, const Key* lo, const Key* hi, std::size_t depth, bool isRoot,
                   std::size_t& leafDepth, bool& leafSeen, std::size_t& count,
                   std::vector<const Node*>& leaves) const {
        for (std::size_t k = 0; k < n->keys.size(); ++k) {
            if (k > 0 && !(n->keys[k - 1] < n->keys[k])) return false;
            if (lo && !(*lo < n->keys[k])) return false;   // Ki-1 < X
            if (hi && *hi < n->keys[k]) return false;      // X <= Ki
        }
        if (n->leaf) {
            if (!n->children.empty() || n->dataPointers.size() != n->keys.size()) return false;
            if (n->keys.size() > pLeaf_) return false;
            if (!isRoot && n->keys.size() < minLeafEntries()) return false;
            if (!leafSeen) {
                leafSeen = true;
                leafDepth = depth;
            }
            if (depth != leafDepth) return false;
            count += n->keys.size();
            leaves.push_back(n);
            return true;
        }
        if (!n->dataPointers.empty()) return false;  // no data pointers in internal nodes
        const std::size_t q = n->children.size();
        if (q != n->keys.size() + 1 || q > p_) return false;
        if (q < (isRoot ? std::size_t{2} : minTreePointers())) return false;
        for (std::size_t c = 0; c < q; ++c) {
            const Key* clo = c > 0 ? &n->keys[c - 1] : lo;
            const Key* chi = c + 1 < q ? &n->keys[c] : hi;
            if (!checkNode(n->children[c].get(), clo, chi, depth + 1, false, leafDepth, leafSeen, count, leaves))
                return false;
            if (c + 1 < q) {
                const Key* mx = maxKey(n->children[c].get());
                if (!mx || !equal(*mx, n->keys[c])) return false;  // p. 627 property
            }
        }
        return true;
    }

    std::size_t p_;
    std::size_t pLeaf_;
    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};

}  // namespace bplus
}  // namespace dbbook
