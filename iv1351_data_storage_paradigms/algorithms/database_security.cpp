// ============================================================================
// database_security.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 30 "Database Security" (pp. 1121-1162).
//
// Implemented algorithms / concepts (with printed-page citations):
//   - security classes TS >= S >= C >= U                Section 30.3 (p. 1134)
//                                                       SecurityClass, dominates
//   - accounts, DBA actions (account creation, privilege
//     granting/revocation), audit trail                 Sections 30.1.3-30.1.4 (pp. 1125-1126)
//                                                       DiscretionaryAccessControl::createAccount,
//                                                       auditTrail
//   - account-level privileges (CREATETAB), CREATE
//     SCHEMA ... AUTHORIZATION                          Sections 30.2.1, 30.2.5 (pp. 1129, 1131-1132)
//                                                       DiscretionaryAccessControl::grantAccountPrivilege,
//                                                       createSchema, createTable
//   - relation privileges SELECT, INSERT, DELETE,
//     UPDATE (attribute list), REFERENCES; owner holds
//     all privileges; access matrix M(i, j)             Section 30.2.1 (p. 1130)
//                                                       Privilege, DiscretionaryAccessControl::holds,
//                                                       accessMatrixEntry
//   - views as an authorization mechanism               Section 30.2.2 (pp. 1130-1131)
//                                                       DiscretionaryAccessControl::createView, select
//   - REVOKE                                            Section 30.2.3 (p. 1131)
//                                                       DiscretionaryAccessControl::revoke
//   - propagation with GRANT OPTION, cascading revoke,
//     privilege received from two sources (grant graph)  Section 30.2.4 (p. 1131)
//                                                       DiscretionaryAccessControl::grant, revoke,
//                                                       cascadeRevocation, supporters, grantGraph
//   - the A1-A4 GRANT/REVOKE example                    Section 30.2.5 (pp. 1131-1133)
//                                                       (tests/test_database_security.cpp)
//   - horizontal and vertical propagation limits        Section 30.2.6 (pp. 1133-1134)
//                                                       DiscretionaryAccessControl::grant, findBasis
//   - Bell-LaPadula simple security property and
//     star (*) property                                 Section 30.3 (pp. 1134-1135)
//                                                       BellLaPadula::simpleSecurityProperty,
//                                                       starProperty, mayRead, mayWrite
//   - multilevel relation R(A1,C1,...,An,Cn,TC), tuple
//     classification TC, apparent key, entity integrity,
//     filtering, polyinstantiation (Figure 30.2)        Section 30.3 (pp. 1135-1137)
//                                                       MultilevelRelation::insert, satisfiesEntityIntegrity,
//                                                       tupleClassification, filter, update
//   - role-based access control: roles, role hierarchy
//     (GRANT ROLE), user-role assignment, permissions on
//     roles, sessions, static and dynamic mutual
//     exclusion (separation of duties)                  Section 30.3.2 (pp. 1137-1139)
//                                                       RoleBasedAccessControl
//   - label-based security / row-level access control  Section 30.3.3 (pp. 1139-1140)
//                                                       RowLevelPolicy::insertRow, labelPermitsAccess
//   - Oracle VPD predicate appended to the user's SQL,
//     Figure 30.4 check order, Figure 30.5 labels
//     (levels, compartments, hierarchical groups)       Section 30.10 (pp. 1155-1158)
//                                                       RowLevelPolicy::addPolicy, rewrite, select
//   - SQL injection: SQL manipulation ('x' = 'x'), code
//     injection (extra statement), function call
//     injection (TRANSLATE / UTL_HTTP.REQUEST)          Section 30.4.1 (pp. 1143-1145)
//                                                       LoginQuery::buildConcatenatedQuery, execute,
//                                                       loginConcatenated, buildTranslateQuery,
//                                                       functionCalls
//   - protection: bind variables (parameterized
//     statements), filtering input (' -> ''), function
//     security                                          Section 30.4.3 (pp. 1145-1146)
//                                                       LoginQuery::executePrepared, loginParameterized,
//                                                       escapeQuotes, loginFiltered, functionSecurityAllows
//   - statistical database: populations, statistical
//     queries only, the Jane Smith inference attack,
//     minimum query-set size, overlap control, noise,
//     partitioning                                      Section 30.5 (pp. 1146-1147)
//                                                       StatisticalDatabase
//   - flow control: flows only to an equal or higher
//     class, explicit / implicit flows, C/N policy,
//     program clearance read/write rules               Section 30.6 (pp. 1147-1148)
//                                                       FlowControl
//   - toy RSA (n = a x b, e relatively prime to
//     (a-1)(b-1), d x e = 1 mod (a-1)(b-1), P^e mod n,
//     (P^e)^d mod n = P), digital signatures, digital
//     certificates                                      Sections 30.7.3-30.7.5 (pp. 1151-1153)
//                                                       ToyRSA, DigitalCertificate
//
// Description only (comments): covert channels (Section 30.6.1, pp. 1148-1149),
// DES / AES and symmetric keys (Sections 30.7.1-30.7.2, pp. 1150-1151).
// ============================================================================
#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace security {

// ---------------------------------------------------------------------------
// Security classes.  Section 30.3 (p. 1134): "TS >= S >= C >= U", TS highest.
// The book mentions lattices of classes but illustrates only this total
// order, so the total order is what is modeled here (compartments appear in
// the Oracle labels of RowLevelPolicy, Section 30.10.3).
// ---------------------------------------------------------------------------
enum class SecurityClass : int { U = 0, C = 1, S = 2, TS = 3 };

inline std::string className(SecurityClass c) {
    switch (c) {
        case SecurityClass::U: return "U";
        case SecurityClass::C: return "C";
        case SecurityClass::S: return "S";
        case SecurityClass::TS: return "TS";
    }
    return "?";
}

// a >= b in the order TS >= S >= C >= U.
inline bool dominates(SecurityClass a, SecurityClass b) {
    return static_cast<int>(a) >= static_cast<int>(b);
}

inline SecurityClass maxClass(SecurityClass a, SecurityClass b) { return dominates(a, b) ? a : b; }

inline bool iequals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (std::toupper(static_cast<unsigned char>(a[i])) != std::toupper(static_cast<unsigned char>(b[i])))
            return false;
    return true;
}

inline std::string toUpper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// ===========================================================================
// Section 30.2 Discretionary access control based on granting and revoking
// privileges (pp. 1129-1134).
// ===========================================================================

// Section 30.2.1 (p. 1130): relation-level privileges that can be granted on R.
enum class Privilege { SELECT, INSERT, DELETE, UPDATE, REFERENCES };

inline std::string privilegeName(Privilege p) {
    switch (p) {
        case Privilege::SELECT: return "SELECT";
        case Privilege::INSERT: return "INSERT";
        case Privilege::DELETE: return "DELETE";
        case Privilege::UPDATE: return "UPDATE";
        case Privilege::REFERENCES: return "REFERENCES";
    }
    return "?";
}

class DiscretionaryAccessControl {
public:
    // Section 30.2.6 (p. 1133): a limit of kUnlimited means "no limit" (plain SQL).
    static constexpr int kUnlimited = -1;
    // Attribute marker for a privilege on the whole relation (all attributes).
    static constexpr const char* kAllAttributes = "*";

    // One edge of the grant graph: "a DBMS that allows propagation of privileges
    // must keep track of how all the privileges were granted" (Section 30.2.4, p. 1131).
    struct GrantEdge {
        int id = 0;
        std::string grantor;
        std::string grantee;
        std::string relation;
        Privilege privilege = Privilege::SELECT;
        std::string attribute;      // kAllAttributes or one attribute name
        bool grantOption = false;   // WITH GRANT OPTION
        int horizontal = 0;         // horizontal propagation limit (Section 30.2.6)
        int vertical = 0;           // vertical propagation limit; 0 == no GRANT OPTION
        int basedOn = -1;           // edge id of the grantor's privilege used (-1: owner)
    };

    struct Table {
        std::vector<std::string> columns;
        std::vector<std::vector<std::string>> rows;
    };

    // Section 30.2.2 (p. 1130): a view restricted to some attributes (projection)
    // and some tuples (an equality selection, e.g. WHERE Dno = 5).
    struct ViewDefinition {
        std::string baseRelation;
        std::vector<std::string> columns;
        std::string whereColumn;   // empty: no row restriction
        std::string whereValue;
    };

    explicit DiscretionaryAccessControl(const std::string& dbaAccount = "DBA") : dba_(dbaAccount) {
        accounts_.insert(dba_);
    }

    const std::string& dba() const { return dba_; }

    // Section 30.1.3 (p. 1125), DBA action 1: account creation.
    bool createAccount(const std::string& account) {
        const bool ok = !account.empty() && accounts_.insert(account).second;
        audit(dba_, "CREATE ACCOUNT " + account, ok);
        return ok;
    }

    bool hasAccount(const std::string& account) const { return accounts_.count(account) > 0; }

    // Section 30.2.5 (p. 1131): GRANT CREATETAB TO A1;  (account-level privilege,
    // only the DBA issues it here -- the book leaves account privileges to the DBMS).
    bool grantAccountPrivilege(const std::string& actor, const std::string& privilege,
                               const std::string& account) {
        const bool ok = actor == dba_ && hasAccount(account);
        if (ok) accountPrivileges_.insert({account, toUpper(privilege)});
        audit(actor, "GRANT " + privilege + " TO " + account, ok);
        return ok;
    }

    bool hasAccountPrivilege(const std::string& account, const std::string& privilege) const {
        return account == dba_ || accountPrivileges_.count({account, toUpper(privilege)}) > 0;
    }

    // Section 30.2.5 (p. 1132): CREATE SCHEMA EXAMPLE AUTHORIZATION A1;
    bool createSchema(const std::string& actor, const std::string& schema, const std::string& account) {
        const bool ok = actor == dba_ && hasAccount(account) && !schemaOwner_.count(schema);
        if (ok) schemaOwner_[schema] = account;
        audit(actor, "CREATE SCHEMA " + schema + " AUTHORIZATION " + account, ok);
        return ok;
    }

