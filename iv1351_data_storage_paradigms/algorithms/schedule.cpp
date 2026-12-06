// ============================================================================
// schedule.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 20 "Introduction to Transaction Processing Concepts and Theory"
//     (printed pages 745-780).
//
// Implemented algorithms / concepts (with printed-page citations):
//   - read_item / write_item / commit / abort operations,
//     shorthand b, r, w, e, c, a                        Section 20.4.1 (p. 759)
//                                                       Operation, Schedule::parse
//   - read-set / write-set of a transaction             Section 20.1.2 (p. 749)
//                                                       Schedule::readSet / writeSet
//   - lost update, temporary update (dirty read),
//     incorrect summary, unrepeatable read              Section 20.1.3 (pp. 750-752)
//                                                       Schedule::classifyAnomalies
//   - conflicting operations, read-write vs write-write Section 20.4.1 (pp. 759-760)
//                                                       Operation::conflictsWith,
//                                                       Schedule::conflicts
//   - complete schedule                                 Section 20.4.1 (p. 760)
//                                                       Schedule::isComplete
//   - committed projection C(S)                         Section 20.4.1 (p. 760)
//                                                       Schedule::committedProjection
//   - "T reads from T'"                                 Section 20.4.2 (p. 761)
//                                                       Schedule::readsFromIndex
//   - recoverable / cascadeless / strict schedules      Section 20.4.2 (pp. 761-762)
//                                                       Schedule::recoverabilityViolation,
//                                                       cascadelessViolation, strictnessViolation
//   - cascading rollback                                Section 20.4.2 (p. 762)
//                                                       Schedule::cascadingRollback
//   - serial / nonserial schedules                      Section 20.5.1 (p. 763)
//                                                       Schedule::isSerial, serialSchedule
//   - conflict equivalence                              Section 20.5.1 (p. 765)
//                                                       Schedule::conflictEquivalent
//   - Algorithm 20.1 testing conflict serializability   (p. 767)
//     (precedence graph, cycle, topological sort)       Schedule::precedenceGraph,
//                                                       Schedule::testConflictSerializability,
//                                                       PrecedenceGraph::findCycle,
//                                                       PrecedenceGraph::topologicalSort
//   - serializability on the committed projection       Section 20.5.3 (p. 771)
//   - view equivalence / view serializability           Section 20.5.4 (p. 772)
//                                                       Schedule::viewEquivalent,
//                                                       Schedule::viewSerializableOrder
//   - blind writes (constrained write assumption)       Section 20.5.4 (p. 772)
//                                                       Schedule::blindWrites
//   - isolation levels 0-3                              Section 20.3 (p. 758)
//                                                       IsolationLevels::degreeForbids
//   - SQL isolation levels, Table 20.1                  Section 20.6 (pp. 774-775)
//                                                       IsolationLevels::possible,
//                                                       IsolationLevels::weakestForbidding
//
// Course helper (IV1351, NOT from the book):
//   - earliest commit slot per transaction so that a time-slotted schedule
//     avoids cascading aborts                          Schedule::earliestCascadelessCommitSlots
//
// Not implemented: result equivalence (Section 20.5.1, p. 765). The book shows
// it is unsuitable (Figure 20.6: same final state by accident) and it needs the
// transactions' computations, which a read/write schedule does not carry.
//
// Determinism note: transactions are kept in std::set<int> (ascending ids),
// edges in a std::map keyed by (from, to), item labels in std::set<std::string>.
// Topological sorts always pick the smallest available transaction id first,
// and cycles are searched from the smallest node with successors in ascending
// order, so every result is stable and reproducible.
// ============================================================================
#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <map>
#include <optional>
#include <ostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace dbbook {
namespace schedule {

// ---------------------------------------------------------------------------
// One operation of a schedule in the book's shorthand (Section 20.4.1, p. 759):
// b = begin_transaction, r = read_item, w = write_item, e = end_transaction,
// c = commit, a = abort. The subscript is the transaction id; r and w carry the
// item in parentheses. An optional written value (w1(X, 5) in schedule Sf,
// p. 762) and a time slot (for the course's time-slotted schedules) are kept.
// ---------------------------------------------------------------------------
class Operation {
public:
    enum class Kind { Begin, Read, Write, End, Commit, Abort };

    int tx = 0;
    Kind kind = Kind::Read;
    std::string item;   // empty for b, e, c, a
    std::string value;  // optional written value, only used for printing
    int time = 0;       // time slot; parse() uses position + 1

    Operation() = default;
    Operation(int t, Kind k, std::string it = std::string(), std::string v = std::string(),
              int tm = 0)
        : tx(t), kind(k), item(std::move(it)), value(std::move(v)), time(tm) {}

    bool isRead() const { return kind == Kind::Read; }
    bool isWrite() const { return kind == Kind::Write; }
    bool isReadOrWrite() const { return isRead() || isWrite(); }
    bool isCommit() const { return kind == Kind::Commit; }
    bool isAbort() const { return kind == Kind::Abort; }
    bool isTermination() const { return isCommit() || isAbort(); }

    // Section 20.4.1 (p. 759): two operations conflict iff (1) they belong to
    // different transactions, (2) they access the same item X, and (3) at least
    // one of them is a write_item(X).
    bool conflictsWith(const Operation& o) const {
        return isReadOrWrite() && o.isReadOrWrite() && tx != o.tx && item == o.item &&
               (isWrite() || o.isWrite());
    }

    static char letter(Kind k) {
        switch (k) {
            case Kind::Begin: return 'b';
            case Kind::Read: return 'r';
            case Kind::Write: return 'w';
            case Kind::End: return 'e';
            case Kind::Commit: return 'c';
            case Kind::Abort: return 'a';
        }
        return '?';
    }

    std::string toString() const {
        std::string s(1, letter(kind));
        s += std::to_string(tx);
        if (isReadOrWrite()) {
            s += "(" + item;
            if (!value.empty()) s += ", " + value;
            s += ")";
        }
        return s;
    }

