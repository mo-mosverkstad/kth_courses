// ============================================================================
// multiversion_cc.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 21 "Concurrency Control Techniques", Section 21.3 "Multiversion
//   Concurrency Control Techniques" (pp. 795-797) and Section 21.4.2
//   "Concurrency Control Based on Snapshot Isolation" (pp. 799-800).
//
// Implemented algorithms / concepts (with printed-page citations):
//   - versions X1..Xk of an item, each with read_TS(Xi) and write_TS(Xi)
//                                         Section 21.3.1 (p. 796)
//                                         MultiversionTO::Version, MultiversionTO::versions
//   - multiversion TO rule 1 (write_item: abort if the version with the highest
//     write_TS <= TS(T) has read_TS > TS(T), else create a new version)
//                                         Section 21.3.1 (p. 796)  MultiversionTO::write_item
//   - multiversion TO rule 2 (read_item: read the version with the highest
//     write_TS <= TS(T), set its read_TS to max(read_TS, TS(T)))
//                                         Section 21.3.1 (p. 796)  MultiversionTO::read_item
//   - cascading rollback, and delaying commit until every writer of a version
//     T read has committed (recoverability)
//                                         Section 21.3.1 (p. 796)  MultiversionTO::abort / commit
//   - lock compatibility tables, Figure 21.6(a) read/write and
//     Figure 21.6(b) read/write/certify   Section 21.3.2 (p. 797)
//                                         MultiversionTwoPhaseLocking::compatibleReadWrite /
//                                         MultiversionTwoPhaseLocking::compatible
//   - multiversion 2PL with certify locks: committed version X and local
//     version X', reads of the committed version concurrent with one writer,
//     certify locks on all write-locked items before commit (waiting for
//     readers), install X' and release
//                                         Section 21.3.2 (pp. 796-797)
//                                         MultiversionTwoPhaseLocking::read_item / write_item /
//                                         commit / abort / waitsFor
//   - snapshot isolation: reads see the committed snapshot as of transaction
//     start without read locks, writes take write locks, older versions are
//     kept in a version store (tempstore) with their timestamps and removed
//     when no longer needed               Section 21.4.2 (pp. 799-800)
//                                         SnapshotIsolation::begin / read_item / write_item /
//                                         commit / garbageCollect
//
// NOT from the book text: the first-committer-wins check in
// SnapshotIsolation::commit (abort T if an item T wrote has a committed version
// newer than T's snapshot). The book only says writes need write locks
// (p. 800); without this check a transaction that waited for a write lock would
// overwrite a value it never saw (lost update). It is the standard rule of the
// snapshot isolation literature the book refers to in its bibliography.
//
// Choices where the book leaves details open (simplest deterministic option):
//   - MultiversionTO: every item starts with a version X0 with
//     read_TS = write_TS = 0 (written by a virtual T0). If T writes X twice,
//     the second write overwrites T's own version instead of creating another.
//     Aborting T removes the versions T created and cascades to active
//     transactions that read them; commit(T) returns Delayed while a writer of
//     a version T read is still active.
//   - MultiversionTwoPhaseLocking: locks are held to the end of the
//     transaction. A request that cannot be granted returns Delayed together
//     with the blocking transactions; the caller retries. commit() upgrades
//     write locks to certify locks one item at a time and keeps the certify
//     locks it already obtained while it waits for readers of the others.
//   - SnapshotIsolation: a logical clock is advanced at every commit; the
//     snapshot of T is every version with commit time <= the clock value when
//     T began. A write lock held by another active transaction makes
//     write_item return Delayed (the caller retries).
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
namespace mvcc {

// Executed: done.  Delayed: must wait and retry.  Rejected: T aborted.
enum class Outcome { Executed, Delayed, Rejected };
enum class TxnState { Active, Committed, Aborted };

struct OpResult {
    Outcome outcome = Outcome::Executed;
    int value = 0;             // value returned by a read
    std::vector<int> aborted;  // rolled back transactions (T first, then cascade)
    std::set<int> waitsFor;    // transactions T waits for when Delayed
};

// ----------------------------------------------------------------------------
// Section 21.3.1 (p. 796): Multiversion technique based on timestamp ordering.
// Transactions are identified by their timestamp TS(T) = 1, 2, 3, ...
// ----------------------------------------------------------------------------
class MultiversionTO {
public:
    struct Version {
        int value = 0;
        int read_TS = 0;   // largest TS of a transaction that read this version
        int write_TS = 0;  // TS of the transaction that wrote this version
    };

