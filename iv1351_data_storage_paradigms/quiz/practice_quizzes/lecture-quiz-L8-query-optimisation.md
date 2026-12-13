# Lecture Quiz L8 — Query Execution and Optimisation

**22 questions · 20.5 points.** Built slide by slide from lecture 8 (`8. Query Optimisation.pdf`, 43 slides)
plus the two supplementary course presentations *Cost-Model Approaches* (10 slides, cited "CM n") and
*Equijoin Execution Strategies* (15 slides, cited "EJ n"). Every question cites the slides it tests.
Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Course conventions used throughout: costs are counted in **page (block) I/Os**, CPU work is ignored
(EJ 2: "Cost model counts page I/O, not CPU comparisons"), and writing the final join result is not
counted (EJ 13). External sort: ⌈B/M⌉ runs of M pages, then (M−1)-way merges, cost 2B·(1 + passes).

---

## Reference data

### Schema S — the lecture's Book/Author example (Q3, Q6, Q18, Q19, Q22)

```
  Book  (ISBN, Title, AuthorID → Author.ID, publicationYear, price, pages)
  Author(ID, Name, country, birthYear)            ID is the primary key of Author
```

### Table J — the join inputs (Q10–Q14)

```
  R : B_R = 250 pages   t_R = 15 000 tuples (60 per page)   join attribute R.key
  S : B_S =  80 pages   t_S =  3 200 tuples (40 per page)   join attribute S.key
  M = 22 buffer pages.  Equi-join R ⋈ S on R.key = S.key.
  Neither relation is sorted on the join attribute unless a question says so.
```

---

## Q1. The architecture recap. (1 pt) · slides 3–6

(a) Slide 3, "DBMS Architecture". Order the five layers from top to bottom.

```
  layers:  RDBMS - Relational Database Management System · SQL · Applications ·
           Actual Data: Memory, Files, Disks etc. · Relational Model

  top → bottom:  1 ________  2 ________  3 ________  4 ________  5 ________
```

(b) Slide 4, "Storage 101". Using the slide's access latencies, how many times slower is one Hard Disk
Drive access than one Main Memory (DRAM) access? Between which two media does the slide draw the
volatile / non-volatile line?

```
  HDD latency / DRAM latency = ________ ×
  the line runs between ________________ and ________________
```

(c) Slide 5, "Database Indices". Complete:

```
  HashTables:  ________ point lookups (average), expensive updates
  B+ Trees:    ________ access, for queries and updates
```

(d) Slide 6, "Database Storage Architecture". Name the three DBMS modules shown, top to bottom, and
complete the slide's two-line insight.

```
  1 ____________________   2 ____________________   3 ____________________
  Query Execution Time ≈ ________ Time  ⇒  DBMS aims to minimise ________
```

---

## Q2. The query execution engine. (1 pt) · slides 8–9

(a) Slide 8 draws the Query Execution Engine as four boxes. Order them, name the two arrows, and say
which boxes the slide groups under "optimiser" and which box is wired to the DB catalog.

```
  boxes:  Cost Estimation · Query Execution · Query Parsing · Query Re-writing (heuristics)

  1 ____________  ──(arrow: ____________)──►  2 ____________
  3 ____________  ──(arrow: ____________)──►  4 ____________

  "optimiser" = boxes ____ and ____        DB catalog is wired to box ____
```

(b) Slide 9. Mark each statement T or F.

```
  ___  (i)   Query parsing converts the SQL query into query blocks and their relational algebra
             operators.
  ___  (ii)  Query re-writing reads the DB catalog's statistics to estimate the cost of each plan.
  ___  (iii) The final optimised plan fixes the order of the operators, but the algorithm for each
             operator (e.g. which join) is left to the execution engine at run time.
  ___  (iv)  Query blocks have to be optimised and executed separately.
```

---

## Q3. The Book JOIN Author plan. (1 pt) · slides 7–8, 11

Slide 7 turns

```sql
SELECT B.ISBN, A.NAME
FROM   Book AS B JOIN Author AS A ON B.AuthorID = A.ID
WHERE  B.publicationYear > 2000;
```

into the query execution plan π B.ISBN,A.Name ( σ publicationYear>2000 (B) ⋈ B.AuthorID=A.ID A ).

(a) Fill in.

```
  On slide 8 the arrow "execution flow" points ________ (from the ________ to the ________).
  The operator executed last (the root) is ________.
  The first operator applied to B, before B meets A, is ________.
```

(b) Draw the plan in the same style (selection already placed next to its relation, as on slide 7)
for this new query on schema S:

```sql
SELECT B.Title, A.Name
FROM   Book AS B JOIN Author AS A ON B.AuthorID = A.ID
WHERE  A.country = 'SE';
```

```
  plan:




```

---

## Q4. Select execution and B+ tree index scans. (1 pt) · slides 12–13

The Book file has **B = 5000 blocks**. Give the number of block reads the lecture's cost rules
predict. For (c) and (d) count index blocks only, as slide 13 does.

```
  (a) linear file search, ~O(B)                                         = ______
  (b) primary-clustered index lookup, ~O(log B) (binary search, ⌈log2 B⌉) = ______
  (c) hash table point lookup, hash index already in memory              = ______
  (d) B+ tree of height h = 4:
        tree on disk                = ______
        root in memory              = ______
        root + 1 level in memory    = ______
        whole tree in memory        = ______
```

(e) Slide 12 lists "Range Scans: Secondary Index Lookup (B+ Tree)?" with a question mark. Which
statement explains why a range scan through a secondary B+ tree can lose to a linear scan?

```
( )  A secondary B+ tree cannot answer range predicates; only hash indexes can.
( )  The matching records are not stored in key order, so each match can sit on a different data
     block; a range that matches many rows can cost about one block read per row, more than B.
( )  The B+ tree must be rebuilt before every range query.
( )  A range scan on a B+ tree always reads every leaf of the tree.
```

---

## Q5. Conditional select execution. (0.5 pts) · slide 14

`Loan` has 400 000 rows. Condition **a** = `branch = 'Kista'` matches **16 000** rows, condition
**b** = `loanYear > 2022` matches **64 000** rows. Both columns have an index.

(a) The slide's rule is "σa∧b : σa(σb) if |σb| < |σa| else σb(σa)". Which evaluation of σ a∧b (Loan)
does it prescribe?

```
( )  σa(σb(Loan)): use b first, then check a on the 64 000 survivors in memory
( )  σb(σa(Loan)): use a first, then check b on the 16 000 survivors in memory
( )  either order: ∧ is commutative, so the cost is the same
( )  two full scans, one per condition, then intersect the record IDs
```

