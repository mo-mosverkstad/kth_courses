// Tests for multigranularity_locking.cpp -- Elmasri & Navathe 7th ed.,
// Sections 21.5-21.7 (pp. 800-807).
#include "../multigranularity_locking.cpp"
#include "testing.cpp"

#include <string>
#include <tuple>
#include <vector>

using namespace dbbook::mgl;

namespace {

using R = MultipleGranularityLockManager::Result;
using M = MultipleGranularityLockManager;

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const std::string& x : v) s += (s.empty() ? "" : " ") + x;
    return s;
}

std::string resultOf(const M::Response& r) { return M::name(r.result); }

void testCompatibilityMatrix() {
    // Figure 21.8 (p. 803), row = requested, column = held.
    const Mode modes[5] = {Mode::IS, Mode::IX, Mode::S, Mode::SIX, Mode::X};
    const char* expected[5] = {
        "YYYYN",  // IS
        "YYNNN",  // IX
        "YNYNN",  // S
        "YNNNN",  // SIX
        "NNNNN",  // X
    };
    for (int i = 0; i < 5; ++i) {
        std::string row;
        for (int j = 0; j < 5; ++j) row += compatible(modes[i], modes[j]) ? 'Y' : 'N';
        CHECK_EQ(row, std::string(expected[i]));
    }
    // The matrix is symmetric.
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 5; ++j) CHECK_EQ(compatible(modes[i], modes[j]), compatible(modes[j], modes[i]));
    // Conversion lattice: S + IX = SIX (p. 803).
    CHECK(join(Mode::S, Mode::IX) == Mode::SIX);
    CHECK(join(Mode::IS, Mode::X) == Mode::X);
    CHECK(join(Mode::IX, Mode::IS) == Mode::IX);
    CHECK(covers(Mode::SIX, Mode::S));
    CHECK(!covers(Mode::S, Mode::IX));
    CHECK(intentionFor(Mode::S) == Mode::IS);
    CHECK(intentionFor(Mode::SIX) == Mode::IX);
}

void testHierarchy() {
    // Figure 21.7 (p. 802): database -> files -> pages -> records.
    const GranularityHierarchy h = GranularityHierarchy::figure217();
    CHECK_EQ(h.root(), std::string("db"));
    CHECK_EQ(join(h.pathFromRoot("r1nj")), std::string("db f1 p1n r1nj"));
    CHECK_EQ(h.levelName("db"), std::string("database"));
    CHECK_EQ(h.levelName("f2"), std::string("file"));
    CHECK_EQ(h.levelName("p21"), std::string("page"));
    CHECK_EQ(h.levelName("r211"), std::string("record"));
    CHECK_EQ(h.children("f1").size(), std::size_t{3});
    CHECK_EQ(h.parent("r211").value_or(""), std::string("p21"));
}

