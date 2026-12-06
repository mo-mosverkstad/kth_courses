// ============================================================================
// query_processing.cpp
//
// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 18 - Strategies for Query Processing (printed pages 655-690).
//
// Include-only module (no header). External sorting (Section 18.2, Figure 18.2)
// lives in external_sort.cpp and is NOT re-implemented here.
//
// Algorithms implemented (with the book's own labels and pages):
//
//   Section 18.3 SELECT (pp. 663-668)
//     S1  linear search ................ SelectAlgorithms::s1LinearSearch   (p. 663)
//     S2  binary search ................ SelectAlgorithms::s2BinarySearch   (p. 664)
//     S3a primary index (equality) ..... PrimaryIndex::s3aEquality          (p. 664)
//     S3b hash key (equality) .......... HashIndex::s3bEquality             (p. 664)
//     S4  primary index (range) ........ PrimaryIndex::s4Range              (p. 664)
//     S5  clustering index (equality) .. ClusteringIndex::s5Equality        (p. 664)
//     S6  secondary B+-tree (eq/range) . SecondaryIndex::s6Equality/s6Range (p. 664)
//     S7a bitmap index (set of values) . BitmapIndex::s7aInValues           (p. 664)
//     S7b functional index ............. FunctionalIndex::s7bEquality       (p. 665)
//     S8  conjunctive, one index ....... SelectAlgorithms::s8Conjunctive... (p. 665)
//     S9  conjunctive, composite index . CompositeIndex::s9Equality         (p. 665)
//     S10 conjunctive, rid intersection  SelectAlgorithms::s10Conjunctive.. (p. 666)
//     disjunctive selection ............ SelectAlgorithms::disjunctive...   (p. 666)
//     selectivity sl ................... Selectivity::*                     (pp. 667-668)
//
//   Section 18.4 JOIN (pp. 668-676)
//     J1  block nested-loop join ....... JoinAlgorithms::j1BlockNestedLoop  (pp. 668-673)
//     J1  cost bR + ceil(bR/(nB-2))*bS . JoinAlgorithms::j1Cost             (pp. 672-673)
//     J2  index nested-loop join ....... JoinAlgorithms::j2IndexNestedLoop  (p. 669,673)
//     J2  cost bOuter + rOuter*(x+1) ... JoinAlgorithms::j2Cost             (p. 673)
//     J3  sort-merge join (Fig 18.3a) .. JoinAlgorithms::j3SortMerge        (pp. 669-670,674)
//     J3  cost ......................... JoinAlgorithms::j3CostSorted/Sort  (p. 674)
//     J4  partition-hash join .......... JoinAlgorithms::j4PartitionHash    (pp. 669,674-675)
//     J4  cost 3(bR+bS) ................ JoinAlgorithms::j4Cost             (p. 675)
//     hybrid hash join ................. JoinAlgorithms::hybridHash         (pp. 675-676)
//     naive nested loop (reference) .... JoinAlgorithms::naiveNestedLoop    (p. 668)
//
//   Section 18.5 PROJECT / set operations (pp. 676-678)
//     PROJECT dup-elim by sort (Fig 18.3b) ProjectSetOps::projectBySort     (p. 676)
//     PROJECT dup-elim by hashing ........ ProjectSetOps::projectByHash      (p. 676)
//     UNION sort-merge (Fig 18.3c) ....... ProjectSetOps::unionBySort        (p. 677)
//     INTERSECTION sort-merge (Fig 18.3d)  ProjectSetOps::intersectBySort    (p. 677)
//     SET DIFFERENCE sort-merge (Fig 18.3e) ProjectSetOps::differenceBySort  (p. 677)
//     UNION/INTERSECT/DIFFERENCE by hash . ProjectSetOps::*ByHash            (p. 677)
//     CARTESIAN PRODUCT .................. ProjectSetOps::cartesianProduct   (p. 677)
//
//   Section 18.6 aggregates and JOIN variants (pp. 678-681)
//     MIN/MAX/SUM/COUNT/AVG (scan) ....... Aggregates::*                     (p. 678)
//     MAX/MIN via B+-tree ................ Aggregates::maxViaIndex/minViaIndex(pp. 678-679)
//     GROUP BY by sorting ................ Aggregates::groupByBySort         (p. 679)
//     GROUP BY by hashing ................ Aggregates::groupByByHash         (p. 679)
//     left/right/full outer join ......... JoinAlgorithms::leftOuter/..      (pp. 679-681)
//     semi-join / anti-join .............. JoinAlgorithms::semiJoin/antiJoin (p. 681)
//     non-equi (theta) join .............. JoinAlgorithms::thetaJoin         (p. 681)
//
//   Section 18.7 pipelining vs materialization (pp. 681-683)
//     iterator Open/Get_Next/Close ....... Iterator (+ Scan/Select/Join/Project) (p. 682)
//     pipelined select->join->project .... Pipeline::pipelinedSelectJoinProject (pp. 681-682)
//     materialized equivalent ............ Pipeline::materializedSelectJoinProject(p. 681)
//
// Where the book leaves a detail open the simplest deterministic choice is made
// and flagged with a comment. A std::map stands in for a B+-tree and a
// std::unordered_map for a hash file; this is stated at each use.
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace dbbook {
namespace qp {

// A value is a 64-bit integer; a tuple is a fixed list of attribute values.
// Using integers keeps tuples comparable (operator== / operator<) and hashable,
// which is all the chapter's algorithms need.
using Value = long long;
using Tuple = std::vector<Value>;

// NULL marker used to pad unmatched tuples in outer joins (Section 18.6.2).
inline constexpr Value kNull = std::numeric_limits<Value>::min();

// A simple selection predicate over a whole tuple (Section 18.3).
using Predicate = std::function<bool(const Tuple&)>;

// ceil(a / b) for b > 0.
inline std::size_t ceilDiv(std::size_t a, std::size_t b) { return (a + b - 1) / b; }

// Smallest p >= 0 with 2^p >= n, computed with integers (no float error).
inline std::size_t ceilLog2(std::size_t n) {
  if (n <= 1) return 0;
  std::size_t p = 0, reach = 1;
  while (reach < n) { reach *= 2; ++p; }
  return p;
}

// Concatenate two tuples into the combined join result tuple <t, s>.
inline Tuple concatTuple(const Tuple& t, const Tuple& s) {
  Tuple out;
  out.reserve(t.size() + s.size());
  out.insert(out.end(), t.begin(), t.end());
  out.insert(out.end(), s.begin(), s.end());
  return out;
}

// ---------------------------------------------------------------------------
// BlockRelation: records packed into disk blocks of bfr records each, with a
// block-access counter so the SELECT/JOIN cost formulas can be exercised.
// ---------------------------------------------------------------------------
class BlockRelation {
 public:
  BlockRelation() : bfr_(1) {}
  explicit BlockRelation(std::size_t bfr) : bfr_(bfr == 0 ? 1 : bfr) {}

  void add(const Tuple& t) { records_.push_back(t); }

  const std::vector<Tuple>& records() const { return records_; }
  std::size_t numRecords() const { return records_.size(); }
  std::size_t bfr() const { return bfr_; }

  // bR: number of blocks the relation occupies (Section 18.3.4, p. 667).
  std::size_t numBlocks() const {
    return records_.empty() ? 0 : ceilDiv(records_.size(), bfr_);
  }

  // Block-access counter (reads). Reset before a measured operation.
  void resetIo() const { blockReads_ = 0; }
  std::size_t blockReads() const { return blockReads_; }
  void addReads(std::size_t n) const { blockReads_ += n; }

  // Return a copy sorted by attribute `attr` (used to prepare S2 / J3).
  BlockRelation sortedBy(std::size_t attr) const {
    BlockRelation out(bfr_);
    out.records_ = records_;
    std::stable_sort(out.records_.begin(), out.records_.end(),
                     [attr](const Tuple& a, const Tuple& b) { return a[attr] < b[attr]; });
    return out;
  }

 private:
  std::vector<Tuple> records_;
  std::size_t bfr_;
  mutable std::size_t blockReads_ = 0;
};

// Result of a SELECT: the qualifying tuples plus the block accesses it cost.
struct SelectResult {
  std::vector<Tuple> tuples;
  std::size_t blockAccesses = 0;
};

// ---------------------------------------------------------------------------
// Indexes. A std::map stands in for an ordered B+-tree and a std::unordered_map
// for a hash file; the `levels` field models the number of index levels x that
// the book's cost formulas use (cost of an index probe ~ x + 1 block accesses).
// ---------------------------------------------------------------------------

// Primary index: unique key, file physically ordered on the key (p. 664).
class PrimaryIndex {
 public:
  PrimaryIndex(const BlockRelation& rel, std::size_t keyAttr, std::size_t levels)
      : keyAttr_(keyAttr), levels_(levels) {
    ordered_ = rel.records();
    std::stable_sort(ordered_.begin(), ordered_.end(),
                     [keyAttr](const Tuple& a, const Tuple& b) { return a[keyAttr] < b[keyAttr]; });
  }

  // S3a: equality on the key via the primary index -> at most one record.
  // Cost ~ levels + 1 block accesses (walk the index, read one data block).
  SelectResult s3aEquality(Value key) const {
    SelectResult r;
    r.blockAccesses = levels_ + 1;
    auto it = std::lower_bound(ordered_.begin(), ordered_.end(), key,
                               [this](const Tuple& t, Value v) { return t[keyAttr_] < v; });
    if (it != ordered_.end() && (*it)[keyAttr_] == key) r.tuples.push_back(*it);
    return r;
  }

  // S4: range on the key via the primary index. Find the first qualifying
  // record then scan forward (>, >=) or backward (<, <=) in the ordered file.
  // op: '>', 'G' (>=), '<', 'L' (<=).
  SelectResult s4Range(char op, Value v) const {
    SelectResult r;
    r.blockAccesses = levels_ + 1;  // locate the boundary record
    for (const Tuple& t : ordered_) {
      Value k = t[keyAttr_];
      bool keep = (op == '>') ? (k > v) : (op == 'G') ? (k >= v)
                : (op == '<') ? (k < v) : (k <= v);
      if (keep) r.tuples.push_back(t);
    }
    // Scanning the qualifying suffix/prefix touches that many data blocks.
    r.blockAccesses += r.tuples.empty() ? 0 : 1;
    return r;
  }

 private:
  std::vector<Tuple> ordered_;
  std::size_t keyAttr_;
  std::size_t levels_;
};

// Clustering index: nonkey attribute, file ordered so equal values are
// contiguous (p. 664). A std::map models the ordered index.
class ClusteringIndex {
 public:
  ClusteringIndex(const BlockRelation& rel, std::size_t attr, std::size_t levels)
      : levels_(levels) {
    for (const Tuple& t : rel.records()) index_[t[attr]].push_back(t);
  }

  // S5: equality on a nonkey attribute with a clustering index.
  SelectResult s5Equality(Value key) const {
    SelectResult r;
    auto it = index_.find(key);
    if (it != index_.end()) r.tuples = it->second;
    // levels to reach the block + the contiguous blocks that hold the group.
    r.blockAccesses = levels_ + 1;
    return r;
  }

 private:
  std::map<Value, std::vector<Tuple>> index_;
  std::size_t levels_;
};

// Secondary B+-tree index (p. 664). std::map stands in for the B+-tree: its
// ordered keys model the ordered leaf level, so ranges and MIN/MAX walk it.
class SecondaryIndex {
 public:
  SecondaryIndex(const BlockRelation& rel, std::size_t attr, std::size_t levels)
      : levels_(levels) {
    for (const Tuple& t : rel.records()) index_[t[attr]].push_back(t);
  }

  // S6: equality (one record if key, many if not).
  SelectResult s6Equality(Value key) const {
    SelectResult r;
    auto it = index_.find(key);
    if (it != index_.end()) r.tuples = it->second;
    // Each matching record may sit in its own block (records are scattered).
    r.blockAccesses = levels_ + 1 + r.tuples.size();
    return r;
  }

  // S6: range query - walk the ordered leaf entries (p. 664).
  SelectResult s6Range(char op, Value v) const {
    SelectResult r;
    for (const auto& kv : index_) {
      Value k = kv.first;
      bool keep = (op == '>') ? (k > v) : (op == 'G') ? (k >= v)
                : (op == '<') ? (k < v) : (k <= v);
      if (keep) r.tuples.insert(r.tuples.end(), kv.second.begin(), kv.second.end());
    }
    r.blockAccesses = levels_ + 1 + r.tuples.size();
    return r;
  }

  // MAX via the rightmost B+-tree pointer; MIN via the leftmost (pp. 678-679).
  // No data records are retrieved, so the cost is the index height.
  std::optional<Value> rightmostKey() const {
    if (index_.empty()) return std::nullopt;
    return index_.rbegin()->first;
  }
  std::optional<Value> leftmostKey() const {
    if (index_.empty()) return std::nullopt;
    return index_.begin()->first;
  }
  std::size_t levels() const { return levels_; }

 private:
  std::map<Value, std::vector<Tuple>> index_;
  std::size_t levels_;
};

// Hash index on a key attribute (p. 664). std::unordered_map stands in for the
// hash file.
class HashIndex {
 public:
  HashIndex(const BlockRelation& rel, std::size_t attr) {
    for (const Tuple& t : rel.records()) index_[t[attr]].push_back(t);
  }

  // S3b: equality on a key via the hash key -> at most one record, ~1 access.
  SelectResult s3bEquality(Value key) const {
    SelectResult r;
    auto it = index_.find(key);
    if (it != index_.end()) r.tuples = it->second;
    r.blockAccesses = 1;  // one bucket access on average
    return r;
  }

  // Used by J2 (index nested-loop) and by hash set operations.
  const std::vector<Tuple>* probe(Value key) const {
    auto it = index_.find(key);
    return it == index_.end() ? nullptr : &it->second;
  }

 private:
  std::unordered_map<Value, std::vector<Tuple>> index_;
};

// Composite index on <A, B> for S9 (p. 665). Keyed on the pair of attributes.
class CompositeIndex {
 public:
  CompositeIndex(const BlockRelation& rel, std::size_t a, std::size_t b, std::size_t levels)
      : levels_(levels) {
    for (const Tuple& t : rel.records()) index_[{t[a], t[b]}].push_back(t);
  }

  // S9: two equality conditions answered directly by the composite index.
  SelectResult s9Equality(Value a, Value b) const {
    SelectResult r;
    auto it = index_.find({a, b});
    if (it != index_.end()) r.tuples = it->second;
    r.blockAccesses = levels_ + 1;
    return r;
  }

 private:
  std::map<std::pair<Value, Value>, std::vector<Tuple>> index_;
  std::size_t levels_;
};

// Bitmap index for S7a (p. 664): one bit-vector per attribute value, OR-ed over
// the requested set of values.
class BitmapIndex {
 public:
  BitmapIndex(const BlockRelation& rel, std::size_t attr) : n_(rel.numRecords()) {
    records_ = rel.records();
    for (std::size_t i = 0; i < records_.size(); ++i) {
      std::vector<char>& bm = bitmaps_[records_[i][attr]];
      if (bm.empty()) bm.assign(n_, 0);
      bm[i] = 1;
    }
  }

  // S7a: attribute IN {values} - OR the per-value bitmaps.
  SelectResult s7aInValues(const std::vector<Value>& values) const {
    std::vector<char> result(n_, 0);
    for (Value v : values) {
      auto it = bitmaps_.find(v);
      if (it == bitmaps_.end()) continue;
      for (std::size_t i = 0; i < n_; ++i) result[i] = result[i] | it->second[i];
    }
    SelectResult r;
    for (std::size_t i = 0; i < n_; ++i)
      if (result[i]) r.tuples.push_back(records_[i]);
    r.blockAccesses = values.size();  // one bitmap vector read per value
    return r;
  }

 private:
  std::vector<Tuple> records_;
  std::map<Value, std::vector<char>> bitmaps_;
  std::size_t n_;
};

// Functional index for S7b (p. 665): indexed on f(tuple).
class FunctionalIndex {
 public:
  using Fn = std::function<Value(const Tuple&)>;
  FunctionalIndex(const BlockRelation& rel, Fn f, std::size_t levels)
      : f_(std::move(f)), levels_(levels) {
    for (const Tuple& t : rel.records()) index_[f_(t)].push_back(t);
  }

  // S7b: equality on the indexed expression value.
  SelectResult s7bEquality(Value key) const {
    SelectResult r;
    auto it = index_.find(key);
    if (it != index_.end()) r.tuples = it->second;
    r.blockAccesses = levels_ + 1;
    return r;
  }

 private:
  Fn f_;
  std::map<Value, std::vector<Tuple>> index_;
  std::size_t levels_;
};

// ---------------------------------------------------------------------------
// Section 18.3: SELECT algorithms that are not tied to a single index object.
// ---------------------------------------------------------------------------
class SelectAlgorithms {
 public:
  // S1: linear (brute force) search - read every block, test every record.
  static SelectResult s1LinearSearch(const BlockRelation& rel, const Predicate& pred) {
    SelectResult r;
    for (const Tuple& t : rel.records())
      if (pred(t)) r.tuples.push_back(t);
    r.blockAccesses = rel.numBlocks();  // every block is read once
    return r;
  }

  // S2: binary search - equality on a key attribute on which the file is
  // ordered. The relation must already be sorted on `keyAttr`.
  static SelectResult s2BinarySearch(const BlockRelation& sortedRel, std::size_t keyAttr,
                                     Value key) {
    const std::vector<Tuple>& recs = sortedRel.records();
    SelectResult r;
    auto it = std::lower_bound(recs.begin(), recs.end(), key,
                               [keyAttr](const Tuple& t, Value v) { return t[keyAttr] < v; });
    if (it != recs.end() && (*it)[keyAttr] == key) r.tuples.push_back(*it);
    // ~ log2(b) block accesses to locate the record (p. 664).
    r.blockAccesses = ceilLog2(sortedRel.numBlocks());
    return r;
  }

  // S8: conjunctive selection using one index. Retrieve by the indexed
  // condition, then check the remaining conditions in memory (p. 665).
  // `indexed` returns the candidate tuples via some S2..S6 method; `rest` is
  // the conjunction of the remaining simple conditions.
  static SelectResult s8ConjunctiveOneIndex(const SelectResult& indexed, const Predicate& rest) {
    SelectResult r;
    r.blockAccesses = indexed.blockAccesses;
    for (const Tuple& t : indexed.tuples)
      if (rest(t)) r.tuples.push_back(t);
    return r;
  }

  // S10: conjunctive selection by intersection of record pointers (p. 666).
  // Each simple condition yields a set of record ids (positions); intersect
  // them, fetch the records, then test any conditions without an index.
  static SelectResult s10ConjunctiveRidIntersection(
      const BlockRelation& rel, const std::vector<std::vector<std::size_t>>& ridSets,
      const Predicate& residual) {
    SelectResult r;
    if (ridSets.empty()) return r;
    std::set<std::size_t> acc(ridSets[0].begin(), ridSets[0].end());
    for (std::size_t s = 1; s < ridSets.size(); ++s) {
      std::set<std::size_t> cur(ridSets[s].begin(), ridSets[s].end());
      std::set<std::size_t> next;
      std::set_intersection(acc.begin(), acc.end(), cur.begin(), cur.end(),
                            std::inserter(next, next.begin()));
      acc.swap(next);
    }
    const std::vector<Tuple>& recs = rel.records();
    for (std::size_t rid : acc) {
      if (rid < recs.size() && residual(recs[rid])) r.tuples.push_back(recs[rid]);
    }
    r.blockAccesses = acc.size();  // one fetch per surviving record id
    return r;
  }

  // Disjunctive selection (p. 666): union of the per-condition results. If any
  // condition lacks an access path a linear search is forced; otherwise union
  // the per-condition results and remove duplicates.
  static SelectResult disjunctiveLinear(const BlockRelation& rel,
                                        const std::vector<Predicate>& conditions) {
    SelectResult r;
    for (const Tuple& t : rel.records()) {
      bool any = false;
      for (const Predicate& c : conditions)
        if (c(t)) { any = true; break; }
      if (any) r.tuples.push_back(t);
    }
    r.blockAccesses = rel.numBlocks();  // no access path on some OR term
    return r;
  }

  // Disjunctive selection when every term has an access path: union the result
  // sets (here passed in) and drop duplicates.
  static SelectResult disjunctiveUnion(const std::vector<SelectResult>& perCondition) {
    SelectResult r;
    std::set<Tuple> seen;
    for (const SelectResult& sr : perCondition) {
      r.blockAccesses += sr.blockAccesses;
      for (const Tuple& t : sr.tuples)
        if (seen.insert(t).second) r.tuples.push_back(t);
    }
    return r;
  }
};

// ---------------------------------------------------------------------------
// Section 18.3.4: selectivity estimation (pp. 667-668). Assumes uniform
// distribution, as the book does.
// ---------------------------------------------------------------------------
class Selectivity {
 public:
  // Equality on a key attribute: sl = 1 / |r(R)|.
  static double equalityKey(std::size_t r) {
    return r == 0 ? 0.0 : 1.0 / static_cast<double>(r);
  }
  // Equality on a nonkey attribute with i distinct values: sl = 1 / i.
  static double equalityNonKey(std::size_t i) {
    return i == 0 ? 0.0 : 1.0 / static_cast<double>(i);
  }
  // Range A >= v: 0 if v > max, else (max - v) / (max - min).
  static double rangeGE(Value v, Value minA, Value maxA) {
    if (v > maxA) return 0.0;
    if (maxA == minA) return v <= minA ? 1.0 : 0.0;
    double sl = static_cast<double>(maxA - v) / static_cast<double>(maxA - minA);
    if (sl < 0.0) sl = 0.0;
    if (sl > 1.0) sl = 1.0;
    return sl;
  }
  // Estimated number of matching records = |r(R)| * sl.
  static double estimatedMatches(std::size_t r, double sl) {
    return static_cast<double>(r) * sl;
  }
};

// Result of a JOIN: the joined tuples plus the block accesses counted.
struct JoinResult {
  std::vector<Tuple> tuples;
  std::size_t blockAccesses = 0;
};

// ---------------------------------------------------------------------------
// Section 18.4 / 18.6.2: JOIN algorithms (equijoin R.A = S.B) and variants.
// ---------------------------------------------------------------------------
class JoinAlgorithms {
 public:
  // ---- Cost formulas (block accesses) ----

  // J1 reads: bOuter + ceil(bOuter/(nB-2)) * bInner  (pp. 672-673).
  static std::size_t j1Cost(std::size_t bOuter, std::size_t bInner, std::size_t nB,
                            std::size_t bRES = 0) {
    if (nB < 3) throw std::invalid_argument("J1 needs nB >= 3");
    return bOuter + ceilDiv(bOuter, nB - 2) * bInner + bRES;
  }

  // J2 index nested-loop: bOuter + rOuter * (indexLevels + 1)  (p. 673).
  static std::size_t j2Cost(std::size_t bOuter, std::size_t rOuter, std::size_t indexLevels,
                            std::size_t bRES = 0) {
    return bOuter + rOuter * (indexLevels + 1) + bRES;
  }

  // J3 sort-merge, files already sorted: bR + bS  (p. 674).
  static std::size_t j3CostSorted(std::size_t bR, std::size_t bS, std::size_t bRES = 0) {
    return bR + bS + bRES;
  }
  // J3 including the rough sort cost b*log2(b) for both files (p. 674).
  static std::size_t j3CostWithSort(std::size_t bR, std::size_t bS, std::size_t bRES = 0) {
    return bR + bS + bR * ceilLog2(bR) + bS * ceilLog2(bS) + bRES;
  }

  // J4 partition-hash: 3 * (bR + bS)  (+ bRES)  (p. 675).
  static std::size_t j4Cost(std::size_t bR, std::size_t bS, std::size_t bRES = 0) {
    return 3 * (bR + bS) + bRES;
  }
  // J4 when the smaller file fits in memory (nB > bR + 2): bR + bS  (p. 675).
  static std::size_t j4CostInMemory(std::size_t bR, std::size_t bS, std::size_t bRES = 0) {
    return bR + bS + bRES;
  }

  // ---- Reference implementation: naive nested loop over records (p. 668) ----
  static JoinResult naiveNestedLoop(const BlockRelation& r, const BlockRelation& s,
                                    std::size_t a, std::size_t b) {
    JoinResult out;
    for (const Tuple& tr : r.records())
      for (const Tuple& ts : s.records())
        if (tr[a] == ts[b]) out.tuples.push_back(concatTuple(tr, ts));
    return out;
  }

  // ---- J1: block nested-loop join (pp. 668-673) ----
  // nB buffers: nB-2 for the outer file, 1 for the inner, 1 for the result.
  static JoinResult j1BlockNestedLoop(const BlockRelation& outer, const BlockRelation& inner,
                                      std::size_t aOuter, std::size_t bInner, std::size_t nB) {
    if (nB < 3) throw std::invalid_argument("J1 needs nB >= 3");
    JoinResult out;
    const std::vector<Tuple>& ro = outer.records();
    const std::vector<Tuple>& ri = inner.records();
    std::size_t chunk = (nB - 2) * outer.bfr();  // records read per outer load
    for (std::size_t base = 0; base < ro.size(); base += chunk) {
      std::size_t end = std::min(base + chunk, ro.size());
      for (const Tuple& ts : ri)                 // one pass of the inner per chunk
        for (std::size_t k = base; k < end; ++k)
          if (ro[k][aOuter] == ts[bInner]) out.tuples.push_back(concatTuple(ro[k], ts));
    }
    out.blockAccesses = j1Cost(outer.numBlocks(), inner.numBlocks(), nB);
    return out;
  }

  // ---- J2: index-based (single-loop) nested-loop join (p. 669) ----
  // Loop over `outer`; probe a hash index on the inner's join attribute.
  static JoinResult j2IndexNestedLoop(const BlockRelation& outer, std::size_t aOuter,
                                      const HashIndex& innerIndex) {
    JoinResult out;
    for (const Tuple& tr : outer.records()) {
      const std::vector<Tuple>* matches = innerIndex.probe(tr[aOuter]);
      if (matches)
        for (const Tuple& ts : *matches) out.tuples.push_back(concatTuple(tr, ts));
    }
    return out;
  }

  // ---- J3: sort-merge join, exactly Figure 18.3(a) (pp. 669-670) ----
  // The figure assumes at least one join attribute is a key; when both are
  // nonkey the book notes the method needs slight modification.
  static JoinResult j3SortMerge(const BlockRelation& r, const BlockRelation& s,
                                std::size_t a, std::size_t b) {
    std::vector<Tuple> R = r.sortedBy(a).records();  // sort R on A
    std::vector<Tuple> S = s.sortedBy(b).records();  // sort S on B
    JoinResult out;
    std::size_t n = R.size(), m = S.size();
    std::size_t i = 0, j = 0;
    while (i < n && j < m) {
      if (R[i][a] > S[j][b]) {
        ++j;
      } else if (R[i][a] < S[j][b]) {
        ++i;
      } else {  // R(i)[A] = S(j)[B]: output the matched tuple
        out.tuples.push_back(concatTuple(R[i], S[j]));
        std::size_t l = j + 1;  // other S tuples matching R(i)
        while (l < m && R[i][a] == S[l][b]) { out.tuples.push_back(concatTuple(R[i], S[l])); ++l; }
        std::size_t k = i + 1;  // other R tuples matching S(j)
        while (k < n && R[k][a] == S[j][b]) { out.tuples.push_back(concatTuple(R[k], S[j])); ++k; }
        i = k;
        j = l;
      }
    }
    out.blockAccesses = j3CostSorted(r.numBlocks(), s.numBlocks());
    return out;
  }

  // ---- J4: partition-hash join (pp. 669, 674-675) ----
  // Partitioning phase: hash both files into M partitions. Probing phase:
  // join each matching pair (Ri, Si) with an in-memory hash table.
  static JoinResult j4PartitionHash(const BlockRelation& r, const BlockRelation& s,
                                    std::size_t a, std::size_t b, std::size_t M) {
    if (M == 0) M = 1;
    auto part = [M](Value v) { return static_cast<std::size_t>((v % static_cast<Value>(M) +
                                                                static_cast<Value>(M)) %
                                                               static_cast<Value>(M)); };
    // Partitioning phase.
    std::vector<std::vector<Tuple>> Rp(M), Sp(M);
    for (const Tuple& t : r.records()) Rp[part(t[a])].push_back(t);
    for (const Tuple& t : s.records()) Sp[part(t[b])].push_back(t);
    // Probing phase: build an in-memory hash table on Ri, probe with Si.
    JoinResult out;
    for (std::size_t p = 0; p < M; ++p) {
      std::unordered_map<Value, std::vector<Tuple>> table;  // different "hash fn"
      for (const Tuple& t : Rp[p]) table[t[a]].push_back(t);
      for (const Tuple& ts : Sp[p]) {
        auto it = table.find(ts[b]);
        if (it != table.end())
          for (const Tuple& tr : it->second) out.tuples.push_back(concatTuple(tr, ts));
      }
    }
    out.blockAccesses = j4Cost(r.numBlocks(), s.numBlocks());
    return out;
  }

  // ---- Hybrid hash join (pp. 675-676) ----
  // Partition 1 of the smaller file (r) stays in memory and is joined while the
  // larger file (s) is partitioned, so only M-1 partition pairs hit disk. The
  // result multiset is the same as J4; the saving is in block accesses.
  static JoinResult hybridHash(const BlockRelation& r, const BlockRelation& s,
                               std::size_t a, std::size_t b, std::size_t M) {
    if (M == 0) M = 1;
    auto part = [M](Value v) { return static_cast<std::size_t>((v % static_cast<Value>(M) +
                                                                static_cast<Value>(M)) %
                                                               static_cast<Value>(M)); };
    // Pass 1: partition smaller file r; keep partition 0 as an in-memory table.
    std::unordered_map<Value, std::vector<Tuple>> mem;          // partition 0, resident
    std::vector<std::vector<Tuple>> Rp(M);
    for (const Tuple& t : r.records()) {
      std::size_t p = part(t[a]);
      if (p == 0) mem[t[a]].push_back(t);
      else Rp[p].push_back(t);
    }
    // Pass 2: partition larger file s; records hashing to partition 0 join now.
    JoinResult out;
    std::vector<std::vector<Tuple>> Sp(M);
    for (const Tuple& ts : s.records()) {
      std::size_t p = part(ts[b]);
      if (p == 0) {
        auto it = mem.find(ts[b]);
        if (it != mem.end())
          for (const Tuple& tr : it->second) out.tuples.push_back(concatTuple(tr, ts));
      } else {
        Sp[p].push_back(ts);
      }
    }
    // Probing phase for the M-1 on-disk pairs.
    for (std::size_t p = 1; p < M; ++p) {
      std::unordered_map<Value, std::vector<Tuple>> table;
      for (const Tuple& t : Rp[p]) table[t[a]].push_back(t);
      for (const Tuple& ts : Sp[p]) {
        auto it = table.find(ts[b]);
        if (it != table.end())
          for (const Tuple& tr : it->second) out.tuples.push_back(concatTuple(tr, ts));
      }
    }
    return out;
  }

  // ---- Section 18.6.2: outer joins (pp. 679-681) ----
  // Left outer join by modifying the nested loop: every left (outer) tuple
  // appears; unmatched ones are padded with NULLs for S's attributes.
  static JoinResult leftOuter(const BlockRelation& r, const BlockRelation& s,
                              std::size_t a, std::size_t b, std::size_t sWidth) {
    JoinResult out;
    for (const Tuple& tr : r.records()) {
      bool matched = false;
      for (const Tuple& ts : s.records())
        if (tr[a] == ts[b]) { out.tuples.push_back(concatTuple(tr, ts)); matched = true; }
      if (!matched) out.tuples.push_back(concatTuple(tr, Tuple(sWidth, kNull)));
    }
    return out;
  }

  // Right outer join = left outer join with the operands switched (p. 681),
  // but with the attribute order kept as <R, S>.
  static JoinResult rightOuter(const BlockRelation& r, const BlockRelation& s,
                               std::size_t a, std::size_t b, std::size_t rWidth) {
    JoinResult out;
    for (const Tuple& ts : s.records()) {
      bool matched = false;
      for (const Tuple& tr : r.records())
        if (tr[a] == ts[b]) { out.tuples.push_back(concatTuple(tr, ts)); matched = true; }
      if (!matched) out.tuples.push_back(concatTuple(Tuple(rWidth, kNull), ts));
    }
    return out;
  }

  // Full outer join: inner join plus unmatched tuples from both sides (p. 681).
  static JoinResult fullOuter(const BlockRelation& r, const BlockRelation& s,
                              std::size_t a, std::size_t b, std::size_t rWidth,
                              std::size_t sWidth) {
    JoinResult out;
    std::vector<char> sMatched(s.records().size(), 0);
    const std::vector<Tuple>& S = s.records();
    for (const Tuple& tr : r.records()) {
      bool matched = false;
      for (std::size_t j = 0; j < S.size(); ++j)
        if (tr[a] == S[j][b]) {
          out.tuples.push_back(concatTuple(tr, S[j]));
          sMatched[j] = 1;
          matched = true;
        }
      if (!matched) out.tuples.push_back(concatTuple(tr, Tuple(sWidth, kNull)));
    }
    for (std::size_t j = 0; j < S.size(); ++j)
      if (!sMatched[j]) out.tuples.push_back(concatTuple(Tuple(rWidth, kNull), S[j]));
    return out;
  }

  // ---- Semi-join and anti-join (p. 681) ----
  // Semi-join: return a left (R) tuple at its first match with S; used to
  // unnest EXISTS / IN / ANY (Section 18.1.1).
  static JoinResult semiJoin(const BlockRelation& r, const BlockRelation& s,
                             std::size_t a, std::size_t b) {
    std::unordered_set<Value> keys;
    for (const Tuple& ts : s.records()) keys.insert(ts[b]);
    JoinResult out;
    for (const Tuple& tr : r.records())
      if (keys.count(tr[a])) out.tuples.push_back(tr);  // stop at first match
    return out;
  }

  // Anti-join: return a left tuple only if it matches no S tuple; used to
  // unnest NOT EXISTS / NOT IN / ALL (Section 18.1.1).
  static JoinResult antiJoin(const BlockRelation& r, const BlockRelation& s,
                             std::size_t a, std::size_t b) {
    std::unordered_set<Value> keys;
    for (const Tuple& ts : s.records()) keys.insert(ts[b]);
    JoinResult out;
    for (const Tuple& tr : r.records())
      if (!keys.count(tr[a])) out.tuples.push_back(tr);
    return out;
  }

  // ---- Non-equi (theta) join (p. 681). Any comparator; hash methods cannot
  // be used, so this is a nested loop. ----
  static JoinResult thetaJoin(const BlockRelation& r, const BlockRelation& s, std::size_t a,
                              std::size_t b,
                              const std::function<bool(Value, Value)>& cmp) {
    JoinResult out;
    for (const Tuple& tr : r.records())
      for (const Tuple& ts : s.records())
        if (cmp(tr[a], ts[b])) out.tuples.push_back(concatTuple(tr, ts));
    return out;
  }
};

// ---------------------------------------------------------------------------
// Section 18.5: PROJECT and set operations (pp. 676-678).
// ---------------------------------------------------------------------------
class ProjectSetOps {
 public:
  // Project a tuple onto the attribute positions in `attrs`.
  static Tuple projectTuple(const Tuple& t, const std::vector<std::size_t>& attrs) {
    Tuple out;
    out.reserve(attrs.size());
    for (std::size_t a : attrs) out.push_back(t[a]);
    return out;
  }

  // PROJECT with duplicate elimination by sorting, Figure 18.3(b) (p. 676).
  // If `hasKey` the attribute list includes a key of R, so no dedup is needed.
  static std::vector<Tuple> projectBySort(const BlockRelation& rel,
                                          const std::vector<std::size_t>& attrs, bool hasKey) {
    std::vector<Tuple> tprime;
    tprime.reserve(rel.numRecords());
    for (const Tuple& t : rel.records()) tprime.push_back(projectTuple(t, attrs));
    if (hasKey) return tprime;  // T <- T'
    std::sort(tprime.begin(), tprime.end());  // duplicates become consecutive
    std::vector<Tuple> out;
    for (std::size_t i = 0; i < tprime.size();) {
      out.push_back(tprime[i]);
      std::size_t j = i + 1;
      while (j < tprime.size() && tprime[j] == tprime[i]) ++j;  // skip duplicates
      i = j;
    }
    return out;
  }

  // PROJECT with duplicate elimination by hashing (p. 676).
  static std::vector<Tuple> projectByHash(const BlockRelation& rel,
                                          const std::vector<std::size_t>& attrs, bool hasKey) {
    std::vector<Tuple> out;
    if (hasKey) {
      for (const Tuple& t : rel.records()) out.push_back(projectTuple(t, attrs));
      return out;
    }
    std::set<Tuple> seen;  // std::set stands in for the in-memory hash buckets
    for (const Tuple& t : rel.records()) {
      Tuple p = projectTuple(t, attrs);
      if (seen.insert(p).second) out.push_back(p);  // only insert if not a duplicate
    }
    return out;
  }

  // UNION R u S by sort-merge, Figure 18.3(c) (p. 677). Union-compatible, sets.
  static std::vector<Tuple> unionBySort(const BlockRelation& r, const BlockRelation& s) {
    std::vector<Tuple> R = sortedUnique(r), S = sortedUnique(s);
    std::vector<Tuple> out;
    std::size_t i = 0, j = 0, n = R.size(), m = S.size();
    while (i < n && j < m) {
      if (R[i] > S[j]) { out.push_back(S[j]); ++j; }
      else if (R[i] < S[j]) { out.push_back(R[i]); ++i; }
      else { ++j; }  // equal: skip one duplicate (output R[i] when i advances)
    }
    while (i < n) { out.push_back(R[i]); ++i; }
    while (j < m) { out.push_back(S[j]); ++j; }
    // Output the kept copy of equal tuples that the merge skipped.
    return dedupMerge(out);
  }

  // INTERSECTION R n S by sort-merge, Figure 18.3(d) (p. 677).
  static std::vector<Tuple> intersectBySort(const BlockRelation& r, const BlockRelation& s) {
    std::vector<Tuple> R = sortedUnique(r), S = sortedUnique(s);
    std::vector<Tuple> out;
    std::size_t i = 0, j = 0, n = R.size(), m = S.size();
    while (i < n && j < m) {
      if (R[i] > S[j]) ++j;
      else if (R[i] < S[j]) ++i;
      else { out.push_back(R[i]); ++i; ++j; }  // present in both
    }
    return out;
  }

  // SET DIFFERENCE R - S by sort-merge, Figure 18.3(e) (p. 677).
  static std::vector<Tuple> differenceBySort(const BlockRelation& r, const BlockRelation& s) {
    std::vector<Tuple> R = sortedUnique(r), S = sortedUnique(s);
    std::vector<Tuple> out;
    std::size_t i = 0, j = 0, n = R.size(), m = S.size();
    while (i < n && j < m) {
      if (R[i] > S[j]) ++j;
      else if (R[i] < S[j]) { out.push_back(R[i]); ++i; }  // R(i) has no match in S
      else { ++i; ++j; }
    }
    while (i < n) { out.push_back(R[i]); ++i; }
    return out;
  }

  // Hash variants (p. 677): build buckets from R, then probe with S.
  static std::vector<Tuple> unionByHash(const BlockRelation& r, const BlockRelation& s) {
    std::set<Tuple> bucket;  // stands in for the in-memory hash buckets
    std::vector<Tuple> out;
    for (const Tuple& t : r.records())
      if (bucket.insert(t).second) out.push_back(t);
    for (const Tuple& t : s.records())
      if (bucket.insert(t).second) out.push_back(t);  // do not insert duplicates
    return out;
  }
  static std::vector<Tuple> intersectByHash(const BlockRelation& r, const BlockRelation& s) {
    std::set<Tuple> bucket(r.records().begin(), r.records().end());
    std::set<Tuple> emitted;
    std::vector<Tuple> out;
    for (const Tuple& t : s.records())
      if (bucket.count(t) && emitted.insert(t).second) out.push_back(t);
    return out;
  }
  static std::vector<Tuple> differenceByHash(const BlockRelation& r, const BlockRelation& s) {
    std::set<Tuple> bucket(r.records().begin(), r.records().end());
    for (const Tuple& t : s.records()) bucket.erase(t);  // remove matches
    return std::vector<Tuple>(bucket.begin(), bucket.end());
  }

  // CARTESIAN PRODUCT R x S (p. 677): n*m records, j+k attributes.
  static std::vector<Tuple> cartesianProduct(const BlockRelation& r, const BlockRelation& s) {
    std::vector<Tuple> out;
    out.reserve(r.numRecords() * s.numRecords());
    for (const Tuple& tr : r.records())
      for (const Tuple& ts : s.records()) out.push_back(concatTuple(tr, ts));
    return out;
  }

 private:
  static std::vector<Tuple> sortedUnique(const BlockRelation& rel) {
    std::vector<Tuple> v = rel.records();
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
  }
  static std::vector<Tuple> dedupMerge(std::vector<Tuple> v) {
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
  }
};

// ---------------------------------------------------------------------------
// Section 18.6.1: aggregate operations (pp. 678-679).
// ---------------------------------------------------------------------------
class Aggregates {
 public:
  static std::optional<Value> minScan(const BlockRelation& rel, std::size_t attr) {
    const auto& recs = rel.records();
    if (recs.empty()) return std::nullopt;
    Value m = recs[0][attr];
    for (const Tuple& t : recs) m = std::min(m, t[attr]);
    return m;
  }
  static std::optional<Value> maxScan(const BlockRelation& rel, std::size_t attr) {
    const auto& recs = rel.records();
    if (recs.empty()) return std::nullopt;
    Value m = recs[0][attr];
    for (const Tuple& t : recs) m = std::max(m, t[attr]);
    return m;
  }
  static Value sumScan(const BlockRelation& rel, std::size_t attr) {
    Value s = 0;
    for (const Tuple& t : rel.records()) s += t[attr];
    return s;
  }
  static std::size_t countScan(const BlockRelation& rel) { return rel.numRecords(); }
  static double avgScan(const BlockRelation& rel, std::size_t attr) {
    if (rel.numRecords() == 0) return 0.0;
    return static_cast<double>(sumScan(rel, attr)) / static_cast<double>(rel.numRecords());
  }

  // MAX/MIN via a B+-tree index: rightmost / leftmost entry, no record fetch.
  static std::optional<Value> maxViaIndex(const SecondaryIndex& idx) { return idx.rightmostKey(); }
  static std::optional<Value> minViaIndex(const SecondaryIndex& idx) { return idx.leftmostKey(); }

  // GROUP BY grouping attribute -> AVG, computed by sorting (p. 679). Returns
  // (group value, average) pairs ordered by the group value.
  static std::vector<std::pair<Value, double>> groupByBySort(const BlockRelation& rel,
                                                             std::size_t groupAttr,
                                                             std::size_t aggAttr) {
    std::vector<Tuple> recs = rel.records();
    std::sort(recs.begin(), recs.end(),
              [groupAttr](const Tuple& a, const Tuple& b) { return a[groupAttr] < b[groupAttr]; });
    std::vector<std::pair<Value, double>> out;
    std::size_t i = 0;
    while (i < recs.size()) {
      Value g = recs[i][groupAttr];
      Value sum = 0;
      std::size_t cnt = 0, j = i;
      while (j < recs.size() && recs[j][groupAttr] == g) { sum += recs[j][aggAttr]; ++cnt; ++j; }
      out.emplace_back(g, static_cast<double>(sum) / static_cast<double>(cnt));
      i = j;
    }
    return out;
  }

  // GROUP BY by hashing (p. 679). Result sorted by group value for determinism.
  static std::vector<std::pair<Value, double>> groupByByHash(const BlockRelation& rel,
                                                             std::size_t groupAttr,
                                                             std::size_t aggAttr) {
    std::map<Value, std::pair<Value, std::size_t>> groups;  // group -> (sum, count)
    for (const Tuple& t : rel.records()) {
      auto& g = groups[t[groupAttr]];
      g.first += t[aggAttr];
      g.second += 1;
    }
    std::vector<std::pair<Value, double>> out;
    for (const auto& kv : groups)
      out.emplace_back(kv.first,
                       static_cast<double>(kv.second.first) / static_cast<double>(kv.second.second));
    return out;
  }
};

// ---------------------------------------------------------------------------
// Section 18.7: pipelining via iterators with Open / Get_Next / Close (p. 682).
// ---------------------------------------------------------------------------
class Iterator {
 public:
  virtual ~Iterator() = default;
  virtual void open() = 0;
  virtual bool getNext(Tuple& out) = 0;  // false when exhausted
  virtual void close() = 0;
};

// Scan iterator over an in-memory relation (models a sequential file scan).
class ScanIterator : public Iterator {
 public:
  explicit ScanIterator(const BlockRelation& rel) : recs_(rel.records()) {}
  void open() override { pos_ = 0; }
  bool getNext(Tuple& out) override {
    if (pos_ >= recs_.size()) return false;
    out = recs_[pos_++];
    return true;
  }
  void close() override { pos_ = 0; }

 private:
  std::vector<Tuple> recs_;
  std::size_t pos_ = 0;
};

// Select iterator: streams tuples from its child that satisfy the predicate.
class SelectIterator : public Iterator {
 public:
  SelectIterator(std::unique_ptr<Iterator> child, Predicate pred)
      : child_(std::move(child)), pred_(std::move(pred)) {}
  void open() override { child_->open(); }
  bool getNext(Tuple& out) override {
    Tuple t;
    while (child_->getNext(t))
      if (pred_(t)) { out = t; return true; }
    return false;
  }
  void close() override { child_->close(); }

 private:
  std::unique_ptr<Iterator> child_;
  Predicate pred_;
};

// Equijoin iterator (tuple-based nested loop, p. 682). The inner input is read
// once into memory on open(); the outer input is pipelined. This matches the
// book's note that an input needing several passes must be materialized.
class JoinIterator : public Iterator {
 public:
  JoinIterator(std::unique_ptr<Iterator> outer, std::unique_ptr<Iterator> inner,
               std::size_t aOuter, std::size_t bInner)
      : outer_(std::move(outer)), inner_(std::move(inner)), a_(aOuter), b_(bInner) {}

  void open() override {
    inner_->open();
    innerBuf_.clear();
    Tuple t;
    while (inner_->getNext(t)) innerBuf_.push_back(t);
    inner_->close();
    outer_->open();
    haveOuter_ = outer_->getNext(curOuter_);
    innerPos_ = 0;
  }

  bool getNext(Tuple& out) override {
    while (haveOuter_) {
      while (innerPos_ < innerBuf_.size()) {
        const Tuple& ts = innerBuf_[innerPos_++];
        if (curOuter_[a_] == ts[b_]) { out = concatTuple(curOuter_, ts); return true; }
      }
      haveOuter_ = outer_->getNext(curOuter_);
      innerPos_ = 0;
    }
    return false;
  }

  void close() override { outer_->close(); }

 private:
  std::unique_ptr<Iterator> outer_, inner_;
  std::size_t a_, b_;
  std::vector<Tuple> innerBuf_;
  Tuple curOuter_;
  bool haveOuter_ = false;
  std::size_t innerPos_ = 0;
};

// Project iterator (no duplicate elimination, like SQL without DISTINCT).
class ProjectIterator : public Iterator {
 public:
  ProjectIterator(std::unique_ptr<Iterator> child, std::vector<std::size_t> attrs)
      : child_(std::move(child)), attrs_(std::move(attrs)) {}
  void open() override { child_->open(); }
  bool getNext(Tuple& out) override {
    Tuple t;
    if (!child_->getNext(t)) return false;
    out = ProjectSetOps::projectTuple(t, attrs_);
    return true;
  }
  void close() override { child_->close(); }

 private:
  std::unique_ptr<Iterator> child_;
  std::vector<std::size_t> attrs_;
};

// Pipelined vs materialized evaluation of PROJECT(JOIN(SELECT R, SELECT S)).
class Pipeline {
 public:
  // Pipelined: one iterator tree, no temporary files (pp. 681-682).
  static std::vector<Tuple> pipelinedSelectJoinProject(
      const BlockRelation& r, const BlockRelation& s, const Predicate& selR,
      const Predicate& selS, std::size_t aOuter, std::size_t bInner,
      const std::vector<std::size_t>& projAttrs) {
    auto scanR = std::make_unique<ScanIterator>(r);
    auto scanS = std::make_unique<ScanIterator>(s);
    auto selectR = std::make_unique<SelectIterator>(std::move(scanR), selR);
    auto selectS = std::make_unique<SelectIterator>(std::move(scanS), selS);
    auto join =
        std::make_unique<JoinIterator>(std::move(selectR), std::move(selectS), aOuter, bInner);
    ProjectIterator proj(std::move(join), projAttrs);
    std::vector<Tuple> out;
    proj.open();
    Tuple t;
    while (proj.getNext(t)) out.push_back(t);
    proj.close();
    return out;
  }

  // Materialized: each operator fully produces its result before the next runs.
  static std::vector<Tuple> materializedSelectJoinProject(
      const BlockRelation& r, const BlockRelation& s, const Predicate& selR,
      const Predicate& selS, std::size_t aOuter, std::size_t bInner,
      const std::vector<std::size_t>& projAttrs) {
    BlockRelation tr(r.bfr());  // TEMP1 = SELECT(R)
    for (const Tuple& t : r.records()) if (selR(t)) tr.add(t);
    BlockRelation ts(s.bfr());  // TEMP2 = SELECT(S)
    for (const Tuple& t : s.records()) if (selS(t)) ts.add(t);
    JoinResult j = JoinAlgorithms::naiveNestedLoop(tr, ts, aOuter, bInner);  // TEMP3 = JOIN
    std::vector<Tuple> out;                                                  // PROJECT
    for (const Tuple& t : j.tuples) out.push_back(ProjectSetOps::projectTuple(t, projAttrs));
    return out;
  }
};

}  // namespace qp
}  // namespace dbbook
