// Tests for database_security.cpp -- Elmasri & Navathe, 7th ed., Chapter 30.
#include "../database_security.cpp"
#include "testing.cpp"

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using dbbook::security::Aggregate;
using dbbook::security::BellLaPadula;
using dbbook::security::classified;
using dbbook::security::Condition;
using dbbook::security::DiscretionaryAccessControl;
using dbbook::security::FlowControl;
using dbbook::security::LoginQuery;
using dbbook::security::MultilevelRelation;
using dbbook::security::nullAt;
using dbbook::security::Person;
using dbbook::security::Privilege;
using dbbook::security::RoleBasedAccessControl;
using dbbook::security::RowLevelPolicy;
using dbbook::security::SecurityClass;
using dbbook::security::SecurityLabel;
using dbbook::security::StatisticalDatabase;
using dbbook::security::ToyRSA;

static std::string S(const char* s) { return std::string(s); }

// Section 30.2.5 (pp. 1131-1133): the A1-A4 GRANT/REVOKE example.
static void testGrantRevokeExample() {
    DiscretionaryAccessControl db;
    for (const char* a : {"A1", "A2", "A3", "A4"}) CHECK(db.createAccount(a));
    CHECK(!db.createAccount("A1"));

    // GRANT CREATETAB TO A1;  only A1 may create base relations.
    CHECK(db.grantAccountPrivilege("DBA", "CREATETAB", "A1"));
    CHECK(!db.grantAccountPrivilege("A1", "CREATETAB", "A2"));   // only the DBA
    CHECK(db.hasAccountPrivilege("A1", "CREATETAB"));
    CHECK(!db.createTable("A2", "X", {"a"}));

    // Figure 30.1 schemas, created by A1, who becomes the owner.
    CHECK(db.createTable("A1", "EMPLOYEE", {"Name", "Ssn", "Bdate", "Address", "Sex", "Salary", "Dno"}));
    CHECK(db.createTable("A1", "DEPARTMENT", {"Dnumber", "Dname", "Mgr_ssn"}));
    CHECK_EQ(db.owner("EMPLOYEE"), S("A1"));
    CHECK_EQ(db.accessMatrixEntry("A1", "EMPLOYEE"), S("SELECT+GO, INSERT+GO, DELETE+GO, UPDATE+GO, REFERENCES+GO"));
    CHECK_EQ(db.accessMatrixEntry("A2", "EMPLOYEE"), S("-"));

    // GRANT INSERT, DELETE ON EMPLOYEE, DEPARTMENT TO A2;
    CHECK(db.grantMany("A1", "A2", {"EMPLOYEE", "DEPARTMENT"}, {Privilege::INSERT, Privilege::DELETE}));
    CHECK_EQ(db.accessMatrixEntry("A2", "EMPLOYEE"), S("INSERT, DELETE"));
    CHECK_EQ(db.accessMatrixEntry("A2", "DEPARTMENT"), S("INSERT, DELETE"));
    CHECK(!db.hasGrantOption("A2", "EMPLOYEE", Privilege::INSERT));
    CHECK(!db.grant("A2", "A3", "EMPLOYEE", Privilege::INSERT));   // no GRANT OPTION
    CHECK(db.insertRow("A2", "EMPLOYEE", {"Smith", "123", "1965-01-09", "Houston", "M", "30000", "5"}));
    CHECK(db.insertRow("A2", "EMPLOYEE", {"Wong", "333", "1955-12-08", "Houston", "M", "40000", "5"}));
    CHECK(db.insertRow("A2", "EMPLOYEE", {"Zelaya", "999", "1968-01-19", "Spring", "F", "25000", "4"}));
    CHECK(!db.insertRow("A3", "EMPLOYEE", {"X", "1", "d", "a", "M", "1", "1"}));
    CHECK(!db.select("A2", "EMPLOYEE").has_value());              // A2 has no SELECT

    // GRANT SELECT ON EMPLOYEE, DEPARTMENT TO A3 WITH GRANT OPTION;
    CHECK(db.grantMany("A1", "A3", {"EMPLOYEE", "DEPARTMENT"}, {Privilege::SELECT}, true));
    CHECK_EQ(db.accessMatrixEntry("A3", "EMPLOYEE"), S("SELECT+GO"));
    CHECK_EQ(db.accessMatrixEntry("A3", "DEPARTMENT"), S("SELECT+GO"));

    // GRANT SELECT ON EMPLOYEE TO A4;  (by A3)
    CHECK(db.grant("A3", "A4", "EMPLOYEE", Privilege::SELECT));
    CHECK_EQ(db.accessMatrixEntry("A4", "EMPLOYEE"), S("SELECT"));
    CHECK(!db.grant("A4", "A2", "EMPLOYEE", Privilege::SELECT));  // A4 cannot propagate
    auto t = db.select("A4", "EMPLOYEE");
    CHECK(t.has_value());
    if (t) CHECK_EQ(t->rows.size(), std::size_t{3});

    // REVOKE SELECT ON EMPLOYEE FROM A3;  cascades to A4 (p. 1133).
    CHECK(!db.revoke("A2", "A3", "EMPLOYEE", Privilege::SELECT));  // A2 never granted it
    CHECK(db.revoke("A1", "A3", "EMPLOYEE", Privilege::SELECT));
    CHECK(!db.holds("A3", "EMPLOYEE", Privilege::SELECT));
    CHECK(!db.holds("A4", "EMPLOYEE", Privilege::SELECT));
    CHECK(db.holds("A3", "DEPARTMENT", Privilege::SELECT));       // other relation unaffected
    CHECK_EQ(db.accessMatrixEntry("A4", "EMPLOYEE"), S("-"));
    CHECK_EQ(db.accessMatrixEntry("A2", "EMPLOYEE"), S("INSERT, DELETE"));
    CHECK(!db.select("A4", "EMPLOYEE").has_value());

    // CREATE VIEW A3EMPLOYEE AS SELECT Name, Bdate, Address FROM EMPLOYEE WHERE Dno = 5;
    CHECK(!db.createView("A3", "V", {"EMPLOYEE", {"Name"}, "", ""}));   // A3 lacks SELECT on EMPLOYEE
    CHECK(db.createView("A1", "A3EMPLOYEE", {"EMPLOYEE", {"Name", "Bdate", "Address"}, "Dno", "5"}));
    // GRANT SELECT ON A3EMPLOYEE TO A3 WITH GRANT OPTION;
    CHECK(db.grant("A1", "A3", "A3EMPLOYEE", Privilege::SELECT, true));
    auto v = db.select("A3", "A3EMPLOYEE");
    CHECK(v.has_value());
    if (v) {
        CHECK_EQ(v->columns.size(), std::size_t{3});
        CHECK_EQ(v->rows.size(), std::size_t{2});   // only Dno = 5
        CHECK_EQ(v->rows[0][0], S("Smith"));
        CHECK_EQ(v->rows[1][0], S("Wong"));
        CHECK_EQ(v->rows[0][1], S("1965-01-09"));
        CHECK_EQ(v->rows[0][2], S("Houston"));
    }
    CHECK(!db.select("A3", "EMPLOYEE").has_value());   // base relation still hidden
    CHECK(db.grant("A3", "A4", "A3EMPLOYEE", Privilege::SELECT));   // A3 may propagate the view

    // GRANT UPDATE ON EMPLOYEE (Salary) TO A4;
    CHECK(db.grant("A1", "A4", "EMPLOYEE", Privilege::UPDATE, false, {"Salary"}));
    CHECK_EQ(db.accessMatrixEntry("A4", "EMPLOYEE"), S("UPDATE (Salary)"));
    CHECK(db.holds("A4", "EMPLOYEE", Privilege::UPDATE, "Salary"));
    CHECK(!db.holds("A4", "EMPLOYEE", Privilege::UPDATE, "Name"));
    CHECK(!db.holds("A4", "EMPLOYEE", Privilege::UPDATE));
    auto n = db.updateRows("A4", "EMPLOYEE", "Salary", "45000", "Name", "Smith");
    CHECK(n.has_value());
    if (n) CHECK_EQ(*n, std::size_t{1});
    CHECK(!db.updateRows("A4", "EMPLOYEE", "Name", "Smyth", "Name", "Smith").has_value());
    CHECK(!db.grant("A1", "A4", "EMPLOYEE", Privilege::SELECT, false, {"Salary"}));   // SELECT not attribute specific
    auto all = db.select("A1", "EMPLOYEE");
    if (all) CHECK_EQ(all->rows[0][5], S("45000"));

    auto deleted = db.deleteRows("A2", "EMPLOYEE", "Dno", "4");
    CHECK(deleted.has_value());
    if (deleted) CHECK_EQ(*deleted, std::size_t{1});
    CHECK(!db.deleteRows("A4", "EMPLOYEE", "Dno", "5").has_value());

    // Audit trail (Section 30.1.4, p. 1126).
    CHECK(!db.auditTrail().empty());
    CHECK_EQ(db.auditTrail().back(), S("A4: DELETE FROM EMPLOYEE -> DENIED"));
}