void testProtocolRules() {
    // MGL rules 1-6 (p. 803).
    {
        M m;
        const auto r = m.lock(1, "r111", Mode::S);  // rule 2: root first
        CHECK_EQ(resultOf(r), std::string("Rejected"));
        CHECK_EQ(r.reason.substr(0, 6), std::string("rule 2"));
    }
    {
        M m;
        CHECK_EQ(resultOf(m.lock(1, "db", Mode::IS)), std::string("Granted"));
        const auto r = m.lock(1, "f1", Mode::IX);  // rule 4: parent only IS
        CHECK_EQ(resultOf(r), std::string("Rejected"));
        CHECK_EQ(r.reason.substr(0, 6), std::string("rule 4"));
        CHECK_EQ(resultOf(m.lock(1, "f1", Mode::IS)), std::string("Granted"));  // rule 3 ok
        CHECK_EQ(resultOf(m.lock(1, "p11", Mode::S)), std::string("Granted"));  // rule 3 ok
        const auto r3 = m.lock(1, "r111", Mode::S);  // rule 3: parent held in S, not IS/IX
        CHECK_EQ(r3.reason.substr(0, 6), std::string("rule 3"));
        const auto r4 = m.lock(1, "r111", Mode::X);  // rule 4
        CHECK_EQ(r4.reason.substr(0, 6), std::string("rule 4"));
        // Rule 6: cannot unlock f1 while its child p11 is locked.
        const auto u = m.unlock(1, "f1");
        CHECK_EQ(resultOf(u), std::string("Rejected"));
        CHECK_EQ(u.reason.substr(0, 6), std::string("rule 6"));
        CHECK_EQ(join(m.unlockOrder(1)), std::string("p11 f1 db"));  // bottom-up
        CHECK_EQ(resultOf(m.unlock(1, "p11")), std::string("Granted"));
        // Rule 5: no lock after an unlock (2PL).
        const auto r5 = m.lock(1, "p12", Mode::IS);
        CHECK_EQ(r5.reason.substr(0, 6), std::string("rule 5"));
        CHECK(m.hasUnlocked(1));
    }
    {
        M m;
        CHECK_EQ(resultOf(m.lock(1, "db", Mode::IX)), std::string("Granted"));
        CHECK_EQ(resultOf(m.lock(1, "f1", Mode::S)), std::string("Granted"));    // rule 3: IX parent ok
        CHECK_EQ(resultOf(m.lock(1, "f2", Mode::SIX)), std::string("Granted"));  // rule 4: IX parent ok
        CHECK_EQ(resultOf(m.lock(1, "p21", Mode::X)), std::string("Granted"));   // rule 4: SIX parent ok
        // Rule 1: compatibility (Figure 21.8).
        CHECK_EQ(resultOf(m.lock(2, "db", Mode::IS)), std::string("Granted"));
        CHECK_EQ(resultOf(m.lock(2, "f1", Mode::IS)), std::string("Granted"));   // IS with S
        const auto w = m.lock(2, "f2", Mode::IS);                                 // IS with SIX: compatible
        CHECK_EQ(resultOf(w), std::string("Granted"));
        CHECK_EQ(resultOf(m.lock(3, "db", Mode::S)), std::string("Waiting"));    // S with IX
        CHECK(m.isWaiting(3));
        CHECK_EQ(m.holdersString("db"), std::string("T1:IX T2:IS"));
    }
    {   // Lock conversion within one node.
        M m;
        CHECK_EQ(resultOf(m.lock(1, "db", Mode::IS)), std::string("Granted"));
        CHECK_EQ(resultOf(m.lock(1, "db", Mode::IS)), std::string("AlreadyHeld"));
        CHECK_EQ(resultOf(m.lock(1, "db", Mode::IX)), std::string("Converted"));
        CHECK_EQ(resultOf(m.lock(1, "db", Mode::S)), std::string("Converted"));  // IX + S = SIX
        CHECK(m.heldMode(1, "db") == std::optional<Mode>(Mode::SIX));
        CHECK_EQ(resultOf(m.lock(1, "db", Mode::IS)), std::string("AlreadyHeld"));
    }
}

void testFigure219() {
    // Figure 21.9 (p. 804). T1 updates r111 and r211, T2 updates all records of
    // page p12, T3 reads r11j and the whole file f2. The book prints X(p211);
    // T1's lock is on record r211 (it later issues unlock(r211)).
    const std::vector<std::tuple<TxnId, std::string, std::string>> schedule = {
        {1, "IX", "db"},      {1, "IX", "f1"},      {2, "IX", "db"},      {3, "IS", "db"},
        {3, "IS", "f1"},      {3, "IS", "p11"},     {1, "IX", "p11"},     {1, "X", "r111"},
        {2, "IX", "f1"},      {2, "X", "p12"},      {3, "S", "r11j"},     {1, "IX", "f2"},
        {1, "IX", "p21"},     {1, "X", "r211"},     {1, "unlock", "r211"}, {1, "unlock", "p21"},
        {1, "unlock", "f2"},  {3, "S", "f2"},       {2, "unlock", "p12"}, {2, "unlock", "f1"},
        {2, "unlock", "db"},  {1, "unlock", "r111"}, {1, "unlock", "p11"}, {1, "unlock", "f1"},
        {1, "unlock", "db"},  {3, "unlock", "r11j"}, {3, "unlock", "p11"}, {3, "unlock", "f1"},
        {3, "unlock", "f2"},  {3, "unlock", "db"}};
    auto modeOf = [](const std::string& s) {
        if (s == "IS") return Mode::IS;
        if (s == "IX") return Mode::IX;
        if (s == "S") return Mode::S;
        if (s == "SIX") return Mode::SIX;
        return Mode::X;
    };
    M m;
    int granted = 0;
    for (const auto& op : schedule) {
        const TxnId t = std::get<0>(op);
        const std::string& what = std::get<1>(op);
        const std::string& node = std::get<2>(op);
        const auto r = what == "unlock" ? m.unlock(t, node) : m.lock(t, node, modeOf(what));
        if (r.result == R::Granted) ++granted;
        else CHECK_EQ(what + " " + node + " -> " + M::name(r.result) + " " + r.reason, std::string("granted"));
    }
    CHECK_EQ(granted, 30);  // every operation of the schedule is legal and granted
    CHECK_EQ(m.lockCount(1) + m.lockCount(2) + m.lockCount(3), std::size_t{0});

    // T3's S(f2) conflicts with T1's IX(f2), so it must come after unlock(f2).
    M early;
    early.lock(1, "db", Mode::IX);
    early.lock(1, "f2", Mode::IX);
    early.lock(1, "p21", Mode::IX);
    early.lock(1, "r211", Mode::X);
    early.lock(3, "db", Mode::IS);
    CHECK_EQ(resultOf(early.lock(3, "f2", Mode::S)), std::string("Waiting"));
    early.unlock(1, "r211");
    early.unlock(1, "p21");
    CHECK(early.takeWoken().empty());
    early.unlock(1, "f2");
    const auto w = early.takeWoken();
    CHECK_EQ(w.size(), std::size_t{1});
    CHECK_EQ(w[0].txn, 3);
    CHECK(w[0].mode == Mode::S);
    CHECK(early.heldMode(3, "f2") == std::optional<Mode>(Mode::S));
}

