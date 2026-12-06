// ============================================================================
// er_mapping.cpp
//
// Textbook algorithms from:
//   Elmasri & Navathe, Fundamentals of Database Systems, 7th edition.
//
// Implemented chapters / steps (printed-page numbers in parentheses):
//
//   Chapter 9 - ER/EER-to-Relational Mapping
//     Step 1  Mapping of Regular Entity Types            (p. 291)
//     Step 2  Mapping of Weak Entity Types               (p. 292)
//     Step 3  Mapping of Binary 1:1 Relationship Types   (p. 293-294)
//               option 1 foreign-key approach
//               option 2 merged-relation approach
//               option 3 cross-reference / relationship-relation approach
//     Step 4  Mapping of Binary 1:N Relationship Types   (p. 294)
//               option 1 foreign-key approach
//               option 2 cross-reference / relationship relation
//     Step 5  Mapping of Binary M:N Relationship Types   (p. 294-295)
//     Step 6  Mapping of Multivalued Attributes          (p. 295)
//     Step 7  Mapping of N-ary Relationship Types        (p. 296)
//     Table 9.1 ER-to-Relational correspondence          (p. 297)
//     Step 8  Options for Mapping Specialization/Generalization (p. 298-301)
//               8A multiple relations: superclass + subclasses
//               8B multiple relations: subclass relations only (total)
//               8C single relation, one type attribute (disjoint)
//               8D single relation, multiple Boolean type attributes (overlapping)
//     Shared subclasses (multiple inheritance)            (p. 301)
//     Step 9  Mapping of Union Types (Categories)         (p. 302-303)
//
//   Chapter 12, Section 12.4.2 - Mapping an EER Schema to an ODB (ODL) Schema
//     Step 1  ODL class per entity type / subclass, extents + keys   (p. 407)
//     Step 2  relationship properties / reference attributes, inverse(p. 407)
//     Step 3  operation placeholders                                 (p. 408)
//     Step 4  subclasses via "extends" inheritance                   (p. 408)
//     Step 5  weak entity types (regular class or composite attr)    (p. 408)
//     Step 6  categories (union types)                               (p. 408)
//     Step 7  n-ary relationships as a separate class                (p. 408)
//
// Conventions chosen where the book leaves a detail open (noted inline):
//   * Foreign-key column names and attribute renames are taken from the model
//     (per-participant fkName / per-attribute renameTo) so the results match
//     the names printed in Figures 9.2, 9.4, 9.5 and 9.7. Where no name is
//     given the referenced relation's primary-key attribute name is reused.
//   * Relation attribute order follows the order attributes/steps are applied,
//     which reproduces the column order of the book's figures.
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

namespace dbbook {
namespace er {

// ----------------------------------------------------------------------------
// Small string helpers (file-scope, inline, no `using namespace std;`).
// ----------------------------------------------------------------------------
inline std::string join(const std::vector<std::string>& xs, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < xs.size(); ++i) {
        if (i) out += sep;
        out += xs[i];
    }
    return out;
}

inline bool contains(const std::vector<std::string>& xs, const std::string& v) {
    return std::find(xs.begin(), xs.end(), v) != xs.end();
}

// ============================================================================
// ER / EER schema model
// ============================================================================

// An attribute of an entity or relationship type. Covers simple, composite
// (with components), multivalued, derived and key attributes.
class Attribute {
public:
    std::string name;
    bool isKey = false;          // participates in some key (informational)
    bool isMultivalued = false;  // mapped by Step 6
    bool isDerived = false;      // not stored in a relation
    bool isComposite = false;    // flattened to simple components
    std::vector<Attribute> components;  // simple components of a composite

    // Where the book renames an attribute when it lands in a relation
    // (e.g. Start_date -> Mgr_start_date), store the target name here.
    std::string renameTo;
    // For a multivalued attribute (Step 6): the relation + column names used
    // by the book's figure (e.g. DEPT_LOCATIONS / Dlocation).
    std::string mvRelationName;

    Attribute() = default;
    explicit Attribute(std::string n) : name(std::move(n)) {}