    bool operator==(const Operation& o) const {
        return tx == o.tx && kind == o.kind && item == o.item && value == o.value;
    }
    bool operator!=(const Operation& o) const { return !(*this == o); }
};

inline std::ostream& operator<<(std::ostream& os, const Operation& op) {
    return os << op.toString();
}

// A pair of conflicting operations, by index into the schedule (p. 760).
// Read-write covers both orders r..w and w..r; write-write is w..w.
struct Conflict {
    enum class Kind { ReadWrite, WriteWrite };
    std::size_t first = 0;
    std::size_t second = 0;
    Kind kind = Kind::ReadWrite;
};

// The operation pair that makes a schedule fail a recoverability test.
struct ViolatingPair {
    Operation first;
    Operation second;
    std::string reason;
    std::string toString() const { return first.toString() + " / " + second.toString(); }
};

// ---------------------------------------------------------------------------
// Precedence (serialization) graph G = (N, E) of Algorithm 20.1 (p. 767).
// Edges Ti -> Tj are labelled with the items that created them (Figure 20.7);
// labels are irrelevant for cycle checking (p. 768).
// ---------------------------------------------------------------------------
class PrecedenceGraph {
public:
    struct Edge {
        int from = 0;
        int to = 0;
        std::set<std::string> labels;
        std::string toString() const {
            std::string s = "T" + std::to_string(from) + "->T" + std::to_string(to);
            if (!labels.empty()) s += " (" + PrecedenceGraph::join(labels) + ")";
            return s;
        }
    };

    void addNode(int t) { nodes_.insert(t); }

    // An empty label adds an unlabelled edge.
    void addEdge(int from, int to, const std::string& label) {
        nodes_.insert(from);
        nodes_.insert(to);
        std::set<std::string>& l = edges_[{from, to}];
        if (!label.empty()) l.insert(label);
    }

    const std::set<int>& nodes() const { return nodes_; }
    bool hasEdge(int from, int to) const { return edges_.count({from, to}) > 0; }

    // Labels of edge from -> to as "A, C"; empty string if no such edge.
    std::string labels(int from, int to) const {
        auto it = edges_.find({from, to});
        return it == edges_.end() ? std::string() : join(it->second);
    }

    // Edges sorted by (from, to).
    std::vector<Edge> edges() const {
        std::vector<Edge> out;
        for (const auto& e : edges_) out.push_back(Edge{e.first.first, e.first.second, e.second});
        return out;
    }

    std::string edgesToString() const {
        std::string s;
        for (const Edge& e : edges()) {
            if (!s.empty()) s += ", ";
            s += e.toString();
        }
        return s;
    }

    std::vector<int> successors(int t) const {
        std::vector<int> out;
        for (const auto& e : edges_)
            if (e.first.first == t) out.push_back(e.first.second);
        return out;  // ascending, because the map is ordered by (from, to)
    }

    // Every elementary cycle (p. 767: a sequence of edges that starts and ends at
    // the same node), each listed once starting at its smallest node. Exponential
    // in the worst case; fine for textbook-sized graphs.
    std::vector<std::vector<int>> elementaryCycles() const {
        std::vector<std::vector<int>> out;
        for (int s : nodes_) {
            std::vector<int> path{s};
            std::set<int> onPath{s};
            cyclesFrom(s, s, path, onPath, out);
        }
        return out;
    }

    // Algorithm 20.1 step 5 (p. 767): any one cycle (the first elementary cycle
    // found from the smallest node), or empty when the graph is acyclic.
    std::vector<int> findCycle() const {
        std::vector<std::vector<int>> c = elementaryCycles();
        return c.empty() ? std::vector<int>() : c.front();
    }

    bool hasCycle() const { return !findCycle().empty(); }

    // Topological sort (p. 768, footnote 13): repeatedly take a node with no
    // incoming edges; the smallest such id is chosen (deterministic). Returns an
    // empty vector if the graph has a cycle.
    std::vector<int> topologicalSort() const {
        std::map<int, int> indeg;
        for (int n : nodes_) indeg[n] = 0;
        for (const auto& e : edges_) ++indeg[e.first.second];
        std::set<int> ready;
        for (const auto& d : indeg)
            if (d.second == 0) ready.insert(d.first);
        std::vector<int> order;
        while (!ready.empty()) {
            int n = *ready.begin();
            ready.erase(ready.begin());
            order.push_back(n);
            for (int m : successors(n))
                if (--indeg[m] == 0) ready.insert(m);
        }
        if (order.size() != nodes_.size()) return std::vector<int>();
        return order;
    }

    // All equivalent serial orders (p. 768: "several serial schedules can be
    // equivalent to S"), in lexicographic order. Empty if there is a cycle.
    std::vector<std::vector<int>> allTopologicalSorts() const {
        std::map<int, int> indeg;
        for (int n : nodes_) indeg[n] = 0;
        for (const auto& e : edges_) ++indeg[e.first.second];
        std::vector<std::vector<int>> out;
        std::vector<int> order;
        std::set<int> used;
        allSorts(indeg, used, order, out);
        return out;
    }

    // "T3, T4, T1, T2"
    static std::string orderToString(const std::vector<int>& order) {
        std::string s;
        for (int t : order) {
            if (!s.empty()) s += ", ";
            s += "T" + std::to_string(t);
        }
        return s;
    }

    // "T1 -> T2 -> T1" (the start node is repeated to close the cycle)
    static std::string cycleToString(const std::vector<int>& cycle) {
        if (cycle.empty()) return std::string();
        std::string s;
        for (int t : cycle) s += "T" + std::to_string(t) + " -> ";
        return s + "T" + std::to_string(cycle.front());
    }

    static std::string join(const std::set<std::string>& xs) {
        std::string s;
        for (const std::string& x : xs) {
            if (!s.empty()) s += ", ";
            s += x;
        }
        return s;
    }

private:
    std::set<int> nodes_;
    std::map<std::pair<int, int>, std::set<std::string>> edges_;

