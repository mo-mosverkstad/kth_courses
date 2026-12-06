// Tests for optimistic_validation.cpp. Book cases follow Elmasri & Navathe,
// 7th ed., Section 21.4.1 (pp. 798-799); the book states the three phases and
// the three validation conditions but gives no worked schedule, so each case
// is a minimal schedule exercising one condition. Systematic cases replay
// random interleavings; the restart experiment is a helper NOT from the book.
#include "../optimistic_validation.cpp"

#include "testing.cpp"

#include <iostream>
#include <random>

using namespace dbbook::occ;

static TxnInfo txn(int startRead, int endRead, int startWrite, int endWrite, std::set<std::string> rs,
                   std::set<std::string> ws) {
    TxnInfo t;
    t.startRead = startRead;
    t.endRead = endRead;
    t.startWrite = startWrite;
    t.endWrite = endWrite;
    t.read_set = std::move(rs);
    t.write_set = std::move(ws);
    return t;
}

static bool hasCycle(const std::set<std::pair<int, int>>& edges) {
    // Repeatedly remove nodes without incoming edges (Kahn); a cycle remains if any edge is left.
    std::set<std::pair<int, int>> e = edges;
    bool removed = true;
    while (removed && !e.empty()) {
        removed = false;
        std::set<int> nodes, withIncoming;
        for (const auto& x : e) {
            nodes.insert(x.first);
            nodes.insert(x.second);
            withIncoming.insert(x.second);
        }
        for (int n : nodes) {
            if (withIncoming.count(n)) continue;
            for (auto it = e.begin(); it != e.end();) {
                if (it->first == n) {
                    it = e.erase(it);
                    removed = true;
                } else {
                    ++it;
                }
            }
        }
    }
    return !e.empty();
}

struct Op {
    int txn;
    char kind;  // 'r', 'w', 'c'
    std::string item;
    int value;
};

static std::vector<Op> randomInterleaving(std::mt19937& rng, int nTxns, int maxOps) {
    const std::vector<std::string> items{"X", "Y", "Z"};
    std::vector<std::vector<Op>> programs(static_cast<std::size_t>(nTxns));
    for (int t = 1; t <= nTxns; ++t) {
        const int k = 1 + static_cast<int>(rng() % static_cast<unsigned>(maxOps));
        for (int i = 0; i < k; ++i) {
            const std::string& x = items[rng() % items.size()];
            programs[t - 1].push_back(Op{t, (rng() % 2) ? 'r' : 'w', x, t * 100 + i});
        }
        programs[t - 1].push_back(Op{t, 'c', "", 0});
    }
    std::vector<Op> out;
    std::vector<std::size_t> pc(programs.size(), 0);
    for (;;) {
        std::vector<std::size_t> open;
        for (std::size_t t = 0; t < programs.size(); ++t)
            if (pc[t] < programs[t].size()) open.push_back(t);
        if (open.empty()) break;
        const std::size_t t = open[rng() % open.size()];
        out.push_back(programs[t][pc[t]++]);
    }
    return out;
}

