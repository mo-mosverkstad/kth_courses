// ============================================================================
// functional_dependencies.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 15 "Relational Database Design Algorithms and Further Dependencies"
//     (printed pages 503-540), and
//   Chapter 14 "Basics of Functional Dependencies and Normalization"
//     (general normal-form definitions, Sections 14.2-14.7, pages 459-502).
//
// Implemented algorithms / concepts (with printed-page citations):
//   - Inference rules IR1-IR3 (Armstrong's axioms)        Section 15.1.1 (p. 507)
//   - Algorithm 15.1  closure X+ of X under F             (p. 508)  FDSet::closure
//   - Membership test F |= X -> Y                         Section 15.1.1  FDSet::implies
//   - "F covers E", "E and F equivalent"                  Section 15.1.2 (p. 509)
//                                                         FDSet::covers / equivalent
//   - Algorithm 15.2  minimal cover (3 steps)             (p. 511)  FDSet::minimalCover
//   - Algorithm 15.2(a) finding one key K                 (p. 512)  FDSet::findKey
//   - all candidate keys (helper, NOT from the book)      FDSet::allCandidateKeys
//   - projection pi_Ri(F)                                 Section 15.2.2 (p. 514)
//                                                         FDSet::projectOnto
//   - dependency-preservation test                        Section 15.2.2 (p. 514)
//                                                         Decomposition::dependencyPreserving
//   - Property NJB (binary nonadditive join test)         Section 14.5.1 (p. 490)
//                                                         Decomposition::njbBinary
//   - Algorithm 15.3  n-way nonadditive join matrix test  (p. 516)
//                                                         Decomposition::nonadditiveJoin
//   - 2NF / 3NF / BCNF general tests over ALL cand. keys  Sections 14.4-14.5 (pp. 484-488)
//                                                         RelationSchema::violations*
//   - Algorithm 15.4  relational synthesis into 3NF       (p. 519)  Design::synthesize3NF
//   - Algorithm 15.5  BCNF decomposition                  (p. 522)  Design::decomposeBCNF
//   - MVD, trivial MVD, 4NF test                          Section 14.6 (pp. 491-493)
//   - Algorithm 15.7  decomposition into 4NF              (p. 530)  FourNFDesign::decompose
//
// Determinism note: the book leaves several iteration orders open. Throughout
// this module attribute sets are std::set<std::string> (sorted) and FD sets are
// std::set<FD> (sorted), so every algorithm visits FDs and attributes in a fixed
// sorted order and produces stable, reproducible results.
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace dbbook {
namespace fd {

// ---------------------------------------------------------------------------
// Attribute sets are represented directly by std::set<std::string>, which keeps
// them sorted (deterministic) and gives us std::includes / set_* for free.
// ---------------------------------------------------------------------------
using Attr = std::string;
using AttrSet = std::set<Attr>;

// sub is a subset of super (super contains all of sub). Also covers IR1 (X -> Y
// when X contains Y: a trivial dependency).
inline bool contains(const AttrSet& super, const AttrSet& sub) {
    return std::includes(super.begin(), super.end(), sub.begin(), sub.end());
}

inline AttrSet setUnion(const AttrSet& a, const AttrSet& b) {
    AttrSet r;
    std::set_union(a.begin(), a.end(), b.begin(), b.end(),
                   std::inserter(r, r.end()));
    return r;
}

inline AttrSet setDiff(const AttrSet& a, const AttrSet& b) {
    AttrSet r;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(),
                        std::inserter(r, r.end()));
    return r;
}

inline AttrSet setIntersect(const AttrSet& a, const AttrSet& b) {
    AttrSet r;
    std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
                          std::inserter(r, r.end()));
    return r;
}

inline std::string attrSetToString(const AttrSet& s) {
    std::ostringstream os;
    os << "{";
    bool first = true;
    for (const auto& a : s) {
        if (!first) os << ", ";
        os << a;
        first = false;
    }
    os << "}";
    return os.str();
}

