// Tests for distributed_db.cpp -- Elmasri & Navathe, 7th ed., Chapter 23
// "Distributed Database Concepts" (and Section 22.6 for two-phase commit).
// The data reproduces the COMPANY state of Figure 5.6 (p. 162) used throughout
// Chapter 23, the horizontal fragmentation of EMPLOYEE and WORKS_ON of
// Figures 23.2/23.3 (pp. 852-853), and the query-cost example of Figure 23.4
// (pp. 860-863). Page numbers are cited at each block.
#include "../distributed_db.cpp"

#include "testing.cpp"

using namespace dbbook::ddb;

// ---- COMPANY relations (Figure 5.6, p. 162) --------------------------------
static Relation employee() {
    const Value NUL = Value::null();
    return Relation(
        "EMPLOYEE",
        {"Fname", "Ssn", "Bdate", "Address", "Sex", "Salary", "Super_ssn", "Dno"},
        {
            {"John", "123456789", "1965-01-09", "731 Fondren", "M", 30000, "333445555", 5},
            {"Franklin", "333445555", "1955-12-08", "638 Voss", "M", 40000, "888665555", 5},
            {"Alicia", "999887777", "1968-01-19", "3321 Castle", "F", 25000, "987654321", 4},
            {"Jennifer", "987654321", "1941-06-20", "291 Berry", "F", 43000, "888665555", 4},
            {"Ramesh", "666884444", "1962-09-15", "975 Fire Oak", "M", 38000, "333445555", 5},
            {"Joyce", "453453453", "1972-07-31", "5631 Rice", "F", 25000, "333445555", 5},
            {"Ahmad", "987987987", "1969-03-29", "980 Dallas", "M", 25000, "987654321", 4},
            {"James", "888665555", "1937-11-10", "450 Stone", "M", 55000, NUL, 1},
        });
}

static Relation project() {
    return Relation("PROJECT", {"Pname", "Pnumber", "Plocation", "Dnum"},
                    {
                        {"ProductX", 1, "Bellaire", 5},
                        {"ProductY", 2, "Sugarland", 5},
                        {"ProductZ", 3, "Houston", 5},
                        {"Computerization", 10, "Stafford", 4},
                        {"Reorganization", 20, "Houston", 1},
                        {"Newbenefits", 30, "Stafford", 4},
                    });
}

static Relation works_on() {
    const Value NUL = Value::null();
    return Relation("WORKS_ON", {"Essn", "Pno", "Hours"},
                    {
                        {"123456789", 1, 32.5}, {"123456789", 2, 7.5},  {"666884444", 3, 40.0},
                        {"453453453", 1, 20.0}, {"453453453", 2, 20.0}, {"333445555", 2, 10.0},
                        {"333445555", 3, 10.0}, {"333445555", 10, 10.0}, {"333445555", 20, 10.0},
                        {"999887777", 30, 30.0}, {"999887777", 10, 10.0}, {"987987987", 10, 35.0},
                        {"987987987", 30, 5.0}, {"987654321", 30, 20.0}, {"987654321", 20, 15.0},
                        {"888665555", 20, NUL},
                    });
}

// selection predicate helpers
static Relation::Predicate dnoEq(int d) {
    return [d](const Relation::Tuple& t) { return t.get("Dno") == Value(d); };
}
static Relation::Predicate dnumEq(int d) {
    return [d](const Relation::Tuple& t) { return t.get("Dnum") == Value(d); };
}

