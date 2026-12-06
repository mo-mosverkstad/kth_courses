// ============================================================================
// cost_based_optimizer.cpp
//
// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 19 - Query Optimization, Sections 19.3 to 19.10 (printed pages 710-738):
// the cost-based half of query optimization. Query trees and heuristic
// rewriting (Sections 19.1-19.2) are NOT part of this module.
//
// Include-only module (no header). All costs are in block accesses (the "access
// cost to secondary storage" component, Section 19.3.1, p. 711-712).
//
// Implemented formulas / algorithms (book label -> where):
//
//   19.3.1 Cost components (pp. 711-712) ........... CostComponents
//   19.3.2 Catalog information (p. 712): r, b, bfr, x, bI1, NDV(A,R), sl, s = sl*r
//          ......................................... Catalog / RelationStats / AttributeStats / IndexStats
//   19.3.3 Histograms, equi-width and equi-height, uniform within bucket (p. 713)
//          ......................................... Histogram
//   Selectivity / result size (pp. 712-715, 717-720, 729-730) ... SelectivityEstimator
//     equality on key s = 1, nonkey s = r/NDV (p. 712, 716)
//     range under uniform distribution (p. 713, 715), histogram refinement (p. 714-715)
//     conjunction / disjunction (independence; see notes at the functions)
//     js = |R join S| / (|R|*|S|), js = 1/max(NDV(A,R), NDV(B,S)), key/FK cases,
//     jc = js*|R|*|S| (pp. 717-718)
//     semi-join js = MIN(1, NDV(Y,T2)/NDV(X,T1)), jc = |T1|*js (pp. 719-720)
//     anti-join js = 1 - MIN(1, NDV(T2.y)/NDV(T1.x)), jc = |T1|*js (p. 720)
//     19.7.2 size of projection, set operations, aggregation, outer join (pp. 729-730)
//   19.4 SELECT cost functions (pp. 714-715) ....... SelectCostModel
//     CS1a = b, CS1b = b/2 ; CS2 = log2 b + ceil(s/bfr) - 1 ; CS3a = x + 1 ;
//     CS3b = 1 (2 for extendible hashing) ; CS4 = x + b/2 ; CS5 = x + ceil(s/bfr) ;
//     CS6a = x + 1 (key), x + 1 + s (nonkey) ; CS6b = x + bI1/2 + r/2 ;
//     S7 conjunctive: cheapest single-condition path ; S8 composite index ;
//     S9 bitmap index: s blocks (p. 715, example p. 717)
//   19.4.1 Example OP1-OP4 (pp. 716-717) ............ tests (SelectCostModel::chooseAccessPath)
//   19.5 JOIN cost functions (pp. 718-719) .......... JoinCostModel
//     CJ1 = bR + ceil(bR/(nB-2))*bS + (js*|R|*|S|)/bfrRS
//     CJ2a = bR + |R|*(xB + 1 + sB) + ... (secondary index)
//     CJ2b = bR + |R|*(xB + sB/bfrB) + ... (clustering index)
//     CJ2c = bR + |R|*(xB + 1) + ...      (primary index)
//     CJ2d = bR + |R|*h + ...             (hash key)
//     CJ3a = bR + bS + ... (sorted), plus Section 18.2 sort cost otherwise
//     CJ4 = 3*(bR + bS) + ...
//   19.5.2 Example OP6 (pp. 720-721) ................ JoinCostModel::enumerateJoinMethods
//   19.5.3 Left-deep trees, Table 19.1: N!, S(n), (2n-2)!/(n-1)! (pp. 721-723)
//          ......................................... JoinOrderOptimizer::leftDeepTrees/bushyShapes/bushyTrees
//   19.5.4 Heuristic "no Cartesian products, or all joins before them" (p. 724)
//          ......................................... JoinOrderOptimizer (avoidCartesian flag)
//   19.5.5 Dynamic programming join ordering over subsets, bottom-up (pp. 725-726)
//          ......................................... JoinOrderOptimizer::dynamicProgramming
//          brute force over all N! left-deep orders . JoinOrderOptimizer::bruteForce
//   19.6 Cost-based example Q2 with Figure 19.6 statistics (pp. 726-728)
//          ......................................... CostBasedExampleQ2
//   19.10 Semantic query optimization (pp. 737-738) . SemanticOptimizer
//     constraint "no employee earns more than his or her supervisor" => empty result;
//     join elimination through a primary-key/foreign-key constraint.
//
// Worked-example convention: the book's numeric examples (OP3, OP4 on p. 717,
// OP6 case 4 on p. 721, PROJ_PLOC/EMP_SSN on p. 728) compute the secondary-index
// cost as x + s, omitting the "+1" record-pointer block of the CS6a / CJ2a
// formulas. SelectCostModel and JoinCostModel therefore take a flag
// countRecordPointerBlock (default true = the formula; false = the examples).
// ============================================================================
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace costopt {

// Comparison operators used in selection / join / constraint conditions.
enum class CompOp { Eq, Ne, Lt, Le, Gt, Ge };

inline bool isRangeOp(CompOp op) {
  return op == CompOp::Lt || op == CompOp::Le || op == CompOp::Gt || op == CompOp::Ge;
}

// ---------------------------------------------------------------------------
// Section 19.3.1 (pp. 711-712): the five cost components. "Simple cost
// functions ignore other factors and compare ... in terms of the number of
// block transfers"; every cost function below returns only accessCost.
// ---------------------------------------------------------------------------
struct CostComponents {
  double accessCost = 0;         // 1. disk I/O (block transfers)
  double storageCost = 0;        // 2. storing intermediate files
  double computationCost = 0;    // 3. CPU
  double memoryUsageCost = 0;    // 4. main-memory buffers
  double communicationCost = 0;  // 5. shipping query and results
  // Weighted cost function (p. 712); the book notes suitable weights are hard to assign.
  double weighted(double wAccess, double wStorage, double wComputation, double wMemory,
                  double wCommunication) const {
    return wAccess * accessCost + wStorage * storageCost + wComputation * computationCost +
           wMemory * memoryUsageCost + wCommunication * communicationCost;
  }
};

// ---------------------------------------------------------------------------
// Section 19.3.3 (p. 713): histograms. Buckets store the number of records and
// the number of distinct values; values are assumed uniformly distributed
// within a bucket. Bucket i covers [low, high); the last bucket is [low, high].
// ---------------------------------------------------------------------------
class Histogram {
 public:
  struct Bucket {
    double low = 0;
    double high = 0;
    double count = 0;  // number of records in the bucket
    double ndv = 0;    // number of distinct values in the bucket (0 = unknown)
  };

  Histogram() = default;
  explicit Histogram(std::vector<Bucket> buckets) : buckets_(std::move(buckets)) {}

  // Equi-width (p. 713): "the range of values is divided into equal subranges".
  static Histogram equiWidth(std::vector<double> values, std::size_t nBuckets) {
    if (values.empty() || nBuckets == 0) throw std::invalid_argument("equiWidth: no data");
    std::sort(values.begin(), values.end());
    const double lo = values.front(), hi = values.back();
    if (lo == hi) nBuckets = 1;
    const double width = (hi - lo) / static_cast<double>(nBuckets);
    std::vector<Bucket> bs(nBuckets);
    for (std::size_t i = 0; i < nBuckets; ++i) {
      bs[i].low = lo + width * static_cast<double>(i);
      bs[i].high = (i + 1 == nBuckets) ? hi : lo + width * static_cast<double>(i + 1);
    }
    double prev = std::numeric_limits<double>::quiet_NaN();
    std::size_t prevBucket = nBuckets;
    for (double v : values) {
      std::size_t i = (width > 0) ? static_cast<std::size_t>((v - lo) / width) : 0;
      if (i >= nBuckets) i = nBuckets - 1;
      bs[i].count += 1;
      if (!(v == prev && i == prevBucket)) bs[i].ndv += 1;  // values are sorted
      prev = v;
      prevBucket = i;
    }
    return Histogram(std::move(bs));
  }

  // Equi-height (p. 713): "each one contains roughly the same number of records".
  // Detail left open by the book: boundaries are at about k*r/n records and are
  // moved forward past duplicates so that equal values stay in one bucket
  // (hence there may be fewer than nBuckets buckets).
  static Histogram equiHeight(std::vector<double> values, std::size_t nBuckets) {
    if (values.empty() || nBuckets == 0) throw std::invalid_argument("equiHeight: no data");
    std::sort(values.begin(), values.end());
    const std::size_t r = values.size();
    std::vector<Bucket> bs;
    std::size_t start = 0;
    for (std::size_t k = 1; k <= nBuckets && start < r; ++k) {
      std::size_t end = (k == nBuckets) ? r : (k * r + nBuckets / 2) / nBuckets;
      if (end <= start) continue;
      while (end < r && values[end] == values[end - 1]) ++end;
      Bucket b;
      b.low = values[start];
      b.high = (end < r) ? values[end] : values.back();
      b.count = static_cast<double>(end - start);
      for (std::size_t i = start; i < end; ++i)
        if (i == start || values[i] != values[i - 1]) b.ndv += 1;
      bs.push_back(b);
      start = end;
    }
    return Histogram(std::move(bs));
  }

  const std::vector<Bucket>& buckets() const { return buckets_; }
  bool empty() const { return buckets_.empty(); }

  double total() const {
    double t = 0;
    for (const Bucket& b : buckets_) t += b.count;
    return t;
  }

  // Estimated number of records with lo <= A < hi, linear interpolation inside
  // each bucket (uniform-distribution assumption, p. 713).
  double estimateRange(double lo, double hi) const {
    double est = 0;
    for (const Bucket& b : buckets_) {
      const double width = b.high - b.low;
      if (width <= 0) {
        if (lo <= b.low && b.low < hi) est += b.count;
        continue;
      }
      const double overlap = std::min(hi, b.high) - std::max(lo, b.low);
      if (overlap > 0) est += b.count * (overlap / width);
    }
    return est;
  }
  double estimateLess(double v) const {
    return estimateRange(-std::numeric_limits<double>::infinity(), v);
  }
  double estimateGreater(double v) const {
    return estimateRange(v, std::numeric_limits<double>::infinity());
  }
  // Equality: records of the bucket holding v spread uniformly over its distinct values.
  double estimateEquals(double v) const {
    for (std::size_t i = 0; i < buckets_.size(); ++i) {
      const Bucket& b = buckets_[i];
      const bool last = (i + 1 == buckets_.size());
      if (v >= b.low && (v < b.high || (last && v <= b.high))) return b.ndv > 0 ? b.count / b.ndv : b.count;
    }
    return 0;
  }

 private:
  std::vector<Bucket> buckets_;
};

// ---------------------------------------------------------------------------
// Section 19.3.2 (p. 712) / Section 19.4 notation (p. 714): catalog statistics.
// ---------------------------------------------------------------------------

// Primary file organization access structures (p. 712).
enum class IndexKind { Primary, Clustering, SecondaryBTree, StaticHash, ExtendibleHash, Bitmap };

inline std::string indexKindName(IndexKind k) {
  switch (k) {
    case IndexKind::Primary: return "primary";
    case IndexKind::Clustering: return "clustering";
    case IndexKind::SecondaryBTree: return "secondary B+-tree";
    case IndexKind::StaticHash: return "static hash";
    case IndexKind::ExtendibleHash: return "extendible hash";
    case IndexKind::Bitmap: return "bitmap";
  }
  return "?";
}

// Per index: levels x, first-level blocks bI1, kind (p. 712, p. 714).
class IndexStats {
 public:
  std::string name;
  std::vector<std::string> attributes;  // one attribute, or several for a composite index (S8)
  IndexKind kind = IndexKind::SecondaryBTree;
  double x = 0;              // number of index levels xA
  double bI1 = 0;            // number of first-level index blocks bI1A
  bool unique = false;       // index on a key (unique) attribute
  double distinctKeys = 0;   // Figure 19.6(c) Distinct_keys (0 = unknown)

  IndexStats() = default;
  IndexStats(std::string name_, std::vector<std::string> attrs, IndexKind kind_, double x_,
             double bI1_ = 0, bool unique_ = false, double distinctKeys_ = 0)
      : name(std::move(name_)), attributes(std::move(attrs)), kind(kind_), x(x_), bI1(bI1_),
        unique(unique_), distinctKeys(distinctKeys_) {}

  // Figure 19.6(c) (p. 727): "Blevel is the number of levels without the leaf level",
  // so x = Blevel + 1 (p. 728: PROJ_PLOC has x = 2, "root plus leaf levels").
  static IndexStats fromFigure19_6(std::string name_, std::string attr, bool unique_, double blevel,
                                   double leafBlocks, double distinctKeys_) {
    return IndexStats(std::move(name_), {std::move(attr)}, IndexKind::SecondaryBTree, blevel + 1,
                      leafBlocks, unique_, distinctKeys_);
  }

  bool isComposite() const { return attributes.size() > 1; }
  bool isOn(const std::string& a) const { return attributes.size() == 1 && attributes[0] == a; }
};

// Per attribute: NDV(A, R), min/max (Figure 19.6(a) Low_value/High_value), key flag,
// optional histogram (p. 712-713).
class AttributeStats {
 public:
  std::string name;
  double ndv = 0;  // NDV(A, R)
  double minValue = 0;
  double maxValue = 0;
  bool isKey = false;
  Histogram histogram;

  AttributeStats() = default;
  AttributeStats(std::string name_, double ndv_, double min_ = 0, double max_ = 0, bool key = false)
      : name(std::move(name_)), ndv(ndv_), minValue(min_), maxValue(max_), isKey(key) {}

  // Selection cardinality s = sl * r (p. 712): s = 1 for a key, else r / NDV(A, R) (p. 716).
  double selectionCardinality(double r) const {
    if (isKey) return 1;
    if (ndv <= 0) throw std::invalid_argument("NDV unknown for " + name);
    return r / ndv;
  }
  // Attribute selectivity sl: fraction of records satisfying an equality condition (p. 712).
  double selectivity(double r) const { return selectionCardinality(r) / r; }
};

// Per relation: r, b, bfr, primary file organization, attributes and indexes (p. 712).
class RelationStats {
 public:
  std::string name;
  double r = 0;    // number of records
  double b = 0;    // number of blocks
  double bfr = 0;  // blocking factor
  std::string orderingAttribute;  // file physically ordered on this attribute ("" = unordered)
  std::map<std::string, AttributeStats> attributes;
  std::vector<IndexStats> indexes;

  RelationStats() = default;
  // If bfr is not given it is Num_rows / Blocks (p. 728: 2,000/100 = 20 rows per block).
  RelationStats(std::string name_, double r_, double b_, double bfr_ = 0)
      : name(std::move(name_)), r(r_), b(b_), bfr(bfr_ > 0 ? bfr_ : (b_ > 0 ? r_ / b_ : 0)) {}

  RelationStats& addAttribute(AttributeStats a) {
    std::string key = a.name;
    attributes[key] = std::move(a);
    return *this;
  }
  RelationStats& addIndex(IndexStats i) {
    indexes.push_back(std::move(i));
    return *this;
  }

  const AttributeStats& attribute(const std::string& a) const {
    auto it = attributes.find(a);
    if (it == attributes.end()) throw std::out_of_range(name + "." + a + " not in catalog");
    return it->second;
  }
  bool hasAttribute(const std::string& a) const { return attributes.count(a) != 0; }

  // Single-attribute indexes on a (in insertion order).
  std::vector<const IndexStats*> indexesOn(const std::string& a) const {
    std::vector<const IndexStats*> out;
    for (const IndexStats& i : indexes)
      if (i.isOn(a)) out.push_back(&i);
    return out;
  }

  bool isKeyAttribute(const std::string& a) const {
    if (hasAttribute(a) && attribute(a).isKey) return true;
    for (const IndexStats* i : indexesOn(a))
      if (i->unique) return true;
    return false;
  }
  double selectionCardinality(const std::string& a) const {
    return isKeyAttribute(a) ? 1 : attribute(a).selectionCardinality(r);
  }
  double ndv(const std::string& a) const { return isKeyAttribute(a) && !hasAttribute(a) ? r : attribute(a).ndv; }

  // Statistics of the temporary file holding sigma(R) with s records (p. 728: TEMP1).
  // Detail left open: the temp has no indexes and is unordered; NDVs are capped at s.
  RelationStats afterSelection(double s, const std::string& tempName = "") const {
    RelationStats t(tempName.empty() ? name : tempName, s, std::ceil(s / bfr), bfr);
    for (const auto& kv : attributes) {
      AttributeStats a = kv.second;
      a.ndv = std::min(a.ndv, s);
      a.histogram = Histogram();
      t.addAttribute(a);
    }
    return t;
  }
};

// The DBMS catalog (p. 712): relation name -> statistics.
class Catalog {
 public:
  Catalog& add(RelationStats rel) {
    std::string key = rel.name;
    relations_[key] = std::move(rel);
    return *this;
  }
  const RelationStats& get(const std::string& name) const {
    auto it = relations_.find(name);
    if (it == relations_.end()) throw std::out_of_range("relation " + name + " not in catalog");
    return it->second;
  }
  bool has(const std::string& name) const { return relations_.count(name) != 0; }
  std::size_t size() const { return relations_.size(); }

 private:
  std::map<std::string, RelationStats> relations_;
};

// ---------------------------------------------------------------------------
// Selectivity and result-size estimation.
// ---------------------------------------------------------------------------
class SelectivityEstimator {
 public:
  // --- Selection (Section 19.3.2, p. 712; example p. 716) ---
  // Equality on a key: s = 1, sl = 1/r (p. 716: slSsn = 0.0001).
  static double equalityOnKey(double r) { return 1.0 / r; }
  // Equality on a nonkey: sl = 1/NDV(A,R), s = r/NDV(A,R) (p. 716: slDno = 0.008, sDno = 80).
  static double equalityOnNonKey(double ndv) { return 1.0 / ndv; }
  // s = sl * r (p. 712).
  static double selectionCardinality(double sl, double r) { return sl * r; }

  // Range conditions under "values ... uniformly distributed over its range from
  // high to low" (p. 713; default for v1 < A < v2 on p. 715). Clamped to [0, 1].
  static double greaterThan(double v, double minV, double maxV) {
    return clamp01((maxV - v) / (maxV - minV));
  }
  static double lessThan(double v, double minV, double maxV) {
    return clamp01((v - minV) / (maxV - minV));
  }
  static double between(double v1, double v2, double minV, double maxV) {
    const double lo = std::max(v1, minV), hi = std::min(v2, maxV);
    return clamp01((hi - lo) / (maxV - minV));
  }
  // Default for S4 / S6b: "roughly half the file records will satisfy the condition" (pp. 714-715).
  static double defaultRange() { return 0.5; }

  // Histogram refinement (pp. 713-715): sl = estimated records / total records.
  static double fromHistogramRange(const Histogram& h, double lo, double hi) {
    return h.estimateRange(lo, hi) / h.total();
  }
  static double fromHistogramEquals(const Histogram& h, double v) { return h.estimateEquals(v) / h.total(); }

  // Conjunction sl(c1 AND c2 ...) = product of selectivities. The chapter gives no
  // explicit formula; we use the independence assumption (simplest deterministic option).
  static double conjunction(const std::vector<double>& sls) {
    double p = 1;
    for (double s : sls) p *= s;
    return p;
  }
  // Disjunction sl(c1 OR c2 ...) = 1 - product(1 - sl_i): inclusion-exclusion under
  // independence (chapter gives no explicit formula; same assumption as conjunction).
  static double disjunction(const std::vector<double>& sls) {
    double q = 1;
    for (double s : sls) q *= (1 - s);
    return 1 - q;
  }

  // --- Join (Section 19.5, pp. 717-718) ---
  // js = 1 / max(NDV(A,R), NDV(B,S)) for R.A = S.B.
  static double joinSelectivity(double ndvA, double ndvB) { return 1.0 / std::max(ndvA, ndvB); }
  // No join condition: js = 1 (CARTESIAN PRODUCT).
  static double cartesianSelectivity() { return 1.0; }
  // Case 1: A key of R => js <= 1/|R|.
  static double upperBoundAKeyOfR(double rR) { return 1.0 / rR; }
  // Case 2: B key of S => js <= 1/|S|.
  static double upperBoundBKeyOfS(double rS) { return 1.0 / rS; }
  // B a NOT NULL foreign key of S referencing the primary key A of R: js = 1/|R|,
  // and the result contains |S| records.
  static double keyForeignKeyNotNull(double rR) { return 1.0 / rR; }
  // jc = |R join S| = js * |R| * |S|.
  static double joinCardinality(double js, double rR, double rS) { return js * rR * rS; }

  // --- Semi-join / anti-join (Section 19.5.1, pp. 719-720) ---
  static double semiJoinSelectivity(double ndvYofT2, double ndvXofT1) {
    return std::min(1.0, ndvYofT2 / ndvXofT1);
  }
  static double antiJoinSelectivity(double ndvYofT2, double ndvXofT1) {
    return 1.0 - std::min(1.0, ndvYofT2 / ndvXofT1);
  }
  static double semiOrAntiJoinCardinality(double rT1, double js) { return rT1 * js; }

  // --- Size estimation of other operations (Section 19.7.2, pp. 729-730) ---
  static double projectionSize(double r) { return r; }                  // multiset: |R|
  static double projectionDistinctSize(double ndvA) { return ndvA; }    // DISTINCT: NDV(A,R)
  static double aggregationSize(double ndvG) { return ndvG; }           // one group per value of G
  static double intersectionUpperBound(double r, double s) { return std::min(r, s); }
  static double unionUpperBound(double r, double s) { return r + s; }
  static double leftOuterJoinSize(double jcRS, double antiRS) { return jcRS + antiRS; }
  static double fullOuterJoinSize(double jcRS, double antiRS, double antiSR) {
    return jcRS + antiRS + antiSR;
  }

 private:
  static double clamp01(double v) { return std::max(0.0, std::min(1.0, v)); }
};

// ---------------------------------------------------------------------------
// Section 19.4 (pp. 714-715): cost functions for SELECT, S1-S9, and the
// choice of the cheapest access path (S7 for conjunctions, example p. 717).
// ---------------------------------------------------------------------------
struct SelectCondition {
  std::string attribute;
  CompOp op = CompOp::Eq;
  double value = 0;
};

struct AccessPath {
  std::string method;     // "S1a", "S1b", "S2", "S3a", "S3b", "S4", "S5", "S6a", "S6b", "S8", "S9"
  std::string indexName;  // "" for S1 / S2
  int conditionIndex = -1;  // conjunct used to retrieve records (-1: S1 or composite S8)
  double cost = 0;
};

class SelectCostModel {
 public:
  explicit SelectCostModel(bool countRecordPointerBlock = true)
      : countPointerBlock_(countRecordPointerBlock) {}

  // S1 linear search: CS1a = b; key equality CS1b = b/2 if found, b otherwise.
  static double cS1a(double b) { return b; }
  static double cS1b(double b, bool found = true) { return found ? b / 2 : b; }
  // S2 binary search: CS2 = log2 b + ceil(s/bfr) - 1 (reduces to log2 b for a key).
  // Detail left open ("approximately"): log2 b is rounded up to whole blocks.
  static double cS2(double b, double s, double bfr) {
    return std::ceil(std::log2(b)) + std::ceil(s / bfr) - 1;
  }
  // S3a primary index, single record: CS3a = x + 1.
  static double cS3a(double x) { return x + 1; }
  // S3b hash key: 1 for static/linear hashing, 2 for extendible hashing.
  static double cS3b(bool extendible = false) { return extendible ? 2 : 1; }
  // S4 ordering index, range on key: CS4 = x + b/2.
  static double cS4(double x, double b) { return x + b / 2; }
  // S4 refined with a selectivity from a histogram (p. 714): x + sl*b.
  static double cS4WithSelectivity(double x, double b, double sl) { return x + sl * b; }
  // S5 clustering index, equality: CS5 = x + ceil(s/bfr).
  static double cS5(double x, double s, double bfr) { return x + std::ceil(s / bfr); }
  // S6 secondary B+-tree, equality on a key: x + 1.
  static double cS6aKey(double x) { return x + 1; }
  // S6 secondary B+-tree, equality on a nonkey: CS6a = x + 1 + s (worst case).
  double cS6aNonKey(double x, double s) const { return x + (countPointerBlock_ ? 1 : 0) + s; }
  // S6 secondary B+-tree, range: CS6b = x + bI1/2 + r/2.
  static double cS6b(double x, double bI1, double r) { return x + bI1 / 2 + r / 2; }
  // S6b with the r/2 factor refined by a selectivity (p. 715): x + sl*bI1 + sl*r.
  static double cS6bWithSelectivity(double x, double bI1, double r, double sl) {
    return x + sl * bI1 + sl * r;
  }
  // S9 bitmap index: bit-vector blocks + s data blocks (p. 715; Zipcode example p. 717
  // counts only the s = 2,000 data blocks, so bitVectorBlocks defaults to 0).
  static double cS9(double s, double bitVectorBlocks = 0) { return bitVectorBlocks + s; }

  // All applicable access paths for sigma_{c1 AND c2 ...}(R) (S7: use one condition
  // to retrieve, check the rest in memory; S8: composite index; plus linear search).
  std::vector<AccessPath> enumerateAccessPaths(const RelationStats& rel,
                                               const std::vector<SelectCondition>& conj) const {
    std::vector<AccessPath> out;
    // S1: b/2 on average if some conjunct is an equality on a key, else b.
    bool keyEquality = false;
    for (const SelectCondition& c : conj)
      if (c.op == CompOp::Eq && rel.isKeyAttribute(c.attribute)) keyEquality = true;
    if (keyEquality) out.push_back({"S1b", "", -1, cS1b(rel.b)});
    else out.push_back({"S1a", "", -1, cS1a(rel.b)});

    for (std::size_t i = 0; i < conj.size(); ++i) {
      const SelectCondition& c = conj[i];
      const int ci = static_cast<int>(i);
      const bool key = rel.isKeyAttribute(c.attribute);
      if (c.op == CompOp::Eq && rel.orderingAttribute == c.attribute)
        out.push_back({"S2", "", ci, cS2(rel.b, rel.selectionCardinality(c.attribute), rel.bfr)});
      for (const IndexStats* idx : rel.indexesOn(c.attribute)) {
        if (c.op == CompOp::Eq) {
          const double s = rel.selectionCardinality(c.attribute);
          switch (idx->kind) {
            case IndexKind::Primary: out.push_back({"S3a", idx->name, ci, cS3a(idx->x)}); break;
            case IndexKind::StaticHash: out.push_back({"S3b", idx->name, ci, cS3b(false)}); break;
            case IndexKind::ExtendibleHash: out.push_back({"S3b", idx->name, ci, cS3b(true)}); break;
            case IndexKind::Clustering: out.push_back({"S5", idx->name, ci, cS5(idx->x, s, rel.bfr)}); break;
            case IndexKind::SecondaryBTree:
              out.push_back({"S6a", idx->name, ci, key ? cS6aKey(idx->x) : cS6aNonKey(idx->x, s)});
              break;
            case IndexKind::Bitmap: out.push_back({"S9", idx->name, ci, cS9(s)}); break;
          }
        } else if (isRangeOp(c.op)) {
          if (idx->kind == IndexKind::Primary || idx->kind == IndexKind::Clustering)
            out.push_back({"S4", idx->name, ci, cS4(idx->x, rel.b)});
          else if (idx->kind == IndexKind::SecondaryBTree)
            out.push_back({"S6b", idx->name, ci, cS6b(idx->x, idx->bI1, rel.r)});
        }
      }
    }
    // S8: composite index whose every attribute has an equality conjunct; cost as
    // S3a, S5 or S6a by index kind, with s = r / Distinct_keys (1 if unique).
    for (const IndexStats& idx : rel.indexes) {
      if (!idx.isComposite()) continue;
      bool covered = true;
      for (const std::string& a : idx.attributes) {
        bool found = false;
        for (const SelectCondition& c : conj)
          if (c.attribute == a && c.op == CompOp::Eq) found = true;
        covered = covered && found;
      }
      if (!covered) continue;
      const double s = idx.unique ? 1 : rel.r / idx.distinctKeys;
      double cost = 0;
      if (idx.kind == IndexKind::Primary) cost = cS3a(idx.x);
      else if (idx.kind == IndexKind::Clustering) cost = cS5(idx.x, s, rel.bfr);
      else if (idx.kind == IndexKind::SecondaryBTree) cost = idx.unique ? cS6aKey(idx.x) : cS6aNonKey(idx.x, s);
      else continue;
      out.push_back({"S8", idx.name, -1, cost});
    }
    return out;
  }

  // Lowest cost estimate (p. 717); ties keep the first enumerated path.
  AccessPath chooseAccessPath(const RelationStats& rel, const std::vector<SelectCondition>& conj) const {
    std::vector<AccessPath> all = enumerateAccessPaths(rel, conj);
    AccessPath best = all.front();
    for (const AccessPath& p : all)
      if (p.cost < best.cost) best = p;
    return best;
  }

 private:
  bool countPointerBlock_;
};

// ---------------------------------------------------------------------------
// Section 19.5 (pp. 718-719): cost functions for JOIN, J1-J4, each including
// the result-writing term (js * |R| * |S|) / bfrRS.
// ---------------------------------------------------------------------------
struct JoinCandidate {
  std::string method;  // "J1", "J2a", "J2b", "J2c", "J2d", "J3a", "J4"
  std::string outer;   // outer-loop (or first) relation
  std::string inner;
  std::string indexName;
  double cost = 0;
};

// An outer input of a join: a base relation or a temporary result.
struct JoinInput {
  std::string name;
  double r = 0;  // |R|
  double b = 0;  // bR
};

class JoinCostModel {
 public:
  explicit JoinCostModel(bool countRecordPointerBlock = true) : countPointerBlock_(countRecordPointerBlock) {}

  // (js * |R| * |S|) / bfrRS. Convention: bfrRS <= 0 means the result is pipelined
  // and not written (as for the final join on p. 728).
  static double resultWriteCost(double js, double rR, double rS, double bfrRS) {
    return bfrRS > 0 ? (js * rR * rS) / bfrRS : 0;
  }
  // J1 nested loop, R outer, nB buffers (nB = 3 gives bR + bR*bS):
  // CJ1 = bR + ceil(bR/(nB - 2)) * bS + (js*|R|*|S|)/bfrRS.
  static double cJ1(double bR, double bS, double js, double rR, double rS, double bfrRS, double nB = 3) {
    if (nB < 3) throw std::invalid_argument("J1 needs nB >= 3");
    return bR + std::ceil(bR / (nB - 2)) * bS + resultWriteCost(js, rR, rS, bfrRS);
  }
  // J2a secondary index on S.B: CJ2a = bR + |R|*(xB + 1 + sB) + write.
  double cJ2a(double bR, double rR, double xB, double sB, double js, double rS, double bfrRS) const {
    return bR + rR * (xB + (countPointerBlock_ ? 1 : 0) + sB) + resultWriteCost(js, rR, rS, bfrRS);
  }
  // J2b clustering index on S.B: CJ2b = bR + |R|*(xB + sB/bfrB) + write.
  static double cJ2b(double bR, double rR, double xB, double sB, double bfrB, double js, double rS,
                     double bfrRS) {
    return bR + rR * (xB + sB / bfrB) + resultWriteCost(js, rR, rS, bfrRS);
  }
  // J2c primary index on S.B: CJ2c = bR + |R|*(xB + 1) + write.
  static double cJ2c(double bR, double rR, double xB, double js, double rS, double bfrRS) {
    return bR + rR * (xB + 1) + resultWriteCost(js, rR, rS, bfrRS);
  }
  // J2d hash key on S.B: CJ2d = bR + |R|*h + write (h = 1 static/linear, 2 extendible).
  static double cJ2d(double bR, double rR, double h, double js, double rS, double bfrRS) {
    return bR + rR * h + resultWriteCost(js, rR, rS, bfrRS);
  }
  // J3a sort-merge on files already sorted on the join attributes: bR + bS + write.
  static double cJ3a(double bR, double bS, double js, double rR, double rS, double bfrRS) {
    return bR + bS + resultWriteCost(js, rR, rS, bfrRS);
  }
  // Section 18.2 (p. 662) external sort: 2b + 2b * ceil(log_dM nR), nR = ceil(b/nB),
  // dM = min(nB - 1, nR). Used to add sorting to J3 ("we can use the formulas from Section 18.2").
  static double sortCost(double b, double nB) {
    if (nB < 3) throw std::invalid_argument("sort needs nB >= 3");
    const double nR = std::ceil(b / nB);
    if (nR <= 1) return 2 * b;
    const double dM = std::min(nB - 1, nR);
    double passes = 0, reach = 1;
    while (reach < nR) {
      reach *= dM;
      passes += 1;
    }
    return 2 * b + 2 * b * passes;
  }
  // J3 with sorting of the unsorted inputs added.
  static double cJ3(double bR, double bS, double js, double rR, double rS, double bfrRS, bool rSorted,
                    bool sSorted, double nB) {
    return cJ3a(bR, bS, js, rR, rS, bfrRS) + (rSorted ? 0 : sortCost(bR, nB)) + (sSorted ? 0 : sortCost(bS, nB));
  }
  // J4 partition-hash join: CJ4 = 3*(bR + bS) + write.
  static double cJ4(double bR, double bS, double js, double rR, double rS, double bfrRS) {
    return 3 * (bR + bS) + resultWriteCost(js, rR, rS, bfrRS);
  }

  // Methods with `outer` as outer loop and base relation `inner` as inner (probing)
  // relation. innerAttrs: inner's attributes in the join condition(s) with outer
  // (empty = Cartesian product, only J1 applies). J2 uses an index on one of them;
  // the other conditions are checked in memory.
  std::vector<JoinCandidate> candidatesWithInner(const JoinInput& outer, const RelationStats& inner,
                                                 const std::vector<std::string>& innerAttrs, double js,
                                                 double bfrRS, double nB = 3, bool includeJ4 = true) const {
    std::vector<JoinCandidate> out;
    out.push_back({"J1", outer.name, inner.name, "", cJ1(outer.b, inner.b, js, outer.r, inner.r, bfrRS, nB)});
    for (const std::string& attr : innerAttrs) {
      for (const IndexStats* idx : inner.indexesOn(attr)) {
        const double xB = idx->x;
        switch (idx->kind) {
          case IndexKind::SecondaryBTree:
            out.push_back({"J2a", outer.name, inner.name, idx->name,
                           cJ2a(outer.b, outer.r, xB, inner.selectionCardinality(attr), js, inner.r, bfrRS)});
            break;
          case IndexKind::Clustering:
            out.push_back({"J2b", outer.name, inner.name, idx->name,
                           cJ2b(outer.b, outer.r, xB, inner.selectionCardinality(attr), inner.bfr, js,
                                inner.r, bfrRS)});
            break;
          case IndexKind::Primary:
            out.push_back({"J2c", outer.name, inner.name, idx->name,
                           cJ2c(outer.b, outer.r, xB, js, inner.r, bfrRS)});
            break;
          case IndexKind::StaticHash:
          case IndexKind::ExtendibleHash: {
            const double h = idx->kind == IndexKind::StaticHash ? 1 : 2;
            out.push_back({"J2d", outer.name, inner.name, idx->name, cJ2d(outer.b, outer.r, h, js, inner.r, bfrRS)});
            break;
          }
          case IndexKind::Bitmap: break;  // not a J2 access structure in the book
        }
      }
    }
    if (includeJ4 && !innerAttrs.empty())
      out.push_back({"J4", outer.name, inner.name, "", cJ4(outer.b, inner.b, js, outer.r, inner.r, bfrRS)});
    return out;
  }

  // All methods for R join_{A=B} S on base relations, both relations tried as
  // the outer loop (as in OP6, pp. 720-721). J3a only if both files are already
  // ordered on the join attributes (the book's OP6 analysis uses J1, J2, J4).
  std::vector<JoinCandidate> enumerateJoinMethods(const RelationStats& R, const std::string& A,
                                                  const RelationStats& S, const std::string& B, double js,
                                                  double bfrRS, double nB = 3) const {
    std::vector<JoinCandidate> out =
        candidatesWithInner({R.name, R.r, R.b}, S, {B}, js, bfrRS, nB, false);
    std::vector<JoinCandidate> rev =
        candidatesWithInner({S.name, S.r, S.b}, R, {A}, js, bfrRS, nB, false);
    out.insert(out.end(), rev.begin(), rev.end());
    if (R.orderingAttribute == A && S.orderingAttribute == B)
      out.push_back({"J3a", R.name, S.name, "", cJ3a(R.b, S.b, js, R.r, S.r, bfrRS)});
    out.push_back({"J4", R.name, S.name, "", cJ4(R.b, S.b, js, R.r, S.r, bfrRS)});
    return out;
  }

  static JoinCandidate cheapest(const std::vector<JoinCandidate>& cands) {
    JoinCandidate best = cands.front();
    for (const JoinCandidate& c : cands)
      if (c.cost < best.cost) best = c;
    return best;
  }

  JoinCandidate chooseJoinMethod(const RelationStats& R, const std::string& A, const RelationStats& S,
                                 const std::string& B, double js, double bfrRS, double nB = 3) const {
    return cheapest(enumerateJoinMethods(R, A, S, B, js, bfrRS, nB));
  }

 private:
  bool countPointerBlock_;
};

// ---------------------------------------------------------------------------
// Sections 19.5.3-19.5.5 (pp. 721-726): left-deep join orders, the
// "no Cartesian product" heuristic, dynamic programming and brute force.
//
// Cost model of a left-deep plan (materialized temps, Section 19.6 style):
// step k joins the temporary result of the first k relations (outer) with base
// relation k+1 (the right child = inner / probing relation, p. 723), using the
// cheapest of J1, J2 (index on the inner's join attribute) and J4. Details left
// open by the book, chosen as the simplest deterministic option:
//  * |temp| = product of r_i times product of js of all predicates inside the set;
//  * temp records concatenate, so 1/bfr_temp = sum of 1/bfr_i;
//  * temp blocks = ceil(|temp| / bfr_temp); the write term uses the book's
//    (js*|R|*|S|)/bfrRS unrounded;
//  * several predicates between temp and the new relation: js multiplies (independence).
// Every step cost depends only on (set of joined relations, next relation), so
// the subset DP below satisfies the principle of optimality and returns the same
// cost as brute force over all N! orders (interesting sort orders, p. 726, are not modelled).
// ---------------------------------------------------------------------------
struct JoinPredicate {
  std::string left, leftAttr, right, rightAttr;  // left.leftAttr = right.rightAttr
  double js = 0;  // 0 = estimate as 1/max(NDV(A,R), NDV(B,S)) (p. 718)
};

struct JoinStep {
  std::string inner;   // base relation added at this step
  std::string method;  // join method chosen for this step
  double cost = 0;
  double resultTuples = 0;
  double resultBlocks = 0;
  bool cartesian = false;
};

struct JoinPlan {
  bool valid = false;
  std::vector<std::string> order;
  std::vector<JoinStep> steps;
  double cost = std::numeric_limits<double>::infinity();

  std::string orderString() const {
    std::string s;
    for (std::size_t i = 0; i < order.size(); ++i) s += (i ? " JOIN " : "") + order[i];
    return s;
  }
  bool hasCartesianStep() const {
    for (const JoinStep& st : steps)
      if (st.cartesian) return true;
    return false;
  }
};

class JoinOrderOptimizer {
 public:
  JoinOrderOptimizer(std::vector<RelationStats> relations, std::vector<JoinPredicate> predicates,
                     double nB = 3, bool countRecordPointerBlock = true)
      : rels_(std::move(relations)), preds_(std::move(predicates)), nB_(nB), model_(countRecordPointerBlock) {
    if (rels_.empty() || rels_.size() > 20) throw std::invalid_argument("1..20 relations supported");
    for (JoinPredicate& p : preds_) {
      const std::size_t l = indexOf(p.left), r = indexOf(p.right);
      if (p.js <= 0)
        p.js = SelectivityEstimator::joinSelectivity(rels_[l].ndv(p.leftAttr), rels_[r].ndv(p.rightAttr));
    }
  }

  // Table 19.1 (p. 722): N! left-deep trees.
  static double leftDeepTrees(unsigned n) {
    double f = 1;
    for (unsigned i = 2; i <= n; ++i) f *= i;
    return f;
  }
  // S(1) = 1, S(n) = sum_{i=1}^{n-1} S(i) * S(n-i) (p. 722).
  static double bushyShapes(unsigned n) {
    std::vector<double> S(n + 1, 0);
    if (n >= 1) S[1] = 1;
    for (unsigned k = 2; k <= n; ++k)
      for (unsigned i = 1; i < k; ++i) S[k] += S[i] * S[k - i];
    return n >= 1 ? S[n] : 0;
  }
  // P(n) = n! * S(n) = (2n - 2)! / (n - 1)! (p. 722).
  static double bushyTrees(unsigned n) { return leftDeepTrees(n) * bushyShapes(n); }

  std::size_t size() const { return rels_.size(); }
  const std::vector<JoinPredicate>& predicates() const { return preds_; }

  // All left-deep orders (N!, Cartesian products included, p. 722), or only those
  // allowed by the heuristic of p. 724 when avoidCartesian is set. Lexicographic order.
  std::vector<std::vector<std::string>> enumerateLeftDeepOrders(bool avoidCartesian) const {
    std::vector<std::vector<std::string>> out;
    std::vector<std::size_t> perm(rels_.size());
    for (std::size_t i = 0; i < perm.size(); ++i) perm[i] = i;
    do {
      if (!avoidCartesian || allowedOrder(perm)) out.push_back(names(perm));
    } while (std::next_permutation(perm.begin(), perm.end()));
    return out;
  }

  // Cost of one left-deep order (cheapest method per step).
  JoinPlan evaluateOrder(const std::vector<std::string>& order) const {
    std::vector<std::size_t> perm;
    for (const std::string& n : order) perm.push_back(indexOf(n));
    return evaluate(perm);
  }

  // Brute force: every one of the N! left-deep orders (for testing).
  JoinPlan bruteForce(bool avoidCartesian) const {
    JoinPlan best;
    std::vector<std::size_t> perm(rels_.size());
    for (std::size_t i = 0; i < perm.size(); ++i) perm[i] = i;
    do {
      if (avoidCartesian && !allowedOrder(perm)) continue;
      JoinPlan p = evaluate(perm);
      if (p.cost < best.cost) best = p;
    } while (std::next_permutation(perm.begin(), perm.end()));
    return best;
  }

  // Section 19.5.5 (pp. 725-726): dynamic programming. Optimal plans for subsets
  // are computed bottom-up (increasing subset), keeping only the cheapest plan per
  // subset and never revisiting it; best(S + {j}) = best(S) + cost(S join j).
  JoinPlan dynamicProgramming(bool avoidCartesian) const {
    const std::size_t n = rels_.size();
    const std::uint32_t full = (std::uint32_t{1} << n) - 1;
    std::vector<JoinPlan> best(static_cast<std::size_t>(full) + 1);
    for (std::size_t i = 0; i < n; ++i) {
      JoinPlan& p = best[std::size_t{1} << i];
      p.valid = true;
      p.order = {rels_[i].name};
      p.cost = 0;
    }
    for (std::uint32_t mask = 1; mask <= full; ++mask) {
      if (!best[mask].valid) continue;
      for (std::size_t j = 0; j < n; ++j) {
        const std::uint32_t bit = std::uint32_t{1} << j;
        if (mask & bit) continue;
        if (avoidCartesian && !allowedStep(mask, j)) continue;
        JoinStep st = bestStep(mask, j);
        const double c = best[mask].cost + st.cost;
        JoinPlan& tgt = best[mask | bit];
        if (c < tgt.cost) {
          tgt = best[mask];
          tgt.order.push_back(rels_[j].name);
          tgt.steps.push_back(st);
          tgt.cost = c;
          tgt.valid = true;
        }
      }
    }
    return best[full];
  }

 private:
  std::vector<RelationStats> rels_;
  std::vector<JoinPredicate> preds_;
  double nB_;
  JoinCostModel model_;

  std::size_t indexOf(const std::string& name) const {
    for (std::size_t i = 0; i < rels_.size(); ++i)
      if (rels_[i].name == name) return i;
    throw std::out_of_range("relation " + name + " not in query");
  }
  std::vector<std::string> names(const std::vector<std::size_t>& perm) const {
    std::vector<std::string> out;
    for (std::size_t i : perm) out.push_back(rels_[i].name);
    return out;
  }
  bool inMask(std::uint32_t mask, const std::string& name) const {
    return (mask >> indexOf(name)) & 1u;
  }
  bool connected(std::uint32_t mask, std::size_t j) const {
    for (const JoinPredicate& p : preds_) {
      if (p.left == rels_[j].name && inMask(mask, p.right)) return true;
      if (p.right == rels_[j].name && inMask(mask, p.left)) return true;
    }
    return false;
  }
  // Heuristic (p. 724): a Cartesian product with j is allowed only if no remaining
  // relation can be joined through a predicate ("all joins appear before Cartesian products").
  bool allowedStep(std::uint32_t mask, std::size_t j) const {
    if (connected(mask, j)) return true;
    for (std::size_t k = 0; k < rels_.size(); ++k)
      if (!((mask >> k) & 1u) && k != j && connected(mask, k)) return false;
    return true;
  }
  bool allowedOrder(const std::vector<std::size_t>& perm) const {
    std::uint32_t mask = std::uint32_t{1} << perm[0];
    for (std::size_t k = 1; k < perm.size(); ++k) {
      if (!allowedStep(mask, perm[k])) return false;
      mask |= std::uint32_t{1} << perm[k];
    }
    return true;
  }

  double tuples(std::uint32_t mask) const {
    double t = 1;
    for (std::size_t i = 0; i < rels_.size(); ++i)
      if ((mask >> i) & 1u) t *= rels_[i].r;
    for (const JoinPredicate& p : preds_)
      if (inMask(mask, p.left) && inMask(mask, p.right)) t *= p.js;
    return t;
  }
  double bfr(std::uint32_t mask) const {
    double inv = 0;
    for (std::size_t i = 0; i < rels_.size(); ++i)
      if ((mask >> i) & 1u) inv += 1.0 / rels_[i].bfr;
    return 1.0 / inv;
  }
  double blocks(std::uint32_t mask) const {
    for (std::size_t i = 0; i < rels_.size(); ++i)
      if (mask == (std::uint32_t{1} << i)) return rels_[i].b;
    return std::ceil(tuples(mask) / bfr(mask));
  }

  JoinStep bestStep(std::uint32_t mask, std::size_t j) const {
    std::vector<std::string> innerAttrs;
    double js = SelectivityEstimator::cartesianSelectivity();
    for (const JoinPredicate& p : preds_) {
      if (p.left == rels_[j].name && inMask(mask, p.right)) {
        innerAttrs.push_back(p.leftAttr);
        js *= p.js;
      } else if (p.right == rels_[j].name && inMask(mask, p.left)) {
        innerAttrs.push_back(p.rightAttr);
        js *= p.js;
      }
    }
    const std::uint32_t res = mask | (std::uint32_t{1} << j);
    JoinInput outer{"temp", tuples(mask), blocks(mask)};
    JoinCandidate c = JoinCostModel::cheapest(
        model_.candidatesWithInner(outer, rels_[j], innerAttrs, js, bfr(res), nB_));
    JoinStep st;
    st.inner = rels_[j].name;
    st.method = c.method;
    st.cost = c.cost;
    st.resultTuples = tuples(res);
    st.resultBlocks = blocks(res);
    st.cartesian = innerAttrs.empty();
    return st;
  }

  JoinPlan evaluate(const std::vector<std::size_t>& perm) const {
    JoinPlan p;
    p.valid = true;
    p.cost = 0;
    p.order = names(perm);
    std::uint32_t mask = std::uint32_t{1} << perm[0];
    for (std::size_t k = 1; k < perm.size(); ++k) {
      JoinStep st = bestStep(mask, perm[k]);
      p.cost += st.cost;
      p.steps.push_back(st);
      mask |= std::uint32_t{1} << perm[k];
    }
    return p;
  }
};

// ---------------------------------------------------------------------------
// Section 19.6 (pp. 726-728): cost-based optimization of Q2 with Figure 19.6.
//   SELECT Pnumber, Dnum, Lname, Address, Bdate
//   FROM PROJECT, DEPARTMENT, EMPLOYEE
//   WHERE Dnum=Dnumber AND Mgr_ssn=Ssn AND Plocation='Stafford';
// ---------------------------------------------------------------------------
struct Q2Order1Cost {
  AccessPath selection;           // chosen access path for sigma Plocation='Stafford'
  double selectionIndexCost = 0;  // via PROJ_PLOC: 2 + 10 = 12
  double selectionScanCost = 0;   // table scan: 100
  double temp1Rows = 0;           // 10
  double temp1Bfr = 0;            // 2,000/100 = 20
  double temp1Blocks = 0;         // 1
  double join1ReadCost = 0;       // TEMP1 (1) + DEPARTMENT (5) = 6
  double temp2Rows = 0;           // 10
  double temp2Blocks = 0;         // bfr 5 => 2
  double join1Cost = 0;           // 6 + writing TEMP2 (2) = 8
  double join2Cost = 0;           // 2 + 10 * (x + 1) = 32
  double total = 0;
};

class CostBasedExampleQ2 {
 public:
  // Figure 19.6 (p. 727) column, table and index information.
  static Catalog figure19_6() {
    RelationStats project("PROJECT", 2000, 100);
    project.addAttribute({"Plocation", 200, 1, 200})
        .addAttribute({"Pnumber", 2000, 1, 2000, true})
        .addAttribute({"Dnum", 50, 1, 50})
        .addIndex(IndexStats::fromFigure19_6("PROJ_PLOC", "Plocation", false, 1, 4, 200));
    RelationStats department("DEPARTMENT", 50, 5);
    department.addAttribute({"Dnumber", 50, 1, 50, true}).addAttribute({"Mgr_ssn", 50, 1, 50});
    RelationStats employee("EMPLOYEE", 10000, 2000);
    employee.addAttribute({"Ssn", 10000, 1, 10000, true})
        .addAttribute({"Dno", 50, 1, 50})
        .addAttribute({"Salary", 500, 1, 500})
        .addIndex(IndexStats::fromFigure19_6("EMP_SSN", "Ssn", true, 1, 50, 10000))
        .addIndex(IndexStats::fromFigure19_6("EMP_SAL", "Salary", false, 1, 50, 500));
    Catalog c;
    c.add(project).add(department).add(employee);
    return c;
  }

  // The book's left-deep orders without CARTESIAN PRODUCT (pp. 726-727).
  static std::vector<std::vector<std::string>> joinOrdersWithoutCartesian() {
    return optimizer(figure19_6()).enumerateLeftDeepOrders(true);
  }

  // Join order (1) PROJECT x DEPARTMENT x EMPLOYEE, materialized (pp. 727-728),
  // using the worked-example convention x + s (countRecordPointerBlock = false).
  // The book ends with "the total cost ... is estimated as the sum of the previous
  // costs" without a number; we sum selection + TEMP1 write (1 block) + join 1
  // (including the TEMP2 write) + join 2 (final result pipelined, no write).
  static Q2Order1Cost joinOrder1(double bfrTemp2 = 5) {
    const Catalog cat = figure19_6();
    const RelationStats& P = cat.get("PROJECT");
    const RelationStats& D = cat.get("DEPARTMENT");
    const RelationStats& E = cat.get("EMPLOYEE");
    SelectCostModel sel(false);
    JoinCostModel join(false);
    Q2Order1Cost q;
    const std::vector<SelectCondition> cond{{"Plocation", CompOp::Eq, 0}};
    for (const AccessPath& a : sel.enumerateAccessPaths(P, cond)) {
      if (a.method == "S1a") q.selectionScanCost = a.cost;
      if (a.indexName == "PROJ_PLOC") q.selectionIndexCost = a.cost;
    }
    q.selection = sel.chooseAccessPath(P, cond);
    // TEMP1: Selectivity * Num_rows = (1/200) * 2,000 = 10 rows, bfr = Num_rows/Blocks.
    q.temp1Rows = P.selectionCardinality("Plocation");
    q.temp1Bfr = P.bfr;
    q.temp1Blocks = std::ceil(q.temp1Rows / q.temp1Bfr);
    // Join 1: nested loop, TEMP1 outer (fits in the buffers), DEPARTMENT inner.
    const double js1 = SelectivityEstimator::joinSelectivity(P.ndv("Dnum"), D.ndv("Dnumber"));
    q.temp2Rows = SelectivityEstimator::joinCardinality(js1, q.temp1Rows, D.r);
    q.temp2Blocks = std::ceil(q.temp2Rows / bfrTemp2);
    q.join1ReadCost = JoinCostModel::cJ1(q.temp1Blocks, D.b, js1, q.temp1Rows, D.r, 0);
    q.join1Cost = JoinCostModel::cJ1(q.temp1Blocks, D.b, js1, q.temp1Rows, D.r, bfrTemp2);
    // Join 2: single-loop join probing EMP_SSN (x = 2) per TEMP2 row; pipelined output.
    const IndexStats& empSsn = *E.indexesOn("Ssn").front();
    const double js2 = SelectivityEstimator::joinSelectivity(D.ndv("Mgr_ssn"), E.ndv("Ssn"));
    q.join2Cost = join.cJ2a(q.temp2Blocks, q.temp2Rows, empSsn.x, E.selectionCardinality("Ssn"), js2, E.r, 0);
    q.total = q.selection.cost + q.temp1Blocks + q.join1Cost + q.join2Cost;
    return q;
  }

  // Optimizer over Q2 (PROJECT, DEPARTMENT, EMPLOYEE in FROM order); pass PROJECT
  // already reduced by the selection to cost the plans after sigma.
  static JoinOrderOptimizer optimizer(const Catalog& cat, double nB = 3, bool countRecordPointerBlock = true) {
    return JoinOrderOptimizer({cat.get("PROJECT"), cat.get("DEPARTMENT"), cat.get("EMPLOYEE")},
                              {{"PROJECT", "Dnum", "DEPARTMENT", "Dnumber", 0},
                               {"DEPARTMENT", "Mgr_ssn", "EMPLOYEE", "Ssn", 0}},
                              nB, countRecordPointerBlock);
  }
};

// ---------------------------------------------------------------------------
// Section 19.10 (pp. 737-738): semantic query optimization with schema constraints.
// ---------------------------------------------------------------------------
struct AttrRef {
  std::string alias;
  std::string attribute;
  bool operator==(const AttrRef& o) const { return alias == o.alias && attribute == o.attribute; }
};

struct Predicate {
  enum class Kind { AttrAttr, AttrConst, IsNotNull };
  Kind kind = Kind::AttrAttr;
  AttrRef left;
  CompOp op = CompOp::Eq;
  AttrRef right;      // AttrAttr only
  double constant = 0;  // AttrConst only

  static Predicate attrAttr(AttrRef l, CompOp o, AttrRef r) {
    Predicate p;
    p.kind = Kind::AttrAttr;
    p.left = std::move(l);
    p.op = o;
    p.right = std::move(r);
    return p;
  }
  static Predicate attrConst(AttrRef l, CompOp o, double c) {
    Predicate p;
    p.kind = Kind::AttrConst;
    p.left = std::move(l);
    p.op = o;
    p.constant = c;
    return p;
  }
  static Predicate isNotNull(AttrRef l) {
    Predicate p;
    p.kind = Kind::IsNotNull;
    p.left = std::move(l);
    return p;
  }
  bool references(const std::string& alias) const {
    return left.alias == alias || (kind == Kind::AttrAttr && right.alias == alias);
  }
};

struct FromItem {
  std::string relation;
  std::string alias;
};

// SELECT select FROM from WHERE conjunction of where.
struct SpjQuery {
  std::vector<FromItem> from;
  std::vector<AttrRef> select;
  std::vector<Predicate> where;
};

// For all tuples t1, t2 of `relation`: t1.linkAttr = t2.refAttr implies
// t1.lhsAttr op t2.rhsAttr. E.g. Super_ssn -> Ssn, Salary <= Salary:
// "no employee can earn more than his or her direct supervisor" (p. 737).
struct InterTupleConstraint {
  std::string relation, linkAttr, refAttr, lhsAttr;
  CompOp op = CompOp::Le;
  std::string rhsAttr;
};

// relation.attribute references refRelation.refAttribute (its primary key).
struct ForeignKey {
  std::string relation, attribute, refRelation, refAttribute;
};

class SemanticOptimizer {
 public:
  SemanticOptimizer& addConstraint(InterTupleConstraint c) {
    constraints_.push_back(std::move(c));
    return *this;
  }
  SemanticOptimizer& addForeignKey(ForeignKey fk) {
    fks_.push_back(std::move(fk));
    return *this;
  }

  // a op b  <=>  b flip(op) a.
  static CompOp flip(CompOp op) {
    switch (op) {
      case CompOp::Lt: return CompOp::Gt;
      case CompOp::Le: return CompOp::Ge;
      case CompOp::Gt: return CompOp::Lt;
      case CompOp::Ge: return CompOp::Le;
      default: return op;
    }
  }
  // True if no pair of values satisfies both "a c b" and "a q b". Each operator is
  // the set of outcomes {<, =, >} it admits; the two contradict if the sets are disjoint.
  static bool contradicts(CompOp c, CompOp q) { return (outcomes(c) & outcomes(q)) == 0; }

  // p. 737: if an applicable constraint contradicts the query's condition, the
  // query need not be executed because its result is known to be empty.
  bool provesEmpty(const SpjQuery& q) const {
    for (const InterTupleConstraint& c : constraints_) {
      for (const Predicate& link : q.where) {
        if (link.kind != Predicate::Kind::AttrAttr || link.op != CompOp::Eq) continue;
        for (int orient = 0; orient < 2; ++orient) {
          const AttrRef& a = orient == 0 ? link.left : link.right;
          const AttrRef& b = orient == 0 ? link.right : link.left;
          if (a.attribute != c.linkAttr || b.attribute != c.refAttr) continue;
          if (relationOf(q, a.alias) != c.relation || relationOf(q, b.alias) != c.relation) continue;
          const AttrRef lhs{a.alias, c.lhsAttr}, rhs{b.alias, c.rhsAttr};
          for (const Predicate& p : q.where) {
            if (p.kind != Predicate::Kind::AttrAttr) continue;
            if (p.left == lhs && p.right == rhs && contradicts(c.op, p.op)) return true;
            if (p.left == rhs && p.right == lhs && contradicts(c.op, flip(p.op))) return true;
          }
        }
      }
    }
    return false;
  }

  // p. 738: remove a referenced relation joined only through FK = PK, none of whose
  // attributes is selected or otherwise used, replacing the join by FK IS NOT NULL.
  SpjQuery eliminateRedundantJoins(SpjQuery q) const {
    bool changed = true;
    while (changed) {
      changed = false;
      for (const ForeignKey& fk : fks_) {
        for (const FromItem& e : q.from) {
          for (const FromItem& d : q.from) {
            if (e.alias == d.alias || e.relation != fk.relation || d.relation != fk.refRelation) continue;
            const AttrRef fkRef{e.alias, fk.attribute}, pkRef{d.alias, fk.refAttribute};
            int joinIdx = -1, otherUses = 0;
            for (std::size_t i = 0; i < q.where.size(); ++i) {
              const Predicate& p = q.where[i];
              const bool isJoin = p.kind == Predicate::Kind::AttrAttr && p.op == CompOp::Eq &&
                                  ((p.left == fkRef && p.right == pkRef) || (p.left == pkRef && p.right == fkRef));
              if (isJoin && joinIdx < 0) joinIdx = static_cast<int>(i);
              else if (p.references(d.alias)) ++otherUses;
            }
            for (const AttrRef& s : q.select)
              if (s.alias == d.alias) ++otherUses;
            if (joinIdx < 0 || otherUses > 0) continue;
            const std::string drop = d.alias;
            q.where.erase(q.where.begin() + joinIdx);
            q.where.insert(q.where.begin(), Predicate::isNotNull(fkRef));
            q.from.erase(std::remove_if(q.from.begin(), q.from.end(),
                                        [&](const FromItem& f) { return f.alias == drop; }),
                         q.from.end());
            changed = true;
            break;
          }
          if (changed) break;
        }
        if (changed) break;
      }
    }
    return q;
  }

 private:
  std::vector<InterTupleConstraint> constraints_;
  std::vector<ForeignKey> fks_;

  static unsigned outcomes(CompOp op) {
    // bit 0: <, bit 1: =, bit 2: >
    switch (op) {
      case CompOp::Lt: return 1u;
      case CompOp::Eq: return 2u;
      case CompOp::Gt: return 4u;
      case CompOp::Le: return 3u;
      case CompOp::Ge: return 6u;
      case CompOp::Ne: return 5u;
    }
    return 7u;
  }
  static std::string relationOf(const SpjQuery& q, const std::string& alias) {
    for (const FromItem& f : q.from)
      if (f.alias == alias) return f.relation;
    return "";
  }
};

}  // namespace costopt
}  // namespace dbbook
