// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 28: Data Mining Concepts
//
// Implemented algorithms:
//   - Market-basket model, support and confidence of a rule LHS => RHS (Section 28.2.1,
//     pp. 1073-1074)              -> AssociationRules::support / confidence
//   - Algorithm 28.1 Apriori for frequent (large) itemsets (pp. 1075-1076): C1/L1, candidate
//     generation by combining members of Lk with k-1 items in common, pruning by downward
//     closure, one database scan per level
//                                 -> Apriori::run / apriori_gen / count / support
//   - Rule generation from large itemsets: for large X and Y subset of X, Z = X - Y,
//     Z => Y is valid if support(X)/support(Z) > minimum confidence (p. 1074, step 2)
//                                 -> AssociationRules::generate
//   - Sampling algorithm with the negative border (Section 28.2.3, pp. 1076-1077)
//                                 -> SamplingAlgorithm::negative_border / run
//   - FP-tree construction with item header table and node links (Section 28.2.4,
//     pp. 1077-1079, Figure 28.2)   -> FPTree::FPTree / insert_tree / header_table
//   - Algorithm 28.2 FP-growth with conditional pattern bases and conditional FP-trees
//     (pp. 1079-1080)              -> FPTree::fp_growth / conditional_pattern_base /
//                                    conditional_fp_tree
//   - Partition algorithm: local frequent itemsets per partition, union as global
//     candidates, second pass for global support (Section 28.2.5, p. 1081)
//                                 -> PartitionAlgorithm::run
//   - Algorithm 28.3 decision tree induction Build_tree with information gain
//     I(s1,...,sn), E(A), Gain(A) = I - E(A) (Section 28.3, pp. 1085-1088)
//                                 -> DecisionTree::I / E / Gain / Build_tree / predict /
//                                    to_string
//   - Euclidean distance and Algorithm 28.4 k-means with the squared-error criterion
//     (Section 28.4, pp. 1088-1090)  -> KMeans::Distance / run / Error
//   - Support of a sequence of itemsets (Section 28.5.1, p. 1091)
//                                 -> SequentialPatterns::is_subsequence / support
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace mining {

// An itemset (and a transaction's Items_bought) is a set of item names. std::set keeps the
// items in lexicographic order, which is the deterministic item order used throughout.
using Itemset = std::set<std::string>;
// Itemsets with their support counts (number of transactions containing them).
using ItemsetCounts = std::map<Itemset, std::size_t>;

// Tolerance used when comparing fractional supports against a fractional threshold.
constexpr double kSupportEpsilon = 1e-12;

inline std::string to_string(const Itemset& x) {
    std::string s = "{";
    for (const auto& i : x) s += (s.size() > 1 ? ", " : "") + i;
    return s + "}";
}

// "{bread}:2 {bread, cookies}:2 ..." in map order; used to compare results of algorithms.
inline std::string to_string(const ItemsetCounts& xs) {
    std::string s;
    for (const auto& kv : xs) s += (s.empty() ? "" : " ") + to_string(kv.first) + ":" + std::to_string(kv.second);
    return s;
}

inline bool contains(const Itemset& transaction, const Itemset& x) {
    return std::includes(transaction.begin(), transaction.end(), x.begin(), x.end());
}

inline Itemset set_union(const Itemset& a, const Itemset& b) {
    Itemset u = a;
    u.insert(b.begin(), b.end());
    return u;
}

inline Itemset set_difference(const Itemset& a, const Itemset& b) {
    Itemset d;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::inserter(d, d.end()));
    return d;
}

// Number of transactions in D containing every item of X (count(X)).
inline std::size_t count_in(const std::vector<Itemset>& D, const Itemset& X) {
    std::size_t c = 0;
    for (const auto& t : D)
        if (contains(t, X)) ++c;
    return c;
}

// Smallest count c with c/m >= mins: converts a fractional minimum support into the count
// form used by the FP-tree (p. 1077-1078: "the support is the count of transactions").
inline std::size_t min_support_count(std::size_t m, double mins) {
    std::size_t c = 0;
    while (c < m && static_cast<double>(c) / static_cast<double>(m) < mins - kSupportEpsilon) ++c;
    return c;
}

// ---------------------------------------------------------------------------------------
// Support and confidence (p. 1074) and rule generation from large itemsets (p. 1074).
// ---------------------------------------------------------------------------------------
class AssociationRules {
public:
    struct Rule {
        Itemset lhs;        // Z = X - Y
        Itemset rhs;        // Y
        double support;     // support(LHS u RHS)
        double confidence;  // support(LHS u RHS) / support(LHS)
    };

    // Support of an itemset: the fraction of transactions containing all of its items (p. 1074).
    static double support(const std::vector<Itemset>& D, const Itemset& itemset) {
        if (D.empty()) return 0.0;
        return static_cast<double>(count_in(D, itemset)) / static_cast<double>(D.size());
    }

    // Confidence of LHS => RHS = support(LHS u RHS) / support(LHS) (p. 1074).
    static double confidence(const std::vector<Itemset>& D, const Itemset& lhs, const Itemset& rhs) {
        const double s_lhs = support(D, lhs);
        return s_lhs == 0.0 ? 0.0 : support(D, set_union(lhs, rhs)) / s_lhs;
    }