(b) For σ a∨b (Loan) the slide prescribes: ____________________________________________

---

## Q6. Query blocks: Block 1 (inner) and Block 2 (outer). (1 pt) · slides 9–10

Slide 10 splits a nested query into "Block 1 (inner)" and "Block 2 (outer)". Do the same for this
query on schema S:

```sql
SELECT Title
FROM   Book
WHERE  price > ( SELECT AVG(price)
                 FROM   Book
                 WHERE  AuthorID = 42 );
```

```
  (a) Block 1 (inner), SQL:  ____________________________________
      relational algebra in the slide's notation:  ____________________________________

  (b) Block 2 (outer), SQL:  ____________________________________
      relational algebra in the slide's notation:  ____________________________________

  (c) Which block is executed first, and what does it hand to the other block? ____________
```

---

## Q7. Sorting and the external 2-way merge sort. (1 pt) · slides 16–21

(a) Slide 16. When is sorting "no problem", and which two solutions does the slide give for the usual
case?

```
  no problem when ________________________ (e.g. ________)
  solution 1: ________________________   solution 2: ________________________
```

(b) Redo the slide 17–21 picture for a file of **B = 32 pages** with **M = 3**.

```
  phase 1 (sorting):  ______ internally sorted pages
  merge pass 1:       ______ runs of ______ pages
  merge pass 2:       ______ runs of ______ pages
  merge pass 3:       ______ runs of ______ pages
  merge pass 4:       ______ runs of ______ pages
  merge pass 5:       ______ runs of ______ pages
  #DataPasses = 1 (sort) + log2 B = ______        Total IO Cost = 2B · #DataPasses = ______
```

(c) During a merge pass, how are the 3 working-memory pages used? ______ IN, ______ OUT

(d) Slide 21's optimisation "if M > 3" is called ________________: ________________________________

---

## Q8. External M-way merge sort. (1.5 pts) · slides 22–24

(a) Slide 22's figure (B = 16, M = 5) shows four runs of 5, 5, 5 and 1 pages merged once into the
sorted file. Redo it for **B = 23, M = 6**.

```
  phase 1: ______ runs, sizes ______________     merge passes = ______     Total IO = ______
```

(b) Redo slide 24's example for **B = 4150** pages and **M = 11**.

```
  Phase 1 (SORT):  #runs ⌈____/____⌉ = ______ having ______ pages per run (max)
  Merge 1:         #runs ⌈____/____⌉ = ______ having ______ pages per run (max)
  Merge 2:         #runs ⌈____/____⌉ = ______ having ______ pages per run (max)
  Merge 3:         ______
  #DataPasses = 1 + ⌈log_{M−1} ⌈B/M⌉⌉ = ______      Total IO Cost = ______
```

(c) The same file with the 2-way merge sort of slide 21: #DataPasses = ______, Total IO = ______

(d) Smallest M for which the 4150-page file needs only ONE merge pass: M = ______,
Total IO then = ______

---

## Q9. Joins and equijoin strategies. (0.5 pts) · slides 25–26

Mark all statements that match the slides.

```
[ ]  Slide 25's two trees are ((R ⋈ S) ⋈ (W ⋈ Z)) and (((W ⋈ R) ⋈ S) ⋈ Z). They give the same
     result because the optimisation strategies "rely on commutativity/associativity".

[ ]  The slide calls the optimisation of multi-way joins "NP hard", while two-way joins are
     "relatively simple".

[ ]  Joins are described as rare but expensive, which is why the lecture spends time on them.

[ ]  Slide 26 lists four strategies for R ⋈ S: Nested Loop Join, Index-Based Nested Loop Join,
     Sort-Merge Join and Partition Hash Join.

[ ]  All four strategies of slide 26 can evaluate a non-equality condition such as R.a < S.b.
```

---

## Q10. Nested loop join. (1 pt) · slide 27, EJ 4

(a) Complete slide 27's pseudocode.

```
  R ⋈ S:
  for ____ in ____
    for ____ in ____
      if r = s yield s
```

(b) Use the slide's "Complexity: BR + (tR * BS)" on Table J.

```
  R outer:  ____ + ____ · ____ = __________
  S outer:  ____ + ____ · ____ = __________
```

(c) Slide 27's "Optimisation?" line says to choose the ________ relation as the outer one. Which
outer does that pick here, and why does it help? ________________________________

---

## Q11. Block nested loop join, with and without M buffers. (1.5 pts) · slides 28–29, EJ 6–7

(a) Put slide 28's pseudocode lines in order (indentation removed).

```
  A  for tS in bS          B  for bR in BR          C  if tR = tS yield tS
  D  for tR in bR          E  for bS in BS

  order: ___ ___ ___ ___ ___
```

(b) Slide 28: "Complexity: BR + (BR * BS)". Table J:

```
  R outer = __________        S outer = __________
```

(c) Slide 29 with M = 22: how are the buffers assigned?

```
  ______ buffers for the outer relation · ______ for a page of the inner · ______ for the output
```

(d) Slide 29: "Complexity: BR + (⌈BR/(M − 2)⌉ * BS)". Table J, M = 22:

```
  R outer:  ____ + ⌈____/____⌉ · ____ = ____ + ____ · ____ = ______
  S outer:  ____ + ⌈____/____⌉ · ____ = ____ + ____ · ____ = ______
```

(e) Slide 28 adds "or just BR + BS if everything fits in memory". With S as the outer relation, what
is the smallest M for which all of S fits in the outer buffers, and what does the join cost then?

```
  M = ______     cost = ______
```

---

## Q12. Index-based nested loop join. (1 pt) · slide 30, EJ 8, EJ 15

R has a B+ tree on R.key of height **3** (on disk). R.key is unique in R, so each lookup ends with
**one** data-page read. Cost = read the outer + one index lookup per outer tuple (EJ 8, EJ 15:
"R scan + t_R lookups").

```
  (a) S outer, every S tuple probes the index:      cost = ______
      compare: block NLJ with S outer (Q11 d)      = ______      cheaper: ______

  (b) Now the query also has σ S.flag = 'Y', which only 40 S tuples satisfy. S is scanned once
      and filtered on the fly (all 80 pages read).
      index NLJ, filtered S outer:                  cost = ______
      block NLJ, filtered S outer (40 tuples fit
      in one outer chunk), R scanned as inner:      cost = ______      cheaper: ______
```

