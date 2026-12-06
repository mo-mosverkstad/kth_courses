// Tests for lock_manager.cpp -- Elmasri & Navathe 7th ed., Section 21.1 (pp. 782-792),
// plus IV1351 course conventions (Quiz 4), labelled as such.
#include "../lock_manager.cpp"
#include "testing.cpp"

#include <map>
#include <string>
#include <utility>
#include <vector>

using namespace dbbook::locking;

namespace {

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const std::string& x : v) s += (s.empty() ? "" : " | ") + x;
    return s;
}

// Values of X and Y after a schedule of the Figure 21.3 transactions: every
// write computes item := X + Y from the transaction's local copies (p. 787).
std::pair<int, int> evaluateXY(const std::vector<Operation>& s) {
    std::map<std::string, int> db{{"X", 20}, {"Y", 30}};
    std::map<TxnId, std::map<std::string, int>> local;
    for (const Operation& op : s) {
        if (op.type == OpType::ReadItem) local[op.txn][op.item] = db[op.item];
        else if (op.type == OpType::WriteItem) db[op.item] = local[op.txn]["X"] + local[op.txn]["Y"];
    }
    return {db["X"], db["Y"]};
}

SchedulerOptions options(TwoPhaseVariant v, DeadlockHandling d = DeadlockHandling::None, bool autoLock = false) {
    SchedulerOptions o;
    o.variant = v;
    o.deadlock = d;
    o.autoLock = autoLock;
    return o;
}

// Figure 21.3(a) (p. 787) and Figure 21.4 (p. 788).
const std::string T1_fig213 = "S1(Y) r1(Y) U1(Y) X1(X) r1(X) w1(X) U1(X)";
const std::string T2_fig213 = "S2(X) r2(X) U2(X) X2(Y) r2(Y) w2(Y) U2(Y)";
const std::string T1_fig214 = "S1(Y) r1(Y) X1(X) U1(Y) r1(X) w1(X) U1(X)";
const std::string T2_fig214 = "S2(X) r2(X) X2(Y) U2(X) r2(Y) w2(Y) U2(Y)";
// Figure 21.5(a) (p. 790): partial schedule of T1' and T2' in deadlock ...
const std::string fig215_partial = "S1(Y) r1(Y) S2(X) r2(X) X1(X) X2(Y)";
// ... and the same interleaving continued with the rest of T1' and T2'.
const std::string fig215_full = fig215_partial + " U1(Y) r1(X) w1(X) U1(X) U2(X) r2(Y) w2(Y) U2(Y)";

void testCompatibility() {
    // Figure 21.6(a) (p. 797): only read/read is compatible.
    CHECK(compatible(LockMode::Read, LockMode::Read));
    CHECK(!compatible(LockMode::Read, LockMode::Write));
    CHECK(!compatible(LockMode::Write, LockMode::Read));
    CHECK(!compatible(LockMode::Write, LockMode::Write));
}

void testParse() {
    const auto p = parseOps("S1(Y), r12(Y); U1(Y) c1 a2 l3(X) u3(X)");
    CHECK_EQ(p.size(), std::size_t{7});
    CHECK_EQ(toString(p), std::string("S1(Y) r12(Y) U1(Y) c1 a2 l3(X) u3(X)"));
    CHECK(p[1] == ops::read_item(12, "Y"));
}

void testBinaryLocks() {
    // Figure 21.1 (p. 783).
    using R = BinaryLockManager::Result;
    BinaryLockManager b;
    CHECK(b.lock_item(1, "X") == R::Granted);
    CHECK_EQ(b.LOCK("X"), 1);
    CHECK_EQ(b.locking_transaction("X").value_or(0), 1);
    CHECK(b.lock_item(2, "X") == R::Waiting);
    CHECK(b.lock_item(3, "X") == R::Waiting);
    CHECK_EQ(b.waiting("X").size(), std::size_t{2});
    CHECK(b.lock_item(1, "X") == R::AlreadyHolds);  // rule 3
    CHECK(!b.unlock_item(2, "X").ok);              // rule 4
    auto u = b.unlock_item(1, "X");
    CHECK(u.ok);
    CHECK_EQ(u.woken.value_or(0), 2);  // FIFO waiting queue
    CHECK_EQ(b.locking_transaction("X").value_or(0), 2);
    CHECK_EQ(b.unlock_item(2, "X").woken.value_or(0), 3);
    u = b.unlock_item(3, "X");
    CHECK(u.ok && !u.woken);
    CHECK_EQ(b.LOCK("X"), 0);
    CHECK_EQ(b.lockTableSize(), std::size_t{0});  // only locked items are kept (p. 783)

    // The four rules (pp. 783-784).
    CHECK(BinaryLockManager::checkRules(parseOps("l1(X) r1(X) w1(X) u1(X)")).empty());
    CHECK_EQ(join(BinaryLockManager::checkRules(parseOps("r1(X) l1(X) l1(X) u1(X) w1(X) u1(X) l1(Y)"))),
             std::string("rule 1: r1(X) | rule 3: l1(X) | rule 2: w1(X) | rule 4: u1(X) | rule 2: no unlock_item(Y)"));
}