int main() {
    // =====================================================================
    // Three phases (p. 798): updates go to local copies during the read phase
    // and reach the database only in the write phase.
    // =====================================================================
    {
        ValidationScheduler s;
        s.setInitialValue("X", 1);
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t1, "X", 5);
        CHECK_EQ(s.read_item(t1, "X"), 5);  // own local copy
        CHECK_EQ(s.read_item(t2, "X"), 1);  // database unchanged
        CHECK_EQ(s.value("X"), 1);
        ValidationResult v = s.validate(t1);
        CHECK(v.valid);
        CHECK(s.phase(t1) == Phase::Validated);
        CHECK_EQ(s.value("X"), 1);  // still not written
        s.writePhase(t1);
        CHECK(s.phase(t1) == Phase::Committed);
        CHECK_EQ(s.value("X"), 5);
        const TxnInfo& i1 = s.info(t1);
        CHECK(i1.startRead < i1.endRead && i1.endRead < i1.startWrite && i1.startWrite < i1.endWrite);
        CHECK_EQ(i1.write_set.count("X"), std::size_t{1});
        CHECK_EQ(i1.read_set.count("X"), std::size_t{1});
    }

    // =====================================================================
    // Validation conditions (p. 799), Ti validated against Tj.
    // =====================================================================
    {
        // Condition 1: Tj completes its write phase before Ti starts its read phase.
        ValidationScheduler s;
        const int t1 = s.begin();
        s.write_item(t1, "X", 1);
        CHECK(s.commit(t1));
        const int t2 = s.begin();
        s.read_item(t2, "X");
        s.write_item(t2, "X", 2);
        ValidationResult v = s.validate(t2);
        CHECK(v.valid);
        CHECK_EQ(v.checks.size(), std::size_t{1});
        CHECK_EQ(v.checks[0].first, t1);
        CHECK_EQ(v.checks[0].second, 1);
    }
    {
        // Condition 2: Tj overlaps Ti's read phase but completes its write phase
        // before Ti writes, and Ti read nothing Tj wrote (a blind write of the
        // same item X is allowed).
        ValidationScheduler s;
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t1, "X", 1);
        CHECK(s.commit(t1));
        s.read_item(t2, "Y");
        s.write_item(t2, "X", 2);
        ValidationResult v = s.validate(t2);
        CHECK(v.valid);
        CHECK_EQ(v.checks[0].second, 2);
        s.writePhase(t2);
        CHECK_EQ(s.value("X"), 2);  // Ti's write follows Tj's
    }
    {
        // Condition 3: Tj is in its validation phase (write phase not done);
        // Ti's read and write sets avoid write_set(Tj) and Tj ended its read
        // phase first.
        ValidationScheduler s;
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t1, "X", 1);
        CHECK(s.validate(t1).valid);  // T1 validated, write phase pending
        s.read_item(t2, "Y");
        s.write_item(t2, "Z", 2);
        ValidationResult v = s.validate(t2);
        CHECK(v.valid);
        CHECK_EQ(v.checks[0].first, t1);
        CHECK_EQ(v.checks[0].second, 3);
        s.writePhase(t2);
        s.writePhase(t1);
        CHECK_EQ(s.value("X"), 1);
        CHECK_EQ(s.value("Z"), 2);
    }
    {
        // No condition holds: Ti read X before the overlapping Tj wrote X, so
        // Ti is aborted and restarted later; the restarted Ti passes condition 1.
        ValidationScheduler s;
        s.setInitialValue("X", 10);
        const int t1 = s.begin(), t2 = s.begin();
        CHECK_EQ(s.read_item(t2, "X"), 10);
        s.write_item(t1, "X", 20);
        CHECK(s.commit(t1));
        s.write_item(t2, "X", 11);  // based on the stale X = 10: a lost update
        ValidationResult v = s.validate(t2);
        CHECK(!v.valid);
        CHECK_EQ(v.failedAgainst, t1);
        CHECK_EQ(v.checks[0].second, 0);
        CHECK(s.phase(t2) == Phase::Aborted);
        CHECK_EQ(s.value("X"), 20);  // the discarded local copy never reached the database
        const int t3 = s.restart(t2);
        const int x = s.read_item(t3, "X");
        s.write_item(t3, "X", x + 1);
        CHECK(s.commit(t3));
        CHECK_EQ(s.value("X"), 21);
    }
    {
        // Condition 3 fails on a write-write overlap with a Tj that has not
        // finished writing; conditions 1 and 2 need Tj's write phase to be done.
        ValidationScheduler s;
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t1, "X", 1);
        CHECK(s.validate(t1).valid);
        s.write_item(t2, "X", 2);
        ValidationResult v = s.validate(t2);
        CHECK(!v.valid);
        CHECK_EQ(v.failedAgainst, t1);
    }
    {
        // The conditions on hand-built phase times, checked in the book's order.
        // Both 1 and 3 hold -> 1 is reported (it is checked first).
        CHECK_EQ(ValidationScheduler::validationCondition(txn(10, 12, 0, 0, {"X"}, {"Z"}),
                                                          txn(1, 2, 3, 4, {}, {"Y"})),
                 1);
        // Both 2 and 3 hold -> 2.
        CHECK_EQ(ValidationScheduler::validationCondition(txn(10, 12, 0, 0, {"X"}, {"Z"}),
                                                          txn(5, 9, 10, 11, {}, {"Y"})),
                 2);
        // Condition 2 with a known start of Ti's write phase.
        CHECK_EQ(ValidationScheduler::validationCondition(txn(10, 12, 13, 14, {"X"}, {"Y"}),
                                                          txn(5, 9, 10, 11, {}, {"Y"})),
                 2);
        CHECK_EQ(ValidationScheduler::validationCondition(txn(10, 12, 0, 0, {"X"}, {"Z"}),
                                                          txn(5, 9, 0, 0, {}, {"Y"})),
                 3);
        // Read_set(Ti) meets write_set(Tj): only condition 1 can save Ti.
        CHECK_EQ(ValidationScheduler::validationCondition(txn(10, 12, 0, 0, {"Y"}, {}),
                                                          txn(5, 9, 10, 11, {}, {"Y"})),
                 0);
        CHECK_EQ(ValidationScheduler::validationCondition(txn(10, 12, 0, 0, {"Y"}, {}),
                                                          txn(1, 2, 3, 4, {}, {"Y"})),
                 1);
        // Condition 3 needs Tj to complete its read phase before Ti does.
        CHECK_EQ(ValidationScheduler::validationCondition(txn(10, 12, 0, 0, {"X"}, {}),
                                                          txn(5, 13, 0, 0, {}, {"Y"})),
                 0);
    }

    // =====================================================================
    // Systematic (p. 799): random interleavings of 3 transactions; each
    // transaction validates at its commit, failed ones restart after the
    // interleaving. The database accesses of the committed transactions form a
    // conflict-serializable schedule whose serial order is the validation order,
    // and the final database equals the serial execution in that order.
    // =====================================================================
    {
        std::mt19937 rng(1351);
        int runs = 0, serializable = 0, orderOk = 0, valuesOk = 0, allCommitted = 0;
        int failures = 0;
        std::map<int, int> conditionSeen;
        for (int iter = 0; iter < 400; ++iter) {
            const std::vector<Op> in = randomInterleaving(rng, 3, 3);
            ValidationScheduler s;
            std::map<int, int> idOf;  // logical -> current id
            std::map<int, std::vector<Op>> program;
            for (const Op& op : in) program[op.txn].push_back(op);
            std::vector<int> toRestart;
            auto run = [&](const Op& op) {
                const int id = idOf[op.txn];
                if (op.kind == 'r') s.read_item(id, op.item);
                else if (op.kind == 'w') s.write_item(id, op.item, op.value);
                else {
                    ValidationResult v = s.validate(id);
                    for (const auto& c : v.checks) ++conditionSeen[c.second];
                    if (v.valid) s.writePhase(id);
                    else {
                        ++failures;
                        toRestart.push_back(op.txn);
                    }
                }
            };
            for (const Op& op : in) {
                if (!idOf.count(op.txn)) idOf[op.txn] = s.begin();
                run(op);
            }
            for (int L : toRestart) {  // restarted later, one after another
                idOf[L] = s.restart(idOf[L]);
                for (const Op& op : program[L]) run(op);
            }
            ++runs;
            std::set<int> committed;
            for (const auto& e : idOf)
                if (s.phase(e.second) == Phase::Committed) committed.insert(e.second);
            if (committed.size() == 3u) ++allCommitted;
            // Precedence graph of the committed database accesses.
            std::vector<Access> h;
            for (const Access& a : s.history())
                if (committed.count(a.txn)) h.push_back(a);
            std::set<std::pair<int, int>> edges;
            for (std::size_t i = 0; i < h.size(); ++i)
                for (std::size_t j = i + 1; j < h.size(); ++j)
                    if (h[i].txn != h[j].txn && h[i].item == h[j].item && (h[i].write || h[j].write))
                        edges.insert({h[i].txn, h[j].txn});
            if (!hasCycle(edges)) ++serializable;
            bool order = true;
            for (const auto& e : edges)
                if (s.info(e.first).endRead >= s.info(e.second).endRead) order = false;
            if (order) ++orderOk;
            // Serial execution in validation order (order of endRead).
            std::map<int, int> byValidation;  // endRead -> logical
            for (const auto& e : idOf)
                if (committed.count(e.second)) byValidation[s.info(e.second).endRead] = e.first;
            std::map<std::string, int> db;
            for (const auto& e : byValidation)
                for (const Op& op : program[e.second])
                    if (op.kind == 'w') db[op.item] = op.value;
            bool same = true;
            for (const std::string x : {"X", "Y", "Z"})
                if (s.value(x) != db[x]) same = false;
            if (same) ++valuesOk;
        }
        CHECK_EQ(allCommitted, runs);
        CHECK_EQ(serializable, runs);
        CHECK_EQ(orderOk, runs);
        CHECK_EQ(valuesOk, runs);
        CHECK(failures > 0);
        CHECK(conditionSeen[1] > 0);
        CHECK(conditionSeen[2] > 0);
        CHECK(conditionSeen[0] > 0);
    }

    // Condition 3 in random runs: transactions validate at commit but the write
    // phase is deferred until the next operation, so others can validate
    // against a Tj in its validation phase.
    {
        std::mt19937 rng(98);
        int runs = 0, serializable = 0, cond3 = 0;
        for (int iter = 0; iter < 400; ++iter) {
            const std::vector<Op> in = randomInterleaving(rng, 3, 3);
            ValidationScheduler s;
            std::map<int, int> idOf;
            int deferred = 0;
            for (const Op& op : in) {
                if (!idOf.count(op.txn)) idOf[op.txn] = s.begin();
                const int id = idOf[op.txn];
                if (s.phase(id) == Phase::Aborted) continue;
                if (op.kind == 'r') s.read_item(id, op.item);
                else if (op.kind == 'w') s.write_item(id, op.item, op.value);
                else {
                    ValidationResult v = s.validate(id);
                    for (const auto& c : v.checks)
                        if (c.second == 3) ++cond3;
                    if (deferred) s.writePhase(deferred);
                    deferred = v.valid ? id : 0;
                    continue;
                }
                if (deferred) {
                    s.writePhase(deferred);
                    deferred = 0;
                }
            }
            if (deferred) s.writePhase(deferred);
            ++runs;
            std::set<int> committed;
            for (const auto& e : idOf)
                if (s.phase(e.second) == Phase::Committed) committed.insert(e.second);
            std::vector<Access> h;
            for (const Access& a : s.history())
                if (committed.count(a.txn)) h.push_back(a);
            std::set<std::pair<int, int>> edges;
            for (std::size_t i = 0; i < h.size(); ++i)
                for (std::size_t j = i + 1; j < h.size(); ++j)
                    if (h[i].txn != h[j].txn && h[i].item == h[j].item && (h[i].write || h[j].write))
                        edges.insert({h[i].txn, h[j].txn});
            if (!hasCycle(edges)) ++serializable;
        }
        CHECK_EQ(serializable, runs);
        CHECK(cond3 > 0);
    }

    // =====================================================================
    // Restart experiment (helper NOT from the book): optimistic control works
    // well with little interference and badly with much (p. 799).
    // =====================================================================
    {
        const ExperimentResult low = ValidationScheduler::restartExperiment(200, 4, 1000, 4, 1);
        const ExperimentResult high = ValidationScheduler::restartExperiment(200, 4, 2, 4, 1);
        std::cout << "  restart experiment: low conflict " << low.restarts << " restarts, high conflict "
                  << high.restarts << " restarts (200 transactions each)\n";
        CHECK_EQ(low.committed, 200);
        CHECK_EQ(high.committed, 200);
        CHECK(high.restarts > 5 * low.restarts);
        CHECK(high.restarts > 100);
    }

    return testing::summary("optimistic_validation");
}