    // Name the attribute carries once placed into a relation.
    std::string columnName() const { return renameTo.empty() ? name : renameTo; }
};

// Builder helpers keep client/test code short.
inline Attribute simpleAttr(const std::string& name) { return Attribute(name); }

inline Attribute compositeAttr(const std::string& name,
                               const std::vector<std::string>& components) {
    Attribute a(name);
    a.isComposite = true;
    for (const auto& c : components) a.components.emplace_back(c);
    return a;
}

inline Attribute multivaluedAttr(const std::string& name, const std::string& relationName,
                                 const std::string& columnName) {
    Attribute a(name);
    a.isMultivalued = true;
    a.mvRelationName = relationName;
    a.renameTo = columnName;
    return a;
}

inline Attribute derivedAttr(const std::string& name) {
    Attribute a(name);
    a.isDerived = true;
    return a;
}

// One participation of an entity type in a relationship type.
class Participant {
public:
    std::string entity;     // name of participating entity type
    std::string role;       // role name (used for recursive/ODL naming)
    char cardinality = 'N'; // '1' or 'N'/'M' for this participant
    bool total = false;     // total (true) vs partial (false) participation

    // Name of the foreign-key column that references THIS participant's primary
    // key when its key is embedded elsewhere (book's rename, e.g. Mgr_ssn).
    std::string fkName;

    Participant() = default;
    Participant(std::string e, char card, bool tot = false, std::string r = "",
                std::string fk = "")
        : entity(std::move(e)), role(std::move(r)), cardinality(card), total(tot),
          fkName(std::move(fk)) {}

    bool isOne() const { return cardinality == '1'; }
};

// A relationship type of any degree.
class RelationshipType {
public:
    std::string name;
    std::vector<Participant> participants;
    std::vector<Attribute> attributes;  // relationship attributes
    bool identifying = false;           // identifies a weak entity type

    RelationshipType() = default;
    explicit RelationshipType(std::string n) : name(std::move(n)) {}

    std::size_t degree() const { return participants.size(); }
};

// A (regular or weak) entity type.
class EntityType {
public:
    std::string name;
    std::vector<Attribute> attributes;
    // Candidate keys as lists of simple attribute names. keys[0] is chosen as
    // the primary key (Step 1); the rest become unique keys.
    std::vector<std::vector<std::string>> keys;

    bool weak = false;
    std::vector<std::string> owners;        // owner entity type names
    std::vector<std::string> ownerFkNames;  // FK column names for each owner key
    std::vector<std::string> partialKey;    // partial key attribute names

    EntityType() = default;
    explicit EntityType(std::string n) : name(std::move(n)) {}
};

// A subclass inside a specialization.
class Subclass {
public:
    std::string name;
    std::vector<Attribute> attributes;  // local (specific) attributes
    std::string flagName;               // Boolean type attribute name for 8D

    Subclass() = default;
    explicit Subclass(std::string n) : name(std::move(n)) {}
};

// A specialization/generalization of a superclass into subclasses.
class Specialization {
public:
    std::string name;
    std::string superclass;
    std::vector<Subclass> subclasses;
    bool disjoint = true;  // disjoint (true) vs overlapping (false)
    bool total = false;    // total (true) vs partial (false)
    std::string definingAttribute;            // optional attribute-defined
    std::string typeAttributeName = "Type";   // type attribute for option 8C

    Specialization() = default;
    explicit Specialization(std::string n) : name(std::move(n)) {}
};

// A shared subclass (multiple inheritance): subclass of several superclasses
// that must all share the same key attribute (p. 301).
class SharedSubclass {
public:
    std::string name;
    std::vector<std::string> superclasses;  // all share key `key`
    std::string key;                        // common key attribute name
    std::vector<Attribute> attributes;      // local attributes

    SharedSubclass() = default;
    explicit SharedSubclass(std::string n) : name(std::move(n)) {}
};

// A category / union type (p. 302): subclass of the union of superclasses that
// may have different keys.
class Category {
public:
    std::string name;
    std::vector<std::string> superclasses;
    std::vector<Attribute> attributes;
    std::string surrogateKeyName = "Owner_id";  // used when keys differ
    bool addTypeAttribute = true;                // recommended type attribute

    Category() = default;
    explicit Category(std::string n) : name(std::move(n)) {}
};

// The whole ER/EER schema.
class ERSchema {
public:
    std::vector<EntityType> entities;
    std::vector<RelationshipType> relationships;
    std::vector<Specialization> specializations;
    std::vector<SharedSubclass> sharedSubclasses;
    std::vector<Category> categories;

    const EntityType* entity(const std::string& name) const {
        for (const auto& e : entities)
            if (e.name == name) return &e;
        return nullptr;
    }
    const RelationshipType* relationship(const std::string& name) const {
        for (const auto& r : relationships)
            if (r.name == name) return &r;
        return nullptr;
    }
};

// ============================================================================
// Relational schema model
// ============================================================================

// A foreign key: a list of local attributes that references another relation.
class ForeignKey {
public:
    std::vector<std::string> attributes;
    std::string referencedRelation;

