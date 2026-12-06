// Tests for active_rules.cpp. Builds the book's trigger examples R1-R4 that
// maintain DEPARTMENT.Total_sal and the salary-violation rule R5 (Figure 26.2,
// Elmasri & Navathe, 7th ed., pp. 965-966), the statement-level R2S (Figure
// 26.5, p. 971), and the termination example of Figure 26.4 (p. 970).
#include "../active_rules.cpp"

#include "testing.cpp"

using namespace dbbook::active;

// Column helpers.
static Cell N() { return Cell::null(); }
static Cell I(long long v) { return Cell::of(v); }

static bool dnoIs(const Row& r, long long dno) {
    auto it = r.find("Dno");
    return it != r.end() && !it->second.isNull && it->second.value == dno;
}

// Build an engine with DEPARTMENT(Dno 4,5 at Total_sal 0) and rules R1-R4.
static RuleEngine buildTotalSalEngine() {
    RuleEngine eng;
    eng.createTable("EMPLOYEE", "Ssn");
    eng.createTable("DEPARTMENT", "Dno");
    eng.seed("DEPARTMENT", {{"Dno", I(5)}, {"Total_sal", I(0)}});
    eng.seed("DEPARTMENT", {{"Dno", I(4)}, {"Total_sal", I(0)}});

    auto addToDept = [](RuleEngine& e, long long dno, long long delta) {
        e.update("DEPARTMENT", [dno](const Row& r) { return dnoIs(r, dno); },
                 [delta](Row& r) { r["Total_sal"] = Cell::of(r["Total_sal"].value + delta); });
    };

    // R1: AFTER INSERT ON EMPLOYEE FOR EACH ROW WHEN (NEW.Dno IS NOT NULL)
    //     Total_sal += NEW.Salary (p. 965).
    Trigger r1;
    r1.name = "Total_sal1";
    r1.relation = "EMPLOYEE";
    r1.events = {{EventType::Insert, {}}};
    r1.timing = Timing::After;
    r1.level = Level::Row;
    r1.actionEvents = {{"DEPARTMENT", EventType::Update, {"Total_sal"}}};
    r1.condition = [](RuleEngine&, const TriggerContext& c) { return !c.newRow->at("Dno").isNull; };
    r1.action = [addToDept](RuleEngine& e, const TriggerContext& c) {
        addToDept(e, c.newRow->at("Dno").value, c.newRow->at("Salary").value);
    };
    eng.addRule(r1);

    // R2: AFTER UPDATE OF Salary ... Total_sal += NEW.Salary - OLD.Salary (p. 966).
    Trigger r2;
    r2.name = "Total_sal2";
    r2.relation = "EMPLOYEE";
    r2.events = {{EventType::Update, {"Salary"}}};
    r2.timing = Timing::After;
    r2.level = Level::Row;
    r2.actionEvents = {{"DEPARTMENT", EventType::Update, {"Total_sal"}}};
    r2.condition = [](RuleEngine&, const TriggerContext& c) { return !c.newRow->at("Dno").isNull; };
    r2.action = [addToDept](RuleEngine& e, const TriggerContext& c) {
        addToDept(e, c.newRow->at("Dno").value,
                  c.newRow->at("Salary").value - c.oldRow->at("Salary").value);
    };
    eng.addRule(r2);

    // R3: AFTER UPDATE OF Dno ... add to new dept, subtract from old dept (p. 966).
    Trigger r3;
    r3.name = "Total_sal3";
    r3.relation = "EMPLOYEE";
    r3.events = {{EventType::Update, {"Dno"}}};
    r3.timing = Timing::After;
    r3.level = Level::Row;
    r3.actionEvents = {{"DEPARTMENT", EventType::Update, {"Total_sal"}}};
    r3.action = [addToDept](RuleEngine& e, const TriggerContext& c) {
        if (!c.newRow->at("Dno").isNull)
            addToDept(e, c.newRow->at("Dno").value, c.newRow->at("Salary").value);
        if (!c.oldRow->at("Dno").isNull)
            addToDept(e, c.oldRow->at("Dno").value, -c.oldRow->at("Salary").value);
    };
    eng.addRule(r3);

    // R4: AFTER DELETE ... WHEN (OLD.Dno IS NOT NULL) Total_sal -= OLD.Salary (p. 966).
    Trigger r4;
    r4.name = "Total_sal4";
    r4.relation = "EMPLOYEE";
    r4.events = {{EventType::Delete, {}}};
    r4.timing = Timing::After;
    r4.level = Level::Row;
    r4.actionEvents = {{"DEPARTMENT", EventType::Update, {"Total_sal"}}};
    r4.condition = [](RuleEngine&, const TriggerContext& c) { return !c.oldRow->at("Dno").isNull; };
    r4.action = [addToDept](RuleEngine& e, const TriggerContext& c) {
        addToDept(e, c.oldRow->at("Dno").value, -c.oldRow->at("Salary").value);
    };
    eng.addRule(r4);

    return eng;
}