void testIntentionLocksAvoidDescendantScan() {
    // Section 21.5.2 scenario (p. 802).
    {   // T1 X-locks file f1; T2 wants S on record r1nj: blocked at f1 by IS vs X.
        M m;
        const auto t1 = m.lockWithIntentions(1, "f1", Mode::X);
        CHECK_EQ(t1.size(), std::size_t{2});  // IX(db), X(f1)
        CHECK_EQ(join(std::vector<std::string>{m.holdersString("db"), m.holdersString("f1")}),
                 std::string("T1:IX T1:X"));
        const auto t2 = m.lockWithIntentions(2, "r1nj", Mode::S);
        CHECK_EQ(t2.size(), std::size_t{2});  // IS(db) granted, IS(f1) waits
        CHECK_EQ(resultOf(t2.back()), std::string("Waiting"));
        CHECK_EQ(t2.back().reason, std::string("conflicts with T1"));
    }
    {   // Opposite order: T2's IS(f1) makes T1's X(f1) wait without checking descendants.
        M m;
        const auto t2 = m.lockWithIntentions(2, "r1nj", Mode::S);
        CHECK_EQ(t2.size(), std::size_t{4});  // IS(db) IS(f1) IS(p1n) S(r1nj)
        CHECK_EQ(resultOf(t2.back()), std::string("Granted"));
        const auto t1 = m.lockWithIntentions(1, "f1", Mode::X);
        CHECK_EQ(resultOf(t1.back()), std::string("Waiting"));
        m.releaseAll(2);  // unlocks r1nj, p1n, f1, db bottom-up
        const auto w = m.takeWoken();
        CHECK_EQ(w.size(), std::size_t{1});
        CHECK_EQ(w[0].node, std::string("f1"));
        CHECK(m.heldMode(1, "f1") == std::optional<Mode>(Mode::X));
    }
    // Lock plan: intention locks from the root (p. 803).
    M m;
    std::vector<std::string> plan;
    for (const auto& p : m.lockPlan("r211", Mode::X)) plan.push_back(modeName(p.second) + "(" + p.first + ")");
    CHECK_EQ(join(plan), std::string("IX(db) IX(f2) IX(p21) X(r211)"));
    plan.clear();
    for (const auto& p : m.lockPlan("p11", Mode::SIX)) plan.push_back(modeName(p.second) + "(" + p.first + ")");
    CHECK_EQ(join(plan), std::string("IX(db) IX(f1) SIX(p11)"));
}

void testIndexLockCoupling() {
    // Section 21.6 (p. 805), path root -> n1 -> leaf.
    const std::vector<NodeId> path = {"root", "n1", "leaf"};
    CHECK_EQ(join(IndexLockCoupling::search(path)), std::string("S(root) S(n1) U(root) S(leaf) U(n1)"));
    // Conservative insert: n1 not full -> release root; leaf not full -> release n1.
    CHECK_EQ(join(IndexLockCoupling::conservativeInsert(path, {false, false, false})),
             std::string("X(root) X(n1) U(root) X(leaf) U(n1)"));
    // n1 full: the root stays locked until a non-full node (the leaf) is reached.
    CHECK_EQ(join(IndexLockCoupling::conservativeInsert(path, {false, true, false})),
             std::string("X(root) X(n1) X(leaf) U(root) U(n1)"));
    // Optimistic insert: S on the path, X on the leaf; a split upgrades the parent.
    CHECK_EQ(join(IndexLockCoupling::optimisticInsert(path, {false, false, false})),
             std::string("S(root) S(n1) X(leaf)"));
    CHECK_EQ(join(IndexLockCoupling::optimisticInsert(path, {false, false, true})),
             std::string("S(root) S(n1) X(leaf) X(n1)"));
    CHECK_EQ(join(IndexLockCoupling::optimisticInsert(path, {false, true, true})),
             std::string("S(root) S(n1) X(leaf) X(n1) X(root)"));
}