    // Subproblem 2 (p. 1074): for each large itemset X and nonempty proper subset Y of X,
    // with Z = X - Y, the rule Z => Y is valid if support(X)/support(Z) > minimum confidence.
    // The book's strict ">" is kept. `large` must be downward closed (all subsets of a large
    // itemset present), which holds for the output of Apriori / FP-growth. Rules are listed
    // in itemset order of X, then by the bit mask choosing Y from X's sorted items.
    static std::vector<Rule> generate(const ItemsetCounts& large, std::size_t m, double min_confidence) {
        std::vector<Rule> rules;
        for (const auto& kv : large) {
            const std::vector<std::string> items(kv.first.begin(), kv.first.end());
            const std::size_t n = items.size();
            if (n < 2) continue;
            for (std::uint64_t mask = 1; mask + 1 < (std::uint64_t{1} << n); ++mask) {
                Itemset Y;
                for (std::size_t b = 0; b < n; ++b)
                    if (mask & (std::uint64_t{1} << b)) Y.insert(items[b]);
                const Itemset Z = set_difference(kv.first, Y);
                const auto z = large.find(Z);
                if (z == large.end() || z->second == 0) continue;
                const double conf = static_cast<double>(kv.second) / static_cast<double>(z->second);
                if (conf > min_confidence)
                    rules.push_back({Z, Y, static_cast<double>(kv.second) / static_cast<double>(m), conf});
            }
        }
        return rules;
    }

    // "{milk} => {juice}"
    static std::string to_string(const Rule& r) {
        return mining::to_string(r.lhs) + " => " + mining::to_string(r.rhs);
    }
};

// ---------------------------------------------------------------------------------------
// Algorithm 28.1 (p. 1075): Apriori algorithm for finding frequent (large) itemsets.
// ---------------------------------------------------------------------------------------
class Apriori {
public:
    // One level of the algorithm: candidates Ck with their counts and the large itemsets Lk.
    struct Level {
        std::size_t k;
        ItemsetCounts C;
        ItemsetCounts L;
    };

    // Input: database D of m transactions and a minimum support mins as a fraction of m.
    Apriori(std::vector<Itemset> D, double mins) : D_(std::move(D)), mins_(mins) {}

    // Runs Algorithm 28.1. levels() then holds C1/L1, C2/L2, ...; the last level is the one
    // whose L(k+1) was empty (termination = true), so it has an empty L.
    const std::vector<Level>& run() {
        levels_.clear();
        // Steps 1-2: one scan counting count(ij) for every individual item; C1 = all items.
        Level first{1, {}, {}};
        for (const auto& t : D_)
            for (const auto& i : t) ++first.C[Itemset{i}];
        // Step 3: L1 = items of C1 with support(ij) >= mins.
        for (const auto& kv : first.C)
            if (is_large(kv.second)) first.L.insert(kv);
        levels_.push_back(first);
        // Step 4: k = 1; repeat ... until termination.
        std::size_t k = 1;
        bool termination = levels_.back().L.empty();
        while (!termination) {
            Level next{k + 1, {}, {}};  // repeat-step 1: L(k+1) = empty set
            // Repeat-steps 2-3: join and prune (apriori_gen).
            for (const auto& c : apriori_gen(levels_.back().L, k)) next.C[c] = 0;
            // Repeat-step 4: one scan of the database counting every member of C(k+1).
            for (const auto& t : D_)
                for (auto& kv : next.C)
                    if (contains(t, kv.first)) ++kv.second;
            for (const auto& kv : next.C)
                if (is_large(kv.second)) next.L.insert(kv);
            // Repeat-step 5.
            termination = next.L.empty();
            levels_.push_back(next);
            if (!termination) ++k;
        }
        return levels_;
    }

    // Repeat-steps 2-3 (p. 1076). Step 2: combine members of Lk that have k-1 items in common
    // (their union has k+1 items). Step 3: keep only those whose every k-subset is in Lk
    // (downward closure).
    static std::set<Itemset> apriori_gen(const ItemsetCounts& Lk, std::size_t k) {
        std::set<Itemset> C;
        for (auto a = Lk.begin(); a != Lk.end(); ++a) {
            for (auto b = std::next(a); b != Lk.end(); ++b) {
                Itemset u = set_union(a->first, b->first);
                if (u.size() != k + 1) continue;
                bool all_subsets_large = true;
                for (const auto& i : u) {
                    Itemset sub = u;
                    sub.erase(i);
                    if (!Lk.count(sub)) { all_subsets_large = false; break; }
                }
                if (all_subsets_large) C.insert(std::move(u));
            }
        }
        return C;
    }

    const std::vector<Level>& levels() const { return levels_; }

    // Lk for k >= 1 (empty if the algorithm did not reach level k).
    ItemsetCounts large_itemsets(std::size_t k) const {
        for (const auto& l : levels_)
            if (l.k == k) return l.L;
        return {};
    }

    // L1 u L2 u ... u Lk with their counts.
    ItemsetCounts frequent_itemsets() const {
        ItemsetCounts all;
        for (const auto& l : levels_) all.insert(l.L.begin(), l.L.end());
        return all;
    }

