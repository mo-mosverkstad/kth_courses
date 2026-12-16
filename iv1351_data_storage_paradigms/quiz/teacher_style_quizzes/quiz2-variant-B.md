# Quiz 2 — Functional Dependencies, Covers & Normal Forms — Variant B (mirrors the teacher's graded quiz 2)

**9 questions · 3.5 pts.** Same shape and scope as the teacher's quiz. Scope: L4 · E&N ch 14, 15.1–15.2 · SKS 7.1–7.5.

Notation: `( )` pick one · `[ ]` pick all that apply. `X+` is the closure of X, `F ⊨ G` means F covers G.
Course convention: **2NF is judged per candidate key** (for each candidate key C, no proper subset of
C may determine an attribute outside C), as in the teacher's graded quiz 2 Q6.

---

## Question 1
**0.5 pts**

Given the following extension of a table select all "possible" functional dependencies.

| A | B | C | E |
|---|---|---|---|
| $#$# | 128 | 7 | 0.25 |
| ##$% | 128 | 3 | 0.50 |
| $#$# | 256 | 7 | 0.25 |
| %%## | 256 | 1 | 0.75 |
| ##$% | 512 | 3 | 0.50 |

[ ] C → {A, E}

[ ] A → B

[ ] {A, B} → {C, E}

[ ] E → A

[ ] B → C

---

## Question 2
**0.2 pts**

Given a set of functional dependencies F = {{X, W} → Z, Z → Y} we can derive that X → Y, i.e., F+ ⊨ {X → Y}.

( ) True

( ) False

---

## Question 3
**0.1 pts**

Every 1NF relation in which every attribute is prime (every attribute belongs to at least one candidate key) is also in 2NF.

( ) True

( ) False

---

## Question 4
**0.2 pts**

Given G, the minimal cover of a functional dependency set F, and some functional dependency D ∈ G, then (G − {D}) cannot cover F, i.e., (G − {D})+ ⊨ F is never true.

( ) True

( ) False

---

## Question 5
**0.5 pts**

Given the following sets of functional dependencies mark all statements that are correct.

F = {A → B, {A, B} → C, C → {D, E}}

G = {A → B, A → C, C → D, C → E}

W = {A → B, B → C, C → D, C → E}

[ ] W+ ⊨ F

[ ] G and W are equivalent

[ ] F and G are equivalent

[ ] G+ ⊨ W

[ ] G is a minimal cover of F

---

## Question 6
**0.5 pts**

Given a Relational Schema R(P, Q, S, T) with no multi-valued attributes and functional dependencies {{P, Q} → S, S → Q, {P, S} → T} mark all statements that are correct.

[ ] R cannot be in 2NF.

[ ] R is in 3NF.

[ ] we can derive functional dependency S → {P, T}.

[ ] T is the only attribute of R that does not belong to any candidate key.

[ ] R is in 1NF.

---

## Question 7
**0.5 pts**

A relation CREW_FLIGHT(<u>PILOT_ID</u>, <u>FLIGHT_NO</u>, HOURS, PILOT_NAME, BASE_CODE, BASE_CITY) has {PILOT_ID, FLIGHT_NO} as the only candidate key and the following FDs: {PILOT_ID, FLIGHT_NO}->HOURS, PILOT_ID->PILOT_NAME, PILOT_ID->BASE_CODE, BASE_CODE->BASE_CITY. Mark all statements that are correct.

[ ] CREW_FLIGHT is in 1NF.

[ ] A decomposition to schemata FLIGHT_LOG(<u>PILOT_ID</u>, <u>FLIGHT_NO</u>, HOURS) and PILOT(<u>PILOT_ID</u>, PILOT_NAME, BASE_CODE, BASE_CITY) is in 3NF.

[ ] CREW_FLIGHT is in 2NF.

