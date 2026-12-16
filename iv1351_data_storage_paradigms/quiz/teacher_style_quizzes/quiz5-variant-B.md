# Quiz 5 — Indexing and Query Optimisation — Variant B (mirrors the teacher's graded quiz 5)

**6 questions · 4.0 pts.** Same shape and scope as the teacher's quiz. Scope: L7, L8 · E&N ch 17, 16.8, ch 18, 19.1 · SKS 14.1–14.8, ch 15, 16.1–16.2.

---

## Question 1
**0.5 pts**

One of the following statements is true regarding file indexes.

( ) A primary index is dense, since every value of the ordering key field is unique.

( ) It is possible to have both a primary and a clustering index for the same file, as long as they are built on different fields.

( ) A secondary index can only be created on a field the file is physically sorted on.

( ) A secondary index on a unique field that does not order the file has one entry per record of the file.

( ) Indexes speed up insertions and deletions, because the index tells the DBMS where to write.

---

## Question 2
**1 pts**

The Track relation has three fields: ISRC: char(12), title: char(34) and artist: char(19). The data of the Track relation consists of 3418765 records and is organised on an unspanned slotted page array which contains a header (20B) and slot references of 4B each. Furthermore, each slotted page has a capacity of 8KB.

Assume that a primary index on ISRC exists for the Track relation with block anchors of 6 Bytes each and the same underlying unspanned organisation of slotted pages. Insert in the field below the number of blocks that are needed to store the primary index.

`[ ____ ]`

---

## Question 3
**0.5 pts**

Match the SQL query a suitable type of index to materialise it. The PRODUCTS file is stored physically ordered on category, and each type of index is used once.

```
  SELECT * FROM PRODUCTS where price between 100 AND 250     ____
  SELECT name from PRODUCTS where sku=771904                 ____
  SELECT * FROM PRODUCTS where category = 'garden'           ____
```

Options: Any Clustering Index · B+Tree · HashTable

---

## Question 4
**0.5 pts**

Fill in the blanks with the appropriate number.

Assume a hash table using extendible hashing in the state depicted in the figure. The directory uses the **most** significant bits of the hash and each bucket holds at most **3** entries.

h(A) = 01011 and h(B) = 11011.

1. After inserting A the global directory depth is `[ Select ]` and the local depth for the corresponding bucket of A is `[ Select ]` .

2. After inserting B the global directory depth is `[ Select ]` and the local depth for the corresponding bucket of B is `[ Select ]` .

```
                                 ┌ d'=1 ───┐
                                 │  00010  │
   Global            ┌──────────►│  01100  │
   ┌ d=2 ┐           │   ┌──────►│  00111  │
   │ 00  │───────────┘   │       └─────────┘
   │ 01  │───────────────┘       ┌ d'=2 ───┐
   │ 10  │──────────────────────►│  10011  │
   │ 11  │──────────┐            │  10110  │
   └─────┘          │            │         │
                    │            └─────────┘
                    │            ┌ d'=2 ───┐
                    │            │  11000  │
                    └───────────►│  11101  │
                                 │  11110  │
                                 └─────────┘
```

Dropdown options (every box): 1 · 2 · 3 · 4

---

## Question 5
**1 pts**

Assume we use external m-way merge-sort to sort file with 8150 blocks/pages using 6 working memory pages.

- Sort Phase results into `[ ____ ]` runs having maximum `[ ____ ]` pages each
- Merge Iteration 1 results into `[ ____ ]` runs having maximum `[ ____ ]` pages each
- Merge Iteration 2 results into `[ ____ ]` runs having maximum `[ ____ ]` pages each
- Merge Iteration 3 results into `[ ____ ]` runs having maximum `[ ____ ]` pages each
- Merge Iteration 4 results into `[ ____ ]` runs having `[ ____ ]` pages each except for the last run which has `[ ____ ]` pages.

---

## Question 6
**0.5 pts**

Assume an equijoin operation R ⋈ S and no indexes available. We know that there are M = 17 buffers in our working memory as well as the blocks of each corresponding relation: B_R = 4520 and B_S = 310.

Estimate the cost/complexity of each of the following join algorithms.