    std::size_t count(const Itemset& x) const { return count_in(D_, x); }
    double support(const Itemset& x) const { return AssociationRules::support(D_, x); }
    std::size_t m() const { return D_.size(); }

private:
    // support = count / m >= mins (with a tiny tolerance for the floating-point division).
    bool is_large(std::size_t c) const {
        return !D_.empty() &&
               static_cast<double>(c) / static_cast<double>(D_.size()) >= mins_ - kSupportEpsilon;
    }

    std::vector<Itemset> D_;
    double mins_;
    std::vector<Level> levels_;
};

// ---------------------------------------------------------------------------------------
// Section 28.2.3 (pp. 1076-1077): sampling algorithm with the negative border.
// ---------------------------------------------------------------------------------------
class SamplingAlgorithm {
public:
    // mins is the real minimum support; lowered_mins is the lowered minimum support used on
    // the sample to obtain a superset of the frequent itemsets (p. 1077).
    SamplingAlgorithm(std::vector<Itemset> D, double mins, double lowered_mins)
        : D_(std::move(D)), mins_(mins), lowered_mins_(lowered_mins) {}

    // Negative border of S with respect to the set of items I (p. 1077): the minimal itemsets
    // of PowerSet(I) not in S, i.e. X not in S whose every subset of size |X|-1 is in S
    // (every 1-itemset of I that is not in S belongs to it). S is assumed downward closed.
    static std::set<Itemset> negative_border(const std::set<Itemset>& S, const Itemset& I) {
        std::set<Itemset> border;
        std::map<std::size_t, std::set<Itemset>> by_size;
        std::size_t max_size = 0;
        for (const auto& x : S) {
            by_size[x.size()].insert(x);
            max_size = std::max(max_size, x.size());
        }
        for (const auto& i : I)
            if (!S.count(Itemset{i})) border.insert(Itemset{i});
        for (std::size_t k = 2; k <= max_size + 1; ++k) {
            const auto& prev = by_size[k - 1];
            for (auto a = prev.begin(); a != prev.end(); ++a) {
                for (auto b = std::next(a); b != prev.end(); ++b) {
                    Itemset u = set_union(*a, *b);
                    if (u.size() != k || S.count(u)) continue;
                    bool minimal = true;
                    for (const auto& i : u) {
                        Itemset sub = u;
                        sub.erase(i);
                        if (!S.count(sub)) { minimal = false; break; }
                    }
                    if (minimal) border.insert(std::move(u));
                }
            }
        }
        return border;
    }

    // Runs the sampling algorithm on the sample given by transaction indices (the book's
    // sample is chosen at random; passing indices keeps runs deterministic).
    //  1. Apriori on the sample with lowered_mins gives S (superset of the frequent itemsets).
    //  2. One scan of the whole database counts S and its negative border; those with
    //     support >= mins are frequent.
    //  3. If an itemset of the negative border is frequent, a superset of it may also be
    //     frequent and another pass is needed (p. 1077). The book does not spell out that pass;
    //     here each extra pass counts the negative border of the frequent itemsets found so far
    //     and stops when no border itemset is frequent (then no frequent itemset is missed).
    const ItemsetCounts& run(const std::vector<std::size_t>& sample_indices) {
        std::vector<Itemset> sample;
        for (auto i : sample_indices) sample.push_back(D_.at(i));
        Apriori on_sample(sample, lowered_mins_);
        on_sample.run();
        sample_frequent_.clear();
        for (const auto& kv : on_sample.frequent_itemsets()) sample_frequent_.insert(kv.first);

        Itemset I;
        for (const auto& t : D_) I.insert(t.begin(), t.end());
        first_border_ = negative_border(sample_frequent_, I);

        frequent_.clear();
        passes_ = 1;
        bool border_hit = false;
        for (const auto& x : sample_frequent_) {
            const std::size_t c = count_in(D_, x);
            if (is_large(c)) frequent_[x] = c;
        }
        for (const auto& x : first_border_) {
            const std::size_t c = count_in(D_, x);
            if (is_large(c)) { frequent_[x] = c; border_hit = true; }
        }
        missed_in_sample_ = border_hit;
        while (border_hit) {
            ++passes_;
            border_hit = false;
            std::set<Itemset> F;
            for (const auto& kv : frequent_) F.insert(kv.first);
            for (const auto& x : negative_border(F, I)) {
                const std::size_t c = count_in(D_, x);
                if (is_large(c)) { frequent_[x] = c; border_hit = true; }
            }
        }
        return frequent_;
    }

    const std::set<Itemset>& sample_frequent() const { return sample_frequent_; }
    const std::set<Itemset>& first_negative_border() const { return first_border_; }
    const ItemsetCounts& frequent_itemsets() const { return frequent_; }
    bool missed_in_sample() const { return missed_in_sample_; }
    std::size_t passes() const { return passes_; }

private:
    bool is_large(std::size_t c) const {
        return !D_.empty() &&
               static_cast<double>(c) / static_cast<double>(D_.size()) >= mins_ - kSupportEpsilon;
    }