// Section 30.2.4 (p. 1131): A4 receives UPDATE R from A2 and A3.
static void testTwoGrantPaths() {
    DiscretionaryAccessControl db;
    for (const char* a : {"A1", "A2", "A3", "A4", "B"}) db.createAccount(a);
    db.grantAccountPrivilege("DBA", "CREATETAB", "A1");
    CHECK(db.createTable("A1", "R", {"x", "y"}));
    CHECK(db.grant("A1", "A2", "R", Privilege::UPDATE, true));
    CHECK(db.grant("A1", "A3", "R", Privilege::UPDATE, true));
    CHECK(db.grant("A2", "A4", "R", Privilege::UPDATE));
    CHECK(db.grant("A3", "A4", "R", Privilege::UPDATE));
    CHECK(db.revoke("A2", "A4", "R", Privilege::UPDATE));
    CHECK(db.holds("A4", "R", Privilege::UPDATE));    // still granted by A3
    CHECK(db.revoke("A3", "A4", "R", Privilege::UPDATE));
    CHECK(!db.holds("A4", "R", Privilege::UPDATE));   // totally loses it

    // Cascading through the grant graph with two paths A1->A2->A4 and A1->A3->A4.
    CHECK(db.grant("A2", "A4", "R", Privilege::UPDATE, true));
    CHECK(db.grant("A3", "A4", "R", Privilege::UPDATE, true));
    CHECK(db.grant("A4", "B", "R", Privilege::UPDATE));
    CHECK(db.revoke("A1", "A2", "R", Privilege::UPDATE));
    CHECK(!db.holds("A2", "R", Privilege::UPDATE));
    CHECK(db.holds("A4", "R", Privilege::UPDATE));    // reachable via A3
    CHECK(db.hasGrantOption("A4", "R", Privilege::UPDATE));
    CHECK(db.holds("B", "R", Privilege::UPDATE));
    CHECK(db.revoke("A1", "A3", "R", Privilege::UPDATE));
    CHECK(!db.holds("A3", "R", Privilege::UPDATE));
    CHECK(!db.holds("A4", "R", Privilege::UPDATE));
    CHECK(!db.holds("B", "R", Privilege::UPDATE));
    CHECK_EQ(db.grantGraph().size(), std::size_t{0});

    // A cycle A2 <-> A3 is not a path from the owner: both lose the privilege.
    CHECK(db.grant("A1", "A2", "R", Privilege::SELECT, true));
    CHECK(db.grant("A2", "A3", "R", Privilege::SELECT, true));
    CHECK(db.grant("A3", "A2", "R", Privilege::SELECT, true));
    CHECK(db.revoke("A1", "A2", "R", Privilege::SELECT));
    CHECK(!db.holds("A2", "R", Privilege::SELECT));
    CHECK(!db.holds("A3", "R", Privilege::SELECT));
}