void testSharedExclusiveLocks() {
    // Figure 21.2 (p. 785) with the lock table record <item, LOCK, no_of_reads, locking_transaction(s)> (p. 784).
    using R = LockManager::Result;
    LockManager lm;
    CHECK(lm.read_lock(1, "X") == R::Granted);
    CHECK_EQ(stateName(lm.LOCK("X")), std::string("read-locked"));
    CHECK_EQ(lm.no_of_reads("X"), 1);
    CHECK(lm.read_lock(2, "X") == R::Granted);
    CHECK_EQ(lm.no_of_reads("X"), 2);
    CHECK_EQ(lm.locking_transactions("X").size(), std::size_t{2});
    CHECK(lm.write_lock(3, "X") == R::Waiting);
    CHECK_EQ(lm.waitingQueue("X").size(), std::size_t{1});
    CHECK(lm.unlock(1, "X"));
    CHECK_EQ(lm.no_of_reads("X"), 1);
    CHECK(lm.takeWoken().empty());
    CHECK(lm.unlock(2, "X"));  // no_of_reads = 0 -> unlocked -> wake up the waiting writer
    const auto woken = lm.takeWoken();
    CHECK_EQ(woken.size(), std::size_t{1});
    CHECK_EQ(woken[0].txn, 3);
    CHECK(woken[0].mode == LockMode::Write);
    CHECK_EQ(stateName(lm.LOCK("X")), std::string("write-locked"));
    CHECK(!lm.unlock(1, "X"));  // rule 6
    CHECK(lm.unlock(3, "X"));
    CHECK_EQ(lm.lockTableSize(), std::size_t{0});

    // The six rules (pp. 785-786).
    CHECK(LockManager::checkRules(parseOps("S1(X) r1(X) X1(Y) w1(Y) U1(X) U1(Y)")).empty());
    CHECK_EQ(join(LockManager::checkRules(parseOps("r1(A) S1(B) w1(B) S1(C) S1(C) X1(D) X1(D) U1(E) U1(C) r1(C)"))),
             std::string("rule 1: r1(A) | rule 2: w1(B) | rule 4: S1(C) | rule 5: X1(D) | rule 6: U1(E) | "
                         "rule 3: r1(C) | rule 3: no unlock(B) | rule 3: no unlock(D)"));
    // Locks still held at commit are released by the system.
    CHECK(LockManager::checkRules(parseOps("S1(A) r1(A) c1")).empty());
    // Rules 4 and 5 relaxed for conversion (p. 786).
    CHECK(LockManager::checkRules(parseOps("S1(X) X1(X) S1(X) U1(X)"), true).empty());
    CHECK_EQ(join(LockManager::checkRules(parseOps("S1(X) X1(X) S1(X) U1(X)"), false)),
             std::string("rule 5: X1(X) | rule 4: S1(X)"));
}

void testLockConversion() {
    // Upgrading and downgrading (p. 786).
    using R = LockManager::Result;
    LockManager lm;
    CHECK(lm.read_lock(1, "A") == R::Granted);
    CHECK(lm.write_lock(1, "A") == R::Upgraded);  // T1 is the only reader
    CHECK_EQ(stateName(lm.LOCK("A")), std::string("write-locked"));
    CHECK(lm.read_lock(1, "A") == R::AlreadyHeld);  // course convention: S while holding X is granted
    CHECK_EQ(stateName(lm.LOCK("A")), std::string("write-locked"));
    CHECK(lm.downgrade(1, "A"));
    CHECK_EQ(stateName(lm.LOCK("A")), std::string("read-locked"));
    CHECK_EQ(lm.no_of_reads("A"), 1);
    CHECK(lm.read_lock(2, "A") == R::Granted);
    CHECK(lm.write_lock(1, "A") == R::Waiting);  // not the only reader: must wait
    CHECK(lm.isWaiting(1));
    CHECK(lm.unlock(2, "A"));  // T1 is now the sole reader: upgrade granted
    const auto w = lm.takeWoken();
    CHECK_EQ(w.size(), std::size_t{1});
    CHECK_EQ(w[0].txn, 1);
    CHECK_EQ(stateName(lm.LOCK("A")), std::string("write-locked"));
    CHECK_EQ(lm.locking_transactions("A").size(), std::size_t{1});

    // Book variant: read_lock(X) by the writer downgrades (p. 786).
    LockManager lm2(true);
    CHECK(lm2.write_lock(1, "B") == R::Granted);
    CHECK(lm2.read_lock(2, "B") == R::Waiting);
    CHECK(lm2.read_lock(1, "B") == R::Downgraded);
    CHECK_EQ(lm2.takeWoken().size(), std::size_t{1});  // T2 now shares B
    CHECK_EQ(lm2.no_of_reads("B"), 2);

    // Conversion and 2PL (pp. 786-787): upgrade in the growing phase,
    // downgrade in the shrinking phase.
    using S = TwoPhaseLockingScheduler;
    CHECK(S::follows2PL(parseOps("S1(A) X1(A) U1(A)")));
    CHECK_EQ(S::firstTwoPhaseViolation(parseOps("S1(A) S1(B) U1(B) X1(A)")).value_or(99), std::size_t{3});
    CHECK(S::follows2PL(parseOps("X1(A) X1(B) S1(A) U1(A) U1(B)")));
    CHECK_EQ(S::firstTwoPhaseViolation(parseOps("X1(A) S1(A) X1(B)")).value_or(99), std::size_t{2});
}