// ---------------------------------------------------------------------------
// FD: a single functional dependency X -> Y (Section 14.2, p. 472).
// ---------------------------------------------------------------------------
struct FD {
    AttrSet lhs;
    AttrSet rhs;

    bool operator<(const FD& o) const {
        if (lhs != o.lhs) return lhs < o.lhs;
        return rhs < o.rhs;
    }
    bool operator==(const FD& o) const { return lhs == o.lhs && rhs == o.rhs; }

    // Trivial FD: X -> Y with X containing Y (IR1 reflexive rule, p. 506).
    bool isTrivial() const { return contains(lhs, rhs); }

    std::string toString() const {
        return attrSetToString(lhs) + " -> " + attrSetToString(rhs);
    }
};

// ---------------------------------------------------------------------------
// FDSet: a set F of functional dependencies with the inference algorithms.
// ---------------------------------------------------------------------------
class FDSet {
    std::set<FD> fds_;

   public:
    FDSet() = default;
    FDSet(std::initializer_list<FD> init) : fds_(init) {}

    void add(const FD& f) { fds_.insert(f); }
    void add(const AttrSet& l, const AttrSet& r) { fds_.insert(FD{l, r}); }

    const std::set<FD>& fds() const { return fds_; }
    std::size_t size() const { return fds_.size(); }
    bool empty() const { return fds_.empty(); }

    // All attributes mentioned anywhere in F.
    AttrSet attributes() const {
        AttrSet r;
        for (const auto& f : fds_) {
            r.insert(f.lhs.begin(), f.lhs.end());
            r.insert(f.rhs.begin(), f.rhs.end());
        }
        return r;
    }

