// ============================================================================
// datalog.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 26, Section 26.5 "Introduction to Deductive Databases"
//     (printed pages 999-1012).
//
// Implemented algorithms (with printed-page citations):
//   - Prolog/Datalog notation: facts, rules (head :- body), positive literals,
//     variables vs constants, built-in comparison predicates, queries
//                                          Sections 26.5.2-26.5.3 (pp. 1000-1003)
//                                          Term, Atom, Builtin, Rule, DatalogProgram
//   - Horn clauses / rule form Q :- P1,...,Pn
//                                          Section 26.5.4 (pp. 1003-1004)
//   - Model-theoretic interpretation: least (minimal) model
//                                          Section 26.5.5 (pp. 1005-1007)
//   - Safety of rules via "limited variables"; reject unsafe rules
//                                          Section 26.5.6 (pp. 1007-1010)  isSafe/addRule
//   - Use of relational operations: each rule evaluated as select/join/project
//                                          Section 26.5.7 (pp. 1010)  evaluateRule
//   - Bottom-up naive evaluation to a fixpoint (least model)
//                                          Section 26.5.8 (p. 1010)  naiveEvaluate
//   - Semi-naive evaluation (delta-driven) giving the same fixpoint
//                                          Section 26.5.8 (p. 1010)  semiNaiveEvaluate
//   - Predicate dependency graph, recursion detection, topological order for
//     non-recursive query evaluation
//                                          Section 26.5.8 (pp. 1011-1012)
//                                          dependencyRecursive/topologicalOrder
//
// Negation: Section 26.5.5 (p. 1007) states that once negation is allowed the
// correspondence between interpretations breaks down and numerous minimal
// models become possible; this module therefore supports only positive Datalog
// and rejects negated literals (see addRule).
// ============================================================================
#pragma once

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace dbbook {
namespace datalog {

// Comparison built-ins over ordered/unordered domains (Section 26.5.3, p. 1003).
enum class CompOp { Lt, Le, Gt, Ge, Eq, Ne };

// A term is a constant (lowercase/numeric convention) or a variable (uppercase).
// We mark it explicitly rather than inspecting the first character so that tests
// may use any identifier text. (Simplest deterministic option; noted.)
struct Term {
    bool is_var = false;
    std::string name;  // variable name or constant value

    static Term var(const std::string& n) { return Term{true, n}; }
    static Term constant(const std::string& n) { return Term{false, n}; }
    bool operator==(const Term& o) const { return is_var == o.is_var && name == o.name; }
};

// An atomic formula p(a1,...,an) -- a positive literal (Section 26.5.3, p. 1003).
struct Atom {
    std::string pred;
    std::vector<Term> args;
    std::size_t arity() const { return args.size(); }
};

// A built-in comparison literal such as X < 5 or Y >= 40000 (Section 26.5.3).
struct Builtin {
    CompOp op;
    Term lhs;
    Term rhs;
};

// A Horn-clause rule  head :- body (positive atoms), plus built-in comparisons.
// (Section 26.5.4, pp. 1003-1004.)
struct Rule {
    Atom head;
    std::vector<Atom> body;
    std::vector<Builtin> comparisons;
};

// A stored relation = set of ground tuples (constants). Duplicate tuples are
// automatically eliminated, matching the set semantics of Datalog
// (Section 26.5.7, p. 1010).
using Tuple = std::vector<std::string>;
using Relation = std::set<Tuple>;
using Model = std::map<std::string, Relation>;  // predicate name -> tuples

class DatalogProgram {
  public:
    // ---- Program construction --------------------------------------------

    // Fact-defined predicate (base relation): list the constant tuples
    // (Section 26.5.6, p. 1007).
    void addFact(const std::string& pred, const Tuple& args) {
        edb_[pred].insert(args);
        arity_[pred] = args.size();
    }

    // Rule-defined predicate (view). Rejects negated literals and unsafe rules
    // (Sections 26.5.5-26.5.6).
    void addRule(const Rule& r) {
        if (!isSafe(r)) throw std::invalid_argument("unsafe rule: " + r.head.pred);
        idb_.insert(r.head.pred);
        arity_[r.head.pred] = r.head.arity();
        for (const Atom& a : r.body) arity_[a.pred] = a.arity();
        rules_.push_back(r);
    }

    // ---- Safety (Section 26.5.6, pp. 1009-1010) --------------------------
    // A variable is "limited" if it (1) appears in a regular body predicate, or
    // (3) appears in X = Y / Y = X where Y is limited, or (2) is bound to a
    // constant by X = c. A rule is safe iff every variable in the head and in
    // the built-in comparisons is limited.
    static bool isSafe(const Rule& r) {
        std::set<std::string> limited;
        for (const Atom& a : r.body)
            for (const Term& t : a.args)
                if (t.is_var) limited.insert(t.name);

        // Propagate through X = c and X = Y (case 2 and 3) to a fixpoint.
        bool changed = true;
        while (changed) {
            changed = false;
            for (const Builtin& b : r.comparisons) {
                if (b.op != CompOp::Eq) continue;
                const bool lv = b.lhs.is_var, rv = b.rhs.is_var;
                if (lv && !rv && !limited.count(b.lhs.name)) {  // X = c
                    limited.insert(b.lhs.name);
                    changed = true;
                } else if (rv && !lv && !limited.count(b.rhs.name)) {  // c = X
                    limited.insert(b.rhs.name);
                    changed = true;
                } else if (lv && rv) {  // X = Y
                    if (limited.count(b.rhs.name) && !limited.count(b.lhs.name)) {
                        limited.insert(b.lhs.name);
                        changed = true;
                    } else if (limited.count(b.lhs.name) && !limited.count(b.rhs.name)) {
                        limited.insert(b.rhs.name);
                        changed = true;
                    }
                }
            }
        }

        for (const Term& t : r.head.args)
            if (t.is_var && !limited.count(t.name)) return false;
        for (const Builtin& b : r.comparisons) {
            if (b.lhs.is_var && !limited.count(b.lhs.name)) return false;
            if (b.rhs.is_var && !limited.count(b.rhs.name)) return false;
        }
        return true;
    }

    // ---- Bottom-up naive evaluation (Section 26.5.8, p. 1010) ------------
    // Repeatedly apply every rule, unioning derived tuples into the model,
    // until a round adds nothing: the resulting model is the least model.
    Model naiveEvaluate() const {
        Model m = edb_;
        for (const std::string& p : idb_) m[p];  // ensure present (possibly empty)

        bool changed = true;
        while (changed) {
            changed = false;
            for (const Rule& r : rules_) {
                Relation derived = evaluateRule(r, m, m, -1);
                Relation& target = m[r.head.pred];
                for (const Tuple& t : derived)
                    if (target.insert(t).second) changed = true;
            }
        }
        return m;
    }

    // ---- Semi-naive evaluation (Section 26.5.8, p. 1010) -----------------
    // Delta-driven: each round only re-derives using at least one tuple that is
    // new (in the previous round's delta). Produces the same least model.
    Model semiNaiveEvaluate() const {
        Model known = edb_;
        for (const std::string& p : idb_) known[p];
        Model delta = edb_;  // round 0 delta = base facts

        bool any = true;
        while (any) {
            any = false;
            Model nextDelta;
            for (const Rule& r : rules_) {
                // For each body atom position, use delta for that atom and the
                // full known model for the rest; union the results.
                Relation derived;
                for (std::size_t i = 0; i < r.body.size(); ++i) {
                    Relation part = evaluateRule(r, known, delta, static_cast<long>(i));
                    derived.insert(part.begin(), part.end());
                }
                for (const Tuple& t : derived) {
                    if (!known[r.head.pred].count(t)) {
                        nextDelta[r.head.pred].insert(t);
                    }
                }
            }
            for (auto& kv : nextDelta) {
                for (const Tuple& t : kv.second)
                    if (known[kv.first].insert(t).second) any = true;
            }
            delta = std::move(nextDelta);
        }
        return known;
    }

    // ---- Query (Section 26.5.2, p. 1002) ---------------------------------
    // Evaluate the whole program (least model) and return the tuples of pred
    // that match a ground/variable pattern. An empty string in pattern[i] means
    // "any value" (a variable argument); a non-empty string is a constant to
    // match.
    Relation query(const std::string& pred, const std::vector<std::string>& pattern) const {
        Model m = naiveEvaluate();
        Relation out;
        auto it = m.find(pred);
        if (it == m.end()) return out;
        for (const Tuple& t : it->second) {
            if (t.size() != pattern.size()) continue;
            bool ok = true;
            for (std::size_t i = 0; i < pattern.size(); ++i)
                if (!pattern[i].empty() && pattern[i] != t[i]) { ok = false; break; }
            if (ok) out.insert(t);
        }
        return out;
    }

    // Convenience: all tuples of a predicate in the least model.
    Relation relationOf(const std::string& pred) const {
        Model m = naiveEvaluate();
        auto it = m.find(pred);
        return it == m.end() ? Relation{} : it->second;
    }

    // ---- Predicate dependency graph (Section 26.5.8, pp. 1011-1012) ------
    // B depends on A when A occurs in the body of a rule whose head is B.
    std::map<std::string, std::set<std::string>> dependencyGraph() const {
        std::map<std::string, std::set<std::string>> dep;  // B -> {A : B depends on A}
        for (const Rule& r : rules_)
            for (const Atom& a : r.body) dep[r.head.pred].insert(a.pred);
        return dep;
    }

    // Recursive iff the dependency graph has at least one cycle
    // (Section 26.5.8, p. 1011).
    bool isRecursive() const {
        auto dep = dependencyGraph();
        std::set<std::string> visiting, done;
        for (const auto& kv : dep)
            if (hasCycle(kv.first, dep, visiting, done)) return true;
        return false;
    }

    // Topological order of predicates for a non-recursive program; throws if
    // the rule set is recursive (Section 26.5.8, p. 1012).
    std::vector<std::string> topologicalOrder() const {
        if (isRecursive()) throw std::invalid_argument("recursive rule set: no topological order");
        auto dep = dependencyGraph();
        std::set<std::string> allPreds;
        for (const auto& kv : arity_) allPreds.insert(kv.first);
        std::vector<std::string> order;
        std::set<std::string> placed;
        // Kahn-style: emit a predicate once all predicates it depends on are placed.
        bool progress = true;
        while (order.size() < allPreds.size() && progress) {
            progress = false;
            for (const std::string& p : allPreds) {
                if (placed.count(p)) continue;
                bool ready = true;
                auto it = dep.find(p);
                if (it != dep.end())
                    for (const std::string& q : it->second)
                        if (q != p && !placed.count(q)) { ready = false; break; }
                if (ready) {
                    order.push_back(p);
                    placed.insert(p);
                    progress = true;
                }
            }
        }
        return order;
    }

    std::size_t ruleCount() const { return rules_.size(); }

  private:
    Model edb_;                       // fact-defined predicates
    std::set<std::string> idb_;       // rule-defined predicates
    std::vector<Rule> rules_;
    std::map<std::string, std::size_t> arity_;

    // Evaluate one rule as relational select/join/project (Section 26.5.7).
    // Bindings of variables to constants are enumerated over the body atoms;
    // constants in an atom act as selections, shared variables act as joins,
    // and the head projects the chosen variables. If deltaAtom >= 0, body atom
    // at that index draws from `delta` and all others from `full` (semi-naive).
    Relation evaluateRule(const Rule& r, const Model& full, const Model& delta,
                          long deltaAtom) const {
        Relation result;
        std::map<std::string, std::string> binding;
        extend(r, full, delta, deltaAtom, 0, binding, result);
        return result;
    }

    void extend(const Rule& r, const Model& full, const Model& delta, long deltaAtom,
                std::size_t idx, std::map<std::string, std::string>& binding,
                Relation& result) const {
        if (idx == r.body.size()) {
            // All body atoms matched; check the built-in comparisons.
            for (const Builtin& b : r.comparisons)
                if (!evalBuiltin(b, binding)) return;
            // Project the head.
            Tuple head;
            head.reserve(r.head.args.size());
            for (const Term& t : r.head.args)
                head.push_back(t.is_var ? binding.at(t.name) : t.name);
            result.insert(std::move(head));
            return;
        }
        const Atom& atom = r.body[idx];
        const Model& src = (static_cast<long>(idx) == deltaAtom) ? delta : full;
        auto it = src.find(atom.pred);
        if (it == src.end()) return;
        for (const Tuple& fact : it->second) {
            if (fact.size() != atom.args.size()) continue;
            std::vector<std::string> added;
            bool ok = true;
            for (std::size_t i = 0; i < atom.args.size(); ++i) {
                const Term& arg = atom.args[i];
                if (!arg.is_var) {           // constant => selection
                    if (arg.name != fact[i]) { ok = false; break; }
                } else {
                    auto bit = binding.find(arg.name);
                    if (bit == binding.end()) {  // fresh variable
                        binding[arg.name] = fact[i];
                        added.push_back(arg.name);
                    } else if (bit->second != fact[i]) {  // join mismatch
                        ok = false;
                        break;
                    }
                }
            }
            if (ok) extend(r, full, delta, deltaAtom, idx + 1, binding, result);
            for (const std::string& v : added) binding.erase(v);
        }
    }

    static bool evalBuiltin(const Builtin& b, const std::map<std::string, std::string>& binding) {
        const std::string l = b.lhs.is_var ? binding.at(b.lhs.name) : b.lhs.name;
        const std::string r = b.rhs.is_var ? binding.at(b.rhs.name) : b.rhs.name;
        double dl, dr;
        const bool numeric = parseNum(l, dl) && parseNum(r, dr);
        int cmp;
        if (numeric) cmp = (dl < dr) ? -1 : (dl > dr ? 1 : 0);
        else cmp = (l < r) ? -1 : (l > r ? 1 : 0);
        switch (b.op) {
            case CompOp::Lt: return cmp < 0;
            case CompOp::Le: return cmp <= 0;
            case CompOp::Gt: return cmp > 0;
            case CompOp::Ge: return cmp >= 0;
            case CompOp::Eq: return cmp == 0;
            case CompOp::Ne: return cmp != 0;
        }
        return false;
    }

    static bool parseNum(const std::string& s, double& out) {
        if (s.empty()) return false;
        char* end = nullptr;
        out = std::strtod(s.c_str(), &end);
        return end == s.c_str() + s.size();
    }

    static bool hasCycle(const std::string& p,
                         const std::map<std::string, std::set<std::string>>& dep,
                         std::set<std::string>& visiting, std::set<std::string>& done) {
        if (done.count(p)) return false;
        if (visiting.count(p)) return true;
        visiting.insert(p);
        auto it = dep.find(p);
        if (it != dep.end())
            for (const std::string& q : it->second)
                if (hasCycle(q, dep, visiting, done)) return true;
        visiting.erase(p);
        done.insert(p);
        return false;
    }
};

}  // namespace datalog
}  // namespace dbbook
