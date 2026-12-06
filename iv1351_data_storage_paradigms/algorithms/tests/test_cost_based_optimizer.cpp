#include "../cost_based_optimizer.cpp"
#include "testing.cpp"

#include <string>
#include <vector>

using dbbook::costopt::AccessPath;
using dbbook::costopt::AttrRef;
using dbbook::costopt::AttributeStats;
using dbbook::costopt::Catalog;
using dbbook::costopt::CompOp;
using dbbook::costopt::CostBasedExampleQ2;
using dbbook::costopt::CostComponents;
using dbbook::costopt::ForeignKey;
using dbbook::costopt::Histogram;
using dbbook::costopt::IndexKind;
using dbbook::costopt::IndexStats;
using dbbook::costopt::InterTupleConstraint;
using dbbook::costopt::JoinCandidate;
using dbbook::costopt::JoinCostModel;
using dbbook::costopt::JoinOrderOptimizer;
using dbbook::costopt::JoinPlan;
using dbbook::costopt::JoinPredicate;
using dbbook::costopt::Predicate;
using dbbook::costopt::RelationStats;
using dbbook::costopt::SelectCondition;
using dbbook::costopt::SelectCostModel;
using dbbook::costopt::SelectivityEstimator;
using dbbook::costopt::SemanticOptimizer;
using dbbook::costopt::SpjQuery;