void testPhantomProblem() {
    // Section 21.7.1 (pp. 806-807): T' (T2) sums the salaries of EMPLOYEE
    // records with Dno = 5 while T (T1) inserts a new Dno = 5 employee.

    // Record-level locks only: T2 locks the existing records e1, e2; the new
    // record e3 is a phantom, T1's locks do not conflict with T2's.
    GranularityHierarchy h("db");
    h.addNode("EMPLOYEE", "db");
    h.addNode("page1", "EMPLOYEE");
    h.addNode("e1", "page1");
    h.addNode("e2", "page1");
    M m(h);
    CHECK_EQ(resultOf(m.lockWithIntentions(2, "e1", Mode::S).back()), std::string("Granted"));
    CHECK_EQ(resultOf(m.lockWithIntentions(2, "e2", Mode::S).back()), std::string("Granted"));
    m.addNode("e3", "page1");
    const auto ins = m.lockWithIntentions(1, "e3", Mode::X);  // exclusive lock on the new record (p. 806)
    CHECK_EQ(ins.size(), std::size_t{4});
    CHECK_EQ(resultOf(ins.back()), std::string("Granted"));  // conflict not recognised: phantom

    // Coarse granularity (S on the whole file) does block the insert, at the
    // price of concurrency (Section 21.5.1, p. 801).
    M coarse(h);
    coarse.lockWithIntentions(2, "EMPLOYEE", Mode::S);
    coarse.addNode("e3", "page1");
    CHECK_EQ(resultOf(coarse.lockWithIntentions(1, "e3", Mode::X).back()), std::string("Waiting"));

    // Index locking on Dno (p. 807): T2 read-locks the index entry Dno = 5,
    // T1 must write-lock the same entry before inserting.
    using K = IndexRangeLockManager::Key;
    using IR = IndexRangeLockManager::Result;
    IndexRangeLockManager idx;
    for (K dno : {3, 5, 5, 7}) idx.addKey(dno);
    CHECK(idx.lockRange(2, 5, 5, Mode::S) == IR::Granted);
    CHECK_EQ(idx.keysInRange(5, 5).size(), std::size_t{2});
    CHECK(idx.insert(1, 5) == IR::Waiting);  // phantom conflict detected
    CHECK(idx.insert(3, 6) == IR::Granted);  // Dno = 6 is outside T2's predicate
    CHECK_EQ(idx.keysInRange(5, 5).size(), std::size_t{2});  // T2 re-reads: same set (no phantom)
    CHECK(idx.isWaiting(1));
    CHECK(idx.remove(4, 5) == IR::Waiting);  // deletion needs an exclusive lock too (p. 806)
    idx.releaseAll(2);                        // T2 commits
    const auto w = idx.takeWoken();
    CHECK_EQ(w.size(), std::size_t{1});      // T1's insert goes first (FIFO); T4 waits for T1
    CHECK_EQ(w[0], 1);
    CHECK_EQ(idx.keysInRange(5, 5).size(), std::size_t{3});
    idx.releaseAll(1);
    CHECK_EQ(idx.takeWoken().size(), std::size_t{1});
    CHECK_EQ(idx.keysInRange(5, 5).size(), std::size_t{2});
    CHECK_EQ(idx.keysInRange(0, 100).size(), std::size_t{5});  // 3 5 5 6 7

    // A range predicate 4 <= Dno <= 6 blocks inserts anywhere inside it.
    IndexRangeLockManager r2;
    CHECK(r2.lockRange(1, 4, 6, Mode::S) == IR::Granted);
    CHECK(r2.lockRange(2, 6, 9, Mode::S) == IR::Granted);  // S/S compatible
    CHECK(r2.insert(3, 4) == IR::Waiting);
    CHECK(r2.insert(4, 10) == IR::Granted);
    CHECK_EQ(r2.conflictingHolders(5, 6, 6, Mode::X).size(), std::size_t{2});
}

}  // namespace

int main() {
    testCompatibilityMatrix();
    testHierarchy();
    testProtocolRules();
    testFigure219();
    testIntentionLocksAvoidDescendantScan();
    testIndexLockCoupling();
    testPhantomProblem();
    return testing::summary("multigranularity_locking");
}