int main() {
    // =====================================================================
    // 23.2.1 (p. 848): horizontal fragmentation of EMPLOYEE by Dno into the
    // complete, disjoint fragments (Dno = 5), (Dno = 4), (Dno = 1). Figure 23.2.
    // =====================================================================
    {
        const Relation EMP = employee();
        Relation f5 = Fragmentation::horizontalFragment(EMP, "EMPD_5", dnoEq(5));
        Relation f4 = Fragmentation::horizontalFragment(EMP, "EMPD_4", dnoEq(4));
        Relation f1 = Fragmentation::horizontalFragment(EMP, "EMPD_1", dnoEq(1));
        CHECK_EQ(f5.size(), 4u);
        CHECK_EQ(f4.size(), 3u);
        CHECK_EQ(f1.size(), 1u);

        std::vector<Relation> frags = {f5, f4, f1};
        CHECK(Fragmentation::isComplete(EMP, frags));
        CHECK(Fragmentation::isDisjoint(frags));
        CHECK(Fragmentation::reconstructsHorizontally(EMP, frags));

        // A fragmentation schema wrapping these fragments is valid. (p. 849)
        FragmentationSchema schema(EMP);
        schema.addFragment(f5);
        schema.addFragment(f4);
        schema.addFragment(f1);
        CHECK(schema.isValidHorizontal());
        CHECK(schema.isDisjoint());

        // Deliberately INCOMPLETE fragmentation (drop Dno = 1): the checks fail.
        std::vector<Relation> incomplete = {f5, f4};
        CHECK(!Fragmentation::isComplete(EMP, incomplete));
        CHECK(!Fragmentation::reconstructsHorizontally(EMP, incomplete));

        // Deliberately OVERLAPPING fragmentation (Dno <= 5) and (Dno >= 4):
        // complete but not disjoint. (p. 848)
        Relation le5 = Fragmentation::horizontalFragment(
            EMP, "LE5", [](const Relation::Tuple& t) { return t.get("Dno").asDouble() <= 5.0; });
        Relation ge4 = Fragmentation::horizontalFragment(
            EMP, "GE4", [](const Relation::Tuple& t) { return t.get("Dno").asDouble() >= 4.0; });
        std::vector<Relation> overlapping = {le5, ge4};
        CHECK(Fragmentation::isComplete(EMP, overlapping));
        CHECK(!Fragmentation::isDisjoint(overlapping));
    }

    // =====================================================================
    // 23.2.1 (p. 848): vertical fragmentation of EMPLOYEE. Each fragment keeps
    // the primary key Ssn; reconstruction is the join on the key.
    // =====================================================================
    {
        const Relation EMP = employee();
        Relation L1 = Fragmentation::verticalFragment(EMP, "EMP_PERSONAL",
                                                       {"Fname", "Bdate", "Address", "Sex"}, {"Ssn"});
        Relation L2 = Fragmentation::verticalFragment(EMP, "EMP_WORK",
                                                       {"Salary", "Super_ssn", "Dno"}, {"Ssn"});
        CHECK(L1.hasAttribute("Ssn"));  // PK forced into every vertical fragment
        CHECK(L2.hasAttribute("Ssn"));

        std::vector<Relation> vfrags = {L1, L2};
        CHECK(Fragmentation::isCompleteVertical(EMP, vfrags, {"Ssn"}));
        CHECK(Fragmentation::reconstructsVertically(EMP, vfrags));

        // The book's improper split L1 = {Name, Address}, L2 = {Ssn, Name, Salary}
        // violates both completeness conditions (no shared key in L1). (p. 849)
        Relation badL1 = EMP.project("BAD1", {"Fname", "Address"});
        Relation badL2 = EMP.project("BAD2", {"Ssn", "Fname", "Salary"});
        CHECK(!Fragmentation::isCompleteVertical(EMP, {badL1, badL2}, {"Ssn"}));

        // Mixed/hybrid fragment pi_{Ssn,Salary,Dno}(sigma_{Dno=5}(EMPLOYEE)). (p. 849)
        Relation mixed = Fragmentation::mixedFragment(EMP, "EMPD5_WORK", dnoEq(5),
                                                      {"Salary", "Dno"}, {"Ssn"});
        CHECK_EQ(mixed.size(), 4u);
        CHECK(mixed.hasAttribute("Ssn"));
        CHECK_EQ(mixed.degree(), 3u);  // Ssn, Salary, Dno
    }

    // =====================================================================
    // 23.2.1 (pp. 848, 850-853): derived horizontal fragmentation of WORKS_ON
    // following EMPLOYEE (by employee's Dno) and PROJECT (by project's Dnum),
    // giving the 9 complete, disjoint fragments G1..G9 of Figure 23.3.
    // =====================================================================
    {
        const Relation EMP = employee();
        const Relation PROJ = project();
        const Relation WO = works_on();

        // WORKS_ON tuples for employees working in each department (condition C).
        Relation wo5 = Fragmentation::derivedHorizontalFragment(
            WO, "Essn", Fragmentation::horizontalFragment(EMP, "E5", dnoEq(5)), "Ssn", "WO5");
        Relation wo4 = Fragmentation::derivedHorizontalFragment(
            WO, "Essn", Fragmentation::horizontalFragment(EMP, "E4", dnoEq(4)), "Ssn", "WO4");
        Relation wo1 = Fragmentation::derivedHorizontalFragment(
            WO, "Essn", Fragmentation::horizontalFragment(EMP, "E1", dnoEq(1)), "Ssn", "WO1");
        CHECK_EQ(wo5.size(), 9u);  // union G1,G2,G3 (p. 851)
        CHECK_EQ(wo4.size(), 6u);  // union G4,G5,G6
        CHECK_EQ(wo1.size(), 1u);  // union G7,G8,G9

        // Then fragment each further by the department controlling the project.
        std::vector<Relation> G;
        int idx = 0;
        for (const Relation& wod : {wo5, wo4, wo1}) {
            for (int k : {5, 4, 1}) {
                Relation projK = Fragmentation::horizontalFragment(PROJ, "P", dnumEq(k));
                G.push_back(Fragmentation::derivedHorizontalFragment(
                    wod, "Pno", projK, "Pnumber", "G" + std::to_string(++idx)));
            }
        }
        CHECK_EQ(G.size(), 9u);
        CHECK_EQ(G[0].size(), 7u);  // G1: dept-5 employees, dept-5 projects
        CHECK_EQ(G[4].size(), 5u);  // G5: dept-4 employees, dept-4 projects
        CHECK_EQ(G[8].size(), 1u);  // G9: <888665555,20,Null>

        CHECK(Fragmentation::isComplete(WO, G));
        CHECK(Fragmentation::isDisjoint(G));
        CHECK(Fragmentation::reconstructsHorizontally(WO, G));
    }

    // =====================================================================
    // 23.2.1-23.2.2 (pp. 849-850): allocation schema and replication classes.
    // =====================================================================
    {
        AllocationSchema full({1, 2, 3});
        for (const char* f : {"EMPD_5", "EMPD_4"})
            for (int s : {1, 2, 3}) full.allocate(f, s);
        CHECK_EQ(full.classify(), AllocationSchema::Replication::Full);

        AllocationSchema none({1, 2, 3});
        none.allocate("EMPD_5", 2);
        none.allocate("EMPD_4", 3);
        CHECK_EQ(none.classify(), AllocationSchema::Replication::None);
        CHECK(!none.isReplicated("EMPD_5"));

        // Figure 23.2 allocation: fragments at sites 2/3 are replicated at the
        // headquarters site 1, and WORKS_ON fragments G2, G4 at both 2 and 3.
        AllocationSchema partial({1, 2, 3});
        partial.allocate("EMPD_5", 1);
        partial.allocate("EMPD_5", 2);  // replicated at HQ + site 2
        partial.allocate("EMPD_4", 1);
        partial.allocate("EMPD_4", 3);
        partial.allocate("G2", 2);
        partial.allocate("G2", 3);  // replicated across site 2 and site 3
        CHECK_EQ(partial.classify(), AllocationSchema::Replication::Partial);
        CHECK(partial.isReplicated("EMPD_5"));
        CHECK(partial.isReplicated("G2"));
        CHECK_EQ(partial.copies("G2"), 2u);
    }

    // =====================================================================
    // 23.5.2 (pp. 860-862): data-transfer costs for the Figure 23.4 example.
    // EMPLOYEE = 1,000,000 bytes, DEPARTMENT = 3,500 bytes, result = 40 bytes/row.
    // =====================================================================
    {
        TransferCostModel m;
        CHECK_EQ(m.employeeBytes(), 1000000LL);
        CHECK_EQ(m.departmentBytes(), 3500LL);

        // Query Q: result has 10,000 records.
        CHECK_EQ(m.strategyTransferBothToResultSite(), 1003500LL);
        CHECK_EQ(m.strategyTransferEmployeeThenResult(10000), 1400000LL);
        CHECK_EQ(m.strategyTransferDepartmentThenResult(10000), 403500LL);

        // Query Q': result has 100 records.
        CHECK_EQ(m.strategyTransferBothToResultSite(), 1003500LL);
        CHECK_EQ(m.strategyTransferEmployeeThenResult(100), 1004000LL);
        CHECK_EQ(m.strategyTransferDepartmentThenResult(100), 7500LL);

        // Result site is the DEPARTMENT site (site 2). (p. 862)
        CHECK_EQ(m.resultAtDeptSiteTransferEmployee(), 1000000LL);        // Q and Q'
        CHECK_EQ(m.resultAtDeptSiteTransferDepartment(10000), 403500LL);  // Q
        CHECK_EQ(m.resultAtDeptSiteTransferDepartment(100), 7500LL);      // Q'
    }

    // =====================================================================
    // 23.5.3 (pp. 862-863): semijoin strategy costs and non-commutativity.
    // =====================================================================
    {
        SemijoinStrategy s;
        // Query Q: ship F = pi_Dnumber(DEPARTMENT) = 400 bytes, ship back
        // 34 * 10,000 = 340,000 bytes; total 340,400 bytes.
        CHECK_EQ(s.qShipJoinColumn(), 400LL);
        CHECK_EQ(s.qShipBack(), 340000LL);
        CHECK_EQ(s.qTotal(), 340400LL);

        // Query Q': ship F' = pi_Mgr_ssn(DEPARTMENT) = 900 bytes, ship back
        // 39 * 100 = 3,900 bytes; total 4,800 bytes.
        CHECK_EQ(s.qPrimeShipJoinColumn(), 900LL);
        CHECK_EQ(s.qPrimeShipBack(), 3900LL);
        CHECK_EQ(s.qPrimeTotal(), 4800LL);

        CHECK(!s.isCommutative());
    }

    // =====================================================================
    // 23.3.1 (pp. 854-856): primary site technique, backup site, election.
    // =====================================================================
    {
        PrimarySiteLocking ps({1, 2, 3}, /*primary=*/1);
        CHECK(ps.requestLock("X", "T1"));
        CHECK(!ps.requestLock("X", "T2"));  // held by T1
        CHECK(ps.holdsLock("X", "T1"));

        // Failure of the primary with no backup paralyses the system. (p. 854)
        ps.failPrimarySite();
        CHECK(!ps.primaryUp());
        CHECK(!ps.requestLock("Y", "T3"));

        // Election: running sites {2,3} are a majority of {1,2,3}, so a new
        // primary is chosen and locking resumes. (p. 856)
        CHECK_EQ(ps.electNewPrimarySite(), 2);
        CHECK(ps.primaryUp());
        CHECK(ps.requestLock("Y", "T3"));

        // Primary site WITH backup: the backup takes over without an election.
        PrimarySiteLocking psb({1, 2, 3}, /*primary=*/1, /*backup=*/2);
        CHECK_EQ(psb.primarySite(), 1);
        psb.failPrimarySite();
        CHECK(psb.primaryUp());             // backup kept processing
        CHECK_EQ(psb.primarySite(), 2);     // backup is now primary
        CHECK_EQ(psb.backupSite(), 3);      // a new backup was chosen
        CHECK(psb.requestLock("Z", "T4"));
    }

    // =====================================================================
    // 23.3.1 (p. 855): primary copy technique -- distinguished copies spread
    // across sites, so a site failure affects only its own items.
    // =====================================================================
    {
        PrimaryCopyLocking pc;
        pc.setPrimaryCopySite("X", 1);
        pc.setPrimaryCopySite("Y", 2);
        CHECK(pc.requestLock("X", "T1"));
        CHECK(pc.requestLock("Y", "T2"));

        pc.failSite(1);                      // only items whose primary copy is at site 1
        CHECK(!pc.requestLock("X", "T5"));   // X unavailable
        CHECK(pc.requestLock("Y", "T2"));    // Y still lockable
    }

    // =====================================================================
    // 23.3.2 (p. 856): voting -- a lock needs a majority of the copies.
    // =====================================================================
    {
        VotingLocking v("X", {1, 2, 3});
        CHECK(v.requestLock("T1"));             // 3 of 3 copies grant: majority
        CHECK_EQ(v.grantingCopies("T1"), 3u);
        CHECK(!v.requestLock("T2"));            // 0 copies free: no majority, denied

        VotingLocking v1("X", {1, 2, 3});
        v1.failSite(3);
        CHECK(v1.requestLock("T1"));            // 2 of 3 copies: still a majority

        VotingLocking v2("X", {1, 2, 3});
        v2.failSite(2);
        v2.failSite(3);
        CHECK(!v2.requestLock("T1"));           // 1 of 3 copies: no majority
    }

    // =====================================================================
    // 23.4.1 / 22.6 (pp. 857, 831-832): two-phase commit.
    // =====================================================================
    {
        // All participants vote yes => global commit.
        TwoPhaseCommit tc;
        tc.addParticipant(2, Vote::Yes);
        tc.addParticipant(3, Vote::Yes);
        CHECK_EQ(tc.run(), Decision::Commit);
        CHECK_EQ(tc.participantState(2), PState::Committed);

        // One participant votes no => global abort.
        TwoPhaseCommit ta;
        ta.addParticipant(2, Vote::Yes);
        ta.addParticipant(3, Vote::No);
        CHECK_EQ(ta.run(), Decision::Abort);
        CHECK_EQ(ta.participantState(2), PState::Aborted);

        // Coordinator crashes after phase 1 => participants are blocked. (p. 858)
        TwoPhaseCommit tb;
        tb.addParticipant(2, Vote::Yes);
        tb.addParticipant(3, Vote::Yes);
        tb.crashCoordinatorAfterPrepare();
        CHECK_EQ(tb.run(), Decision::None);
        CHECK(tb.participantBlocked(2));
        CHECK(tb.participantBlocked(3));
        CHECK_EQ(tb.participantState(2), PState::Ready);

        // When the coordinator recovers, the decision is delivered. (p. 832)
        tb.recoverCoordinator();
        CHECK(!tb.participantBlocked(2));
        CHECK_EQ(tb.globalDecision(), Decision::Commit);
        CHECK_EQ(tb.participantState(2), PState::Committed);
    }

    // =====================================================================
    // 23.4.2 (p. 858): three-phase commit resolves the blocking case.
    // =====================================================================
    {
        // Normal runs behave like 2PC.
        TwoPhaseCommit unused;  // (kept to mirror the 2PC block above)
        (void)unused;

        ThreePhaseCommit tc;
        tc.addParticipant(2, Vote::Yes);
        tc.addParticipant(3, Vote::Yes);
        CHECK_EQ(tc.run(), Decision::Commit);

        ThreePhaseCommit ta;
        ta.addParticipant(2, Vote::Yes);
        ta.addParticipant(3, Vote::No);
        CHECK_EQ(ta.run(), Decision::Abort);

        // Same failure as the blocked 2PC case, but after the pre-commit phase a
        // surviving participant drives the transaction to commit: no blocking.
        ThreePhaseCommit tb;
        tb.addParticipant(2, Vote::Yes);
        tb.addParticipant(3, Vote::Yes);
        tb.crashCoordinatorAfterPrecommit();
        CHECK_EQ(tb.resolveByParticipants(), Decision::Commit);
        CHECK(!tb.participantBlocked(2));
        CHECK_EQ(tb.participantState(2), PState::Committed);

        // Crash before pre-commit: participants time out and abort safely.
        ThreePhaseCommit tp;
        tp.addParticipant(2, Vote::Yes);
        tp.addParticipant(3, Vote::Yes);
        tp.crashCoordinatorAfterPrepare();
        CHECK_EQ(tp.resolveByParticipants(), Decision::Abort);
        CHECK(!tp.participantBlocked(2));
    }

    // =====================================================================
    // 23.8 (pp. 875-876): distributed catalog management schemes.
    // =====================================================================
    {
        using Scheme = CatalogManagement::Scheme;
        CHECK(!CatalogManagement::readsLocally(Scheme::Centralized, true));
        CHECK(CatalogManagement::readsLocally(Scheme::FullyReplicated, false));
        CHECK(CatalogManagement::readsLocally(Scheme::Partitioned, true));
        CHECK(!CatalogManagement::readsLocally(Scheme::Partitioned, false));
        CHECK(!CatalogManagement::describe(Scheme::Centralized).empty());
    }

    return testing::summary("distributed_db");
}