void testFigure213() {
    // Figure 21.3 (p. 787): T1 and T2 follow the locking rules but not 2PL.
    using S = TwoPhaseLockingScheduler;
    CHECK(LockManager::checkRules(parseOps(T1_fig213)).empty());
    CHECK(LockManager::checkRules(parseOps(T2_fig213)).empty());
    CHECK(!S::follows2PL(parseOps(T1_fig213)));
    CHECK_EQ(S::firstTwoPhaseViolation(parseOps(T1_fig213)).value_or(99), std::size_t{3});  // write_lock(X) after unlock(Y)
    CHECK_EQ(S::firstTwoPhaseViolation(parseOps(T2_fig213)).value_or(99), std::size_t{3});

    // Figure 21.3(b): the two serial schedules.
    auto r12 = evaluateXY(parseOps(T1_fig213 + " " + T2_fig213));
    CHECK_EQ(r12.first, 50);
    CHECK_EQ(r12.second, 80);
    auto r21 = evaluateXY(parseOps(T2_fig213 + " " + T1_fig213));
    CHECK_EQ(r21.first, 70);
    CHECK_EQ(r21.second, 50);

    // Figure 21.3(c): nonserializable schedule S, allowed by the locking rules alone.
    const std::string S_ = "S1(Y) r1(Y) U1(Y) S2(X) r2(X) U2(X) X2(Y) r2(Y) w2(Y) U2(Y) X1(X) r1(X) w1(X) U1(X)";
    TwoPhaseLockingScheduler none(options(TwoPhaseVariant::None));
    none.run(S_);
    CHECK_EQ(none.executedString(), S_);  // every request granted
    auto rs = evaluateXY(none.executed());
    CHECK_EQ(rs.first, 50);  // X=50, Y=50: matches no serial result
    CHECK_EQ(rs.second, 50);
    CHECK_EQ(none.twoPhaseViolationsString(), std::string("X2(Y) X1(X)"));
    CHECK(none.ruleViolations().empty());
    CHECK_EQ(none.status(1), std::string("finished"));
    CHECK_EQ(none.status(2), std::string("finished"));
    // The lock count of T1 goes up, down, up: not two-phase.
    CHECK(!S::analyseTrace(none.lockCountTrace(1)).twoPhase);

    // Enforcing basic 2PL rejects the lock requests issued after an unlock.
    TwoPhaseLockingScheduler basic(options(TwoPhaseVariant::Basic));
    basic.run(S_);
    CHECK_EQ(basic.twoPhaseViolationsString(), std::string("X2(Y) X1(X)"));
    CHECK_EQ(basic.executedString(), std::string("S1(Y) r1(Y) U1(Y) S2(X) r2(X) U2(X) a2 a1"));
    CHECK_EQ(basic.status(1), std::string("aborted"));
    CHECK_EQ(basic.status(2), std::string("aborted"));
}