    // Base relation creation; the creator becomes the owner and "is given all
    // privileges on that relation" with the GRANT OPTION (pp. 1130, 1132).
    bool createTable(const std::string& account, const std::string& relation,
                     const std::vector<std::string>& columns) {
        bool authorized = hasAccountPrivilege(account, "CREATETAB");
        for (const auto& s : schemaOwner_)
            if (s.second == account) authorized = true;
        const bool ok = hasAccount(account) && authorized && !relations_.count(relation) && !columns.empty();
        if (ok) {
            RelationInfo info;
            info.owner = account;
            info.ownerGrantOption = true;
            info.table.columns = columns;
            relations_[relation] = info;
        }
        audit(account, "CREATE TABLE " + relation, ok);
        return ok;
    }

    std::string owner(const std::string& relation) const {
        auto it = relations_.find(relation);
        return it == relations_.end() ? std::string() : it->second.owner;
    }

    // Section 30.2.2 (pp. 1130-1131) and 30.2.5 (p. 1133): CREATE VIEW. The account
    // "must have the SELECT privilege on all relations involved in the view
    // definition" (p. 1130). Simplification (book leaves it open): the creator owns
    // the view; it may grant on the view only if it has the GRANT OPTION on SELECT
    // of the base relation. Views are read-only here (only SELECT is evaluated).
    bool createView(const std::string& account, const std::string& view, const ViewDefinition& def) {
        bool ok = hasAccount(account) && !relations_.count(view) && relations_.count(def.baseRelation) &&
                  holds(account, def.baseRelation, Privilege::SELECT) && !def.columns.empty();
        if (ok) {
            const auto baseCols = columnsOf(def.baseRelation);
            for (const auto& c : def.columns)
                if (std::find(baseCols.begin(), baseCols.end(), c) == baseCols.end()) ok = false;
            if (!def.whereColumn.empty() &&
                std::find(baseCols.begin(), baseCols.end(), def.whereColumn) == baseCols.end())
                ok = false;
        }
        if (ok) {
            RelationInfo info;
            info.owner = account;
            info.ownerGrantOption = hasGrantOption(account, def.baseRelation, Privilege::SELECT);
            info.isView = true;
            info.view = def;
            relations_[view] = info;
        }
        audit(account, "CREATE VIEW " + view, ok);
        return ok;
    }

    // Section 30.2.1 (p. 1130) access check. An attribute-specific privilege
    // (UPDATE (Salary)) covers only that attribute; a whole-relation privilege
    // covers every attribute. Owners hold every privilege.
    bool holds(const std::string& account, const std::string& relation, Privilege p,
               const std::string& attribute = kAllAttributes) const {
        auto it = relations_.find(relation);
        if (it == relations_.end()) return false;
        if (account == it->second.owner) return true;
        for (const auto& e : edges_)
            if (e.grantee == account && e.relation == relation && e.privilege == p &&
                (e.attribute == kAllAttributes || e.attribute == attribute))
                return true;
        return false;
    }

    bool hasGrantOption(const std::string& account, const std::string& relation, Privilege p,
                        const std::string& attribute = kAllAttributes) const {
        auto it = relations_.find(relation);
        if (it == relations_.end()) return false;
        if (account == it->second.owner) return it->second.ownerGrantOption;
        for (const auto& e : edges_)
            if (e.grantee == account && e.relation == relation && e.privilege == p && e.grantOption &&
                (e.attribute == kAllAttributes || e.attribute == attribute))
                return true;
        return false;
    }

    // GRANT <p> ON <relation> [(attributes)] TO <grantee> [WITH GRANT OPTION]
    // Sections 30.2.4-30.2.6 (pp. 1131-1134).
    //  - attributes may be given only for UPDATE, INSERT, REFERENCES (p. 1130, 1133);
    //  - horizontal / vertical are the propagation limits of Section 30.2.6 and are
    //    only meaningful WITH GRANT OPTION; vertical = 0 equals "no GRANT OPTION".
    bool grant(const std::string& grantor, const std::string& grantee, const std::string& relation,
               Privilege p, bool withGrantOption = false, const std::vector<std::string>& attributes = {},
               int horizontal = kUnlimited, int vertical = kUnlimited) {
        const std::string text = "GRANT " + privilegeName(p) + " ON " + relation + attrText(attributes) +
                                 " TO " + grantee + (withGrantOption ? " WITH GRANT OPTION" : "");
        std::vector<GrantEdge> pending;
        const bool ok = prepareGrant(grantor, grantee, relation, p, withGrantOption, attributes, horizontal,
                                     vertical, pending);
        if (ok) addEdges(pending);
        audit(grantor, text, ok);
        return ok;
    }

    // GRANT INSERT, DELETE ON EMPLOYEE, DEPARTMENT TO A2;  (p. 1132) -- all or nothing.
    bool grantMany(const std::string& grantor, const std::string& grantee,
                   const std::vector<std::string>& relations, const std::vector<Privilege>& privileges,
                   bool withGrantOption = false) {
        std::vector<GrantEdge> pending;
        bool ok = !relations.empty() && !privileges.empty();
        for (const auto& r : relations)
            for (Privilege p : privileges)
                if (ok) ok = prepareGrant(grantor, grantee, r, p, withGrantOption, {}, kUnlimited, kUnlimited, pending);
        if (ok) addEdges(pending);
        audit(grantor, "GRANT (multiple) TO " + grantee, ok);
        return ok;
    }

    // REVOKE <p> ON <relation> FROM <grantee>;  Sections 30.2.3-30.2.5 (pp. 1131-1133).
    // Removes the revoker's grants to the grantee (all attributes if `attributes`
    // is empty), then cascades: every privilege that is no longer reachable from
    // the owner through a chain of GRANT OPTION edges is revoked automatically, while
    // a privilege still granted through another path survives (p. 1131).
    bool revoke(const std::string& revoker, const std::string& grantee, const std::string& relation,
                Privilege p, const std::vector<std::string>& attributes = {}) {
        std::size_t removed = 0;
        for (std::size_t i = 0; i < edges_.size();) {
            const GrantEdge& e = edges_[i];
            const bool attrMatch = attributes.empty() ||
                                   std::find(attributes.begin(), attributes.end(), e.attribute) != attributes.end();
            if (e.grantor == revoker && e.grantee == grantee && e.relation == relation && e.privilege == p &&
                attrMatch) {
                edges_.erase(edges_.begin() + static_cast<std::ptrdiff_t>(i));
                ++removed;
            } else {
                ++i;
            }
        }
        const bool ok = removed > 0;
        if (ok) cascadeRevocation();
        audit(revoker, "REVOKE " + privilegeName(p) + " ON " + relation + attrText(attributes) + " FROM " + grantee,
              ok);
        return ok;
    }

    // Data manipulation guarded by the privileges.
    bool insertRow(const std::string& account, const std::string& relation, const std::vector<std::string>& row) {
        auto it = relations_.find(relation);
        bool ok = it != relations_.end() && !it->second.isView && row.size() == it->second.table.columns.size();
        if (ok)
            for (const auto& c : it->second.table.columns)
                if (!holds(account, relation, Privilege::INSERT, c)) ok = false;
        if (ok) it->second.table.rows.push_back(row);
        audit(account, "INSERT INTO " + relation, ok);
        return ok;
    }

    std::optional<std::size_t> deleteRows(const std::string& account, const std::string& relation,
                                          const std::string& whereColumn, const std::string& whereValue) {
        auto it = relations_.find(relation);
        const bool ok = it != relations_.end() && !it->second.isView && holds(account, relation, Privilege::DELETE);
        audit(account, "DELETE FROM " + relation, ok);
        if (!ok) return std::nullopt;
        Table& t = it->second.table;
        const std::size_t col = columnIndex(t.columns, whereColumn);
        const std::size_t before = t.rows.size();
        t.rows.erase(std::remove_if(t.rows.begin(), t.rows.end(),
                                    [&](const std::vector<std::string>& r) {
                                        return col < r.size() && r[col] == whereValue;
                                    }),
                     t.rows.end());
        return before - t.rows.size();
    }

    // UPDATE relation SET setColumn = newValue WHERE whereColumn = whereValue;
    // requires UPDATE on setColumn (e.g. GRANT UPDATE ON EMPLOYEE (Salary) TO A4, p. 1133).
    std::optional<std::size_t> updateRows(const std::string& account, const std::string& relation,
                                          const std::string& setColumn, const std::string& newValue,
                                          const std::string& whereColumn, const std::string& whereValue) {
        auto it = relations_.find(relation);
        const bool ok = it != relations_.end() && !it->second.isView &&
                        holds(account, relation, Privilege::UPDATE, setColumn);
        audit(account, "UPDATE " + relation + " SET " + setColumn, ok);
        if (!ok) return std::nullopt;
        Table& t = it->second.table;
        const std::size_t set = columnIndex(t.columns, setColumn);
        const std::size_t where = columnIndex(t.columns, whereColumn);
        if (set >= t.columns.size() || where >= t.columns.size()) return std::size_t{0};
        std::size_t n = 0;
        for (auto& r : t.rows)
            if (r[where] == whereValue) {
                r[set] = newValue;
                ++n;
            }
        return n;
    }

    // SELECT * FROM relation; requires the SELECT privilege. For a view the view
    // query is evaluated against the base relation (p. 1130-1131).
    std::optional<Table> select(const std::string& account, const std::string& relation) {
        const bool ok = relations_.count(relation) && holds(account, relation, Privilege::SELECT);
        audit(account, "SELECT * FROM " + relation, ok);
        if (!ok) return std::nullopt;
        return materialize(relation);
    }

