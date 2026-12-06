#include "../query_tree_heuristics.cpp"
#include "testing.cpp"

#include <string>
#include <vector>

using dbbook::qtree::Condition;
using dbbook::qtree::Evaluator;
using dbbook::qtree::HeuristicOptimizer;
using dbbook::qtree::QueryNode;
using dbbook::qtree::QueryNodePtr;
using dbbook::qtree::Value;

namespace {

Value I(long long v) { return Value(v); }
Value S(const char* v) { return Value(std::string(v)); }

// COMPANY-like data in the spirit of Figure 5.6, plus an 'Aquarius' project.
Evaluator::Database companyDatabase() {
    Evaluator::Database db;
    db["EMPLOYEE"].columns = {"Fname", "Lname", "Ssn", "Bdate", "Dno"};
    db["EMPLOYEE"].rows = {
        {S("John"), S("Smith"), S("123456789"), S("1965-01-09"), I(5)},
        {S("Franklin"), S("Wong"), S("333445555"), S("1955-12-08"), I(5)},
        {S("Alicia"), S("Zelaya"), S("999887777"), S("1968-01-19"), I(4)},
        {S("Jennifer"), S("Wallace"), S("987654321"), S("1941-06-20"), I(4)},
        {S("Ramesh"), S("Narayan"), S("666884444"), S("1962-09-15"), I(5)},
        {S("Joyce"), S("English"), S("453453453"), S("1972-07-31"), I(5)},
        {S("Ahmad"), S("Jabbar"), S("987987987"), S("1969-03-29"), I(4)},
        {S("James"), S("Borg"), S("888665555"), S("1937-11-10"), I(1)},
    };
    db["PROJECT"].columns = {"Pname", "Pnumber", "Plocation", "Dnum"};
    db["PROJECT"].rows = {
        {S("ProductX"), I(1), S("Bellaire"), I(5)},
        {S("ProductY"), I(2), S("Sugarland"), I(5)},
        {S("ProductZ"), I(3), S("Houston"), I(5)},
        {S("Computerization"), I(10), S("Stafford"), I(4)},
        {S("Reorganization"), I(20), S("Houston"), I(1)},
        {S("Newbenefits"), I(30), S("Stafford"), I(4)},
        {S("Aquarius"), I(40), S("Houston"), I(5)},
    };
    db["WORKS_ON"].columns = {"Essn", "Pno", "Hours"};
    db["WORKS_ON"].rows = {
        {S("123456789"), I(1), I(32)}, {S("123456789"), I(2), I(7)},  {S("123456789"), I(40), I(1)},
        {S("666884444"), I(3), I(40)}, {S("453453453"), I(1), I(20)}, {S("453453453"), I(40), I(20)},
        {S("333445555"), I(2), I(10)}, {S("333445555"), I(40), I(10)}, {S("999887777"), I(30), I(30)},
        {S("999887777"), I(10), I(10)}, {S("987987987"), I(10), I(35)}, {S("987987987"), I(40), I(5)},
        {S("987654321"), I(30), I(20)}, {S("888665555"), I(20), I(0)},
    };
    db["DEPARTMENT"].columns = {"Dname", "Dnumber", "Mgr_ssn"};
    db["DEPARTMENT"].rows = {
        {S("Research"), I(5), S("333445555")},
        {S("Administration"), I(4), S("987654321")},
        {S("Headquarters"), I(1), S("888665555")},
    };
    return db;
}

// Small relations R(A,B), S(C,D), T(E,F) for single-rule checks.
Evaluator::Database smallDatabase() {
    Evaluator::Database db;
    db["R"].columns = {"A", "B"};
    db["R"].rows = {{I(1), I(10)}, {I(2), I(20)}, {I(3), I(20)}, {I(4), I(30)}};
    db["S"].columns = {"C", "D"};
    db["S"].rows = {{I(10), S("x")}, {I(20), S("y")}, {I(20), S("z")}, {I(40), S("w")}};
    db["T"].columns = {"E", "F"};
    db["T"].rows = {{S("x"), I(7)}, {S("y"), I(8)}, {S("w"), I(9)}};
    return db;
}

bool throwsInvalid(QueryNodePtr (*rule)(const QueryNodePtr&), const QueryNodePtr& n) {
    try {
        rule(n);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

QueryNodePtr R() { return QueryNode::relation("R"); }
QueryNodePtr Srel() { return QueryNode::relation("S"); }
QueryNodePtr T() { return QueryNode::relation("T"); }
Condition C(const char* text) { return Condition::parse(text); }

}  // namespace

int main() {
    // ---------------- Condition parsing and printing ----------------
    {
        Condition c = C("P.Pname='Aquarius' AND P.Pnumber=W.Pno AND E.Bdate>'1957-12-31' AND R.A<=-3 AND R.B<>4");
        CHECK_EQ(c.size(), std::size_t{5});
        CHECK_EQ(c.toString(), std::string("P.Pname='Aquarius' AND P.Pnumber=W.Pno AND E.Bdate>'1957-12-31' AND R.A<=-3 AND R.B<>4"));
        CHECK(c.conjuncts()[2].right.constant == Value(std::string("1957-12-31")));
        CHECK(c.conjuncts()[3].right.constant == Value(-3LL));
        CHECK_EQ(c.conjuncts()[4].op, std::string("<>"));
        CHECK(c.conjunct(1).isJoinConditionBetween({"P"}, {"W"}));
        CHECK(!c.conjunct(0).isJoinConditionBetween({"P"}, {"W"}));
        CHECK_EQ(c.aliases().size(), std::size_t{4});
    }

    // ---------------- Figure 19.2 (pp. 695-697) ----------------
    // Query Q (p. 695): "Find the last names of employees born after 1957 who work
    // on a project named 'Aquarius'":
    //   SELECT E.Lname FROM EMPLOYEE E, WORKS_ON W, PROJECT P
    //   WHERE P.Pname='Aquarius' AND P.Pnumber=W.Pno AND E.Essn=W.Ssn AND E.Bdate>'1957-12-31';
    // The book's text writes "E.Essn=W.Ssn", but EMPLOYEE has Ssn and WORKS_ON has
    // Essn (Figure 5.5; Figure 19.2(e) projects Ssn from EMPLOYEE and Essn from
    // WORKS_ON), so the condition is written W.Essn=E.Ssn, printed "Essn=Ssn" as in
    // Figure 19.2.
    const QueryNodePtr qa = HeuristicOptimizer::canonicalQueryTree(
        {"E.Lname"}, {{"EMPLOYEE", "E"}, {"WORKS_ON", "W"}, {"PROJECT", "P"}},
        C("P.Pname='Aquarius' AND P.Pnumber=W.Pno AND W.Essn=E.Ssn AND E.Bdate>'1957-12-31'"));
    const std::string figA =
        "PROJECT[E.Lname](SELECT[P.Pname='Aquarius' AND P.Pnumber=W.Pno AND W.Essn=E.Ssn AND "
        "E.Bdate>'1957-12-31'](PRODUCT(PRODUCT(EMPLOYEE E, WORKS_ON W), PROJECT P)))";
    // (b) Moving SELECT operations down = steps 1 and 2 (p. 701).
    const std::string figB =
        "PROJECT[E.Lname](SELECT[P.Pnumber=W.Pno](PRODUCT(SELECT[W.Essn=E.Ssn](PRODUCT("
        "SELECT[E.Bdate>'1957-12-31'](EMPLOYEE E), WORKS_ON W)), SELECT[P.Pname='Aquarius'](PROJECT P))))";
    // (c) Applying the more restrictive SELECT (on PROJECT, Pname picks one record) first = step 3.
    const std::string figC =
        "PROJECT[E.Lname](SELECT[W.Essn=E.Ssn](PRODUCT(SELECT[P.Pnumber=W.Pno](PRODUCT("
        "SELECT[P.Pname='Aquarius'](PROJECT P), WORKS_ON W)), SELECT[E.Bdate>'1957-12-31'](EMPLOYEE E))))";
    // (d) Replacing CARTESIAN PRODUCT and SELECT with JOIN = step 4.
    const std::string figD =
        "PROJECT[E.Lname](JOIN[W.Essn=E.Ssn](JOIN[P.Pnumber=W.Pno](SELECT[P.Pname='Aquarius'](PROJECT P), "
        "WORKS_ON W), SELECT[E.Bdate>'1957-12-31'](EMPLOYEE E)))";
    // (e) Moving PROJECT operations down = step 5. The book prints "Ssn, Lname";
    // created lists are sorted here, so it reads "E.Lname,E.Ssn" (same set, p. 697).
    const std::string figE =
        "PROJECT[E.Lname](JOIN[W.Essn=E.Ssn](PROJECT[W.Essn](JOIN[P.Pnumber=W.Pno](PROJECT[P.Pnumber]("
        "SELECT[P.Pname='Aquarius'](PROJECT P)), PROJECT[W.Essn,W.Pno](WORKS_ON W))), "
        "PROJECT[E.Lname,E.Ssn](SELECT[E.Bdate>'1957-12-31'](EMPLOYEE E))))";

    HeuristicOptimizer opt;
    // Pnumber is a key of PROJECT, so Pname='Aquarius' is very selective (p. 695).
    const HeuristicOptimizer::SelectivityMap sel = {{"P.Pname='Aquarius'", 0.01},
                                                   {"E.Bdate>'1957-12-31'", 0.5}};
    CHECK_EQ(qa->toString(), figA);
    const QueryNodePtr q1 = opt.step1_breakUpConjunctiveSelections(qa);
    CHECK_EQ(q1->toString(),
             std::string("PROJECT[E.Lname](SELECT[P.Pname='Aquarius'](SELECT[P.Pnumber=W.Pno](SELECT[W.Essn=E.Ssn]("
                         "SELECT[E.Bdate>'1957-12-31'](PRODUCT(PRODUCT(EMPLOYEE E, WORKS_ON W), PROJECT P))))))"));
    const QueryNodePtr qb = opt.step2_moveSelectionsDown(q1);
    CHECK_EQ(qb->toString(), figB);
    const QueryNodePtr qc = opt.step3_rearrangeLeafNodes(qb, sel);
    CHECK_EQ(qc->toString(), figC);
    const QueryNodePtr qd = opt.step4_combineProductsIntoJoins(qc);
    CHECK_EQ(qd->toString(), figD);
    const QueryNodePtr qe = opt.step5_moveProjectionsDown(qd);
    CHECK_EQ(qe->toString(), figE);
    CHECK_EQ(opt.optimize(qa, sel)->toString(), figE);
    CHECK_EQ(opt.step5_moveProjectionsDown(qe)->toString(), figE);  // idempotent
    CHECK_EQ(qa->toString(), figA);  // input trees are never modified

    // Step 6 (p. 701): the subtree rooted at pi_Essn is one group, the rest another.
    {
        const std::vector<QueryNodePtr> groups = opt.step6_identifySingleAlgorithmSubtrees(qe);
        CHECK_EQ(groups.size(), std::size_t{2});
        CHECK_EQ(groups[0]->label(), std::string("PROJECT[W.Essn]"));
        CHECK(groups[0] == qe->left->left);
        CHECK(groups[1] == qe);
        CHECK_EQ(opt.step6_identifySingleAlgorithmSubtrees(QueryNode::relation("R")).size(), std::size_t{1});
    }

    // Every tree of Figure 19.2 gives the same result on the COMPANY data.
    {
        Evaluator ev(companyDatabase());
        const std::string expected = "E.Lname {'English'; 'Jabbar'; 'Smith'}";
        CHECK_EQ(Evaluator::canonicalForm(ev.evaluate(qa)), expected);
        const std::size_t canonicalTuples = ev.tuplesProduced();
        for (const QueryNodePtr& t : {q1, qb, qc, qd, qe})
            CHECK_EQ(Evaluator::canonicalForm(ev.evaluate(t)), expected);
        ev.evaluate(qe);
        // 8*14*7 = 784 product tuples in (a) versus a few dozen intermediate tuples in (e).
        CHECK(ev.tuplesProduced() * 10 < canonicalTuples);
        ev.evaluate(qa);
        CHECK_EQ(ev.tuplesProduced(), std::size_t{8 * 14 + 8 * 14 * 7 + 3 + 3});
    }

    // ---------------- General transformation rules (pp. 698-699) ----------------
    {
        Evaluator ev(smallDatabase());
        auto same = [&ev](const QueryNodePtr& a, const QueryNodePtr& b) {
            return Evaluator::canonicalForm(ev.evaluate(a)) == Evaluator::canonicalForm(ev.evaluate(b));
        };

        // Rule 1 (p. 698)
        QueryNodePtr t = QueryNode::select(C("R.A>1 AND R.B=20 AND R.A<4"), R());
        QueryNodePtr r = HeuristicOptimizer::rule1_cascadeOfSelect(t);
        CHECK_EQ(r->toString(), std::string("SELECT[R.A>1](SELECT[R.B=20](SELECT[R.A<4](R)))"));
        CHECK(same(t, r));
        CHECK_EQ(Evaluator::canonicalForm(ev.evaluate(r)), std::string("R.A,R.B {2,20; 3,20}"));

        // Rule 2 (p. 698)
        t = QueryNode::select(C("R.A>1"), QueryNode::select(C("R.B=20"), R()));
        r = HeuristicOptimizer::rule2_commuteSelect(t);
        CHECK_EQ(r->toString(), std::string("SELECT[R.B=20](SELECT[R.A>1](R))"));
        CHECK(same(t, r));

        // Rule 3 (p. 698)
        t = QueryNode::project({"R.A"}, QueryNode::project({"R.A", "R.B"}, R()));
        r = HeuristicOptimizer::rule3_cascadeOfProject(t);
        CHECK_EQ(r->toString(), std::string("PROJECT[R.A](R)"));
        CHECK(same(t, r));
        CHECK(throwsInvalid(HeuristicOptimizer::rule3_cascadeOfProject,
                            QueryNode::project({"R.B"}, QueryNode::project({"R.A"}, R()))));

        // Rule 4 (p. 698), both directions
        t = QueryNode::project({"R.A", "R.B"}, QueryNode::select(C("R.B=20"), R()));
        r = HeuristicOptimizer::rule4_commuteSelectWithProject(t);
        CHECK_EQ(r->toString(), std::string("SELECT[R.B=20](PROJECT[R.A,R.B](R))"));
        CHECK(same(t, r));
        CHECK_EQ(HeuristicOptimizer::rule4_commuteSelectWithProject(r)->toString(), t->toString());
        CHECK(throwsInvalid(HeuristicOptimizer::rule4_commuteSelectWithProject,
                            QueryNode::project({"R.A"}, QueryNode::select(C("R.B=20"), R()))));

        // Rule 5 (p. 698)
        t = QueryNode::join(C("R.B=S.C"), R(), Srel());
        r = HeuristicOptimizer::rule5_commuteJoin(t);
        CHECK_EQ(r->toString(), std::string("JOIN[R.B=S.C](S, R)"));
        CHECK(same(t, r));
        CHECK_EQ(Evaluator::canonicalForm(ev.evaluate(t)),
                 std::string("R.A,R.B,S.C,S.D {1,10,10,'x'; 2,20,20,'y'; 2,20,20,'z'; 3,20,20,'y'; 3,20,20,'z'}"));
        t = QueryNode::cartesianProduct(R(), Srel());
        r = HeuristicOptimizer::rule5_commuteJoin(t);
        CHECK_EQ(r->toString(), std::string("PRODUCT(S, R)"));
        CHECK(same(t, r));

        // Rule 6 (p. 698): one-sided form and the (c1 AND c2) form
        t = QueryNode::select(C("R.A>1"), QueryNode::join(C("R.B=S.C"), R(), Srel()));
        r = HeuristicOptimizer::rule6_commuteSelectWithJoin(t);
        CHECK_EQ(r->toString(), std::string("JOIN[R.B=S.C](SELECT[R.A>1](R), S)"));
        CHECK(same(t, r));
        t = QueryNode::select(C("R.A>1 AND S.D<>'z' AND R.B=S.C"), QueryNode::cartesianProduct(R(), Srel()));
        r = HeuristicOptimizer::rule6_commuteSelectWithJoin(t);
        CHECK_EQ(r->toString(), std::string("SELECT[R.B=S.C](PRODUCT(SELECT[R.A>1](R), SELECT[S.D<>'z'](S)))"));
        CHECK(same(t, r));
        CHECK(throwsInvalid(HeuristicOptimizer::rule6_commuteSelectWithJoin,
                            QueryNode::select(C("R.B=S.C"), QueryNode::cartesianProduct(R(), Srel()))));

        // Rule 7 (pp. 698-699): join attributes in L, then not in L, then x
        t = QueryNode::project({"R.B", "S.C"}, QueryNode::join(C("R.B=S.C"), R(), Srel()));
        r = HeuristicOptimizer::rule7_commuteProjectWithJoin(t);
        CHECK_EQ(r->toString(), std::string("JOIN[R.B=S.C](PROJECT[R.B](R), PROJECT[S.C](S))"));
        CHECK(same(t, r));
        t = QueryNode::project({"R.A", "S.D"}, QueryNode::join(C("R.B=S.C"), R(), Srel()));
        r = HeuristicOptimizer::rule7_commuteProjectWithJoin(t);
        CHECK_EQ(r->toString(),
                 std::string("PROJECT[R.A,S.D](JOIN[R.B=S.C](PROJECT[R.A,R.B](R), PROJECT[S.D,S.C](S)))"));
        CHECK(same(t, r));
        t = QueryNode::project({"S.D", "R.A"}, QueryNode::cartesianProduct(R(), Srel()));
        r = HeuristicOptimizer::rule7_commuteProjectWithJoin(t);
        CHECK_EQ(r->toString(), std::string("PRODUCT(PROJECT[R.A](R), PROJECT[S.D](S))"));
        CHECK(same(t, r));

        // Rule 9 (p. 699)
        t = QueryNode::cartesianProduct(QueryNode::cartesianProduct(R(), Srel()), T());
        r = HeuristicOptimizer::rule9_associateJoin(t);
        CHECK_EQ(r->toString(), std::string("PRODUCT(R, PRODUCT(S, T))"));
        CHECK(same(t, r));
        t = QueryNode::join(C("S.D=T.E"), QueryNode::join(C("R.B=S.C"), R(), Srel()), T());
        r = HeuristicOptimizer::rule9_associateJoin(t);
        CHECK_EQ(r->toString(), std::string("JOIN[R.B=S.C](R, JOIN[S.D=T.E](S, T))"));
        CHECK(same(t, r));
        CHECK(throwsInvalid(HeuristicOptimizer::rule9_associateJoin,
                            QueryNode::join(C("R.A=T.F"), QueryNode::join(C("R.B=S.C"), R(), Srel()), T())));

        // Rule 12 (p. 699)
        t = QueryNode::select(C("R.B=S.C"), QueryNode::cartesianProduct(R(), Srel()));
        r = HeuristicOptimizer::rule12_convertSelectProductToJoin(t);
        CHECK_EQ(r->toString(), std::string("JOIN[R.B=S.C](R, S)"));
        CHECK(same(t, r));
        CHECK(throwsInvalid(HeuristicOptimizer::rule12_convertSelectProductToJoin,
                            QueryNode::select(C("R.A>1"), QueryNode::cartesianProduct(R(), Srel()))));

        // Step 3 avoids CARTESIAN PRODUCTs (p. 700): R and T are the most restrictive
        // but have no direct join condition, so S is placed between them.
        const QueryNodePtr q = HeuristicOptimizer::canonicalQueryTree(
            {"R.A", "T.F"}, {{"S", ""}, {"R", ""}, {"T", ""}},
            C("R.B=S.C AND S.D=T.E AND R.A>1 AND T.F<9"));
        const HeuristicOptimizer::SelectivityMap s3 = {{"R.A>1", 0.1}, {"T.F<9", 0.2}};
        const QueryNodePtr q3 = opt.step3_rearrangeLeafNodes(
            opt.step2_moveSelectionsDown(opt.step1_breakUpConjunctiveSelections(q)), s3);
        CHECK_EQ(q3->toString(),
                 std::string("PROJECT[R.A,T.F](SELECT[S.D=T.E](PRODUCT(SELECT[R.B=S.C](PRODUCT(SELECT[R.A>1](R), S)), "
                             "SELECT[T.F<9](T))))"));
        const QueryNodePtr qo = opt.optimize(q, s3);
        CHECK_EQ(qo->toString(),
                 std::string("PROJECT[R.A,T.F](JOIN[S.D=T.E](PROJECT[R.A,S.D](JOIN[R.B=S.C](PROJECT[R.A,R.B]("
                             "SELECT[R.A>1](R)), PROJECT[S.C,S.D](S))), PROJECT[T.E,T.F](SELECT[T.F<9](T))))"));
        CHECK(same(q, qo));
        CHECK_EQ(Evaluator::canonicalForm(ev.evaluate(qo)), std::string("R.A,T.F {2,8; 3,8}"));

        // Canonical tree of a single-relation block without WHERE.
        CHECK_EQ(HeuristicOptimizer::canonicalQueryTree({"R.A"}, {{"R", ""}}, Condition())->toString(),
                 std::string("PROJECT[R.A](R)"));
    }

    // ---------------- Section 19.2.1: pipelined vs materialized (pp. 701-702) ----------------
    // Figure 19.3: pi_{Fname,Lname,Address}(sigma_{Dname='Research'}(DEPARTMENT) join_{Dnumber=Dno} EMPLOYEE)
    {
        QueryNodePtr sel19 = QueryNode::select(C("D.Dname='Research'"), QueryNode::relation("DEPARTMENT", "D"));
        QueryNodePtr join19 = QueryNode::join(C("D.Dnumber=E.Dno"), sel19, QueryNode::relation("EMPLOYEE", "E"));
        QueryNodePtr plan = QueryNode::project({"E.Fname", "E.Lname", "E.Address"}, join19);
        CHECK(Evaluator::isLeftDeep(plan));
        std::vector<std::string> edges = Evaluator::pipelinedEdges(plan);
        CHECK_EQ(edges.size(), std::size_t{2});
        CHECK_EQ(edges[0], std::string("SELECT[D.Dname='Research'] -> JOIN[D.Dnumber=E.Dno]"));
        CHECK_EQ(edges[1], std::string("JOIN[D.Dnumber=E.Dno] -> PROJECT[E.Fname,E.Lname,E.Address]"));
        // Materialized evaluation: the JOIN result is stored as a temporary relation.
        join19->evaluation = QueryNode::Evaluation::Materialized;
        edges = Evaluator::pipelinedEdges(plan);
        CHECK_EQ(edges.size(), std::size_t{1});
        CHECK_EQ(edges[0], std::string("SELECT[D.Dname='Research'] -> JOIN[D.Dnumber=E.Dno]"));
        // A bushy plan is rejected.
        QueryNodePtr bushy = QueryNode::cartesianProduct(QueryNode::cartesianProduct(R(), Srel()),
                                                         QueryNode::cartesianProduct(T(), QueryNode::relation("U")));
        CHECK(!Evaluator::isLeftDeep(bushy));
        bool threw = false;
        try {
            Evaluator::pipelinedEdges(bushy);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        CHECK(threw);
        // The optimized tree of Figure 19.2(e) is left-deep.
        CHECK(Evaluator::isLeftDeep(qe));
        // 9 internal nodes, all pipelined: one edge into the parent of each non-root one.
        CHECK_EQ(Evaluator::pipelinedEdges(qe).size(), std::size_t{8});
    }

    return testing::summary("query_tree_heuristics");
}
