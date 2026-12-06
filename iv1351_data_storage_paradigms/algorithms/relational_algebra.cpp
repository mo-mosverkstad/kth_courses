// ============================================================================
// relational_algebra.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 8 "The Relational Algebra and Relational Calculus"
//     (printed pages 239-288), using the relational model of Chapter 5
//     (relation = set of tuples, NULL, qualified names R.A; pp. 152-157).
//
// Implemented operations (with printed-page citations):
//   Data structures
//   - Value (integer, real, string, NULL), Tuple, Relation  Sections 5.1.1-5.1.3 (pp. 152-157)
//   - Condition: <attr> op <const> / <attr> op <attr>, AND/OR/NOT
//                                                         Section 8.1.1 (pp. 241-243)
//   8.1 Unary operations
//   - SELECT sigma                                        Section 8.1.1 (p. 241)   select
//   - PROJECT pi with duplicate elimination               Section 8.1.2 (p. 244)   project
//   - RENAME rho, all three forms                         Section 8.1.3 (p. 245)
//                                                         renameRelation / renameAttributes / rename
//   - sequences of operations, assignment  R(B1..Bn) <- E Section 8.1.3 (p. 245)   Database::assign
//   8.2 Set operations
//   - union compatibility check                           Section 8.2.1 (p. 247)   requireUnionCompatible
//   - UNION, INTERSECTION, SET DIFFERENCE (MINUS)         Section 8.2.1 (p. 247)
//                                                         unionWith / intersect / minus
//   - CARTESIAN PRODUCT x (name clashes qualified R.A)    Section 8.2.2 (p. 249)   cartesianProduct
//   8.3 Binary operations
//   - THETA JOIN                                          Section 8.3.1 (p. 252)   thetaJoin
//   - EQUIJOIN                                            Section 8.3.2 (p. 253)   equiJoin
//   - NATURAL JOIN *  (implicit and explicit attr lists)  Section 8.3.2 (p. 253), Table 8.1 (p. 258)
//                                                         naturalJoin
//   - complete set {sigma, pi, U, rho, -, x}:             Section 8.3.3 (p. 255)
//       INTERSECTION  R n S = (R U S) - ((R - S) U (S - R))      intersectViaCompleteSet
//       JOIN          R |x|c S = sigma_c(R x S)                  thetaJoinViaCompleteSet
//       NATURAL JOIN  = rho, then x, then sigma, then pi         naturalJoinViaCompleteSet
//   - DIVISION (definition)                               Section 8.3.4 (p. 257)   divide
//   - DIVISION via T1 <- pi_Y(R); T2 <- pi_Y((S x T1) - R); T <- T1 - T2
//                                                         Section 8.3.4 (p. 257)   divideByDerivation
//   8.4 Additional operations
//   - generalized projection with arithmetic              Section 8.4.1 (p. 259)   generalizedProject (Expr)
//   - aggregate functions and grouping  <G> F <list> (R)  Section 8.4.2 (pp. 260-261) aggregate (AggSpec)
//   - recursive closure, level by level from a seed       Section 8.4.3 (p. 262)   recursiveClosure
//   - transitive closure of a binary relation             Section 8.4.3 (p. 262)   transitiveClosure
//   - LEFT / RIGHT / FULL OUTER JOIN                      Section 8.4.4 (pp. 263-264)
//                                                         leftOuterJoin / rightOuterJoin / fullOuterJoin
//   - OUTER UNION                                         Section 8.4.5 (pp. 264-265) outerUnion
//   8.6 Tuple relational calculus
//   - atoms R(t), t.A op s.B, t.A op c; AND/OR/NOT        Section 8.6.2 (pp. 270-271) Formula
//   - free / bound variables                              Section 8.6.3 (p. 271)   Formula::freeVariables
//   - quantifiers (exists t)(F), (forall t)(F), Rules 3-4 Section 8.6.3 (p. 271)   TupleCalculus
//   - (forall x)(P) == NOT (exists x)(NOT P)              Section 8.6.6 (p. 274)   Formula::withoutUniversal
//   - safe expressions                                    Section 8.6.8 (p. 276)   TupleCalculus::evaluate
//
// Choices made where the book leaves details open (each repeated where used):
//   - Comparisons involving NULL, or between a string and a number, are FALSE
//     (two-valued logic as in Ch. 8; SQL's UNKNOWN is Chapter 7 material).
//   - Union compatibility: same degree, and no column mixes string values in
//     one operand with numeric values in the other (domains are inferred from
//     the data because attributes carry no declared domain here).
//   - Relations are std::set<Tuple>, so output is sorted and deterministic
//     (NULL < numbers < strings; integers and reals compare numerically).
//   - Results of SELECT/PROJECT/set operations keep the (first) operand's
//     relation name; products and joins are unnamed.
// ============================================================================
#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <initializer_list>
#include <iomanip>
#include <map>
#include <memory>
#include <ostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace ra {

// Comparison operators {=, <, <=, >, >=, !=} of Section 8.1.1 (p. 242).
enum class CompOp { Eq, Ne, Lt, Le, Gt, Ge };

inline const char* compOpSymbol(CompOp op) {
    switch (op) {
        case CompOp::Eq: return "=";
        case CompOp::Ne: return "<>";
        case CompOp::Lt: return "<";
        case CompOp::Le: return "<=";
        case CompOp::Gt: return ">";
        case CompOp::Ge: return ">=";
    }
    return "?";
}

inline std::string joinStrings(const std::vector<std::string>& parts, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return out;
}

// ---------------------------------------------------------------------------
// Value: an atomic attribute value or NULL (Sections 5.1.1-5.1.2, pp. 152, 155).
// ---------------------------------------------------------------------------
class Value {
public:
    enum class Kind { Null, Integer, Real, String };

    Value() = default;  // NULL
    Value(int v) : kind_(Kind::Integer), int_(v) {}
    Value(long long v) : kind_(Kind::Integer), int_(v) {}
    Value(double v) : kind_(Kind::Real), real_(v) {}
    Value(const char* s) : kind_(Kind::String), str_(s) {}
    Value(std::string s) : kind_(Kind::String), str_(std::move(s)) {}
    static Value null() { return Value(); }

    Kind kind() const { return kind_; }
    bool isNull() const { return kind_ == Kind::Null; }
    bool isNumeric() const { return kind_ == Kind::Integer || kind_ == Kind::Real; }
    bool isString() const { return kind_ == Kind::String; }

    long long asInteger() const {
        if (kind_ == Kind::Integer) return int_;
        if (kind_ == Kind::Real) return static_cast<long long>(real_);
        throw std::invalid_argument("Value::asInteger: not numeric");
    }
    double asReal() const {
        if (kind_ == Kind::Integer) return static_cast<double>(int_);
        if (kind_ == Kind::Real) return real_;
        throw std::invalid_argument("Value::asReal: not numeric");
    }
    const std::string& asString() const {
        if (kind_ != Kind::String) throw std::invalid_argument("Value::asString: not a string");
        return str_;
    }

    // Total order used only to store tuples in a set (identity, not SQL
    // comparison): NULL < numbers < strings; numbers compare numerically.
    static int compareTotal(const Value& a, const Value& b) {
        const int ra = a.rank(), rb = b.rank();
        if (ra != rb) return ra < rb ? -1 : 1;
        if (a.isNull()) return 0;
        if (a.isNumeric()) {
            if (a.kind_ == Kind::Integer && b.kind_ == Kind::Integer)
                return a.int_ < b.int_ ? -1 : (a.int_ > b.int_ ? 1 : 0);
            const double x = a.asReal(), y = b.asReal();
            return x < y ? -1 : (x > y ? 1 : 0);
        }
        const int c = a.str_.compare(b.str_);
        return c < 0 ? -1 : (c > 0 ? 1 : 0);
    }
    bool operator==(const Value& o) const { return compareTotal(*this, o) == 0; }
    bool operator!=(const Value& o) const { return compareTotal(*this, o) != 0; }
    bool operator<(const Value& o) const { return compareTotal(*this, o) < 0; }