    void cyclesFrom(int start, int v, std::vector<int>& path, std::set<int>& onPath,
                    std::vector<std::vector<int>>& out) const {
        for (int w : successors(v)) {
            if (w == start) {
                out.push_back(path);
            } else if (w > start && onPath.count(w) == 0) {
                path.push_back(w);
                onPath.insert(w);
                cyclesFrom(start, w, path, onPath, out);
                onPath.erase(w);
                path.pop_back();
            }
        }
    }

    void allSorts(std::map<int, int>& indeg, std::set<int>& used, std::vector<int>& order,
                  std::vector<std::vector<int>>& out) const {
        if (order.size() == nodes_.size()) {
            out.push_back(order);
            return;
        }
        for (int n : nodes_) {
            if (used.count(n) != 0 || indeg[n] != 0) continue;
            used.insert(n);
            order.push_back(n);
            for (int m : successors(n)) --indeg[m];
            allSorts(indeg, used, order, out);
            for (int m : successors(n)) ++indeg[m];
            order.pop_back();
            used.erase(n);
        }
    }
};

// Result of Algorithm 20.1 (p. 767).
struct SerializabilityTest {
    PrecedenceGraph graph;
    bool serializable = true;
    std::vector<int> cycle;        // one cycle when not serializable
    std::vector<int> serialOrder;  // equivalent serial order when serializable
};

// ---------------------------------------------------------------------------
// The four problems of uncontrolled concurrency, Section 20.1.3 (pp. 750-752),
// as detected on a read/write schedule. See Schedule::classifyAnomalies for the
// exact patterns. Meaning of first/second per kind:
//   LostUpdate:       first's write of item is overwritten by second
//   TemporaryUpdate:  first wrote item and later aborts, second read it (dirty read)
//   IncorrectSummary: first (the reader) saw only part of second's updates;
//                     item is "X,Y" = read after second's write, read before it
//   UnrepeatableRead: first reads item twice, second writes it in between
// ---------------------------------------------------------------------------
struct Anomaly {
    enum class Kind { LostUpdate, TemporaryUpdate, IncorrectSummary, UnrepeatableRead };
    Kind kind = Kind::LostUpdate;
    std::string item;
    int first = 0;
    int second = 0;

    bool operator<(const Anomaly& o) const {
        return std::tie(kind, item, first, second) < std::tie(o.kind, o.item, o.first, o.second);
    }
    bool operator==(const Anomaly& o) const {
        return kind == o.kind && item == o.item && first == o.first && second == o.second;
    }

    static std::string kindName(Kind k) {
        switch (k) {
            case Kind::LostUpdate: return "lost update";
            case Kind::TemporaryUpdate: return "temporary update (dirty read)";
            case Kind::IncorrectSummary: return "incorrect summary (inconsistent read)";
            case Kind::UnrepeatableRead: return "unrepeatable read";
        }
        return "?";
    }

    std::string toString() const {
        const std::string a = "T" + std::to_string(first);
        const std::string b = "T" + std::to_string(second);
        std::string s = kindName(kind) + " on " + item + ": ";
        switch (kind) {
            case Kind::LostUpdate: return s + a + "'s write overwritten by " + b;
            case Kind::TemporaryUpdate: return s + b + " read the value written by " + a + ", which aborts";
            case Kind::IncorrectSummary: return s + a + " sees only part of " + b + "'s updates";
            case Kind::UnrepeatableRead: return s + a + " reads twice, " + b + " writes in between";
        }
        return s;
    }
};

// ---------------------------------------------------------------------------
// A schedule (history) S: a total order of the operations of n transactions
// (Section 20.4.1, p. 759). Stored as a sequence; position = order in S.
// ---------------------------------------------------------------------------
class Schedule {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    Schedule() = default;
    explicit Schedule(std::vector<Operation> ops) : ops_(std::move(ops)) {}

    // Parse the book's shorthand (p. 759), e.g.
    //   "r1(X); r2(X); w1(X); r1(Y); w2(X); c2; w1(Y); c1;"
    // Also accepts upper case and whitespace/comma separators ("R1(X) W2(X) C1"),
    // b/e for begin/end, "r_1(X)", and a written value "w1(X, 5)" (Sf, p. 762).
    // Operation i gets time slot firstTime + i. Throws std::invalid_argument.
    static Schedule parse(const std::string& text, int firstTime = 1) {
        std::vector<Operation> ops;
        std::size_t i = 0;
        const std::size_t n = text.size();
        auto isSep = [](char ch) {
            return std::isspace(static_cast<unsigned char>(ch)) != 0 || ch == ';' || ch == ',';
        };
        while (true) {
            while (i < n && isSep(text[i])) ++i;
            if (i >= n) break;
            const char letter = static_cast<char>(std::tolower(static_cast<unsigned char>(text[i])));
            Operation::Kind kind;
            switch (letter) {
                case 'b': kind = Operation::Kind::Begin; break;
                case 'r': kind = Operation::Kind::Read; break;
                case 'w': kind = Operation::Kind::Write; break;
                case 'e': kind = Operation::Kind::End; break;
                case 'c': kind = Operation::Kind::Commit; break;
                case 'a': kind = Operation::Kind::Abort; break;
                default:
                    throw std::invalid_argument("unknown operation at: " + text.substr(i));
            }
            ++i;
            if (i < n && text[i] == '_') ++i;
            const std::size_t start = i;
            while (i < n && std::isdigit(static_cast<unsigned char>(text[i])) != 0) ++i;
            if (start == i) throw std::invalid_argument("missing transaction id at: " + text.substr(start));
            const int tx = std::stoi(text.substr(start, i - start));
            std::string item, value;
            if (kind == Operation::Kind::Read || kind == Operation::Kind::Write) {
                while (i < n && std::isspace(static_cast<unsigned char>(text[i])) != 0) ++i;
                if (i >= n || text[i] != '(') throw std::invalid_argument("expected '(' after r/w");
                const std::size_t close = text.find(')', i);
                if (close == std::string::npos) throw std::invalid_argument("missing ')'");
                const std::string inside = text.substr(i + 1, close - i - 1);
                const std::size_t comma = inside.find(',');
                item = trim(inside.substr(0, comma));
                if (comma != std::string::npos) value = trim(inside.substr(comma + 1));
                if (item.empty()) throw std::invalid_argument("empty item name");
                i = close + 1;
            }
            ops.emplace_back(tx, kind, item, value, firstTime + static_cast<int>(ops.size()));
        }
        return Schedule(std::move(ops));
    }