    ForeignKey() = default;
    ForeignKey(std::vector<std::string> attrs, std::string ref)
        : attributes(std::move(attrs)), referencedRelation(std::move(ref)) {}
};

// A relation: attributes, primary key, alternate (unique) keys, foreign keys.
class Relation {
public:
    std::string name;
    std::vector<std::string> attributes;
    std::vector<std::string> primaryKey;
    std::vector<std::vector<std::string>> uniqueKeys;  // alternate keys
    std::vector<ForeignKey> foreignKeys;

    Relation() = default;
    explicit Relation(std::string n) : name(std::move(n)) {}

    bool hasAttribute(const std::string& a) const { return contains(attributes, a); }

    void addAttribute(const std::string& a) {
        if (!hasAttribute(a)) attributes.push_back(a);
    }

    bool isPartOfPrimaryKey(const std::string& a) const { return contains(primaryKey, a); }

    std::string pkString() const { return join(primaryKey, ", "); }

    const ForeignKey* foreignKeyTo(const std::string& ref) const {
        for (const auto& fk : foreignKeys)
            if (fk.referencedRelation == ref) return &fk;
        return nullptr;
    }

    // Canonical printable form, e.g.
    //   EMPLOYEE(Fname, Minit, Lname, Ssn, ...)  PK(Ssn)
    std::string toString() const {
        std::ostringstream os;
        os << name << "(" << join(attributes, ", ") << ")";
        os << "  PK(" << pkString() << ")";
        for (const auto& u : uniqueKeys) os << "  UNIQUE(" << join(u, ", ") << ")";
        for (const auto& fk : foreignKeys)
            os << "  FK(" << join(fk.attributes, ", ") << ")->" << fk.referencedRelation;
        return os.str();
    }
};

class RelationalSchema {
public:
    std::vector<Relation> relations;

    Relation* find(const std::string& name) {
        for (auto& r : relations)
            if (r.name == name) return &r;
        return nullptr;
    }
    const Relation* find(const std::string& name) const {
        for (const auto& r : relations)
            if (r.name == name) return &r;
        return nullptr;
    }

    Relation& create(const std::string& name) {
        if (Relation* existing = find(name)) return *existing;
        relations.emplace_back(name);
        return relations.back();
    }

    std::size_t size() const { return relations.size(); }

    std::string toString() const {
        std::ostringstream os;
        for (const auto& r : relations) os << r.toString() << "\n";
        return os.str();
    }
};

// ============================================================================
// ER-to-Relational mapping algorithm (Chapter 9)
// ============================================================================
class ERToRelationalMapper {
public:
    explicit ERToRelationalMapper(const ERSchema& schema) : schema_(schema) {}

    RelationalSchema& schema() { return rel_; }
    const RelationalSchema& schema() const { return rel_; }

    // ---- Step 1: Mapping of Regular Entity Types (p. 291) ------------------
    // Create a relation with all simple attributes; composite attributes are
    // flattened to their simple components; multivalued/derived are skipped.
    // keys[0] becomes the primary key, the remaining keys become unique keys.
    void step1_regularEntityTypes() {
        for (const auto& e : schema_.entities) {
            if (e.weak) continue;  // handled in Step 2
            Relation& r = rel_.create(e.name);
            for (const auto& a : e.attributes) flattenInto(a, r);
            if (!e.keys.empty()) {
                r.primaryKey = e.keys.front();  // Step 1: choose one key as PK
                for (std::size_t i = 1; i < e.keys.size(); ++i)
                    r.uniqueKeys.push_back(e.keys[i]);  // keep others as unique
            }
        }
    }

    // ---- Step 2: Mapping of Weak Entity Types (p. 292) ---------------------
    // Owner primary key(s) become foreign keys; PK = owner key(s) + partial key.
    // Owners are mapped first so a weak owner's key already exists.
    void step2_weakEntityTypes() {
        // Map owners-before-dependents by repeating until stable.
        std::vector<bool> done(schema_.entities.size(), false);
        bool progress = true;
        while (progress) {
            progress = false;
            for (std::size_t i = 0; i < schema_.entities.size(); ++i) {
                const EntityType& e = schema_.entities[i];
                if (!e.weak || done[i]) continue;
                if (!ownersReady(e)) continue;  // owner relation not built yet
                mapWeakEntity(e);
                done[i] = true;
                progress = true;
            }
        }
    }

