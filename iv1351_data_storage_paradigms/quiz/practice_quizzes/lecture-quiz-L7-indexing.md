# Lecture Quiz L7 — Database Indices

**20 questions · 16.5 points.** Built slide by slide from lecture 7 (`7. Indexing.pdf`, 95 slides).
Every question cites the slides it tests. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Conventions used throughout, all taken from the slides:
- Block sizes are given in **bytes** as on slides 10–29 (1 block = 4,096 bytes). When the slide
  writes "28 blocks × 4 KB", 4 KB means one such block.
- Extendible hashing uses the **most significant bits** of the hash value (slides 38–51). Bucket
  capacity is **3** entries.
- Linear hashing uses **M = 4**, bucket capacity **3**, hash₁(k) = k % 4 and hash₂(k) = k % 8
  (slides 52–63).
- The B-tree has **order d = 1**: at least 1 and at most 2 keys per node (slides 65–78).
- The B+-tree has **N = 3**: at most 3 keys per node. Inner nodes have at least 1 key and 2 pointers.
  Leaves have at least 2 keys. Inner nodes branch `x < k` left and `x ≥ k` right (slides 81–92).

---

## Reference data

### Figure E — extendible hashing, the state at the end of the slide animation (slide 51)

```
  Global directory  d = 3            Local buckets (capacity 3)
     000 ─┐
     001 ─┴──────────────────► X0  d'=2  [ 00101 | 00111 |       ]
     010 ─┐
     011 ─┴──────────────────► X1  d'=2  [ 01001 | 01101 |       ]
     100 ─┐
     101 ─┴──────────────────► X2  d'=2  [ 10001 | 10010 |       ]
     110 ────────────────────► X3  d'=3  [ 11010 | 11011 |       ]
     111 ────────────────────► X4  d'=3  [ 11101 | 11111 |       ]
```

### Figure L — linear hashing, the state at the end of the slide animation (slides 60–63)

```
  Slot array (M = 4)          Buckets (capacity 3)
        0 ──────────────────► [ 40 |    |    ]
  ►     1 ──────────────────► [ 21 |  5 |    ]       ► = split pointer (now at slot 1)
        2 ──────────────────► [  6 | 18 |    ]
        3 ──────────────────► [  7 | 39 | 47 ] ──► overflow page [ 51 |    |    ]
        4 ──────────────────► [ 20 |    |    ]
  hash₁(k) = k % 4      hash₂(k) = k % 8
```

### Figure B — the B-tree of slide 66 (order d = 1)

```
                 [ 5 | 9 ]
             /       |       \
          x<5     5<x<9      x>9
          /          |          \
       [ 3 ]     [ 6 | 8 ]     [ 11 ]
```

### Figure P — the B+-tree at the end of the slide animation (slide 92, N = 3)

```
                          [ 10 ]
                x<10 /            \ x≥10
             [ 5 | 7 ]              [ 21 ]
            /    |    \             /    \
     [3 4] ⇄ [5 6] ⇄ [7 9]  ⇄  [10 12] ⇄ [21 45]        ⇄ = sibling pointers
```

---

## Q1. The architecture recap. (0.5 pts) · slides 3–5

Mark all statements that match slides 3–5.

```
[ ] 1. On "DBMS Architecture" the stack from top to bottom is Applications, SQL, Relational
       Model, RDBMS, Actual Data: Memory, Files, Disks etc.
[ ] 2. On "Storage 101", main memory (DRAM) is drawn at about 100 ns and a hard disk drive at
       about 10M ns, so one HDD access costs about 100,000 DRAM accesses.
[ ] 3. On "Storage 101", the SSD is on the volatile side of the line.
[ ] 4. "Database Storage Architecture" says "Query Execution Time ≈ IO Time".
[ ] 5. "Database Storage Architecture" says the DBMS aims to minimise CPU instructions,
       because IO is cheap once pages are in the buffer.
[ ] 6. The DBMS boxes on slide 5 are Query Execution Engine, Buffer Manager and Disk Manager,
       and they exchange Pages/Blocks with storage through Reads/Writes.
```

---

## Q2. "Database Search" and "Ordered Files". (0.5 pts) · slides 6–7

A table is stored in **20,000** blocks. Answer in block reads.

```
(a) Fallback solution on an unordered file, worst case:                 ____
(b) The same, on average (the slide-28 "scan, on average" rule):         ____
(c) Binary search if the file is sorted on the search field (⌈log2 B⌉):  ____
```

(d) Slide 7 ends with two questions. Match each question to the part of the lecture that answers it.

```
  1. "How about other search fields?"                    a. a primary index that fits in memory
  2. "How about not loading logB blocks from disk?"      b. secondary indices
                                                         c. RAID striping
  1 → ____   2 → ____
```

---

## Q3. "Database Index 101". (0.5 pts) · slide 8

Slide 8 defines an index as "an organised data structure of <Key, Pointer> pairs" and draws three
variants. Match each pointer kind to what it refers to.

```
  1. K → BlockID                 a. the tuple itself, stored in the index ("if it's few attributes")
  2. K → BlockID+RecordID        b. the "anchoring" block (a page)
  3. K → Record                  c. one record inside a block
  1 → ____   2 → ____   3 → ____
```

---

## Q4. Primary index: true or false. (0.5 pts) · slide 9