    std::vector<Itemset> D_;
    double mins_;
    double lowered_mins_;
    std::set<Itemset> sample_frequent_;
    std::set<Itemset> first_border_;
    ItemsetCounts frequent_;
    bool missed_in_sample_ = false;
    std::size_t passes_ = 0;
};

// ---------------------------------------------------------------------------------------
// Section 28.2.5 (p. 1081): partition algorithm.
// ---------------------------------------------------------------------------------------
class PartitionAlgorithm {
public:
    // p nonoverlapping partitions; partition i holds transactions [i*m/p, (i+1)*m/p)
    // (contiguous, nearly equal sizes; the book leaves the partitioning open).
    PartitionAlgorithm(std::vector<Itemset> D, double mins, std::size_t p)
        : D_(std::move(D)), mins_(mins), p_(p == 0 ? 1 : p) {}

    const ItemsetCounts& run() {
        local_frequent_.clear();
        global_candidates_.clear();
        frequent_.clear();
        const std::size_t m = D_.size();
        // Pass one: local frequent itemsets per partition (Apriori in main memory) with the
        // minimum support taken relative to the partition size.
        for (std::size_t i = 0; i < p_; ++i) {
            std::vector<Itemset> part(D_.begin() + static_cast<std::ptrdiff_t>(i * m / p_),
                                      D_.begin() + static_cast<std::ptrdiff_t>((i + 1) * m / p_));
            Apriori local(part, mins_);
            local.run();
            local_frequent_.push_back(local.frequent_itemsets());
            // Union of all local frequent itemsets = global candidate frequent itemsets.
            for (const auto& kv : local_frequent_.back()) global_candidates_.insert(kv.first);
        }
        // Pass two: actual support of every global candidate over the whole database
        // (removes the false positives; there are no false negatives).
        for (const auto& x : global_candidates_) {
            const std::size_t c = count_in(D_, x);
            if (m > 0 && static_cast<double>(c) / static_cast<double>(m) >= mins_ - kSupportEpsilon)
                frequent_[x] = c;
        }
        return frequent_;
    }

    const std::vector<ItemsetCounts>& local_frequent_itemsets() const { return local_frequent_; }
    const std::set<Itemset>& global_candidates() const { return global_candidates_; }
    const ItemsetCounts& frequent_itemsets() const { return frequent_; }

private:
    std::vector<Itemset> D_;
    double mins_;
    std::size_t p_;
    std::vector<ItemsetCounts> local_frequent_;
    std::set<Itemset> global_candidates_;
    ItemsetCounts frequent_;
};

// ---------------------------------------------------------------------------------------
// Section 28.2.4 (pp. 1077-1080): FP-tree and Algorithm 28.2 FP-growth.
// ---------------------------------------------------------------------------------------
class FPTree {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    struct Node {
        std::string item;                   // "" for the NULL root
        std::size_t count = 0;
        std::size_t parent = npos;
        std::vector<std::size_t> children;  // in creation order
        std::size_t node_link = npos;       // next node with the same item
    };

    // Item header table entry: item identifier, support count, node link (p. 1078).
    struct HeaderEntry {
        std::string item;
        std::size_t support = 0;
        std::size_t node_link = npos;  // first node of the item's node-link list
        std::size_t last = npos;       // last node of that list (for appending)
    };

    // A (prefix) path with a count, as in a conditional pattern base.
    using WeightedPath = std::pair<std::vector<std::string>, std::size_t>;

    // Builds the FP-tree of database D with minimum support count min_count (p. 1078).
    FPTree(const std::vector<Itemset>& D, std::size_t min_count) : min_count_(min_count) {
        std::vector<WeightedPath> w;
        for (const auto& t : D) w.push_back({std::vector<std::string>(t.begin(), t.end()), 1});
        construct(w);
    }

    // Builds an FP-tree from weighted paths (used for conditional FP-trees: each prefix path
    // of the conditional pattern base is inserted with its count instead of 1).
    static FPTree from_weighted(const std::vector<WeightedPath>& paths, std::size_t min_count) {
        FPTree t;
        t.min_count_ = min_count;
        t.construct(paths);
        return t;
    }

    // Recursive insertion of (head, tail) starting at node N (p. 1078, steps 1-2). The book
    // says "increment the count associated with node N"; the node incremented is N's child
    // labelled head. A new node is appended to the end of its item's node-link list.
    void insert_tree(const std::vector<std::string>& sorted, std::size_t pos, std::size_t N, std::size_t w) {
        if (pos >= sorted.size()) return;
        const std::string& head = sorted[pos];
        std::size_t child = npos;
        for (auto c : nodes_[N].children)
            if (nodes_[c].item == head) { child = c; break; }
        if (child != npos) {
            nodes_[child].count += w;
        } else {
            child = nodes_.size();
            Node n;
            n.item = head;
            n.count = w;
            n.parent = N;
            nodes_.push_back(n);
            nodes_[N].children.push_back(child);
            HeaderEntry& h = header_[rank_.at(head)];
            if (h.node_link == npos) h.node_link = child;
            else nodes_[h.last].node_link = child;
            h.last = child;
        }
        insert_tree(sorted, pos + 1, child, w);  // step 2: repeat with the tail
    }