    // ---- Step 3: Mapping of Binary 1:1 Relationship Types (p. 293-294) -----
    enum class OneToOneApproach { ForeignKey, Merged, CrossReference };

    // Returns false when the chosen approach's preconditions fail (the merged
    // approach requires both participations to be total).
    bool step3_binary1to1(const std::string& relName, OneToOneApproach approach) {
        const RelationshipType* r = schema_.relationship(relName);
        if (!r || r->degree() != 2) return false;
        const Participant& p0 = r->participants[0];
        const Participant& p1 = r->participants[1];

        switch (approach) {
            case OneToOneApproach::ForeignKey: {
                // Option 1: it is better to choose the entity with total
                // participation in the role of S (the relation that receives
                // the FK). Default to p0 when neither side is total.
                const Participant& sSide = (p1.total && !p0.total) ? p1 : p0;
                const Participant& tSide = (&sSide == &p0) ? p1 : p0;
                embedForeignKey(sSide, tSide, r->attributes);
                return true;
            }
            case OneToOneApproach::Merged: {
                // Option 2: only valid when both participations are total.
                if (!(p0.total && p1.total)) return false;  // validity check
                mergeRelations(p0, p1, *r);
                return true;
            }
            case OneToOneApproach::CrossReference: {
                // Option 3: relationship relation; for 1:1 either FK may be PK.
                createRelationshipRelation(*r, /*pkParticipants=*/{0});
                return true;
            }
        }
        return false;
    }

    // ---- Step 4: Mapping of Binary 1:N Relationship Types (p. 294) ---------
    enum class OneToManyApproach { ForeignKey, CrossReference };

    bool step4_binary1toN(const std::string& relName,
                          OneToManyApproach approach = OneToManyApproach::ForeignKey) {
        const RelationshipType* r = schema_.relationship(relName);
        if (!r || r->degree() != 2) return false;
        // Identify the 1-side and the N-side.
        int oneIdx = r->participants[0].isOne() ? 0 : 1;
        int manyIdx = 1 - oneIdx;
        const Participant& one = r->participants[oneIdx];
        const Participant& many = r->participants[manyIdx];

        if (approach == OneToManyApproach::ForeignKey) {
            // Option 1: FK on the N-side referencing the 1-side.
            embedForeignKey(many, one, r->attributes);
            return true;
        }
        // Option 2: relationship relation; PK = FK of the N-side.
        createRelationshipRelation(*r, /*pkParticipants=*/{manyIdx});
        return true;
    }

    // ---- Step 5: Mapping of Binary M:N Relationship Types (p. 294-295) -----
    // New relation; PK = combination of both foreign keys; include rel. attrs.
    void step5_binaryMtoN(const std::string& relName) {
        const RelationshipType* r = schema_.relationship(relName);
        if (!r || r->degree() != 2) return;
        createRelationshipRelation(*r, /*pkParticipants=*/{0, 1});
    }

    // ---- Step 6: Mapping of Multivalued Attributes (p. 295) ----------------
    // New relation with the attribute plus the owner key (FK); PK = both.
    void step6_multivaluedAttributes() {
        for (const auto& e : schema_.entities) {
            const Relation* owner = rel_.find(e.name);
            if (!owner) continue;
            for (const auto& a : e.attributes) {
                if (!a.isMultivalued) continue;
                std::string relName =
                    a.mvRelationName.empty() ? (e.name + "_" + a.name) : a.mvRelationName;
                Relation& r = rel_.create(relName);
                // FK = owner primary key attribute(s).
                for (const auto& pk : owner->primaryKey) r.addAttribute(pk);
                std::string col = a.columnName();
                r.addAttribute(col);
                // PK = combination of {owner key, attribute value}.
                r.primaryKey = owner->primaryKey;
                r.primaryKey.push_back(col);
                r.foreignKeys.emplace_back(owner->primaryKey, e.name);
            }
        }
    }

    // ---- Step 7: Mapping of N-ary Relationship Types (p. 296) --------------
    // New relation with all participant keys as FKs. PK = all FKs, except that
    // a participant whose cardinality is 1 is dropped from the PK.
    void step7_naryRelationship(const std::string& relName) {
        const RelationshipType* r = schema_.relationship(relName);
        if (!r || r->degree() < 3) return;
        std::vector<int> pkParts;
        for (std::size_t i = 0; i < r->participants.size(); ++i)
            if (!r->participants[i].isOne()) pkParts.push_back(static_cast<int>(i));
        createRelationshipRelation(*r, pkParts);
    }

