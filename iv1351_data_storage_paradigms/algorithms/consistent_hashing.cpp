// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 24: NOSQL Databases and Big Data Storage Systems
//
// Implemented algorithms:
//   - Deterministic hash function h(K): 64-bit FNV-1a (the book only requires some h(K);
//     FNV-1a is used instead of std::hash so placements are stable)  -> fnv1a
//   - Sharding (horizontal partitioning) by hashing: the location of the object with key K
//     is determined by h(K) (Section 24.1.2 item 5, p. 886); MongoDB hash partitioning of
//     shard keys into chunks (Section 24.3.3, p. 895)
//                                       -> HashSharding::shard_for / add_shard
//   - Sharding by range partitioning: location i holds the objects with
//     Kimin <= K <= Kimax (Section 24.1.2 item 5, p. 886); MongoDB range partitioning,
//     e.g. 1..10,000,000 into ten ranges (Section 24.3.3, p. 895); Hbase regions holding
//     ranges of lexicographically ordered row keys (Section 24.5.3, p. 903)
//                                       -> RangeSharding::add_range / shard_for / make_equal_ranges
//   - Query router: route a range query to the shards that hold the requested documents,
//     or to all shards when it cannot determine them (Section 24.3.3, p. 895)
//                                       -> RangeSharding::route_range_query,
//                                          HashSharding::route_range_query
//   - Voldemort consistent hashing (Section 24.4.2, pp. 897-899, Figure 24.2):
//       * hash values 0..Hmax = 2^n - 1 placed on a ring (p. 897) -> ConsistentHashRing::h / h_max
//       * each node at several pseudorandom ring positions, more positions for higher
//         capacity nodes (pp. 897-899)  -> ConsistentHashRing::add_node / add_node_at
//       * item (k, v) stored on the node whose position follows h(k) clockwise (p. 898)
//                                       -> ConsistentHashRing::node_for / node_for_hash
//       * replicas on successive (distinct) nodes clockwise (p. 899)
//                                       -> ConsistentHashRing::preference_list
//       * adding a node migrates only the items in its new ranges, possibly from several
//         existing nodes (range 4 of Figure 24.2(b), p. 899)
//                                       -> ConsistentHashRing::add_node / add_node_at (MigrationStats)
//       * node failure: its items go to the nodes that follow it on the ring (p. 899)
//                                       -> ConsistentHashRing::fail_node / remove_node
//       * ranges and share of the ring owned by each node (Figure 24.2, p. 898)
//                                       -> ConsistentHashRing::ranges_of / ownership_fraction
//       * basic operations s.put(k, v), v = s.get(k), s.delete(k) (p. 897)
//                                       -> ConsistentHashRing::put / get / delete_item
// Not modelled: versioning with vector clocks and read repair (p. 899); all replicas of a
// key hold the same value here because writes are applied to every replica synchronously.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace consistent {

// 64-bit FNV-1a: deterministic across platforms and runs.
inline std::uint64_t fnv1a(const std::string& s) {
    std::uint64_t h = 14695981039346656037ULL;  // offset basis
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}

// ---------------------------------------------------------------------------------------
// Hash-based sharding, Section 24.1.2 (p. 886) and MongoDB hash partitioning (p. 895):
// shard = h(K) mod N. This is the "naive" scheme that consistent hashing improves on:
// changing N reassigns most keys.
// ---------------------------------------------------------------------------------------
class HashSharding {
public:
    explicit HashSharding(std::size_t N) : N_(N == 0 ? 1 : N) {}

    std::size_t shards() const { return N_; }

    // Location of the object with key K is determined by h(K) (p. 886).
    std::size_t shard_for(const std::string& K) const {
        return static_cast<std::size_t>(fnv1a(K) % N_);
    }

    // Horizontal scaling (p. 894): one more shard; every key is re-hashed with the new N.
    void add_shard() { ++N_; }

    // Query router (p. 895): hash partitioning randomizes the keys, so a range query
    // cannot be narrowed down and is submitted to all shards.
    std::vector<std::size_t> route_range_query() const {
        std::vector<std::size_t> all(N_);
        for (std::size_t i = 0; i < N_; ++i) all[i] = i;
        return all;
    }

private:
    std::size_t N_;
};

// ---------------------------------------------------------------------------------------
// Range-based sharding, Section 24.1.2 (p. 886), MongoDB range partitioning (p. 895),
// Hbase regions (p. 903). Location i holds keys with Kimin <= K <= Kimax (inclusive, as
// in the book). Key needs operator<.
// ---------------------------------------------------------------------------------------
template <class Key>
class RangeSharding {
public:
    struct Range {
        Key k_min;
        Key k_max;
        std::string node;
    };

