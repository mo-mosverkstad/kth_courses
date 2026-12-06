// ============================================================================
// active_rules.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 26, Section 26.1 "Active Database Concepts and Triggers"
//     (printed pages 963-974).
//
// Implemented algorithms (with printed-page citations):
//   - Event-Condition-Action (ECA) model: events (INSERT/DELETE/UPDATE, with
//     UPDATE OF <attrs>), optional condition over OLD/NEW, action
//                                          Section 26.1.1 (pp. 963-967)  Trigger/RuleEngine
//   - Row-level (FOR EACH ROW) vs statement-level triggers, transition tables
//     INSERTED/DELETED/NEW-UPDATED/OLD-UPDATED
//                                          Sections 26.1.1/26.1.3 (pp. 966, 970-972)
//   - BEFORE / AFTER timing
//                                          Section 26.1.2 (p. 968)
//   - Immediate / deferred (conflict set, PROCESS RULES) / detached
//     consideration & execution
//                                          Section 26.1.2 (pp. 968-969)
//   - Rule activation / deactivation / drop and named rule sets
//                                          Section 26.1.2 (p. 968)
//   - Cascading trigger execution with a recursion limit
//                                          Section 26.1.2 (pp. 969-970)
//   - Termination analysis: detect cycles in the triggering graph
//                                          Section 26.1.2 (pp. 969-970, Fig 26.4)
//   - Example rules R1-R4 maintaining DEPARTMENT.Total_sal and R5 comparing an
//     employee's salary with the supervisor's are built in the tests using this
//     engine (Figure 26.2, pp. 965-966); statement-level R1S (Figure 26.5, p.971).
//
// A tiny in-memory table store backs the engine. Where the book leaves a detail
// open we pick the simplest deterministic option and note it in a comment
// (e.g. BEFORE triggers are assumed not to change the same relation's row set
// mid-statement; rule order in the conflict set is declaration order, p. 972).
// ============================================================================
#pragma once

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace dbbook {
namespace active {

// ---- A column value with SQL NULL support (Dno may be NULL, p. 964) -------
struct Cell {
    bool isNull = true;
    long long value = 0;

    static Cell null() { return Cell{true, 0}; }
    static Cell of(long long v) { return Cell{false, v}; }

    bool operator==(const Cell& o) const {
        return isNull == o.isNull && (isNull || value == o.value);
    }
    bool operator!=(const Cell& o) const { return !(*this == o); }
};

using Row = std::map<std::string, Cell>;

// A base relation = ordered list of rows plus a primary-key attribute name.
struct Table {
    std::string name;
    std::string primaryKey;
    std::vector<Row> rows;
};

// ---- ECA vocabulary (Section 26.1.1, p. 965) -----------------------------
enum class EventType { Insert, Delete, Update };
enum class Timing { Before, After };               // Section 26.1.2 (p. 968)
enum class Level { Row, Statement };               // Section 26.1.1 (p. 966)
enum class Consideration { Immediate, Deferred, Detached };  // Section 26.1.2 (p. 968)

// One triggering event: a type, plus (for UPDATE) the columns it is OF.
struct EventSpec {
    EventType type;
    std::vector<std::string> attrs;  // empty => any column (for UPDATE)
};

// For termination analysis: an event an action is declared to produce.
struct ActionEvent {
    std::string relation;
    EventType type;
    std::vector<std::string> attrs;
};

class RuleEngine;  // forward declaration

// Context handed to a rule's condition and action.
struct TriggerContext {
    Level level = Level::Row;
    const Row* oldRow = nullptr;  // OLD (row-level DELETE/UPDATE)
    const Row* newRow = nullptr;  // NEW (row-level INSERT/UPDATE)
    // Statement-level transition tables (Section 26.1.3, p. 970).
    std::vector<Row> inserted;
    std::vector<Row> deleted;
    std::vector<Row> newUpdated;
    std::vector<Row> oldUpdated;
};

using Condition = std::function<bool(RuleEngine&, const TriggerContext&)>;
using Action = std::function<void(RuleEngine&, const TriggerContext&)>;

// ---- A trigger / active rule in the ECA model (Section 26.1.1) ------------
struct Trigger {
    std::string name;
    std::string relation;
    std::vector<EventSpec> events;   // "INSERT OR UPDATE OF ..." (p. 966)
    Timing timing = Timing::After;
    Level level = Level::Row;
    Consideration consideration = Consideration::Immediate;
    Condition condition;             // empty => always true
    Action action;
    bool active = true;
    std::string ruleSet;             // optional named rule set (p. 968)
    std::vector<ActionEvent> actionEvents;  // declared effects (termination analysis)
};

class RuleEngine {
  public:
    explicit RuleEngine(int cascadeLimit = 32) : cascadeLimit_(cascadeLimit) {}

    // ---- schema / seeding -------------------------------------------------
    void createTable(const std::string& name, const std::string& primaryKey) {
        tables_[name] = Table{name, primaryKey, {}};
    }
    // Direct row load that does NOT fire triggers (initial state setup).
    void seed(const std::string& relation, const Row& row) {
        tables_.at(relation).rows.push_back(row);
    }
    Table& table(const std::string& relation) { return tables_.at(relation); }
    const Table& table(const std::string& relation) const { return tables_.at(relation); }

    // First row matching a predicate, or nullptr.
    const Row* findFirst(const std::string& relation,
                         const std::function<bool(const Row&)>& pred) const {
        const Table& t = tables_.at(relation);
        for (const Row& r : t.rows)
            if (pred(r)) return &r;
        return nullptr;
    }

    // ---- rule management (Section 26.1.2, p. 968) ------------------------
    void addRule(const Trigger& t) { triggers_.push_back(t); }
    void activate(const std::string& name) { setActive(name, true); }
    void deactivate(const std::string& name) { setActive(name, false); }
    void drop(const std::string& name) {
        triggers_.erase(std::remove_if(triggers_.begin(), triggers_.end(),
                                       [&](const Trigger& t) { return t.name == name; }),
                        triggers_.end());
    }
    void activateRuleSet(const std::string& set) { setRuleSetActive(set, true); }
    void deactivateRuleSet(const std::string& set) { setRuleSetActive(set, false); }

    int fireCount(const std::string& name) const {
        auto it = fireCounts_.find(name);
        return it == fireCounts_.end() ? 0 : it->second;
    }

    // ---- DML: the triggering events (Section 26.1.1, p. 965) -------------

    // INSERT one or more rows into a relation.
    void insert(const std::string& relation, const std::vector<Row>& rows) {
        CascadeGuard guard(*this);
        std::vector<Change> changes;
        for (const Row& r : rows) changes.push_back(Change{Row{}, r, false, true});
        std::set<std::string> none;
        fireTriggers(relation, EventType::Insert, changes, none, Timing::Before);
        Table& t = tables_.at(relation);
        for (const Row& r : rows) t.rows.push_back(r);
        fireTriggers(relation, EventType::Insert, changes, none, Timing::After);
    }

    // UPDATE rows matching pred, applying updater to a copy to form the NEW row.
    void update(const std::string& relation, const std::function<bool(const Row&)>& pred,
                const std::function<void(Row&)>& updater) {
        CascadeGuard guard(*this);
        Table& t = tables_.at(relation);
        std::vector<Change> changes;
        std::vector<std::size_t> idx;
        std::set<std::string> changedAttrs;
        for (std::size_t i = 0; i < t.rows.size(); ++i) {
            if (!pred(t.rows[i])) continue;
            Row oldR = t.rows[i];
            Row newR = oldR;
            updater(newR);
            for (const auto& kv : newR)
                if (oldR.find(kv.first) == oldR.end() || oldR[kv.first] != kv.second)
                    changedAttrs.insert(kv.first);
            changes.push_back(Change{oldR, newR, true, true});
            idx.push_back(i);
        }
        fireTriggers(relation, EventType::Update, changes, changedAttrs, Timing::Before);
        // Apply the computed new images. (Assumes BEFORE triggers did not change
        // this relation's row set mid-statement; simplest deterministic choice.)
        for (std::size_t j = 0; j < idx.size(); ++j) t.rows[idx[j]] = changes[j].newRow;
        fireTriggers(relation, EventType::Update, changes, changedAttrs, Timing::After);
    }

    // DELETE rows matching pred.
    void remove(const std::string& relation, const std::function<bool(const Row&)>& pred) {
        CascadeGuard guard(*this);
        Table& t = tables_.at(relation);
        std::vector<Change> changes;
        std::vector<std::size_t> idx;
        for (std::size_t i = 0; i < t.rows.size(); ++i) {
            if (!pred(t.rows[i])) continue;
            changes.push_back(Change{t.rows[i], Row{}, true, false});
            idx.push_back(i);
        }
        std::set<std::string> none;
        fireTriggers(relation, EventType::Delete, changes, none, Timing::Before);
        // Erase from the back so earlier indices stay valid.
        for (std::size_t k = idx.size(); k-- > 0;) t.rows.erase(t.rows.begin() + idx[k]);
        fireTriggers(relation, EventType::Delete, changes, none, Timing::After);
    }

    // ---- deferred & detached processing (Section 26.1.2, pp. 968-969) ----

    // STARBURST-style PROCESS RULES / COMMIT WORK: evaluate and execute the
    // deferred conflict set in rule declaration order (p. 972).
    void processRules() {
        auto pending = std::move(conflictSet_);
        conflictSet_.clear();
        for (const Deferred& d : pending) runDeferred(d);
    }
    // Run the detached rules (modelled as executing after the triggering
    // statement; simplest deterministic option, noted).
    void runDetached() {
        auto pending = std::move(detachedQueue_);
        detachedQueue_.clear();
        for (const Deferred& d : pending) runDeferred(d);
    }

    // ---- termination analysis (Section 26.1.2, pp. 969-970) --------------
    // Build the triggering graph (edge r -> s when an action event of r can
    // trigger s) and report whether it contains a cycle (possible
    // non-termination, as in Figure 26.4).
    bool mayNotTerminate() const {
        const std::size_t n = triggers_.size();
        std::vector<std::vector<std::size_t>> adj(n);
        for (std::size_t r = 0; r < n; ++r)
            for (const ActionEvent& ae : triggers_[r].actionEvents)
                for (std::size_t s = 0; s < n; ++s)
                    if (triggerRespondsTo(triggers_[s], ae.relation, ae.type, ae.attrs))
                        adj[r].push_back(s);
        std::vector<int> state(n, 0);  // 0 unvisited, 1 visiting, 2 done
        for (std::size_t i = 0; i < n; ++i)
            if (state[i] == 0 && dfsCycle(i, adj, state)) return true;
        return false;
    }

  private:
    struct Change {
        Row oldRow;
        Row newRow;
        bool hasOld;
        bool hasNew;
    };
    struct Deferred {
        std::size_t trigIndex;
        TriggerContext ctx;  // owns its row copies
    };

    // RAII cascade-depth guard enforcing the recursion limit (p. 970).
    struct CascadeGuard {
        RuleEngine& e;
        explicit CascadeGuard(RuleEngine& eng) : e(eng) {
            if (++e.cascadeDepth_ > e.cascadeLimit_)
                throw std::runtime_error("cascading trigger recursion limit exceeded");
        }
        ~CascadeGuard() { --e.cascadeDepth_; }
    };

    std::map<std::string, Table> tables_;
    std::vector<Trigger> triggers_;
    std::map<std::string, int> fireCounts_;
    std::vector<Deferred> conflictSet_;
    std::vector<Deferred> detachedQueue_;
    int cascadeLimit_;
    int cascadeDepth_ = 0;

    void setActive(const std::string& name, bool v) {
        for (Trigger& t : triggers_)
            if (t.name == name) t.active = v;
    }
    void setRuleSetActive(const std::string& set, bool v) {
        for (Trigger& t : triggers_)
            if (t.ruleSet == set) t.active = v;
    }

    // Does a triggering event (relation, type, changed attrs) match the trigger?
    static bool triggerRespondsTo(const Trigger& t, const std::string& relation,
                                  EventType type, const std::vector<std::string>& changedAttrs) {
        if (t.relation != relation) return false;
        for (const EventSpec& ev : t.events) {
            if (ev.type != type) continue;
            if (type != EventType::Update || ev.attrs.empty()) return true;
            // UPDATE OF <attrs>: fire when at least one named attr changed.
            for (const std::string& a : ev.attrs)
                if (std::find(changedAttrs.begin(), changedAttrs.end(), a) != changedAttrs.end())
                    return true;
        }
        return false;
    }
    static bool triggerRespondsTo(const Trigger& t, const std::string& relation, EventType type,
                                  const std::vector<std::string>& attrs, int) {
        return triggerRespondsTo(t, relation, type, attrs);
    }

    void fireTriggers(const std::string& relation, EventType type,
                      const std::vector<Change>& changes,
                      const std::set<std::string>& changedAttrsSet, Timing timing) {
        std::vector<std::string> changedAttrs(changedAttrsSet.begin(), changedAttrsSet.end());
        for (std::size_t ti = 0; ti < triggers_.size(); ++ti) {
            const Trigger& trig = triggers_[ti];
            if (!trig.active || trig.timing != timing) continue;
            if (!triggerRespondsTo(trig, relation, type, changedAttrs)) continue;

            if (trig.level == Level::Row) {
                for (const Change& ch : changes) {
                    TriggerContext ctx;
                    ctx.level = Level::Row;
                    ctx.oldRow = ch.hasOld ? &ch.oldRow : nullptr;
                    ctx.newRow = ch.hasNew ? &ch.newRow : nullptr;
                    considerAndExecute(ti, ctx);
                }
            } else {
                TriggerContext ctx = buildStatementContext(type, changes);
                considerAndExecute(ti, ctx);
            }
        }
    }

    static TriggerContext buildStatementContext(EventType type, const std::vector<Change>& changes) {
        TriggerContext ctx;
        ctx.level = Level::Statement;
        for (const Change& ch : changes) {
            if (type == EventType::Insert) ctx.inserted.push_back(ch.newRow);
            else if (type == EventType::Delete) ctx.deleted.push_back(ch.oldRow);
            else { ctx.oldUpdated.push_back(ch.oldRow); ctx.newUpdated.push_back(ch.newRow); }
        }
        return ctx;
    }

    // Rule consideration + execution per the chosen coupling mode (p. 968-969).
    void considerAndExecute(std::size_t ti, const TriggerContext& ctx) {
        const Trigger& trig = triggers_[ti];
        if (trig.consideration == Consideration::Immediate) {
            if (!trig.condition || trig.condition(*this, ctx)) {
                ++fireCounts_[trig.name];
                if (trig.action) trig.action(*this, ctx);
            }
        } else {
            // Deferred / detached: snapshot the context for later processing.
            Deferred d{ti, cloneContext(ctx)};
            if (trig.consideration == Consideration::Deferred) conflictSet_.push_back(std::move(d));
            else detachedQueue_.push_back(std::move(d));
        }
    }

    void runDeferred(const Deferred& d) {
        const Trigger& trig = triggers_[d.trigIndex];
        if (!trig.active) return;
        // Rebuild pointers into the owned copies.
        TriggerContext ctx = d.ctx;
        considerAndExecuteImmediate(trig, ctx);
    }
    void considerAndExecuteImmediate(const Trigger& trig, const TriggerContext& ctx) {
        if (!trig.condition || trig.condition(*this, ctx)) {
            ++fireCounts_[trig.name];
            if (trig.action) trig.action(*this, ctx);
        }
    }

    static TriggerContext cloneContext(const TriggerContext& ctx) {
        TriggerContext c;
        c.level = ctx.level;
        // For row-level deferred rules we copy OLD/NEW into owned single-row
        // transition tables and leave the pointers null (the action should use
        // the tables). Simplest deterministic option; noted.
        if (ctx.oldRow) c.oldUpdated.push_back(*ctx.oldRow);
        if (ctx.newRow) c.newUpdated.push_back(*ctx.newRow);
        c.inserted = ctx.inserted;
        c.deleted = ctx.deleted;
        c.newUpdated.insert(c.newUpdated.end(), ctx.newUpdated.begin(), ctx.newUpdated.end());
        c.oldUpdated.insert(c.oldUpdated.end(), ctx.oldUpdated.begin(), ctx.oldUpdated.end());
        return c;
    }

    static bool dfsCycle(std::size_t u, const std::vector<std::vector<std::size_t>>& adj,
                         std::vector<int>& state) {
        state[u] = 1;
        for (std::size_t v : adj[u]) {
            if (state[v] == 1) return true;
            if (state[v] == 0 && dfsCycle(v, adj, state)) return true;
        }
        state[u] = 2;
        return false;
    }
};

}  // namespace active
}  // namespace dbbook