```
  a. A primary index is built on a file ordered on a primary key (unique).          T / F
  b. A primary index is dense: it has one entry per record.                          T / F
  c. A table can have one primary index per candidate key.                           T / F
  d. Each entry points to an "anchor record", the first record of a block.           T / F
  e. The slide calls it the "default index for primary key attributes of a table".  T / F
```

---

## Q5. Redo the slide's Book example with new numbers. (1.5 pts) · slides 10–29

The slides' book table has 300,000 books of 100 bytes in 4,096-byte blocks, with a 9 B anchor key
and a 6 B anchor. Your table is bigger:

```
  480,000 books · 1 record = 120 bytes · 1 block = 4,096 bytes · a record must fit whole in a block
  primary index on title: anchor key = 12 B, anchor (block pointer) = 6 B
```

```
(a) Records per block ____ and blocks for all books ____
(b) Block reads to find one book by title in an unordered file, on average (slide 28): ____
(c) Block reads if the file is sorted by title (binary search): ____
(d) Index entries per block ____, index blocks ____, index size ____ KB (slide-28 style "× 4 KB")
(e) Block reads for one search with the index (including the anchor block):
      index on disk ____      index in memory ____
(f) Redo the slide-28 bar chart: "× fewer" than the average scan, rounded to whole numbers:
      ordered file ____×     primary index on disk ____×     primary index in memory ____×
```

---

## Q6. "Is it always worth it?" (0.5 pts) · slide 30

Mark all statements that slide 30 makes.

```
[ ] 1. A primary index is always worth it when it fits completely in memory: only one block IO is
       needed, to fetch the anchor block.
[ ] 2. You can only have a single primary index.
[ ] 3. If the record size is very small (e.g. a single field) there is not much to gain.
[ ] 4. Indices are free: they consume no extra CPU or IO.
[ ] 5. Insertions can overflow index pages, so more pages have to be linked or traced.
[ ] 6. Deletions force an immediate rebuild of the primary index.
```

---

## Q7. Secondary indices: clustered, dense, and one level of indirection. (1 pt) · slides 31–33

A `Publication` table holds **60,000** records, **30** records per block (2,000 blocks). Index
entries are **16 B**. Blocks are 4,096 bytes.

(a) The file is physically ordered by the non-key field `year`, which has **25** distinct values.
The blocks are "arranged by distinct value" as on slide 31: each new year starts a new block.
How many entries does a clustered (sparse) index on `year` have? ____

(b) Now add a secondary index on the unique field `isbn` (the file stays ordered by `year`).
Entries ____, entries per index block ____, index blocks ____.

(c) A secondary index on the non-key field `publisher` (**400** distinct values) uses slide 32's
"one level of indirection". Index level 1 holds ____ entries. Index level 2 holds ____ record
pointers in total.

(d) Why can the `publisher` index not be sparse/clustered? Answer with the slide-32 sentence.
____________________________________________

---

## Q8. Fill in the "Index Types" table. (1 pt) · slide 33

Slide 33 shows Tables 17.1 and 17.2 of the main textbook. Fill in the 12 blanks.

```
  Table 17.1                    Index field used for          Index field NOT used for
                                physical ordering of file     physical ordering of file
  Indexing field is key         (1) ____________              (2) ____________
  Indexing field is nonkey      (3) ____________              (4) ____________

  Table 17.2   Type             # (first-level) entries        Dense / nondense    Block anchoring
               Primary          (5) ____________________        (6) ________        Yes
               Clustering       (7) ____________________        Nondense            (8) ______
               Secondary (key)  number of records in data file  (9) ________        (10) ______
               Secondary (nonkey) (11) _________________        (12) ____________   No
```

---

## Q9. "Index — Insights". (0.5 pts) · slide 34

(a) Slide 34's example is `CREATE INDEX cast_info_movie ON cast_info (movie_id)`. Write the same
kind of statement for an index named `movie_info_movie` on the `movie_id` column of the IMDB table
`movie_info`.

```
____________________________________________
```

(b) Mark all statements that slide 34 makes.

```
[ ] 1. Secondary indices are very important in query optimisation, e.g. joins using foreign keys.
[ ] 2. The most common index data structure used is the hash table.
[ ] 3. Multiple secondary indices can be created on demand. Each index defines a logical ordering.
[ ] 4. Query statistics help define indices during physical database tuning.
```

---

## Q10. "Index Data Structures": hash table or B-tree? (0.5 pts) · slide 35

Write **H** (hash tables) or **B** (B-trees) after each property, as slide 35 assigns them.

```
  a. Space: O(n)                                              ____
  b. Access: average O(1), worst O(n)                         ____
  c. Access: O(log n)                                         ____
  d. Always balanced (e.g. B+ Tree)                           ____
  e. Better suited for few/no updates (inserts, deletes)      ____
  f. Well-suited for any dynamic updates                      ____
  g. Best data structure for point queries                    ____
  h. Good performance for point and range queries             ____
```

---

## Q11. Hash tables and their challenges. (0.5 pts) · slides 36–37

Mark all statements that match slides 36–37.

```
[ ] 1. A hash function maps ℤ → [0, …, M], is deterministic, and is fast and uniform in [0, M].
[ ] 2. The slide lists crc64, murmur and xxhash as example hash functions.
[ ] 3. In the slide's picture the associative "slot" array holds block anchors such as "13 | 3234".
[ ] 4. Hash functions are injective, so two keys never map to the same slot.
[ ] 5. Changing the number of slots/buckets dynamically has to be done efficiently.
[ ] 6. The two dynamic hashing strategies covered are extendible hashing and linear hashing.
```

