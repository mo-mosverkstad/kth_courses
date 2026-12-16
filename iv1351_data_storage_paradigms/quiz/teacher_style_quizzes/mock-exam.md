# IV1351 Data Storage Paradigms — Mock Exam (in the format of the old exams)

**20 questions · 50 points · suggested time 3 hours.**
Scope: L2–L8 · E&N ch 5–8.5, 14, 15.1–15.2, 16, 17, 18, 19.1, 20, 21.1 · SKS ch 2–4, 7.1–7.5, 12–14.8, 15, 16.1–16.2, 17, 18.1–18.2.

Instructions. Every question is "mark all correct statements". Each question has at least one correct and at least one incorrect option. The points are given in the box after the question.
Suggested self-marking: full points for exactly the correct set, minus 1p for each wrong or missing mark, never below 0p.
Question 4 needs the IMDB database.

---

## 1 Relational Model and Algebra

**1.** Mark all correct statements regarding the Cartesian product ×. **[3p]**

(a) |R × S| = |R| · |S| for any relations R and S.

(b) If R has 3 attributes and S has 4 attributes then R × S has 12 attributes.

(c) A × B = B × A for any sets A and B.

(d) A × B = B × A if A = B.

(e) A × B = B × A if either A or B is empty.

(f) σ_c(R × S) = σ_c(R) × S for any selection condition c.

---

**2.** Select the relational algebra expression(s) that give an equivalent result to the following SQL query. Assume that there are no NULL values and compare the results as sets. **[2p]**

```sql
SELECT B.title, B.year
FROM books AS B
WHERE B.genre = 'Crime' AND B.pages > 300
```

(a) π_{title,year}(σ_{genre='Crime'}(σ_{pages>300}(B)))

(b) π_{title,year}(σ_{genre='Crime'}(B)) ∩ π_{title,year}(σ_{pages>300}(B))

(c) π_{title,year}(σ_{genre='Crime'}(B) ∪ σ_{pages>300}(B))

(d) π_{title,year}(σ_{genre='Crime'}(B) ∩ σ_{pages>300}(B))

(e) σ_{genre='Crime' AND pages>300}(π_{title,year}(B))

(f) π_{title,year}(σ_{genre='Crime'}(B) − σ_{pages≤300}(B))

---

**3.** Mark all correct statements regarding the relational algebra operators. **[2p]**

(a) The rename operator ρ can change the name of a relation and of its attributes, but never the number of tuples.

(b) π_{L1}(π_{L2}(R)) = π_{L1}(R) whenever L1 ⊆ L2.

(c) The intersection ∩ is a fundamental operator since it cannot be expressed with the other operators.

(d) R ∪ S is only defined when R and S are union compatible (same number of attributes with matching domains).

(e) The natural join R ⋈ S of two relations that have no attributes in common is always empty.

(f) π_A(R − S) = π_A(R) − π_A(S) for any two union-compatible relations R and S.

---

## 2 SQL

**4.** In the IMDB database: consider all titles of type `'movie'` that premiered from 2000 to 2009 (both years included) and have at least 200000 votes. Mark all correct statements. **[3p]**

(a) There are 117 such movies.

(b) Writing the year condition as `premiered > 2000 AND premiered < 2009` gives the same number of movies.

(c) 2008 is the year with the most such movies.

(d) Exactly 12 of these movies have a rating of at least 8.0.

(e) Grouping these movies by `premiered` with `HAVING COUNT(*) > 12` returns 4 years.

(f) Dropping the condition `type = 'movie'` does not change the number of titles, since only movies get that many votes.

---

**5.** Consider the table `delivery` below and mark all correct statements. **[2p]**

| did | courier | zone | km | tip |
|---|---|---|---|---|
| 1 | eva | N | 3 | 30 |
| 2 | eva | S | NULL | 20 |
| 3 | li | N | 5 | NULL |
| 4 | li | C | 2 | 25 |
| 5 | omar | S | 7 | 40 |
| 6 | omar | N | NULL | NULL |

(a) `SELECT COUNT(*), COUNT(tip) FROM delivery` returns 6 and 4.

(b) `SELECT AVG(tip) FROM delivery` returns 115/6 ≈ 19.17.

(c) `SELECT COUNT(*) FROM delivery WHERE km > 3 OR km <= 3` returns 6.

(d) `SELECT courier FROM delivery GROUP BY courier HAVING SUM(tip) > 40` returns eva and omar.

(e) `SELECT COUNT(*) FROM delivery WHERE tip BETWEEN 25 AND 40` returns 3.

(f) `SELECT did FROM delivery WHERE NOT (km > 4)` returns exactly the deliveries 1 and 4.

---

## 3 Normalisation

**6.** Given the following data we gathered to aid in our database design, mark all correct statements we can make in establishing attribute relationships. **[2p]**

| A | B | C | D | E |
|---|---|---|---|---|
| p | 10 | 7 | k | 3 |
| q | 20 | 7 | m | 1 |
| p | 10 | 9 | k | 3 |
| r | 30 | 4 | k | 2 |
| q | 20 | 9 | m | 1 |
| p | 40 | 9 | n | 2 |
| r | 30 | 8 | k | 2 |

