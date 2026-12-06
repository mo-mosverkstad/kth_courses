// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 16: Disk Storage, Basic File Structures, Hashing, and Modern Storage Architectures
// Section 16.8.3 Hashing Techniques That Allow Dynamic File Expansion: dynamic hashing
// (Larson 1978), p. 580, Figure 16.12 (p. 581).
//
// Implemented algorithms (the book leaves insertion, deletion and search "to the reader",
// p. 580; the versions here are the simplest ones consistent with the description):
//   - Tree-structured directory: internal nodes with a left pointer (0 bit) and a right
//     pointer (1 bit), leaf nodes holding a pointer to a bucket (p. 580)
//                                       -> DynamicHashFile::Node
//   - Search by traversing the directory tree on the high-order bits of the hash value
//     (p. 580)                          -> DynamicHashFile::search / find_leaf
//   - Insertion with splitting of an overflowing leaf into an internal node with two
//     leaves (p. 580)                   -> DynamicHashFile::insert / split_leaf
//   - Deletion with merging (collapsing) of two sibling leaves whose records fit in one
//     bucket, as "010" and "011" collapse into "01" in Figure 16.12 (p. 580)
//                                       -> DynamicHashFile::remove / collapse
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace dynamic_hash {

class DynamicHashFile {
public:
    using Key = std::uint64_t;
    using HashFunction = std::function<std::uint64_t(Key)>;

    // Directory node: internal (two children) or leaf (points to / owns a bucket of records).
    struct Node {
        std::unique_ptr<Node> left;   // 0 bit
        std::unique_ptr<Node> right;  // 1 bit
        std::vector<Key> bucket;      // the bucket a leaf points to
        bool is_leaf() const { return !left; }
    };

    // bucket_capacity = records per bucket; hash_bits = k bits per hash value. The default
    // hash function is h(K) = K mod 2^k, so precomputed k-bit hash values can be used as K.
    // The directory starts as a single leaf node with one empty bucket.
    DynamicHashFile(std::size_t bucket_capacity, unsigned hash_bits, HashFunction h = nullptr)
        : capacity_(bucket_capacity == 0 ? 1 : bucket_capacity),
          k_(hash_bits == 0 ? 1 : (hash_bits > 63 ? 63 : hash_bits)), h_(std::move(h)),
          root_(std::make_unique<Node>()) {}

    static std::uint64_t parse_bits(const std::string& bits) {
        std::uint64_t v = 0;
        for (char c : bits) {
            if (c != '0' && c != '1') throw std::invalid_argument("parse_bits: not a bit string");
            v = (v << 1) | static_cast<std::uint64_t>(c - '0');
        }
        return v;
    }

    std::uint64_t hash_value(Key K) const {
        const std::uint64_t h = h_ ? h_(K) : K;
        return h & ((std::uint64_t{1} << k_) - 1);
    }

    // Search: traverse the directory tree (0 = left, 1 = right) to a leaf, then search its
    // bucket. directory_nodes_visited() reports the number of tree nodes traversed.
    bool search(Key K) const {
        unsigned depth = 0;
        const Node* leaf = find_leaf(hash_value(K), depth);
        return std::find(leaf->bucket.begin(), leaf->bucket.end(), K) != leaf->bucket.end();
    }
    bool search_bits(const std::string& bits) const { return search(parse_bits(bits)); }

    // Insertion: if the leaf's bucket is full, the leaf becomes an internal node with two
    // new leaves and the records are redistributed on the next bit; repeated while the
    // target bucket is still full. At depth k no further bit exists, so the record is kept
    // in the bucket beyond its capacity (simplest option; the book does not cover it).
    bool insert(Key K) {
        if (search(K)) return false;
        const std::uint64_t h = hash_value(K);
        unsigned depth = 0;
        Node* node = find_leaf(h, depth);
        while (node->bucket.size() >= capacity_ && depth < k_) {
            split_leaf(*node, depth);
            node = bit(h, depth) ? node->right.get() : node->left.get();
            ++depth;
        }
        node->bucket.push_back(K);
        ++records_;
        return true;
    }
    bool insert_bits(const std::string& bits) { return insert(parse_bits(bits)); }

    // Deletion: remove the record, then walk up collapsing sibling leaves whose records fit
    // in one bucket into their parent (which becomes a leaf).
    bool remove(Key K) {
        const std::uint64_t h = hash_value(K);
        std::vector<Node*> path{root_.get()};
        unsigned depth = 0;
        while (!path.back()->is_leaf()) {
            path.push_back(bit(h, depth) ? path.back()->right.get() : path.back()->left.get());
            ++depth;
        }
        auto& recs = path.back()->bucket;
        const auto it = std::find(recs.begin(), recs.end(), K);
        if (it == recs.end()) return false;
        recs.erase(it);
        --records_;
        path.pop_back();
        while (!path.empty() && collapse(*path.back())) path.pop_back();
        return true;
    }
    bool remove_bits(const std::string& bits) { return remove(parse_bits(bits)); }

    // Split a leaf at the given depth into an internal node with two leaves (p. 580).
    void split_leaf(Node& leaf, unsigned depth) {
        if (!leaf.is_leaf() || depth >= k_) throw std::logic_error("split_leaf: cannot split");
        leaf.left = std::make_unique<Node>();
        leaf.right = std::make_unique<Node>();
        for (Key K : leaf.bucket)
            (bit(hash_value(K), depth) ? leaf.right : leaf.left)->bucket.push_back(K);
        leaf.bucket.clear();
    }

    // Collapse an internal node whose two children are leaves with records fitting in one
    // bucket. Returns true if it collapsed.
    bool collapse(Node& node) {
        if (node.is_leaf() || !node.left->is_leaf() || !node.right->is_leaf()) return false;
        if (node.left->bucket.size() + node.right->bucket.size() > capacity_) return false;
        node.bucket = node.left->bucket;
        for (Key K : node.right->bucket) node.bucket.push_back(K);
        node.left.reset();
        node.right.reset();
        return true;
    }

    // Number of buckets = number of leaf nodes.
    std::size_t num_buckets() const { return count(root_.get(), true); }
    std::size_t num_internal_nodes() const { return count(root_.get(), false); }
    std::size_t record_count() const { return records_; }
    // The implicit "global depth": depth of the deepest leaf (p. 580).
    unsigned max_depth() const { return height(root_.get()); }
    // The implicit "local depth" of the bucket holding hash value h(K).
    unsigned leaf_depth_of(Key K) const {
        unsigned depth = 0;
        find_leaf(hash_value(K), depth);
        return depth;
    }
    unsigned leaf_depth_of_bits(const std::string& bits) const { return leaf_depth_of(parse_bits(bits)); }
    // Number of directory nodes traversed (root to leaf inclusive) for K.
    std::size_t directory_nodes_visited(Key K) const { return leaf_depth_of(K) + 1u; }

    // Bit prefixes of all leaves from left to right, e.g. "000 001 01 10 110 111".
    std::string leaf_labels() const {
        std::vector<std::string> out;
        labels(root_.get(), "", out);
        std::string s;
        for (std::size_t i = 0; i < out.size(); ++i) s += (i ? " " : "") + (out[i].empty() ? "-" : out[i]);
        return s;
    }
    // Contents of the bucket holding K, sorted, as "{a,b}".
    std::string bucket_of_to_string(Key K) const {
        unsigned depth = 0;
        std::vector<Key> recs = find_leaf(hash_value(K), depth)->bucket;
        std::sort(recs.begin(), recs.end());
        std::ostringstream os;
        os << "{";
        for (std::size_t i = 0; i < recs.size(); ++i) os << (i ? "," : "") << recs[i];
        os << "}";
        return os.str();
    }

private:
    // i-th high-order bit (0-based) of a k-bit hash value.
    bool bit(std::uint64_t h, unsigned i) const { return (h >> (k_ - 1 - i)) & 1u; }

    const Node* find_leaf(std::uint64_t h, unsigned& depth) const {
        const Node* n = root_.get();
        depth = 0;
        while (!n->is_leaf()) {
            n = bit(h, depth) ? n->right.get() : n->left.get();
            ++depth;
        }
        return n;
    }
    Node* find_leaf(std::uint64_t h, unsigned& depth) {
        return const_cast<Node*>(static_cast<const DynamicHashFile*>(this)->find_leaf(h, depth));
    }

    static std::size_t count(const Node* n, bool leaves) {
        if (n->is_leaf()) return leaves ? 1u : 0u;
        return (leaves ? 0u : 1u) + count(n->left.get(), leaves) + count(n->right.get(), leaves);
    }
    static unsigned height(const Node* n) {
        if (n->is_leaf()) return 0;
        return 1 + std::max(height(n->left.get()), height(n->right.get()));
    }
    static void labels(const Node* n, const std::string& prefix, std::vector<std::string>& out) {
        if (n->is_leaf()) { out.push_back(prefix); return; }
        labels(n->left.get(), prefix + "0", out);
        labels(n->right.get(), prefix + "1", out);
    }

    std::size_t capacity_;
    unsigned k_;
    HashFunction h_;
    std::unique_ptr<Node> root_;
    std::size_t records_ = 0;
};

}  // namespace dynamic_hash
}  // namespace dbbook