    // Access matrix entry M(account, relation) (Section 30.2.1, p. 1130), e.g.
    // "INSERT, DELETE" or "SELECT+GO" (+GO = with GRANT OPTION) or "UPDATE(Salary)".
    std::string accessMatrixEntry(const std::string& account, const std::string& relation) const {
        const Privilege all[] = {Privilege::SELECT, Privilege::INSERT, Privilege::DELETE, Privilege::UPDATE,
                                 Privilege::REFERENCES};
        std::string out;
        for (Privilege p : all) {
            std::string item;
            if (holds(account, relation, p)) {
                item = privilegeName(p) + (hasGrantOption(account, relation, p) ? "+GO" : "");
            } else {
                std::vector<std::string> attrs;
                for (const auto& c : columnsOf(relation))
                    if (holds(account, relation, p, c)) attrs.push_back(c);
                if (!attrs.empty()) item = privilegeName(p) + attrText(attrs);
            }
            if (!item.empty()) out += (out.empty() ? "" : ", ") + item;
        }
        return out.empty() ? "-" : out;
    }

    const std::vector<GrantEdge>& grantGraph() const { return edges_; }
    const std::vector<std::string>& auditTrail() const { return audit_; }

private:
    struct RelationInfo {
        std::string owner;
        bool ownerGrantOption = true;
        bool isView = false;
        ViewDefinition view;
        Table table;   // base relations only
    };

    static std::string attrText(const std::vector<std::string>& attributes) {
        if (attributes.empty()) return "";
        std::string s = " (";
        for (std::size_t i = 0; i < attributes.size(); ++i) s += (i ? ", " : "") + attributes[i];
        return s + ")";
    }

    static std::size_t columnIndex(const std::vector<std::string>& cols, const std::string& c) {
        return static_cast<std::size_t>(std::find(cols.begin(), cols.end(), c) - cols.begin());
    }

    void audit(const std::string& actor, const std::string& action, bool ok) {
        audit_.push_back(actor + ": " + action + (ok ? " -> OK" : " -> DENIED"));
    }

    std::vector<std::string> columnsOf(const std::string& relation) const {
        auto it = relations_.find(relation);
        if (it == relations_.end()) return {};
        return it->second.isView ? it->second.view.columns : it->second.table.columns;
    }

    Table materialize(const std::string& relation) const {
        const RelationInfo& info = relations_.at(relation);
        if (!info.isView) return info.table;
        const Table base = materialize(info.view.baseRelation);
        Table out;
        out.columns = info.view.columns;
        const std::size_t where = columnIndex(base.columns, info.view.whereColumn);
        for (const auto& r : base.rows) {
            if (!info.view.whereColumn.empty() && r[where] != info.view.whereValue) continue;
            std::vector<std::string> projected;
            for (const auto& c : info.view.columns) projected.push_back(r[columnIndex(base.columns, c)]);
            out.rows.push_back(projected);
        }
        return out;
    }

    // Section 30.2.6 (pp. 1133-1134): find the grantor's own privilege (edge) that
    // permits this grant. Returns -1 for the owner (no limits), nullopt if refused.
    // Vertical: the new vertical limit must be smaller than the grantor's (j > 0).
    // Horizontal: at most i distinct grantees per received privilege, and the new
    // horizontal limit must be <= i. When the grantor received the privilege more
    // than once, the oldest edge that permits the grant is used (deterministic
    // choice; the book does not say).
    std::optional<int> findBasis(const std::string& grantor, const std::string& grantee, const std::string& relation,
                                 Privilege p, const std::string& attribute, bool go, int reqH, int reqV) const {
        const RelationInfo& info = relations_.at(relation);
        if (grantor == info.owner) {
            if (info.ownerGrantOption) return -1;
            return std::nullopt;
        }
        for (const auto& e : edges_) {
            if (e.grantee != grantor || e.relation != relation || e.privilege != p || !e.grantOption) continue;
            if (!(e.attribute == kAllAttributes || e.attribute == attribute)) continue;
            if (e.vertical != kUnlimited && (reqV == kUnlimited || reqV >= e.vertical)) continue;
            if (e.horizontal != kUnlimited) {
                if (go && (reqH == kUnlimited || reqH > e.horizontal)) continue;
                std::set<std::string> already;
                for (const auto& f : edges_)
                    if (f.basedOn == e.id) already.insert(f.grantee);
                if (!already.count(grantee) && already.size() >= static_cast<std::size_t>(e.horizontal)) continue;
            }
            return e.id;
        }
        return std::nullopt;
    }

    bool prepareGrant(const std::string& grantor, const std::string& grantee, const std::string& relation,
                      Privilege p, bool withGrantOption, const std::vector<std::string>& attributes, int horizontal,
                      int vertical, std::vector<GrantEdge>& pending) const {
        auto it = relations_.find(relation);
        if (it == relations_.end() || !hasAccount(grantor) || !hasAccount(grantee) || grantor == grantee) return false;
        if (horizontal < kUnlimited || vertical < kUnlimited) return false;
        if (!attributes.empty()) {
            if (p == Privilege::SELECT || p == Privilege::DELETE) return false;  // not attribute specific (p. 1133)
            const auto cols = columnsOf(relation);
            for (const auto& a : attributes)
                if (std::find(cols.begin(), cols.end(), a) == cols.end()) return false;
        }
        // Vertical propagation 0 is the same as no GRANT OPTION (p. 1133).
        const bool go = withGrantOption && vertical != 0;
        const int reqV = go ? vertical : 0;
        const int reqH = go ? horizontal : 0;
        const std::vector<std::string> attrs =
            attributes.empty() ? std::vector<std::string>{kAllAttributes} : attributes;
        for (const auto& a : attrs) {
            const auto basis = findBasis(grantor, grantee, relation, p, a, go, reqH, reqV);
            if (!basis) return false;
            GrantEdge e;
            e.grantor = grantor;
            e.grantee = grantee;
            e.relation = relation;
            e.privilege = p;
            e.attribute = a;
            e.grantOption = go;
            e.horizontal = reqH;
            e.vertical = reqV;
            e.basedOn = *basis;
            pending.push_back(e);
        }
        return true;
    }

    void addEdges(const std::vector<GrantEdge>& pending) {
        for (GrantEdge e : pending) {
            bool duplicate = false;
            for (const auto& f : edges_)
                if (f.grantor == e.grantor && f.grantee == e.grantee && f.relation == e.relation &&
                    f.privilege == e.privilege && f.attribute == e.attribute && f.grantOption == e.grantOption &&
                    f.horizontal == e.horizontal && f.vertical == e.vertical)
                    duplicate = true;
            if (duplicate) continue;
            e.id = nextEdgeId_++;
            edges_.push_back(e);
        }
    }

    // Accounts that hold (relation, p, attribute) WITH GRANT OPTION through a chain
    // of GRANT OPTION edges starting at the owner (reachability in the grant graph).
    std::set<std::string> supporters(const std::string& relation, Privilege p, const std::string& attribute) const {
        std::set<std::string> s;
        const RelationInfo& info = relations_.at(relation);
        if (info.ownerGrantOption) s.insert(info.owner);
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& e : edges_)
                if (e.relation == relation && e.privilege == p && e.grantOption &&
                    (e.attribute == kAllAttributes || e.attribute == attribute) && s.count(e.grantor) &&
                    s.insert(e.grantee).second)
                    changed = true;
        }
        return s;
    }

    // Section 30.2.4 (p. 1131): "all the privileges that B propagated based on that
    // privilege should automatically be revoked by the system", unless the grantor
    // still holds the privilege WITH GRANT OPTION via another path from the owner.
    void cascadeRevocation() {
        bool changed = true;
        while (changed) {
            changed = false;
            for (std::size_t i = 0; i < edges_.size(); ++i) {
                const GrantEdge& e = edges_[i];
                if (!supporters(e.relation, e.privilege, e.attribute).count(e.grantor)) {
                    edges_.erase(edges_.begin() + static_cast<std::ptrdiff_t>(i));
                    changed = true;
                    break;
                }
            }
        }
    }

    std::string dba_;
    std::set<std::string> accounts_;
    std::set<std::pair<std::string, std::string>> accountPrivileges_;
    std::map<std::string, std::string> schemaOwner_;
    std::map<std::string, RelationInfo> relations_;
    std::vector<GrantEdge> edges_;
    int nextEdgeId_ = 1;
    std::vector<std::string> audit_;
};

// ===========================================================================
// Section 30.3 Mandatory access control: the Bell-LaPadula model (pp. 1134-1135).
// ===========================================================================
class BellLaPadula {
public:
    // 1. Simple security property: S may read O only if class(S) >= class(O).
    static bool simpleSecurityProperty(SecurityClass subject, SecurityClass object) {
        return dominates(subject, object);
    }
    // 2. Star property (*-property): S may write O only if class(S) <= class(O).
    static bool starProperty(SecurityClass subject, SecurityClass object) { return dominates(object, subject); }

    // class(S) for subjects (users, accounts, programs) and class(O) for objects.
    void setClearance(const std::string& subject, SecurityClass c) { subjects_[subject] = c; }
    void setClassification(const std::string& object, SecurityClass c) { objects_[object] = c; }

    // Unknown subjects or objects are denied (deterministic choice).
    bool mayRead(const std::string& subject, const std::string& object) const {
        auto s = subjects_.find(subject);
        auto o = objects_.find(object);
        return s != subjects_.end() && o != objects_.end() && simpleSecurityProperty(s->second, o->second);
    }
    bool mayWrite(const std::string& subject, const std::string& object) const {
        auto s = subjects_.find(subject);
        auto o = objects_.find(object);
        return s != subjects_.end() && o != objects_.end() && starProperty(s->second, o->second);
    }

private:
    std::map<std::string, SecurityClass> subjects_;
    std::map<std::string, SecurityClass> objects_;
};

// ===========================================================================
// Section 30.3 Multilevel relations, filtering and polyinstantiation
// (pp. 1135-1137, Figure 30.2).
// ===========================================================================

// One attribute value Ai with its classification Ci; value == nullopt is NULL.
struct ClassifiedValue {
    std::optional<std::string> value;
    SecurityClass cls = SecurityClass::U;
};

inline ClassifiedValue classified(const std::string& v, SecurityClass c) { return ClassifiedValue{v, c}; }
inline ClassifiedValue nullAt(SecurityClass c) { return ClassifiedValue{std::nullopt, c}; }