void testFigure214() {
    // Figure 21.4 (p. 788): T1' and T2' follow 2PL; schedule S is no longer
    // possible because T2' read_lock(X) waits until T1' unlocks X (p. 787).
    using S = TwoPhaseLockingScheduler;
    CHECK(S::follows2PL(parseOps(T1_fig214)));
    CHECK(S::follows2PL(parseOps(T2_fig214)));
    CHECK(!S::isConservative2PL(parseOps(T1_fig214)));
    CHECK(S::isConservative2PL(parseOps("S1(Y) X1(X) r1(Y) U1(Y) r1(X) w1(X) U1(X)")));

    // Same interleaving pattern as Figure 21.3(c).
    const std::string in = "S1(Y) r1(Y) X1(X) S2(X) r2(X) X2(Y) U2(X) r2(Y) w2(Y) U2(Y) U1(Y) r1(X) w1(X) U1(X)";
    TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic));
    s.run(in);
    CHECK_EQ(s.executedString(),
             std::string("S1(Y) r1(Y) X1(X) U1(Y) r1(X) w1(X) U1(X) S2(X) r2(X) X2(Y) U2(X) r2(Y) w2(Y) U2(Y)"));
    CHECK_EQ(s.countEvents(2, EventKind::Blocked), std::size_t{1});
    auto r = evaluateXY(s.executed());
    CHECK_EQ(r.first, 50);  // = serial T1' T2'
    CHECK_EQ(r.second, 80);
    CHECK(s.twoPhaseViolations().empty());
}

void testFigure215Deadlock() {
    // Figure 21.5 (p. 790): T1' waits for X (held by T2'), T2' waits for Y (held by T1').
    for (TwoPhaseVariant v : {TwoPhaseVariant::Basic, TwoPhaseVariant::Strict, TwoPhaseVariant::Rigorous}) {
        TwoPhaseLockingScheduler s(options(v));  // strict and rigorous 2PL are not deadlock-free (p. 789)
        s.run(fig215_partial);
        CHECK(s.deadlocked());
    }
    TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic));
    s.run(fig215_partial);
    const WaitForGraph g = s.waitForGraph();  // Figure 21.5(b)
    CHECK_EQ(g.edgesString(), std::string("T1->T2(X) T2->T1(Y)"));
    const auto cycles = g.allCycles();
    CHECK_EQ(cycles.size(), std::size_t{1});
    CHECK_EQ(WaitForGraph::cycleString(cycles[0]), std::string("T1->T2->T1"));
    CHECK_EQ(s.status(1), std::string("blocked"));
    CHECK_EQ(s.status(2), std::string("blocked"));
    CHECK_EQ(s.blockedTransactions().size(), std::size_t{2});
}

void testDeadlockHandlingOnFigure215() {
    // T2' (or T1') is aborted and restarted; the result equals a serial schedule.
    const std::string t1First =
        "S1(Y) r1(Y) S2(X) r2(X) a2 X1(X) U1(Y) r1(X) w1(X) U1(X) S2(X) r2(X) X2(Y) U2(X) r2(Y) w2(Y) U2(Y)";
    const std::string t2First =
        "S1(Y) r1(Y) S2(X) r2(X) a1 X2(Y) U2(X) r2(Y) w2(Y) U2(Y) S1(Y) r1(Y) X1(X) U1(Y) r1(X) w1(X) U1(X)";

    {   // Deadlock detection (pp. 791-792): victim = youngest with fewest updates (T2').
        TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic, DeadlockHandling::Detection));
        s.run(fig215_full);
        CHECK_EQ(s.executedString(), t1First);
        CHECK_EQ(s.abortCount(2), 1);
        CHECK_EQ(s.restartCount(2), 1);
        CHECK(!s.deadlocked());
        CHECK_EQ(s.status(1), std::string("finished"));
        CHECK_EQ(s.status(2), std::string("finished"));
        auto r = evaluateXY(s.executed());
        CHECK_EQ(r.first, 50);
        CHECK_EQ(r.second, 80);
    }
    {   // Wait-die (p. 790), TS(T1')=1 < TS(T2')=2: T1' waits, T2' dies.
        TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic, DeadlockHandling::WaitDie));
        s.run(fig215_full);
        CHECK_EQ(s.executedString(), t1First);
        CHECK_EQ(s.countEvents(1, EventKind::Blocked), std::size_t{1});
        CHECK_EQ(s.timestamp(2), 2LL);  // restarted with the same timestamp (no starvation, p. 792)
    }
    {   // Wound-wait (p. 790): older T1' wounds T2' instead of waiting.
        TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic, DeadlockHandling::WoundWait));
        s.run(fig215_full);
        CHECK_EQ(s.executedString(), t1First);
        CHECK_EQ(s.countEvents(1, EventKind::Blocked), std::size_t{0});
    }
    {   // Wound-wait with T2' older: younger T1' waits, then T2' wounds T1'.
        SchedulerOptions o = options(TwoPhaseVariant::Basic, DeadlockHandling::WoundWait);
        o.timestamps = {{1, 2}, {2, 1}};
        TwoPhaseLockingScheduler s(o);
        s.run(fig215_full);
        CHECK_EQ(s.executedString(), t2First);
        auto r = evaluateXY(s.executed());
        CHECK_EQ(r.first, 70);  // = serial T2' T1'
        CHECK_EQ(r.second, 50);
    }
    {   // No waiting (p. 791): T1' cannot get X and is aborted at once.
        TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic, DeadlockHandling::NoWaiting));
        s.run(fig215_full);
        CHECK_EQ(s.executedString(), t2First);
        CHECK_EQ(s.countEvents(1, EventKind::Blocked), std::size_t{0});
    }
    {   // Cautious waiting (p. 791): T1' waits (T2' not blocked); T2' aborts (T1' blocked).
        TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic, DeadlockHandling::CautiousWaiting));
        s.run(fig215_full);
        CHECK_EQ(s.executedString(), t1First);
    }
    {   // Timeouts (p. 792): T1' waits longest and is aborted after 2 ticks.
        SchedulerOptions o = options(TwoPhaseVariant::Basic, DeadlockHandling::Timeout);
        o.timeout = 2;
        TwoPhaseLockingScheduler s(o);
        s.run(fig215_full);
        CHECK_EQ(s.executedString(), t2First);
        CHECK_EQ(s.abortCount(1), 1);
        CHECK_EQ(s.abortCount(2), 0);
    }
    {   // Conservative 2PL (p. 788) is deadlock-free: T2' waits for all its items.
        TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Conservative));
        s.run(fig215_full);
        CHECK_EQ(s.executedString(),
                 std::string("X1(X) S1(Y) r1(Y) U1(Y) r1(X) w1(X) U1(X) S2(X) X2(Y) r2(X) U2(X) r2(Y) w2(Y) U2(Y)"));
        CHECK(!s.deadlocked());
        CHECK_EQ(s.abortCount(1) + s.abortCount(2), 0);
        CHECK_EQ(s.countEvents(2, EventKind::Blocked), std::size_t{1});
        auto r = evaluateXY(s.executed());
        CHECK_EQ(r.first, 50);
        CHECK_EQ(r.second, 80);
    }
    // Ordering of items (p. 790).
    CHECK(DeadlockPrevention::followsItemOrdering(parseOps("S1(A) X1(B) X1(A) U1(A)")));
    CHECK(!DeadlockPrevention::followsItemOrdering(parseOps(T1_fig214)));  // Y before X
}

