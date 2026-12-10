# Practice Quiz 2 — Functional Dependencies & Normalisation

**25 questions · 25.5 points.** New questions written from lecture 4 (Normalisation, with keys from
lecture 2), both textbooks and the existing quiz 2 solutions. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Conventions used in the questions:
- `AB` is short for the attribute set `{A, B}`; `X+` is the attribute closure of X; `F+` is the closure of F
- `F ⊨ G` means *F covers G* (every FD of G is in F+)
- "minimal cover" means the course / Elmasri form: **one attribute on every right-hand side**
- **2NF is judged per candidate key**, as in the course's graded quiz 2: for each candidate key K,
  no proper subset of K may determine an attribute outside K

---

## Q1. Anomalies (1 pt)

`COURSE_OFFER(CourseCode, Term, Title, Teacher, Office)`, key `{CourseCode, Term}`, with
`CourseCode → Title`, `Teacher → Office`, `{CourseCode, Term} → Teacher`.

```
  CourseCode │ Term │ Title                  │ Teacher │ Office
  ───────────┼──────┼────────────────────────┼─────────┼───────
  IV1351     │ HT24 │ Data Storage Paradigms │ Carbone │ 4412
  IV1351     │ HT25 │ Data Storage Paradigms │ Carbone │ 4412
  ID1018     │ HT25 │ Programming I          │ Lind    │ 3301
  ID2207     │ VT25 │ Modern Methods         │ Lind    │ 3301
```

Match each situation to the problem it shows. One label is not used.

```
  Situation                                                        Label
  ───────────────────────────────────────────────────────────────  ─────
  1. Carbone moves to office 4520. Two rows must be changed, and
     changing only one leaves the table contradicting itself.       ____
  2. A newly hired teacher, Berg, does not teach anything yet and
     cannot be recorded without inventing a CourseCode and Term.    ____
  3. The HT25 offering of ID1018 is cancelled and its row deleted.
     The database no longer knows that ID1018 is "Programming I".   ____
  4. "Data Storage Paradigms" and office 4412 are each stored
     twice although each is a single fact.                          ____

  Labels:  (a) insertion anomaly   (b) deletion anomaly   (c) update (modification) anomaly
           (d) redundancy          (e) spurious tuples
```

---

## Q2. Which FDs are possible in this instance? (1 pt)

```
  row │ W │ X │ Y │ Z
  ────┼───┼───┼───┼────
   1  │ 1 │ a │ x │ 10
   2  │ 1 │ b │ x │ 10
   3  │ 2 │ a │ y │ 20
   4  │ 3 │ c │ y │ 20
   5  │ 3 │ c │ z │ 20
```

Mark every FD that this instance does **not** contradict.

```
[ ]  W → Z

[ ]  Y → Z

[ ]  {X, Y} → W

[ ]  W → Y

[ ]  X → Z

[ ]  Z → Y

[ ]  {W, Y} → X
```

---

## Q3. Exactly one statement is true. (0.5 pts)

```
( )  If a given instance of R satisfies X → Y, then X → Y is a functional
     dependency of the schema R.

( )  One pair of tuples that agree on X but differ on Y is enough to show that
     X → Y is not a functional dependency of the schema.

( )  If X → Y holds in R(X, Y, Z), then any two tuples that agree on Y also
     agree on X.

( )  X → Y is trivial whenever X and Y have at least one attribute in common.
```

---

## Q4. Valid and invalid inference rules (1 pt)

Mark every inference that is **sound** for all relations (A, B, C, D are attributes).

```
[ ]  { A → B ,  B → C }   ⊨   A → C

[ ]  { AB → C }           ⊨   A → C

[ ]  { A → BC }           ⊨   A → B

[ ]  { A → B ,  CB → D }  ⊨   AC → D

[ ]  { A → B }            ⊨   AC → BC

[ ]  { A → B }            ⊨   B → A

[ ]  { A → B ,  A → C }   ⊨   BC → A

[ ]  { A → B ,  C → D }   ⊨   AC → BD

[ ]  { }  (no FDs at all) ⊨   AB → B
```

---

## Q5. Name the rule used in each step (1 pt)

`F = { A → B ,  BC → D ,  D → E }`. The derivation below proves `AC → BCE`.

```
  Step                                              Rule
  ────────────────────────────────────────────────  ─────
  1.  A → B  and  BC → D        give  AC → D         ____
  2.  AC → D  and  D → E        give  AC → E         ____
  3.  (nothing needed)                AC → C         ____
  4.  A → B                     gives AC → BC        ____
  5.  AC → BC                   gives AC → B         ____
  6.  AC → B, AC → C, AC → E    give  AC → BCE       ____

  Rules (each used exactly once):
     reflexivity · augmentation · transitivity · decomposition · union · pseudotransitivity
```

---

## Q6. Attribute closure, step by step (1 pt)

`R(A, B, C, D, E, G)`,  `F = { B → C ,  AC → D ,  D → BE ,  E → A ,  CE → G }`

(a) Compute `{A, B}+`, writing one line per FD that adds something.

```
  {A,B}+ := {A, B}
     ____ fires  ─►  ______________________
     ____ fires  ─►  ______________________
     ____ fires  ─►  ______________________
     ____ fires  ─►  ______________________
  {A,B}+ = ______________________
```

(b) Fill in the table.

```
  X          │ X+            │ superkey? │ candidate key?
  ───────────┼───────────────┼───────────┼───────────────
  {A, B}     │               │           │
  {D}        │               │           │
  {B}        │               │           │
  {E}        │               │           │
  {C, E}     │               │           │
  {A, B, C}  │               │           │
```

---

## Q7. Find all candidate keys (1 pt)

`R(A, B, C, D, E, G)`,  `F = { AB → C ,  C → D ,  D → B ,  D → E }`

```
  Attributes that appear on NO right-hand side:   ____________

  Their closure:                                  ____________

  All candidate keys of R:                        ____________________________
```

---

## Q8. Prime attributes and partial dependencies (1 pt)

Same relation and F as Q7. Mark all statements that are correct.

