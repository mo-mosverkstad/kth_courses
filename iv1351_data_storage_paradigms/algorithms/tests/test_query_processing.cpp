// Tests for query_processing.cpp (Elmasri & Navathe 7th ed., Chapter 18).
// Reproduces the book's worked JOIN cost numbers and IV1351 Quiz 5 course cases,
// and checks every algorithm functionally against a naive reference.
#include "../query_processing.cpp"
#include "testing.cpp"

#include <algorithm>
#include <cstddef>
#include <set>
#include <vector>

using namespace dbbook::qp;

namespace {

// EMPLOYEE(Ssn=0 [key], Dno=1, Salary=2), bfr = 2 records per block.
BlockRelation makeEmployee() {
  BlockRelation e(2);
  e.add({1, 5, 30000});
  e.add({2, 5, 40000});
  e.add({3, 4, 25000});
  e.add({4, 1, 55000});
  e.add({5, 7, 60000});  // Dno 7 has no department -> unmatched by inner join
  e.add({6, 4, 20000});
  return e;
}

// DEPARTMENT(Dnumber=0 [key], Mgr_ssn=1), bfr = 2.
BlockRelation makeDepartment() {
  BlockRelation d(2);
  d.add({1, 4});
  d.add({4, 3});
  d.add({5, 1});
  d.add({9, 2});  // department 9 has no employee -> unmatched by inner join
  return d;
}

std::vector<Tuple> sortedCopy(std::vector<Tuple> v) {
  std::sort(v.begin(), v.end());
  return v;
}

}  // namespace