// Section 30.2.6 (pp. 1133-1134): horizontal and vertical propagation limits.
static void testPropagationLimits() {
    const int U = DiscretionaryAccessControl::kUnlimited;
    DiscretionaryAccessControl db;
    for (const char* a : {"A1", "A2", "A3", "A4", "A5"}) db.createAccount(a);
    db.grantAccountPrivilege("DBA", "CREATETAB", "A1");
    CHECK(db.createTable("A1", "EMPLOYEE", {"Name", "Salary"}));
    // A1 grants SELECT to A2 with horizontal propagation 1 and vertical propagation 2.
    CHECK(db.grant("A1", "A2", "EMPLOYEE", Privilege::SELECT, true, {}, 1, 2));
    CHECK(!db.grant("A2", "A3", "EMPLOYEE", Privilege::SELECT, true, {}, 1, 2));   // must reduce vertical
    CHECK(!db.grant("A2", "A3", "EMPLOYEE", Privilege::SELECT, true, {}, U, U));   // unlimited not allowed
    CHECK(!db.grant("A2", "A3", "EMPLOYEE", Privilege::SELECT, true, {}, 2, 1));   // horizontal must be <= 1
    CHECK(db.grant("A2", "A3", "EMPLOYEE", Privilege::SELECT, true, {}, 1, 1));
    CHECK(!db.grant("A2", "A4", "EMPLOYEE", Privilege::SELECT));                   // at most 1 other account
    CHECK(!db.grant("A3", "A4", "EMPLOYEE", Privilege::SELECT, true, {}, 1, 1));   // vertical 1 -> only 0
    CHECK(db.grant("A3", "A4", "EMPLOYEE", Privilege::SELECT));                    // vertical 0 (no GRANT OPTION)
    CHECK(db.holds("A4", "EMPLOYEE", Privilege::SELECT));
    CHECK(!db.hasGrantOption("A4", "EMPLOYEE", Privilege::SELECT));
    CHECK(!db.grant("A4", "A5", "EMPLOYEE", Privilege::SELECT));
    CHECK(!db.grant("A3", "A5", "EMPLOYEE", Privilege::SELECT));                   // A3's horizontal 1 used
    // Vertical propagation 0 is equivalent to no GRANT OPTION.
    CHECK(db.grant("A1", "A5", "EMPLOYEE", Privilege::SELECT, true, {}, U, 0));
    CHECK(db.holds("A5", "EMPLOYEE", Privilege::SELECT));
    CHECK(!db.hasGrantOption("A5", "EMPLOYEE", Privilege::SELECT));
}

// Section 30.3 (pp. 1134-1135): Bell-LaPadula properties for all class pairs.
static void testBellLaPadula() {
    const SecurityClass all[] = {SecurityClass::U, SecurityClass::C, SecurityClass::S, SecurityClass::TS};
    for (SecurityClass s : all)
        for (SecurityClass o : all) {
            const bool sGeO = static_cast<int>(s) >= static_cast<int>(o);
            const bool sLeO = static_cast<int>(s) <= static_cast<int>(o);
            CHECK_EQ(BellLaPadula::simpleSecurityProperty(s, o), sGeO);
            CHECK_EQ(BellLaPadula::starProperty(s, o), sLeO);
        }
    CHECK(dbbook::security::dominates(SecurityClass::TS, SecurityClass::S));
    CHECK(dbbook::security::dominates(SecurityClass::S, SecurityClass::C));
    CHECK(dbbook::security::dominates(SecurityClass::C, SecurityClass::U));
    CHECK(!dbbook::security::dominates(SecurityClass::U, SecurityClass::C));

    BellLaPadula blp;
    blp.setClearance("tsUser", SecurityClass::TS);
    blp.setClearance("uUser", SecurityClass::U);
    blp.setClassification("tsObject", SecurityClass::TS);
    blp.setClassification("uObject", SecurityClass::U);
    CHECK(blp.mayRead("tsUser", "tsObject"));
    CHECK(blp.mayRead("tsUser", "uObject"));
    CHECK(!blp.mayRead("uUser", "tsObject"));       // no read up
    CHECK(!blp.mayWrite("tsUser", "uObject"));      // no write down (copy TS into a U object, p. 1135)
    CHECK(blp.mayWrite("uUser", "tsObject"));
    CHECK(!blp.mayRead("nobody", "uObject"));
}

