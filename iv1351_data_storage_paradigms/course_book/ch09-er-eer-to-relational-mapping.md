# Chapter 9 — Relational Database Design by ER- and EER-to-Relational Mapping

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 3: The Relational Data Model and SQL · pp. 289–308
> **IV1351 relevance:** Core for Project 1 (turning the conceptual model into the logical-physical model).

## At a glance

- The chapter covers the logical database design step, also called data model mapping: turning an ER or EER conceptual schema into a relational schema (p. 289).
- A seven-step algorithm maps the basic ER constructs: strong and weak entity types, binary 1:1, 1:N and M:N relationships, n-ary relationships, and simple, composite and multivalued attributes (pp. 291–296).
- Two more steps handle the EER constructs. Step 8 maps specialization/generalization (options 8A–8D) and Step 9 maps categories (union types) (pp. 298–303).
- In a relational schema, relationships are not explicit. They show up as primary key/foreign key pairs and are rebuilt with EQUIJOINs (p. 297).
- CASE and graphical design tools use algorithms similar to these to generate DDL automatically from ER/EER diagrams (pp. 289, 303).

## Section by section

### 9.1 Relational Database Design Using ER-to-Relational Mapping

- The running example is the COMPANY ER schema (Figure 9.1), which maps to the relational schema in Figure 9.2 (p. 290).
- The mapping is assumed to produce tables with simple single-valued attributes. It also specifies primary keys, unique keys and referential integrity constraints (p. 291).

### 9.1.1 ER-to-Relational Mapping Algorithm

- Step 1: each strong entity type becomes an entity relation, with only the simple components of composite attributes. One key is chosen as the PK, and the other keys are kept as unique keys (p. 291).
- Step 2: each weak entity type becomes a relation that takes the owner's PK as a foreign key. Its PK is the owner PK plus the partial key. CASCADE is the usual triggered action (pp. 292–293).
- Step 3: binary 1:1 relationships can use the foreign key approach (preferred), the merged relation approach or the cross-reference approach (pp. 293–294).
- Step 4: binary 1:N relationships put the FK on the N-side (preferred), or use a relationship relation if few tuples participate (p. 294).
- Step 5: binary M:N relationships always get a separate relationship relation. Its PK is the combination of both FKs (pp. 294–295).
- Step 6: each multivalued attribute gets its own relation. Its PK is {A, K} (p. 295).
- Step 7: n-ary relationships get a relationship relation with n FKs. The PK is usually all FKs, minus any FK to an entity type whose cardinality constraint is 1 (p. 296).

### 9.1.2 Discussion and Summary of Mapping for ER Model Constructs

- Table 9.1 lists how each ER construct corresponds to a relational construct (p. 297).
- A relationship is represented by an attribute A (a PK) in one relation and an attribute B (an FK over the same domain) in another. Two tuples are related when A and B have the same value (p. 297).
- To materialize relationships you need one join for a 1:1 or 1:N relationship mapped with an FK, two joins for M:N (through the relationship relation), and n joins for an n-ary relationship (p. 297).
- Example: getting employee name, project name and hours needs EMPLOYEE ⋈ WORKS_ON on Ssn = Essn, then the result ⋈ PROJECT on Pno = Pnumber (p. 297).
- A join on attributes that are not a PK/FK pair (e.g. Dlocation = Plocation) can give meaningless or spurious results. PK/FK correspondences are not always obvious from the schema, which is sometimes seen as a drawback of the relational model (p. 297).
- Multivalued attributes repeat the entity key once per value. Basic relational algebra has no NEST or COMPRESS operation to regroup the values into a set, which is a drawback of the flat relational model. Object and object-relational systems allow array types instead (p. 298).

### 9.2 Mapping EER Model Constructs to Relations

- This section extends the seven-step algorithm with steps for specialization/generalization and union types (p. 298).

### 9.2.1 Mapping of Specialization or Generalization