int main() {
  BlockRelation emp = makeEmployee();
  BlockRelation dept = makeDepartment();

  // ========================================================================
  // Section 18.3 SELECT (pp. 663-668)
  // ========================================================================

  // S1 linear search: Dno = 5 -> 2 records; reads every block (6 recs / 2 = 3).
  {
    SelectResult r = SelectAlgorithms::s1LinearSearch(emp, [](const Tuple& t) { return t[1] == 5; });
    CHECK_EQ(r.tuples.size(), std::size_t{2});
    CHECK_EQ(r.blockAccesses, std::size_t{3});
  }
  // S2 binary search on key Ssn (file sorted on Ssn): Ssn = 4 -> 1 record.
  {
    BlockRelation sorted = emp.sortedBy(0);
    SelectResult r = SelectAlgorithms::s2BinarySearch(sorted, 0, 4);
    CHECK_EQ(r.tuples.size(), std::size_t{1});
    CHECK(r.tuples[0][0] == 4);
  }
  // S3a primary index on key Ssn (levels = 1): Ssn = 3 -> 1 record, x+1 = 2.
  {
    PrimaryIndex idx(emp, 0, 1);
    SelectResult r = idx.s3aEquality(3);
    CHECK_EQ(r.tuples.size(), std::size_t{1});
    CHECK_EQ(r.blockAccesses, std::size_t{2});
  }
  // S3b hash key on Ssn: Ssn = 5 -> 1 record, ~1 bucket access.
  {
    HashIndex idx(emp, 0);
    SelectResult r = idx.s3bEquality(5);
    CHECK_EQ(r.tuples.size(), std::size_t{1});
    CHECK_EQ(r.blockAccesses, std::size_t{1});
  }
  // S4 primary index range on Ssn: Ssn > 3 -> {4,5,6} = 3 records.
  {
    PrimaryIndex idx(emp, 0, 1);
    SelectResult r = idx.s4Range('>', 3);
    CHECK_EQ(r.tuples.size(), std::size_t{3});
  }
  // S5 clustering index on nonkey Dno: Dno = 4 -> 2 records.
  {
    ClusteringIndex idx(emp, 1, 1);
    SelectResult r = idx.s5Equality(4);
    CHECK_EQ(r.tuples.size(), std::size_t{2});
  }
  // S6 secondary (B+-tree) index on Dno: equality Dno = 5 -> 2; range > 4 -> 3.
  {
    SecondaryIndex idx(emp, 1, 2);
    CHECK_EQ(idx.s6Equality(5).tuples.size(), std::size_t{2});
    CHECK_EQ(idx.s6Range('>', 4).tuples.size(), std::size_t{3});  // Dno 5,5,7
  }
  // S7a bitmap index on Dno: Dno IN {4,7} -> 3 records.
  {
    BitmapIndex idx(emp, 1);
    SelectResult r = idx.s7aInValues({4, 7});
    CHECK_EQ(r.tuples.size(), std::size_t{3});
  }
  // S7b functional index on 2*Salary: value 60000 -> Salary 30000 -> 1 record.
  {
    FunctionalIndex idx(emp, [](const Tuple& t) { return 2 * t[2]; }, 2);
    SelectResult r = idx.s7bEquality(60000);
    CHECK_EQ(r.tuples.size(), std::size_t{1});
  }
  // S8 conjunctive, one index: Dno = 4 (via S6) AND Salary < 25000 -> 1 record.
  {
    SecondaryIndex idx(emp, 1, 2);
    SelectResult indexed = idx.s6Equality(4);
    SelectResult r =
        SelectAlgorithms::s8ConjunctiveOneIndex(indexed, [](const Tuple& t) { return t[2] < 25000; });
    CHECK_EQ(r.tuples.size(), std::size_t{1});
    CHECK(r.tuples[0][0] == 6);
  }
  // S9 composite index on (Dno, Salary): Dno = 5 AND Salary = 40000 -> 1 record.
  {
    CompositeIndex idx(emp, 1, 2, 2);
    SelectResult r = idx.s9Equality(5, 40000);
    CHECK_EQ(r.tuples.size(), std::size_t{1});
    CHECK(r.tuples[0][0] == 2);
  }
  // S10 conjunctive by intersection of record pointers: positions {2,5} n {5}.
  {
    std::vector<std::vector<std::size_t>> rids = {{2, 5}, {5}};
    SelectResult r =
        SelectAlgorithms::s10ConjunctiveRidIntersection(emp, rids, [](const Tuple&) { return true; });
    CHECK_EQ(r.tuples.size(), std::size_t{1});
    CHECK(r.tuples[0][0] == 6);
  }
  // Disjunctive: Dno = 7 OR Salary >= 55000 -> {emp4, emp5} = 2 records.
  {
    std::vector<Predicate> conds = {[](const Tuple& t) { return t[1] == 7; },
                                    [](const Tuple& t) { return t[2] >= 55000; }};
    SelectResult lin = SelectAlgorithms::disjunctiveLinear(emp, conds);
    CHECK_EQ(lin.tuples.size(), std::size_t{2});
    SelectResult c0 = SelectAlgorithms::s1LinearSearch(emp, conds[0]);
    SelectResult c1 = SelectAlgorithms::s1LinearSearch(emp, conds[1]);
    SelectResult uni = SelectAlgorithms::disjunctiveUnion({c0, c1});
    CHECK_EQ(uni.tuples.size(), std::size_t{2});  // union removes the shared emp5
  }

  // Section 18.3.4 selectivity (pp. 667-668), uniform distribution.
  {
    CHECK_NEAR(Selectivity::equalityKey(6), 1.0 / 6.0, 1e-9);
    CHECK_NEAR(Selectivity::equalityNonKey(4), 0.25, 1e-9);        // 4 distinct Dno
    CHECK_NEAR(Selectivity::rangeGE(30000, 20000, 60000), 0.75, 1e-9);
    CHECK_NEAR(Selectivity::rangeGE(70000, 20000, 60000), 0.0, 1e-9);  // v > max
    CHECK_NEAR(Selectivity::estimatedMatches(6, 0.25), 1.5, 1e-9);
  }

  // ========================================================================
  // Section 18.4 JOIN cost formulas - the book's worked examples
  // ========================================================================

  // J1 example OP6, nB = 7, bE = 2000, bD = 10 (pp. 672-673).
  {
    std::size_t empOuter = JoinAlgorithms::j1Cost(2000, 10, 7);     // EMPLOYEE outer
    std::size_t deptOuter = JoinAlgorithms::j1Cost(10, 2000, 7);    // DEPARTMENT outer
    CHECK_EQ(empOuter, std::size_t{6000});
    CHECK_EQ(deptOuter, std::size_t{4010});
    CHECK(deptOuter < empOuter);  // smaller file outside is cheaper
  }
  // J2 example OP7 (p. 673): loop EMPLOYEE vs loop DEPARTMENT.
  {
    CHECK_EQ(JoinAlgorithms::j2Cost(2000, 6000, 2), std::size_t{20000});  // Mgr_ssn index
    CHECK_EQ(JoinAlgorithms::j2Cost(10, 50, 4), std::size_t{260});        // Ssn index
  }
  // J3 example (p. 674): both files already sorted, OP6/OP7.
  {
    CHECK_EQ(JoinAlgorithms::j3CostSorted(2000, 10), std::size_t{2010});
  }
  // J4 in-memory special case OP6 (p. 675): nB > bD + 2 -> bD + bE.
  {
    CHECK_EQ(JoinAlgorithms::j4CostInMemory(10, 2000), std::size_t{2010});
  }

  // IV1351 course conventions (Quiz 5), formulas without the bRES term.
  // Graded Quiz 5 Q6: M = 12, B_R = 3600, B_S = 200.
  {
    CHECK_EQ(JoinAlgorithms::j1Cost(3600, 200, 12), std::size_t{75600});  // R outer
    CHECK_EQ(JoinAlgorithms::j1Cost(200, 3600, 12), std::size_t{72200});  // S outer (cheaper)
    CHECK_EQ(JoinAlgorithms::j4Cost(3600, 200), std::size_t{11400});      // 3(B_R + B_S)
  }
  // Non-graded Quiz 5 Q4: when the smaller relation (200) fits in memory, block
  // nested-loop reads each relation once (bR + bS) and beats partition hash.
  {
    std::size_t bnlInMemory = JoinAlgorithms::j1Cost(200, 3600, 202);  // nB-2 >= bOuter
    CHECK_EQ(bnlInMemory, std::size_t{3800});                          // = B_R + B_S
    CHECK(bnlInMemory < JoinAlgorithms::j4Cost(200, 3600));            // beats 11400
  }

  // ========================================================================
  // Section 18.4 / 18.6.2 JOIN functional tests - all algorithms vs naive
  // ========================================================================
  {
    // Inner equijoin EMPLOYEE.Dno (attr 1) = DEPARTMENT.Dnumber (attr 0).
    JoinResult ref = JoinAlgorithms::naiveNestedLoop(emp, dept, 1, 0);
    CHECK_EQ(ref.tuples.size(), std::size_t{5});

    JoinResult j1 = JoinAlgorithms::j1BlockNestedLoop(emp, dept, 1, 0, 4);
    JoinResult j3 = JoinAlgorithms::j3SortMerge(emp, dept, 1, 0);
    JoinResult j4 = JoinAlgorithms::j4PartitionHash(emp, dept, 1, 0, 3);
    JoinResult jh = JoinAlgorithms::hybridHash(emp, dept, 1, 0, 3);
    HashIndex deptIdx(dept, 0);
    JoinResult j2 = JoinAlgorithms::j2IndexNestedLoop(emp, 1, deptIdx);

    std::vector<Tuple> r = sortedCopy(ref.tuples);
    CHECK(sortedCopy(j1.tuples) == r);
    CHECK(sortedCopy(j2.tuples) == r);
    CHECK(sortedCopy(j3.tuples) == r);
    CHECK(sortedCopy(j4.tuples) == r);
    CHECK(sortedCopy(jh.tuples) == r);

    // J1 counts the book's cost formula for this instance.
    CHECK_EQ(j1.blockAccesses, JoinAlgorithms::j1Cost(emp.numBlocks(), dept.numBlocks(), 4));
  }

  // Outer / semi / anti joins (pp. 679-681).
  {
    JoinResult left = JoinAlgorithms::leftOuter(emp, dept, 1, 0, 2);
    CHECK_EQ(left.tuples.size(), std::size_t{6});   // 5 inner + emp5 padded
    JoinResult right = JoinAlgorithms::rightOuter(emp, dept, 1, 0, 3);
    CHECK_EQ(right.tuples.size(), std::size_t{6});  // 5 inner + dept9 padded
    JoinResult full = JoinAlgorithms::fullOuter(emp, dept, 1, 0, 3, 2);
    CHECK_EQ(full.tuples.size(), std::size_t{7});   // 5 inner + emp5 + dept9
    JoinResult semi = JoinAlgorithms::semiJoin(emp, dept, 1, 0);
    CHECK_EQ(semi.tuples.size(), std::size_t{5});   // employees with a department
    JoinResult anti = JoinAlgorithms::antiJoin(emp, dept, 1, 0);
    CHECK_EQ(anti.tuples.size(), std::size_t{1});   // emp5 (Dno 7)
    CHECK(anti.tuples[0][0] == 5);
    // Theta join: EMPLOYEE.Dno > DEPARTMENT.Dnumber (non-equi).
    JoinResult theta = JoinAlgorithms::thetaJoin(emp, dept, 1, 0,
                                                 [](Value x, Value y) { return x > y; });
    JoinResult thetaRef = JoinAlgorithms::naiveNestedLoop(emp, dept, 1, 0);
    (void)thetaRef;
    // Count manually: Dno vs Dnumbers {1,4,5,9}; emp Dno 5 > {1,4}=2 each (x2 emps)=4,
    // Dno4 > {1}=1 (x2 emps)=2, Dno1 > {}=0, Dno7 > {1,4,5}=3. total 4+2+0+3 = 9.
    CHECK_EQ(theta.tuples.size(), std::size_t{9});
  }

  // ========================================================================
  // Section 18.5 PROJECT and set operations (pp. 676-678)
  // ========================================================================
  {
    // PROJECT EMPLOYEE on Dno (nonkey) -> distinct {1,4,5,7} = 4.
    std::vector<std::size_t> onDno = {1};
    std::vector<Tuple> bySort = ProjectSetOps::projectBySort(emp, onDno, false);
    std::vector<Tuple> byHash = ProjectSetOps::projectByHash(emp, onDno, false);
    std::set<Tuple> expected;
    for (const Tuple& t : emp.records()) expected.insert({t[1]});
    CHECK_EQ(bySort.size(), expected.size());
    CHECK_EQ(byHash.size(), expected.size());
    CHECK(sortedCopy(bySort) == std::vector<Tuple>(expected.begin(), expected.end()));
    CHECK(sortedCopy(byHash) == std::vector<Tuple>(expected.begin(), expected.end()));
    // PROJECT including a key keeps every tuple.
    std::vector<std::size_t> onSsn = {0};
    CHECK_EQ(ProjectSetOps::projectBySort(emp, onSsn, true).size(), std::size_t{6});
  }
  {
    BlockRelation R(2), S(2);
    for (Value v : {1, 2, 3, 4}) R.add({v});
    for (Value v : {3, 4, 5}) S.add({v});
    std::set<Tuple> uE, iE, dE;
    for (Value v : {1, 2, 3, 4, 5}) uE.insert({v});
    for (Value v : {3, 4}) iE.insert({v});
    for (Value v : {1, 2}) dE.insert({v});
    std::vector<Tuple> u(uE.begin(), uE.end()), ii(iE.begin(), iE.end()), d(dE.begin(), dE.end());
    CHECK(sortedCopy(ProjectSetOps::unionBySort(R, S)) == u);
    CHECK(sortedCopy(ProjectSetOps::unionByHash(R, S)) == u);
    CHECK(sortedCopy(ProjectSetOps::intersectBySort(R, S)) == ii);
    CHECK(sortedCopy(ProjectSetOps::intersectByHash(R, S)) == ii);
    CHECK(sortedCopy(ProjectSetOps::differenceBySort(R, S)) == d);
    CHECK(sortedCopy(ProjectSetOps::differenceByHash(R, S)) == d);
    // CARTESIAN PRODUCT: |R| * |S| = 4 * 3 = 12 records.
    CHECK_EQ(ProjectSetOps::cartesianProduct(R, S).size(), std::size_t{12});
  }

  // ========================================================================
  // Section 18.6.1 aggregates (pp. 678-679)
  // ========================================================================
  {
    CHECK(Aggregates::minScan(emp, 2).value() == 20000);
    CHECK(Aggregates::maxScan(emp, 2).value() == 60000);
    CHECK(Aggregates::sumScan(emp, 2) == 230000);
    CHECK_EQ(Aggregates::countScan(emp), std::size_t{6});
    CHECK_NEAR(Aggregates::avgScan(emp, 2), 230000.0 / 6.0, 1e-6);
    // MAX/MIN via the B+-tree rightmost/leftmost entry.
    SecondaryIndex salIdx(emp, 2, 2);
    CHECK(Aggregates::maxViaIndex(salIdx).value() == 60000);
    CHECK(Aggregates::minViaIndex(salIdx).value() == 20000);
    // GROUP BY Dno -> AVG(Salary), by sorting and by hashing must agree.
    auto bySort = Aggregates::groupByBySort(emp, 1, 2);
    auto byHash = Aggregates::groupByByHash(emp, 1, 2);
    CHECK_EQ(bySort.size(), std::size_t{4});
    CHECK(bySort == byHash);
    // Dno 1 -> 55000, Dno 4 -> 22500, Dno 5 -> 35000, Dno 7 -> 60000.
    CHECK(bySort[0].first == 1);
    CHECK_NEAR(bySort[0].second, 55000.0, 1e-6);
    CHECK_NEAR(bySort[1].second, 22500.0, 1e-6);
    CHECK_NEAR(bySort[2].second, 35000.0, 1e-6);
    CHECK_NEAR(bySort[3].second, 60000.0, 1e-6);
  }

  // ========================================================================
  // Section 18.7 pipelining vs materialization (pp. 681-683)
  // ========================================================================
  {
    Predicate selR = [](const Tuple& t) { return t[2] >= 25000; };  // SELECT on EMPLOYEE
    Predicate selS = [](const Tuple&) { return true; };             // SELECT on DEPARTMENT
    std::vector<std::size_t> proj = {0, 3};  // <emp.Ssn, dept.Dnumber> after concat
    std::vector<Tuple> piped =
        Pipeline::pipelinedSelectJoinProject(emp, dept, selR, selS, 1, 0, proj);
    std::vector<Tuple> matd =
        Pipeline::materializedSelectJoinProject(emp, dept, selR, selS, 1, 0, proj);
    CHECK_EQ(piped.size(), std::size_t{4});
    CHECK(sortedCopy(piped) == sortedCopy(matd));  // same result either way
  }

  return testing::summary("query_processing");
}