---

## Q12. The extendible hashing definitions. (0.5 pts) · slide 38

(a) Fill in from slide 38.

```
  Global directory: array with ____ bucket addresses (not ____ buckets); d = global depth.
  Local buckets: can store B index entries each; d' = local depth, with d' ____ d.
  d' < d means: more than ____ directory address maps to the same local bucket, and we can split
                this bucket if it overflows.
  d' = d means: we have to ____ the size of the global directory if that bucket overflows again.
```

(b) A bucket with local depth d' sits under a directory of global depth d. How many directory
entries point to it? Give the formula ____ and the value for slide 38's d' = 1 bucket (d = 2): ____

(c) Slide 38's text says the split sets "d' = d+1". On slides 41–45 the d' = 1 bucket under d = 2
is split. What is its new local depth on slide 45? ____ Which formula does the animation follow?
`( ) d' = d + 1   ( ) d' = d' + 1`

---

## Q13. Continue the extendible hashing animation. (1.5 pts) · slides 39–51

Start from **Figure E**. Use the **3 most significant bits** of the hash, as the slides do. Bucket
capacity is 3. Apply the steps in order.

```
(a) GET with hash 10110. Directory entry ____ → bucket ____ . Found? ____
    Directory lookups ____ , bucket reads ____
(b) INSERT D, hash(D) = 01110.   What happens? ________________
(c) INSERT E, hash(E) = 01011.   What happens? ________________  New d = ____
(d) INSERT F, hash(F) = 11000.   What happens? ________________
(e) INSERT G, hash(G) = 11001.   What happens? ________________  New d = ____
(f) Final state: global depth ____ , directory entries ____ , buckets ____ .
    How many directory entries point to the bucket holding 00101? ____
```

