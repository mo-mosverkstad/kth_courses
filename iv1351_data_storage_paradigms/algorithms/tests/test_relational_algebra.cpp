// Tests for relational_algebra.cpp. Uses the COMPANY database state of
// Figure 5.6 (Elmasri & Navathe, 7th ed., p. 162) and reproduces the in-text
// examples and the queries Q1-Q7 of Chapter 8, citing printed pages. Where the
// book prints no result table (Section 8.5), the expected tuples are the ones
// the query yields on Figure 5.6.
#include "../relational_algebra.cpp"

#include "testing.cpp"

#include <functional>

using namespace dbbook::ra;

// ---- small builders -------------------------------------------------------
static Condition eqC(const std::string& a, Value v) { return Condition::attrConst(a, CompOp::Eq, std::move(v)); }
static Condition gtC(const std::string& a, Value v) { return Condition::attrConst(a, CompOp::Gt, std::move(v)); }
static Condition eqA(const std::string& a, const std::string& b) { return Condition::attrAttr(a, CompOp::Eq, b); }

static Formula RNG(const std::string& rel, const std::string& v) { return Formula::range(rel, v); }
static Formula AC(const std::string& v, const std::string& a, CompOp op, Value c) {
    return Formula::attrConst(v, a, op, std::move(c));
}
static Formula EQ(const std::string& v1, const std::string& a1, const std::string& v2, const std::string& a2) {
    return Formula::attrAttr(v1, a1, CompOp::Eq, v2, a2);
}

