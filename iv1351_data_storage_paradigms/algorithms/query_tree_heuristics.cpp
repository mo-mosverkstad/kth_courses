// ============================================================================
// query_tree_heuristics.cpp
//
// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 19 - Query Optimization, Sections 19.1 and 19.2 (printed pages 692-702):
// the heuristic half of query optimization (query trees and algebraic rewriting).
// The cost-based half (Sections 19.3+) lives in cost_based_optimizer.cpp.
//
// Include-only module (no header). Implemented items (book label -> where):
//
//   19.1.1 Query tree notation: leaves = input relations, internal nodes =
//          relational algebra operations (pp. 692-694) ......... QueryNode
//          SELECT / JOIN conditions as conjunctions of simple comparisons
//          ..................................................... Condition
//   19.1.2 Canonical (initial) query tree of a SELECT-FROM-WHERE block:
//          CARTESIAN PRODUCT of the FROM relations, then the WHERE condition,
//          then the projection on the SELECT list (pp. 694-695)
//          ..................................... HeuristicOptimizer::canonicalQueryTree
//   General transformation rules (pp. 698-699):
//     Rule 1  Cascade of sigma (p. 698) ............ HeuristicOptimizer::rule1_cascadeOfSelect
//     Rule 2  Commutativity of sigma (p. 698) ...... HeuristicOptimizer::rule2_commuteSelect
//     Rule 3  Cascade of pi (p. 698) ............... HeuristicOptimizer::rule3_cascadeOfProject
//     Rule 4  Commuting sigma with pi (p. 698) ..... HeuristicOptimizer::rule4_commuteSelectWithProject
//     Rule 5  Commutativity of join and x (p. 698)  HeuristicOptimizer::rule5_commuteJoin
//     Rule 6  Commuting sigma with join or x (p. 698)
//             .................................... HeuristicOptimizer::rule6_commuteSelectWithJoin
//     Rule 7  Commuting pi with join or x (pp. 698-699)
//             .................................... HeuristicOptimizer::rule7_commuteProjectWithJoin
//     Rule 9  Associativity of join and x (p. 699) HeuristicOptimizer::rule9_associateJoin
//     Rule 12 Converting a (sigma, x) sequence into a join (p. 699)
//             .................................... HeuristicOptimizer::rule12_convertSelectProductToJoin
//   Outline of a Heuristic Algebraic Optimization Algorithm (pp. 700-701):
//     Step 1 break up conjunctive SELECTs (Rule 1) ... step1_breakUpConjunctiveSelections
//     Step 2 move each SELECT down (Rules 2, 4, 6) ... step2_moveSelectionsDown
//     Step 3 rearrange leaf nodes, most restrictive SELECT first, avoid
//            CARTESIAN PRODUCTs (Rules 5, 9) ........ step3_rearrangeLeafNodes
//     Step 4 combine x and following SELECT into JOIN (Rule 12)
//            ......................................... step4_combineProductsIntoJoins
//     Step 5 move PROJECT lists down, creating new PROJECTs (Rules 3, 4, 7)
//            ......................................... step5_moveProjectionsDown
//     Step 6 identify subtrees executable by a single algorithm (p. 701)
//            ......................................... step6_identifySingleAlgorithmSubtrees
//     All steps 1-5 in order ......................... HeuristicOptimizer::optimize
//   Figure 19.2 (pp. 695-697) is reproduced by the test.
//   19.2.1 Materialized vs pipelined evaluation (pp. 701-702), Figure 19.3
//          ............ QueryNode::evaluation, Evaluator::isLeftDeep, Evaluator::pipelinedEdges
//   Tiny in-memory evaluator (set semantics) used to show that rewrites
//   preserve the query result ......................... Evaluator
//
// Conventions chosen where the book leaves details open:
//   * Every attribute is qualified "Alias.Attr" (e.g. "E.Lname"); the alias of a
//     leaf is its tuple variable, or the relation name if no alias is given.
//     Which subtree an attribute belongs to is decided by its alias.
//   * Conditions are conjunctions only (no OR / NOT), so De Morgan's laws (p. 699)
//     are not needed.
//   * The evaluator uses set semantics (PROJECT removes duplicates), as in the
//     formal relational algebra of Chapter 8.
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace dbbook {
namespace qtree {

// A constant or a stored attribute value: integer or string. Dates are ISO strings
// ('1957-12-31'), so string order equals date order.
using Value = std::variant<long long, std::string>;

inline std::string valueToString(const Value& v) {
    if (std::holds_alternative<long long>(v)) return std::to_string(std::get<long long>(v));
    return "'" + std::get<std::string>(v) + "'";
}

// "E.Lname" -> "E". Unqualified attributes have the empty alias.
inline std::string aliasOf(const std::string& attribute) {
    const std::size_t dot = attribute.find('.');
    return dot == std::string::npos ? std::string() : attribute.substr(0, dot);
}

inline bool isSubset(const std::set<std::string>& a, const std::set<std::string>& b) {
    return std::includes(b.begin(), b.end(), a.begin(), a.end());
}

// ----------------------------------------------------------------------------
// Condition: a conjunction c1 AND c2 AND ... AND cn of simple comparisons
// "attr op attr" or "attr op constant" (selection and join conditions, p. 694).
// ----------------------------------------------------------------------------
class Condition {
public:
    struct Operand {
        bool isAttribute = true;
        std::string attribute;  // used when isAttribute
        Value constant;         // used otherwise

        static Operand attr(std::string a) {
            Operand o;
            o.isAttribute = true;
            o.attribute = std::move(a);
            return o;
        }
        static Operand value(Value v) {
            Operand o;
            o.isAttribute = false;
            o.constant = std::move(v);
            return o;
        }
        std::string toString() const { return isAttribute ? attribute : valueToString(constant); }
    };

    struct Comparison {
        Operand left;
        std::string op;  // one of = <> < <= > >=
        Operand right;
        std::string toString() const { return left.toString() + op + right.toString(); }
    };

    Condition() = default;
    explicit Condition(std::vector<Comparison> conjuncts) : conjuncts_(std::move(conjuncts)) {}

    // Parses "P.Pname='Aquarius' AND P.Pnumber=W.Pno AND E.Bdate>'1957-12-31'".
    // Simplest option: conjuncts are split on the literal " AND " (string constants
    // must not contain it); 'text' is a string constant, an optionally signed digit
    // sequence is an integer, anything else is an attribute.
    static Condition parse(const std::string& text) {
        std::vector<Comparison> out;
        std::size_t start = 0;
        while (start <= text.size()) {
            std::size_t pos = text.find(" AND ", start);
            const std::string piece =
                text.substr(start, pos == std::string::npos ? std::string::npos : pos - start);
            const std::string t = trim(piece);
            if (!t.empty()) out.push_back(parseComparison(t));
            if (pos == std::string::npos) break;
            start = pos + 5;
        }
        return Condition(std::move(out));
    }

    const std::vector<Comparison>& conjuncts() const { return conjuncts_; }
    bool empty() const { return conjuncts_.empty(); }
    std::size_t size() const { return conjuncts_.size(); }

    // The i-th conjunct as a condition of its own.
    Condition conjunct(std::size_t i) const { return Condition({conjuncts_.at(i)}); }

    // c AND other
    Condition conjoin(const Condition& other) const {
        std::vector<Comparison> all = conjuncts_;
        all.insert(all.end(), other.conjuncts_.begin(), other.conjuncts_.end());
        return Condition(std::move(all));
    }

    // Attributes in order of first appearance.
    std::vector<std::string> attributes() const {
        std::vector<std::string> out;
        auto add = [&out](const Operand& o) {
            if (o.isAttribute && std::find(out.begin(), out.end(), o.attribute) == out.end())
                out.push_back(o.attribute);
        };
        for (const Comparison& c : conjuncts_) {
            add(c.left);
            add(c.right);
        }
        return out;
    }

    std::set<std::string> attributeSet() const {
        const std::vector<std::string> a = attributes();
        return std::set<std::string>(a.begin(), a.end());
    }

    std::set<std::string> aliases() const {
        std::set<std::string> out;
        for (const std::string& a : attributes()) out.insert(aliasOf(a));
        return out;
    }

    // "It represents a join condition" (p. 700): every comparison is attr op attr
    // with one attribute from each side.
    bool isJoinConditionBetween(const std::set<std::string>& leftAliases,
                                const std::set<std::string>& rightAliases) const {
        if (conjuncts_.empty()) return false;
        for (const Comparison& c : conjuncts_) {
            if (!c.left.isAttribute || !c.right.isAttribute) return false;
            const std::string a = aliasOf(c.left.attribute), b = aliasOf(c.right.attribute);
            const bool lr = leftAliases.count(a) && rightAliases.count(b);
            const bool rl = rightAliases.count(a) && leftAliases.count(b);
            if (!lr && !rl) return false;
        }
        return true;
    }

    std::string toString() const {
        std::string s;
        for (std::size_t i = 0; i < conjuncts_.size(); ++i) {
            if (i) s += " AND ";
            s += conjuncts_[i].toString();
        }
        return s;
    }

    // Comparison of two values. Simplest option for mixed types (integer vs
    // string): they are never equal and never ordered, so only <> is true.
    static bool compare(const Value& a, const std::string& op, const Value& b) {
        if (a.index() != b.index()) return op == "<>";
        if (op == "=") return a == b;
        if (op == "<>") return a != b;
        if (op == "<") return a < b;
        if (op == "<=") return a <= b;
        if (op == ">") return a > b;
        if (op == ">=") return a >= b;
        throw std::invalid_argument("unknown comparison operator " + op);
    }

private:
    std::vector<Comparison> conjuncts_;

    static std::string trim(const std::string& s) {
        const std::size_t b = s.find_first_not_of(" \t\n");
        if (b == std::string::npos) return "";
        const std::size_t e = s.find_last_not_of(" \t\n");
        return s.substr(b, e - b + 1);
    }

    static Operand parseOperand(const std::string& raw) {
        const std::string t = trim(raw);
        if (t.empty()) throw std::invalid_argument("empty operand in condition");
        if (t.front() == '\'') {
            if (t.size() < 2 || t.back() != '\'') throw std::invalid_argument("bad string constant " + t);
            return Operand::value(Value(t.substr(1, t.size() - 2)));
        }
        const std::size_t digitsFrom = (t.front() == '-' && t.size() > 1) ? 1 : 0;
        if (t.find_first_not_of("0123456789", digitsFrom) == std::string::npos)
            return Operand::value(Value(std::stoll(t)));
        return Operand::attr(t);
    }

    static Comparison parseComparison(const std::string& t) {
        bool inQuote = false;
        for (std::size_t i = 0; i < t.size(); ++i) {
            const char ch = t[i];
            if (ch == '\'') inQuote = !inQuote;
            if (inQuote || (ch != '<' && ch != '>' && ch != '=')) continue;
            std::string op(1, ch);
            if (i + 1 < t.size()) {
                const char nx = t[i + 1];
                if ((ch == '<' && (nx == '=' || nx == '>')) || (ch == '>' && nx == '=')) op += nx;
            }
            Comparison c;
            c.left = parseOperand(t.substr(0, i));
            c.op = op;
            c.right = parseOperand(t.substr(i + op.size()));
            return c;
        }
        throw std::invalid_argument("no comparison operator in '" + t + "'");
    }
};

// ----------------------------------------------------------------------------
// QueryNode: a node of a query tree (Section 19.1.1, p. 692). Leaf = base
// relation with alias; internal = SELECT, PROJECT, CARTESIAN PRODUCT or JOIN.
// Unary nodes keep their single child in `left`.
// ----------------------------------------------------------------------------
class QueryNode;
using QueryNodePtr = std::shared_ptr<QueryNode>;

class QueryNode {
public:
    enum class Kind { Relation, Select, Project, CartesianProduct, Join };
    // Section 19.2.1 (pp. 701-702): how the result of this operation is passed to
    // its parent: stored as a temporary relation, or forwarded tuple by tuple.
    // Pipelined is the default because "in general a pipelined evaluation is
    // preferred whenever feasible" (p. 701).
    enum class Evaluation { Pipelined, Materialized };

    Kind kind = Kind::Relation;
    std::string relationName;               // Relation
    std::string alias;                      // Relation (tuple variable)
    Condition condition;                    // Select, Join
    std::vector<std::string> attributeList; // Project
    QueryNodePtr left;                      // child of unary nodes, left operand of binary
    QueryNodePtr right;                     // right operand of binary nodes
    Evaluation evaluation = Evaluation::Pipelined;

    static QueryNodePtr relation(const std::string& name, const std::string& alias = "") {
        auto n = std::make_shared<QueryNode>();
        n->kind = Kind::Relation;
        n->relationName = name;
        n->alias = alias.empty() ? name : alias;
        return n;
    }
    static QueryNodePtr select(const Condition& c, QueryNodePtr child) {
        auto n = std::make_shared<QueryNode>();
        n->kind = Kind::Select;
        n->condition = c;
        n->left = std::move(child);
        return n;
    }
    static QueryNodePtr project(const std::vector<std::string>& list, QueryNodePtr child) {
        auto n = std::make_shared<QueryNode>();
        n->kind = Kind::Project;
        n->attributeList = list;
        n->left = std::move(child);
        return n;
    }
    static QueryNodePtr cartesianProduct(QueryNodePtr l, QueryNodePtr r) {
        auto n = std::make_shared<QueryNode>();
        n->kind = Kind::CartesianProduct;
        n->left = std::move(l);
        n->right = std::move(r);
        return n;
    }
    static QueryNodePtr join(const Condition& c, QueryNodePtr l, QueryNodePtr r) {
        auto n = std::make_shared<QueryNode>();
        n->kind = Kind::Join;
        n->condition = c;
        n->left = std::move(l);
        n->right = std::move(r);
        return n;
    }

    bool isLeaf() const { return kind == Kind::Relation; }
    bool isUnary() const { return kind == Kind::Select || kind == Kind::Project; }
    bool isBinary() const { return kind == Kind::CartesianProduct || kind == Kind::Join; }

    // Copy of this node (same operation and evaluation flag) with new children.
    QueryNodePtr withChildren(QueryNodePtr l, QueryNodePtr r = nullptr) const {
        auto n = std::make_shared<QueryNode>(*this);
        n->left = std::move(l);
        n->right = std::move(r);
        return n;
    }

    // Aliases of the leaves below (decides where an attribute comes from).
    std::set<std::string> aliases() const {
        if (isLeaf()) return {alias};
        std::set<std::string> out = left->aliases();
        if (right) {
            const std::set<std::string> r = right->aliases();
            out.insert(r.begin(), r.end());
        }
        return out;
    }

    bool containsBinary() const {
        if (isBinary()) return true;
        return left && left->containsBinary();
    }

    // The operation alone, without children.
    std::string label() const {
        switch (kind) {
            case Kind::Relation:
                return alias == relationName ? relationName : relationName + " " + alias;
            case Kind::Select: return "SELECT[" + condition.toString() + "]";
            case Kind::Project: {
                std::string s = "PROJECT[";
                for (std::size_t i = 0; i < attributeList.size(); ++i) {
                    if (i) s += ",";
                    s += attributeList[i];
                }
                return s + "]";
            }
            case Kind::CartesianProduct: return "PRODUCT";
            case Kind::Join: return "JOIN[" + condition.toString() + "]";
        }
        throw std::logic_error("unknown node kind");
    }

    // Canonical printed form, e.g. "PROJECT[E.Lname](JOIN[P.Pnumber=W.Pno](A, B))".
    std::string toString() const {
        if (isLeaf()) return label();
        std::string s = label() + "(" + left->toString();
        if (right) s += ", " + right->toString();
        return s + ")";
    }
};

// ----------------------------------------------------------------------------
// HeuristicOptimizer: canonical tree, transformation rules, and the outline of
// the heuristic algebraic optimization algorithm (Section 19.1.2).
// Rules and steps never modify their input; they build new trees that may
// share unchanged subtrees with the input.
// ----------------------------------------------------------------------------
class HeuristicOptimizer {
public:
    // Selectivity per simple selection condition, keyed by its printed form,
    // e.g. {"P.Pname='Aquarius'", 0.01}. Missing conditions count as 1.0.
    using SelectivityMap = std::map<std::string, double>;

    // Canonical (initial) query tree of SELECT selectList FROM fromList WHERE where
    // (pp. 694-695): x of the FROM relations in order (left-deep), then sigma with
    // the whole WHERE condition, then pi of the SELECT list. An empty WHERE gives
    // no sigma; an empty select list (SELECT *) gives no pi.
    static QueryNodePtr canonicalQueryTree(
        const std::vector<std::string>& selectList,
        const std::vector<std::pair<std::string, std::string>>& fromList,
        const Condition& where) {
        if (fromList.empty()) throw std::invalid_argument("FROM clause is empty");
        QueryNodePtr t = QueryNode::relation(fromList[0].first, fromList[0].second);
        for (std::size_t i = 1; i < fromList.size(); ++i)
            t = QueryNode::cartesianProduct(t, QueryNode::relation(fromList[i].first, fromList[i].second));
        if (!where.empty()) t = QueryNode::select(where, t);
        if (!selectList.empty()) t = QueryNode::project(selectList, t);
        return t;
    }

    // ---------------- General transformation rules (pp. 698-699) ----------------
    // Each throws std::invalid_argument when the rule does not apply to the node.

    // Rule 1 (p. 698): sigma_{c1 AND ... AND cn}(R) == sigma_c1(sigma_c2(...sigma_cn(R)...))
    static QueryNodePtr rule1_cascadeOfSelect(const QueryNodePtr& n) {
        require(n->kind == QueryNode::Kind::Select, "Rule 1 needs a SELECT");
        QueryNodePtr t = n->left;
        for (std::size_t i = n->condition.size(); i-- > 0;)
            t = QueryNode::select(n->condition.conjunct(i), t);
        return t;
    }

    // Rule 2 (p. 698): sigma_c1(sigma_c2(R)) == sigma_c2(sigma_c1(R))
    static QueryNodePtr rule2_commuteSelect(const QueryNodePtr& n) {
        require(n->kind == QueryNode::Kind::Select && n->left->kind == QueryNode::Kind::Select,
                "Rule 2 needs SELECT over SELECT");
        return QueryNode::select(n->left->condition, QueryNode::select(n->condition, n->left->left));
    }

    // Rule 3 (p. 698): pi_List1(pi_List2(...(pi_Listn(R))...)) == pi_List1(R).
    // Valid only if List1 is contained in every inner list (checked).
    static QueryNodePtr rule3_cascadeOfProject(const QueryNodePtr& n) {
        require(n->kind == QueryNode::Kind::Project && n->left->kind == QueryNode::Kind::Project,
                "Rule 3 needs PROJECT over PROJECT");
        const std::set<std::string> outer(n->attributeList.begin(), n->attributeList.end());
        QueryNodePtr t = n->left;
        while (t->kind == QueryNode::Kind::Project) {
            require(isSubset(outer, std::set<std::string>(t->attributeList.begin(), t->attributeList.end())),
                    "Rule 3: outer list must be contained in inner list");
            t = t->left;
        }
        return QueryNode::project(n->attributeList, t);
    }

    // Rule 4 (p. 698): pi_{A1..An}(sigma_c(R)) == sigma_c(pi_{A1..An}(R)) when c
    // involves only A1..An. Applies in both directions.
    static QueryNodePtr rule4_commuteSelectWithProject(const QueryNodePtr& n) {
        if (n->kind == QueryNode::Kind::Project && n->left->kind == QueryNode::Kind::Select) {
            const std::set<std::string> list(n->attributeList.begin(), n->attributeList.end());
            require(isSubset(n->left->condition.attributeSet(), list),
                    "Rule 4: condition uses attributes outside the projection list");
            return QueryNode::select(n->left->condition, QueryNode::project(n->attributeList, n->left->left));
        }
        if (n->kind == QueryNode::Kind::Select && n->left->kind == QueryNode::Kind::Project) {
            const std::set<std::string> list(n->left->attributeList.begin(), n->left->attributeList.end());
            require(isSubset(n->condition.attributeSet(), list),
                    "Rule 4: condition uses attributes outside the projection list");
            return QueryNode::project(n->left->attributeList, QueryNode::select(n->condition, n->left->left));
        }
        throw std::invalid_argument("Rule 4 needs PROJECT over SELECT or SELECT over PROJECT");
    }

    // Rule 5 (p. 698): R join_c S == S join_c R ;  R x S == S x R
    static QueryNodePtr rule5_commuteJoin(const QueryNodePtr& n) {
        require(n->isBinary(), "Rule 5 needs JOIN or CARTESIAN PRODUCT");
        return n->withChildren(n->right, n->left);
    }

    // Rule 6 (p. 698): sigma_c(R join S) == (sigma_c(R)) join S when c involves only
    // R; sigma_{c1 AND c2}(R join S) == (sigma_c1(R)) join (sigma_c2(S)). Same for x.
    // Generalized (simplest form covering both): each conjunct that involves only R
    // goes to R, only S goes to S, the rest stays above the join.
    static QueryNodePtr rule6_commuteSelectWithJoin(const QueryNodePtr& n) {
        require(n->kind == QueryNode::Kind::Select && n->left->isBinary(),
                "Rule 6 needs SELECT over JOIN or CARTESIAN PRODUCT");
        const QueryNodePtr& b = n->left;
        const std::set<std::string> la = b->left->aliases(), ra = b->right->aliases();
        std::vector<Condition::Comparison> toLeft, toRight, rest;
        for (std::size_t i = 0; i < n->condition.size(); ++i) {
            const std::set<std::string> ca = n->condition.conjunct(i).aliases();
            if (isSubset(ca, la)) toLeft.push_back(n->condition.conjuncts()[i]);
            else if (isSubset(ca, ra)) toRight.push_back(n->condition.conjuncts()[i]);
            else rest.push_back(n->condition.conjuncts()[i]);
        }
        require(!toLeft.empty() || !toRight.empty(), "Rule 6: no conjunct involves only one operand");
        QueryNodePtr l = toLeft.empty() ? b->left : QueryNode::select(Condition(toLeft), b->left);
        QueryNodePtr r = toRight.empty() ? b->right : QueryNode::select(Condition(toRight), b->right);
        QueryNodePtr nb = b->withChildren(l, r);
        return rest.empty() ? nb : QueryNode::select(Condition(rest), nb);
    }

    // Rule 7 (pp. 698-699): pi_L(R join_c S) == (pi_{A1..An}(R)) join_c (pi_{B1..Bm}(S))
    // when c involves only attributes in L; otherwise the join attributes
    // A_{n+1}.. / B_{m+1}.. are added to the inner lists and a final pi_L is kept.
    // For x there is no condition and the first form always applies.
    static QueryNodePtr rule7_commuteProjectWithJoin(const QueryNodePtr& n) {
        require(n->kind == QueryNode::Kind::Project && n->left->isBinary(),
                "Rule 7 needs PROJECT over JOIN or CARTESIAN PRODUCT");
        const QueryNodePtr& b = n->left;
        const std::set<std::string> la = b->left->aliases(), ra = b->right->aliases();
        std::vector<std::string> lList, rList;
        for (const std::string& a : n->attributeList) {
            if (la.count(aliasOf(a))) lList.push_back(a);
            else if (ra.count(aliasOf(a))) rList.push_back(a);
            else throw std::invalid_argument("Rule 7: attribute " + a + " belongs to neither operand");
        }
        bool extra = false;
        if (b->kind == QueryNode::Kind::Join) {
            for (const std::string& a : b->condition.attributes()) {
                std::vector<std::string>& side = la.count(aliasOf(a)) ? lList : rList;
                if (std::find(side.begin(), side.end(), a) == side.end()) {
                    side.push_back(a);
                    extra = true;
                }
            }
        }
        QueryNodePtr nb = b->withChildren(QueryNode::project(lList, b->left), QueryNode::project(rList, b->right));
        return extra ? QueryNode::project(n->attributeList, nb) : nb;
    }

    // Rule 9 (p. 699): (R theta S) theta T == R theta (S theta T), theta = x or join.
    // For joins (simplest valid case): the outer condition must involve only S and T,
    // so that it can become the condition of (S join T).
    static QueryNodePtr rule9_associateJoin(const QueryNodePtr& n) {
        require(n->isBinary() && n->left->kind == n->kind, "Rule 9 needs (R theta S) theta T");
        const QueryNodePtr& inner = n->left;
        if (n->kind == QueryNode::Kind::Join) {
            std::set<std::string> st = inner->right->aliases();
            const std::set<std::string> t = n->right->aliases();
            st.insert(t.begin(), t.end());
            require(isSubset(n->condition.aliases(), st), "Rule 9: outer join condition refers to R");
        }
        return inner->withChildren(inner->left, n->withChildren(inner->right, n->right));
    }

    // Rule 12 (p. 699): sigma_c(R x S) == R join_c S if c is a join condition.
    static QueryNodePtr rule12_convertSelectProductToJoin(const QueryNodePtr& n) {
        require(n->kind == QueryNode::Kind::Select && n->left->kind == QueryNode::Kind::CartesianProduct,
                "Rule 12 needs SELECT over CARTESIAN PRODUCT");
        const QueryNodePtr& p = n->left;
        require(n->condition.isJoinConditionBetween(p->left->aliases(), p->right->aliases()),
                "Rule 12: condition is not a join condition");
        return QueryNode::join(n->condition, p->left, p->right);
    }

    // ------ Outline of a Heuristic Algebraic Optimization Algorithm (pp. 700-701) ------

    // Step 1 (p. 700): using Rule 1, break up SELECTs with conjunctive conditions
    // into a cascade of SELECT operations.
    QueryNodePtr step1_breakUpConjunctiveSelections(const QueryNodePtr& n) const {
        if (n->isLeaf()) return n;
        QueryNodePtr t = rebuild(n, [this](const QueryNodePtr& c) { return step1_breakUpConjunctiveSelections(c); });
        if (t->kind == QueryNode::Kind::Select && t->condition.size() > 1) return rule1_cascadeOfSelect(t);
        return t;
    }

    // Step 2 (p. 700): using Rules 2, 4, 6, move each SELECT as far down as its
    // attributes permit: a one-table condition goes to that leaf, a two-table
    // (join) condition goes right above the node that combines the two tables.
    // A SELECT does not pass a SELECT that sits where it would stop anyway, so
    // stacked selections keep their relative order (deterministic choice).
    QueryNodePtr step2_moveSelectionsDown(const QueryNodePtr& n) const {
        if (n->isLeaf()) return n;
        QueryNodePtr t = rebuild(n, [this](const QueryNodePtr& c) { return step2_moveSelectionsDown(c); });
        if (t->kind == QueryNode::Kind::Select) return pushSelect(t->condition, t->left);
        return t;
    }

    // Step 3 (p. 700): using Rules 5 and 9, rearrange the leaf nodes so that the
    // leaves with the most restrictive SELECT (smallest selectivity, product of the
    // selectivities of its simple conditions) are executed first, while making sure
    // the ordering does not cause CARTESIAN PRODUCTs. Deterministic greedy choice:
    // start with the most restrictive leaf; then repeatedly add the most restrictive
    // remaining leaf that has a join condition with the leaves already placed
    // (falling back to the most restrictive leaf overall); ties keep FROM order.
    // The region is rebuilt left-deep with x, and every join condition is placed as
    // a SELECT right above the x that brings in its last table (step 4 then turns
    // these into JOINs). Existing JOINs in the region are rebuilt the same way.
    QueryNodePtr step3_rearrangeLeafNodes(const QueryNodePtr& n, const SelectivityMap& selectivities) const {
        if (n->isLeaf()) return n;
        if (n->isBinary() || (n->kind == QueryNode::Kind::Select && n->left->containsBinary()))
            return rearrangeRegion(n, selectivities);
        if (n->kind == QueryNode::Kind::Select) return n;  // selection on a single leaf
        return n->withChildren(step3_rearrangeLeafNodes(n->left, selectivities));
    }

    // Step 4 (p. 700): using Rule 12, combine a CARTESIAN PRODUCT with a subsequent
    // SELECT into a JOIN if the condition is a join condition. A further join
    // condition directly above a JOIN is merged into its condition (conjunction).
    QueryNodePtr step4_combineProductsIntoJoins(const QueryNodePtr& n) const {
        if (n->isLeaf()) return n;
        QueryNodePtr t = rebuild(n, [this](const QueryNodePtr& c) { return step4_combineProductsIntoJoins(c); });
        if (t->kind != QueryNode::Kind::Select || !t->left->isBinary()) return t;
        const QueryNodePtr& b = t->left;
        if (!t->condition.isJoinConditionBetween(b->left->aliases(), b->right->aliases())) return t;
        if (b->kind == QueryNode::Kind::CartesianProduct) return rule12_convertSelectProductToJoin(t);
        return QueryNode::join(b->condition.conjoin(t->condition), b->left, b->right);
    }

    // Step 5 (p. 700): using Rules 3, 4, 7, move projection lists down as far as
    // possible, creating new PROJECTs: each operand of a JOIN / x gets a PROJECT on
    // the attributes needed above it plus its join attributes. Created lists are
    // sorted by name (attribute order is irrelevant, p. 697). Nothing is created
    // when no PROJECT is above (everything needed) or when the list would be empty.
    QueryNodePtr step5_moveProjectionsDown(const QueryNodePtr& n) const {
        return pushProjections(n, std::nullopt);
    }

    // Step 6 (p. 701): identify subtrees that are executed by a single algorithm.
    // Book example: the subtree rooted at pi_Essn is one group and the remaining
    // operations another. Simplest rule matching it: every operand of a binary node
    // that itself contains a binary node starts a new group, and the root starts
    // one; unary chains over leaves stay inside the group of their parent.
    // Groups are returned in execution order (children before parents).
    std::vector<QueryNodePtr> step6_identifySingleAlgorithmSubtrees(const QueryNodePtr& n) const {
        std::vector<QueryNodePtr> out;
        collectGroups(n, true, out);
        return out;
    }

    // Steps 1-5 in order (Figure 19.2(a) -> (e)).
    QueryNodePtr optimize(const QueryNodePtr& n, const SelectivityMap& selectivities = {}) const {
        QueryNodePtr t = step1_breakUpConjunctiveSelections(n);
        t = step2_moveSelectionsDown(t);
        t = step3_rearrangeLeafNodes(t, selectivities);
        t = step4_combineProductsIntoJoins(t);
        return step5_moveProjectionsDown(t);
    }

private:
    static void require(bool ok, const char* message) {
        if (!ok) throw std::invalid_argument(message);
    }

    static QueryNodePtr rebuild(const QueryNodePtr& n, const std::function<QueryNodePtr(const QueryNodePtr&)>& f) {
        if (n->isLeaf()) return n;
        return n->withChildren(f(n->left), n->right ? f(n->right) : nullptr);
    }

    // ---- step 2 helpers ----
    static bool canDescend(const Condition& c, const QueryNodePtr& n) {
        switch (n->kind) {
            case QueryNode::Kind::Relation: return false;
            case QueryNode::Kind::Select: return canDescend(c, n->left);           // Rule 2
            case QueryNode::Kind::Project:                                          // Rule 4
                return isSubset(c.attributeSet(),
                                std::set<std::string>(n->attributeList.begin(), n->attributeList.end()));
            case QueryNode::Kind::CartesianProduct:
            case QueryNode::Kind::Join: {                                           // Rule 6
                const std::set<std::string> ca = c.aliases();
                return !ca.empty() && (isSubset(ca, n->left->aliases()) || isSubset(ca, n->right->aliases()));
            }
        }
        return false;
    }

    static QueryNodePtr pushSelect(const Condition& c, const QueryNodePtr& n) {
        if (!canDescend(c, n)) return QueryNode::select(c, n);
        if (n->isUnary()) return n->withChildren(pushSelect(c, n->left));
        if (isSubset(c.aliases(), n->left->aliases())) return n->withChildren(pushSelect(c, n->left), n->right);
        return n->withChildren(n->left, pushSelect(c, n->right));
    }

    // ---- step 3 helpers ----
    void collectRegion(const QueryNodePtr& n, const SelectivityMap& sel, std::vector<QueryNodePtr>& units,
                       std::vector<Condition>& conds) const {
        if (n->isBinary()) {
            if (n->kind == QueryNode::Kind::Join)
                for (std::size_t i = 0; i < n->condition.size(); ++i) conds.push_back(n->condition.conjunct(i));
            collectRegion(n->left, sel, units, conds);
            collectRegion(n->right, sel, units, conds);
        } else if (n->kind == QueryNode::Kind::Select && n->left->containsBinary()) {
            for (std::size_t i = 0; i < n->condition.size(); ++i) conds.push_back(n->condition.conjunct(i));
            collectRegion(n->left, sel, units, conds);
        } else {
            // A leaf with its SELECT/PROJECT chain, or an opaque subtree (e.g. a
            // PROJECT over a join) that is rearranged on its own.
            units.push_back(n->containsBinary() ? step3_rearrangeLeafNodes(n, sel) : n);
        }
    }

    static double unitSelectivity(QueryNodePtr n, const SelectivityMap& sel) {
        double s = 1.0;
        while (n->isUnary()) {
            if (n->kind == QueryNode::Kind::Select)
                for (std::size_t i = 0; i < n->condition.size(); ++i) {
                    auto it = sel.find(n->condition.conjunct(i).toString());
                    if (it != sel.end()) s *= it->second;
                }
            n = n->left;
        }
        return s;
    }

    static bool intersects(const std::set<std::string>& a, const std::set<std::string>& b) {
        for (const std::string& x : a)
            if (b.count(x)) return true;
        return false;
    }

    QueryNodePtr rearrangeRegion(const QueryNodePtr& n, const SelectivityMap& sel) const {
        std::vector<QueryNodePtr> units;
        std::vector<Condition> conds;
        collectRegion(n, sel, units, conds);

        std::vector<double> s;
        std::vector<std::set<std::string>> ua;
        for (const QueryNodePtr& u : units) {
            s.push_back(unitSelectivity(u, sel));
            ua.push_back(u->aliases());
        }
        std::vector<bool> used(units.size(), false);
        std::set<std::string> available;
        auto connected = [&](std::size_t u) {
            std::set<std::string> both = available;
            both.insert(ua[u].begin(), ua[u].end());
            for (const Condition& c : conds) {
                const std::set<std::string> ca = c.aliases();
                if (isSubset(ca, both) && intersects(ca, ua[u]) && intersects(ca, available)) return true;
            }
            return false;
        };
        std::vector<bool> placed(conds.size(), false);
        auto placeConditions = [&](QueryNodePtr t) {
            std::vector<std::size_t> ready;
            for (std::size_t i = 0; i < conds.size(); ++i)
                if (!placed[i] && isSubset(conds[i].aliases(), available)) ready.push_back(i);
            // Cascade with the first collected condition outermost (as in Rule 1).
            for (std::size_t k = ready.size(); k-- > 0;) {
                placed[ready[k]] = true;
                t = QueryNode::select(conds[ready[k]], t);
            }
            return t;
        };

        QueryNodePtr t;
        for (std::size_t step = 0; step < units.size(); ++step) {
            std::size_t best = units.size();
            bool bestConnected = false;
            for (std::size_t u = 0; u < units.size(); ++u) {
                if (used[u]) continue;
                const bool c = step > 0 && connected(u);
                if (best == units.size() || (c && !bestConnected) || (c == bestConnected && s[u] < s[best])) {
                    best = u;
                    bestConnected = c;
                }
            }
            used[best] = true;
            available.insert(ua[best].begin(), ua[best].end());
            t = t ? QueryNode::cartesianProduct(t, units[best]) : units[best];
            t = placeConditions(t);
        }
        return t;
    }

    // ---- step 5 helpers ----
    static std::vector<std::string> sortedList(const std::set<std::string>& s) {
        return std::vector<std::string>(s.begin(), s.end());
    }

    QueryNodePtr pushProjections(const QueryNodePtr& n, const std::optional<std::set<std::string>>& needed) const {
        switch (n->kind) {
            case QueryNode::Kind::Relation: return n;
            case QueryNode::Kind::Project: {
                const std::set<std::string> list(n->attributeList.begin(), n->attributeList.end());
                QueryNodePtr child = n->left;
                // Rule 3: pi_L(pi_M(R)) == pi_L(R) when L is contained in M.
                while (child->kind == QueryNode::Kind::Project &&
                       isSubset(list, std::set<std::string>(child->attributeList.begin(), child->attributeList.end())))
                    child = child->left;
                return n->withChildren(pushProjections(child, list));
            }
            case QueryNode::Kind::Select: {
                std::optional<std::set<std::string>> below = needed;
                if (below) {
                    const std::set<std::string> ca = n->condition.attributeSet();
                    below->insert(ca.begin(), ca.end());
                }
                return n->withChildren(pushProjections(n->left, below));
            }
            case QueryNode::Kind::CartesianProduct:
            case QueryNode::Kind::Join: {  // Rule 7
                auto side = [&](const QueryNodePtr& operand) -> QueryNodePtr {
                    if (!needed) return pushProjections(operand, std::nullopt);
                    const std::set<std::string> oa = operand->aliases();
                    std::set<std::string> list;
                    for (const std::string& a : *needed)
                        if (oa.count(aliasOf(a))) list.insert(a);
                    if (n->kind == QueryNode::Kind::Join)
                        for (const std::string& a : n->condition.attributes())
                            if (oa.count(aliasOf(a))) list.insert(a);
                    QueryNodePtr p = pushProjections(operand, list);
                    if (list.empty()) return p;
                    if (p->kind == QueryNode::Kind::Project) {
                        // Rule 3 again: replace an existing PROJECT if the new list is contained in it.
                        if (!isSubset(list, std::set<std::string>(p->attributeList.begin(), p->attributeList.end())))
                            return p;
                        return QueryNode::project(sortedList(list), p->left);
                    }
                    return QueryNode::project(sortedList(list), p);
                };
                return n->withChildren(side(n->left), side(n->right));
            }
        }
        return n;
    }

    // ---- step 6 helper ----
    static void collectGroups(const QueryNodePtr& n, bool isGroupRoot, std::vector<QueryNodePtr>& out) {
        if (n->left) collectGroups(n->left, n->isBinary() && n->left->containsBinary(), out);
        if (n->right) collectGroups(n->right, n->right->containsBinary(), out);
        if (isGroupRoot) out.push_back(n);
    }
};

// ----------------------------------------------------------------------------
// Evaluator: executes a query tree over an in-memory database (set semantics),
// only to show that rewrites preserve results. Also the Section 19.2.1 helpers
// for materialized / pipelined evaluation of a left-deep plan.
// ----------------------------------------------------------------------------
class Evaluator {
public:
    struct Table {
        std::vector<std::string> columns;      // base tables: unqualified names
        std::vector<std::vector<Value>> rows;
    };
    using Database = std::map<std::string, Table>;  // relation name -> table

    explicit Evaluator(Database db) : db_(std::move(db)) {}

    // Result columns are qualified "Alias.Attr".
    Table evaluate(const QueryNodePtr& n) {
        tuplesProduced_ = 0;
        return eval(n);
    }

    // Total tuples output by internal nodes in the last evaluate() (x counts its
    // full product, a JOIN only its result): a rough size of intermediate results.
    std::size_t tuplesProduced() const { return tuplesProduced_; }

    // Order-insensitive printable form (columns sorted by name, rows deduplicated
    // and sorted), so equivalent relations (p. 697) print identically.
    static std::string canonicalForm(const Table& t) {
        std::vector<std::size_t> order(t.columns.size());
        for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
        std::sort(order.begin(), order.end(),
                  [&t](std::size_t a, std::size_t b) { return t.columns[a] < t.columns[b]; });
        std::set<std::string> rows;
        for (const auto& r : t.rows) {
            std::string s;
            for (std::size_t k = 0; k < order.size(); ++k) {
                if (k) s += ",";
                s += valueToString(r[order[k]]);
            }
            rows.insert(s);
        }
        std::string out;
        for (std::size_t k = 0; k < order.size(); ++k) {
            if (k) out += ",";
            out += t.columns[order[k]];
        }
        out += " {";
        bool first = true;
        for (const std::string& r : rows) {
            if (!first) out += "; ";
            out += r;
            first = false;
        }
        return out + "}";
    }

    // Left-deep plan: the right operand of every binary node contains no binary node.
    static bool isLeftDeep(const QueryNodePtr& n) {
        if (n->isLeaf()) return true;
        if (n->isBinary() && n->right->containsBinary()) return false;
        return isLeftDeep(n->left) && (!n->right || isLeftDeep(n->right));
    }

    // Section 19.2.1 (pp. 701-702): edges "producer -> consumer" along which tuples
    // are pipelined, i.e. the producer is an internal node marked Pipelined.
    // Leaves are base relations read by their parent's access method, so they do
    // not form pipelined edges (simplest choice). Bottom-up, left before right.
    static std::vector<std::string> pipelinedEdges(const QueryNodePtr& plan) {
        if (!isLeftDeep(plan)) throw std::invalid_argument("pipelinedEdges needs a left-deep plan");
        std::vector<std::string> out;
        collectEdges(plan, out);
        return out;
    }

private:
    Database db_;
    std::size_t tuplesProduced_ = 0;

    static void collectEdges(const QueryNodePtr& n, std::vector<std::string>& out) {
        for (const QueryNodePtr& c : {n->left, n->right}) {
            if (!c) continue;
            collectEdges(c, out);
            if (!c->isLeaf() && c->evaluation == QueryNode::Evaluation::Pipelined)
                out.push_back(c->label() + " -> " + n->label());
        }
    }

    static std::size_t columnIndex(const Table& t, const std::string& name) {
        for (std::size_t i = 0; i < t.columns.size(); ++i)
            if (t.columns[i] == name) return i;
        throw std::runtime_error("unknown attribute " + name);
    }

    static bool holds(const Condition& c, const Table& t, const std::vector<Value>& row) {
        for (const Condition::Comparison& cmp : c.conjuncts()) {
            const Value a = cmp.left.isAttribute ? row[columnIndex(t, cmp.left.attribute)] : cmp.left.constant;
            const Value b = cmp.right.isAttribute ? row[columnIndex(t, cmp.right.attribute)] : cmp.right.constant;
            if (!Condition::compare(a, cmp.op, b)) return false;
        }
        return true;
    }

    Table eval(const QueryNodePtr& n) {
        Table out;
        switch (n->kind) {
            case QueryNode::Kind::Relation: {
                auto it = db_.find(n->relationName);
                if (it == db_.end()) throw std::runtime_error("unknown relation " + n->relationName);
                for (const std::string& c : it->second.columns) out.columns.push_back(n->alias + "." + c);
                out.rows = it->second.rows;
                return out;
            }
            case QueryNode::Kind::Select: {
                Table in = eval(n->left);
                out.columns = in.columns;
                for (const auto& r : in.rows)
                    if (holds(n->condition, in, r)) out.rows.push_back(r);
                break;
            }
            case QueryNode::Kind::Project: {
                Table in = eval(n->left);
                std::vector<std::size_t> idx;
                for (const std::string& a : n->attributeList) idx.push_back(columnIndex(in, a));
                out.columns = n->attributeList;
                std::set<std::vector<Value>> seen;
                for (const auto& r : in.rows) {
                    std::vector<Value> p;
                    for (std::size_t i : idx) p.push_back(r[i]);
                    if (seen.insert(p).second) out.rows.push_back(p);
                }
                break;
            }
            case QueryNode::Kind::CartesianProduct:
            case QueryNode::Kind::Join: {
                Table l = eval(n->left), r = eval(n->right);
                out.columns = l.columns;
                out.columns.insert(out.columns.end(), r.columns.begin(), r.columns.end());
                std::size_t produced = 0;
                for (const auto& a : l.rows)
                    for (const auto& b : r.rows) {
                        std::vector<Value> row = a;
                        row.insert(row.end(), b.begin(), b.end());
                        ++produced;
                        if (n->kind == QueryNode::Kind::CartesianProduct || holds(n->condition, out, row))
                            out.rows.push_back(std::move(row));
                    }
                tuplesProduced_ += n->kind == QueryNode::Kind::CartesianProduct ? produced : out.rows.size();
                return out;
            }
        }
        tuplesProduced_ += out.rows.size();
        return out;
    }
};

}  // namespace qtree
}  // namespace dbbook