Draw the final directory and buckets (entry → bucket contents, d').

---

## Q14. Continue the linear hashing animation. (1.5 pts) · slides 52–63

Start from **Figure L**. The split pointer is at slot 1. Bucket capacity is 3. Follow the slides'
rules: an overflow anywhere adds an overflow page and triggers one split, at the split pointer.

(a) State the lookup rule the slides use once some slots have been split (slides 61–63).
____________________________________________

```
(b) INSERT 9.   Slot ____ . Overflow? ____ . Split? ____
(c) INSERT 17.  Slot ____ . Overflow? ____ . Which slot is split? ____ . New slot number ____ .
    After the split:  slot 1 = [ ____ ]   new slot = [ ____ ]   split pointer → ____
    Does slot 3 still have its overflow page? ____
(d) GET after (c):    GET 5 → slot ____     GET 40 → slot ____
                      GET 47 → slot ____    GET 33 → slot ____ (found? ____ )
(e) Slide 52 writes the per-level hash as hash_l(k) = k % (l · M). With M = 4, hash₂(k) = ____
```

---

## Q15. Why not hash tables for table indexes? (0.5 pts) · slide 64

Mark all statements that slide 64 makes.

```
[ ] 1. Hash tables are the fastest data structures for key lookups.
[ ] 2. They can optionally be used to create a table index, but this is NOT a good practice.
[ ] 3. Table indexes need order-preserving indices.
[ ] 4. Table indexes need indices that can be reused beyond single predicate / point queries.
[ ] 5. Table indexes need indices that are balanced in performance and size (no massive
       reconstructions).
[ ] 6. Hash tables are never used inside a DBMS.
```

---

## Q16. "B-Trees Highlights". (0.5 pts) · slide 65

(a) Mark all statements that slide 65 makes.

```
[ ] 1. B-Trees, B+ Trees and B* Trees are a self-balancing family of "m-way" search trees.
[ ] 2. B-Trees keep data always sorted.
[ ] 3. Search, additions and deletions cost O(N).
[ ] 4. Nodes map to file blocks.
```

(b) The slide's tree has order d = 1: "at least d (1) keys per node (50%)" and "at most 2d (2)
keys". For a B-tree of order **d = 3**, a non-root node holds at least ____ and at most ____ keys,
and has at most ____ children.

---

## Q17. Predict the next frames of the B-tree animation. (1.5 pts) · slides 66–78

Start from **Figure B** (order d = 1, at most 2 keys per node). The slides used GET 8, the range
7 ≤ x ≤ 15, INSERT 4 and INSERT 7. Yours are new.

(a) Range query **4 ≤ x ≤ 10** on Figure B. Give the result in the order the B-tree produces it,
and the keys that come from the root rather than from a leaf.

```
  result ____________      keys taken from the root ____ ____
```

(b) Starting again from Figure B, INSERT **12**. Draw the tree.

(c) Then INSERT **10**. Follow the slide-75 to slide-78 frames: "line up its keys with the new
one, in order", "split around the middle key: it moves up to the parent", "the parent is full too:
it overflows as well". Draw the final tree. Height before ____ , after ____ .

---

## Q18. B-tree limitations and B+-tree differences. (0.5 pts) · slides 79–80

Mark all statements that slides 79–80 make.

```
[ ] 1. In a B-tree, values are scattered in the tree (not all in leaves).
[ ] 2. In a B-tree, a sequential/range scan has to traverse nodes.
[ ] 3. B+ trees have the same balance invariants as B-trees.
[ ] 4. In a B+ tree a node ≈ a block with n+1 pointers and n search keys.
[ ] 5. In a B+ tree values are stored in inner nodes as well as leaves.
[ ] 6. In a B+ tree the leaves are linked (sibling pointers).
```

---

## Q19. Predict the next frames of the B+-tree animation. (1.5 pts) · slides 81–92

Start from **Figure P** (N = 3). The slides split a leaf of 4 keys as "the first half stays, the
second half goes to a new leaf", and copy the new leaf's first key into the parent.

(a) Range query **6 ≤ x ≤ 11** on Figure P. Leaf where the descent ends ____ . Result ____ .
Leaves read ____ . Total nodes read (inner + leaves) ____ .

(b) Insert **11, 15, 8, 1, 2** in that order. For each key write "fits" or the split it causes
(new leaves and the key copied up).

```
  11 → ________________
  15 → ________________
   8 → ________________
   1 → ________________
   2 → ________________
```

(c) Draw the final tree. Is any inner node now full (N keys)? ____ What does slide 92 say happens
when a full parent receives one more key? ____________________

---

## Q20. B+-tree insert costs. (1 pt) · slide 93

(a) Complete slide 93 ("based on h (tree height)"):

```
  1. find leaf:                         ____
  2. write block:                       ____
  3. overflow to root (worst case):     ____
  Total:                                ____
```

(b) A B+-tree has height **h = 4**. Worst-case insert cost ____ . Cost of an insert that needs no
split (steps 1 and 2 only) ____ .

(c) In Q19(b) the tree has h = 3. Which of the five inserts cost exactly steps 1 + 2 = h + 1 = 4
block accesses? ____________

---

## Answer sheet

```
  Q1  ________
  Q2  (a) ____  (b) ____  (c) ____  (d) 1__ 2__
  Q3  1__ 2__ 3__
  Q4  a__ b__ c__ d__ e__
  Q5  (a) ____ ____  (b) ____  (c) ____  (d) ____ ____ ____  (e) ____ ____  (f) ____ ____ ____
  Q6  ________
  Q7  (a) ____  (b) ____ ____ ____  (c) ____ ____  (d) ________
  Q8  1__ 2__ 3__ 4__ 5__ 6__ 7__ 8__ 9__ 10__ 11__ 12__
  Q9  (a) ________________  (b) ________
  Q10 a__ b__ c__ d__ e__ f__ g__ h__
  Q11 ________
  Q12 (a) ____ ____ ____ ____ ____  (b) ____ ____  (c) ____ ( )
  Q13 (a) ____ ____ ____ ____ ____  (b)–(e) ________  (f) ____ ____ ____ ____
  Q14 (a) ________  (b) ____ ____ ____  (c) ____ ____ ____ ____ ____ ____ ____ ____
      (d) ____ ____ ____ ____ ____  (e) ____
  Q15 ________
  Q16 (a) ________  (b) ____ ____ ____
  Q17 (a) ________ ____ ____  (b) drawing  (c) drawing ____ ____
  Q18 ________
  Q19 (a) ____ ____ ____ ____  (b) 5 lines  (c) drawing ____ ________
  Q20 (a) ____ ____ ____ ____  (b) ____ ____  (c) ________
```

---

## Slide coverage

| slides | slide topic | question(s) |
|---|---|---|
| 1–2 | title, "Let's talk about systems… again" course map | (skipped: title / agenda) |
| 3 | DBMS architecture stack | Q1 |
| 4 | Storage 101: price, latency, volatile vs non-volatile | Q1 |
| 5 | database storage architecture, "Query Execution Time ≈ IO Time" | Q1 |
| 6 | database search: fallback full scan, O(B) | Q2 |
| 7 | ordered files, binary search O(logB), the two open questions | Q2 |
| 8 | Database Index 101: <Key, Pointer>, three pointer kinds | Q3 |
| 9 | primary index: sparse, one per table, anchor records | Q4 |
| 10–13 | Example: how many blocks for 300,000 books (40 records/block, 7,500 blocks) | Q5 |
| 14–19 | Example: find one book by title, unordered vs sorted (⌈log2 7,500⌉ = 13) | Q5 |
| 20–24 | Example: primary index size (273 entries/block, 28 index blocks) | Q5 |
| 25–29 | Example: search with the index (⌈log2 28⌉ + 1 = 6 on disk, 1 in memory), bar chart | Q5 |
| 30 | primary index: is it always worth it? | Q6 |
| 31 | secondary index: clustered (sparse) vs non-clustered (dense) | Q7 |
| 32 | secondary index with one level of indirection | Q7 |
| 33 | Index Types: Tables 17.1 and 17.2 | Q7, Q8 |
| 34 | Index — Insights, CREATE INDEX | Q9 |
| 35 | Index Data Structures: hash tables vs B-trees | Q10 |
| 36 | hash tables: hash function, slot array, block anchors | Q11 |
| 37 | hash table challenges, dynamic hashing | Q11 |
| 38 | extendible hashing: global/local depth rules | Q12 |
| 39–45 | extendible hashing animation: GET A, INSERT B (bucket split, no doubling) | Q12, Q13 |
| 46–51 | extendible hashing animation: INSERT C (directory doubling, then split) | Q13 |
| 52 | linear hashing: split pointer, multiple hash functions, hash_l(k) = k % (l·M) | Q14 |
| 53–56 | linear hashing animation: GET 21, INSERT 51 → overflow page | Q14 |
| 57–60 | linear hashing animation: split at the pointer, new slot 4, hash₂ | Q14 |
| 61–63 | linear hashing animation: GET 20 with two hashes | Q14 |
| 64 | hash tables are not a good practice for table indexes | Q15 |
| 65 | B-trees highlights, order d = 1 | Q16 |
| 66–71 | B-tree animation: GET 8, range 7 ≤ x ≤ 15 (climb back to the root) | Q17 |
| 72–73 | B-tree animation: INSERT 4 | Q17 |
| 74–78 | B-tree animation: INSERT 7, leaf and root overflow, new root | Q17 |
| 79 | B-tree limitations | Q18 |
| 80 | B+ trees: differences to B-trees | Q18 |
| 81 | B+ tree with N = 3, minimum occupancy, dense or sparse | Q19 |
| 82–87 | B+ animation: GET 10, range 8 ≤ x ≤ 21 along the leaves | Q19 |
| 88 | B+ animation: INSERT 6, one leaf written | Q19, Q20 |
| 89–92 | B+ animation: INSERT 4, leaf split, key copied up | Q19 |
| 93 | B+ tree insert costs, 3h + 1 | Q20 |
| 94–95 | summary, readings | (skipped: "we covered" / readings) |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — The architecture recap · slides 3–5

**Answer:** statements 1, 2, 4 and 6.

- 1 is true: slide 3 stacks Applications, SQL, Relational Model, RDBMS, "Actual Data: Memory,
  Files, Disks etc.".
- 2 is true: DRAM "-100ns", HDD "-10M ns". 10,000,000 / 100 = 100,000.
- 3 is false: the volatile group ("All data is lost") is registers, cache and DRAM. The SSD is the
  first non-volatile medium ("Data remains in media").
- 4 is true, word for word.
- 5 is false: the slide says "DBMS aims to minimise IO". That is the motivation for this whole
  lecture: an index exists to read fewer blocks.
- 6 is true: the DBMS column lists Query Execution Engine, Buffer Manager and Disk Manager, with
  "Pages/Blocks" and "Reads/Writes" arrows to storage.

### Q2 — Database search and ordered files · slides 6–7

**Answer:** (a) **20,000** · (b) **10,000** · (c) **15** · (d) 1 → b, 2 → a

Working:
```
  (a) fallback: load all pages sequentially        → B = 20,000         O(B)
  (b) on average the record is found halfway       → 20,000 / 2 = 10,000
  (c) ⌈log2 20,000⌉ = ⌈14.29⌉ = 15                 O(logB)
```
(b) follows slide 28, which shows "unordered file, scan, on average: 3,750" for 7,500 blocks.
(d) "Other search fields" is answered by secondary indices (slides 31–34): the file can be sorted on
only one field. "Not loading logB blocks" is answered by the primary index: when it fits in memory,
only the anchor block comes from disk (slides 27–30). RAID is lecture 5, not an answer here.

### Q3 — Database Index 101 · slide 8

**Answer:** 1 → b · 2 → c · 3 → a

The slide says the pointer is "a reference to 'anchoring' block/record or tuple itself (if it's few
attributes)". BlockID points to a page. BlockID+RecordID points to one record within the page. K →
Record stores the tuple in the index itself.