namespace {

// Section 19.4.1 (p. 716): EMPLOYEE with rE = 10,000, bE = 2,000, bfrE = 5 and its access paths.
RelationStats employee1941() {
  RelationStats e("EMPLOYEE", 10000, 2000, 5);
  e.addAttribute(AttributeStats("Ssn", 10000, 0, 0, true))
      .addAttribute(AttributeStats("Salary", 500, 0, 0))  // sSalary = 20, slSalary = 0.002
      .addAttribute(AttributeStats("Dno", 125, 1, 125))   // NDV(Dno, EMPLOYEE) = 125
      .addAttribute(AttributeStats("Sex", 2))
      .addIndex(IndexStats("IDX_SALARY", {"Salary"}, IndexKind::Clustering, 3))
      .addIndex(IndexStats("IDX_SSN", {"Ssn"}, IndexKind::SecondaryBTree, 4, 0, true))
      .addIndex(IndexStats("IDX_DNO", {"Dno"}, IndexKind::SecondaryBTree, 2, 4))
      .addIndex(IndexStats("IDX_SEX", {"Sex"}, IndexKind::SecondaryBTree, 1));
  return e;
}

// Section 19.5.2 (p. 720): DEPARTMENT with rD = 125, bD = 13, primary index on Dnumber
// (x = 1) and secondary index on Mgr_ssn (x = 2, s = 1).
RelationStats department1952() {
  RelationStats d("DEPARTMENT", 125, 13);
  d.addAttribute(AttributeStats("Dnumber", 125, 1, 125, true))
      .addAttribute(AttributeStats("Mgr_ssn", 125, 0, 0, true))
      .addIndex(IndexStats("IDX_DNUMBER", {"Dnumber"}, IndexKind::Primary, 1, 0, true))
      .addIndex(IndexStats("IDX_MGR", {"Mgr_ssn"}, IndexKind::SecondaryBTree, 2, 0, true));
  return d;
}

double costOf(const std::vector<AccessPath>& paths, const std::string& method) {
  for (const AccessPath& p : paths)
    if (p.method == method) return p.cost;
  return -1;
}

double costOf(const std::vector<JoinCandidate>& cands, const std::string& method, const std::string& outer) {
  for (const JoinCandidate& c : cands)
    if (c.method == method && c.outer == outer) return c.cost;
  return -1;
}

void testCatalogAndSelectivity() {
  // Section 19.3.2 (p. 712) and Section 19.4.1 (p. 716): sl and s.
  RelationStats e = employee1941();
  CHECK_NEAR(e.bfr, 5, 1e-12);
  CHECK_NEAR(e.attribute("Salary").selectivity(e.r), 0.002, 1e-12);
  CHECK_NEAR(e.selectionCardinality("Salary"), 20, 1e-12);
  CHECK_NEAR(e.attribute("Ssn").selectivity(e.r), 0.0001, 1e-12);
  CHECK_NEAR(e.selectionCardinality("Ssn"), 1, 1e-12);
  CHECK_NEAR(SelectivityEstimator::equalityOnNonKey(125), 0.008, 1e-12);
  CHECK_NEAR(SelectivityEstimator::selectionCardinality(0.008, 10000), 80, 1e-9);
  CHECK_NEAR(e.selectionCardinality("Dno"), 80, 1e-12);
  CHECK_NEAR(e.selectionCardinality("Sex"), 5000, 1e-12);
  CHECK_NEAR(SelectivityEstimator::equalityOnKey(10000), 0.0001, 1e-12);
  CHECK(e.isKeyAttribute("Ssn"));
  CHECK(!e.isKeyAttribute("Dno"));
  CHECK_EQ(e.indexesOn("Dno").size(), std::size_t{1});

  Catalog cat;
  cat.add(e).add(department1952());
  CHECK_EQ(cat.size(), std::size_t{2});
  CHECK(cat.has("DEPARTMENT"));
  CHECK_NEAR(cat.get("DEPARTMENT").b, 13, 1e-12);

  // Range under the uniform assumption (p. 713, 715).
  CHECK_NEAR(SelectivityEstimator::greaterThan(5, 1, 125), 120.0 / 124.0, 1e-12);
  CHECK_NEAR(SelectivityEstimator::lessThan(32, 1, 125), 31.0 / 124.0, 1e-12);
  CHECK_NEAR(SelectivityEstimator::between(26, 50, 1, 125), 24.0 / 124.0, 1e-12);
  CHECK_NEAR(SelectivityEstimator::greaterThan(200, 1, 125), 0, 1e-12);
  CHECK_NEAR(SelectivityEstimator::defaultRange(), 0.5, 1e-12);
  // Conjunction / disjunction under independence.
  CHECK_NEAR(SelectivityEstimator::conjunction({0.008, 0.5, 0.5}), 0.002, 1e-12);
  CHECK_NEAR(SelectivityEstimator::disjunction({0.5, 0.5}), 0.75, 1e-12);
  CHECK_NEAR(SelectivityEstimator::disjunction({0.008}), 0.008, 1e-12);

  // Section 19.7.2 (pp. 729-730).
  CHECK_NEAR(SelectivityEstimator::projectionSize(10000), 10000, 1e-12);
  CHECK_NEAR(SelectivityEstimator::projectionDistinctSize(125), 125, 1e-12);
  CHECK_NEAR(SelectivityEstimator::aggregationSize(125), 125, 1e-12);
  CHECK_NEAR(SelectivityEstimator::intersectionUpperBound(300, 200), 200, 1e-12);
  CHECK_NEAR(SelectivityEstimator::unionUpperBound(300, 200), 500, 1e-12);
  CHECK_NEAR(SelectivityEstimator::leftOuterJoinSize(10000, 20), 10020, 1e-12);
  CHECK_NEAR(SelectivityEstimator::fullOuterJoinSize(10000, 20, 5), 10025, 1e-12);

  // Figure 19.6(c) Blevel conversion (p. 727-728): x = Blevel + 1 = 2.
  IndexStats ploc = IndexStats::fromFigure19_6("PROJ_PLOC", "Plocation", false, 1, 4, 200);
  CHECK_NEAR(ploc.x, 2, 1e-12);
  CHECK_NEAR(ploc.bI1, 4, 1e-12);

  // Section 19.3.1 (pp. 711-712): disk access only.
  CostComponents cc;
  cc.accessCost = 82;
  cc.computationCost = 1000;
  CHECK_NEAR(cc.weighted(1, 0, 0, 0, 0), 82, 1e-12);
}

void testHistograms() {
  // Section 19.3.3 (p. 713), Figure 19.4 buckets (salary ranges 30k-40k ... 200k-500k).
  // The bar heights are not legible in the extracted text; the counts are illustrative.
  Histogram h({{30000, 40000, 200, 0},
               {40000, 70000, 600, 0},
               {70000, 120000, 500, 0},
               {120000, 200000, 300, 0},
               {200000, 500000, 100, 0}});
  CHECK_NEAR(h.total(), 1700, 1e-9);
  // 100k <= Salary < 150k: 500 * 20/50 + 300 * 30/80 = 200 + 112.5.
  CHECK_NEAR(h.estimateRange(100000, 150000), 312.5, 1e-9);
  CHECK_NEAR(SelectivityEstimator::fromHistogramRange(h, 100000, 150000), 312.5 / 1700, 1e-12);
  // Without a histogram: uniform over [30k, 500k] (p. 713) gives a different estimate.
  CHECK_NEAR(SelectivityEstimator::between(100000, 150000, 30000, 500000) * 1700, 1700.0 * 50 / 470, 1e-9);
  CHECK_NEAR(h.estimateGreater(200000), 100, 1e-9);
  CHECK_NEAR(h.estimateLess(40000), 200, 1e-9);

  // Equi-width: 3 equal subranges of [1, 10].
  std::vector<double> v{1, 1, 1, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  Histogram w = Histogram::equiWidth(v, 3);
  CHECK_EQ(w.buckets().size(), std::size_t{3});
  CHECK_NEAR(w.buckets()[0].count, 7, 1e-12);
  CHECK_NEAR(w.buckets()[0].ndv, 3, 1e-12);
  CHECK_NEAR(w.buckets()[1].count, 3, 1e-12);
  CHECK_NEAR(w.buckets()[2].count, 4, 1e-12);
  CHECK_NEAR(w.estimateEquals(1), 7.0 / 3.0, 1e-12);  // uniform within bucket (true: 5)

  // Equi-height: about the same number of records per bucket, duplicates kept together.
  Histogram e2 = Histogram::equiHeight(v, 2);
  CHECK_EQ(e2.buckets().size(), std::size_t{2});
  CHECK_NEAR(e2.buckets()[0].count, 7, 1e-12);
  CHECK_NEAR(e2.buckets()[1].count, 7, 1e-12);
  Histogram e4 = Histogram::equiHeight(v, 4);
  CHECK_EQ(e4.buckets().size(), std::size_t{4});
  CHECK_NEAR(e4.buckets()[0].count, 5, 1e-12);
  CHECK_NEAR(e4.buckets()[1].count, 2, 1e-12);
  CHECK_NEAR(e4.buckets()[2].count, 4, 1e-12);
  CHECK_NEAR(e4.buckets()[3].count, 3, 1e-12);
  CHECK_NEAR(e4.estimateEquals(1), 5, 1e-12);  // the frequent value has its own bucket
  CHECK_NEAR(SelectivityEstimator::fromHistogramEquals(e4, 1), 5.0 / 14.0, 1e-12);
}

void testSelectCostFormulas() {
  // Section 19.4 (pp. 714-715) formulas.
  CHECK_NEAR(SelectCostModel::cS1a(2000), 2000, 1e-12);
  CHECK_NEAR(SelectCostModel::cS1b(2000), 1000, 1e-12);
  CHECK_NEAR(SelectCostModel::cS1b(2000, false), 2000, 1e-12);
  CHECK_NEAR(SelectCostModel::cS2(2000, 1, 5), 11, 1e-12);   // log2 b for a key
  CHECK_NEAR(SelectCostModel::cS2(2000, 80, 5), 26, 1e-12);  // 11 + 16 - 1
  CHECK_NEAR(SelectCostModel::cS3a(4), 5, 1e-12);
  CHECK_NEAR(SelectCostModel::cS3b(), 1, 1e-12);
  CHECK_NEAR(SelectCostModel::cS3b(true), 2, 1e-12);
  CHECK_NEAR(SelectCostModel::cS4(3, 2000), 1003, 1e-12);
  CHECK_NEAR(SelectCostModel::cS4WithSelectivity(3, 2000, 0.1), 203, 1e-12);
  CHECK_NEAR(SelectCostModel::cS5(3, 20, 5), 7, 1e-12);
  CHECK_NEAR(SelectCostModel::cS6aKey(4), 5, 1e-12);
  CHECK_NEAR(SelectCostModel().cS6aNonKey(2, 80), 83, 1e-12);       // x + 1 + s
  CHECK_NEAR(SelectCostModel(false).cS6aNonKey(2, 80), 82, 1e-12);  // worked example x + s
  CHECK_NEAR(SelectCostModel::cS6b(2, 4, 10000), 5004, 1e-12);
  CHECK_NEAR(SelectCostModel::cS6bWithSelectivity(2, 4, 10000, 0.1), 1002.4, 1e-9);
  // S9 bitmap, Zipcode with five values: sZipcode = 2,000 => cost 2,000 (p. 717).
  CHECK_NEAR(SelectCostModel::cS9(10000.0 / 5), 2000, 1e-12);
}

void testSelectExample1941() {
  // Section 19.4.1 (pp. 716-717), worked-example convention CS6a = x + s.
  RelationStats e = employee1941();
  SelectCostModel book(false);

  // OP1: sigma Ssn='123456789': CS6a = 4 + 1 = 5 chosen over CS1b = 1,000.
  std::vector<SelectCondition> op1{{"Ssn", CompOp::Eq, 123456789}};
  auto p1 = book.enumerateAccessPaths(e, op1);
  CHECK_NEAR(costOf(p1, "S1b"), 1000, 1e-12);
  CHECK_NEAR(costOf(p1, "S6a"), 5, 1e-12);
  AccessPath c1 = book.chooseAccessPath(e, op1);
  CHECK_EQ(c1.method, std::string("S6a"));
  CHECK_EQ(c1.indexName, std::string("IDX_SSN"));

  // OP2: sigma Dno>5: CS1a = 2,000 vs CS6b = 2 + 4/2 + 10,000/2 = 5,004 => linear search.
  std::vector<SelectCondition> op2{{"Dno", CompOp::Gt, 5}};
  auto p2 = book.enumerateAccessPaths(e, op2);
  CHECK_NEAR(costOf(p2, "S1a"), 2000, 1e-12);
  CHECK_NEAR(costOf(p2, "S6b"), 5004, 1e-12);
  CHECK_EQ(book.chooseAccessPath(e, op2).method, std::string("S1a"));

  // OP3: sigma Dno=5: CS1a = 2,000 vs CS6a = 2 + 80 = 82 => S6a.
  std::vector<SelectCondition> op3{{"Dno", CompOp::Eq, 5}};
  auto p3 = book.enumerateAccessPaths(e, op3);
  CHECK_NEAR(costOf(p3, "S1a"), 2000, 1e-12);
  CHECK_NEAR(costOf(p3, "S6a"), 82, 1e-12);
  CHECK_EQ(book.chooseAccessPath(e, op3).method, std::string("S6a"));
  // With the CS6a formula's +1 pointer block: 83.
  CHECK_NEAR(SelectCostModel().chooseAccessPath(e, op3).cost, 83, 1e-12);

  // OP4: Dno=5 AND Salary>30000 AND Sex='F': 2,000 / 82 / 1,003 / 5,001 => S6a on Dno.
  std::vector<SelectCondition> op4{{"Dno", CompOp::Eq, 5}, {"Salary", CompOp::Gt, 30000}, {"Sex", CompOp::Eq, 0}};
  auto p4 = book.enumerateAccessPaths(e, op4);
  CHECK_EQ(p4.size(), std::size_t{4});
  CHECK_NEAR(p4[0].cost, 2000, 1e-12);
  CHECK_EQ(p4[0].method, std::string("S1a"));
  CHECK_NEAR(p4[1].cost, 82, 1e-12);
  CHECK_EQ(p4[2].method, std::string("S4"));
  CHECK_NEAR(p4[2].cost, 1003, 1e-12);
  CHECK_NEAR(p4[3].cost, 5001, 1e-12);
  AccessPath c4 = book.chooseAccessPath(e, op4);
  CHECK_EQ(c4.method, std::string("S6a"));
  CHECK_EQ(c4.indexName, std::string("IDX_DNO"));
  CHECK_EQ(c4.conditionIndex, 0);

  // Zipcode bitmap (p. 717): five zip codes, S9 cost 2,000.
  RelationStats z = e;
  z.addAttribute(AttributeStats("Zipcode", 5)).addIndex(IndexStats("BM_ZIP", {"Zipcode"}, IndexKind::Bitmap, 0));
  CHECK_NEAR(costOf(book.enumerateAccessPaths(z, {{"Zipcode", CompOp::Eq, 30332}}), "S9"), 2000, 1e-12);

  // Other access paths: S2 on an ordered file, S3a/S3b/S5, S8 composite.
  RelationStats o = e;
  o.orderingAttribute = "Ssn";
  CHECK_NEAR(costOf(book.enumerateAccessPaths(o, op1), "S2"), 11, 1e-12);
  CHECK_NEAR(costOf(book.enumerateAccessPaths(e, {{"Salary", CompOp::Eq, 40000}}), "S5"), 7, 1e-12);
  RelationStats hsh = e;
  hsh.indexes.clear();
  hsh.addIndex(IndexStats("H_SSN", {"Ssn"}, IndexKind::StaticHash, 0, 0, true))
      .addIndex(IndexStats("P_SSN", {"Ssn"}, IndexKind::Primary, 3, 0, true))
      .addIndex(IndexStats("C_DNO_SEX", {"Dno", "Sex"}, IndexKind::SecondaryBTree, 2, 0, false, 250));
  CHECK_NEAR(costOf(book.enumerateAccessPaths(hsh, op1), "S3b"), 1, 1e-12);
  CHECK_NEAR(costOf(book.enumerateAccessPaths(hsh, op1), "S3a"), 4, 1e-12);
  // S8: composite (Dno, Sex), s = 10,000 / 250 = 40, cost x + s = 42.
  auto p8 = book.enumerateAccessPaths(hsh, {{"Dno", CompOp::Eq, 5}, {"Sex", CompOp::Eq, 0}});
  CHECK_NEAR(costOf(p8, "S8"), 42, 1e-12);
  CHECK_EQ(book.chooseAccessPath(hsh, {{"Dno", CompOp::Eq, 5}, {"Sex", CompOp::Eq, 0}}).method, std::string("S8"));
}

void testJoinSelectivity() {
  // Section 19.5 (pp. 717-718) and footnote 11 (p. 720): js = 1/max(125,125) = 1/125 = 1/|DEPARTMENT|.
  CHECK_NEAR(SelectivityEstimator::joinSelectivity(125, 125), 1.0 / 125, 1e-15);
  CHECK_NEAR(SelectivityEstimator::keyForeignKeyNotNull(125), 1.0 / 125, 1e-15);
  CHECK_NEAR(SelectivityEstimator::upperBoundAKeyOfR(125), 1.0 / 125, 1e-15);
  CHECK_NEAR(SelectivityEstimator::upperBoundBKeyOfS(10000), 1.0 / 10000, 1e-15);
  CHECK_NEAR(SelectivityEstimator::cartesianSelectivity(), 1, 1e-15);
  // Result of a NOT NULL FK join contains |S| = |EMPLOYEE| records.
  CHECK_NEAR(SelectivityEstimator::joinCardinality(1.0 / 125, 125, 10000), 10000, 1e-9);
  CHECK_NEAR(SelectivityEstimator::joinSelectivity(50, 10000), 1.0 / 10000, 1e-15);
  // Section 19.5.1 (pp. 719-720): semi-join and anti-join.
  CHECK_NEAR(SelectivityEstimator::semiJoinSelectivity(50, 200), 0.25, 1e-15);
  CHECK_NEAR(SelectivityEstimator::semiJoinSelectivity(400, 200), 1, 1e-15);
  CHECK_NEAR(SelectivityEstimator::antiJoinSelectivity(50, 200), 0.75, 1e-15);
  CHECK_NEAR(SelectivityEstimator::semiOrAntiJoinCardinality(1000, 0.25), 250, 1e-12);
}

void testJoinExample1952() {
  // Section 19.5.2 (pp. 720-721): OP6 EMPLOYEE join_{Dno=Dnumber} DEPARTMENT,
  // jsOP6 = 1/125, bfrED = 4, worked-example convention (x + s).
  RelationStats e = employee1941();
  RelationStats d = department1952();
  const double js = 1.0 / 125;
  CHECK_NEAR(JoinCostModel::resultWriteCost(js, 10000, 125, 4), 2500, 1e-9);
  // Case 1: J1, EMPLOYEE outer = 30,500.
  CHECK_NEAR(JoinCostModel::cJ1(2000, 13, js, 10000, 125, 4), 30500, 1e-9);
  // Case 2: J1, DEPARTMENT outer = 28,513.
  CHECK_NEAR(JoinCostModel::cJ1(13, 2000, js, 125, 10000, 4), 28513, 1e-9);
  // Case 2 with nB = 15: whole DEPARTMENT in memory, 4,513; with nB = 10: 6,513.
  CHECK_NEAR(JoinCostModel::cJ1(13, 2000, js, 125, 10000, 4, 15), 4513, 1e-9);
  CHECK_NEAR(JoinCostModel::cJ1(13, 2000, js, 125, 10000, 4, 10), 6513, 1e-9);
  // Case 3: J2c, EMPLOYEE outer, primary index on Dnumber (x = 1) = 24,500.
  CHECK_NEAR(JoinCostModel::cJ2c(2000, 10000, 1, js, 125, 4), 24500, 1e-9);
  // Case 4: J2a, DEPARTMENT outer, secondary index on Dno: 13 + 125*(2 + 80) + 2,500 = 12,763.
  JoinCostModel book(false);
  CHECK_NEAR(book.cJ2a(13, 125, 2, 80, js, 10000, 4), 12763, 1e-9);
  CHECK_NEAR(JoinCostModel().cJ2a(13, 125, 2, 80, js, 10000, 4), 12888, 1e-9);  // formula: x + 1 + sB
  // Case 5: J4 = 3*(13 + 2,000) + 2,500 = 8,539.
  CHECK_NEAR(JoinCostModel::cJ4(13, 2000, js, 125, 10000, 4), 8539, 1e-9);

  // The same five cases enumerated from the catalog, and the choice (case 5).
  auto cands = book.enumerateJoinMethods(e, "Dno", d, "Dnumber", js, 4);
  CHECK_EQ(cands.size(), std::size_t{5});
  CHECK_NEAR(costOf(cands, "J1", "EMPLOYEE"), 30500, 1e-9);
  CHECK_NEAR(costOf(cands, "J1", "DEPARTMENT"), 28513, 1e-9);
  CHECK_NEAR(costOf(cands, "J2c", "EMPLOYEE"), 24500, 1e-9);
  CHECK_NEAR(costOf(cands, "J2a", "DEPARTMENT"), 12763, 1e-9);
  CHECK_NEAR(costOf(cands, "J4", "EMPLOYEE"), 8539, 1e-9);
  JoinCandidate best = book.chooseJoinMethod(e, "Dno", d, "Dnumber", js, 4);
  CHECK_EQ(best.method, std::string("J4"));
  CHECK_NEAR(best.cost, 8539, 1e-9);
  // With nB = 10 buffers, case 2 (6,513) beats case 4 (12,763), J4 still lowest.
  CHECK_NEAR(costOf(book.enumerateJoinMethods(e, "Dno", d, "Dnumber", js, 4, 10), "J1", "DEPARTMENT"), 6513, 1e-9);

  // Remaining J formulas (pp. 718-719).
  CHECK_NEAR(JoinCostModel::cJ2b(13, 125, 2, 80, 5, js, 10000, 4), 13 + 125 * (2 + 16) + 2500, 1e-9);
  CHECK_NEAR(JoinCostModel::cJ2d(2000, 10000, 1, js, 125, 4), 14500, 1e-9);
  CHECK_NEAR(JoinCostModel::cJ3a(2000, 13, js, 10000, 125, 4), 4513, 1e-9);
  // Section 18.2 sort cost with nB = 3: b = 13 -> nR = 5, dM = 2, 3 passes: 26 + 78.
  CHECK_NEAR(JoinCostModel::sortCost(13, 3), 104, 1e-9);
  CHECK_NEAR(JoinCostModel::cJ3(2000, 13, js, 10000, 125, 4, true, false, 3), 4513 + 104, 1e-9);
  // Sorted files enable J3a in the enumeration.
  RelationStats es = e, ds = d;
  es.orderingAttribute = "Dno";
  ds.orderingAttribute = "Dnumber";
  JoinCandidate sorted = book.chooseJoinMethod(es, "Dno", ds, "Dnumber", js, 4);
  CHECK_EQ(sorted.method, std::string("J3a"));
  CHECK_NEAR(sorted.cost, 4513, 1e-9);
}

void testTable191() {
  // Table 19.1 (p. 722).
  const double leftDeep[] = {2, 6, 24, 120, 720, 5040};
  const double shapes[] = {1, 2, 5, 14, 42, 132};
  const double bushy[] = {2, 12, 120, 1680, 30240, 665280};
  for (unsigned n = 2; n <= 7; ++n) {
    CHECK_NEAR(JoinOrderOptimizer::leftDeepTrees(n), leftDeep[n - 2], 1e-9);
    CHECK_NEAR(JoinOrderOptimizer::bushyShapes(n), shapes[n - 2], 1e-9);
    CHECK_NEAR(JoinOrderOptimizer::bushyTrees(n), bushy[n - 2], 1e-9);
  }
}

void testCostBasedExample196() {
  // Section 19.6 (pp. 726-728), Figure 19.6.
  Catalog cat = CostBasedExampleQ2::figure19_6();
  CHECK_NEAR(cat.get("PROJECT").bfr, 20, 1e-12);
  CHECK_NEAR(cat.get("EMPLOYEE").indexesOn("Ssn").front()->x, 2, 1e-12);

  // The four left-deep orders without CARTESIAN PRODUCT, in the book's order (pp. 726-727).
  auto orders = CostBasedExampleQ2::joinOrdersWithoutCartesian();
  CHECK_EQ(orders.size(), std::size_t{4});
  const char* expected[4][3] = {{"PROJECT", "DEPARTMENT", "EMPLOYEE"},
                                {"DEPARTMENT", "PROJECT", "EMPLOYEE"},
                                {"DEPARTMENT", "EMPLOYEE", "PROJECT"},
                                {"EMPLOYEE", "DEPARTMENT", "PROJECT"}};
  for (std::size_t i = 0; i < orders.size() && i < 4; ++i)
    for (std::size_t k = 0; k < 3; ++k) CHECK_EQ(orders[i][k], std::string(expected[i][k]));
  CHECK_EQ(CostBasedExampleQ2::optimizer(cat).enumerateLeftDeepOrders(false).size(), std::size_t{6});

  // Join order (1), materialized.
  auto q = CostBasedExampleQ2::joinOrder1();
  CHECK_NEAR(q.selectionIndexCost, 12, 1e-12);  // 2 index + 10 data blocks
  CHECK_NEAR(q.selectionScanCost, 100, 1e-12);  // table scan
  CHECK_EQ(q.selection.indexName, std::string("PROJ_PLOC"));  // index access chosen
  CHECK_NEAR(q.temp1Rows, 10, 1e-12);
  CHECK_NEAR(q.temp1Bfr, 20, 1e-12);
  CHECK_NEAR(q.temp1Blocks, 1, 1e-12);
  CHECK_NEAR(q.join1ReadCost, 6, 1e-12);  // "six block accesses"
  CHECK_NEAR(q.temp2Rows, 10, 1e-9);      // Dnumber is the key of DEPARTMENT
  CHECK_NEAR(q.temp2Blocks, 2, 1e-12);
  CHECK_NEAR(q.join1Cost, 8, 1e-9);       // 6 + writing TEMP2
  CHECK_NEAR(q.join2Cost, 32, 1e-9);      // 10 lookups * 3 + 2 blocks of TEMP2
  CHECK_NEAR(q.total, 53, 1e-9);          // 12 + 1 + 8 + 32

  // DP over Q2 after the selection (PROJECT reduced to TEMP1): equals brute force.
  Catalog after = cat;
  after.add(cat.get("PROJECT").afterSelection(10));
  CHECK_NEAR(after.get("PROJECT").b, 1, 1e-12);
  for (double nB : {3.0, 10.0}) {
    for (bool avoid : {true, false}) {
      JoinOrderOptimizer opt = CostBasedExampleQ2::optimizer(after, nB, false);
      JoinPlan dp = opt.dynamicProgramming(avoid);
      JoinPlan bf = opt.bruteForce(avoid);
      CHECK(dp.valid && bf.valid);
      CHECK_NEAR(dp.cost, bf.cost, 1e-6);
      CHECK_NEAR(opt.evaluateOrder(dp.order).cost, dp.cost, 1e-6);
      if (avoid) CHECK(!dp.hasCartesianStep());
    }
  }
}

void testDynamicProgramming() {
  // Four relations (COMPANY-like statistics, chosen for the test), cyclic query graph.
  RelationStats e("EMPLOYEE", 10000, 2000, 5);
  e.addAttribute(AttributeStats("Ssn", 10000, 0, 0, true))
      .addAttribute(AttributeStats("Dno", 125))
      .addIndex(IndexStats("E_DNO", {"Dno"}, IndexKind::SecondaryBTree, 2, 4))
      .addIndex(IndexStats("E_SSN", {"Ssn"}, IndexKind::SecondaryBTree, 4, 0, true));
  RelationStats d("DEPARTMENT", 125, 13);
  d.addAttribute(AttributeStats("Dnumber", 125, 0, 0, true))
      .addIndex(IndexStats("D_DNUMBER", {"Dnumber"}, IndexKind::Primary, 1, 0, true));
  RelationStats p("PROJECT", 2000, 100, 20);
  p.addAttribute(AttributeStats("Pnumber", 2000, 0, 0, true))
      .addAttribute(AttributeStats("Dnum", 125))
      .addIndex(IndexStats("P_PNUMBER", {"Pnumber"}, IndexKind::StaticHash, 0, 0, true));
  RelationStats w("WORKS_ON", 30000, 1000, 30);
  w.addAttribute(AttributeStats("Essn", 10000))
      .addAttribute(AttributeStats("Pno", 2000))
      .addIndex(IndexStats("W_ESSN", {"Essn"}, IndexKind::Clustering, 2));
  std::vector<JoinPredicate> preds{{"EMPLOYEE", "Dno", "DEPARTMENT", "Dnumber", 0},
                                   {"PROJECT", "Dnum", "DEPARTMENT", "Dnumber", 0},
                                   {"WORKS_ON", "Essn", "EMPLOYEE", "Ssn", 0},
                                   {"WORKS_ON", "Pno", "PROJECT", "Pnumber", 0}};
  for (double nB : {3.0, 10.0}) {
    JoinOrderOptimizer opt({e, d, p, w}, preds, nB);
    CHECK_NEAR(opt.predicates()[0].js, 1.0 / 125, 1e-15);
    CHECK_EQ(opt.enumerateLeftDeepOrders(false).size(), std::size_t{24});
    for (bool avoid : {true, false}) {
      JoinPlan dp = opt.dynamicProgramming(avoid);
      JoinPlan bf = opt.bruteForce(avoid);
      CHECK(dp.valid);
      CHECK_EQ(dp.order.size(), std::size_t{4});
      CHECK_EQ(dp.steps.size(), std::size_t{3});
      CHECK_NEAR(dp.cost, bf.cost, 1e-6);
      CHECK_NEAR(opt.evaluateOrder(dp.order).cost, dp.cost, 1e-6);
      if (avoid) CHECK(!dp.hasCartesianStep());
      // DP optimum over all left-deep orders.
      bool noneCheaper = true;
      for (const auto& ord : opt.enumerateLeftDeepOrders(avoid))
        if (opt.evaluateOrder(ord).cost < dp.cost - 1e-6) noneCheaper = false;
      CHECK(noneCheaper);
    }
  }

  // Cartesian heuristic (p. 724): A - BIG - C with tiny A and C. Without the heuristic a
  // Cartesian product A x C is cheapest; with it, the DP never picks one.
  RelationStats a("A", 10, 1, 10), c("C", 10, 1, 10), big("BIG", 100000, 10000, 10);
  a.addAttribute(AttributeStats("k", 10, 0, 0, true));
  c.addAttribute(AttributeStats("k", 10, 0, 0, true));
  big.addAttribute(AttributeStats("a", 10)).addAttribute(AttributeStats("c", 10));
  JoinOrderOptimizer opt({a, big, c}, {{"A", "k", "BIG", "a", 0}, {"C", "k", "BIG", "c", 0}});
  JoinPlan unrestricted = opt.dynamicProgramming(false);
  JoinPlan heur = opt.dynamicProgramming(true);
  CHECK(unrestricted.hasCartesianStep());
  CHECK_NEAR(unrestricted.cost, 60082, 1e-6);  // A x C (22) then hash join with BIG (60,060)
  CHECK_NEAR(unrestricted.cost, opt.bruteForce(false).cost, 1e-6);
  CHECK(!heur.hasCartesianStep());
  CHECK_NEAR(heur.cost, 100001, 1e-6);  // A join BIG (30,001) then join C (70,000)
  CHECK_NEAR(heur.cost, opt.bruteForce(true).cost, 1e-6);
  CHECK_EQ(heur.order[1], std::string("BIG"));
  CHECK_EQ(opt.enumerateLeftDeepOrders(true).size(), std::size_t{4});
}

void testSemanticOptimization() {
  // Section 19.10 (p. 737): "no employee can earn more than his or her direct supervisor".
  SemanticOptimizer so;
  so.addConstraint(InterTupleConstraint{"EMPLOYEE", "Super_ssn", "Ssn", "Salary", CompOp::Le, "Salary"});
  SpjQuery q;
  q.from = {{"EMPLOYEE", "E"}, {"EMPLOYEE", "M"}};
  q.select = {{"E", "Lname"}, {"M", "Lname"}};
  q.where = {Predicate::attrAttr({"E", "Super_ssn"}, CompOp::Eq, {"M", "Ssn"}),
             Predicate::attrAttr({"E", "Salary"}, CompOp::Gt, {"M", "Salary"})};
  CHECK(so.provesEmpty(q));
  // Same condition written the other way round.
  SpjQuery q2 = q;
  q2.where[1] = Predicate::attrAttr({"M", "Salary"}, CompOp::Lt, {"E", "Salary"});
  CHECK(so.provesEmpty(q2));
  // Employees earning less than their supervisor: not provably empty.
  SpjQuery q3 = q;
  q3.where[1] = Predicate::attrAttr({"E", "Salary"}, CompOp::Lt, {"M", "Salary"});
  CHECK(!so.provesEmpty(q3));
  CHECK(SemanticOptimizer::contradicts(CompOp::Le, CompOp::Gt));
  CHECK(!SemanticOptimizer::contradicts(CompOp::Le, CompOp::Ge));
  CHECK(SemanticOptimizer::contradicts(CompOp::Eq, CompOp::Ne));

  // p. 738: EMPLOYEE.Dno references DEPARTMENT.Dnumber => remove DEPARTMENT.
  so.addForeignKey(ForeignKey{"EMPLOYEE", "Dno", "DEPARTMENT", "Dnumber"});
  SpjQuery j;
  j.from = {{"EMPLOYEE", "EMPLOYEE"}, {"DEPARTMENT", "DEPARTMENT"}};
  j.select = {{"EMPLOYEE", "Lname"}, {"EMPLOYEE", "Salary"}};
  j.where = {Predicate::attrAttr({"EMPLOYEE", "Dno"}, CompOp::Eq, {"DEPARTMENT", "Dnumber"}),
             Predicate::attrConst({"EMPLOYEE", "Salary"}, CompOp::Gt, 100000)};
  SpjQuery r = so.eliminateRedundantJoins(j);
  CHECK_EQ(r.from.size(), std::size_t{1});
  CHECK_EQ(r.from[0].relation, std::string("EMPLOYEE"));
  CHECK_EQ(r.where.size(), std::size_t{2});
  CHECK(r.where[0].kind == Predicate::Kind::IsNotNull);
  CHECK_EQ(r.where[0].left.attribute, std::string("Dno"));
  CHECK(r.where[1].kind == Predicate::Kind::AttrConst);
  // Not removable if a DEPARTMENT attribute is selected.
  SpjQuery j2 = j;
  j2.select.push_back({"DEPARTMENT", "Dname"});
  CHECK_EQ(so.eliminateRedundantJoins(j2).from.size(), std::size_t{2});
}

}  // namespace

int main() {
  testCatalogAndSelectivity();
  testHistograms();
  testSelectCostFormulas();
  testSelectExample1941();
  testJoinSelectivity();
  testJoinExample1952();
  testTable191();
  testCostBasedExample196();
  testDynamicProgramming();
  testSemanticOptimization();
  return testing::summary("cost_based_optimizer");
}
