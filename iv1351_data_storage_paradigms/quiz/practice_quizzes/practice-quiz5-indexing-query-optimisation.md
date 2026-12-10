# Practice Quiz 5 — Indexing & Query Processing / Optimisation

**25 questions · 21 points.** New questions written from lectures 7 (Indexing) and 8 (Query
Execution & Optimisation), the slotted-page part of lecture 5, both textbooks and the verified
quiz 5 answer key. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

---

## Reference data

### Slotted-page conventions (all size questions)

```
  records per page  = ⌊(page_size − header) / (record_size + slot_size)⌋
  entries per page  = ⌊(page_size − header) / (key + pointer + slot_size)⌋
  blocks            = ⌈items / per_page⌉
  KB are DECIMAL: 16 KB = 16000 B, 8 KB = 8000 B.  char(n) = n bytes.
  "block anchor" / "anchor" of N bytes = the POINTER part of an index entry (course wording).
```

### B+-tree conventions (Q7–Q10, lecture 7 "N = 3" tree)

```
  a node = one disk block, at most 3 keys and 4 pointers
  inner node (not root): at least 1 key / 2 child pointers
  leaf (not root):       at least 2 keys
  root:                  at least 1 key / 2 pointers (unless it is the only node)
  separator K:           x < K goes LEFT,  x ≥ K goes RIGHT
  leaf split (4 keys):   left keeps 2, right gets 2, the smallest key of the right
                         leaf is COPIED up into the parent
  leaves are linked left → right (sibling pointers)
```

Tree T1 (used in Q9):

```
                       [10]
                 /             \
              [7]              [21]
             /   \            /    \
        [3 5]   [7 9]    [10 12]   [21 45]
         ──────► ──────► ──────►            (leaf chain)
```

---

## Q1. Match each term to its description. (0.5 pts)

```
  Terms                              Descriptions
  1. search key                      a. the <value, pointer> pair stored in the index file
  2. index entry                     b. the first record of each data block, whose key is copied
                                        into a primary index (Elmasri's term)
  3. anchor key (course slides)      c. the pointer part of an entry (block id); "block anchors of
                                        9 bytes" in a quiz gives THIS size
  4. block anchor / "anchor"         d. the attribute(s) looked up through the index; need not be
     (course slides)                    the primary key
  5. anchor record (textbook)        e. an index with entries for only some values, e.g. one per block
  6. dense index                     f. the key value stored in a primary-index entry (the key of
                                        the first record in the block)
  7. sparse index                    g. an index with an entry for every record / search-key value

  1 → ___   2 → ___   3 → ___   4 → ___   5 → ___   6 → ___   7 → ___
```

---

## Q2. Mark all correct statements about single-level ordered indexes. (0.5 pts)

```
[ ]  A primary index is built on the ordering key field of a sorted file and has one entry
     per DATA BLOCK.

[ ]  A file sorted on emp_id can have a primary index on emp_id AND a clustering index on
     dept at the same time.

[ ]  A clustering index is built on a non-key ordering field and has one entry per distinct
     value of that field, so it is sparse.

[ ]  A secondary index on a key field (e.g. a UNIQUE email column) is dense: one entry per
     record.

[ ]  A table can have at most one secondary index, because each index defines an ordering.

[ ]  A primary index is dense, because every key value in the file is unique.

[ ]  CREATE INDEX enrolled_cid ON enrolled(cid) on an unsorted column creates a secondary
     index; any number of these can coexist on one table.
```

---

## Q3. ⚠️ Primary index size on slotted pages. (1 pt)

`Movie(movie_id char(10), title char(45), director char(28))` holds **1 843 207** records,
stored sorted on `movie_id` in **16 KB** slotted pages with an **11 B** header and **3 B** slot
references. A primary index on `movie_id` is stored in the same page format and uses **block
anchors of 9 bytes**.

```
  record size              = ______ B        per-record cost = ______ B
  records per data block   = ______
  data blocks              = ______
  index entry size         = ______ B        per-entry cost  = ______ B
  entries per index block  = ______
  number of index ENTRIES  = ______
  index blocks             = ______
```

---

## Q4. Data file, primary index and dense secondary index. (1 pt)

`Student(pnr char(12), name char(30), program char(5), email char(35))` holds **61 500**
records, sorted on `pnr`, in **8 KB** slotted pages with a **24 B** header and **2 B** slot
references. Every index uses **6 B** pointers ("anchors") and the same page format.

```
  (a) records per data block            = ______     data blocks = ______
  (b) primary index on pnr:   entries   = ______     index blocks = ______
  (c) secondary index on email (UNIQUE, not the ordering field):
                              entries   = ______     index blocks = ______
  (d) Can you ALSO build a clustering index on program?   ( ) yes   ( ) no
      Why? ___________________________________________
```

---

## Q5. ⚠️ Blocks saved by binary search on the index. (0.5 pts)

(a) A sorted data file has **4096** blocks. Its primary index is **16 times smaller**. How many
block accesses does a binary search on the index save compared with a binary search on the
data file? (Count only the binary-search steps, not the final data-block read.)

```
  Answer: ______ blocks
```

(b) Another sorted file has **8192** blocks and a primary index of **64** blocks (index on disk).

```
  binary search on the data file           = ______ block accesses
  search through the index, INCLUDING the
  final data-block read                    = ______ block accesses
```

---

## Q6. Multilevel index. (1 pt)

Make both indexes multilevel: each level is a primary index on the level below, until the top
level fits in one block. The fan-out fo = entries per index block.

```
  (a) the primary index of Q3 (movie_id):
      fo = ______   first-level entries = ______
      blocks per level: level 1 = ______, level 2 = ______, ...
      number of levels t = ______      lookup cost (incl. data block) = ______
      single-level index cost ⌈log2 bi⌉ + 1 = ______

  (b) the dense email index of Q4:
      fo = ______   first-level entries = ______
      number of levels t = ______      lookup cost (incl. data block) = ______
      single-level index cost ⌈log2 bi⌉ + 1 = ______
```

---

## Q7. Mark all correct statements about B+-tree nodes (course conventions above). (0.5 pts)

```
[ ]  A node is one disk block; a node with n search keys has n + 1 pointers.

[ ]  With at most 3 keys per node, a non-root inner node must hold at least 1 key and
     2 child pointers.

[ ]  A non-root leaf may hold a single key.

[ ]  All leaves are at the same depth, so every lookup reads the same number of nodes.

[ ]  The root must always be at least half full like every other node.

[ ]  In tree T1, the key 10 itself is found by following the root's RIGHT pointer.

[ ]  Whether a B+-tree index is dense or sparse is fixed by the tree structure and does not
     depend on the data file.
```