    // Course helper: a time-slotted schedule, e.g. {{1, "r1(X) w2(Y) r3(Z)"}, {2, "w1(X)"}}.
    // Operations in one slot keep their listed order (they never conflict in the
    // course examples, so any order is equivalent).
    static Schedule fromTimeSlots(const std::vector<std::pair<int, std::string>>& slots) {
        std::vector<Operation> ops;
        for (const auto& slot : slots) {
            const Schedule part = parse(slot.second);
            for (Operation op : part.operations()) {
                op.time = slot.first;
                ops.push_back(op);
            }
        }
        std::stable_sort(ops.begin(), ops.end(),
                         [](const Operation& a, const Operation& b) { return a.time < b.time; });
        return Schedule(std::move(ops));
    }

    const std::vector<Operation>& operations() const { return ops_; }
    std::size_t size() const { return ops_.size(); }
    const Operation& operator[](std::size_t i) const { return ops_[i]; }

    // "r1(X); w1(X); c1;"
    std::string toString() const {
        std::string s;
        for (const Operation& op : ops_) {
            if (!s.empty()) s += " ";
            s += op.toString() + ";";
        }
        return s;
    }

    // Transactions participating in S, ascending.
    std::set<int> transactions() const {
        std::set<int> t;
        for (const Operation& op : ops_) t.insert(op.tx);
        return t;
    }

    // The operations of Ti, in their order in S.
    std::vector<Operation> transactionOperations(int tx) const {
        std::vector<Operation> out;
        for (const Operation& op : ops_)
            if (op.tx == tx) out.push_back(op);
        return out;
    }

    // Read-set and write-set of a transaction (Section 20.1.2, p. 749).
    std::set<std::string> readSet(int tx) const { return itemSet(tx, Operation::Kind::Read); }
    std::set<std::string> writeSet(int tx) const { return itemSet(tx, Operation::Kind::Write); }

    std::size_t commitIndex(int tx) const { return firstIndex(tx, Operation::Kind::Commit); }
    std::size_t abortIndex(int tx) const { return firstIndex(tx, Operation::Kind::Abort); }
    std::size_t terminationIndex(int tx) const { return std::min(commitIndex(tx), abortIndex(tx)); }
    bool isCommitted(int tx) const { return commitIndex(tx) != npos; }
    bool isAborted(int tx) const { return abortIndex(tx) != npos; }

    // The operations of the given transactions only.
    Schedule project(const std::set<int>& keep) const {
        std::vector<Operation> out;
        for (const Operation& op : ops_)
            if (keep.count(op.tx) != 0) out.push_back(op);
        return Schedule(std::move(out));
    }

    // Committed projection C(S) (Section 20.4.1, p. 760): only the operations of
    // transactions Ti whose commit ci is in S.
    Schedule committedProjection() const {
        std::set<int> keep;
        for (int t : transactions())
            if (isCommitted(t)) keep.insert(t);
        return project(keep);
    }

    // S without the aborted transactions. Used for the serializability tests:
    // the book defines serializability on C(S) (Section 20.5.3, p. 771), but its
    // own examples (schedules A-F, Sh) show no commits at all. Simplest option
    // that covers both: a transaction that has not terminated yet is treated as
    // if it will commit, so only aborted transactions are dropped. For a
    // complete schedule this equals C(S).
    Schedule withoutAborted() const {
        std::set<int> keep;
        for (int t : transactions())
            if (!isAborted(t)) keep.insert(t);
        return project(keep);
    }

    // All pairs of conflicting operations (Section 20.4.1, pp. 759-760), sorted
    // by position. Read-write: one read and one write; write-write: two writes.
    std::vector<Conflict> conflicts() const {
        std::vector<Conflict> out;
        for (std::size_t p = 0; p < ops_.size(); ++p)
            for (std::size_t q = p + 1; q < ops_.size(); ++q)
                if (ops_[p].conflictsWith(ops_[q]))
                    out.push_back(Conflict{p, q,
                                           ops_[p].isWrite() && ops_[q].isWrite()
                                               ? Conflict::Kind::WriteWrite
                                               : Conflict::Kind::ReadWrite});
        return out;
    }

    std::string conflictToString(const Conflict& c) const {
        return ops_[c.first].toString() + " / " + ops_[c.second].toString() +
               (c.kind == Conflict::Kind::WriteWrite ? " write-write" : " read-write");
    }

    // Complete schedule (Section 20.4.1, p. 760), condition 1: every transaction
    // has exactly one commit or abort, as its last operation. Conditions 2 and 3
    // (per-transaction order kept, conflicting pairs ordered) hold by
    // construction, because S is stored as a total order.
    bool isComplete() const {
        for (int t : transactions()) {
            const std::vector<Operation> ops = transactionOperations(t);
            std::size_t terminations = 0;
            for (const Operation& op : ops)
                if (op.isTermination()) ++terminations;
            if (terminations != 1 || !ops.back().isTermination()) return false;
        }
        return true;
    }

    // "T reads from T'" (Section 20.4.2, p. 761) for the read at index k: the
    // index of the write of the same item that the read sees, i.e. the latest
    // earlier write whose transaction has not aborted before the read. npos means
    // the read sees the initial value. The writer may be the reader itself.
    std::size_t readsFromIndex(std::size_t k) const {
        const Operation& r = ops_[k];
        for (std::size_t p = k; p-- > 0;) {
            const Operation& w = ops_[p];
            if (!w.isWrite() || w.item != r.item) continue;
            const std::size_t ab = abortIndex(w.tx);
            if (ab != npos && ab < k) continue;  // aborted before the read: write undone
            return p;
        }
        return npos;
    }