(a) {B} → D is a possible functional dependency.

(b) {A, C} could be a superkey.

(c) {E} could be a candidate key.

(d) {D} → A is a possible functional dependency.

(e) {A, B} → E is a possible functional dependency.

(f) {C, D} could be a superkey.

---

**7.** Given the relation R(A, B, C, D, E, G, K) and the set of functional dependencies
F = {A → B, {B, C} → D, D → {A, E}, E → G}, mark all correct statements. **[3p]**

(a) {A, C}⁺ = {A, B, C, D, E, G, K}.

(b) C and K belong to every candidate key of R.

(c) {A, C, K} is a candidate key of R.

(d) R has exactly two candidate keys.

(e) {A, B, C, K} is a candidate key of R.

(f) The dependency {B, C} → A can be derived from F.

---

**8.** Consider again R and F from question 7. Mark all correct statements. **[2p]**

(a) E and G are the only non-prime attributes of R.

(b) R is in 2NF.

(c) R is in 3NF, since every candidate key of R has three attributes.

(d) The dependency E → G violates 3NF.

(e) Decomposing R into R1(E, G) and R2(A, B, C, D, E, K) is lossless.

(f) A relation in BCNF may still contain a transitive dependency of a non-prime attribute on a candidate key.

---

## 4 Storage Media

**9.** Consider the following page table and mark all correct statements below regarding buffer replacement strategies. Mind that Last Access and First Access refer to the actual timestamp of the access and NOT the time that has elapsed after the access. **[3p]**

| PAGE_ID | pin-count | dirty bit | Last Access | First Access | Access Count |
|---|---|---|---|---|---|
| 1 | 0 | 1 | 72 | 14 | 30 |
| 2 | 2 | 0 | 15 | 3 | 2 |
| 3 | 0 | 0 | 41 | 22 | 4 |
| 4 | 1 | 1 | 96 | 60 | 44 |
| 5 | 0 | 1 | 88 | 9 | 5 |
| 6 | 0 | 0 | 27 | 35 | 61 |

(a) Page 2 will be evicted according to the "LRU" strategy (least recently used), since it has the smallest Last Access.

(b) Page 6 will be evicted according to the "LRU" strategy.

(c) Page 5 will be evicted according to the "FIFO" strategy and has to be written back to disk first.

(d) Page 4 will be evicted according to the "Toss Immediately" strategy.

(e) Page 3 will be evicted according to the "Expected Reuse" strategy.

(f) Page 1 cannot be evicted currently but needs to be eventually flushed to disk.

---

**10.** Consider the relational table created with the following SQL statement in Microsoft SQL Server and select the statements that are correct based on your knowledge of file management. **[2p]**

```sql
CREATE TABLE parcel (
    parcel_id     INT PRIMARY KEY,
    sender        char(24) NOT NULL,
    zip_code      char(5) NOT NULL,
    weight_class  TINYINT NOT NULL,
    postage       smallmoney NOT NULL,
    courier_id    INT NOT NULL,
    shipped       DATE
);
```

(a) A total of 180 parcel entries can fit in a 9000 byte slotted page array with a 520 byte header and 2 byte slot references.

(b) A total of 188 parcel entries can fit in a 9000 byte slotted page array with a 520 byte header and 2 byte slot references.

(c) A total of 191 parcel entries can fit in a 9000 byte slotted page array with a 520 byte header and 2 byte slot references.

(d) A primary index on parcel_id for 452000 parcel entries stored in such pages (unspanned) has 2512 index entries.

(e) A corresponding primary index for 452000 parcel entries will have only log₂ 452000 index entries.

(f) A full page has 20 bytes left over, and an unspanned organisation stores the first 20 bytes of the next parcel there.

Hints: An INT takes 4 bytes, TINYINT 1 byte, smallmoney 4 bytes, DATE 3 bytes and Boolean 2 bytes. Chars take as many bytes as characters specified.

---

**11.** Mark all correct statements regarding storage media. **[2p]**

(a) An array of 60 disks with an MTBF of 450000 hours each has an expected MTBF of about 7500 hours.

(b) RAID 0 (block striping) keeps the data available when one of the disks fails.

(c) Striping the blocks of a file over several disks makes the access of a single random block faster.

(d) RAID 0+1 improves random block reads compared to RAID 1.

(e) Reading the next block of a track sequentially avoids most of the seek and rotation time that a random block access pays.

(f) Non-volatile memory is about 10x slower than DRAM but orders of magnitude faster than SSDs.

---

## 5 Transactions

**12.** Given the schedule depicted in the table, select the correct statements. **[2p]**

| Time | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Tx1 | R(X) | | | | W(X) | | | | | abort | | | | | |
| Tx2 | | | | | | R(X) | | | W(Y) | | | commit | | | |
| Tx3 | | R(Q) | | | | | | | | | W(Q) | | commit | | |
| Tx4 | | | R(Q) | | | | W(Q) | commit | | | | | | | |
| Tx5 | | | | R(Y) | | | | | | | | | | R(Y) | commit |