---

## Q8. B+-tree height and lookup cost. (1 pt)

A B+-tree index holds **N = 5 000 000** keys. Every node is one block; inner nodes hold up to
**200** child pointers, leaves hold up to **150** keys. Assume every node is completely full.

```
  (a) number of leaves                                   = ______
  (b) height h (levels, counting root and leaves)       = ______
  (c) block reads for one key lookup, tree on disk      = ______
      ... plus fetching the data record                 = ______
      ... with the root cached in memory (index only)   = ______
  (d) range query returning 6000 consecutive keys that start at the FIRST entry of a leaf,
      index blocks only, tree on disk                   = ______
  (e) worst-case insertion cost (lecture: 3h + 1)        = ______
```

---

## Q9. B+-tree insertion with a split. (1 pt)

Insert **15, 18, 30, 33** (in that order) into tree **T1**. Draw the tree after all four
insertions and state which insertions caused a split.

```
  splits caused by: ______________________

  final tree:





```

---

## Q10. B+-tree deletion with redistribution and merge. (1 pt)

Start from tree T2 (same conventions):

```
                       [10]
                 /             \
              [5]              [21]
             /   \            /    \
        [1 3]  [5 7 9]   [10 12]   [21 45]
```

(a) Delete **1**. Is the underflow handled by redistribution (borrowing) or by merging? Draw
the resulting tree.

(b) Then delete **12**. Describe each step and draw the final tree. What is its height?

```
  (a) ______________     tree:


  (b) steps: ______________________________________________

      final tree:                                height = ______

```

---

## Q11. Exactly one statement is true. (0.5 pts)

```
( )  In a B-tree all data pointers are stored in the leaves, while a B+-tree also stores them
     in the internal nodes.

( )  B+-tree internal nodes store data pointers as well as child pointers, which gives them a
     lower fan-out than B-tree nodes of the same size.

( )  In a B+-tree every key appears in a leaf and the leaves are linked, so a range query
     descends to the first match once and then follows sibling pointers.

( )  A B-tree answers a range query by reading only its leaf level.

( )  B+-trees can become unbalanced after many insertions, B-trees cannot.
```

---

## Q12. Hashing. Mark each statement T or F. (1 pt)

```
  ___  (a) Static hashing fixes the number of buckets M. When a bucket page is full, new
           entries go to an overflow page chained to that bucket.
  ___  (b) Even with long overflow chains, an equality lookup in a static hash index always
           costs exactly one block read.
  ___  (c) A hash index answers WHERE price BETWEEN 100 AND 200 efficiently because
           neighbouring keys hash to neighbouring buckets.
  ___  (d) An extendible-hashing directory with global depth d holds 2^d bucket ADDRESSES;
           several entries may point to the same bucket.
  ___  (e) Extendible hashing doubles the directory on every bucket split.
  ___  (f) In linear hashing an overflow anywhere triggers a split of the bucket at the split
           pointer, which need not be the bucket that overflowed.
  ___  (g) Linear hashing, M = 4, split pointer at bucket 0 holding {40, 20, 8}. Splitting it
           with h1(k) = k mod 8 moves 20 to the new bucket 4; 40 and 8 stay in bucket 0.
```

---

## Q13. Extendible hashing, LEAST significant bits. (1 pt)

The directory is indexed by the **d least significant bits** of h(k) = k. Bucket capacity
**2**. Start: global depth **1**, two empty buckets (for bit 0 and bit 1), both local depth 1.
Insert **6, 11, 14, 3, 8, 7** in this order.

```
  key  binary
   6   00110
  11   01011
  14   01110
   3   00011
   8   01000
   7   00111

  (a) after inserting 8:  global depth = ______   number of buckets = ______
  (b) after inserting 7:  global depth = ______   number of buckets = ______
      local depth of 7's bucket = ______   local depth of 8's bucket = ______
      directory entries pointing to the bucket of {6, 14} = ______
  (c) draw the final directory and buckets.
```

---

## Q14. Extendible hashing, MOST significant bits. (1 pt)

Now the directory is indexed by the **d most significant bits** of a **4-bit** hash value
(the leading-bits figure style of the graded quiz). Bucket capacity **2**. Current state:

```
   global depth d = 2
   ┌────┐
   │ 00 │──┐
   │ 01 │──┴──►  A  d'=1  [0010, 0111]
   │ 10 │─────►  B  d'=2  [1001]
   │ 11 │─────►  C  d'=2  [1100, 1110]
   └────┘
```

Insert the hash values **0100**, then **1101**, then **0101**. For each insertion state whether
it fits, splits a bucket without changing the directory, or doubles the directory.

```
  0100 : ______________________   global depth after = ___
  1101 : ______________________   global depth after = ___
  0101 : ______________________   global depth after = ___
  final number of buckets = ______
  draw the final directory:
```

---

## Q15. Bitmap index. (0.5 pts)

```
  row  level  campus
   0   MSc    Kista
   1   BSc    Valhallavägen
   2   MSc    Valhallavägen
   3   PhD    Kista
   4   BSc    Kista
   5   MSc    Kista
   6   BSc    Flemingsberg
   7   MSc    Flemingsberg
```

Bit i of each bitmap = row i (row 0 leftmost).

```
  level = 'MSc'      bitmap = ________
  campus = 'Kista'   bitmap = ________
  (a) level = 'MSc' AND campus = 'Kista'               → ________  rows ______
  (b) (level = 'BSc' OR level = 'PhD') AND NOT campus = 'Kista'
                                                       → ________  rows ______
```

---

## Q16. Match each query to the most suitable index. Each index is used once. (0.5 pts)

```
  Queries                                                      Indexes
  1. SELECT * FROM customer WHERE customer_id = 4711;          a. B+-tree
     (customer_id is the unique key, only point lookups)       b. hash index
  2. SELECT * FROM orders                                      c. clustering index
       WHERE order_date BETWEEN '2025-01-01' AND '2025-03-31'; d. bitmap index
  3. SELECT * FROM employee WHERE age = 30;
     (age repeats a lot, many rows match, all columns needed)
  4. SELECT COUNT(*) FROM survey
       WHERE gender = 'F' AND region = 'North' AND smoker = 'Y';
     (read-mostly table, each column has 2–5 distinct values)

  1 → ___   2 → ___   3 → ___   4 → ___
```

---

## Q17. Cost of selection algorithms. (1 pt)

`Employee` has r = **120 000** records, **20** records per block, and is stored sorted on
`emp_id`. Give the number of block reads for each access path.