    const std::vector<HeaderEntry>& header_table() const { return header_; }
    const std::vector<Node>& nodes() const { return nodes_; }
    std::size_t root() const { return 0; }
    std::size_t min_count() const { return min_count_; }
    bool empty() const { return nodes_.size() <= 1; }

    // True if no node has more than one child (the tree is a single path P).
    bool is_single_path() const {
        for (const auto& n : nodes_)
            if (n.children.size() > 1) return false;
        return true;
    }

    // Counts of the nodes on the node-link list of an item, in list order.
    std::vector<std::size_t> node_link_counts(const std::string& item) const {
        std::vector<std::size_t> out;
        const auto r = rank_.find(item);
        if (r == rank_.end()) return out;
        for (auto n = header_[r->second].node_link; n != npos; n = nodes_[n].node_link)
            out.push_back(nodes_[n].count);
        return out;
    }

    // Conditional pattern base of an item (p. 1079): the prefix paths (root-first order) of
    // every node on the item's node-link list, each with the count of that node. Empty
    // prefixes are not included.
    std::vector<WeightedPath> conditional_pattern_base(const std::string& item) const {
        std::vector<WeightedPath> base;
        const auto r = rank_.find(item);
        if (r == rank_.end()) return base;
        for (auto n = header_[r->second].node_link; n != npos; n = nodes_[n].node_link) {
            std::vector<std::string> prefix;
            for (auto p = nodes_[n].parent; p != npos && p != 0; p = nodes_[p].parent)
                prefix.push_back(nodes_[p].item);
            std::reverse(prefix.begin(), prefix.end());
            if (!prefix.empty()) base.push_back({prefix, nodes_[n].count});
        }
        return base;
    }

    // Conditional FP-tree of an item: the FP-tree of its conditional pattern base with the
    // same minimum support count.
    FPTree conditional_fp_tree(const std::string& item) const {
        return from_weighted(conditional_pattern_base(item), min_count_);
    }

    // Algorithm 28.2 (p. 1079): FP-growth(tree, NULL). Returns every frequent pattern with its
    // support count.
    ItemsetCounts fp_growth() const {
        ItemsetCounts out;
        fp_growth(Itemset{}, out);
        return out;
    }

    // procedure FP-growth(tree, alpha)
    void fp_growth(const Itemset& alpha, ItemsetCounts& out) const {
        if (is_single_path()) {
            // For each combination beta of the nodes in the path, generate beta u alpha with
            // support = minimum support of the nodes in beta.
            std::vector<std::size_t> path;
            for (std::size_t n = 0; !nodes_[n].children.empty();) {
                n = nodes_[n].children.front();
                path.push_back(n);
            }
            const std::size_t len = path.size();
            for (std::uint64_t mask = 1; mask < (std::uint64_t{1} << len); ++mask) {
                Itemset pattern = alpha;
                std::size_t sup = npos;
                for (std::size_t b = 0; b < len; ++b) {
                    if (!(mask & (std::uint64_t{1} << b))) continue;
                    pattern.insert(nodes_[path[b]].item);
                    sup = std::min(sup, nodes_[path[b]].count);
                }
                out[pattern] = sup;
            }
            return;
        }
        // Else: items of the header in order of lowest support, i.e. from the last entry of
        // the table to the first (p. 1080).
        for (auto h = header_.rbegin(); h != header_.rend(); ++h) {
            Itemset beta = alpha;
            beta.insert(h->item);
            out[beta] = h->support;  // beta = i u alpha with support = i.support
            const FPTree beta_tree = conditional_fp_tree(h->item);
            if (!beta_tree.empty()) beta_tree.fp_growth(beta, out);
        }
    }

    // "milk:3 bread:2 cookies:2 juice:2"
    std::string header_to_string() const {
        std::string s;
        for (const auto& h : header_) s += (s.empty() ? "" : " ") + h.item + ":" + std::to_string(h.support);
        return s;
    }

    // Indented tree: "NULL" then one "item:count" line per node, two spaces per depth.
    std::string to_string() const {
        std::string s = "NULL\n";
        print(0, 0, s);
        return s;
    }

private:
    FPTree() = default;

    void construct(const std::vector<WeightedPath>& paths) {
        nodes_.assign(1, Node{});  // the NULL root
        header_.clear();
        rank_.clear();
        // First scan: support counts of the 1-itemsets.
        std::map<std::string, std::size_t> sup;
        for (const auto& p : paths)
            for (const auto& i : p.first) sup[i] += p.second;
        // Frequent 1-itemsets sorted in nonincreasing order of support; ties are broken by
        // item name (this reproduces the book's milk, bread, cookies, juice order).
        for (const auto& kv : sup)
            if (kv.second >= min_count_) header_.push_back({kv.first, kv.second, npos, npos});
        std::stable_sort(header_.begin(), header_.end(),
                         [](const HeaderEntry& a, const HeaderEntry& b) { return a.support > b.support; });
        for (std::size_t r = 0; r < header_.size(); ++r) rank_[header_[r].item] = r;
        // Second scan: the frequent items of each transaction in header order, inserted.
        for (const auto& p : paths) {
            std::vector<std::string> sorted;
            for (const auto& i : p.first)
                if (rank_.count(i)) sorted.push_back(i);
            std::sort(sorted.begin(), sorted.end(),
                      [this](const std::string& a, const std::string& b) { return rank_.at(a) < rank_.at(b); });
            sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
            insert_tree(sorted, 0, 0, p.second);
        }
    }