- The two main choices are mapping the whole specialization into a single table or into multiple tables. Variations depend on the constraints (p. 298).
- Notation: Attrs(R) means the attributes of R and PK(R) means its primary key. The superclass C has attributes {k, a1, …, an}, where k is the key, and has subclasses S1…Sm (p. 298).
- Options 8A and 8B use multiple relations. Options 8C and 8D use a single relation (p. 299).
- A multilevel hierarchy or lattice can mix options in different parts. Figure 9.6 uses 8A, 8C and 8D for the university lattice (p. 301).

### 9.2.2 Mapping of Shared Subclasses (Multiple Inheritance)

- A shared subclass (e.g. ENGINEERING_MANAGER) has several superclasses, which must all have the same key. Otherwise it would be modelled as a category (p. 301).
- Any Step 8 option can be applied, subject to the same restrictions. In Figure 9.6, STUDENT_ASSISTANT is mapped with 8C in EMPLOYEE (Employee_type) and 8D in STUDENT (Student_assist_flag) (p. 301).

### 9.2.3 Mapping of Categories (Union Types)

- A category is a subclass of the union of superclasses that can have different keys, e.g. OWNER ⊆ PERSON ∪ BANK ∪ COMPANY (p. 302).
- Step 9 creates a relation for the category with a new surrogate key (Owner_id). The surrogate key is added as an FK to each superclass relation (pp. 302–303).
- If all the superclasses share a key (REGISTERED_VEHICLE over CAR and TRUCK, keyed on Vehicle_id), no surrogate key is needed (p. 303).

### 9.3 Summary

- An ER schema can be mapped to a relational schema with the algorithm in 9.1, which Table 9.1 summarizes. Section 9.2 adds steps for EER constructs. Graphical design tools apply similar algorithms automatically (p. 303).

## Key terms

| Term | Meaning |
|---|---|
| Data model mapping | Another name for the logical database design step: converting the conceptual schema into the implementation data model (p. 289) |
| Entity relation | A relation created from an entity type, where each tuple represents one entity instance (p. 292) |
| Partial key | The attribute of a weak entity that, together with the owner's PK, forms the weak entity relation's PK (p. 293) |
| Identifying relationship | The relationship linking a weak entity to its owner. It is mapped by including the owner's PK as an FK (p. 292) |
| Foreign key approach | Mapping a 1:1 or 1:N relationship by putting the other relation's PK as an FK in one relation (pp. 293–294) |
| Merged relation approach | Merging two entity types and their 1:1 relationship into one relation. This is possible when both participations are total (p. 293) |
| Cross-reference approach | Using a third relation that holds the PKs of both participating relations as FKs (p. 293) |
| Relationship relation / lookup table | The relation created by the cross-reference approach. Each tuple represents one relationship instance (pp. 293–294) |
| Propagate (CASCADE) | A referential triggered action recommended ON UPDATE and ON DELETE for FKs in weak entity, relationship and multivalued-attribute relations (pp. 293, 295) |
| Unique (secondary) key | An additional key of an entity type, kept as a unique key of the relation (p. 291) |
| EQUIJOIN / NATURAL JOIN | The operation that materializes a relationship over matching PK/FK values (p. 297) |
| NEST / COMPRESS | Operations that basic relational algebra lacks, so multivalued values cannot be regrouped into sets (p. 298) |
| Attrs(R), PK(R) | Notation for a relation's attributes and its primary key (p. 298) |
| Type (discriminating) attribute | The attribute t in option 8C. Its value tells which subclass a tuple belongs to (p. 299) |
| Boolean type (flag) field | One attribute ti per subclass in option 8D, showing membership in Si (pp. 299–301) |
| OUTER UNION | The operation needed under 8B to retrieve all superclass entities from the subclass relations (p. 300) |
| Attribute-defined specialization | When this is mapped with 8C, the defining attribute itself serves as t (p. 300) |
| Shared subclass | A subclass with multiple superclasses that share the same key (multiple inheritance) (p. 301) |
| Category (union type) | A subclass of the union of superclasses that may have different keys (p. 302) |
| Surrogate key | A new key attribute created for a category relation when the superclass keys differ (p. 302) |