// Section 30.3 (pp. 1135-1137): Figure 30.2.
static void testMultilevelRelation() {
    using SC = SecurityClass;
    MultilevelRelation emp("EMPLOYEE", {"Name", "Salary", "JobPerformance"}, {"Name"});
    // (a) the original EMPLOYEE tuples.
    CHECK(emp.insert({classified("Smith", SC::U), classified("40000", SC::C), classified("Fair", SC::S)}));
    CHECK(emp.insert({classified("Brown", SC::C), classified("80000", SC::S), classified("Good", SC::C)}));
    const std::vector<std::string> a = {"Smith U, 40000 C, Fair S, TC S", "Brown C, 80000 S, Good C, TC S"};
    CHECK(emp.formatAll(emp.storedTuples()) == a);
    // Entity integrity: key not null; other attributes classified >= the key.
    CHECK(!emp.insert({nullAt(SC::U), classified("1", SC::U), classified("x", SC::U)}));
    CHECK(!emp.insert({classified("Jones", SC::C), classified("1", SC::U), classified("x", SC::C)}));
    CHECK_EQ(emp.storedTuples().size(), std::size_t{2});

    // A user with clearance S (or TS) sees Figure 30.2(a).
    CHECK(emp.formatAll(emp.filter(SC::S)) == a);
    CHECK(emp.formatAll(emp.filter(SC::TS)) == a);
    // (b) after filtering for classification C users.
    const std::vector<std::string> b = {"Smith U, 40000 C, NULL C, TC C", "Brown C, NULL C, Good C, TC C"};
    CHECK(emp.formatAll(emp.filter(SC::C)) == b);
    // (c) after filtering for classification U users.
    const auto c = emp.formatAll(emp.filter(SC::U));
    CHECK_EQ(c.size(), std::size_t{1});
    if (!c.empty()) CHECK_EQ(c[0], S("Smith U, NULL U, NULL U, TC U"));

    // UPDATE EMPLOYEE SET Job_performance = 'Excellent' WHERE Name = 'Smith';  by a C user.
    CHECK_EQ(emp.update(SC::C, {"Smith"}, "JobPerformance", "Excellent"), std::size_t{1});
    // (d) polyinstantiation of the Smith tuple.
    const std::vector<std::string> d = {"Smith U, 40000 C, Fair S, TC S", "Smith U, 40000 C, Excellent C, TC C",
                                        "Brown C, 80000 S, Good C, TC S"};
    CHECK(emp.formatAll(emp.storedTuples()) == d);
    CHECK(emp.formatAll(emp.filter(SC::S)) == d);
    const std::vector<std::string> cAfter = {"Smith U, 40000 C, Excellent C, TC C", "Brown C, NULL C, Good C, TC C"};
    CHECK(emp.formatAll(emp.filter(SC::C)) == cAfter);
    const auto uAfter = emp.formatAll(emp.filter(SC::U));
    CHECK_EQ(uAfter.size(), std::size_t{1});
    if (!uAfter.empty()) CHECK_EQ(uAfter[0], S("Smith U, NULL U, NULL U, TC U"));

    // A second C-level update changes the C instance in place, not the S one.
    CHECK_EQ(emp.update(SC::C, {"Smith"}, "JobPerformance", "Good"), std::size_t{1});
    CHECK_EQ(emp.storedTuples().size(), std::size_t{3});
    CHECK_EQ(emp.format(emp.storedTuples()[0]), S("Smith U, 40000 C, Fair S, TC S"));
    CHECK_EQ(emp.format(emp.storedTuples()[1]), S("Smith U, 40000 C, Good C, TC C"));
    // A U user cannot even see Brown, so the update affects nothing.
    CHECK_EQ(emp.update(SC::U, {"Brown"}, "Salary", "1"), std::size_t{0});
}