```
  (a) σ dept='Sales', no index on dept, linear scan                 = ______
  (b) σ emp_id=4711, binary search on the sorted data file          = ______
  (c) σ emp_id=4711, primary index of 30 blocks on disk
      (binary search on the index + data block)                     = ______
  (d) same as (c), but the whole index is in memory                 = ______
  (e) σ email='x@kth.se', secondary B+-tree of height 3 on disk
      (+ data block)                                                = ______
  (f) σ salary > 40000 matches 30 % of the rows; there is an
      UNCLUSTERED secondary B+-tree on salary. Which is cheaper?
      ( ) the index   ( ) a linear scan       Why? ________________
```

---

## Q18. External m-way merge sort (1). (1 pt)

Sort a file of **b = 3000** pages with **M = 7** buffer pages.

```
  sort phase:  ______ runs of ______ pages (last run ______ pages)
  merge 1:     ______ runs of ______ pages (last run ______ pages)
  merge 2:     ______ runs of ______ pages (last run ______ pages)
  merge 3:     ______ runs of ______ pages (last run ______ pages)
  merge 4:     ______
  number of merge passes = ______
  total I/O = 2b · (1 + passes) = ______
```

---

## Q19. External m-way merge sort (2). (1 pt)

Sort a file of **b = 12 500** pages with **M = 26** buffer pages.

```
  (a) initial runs = ______   merge passes = ______   total I/O = ______
  (b) runs after each merge pass: ________________________
  (c) smallest M for which ONE merge pass suffices = ______   total I/O then = ______
```

---

## Q20. ⚠️ Nested-loop and block nested-loop join. (1 pt)

R has **B_R = 4800** blocks with **25** tuples per block; S has **B_S = 300** blocks.
M = **22** buffer pages. Course formulas.

```
  (a) tuple nested-loop, R outer: B_R + t_R · B_S                   = ______
  (b) block nested-loop, R outer: B_R + ⌈B_R/(M−2)⌉ · B_S           = ______
  (c) block nested-loop, S outer: B_S + ⌈B_S/(M−2)⌉ · B_R           = ______
  (d) partition hash join: 3(B_R + B_S)                             = ______
  (e) which outer relation is better for block nested-loop, and why? ______________
```

---

## Q21. Which join is preferable given these sizes and memory? (1 pt)

R has **B_R = 1000** blocks (20 tuples/block), S has **B_S = 50** blocks (40 tuples/block).
Neither is sorted on the join attribute. Ignore the cost of writing the result.

```
  Case 1: M = 60 buffer pages
    block nested-loop, S outer   = ______
    block nested-loop, R outer   = ______
    partition hash join          = ______
    sort-merge (sort both + merge)= ______
    preferable: ______________

  Case 2: M = 12 buffer pages
    block nested-loop, S outer   = ______
    partition hash join          = ______
    sort-merge (sort both + merge)= ______
    index nested-loop, S outer, B+-tree of height 3 on R's join attribute,
      cost B_S + t_S · (h + 1)   = ______
    preferable: ______________
```

---

## Q22. Match each situation to the join algorithm the lecture recommends. Options may repeat. (0.5 pts)

```
  Situations                                                   Algorithms
  1. Both tables have 8 pages and are already in the buffer.   a. block nested-loop
  2. After σ, R has 20 tuples; S has a B+-tree on the join     b. index nested-loop
     attribute.                                                c. sort-merge join
  3. Large tables, join attribute values heavily duplicated     d. partition hash join
     and skewed.
  4. Large unsorted tables, uniform values, equi-join, no index.
  5. Join condition R.start < S.end (not an equality), no index.

  1 → ___   2 → ___   3 → ___   4 → ___   5 → ___
```

---

## Q23. Heuristic optimisation of a query tree. (1 pt)

```
  Student(sid PK, name, program)        10 000 rows
  Enrolled(sid FK, cid FK, grade)      200 000 rows
  Course(cid PK, title, credits)           500 rows
```

```sql
SELECT S.name, C.title
FROM   Student S, Enrolled E, Course C
WHERE  S.sid = E.sid AND E.cid = C.cid
  AND  C.credits = 15 AND E.grade = 'A';
```

Which tree is what the heuristic rules (push σ down, push π down, most restrictive first,
no Cartesian products, × + σ → ⋈) produce?

```
 (A)                π S.name, C.title                 (B)              π S.name, C.title
                           |                                                  |
  σ S.sid=E.sid ∧ E.cid=C.cid ∧ C.credits=15 ∧ E.grade='A'                ⋈ E.sid=S.sid ∧ E.cid=C.cid
                           |                                            /               \
                           ×                                            ×             σ grade='A'
                         /   \                                        /   \                |
                        ×     Course                            Student  σ credits=15   Enrolled
                      /   \                                                  |
               Student    Enrolled                                         Course


 (C)                π S.name, C.title                 (D)              π S.name, C.title
                           |                                                  |
                   ⋈ E.sid = S.sid                                    ⋈ E.cid = C.cid
                  /               \                                   /               \
         ⋈ E.cid = C.cid       π sid, name                  σ S.sid=E.sid       σ credits=15
         /            \             |                             |                    |
  π cid, title    π sid, cid     Student                       Student               Course
       |              |
  σ credits=15   σ grade='A'
       |              |
    Course        Enrolled

  Answer: ( ) A   ( ) B   ( ) C   ( ) D

  Which heuristic does each wrong tree violate?  ______________________________
```

---

## Q24. Mark all correct statements about equivalence rules and the optimiser. (1 pt)

```
[ ]  σ c1 ∧ c2 (R)  ≡  σ c1 (σ c2 (R))

[ ]  σ R.x=5 ∧ S.y=7 (R × S)  ≡  σ R.x=5 ∧ S.y=7 (R) × S

[ ]  σ c (R × S)  ≡  R ⋈c S   when c compares attributes of R with attributes of S

[ ]  π a (σ b>3 (R))  ≡  σ b>3 (π a (R))

[ ]  (R ⋈ S) ⋈ T  ≡  R ⋈ (S ⋈ T)

[ ]  R − S  ≡  S − R

[ ]  A heuristic (rule-based) rewriter applies transformations such as predicate pushdown
     without estimating costs; a cost-based optimiser compares alternative plans using catalog
     statistics (cardinalities, blocks, distinct values, min/max, histograms).

[ ]  Because it searches the plan space, a cost-based optimiser always returns the optimal plan.

[ ]  In PostgreSQL, EXPLAIN shows the chosen plan with estimated costs without running the
     query; EXPLAIN ANALYZE runs it and also reports actual times and row counts.

[ ]  Selection and projection are blocking operators: their whole input must be materialised
     before they can emit a tuple.
```

---

## Q25. Selectivity and result-size estimation. (1 pt)