(a) A dirty read occurs on X for transactions Tx1 and Tx2.

(b) A lost update occurs on Q for transactions Tx3 and Tx4, and it is the value written by Tx3 that is lost.

(c) A non-repeatable read occurs on Y for transaction Tx5.

(d) A dirty read occurs on Q for transactions Tx3 and Tx4.

(e) The schedule is conflict serializable.

(f) Transaction Tx4 is part of a lost update anomaly.

---

**13.** Consider the schedule given below. R(·) and W(·) stand for "Read" and "Write". In the dependency graph, Tx → Ty means that there is a conflict on some item where Tx read or wrote the item before Ty. Mark all correct statements. **[3p]**

| Time | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| T1 | R(A) | | | | W(B) | | | |
| T2 | | | W(A) | | | | R(C) | |
| T3 | | R(B) | | W(C) | | | | |
| T4 | | | | | | R(C) | | W(A) |

(a) The dependency graph contains the edge T1 → T3.

(b) The schedule is conflict serializable.

(c) T3, T1, T2, T4 is the only serial schedule that is conflict equivalent to this schedule.

(d) The serial schedule T1, T3, T2, T4 is conflict equivalent to this schedule.

(e) The dependency graph contains the edge T2 → T4, caused by the writes of both transactions on A.

(f) If T4 executed its R(C) before T3 writes C (all other operations unchanged), the schedule would still be conflict serializable.

---

**14.** Given the lock requests in the table below, mark all correct statements. S(A) is a shared (read) lock and X(A) an exclusive (write) lock on resource A. No lock is released during the time shown. **[2p]**

| Time | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| T1 | S(A) | | | S(B) | | | |
| T2 | | X(B) | | | X(C) | | X(A) |
| T3 | | | S(A) | | | S(C) | |

(a) There is at least one deadlock in the given lock requests.

(b) T3's request S(A) at time 3 has to wait, since T1 already holds a lock on A.

(c) Aborting T1 resolves all deadlocks.

(d) Aborting T2 resolves all deadlocks.

(e) Under conservative 2PL this situation could not have occurred.

(f) Running the transactions under the Read Committed isolation level prevents lost updates.

---

## 6 Indexing

**15.** Assume a primary index of a file, where the file consists of 32768 blocks. Both the file and the index are sorted and the index is 64 times smaller than the file. Select all correct statements regarding single-key lookups. (Reminder: a single-key lookup is the process of finding a certain block/record to fetch from disk.) **[2p]**

(a) We can reduce the search cost by 6 blocks via an index lookup.

(b) We can reduce the search cost by 32256 blocks via an index lookup.

(c) A binary search on the file needs 15 block accesses.

(d) A binary search on the index needs 9 block accesses.

(e) The primary index has one entry per record, i.e. as many entries as the file has records.

(f) Since the index is 64 times smaller, an index lookup is 64 times cheaper than a binary search on the file.

---

**16.** Consider an index using extendible hashing for which: **[4p]**

- Each bucket has a capacity of **2** records.
- The index is completely empty initially with a global depth of 1: the directory entries 0 and 1 each point to their own empty bucket with local depth 1.
- The directory uses the d **most** significant bits of the 6-bit hash value h(k) of each key, e.g. if d = 2 then h(k) = 101100 goes to directory entry 10.
- A full bucket with d' < d is split (d' becomes d' + 1). A full bucket with d' = d first doubles the directory and is then split.

| key | K1 | K2 | K3 | K4 | K5 | K6 | K7 | K8 | K9 |
|---|---|---|---|---|---|---|---|---|---|
| h(k) | 101100 | 010011 | 110001 | 100111 | 011010 | 000101 | 101010 | 010110 | 101111 |

a. Mark all correct statements on what can be observed after we insert the keys K1, K2, K3, K4, K5 in that order. **[2p]**

(a) The global depth d at this point is 2.

(b) The local depth d' of the bucket containing K5 is 2.

(c) A total of one bucket split has occurred.

(d) The index now has four buckets.

(e) Directory entries 00 and 01 point to the same bucket.

(f) The bucket containing K3 is full.

b. We continue by inserting the keys K6, K7, K8, K9 in that order. Mark all correct statements. **[2p]**

(a) The global depth d at this point is 3.

(b) Inserting K6 doubles the directory.

(c) The local depth d' of the bucket containing K6 is 2.

(d) The local depth d' of the bucket containing K9 is 4.

(e) The index now has 7 buckets and 16 directory entries.

(f) Inserting K8 doubles the directory.

---

**17.** Mark all correct statements regarding file indexes. **[2p]**

(a) A primary index has one entry per block of the ordered data file.

(b) A file can have a primary index and a clustering index at the same time.

(c) A secondary index on a unique, non-ordering field is dense.

(d) A hash index is the preferred structure for range queries such as `salary BETWEEN 30000 AND 50000`.

(e) In a B+ tree the data pointers are stored only in the leaves, and the leaves are linked.