    // Truth value of "this op rhs" in a selection/join condition (p. 242).
    // Choice: NULL operands and string-vs-number comparisons give FALSE, so
    // tuples with NULL join attributes never match (p. 252).
    bool satisfies(CompOp op, const Value& rhs) const {
        if (isNull() || rhs.isNull()) return false;
        if (isNumeric() != rhs.isNumeric()) return false;
        const int c = compareTotal(*this, rhs);
        switch (op) {
            case CompOp::Eq: return c == 0;
            case CompOp::Ne: return c != 0;
            case CompOp::Lt: return c < 0;
            case CompOp::Le: return c <= 0;
            case CompOp::Gt: return c > 0;
            case CompOp::Ge: return c >= 0;
        }
        return false;
    }

    std::string toString() const {
        switch (kind_) {
            case Kind::Null: return "NULL";
            case Kind::Integer: return std::to_string(int_);
            case Kind::Real: {
                std::ostringstream os;
                os << std::setprecision(15) << real_;
                return os.str();
            }
            case Kind::String: return str_;
        }
        return "";
    }

private:
    int rank() const { return isNull() ? 0 : (isNumeric() ? 1 : 2); }

    Kind kind_ = Kind::Null;
    long long int_ = 0;
    double real_ = 0.0;
    std::string str_;
};

inline std::ostream& operator<<(std::ostream& os, const Value& v) { return os << v.toString(); }

// ---------------------------------------------------------------------------
// Tuple: an ordered list of values <v1, ..., vn> (Section 5.1.1, p. 152).
// ---------------------------------------------------------------------------
class Tuple {
public:
    Tuple() = default;
    Tuple(std::initializer_list<Value> vs) : values_(vs) {}
    explicit Tuple(std::vector<Value> vs) : values_(std::move(vs)) {}

    std::size_t size() const { return values_.size(); }
    const Value& operator[](std::size_t i) const { return values_[i]; }
    const std::vector<Value>& values() const { return values_; }

    // Concatenation of two tuples, used by x and joins (p. 249).
    Tuple concat(const Tuple& o) const {
        std::vector<Value> v = values_;
        v.insert(v.end(), o.values_.begin(), o.values_.end());
        return Tuple(std::move(v));
    }
    // Subtuple t[Au, Aw, ..., Az] by positions (Section 5.1.3, p. 157).
    Tuple subTuple(const std::vector<std::size_t>& idx) const {
        std::vector<Value> v;
        v.reserve(idx.size());
        for (std::size_t i : idx) v.push_back(values_.at(i));
        return Tuple(std::move(v));
    }

    bool operator<(const Tuple& o) const {
        return std::lexicographical_compare(
            values_.begin(), values_.end(), o.values_.begin(), o.values_.end(),
            [](const Value& a, const Value& b) { return Value::compareTotal(a, b) < 0; });
    }
    bool operator==(const Tuple& o) const { return !(*this < o) && !(o < *this); }
    bool operator!=(const Tuple& o) const { return !(*this == o); }

    std::string toString() const {
        std::vector<std::string> parts;
        for (const Value& v : values_) parts.push_back(v.toString());
        return "<" + joinStrings(parts, ", ") + ">";
    }

private:
    std::vector<Value> values_;
};

inline std::ostream& operator<<(std::ostream& os, const Tuple& t) { return os << t.toString(); }

// ---------------------------------------------------------------------------
// Relation: schema R(A1, ..., An) plus a SET of tuples (Section 5.1.1, p. 152;
// no duplicates, p. 154). The set is ordered, so printing is deterministic.
// ---------------------------------------------------------------------------
class Relation {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    Relation() = default;
    Relation(std::string name, std::vector<std::string> attributes)
        : name_(std::move(name)), attrs_(std::move(attributes)) {
        std::set<std::string> seen;
        for (const std::string& a : attrs_) {
            if (a.empty()) throw std::invalid_argument("Relation: empty attribute name");
            if (!seen.insert(a).second)
                throw std::invalid_argument("Relation " + name_ + ": duplicate attribute " + a);
        }
    }
    Relation(std::string name, std::vector<std::string> attributes, std::initializer_list<Tuple> rows)
        : Relation(std::move(name), std::move(attributes)) {
        for (const Tuple& t : rows) insert(t);
    }

    const std::string& name() const { return name_; }
    void setName(std::string n) { name_ = std::move(n); }
    const std::vector<std::string>& attributes() const { return attrs_; }
    std::size_t degree() const { return attrs_.size(); }
    std::size_t size() const { return body_.size(); }  // |R|
    bool empty() const { return body_.empty(); }
    const std::set<Tuple>& tuples() const { return body_; }

    // Inserting an existing tuple is a no-op (set semantics).
    bool insert(const Tuple& t) {
        if (t.size() != degree())
            throw std::invalid_argument("Relation " + name_ + ": tuple degree " +
                                        std::to_string(t.size()) + " != " + std::to_string(degree()));
        return body_.insert(t).second;
    }
    bool contains(const Tuple& t) const { return body_.count(t) != 0; }

    // Attribute lookup: exact name first; otherwise a unique qualified name
    // "R.A" whose suffix is the requested name (Section 5.1.3, p. 157).
    std::size_t find(const std::string& a) const {
        for (std::size_t i = 0; i < attrs_.size(); ++i)
            if (attrs_[i] == a) return i;
        std::size_t hit = npos, hits = 0;
        const std::string suffix = "." + a;
        for (std::size_t i = 0; i < attrs_.size(); ++i) {
            const std::string& n = attrs_[i];
            if (n.size() > suffix.size() && n.compare(n.size() - suffix.size(), suffix.size(), suffix) == 0) {
                hit = i;
                ++hits;
            }
        }
        if (hits > 1) throw std::invalid_argument("Relation: ambiguous attribute " + a);
        return hit;
    }
    bool hasAttribute(const std::string& a) const { return find(a) != npos; }
    bool hasExactAttribute(const std::string& a) const {
        return std::find(attrs_.begin(), attrs_.end(), a) != attrs_.end();
    }
    std::size_t indexOf(const std::string& a) const {
        const std::size_t i = find(a);
        if (i == npos) throw std::invalid_argument("Relation " + schemaString() + ": no attribute " + a);
        return i;
    }
    std::vector<std::size_t> indicesOf(const std::vector<std::string>& as) const {
        std::vector<std::size_t> idx;
        for (const std::string& a : as) idx.push_back(indexOf(a));
        return idx;
    }

    Relation emptyCopy() const { return Relation(name_, attrs_); }

    // Same attribute list and same tuples (names of relations ignored).
    bool operator==(const Relation& o) const { return attrs_ == o.attrs_ && body_ == o.body_; }
    bool operator!=(const Relation& o) const { return !(*this == o); }
    // Same degree and tuples, attribute names ignored (union-compatible view).
    bool sameBody(const Relation& o) const { return degree() == o.degree() && body_ == o.body_; }

    std::string schemaString() const { return name_ + "(" + joinStrings(attrs_, ", ") + ")"; }

    // Canonical body "{<...>, <...>}" in sorted order, used by the tests.
    std::string toString() const {
        std::vector<std::string> parts;
        for (const Tuple& t : body_) parts.push_back(t.toString());
        return "{" + joinStrings(parts, ", ") + "}";
    }

    // Table layout for human reading (like the book's figures).
    std::string toTable() const {
        std::vector<std::size_t> w(attrs_.size());
        for (std::size_t i = 0; i < attrs_.size(); ++i) w[i] = attrs_[i].size();
        for (const Tuple& t : body_)
            for (std::size_t i = 0; i < t.size(); ++i) w[i] = std::max(w[i], t[i].toString().size());
        std::ostringstream os;
        os << (name_.empty() ? std::string("(unnamed)") : name_) << "\n";
        auto row = [&](const std::vector<std::string>& cells) {
            for (std::size_t i = 0; i < cells.size(); ++i)
                os << (i ? " | " : "") << std::left << std::setw(static_cast<int>(w[i])) << cells[i];
            os << "\n";
        };
        row(attrs_);
        for (std::size_t i = 0; i < w.size(); ++i) os << (i ? "-+-" : "") << std::string(w[i], '-');
        os << "\n";
        for (const Tuple& t : body_) {
            std::vector<std::string> cells;
            for (const Value& v : t.values()) cells.push_back(v.toString());
            row(cells);
        }
        return os.str();
    }

private:
    std::string name_;
    std::vector<std::string> attrs_;
    std::set<Tuple> body_;
};