`Orders` has **50 000** rows. `order_id` is the key. `status` has **5** distinct values.
`amount` is uniformly distributed between **0** and **1000**. `cust_id` is a NOT NULL foreign key
to `Customer(cust_id PK)`, which has **2 000** rows. Assume uniform, independent attributes.

```
  (a) σ status='open'                               ≈ ______ rows
  (b) σ amount > 800                                ≈ ______ rows
  (c) σ status='open' ∧ amount > 800                ≈ ______ rows
  (d) σ order_id = 777                              = ______ rows
  (e) |Orders ⋈ Customer| on cust_id                = ______ rows
  (f) For σ status='open' ∧ order_id=777, which condition should be evaluated first (e.g.
      via an index) and why? ______________________
```

---
---

## Answer sheet

```
  Q1  ____________________   Q10 ____________________   Q19 ____________________
  Q2  ____________________   Q11 ____________________   Q20 ____________________
  Q3  ____________________   Q12 ____________________   Q21 ____________________
  Q4  ____________________   Q13 ____________________   Q22 ____________________
  Q5  ____________________   Q14 ____________________   Q23 ____________________
  Q6  ____________________   Q15 ____________________   Q24 ____________________
  Q7  ____________________   Q16 ____________________   Q25 ____________________
  Q8  ____________________   Q17 ____________________
  Q9  ____________________   Q18 ____________________
```

---

## Coverage

| Q | Concept | Lecture | E&N § | SKS § | Note |
|---|---|---|---|---|---|
| 1 | search key, index entry, anchor key / anchor, dense vs sparse | L7 "Database index 101", "Primary index" | 17.1, 17.1.1 | 14.1, 14.2.1 | course "anchor" = pointer |
| 2 | primary / clustering / secondary, constraints, density | L7 "Primary index", "Secondary index", "Index types" | 17.1.1–17.1.4 (Tables 17.1, 17.2) | 14.2 | SKS calls clustering = primary |
| 3 | data blocks + primary index size on slotted pages | L5 "Slotted array capacity", L7 "Example" (7,500 books) | 16.4, 17.1.1 Ex. 1 | 13.2, 14.2 | ⚠️ one entry per DATA BLOCK (student wrote 8, not 15) |
| 4 | primary vs dense secondary index size; one ordering per file | L7 "Primary index", "Secondary index" | 17.1.1, 17.1.3 Ex. 3 | 14.2.1, 14.2.3 | fresh numbers |
| 5 | blocks saved: log2(file) − log2(index) | L7 "Example" (13 vs 6 accesses) | 17.1.1 | 14.2.1 | ⚠️ not a linear difference (student wrote 767, not 2) |
| 6 | multilevel index, fan-out, levels, cost t + 1 | L7 "Secondary index" (levels of indirection) | 17.2 Ex. 4 | 14.2.2 | |
| 7 | B+-tree node structure, occupancy, separator rule | L7 "B+ trees" (N = 3) | 17.3.2 | 14.3.1 | E&N sends equality left |
| 8 | B+-tree height, lookup = h, cached levels, range along leaf chain, insert 3h + 1 | L7 "B+ trees — insert costs", L8 "B+ tree index scans" | 17.3.2 Ex. 7 | 14.3.2 | |
| 9 | B+-tree insertion with leaf split, copy-up | L7 "B+ trees" | 17.3.2 Fig. 17.12 | 14.3.3.1 | |
| 10 | B+-tree deletion: redistribution, merge, height shrinks | L7 "B+ trees" | 17.3.2 Fig. 17.13 | 14.3.3.2 | |
| 11 | B-tree vs B+-tree | L7 "B-trees highlights", "B-trees limitations" | 17.3.1–17.3.2 | 14.3, 14.4.5 | |
| 12 | static hashing, overflow, extendible directory, linear hashing | L7 "Hash tables", "Extendible hashing", "Linear hashing" | 16.8.2–16.8.3 | 14.5, 24.5 | |
| 13 | extendible hashing step by step, LSB | L7 "Extendible hashing" | 16.8.3 | 24.5.2 | non-graded quiz style (LSB) |
| 14 | extendible hashing step by step, MSB, split vs doubling | L7 "Extendible hashing" | 16.8.3 Fig. 16.11 | 24.5.2 | graded quiz style (MSB) |
| 15 | bitmap index, AND / OR / NOT | — (reading) | 17.5.2 | 14.9 | |
| 16 | match queries to index type | L7 "Index data structures", "Hash tables" | 17.5.1, 17.7 | 14.5, 14.9 | course answer key |
| 17 | selection costs: scan, binary, primary, secondary, index vs scan | L8 "Select execution" | 18.3.1, 19.4 | 15.3 | |
| 18 | external m-way merge sort, run sizes per pass | L8 "External M-way merge sort" | 18.2 | 15.4 | fresh b and M |
| 19 | external sort: passes, cost, one-pass memory | L8 "External M-way merge sort" | 18.2 | 15.4 | fresh b and M |
| 20 | nested-loop vs block nested-loop, both orders, hash | L8 "Nested loop join", "Block nested loop join", "Hash join" | 18.4.1–18.4.2 | 15.5.1–15.5.2 | ⚠️ ⌈b_outer/(M−2)⌉, not b_outer·b_inner |
| 21 | choose a join from sizes/memory; in-memory case; index NL; sort-merge | L8 "Best 2-way join strategy" | 18.4, 19.5 | 15.5 | |
| 22 | join algorithm per situation | L8 "Best 2-way join strategy" | 18.4.4 | 15.5.6 | |
| 23 | query tree, push σ/π, join order, avoid × | L8 "Query re-writing" | 19.1 | 16.2, 16.4.3 | |
| 24 | equivalence rules, heuristic vs cost-based, EXPLAIN, blocking ops | L8 "Query re-writing", "Cost-model approaches", "Blocking operators" | 19.1.2, 19.3, 19.7.1 | 16.2, 16.4, Note 16.1 | |
| 25 | selectivity, result-size estimation, catalog statistics | L8 "Selectivity estimation", "Conditional select execution" | 18.3.4, 19.3, 19.4 | 16.3 | |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — Terminology

**Answer:** 1 → d, 2 → a, 3 → f, 4 → c, 5 → b, 6 → g, 7 → e

```
  index entry = < anchor key , anchor >              (course slides)
              = < K(i)       , P(i)   >              (Elmasri)
                  key value    block pointer

  "block anchors of 9 bytes"  ⇒ 9 B is the POINTER.
  The key size is the width of the indexed field (e.g. ISBN char(11) = 11 B).
```

