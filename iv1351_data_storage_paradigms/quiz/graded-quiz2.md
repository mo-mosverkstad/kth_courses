# Graded Quiz 2 — Functional Dependencies, Covers & Normal Forms

9 questions. **Three were answered wrongly: Q3, Q6, Q9.**

| Q | Topic | Status |
|---|---|---|
| Q1 | FDs "possible" for a given instance | ✅ |
| Q2 | combining FDs by augmentation | ✅ |
| Q3 | single-attribute keys ⇒ 2NF? | ❌ answered **True**, key says **False** |
| Q4 | adding FDs to a minimal cover | ✅ |
| Q5 | covers and equivalence of F, G, W | ✅ |
| Q6 | normal forms with overlapping candidate keys | ❌ answered **"R is in 2NF" + "R is in 1NF"**, key says **"R cannot be in 2NF" + "R cannot be in 3NF" + "R is in 1NF"** |
| Q7 | decomposing STUDENT | ✅ |
| Q8 | one correct statement about normal forms | ✅ |
| Q9 | FD definition, normalization, Heath's theorem | ❌ answered **all three**, key says **not all three** |

> ⚠️ **Read [Part III](#part-iii--the-three-mistakes-in-depth) carefully.** Q3 and Q6
> both hinge on *which definition of "partial dependency" the course uses*, and that
> definition is stricter than the one in Elmasri. Q9 is flagged as needing confirmation.

---

## Table of Contents

- [Part I — Concepts You Need](#part-i--concepts-you-need)
  - [1. FDs Against an Instance vs a Schema](#1-fds-against-an-instance-vs-a-schema)
  - [2. Armstrong's Axioms and Closure](#2-armstrongs-axioms-and-closure)
  - [3. Covers and Equivalence](#3-covers-and-equivalence)
  - [4. Prime Attributes and the Two Readings of 2NF](#4-prime-attributes-and-the-two-readings-of-2nf)
  - [5. The Normal Forms](#5-the-normal-forms)
  - [6. Lossless Decomposition and Heath's Theorem](#6-lossless-decomposition-and-heaths-theorem)
- [Part II — Question by Question](#part-ii--question-by-question)
- [Part III — The Three Mistakes In Depth](#part-iii--the-three-mistakes-in-depth)
- [Part IV — Cheat Sheet](#part-iv--cheat-sheet)

---

# Part I — Concepts You Need

## 1. FDs Against an Instance vs a Schema

Two very different questions get asked about functional dependencies:

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │ "Does X → Y HOLD in this schema?"                                        │
  │     a constraint on ALL legal instances. You cannot verify it from data. │
  │                                                                          │
  │ "Is X → Y POSSIBLE given this instance?"                                 │
  │     a consistency check against ONE table. You CAN verify it:            │
  │     the instance must not contain a counterexample.                      │
  └──────────────────────────────────────────────────────────────────────────┘
```

### Testing "possible" against an instance

```
  X → Y is POSSIBLE for instance r  iff
      there is NO pair of tuples that AGREE on X but DIFFER on Y.

  PROCEDURE
  ─────────────────────────────────────────────────────────
  1. Group the rows by their X value.
  2. Any group of size 1 can never produce a counterexample.
  3. For groups of size ≥ 2, check that Y is constant inside the group.
  4. One violating group ⇒ the FD is impossible.
```

```
  SHORTCUT: if every X value in the instance is DISTINCT, then X → anything
            is possible, because no two rows ever agree on X.
```

## 2. Armstrong's Axioms and Closure

```
  REFLEXIVITY     Y ⊆ X        ⇒  X → Y
  AUGMENTATION    X → Y        ⇒  XZ → YZ
  TRANSITIVITY    X → Y, Y → Z ⇒  X → Z

  DECOMPOSITION   X → YZ       ⇒  X → Y and X → Z
  UNION           X → Y, X → Z ⇒  X → YZ
```

### Combining independent FDs

```
  F = { X → Z , W → Y }    Does {X,W} → {Z,Y} follow?

  BY CLOSURE
      {X,W}+ := {X,W}
        X → Z  ─► {X,W,Z}
        W → Y  ─► {X,W,Z,Y}
      {Z,Y} ⊆ {X,W}+        ⇒ YES ✓

  BY AXIOMS
      X → Z   ──augment by W──►  XW → ZW  ──decompose──►  XW → Z
      W → Y   ──augment by X──►  XW → XY  ──decompose──►  XW → Y
      union                   ──►  XW → ZY                       ✓
```

### The closure algorithm

```
  X+ := X
  repeat
      for each V → W in F:   if V ⊆ X+ then X+ := X+ ∪ W
  until no change
```

## 3. Covers and Equivalence

```
  F ⊨ G    "F covers G"      every FD in G is in F+
  F ≡ G    "equivalent"      F ⊨ G and G ⊨ F,  i.e.  F+ = G+
```

### How to compare two FD sets fast

```
  1. Identify every DETERMINANT (left-hand side) appearing in either set.
  2. Compute its closure under F, and under G.
  3. Build a small table of closures.
  4. Any difference ⇒ not equivalent, and the table tells you which
     direction fails.
```

```
  THE FASTEST DISQUALIFIER
  ──────────────────────────────────────────────────────────────────
  If an attribute appears ANYWHERE in F but NOWHERE in G, then G
  cannot possibly derive any FD that produces it. One scan for
  "which letters occur at all" often settles the question.
```

### Minimal cover

```
  (1) single attribute on every RHS
  (2) no removable FD
  (3) no extraneous LHS attribute
```

Adding FDs to a cover can destroy minimality but **never** coverage:

```
  G is a minimal cover of F   ⇒  G+ = F+
  add any D                   ⇒  (G ∪ D)+ ⊇ G+ = F+
  ⇒ (G ∪ D)  ALWAYS still covers F.  Coverage is monotone.
```

## 4. Prime Attributes and the Two Readings of 2NF

```
  PRIME      attribute belongs to SOME candidate key
  NON-PRIME  attribute belongs to NO candidate key
```

**This course uses a stricter reading of "partial dependency" than Elmasri.** The
difference decides Q3 and Q6, so both are spelled out here.

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │ READING A — "textbook" / Elmasri (GLOBAL primeness)                      │
  │                                                                          │
  │   2NF is violated iff some NON-PRIME attribute (prime = in ANY           │
  │   candidate key) is determined by a proper subset of a candidate key.    │
  │                                                                          │
  │   An attribute that appears in ANY candidate key is exempt forever.      │
  ├──────────────────────────────────────────────────────────────────────────┤
  │ READING B — this course (PER-KEY / relative primeness)                   │
  │                                                                          │
  │   2NF is violated iff, for SOME candidate key C, an attribute OUTSIDE C  │
  │   is determined by a proper subset of C.                                 │
  │                                                                          │
  │   Primeness is judged RELATIVE TO THE KEY BEING CHECKED.                 │
  └──────────────────────────────────────────────────────────────────────────┘
```

```
  WHERE THEY DIVERGE — overlapping candidate keys

    R(K, L, M),  C1 = {K,L},  C2 = {K,M},  FD  M → L

    Reading A:  L ∈ C1 ⇒ L is PRIME ⇒ M → L is exempt ⇒ 2NF HOLDS
    Reading B:  check C2 = {K,M}:  M ⊊ C2  and  L ∉ C2
                ⇒ L is determined by PART of C2 ⇒ PARTIAL ⇒ 2NF FAILS
```

Because 3NF requires 2NF, Reading B also fails 3NF for the same relation. Use Reading B
on this course's quizzes.

## 5. The Normal Forms

```
  1NF   atomic values only
  2NF   1NF + no partial dependency
  3NF   2NF + no transitive dependency
        (every non-trivial X → A has X a superkey OR A prime)
  BCNF  3NF + every determinant is a superkey

  BCNF ⇒ 3NF ⇒ 2NF ⇒ 1NF
```

```
  DIAGNOSING A DEFECT — for each non-trivial  X → A

      X ⊊ some candidate key, A outside that key   ─► PARTIAL    ─► 2NF ✗
      X not a superkey and X ⊄ any key             ─► TRANSITIVE ─► 3NF ✗
      X is a superkey                              ─► no defect
```

```
  STRUCTURAL FACT
  A partial dependency needs a COMPOSITE candidate key, because a
  single-attribute key has no proper non-empty subset.
```

### Fixing a transitive dependency

```
  STUDENT(ID, NAME, CITY_CODE, CITY_NAME)       key = {ID}
      ID → NAME, ID → CITY_CODE, CITY_CODE → CITY_NAME
      ID ──► CITY_CODE ──► CITY_NAME            transitive ⇒ 3NF ✗

  CORRECT FIX — move the dependent pair out, leave the determinant behind:
      STUDENT  (ID, NAME, CITY_CODE)            key = {ID}        ✓ 3NF
      CITY_INFO(CITY_CODE, CITY_NAME)           key = {CITY_CODE} ✓ 3NF

  WRONG FIX — dragging ID along:
      CITY_INFO(ID, CITY_CODE, CITY_NAME)
          key {ID,CITY_CODE} ⇒ CITY_CODE → CITY_NAME is now PARTIAL ⇒ 2NF ✗
          key {ID}           ⇒ the transitive dependency survives  ⇒ 3NF ✗
      either way the defect is preserved, not removed
```

## 6. Lossless Decomposition and Heath's Theorem

```
  A decomposition of R into R_1, R_2 is LOSSLESS (nonadditive) iff
      R = π_{R_1}(R) ⋈ π_{R_2}(R)
  i.e. rejoining gives back exactly R — no spurious tuples.
```

### Heath's theorem

```
  COURSE FORMULATION
      Given any FD  X → Y  of R(A_1, ..., A_n), the decomposition into
          R_1 = X ∪ Y
          R_2 = R − Y
      is guaranteed to be LOSSLESS.

  FOR R(X, Y, Z):   R_1 = {X,Y}        R_2 = R − Y = {X,Z}
```

```
  WHY THE FD IS WHAT MAKES IT WORK

      The two fragments share X. On rejoining, each X value pulls in
      exactly ONE Y value (because X → Y) — so no row can be paired
      with a Y it did not originally have.

      Without X → Y the shared X could map to several Y values and the
      join would manufacture combinations that never existed.
```

```
  NOTE the two requirements:
      • the shared attribute set must be the DETERMINANT X
      • the dependent attributes Y are removed from the OTHER fragment

      R_1 = π_{X,Y}   R_2 = π_{X,Z}    ✓ lossless
      R_1 = π_{X,Y}   R_2 = π_{Y,Z}    ✗ shares Y, not X — not guaranteed
```

### Normalization as decomposition

```
  Reaching 1NF      ─► FLATTENING (expand multi-valued attributes,
                       split composite attributes). Not a decomposition.
  Going BEYOND 1NF  ─► DECOMPOSITION into projections, which must be
                       lossless; dependency preservation is a second,
                       separate goal.
```

---

# Part II — Question by Question

---

## Q1 — Which FDs are "possible"? ✅

**Answer: `D → {B,E,A}`, `A → E`, `B → {A,D}`**

```
  row │   A    │     B      │ D │   E
  ────┼────────┼────────────┼───┼───────
   1  │  3234  │ 64.95685   │ 4 │ &%€&
   2  │     3  │ 33.43222   │ 2 │ &%€&
   3  │   765  │ 94.23422   │ 5 │ #%%%
   4  │   765  │ 24.33322   │ 0 │ #%%%
```

```
  D → {B,E,A}   ✅  D values 4, 2, 5, 0 are ALL DISTINCT.
                    No two rows agree on D ⇒ no counterexample possible.

  B → {A,D}     ✅  B values all distinct ⇒ same reasoning.

  A → E         ✅  only repeated A is 765 (rows 3 and 4).
                    Both have E = #%%%  ⇒ consistent.

  E → A         ✗  rows 1 and 2 share E = &%€&
                    but A = 3234 vs 3                ⇒ VIOLATION

  E → B         ✗  rows 1 and 2 share E = &%€&
                    but B = 64.95685 vs 33.43222      ⇒ VIOLATION
```

```
  THE SHORTCUT
  ───────────────────────────────────────────────────────────────
  A column with all-distinct values can determine ANYTHING in
  this instance. D and B qualify immediately, which disposes of
  two of the five options with no further work.

  E is the only column with duplicates (two groups of two), so E
  on the left is the only place a violation can live. Check those
  two rows and you are done.
```

## Q2 — Does `{X,W} → {Z,Y}` follow? ✅ **True**

```
  F = { X → Z , W → Y }

  CLOSURE
      {X,W}+ := {X, W}
        X → Z   ─►  {X, W, Z}
        W → Y   ─►  {X, W, Z, Y}
      {Z,Y} ⊆ {X,W}+        ⇒  {X,W} → {Z,Y} ∈ F+     ✓

  AXIOMS
      X → Z  ─augment W─►  XW → ZW  ─decompose─►  XW → Z
      W → Y  ─augment X─►  XW → XY  ─decompose─►  XW → Y
      union                                     XW → ZY   ✓
```

Combining the left sides of independent FDs and taking the union of their right sides is
always sound.

## Q3 — Single-attribute keys ⇒ 2NF? ❌ **answered True, key says False**

> Every 1NF relation that has no composite keys (all candidate keys have a single
> attribute) is also in 2NF.

**Official answer: False.** My answer of True was marked wrong.

### The argument I gave (Reading A)

```
  A 2NF violation needs a non-prime attribute determined by a PROPER SUBSET
  of a candidate key. If every candidate key is a single attribute {K},
  its only proper subset is ∅. So no partial dependency can exist.

  ⇒ 1NF + single-attribute keys ⇒ 2NF              "True"
```

This is the standard textbook result, and it is why the answer felt safe.

### Why the key says False

Two defensible routes, neither of which I considered:

```
  ROUTE 1 — the ∅ → A edge case (rigorous counterexample)

      Elmasri defines 2NF via FULL functional dependency:
          X → Y is FULL iff removing ANY attribute from X breaks it.

      For a single-attribute key K and non-prime A:
          remove K from the left side ⇒ what remains is ∅ → A
          ∅ → A holds exactly when A is CONSTANT across all tuples

      If some non-prime attribute is constant, then K → A is NOT full,
      it is PARTIAL, and 2NF fails despite the single-attribute key.

          Account(ID, Name, Currency)   key {ID}, every row Currency='SEK'
          ∅ → Currency holds ⇒ ID → Currency is partial ⇒ 2NF ✗

      One counterexample is enough to falsify a statement beginning
      "EVERY 1NF relation ...".

  ROUTE 2 — the word "EVERY"

      Universally quantified claims about normal forms are false as soon
      as one pathological schema exists. The examiner is testing whether
      you treat "every" as a real quantifier rather than a figure of speech.
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │ ⚠️  HONEST CAVEAT                                                         │
  │                                                                          │
  │ The mainstream formulation of this result — "a relation whose every      │
  │ key is a single attribute is automatically in 2NF" — appears in most     │
  │ textbooks as TRUE. The key for this quiz says FALSE.                     │
  │                                                                          │
  │ The ∅ → A analysis above is the only rigorous justification I can        │
  │ construct for FALSE. If you want certainty about the examiner's intent,  │
  │ check the lecture definition of "full functional dependency" — if it     │
  │ permits removing the last attribute from the left side, FALSE follows.   │
  │                                                                          │
  │ For exam purposes: answer FALSE on this course.                          │
  └──────────────────────────────────────────────────────────────────────────┘
```

## Q4 — Does `(G ∪ D)` still cover F? ✅ **False**

> Given G, the minimal cover of F, and some other FD D, then `(G ∪ D)` might not
> necessarily cover F, i.e. `(G ∪ D)+ ⊨ F` is **not** guaranteed.

**False** — it *is* always guaranteed.

```
  G is a minimal cover of F   ⇒   G+ = F+   ⇒   G already covers F

  Adding anything can only GROW the closure:

      G ⊆ (G ∪ D)        ⇒        G+ ⊆ (G ∪ D)+

  and G+ = F+, therefore

      F+ ⊆ (G ∪ D)+      ⇒        (G ∪ D)+ ⊨ F       ALWAYS ✓
```

```
  COVERAGE IS MONOTONE — more FDs can never derive less.

  What extra FDs DO cost you is MINIMALITY:

      G       = { A → B , A → C }          minimal cover of {A → BC}
      G ∪ {A → BC}                         still covers F ✓
                                           but no longer minimal (redundant) ✗
```

## Q5 — Comparing F, G and W ✅

**Answer: `W+ ⊨ G`, `F+ ⊨ G`, and "F and W are equivalent".**

```
  F = { A → {C,D} ,  E → {A,H} }
  G = { A → C , {A,C} → D , E → {A,D} }
  W = { A → D , {A,D} → C , E → {A,H} }
```

### Closure table

| | A+ | E+ |
|---|---|---|
| **F** | {A,C,D} | {A,C,D,E,H} |
| **G** | {A,C,D} | {A,C,D,E} |
| **W** | {A,C,D} | {A,C,D,E,H} |

```
  THE DECISIVE OBSERVATION

      H appears NOWHERE in G.
      ⇒ G can never derive E → H
      ⇒ G's E+ stops at {A,C,D,E}
      ⇒ G is strictly WEAKER than F and W
```

### Verdicts

```
  ✅ F+ ⊨ G          check each member of G against F+:
                        A → C           from A → {C,D}            ✓
                        {A,C} → D       from A → D + augmentation  ✓
                        E → {A,D}       E → A, then A → D          ✓

  ✅ W+ ⊨ G          A → C      W's A+ = {A,C,D}                   ✓
                        {A,C} → D  from A → D                       ✓
                        E → {A,D}  W's E+ ⊇ {A,D}                   ✓

  ✅ F ≡ W           MUTUAL coverage:
                        W ⊆ F+ : A → D and {A,D} → C both follow from
                                 A → {C,D};  E → {A,H} is shared
                        F ⊆ W+ : A+ = {A,C,D} gives A → {C,D};
                                 E → {A,H} is shared

  ✗  F ≡ G          fails: F derives E → H, G cannot
  ✗  G ≡ W          fails: W derives E → H, G cannot
```

Both equivalence failures are in the **same direction**, caused by the single missing
attribute H — worth noticing, because it means one observation answers two options.

## Q6 — Normal forms with overlapping candidate keys ❌

```
  R(K, L, M)   no multi-valued attributes
  candidate keys  C1 = {K,L}   C2 = {K,M}
  FDs  {K,L} → M ,  M → L
```

| Option | My answer | **Official** |
|---|---|---|
| R cannot be in 2NF | ✗ | ✅ **mark** |
| R is in 2NF | ✅ marked | ✗ |
| we can derive `M → {K,L}` | ✗ | ✗ |
| R cannot be in 3NF | ✗ | ✅ **mark** |
| R is in 1NF | ✅ marked | ✅ |

**So the official answer is: "R cannot be in 2NF", "R cannot be in 3NF", "R is in 1NF".**

### Where I went wrong

```
  MY REASONING (Reading A — global primeness)

      prime attributes:  K ∈ C1 and C2
                         L ∈ C1
                         M ∈ C2
      ⇒ ALL THREE attributes are prime
      ⇒ there are NO non-prime attributes
      ⇒ 2NF and 3NF are satisfied VACUOUSLY

      and for 3NF specifically: M → L has a non-superkey left side,
      but L is prime, which 3NF explicitly permits.
      ⇒ "the textbook 3NF-but-not-BCNF shape"
```

### The course's reasoning (Reading B — per-key primeness)

```
  Check EACH candidate key separately, judging primeness RELATIVE to it.

  Against C2 = {K, M}:

          ┌──── candidate key C2 ────┐
          │    K          M          │
          │               │          │
          │               └──► L     │    L is OUTSIDE C2
          └──────────────────────────┘

      M ⊊ C2            a PROPER SUBSET of the candidate key
      M → L             given
      L ∉ C2            so relative to C2, L is a non-key attribute

      ⇒ L depends on PART of candidate key C2
      ⇒ PARTIAL DEPENDENCY  ⇒  2NF VIOLATED      ⇒ "R cannot be in 2NF" ✓

  And because  3NF ⇒ 2NF :

      2NF fails  ⇒  3NF fails                     ⇒ "R cannot be in 3NF" ✓
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  THE DIFFERENCE IN ONE LINE                                              │
  │                                                                          │
  │  Reading A: L is in SOME candidate key, so it is prime and exempt.       │
  │  Reading B: L is not in THIS candidate key, so for this check it counts  │
  │             as a dependent attribute — and M is only part of the key.    │
  │                                                                          │
  │  With NON-overlapping keys the two readings agree. They diverge only     │
  │  when candidate keys OVERLAP, which is exactly what this question        │
  │  constructs (both keys contain K).                                       │
  └──────────────────────────────────────────────────────────────────────────┘
```

### The one option that is unambiguously wrong either way

```
  "we can derive M → {K,L}"      ✗

      M+ := {M}
        M → L        ─► {M, L}
        {K,L} → M    ─► needs K, which is absent; cannot fire
      M+ = {M, L}

      K is UNREACHABLE from M  ⇒  M → K does not hold  ⇒  M → {K,L} ✗
```

And **R is in 1NF** ✓ is given directly by "no multi-valued attributes".

## Q7 — Decomposing STUDENT ✅

```
  STUDENT(ID, NAME, CITY_CODE, CITY_NAME)
  sole candidate key {ID}
  FDs:  ID → NAME ,  ID → CITY_CODE ,  CITY_CODE → CITY_NAME
```

**Marked (both correct):**

```
  ✅ "decomposition into STUDENT(ID, NAME, CITY_CODE)
       and CITY_INFO(CITY_CODE, CITY_NAME) is in 2NF"

       both fragments have SINGLE-attribute keys ({ID} and {CITY_CODE})
       ⇒ no proper non-empty subset of a key exists
       ⇒ no partial dependency possible
       they are in fact in 3NF, which makes the weaker 2NF claim true too

  ✅ "STUDENT is in 1NF"
```

**Left unmarked (all correct to skip):**

```
  ✗ "STUDENT is not in 2NF"
       {ID} is a single attribute, so STUDENT IS in 2NF.

  ✗ "STUDENT is in 3NF"
       ID ──► CITY_CODE ──► CITY_NAME  is TRANSITIVE.
       CITY_CODE is not a superkey and CITY_NAME is not prime ⇒ 3NF ✗
       This is the one genuine defect in the original schema.

  ✗ "decomposition into STUDENT(ID,NAME,CITY_CODE)
       and CITY_INFO(ID, CITY_CODE, CITY_NAME) is in 3NF"

       dragging ID into the second fragment preserves the problem:
         read with key {ID,CITY_CODE} ⇒ CITY_CODE → CITY_NAME is PARTIAL ⇒ 2NF ✗
         read with key {ID}           ⇒ the transitive dependency survives ⇒ 3NF ✗
       either way, not 3NF.
```

```
  THE PRINCIPLE
  ──────────────────────────────────────────────────────────────────
  To remove a transitive dependency KEY ──► X ──► A, create a NEW
  relation (X, A) and leave X behind in the original as a foreign key.
  Carrying the original key into the new fragment removes nothing.
```

## Q8 — One correct statement ✅

**`In 2NF functional dependence on key parts is only a problem in relation schemas with composite keys.`**

```
  ✅ chosen — a "key part" is a PROPER SUBSET of a candidate key, which
     exists only when the key has two or more attributes. With a
     single-attribute key there is nothing to be partially dependent on.
```

```
  ✗ "1NF can only be resolved through decomposition to multiple relations"
       There are three standard remedies for a multi-valued attribute:
         (a) expand it into the key and add rows (flattening)
         (b) split a composite attribute into atomic columns, same relation
         (c) move it to a separate relation
       Only (c) is decomposition, so "only" is false.

  ✗ "The lower the normal form the less level of anomalies and redundancy"
       Exactly backwards. Higher normal forms REDUCE anomalies.

  ✗ "Violations of 1NF can be detected through a given set of FDs"
       1NF is about ATOMICITY of attribute domains. FDs describe value
       dependencies between attributes and say nothing about whether a
       single value is itself a set or a composite. Not detectable from F.
```

## Q9 — FD definition, normalization, Heath's theorem ❌ **answered all three**

> Mark all statements that are correct.
> 1. If `X → Y` in `R(X,Y,…)` then for any two tuples `t_1, t_2` in any instance:
>    if `π_X t_1 = π_X t_2` then `π_Y t_1 = π_Y t_2`
> 2. Normalizing a relation schema S beyond 1NF means replacing relations in S by
>    lossless decompositions.
> 3. Based on Heath's theorem, `R(X,Y,Z)` satisfying `X → Y` can always be no-loss
>    decomposed into `R1 = π_{X,Y}(R)` and `R2 = π_{X,Z}(R)`.

**I marked all three; the key says not all three are correct.**

### Statement 1 — unambiguously correct ✅

```
  "if they agree on X then they agree on Y, in ANY instance"
  is verbatim the formal definition of a functional dependency.
  The "any instance" quantifier is what makes it a SCHEMA constraint
  rather than an observation about one table.
```

### Statement 2 — correct as a description ✅

```
  2NF, 3NF and BCNF are all reached by DECOMPOSITION into projections,
  and the nonadditive (lossless) join property is mandatory so that
  rejoining produces no spurious tuples.

  The phrase "BEYOND 1NF" is doing real work: reaching 1NF itself is
  FLATTENING, not decomposition. By excluding 1NF the statement
  sidesteps its own counterexample.
```

### Statement 3 — the flagged one

```
  AS WORDED, this matches the standard statement of Heath's theorem:

      course formulation :  R_1 = X ∪ Y        R_2 = R − Y
      for R(X,Y,Z)       :  R_1 = {X,Y}        R_2 = {X,Z}
      quiz statement     :  R1 = π_{X,Y}(R)    R2 = π_{X,Z}(R)
                            └──────── identical ────────┘
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │ ⚠️  THIS ONE NEEDS CONFIRMATION                                           │
  │                                                                          │
  │ Your notes mark the Heath item as the incorrect one, but the wording in  │
  │ the quiz reduces to exactly the course's own formulation of the theorem. │
  │ I cannot reconstruct a sound reason for calling it false.                │
  │                                                                          │
  │ Two possibilities:                                                       │
  │   (a) the intended false statement is #2, on the grounds that 3NF can    │
  │       also be reached by SYNTHESIS from a minimal cover rather than by   │
  │       decomposition, so "normalizing means replacing by decompositions"  │
  │       is not the whole story; or                                         │
  │   (b) the examiner objects to the absolute "ALWAYS" in #3.               │
  │                                                                          │
  │ What IS certain: statement 1 is correct, and exactly two of the three    │
  │ should be marked. Check the official key for which two.                  │
  └──────────────────────────────────────────────────────────────────────────┘
```

### Heath's theorem — the part that is worth knowing regardless

```
  R(X, Y, Z) with X → Y

      R_1 = π_{X,Y}(R)        R_2 = π_{X,Z}(R)
                  └── shared attribute is X, the DETERMINANT ──┘

  WHY IT IS LOSSLESS
      rejoining on X: each X value carries exactly ONE Y value
      (that is what X → Y guarantees), so no row can acquire a Y
      it did not originally have.

  WHY THE DETERMINANT MUST BE SHARED
      R_1 = π_{X,Y}   R_2 = π_{Y,Z}      ✗ shares Y, not X
      one Y value may correspond to MANY X values, so the join
      manufactures spurious (X,Z) pairings.
```

---

# Part III — The Three Mistakes In Depth

All three mistakes share a root cause: **I applied the mainstream textbook formulation
where the course uses a stricter or narrower one.**

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │ Q3 + Q6 — THE DEFINITION OF "PARTIAL DEPENDENCY"                         │
  │                                                                          │
  │ I used:  primeness is GLOBAL — an attribute in ANY candidate key is      │
  │          exempt from the 2NF/3NF conditions forever.                     │
  │                                                                          │
  │ Course:  primeness is PER-KEY — when checking candidate key C, any       │
  │          attribute outside C counts as dependent, and any proper subset  │
  │          of C counts as a key part.                                      │
  │                                                                          │
  │ Consequence on Q6: M → L with M ⊊ {K,M} and L ∉ {K,M} is a partial       │
  │ dependency, so 2NF fails and 3NF fails with it. Under my reading both    │
  │ held vacuously because every attribute was prime.                        │
  ├──────────────────────────────────────────────────────────────────────────┤
  │ Q9 — OVER-MARKING A "MARK ALL CORRECT" QUESTION                          │
  │                                                                          │
  │ Three plausible statements, and I marked all three. On this paper the    │
  │ answer was two. Marking everything that "looks right" is the             │
  │ characteristic failure mode of this question type.                       │
  └──────────────────────────────────────────────────────────────────────────┘
```

### Why the Q6 shape is a deliberate construction

```
  R(K,L,M) with C1={K,L}, C2={K,M} and M → L is not an accident.

  It is the minimal schema where:
      • candidate keys OVERLAP (both contain K)
      • a determinant (M) is a PROPER SUBSET of one key
      • its dependent (L) is INSIDE the other key

  That is precisely the configuration where the two readings of 2NF
  disagree. The examiner built the question on the disagreement, so
  the reading you use decides the answer.
```

### Checklist for this course's normalization questions

1. **List all candidate keys first**, then check each one *separately*.
2. For each candidate key C, ask: **does a proper subset of C determine anything
   outside C?** If yes → 2NF fails, and therefore 3NF too.
3. **Do not grant a global exemption** just because an attribute appears in some other
   candidate key.
4. **Overlapping candidate keys are the warning sign.** If two keys share attributes,
   expect the question to turn on exactly that.
5. On "mark all correct", **look for the one that is subtly over-stated** — "only",
   "always", "every" — rather than assuming a generous answer set.

---

# Part IV — Cheat Sheet

### Final answers

| Q | Answer |
|---|---|
| 1 | `D → {B,E,A}` · `A → E` · `B → {A,D}` |
| 2 | **True** |
| **3** | **False** ⚠️ (see the caveat — I answered True) |
| 4 | **False** — coverage is monotone, always guaranteed |
| 5 | `W+ ⊨ G` · `F+ ⊨ G` · F ≡ W |
| **6** | **R cannot be in 2NF · R cannot be in 3NF · R is in 1NF** (I answered "R is in 2NF" + "R is in 1NF") |
| 7 | CITY_INFO(CITY_CODE, CITY_NAME) decomposition is in 2NF · STUDENT is in 1NF |
| 8 | key parts are only a problem with composite keys |
| **9** | **two of the three**, not all three ⚠️ (statement 1 is certainly correct) |

### Rules worth memorising

```
  1.  "Possible FD for an instance" = no two rows agree on LHS and differ on RHS.
  2.  A column with ALL-DISTINCT values can determine anything in that instance.
  3.  Combine independent FDs: X→Z and W→Y give XW→ZY.
  4.  Coverage is MONOTONE: adding FDs never loses coverage, only minimality.
  5.  Equivalence = SAME CLOSURE, checked in BOTH directions.
  6.  An attribute occurring in F but not in G means G cannot derive it.
  7.  Minimal cover: single-attribute RHS, no redundant FD, no extraneous LHS attr.
  8.  ON THIS COURSE: check EACH candidate key separately, with per-key primeness.
  9.  A partial dependency needs a COMPOSITE candidate key.
 10.  2NF fails ⇒ 3NF fails (the forms nest).
 11.  Fix a transitive dependency by extracting (X, A) and leaving X behind.
 12.  Heath: R(X,Y,Z) with X→Y splits losslessly into π_{X,Y} and π_{X,Z} —
      the shared attribute must be the DETERMINANT.
 13.  1NF violations are NOT detectable from a set of FDs.
```

### Procedure — compare two FD sets

```
  1. Scan for attributes present in one set but absent from the other.
     Any such attribute instantly breaks coverage in that direction.
  2. List every determinant appearing in either set.
  3. Compute each determinant's closure under BOTH sets.
  4. Tabulate. Equal in both directions ⇒ equivalent. Otherwise the table
     shows which direction fails and why.
```

### Procedure — normal-form check, this course's version

```
  1. Enumerate the candidate keys.
  2. 1NF?  all values atomic.
  3. For EACH candidate key C:
         for each proper non-empty subset S ⊊ C:
             does S determine any attribute outside C?
                 YES ⇒ PARTIAL dependency ⇒ 2NF FAILS (and so does 3NF)
  4. If 2NF holds, check 3NF: for every non-trivial X → A,
         X a superkey, or A prime?  if neither ⇒ TRANSITIVE ⇒ 3NF FAILS
  5. BCNF: every determinant must be a superkey.
```
