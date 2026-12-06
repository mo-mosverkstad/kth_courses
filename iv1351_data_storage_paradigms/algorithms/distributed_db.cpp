// ============================================================================
// distributed_db.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 23 "Distributed Database Concepts" (printed pages 841-882),
//   with the two-phase commit protocol detail from Section 22.6 (pp. 831-832).
//
// Implemented algorithms/techniques (with printed-page citations):
//   Data structures
//   - Value (int/real/string), Relation (attributes + rows)   Section 23.2.1 (p. 847)
//
//   23.2 Data Fragmentation, Replication, and Allocation
//   - Horizontal fragmentation (sharding), sigma_C(R)         Section 23.2.1 (p. 847)
//                                                     Fragmentation::horizontalFragment
//   - Derived horizontal fragmentation (via foreign key)      Section 23.2.1 (p. 848), 23.2.3 (p. 850)
//                                                     Fragmentation::derivedHorizontalFragment
//   - Vertical fragmentation pi_L(R) keeping the PK           Section 23.2.1 (p. 848)
//                                                     Fragmentation::verticalFragment
//   - Mixed (hybrid) fragmentation pi_L(sigma_C(R))           Section 23.2.1 (p. 849)
//                                                     Fragmentation::mixedFragment
//   - Reconstruction: UNION (horizontal)                      Section 23.2.1 (p. 848)
//                                                     Fragmentation::reconstructHorizontal
//   - Reconstruction: OUTER UNION / join on key (vertical)    Section 23.2.1 (pp. 848-849)
//                                                     Fragmentation::reconstructVertical
//   - Completeness / disjointness / reconstruction checks     Section 23.2.1 (p. 848)
//                 Fragmentation::isComplete / isDisjoint / reconstructsHorizontally
//                 Fragmentation::isCompleteVertical / reconstructsVertically
//   - Fragmentation schema                                    Section 23.2.1 (p. 849)  FragmentationSchema
//   - Allocation schema, full / partial / no replication      Section 23.2.1-23.2.2 (pp. 849-850)
//                                                     AllocationSchema
//
//   23.5 Distributed Query Processing and Optimization
//   - Data transfer cost model (Figure 23.4 sizes)            Section 23.5.2 (pp. 860-862)  TransferCostModel
//   - Three join strategies for Q and Q', bytes transferred   Section 23.5.2 (pp. 860-862)  TransferCostModel
//   - Semijoin strategy (project join col, ship, join, ship)  Section 23.5.3 (pp. 862-863)  SemijoinStrategy
//   - Semijoin is not commutative                             Section 23.5.3 (p. 863)       SemijoinStrategy::isCommutative
//
//   23.3 Distributed Concurrency Control
//   - Primary site technique (+ backup site, + election)      Section 23.3.1 (pp. 854-856)  PrimarySiteLocking
//   - Primary copy technique                                  Section 23.3.1 (p. 855)       PrimaryCopyLocking
//   - Voting (majority of copies must grant a lock)           Section 23.3.2 (p. 856)       VotingLocking
//
//   23.4 / 22.6 Distributed Commit
//   - Two-phase commit (coordinator/participant, logs,        Section 23.4.1 (p. 857), 22.6 (pp. 831-832)
//     blocking on coordinator failure)                        TwoPhaseCommit
//   - Three-phase commit (prepare-to-commit phase, avoids      Section 23.4.2 (p. 858)       ThreePhaseCommit
//     blocking)
//
//   23.8 Distributed Catalog Management
//   - Centralized / fully replicated / partitioned schemes    Section 23.8 (pp. 875-876)    CatalogManagement
//
// Choices made where the book leaves details open (noted again at each use):
//   - A relation is a list of rows; set semantics (UNION, reconstruction
//     equality, disjointness) are computed over row *values*, ordered
//     deterministically (numbers < strings) so results are reproducible.
//   - "Election" (p. 856) is modelled as the simplest deterministic rule: the
//     lowest-id running site that still gathers a majority of yes votes wins.
//   - 2PC/3PC are single-round simulations driven by explicit calls; timeouts
//     are represented by boolean "crash" flags rather than real clocks.
//   - The coordinator's own vote is assumed YES, as in the book's description.
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace ddb {

// ===========================================================================
// Value -- a single cell. Section 23.2.1 (p. 847): relations hold attribute
// values; this module needs integers, reals (e.g. WORKS_ON.Hours) and strings.
// Choice: a tagged union with a total order (numbers < strings) so that row
// sets are deterministic.
// ===========================================================================
class Value {
public:
    enum class Kind { Int, Real, Str };

    Value() : kind_(Kind::Int), int_(0), real_(0.0) {}
    Value(int v) : kind_(Kind::Int), int_(v), real_(0.0) {}
    Value(long long v) : kind_(Kind::Int), int_(v), real_(0.0) {}
    Value(double v) : kind_(Kind::Real), int_(0), real_(v) {}
    Value(const char* s) : kind_(Kind::Str), int_(0), real_(0.0), str_(s) {}
    Value(const std::string& s) : kind_(Kind::Str), int_(0), real_(0.0), str_(s) {}

    static Value null() {
        Value v;
        v.kind_ = Kind::Str;
        v.isNull_ = true;
        v.str_ = "NULL";
        return v;
    }

    Kind kind() const { return kind_; }
    bool isNumeric() const { return kind_ != Kind::Str; }
    double asDouble() const { return kind_ == Kind::Int ? static_cast<double>(int_) : real_; }

    bool operator==(const Value& o) const {
        if (isNull_ || o.isNull_) return isNull_ && o.isNull_;
        if (isNumeric() && o.isNumeric()) return asDouble() == o.asDouble();
        if (!isNumeric() && !o.isNumeric()) return str_ == o.str_;
        return false;
    }
    bool operator!=(const Value& o) const { return !(*this == o); }

    // Total order for deterministic row sets: NULL < numbers < strings.
    bool operator<(const Value& o) const {
        const int ra = rank(), rb = o.rank();
        if (ra != rb) return ra < rb;
        if (ra == 1) return asDouble() < o.asDouble();
        if (ra == 2) return str_ < o.str_;
        return false;  // both NULL
    }

    friend std::ostream& operator<<(std::ostream& os, const Value& v) {
        if (v.isNull_) return os << "NULL";
        if (v.kind_ == Kind::Int) return os << v.int_;
        if (v.kind_ == Kind::Real) return os << v.real_;
        return os << v.str_;
    }

private:
    int rank() const { return isNull_ ? 0 : (isNumeric() ? 1 : 2); }

    Kind kind_;
    bool isNull_ = false;
    long long int_;
    double real_;
    std::string str_;
};

using Row = std::vector<Value>;

// ===========================================================================
// Relation -- a minimal in-memory relation: an ordered attribute list plus a
// list of rows. Section 23.2.1 (p. 847). The relational-algebra operations the
// fragmentation algorithms need (SELECT, PROJECT, UNION, natural join,
// semijoin) are provided as member functions, using the book's names.
// ===========================================================================
class Relation {
public:
    // A read-only view of one row that can look cells up by attribute name,
    // used by selection predicates (sigma_C).
    class Tuple {
    public:
        Tuple(const Relation& r, const Row& cells) : rel_(&r), cells_(&cells) {}
        const Value& get(const std::string& attr) const {
            return (*cells_)[rel_->indexOf(attr)];
        }
        const Value& operator[](std::size_t i) const { return (*cells_)[i]; }

    private:
        const Relation* rel_;
        const Row* cells_;
    };

    using Predicate = std::function<bool(const Tuple&)>;

    Relation() = default;
    Relation(std::string name, std::vector<std::string> attributes, std::vector<Row> rows)
        : name_(std::move(name)), attributes_(std::move(attributes)), rows_(std::move(rows)) {
        for (const Row& r : rows_)
            if (r.size() != attributes_.size())
                throw std::invalid_argument("Relation: row arity mismatch");
    }

    const std::string& name() const { return name_; }
    void setName(const std::string& n) { name_ = n; }
    const std::vector<std::string>& attributes() const { return attributes_; }
    const std::vector<Row>& rows() const { return rows_; }

    std::size_t size() const { return rows_.size(); }       // number of tuples
    std::size_t degree() const { return attributes_.size(); }  // number of attributes

    bool hasAttribute(const std::string& a) const {
        return std::find(attributes_.begin(), attributes_.end(), a) != attributes_.end();
    }
    std::size_t indexOf(const std::string& a) const {
        auto it = std::find(attributes_.begin(), attributes_.end(), a);
        if (it == attributes_.end()) throw std::invalid_argument("Relation: no attribute " + a);
        return static_cast<std::size_t>(it - attributes_.begin());
    }

    // SELECT sigma_C(R): the tuples that satisfy a condition. A horizontal
    // fragment is exactly a selection. Section 23.2.1 (p. 848).
    Relation select(const std::string& fragmentName, const Predicate& cond) const {
        std::vector<Row> out;
        for (const Row& r : rows_)
            if (cond(Tuple(*this, r))) out.push_back(r);
        return Relation(fragmentName, attributes_, std::move(out));
    }

    // PROJECT pi_L(R): keep a subset of columns, eliminating duplicate tuples.
    // A vertical fragment is a projection. Section 23.2.1 (p. 848).
    Relation project(const std::string& fragmentName, const std::vector<std::string>& attrs) const {
        std::vector<std::size_t> idx;
        idx.reserve(attrs.size());
        for (const std::string& a : attrs) idx.push_back(indexOf(a));
        std::vector<Row> out;
        std::set<Row> seen;  // duplicate elimination, deterministic
        for (const Row& r : rows_) {
            Row p;
            p.reserve(idx.size());
            for (std::size_t i : idx) p.push_back(r[i]);
            if (seen.insert(p).second) out.push_back(std::move(p));
        }
        return Relation(fragmentName, attrs, std::move(out));
    }

    // UNION: used to reconstruct a relation from horizontal fragments.
    // Section 23.2.1 (p. 848). Duplicates are removed (set union).
    Relation unionWith(const Relation& other, const std::string& resultName) const {
        if (attributes_ != other.attributes_)
            throw std::invalid_argument("UNION: fragments are not union compatible");
        std::vector<Row> out = rows_;
        std::set<Row> seen(rows_.begin(), rows_.end());
        for (const Row& r : other.rows_)
            if (seen.insert(r).second) out.push_back(r);
        return Relation(resultName, attributes_, std::move(out));
    }

    // NATURAL JOIN on the shared attributes. Reconstructing a relation from a
    // complete vertical fragmentation is a natural join on the primary key
    // (equivalent to the OUTER UNION the book names). Section 23.2.1 (pp. 848-849).
    Relation naturalJoin(const Relation& other, const std::string& resultName) const {
        std::vector<std::string> common;
        for (const std::string& a : attributes_)
            if (other.hasAttribute(a)) common.push_back(a);

        std::vector<std::string> outAttrs = attributes_;
        std::vector<std::size_t> rightExtra;
        for (std::size_t j = 0; j < other.attributes_.size(); ++j) {
            const std::string& a = other.attributes_[j];
            if (std::find(common.begin(), common.end(), a) == common.end()) {
                outAttrs.push_back(a);
                rightExtra.push_back(j);
            }
        }
        std::vector<std::size_t> li, ri;
        for (const std::string& a : common) {
            li.push_back(indexOf(a));
            ri.push_back(other.indexOf(a));
        }
        std::vector<Row> out;
        for (const Row& l : rows_) {
            for (const Row& r : other.rows_) {
                bool match = true;
                for (std::size_t k = 0; k < common.size(); ++k)
                    if (!(l[li[k]] == r[ri[k]])) { match = false; break; }
                if (!match) continue;
                Row combined = l;
                for (std::size_t j : rightExtra) combined.push_back(r[j]);
                out.push_back(std::move(combined));
            }
        }
        return Relation(resultName, outAttrs, std::move(out));
    }

    // SEMIJOIN R |x B=A S : the tuples of *this* (R) whose join attribute value
    // appears in S's join column. Used both as the query-optimization primitive
    // (Section 23.5.3, p. 863) and to build derived horizontal fragments
    // (Section 23.2.1, p. 848).
    Relation semijoin(const std::string& localAttr, const Relation& other, const std::string& otherAttr,
                      const std::string& resultName) const {
        const std::size_t oi = other.indexOf(otherAttr);
        std::set<Value> keys;
        for (const Row& r : other.rows_) keys.insert(r[oi]);
        const std::size_t li = indexOf(localAttr);
        std::vector<Row> out;
        for (const Row& r : rows_)
            if (keys.count(r[li])) out.push_back(r);
        return Relation(resultName, attributes_, std::move(out));
    }

    // Set-equality over row *values*, independent of row order and of the
    // left-to-right order of attributes. Choice (see header): reconstruction is
    // judged by the set of tuples, as the relational model prescribes.
    bool equalsAsSet(const Relation& o) const {
        std::vector<std::string> a = attributes_, b = o.attributes_;
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        if (a != b) return false;
        return canonicalRows() == o.canonicalRows();
    }

private:
    std::set<Row> canonicalRows() const {
        std::vector<std::string> order = attributes_;
        std::sort(order.begin(), order.end());
        std::vector<std::size_t> idx;
        for (const std::string& a : order) idx.push_back(indexOf(a));
        std::set<Row> out;
        for (const Row& r : rows_) {
            Row c;
            c.reserve(idx.size());
            for (std::size_t i : idx) c.push_back(r[i]);
            out.insert(std::move(c));
        }
        return out;
    }

    std::string name_;
    std::vector<std::string> attributes_;
    std::vector<Row> rows_;
};

// ===========================================================================
// Fragmentation -- the Section 23.2 algorithms as stateless operations over
// Relation, plus the correctness checks the book states on p. 848.
// ===========================================================================
class Fragmentation {
public:
    // Horizontal fragment (shard): sigma_C(R). Section 23.2.1 (p. 847).
    static Relation horizontalFragment(const Relation& r, const std::string& name,
                                       const Relation::Predicate& cond) {
        return r.select(name, cond);
    }

    // Derived horizontal fragmentation: partition a secondary relation S the
    // same way its primary R is fragmented, following the foreign key. S's
    // fragment keeps the tuples whose fk value joins a tuple of the primary
    // fragment. Section 23.2.1 (p. 848), example in 23.2.3 (p. 850).
    static Relation derivedHorizontalFragment(const Relation& secondary, const std::string& fk,
                                              const Relation& primaryFragment, const std::string& pk,
                                              const std::string& name) {
        return secondary.semijoin(fk, primaryFragment, pk, name);
    }

    // Vertical fragment: pi_L(R). The primary key must be included in every
    // fragment so the relation can be put back together. Section 23.2.1 (p. 848).
    static Relation verticalFragment(const Relation& r, const std::string& name,
                                     const std::vector<std::string>& attrs,
                                     const std::vector<std::string>& primaryKey) {
        std::vector<std::string> list = attrs;
        for (const std::string& k : primaryKey)  // force PK membership (p. 848)
            if (std::find(list.begin(), list.end(), k) == list.end()) list.push_back(k);
        return r.project(name, list);
    }

    // Mixed (hybrid) fragment: pi_L(sigma_C(R)). Section 23.2.1 (p. 849).
    static Relation mixedFragment(const Relation& r, const std::string& name,
                                  const Relation::Predicate& cond, const std::vector<std::string>& attrs,
                                  const std::vector<std::string>& primaryKey) {
        Relation h = r.select(name, cond);
        return verticalFragment(h, name, attrs, primaryKey);
    }

    // Reconstruct R from a complete horizontal fragmentation by UNION. (p. 848)
    static Relation reconstructHorizontal(const std::vector<Relation>& frags, const std::string& name) {
        if (frags.empty()) throw std::invalid_argument("reconstructHorizontal: no fragments");
        Relation acc = frags.front();
        for (std::size_t i = 1; i < frags.size(); ++i) acc = acc.unionWith(frags[i], name);
        acc.setName(name);
        return acc;
    }

    // Reconstruct R from a complete vertical fragmentation. The book uses OUTER
    // UNION (or FULL OUTER JOIN) on the shared primary key; with no horizontal
    // fragmentation this is the natural join on the PK. Section 23.2.1 (pp. 848-849).
    static Relation reconstructVertical(const std::vector<Relation>& frags, const std::string& name) {
        if (frags.empty()) throw std::invalid_argument("reconstructVertical: no fragments");
        Relation acc = frags.front();
        for (std::size_t i = 1; i < frags.size(); ++i) acc = acc.naturalJoin(frags[i], name);
        acc.setName(name);
        return acc;
    }

    // Completeness (horizontal): every tuple of R satisfies some fragment, i.e.
    // every tuple of R is present in the union of the fragments. Section 23.2.1 (p. 848).
    static bool isComplete(const Relation& r, const std::vector<Relation>& frags) {
        if (frags.empty()) return r.size() == 0;
        Relation u = reconstructHorizontal(frags, r.name());
        // R subset of U: every R tuple is in U.
        Relation combined = r.unionWith(u, r.name());
        return combined.equalsAsSet(u);
    }

    // Disjointness (horizontal): no tuple belongs to two fragments, i.e. the
    // fragments share no tuple. Section 23.2.1 (p. 848).
    static bool isDisjoint(const std::vector<Relation>& frags) {
        std::set<Row> seen;
        for (const Relation& f : frags)
            for (const Row& row : f.rows())
                if (!seen.insert(row).second) return false;
        return true;
    }

    // Reconstruction (horizontal): UNION of the fragments equals R exactly.
    static bool reconstructsHorizontally(const Relation& r, const std::vector<Relation>& frags) {
        return reconstructHorizontal(frags, r.name()).equalsAsSet(r);
    }

    // Complete vertical fragmentation (p. 848): the projection lists cover every
    // attribute of R, and any two fragments share exactly the primary key.
    static bool isCompleteVertical(const Relation& r, const std::vector<Relation>& frags,
                                   const std::vector<std::string>& primaryKey) {
        std::set<std::string> covered, pk(primaryKey.begin(), primaryKey.end());
        for (const Relation& f : frags) {
            std::set<std::string> fk(primaryKey.begin(), primaryKey.end());
            for (const std::string& a : f.attributes()) {
                covered.insert(a);
                if (!pk.count(a)) fk.erase(a);  // not needed; kept for clarity
            }
            for (const std::string& k : primaryKey)  // PK in every fragment
                if (!f.hasAttribute(k)) return false;
        }
        std::set<std::string> attrs(r.attributes().begin(), r.attributes().end());
        if (covered != attrs) return false;  // L1 U ... U Ln = ATTRS(R)
        // Li ^ Lj = PK(R): any attribute other than the PK appears in one list only.
        std::map<std::string, int> count;
        for (const Relation& f : frags)
            for (const std::string& a : f.attributes()) ++count[a];
        for (const auto& kv : count)
            if (!pk.count(kv.first) && kv.second != 1) return false;
        return true;
    }

    // Reconstruction (vertical): natural join on the key equals R. Section 23.2.1 (pp. 848-849).
    static bool reconstructsVertically(const Relation& r, const std::vector<Relation>& frags) {
        return reconstructVertical(frags, r.name()).equalsAsSet(r);
    }
};

// ===========================================================================
// FragmentationSchema -- "a definition of a set of fragments that includes all
// attributes and tuples in the database and from which the whole database can
// be reconstructed". Section 23.2.1 (p. 849). Here: a named set of horizontal
// fragments of one relation plus a validity check.
// ===========================================================================
class FragmentationSchema {
public:
    explicit FragmentationSchema(Relation base) : base_(std::move(base)) {}

    void addFragment(const Relation& f) { fragments_.push_back(f); }
    const std::vector<Relation>& fragments() const { return fragments_; }

    // A horizontal fragmentation schema is valid when it is complete and the
    // relation reconstructs from it (the book also finds disjointness useful).
    bool isValidHorizontal() const {
        return Fragmentation::isComplete(base_, fragments_) &&
               Fragmentation::reconstructsHorizontally(base_, fragments_);
    }
    bool isDisjoint() const { return Fragmentation::isDisjoint(fragments_); }

private:
    Relation base_;
    std::vector<Relation> fragments_;
};

// ===========================================================================
// AllocationSchema -- maps each fragment to the site(s) that store it; a
// fragment stored at more than one site is replicated. Classifies the design
// as full / partial / no (nonredundant) replication. Section 23.2.1-23.2.2
// (pp. 849-850).
// ===========================================================================
class AllocationSchema {
public:
    explicit AllocationSchema(std::set<int> sites) : sites_(std::move(sites)) {}

    void allocate(const std::string& fragment, int site) {
        if (!sites_.count(site)) throw std::invalid_argument("AllocationSchema: unknown site");
        alloc_[fragment].insert(site);
    }
    const std::set<int>& sitesOf(const std::string& fragment) const {
        auto it = alloc_.find(fragment);
        if (it == alloc_.end()) throw std::invalid_argument("AllocationSchema: unallocated fragment");
        return it->second;
    }
    bool isReplicated(const std::string& fragment) const { return sitesOf(fragment).size() > 1; }
    std::size_t copies(const std::string& fragment) const { return sitesOf(fragment).size(); }

    enum class Replication { None, Partial, Full };

    // Full: every fragment at every site. None: every fragment at exactly one
    // site (nonredundant). Otherwise partial. Section 23.2.2 (pp. 849-850).
    Replication classify() const {
        if (alloc_.empty()) return Replication::None;
        bool allFull = true, allSingle = true;
        for (const auto& kv : alloc_) {
            if (kv.second.size() != sites_.size()) allFull = false;
            if (kv.second.size() != 1) allSingle = false;
        }
        if (allFull) return Replication::Full;
        if (allSingle) return Replication::None;
        return Replication::Partial;
    }

    friend std::ostream& operator<<(std::ostream& os, Replication r) {
        switch (r) {
            case Replication::None: return os << "None";
            case Replication::Partial: return os << "Partial";
            case Replication::Full: return os << "Full";
        }
        return os;
    }

private:
    std::set<int> sites_;
    std::map<std::string, std::set<int>> alloc_;
};

// ===========================================================================
// TransferCostModel -- Section 23.5.2 (pp. 860-862). Communication cost is
// measured in bytes transferred over the network. The sizes are the book's
// Figure 23.4 numbers: EMPLOYEE 10,000 records * 100 bytes = 1,000,000 bytes;
// DEPARTMENT 100 records * 35 bytes = 3,500 bytes; each query-result record is
// 40 bytes.
// ===========================================================================
class TransferCostModel {
public:
    long long employeeBytes() const { return 100LL * 10000; }  // 1,000,000
    long long departmentBytes() const { return 35LL * 100; }   // 3,500
    long long resultBytes(long long resultRecords) const { return 40LL * resultRecords; }

    // Strategy 1: transfer both relations to the result site (site 3) and join
    // there. Cost is independent of the result size. (p. 860)
    long long strategyTransferBothToResultSite() const {
        return employeeBytes() + departmentBytes();
    }
    // Strategy 2: transfer EMPLOYEE to the DEPARTMENT site, join there, ship the
    // result to the result site. (p. 861)
    long long strategyTransferEmployeeThenResult(long long resultRecords) const {
        return resultBytes(resultRecords) + employeeBytes();
    }
    // Strategy 3: transfer DEPARTMENT to the EMPLOYEE site, join there, ship the
    // result to the result site. (p. 861)
    long long strategyTransferDepartmentThenResult(long long resultRecords) const {
        return resultBytes(resultRecords) + departmentBytes();
    }

    // When the result site IS the DEPARTMENT site (site 2), p. 862:
    long long resultAtDeptSiteTransferEmployee() const { return employeeBytes(); }
    long long resultAtDeptSiteTransferDepartment(long long resultRecords) const {
        return resultBytes(resultRecords) + departmentBytes();
    }
};

// ===========================================================================
// SemijoinStrategy -- Section 23.5.3 (pp. 862-863). Project the join column of
// one relation, ship it, join at the other site, then ship back only the
// attributes/tuples that will join. The attribute byte sizes are the book's
// Figure 23.4 values.
// ===========================================================================
class SemijoinStrategy {
public:
    // Figure 23.4 field sizes (bytes).
    static constexpr long long kSsn = 9;
    static constexpr long long kDno = 4;
    static constexpr long long kFname = 15;
    static constexpr long long kLname = 15;
    static constexpr long long kDnumber = 4;
    static constexpr long long kMgrSsn = 9;
    static constexpr long long kDname = 10;
    static constexpr long long kDeptRecords = 100;
    static constexpr long long kEmpRecords = 10000;

    // Query Q (EMPLOYEE join DEPARTMENT on Dno = Dnumber):
    //  step 1: ship F = pi_Dnumber(DEPARTMENT) to site 1.
    long long qShipJoinColumn() const { return kDnumber * kDeptRecords; }  // 4 * 100 = 400
    //  step 2: ship back R = pi_{Dno,Fname,Lname}(F join EMPLOYEE); all 10,000 match.
    long long qShipBack() const { return (kDno + kFname + kLname) * kEmpRecords; }  // 34 * 10,000 = 340,000
    long long qTotal() const { return qShipJoinColumn() + qShipBack(); }  // 340,400

    // Query Q' (DEPARTMENT join EMPLOYEE on Mgr_ssn = Ssn):
    //  step 1: ship F' = pi_Mgr_ssn(DEPARTMENT).
    long long qPrimeShipJoinColumn() const { return kMgrSsn * kDeptRecords; }  // 9 * 100 = 900
    //  step 2: ship back R' = pi_{Mgr_ssn,Fname,Lname}(...); only 100 employees match.
    long long qPrimeShipBack() const { return (kMgrSsn + kFname + kLname) * kDeptRecords; }  // 39 * 100 = 3,900
    long long qPrimeTotal() const { return qPrimeShipJoinColumn() + qPrimeShipBack(); }  // 4,800

    // The semijoin operation is not commutative: R |x S != S |x R. Section 23.5.3 (p. 863).
    bool isCommutative() const { return false; }
};

// ===========================================================================
// PrimarySiteLocking -- Section 23.3.1 (pp. 854-856). A distinguished copy of
// every item is kept at one primary site, which holds all locks. Also models
// the primary-site-with-backup variant and the simple election of a new
// coordinator after failure.
// ===========================================================================
class PrimarySiteLocking {
public:
    PrimarySiteLocking(std::vector<int> sites, int primary, int backup = -1)
        : sites_(std::move(sites)), primary_(primary), backup_(backup) {}

    int primarySite() const { return primary_; }
    int backupSite() const { return backup_; }
    bool hasBackup() const { return backup_ != -1; }
    bool primaryUp() const { return primaryUp_; }

    // All lock/unlock requests go to the primary site. If the primary is down
    // and there is no backup, the system is paralysed (p. 854): requests fail.
    bool requestLock(const std::string& item, const std::string& txn) {
        if (!primaryUp_) return false;
        auto it = locks_.find(item);
        if (it == locks_.end() || it->second == txn) {
            locks_[item] = txn;
            return true;
        }
        return false;  // held by another transaction
    }
    void releaseLock(const std::string& item, const std::string& txn) {
        auto it = locks_.find(item);
        if (it != locks_.end() && it->second == txn) locks_.erase(it);
    }
    bool holdsLock(const std::string& item, const std::string& txn) const {
        auto it = locks_.find(item);
        return it != locks_.end() && it->second == txn;
    }

    // Primary site fails. With a backup site, the backup takes over and a new
    // backup is chosen; lock information is already mirrored, so processing
    // resumes (p. 855). Without a backup the system is paralysed until an
    // election picks a new primary.
    void failPrimarySite() {
        down_.insert(primary_);
        if (hasBackup() && !down_.count(backup_)) {
            primary_ = backup_;          // backup becomes the new primary
            backup_ = chooseRunningSite(primary_);  // pick a new backup
            primaryUp_ = true;           // lock table was mirrored: keep going
        } else {
            primaryUp_ = false;          // paralysed, needs election
        }
    }

    // Election (p. 856): a running site proposes itself; it becomes the new
    // coordinator once a majority of running sites vote yes. Choice: the
    // lowest-id running site is the proposer, which keeps the result
    // deterministic and resolves ties among simultaneous candidates.
    int electNewPrimarySite() {
        std::vector<int> running;
        for (int s : sites_)
            if (!down_.count(s)) running.push_back(s);
        if (running.empty()) return -1;
        std::sort(running.begin(), running.end());
        const int candidate = running.front();
        const std::size_t yes = running.size();  // all running sites vote yes for it
        if (yes * 2 > sites_.size()) {            // majority of all sites
            primary_ = candidate;
            primaryUp_ = true;
            backup_ = chooseRunningSite(primary_);
            return candidate;
        }
        return -1;  // no majority: cannot elect
    }

private:
    int chooseRunningSite(int exclude) const {
        for (int s : sites_)
            if (s != exclude && !down_.count(s)) return s;
        return -1;
    }

    std::vector<int> sites_;
    int primary_;
    int backup_;
    bool primaryUp_ = true;
    std::set<int> down_;
    std::map<std::string, std::string> locks_;  // item -> holding txn
};

// ===========================================================================
// PrimaryCopyLocking -- Section 23.3.1 (p. 855). The distinguished copies of
// different items live at different sites, spreading the coordination load. A
// site failure affects only the items whose primary copy is there.
// ===========================================================================
class PrimaryCopyLocking {
public:
    void setPrimaryCopySite(const std::string& item, int site) { primarySite_[item] = site; }

    void failSite(int site) { down_.insert(site); }
    bool siteUp(int site) const { return !down_.count(site); }

    // Request fails only if the item's primary-copy site is down, or the item is
    // already locked by another transaction.
    bool requestLock(const std::string& item, const std::string& txn) {
        auto ps = primarySite_.find(item);
        if (ps == primarySite_.end()) throw std::invalid_argument("PrimaryCopyLocking: no primary copy");
        if (down_.count(ps->second)) return false;  // only this item's txns affected
        auto it = locks_.find(item);
        if (it == locks_.end() || it->second == txn) {
            locks_[item] = txn;
            return true;
        }
        return false;
    }
    void releaseLock(const std::string& item, const std::string& txn) {
        auto it = locks_.find(item);
        if (it != locks_.end() && it->second == txn) locks_.erase(it);
    }
    bool holdsLock(const std::string& item, const std::string& txn) const {
        auto it = locks_.find(item);
        return it != locks_.end() && it->second == txn;
    }

private:
    std::map<std::string, int> primarySite_;      // item -> site of its primary copy
    std::map<std::string, std::string> locks_;    // item -> holding txn
    std::set<int> down_;
};

// ===========================================================================
// VotingLocking -- Section 23.3.2 (p. 856). No distinguished copy: a lock
// request is sent to every site that holds a copy, each grants or denies, and
// the lock is held only if a majority of the copies grant it.
// ===========================================================================
class VotingLocking {
public:
    // Register one data item replicated at the given sites.
    VotingLocking(const std::string& item, std::vector<int> copySites)
        : item_(item), copySites_(std::move(copySites)) {}

    void failSite(int site) { down_.insert(site); }

    // A running copy grants the request if it is free or already held by this
    // transaction. The lock is held iff the grants are a majority of ALL copies.
    bool requestLock(const std::string& txn) {
        std::vector<int> granters;
        for (int s : copySites_) {
            if (down_.count(s)) continue;             // a down copy cannot vote
            auto it = holder_.find(s);
            if (it == holder_.end() || it->second == txn) granters.push_back(s);
        }
        if (granters.size() * 2 > copySites_.size()) {  // majority of copies
            for (int s : granters) holder_[s] = txn;      // inform all granting copies
            return true;
        }
        return false;  // no majority within the time-out: request cancelled
    }
    void releaseLock(const std::string& txn) {
        for (auto it = holder_.begin(); it != holder_.end();) {
            if (it->second == txn) it = holder_.erase(it);
            else ++it;
        }
    }
    std::size_t grantingCopies(const std::string& txn) const {
        std::size_t n = 0;
        for (int s : copySites_) {
            if (down_.count(s)) continue;
            auto it = holder_.find(s);
            if (it == holder_.end() || it->second == txn) ++n;
        }
        return n;
    }

private:
    std::string item_;
    std::vector<int> copySites_;
    std::set<int> down_;
    std::map<int, std::string> holder_;  // site -> txn holding that copy
};

// Decision/vote/state enums shared by the commit protocols.
enum class Vote { Yes, No };
enum class Decision { None, Commit, Abort };
enum class PState { Init, Ready, PreCommit, Committed, Aborted };

inline std::ostream& operator<<(std::ostream& os, Vote v) {
    return os << (v == Vote::Yes ? "Yes" : "No");
}
inline std::ostream& operator<<(std::ostream& os, Decision d) {
    switch (d) {
        case Decision::None: return os << "None";
        case Decision::Commit: return os << "Commit";
        case Decision::Abort: return os << "Abort";
    }
    return os;
}
inline std::ostream& operator<<(std::ostream& os, PState s) {
    switch (s) {
        case PState::Init: return os << "Init";
        case PState::Ready: return os << "Ready";
        case PState::PreCommit: return os << "PreCommit";
        case PState::Committed: return os << "Committed";
        case PState::Aborted: return os << "Aborted";
    }
    return os;
}

// ===========================================================================
// TwoPhaseCommit -- Section 23.4.1 (p. 857) and Section 22.6 (pp. 831-832).
// Phase 1: the coordinator sends "prepare"; each participant force-writes its
// log and votes ready(yes)/cannot-commit(no). Phase 2: if every vote (and the
// coordinator's) is yes, the coordinator sends global commit, else global
// abort; participants complete and acknowledge. If the coordinator fails after
// phase 1, participants that voted yes are blocked until it recovers.
// ===========================================================================
class TwoPhaseCommit {
public:
    void addParticipant(int site, Vote vote) {
        participants_.push_back(Participant{site, vote, PState::Init, false});
    }

    // Simulate a coordinator crash right after phase 1 so that no global
    // decision reaches the participants (demonstrates the blocking problem).
    void crashCoordinatorAfterPrepare() { crashAfterPrepare_ = true; }

    // Full protocol. Returns the delivered decision, or None if the coordinator
    // crashed after prepare (participants left blocked).
    Decision run() {
        sendPrepare();
        if (crashAfterPrepare_ && !recovered_) {
            coordinatorCrashed_ = true;
            return Decision::None;  // phase 2 never happens: participants block
        }
        sendGlobalDecision();
        return decided_;
    }

    // The coordinator recovers and completes phase 2, unblocking participants.
    void recoverCoordinator() {
        recovered_ = true;
        coordinatorCrashed_ = false;
        sendGlobalDecision();
    }

    // A participant is blocked when it is Ready (voted yes, holding locks) but
    // no global decision has been delivered because the coordinator is down.
    bool participantBlocked(int site) const {
        const Participant& p = find(site);
        return p.state == PState::Ready && coordinatorCrashed_ && decided_ == Decision::None;
    }

    PState participantState(int site) const { return find(site).state; }
    Decision globalDecision() const { return decided_; }
    const std::vector<std::string>& coordinatorLog() const { return log_; }

private:
    struct Participant {
        int site;
        Vote vote;
        PState state;
        bool acked;
    };

    // Phase 1.
    void sendPrepare() {
        log_.push_back("coordinator force-write [prepare]");
        for (Participant& p : participants_) {
            if (p.vote == Vote::Yes)
                p.state = PState::Ready;   // force-write [ready], send OK
            else
                p.state = PState::Aborted;  // send not-OK
        }
        prepared_ = true;
    }

    Decision voteOutcome() const {
        for (const Participant& p : participants_)
            if (p.vote == Vote::No) return Decision::Abort;
        return Decision::Commit;  // coordinator's own vote is assumed Yes
    }

    // Phase 2.
    void sendGlobalDecision() {
        if (!prepared_) return;
        decided_ = voteOutcome();
        log_.push_back(decided_ == Decision::Commit ? "coordinator force-write [commit]"
                                                     : "coordinator force-write [abort]");
        for (Participant& p : participants_) {
            p.state = (decided_ == Decision::Commit) ? PState::Committed : PState::Aborted;
            p.acked = true;
        }
    }

    const Participant& find(int site) const {
        for (const Participant& p : participants_)
            if (p.site == site) return p;
        throw std::invalid_argument("TwoPhaseCommit: unknown participant");
    }

    std::vector<Participant> participants_;
    std::vector<std::string> log_;
    bool prepared_ = false;
    bool crashAfterPrepare_ = false;
    bool coordinatorCrashed_ = false;
    bool recovered_ = false;
    Decision decided_ = Decision::None;
};

// ===========================================================================
// ThreePhaseCommit -- Section 23.4.2 (p. 858). The second phase of 2PC is split
// into prepare-to-commit (precommit) and commit. A participant that receives
// the precommit message knows everyone voted yes, so if the coordinator then
// crashes, a surviving participant can carry the transaction to completion
// (commit). A participant that never received precommit safely aborts. This is
// why 3PC is non-blocking under the book's assumptions.
// ===========================================================================
class ThreePhaseCommit {
public:
    void addParticipant(int site, Vote vote) {
        participants_.push_back(Participant{site, vote, PState::Init});
    }

    // Normal run: vote -> precommit -> commit (or abort on any No).
    Decision run() {
        if (!sendPrepare()) return broadcast(Decision::Abort);  // some participant voted No
        sendPrecommit();
        return broadcast(Decision::Commit);
    }

    // Coordinator crashes after phase 1 (votes collected) but before precommit.
    void crashCoordinatorAfterPrepare() { crashStage_ = CrashStage::AfterPrepare; }
    // Coordinator crashes after sending precommit but before commit.
    void crashCoordinatorAfterPrecommit() { crashStage_ = CrashStage::AfterPrecommit; }

    // Drive the protocol up to the crash point, then let the surviving
    // participants resolve the outcome without the coordinator.
    Decision resolveByParticipants() {
        if (!sendPrepare()) return broadcast(Decision::Abort);
        if (crashStage_ == CrashStage::AfterPrepare) {
            // No participant reached PreCommit: everyone times out and aborts.
            return broadcast(Decision::Abort);
        }
        sendPrecommit();
        if (crashStage_ == CrashStage::AfterPrecommit) {
            // At least one participant is in PreCommit, so it knows all voted
            // yes; a new coordinator drives the commit. Not blocked.
            for (const Participant& p : participants_)
                if (p.state == PState::PreCommit) return broadcast(Decision::Commit);
            return broadcast(Decision::Abort);
        }
        return broadcast(Decision::Commit);
    }

    // 3PC never leaves a participant blocked: the precommit phase plus time-outs
    // always yield a decision. Section 23.4.2 (p. 858).
    bool participantBlocked(int) const { return false; }

    PState participantState(int site) const { return find(site).state; }
    Decision globalDecision() const { return decided_; }

private:
    enum class CrashStage { None, AfterPrepare, AfterPrecommit };
    struct Participant {
        int site;
        Vote vote;
        PState state;
    };

    bool sendPrepare() {
        bool allYes = true;
        for (Participant& p : participants_) {
            if (p.vote == Vote::Yes) {
                p.state = PState::Ready;
            } else {
                p.state = PState::Aborted;
                allYes = false;
            }
        }
        return allYes;
    }

    void sendPrecommit() {
        for (Participant& p : participants_)
            if (p.state == PState::Ready) p.state = PState::PreCommit;
    }

    Decision broadcast(Decision d) {
        decided_ = d;
        for (Participant& p : participants_)
            p.state = (d == Decision::Commit) ? PState::Committed : PState::Aborted;
        return d;
    }

    const Participant& find(int site) const {
        for (const Participant& p : participants_)
            if (p.site == site) return p;
        throw std::invalid_argument("ThreePhaseCommit: unknown participant");
    }

    std::vector<Participant> participants_;
    CrashStage crashStage_ = CrashStage::None;
    Decision decided_ = Decision::None;
};

// ===========================================================================
// CatalogManagement -- Section 23.8 (pp. 875-876). The three schemes for the
// distributed catalog. Only the descriptive distinction is computable here.
// ===========================================================================
class CatalogManagement {
public:
    enum class Scheme { Centralized, FullyReplicated, Partitioned };

    static std::string describe(Scheme s) {
        switch (s) {
            case Scheme::Centralized:
                return "Centralized: whole catalog at one site; simple but a bottleneck for writes.";
            case Scheme::FullyReplicated:
                return "Fully replicated: identical catalog copy at each site; fast reads, writes "
                       "broadcast via two-phase commit.";
            case Scheme::Partitioned:
                return "Partitioned: each site keeps catalog for its local data, may cache remote "
                       "entries; best site autonomy.";
        }
        return "";
    }

    // Local reads are answered locally only when a copy of the catalog is
    // present at the reading site. Section 23.8 (pp. 875-876).
    static bool readsLocally(Scheme s, bool catalogStoredLocally) {
        switch (s) {
            case Scheme::Centralized: return false;  // must go to the central site
            case Scheme::FullyReplicated: return true;
            case Scheme::Partitioned: return catalogStoredLocally;
        }
        return false;
    }
};

}  // namespace ddb
}  // namespace dbbook