The search key is whatever you look up by; it need not be the primary key (SKS stresses this).
Elmasri's "anchor record" is the first *record* of a block; the slides reuse "anchor" for the
*pointer*. Same numbers, different labels (ch17 IV1351 notes). Dense = entry per record / value;
sparse = entries for only some values, e.g. one per block.

### Q2 — Index kinds and their constraints

**Answer:** statements 1, 3, 4 and 7.

```
                          field orders the file      field does not order the file
  field is a key          PRIMARY   (sparse,          SECONDARY key   (dense,
                          1 entry / data block)       1 entry / record)
  field is not a key      CLUSTERING (sparse,         SECONDARY non-key
                          1 entry / distinct value)
```

- 2 is false: primary and clustering indexes both need the file to be physically ordered on
  their field. A file has one physical order, so it gets one primary OR one clustering index.
- 5 is false: secondary indexes are unlimited; each gives a *logical* order.
- 6 is false: uniqueness does not make an index dense. A primary index has one entry per
  block, not per record, which is exactly why it is small.
- 7 is true: `CREATE INDEX` on a non-ordering column is a secondary index (lecture "Index insights").

### Q3 — ⚠️ Primary index size

**Answer:** 83 B / 86 B · 185 records/block · 9964 data blocks · 19 B / 22 B · 726 entries/block ·
9964 entries · **14 index blocks**

```
  record        = 10 + 45 + 28            = 83 B
  per record    = 83 + 3 (slot)           = 86 B
  usable        = 16000 − 11              = 15989 B
  records/block = ⌊15989 / 86⌋ = ⌊185.92⌋ = 185
                  check: 185·86 + 11 = 15921 ≤ 16000,  186·86 + 11 = 16007 > 16000
  data blocks   = ⌈1843207 / 185⌉ = ⌈9963.28⌉ = 9964

  index entry   = 10 (movie_id) + 9 (anchor) = 19 B,  + 3 (slot) = 22 B
  entries/block = ⌊15989 / 22⌋ = ⌊726.77⌋ = 726
  entries       = 9964             ← ONE PER DATA BLOCK (primary index is sparse)
  index blocks  = ⌈9964 / 726⌉ = ⌈13.72⌉ = 14
```

```
  TRAPS
    one entry per RECORD     ⌈1843207 / 726⌉       = 2539   (that is a dense index)
    9 B taken as the key     ⌊15989 / (9+3)⌋ = 1332 → ⌈9964/1332⌉ = 8
    slot forgotten           ⌊15989 / 19⌋ = 841     → ⌈9964/841⌉  = 12
    floor/ceil swapped       records/block must be FLOORED (unspanned),
                             block counts must be CEILED
```

This is the same procedure as the graded Book/ISBN question (257 → 10019 → 695 → 15).

### Q4 — Primary vs dense secondary index

**Answer:** (a) 94 records/block, 655 blocks · (b) 655 entries, 2 blocks · (c) 61 500 entries,
333 blocks · (d) no

```
  record        = 12 + 30 + 5 + 35 = 82 B,  + 2 = 84 B
  usable        = 8000 − 24 = 7976 B
  records/block = ⌊7976 / 84⌋ = ⌊94.95⌋ = 94
                  check: 94·84 + 24 = 7920 ≤ 8000,  95·84 + 24 = 8004 > 8000
  data blocks   = ⌈61500 / 94⌉ = ⌈654.26⌉ = 655

  (b) pnr entry = 12 + 6 + 2 = 20 B → ⌊7976 / 20⌋ = 398 entries/block
      entries   = 655 (one per data block) → ⌈655 / 398⌉ = ⌈1.65⌉ = 2 blocks

  (c) email entry = 35 + 6 + 2 = 43 B → ⌊7976 / 43⌋ = 185 entries/block
      entries   = 61500 (one per RECORD: the file is not ordered on email,
                  so block anchors cannot be used) → ⌈61500 / 185⌉ = ⌈332.43⌉ = 333 blocks
```

(d) No. A clustering index needs the file to be physically ordered on `program`, but it is
already ordered on `pnr`. An index on `program` here can only be a secondary index.

The dense index is 166× bigger than the primary one even though its entries are only about
twice as wide: entries per record vs entries per block is the real difference.

### Q5 — ⚠️ Blocks saved

**Answer:** (a) **4** · (b) 13 and 7

```
  (a) index = 4096 / 16 = 256 blocks
      saved = log2(4096) − log2(256) = 12 − 8 = 4 blocks

  (b) binary search on file  = ⌈log2 8192⌉       = 13
      via the index          = ⌈log2 64⌉ + 1     = 6 + 1 = 7   (data block included)
```

```
  TRAP: 4096 − 256 = 3840 compares two LINEAR scans. Both searches are binary,
        so the saving is a difference of LOGARITHMS. In the graded quiz this is
        log2(1024) − log2(256) = 2, not 767.
```

### Q6 — Multilevel index

**Answer:** (a) fo = 726, 9964 entries, 14 → 1, t = 2, cost 3 (single-level 5) · (b) fo = 185,
61 500 entries, t = 3, cost 4 (single-level 10)

```
  (a) level 1 = ⌈9964 / 726⌉ = 14 blocks
      level 2 = ⌈14 / 726⌉   = 1 block      → top level, t = 2
      t = ⌈log_fo(first-level entries)⌉ = ⌈log_726 9964⌉ = ⌈1.40⌉ = 2
      cost = t + 1 = 3          single-level: ⌈log2 14⌉ + 1 = 4 + 1 = 5

  (b) level 1 = ⌈61500 / 185⌉ = 333
      level 2 = ⌈333 / 185⌉   = 2
      level 3 = ⌈2 / 185⌉     = 1           → t = 3
      t = ⌈log_185 61500⌉ = ⌈2.11⌉ = 3
      cost = 3 + 1 = 4          single-level: ⌈log2 333⌉ + 1 = 9 + 1 = 10
```

For a primary index the first-level entries equal the data blocks b, so t = ⌈log_fo b⌉. The
argument of the log is the number of first-level **entries**. Using the number of first-level
index blocks (14 or 333) gives one level too few.

### Q7 — B+-tree nodes

**Answer:** statements 1, 2, 4 and 6.

- 1: "Node ≈ block: n + 1 pointers, n search keys" (lecture).
- 2: N = 3 slide: "inner nodes: at least 1 key and 2 pointers".
- 3 is false: "leaves: at least 2 keys".
- 4: B+-trees are always balanced, so lookup cost is exactly the height.
- 5 is false: the root is exempt and may hold a single key (2 pointers).
- 6: the lecture rule is x < 10 left, x ≥ 10 right, so 10 sits in leaf [10 12]. Elmasri uses
  the mirror rule (X ≤ Ki goes left); follow the slides on this course.