    void print(std::size_t n, std::size_t depth, std::string& s) const {
        for (auto c : nodes_[n].children) {
            s += std::string(2 * (depth + 1), ' ') + nodes_[c].item + ":" + std::to_string(nodes_[c].count) + "\n";
            print(c, depth + 1, s);
        }
    }

    std::size_t min_count_ = 0;
    std::vector<Node> nodes_;
    std::vector<HeaderEntry> header_;
    std::map<std::string, std::size_t> rank_;  // item -> index in header_
};

// ---------------------------------------------------------------------------------------
// Section 28.3 (pp. 1085-1088): Algorithm 28.3 decision tree induction (information gain).
// ---------------------------------------------------------------------------------------
class DecisionTree {
public:
    struct Record {
        std::string rid;                                 // record identifier (not used to split)
        std::map<std::string, std::string> values;       // attribute -> value
        std::string class_label;                         // e.g. Loanworthy
    };

    struct Node {
        bool leaf = false;
        std::string attribute;                                      // label of an inner node
        std::string class_label;                                    // label of a leaf
        std::vector<std::pair<std::string, std::size_t>> branches;  // Ai = vj -> child
        std::vector<std::string> rids;                              // records reaching a leaf
        std::string majority;                                       // majority class here
    };

    // domains: the known values of each attribute, in branch order. Attributes without a
    // given domain use the values of the training data in order of first appearance.
    explicit DecisionTree(std::map<std::string, std::vector<std::string>> domains = {})
        : domains_(std::move(domains)) {}

    // I(s1, ..., sn) = - sum pi log2 pi with pi = si / s (p. 1086); 0 log 0 is taken as 0.
    static double I(const std::vector<std::size_t>& s) {
        std::size_t total = 0;
        for (auto x : s) total += x;
        if (total == 0) return 0.0;
        double info = 0.0;
        for (auto x : s) {
            if (x == 0) continue;
            const double p = static_cast<double>(x) / static_cast<double>(total);
            info -= p * std::log2(p);
        }
        return info;
    }

    // I(s1, ..., sn) of a set of records, one si per class label.
    double I(const std::vector<Record>& records) const { return I(class_counts(records)); }

    // E(A) = sum_j (s1j + ... + snj)/s * I(s1j, ..., snj) (p. 1086).
    double E(const std::vector<Record>& records, const std::string& A) const {
        if (records.empty()) return 0.0;
        double e = 0.0;
        for (const auto& v : domain(A)) {
            const auto Sj = subset(records, A, v);
            e += static_cast<double>(Sj.size()) / static_cast<double>(records.size()) * I(Sj);
        }
        return e;
    }

    // Gain(A) = I(s1, ..., sn) - E(A) (p. 1087).
    double Gain(const std::vector<Record>& records, const std::string& A) const {
        return I(records) - E(records, A);
    }

    // Builds the tree from the training data. The class labels are ordered by first
    // appearance in the training data; the domains of attributes without a given domain are
    // collected here.
    void build(const std::vector<Record>& records, const std::vector<std::string>& attributes) {
        nodes_.clear();
        classes_.clear();
        for (const auto& r : records)
            if (std::find(classes_.begin(), classes_.end(), r.class_label) == classes_.end())
                classes_.push_back(r.class_label);
        for (const auto& a : attributes) {
            auto& d = domains_[a];
            if (!d.empty()) continue;
            for (const auto& r : records) {
                const auto it = r.values.find(a);
                if (it != r.values.end() && std::find(d.begin(), d.end(), it->second) == d.end())
                    d.push_back(it->second);
            }
        }
        root_ = Build_tree(records, attributes);
    }

    // procedure Build_tree(records, attributes) of Algorithm 28.3 (p. 1086). Returns the index
    // of the created node N.
    std::size_t Build_tree(const std::vector<Record>& records, const std::vector<std::string>& attributes) {
        const std::size_t N = new_node();  // create a node N
        nodes_[N].majority = majority_class(records);
        // If all records belong to the same class C, return N as a leaf with class label C.
        bool same = !records.empty();
        for (const auto& r : records) same = same && r.class_label == records.front().class_label;
        if (same) return make_leaf(N, records.front().class_label, records);
        // If attributes is empty, return N as a leaf labelled with the majority class.
        if (attributes.empty() || records.empty()) return make_leaf(N, nodes_[N].majority, records);
        // Select the attribute Ai with the highest information gain. Ties: the first one in
        // the attributes list wins.
        std::size_t best = 0;
        double best_gain = Gain(records, attributes[0]);
        for (std::size_t a = 1; a < attributes.size(); ++a) {
            const double g = Gain(records, attributes[a]);
            if (g > best_gain + kSupportEpsilon) { best = a; best_gain = g; }
        }
        const std::string Ai = attributes[best];
        nodes_[N].attribute = Ai;  // label node N with Ai
        std::vector<std::string> rest = attributes;
        rest.erase(rest.begin() + static_cast<std::ptrdiff_t>(best));
        // For each known value vj of Ai: add a branch for Ai = vj with Sj = records where
        // Ai = vj. If Sj is empty, the branch gets a leaf with the majority class of the
        // records at N (the book's "and return L" is read as finishing this branch only).
        for (const auto& v : domain(Ai)) {
            const auto Sj = subset(records, Ai, v);
            std::size_t child;
            if (Sj.empty()) {
                child = new_node();
                nodes_[child].majority = nodes_[N].majority;
                make_leaf(child, nodes_[N].majority, Sj);
            } else {
                child = Build_tree(Sj, rest);
            }
            nodes_[N].branches.push_back({v, child});
        }
        return N;
    }