    // -----------------------------------------------------------------------
    // Algorithm 15.1 (p. 508): determine X+, the closure of X under F.
    //   X+ := X; repeat for each Y->Z in F: if X+ contains Y then X+ := X+ U Z;
    //   until X+ stops growing.  By IR1 X+ starts as X; IR3/IR4 add attributes.
    // -----------------------------------------------------------------------
    AttrSet closure(const AttrSet& X) const {
        AttrSet xplus = X;
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& f : fds_) {
                if (contains(xplus, f.lhs)) {
                    for (const auto& a : f.rhs) {
                        if (xplus.insert(a).second) changed = true;
                    }
                }
            }
        }
        return xplus;
    }

    // Membership test: does F imply X -> Y?  (F |= X -> Y, p. 506).
    // By soundness/completeness of IR1-IR3 this holds iff Y is in X+.
    bool implies(const AttrSet& X, const AttrSet& Y) const {
        return contains(closure(X), Y);
    }
    bool implies(const FD& f) const { return implies(f.lhs, f.rhs); }

    // F covers E: every FD in E can be inferred from F (Section 15.1.2, p. 509).
    bool covers(const FDSet& E) const {
        for (const auto& f : E.fds_) {
            if (!implies(f)) return false;
        }
        return true;
    }

    // E and F are equivalent iff E covers F and F covers E (p. 509).
    bool equivalent(const FDSet& E) const {
        return covers(E) && E.covers(*this);
    }

    // Canonical form: every FD has a single attribute on the RHS (Algorithm 15.2
    // steps 1-2, p. 511).  Trivial singletons (A already in X) are dropped.
    FDSet canonical() const {
        FDSet g;
        for (const auto& f : fds_) {
            for (const auto& a : f.rhs) {
                if (f.lhs.count(a) == 0) g.add(f.lhs, AttrSet{a});
            }
        }
        return g;
    }

    // -----------------------------------------------------------------------
    // Algorithm 15.2 (p. 511): find a minimal cover F for this set E.
    //   1. F := E
    //   2. single-attribute RHS (canonical form)
    //   3. remove extraneous LHS attributes
    //   4. remove redundant FDs
    // Steps 3 and 4 use the equivalence conditions stated in the book, computed
    // with closures: attribute B is extraneous in X->A iff A is in (X-B)+ under
    // the current F; the FD X->A is redundant iff A is in X+ computed from the
    // rest of F.  FDs and LHS attributes are visited in sorted order so the
    // chosen cover is deterministic (the book notes several covers may exist).
    // -----------------------------------------------------------------------
    FDSet minimalCover() const {
        // Steps 1-2.
        std::vector<FD> F;
        for (const auto& f : canonical().fds_) F.push_back(f);

        // Step 3: remove extraneous LHS attributes.
        for (std::size_t i = 0; i < F.size(); ++i) {
            bool again = true;
            while (again && F[i].lhs.size() > 1) {
                again = false;
                for (const auto& B : F[i].lhs) {
                    AttrSet reduced = setDiff(F[i].lhs, AttrSet{B});
                    FDSet cur = fromVector(F);
                    // B extraneous iff A still derivable from reduced LHS.
                    if (contains(cur.closure(reduced), F[i].rhs)) {
                        F[i].lhs = reduced;
                        again = true;
                        break;
                    }
                }
            }
        }

        // Step 4: remove redundant FDs.
        for (std::size_t i = 0; i < F.size();) {
            std::vector<FD> rest;
            for (std::size_t k = 0; k < F.size(); ++k) {
                if (k != i) rest.push_back(F[k]);
            }
            FDSet g = fromVector(rest);
            if (contains(g.closure(F[i].lhs), F[i].rhs)) {
                F.erase(F.begin() + static_cast<std::ptrdiff_t>(i));  // redundant
            } else {
                ++i;
            }
        }
        return fromVector(F);
    }

    // -----------------------------------------------------------------------
    // Algorithm 15.2(a) (p. 512): find ONE key K for R given F.
    //   K := R; for each A in K: if (K-A)+ still determines all of R, drop A.
    // Attributes are removed in sorted order; the key returned depends on that
    // order (the book makes the same remark).
    // -----------------------------------------------------------------------
    AttrSet findKey(const AttrSet& R) const {
        AttrSet K = R;
        for (const auto& A : R) {  // R iterated in sorted order
            AttrSet test = setDiff(K, AttrSet{A});
            if (contains(closure(test), R)) K = test;
        }
        return K;
    }

    // -----------------------------------------------------------------------
    // Helper (NOT from the book): enumerate ALL candidate keys of R under F.
    // A candidate key is a minimal superkey (X+ = R, and no proper subset is a
    // superkey).  We enumerate subsets of R by increasing bitmask; fine for the
    // small relations in the textbook examples.
    // -----------------------------------------------------------------------
    std::set<AttrSet> allCandidateKeys(const AttrSet& R) const {
        std::set<AttrSet> keys;
        std::vector<Attr> attrs(R.begin(), R.end());
        const std::size_t n = attrs.size();
        if (n == 0) return keys;

        std::vector<AttrSet> superkeys;
        const std::size_t total = (std::size_t{1} << n);
        for (std::size_t mask = 1; mask < total; ++mask) {
            AttrSet X;
            for (std::size_t b = 0; b < n; ++b) {
                if (mask & (std::size_t{1} << b)) X.insert(attrs[b]);
            }
            if (contains(closure(X), R)) superkeys.push_back(X);
        }
        for (const auto& X : superkeys) {
            bool minimal = true;
            for (const auto& A : X) {
                AttrSet sub = setDiff(X, AttrSet{A});
                if (contains(closure(sub), R)) {
                    minimal = false;
                    break;
                }
            }
            if (minimal) keys.insert(X);
        }
        return keys;
    }

    // -----------------------------------------------------------------------
    // Projection pi_Ri(F) (Section 15.2.2, p. 514): all FDs X -> Y in F+ whose
    // attributes lie entirely inside Ri.  Computed by taking, for each subset X
    // of Ri, the FD X -> (X+ intersect Ri).  Returned as a minimal cover so the
    // result is compact and stable.
    // -----------------------------------------------------------------------
    FDSet projectOnto(const AttrSet& Ri) const {
        FDSet result;
        std::vector<Attr> attrs(Ri.begin(), Ri.end());
        const std::size_t n = attrs.size();
        const std::size_t total = (std::size_t{1} << n);
        for (std::size_t mask = 1; mask < total; ++mask) {
            AttrSet X;
            for (std::size_t b = 0; b < n; ++b) {
                if (mask & (std::size_t{1} << b)) X.insert(attrs[b]);
            }
            AttrSet rhs = setDiff(setIntersect(closure(X), Ri), X);
            if (!rhs.empty()) result.add(X, rhs);
        }
        return result.minimalCover();
    }

    std::string toString() const {
        std::ostringstream os;
        os << "{";
        bool first = true;
        for (const auto& f : fds_) {
            if (!first) os << "; ";
            os << f.toString();
            first = false;
        }
        os << "}";
        return os.str();
    }

   private:
    static FDSet fromVector(const std::vector<FD>& v) {
        FDSet g;
        for (const auto& f : v) g.add(f);
        return g;
    }
};