(c) Mark all statements that match slide 30 / EJ 8.

```
[ ]  "If an existing index exists for either relation use that otherwise create a new one for the
     join (yes sometimes this is worth it!)"
[ ]  The index replaces "each sequential scan of the indexed relation".
[ ]  An index-based nested loop join needs an index on BOTH join attributes.
[ ]  It works best when the outer relation is small or highly filtered and the join is equality-based.
```

---

## Q13. Sort-merge join. (1 pt) · slide 31, EJ 9

(a) Run EJ 9's merge ("advance the smaller key; output pairs when keys are equal") on these sorted
join columns. List the matching key of every output pair.

```
  R sorted by key:  2  3  3  6  8  11
  S sorted by key:  3  5  6  6  11  12

  output keys: ____________________        number of output pairs = ______
```

(b) Table J, M = 22. Use slide 31's formulas and the M-way sort of slide 23 for sort(·).

```
  both already sorted, "Complexity (no sorting)": BR + BS        = ______
  sort(R): runs ______, merge passes ______, cost ______
  sort(S): runs ______, merge passes ______, cost ______
  "Worst case: sort(R) + sort(S) + (BR + BS)"                     = ______
  only R unsorted (S stored sorted on key):                       = ______
```

---

## Q14. Hash join. (0.5 pts) · slide 32, EJ 12

(a) Table J: "Cost ~ 3(BR + BS)" = ______ = ______ (partitioning: read + write both) + ______ (probing)

(b) Mark all statements that match the slides.

```
[ ]  The partitioning phase applies h to R, "the outer relation", and re-partitions its tuples into
     b buckets that should fit in memory.
[ ]  The probing phase uses a different hash function on S so that the buckets stay balanced.
[ ]  It is equi-join only: if r.key = s.key then h(r.key) = h(s.key), so matches land in the same bucket.
[ ]  The slide also writes the cost as O(BR + BS).
```

---

## Q15. The best 2-way join strategy. (1 pt) · slide 33, slide 30, EJ 14

(a) Complete slide 33 word for word.

```
  It depends…
  If data tables are tiny or already fully in memory:          ____________________
  If appropriate primary index - secondary index exists:       ____________________
  If data is non-uniform / duplicated:                         ____________________
  Otherwise:                                                   ____________________
```

(b) Apply the EJ 14 decision guide ("Is one input tiny or already in memory? → Is there a useful index
on the inner join key? → Are both inputs sorted, or is sorted output valuable? → else …") to each case.

```
  1. Dept (6 pages) ⋈ Employee (9 pages), both already in the buffer pool.             → ________
  2. Orders (40 000 pages) ⋈ Customer (9 000 pages), Customer has a B+ tree on the
     join key, Orders is filtered to a few hundred tuples first.                        → ________
  3. Two large tables, both stored sorted (clustered) on the join key.                 → ________
  4. Two large unsorted tables, no index, uniformly distributed join keys.             → ________
```

---

## Q16. Blocking operators. (0.5 pts) · slide 11, EJ 11

(a) Classify each operator as slide 11 does: **P** = non-blocking (pipelined), **B** = blocking (staged).

```
  σ ___   π ___   ⋈ ___   ∪ ___   ∩ ___   DISTINCT ___
```

(b) Fill in, from slide 11 and the EJ 11 table.

```
  "Data" flows ________ in the query plan execution.
  Blocking operators: intermediate results are ________ (and sorted) in files.
  EJ 11: the join that is "Usually partially" blocking because it "must build ____ first" = ________
  EJ 11: the join whose "sort phase blocks; merge phase streams"                        = ________
```

---

## Q17. The optimiser and query re-writing. (0.5 pts) · slides 34–35

Complete slide 35 and the labels of slide 34.

```
  Given a query plan (tree) apply transformations that are:
    1. ________ : correspond to equivalent relational algebra operations
                  …so they always yield the same ________ .
    2. ________ : guarantee (heuristically) lower combined ________ .

  Slide 34: the optimiser is made of ________________ (heuristics) and ________________;
  the second one consults the ________________.
```

---

## Q18. Predicate pushdown and projection pushdown. (1.5 pts) · slides 36–37

Query on schema S:

```sql
SELECT B.Title, A.Name
FROM   Book AS B JOIN Author AS A ON B.AuthorID = A.ID
WHERE  B.pages > 300 AND A.birthYear < 1950;
```

(a) Draw the initial tree in the style of the left tree on slide 36 (one σ above the ⋈).

(b) Draw the tree after **predicate pushdown**.

(c) Draw the tree after **projection pushdown** as well (slide 37). Which attributes does each side
keep?

```
  B side keeps: ______________________     A side keeps: ______________________
```

(d) On the B side, why must the π go **above** σ pages>300 and not below it? ____________________

---

## Q19. Other re-writes. (0.5 pts) · slide 38, slide 35

Slide 38 lists "Eliminating Redundant Predicates (e.g., WHERE 1=1)", "Merging Predicates (between 1
and 10 OR between 2 and 12 = between 1 and 12)" and "Removing unnecessary joins". Mark every rewrite
that is **correct** in slide 35's sense (always yields the same output tuples).

```
[ ]  WHERE 1=1 AND price > 50                         →  WHERE price > 50

[ ]  WHERE price BETWEEN 10 AND 40
        OR price BETWEEN 30 AND 60                    →  WHERE price BETWEEN 10 AND 60

[ ]  WHERE price BETWEEN 10 AND 20
        OR price BETWEEN 30 AND 60                    →  WHERE price BETWEEN 10 AND 60

[ ]  SELECT B.ISBN FROM Book B JOIN Author A ON B.AuthorID = A.ID
     (AuthorID is NOT NULL and a foreign key to the primary key A.ID)
                                                      →  SELECT B.ISBN FROM Book B

[ ]  The same rewrite, but AuthorID may be NULL.

[ ]  SELECT B.ISBN, A.Name FROM Book B JOIN Author A ON B.AuthorID = A.ID
     (AuthorID NOT NULL foreign key)                  →  SELECT B.ISBN FROM Book B
```

---

## Q20. Cost-model approaches. (1 pt) · slides 39–40, CM 1–4, CM 6–7, CM 10

(a) Slide 39 estimates the number of join trees with the Catalan term (2M)! / ((M + 1)! M!).
Evaluate it as written on the slide.

```
  M = 4 :  ______          M = 6 :  ______
```