// Section 30.3.2 (pp. 1137-1139): RBAC.
static void testRoleBasedAccessControl() {
    RoleBasedAccessControl rbac;
    for (const char* r : {"employee", "full_time", "intern", "employee_type1", "employee_type2"})
        CHECK(rbac.createRole(r));
    // GRANT ROLE full_time TO employee_type1;  GRANT ROLE intern TO employee_type2;
    CHECK(rbac.grantRole("full_time", "employee_type1"));
    CHECK(rbac.grantRole("intern", "employee_type2"));
    CHECK(rbac.grantRole("employee", "full_time"));
    CHECK(rbac.grantRole("employee", "intern"));
    CHECK(!rbac.grantRole("employee_type1", "employee"));   // would create a cycle
    CHECK_EQ(rbac.rolesBelow("employee_type1").size(), std::size_t{3});

    CHECK(rbac.grantPermission("employee", "SELECT ON DEPARTMENT"));
    CHECK(rbac.grantPermission("full_time", "SELECT ON EMPLOYEE"));
    CHECK(rbac.assignUser("alice", "employee_type1"));
    CHECK(rbac.assignUser("bob", "employee_type2"));
    CHECK(rbac.userHasPermission("alice", "SELECT ON EMPLOYEE"));
    CHECK(!rbac.userHasPermission("bob", "SELECT ON EMPLOYEE"));

    const int sa = rbac.createSession("alice");
    const int sb = rbac.createSession("bob");
    CHECK(!rbac.checkAccess(sa, "SELECT ON EMPLOYEE"));   // no active role yet
    CHECK(rbac.activateRole(sa, "employee_type1"));
    CHECK(rbac.checkAccess(sa, "SELECT ON EMPLOYEE"));    // inherited from full_time
    CHECK(rbac.checkAccess(sa, "SELECT ON DEPARTMENT"));  // inherited from employee
    CHECK(!rbac.activateRole(sb, "full_time"));           // not authorized
    CHECK(rbac.activateRole(sb, "employee_type2"));
    CHECK(rbac.checkAccess(sb, "SELECT ON DEPARTMENT"));
    CHECK(!rbac.checkAccess(sb, "SELECT ON EMPLOYEE"));

    // Separation of duties, authorization time (static) exclusion.
    CHECK(rbac.createRole("purchasing_agent"));
    CHECK(rbac.createRole("accounts_payable_clerk"));
    CHECK(rbac.createRole("senior_buyer"));
    CHECK(rbac.grantPermission("purchasing_agent", "INSERT ON PURCHASE_ORDER"));
    CHECK(rbac.grantPermission("accounts_payable_clerk", "UPDATE ON PAYMENT"));
    CHECK(rbac.addStaticMutualExclusion("purchasing_agent", "accounts_payable_clerk"));
    CHECK(rbac.assignUser("carol", "purchasing_agent"));
    CHECK(!rbac.assignUser("carol", "accounts_payable_clerk"));   // rejected
    CHECK(!rbac.userHasPermission("carol", "UPDATE ON PAYMENT"));
    CHECK(rbac.grantRole("purchasing_agent", "senior_buyer"));
    CHECK(rbac.grantRole("accounts_payable_clerk", "senior_buyer"));
    CHECK(!rbac.assignUser("dave", "senior_buyer"));   // would hold both through the hierarchy

    // Runtime (dynamic) exclusion.
    CHECK(rbac.createRole("teller"));
    CHECK(rbac.createRole("auditor"));
    CHECK(rbac.addDynamicMutualExclusion("teller", "auditor"));
    CHECK(rbac.assignUser("erin", "teller"));
    CHECK(rbac.assignUser("erin", "auditor"));   // both authorized
    const int se = rbac.createSession("erin");
    CHECK(rbac.activateRole(se, "teller"));
    CHECK(!rbac.activateRole(se, "auditor"));     // not at the same time
    CHECK(rbac.deactivateRole(se, "teller"));
    CHECK(rbac.activateRole(se, "auditor"));

    // DESTROY ROLE full_time: alice loses the privileges it carried.
    CHECK(rbac.destroyRole("full_time"));
    CHECK(!rbac.checkAccess(sa, "SELECT ON EMPLOYEE"));
    CHECK(!rbac.checkAccess(sa, "SELECT ON DEPARTMENT"));   // employee was reached through full_time
}

// Sections 30.3.3 (pp. 1139-1140) and 30.10 (pp. 1155-1158), Figures 30.4 and 30.5.
static void testRowLevelPolicy() {
    const int U = 10, C = 20, Sv = 30, HS = 40;
    RowLevelPolicy pol("EMP");
    pol.setGroupParent("WR_SAL", "WR");
    CHECK(pol.groupIncludes("WR", "WR_SAL"));
    CHECK(!pol.groupIncludes("WR_SAL", "WR"));
    // Rows 1-4 of Figure 30.5.
    pol.insertLabeledRow({{"Row", "1"}, {"Region", "WR"}}, SecurityLabel{Sv, {"CHEM", "FIN"}, {"WR"}});
    pol.insertLabeledRow({{"Row", "2"}, {"Region", "WR_SAL"}}, SecurityLabel{HS, {"FIN"}, {"WR_SAL"}});
    pol.insertLabeledRow({{"Row", "3"}, {"Region", "HQ"}}, SecurityLabel{U, {"FIN"}, {}});
    pol.insertLabeledRow({{"Row", "4"}, {"Region", "WR_SAL"}}, SecurityLabel{C, {"FIN"}, {"WR_SAL"}});
    pol.setUserLabel("user1", SecurityLabel{HS, {"FIN"}, {"WR"}}, U);
    pol.setUserLabel("user2", SecurityLabel{Sv, {"FIN"}, {"WR_SAL"}}, U);
    pol.grantPrivilege("user1", Privilege::SELECT);
    pol.grantPrivilege("user2", Privilege::SELECT);

    const std::vector<std::size_t> rows234 = {1, 2, 3}, rows34 = {2, 3};
    auto r1 = pol.select("user1");
    CHECK(r1.has_value() && *r1 == rows234);   // user 1: rows 2, 3, 4
    auto r2 = pol.select("user2");
    CHECK(r2.has_value() && *r2 == rows34);    // user 2: rows 3, 4
    CHECK(!pol.select("user3").has_value());   // DAC check first (Figure 30.4)
    // "if the user has a sensitivity of 20, then the user can view all rows having a
    // security level of 20 or lower" (p. 1140)
    CHECK(pol.labelPermitsAccess(SecurityLabel{20, {}, {}}, SecurityLabel{20, {}, {}}));
    CHECK(pol.labelPermitsAccess(SecurityLabel{20, {}, {}}, SecurityLabel{10, {}, {}}));
    CHECK(!pol.labelPermitsAccess(SecurityLabel{20, {}, {}}, SecurityLabel{30, {}, {}}));

    // Session label lowered to C: user2 now only sees rows up to level 20.
    CHECK(pol.setSessionLevel("user2", C));
    CHECK(!pol.setSessionLevel("user2", HS));
    auto r2c = pol.select("user2");
    CHECK(r2c.has_value() && *r2c == rows34);
    CHECK(pol.setSessionLevel("user2", U));
    const std::vector<std::size_t> row3 = {2};
    auto r2u = pol.select("user2");
    CHECK(r2u.has_value() && *r2u == row3);
    CHECK(pol.setSessionLevel("user2", Sv));

    // Rows inserted by a user: default label = session label; chosen level in [min, session].
    CHECK(!pol.insertRow("user2", {{"Row", "5"}}).has_value());   // no INSERT privilege
    pol.grantPrivilege("user2", Privilege::INSERT);
    auto i5 = pol.insertRow("user2", {{"Row", "5"}, {"Region", "WR_SAL"}});
    CHECK(i5.has_value());
    if (i5) CHECK_EQ(pol.row(*i5).label.level, Sv);
    CHECK(!pol.insertRow("user2", {{"Row", "6"}}, HS).has_value());
    CHECK(!pol.insertRow("user2", {{"Row", "6"}}, 5).has_value());
    auto i6 = pol.insertRow("user2", {{"Row", "6"}, {"Region", "HQ"}}, U);
    CHECK(i6.has_value());
    if (i6) CHECK_EQ(pol.row(*i6).label.level, U);

    // VPD: the policy function's predicate is appended to the user's statement.
    pol.addPolicy([](const std::string& user) -> std::optional<RowLevelPolicy::Predicate> {
        if (user == "user2") return RowLevelPolicy::Predicate{"Region", "WR_SAL"};
        return std::nullopt;
    });
    CHECK_EQ(pol.rewrite("user2", "SELECT * FROM EMP;"), S("SELECT * FROM EMP WHERE Region = 'WR_SAL';"));
    CHECK_EQ(pol.rewrite("user2", "SELECT * FROM EMP WHERE Dno = 5"),
             S("SELECT * FROM EMP WHERE (Dno = 5) AND Region = 'WR_SAL'"));
    CHECK_EQ(pol.rewrite("user1", "SELECT * FROM EMP;"), S("SELECT * FROM EMP;"));
    const std::vector<std::size_t> row4and5 = {3, 4};
    auto rv = pol.select("user2");
    CHECK(rv.has_value() && *rv == row4and5);   // VPD predicate, then labels
}

