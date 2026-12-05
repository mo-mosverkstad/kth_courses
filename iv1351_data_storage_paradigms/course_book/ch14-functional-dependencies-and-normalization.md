# Chapter 14 — Basics of Functional Dependencies and Normalization for Relational Databases

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 6: Database Design Theory and Normalization · pp. 459–502
> **IV1351 relevance:** Core for Lecture 4 (Normalization) and Quiz 2 (FDs, keys, 1NF–BCNF).

## At a glance

- The chapter gives a formal way to judge why one grouping of attributes into relation schemas is better than another, instead of relying on designer intuition. It targets mainly base relations and the top-down approach, design by analysis (pp. 459–460).
- Four informal guidelines come first: clear semantics, no redundancy and update anomalies, few NULLs, and no spurious tuples (p. 461).
- The functional dependency (FD) X → Y is "the single most important concept in relational schema design theory". It is a property of the schema's semantics and cannot be inferred from a single relation state (pp. 471–473).
- Normalization tests a relation against successively stricter normal forms (1NF, 2NF, 3NF, BCNF) and decomposes it when a test fails. 2NF and 3NF are first defined on the primary key, then generalised to all candidate keys (pp. 475, 483–487).
- BCNF requires every nontrivial FD's left side to be a superkey. It is stricter than 3NF and a BCNF decomposition may lose an FD, but the nonadditive (lossless) join property must always be kept (pp. 476, 487–490).
- 4NF (multivalued dependencies) and 5NF (join dependencies) handle constraints that FDs cannot express. They are rare in practice; industry normalizes to 3NF, BCNF or at most 4NF (pp. 476, 491–495).

Notation used in this summary: `X → Y` is an FD, `X →→ Y` is an MVD, `t[X]` is the projection of tuple t on attributes X, `*` is natural join, and `F+` is the set of all FDs implied by F (defined in Ch. 15). Key attributes are listed first in relation schemas.

## Section by section

### Chapter introduction (pp. 459–461)

- Two levels of "goodness": the logical (conceptual) level, i.e. how users interpret schemas and attributes, and the implementation (physical storage) level, i.e. how tuples in base relations are stored and updated (p. 459).
- Bottom-up design (design by synthesis) starts from binary relationships among attributes and is not popular in practice. Top-down design (design by analysis) starts from natural groupings, e.g. an invoice, form or report, and decomposes them. This chapter's theory applies mainly to top-down design (p. 460).
- Implicit goals of design: information preservation (keep all attribute, entity, relationship and generalization/specialization concepts) and minimum redundancy (p. 460).
- Chapter 15 continues with the nonadditive join and dependency preservation properties, minimal covers and bottom-up synthesis algorithms. If Ch. 15 is skipped, the book recommends at least Section 15.2 on decomposition properties (p. 461).

### 14.1 Informal Design Guidelines for Relation Schemas

- Four informal quality measures, which are not fully independent of one another (p. 461):
  1. Clear semantics of attributes.
  2. Reduce redundant information in tuples.
  3. Reduce NULL values in tuples.
  4. Disallow generation of spurious tuples.

#### 14.1.1 Imparting Clear Semantics to Attributes in Relations

- The semantics of a relation is the meaning that comes from interpreting attribute values in a tuple. The easier it is to explain, the better the design (pp. 461–462).
- The simplified COMPANY schema (Figure 14.1) is well designed. EMPLOYEE, DEPARTMENT and PROJECT each describe one entity, DEPT_LOCATIONS is a multivalued attribute of DEPARTMENT, and WORKS_ON is an M:N relationship (pp. 462–464).
- Guideline 1 (p. 464). See Highlights.
- EMP_DEPT (Figure 14.3a) mixes employee and department attributes. EMP_PROJ (Figure 14.3b) mixes employee, project and WORKS_ON attributes. Both are logically correct but violate Guideline 1. They are acceptable as views and cause problems as base relations (pp. 464–465).

#### 14.1.2 Redundant Information in Tuples and Update Anomalies

- In EMP_DEPT, the natural join of EMPLOYEE and DEPARTMENT, the department values (Dnumber, Dname, Dmgr_ssn) repeat for every employee of the department (Figure 14.4). In the separate design only the foreign key Dnumber repeats (p. 465).
- Storing natural joins of base relations causes update anomalies: insertion, deletion and modification anomalies (identified by Codd 1972a) (p. 465).
- Guideline 2 (p. 467). See Highlights.
- Guidelines may be violated for query performance, e.g. EMP_DEPT kept as a stored relation (materialized view) next to EMPLOYEE and DEPARTMENT. The anomalies must then be handled, e.g. with triggers or stored procedures. The general advice is anomaly-free base relations plus views that contain the frequently needed joins (p. 467).

#### 14.1.3 NULL Values in Tuples

- "Fat" relations with many inapplicable attributes waste space, make attribute meaning harder to understand, complicate joins (inner vs outer join results differ) and make COUNT/SUM and comparisons unpredictable (pp. 467–468).
- A NULL can mean: the attribute does not apply (Visa_status for U.S. students), the value is unknown (Date_of_birth), or the value is known but not yet recorded (Home_Phone_Number). One representation hides these meanings (p. 468).
- Guideline 3 (p. 468). Example: if only 15% of employees have offices, use EMP_OFFICES(Essn, Office_number) instead of an Office_number column in EMPLOYEE (p. 468).

#### 14.1.4 Generation of Spurious Tuples

- EMP_PROJ is replaced by EMP_LOCS(Ename, Plocation) and EMP_PROJ1(Ssn, Pnumber, Hours, Pname, Plocation) (Figure 14.5). The natural join of the two produces many more tuples than the original EMP_PROJ (Figure 14.6) (pp. 468–470).
- The extra tuples are spurious tuples: invalid information. The cause is that the joining attribute Plocation is neither a primary key nor a foreign key in either relation (p. 470).
- Guideline 4 (p. 470). It is formalised as the nonadditive (lossless) join property in Section 15.2 (p. 471).