(b) A dynamic-programming cost table in the style of CM 6 (new numbers). The cost of a 3-relation plan
= best 2-relation subplan + best 1-relation plan of the remaining relation + the final join.

```
  subset   best plan so far              estimated cost
  {R}      scan R using index                  150
  {S}      table scan S                        260
  {T}      scan T using index                   70
  {R,S}    R ⋈ S using hash join               610       final join with T costs 150
  {S,T}    S ⋈ T using sort-merge              380       final join with R costs 340
  {R,T}    R ⋈ T using index NLJ               900       final join with S costs 120

  (R ⋈ S) ⋈ T = ______     R ⋈ (S ⋈ T) = ______     (R ⋈ T) ⋈ S = ______
  {R,S,T} best plan: ______________   cost ______
```

(c) Mark all statements that match the slides.

```
[ ]  "Finding the optimal plan is NP-Complete!", so the optimiser approximates "good-enough" plans.
[ ]  Genetic programming keeps cheaper plans, mutates and crosses them over, and proves the absolute
     optimum once the population stops improving.
[ ]  A chosen plan fixes the join order, the join algorithm and the scan/index access path per
     relation, not only the operator order.
[ ]  The three search-space dimensions (join trees, type per join, access path per relation) add up.
[ ]  Slide 40 names Postgres as using dynamic programming / genetic programming.
```

---

## Q21. Equijoin strategies side by side. (1 pt) · EJ 2–3, EJ 6–7, EJ 13, EJ 15

Redo EJ 13's "Worked Cost Example" with **B_R = 400 pages, t_R = 24 000 tuples, B_S = 150 pages,
M = 17**, R as the outer relation. Use the EJ 15 cheat-sheet formulas.

```
  strategy                         formula                         I/Os
  Tuple NLJ                        B_R + t_R × B_S                 __________
  Block NLJ                        B_R + B_R × B_S                 __________
  M-buffer BNLJ                    B_R + ⌈B_R/(M−2)⌉ × B_S         __________
  Hash Join                        3(B_R + B_S)                    __________
  Sort-Merge, inputs sorted        B_R + B_S                       __________

  cheapest → most expensive: ______________________________________
  most expensive / cheapest ≈ ______ ×
```

Fill in from EJ 2 and EJ 15: the cost model counts ________, not CPU comparisons; "General advice:
reduce input size first with ________ / ________ pushdown".

---

## Q22. Selectivity estimation and catalog statistics. (1 pt) · slide 15, CM 5, CM 8–9

(a) Mark everything slide 15 says the DB System Catalog can maintain per relation.

```
[ ] cardinalities (#records)      [ ] tuple size           [ ] B blocks
[ ] # distinct values             [ ] min, max values      [ ] histograms
[ ] result rows of the last 100 queries                    [ ] locks currently held
```

(b) CM 5 style, new numbers: Book has **800 000** rows on **16 000** blocks, `AuthorID` has
**50 000** distinct values, `publicationYear` ranges from min **1990** to max **2025**, and the catalog
histogram says `publicationYear > 2015` has selectivity **12.5 %**. Author has 50 000 rows; AuthorID is
a NOT NULL foreign key to Author.ID. Assume independent attributes.

```
  σ publicationYear > 2015 (histogram)                        ≈ ______ rows
  same predicate if the optimiser assumed a uniform spread,
    (max − 2015)/(max − min) · rows                           ≈ ______ rows
  σ AuthorID = 77   (rows / #distinct)                         ≈ ______ rows
  σ publicationYear > 2015 ∧ AuthorID = 77 (histogram)         ≈ ______ rows
  |Book ⋈ Author|                                              = ______ rows
  |σ publicationYear > 2015 (Book) ⋈ Author|                   ≈ ______ rows
```

(c) CM 9 compares Plan 1 "(Book ⋈ Author) ⋈ Sales, filter Book late" with Plan 2 "(σ Book) ⋈ Sales ⋈
Author, filter Book early". Which does the cost model choose, and does it run both plans to decide?
____________________________________

(d) CM 8: what happens if the statistics are stale or wrong? ____________________________________

---

## Answer sheet

```
  Q1  (a) __ __ __ __ __  (b) ______ × · ______ / ______  (c) ____ ____  (d) ____ ____ ____ · ____ ____
  Q2  (a) 1__ 2__ 3__ 4__ · arrows ____ ____ · optimiser __ __ · catalog __  (b) i__ ii__ iii__ iv__
  Q3  (a) ____ ____ ____ · ____ · ____  (b) drawing
  Q4  (a) ____  (b) ____  (c) ____  (d) ____ ____ ____ ____  (e) ( )
  Q5  (a) ( )  (b) ____________
  Q6  (a) ____________  (b) ____________  (c) ____________
  Q7  (a) ____ · ____ ____  (b) ____ / ____ ____ ____ ____ ____ · ____ ____  (c) __ __  (d) ____
  Q8  (a) ____ ____ ____ ____  (b) ____ ____ ____ ____ · ____ ____  (c) ____ ____  (d) ____ ____
  Q9  ____________
  Q10 (a) ____  (b) ______ ______  (c) ____
  Q11 (a) __ __ __ __ __  (b) ______ ______  (c) __ __ __  (d) ______ ______  (e) ____ ____
  Q12 (a) ______ ______ ____  (b) ______ ______ ____  (c) ____________
  Q13 (a) ____________ · ____  (b) ____ · ____ ____ ____ · ____ ____ ____ · ____ · ____
  Q14 (a) ____ ____ ____  (b) ____________
  Q15 (a) ____ ____ ____ ____  (b) 1____ 2____ 3____ 4____
  Q16 (a) __ __ __ __ __ __  (b) ____ ____ ____ ____ ____
  Q17 ____ ____ ____ ____ · ____ ____ ____
  Q18 (a)(b)(c) drawings · ____ / ____  (d) ____
  Q19 ____________
  Q20 (a) ____ ____  (b) ____ ____ ____ · ____  (c) ____________
  Q21 ______ ______ ______ ______ ______ · ranking ____ · ____ × · ____ ____ ____
  Q22 (a) ____________  (b) ____ ____ ____ ____ ____ ____  (c) ____  (d) ____
```

---

## Slide coverage