    void setInitialValue(const std::string& X, int value) { items_[X] = {Version{value, 0, 0}}; }

    int begin() {
        const int ts = ++counter_;
        txns_[ts] = Txn{};
        return ts;
    }

    TxnState state(int ts) const { return txns_.at(ts).state; }

    // Versions of X ordered by write_TS (X0 first).
    std::vector<Version> versions(const std::string& X) const {
        auto it = items_.find(X);
        return it == items_.end() ? std::vector<Version>{Version{}} : it->second;
    }

    // Rule 2 (p. 796): find the version Xi with the highest write_TS(Xi) <= TS(T),
    // return its value and set read_TS(Xi) = max(TS(T), read_TS(Xi)).
    // A read is always successful.
    OpResult read_item(int ts, const std::string& X) {
        Txn& t = activeTxn(ts);
        Version& v = versionFor(chain(X), ts);
        v.read_TS = std::max(v.read_TS, ts);
        if (v.write_TS != 0 && v.write_TS != ts) t.readsFrom.insert(v.write_TS);
        OpResult r;
        r.value = v.value;
        return r;
    }

    // Rule 1 (p. 796): if the version Xi with the highest write_TS(Xi) <= TS(T)
    // has read_TS(Xi) > TS(T), abort and roll back T; otherwise create a new
    // version Xj with read_TS(Xj) = write_TS(Xj) = TS(T).
    OpResult write_item(int ts, const std::string& X, int value) {
        Txn& t = activeTxn(ts);
        std::vector<Version>& vs = chain(X);
        Version& v = versionFor(vs, ts);
        OpResult r;
        if (v.read_TS > ts) {
            r.outcome = Outcome::Rejected;
            r.aborted = abort(ts);
            return r;
        }
        if (v.write_TS == ts) {  // T already created a version of X: overwrite it
            v.value = value;
            return r;
        }
        auto pos = std::upper_bound(vs.begin(), vs.end(), ts,
                                    [](int t0, const Version& x) { return t0 < x.write_TS; });
        vs.insert(pos, Version{value, ts, ts});
        t.written.insert(X);
        return r;
    }

    // Recoverability (p. 796): T may not commit until all transactions that
    // wrote a version T read have committed.
    OpResult commit(int ts) {
        Txn& t = activeTxn(ts);
        OpResult r;
        for (int w : t.readsFrom)
            if (txns_.at(w).state == TxnState::Active) r.waitsFor.insert(w);
        if (!r.waitsFor.empty()) {
            r.outcome = Outcome::Delayed;
            return r;
        }
        t.state = TxnState::Committed;
        return r;
    }

    // Roll back T: drop the versions T created; cascade to active transactions
    // that read one of them (p. 796: "cascading rollback may occur").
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
            for (const std::string& X : t.written) {
                auto& vs = items_[X];
                vs.erase(std::remove_if(vs.begin(), vs.end(),
                                        [cur](const Version& v) { return v.write_TS == cur; }),
                         vs.end());
            }
            for (const auto& entry : txns_)
                if (entry.second.state == TxnState::Active && entry.second.readsFrom.count(cur))
                    work.push_back(entry.first);
        }
        return rolledBack;
    }