#### 14.1.5 Summary and Discussion of Design Guidelines

- Problems detectable without formal tools (p. 471):
  - anomalies that cause redundant work on insertion and modification and accidental information loss on deletion;
  - wasted storage from NULLs, and difficulty with selections, aggregation and joins on NULLs;
  - invalid and spurious data from joins on attributes that are not a proper (foreign key, primary key) pair.
- The strategy from here on is to decompose badly designed relations into higher normal forms, using FDs as the analysis tool (p. 471).

### 14.2 Functional Dependencies

- A formal tool to detect and describe the problems above in precise terms (p. 471).

#### 14.2.1 Definition of Functional Dependency

- The whole database is viewed as one universal relation schema R = {A1, A2, …, An}. This is a theoretical device only, and it assumes distinct attribute names (pp. 471–472).
- Formal definition of X → Y, with the left-hand side X and right-hand side Y (p. 472). See Highlights.
- If X is a candidate key of R, then X → Y for every subset Y of R, i.e. X → R. X → Y says nothing about whether Y → X (p. 472).
- FDs come from the semantics of the attributes. States that satisfy all FDs are legal relation states (legal extensions). Some FDs hold wherever the attributes appear, e.g. {State, Driver_license_number} → Ssn. Some can stop holding when the real world changes, e.g. Zip_code → Area_code in the U.S. (pp. 472–473).
- EMP_PROJ FDs (p. 473):

```text
a. Ssn → Ename
b. Pnumber → {Pname, Plocation}
c. {Ssn, Pnumber} → Hours
```

- A state can only refute an FD. In the TEACH state of Figure 14.7, Text → Course may hold, but Teacher → Course is ruled out because Smith teaches two courses. Text → Teacher and Course → Text are also ruled out (p. 473).
- Figure 14.8 example, R(A, B, C, D) with 4 tuples. The FDs B → C, C → B, {A, B} → C, {A, B} → D and {C, D} → B may hold. A → B (tuples 1, 2), B → A (tuples 2, 3) and D → C (tuples 3, 4) do not hold (p. 474).
- FD diagram notation: each FD is a horizontal line. Left-hand-side attributes connect with vertical lines, and right-hand-side attributes connect with arrows (p. 474).
- F is the set of FDs specified on R. Other FDs can be inferred from F; the inference rules are in Ch. 15 (p. 474).

### 14.3 Normal Forms Based on Primary Keys

- Assumes a given set of FDs and a designated primary key per relation. Practical projects either map an ER/EER design to relations or design from existing files, forms or reports, and then evaluate and decompose (p. 474).

#### 14.3.1 Normalization of Relations

- Proposed by Codd (1972a): a top-down series of tests that certifies whether a schema satisfies a normal form, i.e. relational design by analysis. Codd defined 1NF, 2NF and 3NF. Boyce and Codd later proposed the stronger BCNF. All of these rest on FDs. 4NF and 5NF rest on multivalued and join dependencies (p. 475).
- Aims: (1) minimize redundancy and (2) minimize insertion, deletion and update anomalies. It works as a "filtering" or "purification" process. A relation that fails the normal form test is decomposed into smaller relations that pass it (p. 475).
- Definition: the normal form of a relation is the highest normal form condition it meets (p. 475).
- Normal forms alone do not guarantee good design. The decomposition as a whole must also have the nonadditive (lossless) join property, which is "extremely critical and must be achieved at any cost", and the dependency preservation property, which is desirable but sometimes sacrificed (pp. 475–476).

#### 14.3.2 Practical Use of Normal Forms

- Existing designs are evaluated with normal form tests. 4NF and 5NF are of questionable practical utility because their constraints are rare and hard to detect, so industry pays attention to 3NF, BCNF or at most 4NF (p. 476).
- Designers need not normalize to the highest possible form. Relations may be left in 2NF for performance, accepting the anomalies (p. 476).
- Definition: denormalization is "the process of storing the join of higher normal form relations as a base relation, which is in a lower normal form" (p. 476).

#### 14.3.3 Definitions of Keys and Attributes Participating in Keys

- Superkey, key, candidate key, primary key, secondary keys, prime and nonprime attribute (pp. 476–477). See Highlights.
- In EMPLOYEE, {Ssn} is the only candidate key and hence the primary key. {Ssn}, {Ssn, Ename}, {Ssn, Ename, Bdate} and every set containing Ssn are superkeys (p. 477).
- In WORKS_ON, Ssn and Pnumber are prime and Hours is nonprime (p. 477).
- 2NF and 3NF attack different problems, but by convention they are applied in sequence, so a 3NF relation already satisfies 2NF (p. 477).

#### 14.3.4 First Normal Form

- 1NF is now part of the formal definition of a (flat) relation. Attribute domains contain only atomic (simple, indivisible) values, and each attribute value in a tuple is a single value. It disallows multivalued attributes, composite attributes, their combinations, and "relations within relations" (p. 477).
- DEPARTMENT(Dname, Dnumber, Dmgr_ssn, Dlocations), where a department has several locations, is not in 1NF (Figure 14.9). It does not even qualify as a relation (pp. 477–478).
- Three techniques to reach 1NF (pp. 478–479):
  1. Move Dlocations to a separate relation DEPT_LOCATIONS(Dnumber, Dlocation) with key {Dnumber, Dlocation}. This is best: no redundancy and no limit on the number of values.
  2. Expand the key: one DEPARTMENT tuple per location, key {Dnumber, Dlocation}. This introduces redundancy, is rarely adopted, and later normalization turns it into solution 1.
  3. Use a fixed maximum of columns: Dlocation1, Dlocation2, Dlocation3. This brings NULLs, spurious ordering semantics and harder queries, so avoid it.