int main() {
    RuleEngine eng = buildTotalSalEngine();
    auto total = [&](long long dno) {
        const Row* r = eng.findFirst("DEPARTMENT", [dno](const Row& x) { return dnoIs(x, dno); });
        return r->at("Total_sal").value;
    };
    auto emp = [](long long ssn, long long sal, Cell dno, long long sup) {
        return Row{{"Ssn", I(ssn)}, {"Salary", I(sal)}, {"Dno", dno}, {"Supervisor_ssn", I(sup)}};
    };

    // ---- R1 through inserts (p. 965) --------------------------------------
    eng.insert("EMPLOYEE", {emp(1, 25000, I(5), 100)});
    eng.insert("EMPLOYEE", {emp(2, 30000, I(5), 100)});
    eng.insert("EMPLOYEE", {emp(3, 20000, I(4), 100)});
    eng.insert("EMPLOYEE", {emp(4, 40000, N(), 100)});  // NULL Dno => R1 condition false
    CHECK_EQ(total(5), 55000LL);
    CHECK_EQ(total(4), 20000LL);

    // ---- R2 through a salary update (p. 966) ------------------------------
    eng.update("EMPLOYEE", [](const Row& r) { return r.at("Ssn").value == 1; },
               [](Row& r) { r["Salary"] = I(35000); });
    CHECK_EQ(total(5), 65000LL);  // +10000

    // ---- R3 through a department move (p. 966) ----------------------------
    eng.update("EMPLOYEE", [](const Row& r) { return r.at("Ssn").value == 2; },
               [](Row& r) { r["Dno"] = I(4); });
    CHECK_EQ(total(5), 35000LL);  // -30000
    CHECK_EQ(total(4), 50000LL);  // +30000

    // ---- R4 through a delete (p. 966) -------------------------------------
    eng.remove("EMPLOYEE", [](const Row& r) { return r.at("Ssn").value == 3; });
    CHECK_EQ(total(4), 30000LL);  // -20000

    // ---- R5 fires only on salary violations (Figure 26.2b, p. 966) --------
    {
        RuleEngine e;
        e.createTable("EMPLOYEE", "Ssn");
        e.seed("EMPLOYEE", emp(100, 50000, N(), 0));  // supervisor earns 50000
        Trigger r5;
        r5.name = "Inform_supervisor1";
        r5.relation = "EMPLOYEE";
        r5.events = {{EventType::Insert, {}}, {EventType::Update, {"Salary", "Supervisor_ssn"}}};
        r5.timing = Timing::Before;
        r5.level = Level::Row;
        // WHEN NEW.Salary > (SELECT Salary FROM EMPLOYEE WHERE Ssn=NEW.Supervisor_ssn)
        r5.condition = [](RuleEngine& eng2, const TriggerContext& c) {
            long long sup = c.newRow->at("Supervisor_ssn").value;
            const Row* s = eng2.findFirst("EMPLOYEE", [sup](const Row& x) {
                return x.at("Ssn").value == sup;
            });
            return s != nullptr && c.newRow->at("Salary").value > s->at("Salary").value;
        };
        r5.action = [](RuleEngine&, const TriggerContext&) {};  // inform_supervisor(...)
        e.addRule(r5);

        e.insert("EMPLOYEE", {emp(101, 40000, N(), 100)});  // 40000 < 50000 => no fire
        CHECK_EQ(e.fireCount("Inform_supervisor1"), 0);
        e.insert("EMPLOYEE", {emp(102, 60000, N(), 100)});  // 60000 > 50000 => fire
        CHECK_EQ(e.fireCount("Inform_supervisor1"), 1);
        e.update("EMPLOYEE", [](const Row& r) { return r.at("Ssn").value == 101; },
                 [](Row& r) { r["Salary"] = I(70000); });  // 70000 > 50000 => fire
        CHECK_EQ(e.fireCount("Inform_supervisor1"), 2);
    }

    // ---- statement-level vs row-level firing counts (pp. 966, 971) --------
    {
        // Row-level R2: one UPDATE statement touching 3 rows fires 3 times.
        RuleEngine eRow;
        eRow.createTable("EMPLOYEE", "Ssn");
        eRow.createTable("DEPARTMENT", "Dno");
        eRow.seed("DEPARTMENT", {{"Dno", I(5)}, {"Total_sal", I(0)}});
        for (long long s = 1; s <= 3; ++s)
            eRow.seed("EMPLOYEE", {{"Ssn", I(s)}, {"Salary", I(10000)}, {"Dno", I(5)},
                                   {"Supervisor_ssn", I(0)}});
        Trigger r2row;
        r2row.name = "R2row";
        r2row.relation = "EMPLOYEE";
        r2row.events = {{EventType::Update, {"Salary"}}};
        r2row.timing = Timing::After;
        r2row.level = Level::Row;
        r2row.action = [](RuleEngine&, const TriggerContext&) {};
        eRow.addRule(r2row);
        eRow.update("EMPLOYEE", [](const Row& r) { return dnoIs(r, 5); },
                    [](Row& r) { r["Salary"] = I(r["Salary"].value + 1000); });
        CHECK_EQ(eRow.fireCount("R2row"), 3);

        // Statement-level R2S: the same update fires once.
        RuleEngine eStmt;
        eStmt.createTable("EMPLOYEE", "Ssn");
        eStmt.createTable("DEPARTMENT", "Dno");
        eStmt.seed("DEPARTMENT", {{"Dno", I(5)}, {"Total_sal", I(0)}});
        for (long long s = 1; s <= 3; ++s)
            eStmt.seed("EMPLOYEE", {{"Ssn", I(s)}, {"Salary", I(10000)}, {"Dno", I(5)},
                                    {"Supervisor_ssn", I(0)}});
        Trigger r2s;
        r2s.name = "R2S";
        r2s.relation = "EMPLOYEE";
        r2s.events = {{EventType::Update, {"Salary"}}};
        r2s.timing = Timing::After;
        r2s.level = Level::Statement;  // STARBURST statement-level (p. 971)
        r2s.action = [](RuleEngine&, const TriggerContext& c) {
            // Uses the NEW-UPDATED / OLD-UPDATED transition tables once.
            CHECK_EQ(c.newUpdated.size(), std::size_t{3});
            CHECK_EQ(c.oldUpdated.size(), std::size_t{3});
        };
        eStmt.addRule(r2s);
        eStmt.update("EMPLOYEE", [](const Row& r) { return dnoIs(r, 5); },
                     [](Row& r) { r["Salary"] = I(r["Salary"].value + 1000); });
        CHECK_EQ(eStmt.fireCount("R2S"), 1);
    }

    // ---- deferred consideration: conflict set processed at PROCESS RULES ---
    {
        RuleEngine e;
        e.createTable("T", "k");
        Trigger d;
        d.name = "deferredRule";
        d.relation = "T";
        d.events = {{EventType::Insert, {}}};
        d.timing = Timing::After;
        d.level = Level::Row;
        d.consideration = Consideration::Deferred;
        d.action = [](RuleEngine&, const TriggerContext&) {};
        e.addRule(d);
        e.insert("T", {{{"k", I(1)}}});
        CHECK_EQ(e.fireCount("deferredRule"), 0);  // not yet considered
        e.processRules();                           // COMMIT WORK / PROCESS RULES
        CHECK_EQ(e.fireCount("deferredRule"), 1);
    }

    // ---- termination analysis (Figure 26.4, p. 970) ----------------------
    // R1-R4 do not trigger one another (their actions update DEPARTMENT, which
    // has no triggers): the rule set is guaranteed to terminate.
    CHECK(!eng.mayNotTerminate());

    // The classic cyclic pair T1/T2 is detected as possibly non-terminating.
    {
        RuleEngine cyc;
        cyc.createTable("TABLE1", "k");
        cyc.createTable("TABLE2", "k");
        Trigger t1;
        t1.name = "T1";
        t1.relation = "TABLE1";
        t1.events = {{EventType::Insert, {}}};
        t1.actionEvents = {{"TABLE2", EventType::Update, {"Attribute1"}}};
        t1.action = [](RuleEngine&, const TriggerContext&) {};
        Trigger t2;
        t2.name = "T2";
        t2.relation = "TABLE2";
        t2.events = {{EventType::Update, {"Attribute1"}}};
        t2.actionEvents = {{"TABLE1", EventType::Insert, {}}};
        t2.action = [](RuleEngine&, const TriggerContext&) {};
        cyc.addRule(t1);
        cyc.addRule(t2);
        CHECK(cyc.mayNotTerminate());
    }

    // ---- activation / deactivation (p. 968) -------------------------------
    {
        RuleEngine e = buildTotalSalEngine();
        e.deactivate("Total_sal1");  // disable R1
        e.insert("EMPLOYEE", {{{"Ssn", I(9)}, {"Salary", I(5000)}, {"Dno", I(5)},
                               {"Supervisor_ssn", I(0)}}});
        const Row* d5 = e.findFirst("DEPARTMENT", [](const Row& x) { return dnoIs(x, 5); });
        CHECK_EQ(d5->at("Total_sal").value, 0LL);  // R1 disabled => no change
        e.activate("Total_sal1");
        e.insert("EMPLOYEE", {{{"Ssn", I(10)}, {"Salary", I(5000)}, {"Dno", I(5)},
                               {"Supervisor_ssn", I(0)}}});
        CHECK_EQ(e.findFirst("DEPARTMENT", [](const Row& x) { return dnoIs(x, 5); })
                     ->at("Total_sal").value, 5000LL);
    }

    return testing::summary("active_rules");
}