// ---------------------------------------------------------------------------
// RelationSchema: a relation R with its FDs, and the general (all-candidate-key)
// normal-form tests from Chapter 14.
// ---------------------------------------------------------------------------
class RelationSchema {
    AttrSet R_;
    FDSet F_;

   public:
    RelationSchema(AttrSet R, FDSet F) : R_(std::move(R)), F_(std::move(F)) {}

    const AttrSet& attributes() const { return R_; }
    const FDSet& fds() const { return F_; }

    std::set<AttrSet> candidateKeys() const { return F_.allCandidateKeys(R_); }

    // X is a superkey iff X+ = R (used in BCNF test, p. 523).
    bool isSuperkey(const AttrSet& X) const { return contains(F_.closure(X), R_); }

    // Prime attribute: member of some candidate key (p. 476 / p. 484).
    AttrSet primeAttributes() const {
        AttrSet prime;
        for (const auto& k : candidateKeys()) prime.insert(k.begin(), k.end());
        return prime;
    }

    // -----------------------------------------------------------------------
    // 2NF (general definition, p. 484): every nonprime attribute is NOT
    // partially dependent on any key.  A violation is a proper subset X of a
    // candidate key with X -> A where A is nonprime and not in X.
    // -----------------------------------------------------------------------
    std::vector<FD> violations2NF() const {
        std::set<FD> viol;
        AttrSet prime = primeAttributes();
        for (const auto& K : candidateKeys()) {
            std::vector<Attr> ka(K.begin(), K.end());
            const std::size_t n = ka.size();
            if (n < 2) continue;  // single-attribute key: no partial dependency
            const std::size_t total = (std::size_t{1} << n);
            for (std::size_t mask = 1; mask < total - 1; ++mask) {  // proper subsets
                AttrSet X;
                for (std::size_t b = 0; b < n; ++b) {
                    if (mask & (std::size_t{1} << b)) X.insert(ka[b]);
                }
                AttrSet determined = setDiff(F_.closure(X), X);
                for (const auto& A : determined) {
                    if (prime.count(A) == 0) viol.insert(FD{X, AttrSet{A}});
                }
            }
        }
        return {viol.begin(), viol.end()};
    }

    // -----------------------------------------------------------------------
    // 3NF (general definition, p. 486): for every nontrivial FD X -> A,
    // either X is a superkey or A is a prime attribute.  We test the canonical
    // FDs of F (standard practical test).
    // -----------------------------------------------------------------------
    std::vector<FD> violations3NF() const {
        std::set<FD> viol;
        AttrSet prime = primeAttributes();
        FDSet canon = F_.canonical();
        for (const auto& f : canon.fds()) {
            if (contains(f.lhs, f.rhs)) continue;  // trivial
            const Attr& A = *f.rhs.begin();
            if (!isSuperkey(f.lhs) && prime.count(A) == 0) viol.insert(f);
        }
        return {viol.begin(), viol.end()};
    }