(f) Indexes speed up lookups at no extra cost for inserts, updates or storage.

---

## 7 Query Processing and Optimisation

**18.** Assume we use external M-way merge sort to sort a file of B = 3100 pages with M = 8 pages of working memory. Mark all correct statements. **[3p]**

(a) The sort phase produces 388 sorted runs of at most 8 pages; the last run has 4 pages.

(b) Each merge pass merges 8 runs at a time.

(c) After the first merge pass there are 56 runs of at most 56 pages.

(d) Three merge passes are enough to sort the file.

(e) The total I/O cost is 31000 page reads and writes.

(f) After the third merge pass a single sorted run remains.

---

**19.** Estimate the cost (in block I/Os, without writing the result) of an equijoin R ⋈ S with B_R = 2400 pages, B_S = 500 pages and M = 27 buffer pages. There are no indexes and neither relation is sorted unless a statement says so. Mark all correct statements. **[3p]**

(a) A block nested loop join with R as the outer relation costs 50400 I/Os.

(b) A block nested loop join with S as the outer relation costs 500 + 500 · 2400 = 1200500 I/Os.

(c) For the block nested loop join, S as the outer relation is cheaper than R as the outer relation.

(d) A partition hash join costs about 8700 I/Os.

(e) If both relations were already sorted on the join attribute, a sort-merge join would cost about 3 · (B_R + B_S) = 8700 I/Os.

(f) With M = 27 the block nested loop join is cheaper than the partition hash join.

---

**20.** Mark all correct statements regarding query execution. **[3p]**

(a) Predicate pushdown moves a selection below a join, so that it is executed as early as possible.

(b) Projection pushdown keeps only the attributes that later operators need, which shrinks the intermediate results.

(c) Sorting is a non-blocking operator whose output can be streamed tuple by tuple to the next operator.

(d) Selection and projection are non-blocking operators and can be pipelined.

(e) For σ_{a ∧ b}, the predicate that matches more records should be evaluated first.

(f) A selection on a non-ordering attribute of a heap file without indexes can be answered with a binary search.

---

## Answer key

<details><summary>Open after finishing</summary>

| Q | Correct | Pts | | Q | Correct | Pts |
|---|---|---|---|---|---|---|
| 1 | a, d, e | 3 | | 11 | a, e, f | 2 |
| 2 | a, d, f | 2 | | 12 | a, c, f | 2 |
| 3 | a, b, d | 2 | | 13 | b, c, e | 3 |
| 4 | a, c, e | 3 | | 14 | a, d, e | 2 |
| 5 | a, e, f | 2 | | 15 | a, c, d | 2 |
| 6 | a, e, f | 2 | | 16a | a, c, e | 2 |
| 7 | b, c, f | 3 | | 16b | c, d, e | 2 |
| 8 | a, d, e | 2 | | 17 | a, c, e | 2 |
| 9 | b, c, e | 3 | | 18 | a, c, e | 3 |
| 10 | a, d | 2 | | 19 | a, c, d | 3 |
| | | | | 20 | a, b, d | 3 |

Total 50p.

### 1 — (a), (d), (e)