- Block Nested Loop Join having R as the outer and S as the inner relation costs `[ ____ ]` blocks.
- Block Nested Loop Join having S as the outer and R as the inner relation costs `[ ____ ]` blocks.
- Partition hash join costs `[ ____ ]` blocks

---

## Answer sheet

```
  Q1  ( ) a  ( ) b  ( ) c  ( ) d  ( ) e
  Q2  ____ index blocks
  Q3  price range → ________   sku = → ________   category = → ________
  Q4  after A: d = ___ , d'(A) = ___     after B: d = ___ , d'(B) = ___
  Q5  sort ____ × ____ │ m1 ____ × ____ │ m2 ____ × ____ │ m3 ____ × ____ │ m4 ____ × ____ , last ____
  Q6  BNLJ R outer ________   BNLJ S outer ________   hash ________
```

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — A secondary index on a unique field that does not order the file has one entry per record of the file

Indeed the file is not ordered on that field, so block anchors cannot be used: every record needs its own entry, which makes the index dense (E&N Table 17.2: secondary (key) — number of entries = number of records).

- **Primary index is dense** — no. A primary index has one entry per *data block* (sparse); uniqueness of the key does not change that (L7 s.9).
- **Primary and clustering index on one file** — no. Both need the file to be physically ordered on their field, and a file has only one physical order (L7 s.9, s.31).
- **Secondary index only on the sort field** — reversed. A secondary index is defined on a *non-ordering* field, and any number of them can be created (L7 s.31, s.34).
- **Indexes speed up insertions and deletions** — no. Indexes consume extra CPU and IO: insertions can overflow index pages and deletions must be reflected in the index (L7 s.30).

Source: L7 s.9, s.30–34 · E&N 17.1.1–17.1.3 · SKS 14.2.

### Question 2 — 83

One index entry per **data block**, so first count the data blocks, then pack the entries.

```
  usable page   = 8000 − 20                    = 7980 B        (8 KB = 8000 B)

  data record   = 12 + 34 + 19                 = 65 B,  + 4 slot = 69 B
  records/page  = ⌊7980 / 69⌋  = ⌊115.65⌋      = 115
  data blocks   = ⌈3418765 / 115⌉ = ⌈29728.4⌉  = 29729

  index entry   = 12 (ISRC) + 6 (anchor)       = 18 B,  + 4 slot = 22 B
  entries/page  = ⌊7980 / 22⌋  = ⌊362.7⌋       = 362
  index entries = 29729                         (one per data block)
  index blocks  = ⌈29729 / 362⌉ = ⌈82.1⌉       = 83
```

- **9445** builds a dense index (one entry per record, ⌈3418765 / 362⌉).
- **38** uses only the 6 B anchor as the entry (⌊7980/10⌋ = 798 entries/page); the entry also holds the 12 B key.
- **68** forgets the 4 B slot of each index entry (⌊7980/18⌋ = 443).
- **82** forgets the 20 B header (⌊8000/69⌋ and ⌊8000/22⌋).
- **79** uses 8 KB = 8192 B; course sizes are decimal.
- **78** forgets the slot of each data record (⌊7980/65⌋ = 122 records/page).

Same procedure as the teacher's Book/ISBN question (62 B → 257/page → 10019 blocks → 23 B → 695/page → 15), where the student first answered 8.

Source: L5 slotted pages, L7 s.20–24 · E&N 16.4, 17.1.1 · SKS 13.2, 14.2.

### Question 3 — B+Tree · HashTable · Any Clustering Index

```
  price between 100 AND 250   → B+Tree               range query, keys stay sorted in the leaves
  sku = 771904                → HashTable            point lookup on a unique key, O(1) average
  category = 'garden'         → Any Clustering Index file is ordered on category, many rows
                                                     share a value and all columns are needed
```

- A **HashTable** cannot answer the price range: neighbouring prices hash to unrelated buckets (L7 s.35: "Best data structure for point queries").
- A **clustering index** on price is impossible here: the file is already physically ordered on category, and only the ordering field can carry a clustering index (L7 s.31).
- The **B+Tree** would also answer sku = 771904, but each type is used once and only the point query suits a hash table.

Source: L7 s.31, s.35, L8 s.12 · E&N 17.1.2, 17.3 · SKS 14.2, 14.5.