| slides | slide topic | question(s) |
|---|---|---|
| 1–2 | title, course map | (skipped: title / roadmap) |
| 3 | DBMS architecture stack | Q1 |
| 4 | Storage 101: price, latency, volatility | Q1 |
| 5 | database indices: hash tables vs B+ trees | Q1 |
| 6 | database storage architecture, "Query Execution Time ≈ IO Time" | Q1 |
| 7 | query processing: SQL → query execution plan (Book JOIN Author) | Q3 |
| 8 | Query Execution Engine boxes, execution flow | Q2, Q3 |
| 9 | query processing bullets: parsing, blocks, optimiser, final plan | Q2, Q6 |
| 10 | query blocks: Block 1 (inner) / Block 2 (outer) | Q6 |
| 11 | blocking vs non-blocking operators | Q3, Q16 |
| 12 | select execution: linear, primary index, hash, range scans | Q4 |
| 13 | B+ tree index scans: h, h−1, h−2, 0 | Q4 |
| 14 | conditional select execution (∧, ∨) | Q5 |
| 15 | selectivity estimation: catalog statistics | Q22 |
| 16 | sorting: why, and the two solutions | Q7 |
| 17–21 | external 2-way merge sort: phases, passes, 2 IN / 1 OUT, cost, double buffering | Q7, Q8 (c) |
| 22–23 | external M-way merge sort: phases, #DataPasses, cost | Q8 |
| 24 | M-way example (B = 2367, M = 9) | Q8 (b) |
| 25 | joins: bushy vs left-deep trees, NP hard, commutativity/associativity | Q9 |
| 26 | the four equijoin strategies | Q9 |
| 27 | nested loop join: pseudocode, BR + tR·BS, smaller outer | Q10 |
| 28 | block nested loop join: pseudocode, BR + BR·BS, BR + BS in memory | Q11 |
| 29 | block nested loop with M buffers | Q11 |
| 30 | index-based nested loop join | Q12, Q15 |
| 31 | sort-merge join | Q13 |
| 32 | hash join | Q14 |
| 33 | best 2-way join strategy | Q15 |
| 34 | optimisation pipeline | Q17 |
| 35 | query re-writing: correct and better | Q17, Q19 |
| 36 | predicate pushdown | Q18 |
| 37 | projection pushdown | Q18 |
| 38 | other re-writes | Q19 |
| 39 | cost-model approaches: search space, Catalan term | Q20 |
| 40 | NP-complete, DP / genetic, cost table, live statistics | Q20 |
| 41–43 | summary, readings, thank you | (skipped) |
| CM 1–2 | where cost-model optimisation fits; plan fixes physical choices | Q20 |
| CM 3 | why the search space explodes (dimensions multiply) | Q20 |
| CM 4 | same SQL, different join trees | Q20 |
| CM 5 | what the cost model estimates (statistics, 20 % example) | Q22 |
| CM 6 | dynamic programming cost table | Q20 |
| CM 7 | genetic programming | Q20 |
| CM 8 | live statistics from the catalog | Q22 |
| CM 9 | worked mini example: filter early vs late | Q22 |
| CM 10 | takeaways | Q20 |
| EJ 1–3 | equijoin setup, notation, strategy overview | Q21 |
| EJ 4 | tuple nested loop join | Q10 |
| EJ 5, EJ 10 | video links | (skipped) |
| EJ 6–7 | block nested loop, M buffers | Q11, Q21 |
| EJ 8 | index-based NLJ | Q12 |
| EJ 9 | sort-merge join, merge pointer | Q13 |
| EJ 11 | blocking table per join algorithm | Q16 |
| EJ 12 | partition hash join | Q14 |
| EJ 13 | worked cost example | Q21 |
| EJ 14 | decision guide | Q15 |
| EJ 15 | cheat sheet | Q12, Q21 |

The deck has no EXPLAIN slide, so this quiz does not test EXPLAIN.

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — Architecture recap · slides 3–6

**Answer:** (a) Applications → SQL → Relational Model → RDBMS → Actual Data ·
(b) **100 000 ×**; between Main Memory (DRAM) and SSD · (c) O(1); O(log n) ·
(d) Query Execution Engine → Buffer Manager → Disk Manager; IO Time, IO

```
  slide 4 latencies:  registers 0.5 ns · cache 7 ns · DRAM 100 ns · SSD 150k ns
                      HDD 10M ns · network storage 30M ns · tapes 1B+ ns
  HDD / DRAM = 10 000 000 / 100 = 100 000
  (SSD / DRAM = 150 000 / 100 = 1 500)
```

Registers, cache and DRAM are "Volatile: All data is lost" when power goes; SSD and below are
"Non-Volatile: Data remains in media". The 100 000× gap is why slide 6 concludes "Query Execution Time
≈ IO Time", and why every cost in this lecture counts pages, not comparisons. Slide 5 credits hash
tables with "O(1) Point Lookups (average)" but "Expensive updates", and B+ trees with "O(logn) Access -
Queries and Updates".

### Q2 — Query execution engine · slides 8–9

**Answer:** (a) 1 Query Parsing –(initial plan)→ 2 Query Re-writing (heuristics) → 3 Cost Estimation
–(optimised evaluation plan)→ 4 Query Execution; optimiser = 2 and 3; DB catalog wired to 3 ·
(b) i T, ii F, iii F, iv T

- (ii) is false: re-writing is labelled "(heuristics)". The catalog line on slide 8 goes into Cost
  Estimation.
- (iii) is false: slide 9 says the final plan "defines order of operators **and specific algorithm**
  that will be used for each operator (e.g., join, select implementation)".
- (iv) is slide 9 word for word, and is why Q6 splits a nested query.

### Q3 — Book JOIN Author plan · slides 7–8, 11

**Answer:** (a) upwards, from the leaves (B, A) to the root; root = π B.ISBN, A.Name; first on B =
σ publicationYear>2000 · (b):

```
            π B.Title, A.Name
                   |
           ⋈ B.AuthorID = A.ID
            /             \
           B         σ country='SE'
                           |
                           A
```

Slide 8 draws a black "execution flow" arrow pointing up, and slide 11 says "'Data' flows upwards in the
query plan execution". Here the predicate is on Author, so the σ sits on the A branch, not the B branch.
A tree with σ above the ⋈ is also correct, but it is the *un-optimised* form of Q18 (a). The question
asked for the slide-7 style, with the σ next to its relation.

### Q4 — Select execution · slides 12–13

**Answer:** (a) 5000 · (b) 13 · (c) 0 · (d) 4, 3, 2, 0 · (e) option 2

```
  linear file search       ~ B              = 5000
  primary-clustered index  ~ ⌈log2 5000⌉    = ⌈12.29⌉ = 13
  hash index in memory     = 0   (slide: "O(1) or 0 if hash index is in memory")
  B+ tree, h = 4: on disk h = 4 · root cached h−1 = 3 · root + 1 level h−2 = 2 · all in memory 0
```