    // Adds location [k_min, k_max] stored at `node`; ranges must not overlap.
    std::size_t add_range(const Key& k_min, const Key& k_max, const std::string& node) {
        if (k_max < k_min) throw std::invalid_argument("RangeSharding: k_max < k_min");
        for (const Range& r : ranges_) {
            bool disjoint = k_max < r.k_min || r.k_max < k_min;
            if (!disjoint) throw std::invalid_argument("RangeSharding: overlapping ranges");
        }
        Range nr{k_min, k_max, node};
        auto pos = std::lower_bound(ranges_.begin(), ranges_.end(), nr,
                                    [](const Range& a, const Range& b) { return a.k_min < b.k_min; });
        pos = ranges_.insert(pos, nr);
        return static_cast<std::size_t>(pos - ranges_.begin());
    }

    // MongoDB example (p. 895): keys 1..10,000,000 into ten equal ranges. Integral keys only.
    // Any remainder goes to the last range (simplest deterministic choice).
    static RangeSharding make_equal_ranges(Key lo, Key hi, std::size_t n) {
        RangeSharding rs;
        if (n == 0 || hi < lo) return rs;
        Key width = static_cast<Key>((hi - lo + 1) / static_cast<Key>(n));
        if (width < 1) width = 1;
        Key start = lo;
        for (std::size_t i = 0; i < n && !(hi < start); ++i) {
            Key end = (i + 1 == n) ? hi : static_cast<Key>(start + width - 1);
            if (hi < end) end = hi;
            rs.add_range(start, end, "shard" + std::to_string(i));
            start = static_cast<Key>(end + 1);
        }
        return rs;
    }

    std::size_t shards() const { return ranges_.size(); }
    const Range& range(std::size_t i) const { return ranges_.at(i); }

    // Location i such that Kimin <= K <= Kimax (binary search on k_min).
    std::size_t shard_for(const Key& K) const {
        auto it = std::upper_bound(ranges_.begin(), ranges_.end(), K,
                                   [](const Key& k, const Range& r) { return k < r.k_min; });
        if (it == ranges_.begin()) throw std::out_of_range("RangeSharding: key below all ranges");
        --it;
        if (it->k_max < K) throw std::out_of_range("RangeSharding: key in no range");
        return static_cast<std::size_t>(it - ranges_.begin());
    }

    // Query router (p. 895): a range query lo <= K <= hi goes only to the shards whose
    // range intersects [lo, hi]; this is why range partitioning is preferred for range queries.
    std::vector<std::size_t> route_range_query(const Key& lo, const Key& hi) const {
        std::vector<std::size_t> out;
        for (std::size_t i = 0; i < ranges_.size(); ++i) {
            const Range& r = ranges_[i];
            if (!(hi < r.k_min) && !(r.k_max < lo)) out.push_back(i);
        }
        return out;
    }

private:
    std::vector<Range> ranges_;  // sorted by k_min
};

// ---------------------------------------------------------------------------------------
// Voldemort consistent hashing, Section 24.4.2 (pp. 897-899), Figure 24.2.
// ---------------------------------------------------------------------------------------
class ConsistentHashRing {
public:
    using Hash = std::uint64_t;

    // What a membership change did to the stored (k, v) items.
    struct MigrationStats {
        std::size_t keys_reassigned = 0;  // keys whose first (primary) node changed
        std::size_t replicas_copied = 0;  // copies created on nodes that newly hold a key
        std::size_t replicas_dropped = 0; // copies removed from nodes that no longer hold it
        std::size_t keys_lost = 0;        // keys with no surviving copy (fail_node only)
        std::map<std::string, std::size_t> moved_from;  // previous primary -> #keys reassigned
        std::map<std::string, std::size_t> moved_to;    // new primary -> #keys reassigned
    };

    // n_bits: hash values range over 0..Hmax = 2^n - 1 (p. 897), 1 <= n <= 64.
    // replicas: number of copies of each item on successive nodes (p. 899).
    explicit ConsistentHashRing(unsigned n_bits = 32, std::size_t replicas = 1)
        : n_bits_(n_bits < 1 ? 1 : (n_bits > 64 ? 64 : n_bits)), replicas_(replicas == 0 ? 1 : replicas) {}

    Hash h_max() const { return n_bits_ == 64 ? ~Hash{0} : ((Hash{1} << n_bits_) - 1); }
    std::size_t replicas() const { return replicas_; }

    // h(k) in 0..Hmax (p. 897).
    Hash h(const std::string& k) const { return fnv1a(k) & h_max(); }

