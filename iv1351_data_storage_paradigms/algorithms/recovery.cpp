// ============================================================================
// recovery.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 22 "Database Recovery Techniques" (printed pages 813-840).
//
// Implemented algorithms / concepts (with printed-page citations):
//   - system log record types: [start_transaction,T], [read_item,T,X],
//     [write_item,T,X,BFIM,AFIM], [commit,T], [abort,T], [checkpoint,active],
//     and fuzzy [begin_checkpoint] / [end_checkpoint,active]  (pp. 816-819)
//                                                   LogType, LogRecord, Log
//   - stable-storage database (item -> value), in-place updating (p. 816)
//                                                   Database
//   - DBMS cache / buffers with dirty bit, pin/unpin bit, in-place
//     updating                                      Section 22.1.2 (p. 816)
//                                                   BufferCache
//   - steal/no-steal and force/no-force buffer policies
//                                                   Section 22.1.3 (p. 817)
//                                                   BufferCache::Policy
//   - write-ahead logging (WAL) rules 1 and 2, violations detectable
//                                                   Section 22.1.3 (p. 818)
//                                                   BufferCache::writePageToDisk,
//                                                   BufferCache::completeCommit
//   - taking a checkpoint (4 steps) and fuzzy checkpointing
//                                                   Section 22.1.4 (pp. 818-819)
//                                                   BufferCache::takeCheckpoint,
//                                                   BufferCache::beginFuzzyCheckpoint,
//                                                   BufferCache::endFuzzyCheckpoint
//   - transaction rollback and cascading rollback, Figure 22.1
//                                                   Section 22.1.5 (pp. 819-821)
//                                                   ImmediateUpdateRecovery::
//                                                     cascadingRollbackSet,
//                                                     cascadingRollback
//   - Procedure RDU_M (NO-UNDO/REDO, deferred update, checkpoints) and
//     Procedure REDO(WRITE_OP); redo-only-last-update optimisation
//                                                   Section 22.2 (pp. 822-823)
//                                                   DeferredUpdateRecovery::RDU_M,
//                                                   DeferredUpdateRecovery::REDO
//   - Procedure RIU_M (UNDO/REDO, immediate update, checkpoints),
//     Procedure UNDO(WRITE_OP) in reverse order, and the UNDO/NO-REDO variant
//                                                   Section 22.3 (pp. 824-826)
//                                                   ImmediateUpdateRecovery::RIU_M,
//                                                   ImmediateUpdateRecovery::UNDO,
//                                                   ImmediateUpdateRecovery::RIU_M_undo_no_redo
//   - shadow paging: current + shadow directory, commit discards the shadow,
//     recovery reinstates the shadow directory, Figure 22.4
//                                                   Section 22.4 (pp. 826-827)
//                                                   ShadowPaging
//   - ARIES: LSNs on records and pages, prevLSN chains, Transaction Table and
//     Dirty Page Table, begin/end checkpoint records, the three phases
//     (analysis; REDO from smallest recLSN with the pageLSN test; UNDO of
//     losers with compensation log records and undoNextLSN), Figure 22.5
//                                                   Section 22.5 (pp. 827-831)
//                                                   Aries
//   - two-phase commit for multidatabase recovery (coordinator prepare/vote/
//     commit-or-abort, participant logs) as a state machine with failures
//                                                   Section 22.6 (pp. 831-832)
//                                                   TwoPhaseCommit
//   - backup + archived-log replay for catastrophic failure
//                                                   Section 22.7 (pp. 832-833)
//                                                   CatastrophicRecovery
//
// Determinism notes (where the book leaves a detail open, we pick the
// simplest deterministic option):
//   - item values are long long integers (the book uses small integers in its
//     figures); transaction and item/page identifiers are std::string.
//   - deferred-update log records carry both BFIM and AFIM like immediate
//     update; RDU_M only ever reads the AFIM (new_value), matching the book's
//     statement that NO-UNDO/REDO needs only REDO-type entries (p. 822).
//   - "active at the checkpoint" lists are taken from the checkpoint record;
//     "committed since the last checkpoint" is computed by scanning the log
//     after the most recent checkpoint record (p. 818).
//   - cascading rollback uses the read_item entries kept in the log, exactly as
//     the book requires when cascading rollback is possible (p. 817).
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace dbbook {
namespace recovery {

using TxnId = std::string;   // transaction id, e.g. "T1"
using Item  = std::string;   // data item / page name, e.g. "A"
using Value = long long;     // item value (book uses small integers)

// ---------------------------------------------------------------------------
// System log (Section 21.2.2 / Section 22.1). A sequential append-only file of
// records; the record kinds are the ones the book writes in its figures.
// ---------------------------------------------------------------------------
enum class LogType {
    StartTransaction,  // [start_transaction, T]
    ReadItem,          // [read_item, T, X]            (UNDO-type when cascading)
    WriteItem,         // [write_item, T, X, BFIM, AFIM]
    Commit,            // [commit, T]
    Abort,             // [abort, T]
    Checkpoint,        // [checkpoint, active-list]
    BeginCheckpoint,   // [begin_checkpoint]           (fuzzy checkpointing)
    EndCheckpoint      // [end_checkpoint, active-list] (fuzzy checkpointing)
};

struct LogRecord {
    LogType type;
    TxnId txn;                      // empty for plain checkpoint records
    Item item;                      // for read/write
    Value oldValue = 0;             // BFIM (write)
    Value newValue = 0;             // AFIM (write)
    bool hasBFIM = true;            // deferred-update logs may omit the BFIM
    std::vector<TxnId> activeList;  // for checkpoint records

    // Equality is handy for the all-in-one link check and nowhere else.
    bool isWriteOf(const TxnId& t) const { return type == LogType::WriteItem && txn == t; }
};

class Log {
public:
    // Appending the record kinds the book uses (pp. 816-819). Each returns the
    // log index (a stand-in for the record's position in the sequential file).
    std::size_t start_transaction(const TxnId& t) {
        return push({LogType::StartTransaction, t, "", 0, 0, true, {}});
    }
    std::size_t read_item(const TxnId& t, const Item& x) {
        return push({LogType::ReadItem, t, x, 0, 0, true, {}});
    }
    std::size_t write_item(const TxnId& t, const Item& x, Value bfim, Value afim) {
        return push({LogType::WriteItem, t, x, bfim, afim, true, {}});
    }
    // Deferred update records only the AFIM (new value), Figure 22.3 (p. 824).
    std::size_t write_item_deferred(const TxnId& t, const Item& x, Value afim) {
        LogRecord r{LogType::WriteItem, t, x, 0, afim, false, {}};
        return push(r);
    }
    std::size_t commit(const TxnId& t) {
        return push({LogType::Commit, t, "", 0, 0, true, {}});
    }
    std::size_t abort(const TxnId& t) {
        return push({LogType::Abort, t, "", 0, 0, true, {}});
    }
    std::size_t checkpoint(const std::vector<TxnId>& active) {
        return push({LogType::Checkpoint, "", "", 0, 0, true, active});
    }
    std::size_t begin_checkpoint() {
        return push({LogType::BeginCheckpoint, "", "", 0, 0, true, {}});
    }
    std::size_t end_checkpoint(const std::vector<TxnId>& active) {
        return push({LogType::EndCheckpoint, "", "", 0, 0, true, active});
    }

    const std::vector<LogRecord>& records() const { return records_; }
    std::size_t size() const { return records_.size(); }
    const LogRecord& operator[](std::size_t i) const { return records_[i]; }

    // Index just past the most recent checkpoint-style record, or 0 if none.
    // Recovery scans from here (the book's "since the last checkpoint", p. 818).
    std::size_t lastCheckpointIndex() const {
        std::size_t idx = 0;
        for (std::size_t i = 0; i < records_.size(); ++i) {
            const LogType t = records_[i].type;
            if (t == LogType::Checkpoint || t == LogType::EndCheckpoint ||
                t == LogType::BeginCheckpoint) {
                idx = i + 1;
            }
        }
        return idx;
    }

    // Transactions with a [commit, T] record anywhere in the log.
    std::set<TxnId> committedTransactions() const {
        std::set<TxnId> c;
        for (const LogRecord& r : records_)
            if (r.type == LogType::Commit) c.insert(r.txn);
        return c;
    }

    // Transactions that started but have neither committed nor aborted: the
    // active list at the point of the crash (p. 818).
    std::set<TxnId> activeTransactions() const {
        std::set<TxnId> started, finished;
        for (const LogRecord& r : records_) {
            if (r.type == LogType::StartTransaction) started.insert(r.txn);
            else if (r.type == LogType::Commit || r.type == LogType::Abort)
                finished.insert(r.txn);
        }
        std::set<TxnId> active;
        for (const TxnId& t : started)
            if (finished.find(t) == finished.end()) active.insert(t);
        return active;
    }

    // Transactions committed since the last checkpoint (the RDU_M / RIU_M
    // "commit list", p. 822). A transaction counts if its commit record appears
    // after the last checkpoint record.
    std::set<TxnId> committedSinceLastCheckpoint() const {
        std::set<TxnId> c;
        for (std::size_t i = lastCheckpointIndex(); i < records_.size(); ++i)
            if (records_[i].type == LogType::Commit) c.insert(records_[i].txn);
        return c;
    }

private:
    std::size_t push(const LogRecord& r) {
        records_.push_back(r);
        return records_.size() - 1;
    }
    std::vector<LogRecord> records_;
};

// ---------------------------------------------------------------------------
// Database on stable storage: a single copy of each item (in-place updating,
// p. 816). Reads and writes go straight to disk here.
// ---------------------------------------------------------------------------
class Database {
public:
    Database() = default;
    explicit Database(std::map<Item, Value> initial) : items_(std::move(initial)) {}

    Value read(const Item& x) const {
        auto it = items_.find(x);
        return it == items_.end() ? 0 : it->second;
    }
    // In-place update: overwrite the single on-disk copy (p. 816).
    void write(const Item& x, Value v) { items_[x] = v; }

    bool has(const Item& x) const { return items_.find(x) != items_.end(); }
    const std::map<Item, Value>& items() const { return items_; }
    bool operator==(const Database& o) const { return items_ == o.items_; }
    bool operator!=(const Database& o) const { return !(*this == o); }

private:
    std::map<Item, Value> items_;
};

// ---------------------------------------------------------------------------
// DBMS cache (buffers) with dirty and pin/unpin bits, driving in-place updates
// to the Database under a configurable steal/force policy and enforcing the
// write-ahead logging protocol. Violations are recorded, not hidden, so tests
// can provoke and detect them (Sections 22.1.2-22.1.4, pp. 816-819).
// ---------------------------------------------------------------------------
class BufferCache {
public:
    enum class Steal { NoSteal, Steal };   // write uncommitted pages to disk?
    enum class Force { NoForce, Force };   // write all pages before commit?
    struct Policy {
        Steal steal = Steal::Steal;
        Force force = Force::NoForce;      // typical systems: steal/no-force (p.817)
    };

    struct Buffer {
        Item item;
        Value value = 0;
        bool dirty = false;        // dirty bit (p. 816)
        bool pinned = false;       // pin-unpin bit (p. 816)
        TxnId lastWriter;          // transaction id that last modified it
        std::size_t lastWriteLsn = 0;  // log index of the record for that write
    };

    BufferCache(Log& log, Database& db) : log_(log), db_(db), policy_() {}
    BufferCache(Log& log, Database& db, Policy policy)
        : log_(log), db_(db), policy_(policy) {}

    const Policy& policy() const { return policy_; }

    // Read a page into the cache if absent; dirty bit starts at 0 (p. 816).
    Value readItem(const Item& x) {
        Buffer& b = fetch(x);
        return b.value;
    }

    // write_item executed in the cache: records BFIM/AFIM in the log buffer (not
    // yet forced), sets the dirty bit, and pins the page under no-steal.
    void writeItem(const TxnId& t, const Item& x, Value newValue) {
        Buffer& b = fetch(x);
        Value bfim = b.value;
        std::size_t lsn = log_.write_item(t, x, bfim, newValue);  // WAL: log first
        b.value = newValue;
        b.dirty = true;                                   // dirty bit -> 1 (p.816)
        b.lastWriter = t;
        b.lastWriteLsn = lsn;
        if (policy_.steal == Steal::NoSteal) b.pinned = true;  // pin (no-steal)
    }

    // Force-write the log up to the current end (flush log buffers to disk).
    void forceLog() { flushedUpTo_ = log_.size(); }
    std::size_t flushedUpTo() const { return flushedUpTo_; }

    // Flush a page to the on-disk Database in place. Enforces the steal policy
    // and WAL rule 1 (BFIM log record must be force-written before the AFIM
    // overwrites the item on disk). Returns false and records the violation if
    // a rule is broken (p. 817-818).
    bool writePageToDisk(const Item& x, bool committed = false) {
        auto it = index_.find(x);
        if (it == index_.end()) return true;  // nothing cached, nothing to do
        Buffer& b = buffers_[it->second];
        if (!b.dirty) return true;
        // no-steal: a page of an uncommitted transaction may not be written.
        if (policy_.steal == Steal::NoSteal && b.pinned && !committed) {
            violations_.push_back("no-steal violation: writing pinned page " + x);
            return false;
        }
        // WAL rule 1: the log record carrying this item's BFIM/AFIM must already
        // be on disk before we overwrite the item.
        if (b.lastWriteLsn + 1 > flushedUpTo_) {
            violations_.push_back("WAL rule 1 violation: page " + x +
                                  " written before its log record was forced");
            return false;
        }
        db_.write(b.item, b.value);  // in-place overwrite (p. 816)
        b.dirty = false;
        return true;
    }

    // completeCommit models "the commit cannot complete until all REDO/UNDO log
    // records of the transaction are force-written" (WAL rule 2, p. 818), plus
    // the force policy (all updated pages to disk before commit, p. 817).
    bool completeCommit(const TxnId& t) {
        // WAL rule 2: every log record of t must already be on disk.
        for (std::size_t i = 0; i < log_.size(); ++i) {
            if (log_[i].txn == t && i + 1 > flushedUpTo_) {
                violations_.push_back("WAL rule 2 violation: commit of " + t +
                                      " before its log records were forced");
                return false;
            }
        }
        if (policy_.force == Force::Force) {
            // force: all pages updated by t must reach disk before commit.
            for (Buffer& b : buffers_)
                if (b.dirty && b.lastWriter == t) {
                    if (!writePageToDisk(b.item, /*committed=*/true)) return false;
                }
        }
        return true;
    }

    // Unpin every page a (now committed) transaction had pinned under no-steal.
    void unpin(const TxnId& t) {
        for (Buffer& b : buffers_)
            if (b.lastWriter == t) b.pinned = false;
    }

    // Taking a checkpoint, the four steps of p. 818-819:
    //   1. (suspend transactions -- modelled by the caller)
    //   2. force-write all modified buffers to disk
    //   3. write and force-write a [checkpoint, active] record
    //   4. (resume -- modelled by the caller)
    void takeCheckpoint(const std::vector<TxnId>& active) {
        forceLog();                     // WAL: records on disk before any flush
        for (Buffer& b : buffers_)
            if (b.dirty) writePageToDisk(b.item, /*committed=*/true);  // step 2
        log_.checkpoint(active);        // step 3
        forceLog();
    }

    // Fuzzy checkpointing (p. 819): write [begin_checkpoint], let processing
    // resume, flush buffers in the background, then write [end_checkpoint].
    // A pointer keeps the previous checkpoint valid until the flush completes.
    void beginFuzzyCheckpoint() {
        log_.begin_checkpoint();
        forceLog();
        // validCheckpointPtr_ still points at the previous checkpoint.
    }
    void endFuzzyCheckpoint(const std::vector<TxnId>& active) {
        forceLog();                     // WAL: records on disk before any flush
        for (Buffer& b : buffers_)
            if (b.dirty) writePageToDisk(b.item, /*committed=*/true);
        std::size_t idx = log_.end_checkpoint(active);
        forceLog();
        validCheckpointPtr_ = idx;  // now switch the pointer to the new one
    }
    std::optional<std::size_t> validCheckpoint() const { return validCheckpointPtr_; }

    const std::vector<Buffer>& buffers() const { return buffers_; }
    const std::vector<std::string>& violations() const { return violations_; }
    bool walRespected() const { return violations_.empty(); }

private:
    Buffer& fetch(const Item& x) {
        auto it = index_.find(x);
        if (it != index_.end()) return buffers_[it->second];
        Buffer b;
        b.item = x;
        b.value = db_.read(x);  // read page from disk; dirty bit stays 0
        index_[x] = buffers_.size();
        buffers_.push_back(b);
        return buffers_.back();
    }

    Log& log_;
    Database& db_;
    Policy policy_;
    std::vector<Buffer> buffers_;
    std::map<Item, std::size_t> index_;  // cache directory: item -> buffer slot
    std::size_t flushedUpTo_ = 0;        // # of log records force-written to disk
    std::vector<std::string> violations_;
    std::optional<std::size_t> validCheckpointPtr_;
};

// ---------------------------------------------------------------------------
// Section 22.2: NO-UNDO/REDO recovery based on deferred update.
// Procedure RDU_M with Procedure REDO(WRITE_OP) (pp. 822-823).
// ---------------------------------------------------------------------------
class DeferredUpdateRecovery {
public:
    struct Result {
        std::set<TxnId> redone;    // committed-since-checkpoint transactions
        std::set<TxnId> ignored;   // active/uncommitted transactions, resubmitted
        std::vector<Item> redoneItems;  // items touched, for inspection
    };

    // Procedure REDO(WRITE_OP): set item X in the database to its AFIM (p. 822).
    static void REDO(Database& db, const LogRecord& wop) {
        db.write(wop.item, wop.newValue);
    }

    // Procedure RDU_M (NO-UNDO/REDO with checkpoints, p. 822).
    // REDO all WRITE operations of committed transactions in log order; active
    // transactions are effectively canceled and must be resubmitted.
    // If redoLastUpdateOnly is set, apply the p.823 optimisation: scan from the
    // end of the log and redo only the last update of each item.
    Result RDU_M(const Log& log, Database& db, bool redoLastUpdateOnly = false) const {
        Result res;
        std::set<TxnId> committed = log.committedSinceLastCheckpoint();
        res.ignored = log.activeTransactions();
        std::size_t from = log.lastCheckpointIndex();

        if (!redoLastUpdateOnly) {
            // Forward log order (p. 822).
            for (std::size_t i = from; i < log.size(); ++i) {
                const LogRecord& r = log[i];
                if (r.type == LogType::WriteItem && committed.count(r.txn)) {
                    REDO(db, r);
                    res.redone.insert(r.txn);
                    res.redoneItems.push_back(r.item);
                }
            }
        } else {
            // Optimisation (p. 823): from the end, redo only the last update of
            // each item, skipping items already redone.
            std::set<Item> done;
            for (std::size_t i = log.size(); i-- > from;) {
                const LogRecord& r = log[i];
                if (r.type == LogType::WriteItem && committed.count(r.txn)) {
                    res.redone.insert(r.txn);
                    if (done.insert(r.item).second) {
                        REDO(db, r);
                        res.redoneItems.push_back(r.item);
                    }
                }
                if (i == from) break;
            }
        }
        return res;
    }
};

// ---------------------------------------------------------------------------
// Section 22.1.5 + 22.3: transaction rollback / cascading rollback and the
// immediate-update recovery procedures RIU_M (UNDO/REDO) and UNDO/NO-REDO.
// Procedure UNDO(WRITE_OP) and Procedure REDO(WRITE_OP) (pp. 819-826).
// ---------------------------------------------------------------------------
class ImmediateUpdateRecovery {
public:
    struct Result {
        std::vector<TxnId> undone;  // in the order UNDO was applied (reverse log)
        std::vector<TxnId> redone;  // in the order REDO was applied (forward log)
    };

    // Procedure UNDO(WRITE_OP): set item X back to its BFIM (old_value, p. 825).
    static void UNDO(Database& db, const LogRecord& wop) {
        db.write(wop.item, wop.oldValue);
    }
    // Procedure REDO(WRITE_OP): set item X to its AFIM (new_value, p. 822).
    static void REDO(Database& db, const LogRecord& wop) {
        db.write(wop.item, wop.newValue);
    }

    // Section 22.1.5 / Figure 22.1: given the log and a transaction that failed,
    // compute every transaction that must roll back. If T is rolled back, any S
    // that read an item written by T must also roll back, and so on (p. 819).
    // Uses the read_item entries kept in the log (p. 817).
    std::set<TxnId> cascadingRollbackSet(const Log& log, const TxnId& failed) const {
        std::set<TxnId> rolled{failed};
        bool changed = true;
        while (changed) {
            changed = false;
            // Track, as we scan forward, the last writer of each item.
            std::map<Item, TxnId> lastWriter;
            for (std::size_t i = 0; i < log.size(); ++i) {
                const LogRecord& r = log[i];
                if (r.type == LogType::WriteItem) {
                    lastWriter[r.item] = r.txn;
                } else if (r.type == LogType::ReadItem) {
                    auto w = lastWriter.find(r.item);
                    // S reads a value written by a to-be-rolled-back transaction.
                    if (w != lastWriter.end() && w->second != r.txn &&
                        rolled.count(w->second) && !rolled.count(r.txn)) {
                        rolled.insert(r.txn);
                        changed = true;
                    }
                }
            }
        }
        return rolled;
    }

    // Perform the rollback: undo the write_item operations of every rolled-back
    // transaction in the reverse of log order, restoring BFIMs (p. 819-821).
    Result cascadingRollback(const Log& log, Database& db, const TxnId& failed) const {
        std::set<TxnId> rolled = cascadingRollbackSet(log, failed);
        Result res;
        for (std::size_t i = log.size(); i-- > 0;) {
            const LogRecord& r = log[i];
            if (r.type == LogType::WriteItem && rolled.count(r.txn)) {
                UNDO(db, r);
                res.undone.push_back(r.txn);
            }
            if (i == 0) break;
        }
        return res;
    }

    // Procedure RIU_M (UNDO/REDO with checkpoints, p. 825):
    //   2. UNDO all write_item of active (uncommitted) transactions, in the
    //      reverse of log order.
    //   3. REDO all write_item of committed transactions, in log order.
    Result RIU_M(const Log& log, Database& db) const {
        Result res;
        std::set<TxnId> committed = log.committedTransactions();
        std::set<TxnId> active = log.activeTransactions();

        // Step 2: UNDO active transactions in reverse log order.
        for (std::size_t i = log.size(); i-- > 0;) {
            const LogRecord& r = log[i];
            if (r.type == LogType::WriteItem && active.count(r.txn)) {
                UNDO(db, r);
                res.undone.push_back(r.txn);
            }
            if (i == 0) break;
        }
        // Step 3: REDO committed transactions in forward log order.
        std::size_t from = log.lastCheckpointIndex();
        for (std::size_t i = from; i < log.size(); ++i) {
            const LogRecord& r = log[i];
            if (r.type == LogType::WriteItem && committed.count(r.txn)) {
                REDO(db, r);
                res.redone.push_back(r.txn);
            }
        }
        return res;
    }

    // The UNDO/NO-REDO variant (p. 825, left as an exercise in the book): under
    // steal/force all committed writes are already on disk, so recovery only
    // undoes the active transactions, in reverse log order.
    Result RIU_M_undo_no_redo(const Log& log, Database& db) const {
        Result res;
        std::set<TxnId> active = log.activeTransactions();
        for (std::size_t i = log.size(); i-- > 0;) {
            const LogRecord& r = log[i];
            if (r.type == LogType::WriteItem && active.count(r.txn)) {
                UNDO(db, r);
                res.undone.push_back(r.txn);
            }
            if (i == 0) break;
        }
        return res;
    }
};

// ---------------------------------------------------------------------------
// Section 22.4: shadow paging. A directory of n entries maps each page to a
// disk block. On begin, copy the current directory into a shadow directory and
// save it. A write makes a new copy of the page in an unused block and points
// the current directory at it; the shadow directory is untouched. Commit
// discards the shadow; recovery reinstates the shadow directory (pp. 826-827).
// NO-UNDO/NO-REDO.
// ---------------------------------------------------------------------------
class ShadowPaging {
public:
    explicit ShadowPaging(const std::map<Item, Value>& initial) {
        for (const auto& kv : initial) {
            int block = nextBlock_++;
            blocks_[block] = kv.second;
            current_[kv.first] = block;
        }
        shadow_ = current_;  // consistent starting point
    }

    Value read(const Item& page) const {
        auto it = current_.find(page);
        if (it == current_.end()) return 0;
        return blocks_.at(it->second);
    }

    // Start a transaction: copy the current directory into the shadow directory
    // (saved on disk, never modified during the transaction) (p. 826).
    void begin() {
        shadow_ = current_;
        shadowBlocks_ = blocks_;  // the blocks the shadow directory references
        inTransaction_ = true;
    }

    // write_item: allocate a new block, write the new page version there, and
    // repoint only the current directory (p. 826).
    void write(const Item& page, Value v) {
        int block = nextBlock_++;
        blocks_[block] = v;
        current_[page] = block;
    }

    // Commit: discard the previous shadow directory (p. 827).
    void commit() {
        shadow_ = current_;
        shadowBlocks_ = blocks_;
        inTransaction_ = false;
    }

    // Recover from a crash during the transaction: free the modified pages,
    // discard the current directory and reinstate the shadow directory (p. 827).
    void recoverFromCrash() {
        current_ = shadow_;
        blocks_ = shadowBlocks_;
        inTransaction_ = false;
    }

    bool inTransaction() const { return inTransaction_; }
    std::size_t blockCount() const { return blocks_.size(); }

    std::map<Item, Value> snapshot() const {
        std::map<Item, Value> s;
        for (const auto& kv : current_) s[kv.first] = blocks_.at(kv.second);
        return s;
    }

private:
    std::map<Item, int> current_;       // current directory: page -> block
    std::map<Item, int> shadow_;        // shadow directory: page -> block
    std::map<int, Value> blocks_;       // disk blocks reachable now
    std::map<int, Value> shadowBlocks_; // blocks the shadow directory needs
    int nextBlock_ = 0;
    bool inTransaction_ = false;
};

// ---------------------------------------------------------------------------
// Section 22.5: the ARIES recovery algorithm. LSNs on records and pages,
// prevLSN chains per transaction, the Transaction Table and the Dirty Page
// Table, begin/end checkpoint records, and the three phases: analysis, REDO
// (repeating history from the smallest recLSN with the pageLSN test), and UNDO
// of the losers with compensation log records carrying undoNextLSN (pp. 827-831).
// ---------------------------------------------------------------------------
class Aries {
public:
    enum class Kind { Update, Commit, Abort, CLR, End, BeginCheckpoint, EndCheckpoint };
    enum class Status { InProgress, Committed, Aborted };

    struct TxnTableEntry { long long lastLsn = 0; Status status = Status::InProgress; };
    struct DptEntry { long long recLsn = 0; };  // earliest update LSN for the page

    struct Record {
        long long lsn = 0;
        long long prevLsn = 0;      // Last_lsn: links a transaction's records
        TxnId txn;
        Kind kind = Kind::Update;
        Item page;
        Value oldValue = 0;         // BFIM
        Value newValue = 0;         // AFIM
        long long undoNextLsn = -1; // for CLRs: next record of the txn to undo
        std::map<TxnId, TxnTableEntry> ttSnapshot;   // stored in end_checkpoint
        std::map<Item, DptEntry> dptSnapshot;        // stored in end_checkpoint
    };

    // --- normal processing: append log records and maintain the live tables ---
    long long update(const TxnId& t, const Item& page, Value oldV, Value newV) {
        Record r;
        r.kind = Kind::Update;
        r.txn = t;
        r.page = page;
        r.oldValue = oldV;
        r.newValue = newV;
        long long lsn = append(r);
        // Transaction Table: most recent LSN for t.
        tt_[t].lastLsn = lsn;
        tt_[t].status = Status::InProgress;
        // Dirty Page Table: earliest update LSN (recLSN) for the page.
        if (dpt_.find(page) == dpt_.end()) dpt_[page].recLsn = lsn;
        return lsn;
    }
    long long commit(const TxnId& t) {
        Record r; r.kind = Kind::Commit; r.txn = t;
        long long lsn = append(r);
        tt_[t].lastLsn = lsn;
        tt_[t].status = Status::Committed;
        return lsn;
    }
    long long abort(const TxnId& t) {
        Record r; r.kind = Kind::Abort; r.txn = t;
        long long lsn = append(r);
        tt_[t].lastLsn = lsn;
        tt_[t].status = Status::Aborted;
        return lsn;
    }
    long long end(const TxnId& t) {
        Record r; r.kind = Kind::End; r.txn = t;
        long long lsn = append(r);
        tt_.erase(t);
        return lsn;
    }
    long long beginCheckpoint() {
        Record r; r.kind = Kind::BeginCheckpoint;
        return append(r);
    }
    // end_checkpoint stores the current Transaction Table and Dirty Page Table
    // in the log (p. 828); record the begin_checkpoint LSN in the special file.
    long long endCheckpoint(long long beginLsn) {
        Record r; r.kind = Kind::EndCheckpoint;
        r.ttSnapshot = tt_;
        r.dptSnapshot = dpt_;
        long long lsn = append(r);
        specialFile_ = beginLsn;  // pointer to the last checkpoint
        return lsn;
    }

    const std::vector<Record>& records() const { return records_; }
    long long specialFile() const { return specialFile_; }

    // --- recovery ---
    struct AnalysisResult {
        std::map<TxnId, TxnTableEntry> transactionTable;
        std::map<Item, DptEntry> dirtyPageTable;
        long long redoStartLsn = 0;     // smallest recLSN in the Dirty Page Table
        std::set<TxnId> undoSet;        // active (loser) transactions
    };

    // Analysis phase (p. 829): start at the begin_checkpoint recorded in the
    // special file, load the tables from the end_checkpoint record, then scan to
    // the end updating the tables. Computes the REDO start LSN and the undo set.
    AnalysisResult analysis() const {
        AnalysisResult a;
        std::size_t start = indexOf(specialFile_);
        for (std::size_t i = start; i < records_.size(); ++i) {
            const Record& r = records_[i];
            switch (r.kind) {
                case Kind::EndCheckpoint:
                    a.transactionTable = r.ttSnapshot;
                    a.dirtyPageTable = r.dptSnapshot;
                    break;
                case Kind::End:
                    a.transactionTable.erase(r.txn);  // end record: delete T
                    break;
                case Kind::Update:
                case Kind::CLR: {
                    // Insert / update the Transaction Table entry for the txn.
                    a.transactionTable[r.txn].lastLsn = r.lsn;
                    if (a.transactionTable[r.txn].status == Status::Committed) {
                        // keep committed
                    } else {
                        a.transactionTable[r.txn].status = Status::InProgress;
                    }
                    // Insert the page into the Dirty Page Table if absent.
                    if (a.dirtyPageTable.find(r.page) == a.dirtyPageTable.end())
                        a.dirtyPageTable[r.page].recLsn = r.lsn;
                    break;
                }
                case Kind::Commit:
                    a.transactionTable[r.txn].lastLsn = r.lsn;
                    a.transactionTable[r.txn].status = Status::Committed;
                    break;
                case Kind::Abort:
                    a.transactionTable[r.txn].lastLsn = r.lsn;
                    a.transactionTable[r.txn].status = Status::Aborted;
                    break;
                case Kind::BeginCheckpoint:
                    break;
            }
        }
        // REDO start = smallest recLSN in the Dirty Page Table (p. 829).
        bool first = true;
        for (const auto& kv : a.dirtyPageTable) {
            if (first || kv.second.recLsn < a.redoStartLsn) {
                a.redoStartLsn = kv.second.recLsn;
                first = false;
            }
        }
        if (first) a.redoStartLsn = 0;  // no dirty pages
        // undo_set = transactions still active (not committed) in the table.
        for (const auto& kv : a.transactionTable)
            if (kv.second.status != Status::Committed) a.undoSet.insert(kv.first);
        return a;
    }

    // REDO phase (p. 829): repeat history from redoStartLsn. Reapply a logged
    // change to page P with LSN N unless P is not dirty, the DPT recLSN for P is
    // greater than N, or the pageLSN on disk is already >= N.
    struct RedoResult { std::vector<long long> reapplied; };
    RedoResult redo(const AnalysisResult& a, Database& db,
                    std::map<Item, long long>& pageLSN) const {
        RedoResult res;
        for (std::size_t i = indexOf(a.redoStartLsn); i < records_.size(); ++i) {
            const Record& r = records_[i];
            bool isChange = (r.kind == Kind::Update || r.kind == Kind::CLR);
            if (!isChange) continue;
            auto d = a.dirtyPageTable.find(r.page);
            if (d == a.dirtyPageTable.end()) continue;   // page not dirty: on disk
            if (d->second.recLsn > r.lsn) continue;      // change already present
            long long onPage = pageLSN.count(r.page) ? pageLSN[r.page] : 0;
            if (onPage >= r.lsn) continue;               // N < LSN(P): applied
            // Reapply the change and stamp the page with this LSN.
            Value v = (r.kind == Kind::CLR) ? r.oldValue : r.newValue;
            db.write(r.page, v);
            pageLSN[r.page] = r.lsn;
            res.reapplied.push_back(r.lsn);
        }
        return res;
    }

    // UNDO phase (p. 829-830): scan backward undoing the actions of the loser
    // transactions in undo_set, writing a compensation log record (CLR) for each
    // undone update and following the prevLSN / undoNextLSN chain.
    struct UndoResult { std::vector<long long> undone; };
    UndoResult undo(const AnalysisResult& a, Database& db,
                    std::map<Item, long long>& pageLSN) {
        UndoResult res;
        // Collect the set of record LSNs still to be undone for each loser,
        // following the backward chain from each loser's last LSN.
        std::set<long long> toUndo;
        for (const TxnId& t : a.undoSet) {
            auto it = a.transactionTable.find(t);
            if (it == a.transactionTable.end()) continue;
            long long lsn = it->second.lastLsn;
            while (lsn > 0) {
                const Record& r = records_[indexOf(lsn)];
                if (r.kind == Kind::Update) toUndo.insert(r.lsn);
                lsn = (r.kind == Kind::CLR && r.undoNextLsn >= 0) ? r.undoNextLsn
                                                                  : r.prevLsn;
            }
        }
        // Scan backward over the log and undo the collected updates.
        std::vector<Record> clrs;
        for (std::size_t i = records_.size(); i-- > 0;) {
            const Record& r = records_[i];
            if (r.kind == Kind::Update && toUndo.count(r.lsn)) {
                db.write(r.page, r.oldValue);   // restore BFIM
                res.undone.push_back(r.lsn);
                // Write a CLR so the undo is not repeated after a later crash.
                Record clr;
                clr.kind = Kind::CLR;
                clr.txn = r.txn;
                clr.page = r.page;
                clr.oldValue = r.oldValue;      // value the undo installed
                clr.newValue = r.newValue;
                clr.undoNextLsn = r.prevLsn;    // next record of this txn to undo
                clrs.push_back(clr);
            }
            if (i == 0) break;
        }
        for (Record& clr : clrs) {
            long long lsn = append(clr);
            pageLSN[clr.page] = lsn;
        }
        return res;
    }

private:
    long long append(Record r) {
        r.lsn = static_cast<long long>(records_.size()) + 1;  // LSN = position
        // prevLSN links this transaction's records in reverse order.
        if (!r.txn.empty() && tt_.find(r.txn) != tt_.end())
            r.prevLsn = tt_[r.txn].lastLsn;
        else
            r.prevLsn = 0;
        records_.push_back(r);
        return r.lsn;
    }
    std::size_t indexOf(long long lsn) const {
        if (lsn <= 0) return 0;
        std::size_t idx = static_cast<std::size_t>(lsn) - 1;
        return idx < records_.size() ? idx : records_.size();
    }

    std::vector<Record> records_;
    std::map<TxnId, TxnTableEntry> tt_;  // live Transaction Table
    std::map<Item, DptEntry> dpt_;       // live Dirty Page Table
    long long specialFile_ = 0;          // pointer to last begin_checkpoint LSN
};

// ---------------------------------------------------------------------------
// Section 22.6: recovery in multidatabase systems via two-phase commit. The
// coordinator sends "prepare for commit"; each participant force-writes its log
// and votes OK / not OK (no reply within a timeout counts as not OK). If all
// vote OK and the coordinator votes OK, the coordinator sends commit, else it
// sends roll back. Either everyone commits or no one does (pp. 831-832).
// ---------------------------------------------------------------------------
class TwoPhaseCommit {
public:
    enum class Vote { OK, NotOK, Timeout };          // participant phase-1 reply
    enum class Outcome { Commit, Abort };
    enum class ParticipantState { Working, Prepared, Committed, Aborted };

    struct Participant {
        Vote vote = Vote::OK;                 // what it replies in phase 1
        ParticipantState state = ParticipantState::Working;
        std::vector<std::string> log;         // local recovery log
    };

    explicit TwoPhaseCommit(std::size_t n) : participants_(n) {}

    void setVote(std::size_t i, Vote v) { participants_[i].vote = v; }
    void setCoordinatorVote(Vote v) { coordinatorVote_ = v; }
    const Participant& participant(std::size_t i) const { return participants_[i]; }
    Outcome outcome() const { return outcome_; }

    // Run the protocol and return the outcome. A failure during or before
    // phase 1 forces rollback; a successful vote reaches commit in phase 2.
    Outcome run() {
        // Phase 1 (prepare): collect votes; each participant force-writes its
        // log and prepares, or cannot commit.
        bool allOK = (coordinatorVote_ == Vote::OK);
        for (Participant& p : participants_) {
            if (p.vote == Vote::OK) {
                p.log.push_back("prepare");  // force-write recovery info to disk
                p.state = ParticipantState::Prepared;
            } else {
                // cannot commit, or timeout treated as not OK (p. 831).
                p.state = ParticipantState::Aborted;
                allOK = false;
            }
        }
        // Phase 2 (commit or roll back).
        if (allOK) {
            outcome_ = Outcome::Commit;
            for (Participant& p : participants_) {
                p.log.push_back("commit");
                p.state = ParticipantState::Committed;
            }
        } else {
            outcome_ = Outcome::Abort;
            for (Participant& p : participants_) {
                p.log.push_back("rollback");
                p.state = ParticipantState::Aborted;
            }
        }
        return outcome_;
    }

private:
    std::vector<Participant> participants_;
    Vote coordinatorVote_ = Vote::OK;
    Outcome outcome_ = Outcome::Abort;
};

// ---------------------------------------------------------------------------
// Section 22.7: database backup and recovery from catastrophic failures. Keep
// a full backup of the database plus an archived log; after a disk crash,
// reload the backup and redo the committed transactions recorded in the
// archived log (pp. 832-833).
// ---------------------------------------------------------------------------
class CatastrophicRecovery {
public:
    // Take a full database backup (whole database copied to offline storage).
    void backup(const Database& db) { backup_ = db.items(); }

    // Recover after a disk crash: reload the latest backup, then redo every
    // committed transaction's write recorded in the archived log, in order.
    Database recover(const Log& archivedLog) const {
        Database db(backup_);
        std::set<TxnId> committed = archivedLog.committedTransactions();
        for (const LogRecord& r : archivedLog.records())
            if (r.type == LogType::WriteItem && committed.count(r.txn))
                db.write(r.item, r.newValue);
        return db;
    }

    const std::map<Item, Value>& backupImage() const { return backup_; }

private:
    std::map<Item, Value> backup_;
};

}  // namespace recovery
}  // namespace dbbook