    // ---- Step 8: Options for Mapping Specialization/Generalization ---------
    enum class SpecOption { Option8A, Option8B, Option8C, Option8D };

    // Returns false when the chosen option's preconditions fail:
    //   8B requires a total specialization; 8C requires disjoint subclasses.
    bool step8_specialization(const Specialization& sp, SpecOption option) {
        const Relation* superRel = rel_.find(sp.superclass);
        std::vector<std::string> superAttrs;
        std::vector<std::string> superPk;
        if (superRel) {
            superAttrs = superRel->attributes;
            superPk = superRel->primaryKey;
        }
        if (superPk.empty()) return false;  // need superclass key k

        switch (option) {
            case SpecOption::Option8A:  // works for any specialization
                return mapOption8A(sp, superPk);
            case SpecOption::Option8B:
                if (!sp.total) return false;  // validity: must be total
                return mapOption8B(sp, superAttrs, superPk);
            case SpecOption::Option8C:
                if (!sp.disjoint) return false;  // validity: must be disjoint
                return mapOption8C(sp, superPk);
            case SpecOption::Option8D:  // overlapping or disjoint
                return mapOption8D(sp, superPk);
        }
        return false;
    }

    // ---- Shared subclass / multiple inheritance (p. 301) -------------------
    // All superclasses share the key; create one relation with that key as PK
    // and a foreign key to each superclass relation.
    bool step8_sharedSubclass(const SharedSubclass& s) {
        for (const auto& sup : s.superclasses)
            if (!rel_.find(sup)) return false;
        Relation& r = rel_.create(s.name);
        r.addAttribute(s.key);
        for (const auto& a : s.attributes) flattenInto(a, r);
        r.primaryKey = {s.key};
        for (const auto& sup : s.superclasses)
            r.foreignKeys.emplace_back(std::vector<std::string>{s.key}, sup);
        return true;
    }

    // ---- Step 9: Mapping of Union Types / Categories (p. 302-303) ----------
    // Different keys -> surrogate key in the category relation, propagated as a
    // foreign key into each superclass. Same key -> reuse the shared key.
    void step9_category(const Category& c) {
        bool sharedKey = superclassesShareKey(c);
        Relation& owner = rel_.create(c.name);
        std::string key;
        if (sharedKey) {
            // Superclasses share a key: no surrogate needed.
            key = rel_.find(c.superclasses.front())->primaryKey.front();
            owner.addAttribute(key);
            owner.primaryKey = {key};
            for (const auto& sup : c.superclasses)
                owner.foreignKeys.emplace_back(std::vector<std::string>{key}, sup);
        } else {
            // Different keys: introduce a surrogate key.
            key = c.surrogateKeyName;
            owner.addAttribute(key);
            owner.primaryKey = {key};
            if (c.addTypeAttribute) owner.addAttribute("Type");  // recommended
            // Surrogate becomes a foreign key in each superclass relation.
            for (const auto& sup : c.superclasses) {
                Relation* s = rel_.find(sup);
                if (!s) continue;
                s->addAttribute(key);
                s->foreignKeys.emplace_back(std::vector<std::string>{key}, c.name);
            }
        }
        for (const auto& a : c.attributes) flattenInto(a, owner);
    }

    // ---- Table 9.1: ER-to-Relational correspondence (p. 297) ---------------
    static std::string table_9_1() {
        std::ostringstream os;
        os << "Correspondence between ER and Relational Models\n";
        os << "ER MODEL                      RELATIONAL MODEL\n";
        os << "Entity type                   Entity relation\n";
        os << "1:1 or 1:N relationship type  Foreign key (or relationship relation)\n";
        os << "M:N relationship type         Relationship relation and two foreign keys\n";
        os << "n-ary relationship type       Relationship relation and n foreign keys\n";
        os << "Simple attribute              Attribute\n";
        os << "Composite attribute           Set of simple component attributes\n";
        os << "Multivalued attribute         Relation and foreign key\n";
        os << "Value set                     Domain\n";
        os << "Key attribute                 Primary (or secondary) key\n";
        return os.str();
    }

private:
    const ERSchema& schema_;
    RelationalSchema rel_;

    // Flatten an attribute into a relation per Step 1 rules.
    void flattenInto(const Attribute& a, Relation& r) {
        if (a.isMultivalued || a.isDerived) return;  // not simple single-valued
        if (a.isComposite) {
            for (const auto& c : a.components) flattenInto(c, r);
        } else {
            r.addAttribute(a.columnName());
        }
    }