// Section 30.4 (pp. 1143-1146): SQL injection.
static void testSqlInjection() {
    LoginQuery q;
    q.addUser("jake", "jakespasswd");
    q.addUser("mary", "maryspasswd");
    CHECK(q.loginConcatenated("jake", "jakespasswd"));
    CHECK(!q.loginConcatenated("jake", "guess"));
    CHECK_EQ(LoginQuery::buildConcatenatedQuery("jake", "jakespasswd"),
             S("SELECT * FROM users WHERE username = 'jake' and PASSWORD = 'jakespasswd';"));

    // The book's manipulated statement (p. 1143), with a guessed password.
    auto m = q.execute("SELECT * FROM users WHERE username = 'jake' and (PASSWORD = 'guess' or 'x' = 'x');");
    CHECK(m.ok);
    CHECK_EQ(m.rows.size(), std::size_t{1});
    if (!m.rows.empty()) CHECK_EQ(m.rows[0].username, S("jake"));

    // SQL manipulation through the password input.
    const std::string attack = "' or 'x' = 'x";
    CHECK_EQ(LoginQuery::buildConcatenatedQuery("jake", attack),
             S("SELECT * FROM users WHERE username = 'jake' and PASSWORD = '' or 'x' = 'x';"));
    CHECK(q.loginConcatenated("jake", attack));     // bypasses authentication
    CHECK(!q.loginParameterized("jake", attack));   // bind variables: fails
    CHECK(q.loginParameterized("jake", "jakespasswd"));
    CHECK(!q.loginParameterized("jake", "guess"));
    CHECK(!q.loginFiltered("jake", attack));        // ' -> '' filtering: fails
    CHECK(q.loginFiltered("jake", "jakespasswd"));
    CHECK_EQ(LoginQuery::escapeQuotes("O'Brien"), S("O''Brien"));
    CHECK(!q.executePrepared(LoginQuery::kParameterizedQuery, {"jake"}).ok);   // unbound parameter

    // Code injection: an additional statement appended to the query.
    const std::string inject = "x'; DELETE FROM users; --";
    CHECK(!q.loginParameterized("jake", inject));
    CHECK_EQ(q.userCount(), std::size_t{2});
    CHECK(!q.loginFiltered("jake", inject));
    CHECK_EQ(q.userCount(), std::size_t{2});
    auto r = q.execute(LoginQuery::buildConcatenatedQuery("jake", inject));
    CHECK(r.ok);
    CHECK_EQ(r.statementsExecuted, std::size_t{2});
    CHECK_EQ(r.rowsDeleted, std::size_t{2});
    CHECK_EQ(q.userCount(), std::size_t{0});

    // Function call injection (p. 1144) and function security (p. 1146).
    const std::string fi = "' || UTL_HTTP.REQUEST ('http://129.107.2.1/') || '";
    const std::string fq = LoginQuery::buildTranslateQuery(fi);
    CHECK_EQ(fq, S("SELECT TRANSLATE ('' || UTL_HTTP.REQUEST ('http://129.107.2.1/') || '', '98765432', '9876') "
                   "FROM dual;"));
    const auto calls = LoginQuery::functionCalls(fq);
    CHECK_EQ(calls.size(), std::size_t{2});
    if (calls.size() == 2) CHECK_EQ(calls[1], S("UTL_HTTP.REQUEST"));
    CHECK(!LoginQuery::functionSecurityAllows(fq, {"TRANSLATE"}));
    CHECK(LoginQuery::functionSecurityAllows(LoginQuery::buildTranslateQuery("user input"), {"TRANSLATE"}));
    CHECK(LoginQuery::functionSecurityAllows(LoginQuery::buildTranslateQuery(LoginQuery::escapeQuotes(fi)),
                                             {"TRANSLATE"}));
}