### Q4 — Primary index · slide 9

**Answer:** a T · b F · c F · d T · e T

- a: "Given an ordered file on a primary key (unique)."
- b: false. The slide says "Sparse Index - entry per block (not per record/value)".
- c: false. "Can be only one Primary Index": the file can be physically ordered only one way.
- d: the figure labels the per-page first titles ("Above the Veil", "La Loi", "Leviathan", …) as
  "anchor records".
- e: word for word.

### Q5 — The Book example, new numbers · slides 10–29

**Answer:** (a) **34**, **14,118** · (b) **7,059** · (c) **14** · (d) **227**, **63**, **252 KB** ·
(e) **7** on disk, **1** in memory · (f) **504×**, **1,008×**, **7,059×**

Working, the way slides 13, 19, 24 and 29 lay it out:
```
  (a) ⌊4,096 / 120⌋ = 34 records/block           (a record must fit whole: round down)
      480,000 / 34 = 14,117.6 → 14,118 blocks     (the last block is partly full: round up)
  (b) 14,118 / 2 = 7,059
  (c) ⌈log2 14,118⌉ = ⌈13.79⌉ = 14
  (d) entry = 12 + 6 = 18 B
      ⌊4,096 / 18⌋ = 227 entries per block
      one entry per data block (sparse): ⌈14,118 / 227⌉ = ⌈62.19⌉ = 63 index blocks
      63 × 4 KB = 252 KB                          (slide 28: "28 blocks × 4 KB = 112 KB")
  (e) on disk:   ⌈log2 63⌉ + 1 = 6 + 1 = 7        (binary search on the index + the anchor block)
      in memory: 1                                ("only the data block comes from disk")
  (f) 7,059 / 14 = 504.2 → 504     7,059 / 7 = 1,008.4 → 1,008     7,059 / 1 = 7,059
```
Slide check, same steps: ⌊4,096/100⌋ = 40, 300,000/40 = 7,500, ⌈log2 7,500⌉ = 13, ⌊4,096/15⌋ = 273,
⌈7,500/273⌉ = 28, ⌈log2 28⌉ + 1 = 6, and 3,750/13 ≈ 288, 3,750/6 = 625 as on slide 28.