private:
    struct Txn {
        TxnState state = TxnState::Active;
        std::set<int> readsFrom;  // write_TS of versions T read (other writers)
        std::set<std::string> written;
    };

    Txn& activeTxn(int ts) {
        auto it = txns_.find(ts);
        if (it == txns_.end() || it->second.state != TxnState::Active)
            throw std::logic_error("transaction is not active");
        return it->second;
    }

    std::vector<Version>& chain(const std::string& X) {
        auto& vs = items_[X];
        if (vs.empty()) vs.push_back(Version{});  // X0 written by T0
        return vs;
    }

    // Version with the highest write_TS <= ts (X0 always qualifies).
    static Version& versionFor(std::vector<Version>& vs, int ts) {
        std::size_t best = 0;
        for (std::size_t i = 0; i < vs.size(); ++i)
            if (vs[i].write_TS <= ts) best = i;
        return vs[best];
    }

    int counter_ = 0;
    std::map<int, Txn> txns_;
    std::map<std::string, std::vector<Version>> items_;
};

// ----------------------------------------------------------------------------
// Section 21.3.2 (pp. 796-797): Multiversion two-phase locking using certify locks.
// ----------------------------------------------------------------------------
enum class LockMode { Read, Write, Certify };

class MultiversionTwoPhaseLocking {
public:
    // Figure 21.6(a) (p. 797): standard read/write scheme. requested = row
    // (mode T' asks for), held = column (mode T holds). Certify is not part of it.
    static bool compatibleReadWrite(LockMode requested, LockMode held) {
        if (requested == LockMode::Certify || held == LockMode::Certify)
            throw std::invalid_argument("Figure 21.6(a) has no certify mode");
        return requested == LockMode::Read && held == LockMode::Read;
    }

    // Figure 21.6(b) (p. 797): read/write/certify scheme.
    //               held: Read  Write Certify
    //   Read              Yes   Yes   No
    //   Write             Yes   No    No
    //   Certify           No    No    No
    static bool compatible(LockMode requested, LockMode held) {
        static constexpr bool table[3][3] = {
            {true, true, false},
            {true, false, false},
            {false, false, false},
        };
        return table[static_cast<int>(requested)][static_cast<int>(held)];
    }

    void setInitialValue(const std::string& X, int value) { items_[X].committed = value; }

    int begin() {
        const int t = ++counter_;
        txns_[t] = Txn{};
        return t;
    }

    TxnState state(int t) const { return txns_.at(t).state; }

    // read_lock(X) then read_item(X): T reads the committed version X, or its
    // own local version X' if T holds the write lock.
    OpResult read_item(int t, const std::string& X) {
        Txn& tx = activeTxn(t);
        Item& it = items_[X];
        OpResult r;
        if (it.writer == t) {
            r.value = it.local;
            return r;
        }
        r.waitsFor = blockers(it, t, LockMode::Read);
        if (!r.waitsFor.empty()) return delayed(tx, r);
        it.readers.insert(t);
        tx.waitingFor.clear();
        r.value = it.committed;
        return r;
    }

    // write_lock(X) then write_item(X): creates / updates the local version X'.
    // Other transactions keep reading the committed version.
    OpResult write_item(int t, const std::string& X, int value) {
        Txn& tx = activeTxn(t);
        Item& it = items_[X];
        OpResult r;
        if (it.writer != t) {
            r.waitsFor = blockers(it, t, LockMode::Write);
            if (!r.waitsFor.empty()) return delayed(tx, r);
            it.writer = t;
            tx.writeLocked.insert(X);
        }
        it.local = value;
        tx.waitingFor.clear();
        return r;
    }

    // Before committing, T must obtain a certify lock on every item it
    // write-locked (lock upgrade). Certify is incompatible with read locks, so T
    // may have to wait for readers to release. Then X := X', X' is discarded and
    // all locks are released.
    OpResult commit(int t) {
        Txn& tx = activeTxn(t);
        OpResult r;
        for (const std::string& X : tx.writeLocked) {
            Item& it = items_[X];
            if (it.certifier == t) continue;
            const std::set<int> b = blockers(it, t, LockMode::Certify);
            if (b.empty()) it.certifier = t;
            else r.waitsFor.insert(b.begin(), b.end());
        }
        if (!r.waitsFor.empty()) return delayed(tx, r);
        for (const std::string& X : tx.writeLocked) {
            Item& it = items_[X];
            it.committed = it.local;  // committed version := X'
            it.writer = 0;            // X' discarded
            it.certifier = 0;         // certify lock released
        }
        releaseAll(t);
        tx.state = TxnState::Committed;
        tx.waitingFor.clear();
        return r;
    }