static StatisticalDatabase makePersons() {
    StatisticalDatabase db;
    auto add = [&db](const char* name, const char* degree, const char* sex, const char* city, double income) {
        Person p;
        p.name = name;
        p.ssn = std::string("ssn-") + name;
        p.income = income;
        p.address = "street";
        p.city = city;
        p.state = "Texas";
        p.zip = "77000";
        p.sex = sex;
        p.lastDegree = degree;
        db.insert(p);
    };
    add("Jane Smith", "Ph.D.", "F", "Bellaire", 95000);
    add("John Doe", "Ph.D.", "M", "Bellaire", 70000);
    add("Alice Brown", "M.S.", "F", "Bellaire", 60000);
    add("Gus Blue", "B.S.", "M", "Bellaire", 40000);
    add("Carol White", "Ph.D.", "F", "Houston", 80000);
    add("Dana Green", "Ph.D.", "F", "Houston", 82000);
    add("Ed Black", "B.S.", "M", "Houston", 50000);
    add("Fay Gray", "M.S.", "F", "Houston", 65000);
    return db;
}

// Section 30.5 (pp. 1146-1147): statistical database security.
static void testStatisticalDatabase() {
    // (Last_degree='Ph.D.' AND Sex='F' AND City='Bellaire' AND State='Texas')
    const Condition jane =
        Condition().where("Last_degree", {"Ph.D."}).where("Sex", {"F"}).where("City", {"Bellaire"}).where("State", {"Texas"});
    const Condition bellaireWomen = Condition().where("Sex", {"F"}).where("City", {"Bellaire"});
    const Condition houston = Condition().where("City", {"Houston"});
    const Condition bellaire = Condition().where("City", {"Bellaire"});

    // Without controls the attack succeeds.
    StatisticalDatabase db = makePersons();
    CHECK(!db.retrieveIndividual("Jane Smith", "Income").allowed);
    auto q1 = db.query(Aggregate::COUNT, jane);
    CHECK(q1.allowed);
    CHECK_NEAR(q1.value, 1, 1e-9);
    auto q2 = db.query(Aggregate::AVG, jane);
    CHECK(q2.allowed);
    CHECK_NEAR(q2.value, 95000, 1e-9);   // Jane Smith's income disclosed
    // Population of 2: MIN / MAX give the possible range.
    CHECK_NEAR(db.query(Aggregate::COUNT, bellaireWomen).value, 2, 1e-9);
    CHECK_NEAR(db.query(Aggregate::MIN, bellaireWomen).value, 60000, 1e-9);
    CHECK_NEAR(db.query(Aggregate::MAX, bellaireWomen).value, 95000, 1e-9);
    // (Sex='F') AND (Last_degree='M.S.' OR Last_degree='Ph.D.')
    CHECK_NEAR(db.query(Aggregate::COUNT, Condition().where("Sex", {"F"}).where("Last_degree", {"M.S.", "Ph.D."})).value,
               5, 1e-9);
    CHECK_NEAR(db.query(Aggregate::SUM, houston).value, 277000, 1e-9);

    // Minimum query-set size threshold blocks the attack.
    StatisticalDatabase t = makePersons();
    t.setMinimumQuerySetSize(3);
    CHECK(!t.query(Aggregate::COUNT, jane).allowed);
    CHECK(!t.query(Aggregate::AVG, jane).allowed);
    CHECK(!t.query(Aggregate::MAX, bellaireWomen).allowed);
    auto h = t.query(Aggregate::AVG, houston);
    CHECK(h.allowed);
    CHECK_NEAR(h.value, 69250, 1e-9);

    // Overlap control: repeated queries on the same population are refused.
    StatisticalDatabase o = makePersons();
    o.setMaximumOverlap(std::size_t{0});
    CHECK(o.query(Aggregate::COUNT, jane).allowed);
    CHECK(!o.query(Aggregate::AVG, jane).allowed);    // second query on {Jane}: blocked
    CHECK(o.query(Aggregate::AVG, houston).allowed);  // disjoint population still answered
    CHECK(!o.query(Aggregate::COUNT, Condition().where("Sex", {"F"})).allowed);

    // Noise: results are slightly inaccurate.
    StatisticalDatabase n = makePersons();
    n.setNoise(1000, 42);
    auto noisy = n.query(Aggregate::AVG, jane);
    CHECK(noisy.allowed);
    CHECK(std::fabs(noisy.value - 95000) <= 1000);
    CHECK(noisy.value != 95000);

    // Partitioning by City (groups of at least 2): only complete groups.
    StatisticalDatabase p = makePersons();
    p.setPartitioning({"City"}, 2);
    CHECK(!p.query(Aggregate::AVG, jane).allowed);
    CHECK(!p.query(Aggregate::AVG, bellaireWomen).allowed);
    auto b = p.query(Aggregate::AVG, bellaire);
    CHECK(b.allowed);
    CHECK_NEAR(b.value, 66250, 1e-9);
}

