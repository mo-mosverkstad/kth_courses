# Graded Quiz 1 — Relational Model, Relational Algebra & SQL

10 questions, 4.0 points. **Score: 10 / 10 (4.0 pts).** No mistakes.

Confirmed question by question against the graded Canvas screenshots (`01.01.png` –
`01.10.png`). Note the screenshots are slightly out of order: `01.03.png` shows Q4 and
`01.04.png` shows Q3; `01.09.png` shows Q10 and `01.10.png` shows Q9.

Even with a perfect score, three items are worth re-reading because they are the ones
most likely to reappear on an exam in a harder form: **Q1 statement 4** (domain
membership), **Q8** (WHERE vs HAVING) and **Q10** (selection pushdown).

---

## Table of Contents

- [Part I — Concepts You Need](#part-i--concepts-you-need)
  - [1. Structure of the Relational Model](#1-structure-of-the-relational-model)
  - [2. Keys](#2-keys)
  - [3. Integrity Constraints](#3-integrity-constraints)
  - [4. Relational Algebra: Primitives and Laws](#4-relational-algebra-primitives-and-laws)
  - [5. Translating SQL to Relational Algebra](#5-translating-sql-to-relational-algebra)
  - [6. SQL Clause Semantics](#6-sql-clause-semantics)
  - [7. Three-Valued Logic](#7-three-valued-logic)
  - [8. Cardinality Ratios](#8-cardinality-ratios)
- [Part II — Question by Question](#part-ii--question-by-question)
- [Part III — The Three Worth Re-Reading](#part-iii--the-three-worth-re-reading)
- [Part IV — Cheat Sheet](#part-iv--cheat-sheet)

---

# Part I — Concepts You Need

## 1. Structure of the Relational Model

```
  DOMAIN      dom(A)                    set of ATOMIC values for attribute A
  SCHEMA      R(A_1, ..., A_n)          the INTENSION  (definition, written R)
  TUPLE       t = <v_1, ..., v_n>       v_i ∈ dom(A_i)  or NULL
  RELATION    r(R) ⊆ dom(A_1) × ... × dom(A_n)
                                        the EXTENSION  (state, written r)
  DB STATE    DB = {r_1, ..., r_m}      one relation state per schema
```

### Four properties that get examined

```
  ┌────────────────────────────────────────────────────────────────────────┐
  │ (1) A relation is a SET of tuples                                      │
  │       ⇒ tuple order is IMMATERIAL — no "t_i ≤ t_j" exists in the model │
  │       ⇒ no duplicate tuples                                            │
  │                                                                        │
  │ (2) A TUPLE is ordered: v_i must come from dom(A_i).                    │
  │       BUT nothing requires dom(A_i) ∩ dom(A_j) = ∅.                     │
  │       Domains may overlap or be identical.                              │
  │                                                                        │
  │ (3) Domains hold ATOMIC values (1NF).                                   │
  │       ⇒ a SET is not a legal attribute value                            │
  │                                                                        │
  │ (4) A database state is VALID iff every relation in it satisfies        │
  │     every integrity constraint.                                         │
  └────────────────────────────────────────────────────────────────────────┘
```

Property (2) is the basis of the subtle Q1 statement. Attributes are distinguished by
**name**, not by domain:

```
  R(DepartureCity: varchar(32), ArrivalCity: varchar(32))

      dom(A_1) = dom(A_2) = { all varchar(32) strings }

  t = <'Stockholm', 'Paris'>
      v_1 = 'Stockholm' ∈ dom(A_1)  ✓ (required)
                        ∈ dom(A_2)  ✓ (also true, and harmless)
      v_2 = 'Paris'     ∈ dom(A_2)  ✓ (required)
                        ∈ dom(A_1)  ✓ (also true, and harmless)
```

Set *membership* in another attribute's domain says nothing about where the value is
*stored*. Confusing the two is exactly what the distractor targets.

## 2. Keys

```
  SUPERKEY        any S ⊆ R with S → all attributes of R
  CANDIDATE KEY   a MINIMAL superkey (no proper subset is a superkey)
  PRIMARY KEY     the ONE candidate key the designer picks
  PRIME ATTRIBUTE an attribute in SOME candidate key
```

```
        superkeys  ⊇  candidate keys  ∋  primary key
  ──────────────────────────────────────────────────────────
  "a candidate key is a minimal superkey"      ✓ correct
  "a superkey is a minimal form of a PK"       ✗ BACKWARDS
```

### Two consequences

```
  PK = {A,B}  ⇒  {A} and {B} cannot be primary keys
    reason 1: a relation has exactly ONE primary key
    reason 2: if {A} determined everything, {A,B} would not be MINIMAL,
              so {A,B} could not have been a candidate key at all

  An ALL-KEY relation is perfectly legal:
    Enrolled(StudentID, CourseID)
    the whole attribute set is the only candidate key, and it IS minimal
    ⇒ "C ≠ {A_1,...,A_n} because C is minimal" is FALSE
```

## 3. Integrity Constraints

| Constraint | Rule | Typical violation |
|---|---|---|
| **Domain** | every value is in `dom(A)` and atomic | storing a set in a cell |
| **Entity** | no part of a PK may be NULL | NULL in *one* column of a composite PK |
| **Referential** | an FK is NULL **or** matches an existing PK | FK pointing at a nonexistent tuple |

```
  ENTITY INTEGRITY applies to EVERY attribute of the key:

    PK = {A,B}
    t = <NULL, 7,   ...>   ✗ illegal
    t = <5,    NULL,...>   ✗ illegal
    t = <NULL, NULL,...>   ✗ illegal
    ⇒ "NULL in either A or B but not both" is FALSE — none is allowed

  REFERENTIAL INTEGRITY:

    R_1.fk ──────► R_2.pk
             must exist, or be NULL
    ⇒ "a FK can refer to a non-existing tuple" is FALSE
```

## 4. Relational Algebra: Primitives and Laws

### The six primitives

```
  σ   SELECT          σ_cond(R)       keep ROWS matching cond
  π   PROJECT         π_list(R)       keep COLUMNS in list, then dedupe
  ∪   UNION           R ∪ S           union-compatible only
  −   SET DIFFERENCE  R − S           union-compatible only
  ×   CROSS PRODUCT   R × S           every pairing
  ρ   RENAME          ρ_x(R)
```

Everything else is **derived**:

```
  R ∩ S     = R − (R − S)
  R ⋈_c S   = σ_c(R × S)                      theta join
  R ⋈ S     = π_dedup( σ_{equal on common attrs}( R × S ) )   natural join
  outer joins = inner join ∪ dangling tuples padded with NULL
  division  = built from π, ×, −
```

So when asked "which is a **fundamental** operator?", intersection, natural join and
full outer join are all out; **cross product** is in.

### Laws

```
  SELECT cascades and commutes:
      σ_c1(σ_c2(R)) = σ_c2(σ_c1(R)) = σ_{c1 ∧ c2}(R)            ✓

  PROJECT does NOT commute:
      π_L1(π_L2(R)) = π_L1(R)   only when L1 ⊆ L2
      π_A(π_B(R))   is meaningless — A was discarded by the inner π   ✗

  CROSS PRODUCT cardinality:
      |R_1 × R_2| = m · n      NOT m + n                        ✗
```

```
  Why π is not commutative, concretely:

     R(A,B,C)
     π_{A}( π_{B,C}(R) )   ─► A is gone after the inner projection. ERROR.
     π_{B}( π_{A,B}(R) )   ─► fine, because {B} ⊆ {A,B}.
     ⇒ order matters; the operation is not symmetric
```

## 5. Translating SQL to Relational Algebra

```sql
SELECT M.title, D.name
FROM Movie AS M, Director AS D
WHERE M.directorID = D.ID AND M.genre = 'scifi';
```

Correct forms:

```
  (1) π_{M.title,D.name}( σ_{genre='scifi'}(Movie) ⋈_{M.directorID=D.ID} Director )

  (2) π_{M.title,D.name}( σ_{M.directorID=D.ID}( σ_{genre='scifi'}(Movie) × Director ) )

  (3) π_{M.title,D.name}( σ_{genre='scifi' ∧ M.directorID=D.ID}( Movie × Director ) )
```

### The pushdown rule

```
  ┌─────────────────────────────────────────────────────────────────────────┐
  │  A selection may be pushed BELOW a cross product only if every          │
  │  attribute it mentions comes from ONE side of that product.             │
  └─────────────────────────────────────────────────────────────────────────┘

  σ_{M.genre='scifi'}       mentions only Movie      ⇒ pushable  ✓
  σ_{M.directorID = D.ID}   mentions Movie AND Director ⇒ NOT pushable ✗

  INVALID:   Director × σ_{M.directorID = D.ID}(Movie)
                              └── D.ID is not an attribute of Movie
                                  the expression is not even well-formed
```

Also watch for **operator swaps** and **type errors**:

```
  σ_{M.title, D.name}(...)      ✗ an attribute LIST is a π argument, not a σ condition
  π_{M.genre='scifi'}(Movie)    ✗ a CONDITION is a σ argument, not a π list
  σ_{...}(Movie) ∩ Director     ✗ ∩ requires UNION-COMPATIBLE schemas;
                                   Movie and Director have different attributes
```

## 6. SQL Clause Semantics

```
  FROM ─► WHERE ─► GROUP BY ─► HAVING ─► SELECT ─► ORDER BY
          ▲                    ▲
          row-level            group-level
          NO aggregates yet    aggregates available
          no grouping yet      only grouped cols + aggregates referenceable
```

Worked example — *"average population per region in Sweden among regions with at least 3
cities, sorted most to least populated"*:

```sql
SELECT AVG(C.Population), C.Regioncode
FROM City AS C
WHERE  C.Countrycode = 'SWE'      -- ◄ per-ROW   predicate → WHERE
GROUP BY C.Regioncode
HAVING COUNT(*) > 2               -- ◄ per-GROUP predicate → HAVING
ORDER BY AVG(C.Population) DESC;
```

The four malformed variants and why:

```
  ✗ FROM City AS C WHERE COUNT(*) > 2
        aggregates do not exist at WHERE time (GROUP BY has not run)

  ✗ GROUP BY C.Regioncode HAVING ... AND C.Countrycode='Swe'
        C.Countrycode is neither grouped nor aggregated — not referenceable

  ✗ SELECT AVG(C.Population), DISTINCT C.Regioncode
        DISTINCT must follow SELECT immediately and governs the whole list

  ✗ GROUP BY C.Regioncode, C.Countrycode HAVING ... AND C.Countrycode='Swe'
        grouping by Countrycode to make it referenceable "works" but the
        DISTINCT placement in that option is still a syntax error
```

```
  DECISION RULE
  ─────────────────────────────────────────────────────────────
  Does the predicate look at ONE ROW's columns?      ─► WHERE
  Does it look at a property OF THE GROUP
      (COUNT, SUM, AVG, MIN, MAX)?                   ─► HAVING
```

## 7. Three-Valued Logic

```
  AND │ T   F   U          OR  │ T   F   U          NOT │
  ────┼──────────       ───────┼──────────       ───────┼────
   T  │ T   F   U           T  │ T   T   T          T   │ F
   F  │ F   F   F           F  │ T   F   U          F   │ T
   U  │ U   F   U           U  │ T   U   U          U   │ U
```

The four facts worth memorising:

```
  NOT UNKNOWN       = UNKNOWN     ◄── NOT can never manufacture TRUE from UNKNOWN
  UNKNOWN AND TRUE  = UNKNOWN
  UNKNOWN AND FALSE = FALSE       ◄── FALSE is absorbing in AND
  UNKNOWN OR  TRUE  = TRUE        ◄── TRUE  is absorbing in OR
  UNKNOWN OR  FALSE = UNKNOWN
```

Also: `FALSE = NOT TRUE`, so a statement like `FALSE AND UNKNOWN = NOT TRUE` is just
`FALSE = FALSE` and therefore correct.

## 8. Cardinality Ratios

```
  The ratio records the MAXIMUM participation on each side.
  Optional participation ("zero or ...") affects TOTALITY, not the ratio.

  "zero or one A ↔ zero or one B"
        max 1 on the left,  max 1 on the right   ⇒  1:1
        the "zero" makes participation PARTIAL (optional), nothing more
```

---

# Part II — Question by Question

---

## Q1 — Relational model statements (0.5 pts) ✅

**Marked (both correct):**
- ✅ A database state `DB = {r_1,…,r_m}` is valid if all its relations satisfy all ICs
- ✅ Given `t = ⟨v_1,…,v_n⟩` of `r(R)` with `R(A_1,…,A_n)`, it is possible that
  `v_1 ∈ dom(A_n)` and `v_n ∈ dom(A_1)`

**Left unmarked (both correct to skip):**
- ✗ "A relation `r = {t_1,…,t_n}` is an **ordered** set of tuples where `t_i ≤ t_j`"
- ✗ "A foreign key from `R_1` to `R_2` can refer to a **non-existing** tuple in `R_2`"

```
  STATEMENT 1 ─ relations are SETS. Tuple order is immaterial and no
                ordering relation t_i ≤ t_j is part of the model.         ✗

  STATEMENT 3 ─ referential integrity: an FK is NULL or matches an
                existing PK. A dangling reference is precisely the
                thing it forbids.                                         ✗
```

### Statement 4 — the one that needs care

> it is possible that `v_1 ∈ dom(A_n)` **and** `v_n ∈ dom(A_1)`

```
  "IT IS POSSIBLE THAT ..." is an EXISTENTIAL claim.
  To refute it you must show it can NEVER happen. It can happen trivially:

      R(FirstName: varchar(32), LastName: varchar(32))
      dom(A_1) = dom(A_2)
      ⇒ every value belongs to both domains at once               ⇒ TRUE

  THE DISTRACTOR relies on misreading it as:
      "v_1 is STORED IN attribute A_n"  (that WOULD break tuple ordering)
  rather than what it says:
      "v_1 is a MEMBER of the set dom(A_n)"  (harmless, often unavoidable)

  Nothing in the relational model requires distinct attributes to have
  disjoint domains. Attributes are told apart by NAME, not by domain.
```

## Q2 — Integrity constraints, exactly one true (0.2 pts) ✅

**`If PK = {A,B} is a primary key composed by A and B then {A} and {B} cannot be primary keys.`**

```
  ✅ chosen — one PK per relation, plus minimality rules out proper subsets

  ✗ "A set is a valid value of an attribute domain"
        domains must be ATOMIC (1NF). Sets are not legal values.

  ✗ "A superkey is a minimal form of a primary key"
        BACKWARDS. A candidate key is a minimal superkey.

  ✗ "A tuple may contain NULL for either A or B but not for both"
        entity integrity forbids NULL in ANY part of the key.
```

## Q3 — Relational algebra, mark all correct (0.5 pts) ✅

**Marked only:**

```
  ✅ σ_c1(σ_c2(R)) = σ_c2(σ_c1(R)) = σ_{c1 AND c2}(R)
```

**Left unmarked:**

```
  ✗ "the project operator π is commutative"
        π_L1(π_L2(R)) is equal to π_L1(R) only when L1 ⊆ L2.
        Swapping the lists generally makes the expression ill-formed.

  ✗ "R_1 × R_2 yields exactly m + n tuples"
        it yields m · n. Every tuple of R_1 pairs with every tuple of R_2.

        R_1 = 3 rows, R_2 = 4 rows
        m · n = 12   ✓          m + n = 7   ✗
```

## Q4 — Fundamental operator (0.2 pts) ✅

**Cross Product (×).**

```
  PRIMITIVE : σ  π  ∪  −  ×  ρ
  DERIVED   : ∩  natural join  theta join  left/right/full outer join  ÷

  ✗ Set Intersection  = R − (R − S)
  ✗ Natural Join      = π( σ( R × S ) )
  ✗ Full Outer Join   = inner join ∪ padded dangling tuples from both sides
```

## Q5 — Lowest-rated title with the most votes (0.5 pts) ✅

**tt1852818.**

Verified against the local `imdb` database:

```
  title_id   primary_title                   type       rating  votes
  ─────────────────────────────────────────────────────────────────────
  tt1852818  Justin Bieber: Rise to Fame     video        1.0    2734  ◄── answer
  tt0545937  Episode dated 20 September 2005 tvEpisode    1.0       5
  tt0862894  Countdown to the 2006 Emmys     tvEpisode    1.0       5
  tt3587840  Philadelphia Experiment: Ra     short        1.0       5
  tt1443794  Dojo Kids                       tvMovie      1.0       5
```

```sql
SELECT t.title_id, t.primary_title, t.type, r.rating, r.votes
FROM titles t JOIN ratings r ON t.title_id = r.title_id
WHERE r.rating = 1
ORDER BY r.votes DESC LIMIT 5;
```

Note the question is loose with the word "movie": restricted to `type = 'movie'` the top
vote-getter at rating 1 is `tt4937514` (*A Light in the Distance*, 408 votes), which is
not among the options. Across all types `tt1852818` wins by a wide margin, and it is the
only option with more than 5 votes — so "movie" here means "title".

## Q6 — Average rating with at least 500000 votes (0.5 pts) ✅

**8.1743**, over 70 titles.

```sql
SELECT ROUND(AVG(rating)::numeric, 4), COUNT(*) FROM ratings WHERE votes >= 500000;
-- 8.1743 | 70
```

Identical for `>= 500000` and `> 500000` — no title sits exactly on the boundary, so the
inclusive/exclusive distinction does not bite here (unlike non-graded Q3).

## Q7 — NULLs, mark the INCORRECT statements (0.2 pts) ✅

```
  ✅ MARK    ¬ UNKNOWN = TRUE               actually UNKNOWN
  ✗  leave   UNKNOWN ∧ TRUE = UNKNOWN       correct as written
  ✗  leave   FALSE ∧ UNKNOWN = ¬ TRUE       correct: FALSE ∧ U = FALSE = ¬TRUE
  ✅ MARK    UNKNOWN ∨ TRUE = UNKNOWN       actually TRUE (TRUE absorbs in OR)
```

```
  The two absorbing cases are the whole question:

      anything ∨ TRUE  = TRUE       ◄── UNKNOWN ∨ TRUE is TRUE, not UNKNOWN
      anything ∧ FALSE = FALSE      ◄── which makes the 3rd statement correct

  And NOT simply propagates uncertainty: ¬UNKNOWN = UNKNOWN.
```

## Q8 — WHERE vs HAVING (0.5 pts) ✅

**The option with `WHERE C.Countrycode = 'SWE'` and `HAVING COUNT(*) > 2`.**

```sql
SELECT AVG(C.Population), C.Regioncode
FROM City AS C
WHERE C.Countrycode = 'SWE'
GROUP BY C.Regioncode
HAVING COUNT(*) > 2
ORDER BY AVG(C.Population) DESC;
```

See [SQL Clause Semantics](#6-sql-clause-semantics) for the breakdown of the three
malformed options: aggregate in `WHERE`, ungrouped column in `HAVING`, and misplaced
`DISTINCT`.

## Q9 — Cardinality (0.4 pts) ✅

**1:1.** "Zero or one" on both sides caps the maximum at one in each direction, which is
what fixes the ratio. The "zero" makes participation optional (partial), which is a
separate property and does not change 1:1 into anything else.

## Q10 — SQL to relational algebra (0.5 pts) ✅

**Marked (both correct):**

```
  ✅ π_{Mtitle,Dname}( σ_{Mgenre='scifi'}(Movie) ⋈_{MdirectorID=DID} Director )
        selection pushed down (Movie-only predicate), then theta join

  ✅ π_{Mtitle,Dname}( σ_{MdirectorID=DID}( σ_{Mgenre='scifi'}(Movie) × Director ) )
        genre pushed down, join condition applied AFTER the cross product
```

**Left unmarked (all three correctly skipped):**

```
  ✗ π_{Mtitle,Dname}( σ_{Mgenre='scifi'}(Movie) ∩ Director )
        ∩ demands union-compatible schemas. Movie and Director have
        different attributes, so this is not even well-typed.

  ✗ π_{Mtitle,Dname}( σ_{Mgenre='scifi'}( Director × σ_{MdirectorID=DID}(Movie) ) )
        ◄── THE MAIN TRAP
        The INNER σ applies to Movie alone but mentions D.ID, which is not
        an attribute of Movie. A join condition spanning two relations
        cannot be pushed below the cross product that unites them.
        Contrast with the 2nd marked option, which applies the SAME
        condition AFTER the product — that one is fine.

  ✗ σ_{Mtitle,Dname}( π_{Mgenre='scifi'}(Movie) ⋈_{MdirectorID=DID} Director )
        σ and π swapped: an attribute list given to σ, a condition given to π.
```

---

# Part III — The Three Worth Re-Reading

Nothing was wrong here, but these three carry the most transferable content.

```
  ┌─────────────────────────────────────────────────────────────────────────┐
  │ Q1-4  DOMAIN MEMBERSHIP ≠ ATTRIBUTE PLACEMENT                            │
  │       v_1 ∈ dom(A_n) is a statement about SETS OF VALUES.                │
  │       It does not claim v_1 sits in attribute A_n.                       │
  │       Distinct attributes may share a domain; they are told apart        │
  │       by NAME. So the claim is possible, hence TRUE.                     │
  │       Watch for "it is possible that" — existential claims need only     │
  │       ONE witness.                                                       │
  ├─────────────────────────────────────────────────────────────────────────┤
  │ Q8    WHERE vs HAVING IS A TIMING QUESTION                               │
  │       GROUP BY runs between them. Before it, aggregates do not exist     │
  │       and every column is available. After it, only grouped columns      │
  │       and aggregates are referenceable.                                  │
  │       Ask: does this predicate describe a ROW or a GROUP?                │
  ├─────────────────────────────────────────────────────────────────────────┤
  │ Q10   SELECTION PUSHDOWN HAS ONE PRECONDITION                            │
  │       A predicate can move below × only if all its attributes come       │
  │       from one side. Join conditions NEVER qualify, because they         │
  │       mention both sides by construction.                                │
  │       This is also the core of query optimisation: push single-table     │
  │       filters down, keep join predicates at the join.                    │
  └─────────────────────────────────────────────────────────────────────────┘
```

### What the paper was really testing

```
  Q1, Q2       definitions: set vs tuple, superkey vs candidate key, the 3 ICs
  Q3, Q4, Q10  relational algebra: laws, primitives, SQL translation
  Q5, Q6       practical SQL against real data (IMDB)
  Q7           three-valued logic
  Q8           clause evaluation order
  Q9           ER cardinality
```

Half the paper is relational algebra in some form, and every algebra question hinges on
one of three facts: R/R does not conflict, π is directional, and a predicate may only be
pushed where its attributes live.

---

# Part IV — Cheat Sheet

### Final answers

| Q | Pts | Answer |
|---|---|---|
| 1 | 0.5 | valid-DB-state statement **+** `v_1 ∈ dom(A_n)` statement |
| 2 | 0.2 | `PK={A,B}` ⇒ `{A}` and `{B}` cannot be primary keys |
| 3 | 0.5 | only the select cascade/commutativity statement |
| 4 | 0.2 | **Cross Product** |
| 5 | 0.5 | **tt1852818** |
| 6 | 0.5 | **8.1743** |
| 7 | 0.2 | `¬UNKNOWN = TRUE` **and** `UNKNOWN ∨ TRUE = UNKNOWN` |
| 8 | 0.5 | `WHERE Countrycode='SWE'` + `HAVING COUNT(*)>2` |
| 9 | 0.4 | **1:1** |
| 10 | 0.5 | theta-join form **and** cross-product-then-select form |

**Total 4.0 / 4.0**

### Rules worth memorising

```
  1.  A relation is a SET ⇒ tuples unordered, no duplicates.
  2.  A tuple IS ordered, but attribute domains MAY OVERLAP.
  3.  Domain membership ≠ attribute placement.
  4.  Domains are ATOMIC — a set is never a legal value.
  5.  Candidate key = MINIMAL superkey. Exactly ONE primary key per relation.
  6.  Entity integrity: NO part of a PK may be NULL.
  7.  Referential integrity: an FK is NULL or matches an existing PK.
  8.  An ALL-KEY relation is legal and still minimal.
  9.  Primitives: σ π ∪ − × ρ. ∩, joins and outer joins are DERIVED.
 10.  σ cascades and commutes. π does NOT commute (needs L1 ⊆ L2).
 11.  |R × S| = |R| · |S|.
 12.  Push σ below × only if its attributes come from ONE side.
 13.  WHERE = per-row (pre-GROUP BY). HAVING = per-group (post-GROUP BY).
 14.  NOT UNKNOWN = UNKNOWN. UNKNOWN OR TRUE = TRUE. UNKNOWN AND FALSE = FALSE.
 15.  Cardinality = MAXIMUM participation per side; "zero or" only means optional.
```

### Procedure — validating a relational algebra expression

```
  1. Check OPERATOR ARGUMENTS
        σ takes a CONDITION          π takes an ATTRIBUTE LIST
        swapped ⇒ reject immediately

  2. Check SCHEMA COMPATIBILITY
        ∪, −, ∩ require union-compatible operands
        different attribute sets ⇒ reject

  3. Check ATTRIBUTE VISIBILITY, innermost first
        for each σ, are ALL referenced attributes present in its operand?
        a cross-relation condition under a single relation ⇒ reject

  4. Check the FINAL projection list exists in the result
```

### Procedure — placing a predicate in SQL

```
  mentions an aggregate (COUNT/SUM/AVG/MIN/MAX)?   ─► HAVING
  mentions only plain columns of one row?           ─► WHERE
  needs a column that is neither grouped
      nor aggregated, inside HAVING?                ─► illegal; move it to WHERE
                                                        or add it to GROUP BY
```
