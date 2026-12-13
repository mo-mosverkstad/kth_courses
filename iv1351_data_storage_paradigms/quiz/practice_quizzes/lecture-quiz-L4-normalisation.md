# Lecture Quiz L4 — Functional Dependencies and Normalisation

**21 questions · 19.75 points.** Built slide by slide from lecture 4 (`4.Normalization.pdf`, 39 slides).
Every question cites the slides it tests. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Conventions (the slides' own):
- `{A, B}` and `AB` both mean the attribute set; `X+` is the closure of X; `F+` is the closure of F; `⊧` = "implies".
- Rule names as on slide 18: **Reflexive, Augmentation, Transitive** (the axioms) and **Decomposition, Union,
  Pseudo-transitive** ("extra rules…for convenience").
- "Canonical cover" / "minimal cover" = slide 24's G: one attribute on every right-hand side.
- **2NF is judged per candidate key** (course convention, graded quiz 2): for each candidate key K, no proper
  subset of K may determine an attribute outside K.
- **BCNF is not in this deck.** Slide 38 stops at "1-3NF" and only says more normal forms exist. No question
  here needs BCNF.

---

## Q1. Where normalisation sits (0.75 pts) · slides 2–4

(a) Slide 2 lists four topics next to the "Data Modelling" circle. Write them in the slide's top-to-bottom order.
Topics: `Normalisation` · `E-R Modelling` · `Conceptual Design` · `Relational Modelling`

```
  1. ____________   2. ____________   3. ____________   4. ____________
```

(b) Match each of slide 2's other two circles to the label printed next to it.

```
  Circle                 Label
  ─────────────────────  ─────
  1. Data Systems         ____         (x) The SQL Language
  2. Data Analytics       ____         (y) Database Management System Internals
```

(c) Slide 3's "Database Design" column has three word groups on its left. Match each group to its layer.

```
  Word group                                   Layer
  ───────────────────────────────────────────  ─────
  1. users · actions · operations · exposed data   ____     (p) Tables
  2. schemata · attributes · constraints           ____     (q) Storage
  3. indexes · volumes · locations · bytes         ____     (r) Apps / Users with Views, Triggers, Stored Procedures
```

(d) Slide 4 repeats slide 3 and highlights one box: the part of the design process this lecture works on.
Which one?

```
( )  Entity-Relationship Diagrams (Conceptual Model)
( )  ANSI/SPARC architecture (Relational DB Model)
( )  schema diagram (Relational DB Model)
( )  Tables (Database Design)
( )  Storage (Database Design)
```

---

## Q2. Design #1 vs Design #2, top-down vs bottom-up (1 pt) · slides 5, 10

(a) Mark every statement that matches slides 5 and 10.

```
[ ]  Design #1 is one wide table with the columns Title, Author, Genre, Height,
     Publisher, Copies, …

[ ]  In Design #2, Book.Publisher points to Publisher.ID and Book.Author points to Author.ID.

[ ]  In Design #2, Order.Supplier points to Supplier.ID and Order.Book points to Book.ISBN.

[ ]  Slide 10 calls Bottom-Up the most common approach.

[ ]  Slide 10 says Top-Down is driven by intuition and "can be perfected with 'math'".

[ ]  Slide 10 says Bottom-Up needs no domain knowledge, because the FDs do all the work.

[ ]  Slide 10's verdict: "There is no 'right' approach".
```

(b) Slide 10's bottom-up route starts from these FDs (treat `Book_ISBN` and `ISBN` as the same attribute):

```
  Info → {Date, Amount}         Sale → {Info, Book_ISBN}        Author → Name
  Author → Nationality          Order → {Supplier, ISBN}        ISBN → {Author, Publisher, Copies}
```

```
  {Sale}+ = ______________________________________     number of attributes in {Sale}+ = ____
```

---

## Q3. The slide's anomalies on a new Book table (1 pt) · slide 6

`Book(ISBN, Title, PublisherID, PublisherName, Publisher_site)`, primary key `ISBN`, with
`PublisherID → {PublisherName, Publisher_site}` (the slide 26 schema).

```
  ISBN      │ Title                       │ PublisherID │ PublisherName │ Publisher_site
  ──────────┼─────────────────────────────┼─────────────┼───────────────┼──────────────────
  179945632 │ Fundamentals of DB          │ 3234        │ Pearson       │ pearson.com
  261180447 │ Database System Concepts    │ 4410        │ McGraw-Hill   │ mheducation.com
  454678345 │ Physics & Philosophy        │ 5120        │ Penguin       │ penguin.co.uk
  678674356 │ New Machiavelli, The        │ 5120        │ Penguin       │ penguin.co.uk
  345353453 │ Data Mining Handbook        │ 6001        │ Apress        │ apress.com
  786878678 │ Text Mining Handbook        │ 6001        │ Apress        │ apress.com
  590221873 │ Pro SQL Server              │ 6001        │ Apress        │ apress.com
  343423423 │ Statistical Decision Theory │ 7002        │ MIT Press     │ mitpress.mit.edu
```

(a) Apress moves its site to `apress.org`. Rows that must change: `____`

(b) Of the 8 stored `Publisher_site` values, how many are redundant copies of a fact already stored? `____`

(c) Which publishers disappear from the database completely if their (only) book row is deleted? `____________`

(d) Label each situation with the slide's anomaly heading: `INSERT`, `UPDATE` or `DELETION`.

```
  1. Springer (PublisherID 8100) has signed no books yet and cannot be recorded.           ____
  2. Someone changes Apress's site in rows 345353453 and 786878678 but forgets 590221873.  ____
  3. Book 261180447 goes out of print, its row is deleted, and McGraw-Hill is gone.        ____
  4. A new Penguin book is typed in with site "penguin.com", so 5120 now has two sites.    ____
```

---

## Q4. Practitioner or scientist? (0.5 pts) · slides 7–9

Label each guideline `P` (slide 7, "Domain Expert/Practitioner", "Pro-Tips") or `S` (slide 8, "Database Scientist").

```
  1. Avoid attributes which can be often NULL.                                    ____
  2. Prove that your database schema is minimal.                                  ____
  3. Each table schema describes one entity or relationship between entities
     with a PK each.                                                              ____
  4. Analyse exhaustively hidden dependencies in data.                            ____
  5. Link schemas via PK and FK attributes only.                                  ____
  6. Eliminate redundancy using math.                                             ____
  7. Further split schemas (and conquer) until no anomalies are possible.         ____
```

Slide 9 ("Good Intuition" vs "Math + Rules") ends with: "The perfect design requires `______________`".

---

## Q5. Normalisation in a nutshell, and in practice (0.75 pts) · slides 11–12

(a) Slide 11 decomposes `(ISBN, Title, AuthorID, AuthorName, Genre, Height, PublisherID, PublisherName, Publisher_site)`
and writes the No-Loss Property as `Book ⋈ Writes ⋈ Author ⋈ Publisher`. Match each piece to its name.

```
  1. (ISBN, Title, Genre, Height, PublisherID, AuthorID)     ____
  2. (ISBN, AuthorID)                                       ____
  3. (AuthorID, AuthorName)                                 ____
  4. (PublisherID, PublisherName, Publisher_Site)           ____
```

(b) Mark every statement that matches slides 11–12.

```
[ ]  Normalisation is "the process of making a good schema design", "a set of
     principles + methodologies".

[ ]  The wide table on slide 11 has the key {ISBN} alone.

[ ]  The No-Loss Property means that joining the pieces gives back exactly the
     original table.

[ ]  Objective: "Generate tables whose attributes depend on the complete primary
     key and nothing else."

[ ]  Constraint: "Maintain all dependencies between attributes in a database
     decomposition."

[ ]  Slide 12 says attribute dependencies and functional dependencies are two
     different things.
```

---

## Q6. The FD definition, tested on data (0.75 pts) · slides 13–14, 30

(a) Slide 13 states X → Y for any instance r(R). Pick the slide's condition.

```
( )  given r1, r2 ∈ r(R):  r1.Y = r2.Y  ⟹  r1.X = r2.X
( )  given r1, r2 ∈ r(R):  r1.X = r2.X  ⟹  r1.Y = r2.Y
( )  given r1, r2 ∈ r(R):  r1.X ≠ r2.X  ⟹  r1.Y ≠ r2.Y
( )  there is at least one pair r1, r2 with r1.X = r2.X and r1.Y = r2.Y
```

(b) Like slide 30, "derive relationships FROM the data". Mark every statement that is correct.

```
   A │ B │ C
  ───┼───┼───
   2 │ 4 │ 1
   2 │ 4 │ 3
   5 │ 4 │ 1
   5 │ 6 │ 7
   8 │ 6 │ 2
```

```
[ ]  The data is consistent with C → B.

[ ]  The data is consistent with {A, C} → B.

[ ]  The data is consistent with A → B.

[ ]  The data is consistent with {A, B} → C.

[ ]  The data is consistent with C → {A, B}, the FD slide 30 reads off its own table.

[ ]  Because the data is consistent with C → B, C → B is an FD of the schema.
```

---

## Q7. Slide 16's observations (0.5 pts) · slides 14, 16

Exactly one statement is true.

```
( )  From {SSN} → {Name, Address, Birthdate}, Armstrong's axioms derive
     {Name, Birthdate} → {SSN}.

( )  {ChickenID} → {EggID} and {EggID} → {ChickenID} say the same thing, so if one
     holds the other does too.

( )  Whether {EggID} → {ChickenID} holds is the designer's call, from "observation +
     domain intuition", not something the axioms decide.

( )  Slide 16's "Which FDs should we focus in a schema with 1000 attributes" is
     answered by writing out every FD of F+ by hand.
```

---

## Q8. Implication, soundness, completeness (0.75 pts) · slides 17–18, 20

Mark every statement that matches the slides.

```
[ ]  F ⊧ X → Y iff any extension r(R) that satisfies every FD in F also satisfies X → Y.

[ ]  Reflexive, Augmentation and Transitive "suffice to compute F+". The slide calls
     this property "complete".

[ ]  "Sound" means the rules "do not produce illegal FDs".

[ ]  Decomposition, Union and Pseudo-transitive are required on top of the three
     axioms, because F+ cannot be computed without them.

[ ]  Reflexive, as written on slide 18:  X → Y ⟹ X ⊇ Y.

[ ]  Slide 20 defines  X+ = { A ∣ {X → A} ∈ F+ }.

[ ]  F+ holds only the FDs written in F plus their decompositions.
```

---

## Q9. "Compute F+" in the style of slide 19 (1 pt) · slides 18–19

`R(A, B, C, D, E, G)`,  `F = { A → {C, D} ,  {B, C} → E ,  E → G }`

Label every step with the slide-18 rule it uses, or `INVALID` if the step is not a legal derivation.
Labels: `Reflexive · Augmentation · Transitive · Decomposition · Union · Pseudo-transitive · INVALID`
(a label may be used more than once).

```
  Step                                                           Rule
  ─────────────────────────────────────────────────────────────  ──────────────────
  1. A → {C, D}                       ⊧  A → C                   ________________
  2. A → C                            ⊧  {A, B} → {B, C}         ________________
  3. {A, B} → {B, C} ,  {B, C} → E    ⊧  {A, B} → E              ________________
  4. A → C ,  {B, C} → E              ⊧  {A, B} → E              ________________
  5. {A, B} → E                       ⊧  A → E                   ________________
  6. {A, B} ⊇ {B}                     ⊧  {A, B} → B              ________________
  7. {A, B} → B ,  {A, B} → E         ⊧  {A, B} → {B, E}         ________________
  8. {A, B} → E ,  E → G              ⊧  {A, B} → G              ________________
```

---

## Q10. ⚠️ Closures to the fixpoint (1.5 pts) · slides 20–21

`R(A, B, C, D, E, G, H)`,  `F = { {C, H} → G ,  E → H ,  A → {B, C} ,  D → E ,  B → D }`
(The FDs are listed in this order on purpose.)

(a) Compute `{A}+` exactly as slide 21 does: one line per growth step, each with its "since".

```
  {A}
  ____________________  since  ____________
  ____________________  since  ____________
  ____________________  since  ____________
  ____________________  since  ____________
  ____________________  since  ____________

  {A}+ = ______________________
```

(b) A student scans F once, top to bottom, and stops. What set do they write? `____________`

(c) Another student writes `{A}+ = {B, C, D, E, G, H}`. What is wrong? `______________________`

(d) Fill in the table.

```
  X        │ X+               │ superkey of R?
  ─────────┼──────────────────┼───────────────
  {C, D}   │                  │
  {B}      │                  │
  {B, C}   │                  │
  {C, E}   │                  │
```

(e) All candidate keys of R: `____________`

---

## Q11. Keys as FDs, found with closures (1 pt) · slides 15, 22, 26

`R(A, B, C, D, E, G)`,  `F = { A → B ,  {B, C} → D ,  D → {A, E} ,  E → G }`

```
  Attributes on no right-hand side: ________      (they are in every candidate key)

  X          │ X+               │ superkey? │ candidate key?
  ───────────┼──────────────────┼───────────┼───────────────
  {C}        │                  │           │
  {A, C}     │                  │           │
  {B, C}     │                  │           │
  {C, D}     │                  │           │
  {C, E}     │                  │           │
  {A, C, D}  │                  │           │

  All candidate keys: ______________     prime: ________     non-prime: ________
```

Per slide 15, which one of them is the primary key? `______________________`

---

## Q12. Covers and equivalence (1 pt) · slide 23

```
  F = { A → B ,  B → C ,  C → A ,  A → D }
  E = { A → {B, C, D} ,  B → A ,  C → B }
  W = { A → B ,  B → A ,  C → D ,  A → C }
```

(a) Fill in the closures.

```
        │  A+   │  B+   │  C+
  ──────┼───────┼───────┼───────
    F   │       │       │
    E   │       │       │
    W   │       │       │
```

(b) Mark every statement that is correct.

```
[ ]  F and E are equivalent.

[ ]  F and W are equivalent.

[ ]  F covers W, i.e. F+ ⊧ W.

[ ]  W covers F, i.e. W+ ⊧ F.

[ ]  E covers W.

[ ]  W ∪ { C → A } is equivalent to F.
```

---

## Q13. ⚠️ Minimal cover with the slide-25 algorithm (1.5 pts) · slide 25

`R(A, B, C, D, E)`,  `F = { {A, B} → C ,  A → D ,  D → B ,  {C, D} → E ,  {E, A} → C ,  A → E }`

```
  Step 1 — canonical form (decomposition):
     ______________________________________________

  Step 2 — remove redundant attributes on the left side (don't change F+).
     Closures you need:  A+ = ________   B+ = ________   C+ = ____   D+ = ____   E+ = ____
     {A, B} → C   becomes  ________   because  ______________________________
     {E, A} → C   becomes  ________   because  ______________________________
     {C, D} → E   becomes  ________   because  ______________________________
     after step 2:  ______________________________________________

  Step 3 — remove redundant FDs (don't change F+). Show the closure for each removal:
     ______________________________________________

  Minimal cover G = ______________________     |G| = ____
```

(f) A student drops `A` from `{A, B} → C` and keeps `B → C`. Prove with one closure that this changes F+.
`______________________`

(g) A student computes `A+` with a single pass over F in the listed order. What do they get, and what do they
then wrongly conclude about `{A, B} → C`? `______________________`

---

## Q14. The slide's three characteristics of G (1 pt) · slides 24–25

Same F as Q13. For each set, write the number of the slide-24 characteristic it breaks
(`1` Canonical Form, `2` Irreducibility, `3` No Redundancy), `OK` if it is a minimal cover of F, or
`NOT A COVER` if it is not equivalent to F.

```
  (a)  { A → C ,  A → D ,  D → B ,  {C, D} → E ,  A → E }        ________
  (b)  { {A, B} → C ,  A → D ,  D → B ,  {C, D} → E }             ________
  (c)  { A → {C, D} ,  D → B ,  {C, D} → E }                      ________
  (d)  { A → C ,  A → D ,  D → B ,  {C, D} → E }                  ________
  (e)  { A → C ,  A → B ,  D → B ,  {C, D} → E }                  ________
```

Write the three steps of slide 25's "Canonical Form Algorithm" in order:
`1. ______________  2. ______________  3. ______________`

---

## Q15. Heath's theorem on the Publisher example (1 pt) · slides 26–27

`R(ISBN, Title, PublisherID, PublisherName, Publisher_site)`
`F = { ISBN → {Title, PublisherID} ,  PublisherID → {PublisherName, Publisher_site} }`

(a) Mark every decomposition that is **guaranteed lossless** (some FD X → Y in F+ gives it as `X ∪ Y` and `R − Y`).

```
[ ]  1.  (ISBN, Title, PublisherID)            +  (PublisherID, PublisherName, Publisher_site)

[ ]  2.  (ISBN, Title, PublisherName)          +  (PublisherName, PublisherID, Publisher_site)

[ ]  3.  (ISBN, Title, PublisherID, PublisherName)  +  (PublisherID, Publisher_site)

[ ]  4.  (ISBN, Title)                         +  (ISBN, PublisherID, PublisherName, Publisher_site)

[ ]  5.  (ISBN, Title, PublisherID)            +  (ISBN, PublisherName, Publisher_site)

[ ]  6.  (ISBN, Title, PublisherID)            +  (Title, PublisherName, Publisher_site)
```

(b) Slide 26 adds "(maintains all FDs in F)". One of your lossless answers does **not** keep every FD of F inside
a single table. Which decomposition, and which FD is lost? `______________________`

---

## Q16. 1NF: the slide's three solutions, counted (1 pt) · slides 31–33

`Book(ISBN, Title, Genres)` where `Genres` is a set, just like slide 32's `AuthorId = {3433, 5522}`:

```
  ISBN      │ Title                 │ Genres
  ──────────┼───────────────────────┼──────────────────────────────────────
  454678345 │ Physics & Philosophy  │ {science, philosophy}
  678674356 │ New Machiavelli, The  │ {fiction}
  345353453 │ Data Mining Handbook  │ {data_science, statistics, computing}
  179945632 │ Fundamentals of DB    │ {data_science}
```

(a) Fill in the table for the three solutions on slide 33.

```
  Slide 33 option                                  Slide's verdict   Count
  ───────────────────────────────────────────────  ───────────────   ──────────────────────────────
  1. new relation for the multi-valued attribute    ____________     Book rows ____ , BookGenre rows ____
  2. {ISBN, Genre} as PK, replicate data            ____________     rows ____ , Title stored ____ times
  3. split into more attributes in Book             ____________     Genre columns ____ , NULLs ____
```

(b) Under option 2, why can `ISBN` alone no longer be the key? `______________________`

---

## Q17. 2NF, the slide's way (1 pt) · slides 34–35

`BOOK_AUTHOR(ISBN, AuthorId, Title, AuthorName, Royalty)`
`F = { ISBN → Title ,  AuthorId → AuthorName ,  {ISBN, AuthorId} → Royalty }`

```
  (a) Candidate key(s): ______________

  (b) Dependencies that break slide 35's 2NF condition: ______________________

  (c) Decompose with Heath, first on ISBN → Title:
        R1 = ______________   R2 = ______________________   Is R2 in 2NF? ____

      then on AuthorId → AuthorName (applied to R2):
        R3 = ______________   R4 = ______________________

  (d) Final 2NF schema with keys: ______________________________________
```

---

## Q18. ⚠️ Per-key 2NF on a stock table (1 pt) · slide 35

`STOCK(ISBN, Branch, Shelf, Copies)`. At a given branch, each book sits on one shelf and has one number of copies.
Every shelf code belongs to exactly one branch.

```
  F = { {ISBN, Branch} → Shelf ,  {ISBN, Branch} → Copies ,  Shelf → Branch }
```

Mark every statement that is correct (use the course's per-key reading of slide 35).

```
[ ]  The candidate keys are {ISBN, Branch} and {ISBN, Shelf}.

[ ]  ISBN, Branch and Shelf are prime. Copies is the only non-prime attribute.

[ ]  Checked against K2 = {ISBN, Shelf}: Shelf ⊂ K2 determines Branch, which lies
     outside K2.

[ ]  Copies depends on a proper subset of some candidate key.

[ ]  STOCK is not in 2NF on this course, and therefore not in 3NF.

[ ]  STOCK is in 2NF, because Branch belongs to the candidate key {ISBN, Branch}.

[ ]  Shelf → ISBN can be derived from F.

[ ]  Heath on Shelf → Branch gives (Shelf, Branch) and (ISBN, Shelf, Copies),
     and that decomposition is lossless.
```

---

## Q19. 3NF, the slide's chain made longer (1 pt) · slides 36–37

`PUBLISHED(ISBN, Title, PublisherID, PublisherName, CountryCode, CountryName)`
`F = { ISBN → {Title, PublisherID} ,  PublisherID → {PublisherName, CountryCode} ,  CountryCode → CountryName }`

```
  (a) Candidate key(s): ________      Is PUBLISHED in 2NF? ____

  (b) FDs of F that break slide 37's condition
      "X → Y ∈ F+ ⟹ X is a candidate key" for non-prime Y:  ______________________

  (c) Heath, first on CountryCode → CountryName:
        R1 = ______________   R2 = ________________________________
      then on PublisherID → {PublisherName, CountryCode} (applied to R2):
        R3 = ______________________   R4 = ______________

  (d) If you instead split PUBLISHED first on PublisherID → {PublisherName, CountryCode},
      the remainder R − Y is ______________________________ .
      Is that remainder in 3NF? ____   Why? ______________________
```

---

## Q20. The normalisation pipeline (0.5 pts) · slides 28–29, 31, 34, 36, 38

(a) Order the boxes of slides 28–36: `2nd Normal Form` · `Schema FDs` · `3rd Normal Form` · `1st Normal Form` · `…`

```
  ________ → ________ → ________ → ________ → ________
```

(b) Match each normal form to the caption under its box.

```
  1. 1st Normal Form   ____     (u) "Strict Key Dependencies"
  2. 2nd Normal Form   ____     (v) "Decomposition (lossless) of transitive FDs"
  3. 3rd Normal Form   ____     (w) "Atomic Attributes (no sets)", "Attribute-level Normalisation"
```

(c) Slide 38: "More normal forms are possible e.g. up to `____` NF but `____` is generally considered the defacto
standard in database design."

---

## Q21. Highest normal form (1.25 pts) · slides 28–37

Write `not 1NF`, `1NF`, `2NF` or `3NF` (the slides stop at 3NF). Each F is complete.

```
  Relation                                    F                                          Highest NF
  ──────────────────────────────────────────  ─────────────────────────────────────────  ──────────
  R1(A, B, C, D, E, G)                        Q11's F                                     ________
  R2(ISBN, Title, PublisherID, PublisherName) ISBN → {Title, PublisherID},
                                              PublisherID → PublisherName                 ________
  R3(PublisherID, PublisherName,
     Publisher_site)                          PublisherID → {PublisherName, Publisher_site} ________
  R4 Book(ISBN, Title, AuthorIds),
     AuthorIds = {3433, 5522}                 ISBN → {Title, AuthorIds}                   ________
  R5(ISBN, AuthorId, Position)                {ISBN, AuthorId} → Position,
                                              {ISBN, Position} → AuthorId                 ________
  R6(A, B, C)  (slide 30's table)             C → {A, B}                                  ________
```

---

## Answer sheet

```
  Q1  (a) 1:____ 2:____ 3:____ 4:____  (b) 1:_ 2:_  (c) 1:_ 2:_ 3:_  (d) ____
  Q2  (a) ________________   (b) {Sale}+ = ______________  size ____
  Q3  (a) ____  (b) ____  (c) ____________  (d) 1:____ 2:____ 3:____ 4:____
  Q4  1:_ 2:_ 3:_ 4:_ 5:_ 6:_ 7:_   slide 9: ______________
  Q5  (a) 1:______ 2:______ 3:______ 4:______   (b) ________________
  Q6  (a) ____   (b) ________________
  Q7  ____
  Q8  ________________
  Q9  1:____ 2:____ 3:____ 4:____ 5:____ 6:____ 7:____ 8:____
  Q10 (a) {A}+ = ________  (b) ________  (c) ________  (d) table  (e) ________
  Q11 keys ________  prime ________  non-prime ________  PK ________
  Q12 (a) table   (b) ________________
  Q13 G = ______________________  |G| = ____   (f) ________  (g) ________
  Q14 a:____ b:____ c:____ d:____ e:____   steps 1:____ 2:____ 3:____
  Q15 (a) ________________   (b) ________________
  Q16 (a) verdicts ____ ____ ____  counts ____ ____ | ____ ____ | ____ ____   (b) ________
  Q17 (a) ____  (b) ________  (c) R1 R2 / R3 R4  (d) ________________
  Q18 ________________
  Q19 (a) ____ ____  (b) ________  (c) R1 R2 / R3 R4  (d) ________ ____ ________
  Q20 (a) ________________  (b) 1:_ 2:_ 3:_  (c) ____ ____
  Q21 R1:____ R2:____ R3:____ R4:____ R5:____ R6:____
```

---

## Slide coverage

| Slides | Slide topic | Question(s) |
|---|---|---|
| 1 | title | — |
| 2 | "Let's talk about design": Data Modelling / Systems / Analytics | Q1 |
| 3 | the design process: Conceptual Model, Relational DB Model, Database Design | Q1 |
| 4 | same, schema diagram highlighted | Q1 |
| 5 | Motivation: Design #1 vs Design #2 | Q2 |
| 6 | Design pitfalls: redundancy, INSERT / UPDATE / DELETION anomalies | Q3 |
| 7 | Empirical guidelines (practitioner pro-tips) | Q4 |
| 8 | Scientific guidelines (database scientist) | Q4 |
| 9 | Experience + intuition vs formal approach | Q4 |
| 10 | Composition vs de-composition, top-down vs bottom-up, bottom-up FDs | Q2 |
| 11 | Normalisation in a nutshell, decomposition, No-Loss Property | Q5 |
| 12 | Normalisation in practice: objective, constraint, FDs | Q5 |
| 13 | FD definition, r1.X = r2.X ⟹ r1.Y = r2.Y | Q6 |
| 14 | FDs on attribute sets, "who defines these" | Q6, Q7 |
| 15 | Keys as FDs: superkey, candidate key, primary key | Q11 |
| 16 | Observations: Chicken/Egg, SSN vs {Name, Birthdate} | Q7 |
| 17 | Implications and closures, F+, F ⊧ X → Y | Q8 |
| 18 | Armstrong's axioms, sound/complete, extra rules | Q8, Q9 |
| 19 | Example "Compute F+" step by step | Q9 |
| 20 | Determining closures X+ | Q8, Q10 |
| 21 | Example {A, B}+ step by step | Q10 |
| 22 | Usage: K superkey iff K+ = R | Q10, Q11 |
| 23 | Cover and equivalence | Q12 |
| 24 | Canonical cover and its three characteristics | Q14 |
| 25 | Canonical form algorithm (3 steps) | Q13, Q14 |
| 26 | Main take-aways: keys, lossless decomposition of the Publisher table | Q11, Q15 |
| 27 | Lossless decomposition, Heath's theorem | Q15, Q17, Q18, Q19 |
| 28–29 | Normalisation pipeline (Schema FDs highlighted on 29) | Q20 |
| 30 | Setting up all FDs: deriving FDs from data, domain expertise | Q6, Q21 |
| 31 | pipeline, 1NF highlighted | Q20 |
| 32 | 1NF: the multi-author problem | Q16, Q21 |
| 33 | 1NF: three solutions | Q16 |
| 34 | pipeline, 2NF highlighted | Q20 |
| 35 | 2NF condition and the ISBN/AuthorId example | Q17, Q18, Q21 |
| 36 | pipeline, 3NF highlighted | Q20 |
| 37 | 3NF condition and the ISBN → PublisherID → PublisherName example | Q19, Q21 |
| 38 | Summary: up to 7th NF, 3NF the de facto standard | Q20 |
| 39 | readings | — |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — Where normalisation sits · slides 2–4
**Answer:** (a) Conceptual Design, E-R Modelling, Relational Modelling, Normalisation · (b) 1 → y, 2 → x ·
(c) 1 → r, 2 → p, 3 → q · (d) **schema diagram (Relational DB Model)**.

```
  Data Modelling   ← Conceptual Design → E-R Modelling → Relational Modelling → Normalisation
  Data Systems     ← "Database Management System Internals"
  Data Analytics   ← "The SQL Language"

  Database Design column (slide 3):
     users, actions, operations, exposed data  ─►  Apps/Users, View, Triggers, Stored Procedures
     schemata, attributes, constraints         ─►  Tables
     indexes, volumes, locations, bytes        ─►  Storage
```

Normalisation is the last Data Modelling step. Slide 4 greys out everything but the "schema diagram" under
"Relational DB Model": normalisation reworks the relation schemas produced by relational modelling, before any
tables, views or storage decisions. ER diagrams belong to the earlier conceptual stage; Tables and Storage come later.

### Q2 — Design #1 vs #2 · slides 5, 10
**Answer (a):** statements 1, 2, 3, 5, 7.

```
  ✓ #1 is the single table Title | Author | Genre | Height | Publisher | Copies | …
  ✓ the pink arrows: Book.Author → Author.ID, Book.Publisher → Publisher.ID
  ✓ Order.Supplier → Supplier.ID, Order.Book → Book.ISBN
  ✗ slide 10: "Top-Down (most common)", "Bottom-Up (less common)"
  ✓ Top-Down arrow is labelled "Intuition"; "can be perfected with 'math'"
  ✗ Bottom-Up "still requires some 'domain knowledge' + intuition"
  ✓ "There is no 'right' approach"
```

**Answer (b):** `{Sale}+ = {Sale, Info, ISBN, Date, Amount, Author, Publisher, Copies, Name, Nationality}`, **10** attributes.

```
  {Sale}
  {Sale, Info, ISBN}                                   since Sale → {Info, Book_ISBN}
  {Sale, Info, ISBN, Author, Publisher, Copies}        since ISBN → {Author, Publisher, Copies}
  + Date, Amount                                       since Info → {Date, Amount}
  + Name, Nationality                                  since Author → Name, Author → Nationality
  nothing else fires (Order is never reached)          10 attributes
```

That chain is why Sale, Book and Author end up as separate tables in Design #2: each determinant gets its own table.

### Q3 — Anomalies · slide 6
**Answer:** (a) **3** · (b) **3** · (c) **Pearson, McGraw-Hill, MIT Press** · (d) 1 INSERT, 2 UPDATE, 3 DELETION, 4 INSERT.

```
  rows per PublisherID:  3234:1  4410:1  5120:2  6001:3  7002:1
  (a) Apress = 6001 appears in 3 rows                         ─► 3 updates
  (b) 8 stored sites − 5 distinct publishers                  ─► 3 redundant copies
  (c) publishers with exactly one row: 3234, 4410, 7002       ─► Pearson, McGraw-Hill, MIT Press
```

```
  1  no ISBN to put in the key ⇒ "how to add [a publisher] with no registered books?"   INSERT
  2  one fact in 3 rows, 2 changed ⇒ "Updating publisher website per publisher reference" UPDATE
  3  same shape as the slide's "Deleting 'MIT Press' also deletes 'Statistical Decision
     Theory'", seen from the other side: deleting the book loses the publisher          DELETION
  4  the slide's second INSERT bullet: "how to add rows consistently"                     INSERT
```

The slide names the cause "1. Redundancy" ("publisher site / row") and the symptoms "2. Anomalies". Splitting
along PublisherID → {PublisherName, Publisher_site} (slide 26) removes all four.

### Q4 — Practitioner or scientist · slides 7–9
**Answer:** 1 P · 2 S · 3 P · 4 S · 5 P · 6 S · 7 P. Slide 9: "**both mindsets!**"

Slide 7 has four pro-tips (1, 3, 5, 7). Slide 8 has three scientific guidelines (2, 4, 6) under "'Pro-tips are for
newbies'". Slide 9 sets "Good Intuition" against "Math + Rules" and settles it: the perfect design requires both.

### Q5 — Nutshell and practice · slides 11–12
**Answer (a):** 1 Book · 2 Writes · 3 Author · 4 Publisher.
**Answer (b):** statements 1, 3, 4, 5.

```
  ✓ slide 11, word for word
  ✗ the wide table underlines ISBN AND AuthorID: key {ISBN, AuthorID}
    (one book has several authors, so ISBN alone repeats)
  ✓ "No-Loss Property": Book ⋈ Writes ⋈ Author ⋈ Publisher returns the original,
    no tuple lost and none invented
  ✓ objective, slide 12
  ✓ constraint, slide 12
  ✗ "Attribute dependencies are ALSO KNOWN AS functional dependencies"
```

Writes (ISBN, AuthorID) is the many-to-many link. Slide 11's Book piece also keeps AuthorID; only the four-way
join statement matters here.

### Q6 — FD definition on data · slides 13–14, 30
**Answer (a):** `r1.X = r2.X ⟹ r1.Y = r2.Y`.
**Answer (b):** statements 1 and 2 only.

```
  C → B        C=1: rows 1,3 → B 4,4; C=3,7,2 occur once            ✓ consistent
  {A,C} → B    all five (A,C) pairs distinct, no pair can disagree   ✓ consistent
  A → B        A=5: rows 3,4 → B 4 vs 6                             ✗
  {A,B} → C    (2,4): rows 1,2 → C 1 vs 3                           ✗
  C → {A,B}    C=1: rows 1,3 → A 2 vs 5                             ✗
  "therefore an FD of the schema"                                  ✗
```

Distractor (a1) is the reverse direction (Y → X). (a3) is not the definition. (a4) talks about one pair, but the
definition quantifies over all pairs. On (b6): data can only refute an FD. Slide 30 pairs "derive relationships FROM
the data" with "Domain Expertise is crucial", and slide 14 says "The designer knows which FDs hold through
observation + domain intuition". A future row (C=1, B=6) would break C → B unless the domain forbids it.

### Q7 — Observations · slides 14, 16
**Answer:** *Whether {EggID} → {ChickenID} holds is the designer's call …*

```
  ✗ SSN → {Name, Address, Birthdate} says nothing about the reverse direction;
    {Name, Birthdate}+ = {Name, Birthdate} under that single FD
  ✗ X → Y and Y → X are independent (an egg has one chicken; a chicken lays many eggs)
  ✓ slide 14: FDs come from "observation + domain intuition"
  ✗ slides 17–20 answer "how many FDs": compute closures systematically, in practice
    X+ for attribute sets (slide 20), not a hand-written F+
```

### Q8 — Implication, soundness, completeness · slides 17–18, 20
**Answer:** statements 1, 2, 3, 6.

```
  ✓ slide 17's definition of F ⊧ X → Y
  ✓ "Suffice to compute F+ (complete)"
  ✓ "Do not produce illegal FDs (sound)"
  ✗ slide 18: "extra rules…for convenience". They follow from the three axioms
  ✗ reversed: the slide writes  X ⊇ Y ⟹ X → Y
  ✓ slide 20
  ✗ F+ is ALL implied FDs (slide 17), including every trivial one and every chain
```

### Q9 — Name the rule · slides 18–19
**Answer:** 1 Decomposition · 2 Augmentation · 3 Transitive · 4 Pseudo-transitive · 5 **INVALID** · 6 Reflexive ·
7 Union · 8 Transitive.

```
  1  X → YZ ⊧ X → Y                          with X=A, Y=C, Z=D
  2  X → Y ⊧ XZ → YZ                         augment A → C by Z = B
  3  X → Y, Y → Z ⊧ X → Z                    X=AB, Y=BC, Z=E
  4  X → Y, WY → Z ⊧ WX → Z                  X=A, Y=C, W=B: BA → E  (same result as 2+3 in one step)
  5  left sides never split:  A+ = {A, C, D} ∌ E                       INVALID
  6  X ⊇ Y ⟹ X → Y                           {A,B} ⊇ {B}
  7  X → Y, X → Z ⊧ X → YZ
  8  chain AB → E → G
```

Check by closure: `{A,B}+ = {A,B,C,D,E,G}`, so steps 2, 3, 4, 6, 7, 8 are all in F+. Steps 1–3 copy the
slide-19 pattern (decomposition, augmentation, transitivity) on a new F.

### Q10 — ⚠️ Closure to the fixpoint · slides 20–21
**Answer (a):**

```
  {A}
  {A, B, C}                 since A → {B, C}
  {A, B, C, D}              since B → D
  {A, B, C, D, E}           since D → E
  {A, B, C, D, E, H}        since E → H
  {A, B, C, D, E, G, H}     since {C, H} → G
  {A}+ = {A, B, C, D, E, G, H} = R
```

Scanning F in the listed order takes **five passes**: pass 1 adds B, C (A → BC) then D (B → D); pass 2 adds E
(D → E, which comes after E → H in the list); pass 3 adds H; pass 4 adds G; pass 5 changes nothing. That last pass
is the fixpoint test.

**(b)** `{A, B, C, D}`. In one pass `{C,H} → G` and `E → H` are tested before H and E exist, and `D → E` fires only
after the scan has passed it. Slide 19: "repeat until all possible FDs have been derived".

**(c)** It leaves out A itself. Every closure starts from X (slide 21's first line is `{A, B}`), because X → X holds
by Reflexive. Without A, `{A}+ = R` and the superkey test fail.

**(d)**

```
  X        │ X+                   │ superkey?
  ─────────┼──────────────────────┼──────────
  {C, D}   │ {C, D, E, G, H}      │ no    D → E, E → H, CH → G  (3 growth steps)
  {B}      │ {B, D, E, H}         │ no    B → D, D → E, E → H   (no C, so G never fires)
  {B, C}   │ {B, C, D, E, G, H}   │ no    everything except A
  {C, E}   │ {C, E, G, H}         │ no
```

**(e)** `{A}` only. A is on no right-hand side, so it is in every key, and `{A}+ = R` already.

### Q11 — Keys via closures · slides 15, 22, 26
**Answer:** never on a RHS: **C**. Candidate keys **{A, C}, {B, C}, {C, D}**. Prime {A, B, C, D}; non-prime {E, G}.

```
  X          │ X+               │ superkey │ candidate key
  ───────────┼──────────────────┼──────────┼──────────────
  {C}        │ {C}              │ no       │ no
  {A, C}     │ ABCDEG           │ yes      │ yes   A → B, BC → D, D → AE, E → G
  {B, C}     │ ABCDEG           │ yes      │ yes   BC → D, D → AE, A → B, E → G
  {C, D}     │ ABCDEG           │ yes      │ yes   D → AE, A → B, E → G
  {C, E}     │ {C, E, G}        │ no       │ no
  {A, C, D}  │ ABCDEG           │ yes      │ no    contains {A, C} (and {C, D})
```

Slide 15: superkey ⟺ `K → {A1, …, An}`; slide 22: test it as `K+ = R`. Candidate keys are the minimal
("irreducible") ones. Every key must contain C, and C+ = {C}, so try C plus one attribute: A, B and D work, E and G
do not. **Primary key:** any one of the three. Slide 15 says the PK is "the one candidate key chosen by the
designer"; the FDs do not pick it.

### Q12 — Covers and equivalence · slide 23
**Answer (a):**

```
        │  A+    │  B+    │  C+
  ──────┼────────┼────────┼────────
    F   │ ABCD   │ ABCD   │ ABCD
    E   │ ABCD   │ ABCD   │ ABCD
    W   │ ABCD   │ ABCD   │ CD
```

**Answer (b):** statements 1, 3, 5, 6.

```
  ✓ F ≡ E      same closure for every left side (D+ = D in both)
  ✗ F ≡ W      F gives C → A (C → A in F); under W, C+ = CD
  ✓ F+ ⊧ W     A→B ✓, B→A (B→C→A) ✓, C→D (C→A→D) ✓, A→C (A→B→C) ✓
  ✗ W+ ⊧ F     fails on C → A
  ✓ E covers W E ≡ F and F covers W
  ✓ W ∪ {C → A}: now C+ = ABCD and every closure matches F
```

Slide 23: F is covered by E iff `E+ ⊧ F`. Equivalence means they cover each other.

### Q13 — ⚠️ Minimal cover · slide 25
**Answer:** `G = { A → C ,  A → D ,  D → B ,  {C, D} → E }`, **|G| = 4**.

```
  Step 1  already one attribute per RHS:
          {A,B} → C,  A → D,  D → B,  {C,D} → E,  {E,A} → C,  A → E

  Step 2  closures under F (iterate to the fixpoint):
          A+ : {A} → D (A→D) → B (D→B) → E (A→E) → C (AB→C, second pass) = {A,B,C,D,E}
          B+ = {B}    C+ = {C}    D+ = {B, D}    E+ = {E}

          {A,B} → C :  C ∈ A+  ⇒  B is redundant  ⇒  A → C
                       C ∉ B+  ⇒  A must stay
          {E,A} → C :  C ∈ A+  ⇒  E is redundant  ⇒  A → C   (duplicate, keep one)
                       C ∉ E+  ⇒  A must stay
          {C,D} → E :  E ∉ C+ = {C},  E ∉ D+ = {B,D}  ⇒  keep both

          after step 2:  A → C,  A → D,  D → B,  {C,D} → E,  A → E

  Step 3  remove an FD only if the rest still derives it:
          A → E   rest: A+ = A,C,D,B then CD → E  = {A,B,C,D,E} ∋ E    REMOVE
          (A → E is gone from here on)
          A → C   rest: A+ = {A,B,D}              ∌ C                   keep
          A → D   rest: A+ = {A,C}                ∌ D                   keep
          D → B   rest: D+ = {D}                                        keep
          {C,D}→E rest: {C,D}+ = {B,C,D}          ∌ E                   keep
```

Checked by script over every processing order: this is the only minimal cover of F.

**(f)** Under F, `B+ = {B}`, so `B → C ∉ F+`. The test for dropping attribute `a` from `X → Y` is
`Y ⊆ (X − a)+`. Drop B when C ∈ A+, and drop A only when C ∈ B+. In `{A,B} → C` the redundant attribute is the
second one; in `{E,A} → C` it is the first. Never decide by position.

**(g)** One pass gives `A+ = {A, B, D, E}`: `{A,B} → C` is tested first, while B is still missing. The student then
wrongly keeps `{A,B} → C` as irreducible, and both left sides stay unreduced.

### Q14 — The three characteristics · slides 24–25
**Answer:** (a) **3** · (b) **2** · (c) **1** · (d) **OK** · (e) **NOT A COVER**.
Steps: 1. bring every FD to canonical form (decomposition) · 2. remove redundant attributes on the left side ·
3. remove redundant FDs (both without changing F+).

```
  (a) equivalent to F, but A → E is derivable from the rest      No Redundancy broken      3
  (b) equivalent, but {A,B} → C can be replaced by A → C          Irreducibility broken     2
  (c) equivalent, but A → {C,D} has two RHS attributes            Canonical Form broken     1
  (d) the Q13 result                                              OK
  (e) A → D is gone: A+ = {A, B, C} ≠ ABCDE                       not equivalent
```

Slide 24 calls G "the canonical cover of F", with `|A| = 1` on every right side. Silberschatz uses "canonical
cover" for a version that merges FDs with the same left side, e.g. `{A → CD, D → B, CD → E}`. On this course,
use the slide's single-attribute form. Slide 26 calls the same G "the minimal closure of F".

### Q15 — Heath on the Publisher table · slides 26–27
**Answer (a):** 1, 3, 4, 5. **(b)** Decomposition 5 loses `PublisherID → {PublisherName, Publisher_site}`.

```
     Heath FD X → Y used                         R1 = X ∪ Y            R2 = R − Y
  1  PublisherID → {PublisherName, Publisher_site}  (PID, PName, Site)   (ISBN, Title, PID)     ✓  (slide 26 itself)
  2  shares only PublisherName; PublisherName → ? is not in F
     (two publishers may share a name)                                                      ✗
  3  PublisherID → Publisher_site                (PID, Site)           (ISBN, Title, PID, PName)  ✓
  4  ISBN → Title                                (ISBN, Title)         (ISBN, PID, PName, Site)   ✓
  5  ISBN → {PublisherName, Publisher_site}  (in F+ via PublisherID)
                                                 (ISBN, PName, Site)   (ISBN, Title, PID)     ✓
  6  shares only Title; Title determines nothing                                            ✗
```

All four ✓ rows were also confirmed lossless with a chase (tableau) run. Decomposition 5 is lossless but splits
PublisherID from PublisherName and Publisher_site, so `PublisherID → PublisherName` can only be checked with a
join. Slide 26's "(maintains all FDs in F)" holds for decomposition 1, the one the lecture uses, but Heath alone
does not promise it. Pick the split on the FD's own determinant.

### Q16 — 1NF counted · slides 31–33
**Answer (a):**

```
  option 1  "good choice"     Book 4 rows,  BookGenre 2+1+3+1 = 7 rows
  option 2  "ew"              7 rows, Title stored 7 times (3 extra copies)
  option 3  "sometimes ok"    max 3 genres ⇒ Genre1..Genre3,
                              NULLs = (3−2) + (3−1) + (3−3) + (3−1) = 1 + 2 + 0 + 2 = 5
```

**(b)** Under option 2 a book with k genres has k rows with the same ISBN, so ISBN no longer identifies a row. That is
slide 32's "ISBN cannot be the key..Also, redundancy". The key becomes {ISBN, Genre}, and then `ISBN → Title` is a
dependency on part of the key, which is exactly what 2NF (slide 35) removes. Option 3 also has a fixed limit: a fourth
genre needs a schema change. Slide 32: "Set/Multi-valued attributes not supported in the relational model".

### Q17 — 2NF · slides 34–35
**Answer:**

```
  (a) {ISBN, AuthorId}   (neither is on a RHS; together their closure is all 5 attributes)
  (b) ISBN → Title          ISBN ⊂ key, Title non-prime         partial
      AuthorId → AuthorName  AuthorId ⊂ key, AuthorName non-prime partial  (the slide's own FD)
  (c) Heath on ISBN → Title:        R1 = (ISBN, Title)
                                     R2 = (ISBN, AuthorId, AuthorName, Royalty)   2NF? NO
                                     (AuthorId → AuthorName is still partial in R2)
      Heath on AuthorId → AuthorName: R3 = (AuthorId, AuthorName)
                                     R4 = (ISBN, AuthorId, Royalty)
  (d) (ISBN, Title) key ISBN · (AuthorId, AuthorName) key AuthorId ·
      (ISBN, AuthorId, Royalty) key {ISBN, AuthorId}
```

This repeats slide 35's move, "Decompose without loss (Heath's Theorem) based on AuthorId → AuthorName", once per
partial dependency. Every split keeps the determinant in both halves, so the final three tables join back losslessly
(confirmed by chase). Royalty depends on the complete key and stays with it.

### Q18 — ⚠️ Per-key 2NF · slide 35
**Answer:** statements 1, 2, 3, 5, 8.

```
  keys:   {ISBN, Branch}+ = all
          {ISBN, Shelf}+  : Shelf → Branch, then {ISBN, Branch} → Shelf, Copies = all
          ISBN+ = {ISBN},  Shelf+ = {Shelf, Branch},  Branch+ = {Branch}

  ✓ two overlapping keys, both contain ISBN
  ✓ prime = ISBN ∪ Branch ∪ Shelf;  Copies in no key
  ✓ K2 = {ISBN, Shelf}:  Shelf ⊊ K2,  Shelf → Branch,  Branch ∉ K2
  ✗ Copies: ISBN+ and Branch+ and Shelf+ never contain Copies
  ✓ per-key reading ⇒ partial w.r.t. K2 ⇒ not 2NF ⇒ not 3NF (3NF requires 2NF, slide 37)
  ✗ the textbook (global-primeness) argument; graded quiz 2 Q6 marks it wrong
  ✗ Shelf+ = {Shelf, Branch}: a shelf holds many books
  ✓ Heath: R1 = {Shelf} ∪ {Branch},  R2 = R − {Branch} = (ISBN, Shelf, Copies)
```

This has the same shape as graded quiz 2 Q6 and the BOOKING example, built on the slide's Copies attribute. Read
slide 35's "(not part of candidate key)" against **the key X being checked**. Elmasri and Silberschatz call Branch prime
and STOCK 3NF (but not BCNF). This course does not. The Heath split is lossless, but `{ISBN, Branch} → Shelf` now spans
two tables. Overlapping keys are the warning sign.

### Q19 — 3NF · slides 36–37
**Answer:**

```
  (a) {ISBN} (the only attribute on no RHS; ISBN+ = all).  2NF: yes.
      The only proper subset of {ISBN} is ∅, and nothing in F+ has ∅ on the left.
  (b) PublisherID → {PublisherName, CountryCode}   PublisherID+ = {PID, PName, CountryCode, CountryName} ≠ R
      CountryCode → CountryName                    CountryCode+ = {CountryCode, CountryName} ≠ R
      ISBN ──► PublisherID ──► CountryCode ──► CountryName : a two-link transitive chain
  (c) Heath on CountryCode → CountryName:
        R1 = (CountryCode, CountryName)
        R2 = (ISBN, Title, PublisherID, PublisherName, CountryCode)
      Heath on PublisherID → {PublisherName, CountryCode}:
        R3 = (PublisherID, PublisherName, CountryCode)
        R4 = (ISBN, Title, PublisherID)
  (d) remainder = R − {PublisherName, CountryCode} = (ISBN, Title, PublisherID, CountryName)
      NOT 3NF:  PublisherID → CountryName is in F+ (via CountryCode) and PublisherID is not a key
      of the remainder, so one more split (PublisherID, CountryName) would be needed
```

The final three tables each have one key that determines everything else (checked by script; join lossless by chase).
On "X is a candidate key": the slide says candidate key, the textbooks say superkey. The two agree here because every
violating X misses ISBN.

### Q20 — Pipeline · slides 28–29, 31, 34, 36, 38
**Answer:** (a) Schema FDs → 1st NF → 2nd NF → 3rd NF → … · (b) 1 w, 2 u, 3 v · (c) **7th**, **3NF**.

Slides 29, 31, 34 and 36 repeat slide 28 with an arrow on the stage being discussed. Slide 31 writes "Strict Key
Dependences", slide 28 "Dependencies". The trailing "…" and slide 38 say higher forms exist. The deck does not
define BCNF or any form above 3NF.

### Q21 — Highest normal form · slides 28–37
**Answer:** R1 **1NF** · R2 **2NF** · R3 **3NF** · R4 **not 1NF** · R5 **3NF** · R6 **3NF**.

```
  R1  keys AC, BC, CD.  D ⊊ CD, D → E (E non-prime)          partial under any reading ─► 1NF
      (per key also A ⊊ AC, A → B with B ∉ AC)
  R2  key ISBN.  PublisherID → PublisherName, PublisherID not a key       transitive   ─► 2NF
  R3  key PublisherID, determines everything                                            ─► 3NF
  R4  AuthorIds is a set (slide 32)                                                     ─► not 1NF
  R5  keys {ISBN, AuthorId} and {ISBN, Position}; overlapping, but
      ISBN+ = {ISBN}, AuthorId+ = {AuthorId}, Position+ = {Position}:
      no proper subset of either key determines anything                                ─► 3NF
  R6  key C.  C → {A, B}, nothing else                                                  ─► 3NF
```

R5 is the counterweight to Q18. Overlapping keys do not by themselves break 2NF. What breaks it is a proper key
subset that determines something outside that key. R2 is the left half of slide 37's example. R3 is the right half of
slide 26's decomposition.

</details>

---

## What this lecture wants you to remember

```
   1. Normalisation is the last Data Modelling step; it reworks the relational schema diagram.
   2. Redundancy causes the INSERT / UPDATE / DELETION anomalies. Fix it by decomposing on FDs.
   3. X → Y: any two tuples that agree on X agree on Y. Data can refute an FD; the designer asserts it.
   4. Armstrong: Reflexive, Augmentation, Transitive are sound and complete. Decomposition, Union and
      Pseudo-transitive are conveniences. Left sides never split.
   5. X+ starts WITH X and repeats over F until a full pass adds nothing. One pass is not enough.
   6. K is a superkey iff K+ = R. Candidate key = minimal superkey; primary key = the designer's pick.
   7. Attributes on no right-hand side are in every key: start the key search there.
   8. Canonical cover, slide-25 order: single-attribute RHS → drop redundant LHS attributes → drop
      redundant FDs. Drop attribute a from X → Y only if Y ⊆ (X − a)+.
   9. Heath: X → Y gives the lossless split (X ∪ Y) and (R − Y). Split on the FD's own determinant
      to keep the FDs too.
  10. 1NF = atomic attributes; slide 33: new relation (good), replicate (ew), extra columns (sometimes ok).
  11. 2NF, per candidate key: no proper subset of a key determines anything outside that key.
  12. 3NF = 2NF + no transitive FDs. BCNF is not in this deck; 3NF is the "defacto standard".
```