    bool ownersReady(const EntityType& e) const {
        for (const auto& o : e.owners)
            if (!rel_.find(o)) return false;
        return true;
    }

    void mapWeakEntity(const EntityType& e) {
        Relation& r = rel_.create(e.name);
        for (const auto& a : e.attributes) flattenInto(a, r);
        std::vector<std::string> pk;
        for (std::size_t i = 0; i < e.owners.size(); ++i) {
            const Relation* owner = rel_.find(e.owners[i]);
            if (!owner) continue;
            // FK column name: use the given rename (Essn) else the owner PK.
            std::vector<std::string> fkCols;
            if (i < e.ownerFkNames.size() && !e.ownerFkNames[i].empty() &&
                owner->primaryKey.size() == 1) {
                fkCols = {e.ownerFkNames[i]};
            } else {
                fkCols = owner->primaryKey;
            }
            for (const auto& c : fkCols) r.addAttribute(c);
            r.foreignKeys.emplace_back(fkCols, e.owners[i]);
            for (const auto& c : fkCols) pk.push_back(c);
        }
        // PK = owner key(s) + partial key.
        for (const auto& pkk : e.partialKey) {
            r.addAttribute(pkk);
            pk.push_back(pkk);
        }
        r.primaryKey = pk;
    }

    // Embed T's primary key as a foreign key into S, with optional rename, and
    // copy relationship attributes into S. Used by Steps 3 and 4.
    void embedForeignKey(const Participant& s, const Participant& t,
                         const std::vector<Attribute>& relAttrs) {
        Relation* sRel = rel_.find(s.entity);
        Relation* tRel = rel_.find(t.entity);
        if (!sRel || !tRel) return;
        std::vector<std::string> fkCols;
        if (!t.fkName.empty() && tRel->primaryKey.size() == 1) {
            fkCols = {t.fkName};  // book rename, e.g. Mgr_ssn / Dno / Super_ssn
        } else {
            fkCols = tRel->primaryKey;
        }
        for (const auto& c : fkCols) sRel->addAttribute(c);
        sRel->foreignKeys.emplace_back(fkCols, t.entity);
        // Relationship attributes go onto S (e.g. Start_date -> Mgr_start_date).
        for (const auto& a : relAttrs) flattenInto(a, *sRel);
    }

    // Merge both entity relations and the relationship into one relation.
    void mergeRelations(const Participant& p0, const Participant& p1,
                        const RelationshipType& r) {
        Relation* a = rel_.find(p0.entity);
        Relation* b = rel_.find(p1.entity);
        if (!a || !b) return;
        for (const auto& attr : b->attributes) a->addAttribute(attr);
        for (const auto& u : b->uniqueKeys) a->uniqueKeys.push_back(u);
        for (const auto& attr : r.attributes) flattenInto(attr, *a);
        // Remove the merged-away relation.
        rel_.relations.erase(
            std::remove_if(rel_.relations.begin(), rel_.relations.end(),
                           [&](const Relation& x) { return x.name == b->name; }),
            rel_.relations.end());
    }

    // Create a relationship relation (cross-reference) for the given relationship,
    // using the participant indices in pkParticipants as the primary key.
    void createRelationshipRelation(const RelationshipType& r,
                                    const std::vector<int>& pkParticipants) {
        Relation& s = rel_.create(r.name);
        std::vector<std::string> allFkCols;  // per participant, remembered for PK
        std::vector<std::vector<std::string>> colsPerPart;
        for (const auto& p : r.participants) {
            Relation* ref = rel_.find(p.entity);
            std::vector<std::string> fkCols;
            if (ref) {
                if (!p.fkName.empty() && ref->primaryKey.size() == 1)
                    fkCols = {p.fkName};
                else
                    fkCols = ref->primaryKey;
            }
            for (const auto& c : fkCols) s.addAttribute(c);
            s.foreignKeys.emplace_back(fkCols, p.entity);
            colsPerPart.push_back(fkCols);
        }
        // Relationship attributes.
        for (const auto& a : r.attributes) flattenInto(a, s);
        // Primary key from the chosen participants; the rest become unique keys
        // (for a 1:1 relationship relation the other FK is a unique key).
        std::vector<std::string> pk;
        for (int idx : pkParticipants)
            for (const auto& c : colsPerPart[static_cast<std::size_t>(idx)]) pk.push_back(c);
        s.primaryKey = pk;
        for (std::size_t i = 0; i < colsPerPart.size(); ++i) {
            bool inPk = std::find(pkParticipants.begin(), pkParticipants.end(),
                                  static_cast<int>(i)) != pkParticipants.end();
            if (!inPk && !colsPerPart[i].empty() && r.degree() == 2)
                s.uniqueKeys.push_back(colsPerPart[i]);
        }
    }