    // -----------------------------------------------------------------------
    // BCNF (p. 488): for every nontrivial FD X -> A, X is a superkey.
    // -----------------------------------------------------------------------
    std::vector<FD> violationsBCNF() const {
        std::set<FD> viol;
        FDSet canon = F_.canonical();
        for (const auto& f : canon.fds()) {
            if (contains(f.lhs, f.rhs)) continue;  // trivial
            if (!isSuperkey(f.lhs)) viol.insert(f);
        }
        return {viol.begin(), viol.end()};
    }

    bool is2NF() const { return violations2NF().empty(); }
    bool is3NF() const { return violations3NF().empty(); }
    bool isBCNF() const { return violationsBCNF().empty(); }
};

// ---------------------------------------------------------------------------
// Decomposition: a universal R split into relations R1..Rm, plus F.  Carries
// the dependency-preservation test and the two nonadditive join tests.
// ---------------------------------------------------------------------------
class Decomposition {
    AttrSet R_;
    std::vector<AttrSet> relations_;
    FDSet F_;
    std::vector<Attr> columns_;                      // sorted attributes of R
    std::vector<std::vector<std::string>> matrix_;   // Algorithm 15.3 matrix S

   public:
    Decomposition(AttrSet R, std::vector<AttrSet> relations, FDSet F)
        : R_(std::move(R)), relations_(std::move(relations)), F_(std::move(F)) {}

    const std::vector<AttrSet>& relations() const { return relations_; }

    // Attribute preservation: union of the Ri equals R (p. 513).
    bool attributePreservation() const {
        AttrSet u;
        for (const auto& ri : relations_) u = setUnion(u, ri);
        return u == R_;
    }

    // -----------------------------------------------------------------------
    // Dependency preservation (Section 15.2.2, p. 514): the union of the
    // projections pi_Ri(F) must be equivalent to F.  Each projected FD is
    // implied by F, so it suffices to check that the union G still covers F.
    // -----------------------------------------------------------------------
    bool dependencyPreserving() const {
        FDSet g;
        for (const auto& ri : relations_) {
            FDSet proj = F_.projectOnto(ri);
            for (const auto& f : proj.fds()) g.add(f);
        }
        return g.covers(F_);
    }

    // -----------------------------------------------------------------------
    // Property NJB (Section 14.5.1, p. 490): a binary decomposition {R1, R2}
    // is nonadditive iff (R1 ^ R2) -> (R1 - R2) or (R1 ^ R2) -> (R2 - R1) in F+.
    // -----------------------------------------------------------------------
    static bool njbBinary(const AttrSet& R1, const AttrSet& R2, const FDSet& F) {
        AttrSet inter = setIntersect(R1, R2);
        return F.implies(inter, setDiff(R1, R2)) ||
               F.implies(inter, setDiff(R2, R1));
    }