static bool throwsInvalid(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::invalid_argument&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

// ---- Figure 5.6 (p. 162): one possible COMPANY database state -------------
static Database company() {
    const Value NUL = Value::null();
    Database db;
    db.add(Relation("EMPLOYEE",
                    {"Fname", "Minit", "Lname", "Ssn", "Bdate", "Address", "Sex", "Salary", "Super_ssn", "Dno"},
                    {
                        {"John", "B", "Smith", "123456789", "1965-01-09", "731 Fondren, Houston, TX", "M", 30000, "333445555", 5},
                        {"Franklin", "T", "Wong", "333445555", "1955-12-08", "638 Voss, Houston, TX", "M", 40000, "888665555", 5},
                        {"Alicia", "J", "Zelaya", "999887777", "1968-01-19", "3321 Castle, Spring, TX", "F", 25000, "987654321", 4},
                        {"Jennifer", "S", "Wallace", "987654321", "1941-06-20", "291 Berry, Bellaire, TX", "F", 43000, "888665555", 4},
                        {"Ramesh", "K", "Narayan", "666884444", "1962-09-15", "975 Fire Oak, Humble, TX", "M", 38000, "333445555", 5},
                        {"Joyce", "A", "English", "453453453", "1972-07-31", "5631 Rice, Houston, TX", "F", 25000, "333445555", 5},
                        {"Ahmad", "V", "Jabbar", "987987987", "1969-03-29", "980 Dallas, Houston, TX", "M", 25000, "987654321", 4},
                        {"James", "E", "Borg", "888665555", "1937-11-10", "450 Stone, Houston, TX", "M", 55000, NUL, 1},
                    }));
    db.add(Relation("DEPARTMENT", {"Dname", "Dnumber", "Mgr_ssn", "Mgr_start_date"},
                    {
                        {"Research", 5, "333445555", "1988-05-22"},
                        {"Administration", 4, "987654321", "1995-01-01"},
                        {"Headquarters", 1, "888665555", "1981-06-19"},
                    }));
    db.add(Relation("DEPT_LOCATIONS", {"Dnumber", "Dlocation"},
                    {{1, "Houston"}, {4, "Stafford"}, {5, "Bellaire"}, {5, "Sugarland"}, {5, "Houston"}}));
    db.add(Relation("WORKS_ON", {"Essn", "Pno", "Hours"},
                    {
                        {"123456789", 1, 32.5}, {"123456789", 2, 7.5},  {"666884444", 3, 40.0},
                        {"453453453", 1, 20.0}, {"453453453", 2, 20.0}, {"333445555", 2, 10.0},
                        {"333445555", 3, 10.0}, {"333445555", 10, 10.0}, {"333445555", 20, 10.0},
                        {"999887777", 30, 30.0}, {"999887777", 10, 10.0}, {"987987987", 10, 35.0},
                        {"987987987", 30, 5.0}, {"987654321", 30, 20.0}, {"987654321", 20, 15.0},
                        {"888665555", 20, NUL},
                    }));
    db.add(Relation("PROJECT", {"Pname", "Pnumber", "Plocation", "Dnum"},
                    {
                        {"ProductX", 1, "Bellaire", 5},
                        {"ProductY", 2, "Sugarland", 5},
                        {"ProductZ", 3, "Houston", 5},
                        {"Computerization", 10, "Stafford", 4},
                        {"Reorganization", 20, "Houston", 1},
                        {"Newbenefits", 30, "Stafford", 4},
                    }));
    db.add(Relation("DEPENDENT", {"Essn", "Dependent_name", "Sex", "Bdate", "Relationship"},
                    {
                        {"333445555", "Alice", "F", "1986-04-05", "Daughter"},
                        {"333445555", "Theodore", "M", "1983-10-25", "Son"},
                        {"333445555", "Joy", "F", "1958-05-03", "Spouse"},
                        {"987654321", "Abner", "M", "1942-02-28", "Spouse"},
                        {"123456789", "Michael", "M", "1988-01-04", "Son"},
                        {"123456789", "Alice", "F", "1988-12-30", "Daughter"},
                        {"123456789", "Elizabeth", "F", "1967-05-05", "Spouse"},
                    }));
    return db;
}

int main() {
    Database db = company();
    const Relation EMPLOYEE = db.get("EMPLOYEE");
    const Relation DEPARTMENT = db.get("DEPARTMENT");
    const Relation DEPT_LOCATIONS = db.get("DEPT_LOCATIONS");
    const Relation WORKS_ON = db.get("WORKS_ON");
    const Relation PROJECT = db.get("PROJECT");
    const Relation DEPENDENT = db.get("DEPENDENT");

    // =====================================================================
    // Data model basics (Ch. 5): the Figure 5.6 state, set semantics, NULL.
    // =====================================================================
    {
        CHECK_EQ(EMPLOYEE.size(), 8u);
        CHECK_EQ(EMPLOYEE.degree(), 10u);
        CHECK_EQ(DEPARTMENT.size(), 3u);
        CHECK_EQ(DEPT_LOCATIONS.size(), 5u);
        CHECK_EQ(WORKS_ON.size(), 16u);
        CHECK_EQ(PROJECT.size(), 6u);
        CHECK_EQ(DEPENDENT.size(), 7u);
        Relation r("R", {"A"});
        CHECK(r.insert(Tuple{1}));
        CHECK(!r.insert(Tuple{1}));  // a relation is a set: no duplicate tuples (p. 154)
        CHECK_EQ(r.size(), 1u);
        CHECK(throwsInvalid([&] { r.insert(Tuple{1, 2}); }));
        CHECK(throwsInvalid([] {
            Relation bad("B", {"A", "A"});
            (void)bad;
        }));
        CHECK(!Value::null().satisfies(CompOp::Eq, Value::null()));  // NULL = NULL is not TRUE (p. 156)
        CHECK(Value(5).satisfies(CompOp::Eq, Value(5.0)));
        CHECK(Value("Smith").satisfies(CompOp::Lt, Value("Wong")));
        CHECK(!Value("5").satisfies(CompOp::Eq, Value(5)));
        CHECK_EQ(Value::null().toString(), "NULL");
        CHECK_EQ(Value(32.5).toString(), "32.5");
        CHECK_EQ(EMPLOYEE.schemaString(),
                 "EMPLOYEE(Fname, Minit, Lname, Ssn, Bdate, Address, Sex, Salary, Super_ssn, Dno)");
        CHECK(DEPARTMENT.toTable().find("Mgr_start_date") != std::string::npos);
    }

    // =====================================================================
    // Section 8.1.1 SELECT (pp. 241-243), Figure 8.1(a) (p. 242)
    // =====================================================================
    {
        const Condition c = (eqC("Dno", 4) && gtC("Salary", 25000)) || (eqC("Dno", 5) && gtC("Salary", 30000));
        CHECK_EQ(c.toString(), "((Dno = 4 AND Salary > 25000) OR (Dno = 5 AND Salary > 30000))");
        const Relation r = select(EMPLOYEE, c);
        CHECK_EQ(r.degree(), 10u);  // same attributes as R
        CHECK_EQ(project(r, {"Fname", "Lname"}).toString(),
                 "{<Franklin, Wong>, <Jennifer, Wallace>, <Ramesh, Narayan>}");
        CHECK_EQ(select(EMPLOYEE, eqC("Lname", "Wong")).toString(),
                 "{<Franklin, T, Wong, 333445555, 1955-12-08, 638 Voss, Houston, TX, M, 40000, 888665555, 5>}");
        CHECK_EQ(select(EMPLOYEE, eqC("Dno", 4)).size(), 3u);        // sigma_Dno=4 (p. 241)
        CHECK_EQ(select(EMPLOYEE, gtC("Salary", 30000)).size(), 4u);  // sigma_Salary>30000
        CHECK_EQ(select(EMPLOYEE, !eqC("Dno", 5)).size(), 4u);        // NOT
        CHECK(select(EMPLOYEE, c).size() <= EMPLOYEE.size());          // |sigma_c(R)| <= |R|
    }

    // =====================================================================
    // Section 8.1.2 PROJECT (pp. 243-244), Figure 8.1(b), 8.1(c) (p. 242)
    // =====================================================================
    {
        CHECK_EQ(project(EMPLOYEE, {"Lname", "Fname", "Salary"}).toString(),
                 "{<Borg, James, 55000>, <English, Joyce, 25000>, <Jabbar, Ahmad, 25000>, "
                 "<Narayan, Ramesh, 38000>, <Smith, John, 30000>, <Wallace, Jennifer, 43000>, "
                 "<Wong, Franklin, 40000>, <Zelaya, Alicia, 25000>}");
        // <'F', 25000> occurs twice in EMPLOYEE but once in the result (p. 244).
        const Relation sexSal = project(EMPLOYEE, {"Sex", "Salary"});
        CHECK_EQ(sexSal.toString(),
                 "{<F, 25000>, <F, 43000>, <M, 25000>, <M, 30000>, <M, 38000>, <M, 40000>, <M, 55000>}");
        CHECK_EQ(sexSal.size(), 7u);
        CHECK_EQ(sexSal.schemaString(), "EMPLOYEE(Sex, Salary)");
        CHECK_EQ(project(EMPLOYEE, {"Ssn"}).size(), EMPLOYEE.size());  // superkey keeps |R| (p. 244)
        CHECK(throwsInvalid([&] { project(EMPLOYEE, {"Nope"}); }));
    }

    // =====================================================================
    // Section 8.1.3 sequences, assignment and RENAME (pp. 245-246), Figure 8.2
    // =====================================================================
    {
        const std::string fig82a = "{<Franklin, Wong, 40000>, <John, Smith, 30000>, <Joyce, English, 25000>, "
                                   "<Ramesh, Narayan, 38000>}";
        // In-line expression pi_Fname,Lname,Salary(sigma_Dno=5(EMPLOYEE)).
        CHECK_EQ(project(select(EMPLOYEE, eqC("Dno", 5)), {"Fname", "Lname", "Salary"}).toString(), fig82a);
        // DEP5_EMPS <- sigma_Dno=5(EMPLOYEE); RESULT <- pi_Fname,Lname,Salary(DEP5_EMPS)
        Database q = db;
        q.assign("DEP5_EMPS", select(q.get("EMPLOYEE"), eqC("Dno", 5)));
        const Relation result = q.assign("RESULT", project(q.get("DEP5_EMPS"), {"Fname", "Lname", "Salary"}));
        CHECK_EQ(result.toString(), fig82a);
        CHECK_EQ(result.schemaString(), "RESULT(Fname, Lname, Salary)");
        // TEMP <- sigma_Dno=5(EMPLOYEE); R(First_name, Last_name, Salary) <- pi_...(TEMP)
        q.assign("TEMP", select(q.get("EMPLOYEE"), eqC("Dno", 5)));
        const Relation r = q.assign("R", {"First_name", "Last_name", "Salary"},
                                    project(q.get("TEMP"), {"Fname", "Lname", "Salary"}));
        CHECK_EQ(r.schemaString(), "R(First_name, Last_name, Salary)");
        CHECK_EQ(r.toString(), fig82a);
        CHECK_EQ(q.get("TEMP").size(), 4u);
        // The three forms of rho (p. 245).
        CHECK_EQ(renameRelation(DEPT_LOCATIONS, "DL").schemaString(), "DL(Dnumber, Dlocation)");
        CHECK_EQ(renameAttributes(DEPT_LOCATIONS, {"D", "L"}).schemaString(), "DEPT_LOCATIONS(D, L)");
        CHECK_EQ(rename(DEPT_LOCATIONS, "DL", {"D", "L"}).schemaString(), "DL(D, L)");
        CHECK_EQ(rename(DEPT_LOCATIONS, "DL", {"D", "L"}).toString(), DEPT_LOCATIONS.toString());
        CHECK(throwsInvalid([&] { renameAttributes(DEPT_LOCATIONS, {"OnlyOne"}); }));
    }

    // =====================================================================
    // Section 8.2.1 UNION / INTERSECTION / MINUS (pp. 246-249), Figures 8.3, 8.4
    // =====================================================================
    {
        // RESULT1 <- pi_Ssn(DEP5_EMPS); RESULT2(Ssn) <- pi_Super_ssn(DEP5_EMPS) (p. 247)
        const Relation dep5 = select(EMPLOYEE, eqC("Dno", 5));
        const Relation result1 = project(dep5, {"Ssn"});
        const Relation result2 = renameAttributes(project(dep5, {"Super_ssn"}), {"Ssn"});
        CHECK_EQ(result1.toString(), "{<123456789>, <333445555>, <453453453>, <666884444>}");
        CHECK_EQ(result2.toString(), "{<333445555>, <888665555>}");
        // Figure 8.3: 333445555 appears only once.
        CHECK_EQ(unionWith(result1, result2).toString(),
                 "{<123456789>, <333445555>, <453453453>, <666884444>, <888665555>}");

        // Figure 8.4 (p. 248): STUDENT and INSTRUCTOR are union compatible.
        const Relation STUDENT("STUDENT", {"Fn", "Ln"},
                               {{"Susan", "Yao"}, {"Ramesh", "Shah"}, {"Johnny", "Kohler"}, {"Barbara", "Jones"},
                                {"Amy", "Ford"}, {"Jimmy", "Wang"}, {"Ernest", "Gilbert"}});
        const Relation INSTRUCTOR("INSTRUCTOR", {"Fname", "Lname"},
                                  {{"John", "Smith"}, {"Ricardo", "Browne"}, {"Susan", "Yao"},
                                   {"Francis", "Johnson"}, {"Ramesh", "Shah"}});
        const Relation u = unionWith(STUDENT, INSTRUCTOR);
        CHECK_EQ(u.toString(),
                 "{<Amy, Ford>, <Barbara, Jones>, <Ernest, Gilbert>, <Francis, Johnson>, <Jimmy, Wang>, "
                 "<John, Smith>, <Johnny, Kohler>, <Ramesh, Shah>, <Ricardo, Browne>, <Susan, Yao>}");
        CHECK_EQ(u.schemaString(), "STUDENT(Fn, Ln)");  // names of the first relation (p. 248)
        CHECK_EQ(intersect(STUDENT, INSTRUCTOR).toString(), "{<Ramesh, Shah>, <Susan, Yao>}");
        CHECK_EQ(minus(STUDENT, INSTRUCTOR).toString(),
                 "{<Amy, Ford>, <Barbara, Jones>, <Ernest, Gilbert>, <Jimmy, Wang>, <Johnny, Kohler>}");
        CHECK_EQ(minus(INSTRUCTOR, STUDENT).toString(),
                 "{<Francis, Johnson>, <John, Smith>, <Ricardo, Browne>}");
        CHECK_EQ(minus(INSTRUCTOR, STUDENT).schemaString(), "INSTRUCTOR(Fname, Lname)");
        // Commutativity of U and n, non-commutativity of - (pp. 248-249).
        CHECK(unionWith(STUDENT, INSTRUCTOR).sameBody(unionWith(INSTRUCTOR, STUDENT)));
        CHECK(intersect(STUDENT, INSTRUCTOR).sameBody(intersect(INSTRUCTOR, STUDENT)));
        CHECK(!minus(STUDENT, INSTRUCTOR).sameBody(minus(INSTRUCTOR, STUDENT)));
        // Associativity with a third relation.
        const Relation T("T", {"A", "B"}, {{"Susan", "Yao"}, {"Zed", "Zulu"}});
        CHECK(unionWith(STUDENT, unionWith(INSTRUCTOR, T)).sameBody(unionWith(unionWith(STUDENT, INSTRUCTOR), T)));
        CHECK(intersect(intersect(STUDENT, INSTRUCTOR), T).sameBody(intersect(STUDENT, intersect(INSTRUCTOR, T))));
        CHECK_EQ(intersect(intersect(STUDENT, INSTRUCTOR), T).toString(), "{<Susan, Yao>}");
        // R n S = ((R U S) - (R - S)) - (S - R)   (p. 249)
        CHECK_EQ(minus(minus(unionWith(STUDENT, INSTRUCTOR), minus(STUDENT, INSTRUCTOR)), minus(INSTRUCTOR, STUDENT))
                     .toString(),
                 intersect(STUDENT, INSTRUCTOR).toString());
        // Complete set (p. 255): R n S == (R U S) - ((R - S) U (S - R)).
        CHECK(intersectViaCompleteSet(STUDENT, INSTRUCTOR) == intersect(STUDENT, INSTRUCTOR));
        CHECK(intersectViaCompleteSet(INSTRUCTOR, STUDENT) == intersect(INSTRUCTOR, STUDENT));
        CHECK(intersectViaCompleteSet(result1, result2) == intersect(result1, result2));
        CHECK_EQ(intersect(result1, result2).toString(), "{<333445555>}");

        // Union compatibility errors (p. 247).
        CHECK(throwsInvalid([&] { unionWith(EMPLOYEE, DEPARTMENT); }));                // degree 10 vs 4
        CHECK(throwsInvalid([&] { intersect(STUDENT, DEPT_LOCATIONS); }));             // dom(Fn) != dom(Dnumber)
        CHECK(throwsInvalid([&] { minus(project(EMPLOYEE, {"Ssn"}), project(EMPLOYEE, {"Salary"})); }));
        CHECK(throwsInvalid([&] { unionWith(project(EMPLOYEE, {"Salary"}), project(EMPLOYEE, {"Ssn"})); }));
        CHECK(throwsInvalid([&] { intersectViaCompleteSet(PROJECT, WORKS_ON); }));
    }

    // =====================================================================
    // Section 8.2.2 CARTESIAN PRODUCT (pp. 249-251), Figure 8.5 (p. 250)
    // =====================================================================
    {
        const Relation femaleEmps = select(EMPLOYEE, eqC("Sex", "F"));
        const Relation empNames = project(femaleEmps, {"Fname", "Lname", "Ssn"});
        const Relation empDependents = cartesianProduct(empNames, DEPENDENT);
        const Relation actual = select(empDependents, eqA("Ssn", "Essn"));
        const Relation result = project(actual, {"Fname", "Lname", "Dependent_name"});
        CHECK_EQ(femaleEmps.size(), 3u);
        CHECK_EQ(empNames.toString(),
                 "{<Alicia, Zelaya, 999887777>, <Jennifer, Wallace, 987654321>, <Joyce, English, 453453453>}");
        CHECK_EQ(empDependents.size(), 21u);  // 3 * 7
        CHECK_EQ(empDependents.degree(), 8u);  // 3 + 5
        CHECK_EQ(actual.size(), 1u);
        CHECK_EQ(result.toString(), "{<Jennifer, Wallace, Abner>}");
        // The same as one JOIN (p. 252): EMPNAMES |x|_Ssn=Essn DEPENDENT.
        CHECK(thetaJoin(empNames, DEPENDENT, eqA("Ssn", "Essn")) == actual);

        // Name clashes are qualified R.A (choice; Section 5.1.3, p. 157).
        CHECK_EQ(cartesianProduct(DEPARTMENT, DEPT_LOCATIONS).schemaString(),
                 "(Dname, DEPARTMENT.Dnumber, Mgr_ssn, Mgr_start_date, DEPT_LOCATIONS.Dnumber, Dlocation)");
        CHECK(throwsInvalid([&] { cartesianProduct(EMPLOYEE, EMPLOYEE); }));  // RENAME first
        // Property |R x S| = |R| * |S| and degree n + m, for every pair of COMPANY relations.
        const std::vector<Relation> all = {EMPLOYEE, DEPARTMENT, DEPT_LOCATIONS, WORKS_ON, PROJECT, DEPENDENT};
        for (std::size_t i = 0; i < all.size(); ++i)
            for (std::size_t j = 0; j < all.size(); ++j) {
                if (i == j) continue;
                const Relation p = cartesianProduct(all[i], all[j]);
                CHECK_EQ(p.size(), all[i].size() * all[j].size());
                CHECK_EQ(p.degree(), all[i].degree() + all[j].degree());
            }
        const Relation empty("EMPTY", {"X"});
        CHECK_EQ(cartesianProduct(EMPLOYEE, empty).size(), 0u);
    }

    // =====================================================================
    // Sections 8.3.1-8.3.2 JOIN, EQUIJOIN, NATURAL JOIN (pp. 251-255)
    // =====================================================================
    {
        // Figure 8.6 (p. 252): DEPT_MGR <- DEPARTMENT |x|_Mgr_ssn=Ssn EMPLOYEE
        const Relation deptMgr = thetaJoin(DEPARTMENT, EMPLOYEE, eqA("Mgr_ssn", "Ssn"));
        CHECK_EQ(deptMgr.degree(), 14u);
        CHECK_EQ(project(deptMgr, {"Dname", "Lname", "Fname"}).toString(),
                 "{<Administration, Wallace, Jennifer>, <Headquarters, Borg, James>, <Research, Wong, Franklin>}");
        // EQUIJOIN: Mgr_ssn and Ssn have identical values in every tuple (p. 253).
        const Relation eqj = equiJoin(DEPARTMENT, EMPLOYEE, {"Mgr_ssn"}, {"Ssn"});
        CHECK(eqj == deptMgr);
        bool identical = true;
        for (const Tuple& t : eqj.tuples()) identical = identical && t[eqj.indexOf("Mgr_ssn")] == t[eqj.indexOf("Ssn")];
        CHECK(identical);
        // Complete set (p. 255): R |x|_c S == sigma_c(R x S).
        CHECK(thetaJoinViaCompleteSet(DEPARTMENT, EMPLOYEE, eqA("Mgr_ssn", "Ssn")) == deptMgr);
        // A non-equality theta join: pairs of employees with Sal1 > Sal2.
        const Relation e1 = renameAttributes(project(EMPLOYEE, {"Ssn", "Salary"}), {"Ssn1", "Sal1"});
        const Relation e2 = rename(project(EMPLOYEE, {"Ssn", "Salary"}), "E2", {"Ssn2", "Sal2"});
        const Condition higher = Condition::attrAttr("Sal1", CompOp::Gt, "Sal2");
        CHECK_EQ(thetaJoin(e1, e2, higher).size(), 25u);
        CHECK(thetaJoinViaCompleteSet(e1, e2, higher) == thetaJoin(e1, e2, higher));
        // Tuples whose join attribute is NULL do not appear (p. 252): Borg's Super_ssn.
        const Relation sup = rename(project(EMPLOYEE, {"Ssn", "Fname"}), "S", {"S_ssn", "S_fname"});
        CHECK_EQ(thetaJoin(EMPLOYEE, sup, eqA("Super_ssn", "S_ssn")).size(), 7u);

        // Figure 8.7(a) (p. 254): PROJ_DEPT <- PROJECT * rho_(Dname, Dnum, Mgr_ssn, Mgr_start_date)(DEPARTMENT)
        const Relation dept = renameAttributes(DEPARTMENT, {"Dname", "Dnum", "Mgr_ssn", "Mgr_start_date"});
        const Relation projDept = naturalJoin(PROJECT, dept);
        CHECK_EQ(projDept.schemaString(), "(Pname, Pnumber, Plocation, Dnum, Dname, Mgr_ssn, Mgr_start_date)");
        CHECK_EQ(projDept.toString(),
                 "{<Computerization, 10, Stafford, 4, Administration, 987654321, 1995-01-01>, "
                 "<Newbenefits, 30, Stafford, 4, Administration, 987654321, 1995-01-01>, "
                 "<ProductX, 1, Bellaire, 5, Research, 333445555, 1988-05-22>, "
                 "<ProductY, 2, Sugarland, 5, Research, 333445555, 1988-05-22>, "
                 "<ProductZ, 3, Houston, 5, Research, 333445555, 1988-05-22>, "
                 "<Reorganization, 20, Houston, 1, Headquarters, 888665555, 1981-06-19>}");
        // Table 8.1 (p. 258): R1 *_(Dnum),(Dnumber) R2 gives the same relation.
        CHECK(naturalJoin(PROJECT, DEPARTMENT, {"Dnum"}, {"Dnumber"}) == projDept);
        CHECK(throwsInvalid([&] { naturalJoin(EMPLOYEE, DEPENDENT, {"Ssn"}, {"Essn"}); }));  // Sex, Bdate shared
        // Figure 8.7(b) (p. 254): DEPT_LOCS <- DEPARTMENT * DEPT_LOCATIONS
        const Relation deptLocs = naturalJoin(DEPARTMENT, DEPT_LOCATIONS);
        CHECK_EQ(deptLocs.schemaString(), "(Dname, Dnumber, Mgr_ssn, Mgr_start_date, Dlocation)");
        CHECK_EQ(deptLocs.toString(),
                 "{<Administration, 4, 987654321, 1995-01-01, Stafford>, "
                 "<Headquarters, 1, 888665555, 1981-06-19, Houston>, "
                 "<Research, 5, 333445555, 1988-05-22, Bellaire>, "
                 "<Research, 5, 333445555, 1988-05-22, Houston>, "
                 "<Research, 5, 333445555, 1988-05-22, Sugarland>}");
        // Complete set (p. 255): NATURAL JOIN = rho, x, sigma, pi.
        CHECK(naturalJoinViaCompleteSet(DEPARTMENT, DEPT_LOCATIONS) == deptLocs);
        CHECK(naturalJoinViaCompleteSet(PROJECT, dept) == projDept);
        CHECK(naturalJoinViaCompleteSet(WORKS_ON, DEPENDENT) == naturalJoin(WORKS_ON, DEPENDENT));
        // No common attribute: the join degenerates into x (p. 254).
        CHECK(naturalJoin(PROJECT, DEPT_LOCATIONS) == cartesianProduct(PROJECT, DEPT_LOCATIONS));
        // Three-way join (p. 254): ((PROJECT |x| DEPARTMENT) |x| EMPLOYEE), one tuple per project.
        CHECK_EQ(thetaJoin(thetaJoin(PROJECT, DEPARTMENT, eqA("Dnum", "Dnumber")), EMPLOYEE, eqA("Mgr_ssn", "Ssn")).size(),
                 6u);
        // Self join after renaming one side: Q8 in algebra (p. 272 asks it in TRC).
        const Relation selfJoin = thetaJoin(EMPLOYEE, renameRelation(EMPLOYEE, "S"), eqA("EMPLOYEE.Super_ssn", "S.Ssn"));
        CHECK_EQ(selfJoin.size(), 7u);
    }

    // =====================================================================
    // Section 8.3.4 DIVISION (pp. 255-257), Figure 8.8
    // =====================================================================
    {
        // Figure 8.8(a): employees who work on all projects John Smith works on.
        const Relation smith = select(EMPLOYEE, eqC("Fname", "John") && eqC("Lname", "Smith"));
        const Relation smithPnos = project(thetaJoin(WORKS_ON, smith, eqA("Essn", "Ssn")), {"Pno"});
        const Relation ssnPnos = project(WORKS_ON, {"Essn", "Pno"});
        const Relation ssns = renameAttributes(divide(ssnPnos, smithPnos), {"Ssn"});
        const Relation result = project(naturalJoin(ssns, EMPLOYEE), {"Fname", "Lname"});
        CHECK_EQ(smithPnos.toString(), "{<1>, <2>}");
        CHECK_EQ(ssnPnos.size(), 16u);
        CHECK_EQ(ssns.toString(), "{<123456789>, <453453453>}");
        CHECK_EQ(result.toString(), "{<John, Smith>, <Joyce, English>}");
        CHECK(divideByDerivation(ssnPnos, smithPnos) == divide(ssnPnos, smithPnos));

        // Figure 8.8(b): T <- R / S with X = {A}, Y = {B}.
        const Relation R("R", {"A", "B"},
                         {{"a1", "b1"}, {"a2", "b1"}, {"a3", "b1"}, {"a4", "b1"}, {"a1", "b2"}, {"a3", "b2"},
                          {"a2", "b3"}, {"a3", "b3"}, {"a4", "b3"}, {"a1", "b4"}, {"a2", "b4"}, {"a3", "b4"}});
        const Relation S("S", {"A"}, {{"a1"}, {"a2"}, {"a3"}});
        CHECK_EQ(divide(R, S).toString(), "{<b1>, <b4>}");
        CHECK_EQ(divide(R, S).schemaString(), "R(B)");
        CHECK(divideByDerivation(R, S) == divide(R, S));
        CHECK(throwsInvalid([&] { divide(S, R); }));  // attributes of S must be a subset of R's

        // Property: division by the derivation T1 - T2 equals direct division,
        // on pseudo-random relations (deterministic LCG), incl. empty divisors.
        unsigned seed = 2024u;
        auto rnd = [&seed](unsigned n) {
            seed = seed * 1103515245u + 12345u;
            return (seed >> 16) % n;
        };
        bool allAgree = true;
        for (int trial = 0; trial < 60; ++trial) {
            Relation r2("R2", {"A", "B"}), s2("S2", {"A"});
            for (int a = 1; a <= 4; ++a) {
                for (int b = 1; b <= 4; ++b)
                    if (rnd(10) < 7) r2.insert(Tuple{Value("a" + std::to_string(a)), Value("b" + std::to_string(b))});
                if (rnd(10) < 5) s2.insert(Tuple{Value("a" + std::to_string(a))});
            }
            allAgree = allAgree && (divide(r2, s2) == divideByDerivation(r2, s2));
            // Three attributes, divisor listing its attributes in another order.
            Relation r3("R3", {"A", "B", "C"}), s3("S3", {"C", "A"});
            for (int a = 1; a <= 3; ++a)
                for (int b = 1; b <= 3; ++b)
                    for (int c = 1; c <= 2; ++c)
                        if (rnd(10) < 7) r3.insert(Tuple{a, b * 10, c * 100});
            for (int a = 1; a <= 3; ++a)
                for (int c = 1; c <= 2; ++c)
                    if (rnd(10) < 4) s3.insert(Tuple{c * 100, a});
            allAgree = allAgree && (divide(r3, s3) == divideByDerivation(r3, s3));
        }
        CHECK(allAgree);
    }

    // =====================================================================
    // Section 8.5: queries Q1-Q7 (pp. 265-268) on Figure 5.6
    // =====================================================================
    const std::string q1Expected =
        "{<Franklin, Wong, 638 Voss, Houston, TX>, <John, Smith, 731 Fondren, Houston, TX>, "
        "<Joyce, English, 5631 Rice, Houston, TX>, <Ramesh, Narayan, 975 Fire Oak, Humble, TX>}";
    const std::string q2Expected =
        "{<10, 4, Wallace, 1941-06-20, 291 Berry, Bellaire, TX>, <30, 4, Wallace, 1941-06-20, 291 Berry, Bellaire, TX>}";
    {
        // Q1 (p. 265)
        Database q = db;
        q.assign("RESEARCH_DEPT", select(q.get("DEPARTMENT"), eqC("Dname", "Research")));
        q.assign("RESEARCH_EMPS", thetaJoin(q.get("RESEARCH_DEPT"), q.get("EMPLOYEE"), eqA("Dnumber", "Dno")));
        q.assign("RESULT", project(q.get("RESEARCH_EMPS"), {"Fname", "Lname", "Address"}));
        CHECK_EQ(q.get("RESULT").toString(), q1Expected);
        // In-line form, SELECT after JOIN, and NATURAL JOIN after renaming (p. 266).
        CHECK_EQ(project(select(thetaJoin(DEPARTMENT, EMPLOYEE, eqA("Dnumber", "Dno")), eqC("Dname", "Research")),
                         {"Fname", "Lname", "Address"})
                     .toString(),
                 q1Expected);
        CHECK_EQ(project(naturalJoin(select(DEPARTMENT, eqC("Dname", "Research")), EMPLOYEE, {"Dnumber"}, {"Dno"}),
                         {"Fname", "Lname", "Address"})
                     .toString(),
                 q1Expected);

        // Q2 (p. 266) and its query tree, Figure 8.9 (p. 259).
        const Relation staffordProjs = select(PROJECT, eqC("Plocation", "Stafford"));
        const Relation contrDepts = thetaJoin(staffordProjs, DEPARTMENT, eqA("Dnum", "Dnumber"));
        const Relation projDeptMgrs = thetaJoin(contrDepts, EMPLOYEE, eqA("Mgr_ssn", "Ssn"));
        CHECK_EQ(project(projDeptMgrs, {"Pnumber", "Dnum", "Lname", "Address", "Bdate"}).toString(),
                 "{<10, 4, Wallace, 291 Berry, Bellaire, TX, 1941-06-20>, "
                 "<30, 4, Wallace, 291 Berry, Bellaire, TX, 1941-06-20>}");

        // Q3 (p. 266): all projects controlled by department 5 (1, 2, 3); in
        // Figure 5.6 nobody works on all three, so the result is empty.
        const Relation dept5Projs = renameAttributes(project(select(PROJECT, eqC("Dnum", 5)), {"Pnumber"}), {"Pno"});
        const Relation empProj = renameAttributes(project(WORKS_ON, {"Essn", "Pno"}), {"Ssn", "Pno"});
        const Relation resultEmpSsns = divide(empProj, dept5Projs);
        CHECK_EQ(dept5Projs.toString(), "{<1>, <2>, <3>}");
        CHECK_EQ(resultEmpSsns.toString(), "{}");
        CHECK(divideByDerivation(empProj, dept5Projs) == resultEmpSsns);
        const Relation q3 = project(naturalJoin(resultEmpSsns, EMPLOYEE), {"Lname", "Fname"});
        CHECK_EQ(q3.toString(), "{}");
        CHECK_EQ(q3.schemaString(), "(Lname, Fname)");

        // Q4 (p. 266)
        const Relation smiths = renameAttributes(project(select(EMPLOYEE, eqC("Lname", "Smith")), {"Ssn"}), {"Essn"});
        const Relation smithWorkerProjs = project(naturalJoin(WORKS_ON, smiths), {"Pno"});
        const Relation mgrs = project(thetaJoin(EMPLOYEE, DEPARTMENT, eqA("Ssn", "Mgr_ssn")), {"Lname", "Dnumber"});
        const Relation smithManagedDepts =
            renameAttributes(project(select(mgrs, eqC("Lname", "Smith")), {"Dnumber"}), {"Dnum"});
        const Relation smithMgrProjs =
            renameAttributes(project(naturalJoin(smithManagedDepts, PROJECT), {"Pnumber"}), {"Pno"});
        CHECK_EQ(mgrs.toString(), "{<Borg, 1>, <Wallace, 4>, <Wong, 5>}");
        CHECK_EQ(smithWorkerProjs.toString(), "{<1>, <2>}");
        CHECK_EQ(smithMgrProjs.toString(), "{}");
        const Relation q4 = unionWith(smithWorkerProjs, smithMgrProjs);
        CHECK_EQ(q4.toString(), "{<1>, <2>}");
        CHECK_EQ(q4.attributes().front(), "Pno");

        // Q5 (p. 267): T1(Ssn, No_of_dependents) <- Essn F COUNT Dependent_name (DEPENDENT)
        const Relation t1 = renameAttributes(aggregate(DEPENDENT, {"Essn"}, {{AggFunc::Count, "Dependent_name"}}),
                                             {"Ssn", "No_of_dependents"});
        CHECK_EQ(t1.toString(), "{<123456789, 3>, <333445555, 3>, <987654321, 1>}");
        const Relation t2 = select(t1, gtC("No_of_dependents", 2));  // the book prints "> 2"
        CHECK_EQ(project(naturalJoin(t2, EMPLOYEE), {"Lname", "Fname"}).toString(), "{<Smith, John>, <Wong, Franklin>}");
        // "Two or more" (>= 2) gives the same employees on this state.
        CHECK(select(t1, Condition::attrConst("No_of_dependents", CompOp::Ge, 2)) == t2);

        // Q6 (p. 267)
        const Relation allEmps = project(EMPLOYEE, {"Ssn"});
        const Relation empsWithDeps = renameAttributes(project(DEPENDENT, {"Essn"}), {"Ssn"});
        const Relation empsWithoutDeps = minus(allEmps, empsWithDeps);
        const Relation q6 = project(naturalJoin(empsWithoutDeps, EMPLOYEE), {"Lname", "Fname"});
        CHECK_EQ(q6.toString(),
                 "{<Borg, James>, <English, Joyce>, <Jabbar, Ahmad>, <Narayan, Ramesh>, <Zelaya, Alicia>}");
        // In-line form of Q6.
        CHECK(project(naturalJoin(minus(project(EMPLOYEE, {"Ssn"}), renameAttributes(project(DEPENDENT, {"Essn"}), {"Ssn"})),
                                  EMPLOYEE),
                      {"Lname", "Fname"}) == q6);

        // Q7 (p. 267), and with NATURAL JOIN in place of INTERSECTION (p. 268).
        const Relation mgrSsns = renameAttributes(project(DEPARTMENT, {"Mgr_ssn"}), {"Ssn"});
        const Relation mgrsWithDeps = intersect(mgrSsns, empsWithDeps);
        CHECK_EQ(mgrsWithDeps.toString(), "{<333445555>, <987654321>}");
        CHECK_EQ(project(naturalJoin(mgrsWithDeps, EMPLOYEE), {"Lname", "Fname"}).toString(),
                 "{<Wallace, Jennifer>, <Wong, Franklin>}");
        CHECK(naturalJoin(mgrSsns, empsWithDeps).sameBody(mgrsWithDeps));
    }

    // =====================================================================
    // Algebraic laws (pp. 243-244)
    // =====================================================================
    {
        // sigma is commutative and a cascade equals one conjunctive SELECT.
        const std::vector<Condition> cs = {eqC("Dno", 5), gtC("Salary", 25000), eqC("Sex", "M"),
                                           !eqC("Super_ssn", "333445555"), eqC("Dno", 4) || eqC("Dno", 1)};
        bool commutes = true, cascades = true;
        for (const Condition& c1 : cs)
            for (const Condition& c2 : cs) {
                commutes = commutes && select(select(EMPLOYEE, c1), c2) == select(select(EMPLOYEE, c2), c1);
                cascades = cascades && select(select(EMPLOYEE, c1), c2) == select(EMPLOYEE, c1 && c2);
                for (const Condition& c3 : cs)
                    cascades = cascades && select(select(select(EMPLOYEE, c1), c2), c3) ==
                                               select(EMPLOYEE, Condition::conjunction({c1, c2, c3}));
            }
        CHECK(commutes);
        CHECK(cascades);
        CHECK_EQ(select(select(EMPLOYEE, eqC("Dno", 5)), gtC("Salary", 25000)).size(), 3u);

        // pi_L1(pi_L2(R)) = pi_L1(R) when L1 is contained in L2.
        const std::vector<std::pair<std::vector<std::string>, std::vector<std::string>>> lists = {
            {{"Lname"}, {"Fname", "Lname", "Salary", "Dno"}},
            {{"Salary", "Dno"}, {"Fname", "Lname", "Salary", "Dno"}},
            {{"Dno", "Fname"}, {"Fname", "Lname", "Salary", "Dno"}},
            {{"Sex"}, {"Sex", "Salary", "Dno"}},
            {{"Salary", "Sex"}, {"Sex", "Salary"}},
        };
        bool cascade = true;
        for (const auto& l : lists)
            cascade = cascade && project(project(EMPLOYEE, l.second), l.first) == project(EMPLOYEE, l.first);
        CHECK(cascade);
        CHECK_EQ(project(project(EMPLOYEE, {"Sex", "Salary"}), {"Sex"}).toString(), "{<F>, <M>}");
        // Otherwise the left-hand side is an incorrect expression (p. 244).
        CHECK(throwsInvalid([&] { project(project(EMPLOYEE, {"Sex"}), {"Salary"}); }));
    }

    // =====================================================================
    // Section 8.4.1 generalized projection (pp. 259-260). The book gives the
    // schema EMPLOYEE(Ssn, Salary, Deduction, Years_service) but no data, so the
    // two tuples below are illustrative.
    // =====================================================================
    {
        const Relation pay("EMP_PAY", {"Ssn", "Salary", "Deduction", "Years_service"},
                           {{"123456789", 30000, 4000, 10}, {"333445555", 40000, 6000, 20}});
        const Relation gp = generalizedProject(
            pay, {Expr::attr("Ssn"), Expr::attr("Salary") - Expr::attr("Deduction"),
                  Expr::constant(2000) * Expr::attr("Years_service"), Expr::constant(0.25) * Expr::attr("Salary")});
        CHECK_EQ(gp.schemaString(), "EMP_PAY(Ssn, Salary - Deduction, 2000 * Years_service, 0.25 * Salary)");
        const Relation report = rename(gp, "REPORT", {"Ssn", "Net_salary", "Bonus", "Tax"});
        CHECK_EQ(report.schemaString(), "REPORT(Ssn, Net_salary, Bonus, Tax)");
        CHECK_EQ(report.toString(), "{<123456789, 26000, 20000, 7500>, <333445555, 34000, 40000, 10000>}");
        // NULL in an arithmetic expression gives NULL.
        const Relation hours2 = generalizedProject(WORKS_ON, {Expr::attr("Essn"), Expr::attr("Pno"),
                                                              Expr::attr("Hours") * Expr::constant(2)});
        CHECK_EQ(select(hours2, eqC("Essn", "888665555")).toString(), "{<888665555, 20, NULL>}");
        CHECK_EQ(select(hours2, eqC("Essn", "123456789")).toString(), "{<123456789, 1, 65>, <123456789, 2, 15>}");
        // A plain projection list is a special case (duplicates still removed).
        CHECK(generalizedProject(EMPLOYEE, {Expr::attr("Sex"), Expr::attr("Salary")}) == project(EMPLOYEE, {"Sex", "Salary"}));
        const Expr nested = (Expr::attr("A") + Expr::constant(1)) * Expr::attr("B");
        CHECK_EQ(nested.toString(), "(A + 1) * B");
    }

    // =====================================================================
    // Section 8.4.2 aggregate functions and grouping (pp. 260-261), Figure 8.10
    // =====================================================================
    {
        const std::vector<AggSpec> fl = {{AggFunc::Count, "Ssn"}, {AggFunc::Average, "Salary"}};
        // (a) rho_R(Dno, No_of_employees, Average_sal)(Dno F COUNT Ssn, AVERAGE Salary (EMPLOYEE))
        const Relation a = rename(aggregate(EMPLOYEE, {"Dno"}, fl), "R", {"Dno", "No_of_employees", "Average_sal"});
        CHECK_EQ(a.schemaString(), "R(Dno, No_of_employees, Average_sal)");
        CHECK_EQ(a.toString(), "{<1, 1, 55000>, <4, 3, 31000>, <5, 4, 33250>}");
        // (b) default names <function>_<attribute>
        const Relation b = aggregate(EMPLOYEE, {"Dno"}, fl);
        CHECK_EQ(b.schemaString(), "(Dno, Count_ssn, Average_salary)");
        CHECK_EQ(b.toString(), "{<1, 1, 55000>, <4, 3, 31000>, <5, 4, 33250>}");
        // (c) no grouping attributes: a single tuple (8, 35125)
        const Relation c = aggregate(EMPLOYEE, {}, fl);
        CHECK_EQ(c.schemaString(), "(Count_ssn, Average_salary)");
        CHECK_EQ(c.toString(), "{<8, 35125>}");
        // Duplicates are not eliminated: three employees earn 25000.
        CHECK_EQ(aggregate(EMPLOYEE, {}, {{AggFunc::Sum, "Salary"}}).toString(), "{<281000>}");
        CHECK_EQ(aggregate(EMPLOYEE, {"Dno"},
                           {{AggFunc::Minimum, "Salary"}, {AggFunc::Maximum, "Salary"}, {AggFunc::Sum, "Salary"}})
                     .toString(),
                 "{<1, 55000, 55000, 55000>, <4, 25000, 43000, 93000>, <5, 25000, 40000, 133000>}");
        // NULLs are ignored (p. 261): one WORKS_ON tuple has Hours = NULL.
        const Relation h = aggregate(WORKS_ON, {},
                                     {{AggFunc::Count, "Hours"}, {AggFunc::Count, "Essn"}, {AggFunc::Sum, "Hours"},
                                      {AggFunc::Minimum, "Hours"}, {AggFunc::Maximum, "Hours"},
                                      {AggFunc::Average, "Hours"}});
        CHECK_EQ(h.schemaString(),
                 "(Count_hours, Count_essn, Sum_hours, Minimum_hours, Maximum_hours, Average_hours)");
        CHECK_EQ(project(h, {"Count_hours", "Count_essn", "Sum_hours", "Minimum_hours", "Maximum_hours"}).toString(),
                 "{<15, 16, 275, 5, 40>}");
        CHECK_NEAR((*h.tuples().begin())[5].asReal(), 275.0 / 15.0, 1e-9);
        CHECK_EQ(select(aggregate(WORKS_ON, {"Pno"}, {{AggFunc::Count, "Hours"}, {AggFunc::Sum, "Hours"}}),
                        eqC("Pno", 20))
                     .toString(),
                 "{<20, 2, 25>}");
        // Empty input: one tuple without grouping, none with grouping.
        const Relation none = select(EMPLOYEE, eqC("Dno", 7));
        CHECK_EQ(aggregate(none, {}, {{AggFunc::Count, "Ssn"}, {AggFunc::Sum, "Salary"}}).toString(), "{<0, NULL>}");
        CHECK_EQ(aggregate(none, {"Dno"}, {{AggFunc::Count, "Ssn"}}).toString(), "{}");
        const AggSpec named(AggFunc::Count, "Ssn", "No_of_employees");
        CHECK_EQ(named.name, "No_of_employees");
        const AggSpec avg(AggFunc::Average, "Salary");
        CHECK_EQ(avg.name, "Average_salary");
    }

    // =====================================================================
    // Section 8.4.3 recursive closure (p. 262), Figure 8.11 (p. 263)
    // =====================================================================
    {
        const Relation borgSsn = project(select(EMPLOYEE, eqC("Fname", "James") && eqC("Lname", "Borg")), {"Ssn"});
        const Relation supervision = rename(project(EMPLOYEE, {"Ssn", "Super_ssn"}), "SUPERVISION", {"Ssn1", "Ssn2"});
        CHECK_EQ(supervision.toString(),
                 "{<123456789, 333445555>, <333445555, 888665555>, <453453453, 333445555>, <666884444, 333445555>, "
                 "<888665555, NULL>, <987654321, 888665555>, <987987987, 987654321>, <999887777, 987654321>}");
        const Relation result1 =
            renameAttributes(project(thetaJoin(supervision, borgSsn, eqA("Ssn2", "Ssn")), {"Ssn1"}), {"Ssn"});
        const Relation result2 =
            renameAttributes(project(thetaJoin(supervision, result1, eqA("Ssn2", "Ssn")), {"Ssn1"}), {"Ssn"});
        const Relation result = unionWith(result2, result1);
        CHECK_EQ(result1.toString(), "{<333445555>, <987654321>}");
        CHECK_EQ(result2.toString(), "{<123456789>, <453453453>, <666884444>, <987987987>, <999887777>}");
        CHECK_EQ(result.toString(),
                 "{<123456789>, <333445555>, <453453453>, <666884444>, <987654321>, <987987987>, <999887777>}");
        // All levels with the looping mechanism; Figure 5.6 has two levels below Borg.
        const Relation allLevels = recursiveClosure(supervision, borgSsn);
        CHECK_EQ(allLevels.toString(), result.toString());
        CHECK_EQ(allLevels.attributes().front(), "Ssn");
        const Relation wongSsn("W", {"Ssn"}, {{"333445555"}});
        CHECK_EQ(recursiveClosure(supervision, wongSsn).toString(), "{<123456789>, <453453453>, <666884444>}");
        // Transitive closure of SUPERVISION (NULL Super_ssn is not an edge).
        const Relation tc = transitiveClosure(supervision);
        CHECK_EQ(tc.size(), 12u);  // 7 direct + 5 at level 2
        CHECK_EQ(project(select(tc, eqC("Ssn2", "888665555")), {"Ssn1"}).toString(), result.toString());
        CHECK(transitiveClosure(tc) == tc);  // a fixpoint
        // A cycle terminates.
        const Relation cyc("C", {"X", "Y"}, {{1, 2}, {2, 3}, {3, 1}});
        CHECK_EQ(transitiveClosure(cyc).size(), 9u);
        CHECK_EQ(recursiveClosure(cyc, Relation("S", {"N"}, {{1}})).toString(), "{<1>, <2>, <3>}");
    }

    // =====================================================================
    // Section 8.4.4 OUTER JOIN (pp. 263-264), Figure 8.12 (p. 264)
    // =====================================================================
    {
        const std::string fig812 =
            "{<Ahmad, V, Jabbar, NULL>, <Alicia, J, Zelaya, NULL>, <Franklin, T, Wong, Research>, "
            "<James, E, Borg, Headquarters>, <Jennifer, S, Wallace, Administration>, <John, B, Smith, NULL>, "
            "<Joyce, A, English, NULL>, <Ramesh, K, Narayan, NULL>}";
        const Relation temp = leftOuterJoin(EMPLOYEE, DEPARTMENT, eqA("Ssn", "Mgr_ssn"));
        CHECK_EQ(temp.size(), 8u);
        CHECK_EQ(temp.degree(), 14u);
        const Relation left = project(temp, {"Fname", "Minit", "Lname", "Dname"});
        CHECK_EQ(left.toString(), fig812);
        // The inner join loses the five non-managers.
        CHECK_EQ(thetaJoin(EMPLOYEE, DEPARTMENT, eqA("Ssn", "Mgr_ssn")).size(), 3u);
        // RIGHT OUTER JOIN keeps every tuple of the second relation.
        const Relation right =
            project(rightOuterJoin(DEPARTMENT, EMPLOYEE, eqA("Mgr_ssn", "Ssn")), {"Fname", "Minit", "Lname", "Dname"});
        CHECK(right == left);
        // FULL OUTER JOIN keeps both sides; it equals LEFT U RIGHT.
        const Relation R("R", {"A", "B"}, {{1, "x"}, {2, "y"}});
        const Relation S("S", {"C", "D"}, {{2, "p"}, {3, "q"}});
        CHECK_EQ(fullOuterJoin(R, S, eqA("A", "C")).toString(), "{<NULL, NULL, 3, q>, <1, x, NULL, NULL>, <2, y, 2, p>}");
        CHECK_EQ(leftOuterJoin(R, S, eqA("A", "C")).toString(), "{<1, x, NULL, NULL>, <2, y, 2, p>}");
        CHECK_EQ(rightOuterJoin(R, S, eqA("A", "C")).toString(), "{<NULL, NULL, 3, q>, <2, y, 2, p>}");
        CHECK(fullOuterJoin(R, S, eqA("A", "C")) ==
              unionWith(leftOuterJoin(R, S, eqA("A", "C")), rightOuterJoin(R, S, eqA("A", "C"))));
        CHECK(fullOuterJoin(EMPLOYEE, DEPARTMENT, eqA("Ssn", "Mgr_ssn")) == temp);  // every department matches
    }

    // =====================================================================
    // Section 8.4.5 OUTER UNION (pp. 264-265). The book names the schemas
    // STUDENT(Name, Ssn, Department, Advisor), INSTRUCTOR(Name, Ssn, Department,
    // Rank) but gives no tuples; the data below is illustrative, with Carl
    // studying Mathematics and teaching Computer Science.
    // =====================================================================
    {
        const Relation STUDENT("STUDENT", {"Name", "Ssn", "Department", "Advisor"},
                               {{"Ann", "111", "Mathematics", "Smith"},
                                {"Bob", "222", "Computer Science", "Jones"},
                                {"Carl", "333", "Mathematics", "Lee"}});
        const Relation INSTRUCTOR("INSTRUCTOR", {"Name", "Ssn", "Department", "Rank"},
                                  {{"Bob", "222", "Computer Science", "Assistant"},
                                   {"Carl", "333", "Computer Science", "Lecturer"},
                                   {"Dora", "444", "Physics", "Professor"}});
        const Relation u = outerUnion(STUDENT, INSTRUCTOR);
        CHECK_EQ(u.schemaString(), "(Name, Ssn, Department, Advisor, Rank)");
        CHECK_EQ(u.toString(),
                 "{<Ann, 111, Mathematics, Smith, NULL>, <Bob, 222, Computer Science, Jones, Assistant>, "
                 "<Carl, 333, Computer Science, NULL, Lecturer>, <Carl, 333, Mathematics, Lee, NULL>, "
                 "<Dora, 444, Physics, NULL, Professor>}");  // Carl appears twice (p. 265)
        // Renaming to MajorDept / WorkDept matches on (Name, Ssn) only.
        const Relation u2 = outerUnion(renameAttributes(STUDENT, {"Name", "Ssn", "MajorDept", "Advisor"}),
                                       renameAttributes(INSTRUCTOR, {"Name", "Ssn", "WorkDept", "Rank"}));
        CHECK_EQ(u2.schemaString(), "(Name, Ssn, MajorDept, Advisor, WorkDept, Rank)");
        CHECK_EQ(u2.toString(),
                 "{<Ann, 111, Mathematics, Smith, NULL, NULL>, "
                 "<Bob, 222, Computer Science, Jones, Computer Science, Assistant>, "
                 "<Carl, 333, Mathematics, Lee, Computer Science, Lecturer>, <Dora, 444, NULL, NULL, Physics, Professor>}");
        CHECK(throwsInvalid([&] { outerUnion(DEPT_LOCATIONS, PROJECT); }));  // no common attributes
        CHECK(throwsInvalid([&] {
            outerUnion(Relation("A", {"K", "V"}, {{1, "x"}}), Relation("B", {"K", "W"}, {{"one", "y"}}));
        }));  // X not union compatible
    }

    // =====================================================================
    // Section 8.6 tuple relational calculus (pp. 268-277)
    // =====================================================================
    {
        const TupleCalculus trc(db);
        using CO = CompOp;
        // {t | EMPLOYEE(t) AND t.Salary>50000} and {t.Fname, t.Lname | ...} (p. 269)
        const Formula rich = RNG("EMPLOYEE", "t") && AC("t", "Salary", CO::Gt, 50000);
        const Relation r = trc.evaluate({TrcTarget("t")}, rich);
        CHECK_EQ(r.schemaString(), "(Fname, Minit, Lname, Ssn, Bdate, Address, Sex, Salary, Super_ssn, Dno)");
        CHECK_EQ(r.toString(), "{<James, E, Borg, 888665555, 1937-11-10, 450 Stone, Houston, TX, M, 55000, NULL, 1>}");
        CHECK(r.sameBody(select(EMPLOYEE, gtC("Salary", 50000))));
        CHECK_EQ(trc.evaluate({{"t", "Fname"}, {"t", "Lname"}}, rich).toString(), "{<James, Borg>}");
        // Q0 (p. 269)
        CHECK_EQ(trc.evaluate({{"t", "Bdate"}, {"t", "Address"}},
                              RNG("EMPLOYEE", "t") && AC("t", "Fname", CO::Eq, "John") &&
                                  AC("t", "Minit", CO::Eq, "B") && AC("t", "Lname", CO::Eq, "Smith"))
                     .toString(),
                 "{<1965-01-09, 731 Fondren, Houston, TX>}");
        // Q1 (p. 272)
        CHECK_EQ(trc.evaluate({{"t", "Fname"}, {"t", "Lname"}, {"t", "Address"}},
                              RNG("EMPLOYEE", "t") &&
                                  Formula::exists("d", RNG("DEPARTMENT", "d") && AC("d", "Dname", CO::Eq, "Research") &&
                                                           EQ("d", "Dnumber", "t", "Dno")))
                     .toString(),
                 q1Expected);
        // Q2 (p. 272): two free variables p and m, d bound.
        const Formula q2 = RNG("PROJECT", "p") && RNG("EMPLOYEE", "m") && AC("p", "Plocation", CO::Eq, "Stafford") &&
                           Formula::exists("d", RNG("DEPARTMENT", "d") && EQ("p", "Dnum", "d", "Dnumber") &&
                                                    EQ("d", "Mgr_ssn", "m", "Ssn"));
        CHECK_EQ(trc.evaluate({{"p", "Pnumber"}, {"p", "Dnum"}, {"m", "Lname"}, {"m", "Bdate"}, {"m", "Address"}}, q2)
                     .toString(),
                 q2Expected);
        CHECK_EQ(q2.freeVariables().size(), 2u);
        // Q8 (p. 272): two variables over EMPLOYEE; repeated names are qualified.
        const Relation q8 = trc.evaluate({{"e", "Fname"}, {"e", "Lname"}, {"s", "Fname"}, {"s", "Lname"}},
                                         RNG("EMPLOYEE", "e") && RNG("EMPLOYEE", "s") && EQ("e", "Super_ssn", "s", "Ssn"));
        CHECK_EQ(q8.schemaString(), "(e.Fname, e.Lname, s.Fname, s.Lname)");
        CHECK_EQ(q8.toString(),
                 "{<Ahmad, Jabbar, Jennifer, Wallace>, <Alicia, Zelaya, Jennifer, Wallace>, "
                 "<Franklin, Wong, James, Borg>, <Jennifer, Wallace, James, Borg>, <John, Smith, Franklin, Wong>, "
                 "<Joyce, English, Franklin, Wong>, <Ramesh, Narayan, Franklin, Wong>}");
        const Relation selfJoin = thetaJoin(EMPLOYEE, renameRelation(EMPLOYEE, "S"), eqA("EMPLOYEE.Super_ssn", "S.Ssn"));
        CHECK(q8.sameBody(project(selfJoin, {"EMPLOYEE.Fname", "EMPLOYEE.Lname", "S.Fname", "S.Lname"})));
        // Q3' (p. 272): SOME project of department 5.
        CHECK_EQ(trc.evaluate({{"e", "Lname"}, {"e", "Fname"}},
                              RNG("EMPLOYEE", "e") &&
                                  Formula::exists("x", Formula::exists("w", RNG("PROJECT", "x") && RNG("WORKS_ON", "w") &&
                                                                                AC("x", "Dnum", CO::Eq, 5) &&
                                                                                EQ("w", "Essn", "e", "Ssn") &&
                                                                                EQ("x", "Pnumber", "w", "Pno"))))
                     .toString(),
                 "{<English, Joyce>, <Narayan, Ramesh>, <Smith, John>, <Wong, Franklin>}");
        // Q4 (p. 273): the algebra UNION becomes OR.
        const Formula q4 =
            RNG("PROJECT", "p") &&
            (Formula::exists("e", Formula::exists("w", RNG("EMPLOYEE", "e") && RNG("WORKS_ON", "w") &&
                                                           EQ("w", "Pno", "p", "Pnumber") &&
                                                           AC("e", "Lname", CO::Eq, "Smith") && EQ("e", "Ssn", "w", "Essn"))) ||
             Formula::exists("m", Formula::exists("d", RNG("EMPLOYEE", "m") && RNG("DEPARTMENT", "d") &&
                                                           EQ("p", "Dnum", "d", "Dnumber") &&
                                                           EQ("d", "Mgr_ssn", "m", "Ssn") &&
                                                           AC("m", "Lname", CO::Eq, "Smith"))));
        CHECK_EQ(trc.evaluate({{"p", "Pnumber"}}, q4).toString(), "{<1>, <2>}");

        // Q3 with (forall x) (p. 274) and Q3A with NOT (exists x) (p. 276).
        const Formula worksOnX = Formula::exists(
            "w", RNG("WORKS_ON", "w") && EQ("w", "Essn", "e", "Ssn") && EQ("x", "Pnumber", "w", "Pno"));
        const Formula q3 = RNG("EMPLOYEE", "e") &&
                           Formula::forAll("x", !RNG("PROJECT", "x") || !AC("x", "Dnum", CO::Eq, 5) || worksOnX);
        const Formula q3a = RNG("EMPLOYEE", "e") &&
                            !Formula::exists("x", RNG("PROJECT", "x") && AC("x", "Dnum", CO::Eq, 5) && !worksOnX);
        const std::vector<TrcTarget> lnFn = {{"e", "Lname"}, {"e", "Fname"}};
        CHECK_EQ(trc.evaluate(lnFn, q3).toString(), "{}");  // same as the algebra Q3 on Figure 5.6
        CHECK(trc.evaluate(lnFn, q3a) == trc.evaluate(lnFn, q3));
        CHECK(trc.evaluate(lnFn, q3.withoutUniversal()) == trc.evaluate(lnFn, q3));
        // A non-empty "for all": employees who work on all of John Smith's projects (p. 255).
        const Formula smithPno = Formula::exists("s", RNG("EMPLOYEE", "s") && AC("s", "Fname", CO::Eq, "John") &&
                                                          AC("s", "Lname", CO::Eq, "Smith") &&
                                                          EQ("s", "Ssn", "x", "Essn"));
        const Formula worksOnSame = Formula::exists(
            "w", RNG("WORKS_ON", "w") && EQ("w", "Essn", "e", "Ssn") && EQ("w", "Pno", "x", "Pno"));
        const Formula allSmith =
            RNG("EMPLOYEE", "e") && Formula::forAll("x", !RNG("WORKS_ON", "x") || !smithPno || worksOnSame);
        const Relation allSmithRes = trc.evaluate(lnFn, allSmith);
        CHECK_EQ(allSmithRes.toString(), "{<English, Joyce>, <Smith, John>}");
        CHECK(trc.evaluate(lnFn, allSmith.withoutUniversal()) == allSmithRes);
        {
            const Relation smith = select(EMPLOYEE, eqC("Fname", "John") && eqC("Lname", "Smith"));
            const Relation pnos = project(thetaJoin(WORKS_ON, smith, eqA("Essn", "Ssn")), {"Pno"});
            const Relation ssns = renameAttributes(divide(project(WORKS_ON, {"Essn", "Pno"}), pnos), {"Ssn"});
            CHECK(allSmithRes == project(naturalJoin(ssns, EMPLOYEE), {"Lname", "Fname"}));
        }
        // Q6 / Q6A (p. 276) and Q7 (p. 276) agree with the algebra versions.
        const std::vector<TrcTarget> fnLn = {{"e", "Fname"}, {"e", "Lname"}};
        const Formula q6 = RNG("EMPLOYEE", "e") && !Formula::exists("d", RNG("DEPENDENT", "d") && EQ("e", "Ssn", "d", "Essn"));
        const Formula q6a = RNG("EMPLOYEE", "e") &&
                            Formula::forAll("d", !RNG("DEPENDENT", "d") || !EQ("e", "Ssn", "d", "Essn"));
        const Relation q6res = trc.evaluate(fnLn, q6);
        CHECK_EQ(q6res.toString(),
                 "{<Ahmad, Jabbar>, <Alicia, Zelaya>, <James, Borg>, <Joyce, English>, <Ramesh, Narayan>}");
        CHECK(trc.evaluate(fnLn, q6a) == q6res);
        const Formula q7 = RNG("EMPLOYEE", "e") &&
                           Formula::exists("d", Formula::exists("p", RNG("DEPARTMENT", "d") && RNG("DEPENDENT", "p") &&
                                                                         EQ("e", "Ssn", "d", "Mgr_ssn") &&
                                                                         EQ("p", "Essn", "e", "Ssn")));
        CHECK_EQ(trc.evaluate(fnLn, q7).toString(), "{<Franklin, Wong>, <Jennifer, Wallace>}");

        // Section 8.6.6 (p. 274): (forall x)(P(x)) == NOT (exists x)(NOT (P(x))) on closed formulas.
        const std::vector<Formula> ps = {
            !RNG("EMPLOYEE", "x") || AC("x", "Salary", CO::Ge, 25000),   // TRUE for all
            !RNG("EMPLOYEE", "x") || AC("x", "Salary", CO::Gt, 25000),   // FALSE (three earn 25000)
            !RNG("PROJECT", "x") || AC("x", "Dnum", CO::Ne, 7),          // TRUE
            !RNG("DEPARTMENT", "x") || AC("x", "Mgr_ssn", CO::Eq, "333445555"),  // F3-style, FALSE
        };
        bool equivalent = true, implies = true;
        for (const Formula& p : ps) {
            const bool all = trc.holds(Formula::forAll("x", p));
            equivalent = equivalent && all == trc.holds(!Formula::exists("x", !p));
            equivalent = equivalent && trc.holds(Formula::exists("x", p)) == trc.holds(!Formula::forAll("x", !p));
            implies = implies && (!all || trc.holds(Formula::exists("x", p)));  // (forall) => (exists)
        }
        CHECK(equivalent);
        CHECK(implies);
        CHECK(trc.holds(Formula::forAll("x", ps[0])));
        CHECK(!trc.holds(Formula::forAll("x", ps[1])));
        CHECK(trc.holds(Formula::exists("d", RNG("DEPARTMENT", "d") && AC("d", "Mgr_ssn", CO::Eq, "333445555"))));
        CHECK_EQ(Formula::forAll("x", RNG("PROJECT", "x")).withoutUniversal().toString(),
                 "NOT ((EXISTS x)(NOT (PROJECT(x))))");

        // Free and bound variables, F1-F3 (p. 271).
        const Formula f1 = AC("d", "Dname", CO::Eq, "Research");
        const Formula f2 = Formula::exists("t", EQ("d", "Dnumber", "t", "Dno"));
        const Formula f3 = Formula::forAll("d", AC("d", "Mgr_ssn", CO::Eq, "333445555"));
        CHECK(f1.freeVariables() == std::set<std::string>{"d"});
        CHECK(f2.freeVariables() == std::set<std::string>{"d"});
        CHECK(f3.freeVariables().empty());

        // Safe expressions (p. 276): {t | NOT(EMPLOYEE(t))} is rejected; free
        // variables must appear left of the bar (p. 272).
        CHECK(throwsInvalid([&] { trc.evaluate({TrcTarget("t")}, !RNG("EMPLOYEE", "t")); }));
        CHECK(throwsInvalid([&] {
            trc.evaluate({{"t", "Fname"}}, RNG("EMPLOYEE", "t") && EQ("t", "Dno", "d", "Dnumber"));
        }));
        CHECK(throwsInvalid([&] { trc.holds(RNG("EMPLOYEE", "t")); }));
    }

    return testing::summary("relational_algebra");
}