struct MultilevelTuple {
    std::vector<ClassifiedValue> values;
    SecurityClass tc = SecurityClass::U;   // tuple classification TC
};

// R(A1, C1, A2, C2, ..., An, Cn, TC)  (p. 1135)
class MultilevelRelation {
public:
    MultilevelRelation(std::string name, std::vector<std::string> attributes, std::vector<std::string> apparentKey)
        : name_(std::move(name)), attributes_(std::move(attributes)) {
        for (const auto& k : apparentKey) {
            const std::size_t i = indexOf(k);
            if (i >= attributes_.size()) throw std::invalid_argument("unknown apparent key attribute " + k);
            key_.push_back(i);
        }
        if (key_.empty()) throw std::invalid_argument("apparent key must not be empty");
    }

    const std::string& name() const { return name_; }
    const std::vector<MultilevelTuple>& storedTuples() const { return tuples_; }

    // "The value of TC in each tuple t is the highest of all attribute
    // classification values Ci within t." (p. 1135)
    static SecurityClass tupleClassification(const std::vector<ClassifiedValue>& values) {
        SecurityClass tc = SecurityClass::U;
        for (const auto& v : values) tc = maxClass(tc, v.cls);
        return tc;
    }

    // Entity integrity for multilevel relations (p. 1136): apparent key attributes
    // are non-null and have one classification; every other attribute is
    // classified >= the key classification.
    bool satisfiesEntityIntegrity(const std::vector<ClassifiedValue>& values) const {
        if (values.size() != attributes_.size()) return false;
        const SecurityClass keyClass = values[key_.front()].cls;
        for (std::size_t k : key_)
            if (!values[k].value || values[k].cls != keyClass) return false;
        for (const auto& v : values)
            if (!dominates(v.cls, keyClass)) return false;
        return true;
    }

    bool insert(const std::vector<ClassifiedValue>& values) {
        if (!satisfiesEntityIntegrity(values)) return false;
        tuples_.push_back(MultilevelTuple{values, tupleClassification(values)});
        return true;
    }

    // Filtering (p. 1136): SELECT * FROM R by a user with clearance `clearance`.
    //  - a tuple whose apparent key is classified above the clearance is not seen;
    //  - every attribute value classified above the clearance appears as NULL,
    //    classified at the user's clearance (Figure 30.2(b), (c));
    //  - TC is recomputed as the highest displayed classification.
    // Null / interinstance integrity (p. 1136): a filtered tuple that is subsumed by
    // another visible tuple with the same apparent key (same non-null values) is not
    // shown -- the simplest deterministic reading of "it is sufficient to store the
    // higher-classified tuple".
    std::vector<MultilevelTuple> filter(SecurityClass clearance) const {
        std::vector<MultilevelTuple> visible;
        for (const auto& t : tuples_) {
            if (!dominates(clearance, t.values[key_.front()].cls)) continue;
            visible.push_back(filteredView(t, clearance));
        }
        std::vector<MultilevelTuple> out;
        for (std::size_t i = 0; i < visible.size(); ++i) {
            bool drop = false;
            for (std::size_t j = 0; j < visible.size() && !drop; ++j) {
                if (i == j || !sameKey(visible[i], visible[j])) continue;
                if (subsumes(visible[j], visible[i]) && (!subsumes(visible[i], visible[j]) || j < i)) drop = true;
            }
            if (!drop) out.push_back(visible[i]);
        }
        return out;
    }

    // UPDATE R SET attribute = newValue WHERE <apparent key> = keyValue, issued by a
    // user with clearance `clearance` (p. 1137).
    //  - A stored instance whose `attribute` is classified exactly at the clearance
    //    is updated in place (the *-property allows writing at one's own level).
    //  - Otherwise the user must not overwrite the value classified at another
    //    level, and the update must not be rejected (that would be a covert channel),
    //    so a polyinstantiated tuple is created at the user's level: the user's
    //    filtered view of the tuple with the new value classified at the clearance
    //    (Figure 30.2(d)). It is stored right after the source tuple. If several
    //    stored instances qualify, the first one is used (deterministic choice).
    // Returns the number of stored tuples updated or created (0: no visible tuple).
    std::size_t update(SecurityClass clearance, const std::vector<std::string>& keyValue,
                       const std::string& attribute, const std::string& newValue) {
        const std::size_t a = indexOf(attribute);
        if (a >= attributes_.size() || keyValue.size() != key_.size()) return 0;
        for (std::size_t k : key_)
            if (k == a) return 0;   // updating the apparent key is not modeled
        std::vector<std::size_t> candidates;
        for (std::size_t i = 0; i < tuples_.size(); ++i) {
            const auto& t = tuples_[i];
            if (!dominates(clearance, t.values[key_.front()].cls)) continue;
            bool match = true;
            for (std::size_t k = 0; k < key_.size(); ++k)
                if (*t.values[key_[k]].value != keyValue[k]) match = false;
            if (match) candidates.push_back(i);
        }
        if (candidates.empty()) return 0;
        std::size_t changed = 0;
        for (std::size_t i : candidates) {
            if (tuples_[i].values[a].cls == clearance) {
                tuples_[i].values[a].value = newValue;
                tuples_[i].tc = tupleClassification(tuples_[i].values);
                ++changed;
            }
        }
        if (changed > 0) return changed;
        const std::size_t src = candidates.front();
        MultilevelTuple poly = filteredView(tuples_[src], clearance);
        poly.values[a] = classified(newValue, clearance);
        poly.tc = tupleClassification(poly.values);
        tuples_.insert(tuples_.begin() + static_cast<std::ptrdiff_t>(src + 1), poly);
        return 1;
    }

    // "Smith U, 40000 C, NULL C, TC C"
    std::string format(const MultilevelTuple& t) const {
        std::string s;
        for (const auto& v : t.values) s += (v.value ? *v.value : std::string("NULL")) + " " + className(v.cls) + ", ";
        return s + "TC " + className(t.tc);
    }

    std::vector<std::string> formatAll(const std::vector<MultilevelTuple>& ts) const {
        std::vector<std::string> out;
        for (const auto& t : ts) out.push_back(format(t));
        return out;
    }

private:
    std::size_t indexOf(const std::string& a) const {
        return static_cast<std::size_t>(std::find(attributes_.begin(), attributes_.end(), a) - attributes_.begin());
    }

    static MultilevelTuple filteredView(const MultilevelTuple& t, SecurityClass clearance) {
        MultilevelTuple f;
        for (const auto& v : t.values) f.values.push_back(dominates(clearance, v.cls) ? v : nullAt(clearance));
        f.tc = tupleClassification(f.values);
        return f;
    }

    bool sameKey(const MultilevelTuple& x, const MultilevelTuple& y) const {
        for (std::size_t k : key_)
            if (x.values[k].value != y.values[k].value) return false;
        return true;
    }

    // x subsumes y: every non-null value of y appears in x with the same class.
    static bool subsumes(const MultilevelTuple& x, const MultilevelTuple& y) {
        for (std::size_t i = 0; i < y.values.size(); ++i) {
            if (!y.values[i].value) continue;
            if (x.values[i].value != y.values[i].value || x.values[i].cls != y.values[i].cls) return false;
        }
        return true;
    }

    std::string name_;
    std::vector<std::string> attributes_;
    std::vector<std::size_t> key_;
    std::vector<MultilevelTuple> tuples_;
};

// ===========================================================================
// Section 30.3.2 Role-based access control (pp. 1137-1139).
// ===========================================================================
class RoleBasedAccessControl {
public:
    // CREATE ROLE / DESTROY ROLE (p. 1138)
    bool createRole(const std::string& role) { return !role.empty() && roles_.insert(role).second; }

    bool destroyRole(const std::string& role) {
        if (!roles_.erase(role)) return false;
        for (auto it = juniors_.begin(); it != juniors_.end();) {
            it->second.erase(role);
            it = it->first == role ? juniors_.erase(it) : std::next(it);
        }
        for (auto& u : assignments_) u.second.erase(role);
        permissions_.erase(role);
        for (auto& s : sessions_) s.second.active.erase(role);
        return true;
    }

    // Role hierarchy (p. 1138): GRANT ROLE junior TO senior -- the senior role
    // inherits everything of the junior one. The hierarchy is a partial order, so a
    // grant that would create a cycle (break antisymmetry) is rejected, as is one
    // that would give some user two statically exclusive roles.
    bool grantRole(const std::string& junior, const std::string& senior) {
        if (!roles_.count(junior) || !roles_.count(senior) || junior == senior) return false;
        if (rolesBelow(junior).count(senior)) return false;
        juniors_[senior].insert(junior);
        for (const auto& u : assignments_)
            if (violatesStatic(authorizedRoles(u.first))) {
                juniors_[senior].erase(junior);
                return false;
            }
        return true;
    }

    // Reflexive-transitive closure: the role and every role below it.
    std::set<std::string> rolesBelow(const std::string& role) const {
        std::set<std::string> out;
        std::vector<std::string> stack{role};
        while (!stack.empty()) {
            const std::string r = stack.back();
            stack.pop_back();
            if (!out.insert(r).second) continue;
            auto it = juniors_.find(r);
            if (it != juniors_.end())
                for (const auto& j : it->second) stack.push_back(j);
        }
        return out;
    }

    // Mutual exclusion of roles (p. 1138): authorization time (static) and
    // runtime (dynamic). Complete vs partial exclusion is only named in the book.
    bool addStaticMutualExclusion(const std::string& r1, const std::string& r2) {
        if (!roles_.count(r1) || !roles_.count(r2) || r1 == r2) return false;
        staticExclusive_.insert({std::min(r1, r2), std::max(r1, r2)});
        for (const auto& u : assignments_)
            if (violatesStatic(authorizedRoles(u.first))) {
                staticExclusive_.erase({std::min(r1, r2), std::max(r1, r2)});
                return false;
            }
        return true;
    }

    bool addDynamicMutualExclusion(const std::string& r1, const std::string& r2) {
        if (!roles_.count(r1) || !roles_.count(r2) || r1 == r2) return false;
        dynamicExclusive_.insert({std::min(r1, r2), std::max(r1, r2)});
        return true;
    }