inline std::ostream& operator<<(std::ostream& os, const Relation& r) { return os << r.toTable(); }

// ---------------------------------------------------------------------------
// Selection / join conditions, Section 8.1.1 (p. 242) and 8.3.1 (p. 252):
// clauses <attribute> op <constant> or <attribute> op <attribute>, combined
// with AND, OR, NOT.
// ---------------------------------------------------------------------------
class Operand {
public:
    Operand() = default;
    static Operand attr(std::string name) {
        Operand o;
        o.isAttr_ = true;
        o.name_ = std::move(name);
        return o;
    }
    static Operand constant(Value v) {
        Operand o;
        o.value_ = std::move(v);
        return o;
    }
    bool isAttribute() const { return isAttr_; }
    const Value& eval(const Relation& schema, const Tuple& t) const {
        return isAttr_ ? t[schema.indexOf(name_)] : value_;
    }
    std::string toString() const {
        if (isAttr_) return name_;
        return value_.isString() ? "'" + value_.asString() + "'" : value_.toString();
    }

private:
    bool isAttr_ = false;
    std::string name_;
    Value value_;
};

class Condition {
public:
    enum class Kind { True, Compare, And, Or, Not };

    Condition() = default;  // TRUE (an empty condition)
    static Condition always() { return Condition(); }
    static Condition compare(Operand l, CompOp op, Operand r) {
        Condition c;
        c.kind_ = Kind::Compare;
        c.lhs_ = std::move(l);
        c.op_ = op;
        c.rhs_ = std::move(r);
        return c;
    }
    // <attribute name> <comparison op> <constant value>
    static Condition attrConst(std::string a, CompOp op, Value v) {
        return compare(Operand::attr(std::move(a)), op, Operand::constant(std::move(v)));
    }
    // <attribute name> <comparison op> <attribute name>
    static Condition attrAttr(std::string a, CompOp op, std::string b) {
        return compare(Operand::attr(std::move(a)), op, Operand::attr(std::move(b)));
    }
    // c1 AND c2 AND ... AND cn (TRUE when the list is empty).
    static Condition conjunction(const std::vector<Condition>& cs) {
        if (cs.empty()) return always();
        Condition c = cs.front();
        for (std::size_t i = 1; i < cs.size(); ++i) c = c && cs[i];
        return c;
    }

    friend Condition operator&&(const Condition& a, const Condition& b) { return combine(Kind::And, a, b); }
    friend Condition operator||(const Condition& a, const Condition& b) { return combine(Kind::Or, a, b); }
    friend Condition operator!(const Condition& a) {
        Condition c;
        c.kind_ = Kind::Not;
        c.a_ = std::make_shared<const Condition>(a);
        return c;
    }

    Kind kind() const { return kind_; }

    // The condition is applied to each tuple independently by substituting
    // t[Ai] for each attribute Ai (p. 243).
    bool eval(const Relation& schema, const Tuple& t) const {
        switch (kind_) {
            case Kind::True: return true;
            case Kind::Compare: return lhs_.eval(schema, t).satisfies(op_, rhs_.eval(schema, t));
            case Kind::And: return a_->eval(schema, t) && b_->eval(schema, t);
            case Kind::Or: return a_->eval(schema, t) || b_->eval(schema, t);
            case Kind::Not: return !a_->eval(schema, t);
        }
        return false;
    }

    std::string toString() const {
        switch (kind_) {
            case Kind::True: return "TRUE";
            case Kind::Compare: return lhs_.toString() + " " + compOpSymbol(op_) + " " + rhs_.toString();
            case Kind::And: return "(" + a_->toString() + " AND " + b_->toString() + ")";
            case Kind::Or: return "(" + a_->toString() + " OR " + b_->toString() + ")";
            case Kind::Not: return "NOT (" + a_->toString() + ")";
        }
        return "";
    }

private:
    static Condition combine(Kind k, const Condition& a, const Condition& b) {
        Condition c;
        c.kind_ = k;
        c.a_ = std::make_shared<const Condition>(a);
        c.b_ = std::make_shared<const Condition>(b);
        return c;
    }

    Kind kind_ = Kind::True;
    Operand lhs_, rhs_;
    CompOp op_ = CompOp::Eq;
    std::shared_ptr<const Condition> a_, b_;
};

// ---------------------------------------------------------------------------
// Arithmetic expressions for the generalized projection, Section 8.4.1 (p. 259):
// functions over attributes "involving arithmetic operations and constants".
// ---------------------------------------------------------------------------
class Expr {
public:
    enum class Kind { Attribute, Constant, Add, Subtract, Multiply, Divide };

    Expr() = default;
    static Expr attr(std::string name) {
        Expr e;
        e.kind_ = Kind::Attribute;
        e.name_ = std::move(name);
        return e;
    }
    static Expr constant(Value v) {
        Expr e;
        e.kind_ = Kind::Constant;
        e.value_ = std::move(v);
        return e;
    }
    friend Expr operator+(const Expr& a, const Expr& b) { return binary(Kind::Add, a, b); }
    friend Expr operator-(const Expr& a, const Expr& b) { return binary(Kind::Subtract, a, b); }
    friend Expr operator*(const Expr& a, const Expr& b) { return binary(Kind::Multiply, a, b); }
    friend Expr operator/(const Expr& a, const Expr& b) { return binary(Kind::Divide, a, b); }

    // Choice: NULL in, NULL out; integer +,-,* stay integer, everything else
    // (including /) is real. Division by zero throws.
    Value eval(const Relation& schema, const Tuple& t) const {
        switch (kind_) {
            case Kind::Attribute: return t[schema.indexOf(name_)];
            case Kind::Constant: return value_;
            default: break;
        }
        const Value x = a_->eval(schema, t), y = b_->eval(schema, t);
        if (x.isNull() || y.isNull()) return Value();
        if (!x.isNumeric() || !y.isNumeric())
            throw std::invalid_argument("Expr: arithmetic on a non-numeric value");
        const bool ints = x.kind() == Value::Kind::Integer && y.kind() == Value::Kind::Integer;
        switch (kind_) {
            case Kind::Add: return ints ? Value(x.asInteger() + y.asInteger()) : Value(x.asReal() + y.asReal());
            case Kind::Subtract: return ints ? Value(x.asInteger() - y.asInteger()) : Value(x.asReal() - y.asReal());
            case Kind::Multiply: return ints ? Value(x.asInteger() * y.asInteger()) : Value(x.asReal() * y.asReal());
            case Kind::Divide:
                if (y.asReal() == 0.0) throw std::domain_error("Expr: division by zero");
                return Value(x.asReal() / y.asReal());
            default: break;
        }
        return Value();
    }

    // Used as the default column name, e.g. "Salary - Deduction".
    std::string toString() const {
        switch (kind_) {
            case Kind::Attribute: return name_;
            case Kind::Constant: return value_.isString() ? "'" + value_.asString() + "'" : value_.toString();
            case Kind::Add: return side(*a_) + " + " + side(*b_);
            case Kind::Subtract: return side(*a_) + " - " + side(*b_);
            case Kind::Multiply: return side(*a_) + " * " + side(*b_);
            case Kind::Divide: return side(*a_) + " / " + side(*b_);
        }
        return "";
    }

private:
    static Expr binary(Kind k, const Expr& a, const Expr& b) {
        Expr e;
        e.kind_ = k;
        e.a_ = std::make_shared<const Expr>(a);
        e.b_ = std::make_shared<const Expr>(b);
        return e;
    }
    static std::string side(const Expr& e) {
        const bool leaf = e.kind_ == Kind::Attribute || e.kind_ == Kind::Constant;
        return leaf ? e.toString() : "(" + e.toString() + ")";
    }

