# Non-Graded Quiz 2 — Functional Dependencies & Normalization

6 questions. All answered correctly.

| Q | Topic | Answer |
|---|---|---|
| 1 | direction of an FD | False |
| 2 | reflexivity (Armstrong) | `R → R` |
| 3 | candidate key via attribute closure | True |
| 4 | closures and minimal covers | 2 of 4 statements |
| 5 | 2NF vs 3NF on a session log | already in 2NF |
| 6 | requirements for 3NF | 3 of 4 statements |

The paper is built around one recurring trap: **2NF and 3NF defects look alike but are
not.** Q5 and Q6 both reward noticing that a transitive dependency is a 3NF problem, not
a 2NF one.

---

## Table of Contents

- [Part I — Concepts You Need](#part-i--concepts-you-need)
  - [1. Functional Dependencies](#1-functional-dependencies)
  - [2. Armstrong's Axioms](#2-armstrongs-axioms)
  - [3. Attribute Closure and Key Finding](#3-attribute-closure-and-key-finding)
  - [4. Equivalence and Minimal Cover](#4-equivalence-and-minimal-cover)
  - [5. Prime Attributes](#5-prime-attributes)
  - [6. The Normal Forms](#6-the-normal-forms)
  - [7. Diagnosing 2NF vs 3NF](#7-diagnosing-2nf-vs-3nf)
- [Part II — Question by Question](#part-ii--question-by-question)
- [Part III — Cheat Sheet](#part-iii--cheat-sheet)

---

# Part I — Concepts You Need

## 1. Functional Dependencies

```
  X → Y   reads "X functionally determines Y"

  FORMAL DEFINITION
  For ANY two tuples t_1, t_2 in ANY legal instance of R:

       if  t_1[X] = t_2[X]   then   t_1[Y] = t_2[Y]
       └── agree on the LEFT ──┘    └── must agree on the RIGHT ──┘
```

### Direction is everything

```
  X → Y says:  same X  ⇒  same Y
  It does NOT say: same Y ⇒ same X.  That would be Y → X.

  CONCRETE
     StudentID → Programme          (one student, one programme)
     Programme → StudentID          FALSE — many students per programme

  X → Y and Y → X are INDEPENDENT claims. Neither implies the other.
```

Attribute order in the schema header is irrelevant. Writing `R(Y, X)` instead of
`R(X, Y)` changes nothing about which FDs hold — a relation is a set of tuples and the
header is just a naming device.

## 2. Armstrong's Axioms

```
  REFLEXIVITY     if Y ⊆ X then X → Y            ◄── always true, needs no data
  AUGMENTATION    if X → Y then XZ → YZ
  TRANSITIVITY    if X → Y and Y → Z then X → Z

  Derived rules:
  DECOMPOSITION   if X → YZ then X → Y and X → Z
  UNION           if X → Y and X → Z then X → YZ
  PSEUDOTRANSITIVITY  if X → Y and WY → Z then WX → Z
```

Reflexivity gives the **trivial dependencies** for free:

```
  X → X        always holds (X ⊆ X)
  R → R        always holds
  {A_1,...,A_n} → {A_1,...,A_n}   always holds

  ⇒ "we can always assume R → R" is TRUE and requires no justification
```

## 3. Attribute Closure and Key Finding

`X+` is the set of all attributes derivable from X.

```
  ALGORITHM
  ────────────────────────────────────────────
  X+ := X
  repeat
      for each FD  V → W  in F
          if V ⊆ X+ then X+ := X+ ∪ W
  until X+ stops changing
```

### Using closure to test keys

```
  X is a SUPERKEY       iff  X+ = all attributes of R
  X is a CANDIDATE KEY  iff  X+ = all attributes  AND
                             no proper subset of X is a superkey (MINIMALITY)
```

### The shortcut that saves the most time

```
  ┌──────────────────────────────────────────────────────────────────────┐
  │  An attribute that appears on NO right-hand side in F can never be   │
  │  derived, so it must belong to EVERY candidate key.                  │
  │                                                                      │
  │  Collect those attributes first. If their closure is already all of  │
  │  R, you have found THE unique candidate key immediately.             │
  └──────────────────────────────────────────────────────────────────────┘
```

## 4. Equivalence and Minimal Cover

```
  F ⊨ G       F covers G:  every FD in G is in F+
  F ≡ G       equivalent:  F ⊨ G AND G ⊨ F   (i.e. F+ = G+)
```

### Minimal (canonical) cover

A minimal cover `M` of `F` satisfies three conditions:

```
  (1) SINGLE attribute on every right-hand side
  (2) no FD can be REMOVED without changing the closure
  (3) no attribute can be REMOVED from any left-hand side (no extraneous attrs)
```

```
  F = { A → BC }
      ✗ not minimal: RHS has two attributes
  M = { A → B , A → C }
      ✓ minimal

  NOTE: M is EQUIVALENT to F, but its FDs need NOT be members of F.
        Neither A→B nor A→C literally appears in F.
```

### Reading information out of a minimal cover

```
  If  M = { AB → C }  is a minimal cover of F, then B → C ∉ F.

  WHY: if B → C held, then
         (a) AB → C would follow by augmentation, so A would be EXTRANEOUS
             on the left, breaking minimality condition (3); and
         (b) M+ would have to contain B → C to stay equivalent to F,
             but AB → C does not imply B → C.
       Both ways, contradiction.
```

## 5. Prime Attributes

```
  PRIME attribute      : belongs to SOME candidate key
  NON-PRIME attribute  : belongs to NO candidate key
```

This distinction is the gate on 2NF and 3NF. Both normal forms are stated in terms of
**non-prime** attributes, so a relation with no non-prime attributes satisfies them
vacuously.

## 6. The Normal Forms

```
  ┌──────────────────────────────────────────────────────────────────────┐
  │ 1NF  all attribute values are ATOMIC                                 │
  │      no multi-valued attributes, no composite attributes,            │
  │      no nested relations                                             │
  │                                                                      │
  │ 2NF  1NF  +  no PARTIAL dependency                                   │
  │      no non-prime attribute is determined by a PROPER SUBSET         │
  │      of a candidate key                                              │
  │                                                                      │
  │ 3NF  2NF  +  no TRANSITIVE dependency                                │
  │      for every non-trivial X → A:  X is a superkey  OR  A is prime   │
  │                                                                      │
  │ BCNF 3NF  +  every determinant is a SUPERKEY                         │
  └──────────────────────────────────────────────────────────────────────┘

  They NEST:   BCNF ⇒ 3NF ⇒ 2NF ⇒ 1NF
  ⇒ everything 1NF and 2NF demand is also demanded by 3NF
```

### Two structural consequences

```
  (a) A PARTIAL dependency needs a COMPOSITE candidate key.
      A single-attribute key has no proper non-empty subset,
      so there is nothing for a partial dependency to hang on.

  (b) 2NF and 3NF speak only of NON-PRIME attributes.
      An all-prime relation satisfies both vacuously.
```

## 7. Diagnosing 2NF vs 3NF

This is the single most examinable skill on the paper.

```
  Take a non-trivial FD  X → A  where A is NON-PRIME.

      Is X a PROPER SUBSET of a candidate key?
          YES ─► PARTIAL dependency      ─► breaks 2NF
          NO  ─► is X a superkey?
                  YES ─► fine
                  NO  ─► TRANSITIVE dependency ─► breaks 3NF (2NF still OK)
```

```
  PICTURE

  PARTIAL (2NF defect)                TRANSITIVE (3NF defect)

   ┌── candidate key ──┐
   │   A       B       │               KEY ──► X ──► A
   │   │               │                      └── non-prime,
   │   └──► C          │                          not a superkey
   └───────────────────┘
   C depends on PART of the key       A depends on the key only
                                       THROUGH a non-key attribute
```

```
  WORKED EXAMPLES

  Orders(OrderID, ProductID, Qty, ProductName)
      key = {OrderID, ProductID}
      ProductID → ProductName     ProductID ⊊ key, ProductName non-prime
      ⇒ PARTIAL ⇒ violates 2NF

  Student(ID, Name, CityCode, CityName)
      key = {ID}  (single attribute!)
      CityCode → CityName         CityCode not a superkey, CityName non-prime
      ⇒ TRANSITIVE ⇒ 2NF holds, 3NF violated
```

---

# Part II — Question by Question

---

## Q1 — Direction of a functional dependency ✅ **False**

> Given that `X → Y` is present in relation `R(Y, X)`, we know that every two tuples with
> the same value of **Y** will also yield the same value of **X**.

**False.**

```
  X → Y  means:   t_1[X] = t_2[X]  ⇒  t_1[Y] = t_2[Y]
                  └── agree on X ──┘   └── agree on Y ──┘

  The statement claims:
                  t_1[Y] = t_2[Y]  ⇒  t_1[X] = t_2[X]
                  └──────────── this is Y → X ──────────┘

  Y → X does NOT follow from X → Y.
```

```
  COUNTEREXAMPLE

    R(Programme, StudentID)        with  StudentID → Programme

    StudentID │ Programme
    ──────────┼───────────
       s1     │  CINTE
       s2     │  CINTE        ◄── same Programme (Y), DIFFERENT StudentID (X)
       s3     │  CDATE

    X → Y holds: each student has exactly one programme.
    Y → X fails: Programme = CINTE maps to both s1 and s2.
```

The `R(Y, X)` header ordering is a deliberate distraction. Attribute order in a schema
carries no semantics — only the arrow direction matters.

## Q2 — One true statement about FDs and keys ✅ `R → R`

**`Given a relation R(A_1,…,A_n) we can always assume R → R, i.e. {A_1,…,A_n} → {A_1,…,A_n}.`**

```
  ✅ chosen — this is REFLEXIVITY, Armstrong's first axiom:
       Y ⊆ X  ⇒  X → Y
     and since R ⊆ R, the dependency R → R holds in every relation,
     with no appeal to the data at all.
```

**Why the other two fail:**

```
  ✗ "S ⊆ R is a CANDIDATE KEY iff there exists an FD S → {A_1,...,A_n}"

      That is the definition of a SUPERKEY. A candidate key additionally
      requires MINIMALITY, so the "if" half of the biconditional breaks:

          R(A,B,C) with A → BC
          S = {A,B}:  S → {A,B,C} holds ⇒ S is a superkey
                      but {A} ⊂ S is also a superkey
                      ⇒ S is NOT minimal ⇒ NOT a candidate key

  ✗ "If C is a candidate key then C ≠ {A_1,...,A_n} since C is minimal"

      An ALL-KEY relation is legal and minimal:

          Enrolled(StudentID, CourseID)
          the only candidate key is the full attribute set
          no proper subset determines everything, so it IS minimal
          ⇒ C = {A_1,...,A_n} is perfectly possible
```

## Q3 — Is `{A,E}` a candidate key? ✅ **True**

```
  F = { A → BC , B → D , CE → DG , D → CG }
  R(A, B, C, D, E, G)
```

### Step 1 — closure of {A,E}

```
  {A,E}+ := {A, E}

    A → BC    A ∈ set        ─► add B, C      {A, B, C, E}
    B → D     B ∈ set        ─► add D         {A, B, C, D, E}
    CE → DG   C,E ∈ set      ─► add D, G      {A, B, C, D, E, G}
    D → CG    nothing new

  {A,E}+ = {A,B,C,D,E,G} = R        ⇒ {A,E} is a SUPERKEY ✓
```

### Step 2 — minimality

```
  {A}+ := {A}
    A → BC   ─► {A,B,C}
    B → D    ─► {A,B,C,D}
    D → CG   ─► {A,B,C,D,G}
    CE → DG  ─► E missing, cannot fire
  {A}+ = {A,B,C,D,G}        E is UNREACHABLE  ⇒ not a superkey ✓

  {E}+ := {E}
    no FD has a left side contained in {E}
  {E}+ = {E}                ⇒ not a superkey ✓

  Neither proper subset works  ⇒  {A,E} is MINIMAL  ⇒  CANDIDATE KEY ✓
```

### The 10-second route

```
  Which attributes appear on NO right-hand side of F?

      RHS attributes seen:  B C (from A→BC), D (from B→D),
                            D G (from CE→DG), C G (from D→CG)
      ⇒ RHS set = {B, C, D, G}
      ⇒ A and E appear on NO right-hand side

  Unreachable attributes must be in EVERY candidate key.
  {A,E}+ = R already, so {A,E} is the UNIQUE candidate key.   ✓ True
```

## Q4 — Closures and minimal covers ✅ two statements

**Mark these two:**

```
  ✅ "The closure of a superkey is the entire relation"

       Direct from the definition: a superkey functionally determines
       every attribute, so S+ = all attributes of R.

  ✅ "If G = {AB → C} is a minimal cover of F then B → C ∉ F"

       Suppose B → C ∈ F. Then:
         • B → C ∈ F+, but G+ does not contain B → C
           (AB → C does not imply B → C) ⇒ G ≢ F, contradiction
         • and A would be EXTRANEOUS on the left of AB → C,
           breaking the minimal-cover condition on left sides
       Either argument settles it.
```

**Leave these two:**

```
  ✗ "R(A,B,C) with A as primary key and no other dependency ⇒
      C = {A → BC} is the minimal cover of any dependency set in R"

       A minimal cover requires a SINGLE attribute on each right-hand side.

           {A → BC}        ✗ not canonical
           {A → B, A → C}  ✓ the actual minimal cover

       The phrase "of ANY dependency set defined in R" is also far too
       strong — a cover is relative to one specific F.

  ✗ "Given F and its minimal cover M, all dependencies in M are also in F"

       M only has to be EQUIVALENT to F (same closure), not a subset.

           F = { A → BC }
           M = { A → B , A → C }
           neither member of M appears in F        ⇒ FALSE
```

```
  ┌──────────────────────────────────────────────────────────────────────┐
  │  MINIMAL COVER CHECKLIST                                              │
  │    (1) every RHS is a SINGLE attribute                                │
  │    (2) no FD is redundant (removable)                                  │
  │    (3) no LHS attribute is extraneous                                  │
  │  and equivalence means SAME CLOSURE, not shared membership.            │
  └──────────────────────────────────────────────────────────────────────┘
```

## Q5 — Decomposing the MMO session log ✅ **already in 2NF**

```
  LOGGED_SESSIONS(USERID, GAME_SERVER, Session_Start_TIME,
                  Session_IP, Session_Country, Session_City)
  PK = (USERID, GAME_SERVER)
```

**Answer: "No need to decompose this further, it is already in 2NF."**

### Why

```
  A 2NF violation requires a NON-PRIME attribute determined by a
  PROPER SUBSET of the candidate key. The only proper subsets here are:

      {USERID}        ─► does it determine anything?
      {GAME_SERVER}   ─► does it determine anything?

  The scenario text answers both, deliberately:

    "players join ANY server of their choice
     from ANY location (NO LIMITATIONS)
     at ANY time"

      ⇒ a user is not tied to one location or one server
      ⇒ a server is not tied to one location
      ⇒ NEITHER subset determines Start_TIME, IP, Country or City

  No partial dependency exists  ⇒  2NF already holds.   ✓
```

### The trap

```
  Session_City → Session_Country   IS a real dependency.

      City  = Stockholm  ⇒  Country = Sweden     always

  But both attributes are NON-PRIME, so this is a TRANSITIVE dependency:

      (USERID, GAME_SERVER) ──► Session_City ──► Session_Country
                                 └─ non-prime, not a superkey ─┘

  ⇒ it violates 3NF, NOT 2NF.
```

```
  ┌──────────────────────────────────────────────────────────────────────┐
  │  The third option performs exactly the right decomposition           │
  │  — SESSION_LOCATION(Session_City, Session_Country) —                 │
  │  but for the WRONG NORMAL FORM. It is a 3NF fix offered as a 2NF     │
  │  fix. That is the whole question.                                    │
  │                                                                      │
  │  Options two and four are worse: they invent a dependency from       │
  │  (time, IP) to location, which the scenario never states.            │
  └──────────────────────────────────────────────────────────────────────┘
```

## Q6 — Partial requirements for 3NF ✅ three statements

**Mark these three:**

| Statement | Belongs to | Why it is a 3NF requirement |
|---|---|---|
| ✅ no multi-valued attributes | 1NF | 3NF ⇒ 2NF ⇒ 1NF |
| ✅ no transitive dependencies | 3NF | the defining condition |
| ✅ no partial dependencies to a candidate key | 2NF | 3NF ⇒ 2NF |

**Leave this one:**

```
  ✗ "the table contains no multiple overlapping candidate keys"

      Not a requirement at ANY of 1NF/2NF/3NF.
      Overlapping candidate keys are perfectly legal in 3NF — they are
      the situation in which 3NF and BCNF can diverge, which is a
      separate matter entirely.

      Classic example:
          R(K, L, M), candidate keys {K,L} and {K,M}, FD M → L
          overlapping keys (both contain K)
          3NF holds (L is prime), BCNF fails (M is not a superkey)
```

### Why the nesting matters

```
  3NF ⇒ 2NF ⇒ 1NF

  So "a partial requirement for 3NF" includes EVERYTHING that 1NF and
  2NF require. The question says "partial requirement" precisely to
  signal that lower-form conditions count.

      1NF condition ─┐
      2NF condition ─┼──► all are partial requirements for 3NF
      3NF condition ─┘
```

---

# Part III — Cheat Sheet

### Final answers

| Q | Answer |
|---|---|
| 1 | **False** — `X → Y` does not give `Y → X` |
| 2 | **`R → R`** (reflexivity) |
| 3 | **True** — `{A,E}+ = R`, and neither `{A}` nor `{E}` is a superkey |
| 4 | **closure of a superkey is the entire relation** + **`B → C ∉ F`** |
| 5 | **already in 2NF** — `City → Country` is a 3NF defect, not 2NF |
| 6 | **no multi-valued attributes** + **no transitive dependencies** + **no partial dependencies** |

### Rules worth memorising

```
  1.  X → Y means SAME X ⇒ SAME Y. It never implies Y → X.
  2.  Attribute order in a schema header carries no meaning.
  3.  Reflexivity: Y ⊆ X ⇒ X → Y. So X → X and R → R always hold.
  4.  Superkey: S+ = all attributes. Candidate key: superkey + MINIMAL.
  5.  An attribute on no RHS must be in EVERY candidate key.
  6.  Minimal cover: single-attribute RHS, no redundant FD, no extraneous LHS attr.
  7.  Equivalence means SAME CLOSURE, not shared membership.
  8.  A PARTIAL dependency needs a COMPOSITE candidate key.
  9.  2NF/3NF are stated over NON-PRIME attributes only.
 10.  Partial dep ⇒ 2NF defect.  Transitive dep ⇒ 3NF defect.
 11.  3NF ⇒ 2NF ⇒ 1NF, so lower-form conditions are 3NF requirements too.
 12.  Overlapping candidate keys are legal in 3NF (they break BCNF, not 3NF).
```

### Procedure — find all candidate keys

```
  1. Collect attributes appearing on NO right-hand side  ─► call them CORE.
     CORE must be inside every candidate key.
  2. Compute CORE+.  If CORE+ = R, then CORE is the UNIQUE candidate key. Done.
  3. Otherwise add one attribute at a time to CORE and recompute the closure.
  4. Keep every set whose closure is R and that has no superkey proper subset.
```

### Procedure — classify a normal-form defect

```
  For each non-trivial FD  X → A  with A NON-PRIME:

      X ⊊ some candidate key?         ─► PARTIAL      ─► 2NF violated
      X not a superkey, X ⊄ any key?  ─► TRANSITIVE   ─► 3NF violated
      X a superkey?                   ─► no defect

  If A is PRIME, 2NF and 3NF are both satisfied by that FD
  (but BCNF may still fail if X is not a superkey).
```