    // User-role assignment; rejected if it violates authorization time exclusion.
    bool assignUser(const std::string& user, const std::string& role) {
        if (!roles_.count(role)) return false;
        std::set<std::string> roles = authorizedRoles(user);
        for (const auto& r : rolesBelow(role)) roles.insert(r);
        if (violatesStatic(roles)) return false;
        assignments_[user].insert(role);
        return true;
    }

    bool revokeUser(const std::string& user, const std::string& role) {
        auto it = assignments_.find(user);
        if (it == assignments_.end() || !it->second.erase(role)) return false;
        for (auto& s : sessions_)
            if (s.second.user == user) {
                const auto still = authorizedRoles(user);
                for (auto a = s.second.active.begin(); a != s.second.active.end();)
                    a = still.count(*a) ? std::next(a) : s.second.active.erase(a);
            }
        return true;
    }

    // Roles a user is authorized for: assigned roles and all roles below them.
    std::set<std::string> authorizedRoles(const std::string& user) const {
        std::set<std::string> out;
        auto it = assignments_.find(user);
        if (it == assignments_.end()) return out;
        for (const auto& r : it->second)
            for (const auto& j : rolesBelow(r)) out.insert(j);
        return out;
    }

    // Privileges are granted to role names (p. 1138), e.g. "SELECT ON EMPLOYEE".
    bool grantPermission(const std::string& role, const std::string& permission) {
        return roles_.count(role) && permissions_[role].insert(permission).second;
    }
    bool revokePermission(const std::string& role, const std::string& permission) {
        auto it = permissions_.find(role);
        return it != permissions_.end() && it->second.erase(permission) > 0;
    }

    // Sessions (p. 1138): a session maps to one user and activates a subset of the
    // user's roles; runtime exclusion is checked on activation.
    int createSession(const std::string& user) {
        const int id = nextSession_++;
        sessions_[id] = Session{user, {}};
        return id;
    }

    bool activateRole(int session, const std::string& role) {
        auto it = sessions_.find(session);
        if (it == sessions_.end() || !authorizedRoles(it->second.user).count(role)) return false;
        std::set<std::string> effective;
        for (const auto& a : it->second.active)
            for (const auto& r : rolesBelow(a)) effective.insert(r);
        for (const auto& r : rolesBelow(role)) effective.insert(r);
        for (const auto& p : dynamicExclusive_)
            if (effective.count(p.first) && effective.count(p.second)) return false;
        it->second.active.insert(role);
        return true;
    }

    bool deactivateRole(int session, const std::string& role) {
        auto it = sessions_.find(session);
        return it != sessions_.end() && it->second.active.erase(role) > 0;
    }

    // Access check: some active role (or a role below it) holds the permission.
    bool checkAccess(int session, const std::string& permission) const {
        auto it = sessions_.find(session);
        if (it == sessions_.end()) return false;
        for (const auto& a : it->second.active)
            if (roleHasPermission(a, permission)) return true;
        return false;
    }

    // Access check over all authorized roles (no session).
    bool userHasPermission(const std::string& user, const std::string& permission) const {
        auto it = assignments_.find(user);
        if (it == assignments_.end()) return false;
        for (const auto& r : it->second)
            if (roleHasPermission(r, permission)) return true;
        return false;
    }

private:
    struct Session {
        std::string user;
        std::set<std::string> active;
    };

    bool roleHasPermission(const std::string& role, const std::string& permission) const {
        for (const auto& r : rolesBelow(role)) {
            auto p = permissions_.find(r);
            if (p != permissions_.end() && p->second.count(permission)) return true;
        }
        return false;
    }

    bool violatesStatic(const std::set<std::string>& roles) const {
        for (const auto& p : staticExclusive_)
            if (roles.count(p.first) && roles.count(p.second)) return true;
        return false;
    }

    std::set<std::string> roles_;
    std::map<std::string, std::set<std::string>> juniors_;   // senior -> directly granted juniors
    std::map<std::string, std::set<std::string>> assignments_;
    std::map<std::string, std::set<std::string>> permissions_;
    std::set<std::pair<std::string, std::string>> staticExclusive_;
    std::set<std::pair<std::string, std::string>> dynamicExclusive_;
    std::map<int, Session> sessions_;
    int nextSession_ = 1;
};

// ===========================================================================
// Section 30.3.3 Label-based security / row-level access control (pp. 1139-1140)
// and Section 30.10 Oracle label security with VPD (pp. 1155-1158).
// ===========================================================================

// A label: a numeric level (higher = more sensitive, p. 1140), optional
// compartments and hierarchical groups (Section 30.10.3, p. 1157).
struct SecurityLabel {
    int level = 0;
    std::set<std::string> compartments;
    std::set<std::string> groups;
};

class RowLevelPolicy {
public:
    // The predicate (WHERE clause) returned by a VPD policy function (p. 1156).
    struct Predicate {
        std::string column;
        std::string value;
        std::string text() const { return column + " = '" + value + "'"; }
    };
    using PolicyFunction = std::function<std::optional<Predicate>(const std::string& user)>;

    struct Row {
        std::map<std::string, std::string> values;
        SecurityLabel label;
    };

    explicit RowLevelPolicy(std::string table) : table_(std::move(table)) {}

    const std::string& table() const { return table_; }

    // Groups are hierarchical: "a group can be associated with a parent group" (p. 1157).
    void setGroupParent(const std::string& child, const std::string& parent) { parent_[child] = parent; }

    // userGroup includes dataGroup if equal or an ancestor (WR includes WR_SAL).
    bool groupIncludes(const std::string& userGroup, const std::string& dataGroup) const {
        std::string g = dataGroup;
        for (std::size_t steps = 0; steps <= parent_.size(); ++steps) {
            if (g == userGroup) return true;
            auto it = parent_.find(g);
            if (it == parent_.end()) return false;
            g = it->second;
        }
        return false;
    }

    // Figure 30.5 (pp. 1157-1158): the user's level must be >= the row's level, the
    // user must have every compartment of the row, and, if the row names groups,
    // one of the user's groups must include one of them.
    bool labelPermitsAccess(const SecurityLabel& user, const SecurityLabel& data) const {
        if (user.level < data.level) return false;
        for (const auto& c : data.compartments)
            if (!user.compartments.count(c)) return false;
        if (data.groups.empty()) return true;
        for (const auto& ug : user.groups)
            for (const auto& dg : data.groups)
                if (groupIncludes(ug, dg)) return true;
        return false;
    }

    // The DBA gives the user a (maximum) label and a minimum level; the session label
    // starts as the default = the maximum label (p. 1139).
    void setUserLabel(const std::string& user, const SecurityLabel& maximum, int minimumLevel) {
        users_[user] = UserLabels{maximum, minimumLevel, maximum};
    }

    bool setSessionLevel(const std::string& user, int level) {
        auto it = users_.find(user);
        if (it == users_.end() || level < it->second.minimumLevel || level > it->second.maximum.level) return false;
        it->second.session.level = level;
        return true;
    }

    // DAC privileges on the table (label security is applied on top of DAC, p. 1140).
    void grantPrivilege(const std::string& user, Privilege p) { dac_.insert({user, p}); }

    // DBMS_RLS binds a policy function to the table (p. 1156).
    void addPolicy(PolicyFunction f) { policy_ = std::move(f); }

    // VPD: "The policy function returns a predicate (a WHERE clause) that is then
    // appended to the user's SQL statement" (p. 1156). An existing WHERE condition
    // is parenthesized before AND-ing the predicate (deterministic choice).
    std::string rewrite(const std::string& user, const std::string& sql) const {
        if (!policy_) return sql;
        const auto p = policy_(user);
        if (!p) return sql;
        std::string body = sql;
        while (!body.empty() && std::isspace(static_cast<unsigned char>(body.back()))) body.pop_back();
        const bool semicolon = !body.empty() && body.back() == ';';
        if (semicolon) body.pop_back();
        while (!body.empty() && std::isspace(static_cast<unsigned char>(body.back()))) body.pop_back();
        const std::size_t w = toUpper(body).find(" WHERE ");
        if (w == std::string::npos)
            body += " WHERE " + p->text();
        else
            body = body.substr(0, w) + " WHERE (" + body.substr(w + 7) + ") AND " + p->text();
        return semicolon ? body + ";" : body;
    }

    // The DBA sets an initial row label (p. 1140).
    std::size_t insertLabeledRow(const std::map<std::string, std::string>& values, const SecurityLabel& label) {
        rows_.push_back(Row{values, label});
        return rows_.size() - 1;
    }

    // A user inserts a row (needs INSERT). With no label given, the row label is the
    // user's session label; a chosen level must lie between the user's minimum level
    // and the current session level (pp. 1139-1140).
    std::optional<std::size_t> insertRow(const std::string& user, const std::map<std::string, std::string>& values,
                                         std::optional<int> level = std::nullopt) {
        auto it = users_.find(user);
        if (it == users_.end() || !dac_.count({user, Privilege::INSERT})) return std::nullopt;
        SecurityLabel label = it->second.session;
        if (level) {
            if (*level < it->second.minimumLevel || *level > it->second.session.level) return std::nullopt;
            label.level = *level;
        }
        return insertLabeledRow(values, label);
    }

    // Figure 30.4 (p. 1157): check DAC (SELECT on the table), then add the VPD
    // predicate, then enforce the row labels. Returns the accessible row indices,
    // or nullopt if DAC denies the request.
    std::optional<std::vector<std::size_t>> select(const std::string& user) const {
        if (!dac_.count({user, Privilege::SELECT})) return std::nullopt;
        std::vector<std::size_t> out;
        auto u = users_.find(user);
        if (u == users_.end()) return out;   // no label: no rows
        const std::optional<Predicate> pred = policy_ ? policy_(user) : std::nullopt;
        for (std::size_t i = 0; i < rows_.size(); ++i) {
            if (pred) {
                auto v = rows_[i].values.find(pred->column);
                if (v == rows_[i].values.end() || v->second != pred->value) continue;
            }
            if (labelPermitsAccess(u->second.session, rows_[i].label)) out.push_back(i);
        }
        return out;
    }