    // -----------------------------------------------------------------------
    // Algorithm 15.3 (p. 516): matrix test for the nonadditive join property of
    // an n-way decomposition.  Fills matrix_ (kept for inspection) and returns
    // true iff some row ends up all "a" symbols.
    //
    // Symbols: a{j} for attribute column j; b{i}{j} otherwise (step 2-3).  When
    // step 4 must unify a Y column that has no "a" symbol, we deterministically
    // pick the symbol of the lowest-indexed row in the group (the book leaves
    // this choice open).
    // -----------------------------------------------------------------------
    bool nonadditiveJoin() {
        columns_.assign(R_.begin(), R_.end());
        const std::size_t m = relations_.size();
        const std::size_t n = columns_.size();
        matrix_.assign(m, std::vector<std::string>(n));

        // Steps 2-3: initial a / b symbols.
        for (std::size_t i = 0; i < m; ++i) {
            for (std::size_t j = 0; j < n; ++j) {
                if (relations_[i].count(columns_[j])) {
                    matrix_[i][j] = "a" + std::to_string(j + 1);
                } else {
                    matrix_[i][j] =
                        "b" + std::to_string(i + 1) + std::to_string(j + 1);
                }
            }
        }

        // Step 4: apply FDs until the matrix stops changing.
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& f : F_.fds()) {
                std::vector<std::size_t> xcols, ycols;
                for (std::size_t j = 0; j < n; ++j) {
                    if (f.lhs.count(columns_[j])) xcols.push_back(j);
                    if (f.rhs.count(columns_[j])) ycols.push_back(j);
                }
                if (ycols.empty()) continue;

                // Group rows that agree on all X columns.
                std::map<std::vector<std::string>, std::vector<std::size_t>> groups;
                for (std::size_t i = 0; i < m; ++i) {
                    std::vector<std::string> key;
                    for (std::size_t c : xcols) key.push_back(matrix_[i][c]);
                    groups[key].push_back(i);
                }
                for (const auto& entry : groups) {
                    const std::vector<std::size_t>& rows = entry.second;
                    if (rows.size() < 2) continue;
                    for (std::size_t yc : ycols) {
                        std::string target;
                        for (std::size_t i : rows) {
                            if (!matrix_[i][yc].empty() && matrix_[i][yc][0] == 'a') {
                                target = matrix_[i][yc];
                                break;
                            }
                        }
                        if (target.empty()) target = matrix_[rows.front()][yc];
                        for (std::size_t i : rows) {
                            if (matrix_[i][yc] != target) {
                                matrix_[i][yc] = target;
                                changed = true;
                            }
                        }
                    }
                }
            }
        }

        // Step 5: a row made entirely of a symbols means nonadditive.
        for (std::size_t i = 0; i < m; ++i) {
            if (rowAllA(i)) return true;
        }
        return false;
    }

    const std::vector<std::vector<std::string>>& matrix() const { return matrix_; }
    const std::vector<Attr>& columns() const { return columns_; }

    bool rowAllA(std::size_t i) const {
        if (i >= matrix_.size()) return false;
        for (const auto& s : matrix_[i]) {
            if (s.empty() || s[0] != 'a') return false;
        }
        return true;
    }

    std::string matrixToString() const {
        std::ostringstream os;
        for (const auto& row : matrix_) {
            bool first = true;
            for (const auto& cell : row) {
                if (!first) os << " ";
                os << cell;
                first = false;
            }
            os << "\n";
        }
        return os.str();
    }
};

// ---------------------------------------------------------------------------
// Design: a universal relation R and its FDs, with the two synthesis/
// decomposition algorithms that build a relational schema.
// ---------------------------------------------------------------------------
class Design {
    AttrSet R_;
    FDSet F_;

   public:
    Design(AttrSet R, FDSet F) : R_(std::move(R)), F_(std::move(F)) {}