    // ---- Step 8 option implementations -------------------------------------
    bool mapOption8A(const Specialization& sp, const std::vector<std::string>& k) {
        // Superclass relation L already exists (created in Step 1). Create a
        // relation Li per subclass: Attrs = {k} + local, PK = k, FK k -> L.
        for (const auto& sub : sp.subclasses) {
            Relation& li = rel_.create(sub.name);
            for (const auto& key : k) li.addAttribute(key);
            for (const auto& a : sub.attributes) flattenInto(a, li);
            li.primaryKey = k;
            li.foreignKeys.emplace_back(k, sp.superclass);
        }
        return true;
    }

    bool mapOption8B(const Specialization& sp, const std::vector<std::string>& superAttrs,
                     const std::vector<std::string>& k) {
        // Subclass relations only: Attrs(Li) = local + {k, a1..an}, PK = k.
        for (const auto& sub : sp.subclasses) {
            Relation& li = rel_.create(sub.name);
            for (const auto& a : sub.attributes) flattenInto(a, li);
            for (const auto& a : superAttrs) li.addAttribute(a);
            li.primaryKey = k;
        }
        // The superclass relation is done away with under 8B.
        rel_.relations.erase(
            std::remove_if(rel_.relations.begin(), rel_.relations.end(),
                           [&](const Relation& x) { return x.name == sp.superclass; }),
            rel_.relations.end());
        return true;
    }

    bool mapOption8C(const Specialization& sp, const std::vector<std::string>& k) {
        // Single relation L: superclass attrs + every subclass local attr + a
        // single type attribute t (omitted when attribute-defined).
        Relation* l = rel_.find(sp.superclass);
        if (!l) return false;
        for (const auto& sub : sp.subclasses)
            for (const auto& a : sub.attributes) flattenInto(a, *l);
        if (sp.definingAttribute.empty()) l->addAttribute(sp.typeAttributeName);
        l->primaryKey = k;
        return true;
    }

    bool mapOption8D(const Specialization& sp, const std::vector<std::string>& k) {
        // Single relation L: superclass + every subclass local attr + one
        // Boolean type attribute per subclass.
        Relation* l = rel_.find(sp.superclass);
        if (!l) return false;
        for (const auto& sub : sp.subclasses)
            for (const auto& a : sub.attributes) flattenInto(a, *l);
        for (const auto& sub : sp.subclasses) {
            std::string flag = sub.flagName.empty() ? ("Is_a_" + sub.name) : sub.flagName;
            l->addAttribute(flag);
        }
        l->primaryKey = k;
        return true;
    }

    bool superclassesShareKey(const Category& c) const {
        if (c.superclasses.empty()) return false;
        const Relation* first = rel_.find(c.superclasses.front());
        if (!first || first->primaryKey.empty()) return false;
        const std::vector<std::string>& key = first->primaryKey;
        for (const auto& sup : c.superclasses) {
            const Relation* r = rel_.find(sup);
            if (!r || r->primaryKey != key) return false;
        }
        return true;
    }
};

// ============================================================================
// EER-to-ODL (ODB) mapping algorithm (Chapter 12, Section 12.4.2)
// ============================================================================
class EERToODLMapper {
public:
    explicit EERToODLMapper(const ERSchema& schema) : schema_(schema) {}

    // Produce the full ODL text for the schema, applying Steps 1-7.
    std::string odl() const {
        std::ostringstream os;
        // Step 7 preparation: n-ary relationships become their own classes.
        for (const auto& r : schema_.relationships)
            if (r.degree() > 2) os << naryClass(r) << "\n";

        // Step 6: categories become classes related 1:1 to each superclass.
        for (const auto& c : schema_.categories) os << categoryClass(c) << "\n";

        // Steps 1-5: one class per entity type / subclass.
        for (const auto& e : schema_.entities) {
            if (e.weak && mappableAsCompositeAttr(e)) continue;  // Step 5 variant
            os << entityClass(e) << "\n";
        }
        for (const auto& sp : schema_.specializations)
            for (const auto& sub : sp.subclasses)
                os << subclassClass(sp, sub) << "\n";
        return os.str();
    }

private:
    const ERSchema& schema_;

