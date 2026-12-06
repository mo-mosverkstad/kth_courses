// Tests for multiversion_cc.cpp. Book cases follow the rules of Elmasri &
// Navathe, 7th ed., Sections 21.3 and 21.4.2 (the book states the rules and
// Figure 21.6 but gives no worked schedule, so each case is a minimal schedule
// exercising one rule, citing the printed page). The systematic case checks
// multiversion TO against the serial execution in timestamp order.
#include "../multiversion_cc.cpp"

#include "testing.cpp"

#include <random>

using namespace dbbook::mvcc;

// One operation of a random interleaving: logical transaction, 'r'/'w'/'c'.
struct Op {
    int txn;
    char kind;
    std::string item;
    int value;
};

static std::vector<Op> randomInterleaving(std::mt19937& rng, int nTxns, int maxOps) {
    const std::vector<std::string> items{"X", "Y", "Z"};
    std::vector<std::vector<Op>> programs(static_cast<std::size_t>(nTxns));
    for (int t = 1; t <= nTxns; ++t) {
        const int k = 1 + static_cast<int>(rng() % static_cast<unsigned>(maxOps));
        for (int i = 0; i < k; ++i) {
            const std::string& x = items[rng() % items.size()];
            programs[t - 1].push_back(Op{t, (rng() % 2) ? 'r' : 'w', x, t * 100 + i});
        }
        programs[t - 1].push_back(Op{t, 'c', "", 0});
    }
    std::vector<Op> out;
    std::vector<std::size_t> pc(programs.size(), 0);
    for (;;) {
        std::vector<std::size_t> open;
        for (std::size_t t = 0; t < programs.size(); ++t)
            if (pc[t] < programs[t].size()) open.push_back(t);
        if (open.empty()) break;
        const std::size_t t = open[rng() % open.size()];
        out.push_back(programs[t][pc[t]++]);
    }
    return out;
}

// read_TS / write_TS of the i-th version of X (by value: versions() returns a copy).
static int rts(const MultiversionTO& s, const std::string& X, std::size_t i) { return s.versions(X).at(i).read_TS; }
static int wts(const MultiversionTO& s, const std::string& X, std::size_t i) { return s.versions(X).at(i).write_TS; }