```
[ ]  E is the only non-prime attribute of R.

[ ]  G is a prime attribute, even though it appears in no FD of F.

[ ]  B is non-prime because it appears on the right-hand side of D → B.

[ ]  D → E is a partial dependency, so R is not in 2NF.

[ ]  C → D is a partial dependency under this course's per-key reading of 2NF.

[ ]  R is in 2NF, because every candidate key contains both A and G.

[ ]  R is in 3NF.
```

---

## Q9. Membership in F+ (1 pt)

`R(A, B, C, D, E)`,  `F = { A → BC ,  CD → E ,  B → D ,  E → A }`

Mark every FD that is in F+.

```
[ ]  A → E

[ ]  B → E

[ ]  BC → A

[ ]  D → C

[ ]  CD → B

[ ]  BD → A

[ ]  E → CD
```

---

## Q10. Covers and equivalence (1 pt)

```
  F = { A → BC ,  C → D ,  AD → E }
  G = { A → B ,  A → C ,  C → D ,  A → E }
  H = { A → B ,  B → C ,  C → D ,  A → E }
```

```
[ ]  F and G are equivalent.

[ ]  F and H are equivalent.

[ ]  H+ ⊨ F

[ ]  F+ ⊨ H

[ ]  G ∪ { B → C } is equivalent to H.
```

```
  Closure table (fill in):

           │   A+   │   B+   │   C+   │   AD+
  ─────────┼────────┼────────┼────────┼────────
      F    │        │        │        │
      G    │        │        │        │
      H    │        │        │        │
```

---

## Q11. Minimal cover, step by step (1.5 pts)

`R(A, B, C, D, E)`,  `F = { A → BC ,  B → C ,  AB → D ,  AC → E ,  D → E }`

```
  Step 1 — singleton right-hand sides:
      ______________________________________________

  Step 2 — remove extraneous left-hand-side attributes (show the closure you used):
      ______________________________________________

  Step 3 — remove redundant FDs (show the closure you used for each removal):
      ______________________________________________

  Minimal cover G = ____________________________
```

---

## Q12. Which sets are minimal covers? (1 pt)

`F = { A → B ,  B → A ,  A → C ,  B → C }` on `R(A, B, C)`.
Mark every set that is a minimal cover of F (singleton right-hand sides), and any other true statement.

```
[ ]  { A → B ,  B → A ,  A → C }

[ ]  { A → B ,  B → A ,  B → C }

[ ]  { A → BC ,  B → A }

[ ]  { A → B ,  B → A }

[ ]  { A → B ,  B → A ,  A → C ,  B → C }

[ ]  { A → B ,  B → C ,  C → A }

[ ]  F has exactly one minimal cover.
```

---

## Q13. First normal form (0.5 pts)

`STUDENT(ID, Name, Phones)` where a single `Phones` value is a set such as `{070-111, 08-222}`.
Mark all statements that are correct.

```
[ ]  STUDENT is not in 1NF, because Phones is a multivalued attribute.

[ ]  Moving the phones to STUDENT_PHONE(ID, Phone) with primary key {ID, Phone}
     and a foreign key ID → STUDENT gives 1NF relations without repeating Name.

[ ]  Keeping one table STUDENT(ID, Name, Phone) with one row per phone and key
     {ID, Phone} reaches 1NF, but the result is not in 2NF.

[ ]  A 1NF violation can be detected by looking at the set of FDs of STUDENT.

[ ]  Replacing Phones by columns Phone1, Phone2, Phone3 is never an acceptable
     way of removing the multivalued attribute.
```

---

## Q14. ⚠️ A single-attribute primary key (0.5 pts)

`CAR(VIN, Country, Plate, Model, VAT_rate)`, primary key `{VIN}`, with
`VIN → Country, Plate, Model`, `{Country, Plate} → VIN`, `Country → VAT_rate`.

> Because the primary key of CAR is a single attribute, CAR is in 2NF.

```
( )  True
( )  False
```

---

## Q15. ⚠️ Every attribute is prime (1 pt)

`BOOKING(Guest, Night, Hotel, Room)`. A guest books at most one room per hotel per night,
and every room belongs to exactly one hotel:

```
  F = { {Guest, Night, Hotel} → Room ,   Room → Hotel }
  candidate keys:  K1 = {Guest, Night, Hotel}     K2 = {Guest, Night, Room}
```