(e) The slide only asks the question. The answer is background from the textbooks: an unclustered
secondary index stores the matching records in a different order from the index keys, so one data
block per matching row is the worst case. If the range matches many rows, that is more blocks than
scanning all B. Options 1, 3 and 4 are false: B+ trees answer ranges by descending once and following
the leaves.

### Q5 — Conditional select · slide 14

**Answer:** (a) option 2, σb(σa(Loan)) · (b) "Full scan + union of record IDs matched across conditions"

|σa| = 16 000 (4 %) < |σb| = 64 000 (16 %), so the "else" branch of the slide's rule applies: σb(σa).
The inner σa runs first, through a scan or index, on "the more restrictive selectivity", and "second
conditional match can happen in memory". Option 1 is the rule read backwards. Option 3 is true of the
result but not of the cost. Option 4 wastes a second pass. The slide calls ∨ "(harder)": no single
restrictive condition can narrow the input, so the scan has to collect the IDs matched by either one.

### Q6 — Query blocks · slides 9–10

**Answer:**

```
  Block 1 (inner):  SELECT AVG(price) FROM Book WHERE AuthorID = 42
                    ℑ AVG price ( σ AuthorID=42 (Book) )            → a constant c

  Block 2 (outer):  SELECT Title FROM Book WHERE price > c
                    π Title ( σ price>c (Book) )
```

(c) Block 1 runs first and hands the outer block a single value c. Slide 10 uses ℑ (the aggregate-function
operator) for MAX Salary, and the outer block's condition becomes "Salary > c". Slide 9's "Query blocks
have to be optimised and executed separately" is why the engine can treat c as a constant. That only
works because the inner block does not reference the outer one (it is uncorrelated).

### Q7 — External 2-way merge sort · slides 16–21

**Answer:** (a) working memory > number of file pages (e.g. quicksort); 1. a B+ tree with clustered index
on the leaves, 2. external merge sort · (b) 32 · 16/2 · 8/4 · 4/8 · 2/16 · 1/32 · #DataPasses 6 ·
cost **384** · (c) 2 IN, 1 OUT · (d) double buffering: fetch the next pages from disk while sorting

```
  phase 1      32 internally sorted pages     (B reads, B writes — slide 18)
  pass 1       ⌈32/2⌉ = 16 runs of  2 pages   (slide 19: "B/2 resulting runs")
  pass 2       ⌈16/2⌉ =  8 runs of  4 pages   (slide 20: "(B/2)/2")
  pass 3                4 runs of  8 pages
  pass 4                2 runs of 16 pages
  pass 5                1 run  of 32 pages  = sorted file
  #DataPasses = 1 + log2 32 = 1 + 5 = 6
  Total IO    = 2 · 32 · 6 = 384
```

Every pass reads and writes the whole file once, which is the factor 2B. Slide 17's B = 16 figure has
1 + 4 = 5 data passes.

### Q8 — External M-way merge sort · slides 22–24

**Answer:** (a) 4 runs (6, 6, 6, 5), 1 merge pass, **92** · (b) 378 / 11 → 38 / 110 → 4 / 1100 → 1 run of
4150; 3 merge passes; **33 200** · (c) 14, **116 200** · (d) **M = 65**, **16 600**

```
  (a) ⌈23/6⌉ = 4 runs: 6 + 6 + 6 + 5.  M−1 = 5 ≥ 4, so one merge pass.
      Total IO = 2 · 23 · (1 + 1) = 92

  (b) Phase 1:  ⌈4150/11⌉ = 378 runs of 11 pages (last run 3)
      Merge 1:  ⌈378/10⌉  =  38 runs of 110 pages (last run 80)
      Merge 2:  ⌈38/10⌉   =   4 runs of 1100 pages (last run 850)
      Merge 3:  ⌈4/10⌉    =   1 run of 4150 pages (sorted file)
      ⌈log10 378⌉ = ⌈2.58⌉ = 3 merge passes
      Total IO = 2 · 4150 · (1 + 3) = 33 200

  (c) 2-way: 1 + ⌈log2 4150⌉ = 1 + ⌈12.02⌉ = 14 data passes
      Total IO = 2 · 4150 · 14 = 116 200

  (d) one merge pass ⇔ ⌈B/M⌉ ≤ M − 1
      M = 64: ⌈4150/64⌉ = 65 > 63   ✗
      M = 65: ⌈4150/65⌉ = 64 ≤ 64   ✓
      Total IO = 2 · 4150 · 2 = 16 600
```

Slide 22's bullet reads "Load, Sort and Store B/M pages", but its figure and slide 24's example both make
**runs of M pages**, ⌈B/M⌉ of them. The 2-way formula on slide 21 is written "log2B" because B = 16 is a
power of two. For 4150 you need the ceiling.

### Q9 — Joins overview · slides 25–26

**Answer:** statements 1, 2 and 4.

- 3 is false: slide 25 calls the join "The most common operation in databases" and "one of the most
  demanding in IO costs".
- 5 is false: the lecture examines "Two-Way Equi-Joins". Partition hash join needs equality, since
  matching tuples must hash to the same bucket (EJ 12). A plain nested loop could evaluate R.a < S.b,
  but not all four strategies can.

### Q10 — Nested loop join · slide 27, EJ 4

**Answer:** (a) `for r in R` / `for s in S` · (b) **1 200 250** (R outer), **800 080** (S outer) ·
(c) the smaller relation, here S

```
  R outer: B_R + t_R · B_S = 250 + 15 000 · 80  = 1 200 250
  S outer: B_S + t_S · B_R =  80 +  3 200 · 250 =   800 080
```

The slide calls it the "Worst disk performance. Scans all pages of S for every tuple in R". The
dominant term is t_outer × B_inner, so the outer relation with fewer tuples saves the most: 3200 · 250
< 15 000 · 80. EJ 4's own example is R = 100 pages, 10 000 tuples, S = 200 pages → 2 000 100.

### Q11 — Block nested loop join · slides 28–29, EJ 6–7

**Answer:** (a) B E D A C · (b) **20 250**, **20 080** · (c) 20 · 1 · 1 · (d) **1 290**, **1 080** ·
(e) **M = 82**, cost **330**