The slide uses a 4,096-byte block and computes with bytes. The graded quizzes give page sizes as
"KB" and use decimal KB (16 KB = 16,000 B). Always use the unit the question gives. The "+ 1" in (e)
is the data block the index entry points to. The slide writes this as "(including anchor block)".

### Q6 — Is it always worth it? · slide 30

**Answer:** statements 1, 2, 3 and 5.

- 1: "It is always worth it when it can fit completely in memory (only one block IO needed to
  fetched anchor block)".
- 2 and 3: word for word.
- 4 is false. The slide says the opposite: "Indices consume additional CPU and IO resources (index
  size)".
- 5: "Insertions can overflow index pages (more pages have to be linked/traced)".
- 6 is false. The slide says "Deletions have to be reflected in the primary index (deletion
  markers)". That means marking entries, not a rebuild.

### Q7 — Secondary indices · slides 31–33

**Answer:** (a) **25** · (b) **60,000**, **256**, **235** · (c) **400**, **60,000** · (d) "Most often
physical blocks are ordered by primary index. A sparse/clustered index is not possible." (here the
blocks are ordered by another field, `year`)

Working:
```
  (a) clustered index: one reference per distinct value          → 25 entries
      (slide 31: "# references = # blocks = # distinct values";
       Table 17.2: clustering = "number of distinct index field values")
  (b) secondary on a key: dense, one entry per record            → 60,000 entries
      ⌊4,096 / 16⌋ = 256 entries per block;  ⌈60,000 / 256⌉ = ⌈234.4⌉ = 235 blocks
  (c) level 1: one entry per distinct publisher                  → 400
      level 2: one pointer per record with that publisher        → 60,000 in total
```
Slide 31 calls the variants "clustered (sparse)" and "non-clustered (dense)". Clustered needs "physical
ordering of the file (e.g., on non-key field)". `isbn` and `publisher` do not order the file, so their
indexes need an entry for every record. For a non-unique field, slide 32 adds "one level of
indirection": level 1 holds the distinct values, and level 2 holds the lists of record pointers.
Compare: the dense `isbn` index (235 blocks) is about 117 times larger than the 2-block level 1 of
`publisher`, because its entries are per record.

### Q8 — Index Types · slide 33

**Answer:**
```
  1 Primary index           2 Secondary index (Key)
  3 Clustering index        4 Secondary index (NonKey)
  5 Number of blocks in data file                   6 Nondense
  7 Number of distinct index field values           8 Yes/no
  9 Dense                   10 No
  11 Number of records or number of distinct index field values
  12 Dense or Nondense
```
The two tables line up with slides 9 and 31–32. Primary and clustering indexes use the physical order,
so they can be sparse. Secondary indexes do not, so a key secondary index is dense. A non-key one is
dense (one entry per record) or nondense (one entry per distinct value plus indirection, the slide-32
picture). Clustering anchoring is "Yes/no" in the table because of footnote a: it is yes only if each
distinct value starts a new block, which is the slide-31 assumption used in Q7(a).

### Q9 — Index insights · slide 34

**Answer:** (a) `CREATE INDEX movie_info_movie ON movie_info (movie_id);` · (b) statements 1, 3 and 4.

- 1: "Secondary Indices are very important in query optimisation … e.g. joins using foreign key
  constraints".
- 2 is false: "Most common index data structure used : B+ Trees".
- 3: "Multiple secondary indices can be created on-demand. Each index defines a logical ordering."
- 4: "Query statistics help defining indices during physical database tuning".

`movie_info.movie_id` is a foreign key to `title`, so this index helps the joins the slide mentions.
The physical order of `movie_info` does not change. The index adds a second, logical ordering.

### Q10 — Hash table or B-tree · slide 35

**Answer:** a H · b H · c B · d B · e H · f B · g H · h B

This is slide 35 word for word. The two lines to remember are "Best data structure for point queries
(select ..where field="foo")" for hash tables and "Good performance for: point and range queries
(select ..where field>10)" for B-trees. A hash scatters neighbouring keys, so it cannot answer
`field > 10` without scanning everything.

### Q11 — Hash tables and challenges · slides 36–37

**Answer:** statements 1, 2, 3, 5 and 6.

- 1 and 2: the hash function box lists "ℤ → [0,…, M]", "deterministic (same number)", "fast and
  uniform in [0,M]", "examples: crc64, murmur, xxhash…".
- 3: the slot array entries "13 | 3234" and "33 | 2" are key → page, drawn as "block anchors".
- 4 is false: "Hash functions are not injective - Multiple keys can map to the same slot."
- 5 and 6: the second challenge and the "We will cover" list.

### Q12 — Extendible hashing definitions · slide 38

