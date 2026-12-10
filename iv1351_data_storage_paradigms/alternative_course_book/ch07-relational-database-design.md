# Chapter 7 — Relational Database Design

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Two: Database Design · pp. 303–360
> **IV1351 relevance:** **Core.** Lecture 4 (Normalization) and Quiz 2: functional dependencies, closure, BCNF, 3NF, decomposition algorithms.
> **Main course book:** Elmasri & Navathe [Ch 14](../course_book/ch14-functional-dependencies-and-normalization.md) (FDs, 1NF–BCNF, MVDs/4NF, JDs/5NF) and [Ch 15](../course_book/ch15-design-algorithms-and-further-dependencies.md) (inference rules, closures, minimal cover, lossless join and dependency preservation tests, 3NF synthesis and BCNF decomposition algorithms).

## At a glance

- The goal of relational design is a set of schemas that stores information **without unnecessary redundancy** yet lets it be **retrieved easily**. This is done by putting schemas in an appropriate **normal form**, which needs facts about the enterprise beyond the E-R diagram (p. 303).
- **Bad designs** repeat information (in_dep repeats a department's building and budget for every instructor) and cannot represent some facts (a department with no instructors). The cure is **decomposition**, which must be **lossless**: Π_R1(r) ⋈ Π_R2(r) = r. A lossy decomposition gives *more* tuples but *less* information (pp. 303–308).
- A **functional dependency** α → β holds if any two tuples that agree on α agree on β in every legal instance. K is a superkey iff K → R. The binary decomposition {R1, R2} is lossless if **R1 ∩ R2 → R1 or R1 ∩ R2 → R2** is in F+ (pp. 309–313).
- **BCNF**: every nontrivial α → β in F+ has α a superkey. **3NF** also allows α → β when every attribute of β − α lies in some candidate key. BCNF can force the loss of **dependency preservation** (the dept_advisor example). 3NF can always be reached losslessly *and* dependency-preserving, at the cost of some redundancy and nulls (pp. 313–319).
- **FD theory**: closure F+, **Armstrong's axioms** (reflexivity, augmentation, transitivity: sound and complete) plus union, decomposition and pseudotransitivity; the **attribute closure** α+ algorithm and its uses; **extraneous attributes** and the **canonical cover** Fc; restriction Fi and a polynomial **dependency-preservation** test (pp. 320–330).
- **Algorithms**: the BCNF decomposition algorithm (lossless, may not preserve dependencies, exponential in the worst case) and the **3NF synthesis algorithm** (one schema per FD of Fc plus a candidate key if needed; lossless and dependency preserving, polynomial). Applied to `class`, both give `course`, `classroom` and `section` (pp. 330–335).
- **Multivalued dependencies** α →→ β (tuple-generating) and **4NF** remove redundancy that BCNF misses, e.g. (ID, dept_name, street, city). Join dependencies lead to **PJNF** (5NF) and DKNF, rarely used. 2NF is historical only. **1NF** means atomic domains (pp. 336–343).
- **Design process**: normalization vs E-R design, the universal-relation approach, naming, **denormalization** vs materialized views, bad designs normalization does not catch (per-year tables, crosstabs), and **temporal data** with [start, end) valid-time intervals, temporal FDs, temporal keys and SQL:2011 / PostgreSQL support (pp. 343–352).

## Section by section

### Chapter introduction

- Many relational-design issues are the same as in Chapter 6's E-R design. The goal is schemas without unnecessary redundancy that still allow easy retrieval, achieved through normal forms (p. 303).
- To decide whether a schema is in a normal form, the designer needs information about the real-world enterprise. A good E-R diagram supplies some, but not all, of it (p. 303).
- The chapter's formal approach is based on **functional dependencies**, and normal forms are defined in terms of these and other data dependencies (p. 303).

### 7.1 Features of Good Relational Designs

- Section 6.7 generated schemas directly from an E-R design, so their quality depends on the E-R design. Figure 7.1 repeats the university schema: classroom, department, course, instructor, section, teaches, student, takes, advisor, time_slot, prereq (pp. 303–304).
- Suppose the designer had started with the natural join of instructor and department (pp. 303–304):

```text
in_dep (ID, name, salary, dept_name, building, budget)
```

- It saves joins in some queries, but the Figure 7.2 instance repeats department data once per instructor. Comp. Sci. (Taylor, 100000) appears in the tuples for Katz, Srinivasan and Brandt. All copies must agree on the budget, and a user might update one tuple but not all, creating **inconsistency** (pp. 304–305).
- A second problem: a new department cannot be represented until it has at least one instructor, because in_dep tuples need ID, name and salary. The only alternative is a tuple with nulls, and nulls can be troublesome (pp. 304–305).

**7.1.1 Decomposition**

- The only way to avoid the repetition in in_dep is to **decompose** it into two schemas (here instructor and department). In general a schema with repeated information may need decomposing into several smaller schemas (p. 305).
- Not all decompositions help. With one-attribute schemas no relationships could be expressed at all (p. 305).
- **Bad decomposition example**: `employee (ID, name, street, city, salary)` into `employee1 (ID, name)` and `employee2 (name, street, city, salary)`. Two employees named Kim, `(57766, Kim, Main, Perryridge, 75000)` and `(98776, Kim, North, Hampton, 67000)`, give four tuples when employee1 and employee2 are natural-joined; two of them wrongly mix the two Kims' data (Figure 7.3, pp. 305–306).
- "Although we have more tuples, we actually have less information": the design cannot tell which Kim lives where. Such decompositions are **lossy**; the others are **lossless**. From here on the book insists that all decompositions be lossless (pp. 306–307).

**7.1.2 Lossless Decomposition**

- R1 and R2 form a decomposition of R when R = R1 ∪ R2 (as attribute sets). It is **lossless** if, for all legal database instances, r equals (p. 307):

```sql
select *
from (select R1 from r)
     natural join
     (select R2 from r)
```

  In relational algebra: **Π_R1(r) ⋈ Π_R2(r) = r**. A decomposition is **lossy** if the join is a proper superset: **r ⊂ Π_R1(r) ⋈ Π_R2(r)** (p. 307).
- Footnote 1: the definition assumes no attribute on the left side of a functional dependency can be null (p. 307).
- The decomposed version cannot represent the *absence* of a connection between a name and an address or salary, "and absence of a connection is indeed information" (p. 308).

**7.1.3 Normalization Theory**

- **Normalization** (p. 308): decide whether a schema is in "good form" (a normal form, Section 7.3); if not, decompose it into smaller schemas each in an appropriate normal form. The decomposition must be lossless.
- The most common source of the needed real-world information is functional dependencies (Section 7.2) (p. 308).

### 7.2 Decomposition Using Functional Dependencies

- Real-world constraints expected in the university database (p. 308): students and instructors are uniquely identified by ID; each has only one name; each is (primarily) associated with one department (footnote 2: real universities have joint appointments and double majors, the schema models only the primary department); each department has one budget and one building.
- A **legal instance** of a relation satisfies all such constraints; a legal database instance is one where every relation instance is legal (p. 309).

**7.2.1 Notational Conventions** (p. 309)

- Greek letters (α) denote sets of attributes, which may or may not be a schema. Uppercase Roman letters denote relation schemas. r(R) means relation r with schema R, and refers to both.
- K denotes a superkey, always relative to a schema ("K is a superkey for R").
- Relations have lowercase names: realistic in examples (instructor), single letters in algorithms (r). The value at a given time is an **instance**.
- Attribute names are assumed to have only one meaning in the database schema.

**7.2.2 Keys and Functional Dependencies**

- **Superkey** restated: K ⊆ R is a superkey of r(R) if, in any legal instance, for all tuples t1 ≠ t2, t1[K] ≠ t2[K] (pp. 309–310).
- **Functional dependency**, for α ⊆ R, β ⊆ R (p. 310):
  - an *instance* **satisfies** α → β if for all pairs t1, t2 with t1[α] = t2[α], also t1[β] = t2[β];
  - α → β **holds on** schema r(R) if every legal instance satisfies it.
- K is a superkey for r(R) iff **K → R** holds (p. 310).
- FDs express constraints superkeys cannot: in in_dep, **dept_name → budget** holds. That (ID, dept_name) is a superkey of in_dep is written `ID, dept_name → name, salary, building, budget` (p. 310).
- Two uses of FDs: (1) to **test** instances against a set F; (2) to **specify constraints** on the set of legal relations, i.e. "F holds on r(R)" (p. 310).
- Footnote 3: = is ordinary equality, not SQL three-valued logic; no nulls are assumed. Footnote 4: relations are assumed to be sets; an SQL primary key also forbids duplicate tuples and nulls in K (p. 310).
- **Figure 7.4 instance** (p. 311): A → C is satisfied (both a1 tuples have c1, both a2 tuples have c2). C → A is not: (a2, b3, c2, d3) and (a3, b3, c2, d4) agree on C but differ on A.
- **Trivial FDs** are satisfied by all relations, e.g. A → A and AB → A. In general **α → β is trivial if β ⊆ α** (p. 311).
- An instance can satisfy FDs that are not required to hold. The Figure 7.5 classroom instance satisfies room_number → capacity, but two buildings may have rooms with the same number and different capacity, so that FD is not included. **building, room_number → capacity** is expected to hold (pp. 311–312).
- Because attribute names have one meaning, if α → β holds as a database constraint, it holds on every schema R with α ⊆ R and β ⊆ R (p. 312).
- From A → B and B → C on r(A, B, C) one can infer A → C. **F+** (the closure of F) is the set of all FDs that can be inferred from F; it contains F (p. 312).

**7.2.3 Lossless Decomposition and Functional Dependencies**

- R1, R2 form a **lossless decomposition** of R if at least one of these is in F+ (p. 312):
  - **R1 ∩ R2 → R1**
  - **R1 ∩ R2 → R2**

  That is, R1 ∩ R2 is a superkey for R1 or R2. Attribute closure tests this efficiently.
- in_dep into instructor (ID, name, dept_name, salary) and department (dept_name, building, budget): the intersection is dept_name, and dept_name → dept_name, building, budget, so the rule is satisfied (p. 312).
- For decomposition into many schemas at once the test is more complicated (Further Reading). The binary test is always **sufficient**, but it is **necessary only if all constraints are FDs**; multivalued dependencies (Section 7.6.1) can guarantee losslessness without any FD (p. 313).
- If R1 ∩ R2 → R1, the decomposed schema needs two SQL constraints (p. 313): **R1 ∩ R2 is the primary key of r1** (enforces the FD), and **R1 ∩ R2 is a foreign key from r2 referencing r1** (every r2 tuple has a match, otherwise it would vanish from the join). Footnote 5: the R1 ∩ R2 → R2 case is symmetrical. If r1 or r2 is decomposed further with R1 ∩ R2 kept in one relation, that relation inherits the constraint.

### 7.3 Normal Forms

- The section covers the two most common normal forms (p. 313).

**7.3.1 Boyce–Codd Normal Form**

- BCNF eliminates all redundancy that can be discovered from FDs, though other kinds may remain (Section 7.6) (p. 313).
- **7.3.1.1 Definition.** R is in BCNF with respect to F if, for all α → β in **F+** with α ⊆ R and β ⊆ R, at least one holds (pp. 313–314):
  - α → β is trivial (β ⊆ α);
  - α is a superkey for R.

  A design is in BCNF if every schema in it is (p. 314).
- in_dep is **not** in BCNF: dept_name → budget holds and dept_name is not a superkey (p. 314).
- instructor is in BCNF: all nontrivial FDs, like ID → name, dept_name, salary, have ID on the left, and ID is a superkey (the primary key). department is in BCNF via dept_name → building, budget (p. 314).
- **General decomposition rule**: if R is not in BCNF there is a nontrivial α → β with α not a superkey. Replace R by **(α ∪ β)** and **(R − (β − α))** (p. 314). For in_dep, α = dept_name, β = {building, budget}, giving (dept_name, building, budget) and (ID, name, dept_name, salary). Here β − α = β; the rule is stated with β − α to handle attributes on both sides of the arrow (Section 7.5.1) (pp. 314–315).
- A resulting schema may still not be in BCNF; decomposition continues until all are (p. 315).

**7.3.1.2 BCNF and Dependency Preservation**

- Constraints (keys, FDs, checks, assertions, triggers) are costly to test on every update. An FD that can be tested on **one relation** is cheap. BCNF decomposition can prevent efficient testing of some FDs (p. 315).
- Modified university: an instructor is in a single department; a student may have several advisors but at most one per department (footnote 6: double majors). The advisor relationship becomes the ternary **dept_advisor** among instructor, student and department, many-to-one from {student, instructor} to department (Figure 7.6) (p. 315).
- Schema `dept_advisor (s_ID, i_ID, dept_name)`. With the extra constraint "an instructor can act as advisor for only a single department" (p. 316):

```text
i_ID → dept_name
s_ID, dept_name → i_ID
```

- dept_name repeats for every advising pair of an instructor. dept_advisor is not in BCNF since i_ID is not a superkey. BCNF decomposition gives **(s_ID, i_ID)** and **(i_ID, dept_name)**, both in BCNF; any two-attribute schema is in BCNF (p. 316).
- No schema contains all of s_ID, dept_name, i_ID, so **s_ID, dept_name → i_ID** can only be checked by a join. The design is **not dependency preserving** (formal definition in 7.4.4). The text writes "ID → dept name" as the only enforceable FD, meaning i_ID → dept_name (p. 316).
- Footnote 7: a dependency not contained in any schema may still be enforced implicitly through other dependencies (Section 7.4.4). Footnote 8: 2NF is skipped because it is of historical significance only; 1NF concerns domains, not decomposition (Section 7.8) (p. 316).

**7.3.2 Third Normal Form**

- A **candidate key** is a minimal superkey: no proper subset is a superkey (p. 317).
- R is in **3NF** with respect to F if for all α → β in F+ (α, β ⊆ R) at least one holds (p. 317):
  - α → β is trivial;
  - α is a superkey for R;
  - **each attribute A in β − α is contained in a candidate key for R.**
- The third condition does not require one candidate key to contain all of β − α; each attribute may be in a different candidate key. It is "a minimal relaxation" of BCNF that ensures every schema has a dependency-preserving decomposition into 3NF (p. 317).
- Every BCNF schema is in 3NF, so BCNF is more restrictive. An FD satisfying only the third alternative is allowed in 3NF but not in BCNF. Footnote 9: these are transitive dependencies; the original 3NF definition used transitive dependencies, the book's is equivalent and easier (p. 317).
- dept_advisor: for i_ID → dept_name, β − α = dept_name. Since s_ID, dept_name → i_ID holds, {s_ID, dept_name} is a candidate key containing dept_name, so **dept_advisor is in 3NF** (pp. 317–318).

**7.3.3 Comparison of BCNF and 3NF**

- 3NF advantage: a 3NF design is always obtainable **without sacrificing losslessness or dependency preservation**. Disadvantages: nulls may be needed for some meaningful relationships, and information may repeat (p. 318).
- Design goals with FDs: **1. BCNF, 2. Losslessness, 3. Dependency preservation.** Not all three are always possible, so one may have to choose between BCNF and dependency preservation with 3NF (p. 318).
- SQL can declare FDs only as superkeys (primary key, unique). Assertions could enforce general FDs, but no system supports the complex assertions needed and they would be expensive. So even with a dependency-preserving decomposition, standard SQL efficiently tests only FDs whose left side is a key (p. 318).
- A non-preserved FD could be checked on a **materialized view** of the join, if the system supports primary-key or unique constraints on materialized views. Cost: space and time. Gain: the database, not the programmer, keeps the redundant data consistent. Most systems limit or lack such constraints, and the view must be updated and checked **in the same transaction**, otherwise a violation could be detected after commit (pp. 318–319).
- Conclusion: even without a dependency-preserving BCNF decomposition, **it is still preferable to opt for BCNF**, since checking non-key FDs is difficult in SQL (p. 319).

**7.3.4 Higher Normal Forms**

- Instructor with multivalued child_name and phone_number (landlines shared by several people). E-R rules give (ID, child_name) and (ID, phone_number). Combining them into (ID, child_name, phone_number) is in BCNF because no nontrivial FDs hold, yet it is a bad idea (p. 319).
- Instructor 99999 with children David and William and phones 512-555-1234 and 512-555-4321 needs four tuples. Storing only the first and last would wrongly pair David with 512-555-1234 and William with 512-555-4321 (p. 319).
- FD-based normal forms cannot handle this; other dependencies and normal forms follow in Sections 7.6–7.7 (p. 319).

### 7.4 Functional-Dependency Theory

- Systematic reasoning about FDs is needed to test schemas for BCNF or 3NF (p. 320).

**7.4.1 Closure of a Set of Functional Dependencies**

- Testing normal forms needs **all** FDs that hold, not only the given ones. f is **logically implied** by F if every instance of r(R) satisfying F also satisfies f (p. 320).
- Running example: r(A, B, C, G, H, I) with F = {A → B, A → C, CG → H, CG → I, B → H}. **A → H** is implied: t1[A] = t2[A] gives t1[B] = t2[B] (A → B), which gives t1[H] = t2[H] (B → H) (pp. 320–321).
- **F+** is the set of all FDs logically implied by F. Computing it from the definition is lengthy for large F (p. 321).
- **Armstrong's axioms** (α, β, γ attribute sets; αβ means α ∪ β) (p. 321):
  - **Reflexivity**: if β ⊆ α then α → β.
  - **Augmentation**: if α → β then γα → γβ.
  - **Transitivity**: if α → β and β → γ then α → γ.
- They are **sound** (no incorrect FDs) and **complete** (they generate all of F+) (p. 321).
- Additional rules, provable from the axioms (p. 321):
  - **Union**: α → β and α → γ imply α → βγ.
  - **Decomposition**: α → βγ implies α → β and α → γ.
  - **Pseudotransitivity**: α → β and γβ → δ imply αγ → δ.
- Members of F+ for the running example (pp. 321–322): **A → H** (transitivity on A → B, B → H); **CG → HI** (union); **AG → I** (pseudotransitivity from A → C and CG → I, or augment A → C to AG → CG then transitivity with CG → I).
- **Figure 7.7** computes F+ by reflexivity, then repeatedly augmentation and transitivity until nothing changes. With n attributes there are 2^n × 2^n = 2^(2n) possible FDs, and each iteration but the last adds one, so it terminates, though it may be very lengthy (p. 322).

**7.4.2 Closure of Attribute Sets**

- B is **functionally determined** by α if α → B. Computing F+ to find these is expensive (p. 322).
- **α+**, the closure of α under F, is the set of all attributes functionally determined by α. **Figure 7.8** computes it (p. 323).
- (AG)+ trace: result = AG; A → B adds B; A → C gives ABCG; CG → H gives ABCGH; CG → I gives ABCGHI. The second pass adds nothing (p. 323).
- Correctness: α → α by reflexivity; each added γ is implied via reflexivity, transitivity and union, so everything returned is in α+. Conversely every A ∈ α+ is eventually added (pp. 323–324).
- Worst case quadratic in the size of F; a linear-time algorithm is in Practice Exercise 7.8 (p. 324).
- **Uses of attribute closure** (p. 324):
  - **superkey test**: α is a superkey iff α+ contains all attributes of R;
  - **FD test**: α → β is in F+ iff **β ⊆ α+**;
  - **computing F+**: for each γ ⊆ R, find γ+, and output γ → S for each S ⊆ γ+.

**7.4.3 Canonical Cover**

- Every update must not violate any FD in F, else it is rolled back. Testing a **simplified set with the same closure** is equivalent and cheaper (p. 324).
- An attribute of an FD is **extraneous** if it can be removed without changing the closure of the set (p. 324).
- Left side: removing B from AB → C gives the possibly *stronger* A → C. With F = {AB → C, A → D, D → C}, A → C is implied, so B is extraneous (pp. 324–325).
- Right side: removing C from AB → CD gives the possibly *weaker* AB → D. With F = {AB → CD, A → C}, AB → C is still inferable, so C is extraneous (p. 325).
- **Formal definition**, for α → β in F (p. 325):
  - A is extraneous in **α** if A ∈ α and F logically implies (F − {α → β}) ∪ {(α − A) → β};
  - A is extraneous in **β** if A ∈ β and (F − {α → β}) ∪ {α → (β − A)} logically implies F.

  The reverse implications always hold, so mind the direction (p. 325).
- **Efficient tests** (p. 325):
  - A ∈ β: let F′ = (F − {α → β}) ∪ {α → (β − A)}; compute α+ under **F′**; A is extraneous if α+ includes A.
  - A ∈ α: let γ = α − {A}; compute γ+ under **F**; A is extraneous if γ+ includes all of β.
- Example: F has AB → CD, A → E, E → C. For C in AB → CD, compute AB+ under F′ = {AB → D, A → E, E → C}: ABCDE, which includes CD, so C is extraneous (p. 325).
- **Canonical cover** Fc for F: F implies all of Fc and Fc implies all of F, and (p. 326):
  - no FD in Fc contains an extraneous attribute;
  - each left side is unique (no α1 → β1, α2 → β2 with α1 = α2).
- **Figure 7.9** (p. 326): repeat {merge same-left-side FDs with the union rule; find an FD with an extraneous attribute; delete it} until Fc does not change. The extraneous test uses the **current Fc, not F**. An FD whose right side becomes empty is deleted.
- Several canonical covers may exist; any one is acceptable. Fc has the same closure as F and is cheaper to test (p. 326).
- **Worked example** on (A, B, C) with F = {A → BC, B → C, A → B, AB → C} (pp. 326–327): merge A → BC and A → B into A → BC; A is extraneous in AB → C because B → C is already present; C is extraneous in A → BC since A → B and B → C imply it. **Fc = {A → B, B → C}.**
- A canonical cover contains no extraneous *whole* FD, because its right-side attributes would then be extraneous (p. 327).
- **Non-uniqueness**: F = {A → BC, B → AC, C → AB}. Both B and C are extraneous in A → BC, but deleting both is incorrect; the algorithm deletes one (pp. 327–328):
  - delete C → F′ = {A → B, B → AC, C → AB}; B is no longer extraneous in A → B; A and B are extraneous in C → AB, giving **{A → B, B → C, C → A}** or **{A → B, B → AC, C → B}**;
  - delete B → symmetric: **{A → C, C → B, B → A}** or **{A → C, B → C, C → AB}**.

  The book leaves finding one more as an exercise (p. 328).

**7.4.4 Dependency Preservation**

- For a decomposition R1, …, Rn of R, the **restriction** Fi of F to Ri is the set of all FDs in **F+** that include only attributes of Ri; each can be tested on one relation (p. 328).
- The restriction uses F+, not F. With F = {A → B, B → C} and decomposition into AC and AB, the restriction to AC includes A → C (p. 328).
- Let F′ = F1 ∪ F2 ∪ ⋯ ∪ Fn. In general F′ ≠ F, but if **F′+ = F+** the decomposition is **dependency preserving**: verifying F′ verifies F (p. 329).
- **Figure 7.10** tests this directly but needs F+, which is expensive (pp. 328–329).
- Alternative 1 (sufficient only): if each FD in F can be tested on one relation, the decomposition is preserving. If this fails, the general test is still needed (p. 329).
- Alternative 2 (polynomial, avoids F+), applied to each α → β in F (p. 329):

```text
result = α
repeat
    for each Ri in the decomposition
        t = (result ∩ Ri)+ ∩ Ri
        result = result ∪ t
until (result does not change)
```

  The closure is under F. α → β is preserved iff result contains β; the decomposition is preserving iff every FD in F is preserved (p. 329).
- Intuition: it computes α's closure under F′ without building F′. For γ ⊆ Ri, γ → γ+ ∩ Ri is in Fi, and conversely any γ → δ in Fi has δ ⊆ γ+ ∩ Ri (pp. 329–330).

### 7.5 Algorithms for Decomposition Using Functional Dependencies

- Real schemas are large, so algorithms are needed to generate BCNF and 3NF designs (p. 330).

**7.5.1 BCNF Decomposition**

- **7.5.1.1 Testing for BCNF** (p. 330):
  - a nontrivial α → β violates BCNF unless α+ includes all attributes of R;
  - for a schema R itself, it suffices to check the FDs in **F**, not all of F+.
- That shortcut **fails for schemas in a decomposition**. (A, B, C, D, E) with F = {A → B, BC → D} decomposed into (A, B) and (A, C, D, E): no FD of F uses only A, C, D, E, but **AC → D** is in F+ (pseudotransitivity), so (A, C, D, E) is not in BCNF (p. 331).
- **Alternative test for Ri in a decomposition**: for every subset α of Ri, α+ (under F) must include **no attribute of Ri − α, or all of Ri**. If some α violates this, **α → (α+ − α) ∩ Ri** is in F+ and shows the violation (p. 331).
- **7.5.1.2 BCNF Decomposition Algorithm** (Figure 7.11, p. 331): while some Ri in result is not in BCNF, pick a nontrivial α → β on Ri with α+ not containing Ri and **α ∩ β = ∅**, and replace Ri by **(Ri − β)** and **(α, β)**.
- **Lossless**: (Ri − β) ∩ (α, β) = α and α → β holds. Without α ∩ β = ∅ the attributes of α ∩ β would be missing from Ri − β and α → β would no longer hold (p. 332).
- in_dep's decomposition follows from the algorithm with dept_name → building, budget (p. 332).
- Complexity: exponential in the size of the schema, because the BCNF check can be exponential. A polynomial algorithm exists but may **"overnormalize"** (p. 332).
- **The class example** (pp. 332–333):

```text
class (course_id, title, dept_name, credits, sec_id, semester, year,
       building, room_number, capacity, time_slot_id)

course_id → title, dept_name, credits
building, room_number → capacity
course_id, sec_id, semester, year → building, room_number, time_slot_id

candidate key: {course_id, sec_id, semester, year}
```

  - course_id → title, dept_name, credits violates BCNF → course (course_id, title, dept_name, credits) and class-1 (course_id, sec_id, semester, year, building, room_number, capacity, time_slot_id). course is in BCNF.
  - building, room_number → capacity violates BCNF on class-1 → classroom (building, room_number, capacity) and section (course_id, sec_id, semester, year, building, room_number, time_slot_id).
  - Result: course, classroom, section, all in BCNF, lossless and dependency preserving, matching the schemas used throughout the book.

**7.5.2 3NF Decomposition**

- **Figure 7.12** gives a dependency-preserving, lossless decomposition into 3NF using a canonical cover Fc (p. 334):
  1. for each α → β in Fc, create Ri = αβ;
  2. if no Rj contains a candidate key for R, add one Ri = any candidate key;
  3. optionally delete any Rj contained in another Rk.
- dept_advisor (s_ID, i_ID, dept_name) with f1: i_ID → dept_name and f2: s_ID, dept_name → i_ID. No extraneous attributes, so Fc = {f1, f2}. R1 = (i_ID, dept_name), R2 = (s_ID, dept_name, i_ID). R2 contains a candidate key, so nothing is added. R1 is contained in R2 and is deleted; dependencies testable on R1 are testable on R2 and the decomposition stays lossless (pp. 333–334).
- On class, the listed FDs already form a canonical cover, so the 3NF algorithm also yields course, classroom and section (p. 334).
- The 3NF result is sometimes in BCNF too, suggesting a method: run 3NF first, BCNF-decompose any non-BCNF schema, and **revert to the 3NF design** if the result is not dependency preserving (p. 334).

**7.5.3 Correctness of the 3NF Algorithm**

- Dependency preservation: one schema per FD in Fc. Losslessness: some schema contains a candidate key (Practice Exercise 7.16 hints at the proof) (pp. 334–335).
- Also called the **3NF synthesis algorithm**: it adds schemas one at a time rather than decomposing repeatedly. The result is not unique (several canonical covers). It may decompose a schema that is already in 3NF, but the result is still 3NF (p. 335).
- Proof sketch: it suffices to check FDs γ → B with a single attribute on the right. Let α → β generate Ri (p. 335):
  - B in both α and β: impossible, B would be extraneous in β.
  - B in β, not α: if γ is a superkey, fine. If not, γ → B can be derived without α → β, and α → (β − {B}) with γ → B gives α → B, making B extraneous in α → β, a contradiction. So γ must be a superkey.
  - B in α, not β: α is a candidate key, so the third 3NF condition holds.
- The synthesis algorithm runs in polynomial time, although **testing whether a schema is in 3NF is NP-hard** (p. 335).

### 7.6 Decomposition Using Multivalued Dependencies

- Variation: an instructor may be in several departments, and `inst (ID, dept_name, name, street, city)`. It is not in BCNF because of ID → name, street, city with ID not a key (p. 336).
- With several addresses per instructor (winter and summer home), ID → street, city is dropped but ID → name kept. BCNF decomposition gives r1 (ID, name) and **r2 (ID, dept_name, street, city)**, both BCNF since neither ID → dept_name nor dept_name → ID holds (p. 336).
- r2 still repeats each address for every department. Splitting it into r21 (dept_name, ID) and r22 (ID, street, city) helps, but no constraint so far demands it. The new constraint is the **multivalued dependency**, and the normal form is **4NF**, stricter than BCNF (p. 336).

**7.6.1 Multivalued Dependencies**

- FDs rule tuples out (**equality-generating** dependencies). MVDs require certain tuples to be present (**tuple-generating** dependencies) (p. 337).
- **Definition**: α →→ β holds on R if in any legal instance, for all t1, t2 with t1[α] = t2[α], there exist t3, t4 with (p. 337):

```text
t1[α] = t2[α] = t3[α] = t4[α]
t3[β] = t1[β]        t3[R − β] = t2[R − β]
t4[β] = t2[β]        t4[R − β] = t1[R − β]
```

- Intuitively, the relationship between α and β is **independent** of the relationship between α and R − β (Figure 7.13) (p. 337).
- α →→ β is **trivial** if **β ⊆ α or β ∪ α = R**; then t1 and t2 serve as t3 and t4 (p. 337).
- Figure 7.14 (r2 instance): 22222 Physics North Rye, 22222 Physics Main Manchester, 12121 Finance Lake Horseneck. Figure 7.15 is illegal: 22222 Physics North Rye and 22222 Math Main Manchester; adding (Physics, 22222, Main, Manchester) and (Math, 22222, North, Rye) makes it legal (pp. 337–338).
- So **ID →→ street, city** should hold; ID →→ dept_name is equivalent (p. 338).
- Two uses (test relations, specify constraints), as with FDs. A relation violating an MVD can be fixed by **adding** tuples (p. 338).
- D+ is the closure of a set D of FDs and MVDs. Rules for α, β ⊆ R (p. 339): **if α → β then α →→ β** (every FD is an MVD); **if α →→ β then α →→ R − α − β** (complementation). A full inference system is in Section 28.1.1.

**7.6.2 Fourth Normal Form**

- R is in **4NF** with respect to D if for all α →→ β in D+ (α, β ⊆ R) at least one holds: α →→ β is trivial, or α is a superkey for R. A design is in 4NF if every schema is (p. 339).
- **Every 4NF schema is in BCNF**: a BCNF-violating α → β implies α →→ β with α not a superkey (p. 339).
- **Restriction of D to Ri**, Di (pp. 339–340): all FDs in D+ with only attributes of Ri, and all MVDs **α →→ β ∩ Ri** with α ⊆ Ri and α →→ β in D+.

**7.6.3 4NF Decomposition**

- **Figure 7.16** is the BCNF algorithm with MVDs and Di: replace Ri by (Ri − β) and (α, β) for a nontrivial α →→ β on Ri with α → Ri not in Di and α ∩ β = ∅ (p. 340).
- On (ID, dept_name, street, city): ID →→ dept_name is nontrivial and ID is not a superkey, giving **(ID, dept_name)** and **(ID, street, city)**, which are in 4NF (p. 340).
- **Lossless with MVDs**: {R1, R2} is lossless **if and only if** R1 ∩ R2 →→ R1 or R1 ∩ R2 →→ R2 is in D+. This generalizes the FD condition of 7.2.3 (p. 341).
- Dependency preservation with MVDs is more complicated (Section 28.1.2). **Embedded MVDs** hold only on a proper subset of a schema and cannot be expressed on it; they are rare (p. 341).

### 7.7 More Normal Forms

- 4NF is not the "ultimate" normal form. **Join dependencies** generalize MVDs and lead to **project-join normal form (PJNF)**, called **fifth normal form** in some books. Even more general constraints lead to **domain-key normal form (DKNF)** (p. 341).
- They are hard to reason with and have no sound and complete inference rules, so PJNF and DKNF are used rarely (Chapter 28) (p. 341).
- **2NF** is omitted as "of historical interest only" (Practice Exercise 7.19). 1NF deals with a different issue (pp. 341–342).

### 7.8 Atomic Domains and First Normal Form

- E-R allows multivalued attributes (phone_number) and composite attributes (address). Tables from E-R flatten these: each component becomes an attribute, and each multivalued item a tuple (p. 342).
- A domain is **atomic** if its elements are indivisible units. R is in **first normal form (1NF)** if all its attribute domains are atomic (p. 342).
- Non-atomic: a children attribute whose values are sets of names; composite address. Integers are atomic, sets of integers are not. What matters is **how the domain is used**: integers treated as lists of digits would be non-atomic (p. 342).
- Identification numbers like "CS001" and "EE1127" (two letters for department plus four digits) are non-atomic if split. That needs extra code, puts information in programs instead of the database, and forces key changes when an employee changes departments (p. 342).
- Course IDs like "CS-101" are non-atomic to humans, but the database treats them as atomic as long as it does not parse them. course stores dept_name separately, so the university schema is in 1NF (p. 343).
- Set-valued attributes cause redundancy: storing section sets with instructors *and* instructor sets with sections means updating two places; keeping one set complicates some queries (p. 343).
- Composite and set-valued attributes can be useful, and modern systems support non-atomic values (Chapter 29), but the chapter restricts itself to 1NF (p. 343).

### 7.9 Database-Design Process

- The schema r(R) to be normalized could come from (pp. 343–344): (1) E-R-to-relational conversion; (2) a single schema with all attributes, broken up by normalization; (3) an ad hoc design tested against a normal form.
- The section covers these, plus denormalization and bad designs normalization does not detect (p. 344).

**7.9.1 E-R Model and Normalization**

- A careful E-R design should need little normalization, but FDs can exist inside an entity set, e.g. instructor with dept_name and dept_address and dept_name → dept_address. That usually signals poor E-R design: a department entity set was missing (p. 344).
- Relationship sets with more than two entity sets can give schemas not in a desirable normal form, but most are binary (p. 344).
- FDs help detect poor E-R design; normalization can be done formally during data modeling or on the generated schemas (p. 344).
- E-R design tends to produce **4NF** designs. Nontrivial MVDs not implied by FDs usually come from a **many-to-many relationship set** or a **multivalued attribute**, and both already get their own schemas (p. 344).
- The **universal-relation approach** assumes one schema containing all attributes of interest, defining how users and applications interact with the database (p. 345).

**7.9.2 Naming of Attributes and Relationships** (pp. 345–346)

- **Unique-role assumption**: each attribute name has a unique meaning. Using `number` for both phone number and room number would make the join of instructor and classroom meaningless.
- Attributes with the same meaning should share a name (`name` in instructor and student), which helps a later generalization into person.
- Convention: list primary-key attributes first, which makes `select *` output easier to read.
- Relationship sets are often named by concatenation (inst_sec, student_sec), but not always (employee_employee for works-for would be odd). Singular or plural entity names are both fine if used consistently.

**7.9.3 Denormalization for Performance**

- Designers sometimes keep redundant, non-normalized schemas for specific applications, paying with code and execution time to keep copies consistent (p. 346).
- Example: always displaying prerequisites with course needs a join of course and prereq. Storing one relation with both repeats course data for every prerequisite, which the application must keep updated. Turning a normalized schema into a non-normalized one is **denormalization** (p. 346).
- Better: keep the normalized schema and store the join as a **materialized view**. Overheads are similar, but the database system, not the programmer, keeps it up to date (p. 346).

**7.9.4 Other Design Issues**

- `total_inst (dept_name, year, size)` with dept_name, year → size is in BCNF (p. 346).
- Alternative 1: total_inst_2017, total_inst_2018, total_inst_2019, each on (dept_name, size) and in BCNF. Bad: a new relation and new queries every year, and queries over many relations (pp. 346–347).
- Alternative 2: `dept_year (dept_name, total_inst_2017, total_inst_2018, total_inst_2019)`, also BCNF. Bad for the same reasons: schema changes and new queries every year (p. 347).
- One column per attribute value is a **crosstab**: fine for display, spreadsheets and reports, not for database design. SQL can convert to crosstabs for display (Section 11.3.1) (p. 347).

### 7.10 Modeling Temporal Data

- Keeping all former instructor addresses allows queries like "Find all instructors who lived in Princeton in 1981." Each address has a start and end date; the end can be null or a far-future value like 9999-12-31 for "still valid" (p. 347).
- **Temporal data** have an associated time interval during which they are valid. Footnote 10: other models distinguish valid time from transaction time; the book ignores this (p. 347).
- In E-R this needs multivalued composite attributes (address + interval), valid times on entities (student enrolment to graduation) and on relationships (when a prereq was introduced). Extended E-R notations exist but there is no accepted standard (pp. 347–348).
- Practical approach: design ignoring time, then decide which relations need temporal tracking and add **start** and **end** attributes, e.g. `course (course_id, title, dept_name, credits, start, end)` (Figure 7.17) (p. 348).
- SQL:2011 intervals are **[start, end)**: closed on the left, open on the right, so one tuple can start when another ends without overlapping. 9999-12-31 is the highest SQL date (p. 348).
- Updating CS-201's title to "Intro. to Scala" on 2020-01-01: set the Python tuple's end to 2020-01-01 and insert (CS-201, Intro. to Scala, Comp. Sci., 4, 2020-01-01, 9999-12-31) (p. 348).
- course_id → title, dept_name, credits no longer holds. Instead: "A course course_id has only one title and dept_name value at any given time t" (p. 348).
- A **snapshot** is the data's value at one point in time. A **temporal functional dependency** α →τ β holds on r(R) if all snapshots of all legal instances satisfy α → β (p. 349).
- **Temporal primary key**: adding start and end to the key is wrong, because overlapping intervals would slip through. Correct: if t1.A = t2.A, their valid time intervals must not overlap (p. 349).
- **Temporal foreign key** from r.A to s.B: for each t in r with interval (l, u), there is a set st of one or more s tuples with si.B = t.A whose intervals together contain (l, u). One exact or containing tuple is not required (p. 349).
- A transcript should show the course title at the time it was taken: map takes' year and semester to a representative date (semester start) and find the course tuple valid at it, or give takes an interval and match overlapping course tuples (p. 349).
- A **history relation** (course_history with a timestamp) is an alternative, but cannot associate a takes record with the right title (pp. 349–350).
- SQL:2011 syntax (p. 350): `period for validtime (start, end)` and `primary key (course_id, validtime without overlaps)`. Temporal foreign keys are also defined. Temporal primary keys are supported by IBM DB2, Teradata and possibly a few others; no system is known to enforce temporal foreign keys (Teradata accepts but, as of 2018, does not enforce them).
- PostgreSQL workaround: a `validtime` attribute of type `tsrange`, the `&&` overlap operator, and `exclude (course_id with =, validtime with &&)` (p. 350).
- Temporal algebra: selection and projection keep each tuple's interval; a **temporal join** gives each result tuple the **intersection** of its inputs' intervals and drops it if empty. No database supports temporal joins natively, but SQL can express them. Interval predicates (overlaps, contains, before, after) and intersection/difference are supported by several systems (pp. 350–351).

### 7.11 Summary

- Pitfalls: repeated information and inability to represent some information. FDs define BCNF and 3NF. Dependency preservation means all FDs can be checked one relation at a time, without joins (p. 351).
- A canonical cover is an equivalent set minimized to remove extraneous attributes. BCNF decomposition is lossless but some schemas have no dependency-preserving BCNF decomposition. 3NF synthesis from a canonical cover is lossless and dependency preserving, with some acceptable redundancy (p. 351).
- MVDs and 4NF capture constraints FDs cannot; PJNF and DKNF are rarely used; 2NF has no benefit over 3NF; 1NF means atomic domains (p. 351).
- Temporal databases model the world across time and need temporal FDs and joins on overlapping intervals. Some bad designs are lossless, dependency preserving and normalized. Rigorous design is possible because the relational model rests on a firm mathematical foundation (pp. 351–352).

## Key terms

| Term | Meaning |
|---|---|
| Lossless decomposition | R = R1 ∪ R2 and, for every legal r, Π_R1(r) ⋈ Π_R2(r) = r (p. 307) |
| Lossy decomposition | The join of the projections is a proper superset of r: r ⊂ Π_R1(r) ⋈ Π_R2(r) (p. 307) |
| Normalization | Test whether schemas are in a normal form; if not, decompose losslessly into schemas that are (p. 308) |
| Legal instance | A relation instance satisfying all real-world constraints (p. 309) |
| Superkey K | No two distinct tuples of any legal instance agree on K; equivalently K → R (pp. 309–310) |
| Candidate key | A minimal superkey: no proper subset is a superkey (p. 317) |
| Functional dependency α → β | Any two tuples with t1[α] = t2[α] also have t1[β] = t2[β]; "holds" if every legal instance satisfies it (p. 310) |
| Trivial FD | α → β with β ⊆ α; satisfied by all relations (p. 311) |
| Logically implied | f is implied by F if every instance satisfying F satisfies f (p. 320) |
| Closure F+ | The set of all FDs logically implied by F (pp. 312, 321) |
| Armstrong's axioms | Reflexivity, augmentation, transitivity; sound and complete (p. 321) |
| Attribute closure α+ | All attributes functionally determined by α under F (p. 323) |
| Extraneous attribute | An attribute removable from an FD without changing the closure of the set (pp. 324–325) |
| Canonical cover Fc | Equivalent to F, no extraneous attributes, every left side unique (p. 326) |
| Restriction Fi | All FDs in F+ that include only attributes of Ri (p. 328) |
| Dependency-preserving decomposition | (F1 ∪ ⋯ ∪ Fn)+ = F+ (p. 329) |
| BCNF | For every α → β in F+: trivial, or α is a superkey for R (pp. 313–314) |
| 3NF | For every α → β in F+: trivial, α a superkey, or each attribute of β − α is in some candidate key (p. 317) |
| Transitive dependency | The kind of FD 3NF allows and BCNF forbids; basis of the original 3NF definition (p. 317, fn. 9) |
| 3NF synthesis algorithm | Builds one schema per FD of Fc plus a candidate-key schema if needed (pp. 334–335) |
| Overnormalize | Decompose a relation unnecessarily, as the polynomial BCNF algorithm may (p. 332) |
| Equality-generating dependency | Another name for an FD: rules out tuples (p. 337) |
| Tuple-generating dependency | Another name for an MVD: requires tuples to exist (p. 337) |
| Multivalued dependency α →→ β | For t1[α] = t2[α] there exist t3, t4 swapping the β and R − β parts (p. 337) |
| Trivial MVD | β ⊆ α or β ∪ α = R (p. 337) |
| D+ | All FDs and MVDs logically implied by a set D (p. 338) |
| 4NF | For every α →→ β in D+: trivial, or α is a superkey for R (p. 339) |
| Embedded MVD | An MVD that holds only on a proper subset of a schema (p. 341) |
| Join dependency / PJNF | Generalization of MVDs and the project-join normal form (fifth normal form in some books) (p. 341) |
| DKNF | Domain-key normal form, based on even more general constraints (p. 341) |
| Atomic domain | Elements considered indivisible units (p. 342) |
| 1NF | All attribute domains of R are atomic (p. 342) |
| Universal-relation approach | Start from one schema containing all attributes of interest (p. 345) |
| Unique-role assumption | Each attribute name has a unique meaning in the database (p. 345) |
| Denormalization | Making a normalized schema non-normalized to tune time-critical operations (p. 346) |
| Crosstab | One column per value of an attribute, e.g. dept_year (p. 347) |
| Temporal data | Data with an associated valid time interval (p. 347) |
| Snapshot | The value of the data at a particular point in time (p. 349) |
| Temporal FD α →τ β | α → β holds in every snapshot of every legal instance (p. 349) |
| Temporal primary key | Tuples with the same key value have non-overlapping valid times (p. 349) |
| History relation | A separate relation recording timestamped versions of tuples (pp. 349–350) |

## Highlights — must know

### Definitions to state exactly

| Concept | Statement |
|---|---|
| Lossless | Π_R1(r) ⋈ Π_R2(r) = r for all legal r (p. 307) |
| FD | α → β holds on r(R) if for all legal instances and all t1, t2: t1[α] = t2[α] ⇒ t1[β] = t2[β] (p. 310) |
| Superkey | K → R (p. 310) |
| Trivial FD | β ⊆ α (p. 311) |
| BCNF | ∀ α → β ∈ F+: β ⊆ α, or α is a superkey of R (pp. 313–314) |
| 3NF | ∀ α → β ∈ F+: β ⊆ α, or α is a superkey, or every A ∈ β − α is in a candidate key (p. 317) |
| MVD | t1[α] = t2[α] ⇒ ∃ t3, t4 with t3[β] = t1[β], t3[R − β] = t2[R − β], t4[β] = t2[β], t4[R − β] = t1[R − β] (p. 337) |
| 4NF | ∀ α →→ β ∈ D+: trivial (β ⊆ α or α ∪ β = R), or α is a superkey (p. 339) |
| 1NF | All attribute domains atomic (p. 342) |

Hierarchy: every 4NF schema is in BCNF (p. 339), and every BCNF schema is in 3NF (p. 317).

### Lossless-join test for a binary decomposition (p. 312)

```text
{R1, R2} is lossless w.r.t. F  if   R1 ∩ R2 → R1  ∈ F+
                               or   R1 ∩ R2 → R2  ∈ F+
(i.e. R1 ∩ R2 is a superkey of R1 or of R2; check with (R1 ∩ R2)+)
```

- Sufficient always; necessary only when all constraints are FDs (p. 313).
- With MVDs: lossless **iff** R1 ∩ R2 →→ R1 or R1 ∩ R2 →→ R2 is in D+ (p. 341).
- Enforce it in SQL: R1 ∩ R2 is the primary key of r1 and a foreign key from r2 to r1 (p. 313).

### Inference rules (p. 321)

| Rule | If | Then |
|---|---|---|
| Reflexivity (axiom) | β ⊆ α | α → β |
| Augmentation (axiom) | α → β | γα → γβ |
| Transitivity (axiom) | α → β, β → γ | α → γ |
| Union | α → β, α → γ | α → βγ |
| Decomposition | α → βγ | α → β, α → γ |
| Pseudotransitivity | α → β, γβ → δ | αγ → δ |

Armstrong's axioms are sound and complete. Number of possible FDs on n attributes: 2^n × 2^n = 2^(2n) (p. 322).

### Running example R(A, B, C, G, H, I) (pp. 320–323)

```text
F = { A → B,  A → C,  CG → H,  CG → I,  B → H }

A → H     transitivity       (A → B, B → H)
CG → HI   union              (CG → H, CG → I)
AG → I    pseudotransitivity (A → C, CG → I)
          or: augment A → C to AG → CG, then transitivity with CG → I

(AG)+ :  AG → (A → B) ABG → (A → C) ABCG → (CG → H) ABCGH
             → (CG → I) ABCGHI ; second pass: no change
```

### Attribute closure algorithm (Figure 7.8, p. 323)

```text
result := α;
repeat
    for each functional dependency β → γ in F do
    begin
        if β ⊆ result then result := result ∪ γ;
    end
until (result does not change)
```

Uses (p. 324):

| Question | Test |
|---|---|
| Is α a superkey of R? | α+ ⊇ R |
| Is α → β in F+? | β ⊆ α+ |
| What is F+? | For each γ ⊆ R, output γ → S for every S ⊆ γ+ |
| Does α → β violate BCNF? | α+ does not include all of R (p. 330) |
| Is A extraneous? | See the canonical-cover tests below (p. 325) |

### Extraneous attributes (p. 325)

| Where | Formal condition | Efficient test |
|---|---|---|
| A ∈ α (left) | F implies (F − {α → β}) ∪ {(α − A) → β} | γ = α − {A}; compute γ+ under **F**; extraneous if β ⊆ γ+ |
| A ∈ β (right) | (F − {α → β}) ∪ {α → (β − A)} implies F | F′ = (F − {α → β}) ∪ {α → (β − A)}; compute α+ under **F′**; extraneous if A ∈ α+ |

Examples: B extraneous in AB → C given {AB → C, A → D, D → C}; C extraneous in AB → CD given {AB → CD, A → C}; C extraneous in AB → CD given {AB → CD, A → E, E → C}, since AB+ under {AB → D, A → E, E → C} is ABCDE (pp. 324–325).

### Canonical cover algorithm (Figure 7.9, p. 326)

```text
Fc = F
repeat
    Use the union rule to replace any dependencies in Fc of the form
        α1 → β1 and α1 → β2 with α1 → β1 β2.
    Find a functional dependency α → β in Fc with an extraneous
        attribute either in α or in β.
        /* Note: the test for extraneous attributes is done using Fc, not F */
    If an extraneous attribute is found, delete it from α → β in Fc.
until (Fc does not change)
```

Worked example on (A, B, C) (pp. 326–327):

```text
F = { A → BC, B → C, A → B, AB → C }
1. union:  A → BC and A → B  ⇒  A → BC
2. A extraneous in AB → C    (B → C already in the set)  ⇒ B → C
3. C extraneous in A → BC    (A → B and B → C imply A → C) ⇒ A → B
Fc = { A → B, B → C }
```

Non-unique example (pp. 327–328): F = {A → BC, B → AC, C → AB} has canonical covers {A → B, B → C, C → A}, {A → B, B → AC, C → B}, {A → C, C → B, B → A}, {A → C, B → C, C → AB}, among others.

### Dependency preservation (pp. 328–330)

```text
Fi  = { f ∈ F+ | f uses only attributes of Ri }        -- restriction
F′  = F1 ∪ F2 ∪ ⋯ ∪ Fn
dependency preserving  ⇔  F′+ = F+
```

Figure 7.10, direct test (expensive, needs F+):

```text
compute F+;
for each schema Ri in D do
    begin
        Fi := the restriction of F+ to Ri;
    end
F′ := ∅
for each restriction Fi do
    begin
        F′ = F′ ∪ Fi
    end
compute F′+;
if (F′+ = F+) then return (true)
              else return (false);
```

Polynomial test, per α → β in F (closure under F) (p. 329):

```text
result = α
repeat
    for each Ri in the decomposition
        t = (result ∩ Ri)+ ∩ Ri
        result = result ∪ t
until (result does not change)
-- α → β preserved  iff  β ⊆ result
```

Applying it to the BCNF decomposition of dept_advisor (a worked check, not printed in the book): for s_ID, dept_name → i_ID with R1 = (s_ID, i_ID) and R2 = (i_ID, dept_name), result starts as {s_ID, dept_name}. (result ∩ R1)+ = s_ID+ = {s_ID} and (result ∩ R2)+ = dept_name+ = {dept_name}, so result never gains i_ID. The FD is not preserved, as the book argues on p. 316.

### BCNF tests and algorithm (pp. 330–332)

- For R itself: checking FDs of F suffices (p. 330).
- For Ri in a decomposition: F is not enough. Counterexample (A, B, C, D, E), F = {A → B, BC → D}, decomposition (A, B), (A, C, D, E): AC → D ∈ F+ violates BCNF in (A, C, D, E) (p. 331).
- Subset test for Ri: every α ⊆ Ri has α+ ∩ (Ri − α) = ∅ or α+ ⊇ Ri; otherwise α → (α+ − α) ∩ Ri is a witness (p. 331).

Figure 7.11 (p. 331; the last union term is printed garbled, it is the schema (α, β) = α ∪ β):

```text
result := {R};
done := false;
while (not done) do
    if (there is a schema Ri in result that is not in BCNF)
        then begin
            let α → β be a nontrivial functional dependency that holds
                on Ri such that α+ does not contain Ri and α ∩ β = ∅;
            result := (result − Ri) ∪ (Ri − β) ∪ (α, β);
        end
        else done := true;
```

Properties: always lossless ((Ri − β) ∩ (α, β) = α and α → β); not always dependency preserving; exponential in the worst case (p. 332).

### 3NF synthesis algorithm (Figure 7.12, p. 334)

```text
let Fc be a canonical cover for F;
i := 0;
for each functional dependency α → β in Fc
    i := i + 1;
    Ri := α β;
if none of the schemas Rj, j = 1, 2, …, i contains a candidate key for R
    then
        i := i + 1;
        Ri := any candidate key for R;
/* Optionally, remove redundant relations */
repeat
    if any schema Rj is contained in another schema Rk
        then
            /* Delete Rj */
            Rj := Ri;
            i := i - 1;
until no more Rj s can be deleted
return (R1, R2, …, Ri)
```

Properties: lossless (a schema holds a candidate key), dependency preserving (a schema per FD in Fc), every schema in 3NF, polynomial time, result not unique (pp. 334–335).

### BCNF vs 3NF (pp. 317–319, 334)

| | BCNF | 3NF |
|---|---|---|
| Condition | trivial or α superkey | also: each A ∈ β − α in a candidate key |
| Lossless decomposition always possible | Yes | Yes |
| Dependency-preserving decomposition always possible | **No** (dept_advisor) | **Yes** |
| Redundancy from FDs | None | Possible, may need nulls |
| Testing a schema | Exponential in general for decomposed schemas | NP-hard |
| Algorithm | Decomposition (Fig. 7.11), exponential | Synthesis (Fig. 7.12), polynomial |
| Book's recommendation | Preferred even if not preserving, since SQL checks only key FDs efficiently | Fallback when preservation matters |

### The dept_advisor example (pp. 315–318, 333–334)

```text
dept_advisor (s_ID, i_ID, dept_name)
F:  i_ID → dept_name
    s_ID, dept_name → i_ID
candidate key used: {s_ID, dept_name}

BCNF?  No:  i_ID → dept_name, i_ID not a superkey
3NF?   Yes: β − α = dept_name ⊆ candidate key {s_ID, dept_name}
BCNF decomposition: (s_ID, i_ID), (i_ID, dept_name)
       lossless, but s_ID, dept_name → i_ID not preserved
3NF synthesis: R1 = (i_ID, dept_name), R2 = (s_ID, dept_name, i_ID)
       R2 has a candidate key; R1 ⊆ R2 is removed ⇒ dept_advisor itself
```

### The class example (pp. 332–334)

```text
FDs:  course_id → title, dept_name, credits
      building, room_number → capacity
      course_id, sec_id, semester, year → building, room_number, time_slot_id
Key:  {course_id, sec_id, semester, year}

BCNF and 3NF both give:
  course    (course_id, title, dept_name, credits)
  classroom (building, room_number, capacity)
  section   (course_id, sec_id, semester, year, building, room_number, time_slot_id)
```

### MVD rules and 4NF (pp. 337–341)

- α → β ⇒ α →→ β; α →→ β ⇒ α →→ R − α − β (p. 339).
- In r2 (ID, dept_name, street, city): ID →→ street, city (equivalently ID →→ dept_name); 4NF split into (ID, dept_name) and (ID, street, city) (pp. 338, 340).
- Figure 7.16 is Figure 7.11 with MVDs, D+ and the restriction Di; the pick condition is "α →→ β nontrivial, α → Ri not in Di, α ∩ β = ∅" (p. 340).

### Temporal SQL (pp. 348–350)

```sql
-- SQL:2011
period for validtime (start, end)
primary key (course_id, validtime without overlaps)

-- PostgreSQL workaround (validtime of type tsrange)
exclude (course_id with =, validtime with &&)
```

## Illustrations

Figure 7.3, loss of information through a bad decomposition (p. 306):

```text
employee                                   employee1        employee2
ID     name street city       salary       ID     name      name street city       salary
57766  Kim  Main   Perryridge 75000   →    57766  Kim       Kim  Main   Perryridge 75000
98776  Kim  North  Hampton    67000        98776  Kim       Kim  North  Hampton    67000

employee1 ⋈ employee2
ID     name street city       salary
57766  Kim  Main   Perryridge 75000     original
57766  Kim  North  Hampton    67000     spurious
98776  Kim  Main   Perryridge 75000     spurious
98776  Kim  North  Hampton    67000     original
```

Figure 7.4 instance used to test FDs (p. 311):

```text
A   B   C   D
a1  b1  c1  d1      A → C  satisfied
a1  b2  c1  d2      C → A  violated by (a2,b3,c2,d3), (a3,b3,c2,d4)
a2  b2  c2  d2
a2  b3  c2  d3
a3  b3  c2  d4
```

Figure 7.6, the dept_advisor ternary relationship set (p. 315). Arrow to department: many-to-one from {student, instructor} to department.

```text
                    +-------------+
                    | department  |
                    | dept_name   |
                    | building    |
                    | budget      |
                    +-------------+
                          ^
                          |
+-------------+     /-----------\     +-------------+
| instructor  |-----<dept_advisor>----|  student    |
| ID          |     \-----------/     | ID          |
| name        |                       | name        |
| salary      |                       | tot_cred    |
+-------------+                       +-------------+
```

BCNF decomposition of class as a tree (pp. 332–333):

```text
class (course_id, title, dept_name, credits, sec_id, semester, year,
       building, room_number, capacity, time_slot_id)
 │  course_id → title, dept_name, credits
 ├── course (course_id, title, dept_name, credits)                       BCNF
 └── class-1 (course_id, sec_id, semester, year, building, room_number,
              capacity, time_slot_id)
      │  building, room_number → capacity
      ├── classroom (building, room_number, capacity)                    BCNF
      └── section (course_id, sec_id, semester, year, building,
                   room_number, time_slot_id)                            BCNF
```

Figure 7.13, tabular representation of α →→ β (p. 337):

```text
        α             β                 R − α − β
t1   a1 … ai    ai+1 … aj         aj+1 … an
t2   a1 … ai    bi+1 … bj         bj+1 … bn
t3   a1 … ai    ai+1 … aj         bj+1 … bn     β from t1, rest from t2
t4   a1 … ai    bi+1 … bj         aj+1 … an     β from t2, rest from t1
```

Figures 7.14 and 7.15, MVD ID →→ street, city on r2 (p. 338):

```text
Legal (Fig. 7.14)                        Illegal (Fig. 7.15)
ID     dept_name street city             ID     dept_name street city
22222  Physics   North  Rye              22222  Physics   North  Rye
22222  Physics   Main   Manchester       22222  Math      Main   Manchester
12121  Finance   Lake   Horseneck
                                         to make 7.15 legal, add:
                                         22222  Physics   Main   Manchester
                                         22222  Math      North  Rye
```

Figure 7.17 as a timeline for CS-201, with [start, end) intervals (p. 348):

```text
1985-01-01        1999-01-01        2010-01-01                 9999-12-31
[----Intro. to C----)[---Intro. to Java---)[--Intro. to Python-------)
                                           after the 2020-01-01 update:
                                           [--Python--)[--Scala------)
                                                    2020-01-01
```

Where the normal forms sit (pp. 317, 339, 341):

```text
+-------------------------------- 3NF ---------------------------------+
|  allows α → β when each A ∈ β − α is in a candidate key              |
|  +----------------------------- BCNF -----------------------------+  |
|  |  every nontrivial FD has a superkey on the left                 |  |
|  |  +-------------------------- 4NF ---------------------------+   |  |
|  |  |  every nontrivial MVD has a superkey on the left          |   |  |
|  |  |      PJNF (5NF), DKNF: more general, rarely used          |   |  |
|  |  +-----------------------------------------------------------+   |  |
|  +-----------------------------------------------------------------+  |
+-----------------------------------------------------------------------+
1NF (atomic domains) is a separate issue; 2NF is historical only.
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 7 | Elmasri & Navathe |
|---|---|---|
| Motivation | in_dep: "repetition of information" and inability to represent a department without instructors; never uses the word "anomaly" | [Ch 14](../course_book/ch14-functional-dependencies-and-normalization.md) §14.1: four informal guidelines and named insertion, deletion and modification anomalies on EMP_DEPT |
| Bad decomposition | Lossy employee1/employee2 split (two Kims), "more tuples, less information" (§7.1.1) | Spurious tuples from EMP_LOCS / EMP_PROJ1 (§14.1.4) |
| Lossless | "Lossless decomposition"; test R1 ∩ R2 → R1 or R1 ∩ R2 → R2 (§7.2.3); n-ary test deferred to Further Reading | "Nonadditive (lossless) join"; Property NJB, (R1 ∩ R2) → (R1 − R2) or → (R2 − R1) (§14.5.1); matrix Algorithm 15.3 for n-ary (§15.2.3). The two binary tests are equivalent, since R1 ∩ R2 → R1 ∩ R2 is trivial |
| Inference rules | Armstrong's axioms + union, decomposition, pseudotransitivity, unnamed | IR1–IR6 (IR1–IR3 = Armstrong's axioms), §15.1.1 |
| Attribute closure | Figure 7.8, with three uses listed | Algorithm 15.1; Algorithm 15.2(a) to find a key |
| Simplified FD set | **Canonical cover** Fc: no extraneous attributes on either side, **unique left sides** (merged with union) (§7.4.3) | **Minimal cover**: **single-attribute right sides**, no reducible left side, no redundant FD (Algorithm 15.2, §15.1.3). Merging same-LHS FDs is only for presentation |
| Extraneous attributes | Defined for left *and* right sides, with closure-based tests | Defined for the left side; right-side redundancy handled by removing whole FDs |
| Dependency preservation | Restriction Fi of F+ to Ri; F′+ = F+; Figure 7.10 plus a polynomial test (§7.4.4) | Projection π_Ri(F); (∪ π_Ri(F))+ = F+ (§15.2.2); no polynomial test given |
| 2NF | Skipped as historical (footnote 8, §7.7) | Full treatment: partial dependencies, primary-key and general definitions (§14.3.5, §14.4.1) |
| 3NF definition | Third condition: each attribute of β − α is in a candidate key | General definition: X superkey or A prime (§14.4.2); same content. Also the primary-key form via transitive dependencies (§14.3.6) |
| BCNF example | dept_advisor (s_ID, i_ID, dept_name) | TEACH (Student, Course, Instructor) (§14.5.1) |
| BCNF algorithm | Figure 7.11, requires α ∩ β = ∅; replaces Ri by (Ri − β), (α, β) | Algorithm 15.5, replaces Q by (Q − Y), (X ∪ Y) |
| 3NF algorithm | Figure 7.12 "3NF synthesis", from canonical cover; correctness proof; notes 3NF testing is NP-hard | Algorithm 15.4 from a minimal cover, same three steps (§15.3.1) |
| Recommendation | Prefer BCNF even without dependency preservation, because SQL can only check key FDs | Nonadditive join is a must; dependency preservation desirable, may be sacrificed (§15.3) |
| MVDs and 4NF | Definition with t1–t4, two rules, 4NF algorithm, embedded MVDs; full inference rules in Ch 28 | §14.6 and §15.5 with IR1–IR8 for FDs and MVDs together |
| 5NF / DKNF | One paragraph: join dependencies → PJNF ("fifth normal form in some books"), DKNF | §14.7 JDs and 5NF with an example; §15.6 inclusion dependencies, arithmetic FDs, DKNF |
| 1NF | §7.8: atomicity depends on use ("CS001", "CS-101") | §14.3.4: three strategies to remove nonatomic attributes |
| Denormalization | §7.9.3, with materialized views as the better alternative | Defined in §14.3.2 |
| NULLs in design | Footnotes only (no nulls assumed in FDs and lossless test) | §15.4: NULLs and dangling tuples |
| Temporal data | §7.10: [start, end), temporal FDs, temporal keys, SQL:2011, PostgreSQL `exclude` | Ch 26 §26.2 (temporal database concepts) |

Silberschatz is the better reference for the **canonical cover algorithm**, the **polynomial dependency-preservation test**, the **BCNF test for decomposed schemas** and the **3NF correctness argument**. Elmasri is stronger on **2NF**, the **anomaly vocabulary**, the **matrix test for n-ary lossless join**, **IR1–IR8 for MVDs** and **5NF with an example**. In quiz answers, check which cover the question means: a minimal cover has one attribute on each right side; a canonical cover has one FD per left side.

## Common pitfalls

- **A lossy decomposition has more tuples, not fewer.** The extra tuples are spurious and the information about which values belong together is lost (pp. 306–308).
- **An instance cannot prove an FD.** classroom's instance satisfies room_number → capacity, but the FD does not hold on the schema (pp. 311–312).
- **The lossless test is about the intersection being a superkey of one side**, not of R. in_dep works because dept_name is the key of department (p. 312).
- **The binary FD test is sufficient, not necessary**, once MVDs exist (p. 313).
- **BCNF and 3NF are defined over F+, not just F.** For a schema in a decomposition, F alone can miss violations: AC → D in (A, C, D, E) (p. 331).
- **3NF's third condition is per attribute.** Each attribute of β − α may sit in a different candidate key (p. 317).
- **Do not drop both extraneous attributes at once.** In {A → BC, B → AC, C → AB}, B and C are each extraneous in A → BC, but removing both is incorrect (p. 327).
- **Test extraneity against the current Fc, not the original F**, and use F′ for right-side tests but F for left-side tests (pp. 325–326).
- **Restriction uses F+.** A → C belongs to the restriction on AC even though only A → B, B → C were given (p. 328).
- **"Each FD fits in one relation" is only a sufficient test for dependency preservation.** If it fails, run the general test (p. 329).
- **BCNF decomposition is always lossless but may not preserve dependencies; 3NF synthesis guarantees both** (pp. 316, 334).
- **The BCNF algorithm needs α ∩ β = ∅**, otherwise α → β no longer holds on Ri − β (p. 332).
- **3NF synthesis must add a candidate-key schema when none exists**, or losslessness is lost (pp. 334–335).
- **BCNF does not mean redundancy-free.** (ID, child_name, phone_number) and r2 (ID, dept_name, street, city) are BCNF but redundant (pp. 319, 336).
- **An MVD violation is fixed by adding tuples**, an FD violation cannot be (pp. 337–338).
- **Atomicity depends on use.** "CS-101" is atomic as long as the application never parses it (p. 343).
- **Normal forms do not catch every bad design.** total_inst_2017… and dept_year are in BCNF but bad (pp. 346–347).
- **Adding start and end to a primary key does not make a temporal key.** It lets overlapping intervals through (p. 349).

## Self-check

1. Why is in_dep a bad design, and what two problems does the book identify?
2. Is the decomposition of in_dep into instructor and department lossless? Show the test.
3. For R(A, B, C, G, H, I) with F = {A → B, A → C, CG → H, CG → I, B → H}, compute (AG)+ and decide whether AG is a superkey. Is it a candidate key?
4. Derive AG → I in two different ways.
5. Compute a canonical cover of F = {A → BC, B → C, A → B, AB → C} and justify each step.
6. Is dept_advisor (s_ID, i_ID, dept_name) in BCNF? In 3NF? What happens when you BCNF-decompose it?
7. Why does checking only the FDs in F fail when testing a decomposed schema for BCNF? Give the book's example.
8. State the 3NF synthesis algorithm's steps and the reason each guarantees a property.
9. Why is r2 (ID, dept_name, street, city) in BCNF but not in 4NF, and what is its 4NF decomposition?
10. Why is primary key (course_id, start, end) not a correct temporal primary key, and what does SQL:2011 use instead?

<details><summary>Answers</summary>

1. It repeats each department's building and budget for every instructor in it, so an update to one copy but not the others creates inconsistency. It also cannot represent a department with no instructors without nulls for ID, name and salary (pp. 304–305).
2. Yes. instructor ∩ department = dept_name, and dept_name → dept_name, building, budget, so R1 ∩ R2 → R2 (department) is in F+ (p. 312).
3. (AG)+: start AG; A → B gives ABG; A → C gives ABCG; CG → H gives ABCGH; CG → I gives ABCGHI. It contains all of R, so AG is a superkey (pp. 323–324). Using the same algorithm, A+ = ABCH and G+ = G, neither of which is R, so no proper subset is a superkey and AG is a candidate key (computation by the same rule; p. 317 defines candidate key).
4. Pseudotransitivity on A → C and CG → I. Or augment A → C with G to get AG → CG, then apply transitivity with CG → I (p. 322).
5. Union merges A → BC and A → B into A → BC. A is extraneous in AB → C because B → C is in the set. C is extraneous in A → BC because A → B and B → C imply A → C. Fc = {A → B, B → C} (pp. 326–327).
6. Not BCNF: i_ID → dept_name holds and i_ID is not a superkey. It is 3NF: β − α = dept_name lies in the candidate key {s_ID, dept_name}. BCNF decomposition gives (s_ID, i_ID) and (i_ID, dept_name), which is lossless, but s_ID, dept_name → i_ID can then only be checked by a join, so the decomposition is not dependency preserving (pp. 316–318).
7. Implied FDs over the decomposed schema's attributes may not appear in F. For (A, B, C, D, E) with F = {A → B, BC → D} split into (A, B) and (A, C, D, E), no FD of F lies within (A, C, D, E), but AC → D ∈ F+ (pseudotransitivity) violates BCNF there (p. 331).
8. Compute a canonical cover Fc. Create Ri = αβ for each α → β in Fc, which preserves dependencies because every FD of Fc is checkable on one schema. If no Ri contains a candidate key of R, add one, which makes the decomposition lossless. Optionally delete schemas contained in others, which keeps both properties. Each schema is in 3NF by the case analysis in 7.5.3 (pp. 334–335).
9. No nontrivial FD has a non-superkey left side (neither ID → dept_name nor dept_name → ID holds), so it is BCNF. ID →→ street, city (equivalently ID →→ dept_name) is a nontrivial MVD and ID is not a superkey, so 4NF fails. The 4NF decomposition is (ID, dept_name) and (ID, street, city) (pp. 336–340).
10. Adding start and end to the key only stops two tuples with identical intervals. Two tuples for the same course with overlapping but different intervals would still be accepted. A temporal key requires that tuples with the same key value have non-overlapping valid times. SQL:2011 writes `primary key (course_id, validtime without overlaps)` after `period for validtime (start, end)`; PostgreSQL can emulate it with `exclude (course_id with =, validtime with &&)` (pp. 349–350).

</details>