    // Classifies a new record by following the branches from the root. If the record has a
    // value with no branch, the majority class of the node reached is returned.
    std::string predict(const std::map<std::string, std::string>& values) const {
        if (nodes_.empty()) return "";
        std::size_t n = root_;
        while (!nodes_[n].leaf) {
            const auto it = values.find(nodes_[n].attribute);
            std::size_t next = npos;
            if (it != values.end())
                for (const auto& b : nodes_[n].branches)
                    if (b.first == it->second) next = b.second;
            if (next == npos) return nodes_[n].majority;
            n = next;
        }
        return nodes_[n].class_label;
    }

    // Prints the tree; inner nodes show their attribute, leaves "class {RIDs}" as in
    // Figure 28.7 (p. 1088), e.g.
    //   Salary
    //     <20K: no {4,5}
    //     20K...50K: Age
    //       <25: no {3}
    // ...
    std::string to_string() const {
        if (nodes_.empty()) return "";
        std::string s = label(root_) + "\n";
        print(root_, 1, s);
        return s;
    }

    const std::vector<Node>& nodes() const { return nodes_; }
    std::size_t root() const { return root_; }

private:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    std::size_t new_node() {
        nodes_.push_back(Node{});
        return nodes_.size() - 1;
    }

    std::size_t make_leaf(std::size_t n, const std::string& c, const std::vector<Record>& records) {
        nodes_[n].leaf = true;
        nodes_[n].class_label = c;
        for (const auto& r : records) nodes_[n].rids.push_back(r.rid);
        return n;
    }

    std::vector<std::string> domain(const std::string& A) const {
        const auto it = domains_.find(A);
        return it == domains_.end() ? std::vector<std::string>{} : it->second;
    }

    static std::vector<Record> subset(const std::vector<Record>& records, const std::string& A, const std::string& v) {
        std::vector<Record> Sj;
        for (const auto& r : records) {
            const auto it = r.values.find(A);
            if (it != r.values.end() && it->second == v) Sj.push_back(r);
        }
        return Sj;
    }

    // s1, ..., sn in the order of classes_ (labels unseen in training are appended).
    std::vector<std::size_t> class_counts(const std::vector<Record>& records) const {
        std::vector<std::string> labels = classes_;
        std::vector<std::size_t> s(labels.size(), 0);
        for (const auto& r : records) {
            auto it = std::find(labels.begin(), labels.end(), r.class_label);
            if (it == labels.end()) {
                labels.push_back(r.class_label);
                s.push_back(0);
                it = labels.end() - 1;
            }
            ++s[static_cast<std::size_t>(it - labels.begin())];
        }
        return s;
    }

    // Majority class; ties go to the class that appears first in the training data.
    std::string majority_class(const std::vector<Record>& records) const {
        const auto s = class_counts(records);
        std::size_t best = 0;
        for (std::size_t i = 1; i < s.size(); ++i)
            if (s[i] > s[best]) best = i;
        if (best < classes_.size()) return classes_[best];
        return records.empty() ? std::string{} : records.front().class_label;
    }

    std::string label(std::size_t n) const {
        const Node& x = nodes_[n];
        if (!x.leaf) return x.attribute;
        std::string s = x.class_label + " {";
        for (std::size_t i = 0; i < x.rids.size(); ++i) s += (i ? "," : "") + x.rids[i];
        return s + "}";
    }

    void print(std::size_t n, std::size_t depth, std::string& s) const {
        for (const auto& b : nodes_[n].branches) {
            s += std::string(2 * depth, ' ') + b.first + ": " + label(b.second) + "\n";
            print(b.second, depth + 1, s);
        }
    }

    std::map<std::string, std::vector<std::string>> domains_;
    std::vector<std::string> classes_;
    std::vector<Node> nodes_;
    std::size_t root_ = 0;
};

// ---------------------------------------------------------------------------------------
// Section 28.4 (pp. 1088-1090): Euclidean distance and Algorithm 28.4 k-means.
// ---------------------------------------------------------------------------------------
class KMeans {
public:
    using Point = std::vector<double>;

    // State after one pass of the repeat loop: the cluster of every record and the
    // recalculated means.
    struct Iteration {
        std::vector<std::size_t> assignment;
        std::vector<Point> means;
    };

    // Database D of m records r1, ..., rm (numeric attributes only) and k clusters.
    KMeans(std::vector<Point> D, std::size_t k) : D_(std::move(D)), k_(k) {}