    // Recoverable (Section 20.4.2, p. 761): no transaction T commits until every
    // T' that wrote an item T read has committed. Returns (read by T, commit of T)
    // for the first violation, or nothing when S is recoverable.
    std::optional<ViolatingPair> recoverabilityViolation() const {
        for (std::size_t k = 0; k < ops_.size(); ++k) {
            if (!ops_[k].isRead()) continue;
            const std::size_t p = readsFromIndex(k);
            if (p == npos || ops_[p].tx == ops_[k].tx) continue;
            const int j = ops_[k].tx, i = ops_[p].tx;
            const std::size_t cj = commitIndex(j);
            if (cj == npos) continue;  // T has not committed: it can still be aborted
            const std::size_t ci = commitIndex(i);
            if (ci == npos || ci > cj)
                return ViolatingPair{ops_[k], ops_[cj],
                                     "T" + std::to_string(j) + " commits before T" +
                                         std::to_string(i) + ", from which it read " +
                                         ops_[k].item};
        }
        return std::nullopt;
    }
    bool isRecoverable() const { return !recoverabilityViolation().has_value(); }

    // Cascadeless / avoids cascading rollback (Section 20.4.2, p. 762): every
    // transaction reads only items written by committed transactions. Returns
    // (write of T', read by T) where T' had not committed before the read.
    std::optional<ViolatingPair> cascadelessViolation() const {
        for (std::size_t k = 0; k < ops_.size(); ++k) {
            if (!ops_[k].isRead()) continue;
            const std::size_t p = readsFromIndex(k);
            if (p == npos || ops_[p].tx == ops_[k].tx) continue;
            const std::size_t ci = commitIndex(ops_[p].tx);
            if (ci == npos || ci > k)
                return ViolatingPair{ops_[p], ops_[k],
                                     "T" + std::to_string(ops_[k].tx) + " reads " + ops_[k].item +
                                         " written by uncommitted T" + std::to_string(ops_[p].tx)};
        }
        return std::nullopt;
    }
    bool isCascadeless() const { return !cascadelessViolation().has_value(); }

    // Strict (Section 20.4.2, p. 762): no transaction reads or writes X until the
    // last transaction that wrote X has committed or aborted. Returns (last write
    // of X by T', the read or write by T) for the first violation.
    std::optional<ViolatingPair> strictnessViolation() const {
        for (std::size_t k = 0; k < ops_.size(); ++k) {
            if (!ops_[k].isReadOrWrite()) continue;
            std::size_t p = k;
            while (p-- > 0)
                if (ops_[p].isWrite() && ops_[p].item == ops_[k].item) break;
            if (p == npos || ops_[p].tx == ops_[k].tx) continue;
            const std::size_t term = terminationIndex(ops_[p].tx);
            if (term == npos || term > k)
                return ViolatingPair{ops_[p], ops_[k],
                                     "T" + std::to_string(ops_[k].tx) + " accesses " +
                                         ops_[k].item + " before its last writer T" +
                                         std::to_string(ops_[p].tx) + " committed or aborted"};
        }
        return std::nullopt;
    }
    bool isStrict() const { return !strictnessViolation().has_value(); }

    // Cascading rollback (Section 20.4.2, p. 762): the transactions that must be
    // rolled back if tx aborts, i.e. the transitive closure of "reads from" tx.
    // Sorted ascending, tx itself excluded. (A committed transaction in the list
    // signals a nonrecoverable schedule.)
    std::vector<int> cascadingRollback(int tx) const {
        std::set<int> rolled{tx};
        bool changed = true;
        while (changed) {
            changed = false;
            for (std::size_t k = 0; k < ops_.size(); ++k) {
                if (!ops_[k].isRead() || rolled.count(ops_[k].tx) != 0) continue;
                const std::size_t p = readsFromIndex(k);
                if (p != npos && rolled.count(ops_[p].tx) != 0) {
                    rolled.insert(ops_[k].tx);
                    changed = true;
                }
            }
        }
        rolled.erase(tx);
        return std::vector<int>(rolled.begin(), rolled.end());
    }

    // Course helper (IV1351, not in the book): for a time-slotted schedule, the
    // earliest slot in which each transaction can commit so that the schedule
    // avoids cascading aborts. A transaction commits in the slot after its last
    // operation, and before any slot in which another transaction reads a value
    // it wrote (p. 762: read only committed data). -1 means no slot works
    // without postponing that read.
    std::map<int, int> earliestCascadelessCommitSlots() const {
        std::map<int, int> slot;
        for (const Operation& op : ops_) {
            if (op.isTermination()) continue;
            auto it = slot.find(op.tx);
            if (it == slot.end() || it->second < op.time + 1) slot[op.tx] = op.time + 1;
        }
        for (std::size_t k = 0; k < ops_.size(); ++k) {
            if (!ops_[k].isRead()) continue;
            const std::size_t p = readsFromIndex(k);
            if (p == npos || ops_[p].tx == ops_[k].tx) continue;
            int& c = slot[ops_[p].tx];
            if (c > ops_[k].time - 1) c = -1;
        }
        return slot;
    }

    // Course helper: insert commit operations at the given time slots (a commit
    // is placed after the other operations of its slot). Slots < 0 are skipped.
    Schedule withCommitsAt(const std::map<int, int>& commitSlots) const {
        struct Entry { int time; int rank; std::size_t seq; Operation op; };
        std::vector<Entry> es;
        for (std::size_t k = 0; k < ops_.size(); ++k) es.push_back(Entry{ops_[k].time, 0, k, ops_[k]});
        std::size_t seq = ops_.size();
        for (const auto& c : commitSlots)
            if (c.second >= 0)
                es.push_back(Entry{c.second, 1, seq++,
                                   Operation(c.first, Operation::Kind::Commit, "", "", c.second)});
        std::sort(es.begin(), es.end(), [](const Entry& a, const Entry& b) {
            return std::tie(a.time, a.rank, a.seq) < std::tie(b.time, b.rank, b.seq);
        });
        std::vector<Operation> out;
        for (const Entry& e : es) out.push_back(e.op);
        return Schedule(std::move(out));
    }