Mark all statements that are correct (use the course's reading of 2NF).

```
[ ]  BOOKING is in 1NF.

[ ]  Every attribute of BOOKING is prime.

[ ]  Room → Hotel is a partial dependency with respect to K2.

[ ]  BOOKING is in 2NF.

[ ]  BOOKING cannot be in 3NF.

[ ]  BOOKING is in BCNF.

[ ]  Room → {Guest, Night} can be derived from F.
```

---

## Q16. ⚠️ Three statements about 2NF and 3NF (1 pt)

Mark all statements that are correct.

```
[ ]  A relation in 2NF whose candidate keys all consist of a single attribute is
     automatically in 3NF.

[ ]  If a non-prime attribute is functionally dependent on a proper subset of a
     candidate key, the relation is in neither 2NF nor 3NF.

[ ]  In R(K, X, A) with K → X and X → A, where X is not a superkey, replacing R by
     π_{K,X}(R) and π_{X,A}(R) removes the transitive dependency, and the
     decomposition is lossless by Heath's theorem applied to X → A.
```

---

## Q17. Highest normal form (1.5 pts)

For each relation, write its highest normal form: `not 1NF`, `1NF`, `2NF`, `3NF` or `BCNF`.
Each F is complete (all other FDs follow from it).

```
  Relation                                         F                              Highest NF
  ───────────────────────────────────────────────  ─────────────────────────────  ──────────
  R1(A, B, C, D)                                   AB → C ,  B → D                ____
  R2(A, B, C, D)                                   A → BC ,  C → D                ____
  R3(A, B, C, D)                                   A → BCD ,  BC → A              ____
  R4(A, B, C, D)                                   AB → C ,  AC → D ,  CD → B     ____
  R5 = STUDENT(ID, Name, Phones) from Q13          ID → Name, Phones              ____
```

---

## Q18. 3NF, BCNF and the trade-off between them (1 pt)

Mark all statements that are correct.

```
[ ]  3NF (Codd, primary-key form): R is in 2NF and no non-prime attribute is
     transitively dependent on a candidate key.

[ ]  3NF (general form): for every non-trivial X → A in F+, X is a superkey of R
     or A is a prime attribute.

[ ]  BCNF is the general 3NF condition with the "or A is prime" escape removed.

[ ]  Every relation schema has a decomposition into BCNF relations that is both
     lossless and dependency-preserving.

[ ]  Every relation schema has a decomposition into 3NF relations that is both
     lossless and dependency-preserving.

[ ]  A relation in 3NF can never contain redundancy caused by functional dependencies.
```

---

## Q19. BCNF decomposition (1.5 pts)

```
  ORDERLINE(OrderID, Product, Qty, Customer, City, Price)
  F = { OrderID → Customer ,  Customer → City ,  Product → Price ,
        {OrderID, Product} → Qty }
```

(a) Give the only candidate key. `____________`

(b) Run the BCNF decomposition algorithm. Split a violating relation Q on X → Y into `(X ∪ Y)` and
`(Q − Y)`. Use the violating FDs in this order: `Customer → City`, then `Product → Price`, then
`OrderID → Customer`.

```
  split 1 on Customer → City     ─►  ____________________  +  ____________________
  split 2 on Product → Price     ─►  ____________________  +  ____________________
  split 3 on OrderID → Customer  ─►  ____________________  +  ____________________

  Final relations and their keys:  ____________________________________________
```

(c) Is your result dependency-preserving? `____`
If instead the first split had been on `OrderID → Customer` (Y = {Customer} only), which FD of F
would end up lost? `____________`

---

## Q20. 3NF synthesis (1.5 pts)

```
  WORK(Emp, Proj, Dept, Head, Budget)
  F = { Emp → Dept ,  Dept → Head ,  Emp → Head ,
        {Emp, Proj} → Budget ,  Proj → Budget }
```

Apply the 3NF synthesis algorithm.

```
  Candidate key(s) of WORK:          ____________

  Minimal cover G:                   ____________________________________

  One relation per left-hand side:   ____________________________________

  Key step (add a relation?):        ____________________________________

  Final 3NF schema:                  ____________________________________
```

---

## Q21. Binary lossless-join test (1 pt)

`R(A, B, C, D, E)`,  `F = { A → B ,  C → D ,  AC → E }`. Mark every **lossless** decomposition.

```
[ ]  R1(A, B)         R2(A, C, D, E)

[ ]  R1(A, B, C)      R2(B, D, E)

[ ]  R1(C, D)         R2(A, B, C, E)

[ ]  R1(A, B, E)      R2(A, C, D)

[ ]  R1(A, C, E)      R2(A, B, C, D)

[ ]  R1(B, C)         R2(A, C, D, E)
```

---

## Q22. The chase (tableau) for three relations (1.5 pts)

`R(A, B, C, D, E)`,  `F = { D → A ,  C → B ,  AB → E }`.
Decomposition: `R1(C, D, E)`, `R2(A, B, D)`, `R3(A, B, C)`.

(a) Run the matrix test. Apply the FDs in the order given, and repeat until nothing changes.

```
  Initial tableau                         Final tableau
          A     B     C     D     E               A     B     C     D     E
  R1     b11   b12   a3    a4    a5       R1    ___   ___   ___   ___   ___
  R2     a1    a2    b23   a4    b25      R2    ___   ___   ___   ___   ___
  R3     a1    a2    a3    b34   b35      R3    ___   ___   ___   ___   ___
```

(b) Lossless? `____`

(c) Which pairs `(Ri, Rj)` pass the binary test `Ri ∩ Rj → Ri` or `Ri ∩ Rj → Rj` on their own? `____________`

---

## Q23. Dependency preservation (1 pt)

`R(A, B, C, D)`,  `F = { A → B ,  B → C ,  C → D }`

```
  D1 = { (A, B) , (B, C) , (C, D) }
  D2 = { (A, B) , (A, C) , (C, D) }
  D3 = { (A, B) , (B, C) , (B, D) }
  D4 = { (A, B) , (A, C) , (A, D) }
```

Mark all statements that are correct.

```
[ ]  D1 is dependency-preserving.

[ ]  D2 is dependency-preserving, because A → C can be derived from A → B and B → C.

[ ]  D3 loses C → D.

[ ]  All four decompositions are lossless.

[ ]  D4 is dependency-preserving.

[ ]  Every relation in D4 is in BCNF.
```

---

## Q24. Multivalued dependencies and 4NF (0.5 pts)

`SKILLS(Name, Language, Instrument)`. A person's languages and instruments are independent of
each other, and no FD holds.

```
  Name │ Language │ Instrument
  ─────┼──────────┼───────────
  Ana  │ Swedish  │ piano
  Ana  │ Swedish  │ guitar
  Ana  │ Spanish  │ piano
  Ana  │ Spanish  │ guitar
  Ben  │ English  │ drums
```

```
[ ]  SKILLS has no non-trivial FDs, so it is in BCNF.

[ ]  Name →→ Language holds, and therefore Name →→ Instrument holds too.

[ ]  SKILLS is in 4NF.

[ ]  Decomposing into (Name, Language) and (Name, Instrument) is lossless.

[ ]  When Ana starts learning French, exactly one row must be inserted.
```

---

## Q25. ER to relational mapping (1 pt)

Match each ER construct to its correct relational mapping. Two mappings are not used.

```
  ER construct                                                         Mapping
  ───────────────────────────────────────────────────────────────────  ───────
  1. DEPARTMENT 1 ── N EMPLOYEE (each employee works in one department)   ____
  2. STUDENT M ── N COURSE via TAKES, with attribute Grade                ____
  3. EMPLOYEE has a multivalued attribute Phones                          ____
  4. Weak entity DEPENDENT (partial key Name), owner EMPLOYEE             ____

  Mappings:
   (a) EMP_PHONE(EmpID, Phone)            PK {EmpID, Phone}, FK EmpID → EMPLOYEE
   (b) EMPLOYEE(EmpID, ..., DeptNo)       FK DeptNo → DEPARTMENT
   (c) DEPENDENT(EmpID, Name, BirthDate)  PK {EmpID, Name}, FK EmpID → EMPLOYEE
   (d) TAKES(StudentID, CourseCode, Grade) PK {StudentID, CourseCode}, two FKs
   (e) DEPARTMENT(DeptNo, ..., EmpID)     FK EmpID → EMPLOYEE
   (f) TAKES(StudentID, CourseCode, Grade) PK {StudentID}
```

---
---

## Answer sheet

```
  Q1  1:_ 2:_ 3:_ 4:_            Q14 ____________________
  Q2  ____________________       Q15 ____________________
  Q3  ____________________       Q16 ____________________
  Q4  ____________________       Q17 R1:__ R2:__ R3:__ R4:__ R5:__
  Q5  1:_ 2:_ 3:_ 4:_ 5:_ 6:_    Q18 ____________________
  Q6  ____________________       Q19 ____________________
  Q7  ____________________       Q20 ____________________
  Q8  ____________________       Q21 ____________________
  Q9  ____________________       Q22 ____________________
  Q10 ____________________       Q23 ____________________
  Q11 ____________________       Q24 ____________________
  Q12 ____________________       Q25 1:_ 2:_ 3:_ 4:_
  Q13 ____________________
```

---

## Coverage

L4 = lecture 4 "Database Normalisation" (slide numbers from the PDF), L2 = lecture 2 "Relations".
E&N = Elmasri & Navathe 7th ed., SKS = Silberschatz, Korth & Sudarshan 7th ed.

| Q | Concept | Lecture | E&N § | SKS § | Note |
|---|---|---|---|---|---|
| 1 | insert / delete / update anomalies, redundancy | L4 s.5–6 design pitfalls | 14.1.2 | 7.1 | SKS avoids the word "anomaly" |
| 2 | "possible" FDs in an instance | L4 s.30 setting up FDs from data | 14.2.1 | 7.2.2 | |
| 3 | instance vs schema, FD direction, trivial FD | L4 s.13–14 | 14.2.1 | 7.2.2 | |
| 4 | Armstrong's axioms, derived rules, invalid "LHS split" | L4 s.17–19 | 15.1.1 | 7.4.1 | |
| 5 | naming each inference rule | L4 s.18–19 | 15.1.1 | 7.4.1 | |
| 6 | attribute closure step by step, superkey vs candidate key | L4 s.15, 20–22 · L2 s.25–26 | 15.1.1 (Alg. 15.1) | 7.4.2 | |
| 7 | all candidate keys, "never on a RHS" rule | L4 s.15, 22 | 14.3.3, 15.1 (Alg. 15.2a) | 7.4.2 | |
| 8 | prime vs non-prime, partial dependency | L4 s.35 | 14.3.3, 14.4.1 | 7.7 (2NF skipped) | per-key reading |
| 9 | F+ membership tests | L4 s.17, 20–22 | 15.1.1 | 7.4.2 | |
| 10 | covers, equivalence of FD sets | L4 s.23 | 15.1.2 | 7.4.1 | |
| 11 | minimal cover computed step by step | L4 s.24–25 | 15.1.3 (Alg. 15.2) | 7.4.3 | SKS merges same-LHS FDs |
| 12 | minimal cover is not unique, not a subset | L4 s.24–25 | 15.1.3 | 7.4.3 | |
| 13 | 1NF, multivalued attributes, three remedies | L4 s.32–33 | 14.3.4 | 7.8 | |
| 14 | 2NF with a single-attribute PK but a composite candidate key | L4 s.35 | 14.3.5, 14.4.1 (LOTS) | 7.7 | ⚠️ variant of G2 Q3 |
| 15 | all-prime relation, per-key primeness, 2NF/3NF/BCNF | L4 s.35, 37 | 14.4, 14.5 | 7.3.1–7.3.2 | ⚠️ variant of G2 Q6 |
| 16 | three statements on 2NF / 3NF / Heath | L4 s.27, 35, 37 | 14.3.5–14.3.6, 15.2.4 | 7.2.3, 7.3.2 | ⚠️ variant of G2 Q9 |
| 17 | diagnosing the highest normal form | L4 s.28–37 | 14.3–14.5 | 7.3, 7.8 | |
| 18 | both 3NF definitions, BCNF, BCNF vs 3NF trade-off | L4 s.37–38 | 14.3.6, 14.4.2, 14.5, 15.3 | 7.3.2–7.3.3 | |
| 19 | BCNF decomposition algorithm, choice of split | L4 s.26–27 (Heath) | 14.5, 15.3.2 (Alg. 15.5) | 7.5.1 | |
| 20 | 3NF synthesis algorithm, key step | L4 s.26 | 15.3.1 (Alg. 15.4) | 7.5.2 | |
| 21 | binary lossless-join test (Heath / NJB) | L4 s.11, 27 | 14.5.1, 15.2.4 | 7.2.3 | |
| 22 | chase / matrix test for > 2 relations | L4 s.11 | 15.2.3 (Alg. 15.3) | 7.2.3 (n-ary deferred) | SKS gives no n-ary test |
| 23 | dependency preservation | L4 s.12, 26 | 15.2.2 | 7.3.1.2, 7.4.4 | |
| 24 | MVDs and 4NF | L4 s.38 ("more normal forms") | 14.6, 15.5 | 7.6 | beyond the slides |
| 25 | ER → relational: 1:N, M:N, multivalued, weak entity | — (project 1 material) | 9.1.1 steps 2, 4, 5, 6 | 6.7.2–6.7.5 | |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — Anomalies
**Answer:** 1 → (c) update · 2 → (a) insertion · 3 → (b) deletion · 4 → (d) redundancy. (e) is unused.

```
  1  one fact (Carbone's office) lives in two rows   ─► UPDATE anomaly
  2  a teacher cannot exist without a course row,
     and CourseCode, Term are the key (no NULLs)     ─► INSERTION anomaly
  3  deleting one offering also deletes the only
     record of the course title                      ─► DELETION anomaly
  4  the same fact stored more than once            ─► REDUNDANCY, the cause of 1–3
```

Lind's office survives the deletion in situation 3 because row 4 still holds it. Only the title of
ID1018 is lost. (e) spurious tuples come from a *lossy decomposition* being joined back, not from
one wide table. The fix is to decompose along `CourseCode → Title` and `Teacher → Office`.

### Q2 — Possible FDs
**Answer:** `W → Z`, `Y → Z`, `{X, Y} → W`.

```
  W → Z       W=1: rows 1,2 → Z 10,10   W=3: rows 4,5 → Z 20,20        ✓
  Y → Z       Y=x: 10,10   Y=y: 20,20   Y=z: one row                  ✓
  {X,Y} → W   pairs (a,x)(b,x)(a,y)(c,y)(c,z) all distinct             ✓
  W → Y       rows 4,5: W = 3, Y = y vs z                              ✗
  X → Z       rows 1,3: X = a, Z = 10 vs 20                            ✗
  Z → Y       rows 3,5: Z = 20, Y = y vs z                             ✗
  {W,Y} → X   rows 1,2: (1,x), X = a vs b                              ✗
```

Only groups of size ≥ 2 can contradict an FD. "Possible" is all an instance can say; it never
proves that the FD holds in the schema.

### Q3 — Instance vs schema
**Answer:** *One pair of tuples that agree on X but differ on Y is enough …*

```
  ✗ instance satisfies X → Y ⇒ schema FD   one instance cannot prove a rule
                                            about ALL legal instances
  ✓ one counterexample pair                 refutes X → Y for the schema (E&N p. 473)
  ✗ agree on Y ⇒ agree on X                 that is Y → X, a different claim
  ✗ "share an attribute" ⇒ trivial          trivial means Y ⊆ X.  A → AB shares A
                                            but is NOT trivial (it says A → B)
```

### Q4 — Sound inferences
**Answer:** rows 1, 3, 4, 5, 8, 9.

```
  ✓ A→B, B→C ⊨ A→C          transitivity
  ✗ AB→C ⊨ A→C              left sides never split. Counterexample: C = A + B
  ✓ A→BC ⊨ A→B              decomposition (right side splits)
  ✓ A→B, CB→D ⊨ AC→D        pseudotransitivity (W = C)
  ✓ A→B ⊨ AC→BC             augmentation by C
  ✗ A→B ⊨ B→A               direction matters
  ✗ A→B, A→C ⊨ BC→A         check: {B,C}+ = {B,C}, A not reached
  ✓ A→B, C→D ⊨ AC→BD        augment each, then union: {A,C}+ = {A,B,C,D}
  ✓ {} ⊨ AB→B               reflexivity: B ⊆ AB, a trivial FD holds everywhere
```

Closure check for the "no" rows: under `{AB → C}`, `A+ = {A}`. Under `{A → B}`, `B+ = {B}`.

### Q5 — Rules in a derivation
**Answer:** 1 pseudotransitivity · 2 transitivity · 3 reflexivity · 4 augmentation · 5 decomposition · 6 union.

```
  1  X → Y, WY → Z ⊨ WX → Z   with X = A, Y = B, W = C:  A → B, CB → D ⊨ CA → D
  2  AC → D, D → E           chain                      ⊨ AC → E
  3  C ⊆ AC                  no premise needed           ⊨ AC → C
  4  A → B                   add C to both sides         ⊨ AC → BC
  5  AC → BC                 split the right side        ⊨ AC → B
  6  same left side          merge right sides           ⊨ AC → BCE
```

Check by closure: `{A,C}+ = {A,C} → B (A→B) → D (BC→D) → E (D→E) = {A,B,C,D,E} ⊇ {B,C,E}` ✓.
Only reflexivity, augmentation and transitivity are Armstrong's axioms; the other three are derived.

### Q6 — Closure
**Answer (a):**

```
  {A,B}+ := {A, B}
     B → C   fires ─► {A, B, C}
     AC → D  fires ─► {A, B, C, D}
     D → BE  fires ─► {A, B, C, D, E}      (B already there, E is new)
     CE → G  fires ─► {A, B, C, D, E, G}
  {A,B}+ = {A, B, C, D, E, G} = R
```

**Answer (b):**

```
  X          │ X+             │ superkey │ candidate key
  ───────────┼────────────────┼──────────┼──────────────
  {A, B}     │ ABCDEG         │ yes      │ yes   A+ = A, B+ = BC: no proper subset works
  {D}        │ ABCDEG         │ yes      │ yes   D → BE, B → C, E → A, CE → G
  {B}        │ BC             │ no       │ no
  {E}        │ AE             │ no       │ no
  {C, E}     │ ABCDEG         │ yes      │ yes   E → A, CE → G, AC → D, D → B;  C+ = C, E+ = AE
  {A, B, C}  │ ABCDEG         │ yes      │ no    contains the key {A, B}
```

Superkey ⟺ `X+ = R`. Candidate key additionally needs minimality: no proper subset is a superkey.
(For reference, all candidate keys of this F are `{D}, {A,B}, {A,C}, {B,E}, {C,E}`.)

### Q7 — All candidate keys
**Answer:** never on a RHS: `A, G`. `{A,G}+ = {A,G}`. Candidate keys: **`{A,B,G}`, `{A,C,G}`, `{A,D,G}`**.

```
  RHS attributes: C (AB→C), D (C→D), B (D→B), E (D→E)
  ⇒ A and G are never derived ⇒ they are in EVERY candidate key
  {A,G}+ = {A,G}                     not enough, extend by one attribute:

  {A,B,G}+ : AB→C, C→D, D→E  ─► ABCDEG   ✓ key
  {A,C,G}+ : C→D, D→B, D→E   ─► ABCDEG   ✓ key
  {A,D,G}+ : D→B, D→E, AB→C  ─► ABCDEG   ✓ key
  {A,E,G}+ = {A,E,G}                     ✗

  Every larger superkey contains one of the three, so there are exactly three keys.
```

G appears in no FD at all, yet it is in every key: nothing can determine it.

### Q8 — Prime attributes, partial dependencies
**Answer:** statements 1, 2, 4, 5.

```
  prime = A ∪ B ∪ C ∪ D ∪ G (union of the three keys)    non-prime = {E}

  ✓ E is the only non-prime attribute
  ✓ G is prime: it belongs to every key
  ✗ B is prime (it is in {A,B,G}). Appearing on a RHS says nothing about primeness
  ✓ D ⊊ {A,D,G} and D → E with E non-prime      ⇒ partial ⇒ 2NF fails
    (this one fails under BOTH readings of 2NF)
  ✓ C ⊊ {A,C,G} and C → D with D ∉ {A,C,G}       ⇒ partial under the per-key reading
    (Elmasri would exempt it, because D is prime via {A,D,G})
  ✗ containing A and G in every key does not prevent D → E being partial
  ✗ not 2NF ⇒ not 3NF
```

### Q9 — F+ membership
**Answer:** `A → E`, `BC → A`, `CD → B`, `E → CD`.

```
  A+  = A → BC ─► ABC, B → D ─► ABCD, CD → E ─► ABCDE        A → E   ✓
  B+  = B → D ─► BD,  nothing else fires                     B → E   ✗
  BC+ = B → D ─► BCD, CD → E ─► BCDE, E → A ─► ABCDE          BC → A  ✓
  D+  = D                                                    D → C   ✗
  CD+ = CD → E ─► CDE, E → A ─► ACDE, A → BC ─► ABCDE         CD → B  ✓
  BD+ = BD                                                   BD → A  ✗
  E+  = E → A ─► AE, A → BC ─► ABCE, B → D ─► ABCDE           E → CD  ✓
```

Test: `X → Y ∈ F+ ⟺ Y ⊆ X+`. One closure per left-hand side settles every option.

### Q10 — Equivalence
**Answer:** F ≡ G, `H+ ⊨ F`, `G ∪ {B → C}` ≡ H.

```
           │   A+    │   B+   │   C+   │   AD+
  ─────────┼─────────┼────────┼────────┼────────
      F    │ ABCDE   │ B      │ CD     │ ABCDE
      G    │ ABCDE   │ B      │ CD     │ ABCDE
      H    │ ABCDE   │ BCD    │ CD     │ ABCDE
```

```
  ✓ F ≡ G         every determinant has the same closure under both
  ✗ F ≡ H         H derives B → C; under F, B+ = B
  ✓ H+ ⊨ F        A → BC, C → D, AD → E all follow from H's A+ and C+
  ✗ F+ ⊨ H        fails on B → C
  ✓ G ∪ {B → C} ≡ H   now B+ = BCD in both, and A → C follows from A → B, B → C
```

H is strictly stronger than F: it covers F, not the other way round.

### Q11 — Minimal cover
**Answer:** `G = { A → B ,  B → C ,  A → D ,  D → E }`.

```
  Step 1  A → B, A → C, B → C, AB → D, AC → E, D → E

  Step 2  A+ (under F) = {A, B, C, D, E}
          AB → D :  D ∈ A+  ⇒ B extraneous ⇒ A → D
          AC → E :  E ∈ A+  ⇒ C extraneous ⇒ A → E
          (B+ = BC and C+ = C, so A is never the extraneous one)
          ⇒ A → B, A → C, B → C, A → D, A → E, D → E

  Step 3  A → B : without it A+ = ACDE, no B            keep
          A → C : without it A+ = ABCDE (via B → C)     REMOVE
          B → C : without it B+ = B                     keep
          A → D : without it A+ = ABCE (via A → E)      keep
          A → E : without it A+ = ABCDE (via D → E)     REMOVE
          D → E : without it D+ = D                     keep
```

Steps 2 and 3 must run in this order: reduce left sides first, then drop redundant FDs. Checked by
brute force: this is the only minimal cover of F. SKS's *canonical* cover merges same-LHS FDs and would
print it as `{A → BD, B → C, D → E}`. Same content, different presentation.

### Q12 — Minimal covers
**Answer:** `{A → B, B → A, A → C}` and `{A → B, B → A, B → C}`.

```
  ✓ {A→B, B→A, A→C}        B→C follows (B→A→C); nothing removable
  ✓ {A→B, B→A, B→C}        A→C follows (A→B→C); nothing removable
  ✗ {A→BC, B→A}            equivalent, but the RHS has two attributes. Not a minimal
                           cover in the course / E&N sense (SKS would accept it as canonical)
  ✗ {A→B, B→A}             loses C entirely: A+ = AB
  ✗ F itself               A→C (or B→C) is redundant
  ✗ {A→B, B→C, C→A}        derives C → A, but under F, C+ = C. Not equivalent
  ✗ "exactly one"          two different minimal covers were just found
```

A minimal cover need not be unique and need not be a subset of F.

### Q13 — 1NF
**Answer:** statements 1, 2, 3.

```
  ✓ set-valued Phones ⇒ not atomic ⇒ not 1NF
  ✓ lecture option 1 (the good choice): new relation, PK {ID, Phone}, FK to STUDENT
  ✓ lecture option 2: 1NF, but ID → Name with ID ⊊ {ID, Phone} is partial ⇒ not 2NF,
    and Name is repeated once per phone
  ✗ FDs describe how values relate, not whether one value is a set. 1NF is invisible to F
  ✗ lecture option 3 (split into Phone1, Phone2, ...) is "sometimes ok", e.g. a fixed
    small maximum. It costs NULLs, but it is not "never acceptable"
```

### Q14 — ⚠️ Single-attribute primary key
**Answer:** **False.**

```
  candidate keys:  {VIN}  and  {Country, Plate}        ({Country,Plate}+ = all via → VIN)

  Country ⊊ {Country, Plate}   and   Country → VAT_rate,   VAT_rate non-prime
  ⇒ PARTIAL dependency on the composite candidate key ⇒ 2NF FAILS
```

2NF is checked against **every** candidate key, not only the one chosen as primary key. This is
E&N's LOTS example (`County_name → Tax_rate`). In graded quiz 2 (Q3) the key marked an even stronger
claim false: "all candidate keys single-attribute ⇒ 2NF". On this course, treat any "every …
automatically 2NF" claim with suspicion and look for the counterexample.

### Q15 — ⚠️ Every attribute is prime
**Answer:** in 1NF · every attribute prime · Room → Hotel partial w.r.t. K2 · cannot be in 3NF.

```
  K2 = {Guest, Night, Room}:
       Room ⊊ K2,   Room → Hotel,   Hotel ∉ K2
       ⇒ per-key reading: Hotel depends on PART of K2 ⇒ PARTIAL ⇒ 2NF FAILS
       ⇒ 3NF requires 2NF ⇒ 3NF FAILS

  ✓ 1NF                      all values atomic
  ✓ all prime                Guest, Night, Hotel ∈ K1;  Room ∈ K2
  ✓ partial w.r.t. K2        as above
  ✗ in 2NF                   course reading says no
  ✓ cannot be in 3NF         follows from not 2NF
  ✗ BCNF                     Room is not a superkey: Room+ = {Room, Hotel}
  ✗ Room → {Guest, Night}    Room+ = {Room, Hotel}
```

Elmasri / SKS reading: Hotel is prime (in K1), so it is exempt. They would call BOOKING 3NF but not
BCNF, the TEACH / dept_advisor shape. **This course** judges primeness per key, as in graded quiz 2
Q6. Overlapping keys (both contain Guest, Night) are the warning sign.

### Q16 — ⚠️ Three statements
**Answer:** statements 2 and 3 only. Not all three.

```
  ✗ 1  STUDENT(ID, Name, CityCode, CityName), only key {ID}
       2NF holds (single-attribute key), but ID → CityCode → CityName is transitive
       ⇒ NOT 3NF. Single-attribute keys rule out PARTIAL dependencies only.

  ✓ 2  partial dependency ⇒ 2NF fails, and 3NF ⇒ 2NF, so 3NF fails too

  ✓ 3  Heath on X → A: R1 = X ∪ A = (X, A),  R2 = R − A = (K, X)
       shared attribute X is the determinant ⇒ lossless.
       In (K, X) and (X, A) each left side is a key ⇒ the transitive chain is gone.
```

The trap from graded quiz 2 Q9: three plausible statements, and not all three are true.

### Q17 — Highest normal form
**Answer:** R1 1NF · R2 2NF · R3 BCNF · R4 3NF · R5 not 1NF.

```
  R1  key AB.  B ⊊ AB, B → D, D non-prime         ─► partial        ─► 1NF
  R2  key A (single).  C → D, C not a superkey,
      D non-prime                                  ─► transitive     ─► 2NF
  R3  keys A and BC (BC+ = ABCD, B+ = B, C+ = C).
      Determinants A and BC are both superkeys     ─► BCNF
  R4  keys AB and AC (A+ = A, B+ = B, C+ = C, AD+ = AD).
      2NF: no single attribute determines anything ✓
      3NF: only non-prime is D, determined only by key AC (or supersets) ✓
      BCNF: CD → B, CD+ = BCD ≠ R                 ─► 3NF, not BCNF
  R5  Phones is a set                              ─► not 1NF
```

R4 is 3NF under both readings of 2NF: CD is not part of any key, so the per-key test has nothing
to object to. Only BCNF catches `CD → B`, because B is prime.

### Q18 — 3NF and BCNF
**Answer:** statements 1, 2, 3, 5.

```
  ✓ Codd's form (E&N 14.3.6) and the lecture's slide 37 form
    ("X → Y ∈ F+ ⇒ X is a candidate key" for non-prime Y)
  ✓ general form (E&N 14.4.2; SKS 7.3.2 says "each A ∈ β − α is in a candidate key")
  ✓ BCNF: X superkey, no exception for prime A
  ✗ BCNF can force losing an FD (TEACH / dept_advisor: {S, D} → I cannot stay in one
    relation once I → D is split off)
  ✓ 3NF synthesis always gives lossless + dependency-preserving (E&N Claim 1, SKS 7.5.2)
  ✗ 3NF may keep redundancy when a prime attribute is determined by a non-superkey (R4 in Q17)
```

The trade-off: BCNF removes all FD redundancy but may lose dependencies. 3NF keeps every dependency
checkable inside one relation, at the price of some redundancy. Losslessness is never negotiable.

### Q19 — BCNF decomposition
**Answer:**
(a) `{OrderID, Product}`. OrderID and Product appear on no RHS, and their closure is everything.

(b)
```
  ORDERLINE(OrderID, Product, Qty, Customer, City, Price)
   │ Customer → City     (Customer+ = {Customer, City}, not a superkey)
   ├── R1(Customer, City)                               key Customer
   └── (OrderID, Product, Qty, Customer, Price)
        │ Product → Price
        ├── R2(Product, Price)                          key Product
        └── (OrderID, Product, Qty, Customer)
             │ OrderID → Customer
             ├── R3(OrderID, Customer)                  key OrderID
             └── R4(OrderID, Product, Qty)              key {OrderID, Product}
```
Every split shares exactly the determinant X, so each step is lossless by Heath.

(c) **Yes.** Each FD of F lies inside one relation: `Customer → City` in R1, `Product → Price` in R2,
`OrderID → Customer` in R3, `{OrderID, Product} → Qty` in R4.
With `OrderID → Customer` first, the remainder `(OrderID, Product, Qty, City, Price)` still violates
BCNF through the derived `OrderID → City` and ends up as `(OrderID, City)`. **`Customer → City`** is
then in no relation and is lost. The order of splits matters for dependency preservation, not for
losslessness.

### Q20 — 3NF synthesis
**Answer:**

```
  Key:  Emp, Proj never on a RHS; {Emp, Proj}+ = all  ⇒  unique key {Emp, Proj}

  Minimal cover:
     {Emp, Proj} → Budget : Proj+ ∋ Budget ⇒ Emp extraneous ⇒ Proj → Budget (duplicate)
     Emp → Head           : Emp → Dept → Head ⇒ redundant
     G = { Emp → Dept ,  Dept → Head ,  Proj → Budget }

  One relation per LHS:    R1(Emp, Dept)   R2(Dept, Head)   R3(Proj, Budget)

  Key step:                no relation contains {Emp, Proj}  ⇒  add R4(Emp, Proj)

  Final:   R1(Emp, Dept)  R2(Dept, Head)  R3(Proj, Budget)  R4(Emp, Proj)
```

Without R4 the decomposition is lossy: nothing records which employee works on which project, and
the chase on R1–R3 never reaches an all-a row. No relation is contained in another, so none is
removed. All four relations happen to be in BCNF.

### Q21 — Binary lossless test
**Answer:** (A,B)+(A,C,D,E) · (C,D)+(A,B,C,E) · (A,C,E)+(A,B,C,D).

```
  R1 ∩ R2     (R1 ∩ R2)+    contains R1 or R2?
  ─────────   ──────────    ──────────────────────────────────────
  A           AB            ⊇ R1 = AB                    ✓ lossless
  B           B             no                           ✗
  C           CD            ⊇ R1 = CD                    ✓ lossless
  A           AB            R1 = ABE? no.  R2 = ACD? no  ✗
  AC          ABCDE         ⊇ both                       ✓ lossless
  C           CD            R1 = BC? no.  R2 = ACDE? no  ✗
```

Heath in the lecture's form: given X → Y, `(X ∪ Y)` and `(R − Y)` is lossless. The shared attributes
must determine one whole side. Sharing an attribute is not enough (row 4 shares A, but A does not
reach E).

### Q22 — Chase
**Answer:**

```
  pass 1
   D → A    R1, R2 agree on D (a4)       R1.A  b11 → a1
   C → B    R1, R3 agree on C (a3)       R1.B  b12 → a2
   AB → E   R1, R2, R3 agree on AB       E: R1 has a5 ⇒ R2.E b25 → a5,  R3.E b35 → a5
  pass 2    no change

  Final tableau
          A     B     C     D     E
  R1      a1    a2    a3    a4    a5     ◄── all a
  R2      a1    a2    b23   a4    a5
  R3      a1    a2    a3    b34   a5
```

(b) **Lossless.** Row R1 is all `a`.

(c) **None.**
```
  R1 ∩ R2 = D    D+ = AD     R1 = CDE?  R2 = ABD?   no
  R1 ∩ R3 = C    C+ = BC     R1 = CDE?  R3 = ABC?   no
  R2 ∩ R3 = AB   AB+ = ABE   R2 = ABD?  R3 = ABC?   no
```

No pair passes the binary test, yet the three-way join is lossless. That is why the matrix test exists
for more than two relations (E&N Alg. 15.3; SKS defers the n-ary test). R1 contains the candidate key
`{C, D}` (`CD+ = ABCDE`), which is exactly the row that fills up.

### Q23 — Dependency preservation
**Answer:** D1 preserving · D3 loses C → D · all four lossless · every relation of D4 in BCNF.

```
  projected FDs (minimal)                      lost
  D1  A→B | B→C | C→D                          none            ✓ preserving
  D2  A→B | A→C | C→D                          B → C           ✗
  D3  A→B | B→C | B→D                          C → D           ✗
  D4  A→B | A→C | A→D                          B → C, C → D    ✗
```

```
  ✓ D1                 each FD sits in its own relation
  ✗ D2                 A → C is preserved, but B → C is not: B and C never share a relation,
                       and nothing in {A→B, A→C, C→D} derives B → C
  ✓ D3 loses C → D     only B → D survives in (B, D)
  ✓ all lossless       each join shares a determinant (A, B or C) that is a key of one side
  ✗ D4                 loses two FDs
  ✓ D4 all BCNF        every two-attribute relation is in BCNF
```

D4 shows that "every relation is in BCNF" and "lossless" can both hold while the design still loses
FDs. Checking a lost FD needs a join on every update.

### Q24 — MVD and 4NF
**Answer:** statements 1, 2, 4.

```
  ✓ no FDs ⇒ all-key relation ⇒ BCNF holds trivially
  ✓ MVD complementation: X →→ Y ⇒ X →→ R − X − Y, i.e. Name →→ Language | Instrument
  ✗ Name →→ Language is non-trivial and Name is not a superkey ⇒ NOT 4NF
  ✓ decomposing on X →→ Y into (X ∪ Y) and (R − Y) is lossless (NJB′)
  ✗ Ana has 2 instruments ⇒ French must be paired with both:
       (Ana, French, piano), (Ana, French, guitar)   = 2 rows
```

The redundancy that BCNF cannot see is the cross product of independent multivalued facts. The
lecture stops at 3NF and mentions that higher normal forms exist. This is the first one above BCNF.

### Q25 — ER to relational
**Answer:** 1 → (b) · 2 → (d) · 3 → (a) · 4 → (c). (e) and (f) are unused.

```
  1  1:N        FK on the N side (EMPLOYEE.DeptNo)                  (b)
                (e) puts the FK on the 1 side: a department would need many EmpIDs
  2  M:N        own relation, PK = both FKs, Grade inside           (d)
                (f) PK {StudentID} would allow only one course per student
  3  multival.  own relation, PK = owner key + value                (a)
  4  weak       owner PK + partial key as PK, FK to owner           (c)
```

E&N steps 4, 5, 6, 2 (9.1.1). SKS 6.7 gives the same result, after merging the many-to-one
relationship schema into the N-side entity.

</details>

---

## Rules this quiz exercises

```
   1. An instance can REFUTE an FD with one pair of rows. It can never PROVE one.
   2. X → Y is trivial iff Y ⊆ X. Direction matters: X → Y says nothing about Y → X.
   3. Right sides split (decomposition). Left sides NEVER split: AB → C ⇏ A → C.
   4. X → Y ∈ F+ ⟺ Y ⊆ X+. One closure per left-hand side answers most questions.
   5. Attributes on no RHS are in EVERY candidate key. Start there, then extend.
   6. Superkey: X+ = R. Candidate key: superkey with no superkey proper subset.
   7. Equivalence = mutual coverage = the same closure for every determinant.
   8. Minimal cover: singleton RHS → drop extraneous LHS attributes → drop redundant FDs.
      It need not be unique and need not be a subset of F.
   9. 1NF is about atomic values and is invisible to the FD set.
  10. ON THIS COURSE: check 2NF against EACH candidate key separately (per-key primeness).
      A single-attribute PRIMARY key does not rule out a composite candidate key.
  11. Partial dependency ⇒ not 2NF ⇒ not 3NF. Transitive dependency ⇒ 2NF can hold, 3NF fails.
  12. BCNF: every non-trivial determinant is a superkey. 3NF adds the "or A is prime" escape.
  13. Heath: X → Y gives the lossless split (X ∪ Y), (R − Y). The shared part must be the determinant.
  14. More than two relations: run the chase. Pairwise tests can all fail on a lossless decomposition.
  15. BCNF decomposition is lossless but may lose FDs. 3NF synthesis keeps both, but add a key relation.
```