    // Abort: discard the local versions and release all locks. Readers only
    // ever saw committed versions, so no other transaction is affected.
    void abort(int t) {
        Txn& tx = activeTxn(t);
        for (const std::string& X : tx.writeLocked) {
            Item& it = items_[X];
            it.writer = 0;
            if (it.certifier == t) it.certifier = 0;
        }
        releaseAll(t);
        tx.state = TxnState::Aborted;
        tx.waitingFor.clear();
    }

    int committedValue(const std::string& X) const {
        auto it = items_.find(X);
        return it == items_.end() ? 0 : it->second.committed;
    }
    std::optional<int> localVersion(const std::string& X) const {
        auto it = items_.find(X);
        if (it == items_.end() || it->second.writer == 0) return std::nullopt;
        return it->second.local;
    }

    bool holds(int t, const std::string& X, LockMode m) const {
        auto it = items_.find(X);
        if (it == items_.end()) return false;
        switch (m) {
            case LockMode::Read: return it->second.readers.count(t) > 0;
            case LockMode::Write: return it->second.writer == t;
            case LockMode::Certify: return it->second.certifier == t;
        }
        return false;
    }

    // Transactions T waited for in its last request that was not granted
    // (edges of a wait-for graph; deadlocks may occur, p. 797).
    const std::set<int>& waitsFor(int t) const { return txns_.at(t).waitingFor; }

private:
    struct Item {
        int committed = 0;        // committed version X
        int local = 0;            // local version X' (valid while writer != 0)
        std::set<int> readers;    // read locks
        int writer = 0;           // write lock holder (at most one)
        int certifier = 0;        // certify lock holder (at most one)
    };
    struct Txn {
        TxnState state = TxnState::Active;
        std::set<std::string> writeLocked;
        std::set<int> waitingFor;
    };

    Txn& activeTxn(int t) {
        auto it = txns_.find(t);
        if (it == txns_.end() || it->second.state != TxnState::Active)
            throw std::logic_error("transaction is not active");
        return it->second;
    }

    // Other transactions holding a lock on X incompatible with `requested`
    // according to Figure 21.6(b).
    static std::set<int> blockers(const Item& it, int t, LockMode requested) {
        std::set<int> b;
        for (int r : it.readers)
            if (r != t && !compatible(requested, LockMode::Read)) b.insert(r);
        if (it.writer != 0 && it.writer != t && !compatible(requested, LockMode::Write)) b.insert(it.writer);
        if (it.certifier != 0 && it.certifier != t && !compatible(requested, LockMode::Certify))
            b.insert(it.certifier);
        return b;
    }

    static OpResult delayed(Txn& tx, OpResult r) {
        r.outcome = Outcome::Delayed;
        tx.waitingFor = r.waitsFor;
        return r;
    }

    void releaseAll(int t) {
        for (auto& entry : items_) entry.second.readers.erase(t);
    }

    int counter_ = 0;
    std::map<int, Txn> txns_;
    std::map<std::string, Item> items_;
};

// ----------------------------------------------------------------------------
// Section 21.4.2 (pp. 799-800): Concurrency control based on snapshot isolation.
// ----------------------------------------------------------------------------
class SnapshotIsolation {
public:
    struct Version {
        int commitTS = 0;  // timestamp of when the version was created (committed)
        int value = 0;
    };

    void setInitialValue(const std::string& X, int value) { store_[X] = {Version{0, value}}; }

    // T sees the committed values of the database snapshot when T starts.
    int begin() {
        const int t = ++nextId_;
        txns_[t] = Txn{clock_, TxnState::Active, {}};
        return t;
    }

    TxnState state(int t) const { return txns_.at(t).state; }
    int startTS(int t) const { return txns_.at(t).start; }