    // Serial schedule (Section 20.5.1, p. 763): for every transaction, all its
    // operations are executed consecutively.
    bool isSerial() const {
        std::set<int> finished;
        bool hasCurrent = false;
        int current = 0;
        for (const Operation& op : ops_) {
            if (hasCurrent && op.tx == current) continue;
            if (finished.count(op.tx) != 0) return false;
            if (hasCurrent) finished.insert(current);
            current = op.tx;
            hasCurrent = true;
        }
        return true;
    }

    // The serial schedule of this schedule's transactions in the given order
    // (p. 763), each transaction keeping its own operation order.
    Schedule serialSchedule(const std::vector<int>& order) const {
        std::vector<Operation> out;
        for (int t : order)
            for (const Operation& op : ops_)
                if (op.tx == t) out.push_back(op);
        for (std::size_t k = 0; k < out.size(); ++k) out[k].time = static_cast<int>(k) + 1;
        return Schedule(std::move(out));
    }

    // Conflict equivalence (Section 20.5.1, p. 765): same read/write operations,
    // and the relative order of any two conflicting operations is the same in
    // both schedules. Only read_item and write_item are compared (p. 765).
    bool conflictEquivalent(const Schedule& other) const {
        if (!sameOperations(other)) return false;
        const std::vector<std::size_t> occA = occurrences();
        const std::vector<std::size_t> occB = other.occurrences();
        std::map<std::pair<int, std::size_t>, std::size_t> posB;
        for (std::size_t q = 0; q < other.ops_.size(); ++q)
            if (other.ops_[q].isReadOrWrite()) posB[{other.ops_[q].tx, occB[q]}] = q;
        for (std::size_t p = 0; p < ops_.size(); ++p)
            for (std::size_t q = p + 1; q < ops_.size(); ++q)
                if (ops_[p].conflictsWith(ops_[q]) &&
                    posB[{ops_[p].tx, occA[p]}] > posB[{ops_[q].tx, occA[q]}])
                    return false;
        return true;
    }

    // Algorithm 20.1 (p. 767), steps 1-4: the precedence graph of S as given.
    PrecedenceGraph precedenceGraph() const {
        PrecedenceGraph g;
        // Step 1: one node per transaction participating in S.
        for (int t : transactions()) g.addNode(t);
        for (std::size_t p = 0; p < ops_.size(); ++p) {
            const Operation& a = ops_[p];  // operation of Ti
            if (!a.isReadOrWrite()) continue;
            for (std::size_t q = p + 1; q < ops_.size(); ++q) {
                const Operation& b = ops_[q];  // later operation of Tj
                if (!b.isReadOrWrite() || a.tx == b.tx || a.item != b.item) continue;
                const bool step2 = a.isWrite() && b.isRead();   // read_item(X) after write_item(X)
                const bool step3 = a.isRead() && b.isWrite();   // write_item(X) after read_item(X)
                const bool step4 = a.isWrite() && b.isWrite();  // write_item(X) after write_item(X)
                if (step2 || step3 || step4) g.addEdge(a.tx, b.tx, a.item);
            }
        }
        return g;
    }

    // Algorithm 20.1 (p. 767) applied to the committed projection (p. 771, see
    // withoutAborted for the convention). Step 5: serializable iff no cycle; if
    // acyclic, a topological sort gives an equivalent serial order (p. 768).
    SerializabilityTest testConflictSerializability() const {
        SerializabilityTest t;
        t.graph = withoutAborted().precedenceGraph();
        t.cycle = t.graph.findCycle();
        t.serializable = t.cycle.empty();
        if (t.serializable) t.serialOrder = t.graph.topologicalSort();
        return t;
    }
    bool isConflictSerializable() const { return testConflictSerializability().serializable; }

    // View equivalence (Section 20.5.4, p. 772):
    //   1. same transactions and same (read/write) operations;
    //   2. every ri(X) reads from the same wj(X), or the initial value, in both;
    //   3. the last write of each item is the same wk(Y) in both.
    // Writes of aborted transactions are ignored for condition 3 (simplest
    // option; the book's examples have no aborts here).
    bool viewEquivalent(const Schedule& other) const {
        return sameOperations(other) && readsFromIds() == other.readsFromIds() &&
               finalWriteIds() == other.finalWriteIds();
    }

    // View serializability (p. 772): view equivalent to some serial schedule.
    // Testing is NP-hard (p. 772); this simply tries all n! serial orders in
    // lexicographic order, which is fine for textbook-sized schedules. Applied to
    // the committed projection like Algorithm 20.1. Returns the first order found.
    std::optional<std::vector<int>> viewSerializableOrder() const {
        const Schedule s = withoutAborted();
        const std::set<int> ts = s.transactions();
        std::vector<int> order(ts.begin(), ts.end());
        do {
            if (s.viewEquivalent(s.serialSchedule(order))) return order;
        } while (std::next_permutation(order.begin(), order.end()));
        return std::nullopt;
    }
    bool isViewSerializable() const { return viewSerializableOrder().has_value(); }

    // Blind writes (p. 772): a write wi(X) not preceded by ri(X) in Ti.
    std::vector<Operation> blindWrites() const {
        std::vector<Operation> out;
        for (std::size_t k = 0; k < ops_.size(); ++k) {
            if (!ops_[k].isWrite()) continue;
            bool readBefore = false;
            for (std::size_t p = 0; p < k && !readBefore; ++p)
                readBefore = ops_[p].isRead() && ops_[p].tx == ops_[k].tx && ops_[p].item == ops_[k].item;
            if (!readBefore) out.push_back(ops_[k]);
        }
        return out;
    }
    bool hasBlindWrites() const { return !blindWrites().empty(); }

