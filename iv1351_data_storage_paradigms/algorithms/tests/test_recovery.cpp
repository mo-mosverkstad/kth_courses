// Tests for recovery.cpp -- Elmasri & Navathe 7th ed., Chapter 22
// "Database Recovery Techniques" (pp. 813-840). Page citations accompany each
// group of checks and reproduce the worked examples in Figures 22.1-22.5.
#include "../recovery.cpp"
#include "testing.cpp"

#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace dbbook::recovery;

namespace {

// Join a set/vector of transaction ids into a stable, printable string.
std::string join(const std::set<TxnId>& s) {
    std::string out;
    for (const TxnId& t : s) out += (out.empty() ? "" : ",") + t;
    return out;
}
std::string join(const std::vector<TxnId>& v) {
    std::set<TxnId> s(v.begin(), v.end());
    return join(s);
}

// A stable, printable representation of a database image.
std::string mapToString(const std::map<Item, Value>& m) {
    std::string out;
    for (const auto& kv : m)
        out += kv.first + "=" + std::to_string(kv.second) + ";";
    return out;
}

int statusInt(Aries::Status s) { return static_cast<int>(s); }

// -------------------------------------------------------------------------
// Figure 22.1 (pp. 819-821): cascading rollback. Initial A=30, B=15, C=40,
// D=20. T3 fails before committing; T2 read B written by T3 and must also roll
// back. Only write_item operations are undone; reads detect the cascade.
// -------------------------------------------------------------------------
void test_figure_22_1_cascading_rollback() {
    Log log;
    log.start_transaction("T3");
    log.read_item("T3", "C");
    log.write_item("T3", "B", 15, 12);   // *  B = 12
    log.start_transaction("T2");
    log.read_item("T2", "B");            // T2 reads B written by T3
    log.write_item("T2", "B", 12, 18);   // ** B = 18
    log.start_transaction("T1");
    log.read_item("T1", "A");
    log.read_item("T1", "D");
    log.write_item("T1", "D", 20, 25);   // D = 25
    log.read_item("T2", "D");            // T2 reads D written by T1 (committed-safe)
    log.write_item("T2", "D", 25, 26);   // ** D = 26
    log.read_item("T3", "A");
    // --- system crash: T3 has not committed ---

    ImmediateUpdateRecovery rec;
    std::set<TxnId> rolled = rec.cascadingRollbackSet(log, "T3");
    CHECK_EQ(join(rolled), std::string("T2,T3"));  // T2 cascades from T3

    // Database at the point of crash (all writes applied in place).
    Database db({{"A", 30}, {"B", 18}, {"C", 40}, {"D", 26}});
    rec.cascadingRollback(log, db, "T3");
    // Undo restores B to its BFIM 15; D keeps T1's committed-safe value 25.
    CHECK_EQ(db.read("A"), 30);
    CHECK_EQ(db.read("B"), 15);
    CHECK_EQ(db.read("C"), 40);
    CHECK_EQ(db.read("D"), 25);
}

// -------------------------------------------------------------------------
// Figure 22.2 (pp. 822-823): checkpoint/crash timeline. T1 committed before the
// checkpoint (ignore). T2, T3 committed after it (redo). T4, T5 active at the
// crash (ignore under deferred update; undo under immediate update).
// -------------------------------------------------------------------------
void test_figure_22_2_timeline() {
    Log log;
    log.start_transaction("T1");
    log.write_item("T1", "A", 0, 1);
    log.commit("T1");
    log.start_transaction("T3");
    log.write_item("T3", "B", 0, 1);
    log.start_transaction("T4");
    log.write_item("T4", "C", 0, 1);
    log.checkpoint({"T3", "T4"});           // active at checkpoint t1
    log.write_item("T3", "D", 0, 1);
    log.commit("T3");
    log.start_transaction("T2");
    log.write_item("T2", "E", 0, 1);
    log.commit("T2");
    log.start_transaction("T5");
    log.write_item("T5", "F", 0, 1);
    log.write_item("T4", "G", 0, 1);
    // --- system crash at t2: T4, T5 active ---

    Database dbDef({{"A", 0}, {"B", 0}, {"C", 0}, {"D", 0}, {"E", 0}, {"F", 0}, {"G", 0}});
    DeferredUpdateRecovery def;
    DeferredUpdateRecovery::Result dr = def.RDU_M(log, dbDef);
    CHECK_EQ(join(dr.redone), std::string("T2,T3"));    // committed after checkpoint
    CHECK_EQ(join(dr.ignored), std::string("T4,T5"));   // active, resubmitted

    Database dbImm({{"A", 0}, {"B", 0}, {"C", 0}, {"D", 0}, {"E", 0}, {"F", 0}, {"G", 0}});
    ImmediateUpdateRecovery imm;
    ImmediateUpdateRecovery::Result ir = imm.RIU_M(log, dbImm);
    CHECK_EQ(join(ir.redone), std::string("T2,T3"));    // redo committed-since-cp
    CHECK_EQ(join(ir.undone), std::string("T4,T5"));    // undo active
}

// -------------------------------------------------------------------------
// Figure 22.3 (p. 824): recovery using deferred update (RDU_M). The log holds
// only new values. T1 committed before the checkpoint; T4 committed after it is
// redone; T2 and T3 never committed and are ignored.
// -------------------------------------------------------------------------
void test_figure_22_3_rdu_m() {
    Log log;
    log.start_transaction("T1");
    log.write_item_deferred("T1", "D", 20);
    log.commit("T1");
    log.checkpoint({});                 // T1 already committed
    log.start_transaction("T4");
    log.write_item_deferred("T4", "B", 15);
    log.write_item_deferred("T4", "A", 20);
    log.commit("T4");
    log.start_transaction("T2");
    log.write_item_deferred("T2", "B", 12);
    log.start_transaction("T3");
    log.write_item_deferred("T3", "A", 30);
    log.write_item_deferred("T2", "D", 25);
    // --- system crash: T2, T3 not committed ---

    // Under no-steal only committed-before-checkpoint writes are on disk: D=20.
    Database db({{"A", 0}, {"B", 0}, {"C", 0}, {"D", 20}});
    DeferredUpdateRecovery def;
    DeferredUpdateRecovery::Result r = def.RDU_M(log, db);
    CHECK_EQ(join(r.redone), std::string("T4"));
    CHECK_EQ(join(r.ignored), std::string("T2,T3"));
    CHECK_EQ(db.read("A"), 20);   // T4 redone, T3's A=30 ignored
    CHECK_EQ(db.read("B"), 15);   // T4 redone, T2's B=12 ignored
    CHECK_EQ(db.read("D"), 20);   // T1's committed value, T2's D=25 ignored

    // The p. 823 optimisation (redo only the last update of each item) must
    // produce the same database.
    Database db2({{"A", 0}, {"B", 0}, {"C", 0}, {"D", 20}});
    def.RDU_M(log, db2, /*redoLastUpdateOnly=*/true);
    CHECK_EQ(mapToString(db.items()), mapToString(db2.items()));
}

// -------------------------------------------------------------------------
// Immediate update (RIU_M, p. 825): an example yielding explicit undo and redo
// lists. T1 and T3 commit; T2 is active at the crash.
// -------------------------------------------------------------------------
void test_immediate_update_undo_redo_lists() {
    Log log;
    log.start_transaction("T1");
    log.write_item("T1", "A", 1, 11);
    log.commit("T1");
    log.checkpoint({});
    log.start_transaction("T2");
    log.write_item("T2", "B", 2, 22);   // active: will be undone
    log.start_transaction("T3");
    log.write_item("T3", "C", 3, 33);
    log.commit("T3");
    // --- crash: steal/no-force means all writes reached disk ---

    Database db({{"A", 11}, {"B", 22}, {"C", 33}});
    ImmediateUpdateRecovery rec;
    ImmediateUpdateRecovery::Result r = rec.RIU_M(log, db);
    CHECK_EQ(join(r.undone), std::string("T2"));   // active undone
    CHECK_EQ(join(r.redone), std::string("T3"));   // committed-since-cp redone
    CHECK_EQ(db.read("A"), 11);
    CHECK_EQ(db.read("B"), 2);     // undone to BFIM
    CHECK_EQ(db.read("C"), 33);

    // UNDO/NO-REDO variant (steal/force): only the active transaction is undone.
    Database db2({{"A", 11}, {"B", 22}, {"C", 33}});
    ImmediateUpdateRecovery::Result r2 = rec.RIU_M_undo_no_redo(log, db2);
    CHECK_EQ(join(r2.undone), std::string("T2"));
    CHECK_EQ(db2.read("B"), 2);
}

// -------------------------------------------------------------------------
// WAL protocol and buffer policies (Section 22.1.3, pp. 817-818): violations
// must be detectable. Also exercises checkpointing (Section 22.1.4).
// -------------------------------------------------------------------------
void test_wal_and_buffer_policies() {
    // WAL rule 1: cannot overwrite the item on disk before its log record is
    // force-written.
    Log log1;
    Database db1({{"X", 5}});
    BufferCache cache1(log1, db1, {BufferCache::Steal::Steal, BufferCache::Force::NoForce});
    cache1.writeItem("T1", "X", 9);            // logged, not yet forced
    CHECK(!cache1.writePageToDisk("X"));       // WAL rule 1 violated -> detected
    CHECK(!cache1.walRespected());
    CHECK_EQ(db1.read("X"), 5);                // disk untouched
    cache1.forceLog();                         // now force the log
    CHECK(cache1.writePageToDisk("X"));         // allowed
    CHECK_EQ(db1.read("X"), 9);

    // WAL rule 2: commit cannot complete before all the transaction's log
    // records are force-written.
    Log log2;
    Database db2({{"Y", 1}});
    BufferCache cache2(log2, db2, {BufferCache::Steal::Steal, BufferCache::Force::NoForce});
    cache2.writeItem("T2", "Y", 2);
    CHECK(!cache2.completeCommit("T2"));        // rule 2 violated -> detected
    cache2.forceLog();
    CHECK(cache2.completeCommit("T2"));         // allowed once forced

    // No-steal pins pages: a pinned (uncommitted) page may not be stolen.
    Log log3;
    Database db3({{"Z", 7}});
    BufferCache cache3(log3, db3, {BufferCache::Steal::NoSteal, BufferCache::Force::NoForce});
    cache3.writeItem("T3", "Z", 8);
    cache3.forceLog();
    CHECK(!cache3.writePageToDisk("Z"));        // no-steal violation -> detected
    CHECK_EQ(db3.read("Z"), 7);

    // Taking a checkpoint flushes modified buffers and appends a [checkpoint].
    Log log4;
    Database db4({{"W", 0}});
    BufferCache cache4(log4, db4, {BufferCache::Steal::Steal, BufferCache::Force::Force});
    cache4.writeItem("T4", "W", 42);
    cache4.takeCheckpoint({"T4"});
    CHECK_EQ(db4.read("W"), 42);                // step 2 flushed the buffer
    CHECK(cache4.walRespected());
    CHECK(log4.records().back().type == LogType::Checkpoint);

    // Fuzzy checkpointing: the valid-checkpoint pointer switches only after the
    // end_checkpoint record is written.
    Log log5;
    Database db5({{"V", 0}});
    BufferCache cache5(log5, db5, {BufferCache::Steal::Steal, BufferCache::Force::NoForce});
    cache5.writeItem("T5", "V", 1);
    cache5.beginFuzzyCheckpoint();
    CHECK(!cache5.validCheckpoint().has_value());   // still the previous one
    cache5.endFuzzyCheckpoint({"T5"});
    CHECK(cache5.validCheckpoint().has_value());     // now switched
}

// -------------------------------------------------------------------------
// Shadow paging (Section 22.4, pp. 826-827): commit discards the shadow;
// recovery reinstates the shadow directory.
// -------------------------------------------------------------------------
void test_shadow_paging() {
    std::map<Item, Value> init{{"P1", 10}, {"P2", 20}, {"P3", 30}};

    // Crash during the transaction: reinstate the shadow (back to init).
    ShadowPaging crash(init);
    crash.begin();
    crash.write("P2", 99);
    crash.write("P1", 88);
    CHECK_EQ(crash.read("P2"), 99);          // current directory sees new pages
    crash.recoverFromCrash();
    CHECK_EQ(mapToString(crash.snapshot()), mapToString(init));  // NO-UNDO/NO-REDO

    // Commit then crash: the committed state survives (shadow == current).
    ShadowPaging commit(init);
    commit.begin();
    commit.write("P2", 99);
    commit.write("P1", 88);
    commit.commit();
    std::map<Item, Value> committed{{"P1", 88}, {"P2", 99}, {"P3", 30}};
    CHECK_EQ(mapToString(commit.snapshot()), mapToString(committed));
    commit.recoverFromCrash();               // a later crash finds committed data
    CHECK_EQ(mapToString(commit.snapshot()), mapToString(committed));
}

// -------------------------------------------------------------------------
// ARIES (Section 22.5, Figure 22.5, pp. 830-831). Analysis reconstructs the
// Transaction Table and Dirty Page Table; REDO starts at the smallest recLSN;
// UNDO rolls back the single loser T3 with a compensation log record.
// -------------------------------------------------------------------------
void test_figure_22_5_aries() {
    Aries a;
    a.update("T1", "C", 40, 41);        // lsn 1
    a.update("T2", "B", 15, 16);        // lsn 2
    a.commit("T1");                     // lsn 3
    long long beginLsn = a.beginCheckpoint();  // lsn 4
    a.endCheckpoint(beginLsn);          // lsn 5 (stores TT and DPT of Fig 22.5b)
    a.update("T3", "A", 30, 31);        // lsn 6
    a.update("T2", "C", 41, 42);        // lsn 7
    a.commit("T2");                     // lsn 8
    // --- crash ---

    CHECK_EQ(a.specialFile(), static_cast<long long>(4));

    Aries::AnalysisResult an = a.analysis();
    // Transaction Table after analysis (Figure 22.5c).
    CHECK_EQ(an.transactionTable["T1"].lastLsn, static_cast<long long>(3));
    CHECK_EQ(statusInt(an.transactionTable["T1"].status), statusInt(Aries::Status::Committed));
    CHECK_EQ(an.transactionTable["T2"].lastLsn, static_cast<long long>(8));
    CHECK_EQ(statusInt(an.transactionTable["T2"].status), statusInt(Aries::Status::Committed));
    CHECK_EQ(an.transactionTable["T3"].lastLsn, static_cast<long long>(6));
    CHECK_EQ(statusInt(an.transactionTable["T3"].status), statusInt(Aries::Status::InProgress));
    // Dirty Page Table after analysis (Figure 22.5c): C=1, B=2, A=6.
    CHECK_EQ(an.dirtyPageTable["C"].recLsn, static_cast<long long>(1));
    CHECK_EQ(an.dirtyPageTable["B"].recLsn, static_cast<long long>(2));
    CHECK_EQ(an.dirtyPageTable["A"].recLsn, static_cast<long long>(6));
    // REDO starts at the smallest recLSN = 1; loser set = {T3}.
    CHECK_EQ(an.redoStartLsn, static_cast<long long>(1));
    CHECK_EQ(join(an.undoSet), std::string("T3"));

    // REDO repeats history from LSN 1; LSNs {1,2,6,7} are reapplied.
    Database db({{"A", 30}, {"B", 15}, {"C", 40}});
    std::map<Item, long long> pageLSN;
    Aries::RedoResult rr = a.redo(an, db, pageLSN);
    CHECK_EQ(rr.reapplied.size(), std::size_t{4});
    CHECK_EQ(db.read("A"), 31);
    CHECK_EQ(db.read("B"), 16);
    CHECK_EQ(db.read("C"), 42);

    // UNDO rolls back the loser T3 (log record 6 only) and writes a CLR.
    Aries::UndoResult ur = a.undo(an, db, pageLSN);
    CHECK_EQ(ur.undone.size(), std::size_t{1});
    CHECK_EQ(db.read("A"), 30);   // restored to BFIM
    CHECK_EQ(db.read("B"), 16);   // committed T2 value stands
    CHECK_EQ(db.read("C"), 42);
    CHECK(a.records().back().kind == Aries::Kind::CLR);  // compensation log record
}

// -------------------------------------------------------------------------
// Two-phase commit (Section 22.6, pp. 831-832): all OK commits; any not-OK or
// timeout, or a coordinator no-vote, rolls everyone back.
// -------------------------------------------------------------------------
void test_two_phase_commit() {
    // All participants vote OK and the coordinator votes OK -> commit.
    TwoPhaseCommit ok(3);
    CHECK(ok.run() == TwoPhaseCommit::Outcome::Commit);
    for (std::size_t i = 0; i < 3; ++i)
        CHECK(ok.participant(i).state == TwoPhaseCommit::ParticipantState::Committed);
    CHECK(ok.participant(0).log.back() == std::string("commit"));

    // One participant cannot commit -> global abort.
    TwoPhaseCommit no(3);
    no.setVote(1, TwoPhaseCommit::Vote::NotOK);
    CHECK(no.run() == TwoPhaseCommit::Outcome::Abort);
    for (std::size_t i = 0; i < 3; ++i)
        CHECK(no.participant(i).state == TwoPhaseCommit::ParticipantState::Aborted);

    // A timeout counts as not OK -> abort.
    TwoPhaseCommit to(2);
    to.setVote(0, TwoPhaseCommit::Vote::Timeout);
    CHECK(to.run() == TwoPhaseCommit::Outcome::Abort);

    // The coordinator's own no-vote aborts even when all participants say OK.
    TwoPhaseCommit cv(2);
    cv.setCoordinatorVote(TwoPhaseCommit::Vote::NotOK);
    CHECK(cv.run() == TwoPhaseCommit::Outcome::Abort);
}

// -------------------------------------------------------------------------
// Catastrophic failure (Section 22.7, pp. 832-833): reload the backup, then
// redo the committed transactions recorded in the archived log.
// -------------------------------------------------------------------------
void test_catastrophic_recovery() {
    Database live({{"A", 1}, {"B", 2}});
    CatastrophicRecovery cat;
    cat.backup(live);                        // full backup to offline storage

    // Work done after the backup, captured only in the archived log.
    Log archived;
    archived.start_transaction("T1");
    archived.write_item("T1", "A", 1, 100);
    archived.commit("T1");
    archived.start_transaction("T2");
    archived.write_item("T2", "B", 2, 200); // never commits -> not redone
    // --- disk crash ---

    Database recovered = cat.recover(archived);
    CHECK_EQ(recovered.read("A"), 100);      // committed T1 redone
    CHECK_EQ(recovered.read("B"), 2);        // uncommitted T2 not applied
}

// -------------------------------------------------------------------------
// Randomized property: for random strict workloads and crash points, each
// recovery method leaves the database equal to applying exactly the committed
// transactions' writes in order. Strictness is guaranteed by giving each
// transaction its own disjoint items (the book's recovery methods assume strict
// or cascadeless schedules, p. 821).
// -------------------------------------------------------------------------
struct Workload {
    Log log;
    std::map<Item, Value> initial;
    std::map<Item, Value> crashState;   // all writes applied (immediate/steal)
    std::map<Item, Value> expected;     // committed writes applied in order
};

Workload makeWorkload(std::mt19937& rng) {
    Workload w;
    int nt = 2 + static_cast<int>(rng() % 4);          // 2..5 transactions
    std::vector<TxnId> txns;
    std::vector<std::vector<Item>> owned(static_cast<std::size_t>(nt));
    for (int k = 0; k < nt; ++k) {
        TxnId t = "T" + std::to_string(k + 1);
        txns.push_back(t);
        // Disjoint items per transaction ensures a strict schedule.
        Item x = "x" + std::to_string(k);
        Item y = "y" + std::to_string(k);
        owned[static_cast<std::size_t>(k)] = {x, y};
        w.initial[x] = static_cast<Value>(rng() % 100);
        w.initial[y] = static_cast<Value>(rng() % 100);
    }
    std::map<TxnId, bool> willCommit;
    for (const TxnId& t : txns) willCommit[t] = (rng() % 2 == 0);

    std::map<Item, Value> cur = w.initial;
    std::set<TxnId> started;
    int nops = 3 + static_cast<int>(rng() % 10);
    for (int i = 0; i < nops; ++i) {
        int k = static_cast<int>(rng() % static_cast<unsigned>(nt));
        const TxnId& t = txns[static_cast<std::size_t>(k)];
        if (!started.count(t)) { w.log.start_transaction(t); started.insert(t); }
        const std::vector<Item>& items = owned[static_cast<std::size_t>(k)];
        const Item& x = items[rng() % items.size()];
        Value nv = static_cast<Value>(rng() % 100);
        w.log.write_item(t, x, cur[x], nv);
        cur[x] = nv;
    }
    for (const TxnId& t : txns)
        if (started.count(t) && willCommit[t]) w.log.commit(t);

    w.crashState = cur;
    // Expected = initial, then committed writes applied in log order.
    std::set<TxnId> committed = w.log.committedTransactions();
    w.expected = w.initial;
    for (const LogRecord& r : w.log.records())
        if (r.type == LogType::WriteItem && committed.count(r.txn))
            w.expected[r.item] = r.newValue;
    return w;
}

void test_randomized_recovery() {
    std::mt19937 rng(20240522u);  // deterministic seed
    for (int trial = 0; trial < 300; ++trial) {
        Workload w = makeWorkload(rng);

        // Immediate update (UNDO/REDO): start from the crash state.
        Database immDb(w.crashState);
        ImmediateUpdateRecovery imm;
        imm.RIU_M(w.log, immDb);
        CHECK_EQ(mapToString(immDb.items()), mapToString(w.expected));

        // Deferred update (NO-UNDO/REDO): nothing on disk; redo all committed.
        Database defDb(w.initial);
        DeferredUpdateRecovery def;
        def.RDU_M(w.log, defDb);
        CHECK_EQ(mapToString(defDb.items()), mapToString(w.expected));

        // Same with the redo-only-last-update optimisation.
        Database defDb2(w.initial);
        def.RDU_M(w.log, defDb2, /*redoLastUpdateOnly=*/true);
        CHECK_EQ(mapToString(defDb2.items()), mapToString(w.expected));
    }
}

// Randomized ARIES: repeating history then undoing losers must also leave the
// database equal to the committed writes in order.
void test_randomized_aries() {
    std::mt19937 rng(777u);
    for (int trial = 0; trial < 200; ++trial) {
        int nt = 2 + static_cast<int>(rng() % 3);          // 2..4 transactions
        std::vector<TxnId> txns;
        std::vector<Item> items;
        std::map<Item, Value> initial;
        for (int k = 0; k < nt; ++k) {
            txns.push_back("T" + std::to_string(k + 1));
            Item p = "p" + std::to_string(k);              // disjoint page per txn
            items.push_back(p);
            initial[p] = static_cast<Value>(rng() % 100);
        }
        std::map<TxnId, bool> willCommit;
        for (const TxnId& t : txns) willCommit[t] = (rng() % 2 == 0);

        Aries a;
        std::map<Item, Value> cur = initial;
        int nops = 2 + static_cast<int>(rng() % 6);
        bool checkpointed = false;
        for (int i = 0; i < nops; ++i) {
            int k = static_cast<int>(rng() % static_cast<unsigned>(nt));
            const Item& p = items[static_cast<std::size_t>(k)];
            Value nv = static_cast<Value>(rng() % 100);
            a.update(txns[static_cast<std::size_t>(k)], p, cur[p], nv);
            cur[p] = nv;
            if (!checkpointed && i == nops / 2) {           // one fuzzy checkpoint
                long long b = a.beginCheckpoint();
                a.endCheckpoint(b);
                checkpointed = true;
            }
        }
        std::set<TxnId> committed;
        for (const TxnId& t : txns)
            if (willCommit[t]) { a.commit(t); committed.insert(t); }

        Aries::AnalysisResult an = a.analysis();
        Database db(initial);
        std::map<Item, long long> pageLSN;
        a.redo(an, db, pageLSN);
        a.undo(an, db, pageLSN);

        std::map<Item, Value> expected = initial;
        for (const Aries::Record& r : a.records())
            if (r.kind == Aries::Kind::Update && committed.count(r.txn))
                expected[r.page] = r.newValue;
        CHECK_EQ(mapToString(db.items()), mapToString(expected));
    }
}

}  // namespace

int main() {
    test_figure_22_1_cascading_rollback();
    test_figure_22_2_timeline();
    test_figure_22_3_rdu_m();
    test_immediate_update_undo_redo_lists();
    test_wal_and_buffer_policies();
    test_shadow_paging();
    test_figure_22_5_aries();
    test_two_phase_commit();
    test_catastrophic_recovery();
    test_randomized_recovery();
    test_randomized_aries();
    return testing::summary("recovery");
}