[ ] A decomposition to schemata FLIGHT_LOG(<u>PILOT_ID</u>, <u>FLIGHT_NO</u>, HOURS) and PILOT(<u>PILOT_ID</u>, PILOT_NAME, BASE_CODE, BASE_CITY) is in 2NF.

[ ] A decomposition to schemata FLIGHT_LOG(<u>PILOT_ID</u>, <u>FLIGHT_NO</u>, HOURS), PILOT(<u>PILOT_ID</u>, PILOT_NAME, BASE_CODE) and BASE_INFO(<u>PILOT_ID</u>, <u>BASE_CODE</u>, BASE_CITY) is in 3NF.

---

## Question 8
**0.4 pts**

One of the following statements is correct.

( ) 2NF can only be violated by relation schemas whose primary key consists of a single attribute.

( ) Any decomposition of a relation R into two projections that share at least one attribute is lossless.

( ) In 3NF every non-trivial functional dependency X → A with a non-prime attribute A on the right-hand side has a superkey X on the left-hand side.

( ) A relation schema is in 1NF as soon as it has a primary key.

---

## Question 9
**0.6 pts**

Mark all statements that are correct.

[ ] If we know that X → Y and X → Z in a relation R(X, Y, Z, ...) then for any two tuples t1, t2 within any instance of R, the following expression is true (π is a projection from relational algebra):
If π_X t1 = π_X t2 then π_{Y,Z} t1 = π_{Y,Z} t2

[ ] If the closure X+ of a set of attributes X under F contains every attribute of R(A_1, ..., A_n), then X is a superkey of R.

[ ] Based on Heath's theorem a relation R(X, Y, Z) that satisfies a functional dependency X → Y can always be no-loss decomposed into its projections R1 = π_{X,Y}(R) and R2 = π_{Y,Z}(R).

---

## Answer sheet

```
  Q1  [ ]1  [ ]2  [ ]3  [ ]4  [ ]5        (0.5)
  Q2  ( ) True   ( ) False                 (0.2)
  Q3  ( ) True   ( ) False                 (0.1)
  Q4  ( ) True   ( ) False                 (0.2)
  Q5  [ ]1  [ ]2  [ ]3  [ ]4  [ ]5        (0.5)
  Q6  [ ]1  [ ]2  [ ]3  [ ]4  [ ]5        (0.5)
  Q7  [ ]1  [ ]2  [ ]3  [ ]4  [ ]5        (0.5)
  Q8  option: ___                          (0.4)
  Q9  [ ]1  [ ]2  [ ]3                     (0.6)
```

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — C → {A, E}, {A, B} → {C, E}, E → A

An FD is "possible" for an extension if no two rows agree on the left-hand side and differ on the
right-hand side. Only groups of two or more equal left-hand values can contradict it.

```
  C → {A,E}     C = 7: rows 1,3 ($#$#, 0.25) twice · C = 3: rows 2,5 (##$%, 0.50) twice    ✓
  A → B         A = $#$#: rows 1,3 have B = 128 vs 256                                     ✗
  {A,B} → {C,E} the five (A,B) pairs are all distinct ⇒ no counterexample possible          ✓
  E → A         0.25 → $#$#, $#$# · 0.50 → ##$%, ##$% · 0.75 once                           ✓
  B → C         B = 128: rows 1,2 have C = 7 vs 3                                           ✗
```

A, C and E move together in this extension, but B varies inside each group. The data can only
rule FDs out; whether they hold in the schema is a design decision (L4 s.30).
Source: L4 s.13, s.30 · exam lab "possible FD" question · E&N 14.2.1 · SKS 7.2.2.

### Question 2 — False

X alone never fires {X, W} → Z, so nothing follows from X.

```
  X+ := {X}
     {X,W} → Z   needs W  ─► cannot fire
     Z → Y       needs Z  ─► cannot fire
  X+ = {X}   ⇒  X → Y ∉ F+

  ({X,W}+ = {X, W, Z, Y}, so {X, W} → Y does hold.)
```