    // Places node `name` at explicit ring positions (used to reproduce Figure 24.2).
    MigrationStats add_node_at(const std::string& name, const std::vector<Hash>& positions) {
        if (positions.empty()) throw std::invalid_argument("add_node_at: no positions");
        if (has_node(name)) throw std::invalid_argument("add_node_at: node already on ring");
        for (Hash p : positions) {
            if (p > h_max()) throw std::invalid_argument("add_node_at: position > Hmax");
            if (ring_.count(p)) throw std::invalid_argument("add_node_at: position taken");
        }
        std::set<Hash> uniq(positions.begin(), positions.end());
        if (uniq.size() != positions.size()) throw std::invalid_argument("add_node_at: duplicate position");
        auto before = snapshot_primaries();
        for (Hash p : positions) ring_[p] = name;
        return rebalance(before, "");
    }

    // Places node `name` at `locations` pseudorandom positions (p. 897); a higher capacity
    // node is given more locations (node C in Figure 24.2(a)). Position i is
    // h(name + "#" + i); on a collision the label is re-hashed with a "'" appended
    // (simplest deterministic probe).
    MigrationStats add_node(const std::string& name, std::size_t locations) {
        if (locations == 0) throw std::invalid_argument("add_node: locations must be > 0");
        if (locations > h_max() - ring_.size() + 1 && n_bits_ < 64)
            throw std::invalid_argument("add_node: ring too small");
        std::vector<Hash> pos;
        std::set<Hash> taken;
        for (std::size_t i = 0; i < locations; ++i) {
            std::string label = name + "#" + std::to_string(i);
            Hash p = h(label);
            while (ring_.count(p) || taken.count(p)) {
                label += "'";
                p = h(label);
            }
            taken.insert(p);
            pos.push_back(p);
        }
        return add_node_at(name, pos);
    }

    // Graceful removal: the node hands its items over before leaving, so nothing is lost;
    // its ranges are taken over by the nodes that follow its positions on the ring (p. 899).
    MigrationStats remove_node(const std::string& name) {
        if (!has_node(name)) throw std::invalid_argument("remove_node: unknown node");
        auto before = snapshot_primaries();
        auto all = all_items();  // includes the leaving node's copies
        erase_positions(name);
        return rebalance(before, "", &all);
    }

    // Failure: the node's copies are lost; the following nodes on the ring take over its
    // load (p. 899) and copies are re-created from surviving replicas.
    MigrationStats fail_node(const std::string& name) {
        if (!has_node(name)) throw std::invalid_argument("fail_node: unknown node");
        auto before = snapshot_primaries();
        std::set<std::string> keys_before;
        for (const auto& kv : before) keys_before.insert(kv.first);
        store_.erase(name);
        erase_positions(name);
        MigrationStats st = rebalance(before, name);
        auto after = all_items();
        for (const std::string& k : keys_before)
            if (!after.count(k)) ++st.keys_lost;
        return st;
    }

    bool has_node(const std::string& name) const {
        for (const auto& p : ring_)
            if (p.second == name) return true;
        return false;
    }

    std::vector<std::string> nodes() const {
        std::set<std::string> s;
        for (const auto& p : ring_) s.insert(p.second);
        return std::vector<std::string>(s.begin(), s.end());
    }

    std::vector<Hash> positions_of(const std::string& name) const {
        std::vector<Hash> out;
        for (const auto& p : ring_)
            if (p.second == name) out.push_back(p.first);
        return out;
    }

    // Node whose position follows hash value x clockwise (p. 898). A key hashing exactly
    // onto a node position belongs to that node (the book leaves ties open).
    std::string node_for_hash(Hash x) const {
        if (ring_.empty()) throw std::logic_error("ConsistentHashRing: empty ring");
        auto it = ring_.lower_bound(x);
        if (it == ring_.end()) it = ring_.begin();  // wrap around the circle
        return it->second;
    }

    std::string node_for(const std::string& key) const { return node_for_hash(h(key)); }

    // First `count` distinct nodes clockwise from x: replicas are placed on successive
    // nodes on the ring (p. 899); further positions of an already chosen node are skipped.
    std::vector<std::string> successors_for_hash(Hash x, std::size_t count) const {
        std::vector<std::string> out;
        if (ring_.empty()) return out;
        auto it = ring_.lower_bound(x);
        for (std::size_t step = 0; step < ring_.size() && out.size() < count; ++step) {
            if (it == ring_.end()) it = ring_.begin();
            if (std::find(out.begin(), out.end(), it->second) == out.end()) out.push_back(it->second);
            ++it;
        }
        return out;
    }

    // Nodes holding the replicas of key (first entry is the primary).
    std::vector<std::string> preference_list(const std::string& key) const {
        return successors_for_hash(h(key), replicas_);
    }