    const Row& row(std::size_t i) const { return rows_.at(i); }

private:
    struct UserLabels {
        SecurityLabel maximum;
        int minimumLevel = 0;
        SecurityLabel session;
    };

    std::string table_;
    std::map<std::string, std::string> parent_;
    std::map<std::string, UserLabels> users_;
    std::set<std::pair<std::string, Privilege>> dac_;
    PolicyFunction policy_;
    std::vector<Row> rows_;
};

// ===========================================================================
// Section 30.4 SQL injection (pp. 1143-1146). A tiny mock executor over an
// in-memory USERS(username, password) table understanding only
//   SELECT * FROM users [WHERE cond]   and   DELETE FROM users [WHERE cond]
// where cond uses =, AND, OR, parentheses, string literals ('' escapes a quote),
// ';' between statements, '--' comments and '?' placeholders (bind variables).
// ===========================================================================
class LoginQuery {
public:
    struct User {
        std::string username;
        std::string password;
    };

    struct ExecutionResult {
        bool ok = true;
        std::string error;
        std::vector<User> rows;              // rows returned by SELECT statements
        std::size_t statementsExecuted = 0;
        std::size_t rowsDeleted = 0;
    };

    // The application's prepared statement (Section 30.4.3, p. 1145).
    static constexpr const char* kParameterizedQuery = "SELECT * FROM users WHERE username = ? and PASSWORD = ?";

    void addUser(const std::string& username, const std::string& password) { users_.push_back({username, password}); }
    std::size_t userCount() const { return users_.size(); }

    // The simplistic authentication query built by string concatenation (p. 1143):
    // SELECT * FROM users WHERE username = 'jake' and PASSWORD = 'jakespasswd';
    static std::string buildConcatenatedQuery(const std::string& username, const std::string& password) {
        return "SELECT * FROM users WHERE username = '" + username + "' and PASSWORD = '" + password + "';";
    }

    // Execute SQL text (every input has already been pasted into the text).
    ExecutionResult execute(const std::string& sql) {
        std::vector<Token> tokens;
        ExecutionResult r;
        if (!tokenize(sql, tokens, r.error)) {
            r.ok = false;
            return r;
        }
        return run(tokens);
    }

    // Bind variables (p. 1145): the statement text is tokenized first, then each
    // '?' is replaced by a literal token holding the bound value. The value is never
    // parsed as SQL, so it cannot change the structure of the statement.
    ExecutionResult executePrepared(const std::string& sql, const std::vector<std::string>& bindValues) {
        std::vector<Token> tokens;
        ExecutionResult r;
        if (!tokenize(sql, tokens, r.error)) {
            r.ok = false;
            return r;
        }
        std::size_t next = 0;
        for (auto& t : tokens) {
            if (t.kind != Token::Kind::Placeholder) continue;
            if (next >= bindValues.size()) {
                r.ok = false;
                r.error = "unbound parameter";
                return r;
            }
            t = Token{Token::Kind::Literal, bindValues[next++]};
        }
        if (next != bindValues.size()) {
            r.ok = false;
            r.error = "too many bind values";
            return r;
        }
        return run(tokens);
    }

    // "checks to see if any rows were returned" (p. 1143)
    bool loginConcatenated(const std::string& username, const std::string& password) {
        const auto r = execute(buildConcatenatedQuery(username, password));
        return r.ok && !r.rows.empty();
    }

    bool loginParameterized(const std::string& username, const std::string& password) {
        const auto r = executePrepared(kParameterizedQuery, {username, password});
        return r.ok && !r.rows.empty();
    }

    // Filtering input (p. 1146): replace the delimiter ' by '' (SQL Replace).
    static std::string escapeQuotes(const std::string& input) {
        std::string out;
        for (char c : input) {
            out += c;
            if (c == '\'') out += '\'';
        }
        return out;
    }

    bool loginFiltered(const std::string& username, const std::string& password) {
        return loginConcatenated(escapeQuotes(username), escapeQuotes(password));
    }

    // Function call injection example (p. 1144):
    // SELECT TRANSLATE ('user input', '98765432', '9876') FROM dual;
    static std::string buildTranslateQuery(const std::string& userInput) {
        return "SELECT TRANSLATE ('" + userInput + "', '98765432', '9876') FROM dual;";
    }

    // Function names called outside string literals (identifier followed by '(').
    static std::vector<std::string> functionCalls(const std::string& sql) {
        std::vector<Token> tokens;
        std::string error;
        std::vector<std::string> out;
        if (!tokenize(sql, tokens, error)) return out;
        for (std::size_t i = 0; i + 1 < tokens.size(); ++i)
            if (tokens[i].kind == Token::Kind::Identifier && tokens[i + 1].kind == Token::Kind::Symbol &&
                tokens[i + 1].text == "(")
                out.push_back(toUpper(tokens[i].text));
        return out;
    }

    // Function security (p. 1146): only the listed functions may be called.
    static bool functionSecurityAllows(const std::string& sql, const std::set<std::string>& allowed) {
        for (const auto& f : functionCalls(sql))
            if (!allowed.count(f)) return false;
        return true;
    }

private:
    struct Token {
        enum class Kind { Identifier, Literal, Symbol, Placeholder };
        Kind kind;
        std::string text;
    };

    struct Operand {
        bool isColumn = false;
        std::string text;
    };

    // kind 0 = OR, 1 = AND, 2 = equality comparison a = b
    struct Node {
        int kind = 2;
        int left = -1;
        int right = -1;
        Operand a;
        Operand b;
    };

    static bool tokenize(const std::string& s, std::vector<Token>& out, std::string& error) {
        std::size_t i = 0;
        while (i < s.size()) {
            const char c = s[i];
            if (std::isspace(static_cast<unsigned char>(c))) {
                ++i;
            } else if (c == '-' && i + 1 < s.size() && s[i + 1] == '-') {
                while (i < s.size() && s[i] != '\n') ++i;   // comment to end of line
            } else if (c == '\'') {
                std::string lit;
                bool closed = false;
                ++i;
                while (i < s.size()) {
                    if (s[i] == '\'') {
                        if (i + 1 < s.size() && s[i + 1] == '\'') {
                            lit += '\'';
                            i += 2;
                            continue;
                        }
                        ++i;
                        closed = true;
                        break;
                    }
                    lit += s[i++];
                }
                if (!closed) {
                    error = "unterminated string literal";
                    return false;
                }
                out.push_back(Token{Token::Kind::Literal, lit});
            } else if (c == '|' && i + 1 < s.size() && s[i + 1] == '|') {
                out.push_back(Token{Token::Kind::Symbol, "||"});
                i += 2;
            } else if (c == '*' || c == '=' || c == '(' || c == ')' || c == ';' || c == ',') {
                out.push_back(Token{Token::Kind::Symbol, std::string(1, c)});
                ++i;
            } else if (c == '?') {
                out.push_back(Token{Token::Kind::Placeholder, "?"});
                ++i;
            } else if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
                std::string id;
                while (i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_' || s[i] == '.'))
                    id += s[i++];
                out.push_back(Token{Token::Kind::Identifier, id});
            } else {
                error = std::string("unexpected character ") + c;
                return false;
            }
        }
        return true;
    }

    struct WhereParser {
        const std::vector<Token>& t;
        std::size_t pos;
        std::vector<Node> nodes;
        std::string error;

        WhereParser(const std::vector<Token>& tokens, std::size_t start) : t(tokens), pos(start) {}

        bool atSymbol(const char* s) const {
            return pos < t.size() && t[pos].kind == Token::Kind::Symbol && t[pos].text == s;
        }
        bool atKeyword(const char* k) const {
            return pos < t.size() && t[pos].kind == Token::Kind::Identifier && iequals(t[pos].text, k);
        }
        int add(const Node& n) {
            nodes.push_back(n);
            return static_cast<int>(nodes.size()) - 1;
        }
        // AND binds tighter than OR (standard SQL precedence).
        int parseOr() {
            int l = parseAnd();
            while (l >= 0 && atKeyword("OR")) {
                ++pos;
                const int r = parseAnd();
                if (r < 0) return -1;
                l = add(Node{0, l, r, {}, {}});
            }
            return l;
        }
        int parseAnd() {
            int l = parsePrimary();
            while (l >= 0 && atKeyword("AND")) {
                ++pos;
                const int r = parsePrimary();
                if (r < 0) return -1;
                l = add(Node{1, l, r, {}, {}});
            }
            return l;
        }
        int parsePrimary() {
            if (atSymbol("(")) {
                ++pos;
                const int e = parseOr();
                if (e < 0) return -1;
                if (!atSymbol(")")) {
                    error = "expected )";
                    return -1;
                }
                ++pos;
                return e;
            }
            Operand a, b;
            if (!parseOperand(a)) return -1;
            if (!atSymbol("=")) {
                error = "expected =";
                return -1;
            }
            ++pos;
            if (!parseOperand(b)) return -1;
            return add(Node{2, -1, -1, a, b});
        }
        bool parseOperand(Operand& o) {
            if (pos >= t.size()) {
                error = "unexpected end of condition";
                return false;
            }
            const Token& k = t[pos];
            if (k.kind == Token::Kind::Literal) {
                o = Operand{false, k.text};
            } else if (k.kind == Token::Kind::Identifier && !atKeyword("AND") && !atKeyword("OR")) {
                if (!iequals(k.text, "username") && !iequals(k.text, "password")) {
                    error = "unknown column " + k.text;
                    return false;
                }
                o = Operand{true, k.text};
            } else {
                error = "unexpected token " + k.text;
                return false;
            }
            ++pos;
            return true;
        }
    };

    static std::string operandValue(const Operand& o, const User& u) {
        if (!o.isColumn) return o.text;
        return iequals(o.text, "username") ? u.username : u.password;
    }