int main() {
    // =====================================================================
    // Section 21.3.1 (p. 796), rule 2: read_item(X) reads the version with the
    // highest write_TS <= TS(T) and raises its read_TS.
    // =====================================================================
    {
        MultiversionTO s;
        s.setInitialValue("X", 100);
        const int t1 = s.begin(), t2 = s.begin(), t3 = s.begin(), t4 = s.begin(), t5 = s.begin();
        CHECK(s.write_item(t2, "X", 200).outcome == Outcome::Executed);  // version X2
        CHECK(s.write_item(t5, "X", 500).outcome == Outcome::Executed);  // version X5
        CHECK_EQ(s.versions("X").size(), std::size_t{3});
        CHECK_EQ(wts(s, "X", 1), 2);
        CHECK_EQ(rts(s, "X", 1), 2);  // new version: read_TS = write_TS = TS(T)
        CHECK_EQ(s.read_item(t3, "X").value, 200);  // highest write_TS <= 3 is 2
        CHECK_EQ(rts(s, "X", 1), 3);
        CHECK_EQ(s.read_item(t1, "X").value, 100);  // late read still succeeds: X0
        CHECK_EQ(rts(s, "X", 0), 1);
        CHECK_EQ(s.read_item(t4, "X").value, 200);
        CHECK_EQ(rts(s, "X", 1), 4);
        CHECK_EQ(s.read_item(t3, "X").value, 200);
        CHECK_EQ(rts(s, "X", 1), 4);  // max(4, 3)
        CHECK_EQ(s.read_item(t5, "X").value, 500);  // T5 reads its own version
        CHECK(s.state(t1) == TxnState::Active);
    }

    // Rule 1 (p. 796): the write of T is rejected when the version it would
    // follow was already read by a younger transaction.
    {
        MultiversionTO s;
        s.setInitialValue("X", 1);
        const int t1 = s.begin(), t2 = s.begin(), t3 = s.begin();
        s.read_item(t2, "X");                       // read_TS(X0) = 2
        OpResult r = s.write_item(t1, "X", 10);     // X0 has read_TS 2 > 1
        CHECK(r.outcome == Outcome::Rejected);
        CHECK_EQ(r.aborted.size(), std::size_t{1});
        CHECK(s.state(t1) == TxnState::Aborted);
        CHECK_EQ(s.versions("X").size(), std::size_t{1});
        // T3 is younger than the reader: a new version is created.
        CHECK(s.write_item(t3, "X", 30).outcome == Outcome::Executed);
        CHECK_EQ(s.versions("X").size(), std::size_t{2});
        // T2 still reads X0: the write of T3 does not disturb it.
        CHECK_EQ(s.read_item(t2, "X").value, 1);
    }

    // Writing an old version is fine when no younger transaction read it:
    // versions are kept ordered by write_TS.
    {
        MultiversionTO s;
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t2, "X", 20);
        CHECK(s.write_item(t1, "X", 10).outcome == Outcome::Executed);  // basic TO would reject
        CHECK_EQ(wts(s, "X", 1), 1);
        CHECK_EQ(wts(s, "X", 2), 2);
        CHECK_EQ(s.read_item(t1, "X").value, 10);
        CHECK_EQ(s.read_item(t2, "X").value, 20);
    }

    // Recoverability and cascading rollback (p. 796): T2 read a version
    // written by T1, so T2 cannot commit before T1; if T1 is rolled back, T2 is too.
    {
        MultiversionTO s;
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t1, "X", 10);
        CHECK_EQ(s.read_item(t2, "X").value, 10);
        OpResult c = s.commit(t2);
        CHECK(c.outcome == Outcome::Delayed);
        CHECK_EQ(c.waitsFor.size(), std::size_t{1});
        CHECK(s.commit(t1).outcome == Outcome::Executed);
        CHECK(s.commit(t2).outcome == Outcome::Executed);
    }
    {
        MultiversionTO s;
        const int t1 = s.begin(), t2 = s.begin(), t3 = s.begin();
        s.write_item(t1, "X", 10);
        s.read_item(t2, "X");
        s.write_item(t2, "Y", 20);
        s.read_item(t3, "Y");
        const std::vector<int> rolled = s.abort(t1);
        CHECK_EQ(rolled.size(), std::size_t{3});
        CHECK(s.state(t3) == TxnState::Aborted);
        CHECK_EQ(s.versions("X").size(), std::size_t{1});
        CHECK_EQ(s.versions("Y").size(), std::size_t{1});
    }

    // =====================================================================
    // Systematic (p. 796): for random interleavings, the values every committed
    // transaction read under multiversion TO equal those it reads in the serial
    // execution of the committed transactions in timestamp order.
    // =====================================================================
    {
        std::mt19937 rng(2642);
        int runs = 0, equivalent = 0, rejections = 0, committedTotal = 0;
        for (int iter = 0; iter < 400; ++iter) {
            const std::vector<Op> in = randomInterleaving(rng, 3, 4);
            MultiversionTO s;
            std::map<int, int> tsOf;                     // logical -> TS
            std::map<std::pair<int, std::size_t>, int> readValue;  // (logical, op index) -> value
            std::map<int, std::size_t> opIndex;
            std::set<int> pendingCommit;
            auto retryCommits = [&]() {
                bool progress = true;
                while (progress) {
                    progress = false;
                    for (auto it = pendingCommit.begin(); it != pendingCommit.end();) {
                        const int ts = tsOf[*it];
                        if (s.state(ts) != TxnState::Active ||
                            s.commit(ts).outcome == Outcome::Executed) {
                            it = pendingCommit.erase(it);
                            progress = true;
                        } else {
                            ++it;
                        }
                    }
                }
            };
            for (const Op& op : in) {
                if (!tsOf.count(op.txn)) tsOf[op.txn] = s.begin();
                const int ts = tsOf[op.txn];
                const std::size_t idx = opIndex[op.txn]++;
                if (s.state(ts) != TxnState::Active) continue;
                if (op.kind == 'r') {
                    readValue[{op.txn, idx}] = s.read_item(ts, op.item).value;
                } else if (op.kind == 'w') {
                    if (s.write_item(ts, op.item, op.value).outcome == Outcome::Rejected) ++rejections;
                } else {
                    pendingCommit.insert(op.txn);
                }
                retryCommits();
            }
            retryCommits();
            // Serial execution of the committed transactions in timestamp order.
            std::map<int, std::vector<std::pair<std::size_t, Op>>> program;
            std::map<int, std::size_t> k;
            for (const Op& op : in) program[op.txn].push_back({k[op.txn]++, op});
            std::map<int, int> byTs;  // TS -> logical
            for (const auto& e : tsOf)
                if (s.state(e.second) == TxnState::Committed) byTs[e.second] = e.first;
            std::map<std::string, int> db;
            bool same = pendingCommit.empty();
            for (const auto& e : byTs) {
                for (const auto& step : program[e.second]) {
                    const Op& op = step.second;
                    if (op.kind == 'r' && readValue.at({op.txn, step.first}) != db[op.item]) same = false;
                    if (op.kind == 'w') db[op.item] = op.value;
                }
            }
            ++runs;
            committedTotal += static_cast<int>(byTs.size());
            if (same) ++equivalent;
        }
        CHECK_EQ(equivalent, runs);
        CHECK(rejections > 0);
        CHECK(committedTotal > runs);
    }

    // =====================================================================
    // Section 21.3.2 (p. 797), Figure 21.6: lock compatibility tables.
    // =====================================================================
    {
        using M = LockMode;
        using MV = MultiversionTwoPhaseLocking;
        // (a) read/write scheme
        CHECK_EQ(MV::compatibleReadWrite(M::Read, M::Read), true);
        CHECK_EQ(MV::compatibleReadWrite(M::Read, M::Write), false);
        CHECK_EQ(MV::compatibleReadWrite(M::Write, M::Read), false);
        CHECK_EQ(MV::compatibleReadWrite(M::Write, M::Write), false);
        // (b) read/write/certify scheme (row = requested, column = held)
        CHECK_EQ(MV::compatible(M::Read, M::Read), true);
        CHECK_EQ(MV::compatible(M::Read, M::Write), true);
        CHECK_EQ(MV::compatible(M::Read, M::Certify), false);
        CHECK_EQ(MV::compatible(M::Write, M::Read), true);
        CHECK_EQ(MV::compatible(M::Write, M::Write), false);
        CHECK_EQ(MV::compatible(M::Write, M::Certify), false);
        CHECK_EQ(MV::compatible(M::Certify, M::Read), false);
        CHECK_EQ(MV::compatible(M::Certify, M::Write), false);
        CHECK_EQ(MV::compatible(M::Certify, M::Certify), false);
    }

    // Multiversion 2PL (p. 797): readers use the committed version while one
    // transaction writes the local version X'; the writer's commit waits for
    // the readers; the certify lock blocks new readers; after commit X := X'.
    {
        MultiversionTwoPhaseLocking s;
        s.setInitialValue("X", 1);
        const int t1 = s.begin(), t2 = s.begin(), t3 = s.begin();
        CHECK(s.write_item(t1, "X", 5).outcome == Outcome::Executed);
        CHECK(s.holds(t1, "X", LockMode::Write));
        CHECK_EQ(s.localVersion("X").value_or(-1), 5);
        CHECK_EQ(s.read_item(t1, "X").value, 5);  // T1 sees its own X'
        OpResult r2 = s.read_item(t2, "X");        // read concurrent with the write
        CHECK(r2.outcome == Outcome::Executed);
        CHECK_EQ(r2.value, 1);                     // committed version
        OpResult c1 = s.commit(t1);
        CHECK(c1.outcome == Outcome::Delayed);     // certify incompatible with T2's read lock
        CHECK_EQ(c1.waitsFor.count(t2), std::size_t{1});
        CHECK(!s.holds(t1, "X", LockMode::Certify));
        CHECK(s.read_item(t3, "X").outcome == Outcome::Executed);  // still only a write lock: OK
        CHECK(s.commit(t2).outcome == Outcome::Executed);
        CHECK(s.commit(t1).outcome == Outcome::Delayed);           // now waits for T3
        CHECK(s.commit(t3).outcome == Outcome::Executed);
        CHECK(s.commit(t1).outcome == Outcome::Executed);
        CHECK_EQ(s.committedValue("X"), 5);
        CHECK(!s.localVersion("X").has_value());   // X' discarded
        CHECK(!s.holds(t1, "X", LockMode::Write));
    }
    {
        // A certify lock already obtained blocks new readers; a second writer
        // waits for the write lock; abort discards X' without affecting readers.
        MultiversionTwoPhaseLocking s;
        s.setInitialValue("X", 1);
        s.setInitialValue("Y", 2);
        const int t1 = s.begin(), t2 = s.begin(), t3 = s.begin();
        s.write_item(t1, "X", 10);
        s.write_item(t1, "Y", 20);
        s.read_item(t2, "Y");
        CHECK(s.commit(t1).outcome == Outcome::Delayed);   // X certified, Y waits for T2
        CHECK(s.holds(t1, "X", LockMode::Certify));
        CHECK(!s.holds(t1, "Y", LockMode::Certify));
        OpResult r3 = s.read_item(t3, "X");
        CHECK(r3.outcome == Outcome::Delayed);             // read vs certify: No
        CHECK_EQ(r3.waitsFor.count(t1), std::size_t{1});
        OpResult w3 = s.write_item(t3, "Y", 99);
        CHECK(w3.outcome == Outcome::Delayed);             // write vs write: No
        s.abort(t1);
        CHECK_EQ(s.committedValue("X"), 1);
        CHECK_EQ(s.committedValue("Y"), 2);
        CHECK(s.state(t2) == TxnState::Active);            // no cascading abort
        CHECK_EQ(s.read_item(t3, "X").value, 1);
        CHECK(s.write_item(t3, "Y", 99).outcome == Outcome::Executed);
    }
    {
        // Deadlocks may occur (p. 797): T1 holds the certify lock on X and waits
        // for T2's read lock on Y; T2 asks for a read lock on X.
        MultiversionTwoPhaseLocking s;
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t1, "X", 1);
        s.write_item(t1, "Y", 1);
        s.read_item(t2, "Y");
        CHECK(s.commit(t1).outcome == Outcome::Delayed);
        CHECK(s.read_item(t2, "X").outcome == Outcome::Delayed);
        CHECK_EQ(s.waitsFor(t1).count(t2), std::size_t{1});
        CHECK_EQ(s.waitsFor(t2).count(t1), std::size_t{1});  // cycle T1 -> T2 -> T1
    }

    // =====================================================================
    // Section 21.4.2 (pp. 799-800): snapshot isolation.
    // =====================================================================
    {
        // Reads see the snapshot when T starts: no nonrepeatable read, no dirty read.
        SnapshotIsolation s;
        s.setInitialValue("X", 1);
        const int t1 = s.begin(), t2 = s.begin();
        CHECK_EQ(s.read_item(t1, "X"), 1);
        s.write_item(t2, "X", 2);
        CHECK_EQ(s.read_item(t1, "X"), 1);    // T2 not committed: no dirty read
        CHECK_EQ(s.read_item(t2, "X"), 2);    // T2 reads its own write
        CHECK(s.commit(t2).outcome == Outcome::Executed);
        CHECK_EQ(s.read_item(t1, "X"), 1);    // still the snapshot: repeatable read
        const int t3 = s.begin();
        CHECK_EQ(s.read_item(t3, "X"), 2);    // later snapshot sees T2
        CHECK_EQ(s.versionCount("X"), std::size_t{2});  // old version kept in the tempstore
        // Tempstore cleanup: X's first version is still needed by T1.
        CHECK_EQ(s.garbageCollect(), std::size_t{0});
        CHECK(s.commit(t1).outcome == Outcome::Executed);  // read-only
        CHECK_EQ(s.garbageCollect(), std::size_t{1});
        CHECK_EQ(s.versionCount("X"), std::size_t{1});
        CHECK_EQ(s.read_item(t3, "X"), 2);
    }
    {
        // Writes need write locks (p. 800); with first-committer-wins the
        // second writer of X cannot commit (no lost update).
        SnapshotIsolation s;
        s.setInitialValue("X", 10);
        const int t1 = s.begin(), t2 = s.begin();
        const int x1 = s.read_item(t1, "X"), x2 = s.read_item(t2, "X");
        CHECK(s.write_item(t1, "X", x1 + 1).outcome == Outcome::Executed);
        OpResult w2 = s.write_item(t2, "X", x2 + 5);
        CHECK(w2.outcome == Outcome::Delayed);
        CHECK_EQ(w2.waitsFor.count(t1), std::size_t{1});
        CHECK(s.commit(t1).outcome == Outcome::Executed);
        CHECK(s.write_item(t2, "X", x2 + 5).outcome == Outcome::Executed);  // lock now free
        CHECK(s.commit(t2).outcome == Outcome::Rejected);                    // X changed after T2's snapshot
        CHECK(s.state(t2) == TxnState::Aborted);
        CHECK_EQ(s.committedValue("X"), 11);
    }
    {
        // Write skew: an anomaly snapshot isolation allows (p. 799: "certain
        // anomalies that violate serializability can occur"; the book gives no
        // concrete example, this is the standard one). Constraint X + Y >= 1;
        // each transaction sets its own item to 0 only if the sum is 2.
        SnapshotIsolation s;
        s.setInitialValue("X", 1);
        s.setInitialValue("Y", 1);
        const int t1 = s.begin(), t2 = s.begin();
        const int sum1 = s.read_item(t1, "X") + s.read_item(t1, "Y");  // r1(X) r1(Y)
        const int sum2 = s.read_item(t2, "X") + s.read_item(t2, "Y");  // r2(X) r2(Y)
        if (sum1 >= 2) s.write_item(t1, "X", 0);                         // w1(X)
        if (sum2 >= 2) s.write_item(t2, "Y", 0);                         // w2(Y)
        CHECK(s.commit(t1).outcome == Outcome::Executed);
        CHECK(s.commit(t2).outcome == Outcome::Executed);  // disjoint write sets: both commit
        CHECK_EQ(s.committedValue("X") + s.committedValue("Y"), 0);  // constraint violated

        // Serial executions: T1;T2 gives (0, 1), T2;T1 gives (1, 0); neither
        // gives (0, 0), so the SI schedule is not serializable.
        auto serial = [](bool t1First) {
            int X = 1, Y = 1;
            for (int k = 0; k < 2; ++k) {
                const bool isT1 = (k == 0) == t1First;
                if (X + Y >= 2) (isT1 ? X : Y) = 0;
            }
            return X + Y;
        };
        CHECK_EQ(serial(true), 1);
        CHECK_EQ(serial(false), 1);
        // Precedence graph (Algorithm 20.1, p. 767) of the schedule
        // r1(X) r1(Y) r2(X) r2(Y) w1(X) w2(Y): r1(Y) before w2(Y) gives T1 -> T2,
        // r2(X) before w1(X) gives T2 -> T1, a cycle.
        const std::vector<Op> skew{{1, 'r', "X", 0}, {1, 'r', "Y", 0}, {2, 'r', "X", 0},
                                   {2, 'r', "Y", 0}, {1, 'w', "X", 0}, {2, 'w', "Y", 0}};
        std::set<std::pair<int, int>> edges;
        for (std::size_t i = 0; i < skew.size(); ++i)
            for (std::size_t j = i + 1; j < skew.size(); ++j)
                if (skew[i].txn != skew[j].txn && skew[i].item == skew[j].item &&
                    (skew[i].kind == 'w' || skew[j].kind == 'w'))
                    edges.insert({skew[i].txn, skew[j].txn});
        CHECK_EQ(edges.count({1, 2}), std::size_t{1});
        CHECK_EQ(edges.count({2, 1}), std::size_t{1});

        // The same interleaving under multiversion 2PL ends in a deadlock (one
        // victim must be aborted), so the anomaly cannot happen there.
        MultiversionTwoPhaseLocking m;
        m.setInitialValue("X", 1);
        m.setInitialValue("Y", 1);
        const int u1 = m.begin(), u2 = m.begin();
        m.read_item(u1, "X");
        m.read_item(u1, "Y");
        m.read_item(u2, "X");
        m.read_item(u2, "Y");
        m.write_item(u1, "X", 0);
        m.write_item(u2, "Y", 0);
        CHECK(m.commit(u1).outcome == Outcome::Delayed);  // certify X waits for T2's read lock
        CHECK(m.commit(u2).outcome == Outcome::Delayed);  // certify Y waits for T1's read lock
        m.abort(u2);                                       // victim
        CHECK(m.commit(u1).outcome == Outcome::Executed);
        CHECK_EQ(m.committedValue("X") + m.committedValue("Y"), 1);
    }

    return testing::summary("multiversion_cc");
}