    // Distance(rj, rk) = sqrt(|rj1 - rk1|^2 + ... + |rjn - rkn|^2) (p. 1088).
    static double Distance(const Point& a, const Point& b) {
        double s = 0.0;
        for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) s += (a[i] - b[i]) * (a[i] - b[i]);
        return std::sqrt(s);
    }

    // "Randomly choose k records" (p. 1089): k distinct record indices drawn with a seeded
    // std::mt19937 (partial Fisher-Yates), so a run is reproducible.
    static std::vector<std::size_t> random_initial_records(std::size_t m, std::size_t k, std::uint32_t seed) {
        std::vector<std::size_t> idx(m);
        for (std::size_t i = 0; i < m; ++i) idx[i] = i;
        std::mt19937 gen(seed);
        for (std::size_t i = 0; i < k && i < m; ++i) {
            const std::size_t j = i + static_cast<std::size_t>(gen() % (m - i));
            std::swap(idx[i], idx[j]);
        }
        idx.resize(std::min(k, m));
        return idx;
    }

    // Algorithm 28.4 (p. 1089) starting from the given records as centroids:
    //   repeat
    //     assign each record to the cluster whose centroid (mean) is nearest
    //       (ties: the lowest cluster number);
    //     recalculate the mean of each cluster (an empty cluster keeps its mean);
    //   until no change (no record changes cluster).
    // max_iterations is only a safety bound; the book's algorithm always converges.
    void run(const std::vector<std::size_t>& initial_records, std::size_t max_iterations = 1000) {
        means_.clear();
        for (std::size_t i = 0; i < k_ && i < initial_records.size(); ++i) means_.push_back(D_.at(initial_records[i]));
        iterations_.clear();
        assignment_.assign(D_.size(), npos);
        for (std::size_t it = 0; it < max_iterations; ++it) {
            std::vector<std::size_t> next(D_.size(), 0);
            for (std::size_t r = 0; r < D_.size(); ++r) {
                for (std::size_t c = 1; c < means_.size(); ++c)
                    if (Distance(D_[r], means_[c]) < Distance(D_[r], means_[next[r]])) next[r] = c;
            }
            const bool change = next != assignment_;
            assignment_ = next;
            recalculate_means();
            iterations_.push_back({assignment_, means_});
            if (!change) break;
        }
    }

    // Error = sum_i sum_{rj in Ci} Distance(rj, mi)^2 (p. 1089).
    double Error() const {
        double e = 0.0;
        for (std::size_t r = 0; r < D_.size(); ++r)
            if (assignment_[r] < means_.size()) {
                const double d = Distance(D_[r], means_[assignment_[r]]);
                e += d * d;
            }
        return e;
    }

    const std::vector<Iteration>& iterations() const { return iterations_; }
    const std::vector<std::size_t>& assignment() const { return assignment_; }
    const std::vector<Point>& means() const { return means_; }

    // Record indices of each cluster C1, ..., Ck.
    std::vector<std::vector<std::size_t>> clusters() const {
        std::vector<std::vector<std::size_t>> c(means_.size());
        for (std::size_t r = 0; r < assignment_.size(); ++r)
            if (assignment_[r] < c.size()) c[assignment_[r]].push_back(r);
        return c;
    }

private:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    // Ci = (1/n sum rj1, ..., 1/n sum rjm) over the n records rj in Ci (p. 1090).
    void recalculate_means() {
        for (std::size_t c = 0; c < means_.size(); ++c) {
            Point sum(means_[c].size(), 0.0);
            std::size_t n = 0;
            for (std::size_t r = 0; r < D_.size(); ++r) {
                if (assignment_[r] != c) continue;
                ++n;
                for (std::size_t i = 0; i < sum.size() && i < D_[r].size(); ++i) sum[i] += D_[r][i];
            }
            if (n == 0) continue;
            for (auto& x : sum) x /= static_cast<double>(n);
            means_[c] = sum;
        }
    }

    std::vector<Point> D_;
    std::size_t k_;
    std::vector<Point> means_;
    std::vector<std::size_t> assignment_;
    std::vector<Iteration> iterations_;
};

// ---------------------------------------------------------------------------------------
// Section 28.5.1 (p. 1091): support of a sequential pattern.
// ---------------------------------------------------------------------------------------
class SequentialPatterns {
public:
    using Sequence = std::vector<Itemset>;  // itemsets ordered by time of purchase

    // S = <s1, ..., sk> is a subsequence of T = <t1, ..., tn> if there are positions
    // i1 < ... < ik with each sj contained in t(ij). Greedy earliest matching suffices.
    static bool is_subsequence(const Sequence& S, const Sequence& T) {
        std::size_t j = 0;
        for (const auto& s : S) {
            while (j < T.size() && !contains(T[j], s)) ++j;
            if (j == T.size()) return false;
            ++j;
        }
        return true;
    }

    // Support of S: the fraction of the sequences in U of which S is a subsequence.
    static double support(const Sequence& S, const std::vector<Sequence>& U) {
        if (U.empty()) return 0.0;
        std::size_t c = 0;
        for (const auto& T : U)
            if (is_subsequence(S, T)) ++c;
        return static_cast<double>(c) / static_cast<double>(U.size());
    }
};

}  // namespace mining
}  // namespace dbbook
