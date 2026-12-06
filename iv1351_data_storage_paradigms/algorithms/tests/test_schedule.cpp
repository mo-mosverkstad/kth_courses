// Tests for schedule.cpp. Book cases reproduce the schedules of Elmasri &
// Navathe, 7th ed., Chapter 20, citing the printed page; course cases (IV1351
// Quiz 4) are labelled as course conventions.
#include "../schedule.cpp"

#include "testing.cpp"

using namespace dbbook::schedule;

using Level = IsolationLevels::Level;
using V = IsolationLevels::Violation;

static std::string order(const std::vector<int>& v) { return PrecedenceGraph::orderToString(v); }
static std::string cycle(const std::vector<int>& v) { return PrecedenceGraph::cycleToString(v); }

static std::string vpair(const std::optional<ViolatingPair>& v) {
    return v ? v->toString() : std::string("none");
}

static std::string items(const std::set<std::string>& s) { return PrecedenceGraph::join(s); }

static std::string ops(const std::vector<Operation>& v) {
    std::string s;
    for (const Operation& op : v) s += (s.empty() ? "" : " ") + op.toString();
    return s;
}

static std::string ids(const std::vector<int>& v) {
    std::string s;
    for (int t : v) s += (s.empty() ? "" : ",") + std::to_string(t);
    return s;
}