    // Step 5: a weak entity with no relationship other than its identifying one
    // may be mapped as a composite multivalued attribute of its owner instead.
    bool mappableAsCompositeAttr(const EntityType& e) const {
        int appearances = 0;
        for (const auto& r : schema_.relationships)
            for (const auto& p : r.participants)
                if (p.entity == e.name) ++appearances;
        return e.weak && appearances <= 1;  // only its identifying relationship
    }

    std::string extentName(const std::string& name) const { return name + "S"; }

    // ODL type for an attribute (Step 1). Multivalued -> set<>, composite ->
    // struct. Simple attributes default to string.
    std::string attributeLine(const Attribute& a) const {
        std::ostringstream os;
        if (a.isComposite) {
            os << "  attribute struct { ";
            for (const auto& c : a.components) os << "string " << c.name << "; ";
            os << "} " << a.name << ";";
        } else if (a.isMultivalued) {
            os << "  attribute set<string> " << a.name << ";";  // Step 1 set ctor
        } else {
            os << "  attribute string " << a.name << ";";
        }
        return os.str();
    }

    // Step 2: relationship property lines for the given entity/class name.
    std::vector<std::string> relationshipLines(const std::string& className) const {
        std::vector<std::string> lines;
        for (const auto& r : schema_.relationships) {
            if (r.degree() != 2) continue;  // n-ary handled in Step 7
            for (std::size_t i = 0; i < 2; ++i) {
                const Participant& self = r.participants[i];
                const Participant& other = r.participants[1 - i];
                if (self.entity != className) continue;
                std::string selfRole = self.role.empty() ? r.name : self.role;
                std::string otherRole = other.role.empty() ? r.name : other.role;
                // In 1:1/N:1 direction single-valued; in 1:N/M:N collection.
                std::string type = other.isOne() ? other.entity
                                                  : ("set<" + other.entity + ">");
                std::ostringstream os;
                os << "  relationship " << type << " " << otherRole << " inverse "
                   << other.entity << "::" << selfRole << ";";
                lines.push_back(os.str());
            }
        }
        return lines;
    }

    // Steps 1-3: an ODL class for a (regular or weak) entity type.
    std::string entityClass(const EntityType& e) const {
        std::ostringstream os;
        os << "class " << e.name << "\n";
        os << "( extent " << extentName(e.name);
        if (!e.keys.empty()) os << "\n  key " << join(e.keys.front(), ", ");
        os << " )\n{\n";
        for (const auto& a : e.attributes) os << attributeLine(a) << "\n";
        for (const auto& line : relationshipLines(e.name)) os << line << "\n";
        os << "  void init();  // Step 3: operations placeholder\n";
        os << "};\n";
        return os.str();
    }

    // Step 4: a subclass inherits via extends.
    std::string subclassClass(const Specialization& sp, const Subclass& sub) const {
        std::ostringstream os;
        os << "class " << sub.name << " extends " << sp.superclass << "\n";
        os << "( extent " << extentName(sub.name) << " )\n{\n";
        for (const auto& a : sub.attributes) os << attributeLine(a) << "\n";
        for (const auto& line : relationshipLines(sub.name)) os << line << "\n";
        os << "  void init();  // Step 3: operations placeholder\n";
        os << "};\n";
        return os.str();
    }

    // Step 6: a category becomes a class with a 1:1 relationship to each super.
    std::string categoryClass(const Category& c) const {
        std::ostringstream os;
        os << "class " << c.name << "\n";
        os << "( extent " << extentName(c.name) << " )\n{\n";
        for (const auto& a : c.attributes) os << attributeLine(a) << "\n";
        for (const auto& sup : c.superclasses)
            os << "  relationship " << sup << " is_a_" << sup << ";\n";
        os << "};\n";
        return os.str();
    }

    // Step 7: an n-ary relationship becomes its own class with a reference to
    // each participating class (1:N from each participant to this class).
    std::string naryClass(const RelationshipType& r) const {
        std::ostringstream os;
        os << "class " << r.name << "\n";
        os << "( extent " << extentName(r.name) << " )\n{\n";
        for (const auto& a : r.attributes) os << attributeLine(a) << "\n";
        for (const auto& p : r.participants)
            os << "  relationship " << p.entity << " " << p.entity << "_ref;\n";
        os << "};\n";
        return os.str();
    }
};

}  // namespace er
}  // namespace dbbook