    // The four problems of Section 20.1.3 (pp. 750-752), detected structurally
    // for every pair of transactions:
    //  - Lost update (Figure 20.3(a)): Ti and Tj both read X and then write X,
    //    with both reads before both writes (course pattern R1 R2 W1 W2). The
    //    earlier writer's update is lost. Aborted transactions are ignored.
    //  - Temporary update / dirty read (Figure 20.3(b)): Tj reads X from Ti
    //    (p. 761 "reads from") and Ti aborts after that read.
    //  - Unrepeatable read (p. 752): Ti reads X twice (consecutive reads of X by
    //    Ti) and a non-aborted Tj writes X in between. "Committed" is taken as
    //    "not aborted", so the book's commit-less schedules are covered.
    //  - Incorrect summary (Figure 20.3(c)): needs the semantics of the
    //    aggregate, so it is detected only as an inconsistent-read pattern: Ti
    //    reads X from a non-aborted Tj and reads another item Y before Tj writes
    //    Y, i.e. Ti sees only part of Tj's updates.
    // Result is sorted (kind, item, first, second) and free of duplicates.
    std::vector<Anomaly> classifyAnomalies() const {
        std::set<Anomaly> found;

        // Lost update: (read, write) pairs where the write follows a read of the
        // same item by the same transaction (the read the write is based on).
        std::map<std::pair<int, std::string>, std::vector<std::pair<std::size_t, std::size_t>>> rmw;
        for (std::size_t k = 0; k < ops_.size(); ++k) {
            if (!ops_[k].isWrite() || isAborted(ops_[k].tx)) continue;
            for (std::size_t p = k; p-- > 0;) {
                if (ops_[p].isRead() && ops_[p].tx == ops_[k].tx && ops_[p].item == ops_[k].item) {
                    rmw[{ops_[k].tx, ops_[k].item}].push_back({p, k});
                    break;
                }
            }
        }
        for (const auto& a : rmw) {
            for (const auto& b : rmw) {
                if (a.first.second != b.first.second || a.first.first >= b.first.first) continue;
                for (const auto& x : a.second) {
                    for (const auto& y : b.second) {
                        if (x.first < y.second && y.first < x.second) {
                            const bool aFirst = x.second < y.second;
                            found.insert(Anomaly{Anomaly::Kind::LostUpdate, a.first.second,
                                                 aFirst ? a.first.first : b.first.first,
                                                 aFirst ? b.first.first : a.first.first});
                        }
                    }
                }
            }
        }

        for (std::size_t k = 0; k < ops_.size(); ++k) {
            if (!ops_[k].isRead()) continue;
            const Operation& r = ops_[k];
            const std::size_t p = readsFromIndex(k);
            const bool fromOther = p != npos && ops_[p].tx != r.tx;

            // Temporary update (dirty read).
            if (fromOther) {
                const std::size_t ab = abortIndex(ops_[p].tx);
                if (ab != npos && ab > k)
                    found.insert(Anomaly{Anomaly::Kind::TemporaryUpdate, r.item, ops_[p].tx, r.tx});
            }

            // Unrepeatable read: next read of the same item by the same transaction.
            std::size_t next = npos;
            for (std::size_t q = k + 1; q < ops_.size(); ++q)
                if (ops_[q].isRead() && ops_[q].tx == r.tx && ops_[q].item == r.item) {
                    next = q;
                    break;
                }
            if (next != npos)
                for (std::size_t q = k + 1; q < next; ++q)
                    if (ops_[q].isWrite() && ops_[q].item == r.item && ops_[q].tx != r.tx &&
                        !isAborted(ops_[q].tx))
                        found.insert(Anomaly{Anomaly::Kind::UnrepeatableRead, r.item, r.tx, ops_[q].tx});

            // Incorrect summary (inconsistent read).
            if (fromOther && !isAborted(ops_[p].tx)) {
                const int j = ops_[p].tx;
                for (std::size_t m = 0; m < ops_.size(); ++m) {
                    if (!ops_[m].isRead() || ops_[m].tx != r.tx || ops_[m].item == r.item) continue;
                    for (std::size_t q = m + 1; q < ops_.size(); ++q)
                        if (ops_[q].isWrite() && ops_[q].tx == j && ops_[q].item == ops_[m].item) {
                            found.insert(Anomaly{Anomaly::Kind::IncorrectSummary,
                                                 r.item + "," + ops_[m].item, r.tx, j});
                            break;
                        }
                }
            }
        }
        return std::vector<Anomaly>(found.begin(), found.end());
    }

private:
    std::vector<Operation> ops_;

    static std::string trim(const std::string& s) {
        std::size_t b = 0, e = s.size();
        while (b < e && std::isspace(static_cast<unsigned char>(s[b])) != 0) ++b;
        while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1])) != 0) --e;
        return s.substr(b, e - b);
    }

    std::set<std::string> itemSet(int tx, Operation::Kind kind) const {
        std::set<std::string> out;
        for (const Operation& op : ops_)
            if (op.tx == tx && op.kind == kind) out.insert(op.item);
        return out;
    }

    std::size_t firstIndex(int tx, Operation::Kind kind) const {
        for (std::size_t k = 0; k < ops_.size(); ++k)
            if (ops_[k].tx == tx && ops_[k].kind == kind) return k;
        return npos;
    }

    // Identity of a read/write operation independent of its position in S:
    // (transaction, index among that transaction's read/write operations).
    std::vector<std::size_t> occurrences() const {
        std::map<int, std::size_t> counter;
        std::vector<std::size_t> occ(ops_.size(), npos);
        for (std::size_t k = 0; k < ops_.size(); ++k)
            if (ops_[k].isReadOrWrite()) occ[k] = counter[ops_[k].tx]++;
        return occ;
    }

    // Same transactions and same read/write operations in the same per-
    // transaction order (condition 1 of view equivalence; prerequisite of
    // conflict equivalence).
    bool sameOperations(const Schedule& other) const {
        return accessSequences() == other.accessSequences();
    }

    std::map<int, std::vector<std::pair<Operation::Kind, std::string>>> accessSequences() const {
        std::map<int, std::vector<std::pair<Operation::Kind, std::string>>> seq;
        for (const Operation& op : ops_)
            if (op.isReadOrWrite()) seq[op.tx].push_back({op.kind, op.item});
        return seq;
    }

    using OpId = std::pair<int, std::size_t>;  // (tx, occurrence); (-1, npos) = initial value

    std::map<OpId, OpId> readsFromIds() const {
        const std::vector<std::size_t> occ = occurrences();
        std::map<OpId, OpId> m;
        for (std::size_t k = 0; k < ops_.size(); ++k) {
            if (!ops_[k].isRead()) continue;
            const std::size_t p = readsFromIndex(k);
            m[{ops_[k].tx, occ[k]}] = p == npos ? OpId{-1, npos} : OpId{ops_[p].tx, occ[p]};
        }
        return m;
    }

    std::map<std::string, OpId> finalWriteIds() const {
        const std::vector<std::size_t> occ = occurrences();
        std::map<std::string, OpId> m;
        for (std::size_t k = 0; k < ops_.size(); ++k)
            if (ops_[k].isWrite() && !isAborted(ops_[k].tx)) m[ops_[k].item] = {ops_[k].tx, occ[k]};
        return m;
    }
};