- 7 is false: the slide says dense or sparse "depends on file — primary — clustered etc.".

### Q8 — B+-tree height and cost

**Answer:** (a) 33 334 · (b) 3 · (c) 3, 4, 2 · (d) 42 · (e) 10

```
  leaves  = ⌈5000000 / 150⌉ = ⌈33333.3⌉ = 33334
  level 2 = ⌈33334 / 200⌉   = 167 inner nodes
  level 1 = ⌈167 / 200⌉     = 1   → root
  h = 3      (= 1 + ⌈log_200 33334⌉ = 1 + ⌈1.97⌉ = 3)

  lookup, tree on disk           = h       = 3
  + data record                  = h + 1   = 4
  root in memory                 = h − 1   = 2
  range of 6000 keys             = 2 inner + ⌈6000/150⌉ leaves = 2 + 40 = 42
  insert worst case              = 3h + 1  = 10   (find leaf h, write 1, split to root 2h)
```

A range query descends once to the first leaf, then walks the sibling chain. It never goes back
up the tree.

### Q9 — Insertion with a split

**Answer:** 15 fits, **18 splits** [10 12 15 18], 30 fits, **33 splits** [21 30 33 45].

```
  insert 15:  [10 12] → [10 12 15]                         (3 keys, fits)
  insert 18:  [10 12 15 18]  overflow (4 > 3)
              → [10 12] | [15 18],   copy 15 up:  [21] → [15 21]
  insert 30:  [21 45] → [21 30 45]                         (fits)
  insert 33:  [21 30 33 45]  overflow
              → [21 30] | [33 45],   copy 33 up:  [15 21] → [15 21 33]   (3 keys, fits)
```

```
  BEFORE (T1)                           AFTER

           [10]                                   [10]
         /      \                          /                \
      [7]        [21]                   [7]             [15 21 33]
     /   \      /    \                 /   \          /    |    |    \
  [3 5] [7 9] [10 12] [21 45]      [3 5] [7 9] [10 12] [15 18] [21 30] [33 45]
```

The leaf split COPIES the separator (15 stays in leaf [15 18]). Had the parent overflowed, the
inner split would MOVE its middle key up instead. Height stays 3.

### Q10 — Deletion

**Answer:** (a) redistribution · (b) leaf merge, then inner merge, root removed; height **2**.

```
  (a) delete 1:  [1 3] → [3]  underflow (needs 2 keys)
      right sibling [5 7 9] has 3 keys > minimum, and 1 + 3 = 4 keys would not fit in one
      node, so BORROW 5:  [3 5] | [7 9],  parent separator 5 → 7

                 [10]
               /      \
            [7]        [21]
           /   \      /    \
       [3 5] [7 9] [10 12] [21 45]          (this is the lecture's T1)

  (b) delete 12: [10 12] → [10]  underflow
      sibling [21 45] has only 2 keys (minimum) → cannot lend → MERGE: [10 21 45]
      parent [21] loses its separator → 0 keys, 1 pointer → underflow
      inner sibling [7] has 1 key (minimum) → MERGE inner nodes, pulling the root key 10 down:
            [7] + 10 + [ ]  →  [7 10]  with children [3 5] [7 9] [10 21 45]
      root now has no key and one child → delete it; [7 10] is the new root

                 [7 10]
               /   |    \
          [3 5]  [7 9]  [10 21 45]              height = 2
```

Both books agree here: Elmasri tries redistribution first, Silberschatz tries coalescing first,
but in (a) the nodes cannot be coalesced (4 keys > 3) and in (b) neither sibling can lend.
Deletions shrink the tree from the root, so all leaves stay at the same depth.

### Q11 — B-tree vs B+-tree

**Answer:** the third statement.

- 1 is reversed: a B+-tree keeps data pointers only in leaves; a B-tree has them in every node.
- 2 is reversed: B+-tree internal nodes have NO data pointers, so they fit more keys and have a
  higher fan-out and fewer levels.
- 4 is false: B-tree values are scattered over all levels, so a range scan must traverse inner
  nodes (lecture "B-trees — limitations").
- 5 is false: both are always balanced.

### Q12 — Hashing

**Answer:** (a) T · (b) F · (c) F · (d) T · (e) F · (f) T · (g) T

- (b): every overflow page on the chain is another block read. Overflow is what makes static
  hashing degrade as the file grows.
- (c): a good hash function scatters neighbouring keys. Hash indexes answer equality only; use a
  B+-tree for ranges.