- Nested relations, e.g. `EMP_PROJ(Ssn, Ename, {PROJS(Pnumber, Hours)})`. Pnumber is the partial key of the nested relation. To normalize, move the nested attributes to a new relation and propagate the primary key: EMP_PROJ1(Ssn, Ename) and EMP_PROJ2(Ssn, Pnumber, Hours) (Figure 14.10) (pp. 479–480).
- This applies recursively to multilevel nesting (pp. 480–481):

```text
CANDIDATE (Ssn, Name, {JOB_HIST (Company, Highest_position,
                        {SAL_HIST (Year, Max_sal)})})
⇒ CANDIDATE_1        (Ssn, Name)
  CANDIDATE_JOB_HIST (Ssn, Company, Highest_position)
  CANDIDATE_SAL_HIST (Ssn, Company, Year, Max_sal)
```

- Several multivalued attributes, PERSON(Ss#, {Car_lic#}, {Phone#}): strategy 2 yields the all-key PERSON_IN_1NF(Ss#, Car_lic#, Phone#) with all combinations, i.e. redundancy, which is handled later by MVDs and 4NF. The right way is strategy 1: P1(Ss#, Car_lic#) and P2(Ss#, Phone#) (p. 481).
- BLOBs/CLOBs (images, documents, video) are treated as atomic single values, so 1NF is maintained (p. 481).

#### 14.3.5 Second Normal Form

- Based on full functional dependency. Full and partial dependency, with the EMP_PROJ examples, are in Highlights (p. 481).
- 2NF test: check FDs whose left side is part of the primary key. If the primary key is a single attribute, the test need not be applied (p. 481).
- EMP_PROJ is in 1NF, not 2NF: Ename violates via FD2, and Pname, Plocation via FD3. It is decomposed into EP1, EP2, EP3 (Figure 14.11a) (pp. 481–482).

#### 14.3.6 Third Normal Form

- Based on transitive dependency. In EMP_DEPT, Ssn → Dmgr_ssn is transitive through Dnumber (p. 483).
- EMP_DEPT is in 2NF but not 3NF, and is decomposed into ED1 and ED2 (Figure 14.11b). ED1 and ED2 hold independent facts about employees and departments, and their natural join recovers EMP_DEPT without spurious tuples (p. 483).
- Problematic FDs, intuitively: a left side that is a proper subset of the primary key, or a left side that is a nonkey attribute. Partial dependencies need not be removed before transitive ones; the order is historical (p. 483).
- Table 14.1 summarises 1NF–3NF tests and remedies (p. 484). It is reproduced, extended, in Highlights.

### 14.4 General Definitions of Second and Third Normal Forms

- The primary-key definitions ignore other candidate keys. The general definitions consider all candidate keys. A prime attribute is part of any candidate key, and partial, full and transitive dependencies are taken with respect to all candidate keys. 1NF is unaffected because it is independent of keys and FDs (pp. 483–484).

#### 14.4.1 General Definition of Second Normal Form

- 2NF: no nonprime attribute is partially dependent on any key of R. Equivalently, every nonprime attribute is fully functionally dependent on every key (p. 484, footnote 12).
- LOTS example: land parcels in the counties of a state, with candidate keys Property_id# and {County_name, Lot#}. Lot numbers are unique only within a county. Property_id# is the primary key, but it gets no special treatment (pp. 484–486).
- Tax_rate is partially dependent on the candidate key {County_name, Lot#} via FD3, so LOTS is not in 2NF. It is decomposed into LOTS1 and LOTS2. FD4 does not violate 2NF and stays in LOTS1 (p. 486).

#### 14.4.2 General Definition of Third Normal Form

- 3NF: for every nontrivial X → A, X is a superkey or A is prime (p. 486). See Highlights.
- LOTS2 is in 3NF. LOTS1 violates 3NF via FD4 (Area is not a superkey, Price is not prime), so it is decomposed into LOTS1A and LOTS1B (p. 486).
- Price is transitively dependent on each candidate key of LOTS1 via the nonprime Area (p. 486).
- The general 3NF test can be applied directly without going through 2NF; passing it implies passing 2NF (p. 486).
- Applied directly to LOTS, both FD3 (County_name is not a superkey) and FD4 violate 3NF, so LOTS can go straight to LOTS1A, LOTS1B and LOTS2. Partial and transitive dependencies can be removed in any order (p. 487).
- Footnote 13: since X → XA also holds, a more precise wording is "{A − X} is a prime attribute" (p. 486).

#### 14.4.3 Interpreting the General Definition of Third Normal Form

- Condition (a) (X is a superkey) catches two problem types (p. 487):
  - a nonprime attribute determines another nonprime attribute (a transitive dependency, a 3NF violation);
  - a proper subset of a key determines a nonprime attribute (a partial dependency, a 2NF violation).
- Alternative definition: R is in 3NF if every nonprime attribute is (1) fully functionally dependent on every key of R and (2) nontransitively dependent on every key of R (p. 487).
- Clause (b) (A is prime) lets some potentially problematic FDs "slip through". BCNF catches them (p. 487).

### 14.5 Boyce-Codd Normal Form

- BCNF was proposed as a simpler form of 3NF but is stricter: every BCNF relation is in 3NF, but not vice versa (p. 487).
- Motivation (LOTS1A): suppose all lots are in two counties, DeKalb (areas 0.5–1.0 acres) and Fulton (1.1–2.0 acres). Then FD5: Area → County_name holds. LOTS1A is still 3NF because County_name is prime, but the 16 possible (Area, County_name) pairs are repeated across thousands of tuples (pp. 487–488).
- BCNF definition (p. 488). See Highlights. It is the 3NF definition without clause (b).
- FD5 violates BCNF in LOTS1A, which is decomposed into LOTS1AX(Property_id#, Area, Lot#) and LOTS1AY(Area, County_name). FD2 is lost because its attributes no longer coexist in one relation (p. 488).
- Most 3NF relations are also BCNF. A relation is 3NF but not BCNF only if some X → A holds with X not a superkey and A prime. The general pattern is R(A, B, C) with {A, B} → C and C → B (Figure 14.13b) (pp. 488–489).
- Design should strive for BCNF or 3NF for every relation. 1NF and 2NF alone are not adequate; they are historical stepping stones (p. 489).

#### 14.5.1 Decomposition of Relations not in BCNF

- TEACH(Student, Course, Instructor) with FD1: {Student, Course} → Instructor and FD2: Instructor → Course, where each instructor teaches one course (Figure 14.14). It is in 3NF but not BCNF (p. 489).
- There are three candidate binary decompositions. All lose FD1, and only one is nonadditive, as shown by the NJB test (pp. 489–490). See Highlights.
- General BCNF decomposition procedure, based on Algorithm 15.5: for a violating X → A, replace R by R − A and XA, and repeat on any result not in BCNF. Applied to LOTS1A it gives LOTS1AX and LOTS1AY; applied to TEACH it gives TEACH1 and TEACH2 (p. 490).
- If (Student, Instructor) is designated primary key of TEACH, Instructor → Course is a partial dependency. Removing it via 2NF gives the same two relations, so the same BCNF design can be reached by alternate paths (p. 491).

### 14.6 Multivalued Dependency and Fourth Normal Form

- EMP(Ename, Pname, Dname): an employee works on several projects and has several dependents, and the two are independent. Every combination must be stored: Smith with projects X, Y and dependents John, Anna gives 4 tuples (Figure 14.15a) (p. 491).
- EMP is all-key and has no FDs, so it is in BCNF, yet it is clearly redundant. Such constraints cannot be expressed as FDs, hence MVDs and 4NF (p. 491).
- MVDs are a consequence of 1NF. Using 1NF strategy 2 with more than one multivalued attribute introduces an MVD. Informally, an MVD arises when two independent 1:N relationships A:B and A:C are mixed in one relation R(A, B, C), written A →→ B | C (p. 491, footnote 18).

#### 14.6.1 Formal Definition of Multivalued Dependency

- The tuple-swapping definition, trivial vs nontrivial MVDs and the 4NF definition are in Highlights (pp. 491–493).
- Relations with nontrivial MVDs tend to be all-key relations. They are rarely designed on purpose, but recognising MVDs is essential (p. 493).
- Points (p. 493):
  - an all-key relation is always in BCNF since it has no FDs;
  - an all-key relation with an MVD, like EMP with Ename →→ Pname | Dname, is not in 4NF;
  - a relation not in 4NF must be decomposed, and the decomposition removes the MVD's redundancy.
- Normalizing to 4NF: decompose so that each MVD sits in its own relation, where it becomes trivial. EMP becomes EMP_PROJECTS(Ename, Pname) and EMP_DEPENDENTS(Ename, Dname) (Figure 14.15b) (pp. 493–494).

### 14.7 Join Dependencies and Fifth Normal Form

- Sometimes no nonadditive decomposition into two relations exists, but one into more than two does, while no FD violates BCNF and no MVD violates 4NF. The join dependency then calls for a multiway decomposition into 5NF. It is a "peculiar semantic constraint" that is hard to detect, so 5NF is rarely used in practice (p. 494).
- JD and 5NF (project-join normal form, PJNF) definitions are in Highlights (p. 494).
- An MVD is a special case of a JD with n = 2: JD(R1, R2) implies (R1 ∩ R2) →→ (R1 − R2). A JD is trivial if some Ri equals R (p. 494).
- SUPPLY(Sname, Part_name, Proj_name) example (Figure 14.15c, d) (p. 495). See Highlights.
- Discovering JDs with hundreds of attributes is "next to impossible". Date and Fagin (1992): "If a relation schema is in 3NF and each of its keys consists of a single attribute, it is also in 5NF." (p. 495).

### 14.8 Summary

- The chapter covers informal guidelines from careful ER/EER design and mapping; avoiding anomalies, spurious data and NULLs; FDs as the basic tool; normalization based on the primary key and then on all candidate keys; BCNF with the nonadditive decomposition requirement, the NJB test and a general BCNF algorithm; MVDs and 4NF; and JDs and 5NF (pp. 495–496).
- Most commercial designs follow normal forms up to BCNF. 5NF is "more of theoretical value". Ch. 15 covers synthesis and decomposition algorithms, nonadditive join and dependency preservation in depth (p. 496).

## Key terms

| Term | Meaning |
|---|---|
| Guideline 1 (semantics) | Make a schema easy to explain; do not mix attributes of several entity and relationship types in one relation (p. 464). |
| Guideline 2 (anomalies) | Design base relations with no insertion, deletion or modification anomalies; if present, note them and make update programs handle them (p. 467). |
| Guideline 3 (NULLs) | Avoid attributes whose values are frequently NULL; NULLs should be exceptional (p. 468). |
| Guideline 4 (spurious tuples) | Design relations to be joined with equality on (primary key, foreign key) pairs so no spurious tuples arise (p. 470). |
| Insertion anomaly | Inserting an employee requires consistent department values (or NULLs); inserting a department with no employees requires NULLs for employee attributes, including the key Ssn (pp. 465–466). |
| Deletion anomaly | Deleting the last employee of a department loses the department's information (p. 467). |
| Modification anomaly | Changing a department's manager must update every employee tuple of that department, or the data becomes inconsistent (p. 467). |
| Spurious tuples | Extra, invalid tuples produced by joining relations on attributes that are not a proper PK/FK pair (p. 469). |
| Functional dependency X → Y | Any two tuples of any legal state that agree on X also agree on Y (p. 472). |
| Trivial FD | Used in the 3NF/BCNF definitions as "nontrivial X → A"; an FD whose right side lies within its left side (e.g. X → XA, footnote 13), so it always holds. Formal treatment is in Ch. 15 (pp. 486, 488). |
| Legal relation state | A relation extension that satisfies all specified FD constraints (p. 472). |
| Superkey | S ⊆ R such that no two tuples in any legal state agree on S (p. 476). |
| Key | A minimal superkey: removing any attribute makes it not a superkey (pp. 476–477). |
| Candidate key | Any key, when a schema has more than one (p. 477). |
| Primary key | The candidate key arbitrarily designated as such; the others are secondary keys (p. 477). |
| Prime attribute | Member of some candidate key (p. 477). |
| Nonprime attribute | Member of no candidate key (p. 477). |
| Full functional dependency | X → Y where removing any A from X breaks the dependency (p. 481). |
| Partial dependency | X → Y where some A ∈ X can be removed and (X − {A}) → Y still holds (p. 481). |
| Transitive dependency | X → Y via a set Z that is neither a candidate key nor a subset of a key, with X → Z and Z → Y (p. 483). |
| 1NF | Only atomic, single values; no multivalued, composite or nested-relation attributes (p. 477). |
| 2NF | No nonprime attribute is partially dependent on any key (p. 484). |
| 3NF | For every nontrivial X → A: X is a superkey or A is prime (p. 486). |
| BCNF | For every nontrivial X → A: X is a superkey (p. 488). |
| Multivalued dependency X →→ Y | If t1[X] = t2[X], tuples t3 and t4 with swapped Y/Z values must exist (p. 492). |
| 4NF | For every nontrivial MVD X →→ Y in F+, X is a superkey (p. 493). |
| Join dependency JD(R1, …, Rn) | Every legal state equals the natural join of its projections on R1, …, Rn (p. 494). |
| 5NF (PJNF) | For every nontrivial JD in F+, every Ri is a superkey (p. 494). |
| Normalization | Analysing schemas by FDs and keys to minimise redundancy and anomalies, decomposing those that fail a normal form test (p. 475). |
| Denormalization | Storing the join of higher normal form relations as a base relation in a lower normal form (p. 476). |
| Nonadditive (lossless) join property | Decomposition guarantees no spurious tuples on rejoin; must be achieved at any cost (p. 476). |
| Dependency preservation | Each FD is represented in some individual relation after decomposition; desirable but sometimes sacrificed (p. 476). |
| All-key relation | A relation whose only key is all of its attributes; has no FDs, so it is in BCNF (pp. 491, 493). |

## Highlights — must know

### The four informal guidelines (pp. 464–470)

- Guideline 1: "Design a relation schema so that it is easy to explain its meaning. Do not combine attributes from multiple entity types and relationship types into a single relation." (p. 464)
- Guideline 2: "Design the base relation schemas so that no insertion, deletion, or modification anomalies are present in the relations. If any anomalies are present, note them clearly and make sure that the programs that update the database will operate correctly." (p. 467)
- Guideline 3: "As far as possible, avoid placing attributes in a base relation whose values may frequently be NULL. If NULLs are unavoidable, make sure that they apply in exceptional cases only and do not apply to a majority of tuples in the relation." (p. 468)
- Guideline 4: "Design relation schemas so that they can be joined with equality conditions on attributes that are appropriately related (primary key, foreign key) pairs in a way that guarantees that no spurious tuples are generated." Avoid matching attributes that are not (foreign key, primary key) combinations (p. 470).

### Anomalies in EMP_DEPT and EMP_PROJ (pp. 464–467)

```text
EMP_DEPT(Ename, Ssn, Bdate, Address, Dnumber, Dname, Dmgr_ssn)      -- = EMPLOYEE * DEPARTMENT
EMP_PROJ(Ssn, Pnumber, Hours, Ename, Pname, Plocation)               -- = WORKS_ON + EMPLOYEE/PROJECT attrs
```

- Redundancy: department values repeat for each of its employees. Employee name and project name/location repeat for each WORKS_ON row (Figure 14.4).
- Insertion (two types): (1) a new employee needs correct values for department 5, consistent with the other tuples, or NULLs; (2) a department with no employees can be inserted only with NULLs for the employee attributes, which violates entity integrity because Ssn is the primary key.
- Deletion: deleting the last employee of a department loses that department.
- Modification: changing the manager of department 5 must update all its employee tuples. The book notes this is less serious, since one SQL statement can update them all (footnote 3).

### Spurious tuples (pp. 468–470)

```text
EMP_PROJ  →  EMP_LOCS(Ename, Plocation)
             EMP_PROJ1(Ssn, Pnumber, Hours, Pname, Plocation)
EMP_LOCS * EMP_PROJ1  ⊋  EMP_PROJ      -- joins on Plocation: not a PK or FK
```

- E.g. Smith (123456789) on ProductX in Bellaire gets joined to every employee who works on any project in Bellaire, such as English (Figure 14.6).

### Functional dependency (pp. 472–474)

- Definition: "A functional dependency, denoted by X → Y, between two sets of attributes X and Y that are subsets of R specifies a constraint on the possible tuples that can form a relation state r of R. The constraint is that, for any two tuples t1 and t2 in r that have t1[X] = t2[X], they must also have t1[Y] = t2[Y]." (p. 472)
- X functionally determines Y if and only if whenever two tuples of r(R) agree on X, they necessarily agree on Y (p. 472).
- "A functional dependency is a property of the relation schema R, not of a particular legal relation state r of R. Therefore, an FD cannot be inferred automatically from a given relation extension r but must be defined explicitly by someone who knows the semantics of the attributes of R." (p. 473)
- A state can show only that an FD may exist. "It is, however, sufficient to demonstrate a single counterexample to disprove a functional dependency." (p. 473)

```text
Figure 14.8:   A   B   C   D
               a1  b1  c1  d1
               a1  b2  c2  d2
               a2  b2  c2  d3
               a3  b3  c4  d3
May hold:   B → C, C → B, {A,B} → C, {A,B} → D, {C,D} → B
Refuted:    A → B (t1,t2), B → A (t2,t3), D → C (t3,t4)
```

### Keys and prime attributes (pp. 476–477)

- Superkey: "a set of attributes S ⊆ R with the property that no two tuples t1 and t2 in any legal relation state r of R will have t1[S] = t2[S]."
- Key: "a superkey with the additional property that removal of any attribute from K will cause K not to be a superkey anymore", i.e. a key is minimal.
- Candidate key: each key when there is more than one. One is arbitrarily the primary key; the others are secondary keys. Every relation must have a primary key, and if none is known the entire relation is a default superkey.
- Prime attribute: "a member of some candidate key of R". Nonprime: not a member of any candidate key.

### Full, partial and transitive dependency (pp. 481, 483)

- Full: X → Y such that for any A ∈ X, (X − {A}) does not determine Y. Partial: for some A ∈ X, (X − {A}) → Y.
- In EMP_PROJ, {Ssn, Pnumber} → Hours is full (neither Ssn → Hours nor Pnumber → Hours holds), and {Ssn, Pnumber} → Ename is partial because Ssn → Ename.
- Transitive: X → Y is transitive if there is a Z in R that "is neither a candidate key nor a subset of any key of R", and both X → Z and Z → Y hold. Example: Ssn → Dmgr_ssn via Dnumber in EMP_DEPT.

### Normal form definitions: primary-key based vs general

| Form | Primary-key based (14.3) | General, all candidate keys (14.4–14.5) |
|---|---|---|
| 1NF | Domains contain only atomic values; each attribute value is a single value (p. 477) | Same; independent of keys and FDs (p. 484) |
| 2NF | Every nonprime attribute A is fully functionally dependent on the primary key (p. 481) | Every nonprime attribute A is not partially dependent on any key of R (p. 484) |
| 3NF | Satisfies 2NF and no nonprime attribute is transitively dependent on the primary key (Codd) (p. 483) | Whenever a nontrivial X → A holds, either (a) X is a superkey of R, or (b) A is a prime attribute of R (p. 486) |
| BCNF | n/a | Whenever a nontrivial X → A holds, X is a superkey of R (p. 488) |

- The 3NF test in one line: X is a superkey OR A is prime. BCNF drops the "OR A is prime".
- The general 3NF definition already implies 2NF, so it can be applied directly (p. 486).

### LOTS example (pp. 484–488)

```text
LOTS(Property_id#, County_name, Lot#, Area, Price, Tax_rate)
Candidate keys: {Property_id#}, {County_name, Lot#}     (Property_id# chosen as PK)
FD1: Property_id#        → County_name, Lot#, Area, Price, Tax_rate
FD2: {County_name, Lot#} → Property_id#, Area, Price, Tax_rate
FD3: County_name         → Tax_rate      -- partial dep. on key {County_name, Lot#}: violates 2NF
FD4: Area                → Price         -- Area nonprime, not superkey: violates 3NF
FD5: Area                → County_name   -- (later assumption) violates BCNF, not 3NF
```

```text
2NF:  LOTS   ⇒ LOTS1(Property_id#, County_name, Lot#, Area, Price)   FD1, FD2, FD4
                LOTS2(County_name, Tax_rate)                          FD3
3NF:  LOTS1  ⇒ LOTS1A(Property_id#, County_name, Lot#, Area)          FD1, FD2
                LOTS1B(Area, Price)                                   FD4
BCNF: LOTS1A ⇒ LOTS1AX(Property_id#, Area, Lot#)                      FD1
                LOTS1AY(Area, County_name)                            FD5
                -- FD2 {County_name, Lot#} → ... is lost (not dependency preserving)
```

### TEACH example: 3NF but not BCNF (pp. 489–490)

```text
TEACH(Student, Course, Instructor)
FD1: {Student, Course} → Instructor      -- {Student, Course} is a candidate key
FD2: Instructor        → Course          -- Instructor not a superkey; Course is prime
Pattern of Figure 14.13(b): A = Student, B = Course, C = Instructor
```

- In 3NF (Course is prime), not in BCNF (Instructor is not a superkey).
- Three possible decompositions, all losing FD1:

```text
1. R1(Student, Instructor)   R2(Student, Course)     R1 ∩ R2 = Student     -- fails NJB
2. R1(Course, Instructor)    R2(Course, Student)     R1 ∩ R2 = Course      -- fails NJB
3. R1(Instructor, Course)    R2(Instructor, Student) R1 ∩ R2 = Instructor
                             R1 − R2 = Course, and Instructor → Course     -- passes NJB
```

- NJB (Nonadditive Join Test for Binary Decompositions): D = {R1, R2} of R has the lossless (nonadditive) join property with respect to F if and only if either (R1 ∩ R2) → (R1 − R2) is in F+, or (R1 ∩ R2) → (R2 − R1) is in F+ (p. 490).
- Only decomposition 3 is nonadditive. The proper BCNF design is TEACH1(Instructor, Course) and TEACH2(Instructor, Student). The book leaves checking that 1 and 2 fail as an exercise. In both, the shared attribute does not determine the other side's remaining attribute.
- Dependency preservation can be given up here, but nonadditivity "is a must during normalization" (p. 490).

### Summary of normal forms: test and remedy

Rows 1NF–3NF follow Table 14.1 (p. 484). BCNF, 4NF and 5NF rows are compiled from Sections 14.5–14.7.

| Normal form | Test | Remedy (normalization) |
|---|---|---|
| 1NF | Relation should have no multivalued attributes or nested relations. | Form new relations for each multivalued attribute or nested relation. |
| 2NF | For relations where the primary key contains multiple attributes, no nonkey attribute should be functionally dependent on a part of the primary key. | Decompose and set up a new relation for each partial key with its dependent attribute(s). Keep a relation with the original primary key and any attributes fully functionally dependent on it. |
| 3NF | Relation should not have a nonkey attribute functionally determined by another nonkey attribute (or set of nonkey attributes), i.e. no transitive dependency of a nonkey attribute on the primary key. | Decompose and set up a relation that includes the nonkey attribute(s) that functionally determine(s) other nonkey attribute(s). |
| BCNF | For every nontrivial X → A, X is a superkey (p. 488). | For a violating X → A, decompose R into R − A and XA; repeat; check the NJB test (p. 490). |
| 4NF | For every nontrivial MVD X →→ Y in F+, X is a superkey (p. 493). | Decompose so each MVD is in its own relation, where it becomes trivial (p. 493). |
| 5NF | For every nontrivial JD(R1, …, Rn) in F+, every Ri is a superkey (p. 494). | Multiway decomposition into R1, …, Rn (p. 494). |

### Multivalued dependency and 4NF (pp. 491–494)

- Definition: an MVD X →→ Y on R, with Z = R − (X ∪ Y), says that if two tuples t1, t2 exist in r with t1[X] = t2[X], then two tuples t3, t4 (not necessarily distinct) must also exist with:

```text
t3[X] = t4[X] = t1[X] = t2[X]
t3[Y] = t1[Y]   and   t4[Y] = t2[Y]
t3[Z] = t2[Z]   and   t4[Z] = t1[Z]
```

- By symmetry, X →→ Y implies X →→ Z, written X →→ Y | Z. "X multidetermines Y."
- Trivial MVD: (a) Y ⊆ X, or (b) X ∪ Y = R. It holds in every state. E.g. Ename →→ Pname in EMP_PROJECTS.
- 4NF: R is in 4NF with respect to F (FDs and MVDs) if for every nontrivial MVD X →→ Y in F+, X is a superkey.

```text
EMP(Ename, Pname, Dname)            all-key, no FDs → BCNF; MVD Ename →→ Pname | Dname → not 4NF
Smith X John / Smith Y Anna / Smith X Anna / Smith Y John
⇒ EMP_PROJECTS(Ename, Pname)        Ename →→ Pname now trivial
  EMP_DEPENDENTS(Ename, Dname)      Ename →→ Dname now trivial
```

### Join dependency and 5NF (pp. 494–495)

- JD definition: JD(R1, R2, …, Rn) on R states that every legal state r has a nonadditive join decomposition into R1, …, Rn:

```text
*(π_R1(r), π_R2(r), …, π_Rn(r)) = r
```

- 5NF (PJNF): with respect to a set F of functional, multivalued and join dependencies, for every nontrivial JD(R1, …, Rn) in F+, every Ri is a superkey of R.
- SUPPLY(Sname, Part_name, Proj_name) is all-key and has no MVDs, so it is in 4NF. The constraint "whenever supplier s supplies part p, and project j uses part p, and s supplies at least one part to j, then s supplies p to j" is a JD(R1, R2, R3):

```text
R1(Sname, Part_name)   R2(Sname, Proj_name)   R3(Part_name, Proj_name)
R1 * R2      → spurious tuples      (any two alone)
R1 * R2 * R3 = SUPPLY               (all three together)
```

## Illustrations

FD diagram for EMP_PROJ (after Figure 14.3b). Left-hand sides hang down from the line and arrows point to right-hand sides.

```text
EMP_PROJ
+-------+---------+-------+-------+-------+-----------+
|  Ssn  | Pnumber | Hours | Ename | Pname | Plocation |
+-------+---------+-------+-------+-------+-----------+
    |        |        ^
FD1 +--------+--------+                       {Ssn, Pnumber} → Hours      (full)
    |                          ^
FD2 +--------------------------+              Ssn → Ename                 (partial: violates 2NF)
             |                         ^          ^
FD3          +-------------------------+----------+   Pnumber → {Pname, Plocation} (partial: violates 2NF)
```

FD diagram for LOTS (after Figure 14.12a):

```text
LOTS
+--------------+-------------+------+------+-------+----------+
| Property_id# | County_name | Lot# | Area | Price | Tax_rate |
+--------------+-------------+------+------+-------+----------+
       |              ^          ^      ^       ^        ^
FD1    +--------------+----------+------+-------+--------+
       ^              |          |      ^       ^        ^
FD2    +--------------+----------+------+-------+--------+
                      |                                  ^
FD3                   +----------------------------------+    County_name → Tax_rate
                                        |       ^
FD4                                     +-------+             Area → Price
```

Step-by-step decomposition of LOTS, 1NF → 2NF → 3NF (Figure 14.12d):

```text
1NF                         2NF                               3NF
                                                     +--> LOTS1A(Property_id#, County_name, Lot#, Area)
                     +--> LOTS1(Property_id#,        |
                     |      County_name, Lot#,  -----+   (remove FD4: Area → Price)
LOTS(Property_id#,   |      Area, Price)             |
  County_name, Lot#, |                               +--> LOTS1B(Area, Price)
  Area, Price,   ----+   (remove FD3: County_name → Tax_rate)
  Tax_rate)          |
                     +--> LOTS2(County_name, Tax_rate) ------> LOTS2(County_name, Tax_rate)
```

The same 1NF → 2NF → 3NF steps on the COMPANY examples (Figure 14.11):

```text
EMP_PROJ(Ssn, Pnumber, Hours, Ename, Pname, Plocation)        1NF, not 2NF
  ⇒ EP1(Ssn, Pnumber, Hours)          FD1
    EP2(Ssn, Ename)                   FD2
    EP3(Pnumber, Pname, Plocation)    FD3                     all 2NF (and 3NF)

EMP_DEPT(Ename, Ssn, Bdate, Address, Dnumber, Dname, Dmgr_ssn)   2NF, not 3NF
  Ssn → Dnumber → {Dname, Dmgr_ssn}   (transitive via Dnumber)
  ⇒ ED1(Ename, Ssn, Bdate, Address, Dnumber)
    ED2(Dnumber, Dname, Dmgr_ssn)                              both 3NF
```

The 3NF-but-not-BCNF pattern (Figure 14.13b):

```text
R
+---+---+---+
| A | B | C |
+---+---+---+
  |   |   ^
  +---+---+     FD1: {A, B} → C     (A, B is a key)
      ^   |
      +---+     FD2: C → B          (C not a superkey, B prime → 3NF ok, BCNF violated)
```

## Common pitfalls

- An FD cannot be inferred from one relation state. A state can only refute an FD with a counterexample. FDs come from the semantics of the attributes (p. 473).
- A partial dependency needs a composite key. If every key is a single attribute, the 2NF test need not be applied, and such a relation in 1NF is automatically in 2NF (pp. 481, 484). Under the general definition, check all candidate keys, not just the primary key: LOTS has the single-attribute primary key Property_id# but violates 2NF via the composite candidate key {County_name, Lot#} (p. 486).
- 3NF allows a prime attribute on the right side even when the left side is not a superkey (clause b). That is exactly the gap BCNF closes. LOTS1A with FD5 and TEACH are in 3NF but not BCNF (pp. 487–489).
- A BCNF decomposition can lose dependency preservation (FD2 in LOTS1A, FD1 in TEACH). Dependency preservation may be sacrificed, the nonadditive join property may not (pp. 476, 488–490).
- Not every BCNF split is acceptable. Of the three TEACH decompositions, only the one whose common attribute (Instructor) determines the rest of one side passes the NJB test (p. 490).
- Being in BCNF does not mean redundancy-free. An all-key relation like EMP has no FDs and is in BCNF, but MVDs make it not 4NF (p. 493).
- Strategy 2 for 1NF (expanding the key) with two independent multivalued attributes creates an all-key relation with MVDs. Use separate relations instead, e.g. P1(Ss#, Car_lic#) and P2(Ss#, Phone#) (p. 481).
- In the transitive dependency definition, Z must be neither a candidate key nor a subset of any key. Going through a key is not a transitive dependency. Footnote 11 relaxes this in the primary-key-only section (p. 483).

## Self-check

1. Give the four informal design guidelines.
2. In Figure 14.8, why does A → B not hold, and can we conclude that B → C holds?
3. What is the difference between a superkey and a key, and what makes an attribute prime?
4. Why is EMP_PROJ not in 2NF, and what is its 2NF decomposition?
5. State the general 3NF definition and the BCNF definition. Which clause differs?
6. Why is LOTS not in 2NF even though its primary key Property_id# is a single attribute?
7. Which of the three TEACH decompositions is nonadditive, and why?
8. Why is EMP(Ename, Pname, Dname) in BCNF but not in 4NF?

<details><summary>Answers</summary>

1. (1) Make each relation easy to explain and do not mix entity/relationship types; (2) avoid insertion, deletion and modification anomalies; (3) avoid attributes that are frequently NULL; (4) join only on (primary key, foreign key) pairs so no spurious tuples arise (pp. 464–470).
2. Tuples 1 and 2 agree on A (a1) but differ on B (b1, b2), so the state refutes A → B. B → C may hold, since there is no violation in this state, but a state cannot prove an FD; only the semantics can (pp. 473–474).
3. A superkey S has no two tuples agreeing on S in any legal state. A key is a minimal superkey: removing any attribute breaks the superkey property. An attribute is prime if it belongs to some candidate key (pp. 476–477).
4. The key is {Ssn, Pnumber}, but Ssn → Ename (FD2) and Pnumber → {Pname, Plocation} (FD3) are partial dependencies of nonprime attributes on part of the key. The decomposition is EP1(Ssn, Pnumber, Hours), EP2(Ssn, Ename) and EP3(Pnumber, Pname, Plocation) (pp. 481–482).
5. 3NF: for every nontrivial X → A, (a) X is a superkey or (b) A is prime. BCNF: for every nontrivial X → A, X is a superkey. BCNF drops clause (b) (pp. 486, 488).
6. The general 2NF definition considers all candidate keys. {County_name, Lot#} is also a candidate key, and County_name → Tax_rate (FD3) makes the nonprime Tax_rate partially dependent on it (p. 486).
7. Decomposition 3: R1(Instructor, Course), R2(Instructor, Student). R1 ∩ R2 = Instructor, R1 − R2 = Course, and Instructor → Course holds, so the NJB test passes. FD1 is lost in all three decompositions (p. 490).
8. EMP is all-key with no FDs, so no FD violates BCNF. It has the nontrivial MVD Ename →→ Pname | Dname with Ename not a superkey, so it violates 4NF. Decompose it into EMP_PROJECTS(Ename, Pname) and EMP_DEPENDENTS(Ename, Dname) (pp. 491–494).

</details>