    Kind kind_ = Kind::Constant;
    std::string name_;
    Value value_;
    std::shared_ptr<const Expr> a_, b_;
};

// ===========================================================================
// 8.1 Unary relational operations
// ===========================================================================

// Section 8.1.1 (p. 241): sigma_<cond>(R). Same attributes as R, |result| <= |R|.
inline Relation select(const Relation& r, const Condition& c) {
    Relation out = r.emptyCopy();
    for (const Tuple& t : r.tuples())
        if (c.eval(r, t)) out.insert(t);
    return out;
}

// Section 8.1.2 (p. 244): pi_<list>(R). Attributes appear in list order and
// duplicates are eliminated because the result is a set.
inline Relation project(const Relation& r, const std::vector<std::string>& attrs) {
    const std::vector<std::size_t> idx = r.indicesOf(attrs);
    Relation out(r.name(), attrs);
    for (const Tuple& t : r.tuples()) out.insert(t.subTuple(idx));
    return out;
}

// Section 8.1.3 (p. 245): rho_S(R), relation name only.
inline Relation renameRelation(const Relation& r, const std::string& newName) {
    Relation out = r;
    out.setName(newName);
    return out;
}

// Section 8.1.3 (p. 245): rho_S(B1, ..., Bn)(R); Ai becomes Bi.
inline Relation rename(const Relation& r, const std::string& newName, const std::vector<std::string>& newAttrs) {
    if (newAttrs.size() != r.degree())
        throw std::invalid_argument("rename: " + std::to_string(newAttrs.size()) +
                                    " names for degree " + std::to_string(r.degree()));
    Relation out(newName, newAttrs);
    for (const Tuple& t : r.tuples()) out.insert(t);
    return out;
}

// Section 8.1.3 (p. 245): rho_(B1, ..., Bn)(R), attributes only.
inline Relation renameAttributes(const Relation& r, const std::vector<std::string>& newAttrs) {
    return rename(r, r.name(), newAttrs);
}

// ===========================================================================
// 8.2 Set operations
// ===========================================================================

// Section 8.2.1 (p. 247): R(A1..An) and S(B1..Bn) are union compatible if they
// have the same degree and dom(Ai) = dom(Bi). Choice: domains are inferred from
// the data; a column holding strings in one operand and numbers in the other
// is incompatible. Throws std::invalid_argument when not compatible.
inline void requireUnionCompatible(const Relation& r, const Relation& s, const std::string& op) {
    if (r.degree() != s.degree())
        throw std::invalid_argument(op + ": " + r.schemaString() + " and " + s.schemaString() +
                                    " are not union compatible (different degree)");
    auto kinds = [](const Relation& x, std::size_t i, bool& num, bool& str) {
        num = str = false;
        for (const Tuple& t : x.tuples()) {
            num = num || t[i].isNumeric();
            str = str || t[i].isString();
        }
    };
    for (std::size_t i = 0; i < r.degree(); ++i) {
        bool rn, rs, sn, ss;
        kinds(r, i, rn, rs);
        kinds(s, i, sn, ss);
        if ((rn && ss) || (rs && sn))
            throw std::invalid_argument(op + ": " + r.schemaString() + " and " + s.schemaString() +
                                        " are not union compatible (dom(" + r.attributes()[i] +
                                        ") != dom(" + s.attributes()[i] + "))");
    }
}

// R U S: tuples in R or S or both, duplicates eliminated. The result has the
// attribute names of the first relation (p. 248).
inline Relation unionWith(const Relation& r, const Relation& s) {
    requireUnionCompatible(r, s, "UNION");
    Relation out = r;
    for (const Tuple& t : s.tuples()) out.insert(t);
    return out;
}

// R n S: tuples in both R and S (p. 247).
inline Relation intersect(const Relation& r, const Relation& s) {
    requireUnionCompatible(r, s, "INTERSECTION");
    Relation out = r.emptyCopy();
    for (const Tuple& t : r.tuples())
        if (s.contains(t)) out.insert(t);
    return out;
}

// R - S: tuples in R but not in S (p. 247).
inline Relation minus(const Relation& r, const Relation& s) {
    requireUnionCompatible(r, s, "MINUS");
    Relation out = r.emptyCopy();
    for (const Tuple& t : r.tuples())
        if (!s.contains(t)) out.insert(t);
    return out;
}

// Attribute list Q(A1..An, B1..Bm) of R x S. Choice for name clashes: an
// attribute name present in both operands is qualified as R.A and S.A with the
// relation names (Section 5.1.3, p. 157); if that still clashes (e.g. a
// relation with itself) the caller must apply RENAME first, so we throw.
inline std::vector<std::string> productAttributes(const Relation& r, const Relation& s) {
    std::vector<std::string> names;
    for (const std::string& a : r.attributes())
        names.push_back(s.hasExactAttribute(a) && !r.name().empty() ? r.name() + "." + a : a);
    for (const std::string& a : s.attributes())
        names.push_back(r.hasExactAttribute(a) && !s.name().empty() ? s.name() + "." + a : a);
    std::set<std::string> seen;
    for (const std::string& n : names)
        if (!seen.insert(n).second)
            throw std::invalid_argument("cartesianProduct: attribute name clash on " + n +
                                        "; apply RENAME first");
    return names;
}

// Section 8.2.2 (p. 249): R x S, degree n + m, |R x S| = nR * nS.
inline Relation cartesianProduct(const Relation& r, const Relation& s) {
    Relation out("", productAttributes(r, s));
    for (const Tuple& tr : r.tuples())
        for (const Tuple& ts : s.tuples()) out.insert(tr.concat(ts));
    return out;
}

// ===========================================================================
// 8.3 Binary operations: JOIN and DIVISION
// ===========================================================================

// Section 8.3.1 (p. 252): R |x|_<join condition> S. Choice: any Condition is
// accepted (the book's form is ANDed Ai theta Bj clauses). Tuples whose join
// attributes are NULL never match.
inline Relation thetaJoin(const Relation& r, const Relation& s, const Condition& c) {
    Relation out("", productAttributes(r, s));
    for (const Tuple& tr : r.tuples())
        for (const Tuple& ts : s.tuples()) {
            Tuple t = tr.concat(ts);
            if (c.eval(out, t)) out.insert(t);
        }
    return out;
}

// Section 8.3.2 (p. 253): EQUIJOIN R |x|_(attrs1),(attrs2) S, only "=".
inline Relation equiJoin(const Relation& r, const Relation& s, const std::vector<std::string>& leftAttrs,
                         const std::vector<std::string>& rightAttrs) {
    if (leftAttrs.size() != rightAttrs.size())
        throw std::invalid_argument("equiJoin: join attribute lists differ in length");
    const std::vector<std::size_t> li = r.indicesOf(leftAttrs), si = s.indicesOf(rightAttrs);
    Relation out("", productAttributes(r, s));
    for (const Tuple& tr : r.tuples())
        for (const Tuple& ts : s.tuples()) {
            bool ok = true;
            for (std::size_t k = 0; k < li.size() && ok; ++k) ok = tr[li[k]].satisfies(CompOp::Eq, ts[si[k]]);
            if (ok) out.insert(tr.concat(ts));
        }
    return out;
}

