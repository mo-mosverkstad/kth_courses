// ============================================================================
// multigranularity_locking.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 21 "Concurrency Control Techniques", Sections 21.5-21.7
//     (pp. 800-807).
//
// Implemented algorithms / concepts (with printed-page citations):
//   - data item granularity, granularity hierarchy
//     database -> files -> pages -> records, Figure 21.7  Section 21.5 (pp. 800-802)
//                                                       GranularityHierarchy, GranularityHierarchy::figure217
//   - intention locks IS, IX, SIX plus S and X          Section 21.5.2 (pp. 802-803)  Mode
//   - lock compatibility matrix for multiple
//     granularity locking, Figure 21.8                  (p. 803)  compatible
//   - the multiple granularity locking (MGL) protocol,
//     rules 1-6: compatibility, root first, parent in
//     IS/IX for S/IS, parent in IX/SIX for X/IX/SIX,
//     two-phase, unlock only without locked children    (p. 803)
//                                                       MultipleGranularityLockManager::lock, unlock
//   - locking root-to-node, unlocking node-to-root      (p. 803)
//                                                       MultipleGranularityLockManager::lockPlan,
//                                                       lockWithIntentions, unlockOrder, releaseAll
//   - lock conversion inside the hierarchy (e.g. IX + S
//     = SIX)                                            (p. 803, SIX definition)  join, covers
//   - Figure 21.9 lock schedule of T1, T2, T3           (p. 804)  (test)
//   - locking in B-tree / B+-tree indexes: release the
//     parent's read lock once the child is locked
//     (search), conservative insert, optimistic insert  Section 21.6 (p. 805)
//                                                       IndexLockCoupling::search,
//                                                       conservativeInsert, optimisticInsert
//   - insertion / deletion need an exclusive lock,
//     the phantom problem, index locking                Section 21.7.1 (pp. 806-807)
//                                                       IndexRangeLockManager::insert, remove,
//                                                       lockRange
//
// What is modelled for the phantom problem: index locking on ONE integer
// attribute (e.g. EMPLOYEE.Dno). A reader locks the index-key range
// [lo, hi] in S mode (the predicate lo <= Dno <= hi, a point range for
// Dno = 5); an insert or delete of key k needs an X lock on [k, k] before the
// record is created or removed. Overlapping S/X ranges of different
// transactions conflict, so the insert of a phantom record waits. General
// predicate locking on arbitrary conditions is not modelled (the book notes
// it is hard to implement efficiently, p. 807).
//
// Determinism notes (the book leaves these open):
//   - waiting queues are FIFO; on release the queue is scanned in order and
//     every request compatible with the current holders is granted;
//   - a new request is granted when compatible with the current holders, even
//     if others wait (as in Figure 21.2);
//   - rules 3 and 4 are applied literally: S/IS need the parent in exactly IS
//     or IX, X/IX/SIX need it in exactly IX or SIX (a request under a parent
//     held in S, SIX-for-S, or X is redundant and rejected).
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace mgl {

using TxnId = int;
using NodeId = std::string;

// ---------------------------------------------------------------------------
// Lock modes and Figure 21.8
// ---------------------------------------------------------------------------

// IS = intention-shared, IX = intention-exclusive, SIX = shared-intention-
// exclusive (pp. 802-803), S = shared, X = exclusive.
enum class Mode { IS, IX, S, SIX, X };

inline std::string modeName(Mode m) {
    switch (m) {
        case Mode::IS: return "IS";
        case Mode::IX: return "IX";
        case Mode::S: return "S";
        case Mode::SIX: return "SIX";
        case Mode::X: return "X";
    }
    return "?";
}

// Figure 21.8 (p. 803): lock compatibility matrix for multiple granularity locking.
inline bool compatible(Mode requested, Mode held) {
    static const bool table[5][5] = {
        //            IS     IX     S      SIX    X
        /* IS  */ {true,  true,  true,  true,  false},
        /* IX  */ {true,  true,  false, false, false},
        /* S   */ {true,  false, true,  false, false},
        /* SIX */ {true,  false, false, false, false},
        /* X   */ {false, false, false, false, false},
    };
    return table[static_cast<int>(requested)][static_cast<int>(held)];
}

// held is at least as strong as requested (IS < IX, IS < S, IX < SIX, S < SIX, SIX < X).
inline bool covers(Mode held, Mode requested) {
    if (held == requested || held == Mode::X) return true;
    switch (held) {
        case Mode::SIX: return requested != Mode::X;
        case Mode::S:
        case Mode::IX: return requested == Mode::IS;
        default: return false;
    }
}

// Mode after converting a held lock to also cover a new request; S + IX is
// SIX ("locked in shared mode, exclusive locks will be requested below", p. 803).
inline Mode join(Mode a, Mode b) {
    if (covers(a, b)) return a;
    if (covers(b, a)) return b;
    return Mode::SIX;  // the only incomparable pair is {S, IX}
}

// Intention mode an ancestor must hold before the target mode is requested
// below it (rules 3 and 4, p. 803).
inline Mode intentionFor(Mode target) {
    return (target == Mode::S || target == Mode::IS) ? Mode::IS : Mode::IX;
}

// ---------------------------------------------------------------------------
// GranularityHierarchy -- Figure 21.7 (p. 802)
// ---------------------------------------------------------------------------
class GranularityHierarchy {
public:
    explicit GranularityHierarchy(const NodeId& root = "db") : root_(root) { parent_[root]; children_[root]; }

    void addNode(const NodeId& n, const NodeId& parent) {
        if (!contains(parent)) throw std::invalid_argument("unknown parent " + parent);
        if (contains(n)) throw std::invalid_argument("duplicate node " + n);
        parent_[n] = parent;
        children_[n];
        children_[parent].push_back(n);
    }

    bool contains(const NodeId& n) const { return parent_.count(n) > 0; }
    const NodeId& root() const { return root_; }
    std::optional<NodeId> parent(const NodeId& n) const {
        const auto& p = parent_.at(n);
        return p;
    }
    const std::vector<NodeId>& children(const NodeId& n) const { return children_.at(n); }

    // root, ..., n
    std::vector<NodeId> pathFromRoot(const NodeId& n) const {
        std::vector<NodeId> path{n};
        for (std::optional<NodeId> p = parent(n); p; p = parent(*p)) path.push_back(*p);
        std::reverse(path.begin(), path.end());
        return path;
    }
    std::size_t depth(const NodeId& n) const { return pathFromRoot(n).size() - 1; }

    // Level names of Figure 21.7: database, file, page, record.
    std::string levelName(const NodeId& n) const {
        static const char* names[] = {"database", "file", "page", "record"};
        const std::size_t d = depth(n);
        return d < 4 ? names[d] : "field";
    }

    // Figure 21.7 with n = m = 3 pages per file and two records per page.
    static GranularityHierarchy figure217() {
        GranularityHierarchy h("db");
        h.addNode("f1", "db");
        h.addNode("f2", "db");
        const std::vector<std::pair<NodeId, std::vector<NodeId>>> pages = {
            {"p11", {"r111", "r11j"}}, {"p12", {"r121", "r12j"}}, {"p1n", {"r1n1", "r1nj"}},
            {"p21", {"r211", "r21k"}}, {"p22", {"r221", "r22k"}}, {"p2m", {"r2m1", "r2mk"}}};
        for (const auto& p : pages) {
            h.addNode(p.first, p.first.substr(0, 2) == "p1" ? "f1" : "f2");
            for (const NodeId& r : p.second) h.addNode(r, p.first);
        }
        return h;
    }

private:
    NodeId root_;
    std::map<NodeId, std::optional<NodeId>> parent_;
    std::map<NodeId, std::vector<NodeId>> children_;
};

// ---------------------------------------------------------------------------
// MultipleGranularityLockManager -- MGL protocol, Section 21.5.2 (p. 803)
// ---------------------------------------------------------------------------
class MultipleGranularityLockManager {
public:
    enum class Result { Granted, Converted, AlreadyHeld, Waiting, Rejected };

    static std::string name(Result r) {
        switch (r) {
            case Result::Granted: return "Granted";
            case Result::Converted: return "Converted";
            case Result::AlreadyHeld: return "AlreadyHeld";
            case Result::Waiting: return "Waiting";
            case Result::Rejected: return "Rejected";
        }
        return "?";
    }
    static bool isGranted(Result r) { return r == Result::Granted || r == Result::Converted || r == Result::AlreadyHeld; }

    struct Response {
        Result result;
        std::string reason;  // violated rule for Rejected, conflicting holders for Waiting
    };

    struct Grant {
        TxnId txn;
        NodeId node;
        Mode mode;
    };

    explicit MultipleGranularityLockManager(GranularityHierarchy h = GranularityHierarchy::figure217())
        : h_(std::move(h)) {}

    const GranularityHierarchy& hierarchy() const { return h_; }
    // New records can be inserted into the hierarchy (Section 21.7.1).
    void addNode(const NodeId& n, const NodeId& parent) { h_.addNode(n, parent); }

    // Lock request of T on node N in mode m, checking the MGL rules (p. 803).
    Response lock(TxnId T, const NodeId& N, Mode m) {
        if (!h_.contains(N)) throw std::invalid_argument("unknown node " + N);
        if (isWaiting(T)) throw std::logic_error("T" + std::to_string(T) + " is blocked");
        // Rule 5: T can lock a node only if it has not unlocked any node (2PL).
        if (unlocked_.count(T)) return Response{Result::Rejected, "rule 5: T" + std::to_string(T) + " already unlocked a node"};
        const std::optional<Mode> held = heldMode(T, N);
        if (held && covers(*held, m)) return Response{Result::AlreadyHeld, ""};
        const Mode target = held ? join(*held, m) : m;  // lock conversion
        if (N != h_.root()) {
            // Rule 2: the root of the tree must be locked first, in any mode.
            if (!heldMode(T, h_.root())) return Response{Result::Rejected, "rule 2: lock the root first"};
            const std::optional<Mode> pm = heldMode(T, *h_.parent(N));
            if (target == Mode::S || target == Mode::IS) {
                // Rule 3: S or IS only if the parent is held in IS or IX.
                if (!pm || (*pm != Mode::IS && *pm != Mode::IX))
                    return Response{Result::Rejected, "rule 3: parent of " + N + " must be held in IS or IX"};
            } else {
                // Rule 4: X, IX or SIX only if the parent is held in IX or SIX.
                if (!pm || (*pm != Mode::IX && *pm != Mode::SIX))
                    return Response{Result::Rejected, "rule 4: parent of " + N + " must be held in IX or SIX"};
            }
        }
        // Rule 1: the compatibility of Figure 21.8 must be adhered to.
        const std::vector<TxnId> conflicts = conflictingHolders(T, N, target);
        if (!conflicts.empty()) {
            nodes_[N].queue.push_back(Request{T, target});
            std::string why = "conflicts with";
            for (TxnId c : conflicts) why += " T" + std::to_string(c);
            return Response{Result::Waiting, why};
        }
        nodes_[N].holders[T] = target;
        return Response{held ? Result::Converted : Result::Granted, ""};
    }

    // Unlock of node N by T (p. 803).
    Response unlock(TxnId T, const NodeId& N) {
        auto it = nodes_.find(N);
        if (it == nodes_.end() || !it->second.holders.count(T))
            return Response{Result::Rejected, "T" + std::to_string(T) + " does not hold " + N};
        // Rule 6: T can unlock N only if none of N's children are locked by T.
        for (const NodeId& c : h_.children(N))
            if (heldMode(T, c)) return Response{Result::Rejected, "rule 6: T" + std::to_string(T) + " still holds child " + c};
        it->second.holders.erase(T);
        unlocked_.insert(T);  // T is in its shrinking phase
        grantWaiting(N);
        return Response{Result::Granted, ""};
    }

    // The requests needed to lock N in mode m: intention locks from the root
    // down to N's parent, then m on N ("locking starts from the root", p. 803).
    std::vector<std::pair<NodeId, Mode>> lockPlan(const NodeId& N, Mode m) const {
        std::vector<std::pair<NodeId, Mode>> plan;
        for (const NodeId& n : h_.pathFromRoot(N)) plan.emplace_back(n, n == N ? m : intentionFor(m));
        return plan;
    }

    // Issue lockPlan(N, m) in order, skipping locks already held strongly
    // enough; stops at the first request that waits or is rejected.
    std::vector<Response> lockWithIntentions(TxnId T, const NodeId& N, Mode m) {
        std::vector<Response> out;
        for (const auto& step : lockPlan(N, m)) {
            const std::optional<Mode> held = heldMode(T, step.first);
            if (held && covers(*held, step.second)) continue;
            out.push_back(lock(T, step.first, step.second));
            if (!isGranted(out.back().result)) break;
        }
        return out;
    }

    // T's locked nodes in a valid unlocking order: deepest first ("unlocking
    // starts from the locked node and goes up the tree", p. 803).
    std::vector<NodeId> unlockOrder(TxnId T) const {
        std::vector<NodeId> v;
        for (const auto& kv : nodes_)
            if (kv.second.holders.count(T)) v.push_back(kv.first);
        std::stable_sort(v.begin(), v.end(),
                         [this](const NodeId& a, const NodeId& b) { return h_.depth(a) > h_.depth(b); });
        return v;
    }

    // Commit / abort: drop waiting requests, then unlock bottom-up.
    void releaseAll(TxnId T) {
        for (auto& kv : nodes_) {
            auto& q = kv.second.queue;
            q.erase(std::remove_if(q.begin(), q.end(), [T](const Request& r) { return r.txn == T; }), q.end());
        }
        for (const NodeId& n : unlockOrder(T)) unlock(T, n);
    }

    std::vector<Grant> takeWoken() {
        std::vector<Grant> w;
        w.swap(woken_);
        return w;
    }

    std::optional<Mode> heldMode(TxnId T, const NodeId& N) const {
        auto it = nodes_.find(N);
        if (it == nodes_.end()) return std::nullopt;
        auto h = it->second.holders.find(T);
        if (h == it->second.holders.end()) return std::nullopt;
        return h->second;
    }
    // "T1:IX T3:IS" for node N.
    std::string holdersString(const NodeId& N) const {
        std::string s;
        auto it = nodes_.find(N);
        if (it == nodes_.end()) return s;
        for (const auto& h : it->second.holders) {
            if (!s.empty()) s += ' ';
            s += "T" + std::to_string(h.first) + ":" + modeName(h.second);
        }
        return s;
    }
    bool isWaiting(TxnId T) const {
        for (const auto& kv : nodes_)
            for (const Request& r : kv.second.queue)
                if (r.txn == T) return true;
        return false;
    }
    std::size_t lockCount(TxnId T) const { return unlockOrder(T).size(); }
    bool hasUnlocked(TxnId T) const { return unlocked_.count(T) > 0; }

    std::vector<TxnId> conflictingHolders(TxnId T, const NodeId& N, Mode m) const {
        std::vector<TxnId> out;
        auto it = nodes_.find(N);
        if (it == nodes_.end()) return out;
        for (const auto& h : it->second.holders)
            if (h.first != T && !compatible(m, h.second)) out.push_back(h.first);
        return out;
    }

private:
    struct Request {
        TxnId txn;
        Mode mode;  // already the converted target mode
    };
    struct NodeLocks {
        std::map<TxnId, Mode> holders;
        std::deque<Request> queue;  // FIFO
    };

    void grantWaiting(const NodeId& N) {
        NodeLocks& nl = nodes_[N];
        for (auto it = nl.queue.begin(); it != nl.queue.end();) {
            if (!conflictingHolders(it->txn, N, it->mode).empty()) {
                ++it;
                continue;
            }
            nl.holders[it->txn] = it->mode;
            woken_.push_back(Grant{it->txn, N, it->mode});
            it = nl.queue.erase(it);
        }
    }

    GranularityHierarchy h_;
    std::map<NodeId, NodeLocks> nodes_;
    std::set<TxnId> unlocked_;
    std::vector<Grant> woken_;
};

// ---------------------------------------------------------------------------
// IndexLockCoupling -- locking B-tree / B+-tree index nodes, Section 21.6 (p. 805)
// The functions return the lock operations a transaction issues along a
// root-to-leaf path, written "S(n)", "X(n)" and "U(n)".
// ---------------------------------------------------------------------------
class IndexLockCoupling {
public:
    // Search: once the read lock on the child is obtained, the lock on the
    // parent can be released. The leaf stays read-locked.
    static std::vector<std::string> search(const std::vector<NodeId>& path) {
        std::vector<std::string> ops;
        for (std::size_t i = 0; i < path.size(); ++i) {
            ops.push_back("S(" + path[i] + ")");
            if (i > 0) ops.push_back("U(" + path[i - 1] + ")");
        }
        return ops;
    }

    // Conservative insert: X-lock the root, then the child; if the child is
    // not full, release the locks on its ancestors; repeat down to the leaf.
    // full[i] is true when node path[i] is full (inserting into it splits it).
    static std::vector<std::string> conservativeInsert(const std::vector<NodeId>& path, const std::vector<bool>& full) {
        std::vector<std::string> ops;
        std::vector<NodeId> held;
        for (std::size_t i = 0; i < path.size(); ++i) {
            ops.push_back("X(" + path[i] + ")");
            if (i > 0 && !full.at(i)) {
                for (const NodeId& a : held) ops.push_back("U(" + a + ")");
                held.clear();
            }
            held.push_back(path[i]);
        }
        return ops;
    }

    // Optimistic insert: shared locks on the path, exclusive lock on the leaf;
    // if the leaf splits, upgrade the locks of the higher-level nodes that the
    // insertion propagates to.
    static std::vector<std::string> optimisticInsert(const std::vector<NodeId>& path, const std::vector<bool>& full) {
        std::vector<std::string> ops;
        if (path.empty()) return ops;
        const std::size_t leaf = path.size() - 1;
        for (std::size_t i = 0; i < leaf; ++i) ops.push_back("S(" + path[i] + ")");
        ops.push_back("X(" + path[leaf] + ")");
        if (full.at(leaf))
            for (std::size_t j = leaf; j-- > 0;) {
                ops.push_back("X(" + path[j] + ")");  // upgrade S -> X
                if (!full.at(j)) break;                // this node absorbs the split
            }
        return ops;
    }
};

// ---------------------------------------------------------------------------
// IndexRangeLockManager -- index locking against phantoms, Section 21.7.1
// (pp. 806-807); see the module header for what is modelled.
// ---------------------------------------------------------------------------
class IndexRangeLockManager {
public:
    using Key = long long;
    enum class Result { Granted, Waiting };

    struct RangeLock {
        TxnId txn;
        Key lo;
        Key hi;
        Mode mode;  // S or X
    };

    // Index content (one entry per record key, duplicates allowed).
    void addKey(Key k) { keys_.insert(k); }
    std::vector<Key> keysInRange(Key lo, Key hi) const {
        return std::vector<Key>(keys_.lower_bound(lo), keys_.upper_bound(hi));
    }

    // Lock the index entries lo <= key <= hi (a reader uses S: the records
    // satisfying the condition, including ones not inserted yet).
    Result lockRange(TxnId T, Key lo, Key hi, Mode mode) { return request(Request{T, lo, hi, mode, Action::None, 0}); }

    // A new record gets an exclusive lock before it is created (p. 806); the
    // insert is performed when the lock is granted.
    Result insert(TxnId T, Key k) { return request(Request{T, k, k, Mode::X, Action::Insert, k}); }
    // Deletion also needs an exclusive lock (p. 806).
    Result remove(TxnId T, Key k) { return request(Request{T, k, k, Mode::X, Action::Remove, k}); }

    // Locks are held until commit/abort; release them and grant waiters FIFO.
    void releaseAll(TxnId T) {
        locks_.erase(std::remove_if(locks_.begin(), locks_.end(), [T](const RangeLock& l) { return l.txn == T; }),
                     locks_.end());
        queue_.erase(std::remove_if(queue_.begin(), queue_.end(), [T](const Request& r) { return r.txn == T; }),
                     queue_.end());
        for (auto it = queue_.begin(); it != queue_.end();) {
            if (!conflictingHolders(it->txn, it->lo, it->hi, it->mode).empty()) {
                ++it;
                continue;
            }
            grant(*it);
            woken_.push_back(it->txn);
            it = queue_.erase(it);
        }
    }

    std::vector<TxnId> takeWoken() {
        std::vector<TxnId> w;
        w.swap(woken_);
        return w;
    }

    // Other transactions holding an overlapping range in a conflicting mode.
    std::vector<TxnId> conflictingHolders(TxnId T, Key lo, Key hi, Mode mode) const {
        std::set<TxnId> s;
        for (const RangeLock& l : locks_)
            if (l.txn != T && l.lo <= hi && lo <= l.hi && !compatible(mode, l.mode)) s.insert(l.txn);
        return std::vector<TxnId>(s.begin(), s.end());
    }
    bool isWaiting(TxnId T) const {
        return std::any_of(queue_.begin(), queue_.end(), [T](const Request& r) { return r.txn == T; });
    }
    std::size_t lockCount(TxnId T) const {
        return static_cast<std::size_t>(
            std::count_if(locks_.begin(), locks_.end(), [T](const RangeLock& l) { return l.txn == T; }));
    }

private:
    enum class Action { None, Insert, Remove };
    struct Request {
        TxnId txn;
        Key lo;
        Key hi;
        Mode mode;
        Action action;
        Key key;
    };

    Result request(const Request& r) {
        if (r.mode != Mode::S && r.mode != Mode::X) throw std::invalid_argument("range locks are S or X");
        if (r.lo > r.hi) throw std::invalid_argument("empty range");
        if (!conflictingHolders(r.txn, r.lo, r.hi, r.mode).empty()) {
            queue_.push_back(r);
            return Result::Waiting;
        }
        grant(r);
        return Result::Granted;
    }
    void grant(const Request& r) {
        locks_.push_back(RangeLock{r.txn, r.lo, r.hi, r.mode});
        if (r.action == Action::Insert) keys_.insert(r.key);
        if (r.action == Action::Remove) {
            auto it = keys_.find(r.key);
            if (it != keys_.end()) keys_.erase(it);
        }
    }

    std::vector<RangeLock> locks_;
    std::deque<Request> queue_;
    std::multiset<Key> keys_;
    std::vector<TxnId> woken_;
};

}  // namespace mgl
}  // namespace dbbook