// ---------------------------------------------------------------------------
// SQL isolation levels, Section 20.6 (pp. 774-775), Table 20.1, plus the
// book's earlier isolation degrees 0-3 (Section 20.3, p. 758).
// ---------------------------------------------------------------------------
class IsolationLevels {
public:
    enum class Level { ReadUncommitted, ReadCommitted, RepeatableRead, Serializable };
    // The three violations of Table 20.1, plus LostUpdate (course convention).
    enum class Violation { DirtyRead, NonrepeatableRead, Phantom, LostUpdate };

    // Weakest to strongest.
    static std::vector<Level> levels() {
        return {Level::ReadUncommitted, Level::ReadCommitted, Level::RepeatableRead,
                Level::Serializable};
    }

    static std::string name(Level l) {
        switch (l) {
            case Level::ReadUncommitted: return "READ UNCOMMITTED";
            case Level::ReadCommitted: return "READ COMMITTED";
            case Level::RepeatableRead: return "REPEATABLE READ";
            case Level::Serializable: return "SERIALIZABLE";
        }
        return "?";
    }

    static std::string name(Violation v) {
        switch (v) {
            case Violation::DirtyRead: return "dirty read";
            case Violation::NonrepeatableRead: return "nonrepeatable read";
            case Violation::Phantom: return "phantom";
            case Violation::LostUpdate: return "lost update";
        }
        return "?";
    }

    // Table 20.1 (p. 775): true = the violation is possible at this level.
    // LostUpdate is not in the table; course convention (IV1351): READ
    // COMMITTED allows lost updates (read-modify-write), REPEATABLE READ and
    // SERIALIZABLE forbid them.
    static bool possible(Level l, Violation v) {
        switch (v) {
            case Violation::DirtyRead: return l == Level::ReadUncommitted;
            case Violation::NonrepeatableRead:
                return l == Level::ReadUncommitted || l == Level::ReadCommitted;
            case Violation::Phantom: return l != Level::Serializable;
            case Violation::LostUpdate:
                return l == Level::ReadUncommitted || l == Level::ReadCommitted;
        }
        return true;
    }

    // One row of Table 20.1: "READ COMMITTED: No Yes Yes".
    static std::string tableRow(Level l) {
        std::string s = name(l) + ":";
        for (Violation v : {Violation::DirtyRead, Violation::NonrepeatableRead, Violation::Phantom})
            s += possible(l, v) ? " Yes" : " No";
        return s;
    }

    // Weakest isolation level that forbids every violation in the set (course
    // rule: pick the weakest level that forbids what must not happen).
    static Level weakestForbidding(const std::set<Violation>& vs) {
        for (Level l : levels()) {
            bool ok = true;
            for (Violation v : vs) ok = ok && !possible(l, v);
            if (ok) return l;
        }
        return Level::Serializable;
    }

    // Defaults (p. 774): isolation SERIALIZABLE (some systems use READ
    // COMMITTED); access mode READ WRITE, except READ ONLY under READ UNCOMMITTED.
    static Level defaultLevel() { return Level::Serializable; }
    static bool defaultReadOnly(Level l) { return l == Level::ReadUncommitted; }

    // Map an anomaly of Section 20.1.3 to the SQL violation it is an instance
    // of. Incorrect summary is an inconsistent (non-repeatable) read pattern
    // here, so it maps to NonrepeatableRead (course convention).
    static Violation violationFor(Anomaly::Kind k) {
        switch (k) {
            case Anomaly::Kind::LostUpdate: return Violation::LostUpdate;
            case Anomaly::Kind::TemporaryUpdate: return Violation::DirtyRead;
            case Anomaly::Kind::IncorrectSummary: return Violation::NonrepeatableRead;
            case Anomaly::Kind::UnrepeatableRead: return Violation::NonrepeatableRead;
        }
        return Violation::Phantom;
    }

    static std::set<Violation> violationsIn(const std::vector<Anomaly>& as) {
        std::set<Violation> out;
        for (const Anomaly& a : as) out.insert(violationFor(a.kind));
        return out;
    }

    // Isolation degrees of Section 20.3 (p. 758): level 0 forbids none of these;
    // level 1 no lost updates; level 2 adds no dirty reads; level 3 (true
    // isolation) adds repeatable reads. The book says nothing about phantoms
    // for these degrees, so they are never forbidden here.
    static bool degreeForbids(int degree, Violation v) {
        switch (v) {
            case Violation::LostUpdate: return degree >= 1;
            case Violation::DirtyRead: return degree >= 2;
            case Violation::NonrepeatableRead: return degree >= 3;
            case Violation::Phantom: return false;
        }
        return false;
    }
};

}  // namespace schedule
}  // namespace dbbook