## Highlights — must know

### The ER-to-relational mapping algorithm (Steps 1–7)

1. **Regular (strong) entity types** (p. 291). Create a relation R for each strong entity E with all of E's simple attributes, using only the simple components of composite attributes. Choose one key of E as PK(R). A composite key gives a multi-attribute PK. Keep the other keys as unique keys. FKs and relationship attributes are not added yet.
   - COMPANY: EMPLOYEE (PK Ssn), DEPARTMENT (PK Dnumber, unique Dname) and PROJECT (PK Pnumber, unique Pname) (pp. 291–292).
2. **Weak entity types** (pp. 292–293). Create a relation R with W's simple attributes and the owner's PK as an FK. PK(R) = owner PK + partial key. If a weak entity's owner is itself weak, map the owner first. CASCADE ON UPDATE/DELETE is common because of the existence dependency.
   - COMPANY: DEPENDENT(Essn, Dependent_name, Sex, Bdate, Relationship), with PK {Essn, Dependent_name} and Essn → EMPLOYEE.Ssn. Renaming Ssn to Essn is not required.
3. **Binary 1:1 relationships** (pp. 293–294). Identify relations S and T. There are three approaches:
   - (a) **Foreign key approach.** This is the most useful approach, so use it unless special conditions apply. Put PK(T) as an FK in S, preferably choosing an S with total participation. The relationship's simple attributes go into S. COMPANY: MANAGES becomes Mgr_ssn and Mgr_start_date in DEPARTMENT, because every department has a manager. Putting the FK in EMPLOYEE instead (e.g. Department_managed) would be NULL for most employees (98% if only 2% are managers). FKs in both relations add redundancy and a consistency-maintenance cost.
   - (b) **Merged relation approach.** Merge both entity types and the relationship into one relation. This is possible when both participations are total, because the two tables would always have the same number of tuples.
   - (c) **Cross-reference (relationship relation) approach.** Create a third relation R with both PKs as FKs. PK(R) is one of the FKs and the other FK is a unique key. The drawbacks are an extra relation and extra joins.
4. **Binary 1:N relationships** (p. 294). The FK approach is preferred because it needs fewer tables. Put PK(T) of the 1-side as an FK in the N-side relation S, since each N-side entity relates to at most one 1-side entity. The relationship's simple attributes go into S. Alternative: use a relationship relation whose PK = PK(S), when few S tuples participate, to avoid NULL FKs.
   - COMPANY: WORKS_FOR becomes EMPLOYEE.Dno → DEPARTMENT. CONTROLS becomes PROJECT.Dnum → DEPARTMENT. SUPERVISION is recursive and becomes EMPLOYEE.Super_ssn → EMPLOYEE.
5. **Binary M:N relationships** (pp. 294–295). The only option in the traditional relational model is a new relationship relation S. Its FKs are the PKs of both participants, and their combination is PK(S). The relationship's simple attributes go into S. A single FK cannot represent M:N. Use CASCADE ON UPDATE/DELETE on the FKs.
   - COMPANY: WORKS_ON(Essn, Pno, Hours) with PK {Essn, Pno}.
   - Mapping 1:1 or 1:N this way is only recommended when there are few relationship instances. Then PK = the N-side FK (1:N), or either FK (1:1).
6. **Multivalued attributes** (pp. 295–296). For each multivalued attribute A, create a relation R with A plus the PK K of the owning entity or relationship as an FK. PK(R) = {A, K}. A composite A contributes its simple components, and sometimes only some of them belong in the key, like a partial key. Use CASCADE ON UPDATE/DELETE. In newer relational models with array types, A can become an array attribute instead.
   - COMPANY: DEPT_LOCATIONS(Dnumber, Dlocation) with PK {Dnumber, Dlocation}, one tuple per location.