void testStrictAndRigorous() {
    // Strict 2PL holds write locks, rigorous 2PL all locks, until commit (pp. 788-789).
    using S = TwoPhaseLockingScheduler;
    CHECK(S::follows2PL(parseOps("S1(A) r1(A) X1(B) w1(B) U1(A) U1(B) c1")));
    CHECK(!S::isStrict2PL(parseOps("S1(A) r1(A) X1(B) w1(B) U1(A) U1(B) c1")));
    CHECK(S::isStrict2PL(parseOps("S1(A) r1(A) X1(B) w1(B) U1(A) c1 U1(B)")));
    CHECK(!S::isRigorous2PL(parseOps("S1(A) r1(A) X1(B) w1(B) U1(A) c1 U1(B)")));
    CHECK(S::isRigorous2PL(parseOps("S1(A) r1(A) X1(B) w1(B) c1 U1(A) U1(B)")));
    CHECK(S::isStrict2PL(parseOps("S1(A) r1(A) X1(B) w1(B) c1")));
    CHECK(S::isRigorous2PL(parseOps("S1(A) r1(A) X1(B) w1(B) c1")));

    const std::string in = "S1(A) r1(A) X1(B) w1(B) U1(A) U1(B) X2(A) w2(A) S2(B) r2(B) c2 c1";
    TwoPhaseLockingScheduler basic(options(TwoPhaseVariant::Basic));
    basic.run(in);
    // T2 reads B written by the uncommitted T1 and commits first (not strict).
    CHECK_EQ(basic.executedString(),
             std::string("S1(A) r1(A) X1(B) w1(B) U1(A) U1(B) X2(A) w2(A) S2(B) r2(B) c2 U2(A) U2(B) c1"));
    TwoPhaseLockingScheduler strict(options(TwoPhaseVariant::Strict));
    strict.run(in);
    CHECK_EQ(strict.executedString(),
             std::string("S1(A) r1(A) X1(B) w1(B) U1(A) X2(A) w2(A) c1 U1(B) S2(B) r2(B) c2 U2(A) U2(B)"));
    CHECK_EQ(strict.countEvents(1, EventKind::Deferred), std::size_t{1});
    TwoPhaseLockingScheduler rigorous(options(TwoPhaseVariant::Rigorous));
    rigorous.run(in);
    CHECK_EQ(rigorous.executedString(),
             std::string("S1(A) r1(A) X1(B) w1(B) c1 U1(A) U1(B) X2(A) w2(A) S2(B) r2(B) c2 U2(A) U2(B)"));
    CHECK_EQ(rigorous.countEvents(1, EventKind::Deferred), std::size_t{2});
    CHECK_EQ(rigorous.status(1), std::string("committed"));
    CHECK_EQ(rigorous.status(2), std::string("committed"));
}