int main() {
    // =====================================================================
    // Parser for the shorthand of Section 20.4.1 (p. 759).
    // =====================================================================
    {
        Schedule s = Schedule::parse("r1(X); r2(X); w1(X); r1(Y); w2(X); c2; w1(Y); c1;");
        CHECK_EQ(s.size(), std::size_t{8});
        CHECK_EQ(s.toString(), std::string("r1(X); r2(X); w1(X); r1(Y); w2(X); c2; w1(Y); c1;"));
        CHECK(s[5].isCommit());
        CHECK_EQ(s[5].tx, 2);
        CHECK_EQ(s[0].time, 1);
        CHECK_EQ(Schedule::parse("R1(X) W2(X) C1").toString(), std::string("r1(X); w2(X); c1;"));
        CHECK_EQ(Schedule::parse("b1; r1(X); e1; c1; a2").toString(),
                 std::string("b1; r1(X); e1; c1; a2;"));
        CHECK_EQ(Schedule::parse("w1(X, 5); w2(X, 8); a1;").toString(),
                 std::string("w1(X, 5); w2(X, 8); a1;"));
        CHECK_EQ(Schedule::parse("r_12(Item)").toString(), std::string("r12(Item);"));
        bool threw = false;
        try {
            Schedule::parse("x1(X)");
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        CHECK(threw);
        threw = false;
        try {
            Schedule::parse("r1 X");
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        CHECK(threw);
    }

    // =====================================================================
    // Conflicting operations in Sa (Section 20.4.1, pp. 759-760).
    // =====================================================================
    {
        Schedule sa = Schedule::parse("r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);");
        std::vector<Conflict> cs = sa.conflicts();
        CHECK_EQ(cs.size(), std::size_t{3});
        CHECK_EQ(sa.conflictToString(cs[0]), std::string("r1(X) / w2(X) read-write"));
        CHECK_EQ(sa.conflictToString(cs[1]), std::string("r2(X) / w1(X) read-write"));
        CHECK_EQ(sa.conflictToString(cs[2]), std::string("w1(X) / w2(X) write-write"));
        CHECK(!sa[0].conflictsWith(sa[1]));  // r1(X), r2(X): both reads
        CHECK(!sa[4].conflictsWith(sa[5]));  // w2(X), w1(Y): distinct items
        CHECK(!sa[0].conflictsWith(sa[2]));  // r1(X), w1(X): same transaction
        CHECK(sa[0].conflictsWith(sa[4]));

        // Read-set and write-set of T1 in Figure 20.2 (p. 749): both {X, Y}.
        CHECK_EQ(items(sa.readSet(1)), std::string("X, Y"));
        CHECK_EQ(items(sa.writeSet(1)), std::string("X, Y"));
        CHECK_EQ(items(sa.readSet(2)), std::string("X"));
    }

    // =====================================================================
    // Complete schedule and committed projection C(S) (p. 760).
    // =====================================================================
    {
        Schedule sa = Schedule::parse("r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);");
        Schedule saP = Schedule::parse("r1(X); r2(X); w1(X); r1(Y); w2(X); c2; w1(Y); c1;");
        Schedule sc = Schedule::parse("r1(X); w1(X); r2(X); r1(Y); w2(X); c2; a1;");
        CHECK(!sa.isComplete());
        CHECK(saP.isComplete());
        CHECK(sc.isComplete());
        CHECK(!Schedule::parse("r1(X); c1; w1(X);").isComplete());
        CHECK_EQ(sc.committedProjection().toString(), std::string("r2(X); w2(X); c2;"));
        CHECK_EQ(saP.committedProjection().toString(), saP.toString());
        CHECK_EQ(sa.committedProjection().size(), std::size_t{0});
    }

    // =====================================================================
    // Recoverability, Section 20.4.2 (pp. 761-762), schedules Sa-Sf.
    // =====================================================================
    {
        Schedule sa = Schedule::parse("r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);");
        Schedule sb = Schedule::parse("r1(X); w1(X); r2(X); w2(X); r1(Y); a1;");
        Schedule saP = Schedule::parse("r1(X); r2(X); w1(X); r1(Y); w2(X); c2; w1(Y); c1;");
        Schedule sc = Schedule::parse("r1(X); w1(X); r2(X); r1(Y); w2(X); c2; a1;");
        Schedule sd = Schedule::parse("r1(X); w1(X); r2(X); r1(Y); w2(X); w1(Y); c1; c2;");
        Schedule se = Schedule::parse("r1(X); w1(X); r2(X); r1(Y); w2(X); w1(Y); a1; a2;");
        Schedule sf = Schedule::parse("w1(X, 5); w2(X, 8); a1;");

        // p. 761: Sa and Sb (partial) are recoverable; Sa' is recoverable
        // although it has the lost update problem.
        CHECK(sa.isRecoverable());
        CHECK(sb.isRecoverable());
        CHECK(saP.isRecoverable());
        CHECK_EQ(saP.classifyAnomalies().size(), std::size_t{1});
        CHECK(saP.classifyAnomalies()[0].kind == Anomaly::Kind::LostUpdate);

        // p. 761: Sc is not recoverable, T2 reads X from T1 and commits first.
        CHECK(!sc.isRecoverable());
        CHECK_EQ(vpair(sc.recoverabilityViolation()), std::string("r2(X) / c2"));

        // pp. 761-762: Sd is recoverable but not cascadeless (r2(X) reads
        // uncommitted X of T1).
        CHECK(sd.isRecoverable());
        CHECK(!sd.isCascadeless());
        CHECK_EQ(vpair(sd.cascadelessViolation()), std::string("w1(X) / r2(X)"));

        // p. 762: Se is recoverable; T1 aborts, so T2 must be rolled back
        // (cascading rollback).
        CHECK(se.isRecoverable());
        CHECK(!se.isCascadeless());
        CHECK_EQ(ids(se.cascadingRollback(1)), std::string("2"));
        CHECK_EQ(ids(se.cascadingRollback(2)), std::string(""));

        // Sb is not cascadeless either (from the definition, p. 762): r2(X)
        // reads X of T1, which then aborts.
        CHECK(!sb.isCascadeless());
        CHECK_EQ(ids(sb.cascadingRollback(1)), std::string("2"));

        // p. 762: Sf is cascadeless but not strict (T2 writes X before T1, the
        // last writer, finished).
        CHECK(sf.isCascadeless());
        CHECK(!sf.isStrict());
        CHECK_EQ(vpair(sf.strictnessViolation()), std::string("w1(X, 5) / w2(X, 8)"));

        // Sa' is cascadeless (all reads see the initial value) but not strict.
        CHECK(saP.isCascadeless());
        CHECK(!saP.isStrict());

        // Strict => cascadeless => recoverable (p. 762): serial A with commits.
        Schedule strict = Schedule::parse("r1(X); w1(X); r1(Y); w1(Y); c1; r2(X); w2(X); c2;");
        CHECK(strict.isStrict());
        CHECK(strict.isCascadeless());
        CHECK(strict.isRecoverable());
        CHECK_EQ(vpair(strict.strictnessViolation()), std::string("none"));

        // "reads from" ignores writes of transactions aborted before the read (p. 761).
        Schedule ab = Schedule::parse("w1(X); w2(X); a2; r3(X);");
        CHECK_EQ(ab.readsFromIndex(3), std::size_t{0});
        CHECK_EQ(Schedule::parse("r1(X);").readsFromIndex(0), Schedule::npos);
    }

    // =====================================================================
    // Schedules A-D, Figure 20.5 (p. 764) and Figure 20.7 (p. 768).
    // =====================================================================
    {
        Schedule A = Schedule::parse("r1(X); w1(X); r1(Y); w1(Y); r2(X); w2(X);");
        Schedule B = Schedule::parse("r2(X); w2(X); r1(X); w1(X); r1(Y); w1(Y);");
        Schedule C = Schedule::parse("r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);");
        Schedule D = Schedule::parse("r1(X); w1(X); r2(X); w2(X); r1(Y); w1(Y);");

        // Serial vs nonserial (p. 763).
        CHECK(A.isSerial());
        CHECK(B.isSerial());
        CHECK(!C.isSerial());
        CHECK(!D.isSerial());

        // Figure 20.7(a)-(d) precedence graphs.
        CHECK_EQ(A.precedenceGraph().edgesToString(), std::string("T1->T2 (X)"));
        CHECK_EQ(B.precedenceGraph().edgesToString(), std::string("T2->T1 (X)"));
        CHECK_EQ(C.precedenceGraph().edgesToString(), std::string("T1->T2 (X), T2->T1 (X)"));
        CHECK_EQ(D.precedenceGraph().edgesToString(), std::string("T1->T2 (X)"));

        SerializabilityTest tc = C.testConflictSerializability();
        CHECK(!tc.serializable);
        CHECK_EQ(cycle(tc.cycle), std::string("T1 -> T2 -> T1"));
        CHECK(tc.serialOrder.empty());

        SerializabilityTest td = D.testConflictSerializability();
        CHECK(td.serializable);
        CHECK_EQ(order(td.serialOrder), std::string("T1, T2"));
        CHECK_EQ(order(A.testConflictSerializability().serialOrder), std::string("T1, T2"));
        CHECK_EQ(order(B.testConflictSerializability().serialOrder), std::string("T2, T1"));

        // p. 766: D is conflict equivalent to A; C to neither A nor B.
        CHECK(D.conflictEquivalent(A));
        CHECK(!D.conflictEquivalent(B));
        CHECK(!C.conflictEquivalent(A));
        CHECK(!C.conflictEquivalent(B));
        CHECK_EQ(D.serialSchedule({1, 2}).toString(), A.toString());
        CHECK_EQ(D.serialSchedule({2, 1}).toString(), B.toString());

        // p. 766: in D and A, r2(X) reads X from T1, the other reads read the
        // initial values, T1 writes Y last and T2 writes X last: view equivalent.
        CHECK(D.viewEquivalent(A));
        CHECK(!C.isViewSerializable());
        CHECK_EQ(order(*D.viewSerializableOrder()), std::string("T1, T2"));

        // C is the lost update schedule (p. 765); D and A have no anomaly.
        std::vector<Anomaly> ac = C.classifyAnomalies();
        CHECK_EQ(ac.size(), std::size_t{1});
        CHECK_EQ(ac[0].toString(), std::string("lost update on X: T1's write overwritten by T2"));
        CHECK_EQ(D.classifyAnomalies().size(), std::size_t{0});
        CHECK_EQ(A.classifyAnomalies().size(), std::size_t{0});
        CHECK(!A.hasBlindWrites());
    }

    // =====================================================================
    // Schedules E and F, Figure 20.8 (pp. 769-770).
    // =====================================================================
    {
        Schedule E = Schedule::parse(
            "r2(Z); r2(Y); w2(Y); r3(Y); r3(Z); r1(X); w1(X); w3(Y); w3(Z); r2(X); r1(Y); w1(Y); w2(X);");
        Schedule F = Schedule::parse(
            "r3(Y); r3(Z); r1(X); w1(X); w3(Y); w3(Z); r2(Z); r1(Y); w1(Y); r2(Y); w2(Y); r2(X); w2(X);");

        // Figure 20.8(d): edges and the two cycles listed by the book.
        PrecedenceGraph ge = E.precedenceGraph();
        CHECK_EQ(ge.edgesToString(),
                 std::string("T1->T2 (X), T2->T1 (Y), T2->T3 (Y, Z), T3->T1 (Y)"));
        std::vector<std::vector<int>> cyc = ge.elementaryCycles();
        CHECK_EQ(cyc.size(), std::size_t{2});
        CHECK_EQ(cycle(cyc[0]), std::string("T1 -> T2 -> T1"));
        CHECK_EQ(cycle(cyc[1]), std::string("T1 -> T2 -> T3 -> T1"));
        CHECK(!E.isConflictSerializable());
        CHECK(ge.topologicalSort().empty());
        CHECK_EQ(ge.allTopologicalSorts().size(), std::size_t{0});

        // Figure 20.8(e): no cycle; the only equivalent serial schedule is T3, T1, T2.
        SerializabilityTest tf = F.testConflictSerializability();
        CHECK_EQ(tf.graph.edgesToString(),
                 std::string("T1->T2 (X, Y), T3->T1 (Y), T3->T2 (Y, Z)"));
        CHECK(tf.serializable);
        CHECK_EQ(order(tf.serialOrder), std::string("T3, T1, T2"));
        CHECK_EQ(tf.graph.allTopologicalSorts().size(), std::size_t{1});
        CHECK(F.conflictEquivalent(F.serialSchedule({3, 1, 2})));
        CHECK(!F.conflictEquivalent(F.serialSchedule({1, 2, 3})));

        // Figure 20.8(f): a graph with two equivalent serial schedules, T1, T2, T3
        // and T2, T1, T3 (edges reconstructed as T1 -> T3 and T2 -> T3).
        PrecedenceGraph g;
        g.addEdge(1, 3, "");
        g.addEdge(2, 3, "");
        std::vector<std::vector<int>> all = g.allTopologicalSorts();
        CHECK_EQ(all.size(), std::size_t{2});
        CHECK_EQ(order(all[0]), std::string("T1, T2, T3"));
        CHECK_EQ(order(all[1]), std::string("T2, T1, T3"));
        CHECK_EQ(g.edgesToString(), std::string("T1->T3, T2->T3"));
    }

    // =====================================================================
    // View serializability with blind writes, schedule Sg (p. 772).
    // =====================================================================
    {
        Schedule sg = Schedule::parse("r1(X); w2(X); w1(X); w3(X); c1; c2; c3;");
        CHECK_EQ(ops(sg.blindWrites()), std::string("w2(X) w3(X)"));
        CHECK(sg.hasBlindWrites());
        SerializabilityTest t = sg.testConflictSerializability();
        CHECK(!t.serializable);
        CHECK_EQ(cycle(t.cycle), std::string("T1 -> T2 -> T1"));
        CHECK(sg.isViewSerializable());
        CHECK_EQ(order(*sg.viewSerializableOrder()), std::string("T1, T2, T3"));
        CHECK(sg.viewEquivalent(sg.serialSchedule({1, 2, 3})));
        CHECK(!sg.viewEquivalent(sg.serialSchedule({2, 1, 3})));
        CHECK(!sg.conflictEquivalent(sg.serialSchedule({1, 2, 3})));
    }

    // =====================================================================
    // Debit-credit schedule Sh (p. 773): not serializable (correct only by
    // semantics, which is not modelled here).
    // =====================================================================
    {
        Schedule sh = Schedule::parse("r1(X); w1(X); r2(Y); w2(Y); r1(Y); w1(Y); r2(X); w2(X);");
        CHECK_EQ(sh.precedenceGraph().edgesToString(), std::string("T1->T2 (X), T2->T1 (Y)"));
        CHECK(!sh.isConflictSerializable());
    }

    // =====================================================================
    // The four problems of Section 20.1.3 (pp. 750-752).
    // =====================================================================
    {
        // Figure 20.3(a) lost update, written Sa (p. 759).
        std::vector<Anomaly> a = Schedule::parse("r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);").classifyAnomalies();
        CHECK_EQ(a.size(), std::size_t{1});
        CHECK(a[0].kind == Anomaly::Kind::LostUpdate);
        CHECK_EQ(a[0].first, 1);
        CHECK_EQ(a[0].second, 2);

        // Figure 20.3(b) temporary update, written Sb (p. 759).
        std::vector<Anomaly> b = Schedule::parse("r1(X); w1(X); r2(X); w2(X); r1(Y); a1;").classifyAnomalies();
        CHECK_EQ(b.size(), std::size_t{1});
        CHECK_EQ(b[0].toString(),
                 std::string("temporary update (dirty read) on X: T2 read the value written by T1, which aborts"));

        // Figure 20.3(c) incorrect summary (p. 751): T3 reads X after T1
        // subtracted N and Y before T1 added N (inconsistent-read pattern).
        std::vector<Anomaly> c =
            Schedule::parse("r3(A); r1(X); w1(X); r3(X); r3(Y); r1(Y); w1(Y);").classifyAnomalies();
        CHECK_EQ(c.size(), std::size_t{1});
        CHECK(c[0].kind == Anomaly::Kind::IncorrectSummary);
        CHECK_EQ(c[0].item, std::string("X,Y"));
        CHECK_EQ(c[0].first, 3);
        CHECK_EQ(c[0].second, 1);

        // Unrepeatable read (p. 752): r1(X) ... w2(X) ... r1(X).
        std::vector<Anomaly> u = Schedule::parse("r1(X); w2(X); c2; r1(X); c1;").classifyAnomalies();
        CHECK_EQ(u.size(), std::size_t{1});
        CHECK_EQ(u[0].toString(), std::string("unrepeatable read on X: T1 reads twice, T2 writes in between"));
        // An aborted writer in between is a dirty read, not an unrepeatable read.
        std::vector<Anomaly> u2 = Schedule::parse("r1(X); w2(X); r1(X); a2;").classifyAnomalies();
        CHECK_EQ(u2.size(), std::size_t{1});
        CHECK(u2[0].kind == Anomaly::Kind::TemporaryUpdate);
    }

    // =====================================================================
    // SQL isolation levels, Table 20.1 (p. 775), and levels 0-3 (p. 758).
    // =====================================================================
    {
        CHECK_EQ(IsolationLevels::tableRow(Level::ReadUncommitted), std::string("READ UNCOMMITTED: Yes Yes Yes"));
        CHECK_EQ(IsolationLevels::tableRow(Level::ReadCommitted), std::string("READ COMMITTED: No Yes Yes"));
        CHECK_EQ(IsolationLevels::tableRow(Level::RepeatableRead), std::string("REPEATABLE READ: No No Yes"));
        CHECK_EQ(IsolationLevels::tableRow(Level::Serializable), std::string("SERIALIZABLE: No No No"));
        CHECK(IsolationLevels::possible(Level::ReadCommitted, V::NonrepeatableRead));
        CHECK(!IsolationLevels::possible(Level::ReadCommitted, V::DirtyRead));
        CHECK(IsolationLevels::possible(Level::RepeatableRead, V::Phantom));

        CHECK(IsolationLevels::weakestForbidding({}) == Level::ReadUncommitted);
        CHECK(IsolationLevels::weakestForbidding({V::DirtyRead}) == Level::ReadCommitted);
        CHECK(IsolationLevels::weakestForbidding({V::DirtyRead, V::NonrepeatableRead}) == Level::RepeatableRead);
        CHECK(IsolationLevels::weakestForbidding({V::Phantom}) == Level::Serializable);

        // Defaults (p. 774).
        CHECK(IsolationLevels::defaultLevel() == Level::Serializable);
        CHECK(IsolationLevels::defaultReadOnly(Level::ReadUncommitted));
        CHECK(!IsolationLevels::defaultReadOnly(Level::ReadCommitted));

        // Levels 0-3 (p. 758).
        CHECK(!IsolationLevels::degreeForbids(0, V::LostUpdate));
        CHECK(IsolationLevels::degreeForbids(1, V::LostUpdate));
        CHECK(!IsolationLevels::degreeForbids(1, V::DirtyRead));
        CHECK(IsolationLevels::degreeForbids(2, V::DirtyRead));
        CHECK(!IsolationLevels::degreeForbids(2, V::NonrepeatableRead));
        CHECK(IsolationLevels::degreeForbids(3, V::NonrepeatableRead));

        // Course convention (IV1351): lost update forbidden from REPEATABLE READ
        // up. A read-modify-write deposit needs REPEATABLE READ; a report that
        // must not include uncommitted data needs READ COMMITTED.
        CHECK(IsolationLevels::possible(Level::ReadCommitted, V::LostUpdate));
        CHECK(!IsolationLevels::possible(Level::RepeatableRead, V::LostUpdate));
        CHECK_EQ(IsolationLevels::name(IsolationLevels::weakestForbidding({V::LostUpdate})),
                 std::string("REPEATABLE READ"));
        CHECK_EQ(IsolationLevels::name(IsolationLevels::weakestForbidding({V::DirtyRead})),
                 std::string("READ COMMITTED"));
    }

    // =====================================================================
    // Course case 1 (IV1351 Graded Quiz 4 Q1, course convention), time slots.
    // =====================================================================
    {
        Schedule q1 = Schedule::fromTimeSlots({{1, "r2(Q)"}, {2, "r1(X)"}, {3, "r6(Q)"}, {4, "w1(X)"},
                                               {5, "w6(Q)"}, {6, "r5(X)"}, {7, "r3(Y)"}, {8, "r4(Y)"},
                                               {9, "w5(X)"}, {10, "a1"}, {11, "w2(Q)"}, {12, "r4(Y)"},
                                               {13, "w3(Y)"}});
        CHECK_EQ(q1.size(), std::size_t{13});
        CHECK_EQ(q1[12].time, 13);

        std::vector<Anomaly> an = q1.classifyAnomalies();
        CHECK_EQ(an.size(), std::size_t{2});
        // Lost update on Q: T6's write is overwritten by T2.
        CHECK(an[0].kind == Anomaly::Kind::LostUpdate);
        CHECK_EQ(an[0].item, std::string("Q"));
        CHECK_EQ(an[0].first, 6);
        CHECK_EQ(an[0].second, 2);
        // Dirty read: T5 reads X written by T1, which aborts.
        CHECK(an[1].kind == Anomaly::Kind::TemporaryUpdate);
        CHECK_EQ(an[1].item, std::string("X"));
        CHECK_EQ(an[1].first, 1);
        CHECK_EQ(an[1].second, 5);
        // T4 is not part of any anomaly.
        bool t4 = false;
        for (const Anomaly& x : an) t4 = t4 || x.first == 4 || x.second == 4;
        CHECK(!t4);

        // Not conflict serializable, not view serializable.
        SerializabilityTest t = q1.testConflictSerializability();
        CHECK(!t.serializable);
        CHECK_EQ(cycle(t.cycle), std::string("T2 -> T6 -> T2"));
        CHECK_EQ(t.graph.edgesToString(), std::string("T2->T6 (Q), T4->T3 (Y), T6->T2 (Q)"));
        CHECK(!q1.isViewSerializable());

        // Recoverability: T5 read from T1, so T1's abort cascades to T5.
        CHECK(!q1.isCascadeless());
        CHECK_EQ(vpair(q1.cascadelessViolation()), std::string("w1(X) / r5(X)"));
        CHECK_EQ(ids(q1.cascadingRollback(1)), std::string("5"));

        // Weakest SQL level forbidding the anomalies found: REPEATABLE READ.
        CHECK(IsolationLevels::weakestForbidding(IsolationLevels::violationsIn(an)) == Level::RepeatableRead);
    }

    // =====================================================================
    // Course case 2 (IV1351 non-graded Quiz 4 Q4/Q5, course convention).
    // =====================================================================
    {
        Schedule q2 = Schedule::fromTimeSlots({{1, "r1(A)"}, {2, "w3(C)"}, {4, "w4(B)"}, {5, "w4(C)"},
                                               {7, "r2(C)"}, {8, "r1(B)"}, {9, "r3(A)"}, {10, "w2(A)"}});
        PrecedenceGraph g = q2.precedenceGraph();
        CHECK_EQ(g.edgesToString(),
                 std::string("T1->T2 (A), T3->T2 (A, C), T3->T4 (C), T4->T1 (B), T4->T2 (C)"));
        CHECK_EQ(g.labels(3, 2), std::string("A, C"));
        CHECK_EQ(g.labels(4, 1), std::string("B"));
        // Read-read never conflicts: no edge between T1 and T3 from r1(A), r3(A).
        CHECK(!g.hasEdge(1, 3));
        CHECK(!g.hasEdge(3, 1));
        SerializabilityTest t = q2.testConflictSerializability();
        CHECK(t.serializable);
        CHECK(t.cycle.empty());
        CHECK_EQ(order(t.serialOrder), std::string("T3, T4, T1, T2"));
        CHECK(q2.conflictEquivalent(q2.serialSchedule({3, 4, 1, 2})));
        // Conflict serializable => view serializable (p. 772).
        CHECK(q2.isViewSerializable());
    }

    // =====================================================================
    // Course case 3 (IV1351 non-graded Quiz 4 Q3, course convention):
    // earliest commit slots that avoid cascading aborts.
    // =====================================================================
    {
        Schedule q3 = Schedule::fromTimeSlots({{1, "r1(X) w2(Y) r3(Z)"}, {2, "w1(X)"}, {3, "w2(Z)"}, {4, "r2(X)"}});
        std::map<int, int> slots = q3.earliestCascadelessCommitSlots();
        CHECK_EQ(slots.size(), std::size_t{3});
        CHECK_EQ(slots.at(1), 3);
        CHECK_EQ(slots.at(2), 5);
        CHECK_EQ(slots.at(3), 2);
        Schedule withCommits = q3.withCommitsAt(slots);
        CHECK_EQ(withCommits.toString(),
                 std::string("r1(X); w2(Y); r3(Z); w1(X); c3; w2(Z); c1; r2(X); c2;"));
        CHECK(withCommits.isCascadeless());
        CHECK(withCommits.isRecoverable());
        // Committing T1 in slot 4 (with r2(X)) is too late.
        CHECK(!q3.withCommitsAt({{1, 4}, {2, 5}, {3, 2}}).isCascadeless());
        // A read in the very next slot leaves no room for the writer's commit.
        Schedule tight = Schedule::fromTimeSlots({{1, "w1(X)"}, {2, "r2(X)"}});
        const std::map<int, int> tightSlots = tight.earliestCascadelessCommitSlots();
        CHECK_EQ(tightSlots.at(1), -1);
    }

    return testing::summary("schedule");
}