7. **N-ary relationships, n > 2** (p. 296). Create a relationship relation S with the PKs of all participants as FKs and the relationship's simple attributes. PK(S) is usually all the FKs. If an entity type E has cardinality constraint 1, leave the FK referencing E out of the PK.
   - Example: SUPPLY(Sname, Proj_name, Part_no, Quantity) with PK {Sname, Part_no, Proj_name} (Figure 9.4).

### Quick reference: Steps 1–7

| Step | ER construct | Create | FK goes | Primary key | COMPANY result |
|---|---|---|---|---|---|
| 1 | Strong entity | New relation | (none yet) | One chosen key | EMPLOYEE, DEPARTMENT, PROJECT |
| 2 | Weak entity | New relation | In weak relation → owner | Owner PK + partial key | DEPENDENT {Essn, Dependent_name} |
| 3a | 1:1 (FK) | Nothing new | In S (prefer total side) | Unchanged | DEPARTMENT.Mgr_ssn, Mgr_start_date |
| 3b | 1:1 (merged) | One merged relation | n/a | Key of merged relation | (both total only) |
| 3c | 1:1 (cross-ref) | Relationship relation | Both, in new relation | One FK; other is unique | — |
| 4 | 1:N | Nothing new (preferred) | In N-side relation | Unchanged | EMPLOYEE.Dno, EMPLOYEE.Super_ssn, PROJECT.Dnum |
| 5 | M:N | Relationship relation | Both, in new relation | Both FKs combined | WORKS_ON {Essn, Pno} |
| 6 | Multivalued attr. | New relation | In new relation → owner | {A, K} | DEPT_LOCATIONS {Dnumber, Dlocation} |
| 7 | n-ary | Relationship relation | All n, in new relation | All FKs (minus any with cardinality 1) | SUPPLY {Sname, Part_no, Proj_name} |

### Table 9.1 — ER vs relational constructs (p. 297)

| ER model | Relational model |
|---|---|
| Entity type | Entity relation |
| 1:1 or 1:N relationship type | Foreign key (or relationship relation) |
| M:N relationship type | Relationship relation and two foreign keys |
| n-ary relationship type | Relationship relation and *n* foreign keys |
| Simple attribute | Attribute |
| Composite attribute | Set of simple component attributes |
| Multivalued attribute | Relation and foreign key |
| Value set | Domain |
| Key attribute | Primary (or secondary) key |

### Step 8 — specialization/generalization (pp. 298–301)

Superclass C has attributes {k, a1, …, an} with key k, and its subclasses are S1…Sm.

1. **8A: Multiple relations, superclass and subclasses.** L(k, a1…an) has PK k. Each Li({k} ∪ attrs of Si) has PK k, which is also an FK to L, so π<k>(Li) ⊆ π<k>(L) must hold. It works for any specialization: total or partial, disjoint or overlapping. An EQUIJOIN of Li with L gives all specific and inherited attributes. Example: EMPLOYEE plus SECRETARY, TECHNICIAN and ENGINEER (Figure 9.5a).
2. **8B: Multiple relations, subclass relations only.** Each Li(attrs of Si ∪ {k, a1…an}) has PK k, and there is no superclass relation. It only works if the specialization is total, and it is only recommended if it is also disjoint. If it is partial, entities in no subclass are lost. If it is overlapping, inherited attributes are stored redundantly in several Li. Retrieving all of C needs an OUTER UNION (or FULL OUTER JOIN), and a search for any entity of C must look at all m relations. Example: CAR and TRUCK (Figure 9.5b).
3. **8C: Single relation with one type attribute.** L(k, a1…an, all subclass attributes, t) has PK k, and t indicates the subclass, with domain {1…m}. It only works for disjoint subclasses. t is NULL for tuples in no subclass when the specialization is partial. For an attribute-defined specialization the defining attribute serves as t (Job_type, Figure 9.5c). It can generate many NULLs if the subclasses have many local attributes.
4. **8D: Single relation with multiple type attributes.** L(k, a1…an, all subclass attributes, t1…tm) has PK k, and each ti is a Boolean flag (yes/no). It is designed for overlapping subclasses and also works for disjoint ones. Example: PART with Mflag and Pflag (Figure 9.5d). For Figure 4.4 the flags would be Is_a_secretary, Is_a_engineer and Is_a_technician.