void testLockCountTraces() {
    // System-generated lock requests (p. 789) and the variants' lock-count
    // shapes. Shape labels are a course convention (IV1351 Quiz 4).
    using S = TwoPhaseLockingScheduler;
    using V = std::vector<std::size_t>;
    const std::string p = "r1(A) r1(B) w1(C) c1";
    {
        S s(options(TwoPhaseVariant::Basic, DeadlockHandling::None, true));
        s.run(p);
        CHECK_EQ(s.executedString(), std::string("S1(A) r1(A) S1(B) r1(B) X1(C) w1(C) U1(A) U1(B) U1(C) c1"));
        CHECK(s.lockCountTrace(1) == V({1, 1, 2, 2, 3, 3, 2, 1, 0, 0}));
        const auto shape = S::analyseTrace(s.lockCountTrace(1));
        CHECK(shape.twoPhase && !shape.verticalRise && !shape.verticalFall);
        CHECK_EQ(shape.courseLabel, std::string("sloped fall (not strong strict)"));
    }
    {
        S s(options(TwoPhaseVariant::Strict, DeadlockHandling::None, true));
        s.run(p);
        CHECK_EQ(s.executedString(), std::string("S1(A) r1(A) S1(B) r1(B) X1(C) w1(C) U1(A) U1(B) c1 U1(C)"));
        CHECK(s.lockCountTrace(1) == V({1, 1, 2, 2, 3, 3, 2, 1, 0}));
        CHECK(!S::analyseTrace(s.lockCountTrace(1)).verticalFall);
    }
    {
        S s(options(TwoPhaseVariant::Rigorous, DeadlockHandling::None, true));  // SS2PL
        s.run(p);
        CHECK_EQ(s.executedString(), std::string("S1(A) r1(A) S1(B) r1(B) X1(C) w1(C) c1 U1(A) U1(B) U1(C)"));
        CHECK(s.lockCountTrace(1) == V({1, 1, 2, 2, 3, 3, 0}));
        CHECK_EQ(S::analyseTrace(s.lockCountTrace(1)).courseLabel, std::string("strong strict (SS2PL)"));
        CHECK_EQ(variantName(TwoPhaseVariant::Rigorous), std::string("rigorous 2PL (SS2PL)"));
    }
    {
        S s(options(TwoPhaseVariant::Conservative, DeadlockHandling::None, true));
        s.run(p);
        CHECK_EQ(s.executedString(), std::string("S1(A) S1(B) X1(C) r1(A) U1(A) r1(B) U1(B) w1(C) U1(C) c1"));
        CHECK(s.lockCountTrace(1) == V({3, 3, 2, 2, 1, 1, 0, 0}));
        const auto shape = S::analyseTrace(s.lockCountTrace(1));
        CHECK(shape.verticalRise && !shape.verticalFall);
        CHECK_EQ(shape.courseLabel, std::string("conservative"));
    }
    {
        S s(options(TwoPhaseVariant::None, DeadlockHandling::None, true));  // naive locking
        s.run(p);
        CHECK_EQ(s.executedString(), std::string("S1(A) r1(A) U1(A) S1(B) r1(B) U1(B) X1(C) w1(C) U1(C) c1"));
        CHECK(s.lockCountTrace(1) == V({1, 1, 0, 1, 1, 0, 1, 1, 0, 0}));
        CHECK_EQ(S::analyseTrace(s.lockCountTrace(1)).courseLabel, std::string("naive (non-2PL)"));
        CHECK_EQ(s.twoPhaseViolationsString(), std::string("S1(B) X1(C)"));
    }
    CHECK_EQ(S::analyseTrace(V({0, 2, 2, 0})).courseLabel, std::string("conservative SS2PL"));
}

void testCourseGradedQuiz4Q8() {
    // Course convention (IV1351 Graded Quiz 4 Q8): grant/block per request.
    LockManager lm;
    CHECK_EQ(LockManager::name(lm.read_lock(3, "A")), std::string("Granted"));    // Q1
    CHECK_EQ(LockManager::name(lm.read_lock(4, "B")), std::string("Granted"));    // Q2
    CHECK_EQ(LockManager::name(lm.write_lock(3, "A")), std::string("Upgraded"));  // Q3 sole holder upgrades
    CHECK_EQ(LockManager::name(lm.read_lock(1, "B")), std::string("Granted"));    // Q4
    CHECK_EQ(LockManager::name(lm.read_lock(2, "A")), std::string("Waiting"));    // Q5 blocked
    CHECK_EQ(LockManager::name(lm.write_lock(1, "C")), std::string("Granted"));   // Q6
    CHECK_EQ(LockManager::name(lm.write_lock(4, "C")), std::string("Waiting"));   // Q7 blocked
    const auto q8 = lm.read_lock(3, "A");                                         // Q8 already holds X
    CHECK_EQ(LockManager::name(q8), std::string("AlreadyHeld"));
    CHECK(LockManager::isGranted(q8));
}