- ✅ (a) Every tuple of R is paired with every tuple of S, so there are |R|·|S| tuples (L2 s.42; E&N 8.2.2).
- ❌ (b) The attributes are concatenated: degree n + m = 3 + 4 = **7**, not 3 · 4 (L2 s.42).
- ❌ (c) "Difference and Cartesian Product are non-commutative" (L2 s.12). With A = {1, 2}, B = {p, q, r}, ⟨1, p⟩ ∈ A × B but ⟨1, p⟩ ∉ B × A.
- ✅ (d) If A = B both sides are the same expression (teacher's non-graded quiz 1 Q11).
- ✅ (e) A × ∅ = ∅ = ∅ × A, so both sides are empty. This is the same idea as the exam's "(A × B) × C = A × (B × C) if either A, B or C is empty".
- ❌ (f) σ_c can only be pushed into one side if all attributes of c come from that side. With c: R.a = S.b, σ_c(R) is not even defined (L8 s.36; E&N 19.1.2).

### 2 — (a), (d), (f)

Checked by brute force over 20 000 random instances.
- ✅ (a) The conjunction is a cascade of selections (L2 s.38; E&N 8.1.1).
- ❌ (b) Intersecting after the projection can create a false match. Take ⟨t2, 1990, Crime, 200⟩ and ⟨t2, 1990, Drama, 400⟩. Both produce ⟨t2, 1990⟩, so it ends up in the intersection, but no single book is a Crime book with more than 300 pages.
- ❌ (c) ∪ implements OR: a 200-page Crime book would be returned.
- ✅ (d) Intersecting whole tuples before projecting gives the AND (L2 s.41).
- ❌ (e) After π_{title,year} the attributes genre and pages no longer exist, so the selection is ill-formed.
- ✅ (f) Without NULLs, "Crime and not pages ≤ 300" = "Crime and pages > 300".

### 3 — (a), (b), (d)

- ✅ (a) ρ only renames (L2 s.40; E&N 8.1.3).
- ✅ (b) This is the cascade of π, valid when L1 ⊆ L2 (E&N 19.1.2). π itself is not commutative.
- ❌ (c) R ∩ S = R − (R − S). The primitives are σ, π, ∪, −, × and ρ (L2 s.36; E&N 8.3.3).
- ✅ (d) This is union compatibility (L2 s.41; E&N 8.2.1).
- ❌ (e) With no common attributes there is no join condition, and R ⋈ S = R × S (L2 s.44; E&N 8.3.2; SKS 4.1.1).
- ❌ (f) π does not distribute over −. R = {(1,x), (2,x)}, S = {(1,y), (2,x)}: π_A(R − S) = {1}, but π_A(R) − π_A(S) = {1,2} − {1,2} = ∅.

### 4 — (a), (c), (e)

Run on the local IMDB copy (sqlite3 with `PRAGMA case_sensitive_like = ON`). The model query in PostgreSQL:

```sql
SELECT t.premiered, COUNT(*)
FROM titles t JOIN ratings r ON t.title_id = r.title_id
WHERE t.type = 'movie'
  AND t.premiered BETWEEN 2000 AND 2009
  AND r.votes >= 200000
GROUP BY t.premiered
ORDER BY COUNT(*) DESC;
-- 2008:15 · 2003:14 · 2004:14 · 2005:14 · 2002:12 · 2006:12 · 2007:10 · 2000:9 · 2009:9 · 2001:8   (sum 117)
```

- ✅ (a) `SELECT COUNT(*) …` without the GROUP BY gives **117**. No movie has exactly 200000 votes, so `>=` and `>` give the same result.
- ❌ (b) BETWEEN is inclusive. The exclusive bounds drop 2000 (9) and 2009 (9) and give **99** (L3 s.25; the student's 1449-vs-1440 mistake in non-graded quiz 1).
- ✅ (c) 2008 has 15, and the runner-up has 14, so there is no tie.
- ❌ (d) `rating >= 8.0` gives **18**. 12 is the count for `rating > 8.0`.
- ✅ (e) `HAVING COUNT(*) > 12` keeps 2003, 2004, 2005 and 2008 = **4** years. HAVING filters groups, WHERE filters rows (L3 s.41; E&N 7.1.8).
- ❌ (f) Without the type filter there are **123** titles: 6 tvSeries also qualify.

### 5 — (a), (e), (f)

Executed in sqlite3 on the table as given.
- ✅ (a) COUNT(*) counts rows (6). COUNT(tip) skips NULLs (4) (L3 s.40; E&N 7.1.7).
- ❌ (b) AVG ignores NULLs: 115 / 4 = **28.75**, not 115 / 6.
- ❌ (c) For km = NULL both comparisons are UNKNOWN, and UNKNOWN OR UNKNOWN = UNKNOWN, so rows 2 and 6 are dropped: result **4** (L3 s.35–39; E&N 7.1.1).
- ❌ (d) SUM(tip) gives eva 50, li 25, omar 40. Only eva has > 40, because 40 > 40 is false.
- ✅ (e) BETWEEN is inclusive: 30, 25, 40 → 3. NULL tips are not counted.
- ✅ (f) km 3 and 2: NOT FALSE = TRUE. km 5 and 7: NOT TRUE = FALSE. km NULL: NOT UNKNOWN = UNKNOWN, so rows 2 and 6 are dropped. Result {1, 4}.

### 6 — (a), (e), (f)

Data can only refute an FD or a key, never prove one (L4 s.30; E&N 14.2).
- ✅ (a) B = 10 → k, k; 20 → m, m; 30 → k, k; 40 → n. No violation.
- ❌ (b) (p, 9) appears in rows 3 and 6.
- ❌ (c) E = 3, 1 and 2 each repeat.
- ❌ (d) D = k occurs with A = p (row 1) and A = r (row 4).
- ✅ (e) (p,10) → 3, 3; (q,20) → 1, 1; (r,30) → 2, 2; (p,40) → 2. No violation.
- ✅ (f) The seven (C, D) pairs (7,k), (7,m), (9,k), (4,k), (9,m), (9,n), (8,k) are all distinct.

### 7 — (b), (c), (f)

Indeed {A, C, K}⁺ yields all of R and no proper subset does (closure computed by script).

```
  {A,C}+ : A → B ⇒ ABC;  BC → D ⇒ ABCD;  D → AE ⇒ ABCDE;  E → G ⇒ ABCDEG   (no K)
  C and K are on no right-hand side ⇒ in every key
  candidate keys: {A,C,K}, {B,C,K}, {C,D,K}
```

- ❌ (a) K is on no right-hand side, so it never enters a closure that does not start with it (L4 s.20–21).
- ✅ (b) An attribute that appears on no right-hand side belongs to every key. C and K are the only such attributes.
- ✅ (c) {A,C,K}⁺ = R. {A,C}, {A,K} and {C,K} do not determine R, so the key is minimal (L4 s.15, s.22).
- ❌ (d) There are **three** keys: {A,C,K}, {B,C,K} and {C,D,K}.
- ❌ (e) {A,B,C,K} is a superkey but not minimal, since {A,C,K} ⊂ it.
- ✅ (f) {B,C}⁺ ⊇ D ⊇ A (via D → A), so BC → A ∈ F⁺ (E&N 15.1).

### 8 — (a), (d), (e)

- ✅ (a) Prime = A, B, C, D, K (the union of the three keys), so the only non-prime attributes are E and G.
- ❌ (b) D → E with D ⊂ {C,D,K} and E non-prime is a partial dependency. This course checks 2NF per candidate key (L4 s.35; graded quiz 2 Q6), and R fails it.
- ❌ (c) The size of the keys is irrelevant, and R is not even in 2NF. The 3NF violations are D → E and E → G (L4 s.37).
- ✅ (d) E is not a superkey and G is non-prime (L4 s.37; E&N 14.4).
- ✅ (e) The common attribute E determines all of R1 (E → G), so the decomposition is lossless (Heath; E&N 15.2; L4 s.26).
- ❌ (f) BCNF ⊂ 3NF, and 3NF forbids transitive dependencies of non-prime attributes on a key (E&N 14.5; SKS 7.3).

### 9 — (b), (c), (e)

Only pin-count = 0 pages can be evicted: candidates **1, 3, 5, 6**. The dirty bit only says whether the page must be flushed first (L5 s.30).

```
  LRU   smallest Last Access : 6 (27)   [2 has 15 but is pinned]
  FIFO  smallest First Access: 5 (9)    [2 has 3 but is pinned]
  Toss  largest  Last Access : 5 (88)   [4 has 96 but is pinned]
  ER    smallest Access Count: 3 (4)    [2 has 2 but is pinned]
  pinned AND dirty           : 4
```

- ❌ (a) Page 2 is pinned (pin-count 2) (L5 s.32, s.40: "Mind that Page 1 cannot be evicted since it is pinned").
- ✅ (b) LRU picks 6 (L5 s.32).
- ✅ (c) FIFO picks 5 (L5 s.38). Its dirty bit is 1, so it is written back before its frame is reused.
- ❌ (d) Page 4 is pinned. Toss Immediately picks page 5 (L5 s.39; E&N 16.3.2).
- ✅ (e) Expected Reuse picks 3 (L5 s.40).
- ❌ (f) Page 1 has pin-count 0, so it *can* be evicted now. The statement describes page 4.

### 10 — (a), (d)

```
  record     = 4 + 24 + 5 + 1 + 4 + 4 + 3 = 45 B
  per record = 45 + 2 (slot)              = 47 B
  n          = ⌊(9000 − 520) / 47⌋ = ⌊8480 / 47⌋ = ⌊180.43⌋ = 180
  check      520 + 180·47 = 8980 ≤ 9000   ·   520 + 181·47 = 9027 > 9000   (20 B left over)
```

- ✅ (a) 180 (L5 s.46–48; exam-lab medicine_inventory question; E&N 16.4; SKS 13.2.2).
- ❌ (b) 188 = ⌊8480/45⌋ forgets the slot references.
- ❌ (c) 191 = ⌊9000/47⌋ forgets the header.
- ✅ (d) A primary index has one entry per data block: ⌈452000 / 180⌉ = ⌈2511.1⌉ = **2512** (L7 s.9; E&N 17.1.1).
- ❌ (e) log₂ N is the cost of a binary search, not the number of entries.
- ❌ (f) The 20 B are left over, but unspanned means that a record is never split across pages (L5 s.47).

### 11 — (a), (e), (f)

- ✅ (a) MTBF' = MTBF / numdisks = 450000 / 60 = **7500 h** (L5 s.16; E&N 16.10.1).
- ❌ (b) RAID 0 has "No Reliability" (L5 s.19).
- ❌ (c) Striping gives "No Gain for random block access", since a single block is on one disk (L5 s.19).
- ❌ (d) RAID 0+1: "Random Block Reads still not improved" (L5 s.20).
- ✅ (e) Sequential access pays little or no seek and rotation for the next block (L5 s.12–13; SKS 12.3).
- ✅ (f) L5 s.56.

### 12 — (a), (c), (f)

Traced by script on the linear order R1(X) R3(Q) R4(Q) R5(Y) W1(X) R2(X) W4(Q) c4 W2(Y) a1 W3(Q) c2 c3 R5(Y) c5.

```
  X : W1(X)@5 → R2(X)@6 → Tx1 aborts @10       ⇒ DIRTY READ (Tx1, Tx2)
  Q : R3@2, R4@3, W4@7 (commit 8), W3@11       ⇒ LOST UPDATE: Tx3 writes from its stale read, Tx4's update is lost
  Y : R5@4, W2@9 (commit 12), R5@14            ⇒ NON-REPEATABLE READ for Tx5
```

- ✅ (a) This is the dirty-read pattern W1 R2 abort1 (L6 s.67; E&N 20.1.3).
- ❌ (b) There is a lost update on Q, but the *Tx4* value is lost. Tx3 overwrites it at time 11 (L6 s.46).
- ✅ (c) Tx2's committed write lands between Tx5's two reads.
- ❌ (d) No transaction reads Q after an uncommitted write. Tx4's W(Q) is committed before Tx3 writes, and Tx3 never re-reads Q.
- ❌ (e) Q gives Tx3 → Tx4 (R3 before W4) and Tx4 → Tx3 (R4 before W3, W4 before W3), which is a cycle (L6 s.42–46).
- ✅ (f) Tx4 is the transaction whose update is lost.

### 13 — (b), (c), (e)

```
  A : R1@1 < W2@3 < W4@8   ⇒ T1→T2, T1→T4, T2→T4
  B : R3@2 < W1@5          ⇒ T3→T1
  C : W3@4 < R4@6, R2@7    ⇒ T3→T4, T3→T2        (R4/R2 do not conflict)
  edges: T3→T1, T3→T2, T3→T4, T1→T2, T1→T4, T2→T4   — acyclic
  topological orders: only T3, T1, T2, T4
```

- ❌ (a) The edge on B goes T3 → T1, because T3 reads B before T1 writes it.
- ✅ (b) The graph is acyclic ⇒ conflict serializable (L6 s.42; E&N 20.5.2).
- ✅ (c) The edges fix a total order, so the topological sort is unique (L6 s.47).
- ❌ (d) T1 before T3 contradicts the edge T3 → T1.
- ✅ (e) W2(A)@3 before W4(A)@8 is a W/W conflict.
- ❌ (f) R4(C) before W3(C) adds T4 → T3, which closes the cycle T3 → T1 → T4 → T3 (checked by script).

### 14 — (a), (d), (e)

```
  t1 T1 S(A) granted        t5 T2 X(C) granted
  t2 T2 X(B) granted        t6 T3 S(C) waits for T2          T3 → T2
  t3 T3 S(A) granted (S/S)  t7 T2 X(A) waits for T1 and T3   T2 → T1, T2 → T3
  t4 T1 S(B) waits for T2   T1 → T2
  wait-for graph: T1 ⇄ T2 and T2 ⇄ T3 — two cycles, both through T2
```

- ✅ (a) The wait-for graph has a cycle (L6 s.64).
- ❌ (b) S/S is compatible, so the lock is granted (L6 s.54).
- ❌ (c) Without T1, T2 ⇄ T3 remains.
- ✅ (d) T2 lies on both cycles. Removing it leaves no cycle (L6 s.65).
- ✅ (e) Conservative 2PL acquires all locks before the transaction starts, which prevents deadlocks (L6 s.61–62; E&N 21.1.3).
- ❌ (f) Read Committed only prevents dirty reads. Lost updates need Repeatable Read (exam-lab isolation table; E&N 20.6; SKS 17.8).

### 15 — (a), (c), (d)

```
  file  : ⌈log₂ 32768⌉ = 15 block accesses
  index : 32768 / 64 = 512 blocks ⇒ ⌈log₂ 512⌉ = 9
  saved : 15 − 9 = 6  (= log₂ 64)
```

- ✅ (a) 6 (L7 s.19–29; the teacher's non-graded quiz 5 Q3 uses the same formula, log₂ 1024 − log₂ 256 = 2).
- ❌ (b) 32768 − 512 = 32256 assumes linear scans, but both are sorted (the student's 767 mistake).
- ✅ (c) 15.
- ✅ (d) 9.
- ❌ (e) A primary index is sparse: one entry per block (L7 s.9).
- ❌ (f) Binary search is logarithmic: 9 vs 15 accesses, not a factor of 64.

### 16 — a: (a), (c), (e) · b: (c), (d), (e)

Traced by script (the same simulator reproduces the official answers of the teacher's graded and non-graded quiz 5). MSB = most significant bits, capacity 2 (L7 s.38–51; E&N 16.8.3).

```
  start d=1   0 → B0 []   1 → B1 []
  K1 1… → B1 [K1]      K2 0… → B0 [K2]      K3 1… → B1 [K1,K3]
  K4 1… → B1 full, d'=d=1 ⇒ DOUBLE d=2, split B1 on 2nd bit:
          10 → [K1 101100, K4 100111] d'=2     11 → [K3 110001] d'=2
  K5 0… → 00,01 → B0 [K2, K5] d'=1
  ── after part a:  d=2 · 3 buckets · 1 split · 00 and 01 share B0

  K6 000101 → 00 → B0 full, d'=1 < 2 ⇒ split only:  00 → [K6] d'=2   01 → [K2,K5] d'=2
  K7 101010 → 10 full, d'=d=2 ⇒ DOUBLE d=3:  100 → [K4] d'=3   101 → [K1,K7] d'=3
  K8 010110 → 010 → [K2,K5] full, d'=2 < 3 ⇒ split only:  010 → [K2,K8] d'=3   011 → [K5] d'=3
  K9 101111 → 101 → [K1,K7] full, d'=d=3 ⇒ DOUBLE d=4:  1010 → [K7] d'=4   1011 → [K1,K9] d'=4
  ── after part b:  d=4 · 16 directory entries · 7 buckets · 5 splits · 3 doublings
     0000–0011 → [K6] d'=2 · 0100–0101 → [K2,K8] d'=3 · 0110–0111 → [K5] d'=3 · 1000–1001 → [K4] d'=3
     1010 → [K7] d'=4 · 1011 → [K1,K9] d'=4 · 1100–1111 → [K3] d'=2
```

Part a.
- ✅ (a) d = 2.
- ❌ (b) K5's bucket was never split: d' = 1 < d, shared by 00 and 01 (L7 s.38).
- ✅ (c) One split (of B1 when K4 arrived).
- ❌ (d) Three buckets. The directory has 2^d = 4 *addresses*, not 4 buckets (L7 s.38).
- ✅ (e) d' = 1 < d = 2 ⇒ two directory entries share the bucket.
- ❌ (f) The K3 bucket holds 1 of 2 records.

Part b.
- ❌ (a) K9 forces the third doubling: d = 4.
- ❌ (b) K6's bucket has d' = 1 < d = 2, so it is split without doubling.
- ✅ (c) d' = 2.
- ✅ (d) d' = 4.
- ✅ (e) 7 buckets, 2⁴ = 16 entries.
- ❌ (f) K8's bucket has d' = 2 < d = 3, so it is split only.

### 17 — (a), (c), (e)

- ✅ (a) Sparse, one block anchor per block (L7 s.9; E&N 17.1.1).
- ❌ (b) Both need the file to be physically ordered on their field, and a file has only one physical order (L7 s.9, s.31; E&N 17.1.2; teacher's graded quiz 5 Q1).
- ✅ (c) "If field is unique then #unique values = # anchoring tuples = # tuples" (L7 s.32; E&N 17.1.3).
- ❌ (d) Hash tables are best for point queries. Ranges need a B+ tree (L7 s.35; teacher's graded quiz 5 Q3).
- ✅ (e) L7 s.80.
- ❌ (f) "Indices consume additional CPU and IO resources (index size)", and insertions and deletions must be reflected in the index (L7 s.30; L7 s.93: B+ tree insert cost 3h + 1).

### 18 — (a), (c), (e)

Sort runs of M = 8 pages, then merge M − 1 = 7 runs at a time (L8 s.22–24; E&N 18.2; SKS 15.4.1).

```
  sort  : ⌈3100/8⌉ = 388 runs × ≤ 8    (last 3100 − 387·8 = 4)
  merge1: ⌈388/7⌉  =  56 runs × ≤ 56   (last 20)
  merge2: ⌈56/7⌉   =   8 runs × ≤ 392  (last 356)
  merge3: ⌈8/7⌉    =   2 runs × ≤ 2744 (last 356)
  merge4: 1 run
  merge passes = ⌈log₇ 388⌉ = 4  ·  cost = 2·B·(1 + 4) = 2·3100·5 = 31000
```

- ✅ (a) 388 runs, last 4.
- ❌ (b) One of the M pages is the output buffer, so merges are 7-way.
- ✅ (c) 56 runs of ≤ 56.
- ❌ (d) ⌈log₈ 388⌉ = 3 is the 8-way mistake. With 7-way merging 4 passes are needed.
- ✅ (e) 31000.
- ❌ (f) After pass 3 there are 2 runs (8 runs merged 7 at a time), so a fourth pass is needed.

### 19 — (a), (c), (d)

M − 2 = 25 buffers hold the outer relation (L8 s.29; E&N 18.4; SKS 15.5.2).

```
  BNLJ R outer : 2400 + ⌈2400/25⌉·500 = 2400 + 96·500 = 50400
  BNLJ S outer :  500 + ⌈500/25⌉·2400 =  500 + 20·2400 = 48500
  hash         : 3·(2400 + 500) = 8700
  sorted merge : 2400 + 500 = 2900
```

- ✅ (a) 50400.
- ❌ (b) This is the plain nested-block formula, which ignores the M − 2 outer buffers. With M = 27 the cost is 48500 (the student's 3600 + 3600·200 mistake in graded quiz 5).
- ✅ (c) 48500 < 50400: the smaller relation is the better outer (L8 s.27).
- ✅ (d) "Cost ~ 3 (BR + BS)" (L8 s.32).
- ❌ (e) If both are already sorted, only the merge phase is needed: B_R + B_S = 2900 (L8 s.31).
- ❌ (f) 48500 > 8700. BNLJ wins only when (almost) everything fits in memory (L8 s.33).

### 20 — (a), (b), (d)

- ✅ (a) L8 s.36; E&N 19.1.
- ✅ (b) L8 s.37.
- ❌ (c) Sorting is blocking: it needs all of its input before it can emit the first tuple (L8 s.11; E&N 18.7).
- ✅ (d) "Non-Blocking - Pipelined … e.g., select, project" (L8 s.11).
- ❌ (e) "relation/index scan on more restrictive selectivity first is preferred" (L8 s.14).
- ❌ (f) A heap file is unordered, so the scan is linear, O(B) (L8 s.12; L5 s.52).

</details>