Trade-offs (p. 300): 8C and 8D need no joins and can be more efficient for queries when there are few local subclass attributes. They are not recommended when there are many, because of NULLs. 8A works under any constraint but needs joins to combine inherited and specific attributes. Mixed hierarchies can use different options per part (Figure 9.6, p. 301).

| Option | Relations | Total/partial | Disjoint/overlapping | Main cost |
|---|---|---|---|---|
| 8A | L + one Li per subclass | Either | Either | Joins Li ⋈ L |
| 8B | Li only | Total only | Recommended disjoint | Lost entities if partial; redundancy if overlapping; OUTER UNION for all of C |
| 8C | One L + type t | Either (t NULL if partial) | Disjoint only | NULLs for local attributes |
| 8D | One L + flags t1…tm | Either | Overlapping (also disjoint) | NULLs for local attributes |

**Shared subclasses (multiple inheritance)** (p. 301): all the superclasses must have the same key, and any Step 8 option can be applied within its restrictions. In Figure 9.6, STUDENT_ASSISTANT uses 8C in EMPLOYEE and 8D in STUDENT.

### Step 9 — categories / union types (pp. 302–303)

- When the superclasses have different keys, create a category relation with a **surrogate key** (OWNER with Owner_id) plus the category's attributes. Add Owner_id as an FK to each superclass relation (PERSON, BANK, COMPANY). A superclass entity that is not an owner has NULL Owner_id and no OWNER tuple. Adding a type attribute to OWNER to record PERSON, BANK or COMPANY is recommended.
- When the superclasses share a key (REGISTERED_VEHICLE over CAR and TRUCK, keyed on Vehicle_id), no surrogate is needed.

## Illustrations

1:1 MANAGES, mapped with the foreign key approach and the FK on the total-participation side (p. 293):

```
EMPLOYEE --(1)-- MANAGES --(1, total)-- DEPARTMENT
                 [Start_date]

EMPLOYEE(  Ssn PK, Fname, Lname, ... )
DEPARTMENT( Dnumber PK, Dname UNIQUE,
            Mgr_ssn FK -> EMPLOYEE.Ssn,
            Mgr_start_date )
```

1:N WORKS_FOR, with the FK on the N-side, and the recursive SUPERVISION (p. 294):

```
DEPARTMENT --(1)-- WORKS_FOR --(N)-- EMPLOYEE
EMPLOYEE (supervisor 1) -- SUPERVISION -- (supervisee N) EMPLOYEE

EMPLOYEE( Ssn PK, ...,
          Dno       FK -> DEPARTMENT.Dnumber,
          Super_ssn FK -> EMPLOYEE.Ssn )
```

M:N WORKS_ON, which needs a separate relationship relation (pp. 294–295):

```
EMPLOYEE --(M)-- WORKS_ON --(N)-- PROJECT
                 [Hours]

WORKS_ON( Essn FK -> EMPLOYEE.Ssn,
          Pno  FK -> PROJECT.Pnumber,
          Hours )
          PK = {Essn, Pno}
```

The multivalued attribute Locations of DEPARTMENT (p. 295):

```
DEPARTMENT {Locations}   (double oval = multivalued)

DEPARTMENT(     Dnumber PK, Dname, ... )
DEPT_LOCATIONS( Dnumber FK -> DEPARTMENT.Dnumber,
                Dlocation )
                PK = {Dnumber, Dlocation}
```

The four Step 8 options for EMPLOYEE / {SECRETARY, TECHNICIAN, ENGINEER} (based on Figure 9.5, p. 300):