The trap: left-hand sides do not split. Decomposition splits the right side only (L4 s.18).
Source: L4 s.18, s.20 · E&N 15.1.1 · SKS 7.4.1–7.4.2.

### Question 3 — False

On this course primeness is judged per candidate key, so an all-prime relation can still have a
partial dependency. The teacher's own graded quiz 2 Q6 is the counterexample:

```
  R(K, L, M),  {K,L} → M,  M → L,  keys {K,L} and {K,M}  ⇒ K, L, M all prime
  check key {K,M}:  M ⊊ {K,M}  and  M → L  with  L ∉ {K,M}  ⇒  PARTIAL  ⇒  2NF ✗
```

Under the textbook (global primeness) reading the statement would be true, because 2NF only
constrains non-prime attributes. Use the per-key reading here (quiz README failure mode C).
Source: L4 s.35 · graded quiz 2 Q6 key · E&N 14.4.1 (contrast).

### Question 4 — True

A minimal cover has no redundant FD: for every D ∈ G, (G − {D})+ ≠ G+ = F+.

```
  suppose (G − {D}) covers F
     D ∈ G ⊆ G+ = F+  ⇒  (G − {D}) ⊨ D  ⇒  D is redundant in G  ⇒  G is not minimal. Contradiction.
```

Compare the teacher's version: ADDING an FD can never lose coverage (monotone), REMOVING one from a
minimal cover always does. (Script check: 2 188 random minimal covers, none survived the removal of
any FD.) Source: L4 s.23–24 (No Redundancy) · E&N 15.1.3 · SKS 7.4.3.

### Question 5 — W+ ⊨ F, F and G are equivalent, G is a minimal cover of F

W is what you get by dropping the WRONG attribute from {A, B} → C. G drops the right one.

```
        │ A+      │ B+     │ C+
  ──────┼─────────┼────────┼──────
    F   │ ABCDE   │ B      │ CDE
    G   │ ABCDE   │ B      │ CDE
    W   │ ABCDE   │ BCDE   │ CDE
```

```
  ✓ W+ ⊨ F          A → B ✓,  {A,B} → C ✓ (B → C),  C → {D,E} ✓
  ✗ G ≡ W           W derives B → C; under G, B+ = {B}
  ✓ F ≡ G           same closure for every determinant
  ✗ G+ ⊨ W          fails on B → C (same reason)
  ✓ G minimal       singleton right-hand sides; no redundant FD (without A → C: A+ = {A,B});
                    B is extraneous in {A,B} → C because A+ ∋ C, so A → C is the reduced form
```