// Section 30.6 (pp. 1147-1148): flow control.
static void testFlowControl() {
    const SecurityClass all[] = {SecurityClass::U, SecurityClass::C, SecurityClass::S, SecurityClass::TS};
    for (SecurityClass from : all)
        for (SecurityClass to : all)
            CHECK_EQ(FlowControl::flowPermitted(from, to), static_cast<int>(to) >= static_cast<int>(from));
    CHECK(FlowControl::confidentialPolicyPermits(false, false));
    CHECK(FlowControl::confidentialPolicyPermits(false, true));
    CHECK(FlowControl::confidentialPolicyPermits(true, true));
    CHECK(!FlowControl::confidentialPolicyPermits(true, false));   // C -> N forbidden
    // A secret program reads U and C (and S), writes S or TS.
    CHECK(FlowControl::programMayRead(SecurityClass::S, SecurityClass::U));
    CHECK(FlowControl::programMayRead(SecurityClass::S, SecurityClass::C));
    CHECK(!FlowControl::programMayRead(SecurityClass::S, SecurityClass::TS));
    CHECK(FlowControl::programMayWrite(SecurityClass::S, SecurityClass::S));
    CHECK(FlowControl::programMayWrite(SecurityClass::S, SecurityClass::TS));
    CHECK(!FlowControl::programMayWrite(SecurityClass::S, SecurityClass::C));

    FlowControl f;
    f.classify("X1", SecurityClass::U);
    f.classify("X2", SecurityClass::S);
    f.classify("Yc", SecurityClass::C);
    f.classify("Ys", SecurityClass::S);
    CHECK(!f.explicitFlowPermitted("Yc", {"X1", "X2"}));   // Y := f(X1, X2)
    CHECK(f.explicitFlowPermitted("Ys", {"X1", "X2"}));
    CHECK(f.explicitFlowPermitted("Yc", {"X1"}));
    CHECK(!f.implicitFlowPermitted("Yc", {"X2"}, {"X1"}));  // if f(X2) then Y := f(X1)
    CHECK(f.implicitFlowPermitted("Ys", {"X2"}, {"X1"}));
}

// Section 30.7 (pp. 1149-1153): toy RSA, signatures, certificates.
static void testToyRSA() {
    // The book gives no numbers; classic textbook values a = 61, b = 53, e = 17.
    ToyRSA rsa(61, 53, 17);
    CHECK_EQ(rsa.n(), std::uint64_t{3233});
    CHECK_EQ(rsa.phi(), std::uint64_t{3120});
    CHECK_EQ(rsa.d(), std::uint64_t{2753});
    CHECK_EQ((rsa.d() * rsa.e()) % rsa.phi(), std::uint64_t{1});
    CHECK_EQ(rsa.encrypt(65), std::uint64_t{2790});
    CHECK_EQ(rsa.decrypt(2790), std::uint64_t{65});
    bool roundTrip = true;
    for (std::uint64_t p = 0; p < rsa.n(); ++p)
        if (rsa.decrypt(rsa.encrypt(p)) != p) roundTrip = false;
    CHECK(roundTrip);

    // Digital signatures: sign with the private key, verify with the public key.
    const std::uint64_t sig = rsa.sign(65);
    CHECK(rsa.verify(65, sig));
    CHECK(ToyRSA::verifyWith(65, sig, rsa.e(), rsa.n()));
    CHECK(!rsa.verify(66, sig));
    CHECK(!rsa.verify(65, (sig + 1) % rsa.n()));
    const std::uint64_t ms = rsa.signMessage("transfer 100", "2024-01-01T10:00");
    CHECK(rsa.verifyMessage("transfer 100", "2024-01-01T10:00", ms));
    CHECK(!rsa.verifyMessage("transfer 900", "2024-01-01T10:00", ms));
    CHECK(!rsa.verifyMessage("transfer 100", "2024-01-02T10:00", ms));

    // Digital certificate signed by a CA.
    ToyRSA ca(89, 97, 5);
    auto cert = ca.issueCertificate("CN=Jake, O=Example", rsa.n(), rsa.e(), "2024-01-01", "2024-01-01",
                                    "2025-01-01", "CN=Example CA");
    CHECK(ToyRSA::verifyCertificate(cert, ca.e(), ca.n()));
    auto forged = cert;
    forged.validTo = "2099-01-01";
    CHECK(!ToyRSA::verifyCertificate(forged, ca.e(), ca.n()));

    // Invalid parameters.
    bool threw = false;
    try {
        ToyRSA bad(61, 53, 15);   // gcd(15, 3120) != 1
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    threw = false;
    try {
        ToyRSA bad(60, 53, 17);   // 60 is not prime
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    // 64-bit modular arithmetic without __int128.
    const std::uint64_t m = 0xFFFFFFFFFFFFFFFFULL;
    CHECK_EQ(ToyRSA::mulmod(m - 1, m - 1, m), std::uint64_t{1});
    const std::uint64_t p61 = 2305843009213693951ULL;   // 2^61 - 1 is prime
    CHECK_EQ(ToyRSA::powmod(3, p61 - 1, p61), std::uint64_t{1});
    CHECK_EQ(ToyRSA::powmod(123456789, 1000000006, 1000000007), std::uint64_t{1});
    CHECK_EQ(ToyRSA::modInverse(17, 3120), std::uint64_t{2753});
}

int main() {
    testGrantRevokeExample();
    testTwoGrantPaths();
    testPropagationLimits();
    testBellLaPadula();
    testMultilevelRelation();
    testRoleBasedAccessControl();
    testRowLevelPolicy();
    testSqlInjection();
    testStatisticalDatabase();
    testFlowControl();
    testToyRSA();
    return testing::summary("database_security");
}
