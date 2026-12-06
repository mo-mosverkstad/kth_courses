// ============================================================================
// optimistic_validation.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 21 "Concurrency Control Techniques", Section 21.4.1
//   "Validation-Based (Optimistic) Concurrency Control" (pp. 798-799).
//
// Implemented algorithms / concepts (with printed-page citations):
//   - three phases: read phase on local copies, validation phase, write phase
//                                         Section 21.4.1 (p. 798)
//                                         ValidationScheduler::begin / read_item / write_item /
//                                         validate / writePhase / commit
//   - read_set, write_set and start/end times of the phases kept per
//     transaction                         Section 21.4.1 (p. 799)  TxnInfo
//   - the validation test: for each Tj that is recently committed or in its
//     validation phase, one of conditions 1, 2, 3 must hold, checked in that
//     order                               Section 21.4.1 (p. 799)
//                                         ValidationScheduler::validationCondition / validate
//   - abort and restart on failed validation
//                                         Section 21.4.1 (pp. 798-799)
//                                         ValidationScheduler::validate / restart
//
// Naming follows the book: Ti is the transaction being validated and Tj the
// transaction it is checked against.
//
// Experiment helper (NOT from the book): ValidationScheduler::restartExperiment
// counts restarts for random workloads, to illustrate the book's remark that
// optimistic control works well when there is little interference and badly
// when there is much (p. 799). Course convention (IV1351): pessimistic locking
// is preferred under high contention.
//
// Choices where the book leaves details open (simplest deterministic option):
//   - One logical clock ticks at every phase boundary, so all times differ.
//     0 means "not reached yet".
//   - "Recently committed or in its validation phase": every committed
//     transaction (old ones pass condition 1 at once) and every transaction
//     that passed validation but has not finished its write phase. Tj is
//     visited in ascending id order; validation stops at the first Tj for which
//     no condition holds.
//   - Condition 2 needs the start of Ti's write phase, which lies after Ti's
//     validation; while it is unknown, the end of Ti's read phase is used as
//     the bound (startWrite(Ti) > endRead(Ti) > endWrite(Tj) suffices).
//   - Reads of an item T already wrote return T's local copy; such reads are
//     still added to read_set (conservative). history() records only database
//     accesses: reads of committed values and the writes of the write phase.
//   - restart(T) begins a new transaction (new id, new read phase); the caller
//     re-executes the operations.
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace occ {

// Read: in read phase. Validated: passed validation, write phase pending.
enum class Phase { Read, Validated, Committed, Aborted };

// Information the system keeps per transaction (p. 799).
struct TxnInfo {
    int id = 0;
    int startRead = 0;   // start of read phase
    int endRead = 0;     // end of read phase = start of validation phase
    int startWrite = 0;  // start of write phase
    int endWrite = 0;    // end of write phase
    std::set<std::string> read_set;
    std::set<std::string> write_set;
};

struct ValidationResult {
    bool valid = true;
    int failedAgainst = 0;                    // Tj for which no condition held
    std::vector<std::pair<int, int>> checks;  // (Tj, condition 1/2/3 that held, or 0)
};

// A database access, for building the schedule actually executed.
struct Access {
    bool write = false;
    int txn = 0;
    std::string item;
};

struct ExperimentResult {
    int committed = 0;
    int restarts = 0;
};

class ValidationScheduler {
public:
    void setInitialValue(const std::string& X, int value) { db_[X] = value; }
    int value(const std::string& X) const {
        auto it = db_.find(X);
        return it == db_.end() ? 0 : it->second;
    }

    // Start of the read phase.
    int begin() {
        const int id = ++nextId_;
        Txn t;
        t.info.id = id;
        t.info.startRead = ++clock_;
        txns_[id] = t;
        return id;
    }

    Phase phase(int t) const { return txns_.at(t).phase; }
    const TxnInfo& info(int t) const { return txns_.at(t).info; }
    const std::vector<Access>& history() const { return history_; }

    // Read phase (p. 798): read committed values from the database (or T's own
    // local copy).
    int read_item(int t, const std::string& X) {
        Txn& tx = inPhase(t, Phase::Read);
        tx.info.read_set.insert(X);
        auto local = tx.local.find(X);
        if (local != tx.local.end()) return local->second;
        history_.push_back(Access{false, t, X});
        return value(X);
    }

    // Read phase (p. 798): updates go to local copies only.
    void write_item(int t, const std::string& X, int v) {
        Txn& tx = inPhase(t, Phase::Read);
        tx.info.write_set.insert(X);
        tx.local[X] = v;
    }

    // Validation test of p. 799 for Ti against one Tj. Returns the first
    // condition that holds (checked in the book's order 1, 2, 3), or 0.
    //   1. Tj completes its write phase before Ti starts its read phase.
    //   2. Ti starts its write phase after Tj completes its write phase, and
    //      read_set(Ti) has no item in common with write_set(Tj).
    //   3. read_set(Ti) and write_set(Ti) have no item in common with
    //      write_set(Tj), and Tj completes its read phase before Ti completes
    //      its read phase.
    static int validationCondition(const TxnInfo& Ti, const TxnInfo& Tj) {
        if (Tj.endWrite != 0 && Tj.endWrite < Ti.startRead) return 1;
        const int tiWriteStart = Ti.startWrite != 0 ? Ti.startWrite : Ti.endRead;  // lower bound
        if (Tj.endWrite != 0 && tiWriteStart > Tj.endWrite && disjoint(Ti.read_set, Tj.write_set)) return 2;
        if (disjoint(Ti.read_set, Tj.write_set) && disjoint(Ti.write_set, Tj.write_set) && Tj.endRead != 0 &&
            Tj.endRead < Ti.endRead)
            return 3;
        return 0;
    }

    // Validation phase (p. 799): ends the read phase of Ti and checks it against
    // every Tj that is committed or validated. On failure Ti is aborted and its
    // local copies are discarded.
    ValidationResult validate(int t) {
        Txn& ti = inPhase(t, Phase::Read);
        ti.info.endRead = ++clock_;
        ValidationResult res;
        for (const auto& entry : txns_) {
            const Txn& tj = entry.second;
            if (entry.first == t) continue;
            if (tj.phase != Phase::Committed && tj.phase != Phase::Validated) continue;
            const int c = validationCondition(ti.info, tj.info);
            res.checks.emplace_back(entry.first, c);
            if (c == 0) {
                res.valid = false;
                res.failedAgainst = entry.first;
                ti.phase = Phase::Aborted;
                ti.local.clear();
                return res;
            }
        }
        ti.phase = Phase::Validated;
        return res;
    }

    // Write phase (p. 798): apply the local copies to the database.
    void writePhase(int t) {
        Txn& tx = inPhase(t, Phase::Validated);
        tx.info.startWrite = ++clock_;
        for (const auto& w : tx.local) {
            db_[w.first] = w.second;
            history_.push_back(Access{true, t, w.first});
        }
        tx.info.endWrite = ++clock_;
        tx.phase = Phase::Committed;
    }

    // Validation followed directly by the write phase. Returns true if committed.
    bool commit(int t) {
        if (!validate(t).valid) return false;
        writePhase(t);
        return true;
    }

    // "The transaction is aborted and then restarted later" (p. 798).
    int restart(int t) {
        if (txns_.at(t).phase != Phase::Aborted) throw std::logic_error("only an aborted transaction restarts");
        return begin();
    }

    // Experiment helper, NOT from the book. numTxns transactions of opsPerTxn
    // random reads/writes over numItems items run round-robin, `concurrency` at
    // a time, one operation per turn; at its end a transaction validates and
    // either writes or restarts from scratch. Few items = high interference.
    static ExperimentResult restartExperiment(int numTxns, int opsPerTxn, int numItems, int concurrency,
                                              unsigned seed) {
        std::mt19937 rng(seed);
        struct Step {
            bool write;
            std::string item;
        };
        std::vector<std::vector<Step>> programs(static_cast<std::size_t>(numTxns));
        for (auto& p : programs)
            for (int i = 0; i < opsPerTxn; ++i)
                p.push_back(Step{rng() % 2 == 0,
                                 "x" + std::to_string(rng() % static_cast<unsigned>(numItems))});
        struct Running {
            std::size_t prog;
            int id;
            std::size_t pc;
        };
        ValidationScheduler s;
        ExperimentResult res;
        std::vector<Running> active;
        std::size_t next = 0;
        while (res.committed < numTxns) {
            while (static_cast<int>(active.size()) < concurrency && next < programs.size())
                active.push_back(Running{next++, s.begin(), 0});
            for (std::size_t i = 0; i < active.size();) {
                Running& r = active[i];
                const std::vector<Step>& prog = programs[r.prog];
                if (r.pc < prog.size()) {
                    const Step& st = prog[r.pc++];
                    if (st.write) s.write_item(r.id, st.item, r.id);
                    else s.read_item(r.id, st.item);
                    ++i;
                } else if (s.commit(r.id)) {
                    ++res.committed;
                    active.erase(active.begin() + static_cast<std::ptrdiff_t>(i));
                } else {
                    ++res.restarts;
                    r.id = s.restart(r.id);
                    r.pc = 0;
                    ++i;
                }
            }
        }
        return res;
    }

private:
    struct Txn {
        TxnInfo info;
        Phase phase = Phase::Read;
        std::map<std::string, int> local;  // local copies (transaction workspace)
    };

    static bool disjoint(const std::set<std::string>& a, const std::set<std::string>& b) {
        for (const std::string& x : a)
            if (b.count(x)) return false;
        return true;
    }

    Txn& inPhase(int t, Phase p) {
        auto it = txns_.find(t);
        if (it == txns_.end() || it->second.phase != p) throw std::logic_error("transaction in wrong phase");
        return it->second;
    }

    int clock_ = 0;
    int nextId_ = 0;
    std::map<int, Txn> txns_;
    std::map<std::string, int> db_;
    std::vector<Access> history_;
};

}  // namespace occ
}  // namespace dbbook