    // -----------------------------------------------------------------------
    // Algorithm 15.4 (p. 519): relational synthesis into 3NF with dependency
    // preservation and the nonadditive join property.
    //   1. G := minimal cover of F
    //   2. one relation per distinct LHS X: {X} U {all A with X->A in G}
    //   3. if no relation contains a key of R, add a relation that is a key
    //   4. drop relations that are a projection of (subset of) another relation
    // -----------------------------------------------------------------------
    std::vector<AttrSet> synthesize3NF() const {
        FDSet G = F_.minimalCover();

        // Step 2: group by LHS (std::map keeps LHS order deterministic).
        std::map<AttrSet, AttrSet> grouped;
        for (const auto& f : G.fds()) {
            for (const auto& a : f.rhs) grouped[f.lhs].insert(a);
        }
        std::vector<AttrSet> D;
        for (const auto& entry : grouped) {
            D.push_back(setUnion(entry.first, entry.second));
        }

        // Step 3: make sure a key of R is represented.
        std::set<AttrSet> keys = F_.allCandidateKeys(R_);
        bool hasKey = false;
        for (const auto& rel : D) {
            for (const auto& k : keys) {
                if (contains(rel, k)) {
                    hasKey = true;
                    break;
                }
            }
            if (hasKey) break;
        }
        if (!hasKey && !R_.empty()) D.push_back(F_.findKey(R_));

        // Step 4: remove relations subsumed by (strict subset of) another, and
        // drop exact duplicates.
        std::vector<AttrSet> unique;
        for (const auto& rel : D) {
            if (std::find(unique.begin(), unique.end(), rel) == unique.end()) {
                unique.push_back(rel);
            }
        }
        std::vector<AttrSet> result;
        for (const auto& rel : unique) {
            bool subsumed = false;
            for (const auto& other : unique) {
                if (other != rel && contains(other, rel)) {
                    subsumed = true;
                    break;
                }
            }
            if (!subsumed) result.push_back(rel);
        }
        std::sort(result.begin(), result.end());
        return result;
    }

    // -----------------------------------------------------------------------
    // Algorithm 15.5 (p. 522): decomposition into BCNF with the nonadditive
    // join property.
    //   D := {R}; while some Q in D is not in BCNF, pick an FD X -> Y in Q that
    //   violates BCNF and replace Q by (Q - Y) and (X U Y).
    // FDs are tried in sorted order and the first violating one is used, so the
    // result is deterministic (the book notes the outcome depends on this order).
    // -----------------------------------------------------------------------
    std::vector<AttrSet> decomposeBCNF() const {
        std::vector<AttrSet> D{R_};
        bool changed = true;
        while (changed) {
            changed = false;
            for (std::size_t qi = 0; qi < D.size(); ++qi) {
                const AttrSet Q = D[qi];
                AttrSet X, Y;
                bool found = false;
                FDSet canon = F_.canonical();
                for (const auto& f : canon.fds()) {
                    if (!contains(Q, f.lhs) || !contains(Q, f.rhs)) continue;
                    if (contains(f.lhs, f.rhs)) continue;  // trivial
                    AttrSet clQ = setIntersect(F_.closure(f.lhs), Q);
                    if (clQ == Q) continue;  // X is a superkey of Q -> no violation
                    X = f.lhs;
                    Y = setDiff(clQ, X);  // all attrs X determines inside Q
                    found = true;
                    break;
                }
                if (found) {
                    AttrSet r1 = setDiff(Q, Y);
                    AttrSet r2 = setUnion(X, Y);
                    D.erase(D.begin() + static_cast<std::ptrdiff_t>(qi));
                    if (std::find(D.begin(), D.end(), r1) == D.end()) D.push_back(r1);
                    if (std::find(D.begin(), D.end(), r2) == D.end()) D.push_back(r2);
                    changed = true;
                    break;
                }
            }
        }
        std::sort(D.begin(), D.end());
        return D;
    }
};

// ---------------------------------------------------------------------------
// MVD: a multivalued dependency X ->> Y (Section 14.6.1, p. 491).
// ---------------------------------------------------------------------------
struct MVD {
    AttrSet lhs;
    AttrSet rhs;

    bool operator<(const MVD& o) const {
        if (lhs != o.lhs) return lhs < o.lhs;
        return rhs < o.rhs;
    }
    bool operator==(const MVD& o) const { return lhs == o.lhs && rhs == o.rhs; }

    std::string toString() const {
        return attrSetToString(lhs) + " ->> " + attrSetToString(rhs);
    }