    // No read lock: own write if any, else the latest version with
    // commitTS <= start(T), possibly an older version from the tempstore.
    int read_item(int t, const std::string& X) {
        Txn& tx = activeTxn(t);
        auto own = tx.writes.find(X);
        if (own != tx.writes.end()) return own->second;
        const std::vector<Version>& vs = chain(X);
        int value = vs.front().value;
        for (const Version& v : vs)
            if (v.commitTS <= tx.start) value = v.value;
        return value;
    }

    // Writes need write locks (p. 800); the new value stays private to T.
    OpResult write_item(int t, const std::string& X, int value) {
        Txn& tx = activeTxn(t);
        OpResult r;
        auto lock = writeLocks_.find(X);
        if (lock != writeLocks_.end() && lock->second != t) {
            r.outcome = Outcome::Delayed;
            r.waitsFor.insert(lock->second);
            return r;
        }
        writeLocks_[X] = t;
        tx.writes[X] = value;
        return r;
    }

    // First-committer-wins (not from the book text, see the header): abort T
    // if an item it wrote got a committed version after T's snapshot.
    // Otherwise the new versions are installed with a new commit timestamp.
    OpResult commit(int t) {
        Txn& tx = activeTxn(t);
        OpResult r;
        for (const auto& w : tx.writes) {
            if (chain(w.first).back().commitTS > tx.start) {
                abort(t);
                r.outcome = Outcome::Rejected;
                r.aborted.push_back(t);
                return r;
            }
        }
        const int commitTS = ++clock_;
        for (const auto& w : tx.writes) chain(w.first).push_back(Version{commitTS, w.second});
        releaseLocks(t);
        tx.state = TxnState::Committed;
        return r;
    }

    void abort(int t) {
        Txn& tx = activeTxn(t);
        tx.writes.clear();
        releaseLocks(t);
        tx.state = TxnState::Aborted;
    }

    int committedValue(const std::string& X) const {
        auto it = store_.find(X);
        return it == store_.end() ? 0 : it->second.back().value;
    }

    std::size_t versionCount(const std::string& X) const {
        auto it = store_.find(X);
        return it == store_.end() ? 1u : it->second.size();
    }

    // Tempstore cleanup (p. 800): a version is unneeded when a newer version is
    // also visible to every active transaction (and to future ones). Returns the
    // number of versions removed.
    std::size_t garbageCollect() {
        int oldest = clock_;
        for (const auto& entry : txns_)
            if (entry.second.state == TxnState::Active) oldest = std::min(oldest, entry.second.start);
        std::size_t removed = 0;
        for (auto& entry : store_) {
            auto& vs = entry.second;
            std::size_t keepFrom = 0;
            for (std::size_t i = 0; i < vs.size(); ++i)
                if (vs[i].commitTS <= oldest) keepFrom = i;
            vs.erase(vs.begin(), vs.begin() + static_cast<std::ptrdiff_t>(keepFrom));
            removed += keepFrom;
        }
        return removed;
    }

private:
    struct Txn {
        int start = 0;
        TxnState state = TxnState::Active;
        std::map<std::string, int> writes;  // private new values
    };

    Txn& activeTxn(int t) {
        auto it = txns_.find(t);
        if (it == txns_.end() || it->second.state != TxnState::Active)
            throw std::logic_error("transaction is not active");
        return it->second;
    }

    std::vector<Version>& chain(const std::string& X) {
        auto& vs = store_[X];
        if (vs.empty()) vs.push_back(Version{0, 0});
        return vs;
    }

    void releaseLocks(int t) {
        for (auto it = writeLocks_.begin(); it != writeLocks_.end();) {
            if (it->second == t) it = writeLocks_.erase(it);
            else ++it;
        }
    }

    int clock_ = 0;   // advanced at every commit
    int nextId_ = 0;
    std::map<int, Txn> txns_;
    std::map<std::string, std::vector<Version>> store_;  // version store (tempstore)
    std::map<std::string, int> writeLocks_;
};

}  // namespace mvcc
}  // namespace dbbook