W is strictly stronger than F: it covers F, but F does not cover W (F's B+ = {B}).
Source: L4 s.23–25 · E&N 15.1.2–15.1.3 · SKS 7.4.3.

### Question 6 — R cannot be in 2NF, T is the only attribute not in any candidate key, R is in 1NF

```
  P is on no right-hand side ⇒ in every key.   {P}+ = {P}
  {P,Q}+ : PQ → S ─► PQS,  PS → T ─► PQST        ✓ key
  {P,S}+ : S → Q ─► PQS,   PS → T ─► PQST        ✓ key
  {P,T}+ = {P,T}                                  ✗
  candidate keys {P,Q}, {P,S}  ⇒  prime = {P,Q,S},  non-prime = {T}
```

```
  ✓ cannot be in 2NF   check key {P,S}: S ⊊ {P,S} and S → Q with Q ∉ {P,S}  ⇒ PARTIAL (per key)
  ✗ is in 3NF          not 2NF ⇒ not 3NF
  ✗ S → {P,T}          S+ = {S, Q}. {P,S} → T needs P, which nothing derives
  ✓ T only non-key     shown above
  ✓ 1NF                given: no multi-valued attributes
```

The trap is the textbook reading: Q is prime (it is in {P,Q}), so a global-primeness reader would
exempt S → Q and call R 3NF-but-not-BCNF. On this course the overlapping keys make it fail 2NF.
Source: L4 s.22, s.35, s.37 · graded quiz 2 Q6 · E&N 14.4, 14.5 · SKS 7.3.

### Question 7 — "CREW_FLIGHT is in 1NF", the FLIGHT_LOG + PILOT decomposition "is in 2NF"

```
  CREW_FLIGHT  key {PILOT_ID, FLIGHT_NO}
     PILOT_ID → PILOT_NAME, BASE_CODE      PILOT_ID ⊊ key           ⇒ PARTIAL     ⇒ 2NF ✗
     PILOT_ID → BASE_CODE → BASE_CITY      BASE_CODE not a superkey ⇒ TRANSITIVE  ⇒ 3NF ✗
```

```
  ✓ 1NF                      all values atomic
  ✗ FLIGHT_LOG + PILOT 3NF   PILOT still has PILOT_ID → BASE_CODE → BASE_CITY (transitive)
  ✗ CREW_FLIGHT in 2NF       partial dependency on PILOT_ID
  ✓ FLIGHT_LOG + PILOT 2NF   FLIGHT_LOG: HOURS needs the whole key. PILOT: single-attribute key.
                             Lossless by Heath on PILOT_ID → {PILOT_NAME, BASE_CODE, BASE_CITY}.
  ✗ ... + BASE_INFO 3NF      dragging PILOT_ID along keeps the defect: with key {PILOT_ID} the
                             transitive PILOT_ID → BASE_CODE → BASE_CITY survives; with the
                             underlined {PILOT_ID, BASE_CODE}, BASE_CODE → BASE_CITY is partial.
                             The fix is BASE(BASE_CODE, BASE_CITY), leaving BASE_CODE in PILOT.
```

Source: L4 s.35, s.37 · exam lab EMP_PROJ / EMP_DEPT examples · E&N 14.3.5–14.3.6 · SKS 7.2.3.

### Question 8 — "In 3NF every non-trivial X → A with a non-prime A has a superkey X"

Indeed, this is the 3NF condition read for non-prime attributes (L4 s.37: a non-prime attribute is
only determined by a key).

```
  ✗ 2NF only with single-attribute keys   backwards: a partial dependency needs a COMPOSITE key
  ✗ any shared attribute ⇒ lossless       Heath needs the shared attributes to be a DETERMINANT.
                                          r = {(1,a,p), (2,a,q)}, X → Y holds; π_{X,Y} ⋈ π_{Y,Z}
                                          on Y gives 4 tuples, 2 spurious
  ✗ 1NF ⇔ has a primary key               1NF is about atomic values (no sets, no composites)
```

Source: L4 s.27, s.32–37 · E&N 14.3.4, 14.3.6, 14.4.2, 15.2.3 · SKS 7.2.3, 7.3.2.

### Question 9 — statements 1 and 2

```
  ✓ 1  X → Y and X → Z give X → YZ (union, L4 s.18); written with projections this is the FD
       definition for X → {Y,Z}: agree on X ⇒ agree on Y and Z, in ANY instance
  ✓ 2  X+ = R ⇔ X → {A_1, …, A_n} ⇔ X is a superkey (L4 s.15, s.22). Not necessarily a
       candidate key: minimality is a separate check
  ✗ 3  Heath splits into R1 = X ∪ Y and R2 = R − Y = {X, Z}. The fragments must share the
       determinant X. Sharing Y is not enough: with r = {(1,a,p), (2,a,q)} and X → Y,
       π_{X,Y} ⋈ π_{Y,Z} = {(1,a,p), (1,a,q), (2,a,p), (2,a,q)}, two spurious tuples
```

Teacher-style feedback: "Correct, R2 = R − Y, which keeps X as the join attribute."
Source: L4 s.13, s.18, s.22, s.27 · E&N 15.1.1, 15.2.3 · SKS 7.2.3.

</details>