### Question 4 — 2 · 2 · 3 · 3

Answer 1: **2** · Answer 2: **2** · Answer 3: **3** · Answer 4: **3**

```
  A = 01011 → first 2 bits 01 → bucket {00010, 01100, 00111}, FULL, d' = 1 < d = 2
      ⇒ split the bucket only, no doubling; entries 00 and 01 now point to different buckets
         00 → d'=2 [00010, 00111]
         01 → d'=2 [01100, 01011]      ← A
      global depth 2, local depth of A's bucket 2

  B = 11011 → first 2 bits 11 → bucket {11000, 11101, 11110}, FULL, d' = 2 = d
      ⇒ double the directory to d = 3, then split on the 3rd bit
         110 → d'=3 [11000, 11011]     ← B
         111 → d'=3 [11101, 11110]
      000,001 → d'=2 [00010, 00111]   010,011 → d'=2 [01100, 01011]   100,101 → d'=2 [10011, 10110]
      global depth 3, local depth of B's bucket 3
```

- **3 after A** doubles the directory although d' < d. A bucket with d' < d is shared by more than one directory entry and can be split without doubling (L7 s.38).
- **1 for A's local depth** forgets that splitting raises d' by one.
- **2 for B's local depth** forgets that the split bucket gets d' = d = 3; only the untouched buckets keep d' = 2 (L7 s.51: "the other buckets were not touched: they keep d' = 2").

Source: L7 s.38–51 · E&N 16.8.3 · SKS 24.5.2 (background).

### Question 5 — 1359 × 6 · 272 × 30 · 55 × 150 · 11 × 750 · 3 × 3750, last 650

Sort runs of M = 6 pages, then merge M − 1 = 5 runs at a time (one buffer is the output).

```
  sort phase   ⌈8150 / 6⌉    = ⌈1358.3⌉ = 1359 runs of   6 pages (last 2)
  merge 1      ⌈1359 / 5⌉    = ⌈271.8⌉  =  272 runs of  30 pages
  merge 2      ⌈272 / 5⌉     = ⌈54.4⌉   =   55 runs of 150 pages
  merge 3      ⌈55 / 5⌉      =             11 runs of 750 pages
  merge 4      ⌈11 / 5⌉      = ⌈2.2⌉    =    3 runs: 3750 + 3750 + 650
                                            last run = 8150 − 2·3750 = 650
  (merge 5 gives 1 run of 8150 pages; 5 merge passes, total IO 2·8150·6 = 97 800)
```

- Merging **6** runs at a time (M instead of M − 1) gives 227 × 36, 38 × 216, 7 × 1296, 2 × 7776. The lecture merges M − 1 runs (L8 s.22: "Merge and sort M-1 runs into 1 run").
- A last run of **3750** or **4400** comes from not subtracting the full runs from the file size.

Source: L8 s.22–24 · E&N 18.2 · SKS 15.4.

### Question 6 — 98140 · 95230 · 14490

M − 2 = 15 buffers hold the outer relation, 1 holds a page of the inner, 1 is the output (L8 s.29).

```
  BNLJ, R outer   B_R + ⌈B_R/(M−2)⌉·B_S = 4520 + ⌈4520/15⌉·310 = 4520 + 302·310  = 98 140
  BNLJ, S outer   B_S + ⌈B_S/(M−2)⌉·B_R =  310 + ⌈310/15⌉·4520 =  310 + 21·4520  = 95 230
  Partition hash  3(B_R + B_S)          = 3·(4520 + 310)                         = 14 490
```

- **1405720** (= 4520 + 4520·310) and **1401510** (= 310 + 310·4520) use the unbuffered BR + BR·BS form. With M buffers the inner table is scanned once per *chunk of M − 2 outer blocks*, not once per outer block (the student's first answer on the teacher's quiz: 3600 + 3600·200).
- **97933** and **93723** skip the ceiling: a partial last chunk still triggers a full scan of the inner table.
- The smaller relation as outer is cheaper, as the lecture recommends (L8 s.27).

Source: L8 s.27–33 · E&N 18.4 · SKS 15.5.2, 15.5.5.

</details>
