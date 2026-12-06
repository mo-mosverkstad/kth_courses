// Tests for timestamp_ordering.cpp. Book cases follow the rules of Elmasri &
// Navathe, 7th ed., Section 21.2 (the book states the rules but gives no worked
// schedule, so each case is a minimal schedule exercising one rule, citing the
// printed page). Systematic cases replay random interleavings.
#include "../timestamp_ordering.cpp"

#include "testing.cpp"

#include <random>

using namespace dbbook::tso;

// Precedence graph (Algorithm 20.1, p. 767) of a schedule: edge Ti -> Tj when
// an operation of Ti precedes a conflicting operation of Tj (same item, at
// least one write). Nodes are timestamps.
static std::set<std::pair<int, int>> precedenceEdges(const std::vector<ScheduleEvent>& s) {
    std::set<std::pair<int, int>> edges;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i].type != EventType::Read && s[i].type != EventType::Write) continue;
        for (std::size_t j = i + 1; j < s.size(); ++j) {
            if (s[j].type != EventType::Read && s[j].type != EventType::Write) continue;
            if (s[i].ts == s[j].ts || s[i].item != s[j].item) continue;
            if (s[i].type == EventType::Write || s[j].type == EventType::Write)
                edges.insert({s[i].ts, s[j].ts});
        }
    }
    return edges;
}

static bool hasCycle(const std::set<std::pair<int, int>>& edges) {
    std::map<int, std::vector<int>> adj;
    for (const auto& e : edges) adj[e.first].push_back(e.second);
    std::map<int, int> color;  // 0 white, 1 grey, 2 black
    bool cyclic = false;
    std::vector<std::pair<int, std::size_t>> stack;
    for (const auto& n : adj) {
        if (color[n.first] != 0) continue;
        stack.push_back({n.first, 0});
        color[n.first] = 1;
        while (!stack.empty() && !cyclic) {
            auto& top = stack.back();
            auto& succ = adj[top.first];
            if (top.second < succ.size()) {
                const int v = succ[top.second++];
                if (color[v] == 1) cyclic = true;
                else if (color[v] == 0) {
                    color[v] = 1;
                    stack.push_back({v, 0});
                }
            } else {
                color[top.first] = 2;
                stack.pop_back();
            }
        }
    }
    return cyclic;
}

// Every edge goes from a smaller to a larger timestamp, i.e. the equivalent
// serial order is the timestamp order (p. 793).
static bool edgesFollowTimestampOrder(const std::set<std::pair<int, int>>& edges) {
    for (const auto& e : edges)
        if (e.first >= e.second) return false;
    return true;
}

// The input interleaving read as a schedule, with TS(Ti) = i (no protocol applied).
static std::vector<ScheduleEvent> asSchedule(const std::vector<Operation>& ops) {
    std::vector<ScheduleEvent> s;
    for (const Operation& op : ops) {
        EventType t = op.type == OpType::Read ? EventType::Read
                      : op.type == OpType::Write ? EventType::Write : EventType::Commit;
        s.push_back(ScheduleEvent{t, op.txn, op.txn, op.item});
    }
    return s;
}

// Strict schedule (Section 20.4.2, p. 762): no transaction reads or writes X
// after another transaction wrote X until that writer commits or aborts.
static bool isStrict(const std::vector<ScheduleEvent>& s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i].type != EventType::Write) continue;
        for (std::size_t j = i + 1; j < s.size(); ++j) {
            if (s[j].ts == s[i].ts && (s[j].type == EventType::Commit || s[j].type == EventType::Abort)) break;
            if (s[j].ts != s[i].ts && s[j].item == s[i].item &&
                (s[j].type == EventType::Read || s[j].type == EventType::Write))
                return false;
        }
    }
    return true;
}