// Section 8.3.2 (p. 253): NATURAL JOIN R * S. Equates every pair of attributes
// with the same name, ANDs those conditions and keeps one copy of each join
// attribute (R's). With no common attribute it degenerates to R x S (p. 254).
inline Relation naturalJoin(const Relation& r, const Relation& s) {
    std::vector<std::size_t> ri, si;
    for (std::size_t i = 0; i < r.degree(); ++i)
        for (std::size_t j = 0; j < s.degree(); ++j)
            if (r.attributes()[i] == s.attributes()[j]) {
                ri.push_back(i);
                si.push_back(j);
            }
    if (ri.empty()) return cartesianProduct(r, s);
    std::vector<std::string> attrs = r.attributes();
    std::vector<std::size_t> keep;
    for (std::size_t j = 0; j < s.degree(); ++j)
        if (std::find(si.begin(), si.end(), j) == si.end()) {
            keep.push_back(j);
            attrs.push_back(s.attributes()[j]);
        }
    Relation out("", attrs);
    for (const Tuple& tr : r.tuples())
        for (const Tuple& ts : s.tuples()) {
            bool ok = true;
            for (std::size_t k = 0; k < ri.size() && ok; ++k) ok = tr[ri[k]].satisfies(CompOp::Eq, ts[si[k]]);
            if (ok) out.insert(tr.concat(ts.subTuple(keep)));
        }
    return out;
}

// Table 8.1 (p. 258): R1 *_(<join attributes 1>),(<join attributes 2>) R2.
// Implemented as the book suggests: rename R2's join attributes to R1's names
// (p. 253), then natural join. Any other shared name would silently join too,
// so it is rejected.
inline Relation naturalJoin(const Relation& r, const Relation& s, const std::vector<std::string>& leftAttrs,
                            const std::vector<std::string>& rightAttrs) {
    if (leftAttrs.size() != rightAttrs.size())
        throw std::invalid_argument("naturalJoin: join attribute lists differ in length");
    std::vector<std::string> names = s.attributes();
    for (std::size_t k = 0; k < rightAttrs.size(); ++k) names[s.indexOf(rightAttrs[k])] = leftAttrs[k];
    const Relation s2 = renameAttributes(s, names);
    for (const std::string& a : r.attributes())
        if (s2.hasExactAttribute(a) && std::find(leftAttrs.begin(), leftAttrs.end(), a) == leftAttrs.end())
            throw std::invalid_argument("naturalJoin: attribute " + a + " is shared but not a join attribute");
    return naturalJoin(r, s2);
}

// Section 8.3.4 (p. 257): R(Z) / S(X) with X a subset of Z and Y = Z - X. The
// result T(Y) holds t iff for every tS in S there is tR in R with tR[Y] = t and
// tR[X] = tS. Choice: Y must be non-empty (the book does not cover X = Z).
inline Relation divide(const Relation& r, const Relation& s) {
    std::vector<std::string> y;
    for (const std::string& a : r.attributes())
        if (!s.hasExactAttribute(a)) y.push_back(a);
    for (const std::string& a : s.attributes())
        if (!r.hasExactAttribute(a))
            throw std::invalid_argument("divide: attribute " + a + " of S is not in R");
    if (y.empty()) throw std::invalid_argument("divide: Y = Z - X is empty");
    // For each position of R: where its value comes from (Y part or S tuple).
    std::vector<bool> fromY(r.degree());
    std::vector<std::size_t> pos(r.degree());
    for (std::size_t i = 0, k = 0; i < r.degree(); ++i) {
        fromY[i] = !s.hasExactAttribute(r.attributes()[i]);
        pos[i] = fromY[i] ? k++ : s.indexOf(r.attributes()[i]);
    }
    const Relation t1 = project(r, y);
    Relation out = t1.emptyCopy();
    for (const Tuple& ty : t1.tuples()) {
        bool all = true;
        for (const Tuple& ts : s.tuples()) {
            std::vector<Value> z;
            for (std::size_t i = 0; i < r.degree(); ++i) z.push_back(fromY[i] ? ty[pos[i]] : ts[pos[i]]);
            if (!r.contains(Tuple(std::move(z)))) {
                all = false;
                break;
            }
        }
        if (all) out.insert(ty);
    }
    return out;
}

// Section 8.3.4 (p. 257): DIVISION as a sequence of pi, x and -.
//   T1 <- pi_Y(R);  T2 <- pi_Y((S x T1) - R);  T <- T1 - T2
// Choice: S x T1 lists X then Y, so it is projected onto R's attribute order
// before the MINUS (positional union compatibility).
inline Relation divideByDerivation(const Relation& r, const Relation& s) {
    std::vector<std::string> y;
    for (const std::string& a : r.attributes())
        if (!s.hasExactAttribute(a)) y.push_back(a);
    if (y.empty()) throw std::invalid_argument("divideByDerivation: Y = Z - X is empty");
    const Relation t1 = project(r, y);
    const Relation sxT1 = project(cartesianProduct(s, t1), r.attributes());
    const Relation t2 = project(minus(sxT1, r), y);
    return minus(t1, t2);
}

// Section 8.3.3 (p. 255): INTERSECTION from the complete set.
//   R n S == (R U S) - ((R - S) U (S - R))
inline Relation intersectViaCompleteSet(const Relation& r, const Relation& s) {
    return minus(unionWith(r, s), unionWith(minus(r, s), minus(s, r)));
}

// Section 8.3.3 (p. 255): R |x|_<cond> S == sigma_<cond>(R x S).
inline Relation thetaJoinViaCompleteSet(const Relation& r, const Relation& s, const Condition& c) {
    return select(cartesianProduct(r, s), c);
}

// Section 8.3.3 (p. 255): NATURAL JOIN == RENAME, then x, then SELECT, then
// PROJECT. S's join attributes get temporary names "#A" so x does not clash.
inline Relation naturalJoinViaCompleteSet(const Relation& r, const Relation& s) {
    std::vector<std::string> sNames = s.attributes(), keep = r.attributes();
    std::vector<Condition> eqs;
    for (std::string& a : sNames) {
        if (r.hasExactAttribute(a)) {
            eqs.push_back(Condition::attrAttr(a, CompOp::Eq, "#" + a));
            a = "#" + a;
        } else {
            keep.push_back(a);
        }
    }
    if (eqs.empty()) return cartesianProduct(r, s);
    const Relation renamed = rename(s, "", sNames);                              // rho
    const Relation product = cartesianProduct(r, renamed);                       // x
    const Relation matched = select(product, Condition::conjunction(eqs));       // sigma
    return project(matched, keep);                                               // pi
}

// ===========================================================================
// 8.4 Additional relational operations
// ===========================================================================

// Section 8.4.1 (p. 259): generalized projection pi_F1, ..., Fn(R). Each column
// is named after its expression (e.g. "Salary - Deduction"); use RENAME to give
// report names, as in REPORT <- rho_(Ssn, Net_salary, Bonus, Tax)(pi ...).
inline Relation generalizedProject(const Relation& r, const std::vector<Expr>& functions) {
    std::vector<std::string> names;
    for (const Expr& f : functions) names.push_back(f.toString());
    Relation out(r.name(), names);
    for (const Tuple& t : r.tuples()) {
        std::vector<Value> v;
        for (const Expr& f : functions) v.push_back(f.eval(r, t));
        out.insert(Tuple(std::move(v)));
    }
    return out;
}

// Section 8.4.2 (p. 260): the allowed aggregate functions.
enum class AggFunc { Count, Sum, Average, Minimum, Maximum };

inline std::string aggFuncName(AggFunc f) {
    switch (f) {
        case AggFunc::Count: return "Count";
        case AggFunc::Sum: return "Sum";
        case AggFunc::Average: return "Average";
        case AggFunc::Minimum: return "Minimum";
        case AggFunc::Maximum: return "Maximum";
    }
    return "";
}

// One (<function> <attribute>) pair of the function list. If no result name is
// given it is <function>_<attribute>, e.g. Count_ssn, Average_salary (p. 261).
class AggSpec {
public:
    AggSpec(AggFunc f, std::string attribute, std::string resultName = std::string())
        : func(f), attr(std::move(attribute)), name(std::move(resultName)) {
        if (name.empty()) {
            std::string lower = attr;
            for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            name = aggFuncName(func) + "_" + lower;
        }
    }
    AggFunc func;
    std::string attr;
    std::string name;
};