    static bool eval(const std::vector<Node>& nodes, int i, const User& u) {
        const Node& n = nodes[static_cast<std::size_t>(i)];
        if (n.kind == 0) return eval(nodes, n.left, u) || eval(nodes, n.right, u);
        if (n.kind == 1) return eval(nodes, n.left, u) && eval(nodes, n.right, u);
        return operandValue(n.a, u) == operandValue(n.b, u);
    }

    static bool isKeyword(const std::vector<Token>& st, std::size_t i, const char* k) {
        return i < st.size() && st[i].kind == Token::Kind::Identifier && iequals(st[i].text, k);
    }

    // Executes all ';'-separated statements; stops at the first error.
    ExecutionResult run(const std::vector<Token>& tokens) {
        ExecutionResult r;
        std::vector<Token> current;
        for (std::size_t i = 0; i <= tokens.size(); ++i) {
            const bool end = i == tokens.size() || (tokens[i].kind == Token::Kind::Symbol && tokens[i].text == ";");
            if (!end) {
                current.push_back(tokens[i]);
                continue;
            }
            if (!current.empty()) {
                if (!runStatement(current, r)) {
                    r.ok = false;
                    return r;
                }
                ++r.statementsExecuted;
            }
            current.clear();
        }
        return r;
    }

    bool runStatement(const std::vector<Token>& st, ExecutionResult& r) {
        std::size_t pos = 0;
        bool isSelect = false;
        if (isKeyword(st, 0, "SELECT") && st.size() > 1 && st[1].kind == Token::Kind::Symbol && st[1].text == "*") {
            isSelect = true;
            pos = 2;
        } else if (isKeyword(st, 0, "DELETE")) {
            pos = 1;
        } else {
            r.error = "unsupported statement";
            return false;
        }
        if (!isKeyword(st, pos, "FROM") || !isKeyword(st, pos + 1, "users")) {
            r.error = "expected FROM users";
            return false;
        }
        pos += 2;
        WhereParser parser(st, pos);
        int root = -1;
        if (pos < st.size()) {
            if (!isKeyword(st, pos, "WHERE")) {
                r.error = "expected WHERE";
                return false;
            }
            parser.pos = pos + 1;
            root = parser.parseOr();
            if (root < 0) {
                r.error = parser.error;
                return false;
            }
            if (parser.pos != st.size()) {
                r.error = "unexpected tokens after condition";
                return false;
            }
        }
        if (isSelect) {
            for (const auto& u : users_)
                if (root < 0 || eval(parser.nodes, root, u)) r.rows.push_back(u);
        } else {
            const std::size_t before = users_.size();
            users_.erase(std::remove_if(users_.begin(), users_.end(),
                                        [&](const User& u) { return root < 0 || eval(parser.nodes, root, u); }),
                         users_.end());
            r.rowsDeleted += before - users_.size();
        }
        return true;
    }

    std::vector<User> users_;
};

// ===========================================================================
// Section 30.5 Statistical database security (pp. 1146-1147).
// PERSON(Name, Ssn, Income, Address, City, State, Zip, Sex, Last_degree), Fig. 30.3.
// ===========================================================================
struct Person {
    std::string name;
    std::string ssn;
    double income = 0;
    std::string address;
    std::string city;
    std::string state;
    std::string zip;
    std::string sex;
    std::string lastDegree;
};

// A selection condition defining a population (p. 1146): a conjunction of terms
// "attribute IN {values}" (one value = equality, several = an OR on that attribute,
// e.g. Last_degree = 'M.S.' OR Last_degree = 'Ph.D.').
struct Condition {
    std::vector<std::pair<std::string, std::set<std::string>>> terms;
    Condition& where(const std::string& attribute, std::set<std::string> values) {
        terms.emplace_back(attribute, std::move(values));
        return *this;
    }
};

enum class Aggregate { COUNT, SUM, AVG, MIN, MAX };

struct StatisticalResult {
    bool allowed = false;
    double value = 0;
    std::string reason;   // why a query was refused
};

class StatisticalDatabase {
public:
    void insert(const Person& p) { persons_.push_back(p); }
    std::size_t size() const { return persons_.size(); }

    // Statistical query over Income, e.g. Q1: SELECT COUNT(*) FROM PERSON WHERE <c>;
    // Q2: SELECT AVG(Income) FROM PERSON WHERE <c>;  (p. 1147)
    StatisticalResult query(Aggregate agg, const Condition& c) {
        StatisticalResult r;
        const std::vector<std::size_t> set = querySet(c);
        if (minimumQuerySetSize_ > 0 && set.size() < minimumQuerySetSize_) {
            r.reason = "query set smaller than the threshold";
            return r;
        }
        if (maximumOverlap_) {
            for (const auto& prev : history_) {
                std::size_t overlap = 0;
                for (std::size_t i : set)
                    if (std::binary_search(prev.begin(), prev.end(), i)) ++overlap;
                if (overlap > *maximumOverlap_) {
                    r.reason = "query set overlaps a previous query set too much";
                    return r;
                }
            }
        }
        if (!partitionAttributes_.empty() && !respectsPartitioning(set)) {
            r.reason = "query does not refer to complete groups of the partition";
            return r;
        }
        r.allowed = true;
        r.value = compute(agg, set) + nextNoise();
        history_.push_back(set);
        return r;
    }

    // "statistical users are not allowed to retrieve individual data, such as the
    // income of a specific person" (p. 1146): always refused.
    StatisticalResult retrieveIndividual(const std::string& name, const std::string& attribute) const {
        StatisticalResult r;
        r.reason = "individual query refused: " + attribute + " of " + name;
        return r;
    }

    // Countermeasures (p. 1147).
    // 1. No statistical query when the population falls below a threshold.
    void setMinimumQuerySetSize(std::size_t k) { minimumQuerySetSize_ = k; }
    // 2. Prohibit sequences of queries that refer repeatedly to the same population:
    //    refuse a query whose set shares more than `r` tuples with an answered one.
    void setMaximumOverlap(std::optional<std::size_t> r) { maximumOverlap_ = r; }
    // 3. Noise: a deterministic pseudo-random perturbation in [-amplitude, amplitude].
    void setNoise(double amplitude, std::uint64_t seed) {
        noiseAmplitude_ = amplitude;
        noiseState_ = seed;
    }
    // 4. Partitioning: records form groups (equal values on `attributes`) of a
    //    minimum size; a query must refer to complete groups only.
    void setPartitioning(const std::vector<std::string>& attributes, std::size_t minimumGroupSize) {
        partitionAttributes_ = attributes;
        minimumGroupSize_ = minimumGroupSize;
    }
    void clearHistory() { history_.clear(); }

    static std::string attributeValue(const Person& p, const std::string& attribute) {
        if (attribute == "Name") return p.name;
        if (attribute == "Ssn") return p.ssn;
        if (attribute == "Address") return p.address;
        if (attribute == "City") return p.city;
        if (attribute == "State") return p.state;
        if (attribute == "Zip") return p.zip;
        if (attribute == "Sex") return p.sex;
        if (attribute == "Last_degree") return p.lastDegree;
        throw std::invalid_argument("unknown PERSON attribute " + attribute);
    }

private:
    std::vector<std::size_t> querySet(const Condition& c) const {
        std::vector<std::size_t> out;
        for (std::size_t i = 0; i < persons_.size(); ++i) {
            bool ok = true;
            for (const auto& t : c.terms)
                if (!t.second.count(attributeValue(persons_[i], t.first))) ok = false;
            if (ok) out.push_back(i);
        }
        return out;
    }

    double compute(Aggregate agg, const std::vector<std::size_t>& set) const {
        if (agg == Aggregate::COUNT) return static_cast<double>(set.size());
        if (set.empty()) return 0;   // empty population: report 0 (deterministic choice)
        double sum = 0, mn = persons_[set.front()].income, mx = mn;
        for (std::size_t i : set) {
            sum += persons_[i].income;
            mn = std::min(mn, persons_[i].income);
            mx = std::max(mx, persons_[i].income);
        }
        switch (agg) {
            case Aggregate::SUM: return sum;
            case Aggregate::AVG: return sum / static_cast<double>(set.size());
            case Aggregate::MIN: return mn;
            case Aggregate::MAX: return mx;
            case Aggregate::COUNT: break;
        }
        return 0;
    }

    double nextNoise() {
        if (noiseAmplitude_ <= 0) return 0;
        noiseState_ = noiseState_ * 6364136223846793005ULL + 1442695040888963407ULL;   // LCG
        const double unit = static_cast<double>(noiseState_ >> 11) / 9007199254740992.0;   // [0, 1)
        return (2 * unit - 1) * noiseAmplitude_;
    }

    std::string groupKey(const Person& p) const {
        std::string k;
        for (const auto& a : partitionAttributes_) k += attributeValue(p, a) + "|";
        return k;
    }

    bool respectsPartitioning(const std::vector<std::size_t>& set) const {
        std::map<std::string, std::size_t> groupSize, inSet;
        for (const auto& p : persons_) ++groupSize[groupKey(p)];
        for (std::size_t i : set) ++inSet[groupKey(persons_[i])];
        for (const auto& g : inSet)
            if (g.second != groupSize[g.first] || g.second < minimumGroupSize_) return false;
        return true;
    }

    std::vector<Person> persons_;
    std::size_t minimumQuerySetSize_ = 0;
    std::optional<std::size_t> maximumOverlap_;
    double noiseAmplitude_ = 0;
    std::uint64_t noiseState_ = 0;
    std::vector<std::string> partitionAttributes_;
    std::size_t minimumGroupSize_ = 0;
    std::vector<std::vector<std::size_t>> history_;   // answered query sets (sorted)
};

// ===========================================================================
// Section 30.6 Flow control (pp. 1147-1148).
// A flow from X to Y (a program reads X and writes Y) is allowed only if Y's
// class is at least as high as X's.
//
// Section 30.6.1 Covert channels (pp. 1148-1149), description only: a covert
// channel passes information from a higher to a lower level by improper means.
// Timing channels convey it through the timing of events; storage channels
// through accessing system information otherwise inaccessible to the user (e.g. a
// U user inferring a hidden value from a rejected update, p. 1137, which is why
// MultilevelRelation::update polyinstantiates rather than rejects). Locking
// prevents storage channels; controlled multiprogramming prevents timing channels.
// ===========================================================================
class FlowControl {
public:
    void classify(const std::string& object, SecurityClass c) { classes_[object] = c; }

