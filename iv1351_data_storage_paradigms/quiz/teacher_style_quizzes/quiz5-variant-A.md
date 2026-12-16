# Quiz 5 — Indexing and Query Optimisation — Variant A (mirrors the teacher's non-graded quiz 5)

**4 questions · 4 pts.** Same shape and scope as the teacher's quiz. Scope: L7, L8 · E&N ch 17, 16.8, ch 18, 19.1 · SKS 14.1–14.8, ch 15, 16.1–16.2.

---

## Question 1
**1 pts**

Assume an empty hashtable index using extendible hashing with buckets of capacity **two** records each. Its particular hashing function maps the d least significant bits of each number to a bucket, where d is the global depth.

1. The hash table starts with zero entries and a directory of two entries, each pointing to its own empty bucket. The global depth d is `[ Select ]` .

2. After inserting 26, 15, 24, 22 and 18,

- The global depth d is `[ Select ]` and the number of buckets is `[ Select ]` .

- The local depth d' of the bucket that contains 24 is `[ Select ]` .

Dropdown options (every box): 0 · 1 · 2 · 3 · 4 · 5 · 8

---

## Question 2
**1 pts**

The cost of reaching the leaf entry of a specific key using a B+tree whose root node is kept in memory, while the rest of the tree is stored on disk, is equal to

( ) The number of children under the root node

( ) The height of the tree

( ) The height of the tree minus one

( ) the number of leaves in the B+Tree

---

## Question 3
**1 pts**

Assume a primary index of a file, where the file consists of 16384 blocks and 376832 records. Assuming that both the file and the index are sorted and the index is 8 times smaller than the file: how many blocks do we avoid accessing by doing a disk lookup on the index instead of the file?

`[ ____ ]`

---

## Question 4
**1 pts**

Assume we want to join two tables R and S on an attribute. R has ten times the size of S in terms of blocks used, both tables are already stored sorted on the join attribute and no indexes exist. Which is of the following joining strategies is preferable if our working memory can fit only a tenth of table S?

[ ] Block Nested Loop Join

[ ] Partition Hash Join

[ ] Sort-Merge Join

---

## Answer sheet

```
  Q1  d = ____ │ after inserts: d = ____ , buckets = ____ , d'(24) = ____
  Q2  ( ) children  ( ) height  ( ) height − 1  ( ) leaves
  Q3  ____ blocks
  Q4  [ ] BNLJ  [ ] Partition Hash  [ ] Sort-Merge
```

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — 1 · 3 · 4 · 2

Indeed the directory doubles twice (on 22 and on 18), but the bucket holding 24 is split only once, so its local depth stays below the global depth.

Answer 1: **1** · Answer 2: **3** · Answer 3: **4** · Answer 4: **2**

```
  key  binary   last bits used
  26   11010
  15   01111
  24   11000
  22   10110
  18   10010

  start   d = 1     0 → B0 d'=1 [ ]          1 → B1 d'=1 [ ]

  26 (…0) → B0  [26]
  15 (…1) → B1  [15]
  24 (…0) → B0  [26, 24]                     B0 full
  22 (…0) → B0 full, d' = d = 1  ⇒ DOUBLE, d = 2, split B0 on bit 1
              00 → B0  d'=2 [24]             (24 = …00)
              10 → B2  d'=2 [26, 22]         (26 = …10, 22 = …10)
              01, 11 → B1 d'=1 [15]
  18 (…10) → B2 full, d' = d = 2 ⇒ DOUBLE, d = 3, split B2 on bit 2
              010 → B2 d'=3 [26, 18]         (26 = …010, 18 = …010)
              110 → B3 d'=3 [22]             (22 = …110)

  final  d = 3
     000, 100            → B0  d'=2  [24]
     001, 011, 101, 111  → B1  d'=1  [15]
     010                 → B2  d'=3  [26, 18]
     110                 → B3  d'=3  [22]
  buckets = 4, directory entries = 8
```

- **d = 0** for the start would be a one-entry directory; the question says the directory has two entries, so 2^d = 2 ⇒ d = 1.
- **8 buckets** confuses directory entries (2^d = 8) with buckets. The directory stores bucket *addresses*, not buckets (L7 s.38).
- **d'(24) = 3** copies the global depth. B0 was never split after d grew to 3, so two directory entries (000 and 100) still point to it and d' = 2 < d (L7 s.38: "d' < d means that >1 global directory addresses map to the same local bucket").
- **d'(24) = 1** forgets that B0 itself was split when 22 arrived.

Source: L7 s.38–51 · E&N 16.8.3 · SKS 24.5.2 (background).

### Question 2 — The height of the tree minus one

Every level of a B+tree costs one block read on the way down; the root is already in memory, so only the h − 1 levels below it are read (L8 s.13: "Tree on disk: h blocks · Root in memory: h-1 blocks").

- **The height of the tree** is the answer when the whole tree is on disk (the teacher's quiz). Here the root is cached.
- **The number of children under the root** is the fan-out of the root, not a path length.
- **The number of leaves** is what a full leaf scan reads, not one lookup. A lookup visits exactly one leaf.

Source: L7 s.80–81, L8 s.13 · E&N 17.3.2 · SKS 14.3.2.

### Question 3 — 3

Both lookups are binary searches. The file takes ⌈log2 16384⌉ = 14 block accesses; the index is 16384 / 8 = 2048 blocks and takes ⌈log2 2048⌉ = 11. We avoid 14 − 11 = **3** blocks.

```
  blocks avoided = log2(file) − log2(index)
                 = log2(16384) − log2(2048)
                 = 14 − 11 = 3          (= log2 of the size ratio 8)
```

- **14336** (= 16384 − 2048) assumes a linear scan of both. Both are sorted, so neither is scanned linearly (this was the student's mistake on the teacher's quiz: 767 instead of 2).
- **2** adds the final data-block read to the index side only. The teacher's key counts just the binary-search steps (exam lab Q18: 2048 blocks, index 32× smaller ⇒ "reduce search cost by 5 blocks").
- **376832 records** is a distractor: a primary index has one entry per *block*, so the record count plays no role.

Source: L7 s.9, s.19–29 · E&N 17.1.1 · SKS 14.2.1.

### Question 4 — Sort-Merge Join

Both tables are already sorted on the join attribute, so the merge phase alone joins them in one pass over each table: B_R + B_S (L8 s.31: "Complexity (no sorting): BR + BS").

```
  take B_S = 1000 blocks ⇒ B_R = 10000, M = 100 buffers

  Sort-Merge (already sorted)   B_R + B_S                      = 11 000
  Partition Hash                3(B_R + B_S)                   = 33 000
  BNLJ, S outer                 1000 + ⌈1000/98⌉ · 10000       = 111 000
  BNLJ, R outer                 10000 + ⌈10000/98⌉ · 1000      = 113 000
```

- **Block Nested Loop Join** is only the best choice when the tables fit in memory (B_R + B_S, the teacher's quiz). Here memory holds a tenth of S, so the inner table is rescanned ~11 times.
- **Partition Hash Join** reads and writes both tables to partition them, ~3(B_R + B_S). That is the right default for large *unsorted* tables (L8 s.33), but here the sort order is free.

Source: L8 s.28–33 · E&N 18.4 · SKS 15.5.4.

</details>