```
  (a) for bR in BR
        for bS in BS
          for tR in bR
            for tS in bS
              if tR = tS yield tS

  (b) R outer: 250 + 250 · 80 = 20 250        S outer: 80 + 80 · 250 = 20 080

  (d) M − 2 = 20 outer buffers
      R outer: 250 + ⌈250/20⌉ · 80  = 250 + 13 · 80  = 1 290
      S outer:  80 + ⌈80/20⌉  · 250 =  80 +  4 · 250 = 1 080

  (e) all of S in the outer buffers: M − 2 ≥ 80 → M = 82
      cost = 80 + 1 · 250 = 330 = B_R + B_S
```

The basic version "Scans all pages of S for every page in R", which turns t_R into B_R. That is about
60× cheaper than Q10 here. Slide 29 then scans S once per chunk of M − 2 outer pages: "M-2 buffers to
outer join relation (R)", "1 buffer to store a page of inner relation S", "1 buffer to output (R ⋈ S)".
With M buffers the smaller relation as the outer wins again, because it needs fewer chunks.

### Q12 — Index-based nested loop join · slide 30, EJ 8, EJ 15

**Answer:** (a) **12 880** vs 1 080, block NLJ is cheaper · (b) **240** vs **330**, index NLJ is cheaper ·
(c) statements 1, 2 and 4

```
  per lookup = 3 (tree height) + 1 (data page) = 4

  (a) 80 + 3 200 · 4 = 12 880          block NLJ, S outer (Q11 d) = 1 080
  (b) 80 + 40 · 4    =    240          block NLJ: 80 + ⌈1/20⌉ · 250 = 80 + 250 = 330
```

The index saves "each sequential scan of the indexed relation", but it costs one lookup per outer
tuple. With 3200 outer tuples, the lookups cost more than four scans of R. After the filter there
are only 40, and EJ 8's "Best when … Outer relation is small or highly filtered" applies.
Statement 3 is false: only the inner relation needs the index. Slide 30's "R ⋈ Index(S) or S ⋈
Index(R)" means either side can be the indexed one.

### Q13 — Sort-merge join · slide 31, EJ 9

**Answer:** (a) 3, 3, 6, 6, 11 → **5 pairs** · (b) 330 · 12 runs, 1 pass, 1000 · 4 runs, 1 pass, 320 ·
**1650** · **1330**

```
  (a) key 3 : R has 2, S has 1  → 2 pairs
      key 6 : R has 1, S has 2  → 2 pairs
      key 11: R has 1, S has 1  → 1 pair
      2, 5, 8, 12 have no partner → advance past them

  (b) sorted:  B_R + B_S = 250 + 80 = 330
      sort(R): ⌈250/22⌉ = 12 runs, 12 ≤ 21 → 1 merge pass, 2 · 250 · 2 = 1000
      sort(S): ⌈80/22⌉  =  4 runs,  4 ≤ 21 → 1 merge pass, 2 ·  80 · 2 =  320
      worst case: 1000 + 320 + 330 = 1650
      only R unsorted: 1000 + 330 = 1330
```

Duplicates are why slide 33 sends "non-uniform / duplicated" data to sort-merge. Equal-key groups meet
once, side by side, in the merge.

### Q14 — Hash join · slide 32, EJ 12

**Answer:** (a) 3 · 330 = **990** = 660 + 330 · (b) statements 1, 3 and 4

EJ 12 splits the 3: "Read + write both inputs into partitions: 2(B_R+B_S)" = 660, then "Read
partitions to probe: B_R+B_S" = 330. Statement 2 is false: the probe must use **the same** h ("Use h on
S"), otherwise equal keys would land in different buckets.

### Q15 — Best 2-way join strategy · slide 33, slide 30, EJ 14

**Answer:** (a) nested block join · sort-merge/hash join · sort-merge join · partition hash join ·
(b) 1 block NLJ · 2 index NLJ · 3 sort-merge · 4 partition hash join

The lecture slides and the supplementary guide do not phrase the index case the same way:

- Slide 33 says "If appropriate primary index - secondary index exists: sort-merge/hash join". A primary
  (clustered) index means the data is already in key order, so sort-merge needs no sort.
- Slide 30 says "If an existing index exists for either relation use that", which is the index-based
  nested loop.
- EJ 14's flowchart asks "Is there a useful index on the inner join key? Yes → Use Index NLJ".

If an exam asks for slide 33, quote slide 33. Case 2 above follows EJ 14 and slide 30, and Q12 (b)
shows why the small filtered outer makes the index worth using.

### Q16 — Blocking operators · slide 11, EJ 11

**Answer:** (a) σ P, π P, ⋈ B, ∪ B, ∩ B, DISTINCT B · (b) upwards · materialised · hash table ·
hash join · sort-merge join

Slide 11's non-blocking operators are "executed incrementally - per block/tuple", "e.g., select,
project", so their output "can be 'streamed'". Its blocking examples are "JOIN, UNION, INTERSECTION,
DISTINCT", with "intermediate results materialised (and sorted) in files".

EJ 11 refines this per algorithm: nested-loop and merge join (sorted inputs) are ❌ not blocking, hash
join is "Usually ✅ Partially", and sort-merge "⚠ Depends". Answer with the lecture's slide-11 list when
asked about operators, and with EJ 11 when asked about a specific join algorithm.

### Q17 — Optimiser and re-writing · slides 34–35

**Answer:** Correct · output tuples · Better · selectivity · Query Re-writing (heuristics) · Cost
Estimation · DB catalog

The rewriter does not estimate costs. It applies rules that are guaranteed equivalent and heuristically
better. Cost Estimation then compares the alternatives using the catalog.

### Q18 — Predicate and projection pushdown · slides 36–37

**Answer:**

```
 (a) initial                          (b) predicate pushdown

        π B.Title, A.Name                    π B.Title, A.Name
               |                                    |
   σ B.pages>300 ∧ A.birthYear<1950          ⋈ B.AuthorID = A.ID
               |                              /              \
       ⋈ B.AuthorID = A.ID             σ pages>300     σ birthYear<1950
         /           \                      |                 |
        B             A                     B                 A

 (c) projection pushdown as well

                    π B.Title, A.Name
                           |
                   ⋈ B.AuthorID = A.ID
                   /                 \
     π B.Title, B.AuthorID        π A.ID, A.Name
              |                         |
        σ pages>300              σ birthYear<1950
              |                         |
              B                         A
```

B side keeps **B.Title, B.AuthorID**; A side keeps **A.ID, A.Name**. Each side keeps what the final π
needs plus the join attribute. Slide 37 keeps exactly that: "B.ISBN, B.AuthorID" and "A.ID, A.NAME".