    // Transfer from sender to receiver allowed iff receiver's class >= sender's.
    static bool flowPermitted(SecurityClass from, SecurityClass to) { return dominates(to, from); }

    bool flowPermitted(const std::string& from, const std::string& to) const {
        auto f = classes_.find(from);
        auto t = classes_.find(to);
        return f != classes_.end() && t != classes_.end() && flowPermitted(f->second, t->second);
    }

    // Explicit flow: Y := f(X1, ..., Xn)  -- every Xi flows into Y.
    bool explicitFlowPermitted(const std::string& y, const std::vector<std::string>& xs) const {
        for (const auto& x : xs)
            if (!flowPermitted(x, y)) return false;
        return true;
    }

    // Implicit flow: if f(Xm+1, ..., Xn) then Y := f(X1, ..., Xm)  -- both the
    // condition variables and the assigned variables flow into Y.
    bool implicitFlowPermitted(const std::string& y, const std::vector<std::string>& conditionXs,
                               const std::vector<std::string>& assignedXs) const {
        return explicitFlowPermitted(y, conditionXs) && explicitFlowPermitted(y, assignedXs);
    }

    // Program clearance (p. 1148): read a segment only if the program's class is as
    // high as the segment's; write only if it is as low as the segment's.
    static bool programMayRead(SecurityClass program, SecurityClass segment) { return dominates(program, segment); }
    static bool programMayWrite(SecurityClass program, SecurityClass segment) { return dominates(segment, program); }

    // The simplest flow policy (p. 1148): classes confidential (C) and
    // nonconfidential (N); all flows allowed except from C to N.
    static bool confidentialPolicyPermits(bool fromConfidential, bool toConfidential) {
        return !(fromConfidential && !toConfidential);
    }

private:
    std::map<std::string, SecurityClass> classes_;
};

// ===========================================================================
// Section 30.7 Encryption (pp. 1149-1153).
//
// Description only: DES (Section 30.7.1, p. 1150) encrypts 64-bit blocks with a
// 56-bit effective key through 16 cycles of substitution and permutation; AES uses
// 128-bit blocks and 128/192/256-bit keys; TripleDES is a legacy fallback.
// Symmetric (secret) key algorithms (Section 30.7.2, pp. 1150-1151) use one key for
// both encryption and decryption, and the key must be shared (possibly derived from
// a password: password-based encryption).
//
// ToyRSA follows "The RSA Public Key Encryption Algorithm" (Section 30.7.3, p. 1152)
// exactly. It is a TEACHING TOY with tiny numbers and NO padding: it is NOT SECURE
// and must never be used to protect real data.
// ===========================================================================

// Section 30.7.5 (p. 1153): a certificate binds an owner's identity to a public key
// and is signed by a certification authority (CA).
struct DigitalCertificate {
    std::string ownerDistinguishedName;   // 1. owner information (DN)
    std::uint64_t publicN = 0;            // 2. owner's public key (n, e)
    std::uint64_t publicE = 0;
    std::string issueDate;                // 3. date of issue
    std::string validFrom;                // 4. validity period
    std::string validTo;
    std::string issuer;                   // 5. issuer identifier
    std::uint64_t signature = 0;          // 6. CA's digital signature

    std::string signedText() const {
        return ownerDistinguishedName + "|" + std::to_string(publicN) + "|" + std::to_string(publicE) + "|" +
               issueDate + "|" + validFrom + "|" + validTo + "|" + issuer;
    }
};

class ToyRSA {
public:
    // n = a x b for distinct primes a, b; e relatively prime to (a - 1) x (b - 1);
    // d computed from d x e = 1 mod ((a - 1) x (b - 1))  (p. 1152).
    ToyRSA(std::uint64_t a, std::uint64_t b, std::uint64_t e) : a_(a), b_(b), e_(e) {
        if (!isPrime(a) || !isPrime(b) || a == b) throw std::invalid_argument("a and b must be distinct primes");
        if (a > 0xFFFFFFFFULL / b) throw std::invalid_argument("n = a x b does not fit");
        n_ = a * b;
        phi_ = (a - 1) * (b - 1);
        if (e <= 1 || e >= n_ || gcd(e, phi_) != 1)
            throw std::invalid_argument("e must be in (1, n) and relatively prime to (a-1)(b-1)");
        d_ = modInverse(e, phi_);
    }

    std::uint64_t a() const { return a_; }
    std::uint64_t b() const { return b_; }
    std::uint64_t n() const { return n_; }
    std::uint64_t e() const { return e_; }
    std::uint64_t d() const { return d_; }
    std::uint64_t phi() const { return phi_; }

    // Overflow-safe (a * b) mod m without __int128 (double-and-add).
    static std::uint64_t mulmod(std::uint64_t a, std::uint64_t b, std::uint64_t m) {
        a %= m;
        b %= m;
        if (a <= 0xFFFFFFFFULL && b <= 0xFFFFFFFFULL) return (a * b) % m;
        std::uint64_t r = 0;
        while (b > 0) {
            if (b & 1U) r = (r >= m - a) ? r - (m - a) : r + a;
            a = (a >= m - a) ? a - (m - a) : a + a;
            b >>= 1;
        }
        return r;
    }

    // Square-and-multiply modular exponentiation: base^exp mod m.
    static std::uint64_t powmod(std::uint64_t base, std::uint64_t exp, std::uint64_t m) {
        if (m == 1) return 0;
        std::uint64_t result = 1;
        base %= m;
        while (exp > 0) {
            if (exp & 1U) result = mulmod(result, base, m);
            base = mulmod(base, base, m);
            exp >>= 1;
        }
        return result;
    }

    static std::uint64_t gcd(std::uint64_t x, std::uint64_t y) {
        while (y != 0) {
            const std::uint64_t t = x % y;
            x = y;
            y = t;
        }
        return x;
    }

    // Extended Euclid: x with (a * x) mod m == 1 (requires gcd(a, m) == 1).
    static std::uint64_t modInverse(std::uint64_t a, std::uint64_t m) {
        std::int64_t oldR = static_cast<std::int64_t>(a % m), r = static_cast<std::int64_t>(m);
        std::int64_t oldS = 1, s = 0;
        while (r != 0) {
            const std::int64_t q = oldR / r;
            std::int64_t t = oldR - q * r;
            oldR = r;
            r = t;
            t = oldS - q * s;
            oldS = s;
            s = t;
        }
        if (oldR != 1) throw std::invalid_argument("no modular inverse");
        std::int64_t x = oldS % static_cast<std::int64_t>(m);
        if (x < 0) x += static_cast<std::int64_t>(m);
        return static_cast<std::uint64_t>(x);
    }

    static bool isPrime(std::uint64_t x) {
        if (x < 2) return false;
        for (std::uint64_t i = 2; i <= x / i; ++i)
            if (x % i == 0) return false;
        return true;
    }

    // Encryption with the (receiver's) public key: P^e mod n, for a block 0 <= P < n.
    std::uint64_t encrypt(std::uint64_t plaintext) const { return encryptWith(plaintext, e_, n_); }
    static std::uint64_t encryptWith(std::uint64_t plaintext, std::uint64_t e, std::uint64_t n) {
        if (plaintext >= n) throw std::invalid_argument("plaintext block must be < n");
        return powmod(plaintext, e, n);
    }

    // Decryption with the private key: (P^e)^d mod n = P.
    std::uint64_t decrypt(std::uint64_t ciphertext) const { return powmod(ciphertext, d_, n_); }

    // Section 30.7.4 (pp. 1152-1153): signatures use the private key (the keys d
    // and e "can be interchanged", p. 1152); anyone verifies with the public key.
    std::uint64_t sign(std::uint64_t message) const {
        if (message >= n_) throw std::invalid_argument("message block must be < n");
        return powmod(message, d_, n_);
    }
    bool verify(std::uint64_t message, std::uint64_t signature) const { return verifyWith(message, signature, e_, n_); }
    static bool verifyWith(std::uint64_t message, std::uint64_t signature, std::uint64_t e, std::uint64_t n) {
        return message < n && powmod(signature, e, n) == message;
    }

    // "each digital signature a function of the message that it is signing, together
    // with a timestamp" (p. 1152). Toy digest (polynomial hash mod n) -- NOT a
    // cryptographic message digest.
    static std::uint64_t toyDigest(const std::string& text, std::uint64_t n) {
        std::uint64_t h = 0;
        for (unsigned char c : text) h = (mulmod(h, 131, n) + c) % n;
        return h;
    }
    std::uint64_t signMessage(const std::string& text, const std::string& timestamp) const {
        return sign(toyDigest(text + "@" + timestamp, n_));
    }
    bool verifyMessage(const std::string& text, const std::string& timestamp, std::uint64_t signature) const {
        return verify(toyDigest(text + "@" + timestamp, n_), signature);
    }

    // The CA (this key pair) signs a digest of all certificate fields (p. 1153).
    DigitalCertificate issueCertificate(const std::string& ownerDN, std::uint64_t ownerN, std::uint64_t ownerE,
                                        const std::string& issueDate, const std::string& validFrom,
                                        const std::string& validTo, const std::string& issuer) const {
        DigitalCertificate c{ownerDN, ownerN, ownerE, issueDate, validFrom, validTo, issuer, 0};
        c.signature = sign(toyDigest(c.signedText(), n_));
        return c;
    }
    static bool verifyCertificate(const DigitalCertificate& c, std::uint64_t caE, std::uint64_t caN) {
        return verifyWith(toyDigest(c.signedText(), caN), c.signature, caE, caN);
    }

private:
    std::uint64_t a_, b_, e_;
    std::uint64_t n_ = 0, phi_ = 0, d_ = 0;
};

}  // namespace security
}  // namespace dbbook