void testCourseNonGradedQuiz4Q9() {
    // Course convention (IV1351 non-graded Quiz 4 Q9): wait-for edges, no cycle.
    TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic));
    s.run("S3(B) S1(B) X4(D) X2(A) X3(D) X4(C) S2(B) S2(C) S1(A)");
    CHECK_EQ(s.waitForGraph().edgesString(), std::string("T1->T2(A) T2->T4(C) T3->T4(D)"));
    CHECK(!s.deadlocked());
    CHECK_EQ(s.blockedTransactions().size(), std::size_t{3});
}

void testCourseNonGradedQuiz4Q8() {
    // Course convention (IV1351 non-graded Quiz 4 Q8): deadlock or not.
    auto deadlocks = [](const std::string& in) {
        TwoPhaseLockingScheduler s(options(TwoPhaseVariant::Basic));
        s.run(in);
        return s.deadlocked();
    };
    CHECK(!deadlocks("S1(A) X2(B) r2(B) X1(B) r1(B) S2(A)"));  // (a)
    CHECK(deadlocks("S1(B) X2(A) r2(A) S1(A) X2(B) r2(B)"));   // (b)
    CHECK(!deadlocks("S1(A) S2(B) r2(B) r1(A) S1(B) S2(A)"));  // (c) all shared
    CHECK(!deadlocks("S1(A) S2(B) r2(B) r1(A) X2(A) X2(B)"));  // (d)
    CHECK(deadlocks("X1(A) X2(B) r2(B) r1(A) S1(B) S2(A)"));   // (e)

    TwoPhaseLockingScheduler b(options(TwoPhaseVariant::Basic));
    b.run("S1(B) X2(A) r2(A) S1(A) X2(B) r2(B)");
    CHECK_EQ(b.waitForGraph().edgesString(), std::string("T1->T2(A) T2->T1(B)"));
    TwoPhaseLockingScheduler a(options(TwoPhaseVariant::Basic));
    a.run("S1(A) X2(B) r2(B) X1(B) r1(B) S2(A)");
    CHECK_EQ(a.status(1), std::string("blocked"));
    CHECK_EQ(a.waitForGraph().edgesString(), std::string("T1->T2(B)"));
}

void testCourseNonGradedQuiz4Q7() {
    // Course convention (IV1351 non-graded Quiz 4 Q7): one cycle, victims on the cycle.
    WaitForGraph g;
    const std::vector<std::pair<TxnId, TxnId>> edges = {{6, 7}, {7, 3}, {3, 4}, {3, 1}, {3, 2},
                                                        {4, 1}, {2, 1}, {2, 5}, {5, 6}};
    for (const auto& e : edges) g.addEdge(e.first, e.second);
    CHECK_EQ(g.edgeCount(), std::size_t{9});
    const auto cycles = g.allCycles();
    CHECK_EQ(cycles.size(), std::size_t{1});
    CHECK_EQ(WaitForGraph::cycleString(cycles[0]), std::string("T2->T5->T6->T7->T3->T2"));
    CHECK(g.isDeadlocked());
    CHECK(g.isValidVictim(5));
    CHECK(g.isValidVictim(7));
    CHECK(!g.isValidVictim(1));  // out-degree 0
    CHECK(!g.isValidVictim(4));
    CHECK_EQ(g.outDegree(1), std::size_t{0});
    CHECK_EQ(g.nodesOnCycles().size(), std::size_t{5});
    // Victim selection (p. 792): youngest with fewest updates.
    CHECK_EQ(g.chooseVictim().value_or(0), 7);
    std::map<TxnId, WaitForGraph::VictimInfo> info = {
        {1, {1, 0}}, {2, {2, 5}}, {3, {3, 5}}, {4, {4, 0}}, {5, {5, 1}}, {6, {6, 5}}, {7, {7, 5}}};
    CHECK_EQ(g.chooseVictim(info).value_or(0), 5);  // T1 and T4 have fewer updates but are not on the cycle
    CHECK_EQ(g.chooseVictims(info).size(), std::size_t{1});
    WaitForGraph h = g;
    h.removeNode(5);
    CHECK(!h.hasCycle());
}