(d) σ pages>300 needs the column `pages`, which π B.Title, B.AuthorID would drop. π does not commute
with σ unless π keeps the σ's attributes, which is why slide 37 places π above σ on the B branch.
The same applies on the A side with birthYear. The conjunction splits because σ c1∧c2 = σc1(σc2) and
each conjunct uses only one relation. Swapping the two subtrees (slide 37 draws A on the left) is
allowed by ⋈ commutativity.

### Q19 — Other re-writes · slides 35, 38

**Answer:** statements 1, 2 and 4.

- 1: `1=1` is always true. This is "Eliminating Redundant Predicates".
- 2: [10, 40] ∪ [30, 60] = [10, 60], because the ranges overlap. Same pattern as the slide's
  "between 1 and 10 OR between 2 and 12 = between 1 and 12".
- 3 is **not** correct: [10, 20] ∪ [30, 60] has a gap, so price = 25 would wrongly pass. That breaks
  rule 1, "Correct", of slide 35.
- 4: a NOT NULL foreign key to a primary key matches exactly one Author per Book. The join neither
  drops nor duplicates books and contributes no output column. This is "Removing unnecessary joins".
- 5 is not correct: the inner join drops books with AuthorID NULL; the rewritten query keeps them.
- 6 is not correct: A.Name is in the output, so the join is needed.

### Q20 — Cost-model approaches · slides 39–40, CM 1–7, CM 10

**Answer:** (a) **14**, **132** · (b) 830, 870, 1280 → **(R ⋈ S) ⋈ T, 830** · (c) statements 1, 3 and 5

```
  (a) M = 4: 8!  / (5! · 4!) = 40 320 / (120 · 24)      = 14
      M = 6: 12! / (7! · 6!) = 479 001 600 / (5040 · 720) = 132

  (b) (R ⋈ S) ⋈ T = 610 + 70  + 150 =  830   ← best
      R ⋈ (S ⋈ T) = 380 + 150 + 340 =  870
      (R ⋈ T) ⋈ S = 900 + 260 + 120 = 1280
```

(a) The term is written with "~" on the slide: it is the order of growth, quoted as printed. Textbooks
index the Catalan number differently, but the question asked for the slide's expression.

(b) DP never re-enumerates {R,S}; it reuses the stored best subplan. On CM 6 the winner was R ⋈ (S ⋈ T).
With these numbers the cheaper final join flips the choice.

(c) Statement 2 is false: CM 7 says "genetic programming is approximate. It searches for a good plan
rather than proving the absolute optimum". Statement 4 is false: slide 39 writes the dimensions with
"×", and CM 3 says they "roughly multiply". Statement 3 is CM 2: "The plan is not just operator order.
It also fixes physical choices". Statement 5 is slide 40: "Dynamic Programming / Genetic Programming
(Postgres)".

### Q21 — Equijoin strategies side by side · EJ 2–3, 6–7, 13, 15

**Answer:**

```
  Tuple NLJ       400 + 24 000 · 150      = 3 600 400
  Block NLJ       400 + 400 · 150         =    60 400
  M-buffer BNLJ   400 + ⌈400/15⌉ · 150
                = 400 + 27 · 150          =     4 450
  Hash Join       3 · (400 + 150)         =     1 650
  Sort-Merge      400 + 150               =       550

  ranking: Sort-Merge (sorted) < Hash < M-buffer BNLJ < Block NLJ < Tuple NLJ
  3 600 400 / 550 ≈ 6 546 ×
```

Fill-ins: **page I/O**; **predicate / projection** pushdown. EJ 13's takeaway: "A single join method can
be orders of magnitude faster or slower depending on memory, indexes and sort order". Sort-merge at 550
assumes both inputs are already sorted. Unsorted, the sorts come on top (Q13).

### Q22 — Selectivity estimation · slide 15, CM 5, CM 8–9

**Answer:** (a) the six slide-15 items, not the last two · (b) **100 000**, **≈ 228 571**, **16**,
**2**, **800 000**, **100 000** · (c) Plan 2, without running either plan · (d) the chosen plan can be
bad "even when the optimizer logic is sound"

```
  histogram:   800 000 · 0.125                    = 100 000
  uniform:     800 000 · (2025 − 2015)/(2025 − 1990)
             = 800 000 · 10/35                    ≈ 228 571
  equality:    800 000 / 50 000                   = 16
  both:        100 000 / 50 000  (= 800 000 · 0.125 · 1/50 000) = 2
  Book ⋈ Author on NOT NULL FK → PK: every book matches exactly one author = 800 000
  filtered Book ⋈ Author                          = 100 000
```

The uniform estimate is more than twice the histogram's. Slide 15 says histograms are "good for
non-uniformly distributed values", and this is the case where it matters: the plan choice (index vs
scan, join order) depends on the estimate. CM 9's optimiser picks Plan 2 (3 800 vs 12 000 estimated I/O)
because filtering Book first shrinks the intermediates: "The optimizer does not need to execute both
plans; it estimates costs using statistics and formulas".

</details>

---

## What this lecture wants you to remember

```
   1. Query Execution Time ≈ IO Time: every cost here counts PAGES, not comparisons.
   2. Parsing → Re-writing (heuristics) → Cost Estimation (uses the DB catalog) → Execution.
   3. The final plan fixes operator ORDER and the ALGORITHM of each operator; data flows upwards.
   4. σa∧b: run the more restrictive condition first, check the other in memory; σa∨b needs a scan.
   5. External sort: ⌈B/M⌉ runs of M pages, (M−1)-way merges, IO = 2B · (1 + merge passes).
   6. Tuple NLJ B_R + t_R·B_S  ≫  block NLJ B_R + B_R·B_S  ≫  B_R + ⌈B_R/(M−2)⌉·B_S. Smaller outer.
   7. Index NLJ = outer + one lookup per outer tuple: worth it when the outer is small or filtered.
   8. Sort-merge: B_R + B_S if sorted, else + sort(R) + sort(S). Hash join: 3(B_R + B_S), equi only.
   9. Slide 33: tiny → nested block · index → sort-merge/hash · skewed/duplicated → sort-merge ·
      otherwise → partition hash join.
  10. Re-writes must be CORRECT (same output tuples) and BETTER (lower selectivity): push σ, push π.
  11. π can go below σ only if it keeps σ's attributes; overlapping BETWEENs merge, disjoint do not.
  12. Optimal plan search is NP-complete: DP / genetic search + catalog statistics give good-enough plans.
```
