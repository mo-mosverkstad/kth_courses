// Tests for datalog.cpp. Reproduces the SUPERVISE / SUPERIOR / SUBORDINATE
// example of Figure 26.11 (Elmasri & Navathe, 7th ed., p. 1001) and the minimal
// model listed in Figure 26.13 (p. 1006), citing printed pages.
#include "../datalog.cpp"

#include "testing.cpp"

using namespace dbbook::datalog;

// ---- builders -------------------------------------------------------------
static Term V(const std::string& n) { return Term::var(n); }
static Term C(const std::string& n) { return Term::constant(n); }

static Atom at(const std::string& p, std::vector<Term> a) { return Atom{p, std::move(a)}; }

// Build the Figure 26.11(a) fact base and rules.
static DatalogProgram buildSupervise() {
    DatalogProgram p;
    // SUPERVISE facts (Figure 26.11a, p. 1001).
    p.addFact("SUPERVISE", {"franklin", "john"});
    p.addFact("SUPERVISE", {"franklin", "ramesh"});
    p.addFact("SUPERVISE", {"franklin", "joyce"});
    p.addFact("SUPERVISE", {"jennifer", "alicia"});
    p.addFact("SUPERVISE", {"jennifer", "ahmad"});
    p.addFact("SUPERVISE", {"james", "franklin"});
    p.addFact("SUPERVISE", {"james", "jennifer"});
    // SUPERIOR(X,Y) :- SUPERVISE(X,Y).
    p.addRule(Rule{at("SUPERIOR", {V("X"), V("Y")}), {at("SUPERVISE", {V("X"), V("Y")})}, {}});
    // SUPERIOR(X,Y) :- SUPERVISE(X,Z), SUPERIOR(Z,Y).
    p.addRule(Rule{at("SUPERIOR", {V("X"), V("Y")}),
                   {at("SUPERVISE", {V("X"), V("Z")}), at("SUPERIOR", {V("Z"), V("Y")})}, {}});
    // SUBORDINATE(X,Y) :- SUPERIOR(Y,X).
    p.addRule(Rule{at("SUBORDINATE", {V("X"), V("Y")}), {at("SUPERIOR", {V("Y"), V("X")})}, {}});
    return p;
}