    // Trivial MVD (p. 493): Y is a subset of X, or X U Y = R.
    bool isTrivial(const AttrSet& R) const {
        return contains(lhs, rhs) || setUnion(lhs, rhs) == R;
    }
};

// ---------------------------------------------------------------------------
// FourNFDesign: a universal relation with FDs and MVDs, plus the 4NF test and
// Algorithm 15.7 (decomposition into 4NF).
// ---------------------------------------------------------------------------
class FourNFDesign {
    AttrSet R_;
    FDSet fds_;
    std::vector<MVD> mvds_;

   public:
    FourNFDesign(AttrSet R, FDSet fds, std::vector<MVD> mvds)
        : R_(std::move(R)), fds_(std::move(fds)), mvds_(std::move(mvds)) {}

    // X is a superkey of Q iff X+ (over the FDs) contains all of Q (p. 528).
    bool isSuperkey(const AttrSet& X, const AttrSet& Q) const {
        return contains(fds_.closure(X), Q);
    }

    // 4NF test (p. 528): R is in 4NF if for every nontrivial MVD X ->> Y, X is a
    // superkey.  Returns the violating MVDs restricted to Q.  An FD X -> Y is
    // also an MVD (IR7, p. 528); the FDs are checked by the BCNF/superkey test
    // and are not re-listed here.
    std::vector<MVD> violations4NF(const AttrSet& Q) const {
        std::set<MVD> viol;
        for (const auto& m : mvds_) {
            if (!contains(Q, m.lhs)) continue;
            AttrSet y = setIntersect(m.rhs, Q);
            MVD local{m.lhs, y};
            if (local.isTrivial(Q)) continue;
            if (!isSuperkey(m.lhs, Q)) viol.insert(local);
        }
        return {viol.begin(), viol.end()};
    }

    bool is4NF(const AttrSet& Q) const { return violations4NF(Q).empty(); }

    // -----------------------------------------------------------------------
    // Algorithm 15.7 (p. 530): decomposition into 4NF with the nonadditive join
    // property.  While some Q in D is not in 4NF, pick a nontrivial MVD X ->> Y
    // in Q that violates 4NF and replace Q by (Q - Y) and (X U Y).  By Property
    // NJB' this split is nonadditive (p. 530).  FDs are not guaranteed to be
    // preserved.
    // -----------------------------------------------------------------------
    std::vector<AttrSet> decompose() const {
        std::vector<AttrSet> D{R_};
        bool changed = true;
        while (changed) {
            changed = false;
            for (std::size_t qi = 0; qi < D.size(); ++qi) {
                const AttrSet Q = D[qi];
                std::vector<MVD> viol = violations4NF(Q);
                if (!viol.empty()) {
                    const MVD& m = viol.front();  // sorted: deterministic choice
                    AttrSet Y = setIntersect(m.rhs, Q);
                    AttrSet r1 = setDiff(Q, Y);
                    AttrSet r2 = setUnion(m.lhs, Y);
                    D.erase(D.begin() + static_cast<std::ptrdiff_t>(qi));
                    if (std::find(D.begin(), D.end(), r1) == D.end()) D.push_back(r1);
                    if (std::find(D.begin(), D.end(), r2) == D.end()) D.push_back(r2);
                    changed = true;
                    break;
                }
            }
        }
        std::sort(D.begin(), D.end());
        return D;
    }
};

// ---------------------------------------------------------------------------
// Convenience: render a list of relations (a design) as a stable string.
// ---------------------------------------------------------------------------
inline std::string designToString(const std::vector<AttrSet>& design) {
    std::vector<std::string> parts;
    for (const auto& r : design) parts.push_back(attrSetToString(r));
    std::sort(parts.begin(), parts.end());
    std::ostringstream os;
    bool first = true;
    for (const auto& p : parts) {
        if (!first) os << " | ";
        os << p;
        first = false;
    }
    return os.str();
}

}  // namespace fd
}  // namespace dbbook