```
8A  EMPLOYEE  ( Ssn PK, Fname, Minit, Lname, Birth_date, Address, Job_type )
    SECRETARY ( Ssn PK/FK -> EMPLOYEE, Typing_speed )
    TECHNICIAN( Ssn PK/FK -> EMPLOYEE, Tgrade )
    ENGINEER  ( Ssn PK/FK -> EMPLOYEE, Eng_type )

8B  SECRETARY ( Ssn PK, Fname, Minit, Lname, Birth_date, Address, Typing_speed )
    TECHNICIAN( Ssn PK, Fname, Minit, Lname, Birth_date, Address, Tgrade )
    ENGINEER  ( Ssn PK, Fname, Minit, Lname, Birth_date, Address, Eng_type )
    (book's 8B example is CAR / TRUCK; requires total, recommended disjoint)

8C  EMPLOYEE( Ssn PK, Fname, ..., Address, Job_type,
              Typing_speed, Tgrade, Eng_type )      -- Job_type = type attribute t

8D  EMPLOYEE( Ssn PK, Fname, ..., Address,
              Is_a_secretary, Is_a_technician, Is_a_engineer,   -- Boolean flags
              Typing_speed, Tgrade, Eng_type )
```

## Common pitfalls

- In 1:N, the FK goes in the N-side relation, not the 1-side. A 1-side FK would need several values per tuple (p. 294).
- An M:N relationship always needs a separate relationship relation with PK = the combination of both FKs. A single FK cannot represent it (pp. 294–295).
- In 1:1 with the FK approach, putting the FK on the partial-participation side gives many NULLs (the 98% example). Prefer the total-participation side (p. 293).
- A multivalued attribute is not a column. It gets its own relation with PK {A, K} (p. 295).
- A weak entity's PK is the owner PK plus the partial key, not the partial key alone. Map a weak owner before its dependent weak entity (p. 292).
- Under 8B, a partial specialization loses entities that are in no subclass, and an overlapping one stores inherited attributes redundantly (pp. 299–300).
- 8C and 8D introduce NULLs for the local attributes of subclasses a tuple does not belong to. 8C also cannot represent overlapping subclasses (pp. 299–300).
- Joining on attributes that are not a PK/FK pair (e.g. Dlocation = Plocation) produces spurious data (p. 297).

## Self-check

1. Where does the FK go when mapping a 1:N relationship, and why?
2. Which entity should receive the FK in a 1:1 relationship, and what happens if you choose the other one?
3. When can the merged relation approach be used for 1:1?
4. What is the PK of WORKS_ON, and which referential triggered action is recommended on its FKs?
5. What is the PK of a relation created for a multivalued attribute?
6. In an n-ary relationship relation, when is an FK left out of the PK?
7. Which Step 8 option works for every combination of total/partial and disjoint/overlapping, and which one needs the specialization to be total?
8. Why does the OWNER category need a surrogate key while REGISTERED_VEHICLE does not?

<details><summary>Answers</summary>

1. In the N-side relation, as the PK of the 1-side, because each N-side entity is related to at most one 1-side entity (p. 294).
2. The entity with total participation (DEPARTMENT for MANAGES). Putting it on the partial side (EMPLOYEE) leaves most FK values NULL (p. 293).
3. When both participations are total, so the two tables always have the same number of tuples (p. 293).
4. {Essn, Pno}. CASCADE (propagate) for both ON UPDATE and ON DELETE (p. 295).
5. The combination {A, K}: the attribute plus the owner's PK, which is also an FK (p. 295).
6. When the cardinality constraint of the participating entity type E is 1. The FK to E's relation is then excluded (p. 296).
7. 8A works for all cases. 8B needs total and is only recommended for disjoint (p. 299).
8. OWNER's superclasses (PERSON, BANK, COMPANY) have different keys, so none of them identifies all owners. CAR and TRUCK share Vehicle_id (pp. 302–303).

</details>