- (d): lecture: "array with 2^d bucket addresses (not 2^d buckets)". Buckets with d' < d are
  shared by 2^(d − d') entries.
- (e): only a split of a bucket with d' = d doubles the directory; d' < d just splits and
  repoints.
- (f) and (g): linear hashing decouples overflows from splits. 20 mod 8 = 4 moves; 40 mod 8 = 0
  and 8 mod 8 = 0 stay. The bucket that overflowed keeps its overflow page until the pointer
  reaches it.

### Q13 — Extendible hashing, LSB

**Answer:** (a) d = 2, 3 buckets · (b) d = 3, 5 buckets; local depth of 7's bucket = 3,
of 8's bucket = 2; 2 entries point to {6, 14}.

```
  bits used: the d LEAST significant bits

  6 (…0) → bucket 0        [6]
  11 (…1) → bucket 1       [11]
  14 (…0) → bucket 0       [6, 14]          full
  3 (…1) → bucket 1        [11, 3]          full

  8 (…0) → bucket 0 full, d' = 1 = d → DOUBLE, d = 2; split on 2 bits:
           00: [8]  d'=2      10: [6, 14] d'=2     (6 = 00110, 14 = 01110 → …10)
           01, 11 → still the shared bucket [11, 3]  d'=1
           → global depth 2, 3 buckets

  7 (…11) → shared bucket [11, 3] full, d' = 1 < d = 2 → SPLIT, no doubling:
           01: [ ]  d'=2      11: [11, 3] d'=2     (11 = 01011, 3 = 00011 → both …11)
           7 → 11 again full, d' = 2 = d → DOUBLE, d = 3; split on 3 bits:
           011: [11, 3]  d'=3   (01011 → 011, 00011 → 011)
           111: [7]      d'=3   (00111 → 111)
```

```
  global depth 3
  000 ─┐
  100 ─┴──► [8]       d'=2
  001 ─┐
  101 ─┴──► [ ]       d'=2   (empty bucket, created by the first split)
  010 ─┐
  110 ─┴──► [6, 14]   d'=2   → 2^(3−2) = 2 directory entries
  011 ────► [11, 3]   d'=3
  111 ────► [7]       d'=3
  5 buckets
```

One insertion (7) caused two splits: the first split left all keys on the same side, so the
bucket was still full. Keep splitting until the new key fits.

### Q14 — Extendible hashing, MSB

**Answer:** 0100 splits A without doubling (d stays 2) · 1101 doubles the directory (d = 3) ·
0101 splits without doubling (d stays 3) · **6 buckets**.

```
  bits used: the d MOST significant bits

  0100 → prefix 01 → A [0010, 0111] full, d' = 1 < d = 2 → split A, no doubling
         00: [0010]          d'=2
         01: [0111, 0100]    d'=2

  1101 → prefix 11 → C [1100, 1110] full, d' = 2 = d → DOUBLE, d = 3
         110: [1100, 1101]   d'=3
         111: [1110]         d'=3
         every other bucket is now shared by 2 entries (d' = 2)

  0101 → prefix 010 → bucket [0111, 0100] full, d' = 2 < d = 3 → split, no doubling
         010: [0100, 0101]   d'=3
         011: [0111]         d'=3
```

```
  global depth 3
  000 ─┐
  001 ─┴──► [0010]          d'=2
  010 ────► [0100, 0101]    d'=3
  011 ────► [0111]          d'=3
  100 ─┐
  101 ─┴──► [1001]          d'=2
  110 ────► [1100, 1101]    d'=3
  111 ────► [1110]          d'=3
  6 buckets
```

With MSB, doubling duplicates each entry next to itself (00 → 000, 001). With LSB (Q13) the
directory is copied as a whole (00 → 000, 100). Read which bits the question uses before
starting.

### Q15 — Bitmap index

**Answer:** MSc = 10100101, Kista = 10011100 · (a) 10000100 → rows 0, 5 · (b) 01000010 → rows 1, 6

```
  MSc              10100101
  Kista            10011100
  (a) AND          10000100   → rows 0, 5

  BSc              01001010
  PhD              00010000
  BSc OR PhD       01011010
  NOT Kista        01100011
  (b) AND          01000010   → rows 1, 6
```

Bitmaps pay off on low-cardinality columns combined with AND / OR / NOT, because the bit
operations are cheap. On a single condition matching half the rows a scan is just as good.

### Q16 — Query → index

**Answer:** 1 → b (hash), 2 → a (B+-tree), 3 → c (clustering), 4 → d (bitmap)

- Equality on a unique key → hash table: O(1) point lookup (course answer key).
- Range → B+-tree: ordered leaves, walk the chain. A hash index cannot do ranges.
- Equality on a repeating non-key with SELECT * → clustering index: the matching rows sit in
  consecutive blocks, so fetching them is cheap.
- Several low-cardinality conditions on a read-mostly table → bitmap index.

### Q17 — Selection costs

**Answer:** (a) 6000 · (b) 13 · (c) 6 · (d) 1 · (e) 4 · (f) linear scan

```
  b = 120000 / 20 = 6000 blocks

  (a) linear scan                  = b                 = 6000
  (b) binary search on the file    = ⌈log2 6000⌉       = ⌈12.55⌉ = 13
  (c) primary index, on disk       = ⌈log2 30⌉ + 1     = 5 + 1   = 6
  (d) primary index in memory      = 0 + 1 data block  = 1
  (e) secondary B+-tree, h = 3     = 3 + 1             = 4
  (f) 30 % of 120000 = 36000 matching rows; unclustered ⇒ up to one random
      block read PER ROW ≈ 36000 > 6000 for a scan ⇒ scan wins
```

An index is not always cheaper. With low selectivity on an unclustered index, the random
data-block fetches cost more than reading the file once (E&N's OP2 example: 5004 vs 2000).

### Q18 — External sort, b = 3000, M = 7

**Answer:** 429 runs → 72 → 12 → 2 → 1 · **4 merge passes** · **30 000 I/Os**

```
  sort phase: ⌈3000/7⌉ = 429 runs of 7 pages   (last: 3000 − 428·7  = 4)
  each merge is (M − 1) = 6-way
  merge 1:    ⌈429/6⌉  = 72 runs of 42         (last: 3000 − 71·42  = 18)
  merge 2:    ⌈72/6⌉   = 12 runs of 252        (last: 3000 − 11·252 = 228)
  merge 3:    ⌈12/6⌉   = 2 runs of 1512        (last: 3000 − 1512   = 1488)
  merge 4:    ⌈2/6⌉    = 1 run of 3000 pages
  passes = ⌈log6 429⌉ = ⌈3.38⌉ = 4
  cost   = 2 · 3000 · (1 + 4) = 30000
```

```
  TRAP: merging M-way instead of (M − 1)-way. One buffer is always the output page.
```

### Q19 — External sort, b = 12 500, M = 26

**Answer:** (a) 481 runs, 2 passes, 75 000 · (b) 481 → 20 → 1 · (c) M = 113, 50 000

```
  (a) runs   = ⌈12500/26⌉ = 481 runs of 26 (last 20)
      25-way merge:  ⌈481/25⌉ = 20 runs of 650 (last 150),  ⌈20/25⌉ = 1
      passes = ⌈log25 481⌉ = ⌈1.92⌉ = 2
      cost   = 2 · 12500 · (1 + 2) = 75000

  (c) one merge pass needs ⌈b/M⌉ ≤ M − 1
      M = 112: ⌈12500/112⌉ = 112 > 111   ✗
      M = 113: ⌈12500/113⌉ = 111 ≤ 112   ✓
      cost = 2 · 12500 · (1 + 1) = 50000
```

### Q20 — ⚠️ Nested-loop joins

**Answer:** (a) 36 004 800 · (b) 76 800 · (c) **72 300** · (d) 15 300 · (e) S outer

```
  t_R = 4800 · 25 = 120000 tuples
  (a) 4800 + 120000 · 300               = 36004800
  (b) 4800 + ⌈4800/20⌉ · 300 = 4800 + 240 · 300   = 76800
  (c)  300 + ⌈300/20⌉ · 4800 =  300 +  15 · 4800  = 72300
  (d) 3 · (4800 + 300)                  = 15300
```

```
  TRAP: 4800 + 4800 · 300 = 1444800 rereads S once per R BLOCK. With M buffers,
        M − 2 = 20 outer blocks are loaded at a time (1 page for the inner, 1 for
        the output), so S is scanned only ⌈4800/20⌉ = 240 times.
```

(e) The smaller relation (S) outside: the inner relation is rescanned once per chunk of M − 2
outer pages, so fewer outer chunks means fewer rescans. The partition hash join still beats
both by a factor of about 5.

### Q21 — Which join?

**Answer:** Case 1 → block nested-loop with S outer (1050). Case 2 → partition hash join (3150).

```
  Case 1, M = 60 (M − 2 = 58 ≥ 50 ⇒ all of S fits in memory)
    BNL, S outer  = 50 + ⌈50/58⌉ · 1000   = 50 + 1 · 1000  = 1050  = B_R + B_S
    BNL, R outer  = 1000 + ⌈1000/58⌉ · 50 = 1000 + 18 · 50 = 1900
    hash          = 3 · (1000 + 50)                         = 3150
    sort-merge    = sort(R) + sort(S) + (B_R + B_S)
                    sort(R): ⌈1000/60⌉ = 17 runs → 1 pass: 2·1000·2 = 4000
                    sort(S): ⌈50/60⌉ = 1 run, 0 passes:    2·50·1   = 100
                    total = 4000 + 100 + 1050               = 5150

  Case 2, M = 12 (M − 2 = 10)
    BNL, S outer  = 50 + ⌈50/10⌉ · 1000 = 50 + 5 · 1000     = 5050
    hash          = 3 · 1050                                = 3150
    sort-merge    = sort(R): 84 → 8 → 1, 2 passes: 2·1000·3 = 6000
                    sort(S): 5 → 1, 1 pass:        2·50·2   = 200
                    total = 6000 + 200 + 1050               = 7250
    index NL      = t_S = 50 · 40 = 2000;  50 + 2000 · (3 + 1)   = 8050
```

When the smaller table fits in memory, nested-loop reads each table once (B_R + B_S) and nothing
beats it. Without that, partition hash join at 3(B_R + B_S) wins. Index nested-loop pays one
index probe per outer tuple, which only helps when the outer side has few tuples.

### Q22 — Join per situation

**Answer:** 1 → a, 2 → b, 3 → c, 4 → d, 5 → a

- Tiny or already in memory → (block) nested-loop, the standard in-memory join.
- Few outer tuples and an index on the inner join attribute → index nested-loop.
- Non-uniform / duplicated data → sort-merge (lecture "Best 2-way join strategy").
- Otherwise → partition hash join.
- Non-equi joins cannot use hashing (equal values must land in the same bucket), and merge
  does not apply directly, so block nested-loop is the fallback.

### Q23 — Query tree

**Answer:** **C**

- A is the canonical tree: × of all relations, then one σ. It is the starting point and is never
  executed.
- B pushes the selections down but joins Student × σ(Course) first. Student and Course share no
  join attribute, so this is a Cartesian product: 10 000 × (Course rows with 15 credits).
- D pushes the join condition S.sid = E.sid down to the Student leaf, where E.sid does not
  exist. That is not an equivalent tree. Only single-table conditions go to a leaf; a join
  condition goes just above the point where its two tables meet. D also has no Enrolled at all.
- C: σ credits=15 and σ grade='A' at the leaves, Course (the most restrictive, smallest side)
  joined with Enrolled first through E.cid = C.cid, then Student via E.sid = S.sid. Every × + σ
  became a ⋈, and each π keeps only the attributes needed later.

### Q24 — Equivalence rules and the optimiser

**Answer:** statements 1, 3, 5, 7 and 9.

- 1: cascade of σ.
- 2 is false: S.y is not an attribute of R. Correct: σ R.x=5 (R) × σ S.y=7 (S).
- 3: × followed by a join condition is a join (rule 12, E&N).
- 4 is false: π a removes b, so σ b>3 can no longer be evaluated. σ and π commute only when the
  condition uses projected attributes.
- 5: joins are associative (and commutative); this is what join reordering relies on.
- 6 is false: difference is not commutative.
- 7: rewriting = heuristics (lecture "Query re-writing"); cost model = catalog statistics.
- 8 is false: finding the optimal plan is NP-complete. The optimiser approximates a good-enough
  plan (dynamic programming, genetic search in PostgreSQL).
- 9: plan display (E&N 19.7.1, SKS Note 16.1).
- 10 is false: σ and π are non-blocking and pipelined. Joins, UNION, INTERSECT and DISTINCT are
  the blocking ones (lecture "Blocking operators").

### Q25 — Selectivity estimation

**Answer:** (a) 10 000 · (b) 10 000 · (c) 2 000 · (d) 1 · (e) 50 000 · (f) order_id = 777

```
  (a) equality on non-key:  r / NDV = 50000 / 5                     = 10000
  (b) range, uniform:       r · (max − v)/(max − min)
                            = 50000 · (1000 − 800)/(1000 − 0) = 50000 · 0.2  = 10000
  (c) independent AND:      50000 · (1/5) · 0.2                     = 2000
  (d) equality on key:      sl = 1/r                                = 1
  (e) FK → PK, NOT NULL:    js = 1/|Customer| = 1/2000
                            50000 · 2000 / 2000                     = 50000  (= |Orders|)
  (f) evaluate the most selective condition first: order_id = 777 returns 1 row,
      status = 'open' returns ~10000. Check status on that one row in memory.
```

The catalog keeps cardinalities, blocks, distinct values, min / max and histograms for exactly
these estimates. Histograms matter when values are skewed and the uniform assumption fails.

</details>

---

## Rules this quiz exercises

```
   1. Index entry = key + pointer ("anchor"), stored on slotted pages: + slot per entry.
   2. Records per page and entries per page: FLOOR. Number of blocks: CEIL.
   3. Primary index = ONE entry per DATA BLOCK (sparse). Secondary key index = one per RECORD.
   4. One primary OR one clustering index per file; any number of secondary indexes.
   5. Binary search costs ⌈log2 b⌉. Savings = log2(file) − log2(index), not a subtraction of blocks.
   6. Multilevel: t = ⌈log_fo(first-level entries)⌉, cost = t + 1.
   7. B+-tree lookup = h (+1 for the record); range = descend once, then walk the leaf chain.
   8. Leaf split COPIES the separator up; inner split MOVES it up. Deletes borrow or merge.
   9. Extendible hashing: split when full; DOUBLE only if local depth = global depth.
      Always check whether the question uses LSB or MSB.
  10. Hash → equality on a key; B+-tree → ranges; clustering → equality on a repeating non-key.
  11. External sort: ⌈b/M⌉ runs, (M − 1)-way merges, cost 2b · (1 + passes).
  12. Block nested-loop = b_outer + ⌈b_outer/(M − 2)⌉ · b_inner. Smaller relation outside.
  13. Partition hash join = 3(b_R + b_S). If one table fits in memory: b_R + b_S.
  14. Push σ and π down, most restrictive join first, never create a × without a join condition.
  15. Selectivity: key = 1/r, non-key = 1/NDV, range = (max − v)/(max − min); AND multiplies.
```