// Section 8.4.2 (pp. 260-261): <grouping attributes> F <function list> (R).
// One result tuple per group of equal grouping values; with no grouping
// attributes the whole relation is one group and the result has one tuple.
// Duplicates are NOT eliminated before aggregating, and NULLs are ignored.
// Choices: COUNT of no values is 0, other functions of no values are NULL;
// SUM of integers is an integer, AVERAGE is always real.
inline Relation aggregate(const Relation& r, const std::vector<std::string>& grouping,
                          const std::vector<AggSpec>& functions) {
    const std::vector<std::size_t> gi = r.indicesOf(grouping);
    std::vector<std::size_t> fi;
    std::vector<std::string> names = grouping;
    for (const AggSpec& f : functions) {
        fi.push_back(r.indexOf(f.attr));
        names.push_back(f.name);
    }
    std::map<Tuple, std::vector<const Tuple*>> groups;
    if (grouping.empty()) groups[Tuple()];  // one (possibly empty) group
    for (const Tuple& t : r.tuples()) groups[t.subTuple(gi)].push_back(&t);

    Relation out("", names);
    for (const auto& g : groups) {
        std::vector<Value> row = g.first.values();
        for (std::size_t k = 0; k < functions.size(); ++k) {
            std::vector<Value> vals;
            for (const Tuple* t : g.second)
                if (!(*t)[fi[k]].isNull()) vals.push_back((*t)[fi[k]]);
            const AggFunc fn = functions[k].func;
            if (fn == AggFunc::Count) {
                row.push_back(Value(static_cast<long long>(vals.size())));
                continue;
            }
            if (vals.empty()) {
                row.push_back(Value());
                continue;
            }
            if (fn == AggFunc::Minimum || fn == AggFunc::Maximum) {
                Value best = vals.front();
                for (const Value& v : vals)
                    if (fn == AggFunc::Minimum ? v < best : best < v) best = v;
                row.push_back(best);
                continue;
            }
            bool allInts = true;
            long long isum = 0;
            double dsum = 0.0;
            for (const Value& v : vals) {
                if (!v.isNumeric()) throw std::invalid_argument("aggregate: SUM/AVERAGE of non-numeric " + functions[k].attr);
                allInts = allInts && v.kind() == Value::Kind::Integer;
                if (v.kind() == Value::Kind::Integer) isum += v.asInteger();
                dsum += v.asReal();
            }
            if (fn == AggFunc::Sum)
                row.push_back(allInts ? Value(isum) : Value(dsum));
            else
                row.push_back(Value(dsum / static_cast<double>(vals.size())));
        }
        out.insert(Tuple(std::move(row)));
    }
    return out;
}

// Section 8.4.3 (p. 262): recursive closure computed level by level, the way the
// book builds RESULT1, RESULT2, ... for the supervisees of 'James Borg':
//   RESULTi(Ssn) <- pi_Ssn1(SUPERVISION |x|_Ssn2=Ssn RESULTi-1),
// repeated (the "looping mechanism") until a level adds nothing new, and the
// levels are unioned. `binary` is (child, parent), `seed` has one attribute;
// the result holds every child reachable at level >= 1 and uses seed's name.
inline Relation recursiveClosure(const Relation& binary, const Relation& seed) {
    if (binary.degree() != 2 || seed.degree() != 1)
        throw std::invalid_argument("recursiveClosure: needs a binary relation and a unary seed");
    const Relation edges = rename(binary, "E", {"#child", "#parent"});
    Relation level = rename(seed, "L", {"#node"});
    Relation result("L", {"#node"});
    for (;;) {
        Relation next = rename(project(thetaJoin(edges, level, Condition::attrAttr("#parent", CompOp::Eq, "#node")),
                                       {"#child"}),
                               "L", {"#node"});
        next = minus(next, result);  // only nodes not reached before (also stops on cycles)
        if (next.empty()) break;
        result = unionWith(result, next);
        level = next;
    }
    return rename(result, seed.name(), seed.attributes());
}

// Section 8.4.3 (p. 262): transitive closure of a binary relation R(A, B): all
// pairs (a, c) connected by a chain a -> b -> ... -> c, computed to a fixpoint.
// Choice: tuples with NULL in either column are not edges (a NULL Super_ssn
// means "no supervisor"), so they are dropped from the result.
inline Relation transitiveClosure(const Relation& r) {
    if (r.degree() != 2) throw std::invalid_argument("transitiveClosure: needs a binary relation");
    Relation closure = r.emptyCopy();
    for (const Tuple& t : r.tuples())
        if (!t[0].isNull() && !t[1].isNull()) closure.insert(t);
    const Relation edges = closure;
    for (bool grew = true; grew;) {
        grew = false;
        std::vector<Tuple> add;
        for (const Tuple& p : closure.tuples())
            for (const Tuple& e : edges.tuples())
                if (p[1] == e[0]) add.push_back(Tuple{p[0], e[1]});
        for (const Tuple& t : add) grew = closure.insert(t) || grew;
    }
    return closure;
}

// Section 8.4.4 (pp. 263-264): OUTER JOINs keep unmatched tuples of the left
// (R), right (S) or both relations, padding the other side with NULL.
inline Relation outerJoin(const Relation& r, const Relation& s, const Condition& c, bool keepLeft, bool keepRight) {
    Relation out("", productAttributes(r, s));
    const Tuple nullsR(std::vector<Value>(r.degree())), nullsS(std::vector<Value>(s.degree()));
    std::set<Tuple> matchedS;
    for (const Tuple& tr : r.tuples()) {
        bool matched = false;
        for (const Tuple& ts : s.tuples()) {
            Tuple t = tr.concat(ts);
            if (c.eval(out, t)) {
                out.insert(t);
                matched = true;
                matchedS.insert(ts);
            }
        }
        if (keepLeft && !matched) out.insert(tr.concat(nullsS));
    }
    if (keepRight)
        for (const Tuple& ts : s.tuples())
            if (!matchedS.count(ts)) out.insert(nullsR.concat(ts));
    return out;
}
inline Relation leftOuterJoin(const Relation& r, const Relation& s, const Condition& c) {
    return outerJoin(r, s, c, true, false);
}
inline Relation rightOuterJoin(const Relation& r, const Relation& s, const Condition& c) {
    return outerJoin(r, s, c, false, true);
}
inline Relation fullOuterJoin(const Relation& r, const Relation& s, const Condition& c) {
    return outerJoin(r, s, c, true, true);
}

// Section 8.4.5 (pp. 264-265): OUTER UNION of partially compatible R(X, Y) and
// S(X, Z) into T(X, Y, Z). X = the attributes with the same name in both (in
// R's order). t1 and t2 match if t1[X] = t2[X] and are combined into one
// tuple; unmatched tuples are padded with NULL. Choice: X must be non-empty and
// its columns union compatible; NULLs in X never match (as in a join).
inline Relation outerUnion(const Relation& r, const Relation& s) {
    std::vector<std::string> x, y, z;
    for (const std::string& a : r.attributes()) (s.hasExactAttribute(a) ? x : y).push_back(a);
    for (const std::string& a : s.attributes())
        if (!r.hasExactAttribute(a)) z.push_back(a);
    if (x.empty()) throw std::invalid_argument("outerUnion: no common attributes");
    const Relation rx = project(r, x), sx = project(s, x);
    requireUnionCompatible(rx, sx, "OUTER UNION");
    const std::vector<std::size_t> rxi = r.indicesOf(x), ryi = r.indicesOf(y);
    const std::vector<std::size_t> sxi = s.indicesOf(x), szi = s.indicesOf(z);
    std::vector<std::string> attrs = x;
    attrs.insert(attrs.end(), y.begin(), y.end());
    attrs.insert(attrs.end(), z.begin(), z.end());
    Relation out("", attrs);
    const Tuple nullY(std::vector<Value>(y.size())), nullZ(std::vector<Value>(z.size()));
    auto match = [&](const Tuple& t1, const Tuple& t2) {
        for (std::size_t k = 0; k < x.size(); ++k)
            if (!t1[rxi[k]].satisfies(CompOp::Eq, t2[sxi[k]])) return false;
        return true;
    };
    std::set<Tuple> matchedS;
    for (const Tuple& t1 : r.tuples()) {
        bool matched = false;
        for (const Tuple& t2 : s.tuples())
            if (match(t1, t2)) {
                out.insert(t1.subTuple(rxi).concat(t1.subTuple(ryi)).concat(t2.subTuple(szi)));
                matched = true;
                matchedS.insert(t2);
            }
        if (!matched) out.insert(t1.subTuple(rxi).concat(t1.subTuple(ryi)).concat(nullZ));
    }
    for (const Tuple& t2 : s.tuples())
        if (!matchedS.count(t2)) out.insert(t2.subTuple(sxi).concat(nullY).concat(t2.subTuple(szi)));
    return out;
}

