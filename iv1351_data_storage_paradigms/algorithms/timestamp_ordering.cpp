// ============================================================================
// timestamp_ordering.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 21 "Concurrency Control Techniques", Section 21.2
//     "Concurrency Control Based on Timestamp Ordering" (printed pages 792-795).
//
// Implemented algorithms / concepts (with printed-page citations):
//   - counter-based transaction timestamps TS(T) = 1, 2, 3, ...
//                                         Section 21.2.1 (p. 793)
//                                         TimestampOrderingScheduler::begin
//   - read_TS(X) and write_TS(X)          Section 21.2.2 (p. 793)
//                                         TimestampOrderingScheduler::read_TS / write_TS
//   - basic timestamp ordering (TO), rules 1(a)/(b) for write_item(X) and
//     2(a)/(b) for read_item(X)           Section 21.2.2 (p. 794)
//                                         TimestampOrderingScheduler::write_item / read_item
//   - abort and roll back T, with cascading rollback of transactions that used
//     a value written by an aborted one   Section 21.2.2 (p. 794)
//                                         TimestampOrderingScheduler::abort
//   - resubmission of an aborted transaction with a new timestamp
//                                         Section 21.2.2 (p. 794)
//                                         TimestampOrderingScheduler::replay
//   - strict TO: delay read/write of X while the writer of X (TS = write_TS(X))
//     has not committed or aborted        Section 21.2.2 (pp. 794-795)
//                                         Protocol::StrictTO, read_item / write_item / replay
//   - Thomas's write rule, cases 1-3      Section 21.2.2 (p. 795)
//                                         Protocol::ThomasWriteRule, write_item
//   - replay of an interleaving, reporting executed / delayed / ignored /
//     rejected operations, aborts and the resulting schedule
//                                         TimestampOrderingScheduler::replay
//   - committed projection of the resulting schedule (Section 20.4.1, p. 760)
//                                         TimestampOrderingScheduler::committedProjection
//
// Choices where the book leaves details open (simplest deterministic option):
//   - A transaction instance is identified by its timestamp (TS values are
//     unique). The input interleaving uses logical transaction numbers; the
//     timestamp is assigned when the first operation of a transaction is seen
//     (its submission, p. 793).
//   - read_TS(X) and write_TS(X) are NOT reset when a transaction is rolled
//     back. Keeping them monotone only makes later checks more conservative.
//   - Rolling back T removes T's writes from each item's write history; the
//     item's value becomes the latest write that was not rolled back.
//   - Basic TO enforces no recoverability protocol (p. 794): commit is always
//     executed. If a committed transaction read from a transaction that is
//     later rolled back, it cannot be rolled back; it is reported in
//     unrecoverable().
//   - replay(): a rejected transaction loses its remaining operations and is
//     resubmitted by appending its whole program (new timestamp) to the end of
//     the input, up to maxRestarts times. Under strict TO a delayed operation
//     blocks its transaction: later operations of T queue behind it, and the
//     queue is retried after every commit or abort, in ascending logical order.
//   - Thomas's rule: an ignored write is simply dropped; if the younger writer
//     is later rolled back the ignored value is not resurrected (the book does
//     not discuss this case).
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <deque>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace tso {

enum class OpType { Read, Write, Commit };
enum class EventType { Read, Write, Commit, Abort };
enum class Protocol { BasicTO, StrictTO, ThomasWriteRule };
// Executed: operation carried out.  Ignored: obsolete write skipped (Thomas).
// Delayed: strict TO wait.          Rejected: T aborted and rolled back.
enum class Outcome { Executed, Ignored, Delayed, Rejected };
enum class TxnState { Active, Committed, Aborted };

inline std::string toString(Outcome o) {
    switch (o) {
        case Outcome::Executed: return "executed";
        case Outcome::Ignored: return "ignored";
        case Outcome::Delayed: return "delayed";
        case Outcome::Rejected: return "rejected";
    }
    return "?";
}

// One operation of the input interleaving; txn is the logical transaction number.
struct Operation {
    int txn = 0;
    OpType type = OpType::Read;
    std::string item;
    int value = 0;  // value written by a write_item
};

inline Operation readOp(int txn, const std::string& item) { return Operation{txn, OpType::Read, item, 0}; }
inline Operation writeOp(int txn, const std::string& item, int value = 0) {
    return Operation{txn, OpType::Write, item, value};
}
inline Operation commitOp(int txn) { return Operation{txn, OpType::Commit, "", 0}; }

// One entry of the resulting schedule; ts is TS(T) of the executing instance.
struct ScheduleEvent {
    EventType type = EventType::Read;
    int ts = 0;
    int txn = 0;
    std::string item;
};

// Shorthand of Section 20.4.1 (p. 759) with the timestamp as subscript:
// "r1(X); w2(X); c2; a1;".
inline std::string toString(const std::vector<ScheduleEvent>& s) {
    std::string out;
    for (const ScheduleEvent& e : s) {
        if (!out.empty()) out += " ";
        const std::string n = std::to_string(e.ts);
        switch (e.type) {
            case EventType::Read: out += "r" + n + "(" + e.item + ");"; break;
            case EventType::Write: out += "w" + n + "(" + e.item + ");"; break;
            case EventType::Commit: out += "c" + n + ";"; break;
            case EventType::Abort: out += "a" + n + ";"; break;
        }
    }
    return out;
}

struct OpResult {
    Outcome outcome = Outcome::Executed;
    int value = 0;             // value returned by read_item
    std::vector<int> aborted;  // TS of rolled back transactions: T first, then the cascade
};

struct LogEntry {
    Operation op;
    int ts = 0;
    Outcome outcome = Outcome::Executed;
};

struct ReplayResult {
    std::vector<LogEntry> log;                // every attempt of an operation, in order
    std::vector<ScheduleEvent> schedule;      // resulting schedule (aborted instances included)
    std::vector<ScheduleEvent> committed;     // committed projection of the schedule
    std::vector<std::pair<int, int>> aborts;  // (logical txn, TS of aborted instance)
    std::map<int, int> committedTS;           // logical txn -> TS of the instance that committed
    std::vector<int> unrecoverable;           // committed TS that read from a rolled back TS
    int restarts = 0;                         // resubmissions with a new timestamp
    int cascadedAborts = 0;                   // aborts caused by cascading rollback
    bool stuck = false;                       // delayed operations left at the end

    std::size_t count(Outcome o) const {
        return static_cast<std::size_t>(
            std::count_if(log.begin(), log.end(), [o](const LogEntry& e) { return e.outcome == o; }));
    }
};

class TimestampOrderingScheduler {
public:
    explicit TimestampOrderingScheduler(Protocol protocol = Protocol::BasicTO) : protocol_(protocol) {}

    Protocol protocol() const { return protocol_; }

    void setInitialValue(const std::string& X, int value) { items_[X].initial = value; }

    // Section 21.2.1 (p. 793): "a counter that is incremented each time its value
    // is assigned to a transaction"; timestamps are 1, 2, 3, ...
    int begin(int txn = 0) {
        const int ts = ++counter_;
        txns_[ts] = Txn{txn, TxnState::Active, {}, {}};
        return ts;
    }

    TxnState state(int ts) const { return txns_.at(ts).state; }
    int logicalTxn(int ts) const { return txns_.at(ts).txn; }

    // Section 21.2.2 (p. 793): largest TS of a transaction that read / wrote X.
    int read_TS(const std::string& X) const {
        auto it = items_.find(X);
        return it == items_.end() ? 0 : it->second.read_TS;
    }
    int write_TS(const std::string& X) const {
        auto it = items_.find(X);
        return it == items_.end() ? 0 : it->second.write_TS;
    }

    // Current value of X: the latest write that has not been rolled back.
    int value(const std::string& X) const {
        auto it = items_.find(X);
        if (it == items_.end()) return 0;
        return it->second.history.empty() ? it->second.initial : it->second.history.back().second;
    }

    // Section 21.2.2 (p. 794), case 2: T issues read_item(X).
    OpResult read_item(int ts, const std::string& X) {
        Txn& t = activeTxn(ts);
        Item& item = items_[X];
        OpResult r;
        // 2(a): a younger transaction has already written X -> abort T, reject.
        if (item.write_TS > ts) {
            r.outcome = Outcome::Rejected;
            r.aborted = abort(ts);
            return r;
        }
        // Strict TO (p. 794): TS(T) > write_TS(X) and the writer T' has not
        // committed or aborted -> delay the read.
        if (mustDelay(ts, item)) {
            r.outcome = Outcome::Delayed;
            return r;
        }
        // 2(b): execute and set read_TS(X) = max(TS(T), read_TS(X)).
        const int writer = item.history.empty() ? 0 : item.history.back().first;
        if (writer != 0 && writer != ts) t.readsFrom.insert(writer);
        r.value = item.history.empty() ? item.initial : item.history.back().second;
        item.read_TS = std::max(item.read_TS, ts);
        schedule_.push_back(ScheduleEvent{EventType::Read, ts, t.txn, X});
        return r;
    }

    // Section 21.2.2 (p. 794), case 1: T issues write_item(X); with
    // Protocol::ThomasWriteRule the checks of p. 795 are used instead.
    OpResult write_item(int ts, const std::string& X, int value) {
        Txn& t = activeTxn(ts);
        Item& item = items_[X];
        OpResult r;
        if (protocol_ == Protocol::ThomasWriteRule) {
            // Thomas 1: read_TS(X) > TS(T) -> abort and roll back T, reject.
            if (item.read_TS > ts) {
                r.outcome = Outcome::Rejected;
                r.aborted = abort(ts);
                return r;
            }
            // Thomas 2: write_TS(X) > TS(T) -> do not execute, continue processing.
            if (item.write_TS > ts) {
                r.outcome = Outcome::Ignored;
                return r;
            }
            // Thomas 3: otherwise execute (below).
        } else {
            // 1(a): read_TS(X) > TS(T) or write_TS(X) > TS(T) -> abort T, reject.
            if (item.read_TS > ts || item.write_TS > ts) {
                r.outcome = Outcome::Rejected;
                r.aborted = abort(ts);
                return r;
            }
            if (mustDelay(ts, item)) {  // strict TO (p. 794)
                r.outcome = Outcome::Delayed;
                return r;
            }
        }
        // 1(b) / Thomas 3: execute write_item(X) and set write_TS(X) = TS(T).
        item.history.emplace_back(ts, value);
        item.write_TS = ts;
        t.written.insert(X);
        schedule_.push_back(ScheduleEvent{EventType::Write, ts, t.txn, X});
        return r;
    }

    OpResult commit(int ts) {
        Txn& t = activeTxn(ts);
        t.state = TxnState::Committed;
        schedule_.push_back(ScheduleEvent{EventType::Commit, ts, t.txn, ""});
        return OpResult{};
    }

    // Abort and roll back T (p. 794). Any active transaction T1 that used a value
    // written by T is rolled back too, and so on (cascading rollback).
    // Returns the rolled back timestamps, T first, then breadth-first.
    std::vector<int> abort(int ts) {
        std::vector<int> rolledBack;
        std::deque<int> work{ts};
        while (!work.empty()) {
            const int cur = work.front();
            work.pop_front();
            Txn& t = txns_.at(cur);
            if (t.state != TxnState::Active) continue;
            t.state = TxnState::Aborted;
            rolledBack.push_back(cur);
            schedule_.push_back(ScheduleEvent{EventType::Abort, cur, t.txn, ""});
            for (const std::string& X : t.written) {
                auto& h = items_[X].history;
                h.erase(std::remove_if(h.begin(), h.end(),
                                       [cur](const std::pair<int, int>& w) { return w.first == cur; }),
                        h.end());
            }
            for (auto& entry : txns_) {
                if (!entry.second.readsFrom.count(cur)) continue;
                if (entry.second.state == TxnState::Active) work.push_back(entry.first);
                else if (entry.second.state == TxnState::Committed) unrecoverable_.push_back(entry.first);
            }
        }
        return rolledBack;
    }

    const std::vector<ScheduleEvent>& schedule() const { return schedule_; }
    const std::vector<int>& unrecoverable() const { return unrecoverable_; }

    // Reads, writes and commits of committed transactions (Section 20.4.1, p. 760).
    std::vector<ScheduleEvent> committedProjection() const {
        std::vector<ScheduleEvent> out;
        for (const ScheduleEvent& e : schedule_)
            if (txns_.at(e.ts).state == TxnState::Committed) out.push_back(e);
        return out;
    }

    // Replays an interleaving (operations of logical transactions, each ending
    // with a commit) on this scheduler, which should be fresh. An aborted
    // transaction is resubmitted with a new timestamp (p. 794).
    ReplayResult replay(const std::vector<Operation>& ops, int maxRestarts = 10) {
        ReplayResult res;
        std::map<int, std::vector<Operation>> program;
        for (const Operation& op : ops) program[op.txn].push_back(op);
        std::deque<Operation> pending(ops.begin(), ops.end());
        std::map<int, int> current;                     // logical txn -> running TS
        std::map<int, int> restartsOf;                  // logical txn -> resubmissions
        std::set<int> gaveUp;                           // exceeded maxRestarts
        std::map<int, std::deque<Operation>> blocked;   // strict TO: waiting operations

        auto handleAborts = [&](const std::vector<int>& aborted) {
            if (aborted.size() > 1) res.cascadedAborts += static_cast<int>(aborted.size()) - 1;
            for (int ts : aborted) {
                const int L = txns_.at(ts).txn;
                res.aborts.emplace_back(L, ts);
                pending.erase(std::remove_if(pending.begin(), pending.end(),
                                             [L](const Operation& o) { return o.txn == L; }),
                              pending.end());
                blocked[L].clear();
                if (restartsOf[L] < maxRestarts) {
                    ++restartsOf[L];
                    ++res.restarts;
                    current[L] = begin(L);  // resubmitted with a new timestamp
                    for (const Operation& o : program[L]) pending.push_back(o);
                } else {
                    gaveUp.insert(L);
                    current.erase(L);
                }
            }
        };

        auto attempt = [&](const Operation& op, bool logDelayed) {
            const int ts = current.at(op.txn);
            OpResult r;
            switch (op.type) {
                case OpType::Read: r = read_item(ts, op.item); break;
                case OpType::Write: r = write_item(ts, op.item, op.value); break;
                case OpType::Commit: r = commit(ts); break;
            }
            if (r.outcome != Outcome::Delayed || logDelayed) res.log.push_back(LogEntry{op, ts, r.outcome});
            if (r.outcome == Outcome::Rejected) handleAborts(r.aborted);
            return r.outcome;
        };

        // Strict TO: retry blocked transactions until no more progress.
        auto wakeUp = [&]() {
            bool progress = true;
            while (progress) {
                progress = false;
                for (auto& entry : blocked) {
                    auto& q = entry.second;
                    while (!q.empty()) {
                        const Operation op = q.front();
                        const Outcome o = attempt(op, false);
                        if (o == Outcome::Delayed) break;
                        progress = true;
                        if (o == Outcome::Rejected) break;  // handleAborts cleared q
                        q.pop_front();
                    }
                }
            }
        };

        while (!pending.empty()) {
            const Operation op = pending.front();
            pending.pop_front();
            if (gaveUp.count(op.txn)) continue;
            if (!current.count(op.txn)) current[op.txn] = begin(op.txn);
            if (!blocked[op.txn].empty()) {  // T is waiting: queue behind its delayed operation
                blocked[op.txn].push_back(op);
                res.log.push_back(LogEntry{op, current[op.txn], Outcome::Delayed});
                continue;
            }
            if (attempt(op, true) == Outcome::Delayed) blocked[op.txn].push_back(op);
            else wakeUp();
        }
        wakeUp();
        for (const auto& entry : blocked)
            if (!entry.second.empty()) res.stuck = true;

        res.schedule = schedule_;
        res.committed = committedProjection();
        for (const auto& entry : txns_)
            if (entry.second.state == TxnState::Committed) res.committedTS[entry.second.txn] = entry.first;
        res.unrecoverable = unrecoverable_;
        return res;
    }

private:
    struct Txn {
        int txn = 0;
        TxnState state = TxnState::Active;
        std::set<int> readsFrom;          // TS of writers whose value T read
        std::set<std::string> written;
    };
    struct Item {
        int read_TS = 0;
        int write_TS = 0;  // also the TS of the transaction T' that wrote X
        int initial = 0;
        std::vector<std::pair<int, int>> history;  // (writer TS, value), not rolled back
    };

    Txn& activeTxn(int ts) {
        auto it = txns_.find(ts);
        if (it == txns_.end() || it->second.state != TxnState::Active)
            throw std::logic_error("transaction is not active");
        return it->second;
    }

    // Strict TO (p. 794): TS(T) > write_TS(X) and T' with TS(T') = write_TS(X)
    // has neither committed nor aborted.
    bool mustDelay(int ts, const Item& item) const {
        if (protocol_ != Protocol::StrictTO) return false;
        if (item.write_TS == 0 || ts <= item.write_TS) return false;
        return txns_.at(item.write_TS).state == TxnState::Active;
    }

    Protocol protocol_;
    int counter_ = 0;
    std::map<int, Txn> txns_;
    std::map<std::string, Item> items_;
    std::vector<ScheduleEvent> schedule_;
    std::vector<int> unrecoverable_;
};

}  // namespace tso
}  // namespace dbbook