int main() {
    // ---- Figure 26.13 minimal model for SUPERIOR (p. 1006) ----------------
    DatalogProgram p = buildSupervise();
    Relation superior = p.relationOf("SUPERIOR");

    // The full SUPERIOR relation listed as "true" facts in Figure 26.13 (p. 1006).
    Relation expected = {
        {"franklin", "john"},   {"franklin", "ramesh"}, {"franklin", "joyce"},
        {"jennifer", "alicia"}, {"jennifer", "ahmad"},  {"james", "franklin"},
        {"james", "jennifer"},  {"james", "john"},      {"james", "ramesh"},
        {"james", "joyce"},     {"james", "alicia"},    {"james", "ahmad"},
    };
    CHECK(superior == expected);
    CHECK_EQ(superior.size(), std::size_t{12});

    // SUPERIOR(james, Y)? -> 7 subordinates of james at any level (p. 1002).
    Relation jamesSup = p.query("SUPERIOR", {"james", ""});
    CHECK_EQ(jamesSup.size(), std::size_t{7});
    // SUPERIOR(james, joyce)? deduced true (p. 1002, Figure 26.12 p. 1005).
    CHECK_EQ(p.query("SUPERIOR", {"james", "joyce"}).size(), std::size_t{1});
    CHECK_EQ(p.query("SUPERIOR", {"james", "bob"}).size(), std::size_t{0});

    // SUBORDINATE(X,Y) :- SUPERIOR(Y,X): every superior pair reversed (p. 1008).
    Relation sub = p.relationOf("SUBORDINATE");
    CHECK_EQ(sub.size(), std::size_t{12});
    CHECK_EQ(p.query("SUBORDINATE", {"joyce", "james"}).size(), std::size_t{1});
    CHECK_EQ(p.query("SUBORDINATE", {"james", "joyce"}).size(), std::size_t{0});

    // ---- naive and semi-naive agree on the fixpoint (p. 1010) -------------
    Model naive = p.naiveEvaluate();
    Model semi = p.semiNaiveEvaluate();
    CHECK(naive["SUPERIOR"] == semi["SUPERIOR"]);
    CHECK(naive["SUBORDINATE"] == semi["SUBORDINATE"]);
    CHECK(naive["SUPERVISE"] == semi["SUPERVISE"]);

    // ---- recursion detection (Section 26.5.8, p. 1011) --------------------
    CHECK(p.isRecursive());  // SUPERIOR has a cycle back to itself

    // A purely non-recursive program (relational operations, Figure 26.16 p.1009).
    {
        DatalogProgram q;
        q.addFact("REL_ONE", {"1", "2", "3"});
        q.addFact("REL_TWO", {"1", "2", "3"});
        q.addFact("REL_TWO", {"4", "5", "6"});
        // UNION_ONE_TWO(X,Y,Z) :- REL_ONE(X,Y,Z). ; :- REL_TWO(X,Y,Z).
        q.addRule(Rule{at("UNION", {V("X"), V("Y"), V("Z")}),
                       {at("REL_ONE", {V("X"), V("Y"), V("Z")})}, {}});
        q.addRule(Rule{at("UNION", {V("X"), V("Y"), V("Z")}),
                       {at("REL_TWO", {V("X"), V("Y"), V("Z")})}, {}});
        // INTERSECT(X,Y,Z) :- REL_ONE(X,Y,Z), REL_TWO(X,Y,Z).
        q.addRule(Rule{at("INTERSECT", {V("X"), V("Y"), V("Z")}),
                       {at("REL_ONE", {V("X"), V("Y"), V("Z")}),
                        at("REL_TWO", {V("X"), V("Y"), V("Z")})}, {}});
        CHECK(!q.isRecursive());
        CHECK_EQ(q.relationOf("UNION").size(), std::size_t{2});       // set union, dups removed
        CHECK_EQ(q.relationOf("INTERSECT").size(), std::size_t{1});   // {1,2,3}
        // Topological order places base predicates before derived ones.
        std::vector<std::string> order = q.topologicalOrder();
        auto pos = [&](const std::string& s) {
            return std::find(order.begin(), order.end(), s) - order.begin();
        };
        CHECK(pos("REL_ONE") < pos("UNION"));
        CHECK(pos("REL_TWO") < pos("INTERSECT"));
    }

    // ---- safety of rules (Section 26.5.6, pp. 1009-1010) ------------------
    // Safe: BIG_SALARY(Y) :- EMPLOYEE(X), SALARY(X,Y), Y>60000.
    {
        DatalogProgram s;
        Rule safe{at("BIG_SALARY", {V("Y")}),
                  {at("EMPLOYEE", {V("X")}), at("SALARY", {V("X"), V("Y")})},
                  {Builtin{CompOp::Gt, V("Y"), C("60000")}}};
        CHECK(DatalogProgram::isSafe(safe));
        bool threw = false;
        try { s.addRule(safe); } catch (const std::invalid_argument&) { threw = true; }
        CHECK(!threw);
    }
    // Unsafe: BIG_SALARY(Y) :- Y>60000  (Y ranges over an infinite domain, p.1007).
    {
        DatalogProgram s;
        Rule unsafe{at("BIG_SALARY", {V("Y")}), {}, {Builtin{CompOp::Gt, V("Y"), C("60000")}}};
        CHECK(!DatalogProgram::isSafe(unsafe));
        bool threw = false;
        try { s.addRule(unsafe); } catch (const std::invalid_argument&) { threw = true; }
        CHECK(threw);
    }
    // Unsafe: HAS_SOMETHING(X,Y) :- EMPLOYEE(X)  (Y only in head, p. 1010).
    {
        Rule unsafe{at("HAS_SOMETHING", {V("X"), V("Y")}), {at("EMPLOYEE", {V("X")})}, {}};
        CHECK(!DatalogProgram::isSafe(unsafe));
    }

    return testing::summary("datalog");
}