static std::vector<Operation> randomInterleaving(std::mt19937& rng, int nTxns, int maxOps) {
    const std::vector<std::string> items{"X", "Y", "Z"};
    std::vector<std::vector<Operation>> programs(static_cast<std::size_t>(nTxns));
    for (int t = 1; t <= nTxns; ++t) {
        const int k = 1 + static_cast<int>(rng() % static_cast<unsigned>(maxOps));
        for (int i = 0; i < k; ++i) {
            const std::string& x = items[rng() % items.size()];
            if (rng() % 2) programs[t - 1].push_back(readOp(t, x));
            else programs[t - 1].push_back(writeOp(t, x, t * 100 + i));
        }
        programs[t - 1].push_back(commitOp(t));
    }
    std::vector<Operation> out;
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
    // Section 21.2.1 (p. 793): counter-based timestamps 1, 2, 3, ...
    // =====================================================================
    {
        TimestampOrderingScheduler s;
        CHECK_EQ(s.begin(), 1);
        CHECK_EQ(s.begin(), 2);
        CHECK_EQ(s.begin(), 3);
        CHECK_EQ(s.read_TS("X"), 0);
        CHECK_EQ(s.write_TS("X"), 0);
    }

    // =====================================================================
    // Basic TO, rule 2(b) (p. 794): read executes and read_TS(X) becomes the
    // larger of TS(T) and the current read_TS(X).
    // =====================================================================
    {
        TimestampOrderingScheduler s;
        s.setInitialValue("X", 7);
        const int t1 = s.begin(), t2 = s.begin();
        OpResult r = s.read_item(t2, "X");
        CHECK(r.outcome == Outcome::Executed);
        CHECK_EQ(r.value, 7);
        CHECK_EQ(s.read_TS("X"), 2);
        CHECK(s.read_item(t1, "X").outcome == Outcome::Executed);  // write_TS(X) = 0 <= 1
        CHECK_EQ(s.read_TS("X"), 2);                                // max(1, 2) stays 2
    }

    // Rule 1(b) (p. 794): write executes and write_TS(X) = TS(T).
    {
        TimestampOrderingScheduler s;
        const int t1 = s.begin();
        CHECK(s.write_item(t1, "X", 5).outcome == Outcome::Executed);
        CHECK_EQ(s.write_TS("X"), 1);
        CHECK_EQ(s.value("X"), 5);
    }

    // Rule 1(a) (p. 794): a late write after a younger read is rejected and T
    // is aborted and rolled back.
    {
        TimestampOrderingScheduler s;
        const int t1 = s.begin(), t2 = s.begin();
        s.read_item(t2, "X");
        OpResult r = s.write_item(t1, "X", 5);
        CHECK(r.outcome == Outcome::Rejected);
        CHECK_EQ(r.aborted.size(), std::size_t{1});
        CHECK_EQ(r.aborted[0], t1);
        CHECK(s.state(t1) == TxnState::Aborted);
        CHECK_EQ(s.write_TS("X"), 0);
        CHECK_EQ(toString(s.schedule()), std::string("r2(X); a1;"));
    }

    // Rule 1(a) (p. 794): a late write after a younger write is rejected.
    {
        TimestampOrderingScheduler s;
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t2, "X", 20);
        CHECK(s.write_item(t1, "X", 10).outcome == Outcome::Rejected);
        CHECK_EQ(s.value("X"), 20);
        CHECK_EQ(s.write_TS("X"), 2);
    }

    // Rule 2(a) (p. 794): a late read after a younger write is rejected.
    {
        TimestampOrderingScheduler s;
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t2, "X", 20);
        CHECK(s.read_item(t1, "X").outcome == Outcome::Rejected);
        CHECK(s.state(t1) == TxnState::Aborted);
        CHECK(s.state(t2) == TxnState::Active);
    }

    // =====================================================================
    // Cascading rollback under basic TO (p. 794): T1 is rolled back, T2 used a
    // value written by T1, T3 used a value written by T2.
    // =====================================================================
    {
        TimestampOrderingScheduler s;
        s.setInitialValue("X", 1);
        s.setInitialValue("Y", 2);
        const int t1 = s.begin(), t2 = s.begin(), t3 = s.begin();
        s.write_item(t1, "X", 10);
        CHECK_EQ(s.read_item(t2, "X").value, 10);  // T2 reads from T1 (dirty read allowed)
        s.write_item(t2, "Y", 20);
        CHECK_EQ(s.read_item(t3, "Y").value, 20);  // T3 reads from T2
        OpResult r = s.read_item(t1, "Y");          // write_TS(Y) = 2 > 1 -> rule 2(a)
        CHECK(r.outcome == Outcome::Rejected);
        CHECK_EQ(r.aborted.size(), std::size_t{3});
        CHECK_EQ(r.aborted[0], t1);
        CHECK_EQ(r.aborted[1], t2);
        CHECK_EQ(r.aborted[2], t3);
        CHECK_EQ(s.value("X"), 1);  // writes of T1 and T2 undone
        CHECK_EQ(s.value("Y"), 2);
        CHECK_EQ(toString(s.schedule()), std::string("w1(X); r2(X); w2(Y); r3(Y); a1; a2; a3;"));
    }

    // Basic TO schedules are not guaranteed recoverable (p. 794): T2 read from
    // T1 and committed before T1 is rolled back.
    {
        TimestampOrderingScheduler s;
        const int t1 = s.begin(), t2 = s.begin(), t3 = s.begin();
        s.write_item(t1, "X", 10);
        s.read_item(t2, "X");
        s.commit(t2);
        s.read_item(t3, "Y");
        CHECK(s.write_item(t1, "Y", 1).outcome == Outcome::Rejected);  // read_TS(Y) = 3 > 1
        CHECK_EQ(s.unrecoverable().size(), std::size_t{1});
        CHECK_EQ(s.unrecoverable()[0], t2);
        CHECK(s.state(t2) == TxnState::Committed);
    }

    // =====================================================================
    // Replay with resubmission under a new timestamp (p. 794). The interleaving
    // is the lost update problem (Section 20.1.3, p. 750): T1's late write is
    // rejected, T1 is resubmitted as TS 3 and then succeeds.
    // =====================================================================
    {
        TimestampOrderingScheduler s;
        std::vector<Operation> in{readOp(1, "X"), readOp(2, "X"),     writeOp(2, "X", 2),
                                  commitOp(2),    writeOp(1, "X", 1), commitOp(1)};
        ReplayResult r = s.replay(in);
        CHECK_EQ(toString(r.schedule), std::string("r1(X); r2(X); w2(X); c2; a1; r3(X); w3(X); c3;"));
        CHECK_EQ(r.restarts, 1);
        CHECK_EQ(r.aborts.size(), std::size_t{1});
        CHECK_EQ(r.aborts[0].first, 1);
        CHECK_EQ(r.aborts[0].second, 1);
        CHECK_EQ(r.committedTS.at(1), 3);
        CHECK_EQ(r.committedTS.at(2), 2);
        CHECK_EQ(r.count(Outcome::Rejected), std::size_t{1});
        CHECK_EQ(r.count(Outcome::Executed), std::size_t{7});
        CHECK_EQ(s.value("X"), 1);
        CHECK(!r.stuck);
    }

    // =====================================================================
    // Strict TO (p. 794): r2(X) with TS(T2) > write_TS(X) is delayed until the
    // writer T1 commits; basic TO lets the dirty read through.
    // =====================================================================
    {
        std::vector<Operation> in{writeOp(1, "X", 5), readOp(2, "X"), writeOp(2, "Y", 6), commitOp(1),
                                  commitOp(2)};
        TimestampOrderingScheduler basic(Protocol::BasicTO);
        ReplayResult b = basic.replay(in);
        CHECK_EQ(toString(b.schedule), std::string("w1(X); r2(X); w2(Y); c1; c2;"));
        CHECK(!isStrict(b.schedule));

        TimestampOrderingScheduler strict(Protocol::StrictTO);
        ReplayResult r = strict.replay(in);
        CHECK_EQ(toString(r.schedule), std::string("w1(X); c1; r2(X); w2(Y); c2;"));
        CHECK(isStrict(r.schedule));
        CHECK_EQ(r.count(Outcome::Delayed), std::size_t{2});  // r2(X), then w2(Y) queued behind it
        CHECK_EQ(r.restarts, 0);
    }

    // Strict TO: the delayed reader proceeds when the writer aborts, and sees
    // the value from before the rolled back write.
    {
        TimestampOrderingScheduler s(Protocol::StrictTO);
        s.setInitialValue("X", 3);
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t1, "X", 5);
        CHECK(s.read_item(t2, "X").outcome == Outcome::Delayed);
        CHECK(s.write_item(t2, "X", 9).outcome == Outcome::Delayed);
        s.abort(t1);
        OpResult r = s.read_item(t2, "X");
        CHECK(r.outcome == Outcome::Executed);
        CHECK_EQ(r.value, 3);
        // An older transaction is never delayed by a younger writer: it is
        // rejected by the basic rule instead (so strict TO has no deadlock, p. 795).
        const int t3 = s.begin();
        s.write_item(t3, "Y", 1);
        const int t4 = s.begin();
        s.write_item(t4, "Y", 2);  // TS 4 > write_TS(Y) = 3, T3 active -> delayed
        CHECK_EQ(s.write_TS("Y"), 3);
        CHECK(s.read_item(t2, "Y").outcome == Outcome::Rejected);  // TS 2 < write_TS(Y)
    }

    // =====================================================================
    // Thomas's write rule (p. 795), the three cases.
    // =====================================================================
    {
        // Case 1: read_TS(X) > TS(T) -> abort and roll back T, reject.
        TimestampOrderingScheduler s(Protocol::ThomasWriteRule);
        const int t1 = s.begin(), t2 = s.begin();
        s.read_item(t2, "X");
        CHECK(s.write_item(t1, "X", 1).outcome == Outcome::Rejected);
        CHECK(s.state(t1) == TxnState::Aborted);
    }
    {
        // Case 2: write_TS(X) > TS(T) -> obsolete write ignored, T continues.
        TimestampOrderingScheduler s(Protocol::ThomasWriteRule);
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t2, "X", 20);
        CHECK(s.write_item(t1, "X", 10).outcome == Outcome::Ignored);
        CHECK(s.state(t1) == TxnState::Active);
        CHECK_EQ(s.value("X"), 20);
        CHECK_EQ(s.write_TS("X"), 2);
        CHECK_EQ(toString(s.schedule()), std::string("w2(X);"));
    }
    {
        // Case 3: neither -> execute and set write_TS(X) = TS(T).
        TimestampOrderingScheduler s(Protocol::ThomasWriteRule);
        const int t1 = s.begin(), t2 = s.begin();
        s.write_item(t1, "X", 10);
        CHECK(s.write_item(t2, "X", 20).outcome == Outcome::Executed);
        CHECK_EQ(s.write_TS("X"), 2);
    }
    {
        // Thomas's rule does not enforce conflict serializability (p. 795): it
        // accepts r1(X); w2(X); c2; w1(X); c1, whose precedence graph has the
        // cycle T1 -> T2 -> T1, while basic TO rejects w1(X).
        std::vector<Operation> in{readOp(1, "X"), writeOp(2, "X", 2), commitOp(2), writeOp(1, "X", 1),
                                  commitOp(1)};
        CHECK(hasCycle(precedenceEdges(asSchedule(in))));
        TimestampOrderingScheduler thomas(Protocol::ThomasWriteRule);
        ReplayResult t = thomas.replay(in);
        CHECK_EQ(t.restarts, 0);
        CHECK_EQ(t.count(Outcome::Ignored), std::size_t{1});
        CHECK_EQ(toString(t.schedule), std::string("r1(X); w2(X); c2; c1;"));
        CHECK_EQ(thomas.value("X"), 2);
        TimestampOrderingScheduler basic(Protocol::BasicTO);
        ReplayResult b = basic.replay(in);
        CHECK_EQ(b.restarts, 1);
        CHECK_EQ(toString(b.schedule), std::string("r1(X); w2(X); c2; a1; r3(X); w3(X); c3;"));
    }

    // =====================================================================
    // Systematic (p. 794): for random interleavings of 3 transactions over
    // X, Y, Z, the committed projection of every schedule produced is conflict
    // serializable with serial order = timestamp order; strict TO produces
    // strict schedules without cascading rollback; with resubmission every
    // transaction eventually commits; final values equal those of the serial
    // execution in timestamp order (last committed writer of each item).
    // =====================================================================
    {
        std::mt19937 rng(20642);
        const Protocol protocols[] = {Protocol::BasicTO, Protocol::StrictTO, Protocol::ThomasWriteRule};
        int runs = 0, serializable = 0, tsOrder = 0, allCommitted = 0, finalValuesOk = 0, notStuck = 0;
        int strictRuns = 0, strictOk = 0, strictNoCascade = 0;
        int basicCascades = 0, strictDelays = 0, thomasIgnored = 0, inputNotSerializable = 0;
        for (int iter = 0; iter < 300; ++iter) {
            const std::vector<Operation> in = randomInterleaving(rng, 3, 3);
            const bool inputCyclic = hasCycle(precedenceEdges(asSchedule(in)));
            if (inputCyclic) ++inputNotSerializable;
            for (Protocol p : protocols) {
                TimestampOrderingScheduler s(p);
                ReplayResult r = s.replay(in);
                ++runs;
                const auto edges = precedenceEdges(r.committed);
                if (!hasCycle(edges)) ++serializable;
                if (edgesFollowTimestampOrder(edges)) ++tsOrder;
                if (r.committedTS.size() == 3u) ++allCommitted;
                if (!r.stuck) ++notStuck;
                // Final value of each item = value of the committed write with largest TS.
                bool ok = true;
                for (const std::string x : {"X", "Y", "Z"}) {
                    int bestTs = 0, expect = 0;
                    for (const LogEntry& e : r.log)
                        if (e.op.type == OpType::Write && e.op.item == x && e.outcome == Outcome::Executed &&
                            s.state(e.ts) == TxnState::Committed && e.ts >= bestTs) {  // last write of the largest TS
                            bestTs = e.ts;
                            expect = e.op.value;
                        }
                    if (s.value(x) != expect) ok = false;
                }
                if (ok) ++finalValuesOk;
                if (p == Protocol::BasicTO) basicCascades += r.cascadedAborts;
                if (p == Protocol::StrictTO) {
                    ++strictRuns;
                    if (isStrict(r.schedule)) ++strictOk;
                    if (r.cascadedAborts == 0 && r.unrecoverable.empty()) ++strictNoCascade;
                    strictDelays += static_cast<int>(r.count(Outcome::Delayed));
                }
                if (p == Protocol::ThomasWriteRule) thomasIgnored += static_cast<int>(r.count(Outcome::Ignored));
            }
        }
        CHECK_EQ(serializable, runs);
        CHECK_EQ(tsOrder, runs);
        CHECK_EQ(allCommitted, runs);
        CHECK_EQ(notStuck, runs);
        CHECK_EQ(finalValuesOk, runs);
        CHECK_EQ(strictOk, strictRuns);
        CHECK_EQ(strictNoCascade, strictRuns);
        CHECK(basicCascades > 0);   // basic TO does suffer cascading rollback
        CHECK(strictDelays > 0);    // strict TO did have to wait
        CHECK(thomasIgnored > 0);   // obsolete writes did occur
        CHECK(inputNotSerializable > 0);
    }

    // Basic TO never lets a non-conflict-serializable interleaving through
    // unchanged: if no transaction is aborted, the input itself is conflict
    // serializable in timestamp order.
    {
        std::mt19937 rng(7);
        int accepted = 0, acceptedSerializable = 0;
        for (int iter = 0; iter < 500; ++iter) {
            const std::vector<Operation> in = randomInterleaving(rng, 3, 3);
            TimestampOrderingScheduler s(Protocol::BasicTO);
            ReplayResult r = s.replay(in);
            if (r.restarts != 0) continue;
            ++accepted;
            // Without aborts each transaction kept its first timestamp.
            std::vector<ScheduleEvent> input = asSchedule(in);
            for (ScheduleEvent& e : input) e.ts = r.committedTS.at(e.txn);
            const auto edges = precedenceEdges(input);
            if (!hasCycle(edges) && edgesFollowTimestampOrder(edges)) ++acceptedSerializable;
        }
        CHECK(accepted > 0);
        CHECK_EQ(acceptedSerializable, accepted);
    }

    return testing::summary("timestamp_ordering");
}