    // Arcs (start exclusive, end inclusive] whose hash values map to `name`; a wrapping arc
    // has start > end. A single position on the ring owns the whole circle.
    std::vector<std::pair<Hash, Hash>> ranges_of(const std::string& name) const {
        std::vector<std::pair<Hash, Hash>> out;
        for (auto it = ring_.begin(); it != ring_.end(); ++it) {
            if (it->second != name) continue;
            Hash prev = (it == ring_.begin()) ? std::prev(ring_.end())->first : std::prev(it)->first;
            out.emplace_back(prev, it->first);
        }
        return out;
    }

    // Fraction of all hash values mapped to `name` (capacity check for Figure 24.2(a)).
    double ownership_fraction(const std::string& name) const {
        if (ring_.empty()) return 0.0;
        if (ring_.size() == 1) return ring_.begin()->second == name ? 1.0 : 0.0;
        double total = 0.0;
        for (const auto& arc : ranges_of(name)) total += static_cast<double>((arc.second - arc.first) & h_max());
        return total / std::ldexp(1.0, static_cast<int>(n_bits_));
    }

    // --- basic Voldemort operations on store s (p. 897) ---

    // s.put(k, v): write the item on every node of its preference list.
    void put(const std::string& k, const std::string& v) {
        for (const std::string& n : preference_list(k)) store_[n][k] = v;
    }

    // v = s.get(k): read from the first node of the preference list that holds k.
    std::optional<std::string> get(const std::string& k) const {
        for (const std::string& n : preference_list(k)) {
            auto ns = store_.find(n);
            if (ns == store_.end()) continue;
            auto it = ns->second.find(k);
            if (it != ns->second.end()) return it->second;
        }
        return std::nullopt;
    }

    // s.delete(k): remove the item from all its replicas.
    bool delete_item(const std::string& k) {
        bool found = false;
        for (auto& ns : store_) found = ns.second.erase(k) > 0 || found;
        return found;
    }

    std::size_t item_count_on(const std::string& node) const {
        auto it = store_.find(node);
        return it == store_.end() ? 0 : it->second.size();
    }

    // Nodes that physically hold a copy of key.
    std::vector<std::string> nodes_holding(const std::string& k) const {
        std::vector<std::string> out;
        for (const auto& ns : store_)
            if (ns.second.count(k)) out.push_back(ns.first);
        return out;
    }

private:
    unsigned n_bits_;
    std::size_t replicas_;
    std::map<Hash, std::string> ring_;                                // position -> node
    std::map<std::string, std::map<std::string, std::string>> store_;  // node -> (k -> v)

    void erase_positions(const std::string& name) {
        for (auto it = ring_.begin(); it != ring_.end();) {
            if (it->second == name) it = ring_.erase(it);
            else ++it;
        }
    }

    // One value per stored key (all replicas agree; see file header).
    std::map<std::string, std::string> all_items() const {
        std::map<std::string, std::string> all;
        for (const auto& ns : store_)
            for (const auto& kv : ns.second) all.emplace(kv.first, kv.second);
        return all;
    }

    std::map<std::string, std::string> snapshot_primaries() const {
        std::map<std::string, std::string> prim;
        if (ring_.empty()) {
            for (const auto& kv : all_items()) prim[kv.first] = "";
            return prim;
        }
        for (const auto& kv : all_items()) prim[kv.first] = node_for(kv.first);
        return prim;
    }

    // Moves every stored item to its preference list under the current ring; records
    // which keys changed primary. Items stay where they are when the ring becomes empty.
    MigrationStats rebalance(const std::map<std::string, std::string>& primary_before,
                             const std::string& failed,
                             const std::map<std::string, std::string>* items = nullptr) {
        MigrationStats st;
        if (ring_.empty()) return st;
        const std::map<std::string, std::string> all = items ? *items : all_items();
        for (const auto& kv : all) {
            const std::string& k = kv.first;
            std::vector<std::string> want = preference_list(k);
            for (const std::string& n : want) {
                auto& ns = store_[n];
                if (!ns.count(k)) {
                    ns[k] = kv.second;
                    ++st.replicas_copied;
                }
            }
            for (auto& ns : store_) {
                if (std::find(want.begin(), want.end(), ns.first) != want.end()) continue;
                if (ns.second.erase(k)) ++st.replicas_dropped;
            }
            auto pb = primary_before.find(k);
            if (pb != primary_before.end() && pb->second != want.front()) {
                ++st.keys_reassigned;
                ++st.moved_from[pb->second];
                ++st.moved_to[want.front()];
            }
        }
        // Remove empty per-node stores of nodes no longer on the ring.
        for (auto it = store_.begin(); it != store_.end();) {
            if (it->second.empty() && (it->first == failed || !has_node(it->first))) it = store_.erase(it);
            else ++it;
        }
        return st;
    }
};

}  // namespace consistent
}  // namespace dbbook