**Answer:** (a) 2^d · 2^d · ≤ · 1 · double · (b) 2^(d − d'), **2** · (c) **2**, d' = d' + 1

(b) With d = 2 and d' = 1: 2^(2−1) = 2. Those are entries 00 and 01, which both point to the bucket
{00111, 01001, 01101} in the slide-38 figure.

(c) Slide 38's text reads "split this bucket and set d' = d+1". The animation does something
different. On slide 45 the d' = 1 bucket splits into two buckets with "d' becomes 2" under d = 2.
So the new local depth is d' + 1 = 2. It is not d + 1 = 3, because d' can never exceed d. Follow the
animation and the rule d' ≤ d.

### Q13 — Continue the extendible hashing animation · slides 39–51

**Answer:**
```
(a) entry 101 → X2 {10001, 10010}; not found; 1 directory lookup, 1 bucket read
(b) D = 01110 → entry 011 → X1 has 2 of 3 → fits: X1 = {01001, 01101, 01110}
(c) E = 01011 → entry 010 → X1 is full; d' = 2 < d = 3 → split only X1, directory unchanged, d = 3
        010 → {01001, 01011} d'=3       011 → {01101, 01110} d'=3
(d) F = 11000 → entry 110 → X3 has 2 of 3 → fits: X3 = {11000, 11010, 11011}
(e) G = 11001 → entry 110 → X3 is full; d' = 3 = d → double the directory to d = 4, then split X3
        1100 → {11000, 11001} d'=4      1101 → {11010, 11011} d'=4
(f) d = 4, 16 directory entries, 7 buckets; 4 entries point to {00101, 00111}
```

Final state (traced by script):
```
  d = 4
  0000 ─┐
  0001  │
  0010  ├──► d'=2 [ 00101 | 00111 |       ]
  0011 ─┘
  0100 ─┬──► d'=3 [ 01001 | 01011 |       ]
  0101 ─┘
  0110 ─┬──► d'=3 [ 01101 | 01110 |       ]
  0111 ─┘
  1000 ─┐
  1001  ├──► d'=2 [ 10001 | 10010 |       ]
  1010  │
  1011 ─┘
  1100 ─────► d'=4 [ 11000 | 11001 |       ]
  1101 ─────► d'=4 [ 11010 | 11011 |       ]
  1110 ─┬──► d'=3 [ 11101 | 11111 |       ]
  1111 ─┘
```
(c) is the slide-45 case: "the directory did not change: one bucket was split". (e) is the slide-47
to slide-51 case. First "every old entry became two, pointing to the same bucket" (d = 3 → 4). Then
the full bucket is split, and "the other buckets were not touched". The count in (f) is 2^(4 − 2) = 4.
The bits are the **most significant** ones, as on the slides: 11001 goes to 1100, not to 1001. Under
LSB indexing (non-graded quiz 5) every placement above would change.

### Q14 — Continue the linear hashing animation · slides 52–63

**Answer:**
```
(a) compute hash₁(k) = k % 4; if it is below the split pointer that slot was already split,
    so use hash₂(k) = k % 8 instead ("the key may have moved: use the second hash function")
(b) 9 % 4 = 1, 1 is not below pointer 1 → slot 1 = [21 5 9]. No overflow, no split.
(c) 17 % 4 = 1 → slot 1 is full → overflow page [17] → split at the pointer: slot 1; new slot 5
    rehash [21 5 9 17] with k % 8:  21→5  5→5  9→1  17→1
    slot 1 = [9 17]   slot 5 = [21 5]   split pointer → 2
    slot 3 still has its overflow page [51]: yes
(d) GET 5:  5 % 4 = 1 < 2 → 5 % 8 = 5 → slot 5
    GET 40: 40 % 4 = 0 < 2 → 40 % 8 = 0 → slot 0
    GET 47: 47 % 4 = 3 ≥ 2 → slot 3
    GET 33: 33 % 4 = 1 < 2 → 33 % 8 = 1 → slot 1, not found
(e) hash₂(k) = k % (2 · 4) = k % 8
```
State after (c):
```
        0 → [ 40 ]
        1 → [  9 | 17 ]
  ►     2 → [  6 | 18 ]
        3 → [  7 | 39 | 47 ] ──► [ 51 ]
        4 → [ 20 ]
        5 → [ 21 |  5 ]
```
On the slides, the overflow was at slot 3 but the split happened at slot 0. "An overflow anywhere
triggers one split, at the split pointer", and "bucket 3 keeps its overflow page until the pointer
reaches it". Here the overflow happens to be at the pointer, so the split also removes it. This is
the "decouples overflows and bucket splits" line of slide 52. Slide 52's formula k % (l·M) gives
k % 4 for l = 1 and k % 8 for l = 2, which matches the hash₁/hash₂ on slides 59–63. Textbooks write
the general level as k % (2^l · M). The two agree for these two levels.

### Q15 — Hash tables for table indexes · slide 64

**Answer:** statements 1, 2, 3, 4 and 5.

Slide 64 lists all five. 6 is false: the slide says hash tables are "used in a DBMS to optimise
certain queries" (e.g. hash joins, lecture 8). The three requirements explain why B+-trees win as
table indexes. They keep keys in order, they serve range and multi-predicate queries, and they grow
by local splits instead of "massive reconstructions".

### Q16 — B-Trees highlights · slide 65

**Answer:** (a) statements 1, 2 and 4 · (b) **3**, **6**, **7**

- 3 is false: the slide says "O(logN) access (search, additions, deletions)".
- (b) At least d = 3 keys, at most 2d = 6 keys, and 2d + 1 = 7 children. Check with the slide: d = 1
  gives 1–2 keys, and the root [5 | 9] has 3 children.

### Q17 — B-tree frames · slides 66–78

**Answer:**

(a) result **5, 6, 8, 9** · keys from the root **5** and **9**

```
  descend for 4: 4 < 5 → leaf [3]         nothing ≥ 4
  climb back to the root                   5   (in range)
  go down 5 < x < 9 → leaf [6 8]           6, 8
  climb back to the root                   9   (in range)
  go down x > 9 → leaf [11]                11 > 10: stop
```
This is slide 70's point: "the next key in order is not in a leaf: climb back to the root". It is
the limitation slide 79 names ("values are scattered in the tree").

(b) 12 goes right of 9 into [11], which has room:
```
                 [ 5 | 9 ]
             /       |       \
         [ 3 ]   [ 6 | 8 ]   [ 11 | 12 ]
```
(c) 10 goes to [11 12]. Line up 10 11 12: the leaf overflows. Split around the middle key: 11 moves
up, giving [10] and [12]. The root becomes 5 9 11 and overflows too. Its middle key 9 moves up into
a new root. Height **2 → 3**.
```
                     [ 9 ]
                 /           \
            [ 5 ]             [ 11 ]
           /     \           /      \
       [ 3 ]   [ 6 | 8 ]  [ 10 ]   [ 12 ]
```
Same pattern as slides 74–78 (INSERT 7: 6 7 8 → 7 up, 5 7 9 → 7 up). The tree grows at the root, so
"every leaf is still at the same depth: the tree stays balanced". In a B-tree the middle key moves
up and is not kept below. Compare the B+-tree in Q19, where it is copied.

### Q18 — Limitations and differences · slides 79–80

**Answer:** statements 1, 2, 3, 4 and 6.

5 is false. Slide 80 says "Values only on leaves", and "Nodes != Leaves". Inner nodes carry only
search keys. Statements 1–2 are slide 79's limitations. 3, 4 and 6 are slide 80's "same balance
invariants", "Node≈Block: n+1 pointers, n search keys" and "Leaves are linked (sibling pointers)".

### Q19 — B+-tree frames · slides 81–92

**Answer:**

(a) leaf **[5 6]** · result **6, 7, 9, 10** · **3** leaves · **5** nodes
```
  root [10]: 6 < 10 → left      inner [5 7]: 5 ≤ 6 < 7 → middle      leaf [5 6]: 6
  sibling → [7 9]: 7, 9          sibling → [10 12]: 10, then 12 > 11: stop
  nodes = root + inner + 3 leaves = 5
```
"One descent, then a walk along the leaves: no going back up" (slide 86). Compare Q17(a), where the
B-tree had to climb back to the root twice.

(b)
```
  11 → fits: [10 11 12]
  15 → [10 11 12 15] overflows → [10 11] and [12 15]; 12 copied up: [21] → [12 21]
   8 → fits: [7 8 9]
   1 → fits: [1 3 4]
   2 → [1 2 3 4] overflows → [1 2] and [3 4]; 3 copied up: [5 7] → [3 5 7]
```
(c)
```
                                 [ 10 ]
                    x<10 /                  \ x≥10
               [ 3 | 5 | 7 ]                 [ 12 | 21 ]
              /    |    |    \              /     |     \
        [1 2] ⇄ [3 4] ⇄ [5 6] ⇄ [7 8 9] ⇄ [10 11] ⇄ [12 15] ⇄ [21 45]
```
Yes: [3 | 5 | 7] holds N = 3 keys. Slide 92: "a full parent would split the same way, up to the
root". The next leaf split under it would overflow it, and the split could propagate to a new root.

Traced by script with the slide's rules. A leaf holds at most N = 3 keys. 4 keys split 2 + 2 ("the
first half stays, the second half goes to a new leaf"). The new leaf's first key is **copied** into
the parent (slide 92: 5 appears in both the inner node and leaf [5 6]). Every leaf keeps at least
2 keys, and every inner node at least 1 key and 2 pointers, as slide 81 requires. The textbook
writes the B+-tree order differently (p, p_leaf). The slides' N is "n+1 pointers, n search keys"
per node.

### Q20 — B+-tree insert costs · slide 93

**Answer:** (a) h · 1 · 2h · **3h + 1** · (b) **13**, **5** · (c) **11, 8 and 1**

```
  (b) worst: 3 · 4 + 1 = 13        no split: h + 1 = 4 + 1 = 5
  (c) h = 3: inserts that fit in their leaf cost 3 + 1 = 4 → 11, 8, 1
      15 and 2 split a leaf and write the parent too, so they cost more than 4
      (still below the worst case 3 · 3 + 1 = 10: the split stopped at the inner level)
```
The 2h term is the worst case: every level splits up to the root, and each level needs a read and a
write. Slide 88 shows the cheap case: "one leaf written: nothing else in the tree changes".

</details>

---

## What this lecture wants you to remember

```
1. Query execution time ≈ IO time: an index exists to read fewer blocks.
2. Without an index: B blocks (B/2 on average). Sorted file: ⌈log2 B⌉. In-memory index: 1.
3. Primary index = sparse, one <key, block pointer> per data block, at most one per table.
4. Index blocks = ⌈b / ⌊block / (key + pointer)⌋⌉; search on disk = ⌈log2 index blocks⌉ + 1.
5. Clustered = sparse on a physically ordered non-key; non-clustered secondary = dense.
6. Hash: O(1) point queries, no ranges. B-trees: O(log n), balanced, points and ranges.
7. Extendible hashing (slides: MOST significant bits): d' < d → split one bucket; d' = d → double.
8. A directory entry count per bucket is 2^(d − d'). A split raises that bucket's d' by one.
9. Linear hashing: any overflow → one split at the pointer; hash₁ < pointer → use hash₂.
10. B-tree: the middle key MOVES up; range scans climb back to the root.
11. B+-tree (N = 3): values only in linked leaves; a leaf split COPIES its first key up.
12. B+-tree insert cost: find leaf h + write 1 + overflow to root 2h = 3h + 1 (worst case).
```