// Lock table of IV1351 Graded Quiz 4 Q6 at time 459.
struct Q6 {
    LockManager lm;
    DeadlockPrevention dp;
    Q6() {
        lm.write_lock(1, "Q");
        lm.read_lock(1, "X");
        lm.read_lock(1, "A");
        lm.read_lock(2, "B");
        lm.read_lock(2, "A");
        lm.read_lock(3, "A");
        lm.write_lock(4, "P");
        lm.read_lock(4, "X");
        dp.setTimestamp(1, 3);
        dp.setTimestamp(2, 299);
        dp.setTimestamp(3, 23);
        dp.setTimestamp(4, 335);
        dp.setTimestamp(5, 459);  // new transaction started now
    }
};

void testWaitDieWoundWait() {
    // Small cases of the rules (p. 790): TS(Ti)=5 older than TS(Tj)=9.
    DeadlockPrevention dp;
    dp.setTimestamp(10, 5);
    dp.setTimestamp(20, 9);
    CHECK(dp.wait_die(10, {20}).wait);             // older waits
    CHECK(dp.wait_die(20, {10}).abortRequester);   // younger dies
    CHECK(dp.wound_wait(10, {20}).abortHolders == std::vector<TxnId>({20}));  // older wounds younger
    CHECK(dp.wound_wait(20, {10}).wait);           // younger waits
    CHECK(dp.no_waiting(10, {20}).abortRequester);  // p. 791
    CHECK(dp.cautious_waiting(10, {20}, {20}).abortRequester);  // holder blocked -> abort
    CHECK(dp.cautious_waiting(10, {20}, {}).wait);              // holder running -> wait

    // Course convention (IV1351 Graded Quiz 4 Q6).
    {   // (a) T4 requests X(Q) under wait-die: T4 (335) younger than T1 (3) -> dies.
        Q6 q;
        const auto out = q.dp.request(q.lm, PreventionScheme::WaitDie, 4, "Q", LockMode::Write);
        CHECK_EQ(outcomeName(out.kind), std::string("RequesterAborted"));
        CHECK_EQ(q.lm.lockCount(4), std::size_t{0});  // rolled back: X(P), S(X) released
        CHECK(out.reason.find("T4 dies") != std::string::npos);
    }
    {   // (b) T1 requests S(B) under wound-wait: compatible, no rule applies.
        Q6 q;
        const auto out = q.dp.request(q.lm, PreventionScheme::WoundWait, 1, "B", LockMode::Read);
        CHECK_EQ(outcomeName(out.kind), std::string("Granted"));
        CHECK(out.abortedHolders.empty());
        CHECK_EQ(q.lm.no_of_reads("B"), 2);
    }
    {   // (c) T1 requests X(P) under wound-wait: T1 wounds T4 and gets the lock.
        Q6 q;
        const auto out = q.dp.request(q.lm, PreventionScheme::WoundWait, 1, "P", LockMode::Write);
        CHECK_EQ(outcomeName(out.kind), std::string("Granted"));
        CHECK(out.abortedHolders == std::vector<TxnId>({4}));
        CHECK(q.lm.heldMode(1, "P") == std::optional<LockMode>(LockMode::Write));
        CHECK_EQ(q.lm.lockCount(4), std::size_t{0});
    }
    {   // (d) new T5 (459) requests X(Q) under wound-wait: younger than T1 -> waits.
        Q6 q;
        const auto out = q.dp.request(q.lm, PreventionScheme::WoundWait, 5, "Q", LockMode::Write);
        CHECK_EQ(outcomeName(out.kind), std::string("Waiting"));
        CHECK(out.abortedHolders.empty());
        CHECK(q.lm.isWaiting(5));
    }
    {   // (e) T3 (23) requests X(P) under wound-wait: older than T4 (335) -> T4 rolled back.
        Q6 q;
        const auto out = q.dp.request(q.lm, PreventionScheme::WoundWait, 3, "P", LockMode::Write);
        CHECK_EQ(outcomeName(out.kind), std::string("Granted"));
        CHECK(out.abortedHolders == std::vector<TxnId>({4}));
        CHECK(q.lm.heldMode(3, "P") == std::optional<LockMode>(LockMode::Write));
    }
}

}  // namespace

int main() {
    testCompatibility();
    testParse();
    testBinaryLocks();
    testSharedExclusiveLocks();
    testLockConversion();
    testFigure213();
    testFigure214();
    testFigure215Deadlock();
    testDeadlockHandlingOnFigure215();
    testStrictAndRigorous();
    testLockCountTraces();
    testCourseGradedQuiz4Q8();
    testCourseNonGradedQuiz4Q9();
    testCourseNonGradedQuiz4Q8();
    testCourseNonGradedQuiz4Q7();
    testWaitDieWoundWait();
    return testing::summary("lock_manager");
}