// ---------------------------------------------------------------------------
// Database: named relations, and the assignment operation of Section 8.1.3
// (p. 245) for writing a query as a sequence of named steps:
//   RESULT <- E          db.assign("RESULT", E)
//   R(B1..Bn) <- E       db.assign("R", {"B1", ..., "Bn"}, E)
// ---------------------------------------------------------------------------
class Database {
public:
    void add(const Relation& r) {
        if (r.name().empty()) throw std::invalid_argument("Database::add: relation needs a name");
        rels_[r.name()] = r;
    }
    bool has(const std::string& name) const { return rels_.count(name) != 0; }
    const Relation& get(const std::string& name) const {
        auto it = rels_.find(name);
        if (it == rels_.end()) throw std::out_of_range("Database: no relation " + name);
        return it->second;
    }
    const Relation& assign(const std::string& name, const Relation& value) {
        rels_[name] = renameRelation(value, name);
        return rels_.at(name);
    }
    const Relation& assign(const std::string& name, const std::vector<std::string>& attrs, const Relation& value) {
        rels_[name] = rename(value, name, attrs);
        return rels_.at(name);
    }
    std::vector<std::string> names() const {
        std::vector<std::string> n;
        for (const auto& kv : rels_) n.push_back(kv.first);
        return n;
    }

private:
    std::map<std::string, Relation> rels_;
};

// ===========================================================================
// 8.6 Tuple relational calculus
// ===========================================================================

// A term in an atom: t.A (tuple variable and attribute) or a constant c (p. 270).
class TrcTerm {
public:
    TrcTerm() = default;
    static TrcTerm attr(std::string var, std::string attribute) {
        TrcTerm t;
        t.isAttr_ = true;
        t.var_ = std::move(var);
        t.attr_ = std::move(attribute);
        return t;
    }
    static TrcTerm constant(Value v) {
        TrcTerm t;
        t.value_ = std::move(v);
        return t;
    }
    bool isAttribute() const { return isAttr_; }
    const std::string& var() const { return var_; }
    const std::string& attribute() const { return attr_; }
    const Value& value() const { return value_; }
    std::string toString() const {
        if (isAttr_) return var_ + "." + attr_;
        return value_.isString() ? "'" + value_.asString() + "'" : value_.toString();
    }

private:
    bool isAttr_ = false;
    std::string var_, attr_;
    Value value_;
};

class TupleCalculus;

// Formulas (well-formed formulas) of Sections 8.6.2-8.6.3 (pp. 270-271):
// atoms R(t), t.A op s.B, t.A op c, combined by Rule 2 (AND, OR, NOT) and
// Rules 3-4 ((exists t)(F), (forall t)(F)).
class Formula {
public:
    enum class Kind { Range, Compare, And, Or, Not, Exists, ForAll };

    static Formula range(std::string relation, std::string var) {  // R(t)
        Formula f;
        f.kind_ = Kind::Range;
        f.rel_ = std::move(relation);
        f.var_ = std::move(var);
        return f;
    }
    static Formula compare(TrcTerm l, CompOp op, TrcTerm r) {
        Formula f;
        f.kind_ = Kind::Compare;
        f.lhs_ = std::move(l);
        f.op_ = op;
        f.rhs_ = std::move(r);
        return f;
    }
    static Formula attrConst(std::string var, std::string attr, CompOp op, Value c) {  // t.A op c
        return compare(TrcTerm::attr(std::move(var), std::move(attr)), op, TrcTerm::constant(std::move(c)));
    }
    static Formula attrAttr(std::string v1, std::string a1, CompOp op, std::string v2, std::string a2) {
        return compare(TrcTerm::attr(std::move(v1), std::move(a1)), op, TrcTerm::attr(std::move(v2), std::move(a2)));
    }
    static Formula exists(std::string var, const Formula& body) { return quantified(Kind::Exists, std::move(var), body); }
    static Formula forAll(std::string var, const Formula& body) { return quantified(Kind::ForAll, std::move(var), body); }

    friend Formula operator&&(const Formula& a, const Formula& b) { return binary(Kind::And, a, b); }
    friend Formula operator||(const Formula& a, const Formula& b) { return binary(Kind::Or, a, b); }
    friend Formula operator!(const Formula& a) {
        Formula f;
        f.kind_ = Kind::Not;
        f.a_ = std::make_shared<const Formula>(a);
        return f;
    }

    Kind kind() const { return kind_; }

    // Section 8.6.3 (p. 271): occurrences in atoms are free; connectives keep
    // free occurrences; (exists t)/(forall t) bind every free occurrence of t.
    std::set<std::string> freeVariables() const {
        std::set<std::string> out;
        switch (kind_) {
            case Kind::Range: out.insert(var_); break;
            case Kind::Compare:
                if (lhs_.isAttribute()) out.insert(lhs_.var());
                if (rhs_.isAttribute()) out.insert(rhs_.var());
                break;
            case Kind::And:
            case Kind::Or: {
                out = a_->freeVariables();
                const std::set<std::string> b = b_->freeVariables();
                out.insert(b.begin(), b.end());
                break;
            }
            case Kind::Not: out = a_->freeVariables(); break;
            case Kind::Exists:
            case Kind::ForAll:
                out = a_->freeVariables();
                out.erase(var_);
                break;
        }
        return out;
    }

    // Names of all relations used in range atoms R(t).
    void collectRelations(std::set<std::string>& out) const {
        if (kind_ == Kind::Range) out.insert(rel_);
        if (a_) a_->collectRelations(out);
        if (b_) b_->collectRelations(out);
    }

    // Section 8.6.6 (p. 274): rewrite every (forall x)(P) as NOT (exists x)(NOT P).
    Formula withoutUniversal() const {
        switch (kind_) {
            case Kind::Range:
            case Kind::Compare: return *this;
            case Kind::And: return a_->withoutUniversal() && b_->withoutUniversal();
            case Kind::Or: return a_->withoutUniversal() || b_->withoutUniversal();
            case Kind::Not: return !a_->withoutUniversal();
            case Kind::Exists: return exists(var_, a_->withoutUniversal());
            case Kind::ForAll: return !exists(var_, !a_->withoutUniversal());
        }
        return *this;
    }

    std::string toString() const {
        switch (kind_) {
            case Kind::Range: return rel_ + "(" + var_ + ")";
            case Kind::Compare: return lhs_.toString() + " " + compOpSymbol(op_) + " " + rhs_.toString();
            case Kind::And: return "(" + a_->toString() + " AND " + b_->toString() + ")";
            case Kind::Or: return "(" + a_->toString() + " OR " + b_->toString() + ")";
            case Kind::Not: return "NOT (" + a_->toString() + ")";
            case Kind::Exists: return "(EXISTS " + var_ + ")(" + a_->toString() + ")";
            case Kind::ForAll: return "(FORALL " + var_ + ")(" + a_->toString() + ")";
        }
        return "";
    }

private:
    friend class TupleCalculus;
    Formula() = default;

    static Formula binary(Kind k, const Formula& a, const Formula& b) {
        Formula f;
        f.kind_ = k;
        f.a_ = std::make_shared<const Formula>(a);
        f.b_ = std::make_shared<const Formula>(b);
        return f;
    }
    static Formula quantified(Kind k, std::string var, const Formula& body) {
        Formula f;
        f.kind_ = k;
        f.var_ = std::move(var);
        f.a_ = std::make_shared<const Formula>(body);
        return f;
    }

    Kind kind_ = Kind::Range;
    std::string rel_, var_;
    TrcTerm lhs_, rhs_;
    CompOp op_ = CompOp::Eq;
    std::shared_ptr<const Formula> a_, b_;
};

// A requested attribute t.A left of the bar; an empty attribute means the
// whole tuple t, as in {t | EMPLOYEE(t) AND ...} (p. 269).
class TrcTarget {
public:
    TrcTarget(std::string variable, std::string attribute = std::string())
        : var(std::move(variable)), attr(std::move(attribute)) {}
    std::string var;
    std::string attr;
};

// Evaluator for safe tuple relational calculus expressions
//   {t1.Aj, ..., tn.Am | COND(t1, ..., tn, tn+1, ..., tn+m)}   (p. 270)
// over the relations of a Database.
// Choices:
//   - Quantified variables range over "the universe" (Rules 3-4, p. 271),
//     taken to be every tuple of every relation named in the expression,
//     i.e. the tuples behind the expression's domain (Section 8.6.8, p. 276).
//     So (forall x) really needs the NOT(R(x)) OR ... guard of Section 8.6.7.
//   - An atom t.A op ... where t's tuple has no attribute A is FALSE.
//   - Safety (p. 276): every variable left of the bar must be restricted by a
//     top-level conjunct R(t); free variables must all appear left of the bar
//     (p. 272). Otherwise evaluate throws std::invalid_argument.
class TupleCalculus {
public:
    explicit TupleCalculus(const Database& db) : db_(db) {}

    Relation evaluate(const std::vector<TrcTarget>& targets, const Formula& cond) const {
        std::vector<std::string> vars;
        for (const TrcTarget& t : targets)
            if (std::find(vars.begin(), vars.end(), t.var) == vars.end()) vars.push_back(t.var);
        for (const std::string& v : cond.freeVariables())
            if (std::find(vars.begin(), vars.end(), v) == vars.end())
                throw std::invalid_argument("TRC: free variable " + v + " does not appear left of the bar");
        std::vector<const Relation*> ranges;
        for (const std::string& v : vars) {
            const std::string rel = rangeOf(cond, v);
            if (rel.empty())
                throw std::invalid_argument("TRC: unsafe expression, no range relation R(" + v + ")");
            ranges.push_back(&db_.get(rel));
        }
        // Result attributes; duplicate names are qualified with the variable.
        std::vector<std::pair<std::size_t, std::size_t>> cols;  // (variable #, attribute index)
        std::vector<std::pair<std::string, std::string>> labels;
        for (const TrcTarget& t : targets) {
            const std::size_t vi = static_cast<std::size_t>(std::find(vars.begin(), vars.end(), t.var) - vars.begin());
            const Relation& rr = *ranges[vi];
            if (t.attr.empty()) {
                for (std::size_t i = 0; i < rr.degree(); ++i) {
                    cols.emplace_back(vi, i);
                    labels.emplace_back(t.var, rr.attributes()[i]);
                }
            } else {
                cols.emplace_back(vi, rr.indexOf(t.attr));
                labels.emplace_back(t.var, t.attr);
            }
        }
        std::vector<std::string> names;
        for (const auto& l : labels) {
            std::size_t same = 0;
            for (const auto& m : labels) same += (m.second == l.second) ? 1u : 0u;
            names.push_back(same > 1 ? l.first + "." + l.second : l.second);
        }
        Relation out("", names);
        const std::vector<Binding> u = universe(cond);
        Env env;
        std::vector<const Tuple*> chosen(vars.size(), nullptr);
        enumerate(0, vars, ranges, chosen, env, cond, u, cols, out);
        return out;
    }

    // Truth value of a closed formula (no free variables).
    bool holds(const Formula& f) const {
        if (!f.freeVariables().empty()) throw std::invalid_argument("TRC: formula has free variables");
        Env env;
        return truth(f, env, universe(f));
    }

    // Range relation of v given by a top-level conjunct R(v), or "".
    static std::string rangeOf(const Formula& f, const std::string& v) {
        if (f.kind_ == Formula::Kind::Range && f.var_ == v) return f.rel_;
        if (f.kind_ == Formula::Kind::And) {
            const std::string a = rangeOf(*f.a_, v);
            return a.empty() ? rangeOf(*f.b_, v) : a;
        }
        return "";
    }

private:
    struct Binding {
        const Relation* rel;
        const Tuple* tuple;
    };
    using Env = std::map<std::string, Binding>;

    std::vector<Binding> universe(const Formula& f) const {
        std::set<std::string> rels;
        f.collectRelations(rels);
        std::vector<Binding> u;
        for (const std::string& n : rels) {
            const Relation& r = db_.get(n);
            for (const Tuple& t : r.tuples()) u.push_back(Binding{&r, &t});
        }
        return u;
    }

    void enumerate(std::size_t k, const std::vector<std::string>& vars, const std::vector<const Relation*>& ranges,
                   std::vector<const Tuple*>& chosen, Env& env, const Formula& cond, const std::vector<Binding>& u,
                   const std::vector<std::pair<std::size_t, std::size_t>>& cols, Relation& out) const {
        if (k == vars.size()) {
            if (!truth(cond, env, u)) return;
            std::vector<Value> row;
            for (const auto& c : cols) row.push_back((*chosen[c.first])[c.second]);
            out.insert(Tuple(std::move(row)));
            return;
        }
        for (const Tuple& t : ranges[k]->tuples()) {
            env[vars[k]] = Binding{ranges[k], &t};
            chosen[k] = &t;
            enumerate(k + 1, vars, ranges, chosen, env, cond, u, cols, out);
        }
        env.erase(vars[k]);
    }

    // Value of a term, or nullptr when the bound tuple lacks the attribute.
    static const Value* termValue(const TrcTerm& term, const Env& env) {
        if (!term.isAttribute()) return &term.value();
        auto it = env.find(term.var());
        if (it == env.end()) throw std::logic_error("TRC: unbound variable " + term.var());
        const std::size_t i = it->second.rel->find(term.attribute());
        if (i == Relation::npos) return nullptr;
        return &(*it->second.tuple)[i];
    }

    bool truth(const Formula& f, Env& env, const std::vector<Binding>& u) const {
        using K = Formula::Kind;
        switch (f.kind_) {
            case K::Range: {  // R(t) is TRUE iff t is a tuple of R (p. 270)
                auto it = env.find(f.var_);
                if (it == env.end()) throw std::logic_error("TRC: unbound variable " + f.var_);
                return it->second.rel->name() == f.rel_;
            }
            case K::Compare: {
                const Value* l = termValue(f.lhs_, env);
                const Value* r = termValue(f.rhs_, env);
                return l && r && l->satisfies(f.op_, *r);
            }
            case K::And: return truth(*f.a_, env, u) && truth(*f.b_, env, u);
            case K::Or: return truth(*f.a_, env, u) || truth(*f.b_, env, u);
            case K::Not: return !truth(*f.a_, env, u);
            case K::Exists:
            case K::ForAll: {
                // Rule 3: TRUE if F holds for at least one tuple assigned to t.
                // Rule 4: TRUE if F holds for every tuple of the universe.
                const bool isExists = f.kind_ == K::Exists;
                auto saved = env.find(f.var_);
                const bool hadOld = saved != env.end();
                const Binding old = hadOld ? saved->second : Binding{nullptr, nullptr};
                bool result = !isExists;
                for (const Binding& b : u) {
                    env[f.var_] = b;
                    if (truth(*f.a_, env, u) == isExists) {
                        result = isExists;
                        break;
                    }
                }
                if (hadOld)
                    env[f.var_] = old;
                else
                    env.erase(f.var_);
                return result;
            }
        }
        return false;
    }

    const Database& db_;
};

}  // namespace ra
}  // namespace dbbook
