# Practice Quiz 3 — Storage: Media, Disks, RAID, Buffer Management & Page Layout

**25 questions · 21 points.** New questions written from lecture 5 (Database Storage), both
textbooks and the existing quiz 3 solutions. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Course conventions used throughout: **decimal KB/MB** (1 KB = 1000 B, 16 KB = 16000 B,
1 MB/s = 10⁶ B/s), `char(n)` = n bytes, `INT` = 4 bytes, `DATE` = 10 bytes.

---

## Reference data

### Table B — buffer pool page table (used by Q19 and Q20)

```
  ┌─────────┬───────────┬───────────┬───────────────┬────────────────┬──────────────┐
  │ PAGE_ID │ pin-count │ dirty bit │ lastaccessed  │ firstloaded    │ access_count │
  ├─────────┼───────────┼───────────┼───────────────┼────────────────┼──────────────┤
  │   10    │     0     │     1     │      210      │       40       │      17      │
  │   11    │     1     │     1     │       95      │        5       │       3      │
  │   12    │     0     │     0     │       88      │       55       │     140      │
  │   13    │     0     │     1     │      305      │       31       │       9      │
  │   14    │     2     │     0     │       60      │       20       │       2      │
  │   15    │     0     │     0     │      150      │       70       │       6      │
  │   16    │     0     │     1     │      120      │        8       │      55      │
  └─────────┴───────────┴───────────┴───────────────┴────────────────┴──────────────┘
  (larger time = more recent)
```

### Disk D (used by Q5 and Q6)

```
  rotation speed      7200 RPM
  average seek time   8 ms
  transfer rate       100 MB/s   (= 100 000 000 B/s)
  block (page) size   8 KB       (= 8000 B, course convention)
  ignore controller overhead
```

---

## Q1. Match each medium to its approximate access latency from the lecture's "Storage 101" pyramid. (1 pt)

```
  Medium                         Latency
  A  CPU registers               p  ~10 ms        (10 000 000 ns)
  B  CPU cache                   q  ~0.5 ns
  C  Main memory (DRAM)          r  ≥ 1 s         (1 000 000 000+ ns)
  D  SSD                         s  ~100 ns
  E  HDD                         t  ~150 µs       (150 000 ns)
  F  Network storage             u  ~7 ns
  G  Magnetic tape               v  ~30 ms        (30 000 000 ns)

  A ___   B ___   C ___   D ___   E ___   F ___   G ___

  Which of A–G are volatile?                          ____________
  How many times slower is an HDD access than DRAM?   ____________ ×
```

---

## Q2. Mark all correct statements about the storage hierarchy. (0.5 pts)

```
[ ]  Primary storage aims at fast random access and is volatile.

[ ]  Secondary storage is the persistence layer; its goal on the slides is high
     throughput, sequential access, and HDDs and SSDs belong to it.

[ ]  Tertiary storage is the archiving layer whose goal is longevity; magnetic
     tapes and glass are examples.

[ ]  An SSD belongs to primary storage since it is electronic and has no moving
     parts.

[ ]  Moving down the hierarchy, both the cost per byte and the capacity decrease.

[ ]  The CPU can operate directly on a tuple stored on secondary storage without
     first copying its page into main memory.
```

---

## Q3. Mark all correct statements about the "new media" from the end of the lecture. (0.5 pts)

```
[ ]  Non-volatile memory (NVM) is roughly 10× slower than DRAM but orders of
     magnitude faster than an SSD.

[ ]  NVM can serve both as persistent storage and for fast random access.

[ ]  NVM can simplify buffer management since a dirty page held in NVM is
     already persisted.

[ ]  Glass storage (Project Silica) suits archiving since it offers fast reads
     but slow writes.

[ ]  Data engraved in glass needs no power to be retained and is expected to last
     centuries or longer, versus decades for magnetic media.

[ ]  Glass is expected to replace DRAM for OLTP working sets.
```

---

## Q4. Disk geometry. (0.5 pts)

Fill in the term (platter, track, sector, cylinder, block):

```
  1  one concentric ring of data on one surface                       ____________
  2  the set of same-radius rings on all surfaces, reachable
     without moving the arm                                           ____________
  3  the smallest PHYSICAL access unit, fixed by the hardware         ____________
  4  the LOGICAL access unit, a group of sectors chosen by the OS
     when the disk is formatted (the course calls it a "page")        ____________
  5  a rigid circular disk, magnetic material on both sides           ____________
```

True or false:

```
  (i)   The DBMS works in blocks rather than sectors because blocks map onto
        memory pages, while the sector size can vary from drive to drive.   ( ) T  ( ) F

  (ii)  Moving from one cylinder to another needs no arm movement since all
        heads are mounted on the same arm.                                    ( ) T  ( ) F
```

---

## Q5. Single random block on Disk D (Reference data). (1 pt)

```
  (a)  time for one full rotation            ____________ ms
  (b)  average rotational latency            ____________ ms
  (c)  transfer time for one 8 KB block      ____________ ms
  (d)  total time for one random block       ____________ ms
  (e)  average rotational latency of a
       15 000 RPM disk                       ____________ ms
```

---

## Q6. Reading 500 blocks from Disk D. (1 pt)

Use the course model: random = every block pays seek + rotation + transfer; sequential
(contiguous blocks) = one seek + one rotational latency, then transfer of each block.

```
  (a)  500 randomly located blocks           ____________ ms
  (b)  500 contiguous blocks                 ____________ ms
  (c)  speed-up of (b) over (a)              ≈ ____________ ×
```

---

## Q7. ⚠️ Mark all correct statements. Read each "since …" clause, not just the claim. (1 pt)

```
[ ]  Sequential access is faster than random access since it reduces the
     data-transfer time of each block.

[ ]  A dedicated log disk speeds up commits since log records are appended
     sequentially, so its arm hardly ever has to seek.

[ ]  The average rotational latency equals one full rotation since, in the worst
     case, the sector has just passed under the head.

[ ]  Seek time usually dominates a random block access since it is the mechanical
     movement of the arm to the right cylinder.

[ ]  Prefetching (read-ahead) speeds up random point lookups since pages are
     loaded before they are requested.

[ ]  Double buffering lets the CPU process page i while page i+1 is being read,
     since disk I/O and CPU work can overlap.

[ ]  An HDD can lose its contents when powered off since the bits are held as
     electrical charge.
```

---

## Q8. Mark all correct statements about SSDs / flash. (0.5 pts)

```
[ ]  A flash page cannot be overwritten in place: it must first be erased, and
     erasing works on a whole erase block containing many pages.

[ ]  Of read, write and erase, erase is the slowest flash operation and read is
     the fastest.

[ ]  Wear levelling spreads erase cycles over all blocks since each block
     survives only a limited number of erases.

[ ]  On an SSD, contiguous placement of pages matters as much as on an HDD since
     a head still has to move between pages.

[ ]  SSDs write faster than they read since every write first lands in a DRAM
     cache.

[ ]  On an update, the flash translation layer writes the logical page to an
     already-erased physical page, remaps it, and marks the old copy deleted.
```

---

## Q9. Match each RAID level to its description. (1 pt)

```
  Level            Description
  A  RAID 0        p  block striping with ONE dedicated parity disk, a write bottleneck
  B  RAID 1        q  block striping, no redundancy at all
  C  RAID 4        r  disks paired into mirrors, then data striped across the pairs
  D  RAID 5        s  two independent redundancy blocks (P + Q) per stripe
  E  RAID 6        t  block striping with the parity block rotated over all disks
  F  RAID 10 (1+0) u  every block written to two disks (mirroring / shadowing)
  G  RAID 0+1      v  two striped sets mirrored against each other; one failed disk
                      takes its whole striped set offline

  A ___   B ___   C ___   D ___   E ___   F ___   G ___
```

---

## Q10. Six 4 TB disks are combined into one array. Fill in the table. (1 pt)

```
  ┌───────────┬──────────────┬───────────────────┬────────────┬──────────────────┐
  │ level     │ usable (TB)  │ disk failures     │ storage    │ disk I/Os for one│
  │           │              │ ALWAYS survived   │ efficiency │ small random     │
  │           │              │                   │            │ block write      │
  ├───────────┼──────────────┼───────────────────┼────────────┼──────────────────┤
  │ RAID 0    │   ______     │     ______        │  ______ %  │     ______       │
  │ RAID 10   │   ______     │     ______        │  ______ %  │     ______       │
  │ RAID 5    │   ______     │     ______        │  ______ %  │     ______       │
  │ RAID 6    │   ______     │     ______        │  ______ %  │     ______       │
  └───────────┴──────────────┴───────────────────┴────────────┴──────────────────┘
```

---

## Q11. Reliability arithmetic. (1 pt)

Each disk has an MTBF (MTTF) of **400 000 hours**.

```
  (a)  8 such disks in RAID 0. Expected time until SOME disk fails:
                                                     ____________ h  (≈ ______ years)

  (b)  A mirrored pair (RAID 1) with mean time to repair MTTR = 20 h.
       Mean time to data loss = MTTF² / (2 · MTTR) = ____________ h
                                                     (≈ ______________ years)
```

(c) ⚠️ An 8-disk RAID 10 is built from the same disks. How often should the operations team
expect to replace a failed disk?

```
( )  About every 50 000 h, because the array still contains 8 disks that each fail
     independently.

( )  About every 400 000 h, since the mirrors protect the data.

( )  About every 800 000 h, since every block exists twice.

( )  Practically never, since the mean time to data loss is hundreds of thousands
     of years.
```

---

## Q12. ⚠️ Mark all correct statements about RAID. Read each "since …" clause. (1 pt)

```
[ ]  A small random write in RAID 5 costs four disk I/Os since the old data block
     and the old parity block must be read before the new data and the new
     parity are written.

[ ]  Striping over 4 disks in RAID 0 quadruples reliability since each disk holds
     only a quarter of the data.

[ ]  RAID 1 halves the latency of a single random block read since each of the
     two disks transfers half of the block.

[ ]  RAID 6 survives two simultaneous disk failures since every stripe carries
     two independent redundancy blocks (P and Q).

[ ]  RAID 4 fell out of use in favour of RAID 5 since its single parity disk must
     be updated on every write and becomes a bottleneck.

[ ]  An 8-disk RAID 10 has an MTBF eight times that of one disk since every
     block exists twice.

[ ]  RAID 5 costs only one disk of extra capacity since the parity block is the
     XOR of the data blocks, so any single lost block can be recomputed.
```

---

## Q13. RAID 5 parity, one stripe of 4-bit blocks. (0.5 pts)

```
  D0 = 1011     D1 = 0110     D2 = 1100     P = ?

  (a)  P = D0 ⊕ D1 ⊕ D2                                = ________
  (b)  the disk holding D1 fails; rebuild D1 from
       the survivors                                   = ________
  (c)  D2 is overwritten with 0101. Using only the old
       parity, the old D2 and the new D2, the new P    = ________
       Which two blocks had to be READ for (c)?          ________ and ________
```

---

## Q14. File organisations. A relation occupies **b = 4096** blocks. (1 pt)

(a) Average number of block reads for an equality search on the unique key:

```
  heap file, the key exists                          ____________
  heap file, the key does NOT exist                  ____________
  sorted file on the key, binary search              ____________
  static hash file on the key, no overflow chains    ____________
```

(b) Pick the best primary organisation for each table (heap, sorted, hashed):

```
  1  click-stream log: millions of appends per hour, read only by nightly full
     scans                                                       ____________
  2  SELECT * FROM product WHERE price BETWEEN 100 AND 200
     (frequent; price is the organising attribute)               ____________
  3  SELECT * FROM session WHERE session_id = ?   (only ever equality)
                                                                 ____________
```

---

## Q15. Blocking factor. (1 pt)

`Employee(emp_id char(9), name char(30), dept char(4), salary INT, hired DATE)`,
fixed-length records, unspanned, block size B = 4 KB (course convention). Use the textbook
formula bfr = ⌊B/R⌋ (no page header, no slots).

```
  record size R                         ____________ B
  blocking factor bfr                   ____________ records / block
  unused bytes per block                ____________ B
  blocks for r = 100 000 employees      ____________
```

---

## Q16. Spanned vs unspanned. (0.5 pts)

Records of **R = 1500 B**, blocks of **B = 4000 B**, **r = 12 000** records. Ignore block
pointers.

```
  unspanned: records per block ______, wasted bytes per block ______,
             blocks needed ______
  spanned:   blocks needed ______
```

When is a spanned organisation **mandatory**?

```
( )  When records are variable-length.
( )  When R > B.
( )  When the file is sorted.
( )  When the slot array is full.
```

---

## Q17. Slotted page capacity. (1 pt)

`Track(isrc char(12), title char(40), artist char(30), duration INT, year INT)`.
Slotted pages of **16 KB**, a **24 B** header and **4 B** slot references, **unspanned**.

```
  tuple size                  ____________ B
  per-record cost             ____________ B
  usable space                ____________ B
  tuples per page             ____________
  verification:  header + n·cost     = ________ ≤ 16000 ?
                 header + (n+1)·cost = ________ > 16000 ?
  free bytes left on a full page      = ________
  pages for 1 000 000 tracks          = ________
```

Could one more 90-byte `Track` fit into the free bytes of a full page? ( ) yes ( ) no — why? ________

---

## Q18. Mark all correct statements about page layouts. (0.5 pts)

```
[ ]  A record ID is (page id, slot number); other structures refer to a record by
     its RID, not by its byte offset.

[ ]  Because references point at the slot, a record can be moved inside its page
     (e.g. during compaction) by updating only that slot's offset.

[ ]  In a slotted page the slot array grows from the header and the records grow
     from the end of the page, with the free space in between.

[ ]  A fixed page array handles variable-length tuples well since every tuple
     gets its own slot offset.

[ ]  Deleting a record from a slotted page forces every later record on the page
     to get a new RID.

[ ]  A log-structured page array suits read-heavy workloads since every tuple is
     stored exactly once, in its latest version.

[ ]  BLOB/CLOB values are kept separately, and the tuple's page stores a pointer
     to them.
```

---

## Q19. Using Table B, give the victim page under each policy and whether evicting it costs a write. (1 pt)

```
  policy                             victim     write-back needed?
  FIFO                               ______     ( ) yes ( ) no
  LRU                                ______     ( ) yes ( ) no
  MRU / toss-immediate               ______     ( ) yes ( ) no
  Expected reuse (least accesses)    ______     ( ) yes ( ) no
```

---

## Q20. Table B again. (0.5 pts)

(a) Select the option representing all pages that **cannot be evicted right now** but
**must eventually be flushed** to disk.

```
( )  Page 11
( )  Page 14
( )  Pages 11 and 14
( )  Pages 10, 13 and 16
( )  Pages 10, 11, 13 and 16
```

(b) List every page whose eviction, if chosen now, would cost a disk write. ____________

(c) True or false: "If every frame has pin-count > 0, the buffer manager evicts the frame
with the lowest pin-count." ( ) T ( ) F

---

## Q21. LRU vs FIFO simulation. (1 pt)

3 frames, initially empty. Reference string (positions numbered 1–12):

```
  #    1  2  3  4  5  6  7  8  9  10 11 12
  ref  4  7  4  1  9  4  2  9  7  4  9  4
```

```
                                         LRU        FIFO
  number of hits                         ______     ______
  number of misses                       ______     ______
  page evicted at position 9 (ref 7)     ______     ______
  frame contents after position 12       ______     ______
```

---

## Q22. Clock simulation. (1 pt)

4 frames arranged in a circle F0 → F1 → F2 → F3 → F0. Current state, hand at **F0**:

```
  F0: page 10, ref 1     F1: page 11, ref 0     F2: page 12, ref 1     F3: page 13, ref 1
```

Rules (as on the slides and in E&N 16.3.2): on a **hit**, set the page's ref bit to 1; the
hand does not move. On a **miss**, look at the frame under the hand: if its bit is 1, clear
it to 0 and advance; if it is 0, evict that page, load the new page with ref bit 1, and
advance the hand one frame.

Reference string: **14, 12, 15, 10, 16**

```
  ref    hit / miss    evicted page
  14     ______        ______
  12     ______        ______
  15     ______        ______
  10     ______        ______
  16     ______        ______

  final:  F0 ____(_)   F1 ____(_)   F2 ____(_)   F3 ____(_)    hand at ____
```

---

## Q23. Sequential flooding. (1 pt)

A query scans a 5-page table three times in a row (e.g. the inner relation of a nested-loop
join): `1 2 3 4 5 1 2 3 4 5 1 2 3 4 5`. The buffer pool has **4 frames**, initially empty.

```
  hits under LRU     ______        hits under MRU     ______
```

Mark all correct statements:

```
[ ]  Under LRU, every miss evicts exactly the page the scan will need soonest.

[ ]  With LRU, this repeated scan gets zero hits for any pool smaller than the
     5-page table.

[ ]  MRU wins here since the most recently read page is the one needed furthest
     in the future.

[ ]  Clock avoids sequential flooding since it uses reference bits instead of
     timestamps.
```

---

## Q24. NSM, DSM and PAX. (1 pt)

(a) Match each workload to the storage model that suits it best (NSM, DSM, PAX):

```
  1  thousands of  SELECT * FROM orders WHERE order_id = ?  per second, plus
     single-row INSERT/UPDATE                                         ________
  2  SELECT country, AVG(age) FROM users GROUP BY country  over 500 M rows,
     nightly bulk loads, no updates                                   ________
  3  a whole tuple must still cost one page read, but scans of one attribute
     inside the page should be cache-friendly                         ________
```

(b) Mark all correct statements:

```
[ ]  In DSM, reconstructing one full tuple touches one page per attribute.

[ ]  PAX keeps all attributes of a group of tuples in one page, but stores each
     attribute's values together in its own mini-page.

[ ]  DSM compresses better since each page holds values of a single attribute
     and type.

[ ]  NSM is preferred for OLAP since an aggregate reads whole tuples anyway.

[ ]  PAX reads fewer disk pages than NSM for a single-column scan.
```

---

## Q25. The course's DBMS storage architecture. (1 pt)

(a) Fill in the blanks:

```
   ┌──────────────────────────────┐
   │  (1) _______________________ │     asks for pages by page id
   └──────────────┬───────────────┘
                  │  fetch / pin / unpin page
   ┌──────────────▼───────────────┐     VOLATILE memory:
   │  (2) _______________________ │     frame array + page table
   └──────────────┬───────────────┘     (pin-count, dirty bit)
                  │  read / write pages  (IO)
   ┌──────────────▼───────────────┐     NON-VOLATILE storage:
   │  (3) _______________________ │     database files of pages
   └──────────────────────────────┘

   Query execution time ≈ (4) ________ time, so the DBMS aims to minimise it.
```

(b) Why do disk-oriented DBMSs manage their own buffer pool instead of relying on OS virtual
memory (mmap)? Mark all correct reasons.

```
[ ]  The OS is agnostic of the DBMS's page access patterns.

[ ]  The DBMS can prefetch better because it knows which pages the query plan
     needs next.

[ ]  The DBMS knows which thread is using which page, so it can apply a better
     replacement policy.

[ ]  OS virtual memory cannot write pages back to disk at all.

[ ]  Disk-oriented DBMSs mostly use mmap anyway since it is faster than a buffer
     manager.
```

---
---

## Answer sheet

```
  Q1  A__ B__ C__ D__ E__ F__ G__ · volatile ____ · ratio ____
  Q2  ____________________        Q14 (a) ____ ____ ____ ____  (b) ____ ____ ____
  Q3  ____________________        Q15 R ____ bfr ____ unused ____ b ____
  Q4  1__ 2__ 3__ 4__ 5__ i__ ii__ Q16 ____ ____ ____ · spanned ____ · ( ) ____
  Q5  (a)____ (b)____ (c)____ (d)____ (e)____
  Q6  (a)____ (b)____ (c)____     Q17 ____ ____ ____ n=____ free ____ pages ____
  Q7  ____________________        Q18 ____________________
  Q8  ____________________        Q19 FIFO ____ LRU ____ MRU ____ ER ____
  Q9  A__ B__ C__ D__ E__ F__ G__ Q20 (a)____ (b)____ (c)____
  Q10 table                       Q21 LRU ____/____  FIFO ____/____  #9 ____/____
  Q11 (a)____ (b)____ (c)____     Q22 ____ ____ ____ ____ ____ · final ____
  Q12 ____________________        Q23 LRU ____ MRU ____ · ____________
  Q13 (a)____ (b)____ (c)____     Q24 (a) 1__ 2__ 3__  (b) ____________
                                  Q25 (1)____ (2)____ (3)____ (4)____ (b)____
```

---

## Coverage

| Q | Concept | Lecture 5 slides | E&N § | SKS § | Note |
|---|---|---|---|---|---|
| 1 | memory hierarchy, latencies, volatility | 6–8 "Storage 101" | 16.1.1 (Table 16.1) | 12.1 | latencies are the slide's, not the books' |
| 2 | primary / secondary / tertiary goals | 9 "Storage hierarchy" | 16.1 | 12.1 | |
| 3 | NVM, glass (Project Silica) | 55–59 | 16.1.1 (flash only) | 12.4 Note 12.1, 13.1 (storage class memory) | glass is slides-only |
| 4 | platters, tracks, sectors, cylinders, blocks | 10–11 | 16.2.1 | 12.3.1 | slides: sector 1–8 KB; books: 512 B |
| 5 | access time = seek + rotation + transfer | 12 | 16.2.1 | 12.3.2 | |
| 6 | random vs sequential N blocks | 13 | 16.2.1 | 12.3.2 | |
| 7 | disk cost model, log disk, buffering, prefetch | 12–15 | 16.2.2, 16.3 | 12.6, 13.5.3 | ⚠️ "since" clauses |
| 8 | SSD / flash: erase blocks, wear levelling, FTL | 15 (writes on flash) | 16.2.3 | 12.4 | |
| 9 | RAID 0, 1, 4, 5, 6, 10, 0+1 | 18–21 | 16.10.3 | 12.5.3 | |
| 10 | RAID capacity, fault tolerance, small-write penalty | 19–21 | 16.10 | 12.5.3, 12.5.5 | |
| 11 | array MTBF, MTTDL = MTTF²/(2·MTTR) | 16, 18 | 16.10.1 | 12.5.1 | ⚠️ (c) "since" options |
| 12 | RAID performance / reliability claims | 16–21 | 16.10 | 12.5 | ⚠️ variant of graded Q6 |
| 13 | parity XOR, rebuild, parity update | 21 | 16.10.1 | 12.5.3 | |
| 14 | heap / sorted / hashed costs | 51–53 | 16.6–16.8 (Table 16.3) | 13.3.1–13.3.2, 14.5 | hashed file is from the books |
| 15 | fixed-length records, bfr, blocks | 43 | 16.4.2–16.4.3 | 13.2.1 | |
| 16 | spanned vs unspanned, overflow | 47 | 16.4.3 | 13.2 (unspanned only) | |
| 17 | slotted page capacity (16 KB = 16000 B) | 46, 48–49 | 16.4 + IV1351 notes | 13.2.2 | |
| 18 | slotted pages, RIDs, fixed / log-structured arrays, BLOBs | 44–47, 50 | 16.4.1 | 13.2.2–13.2.3 | |
| 19 | FIFO / LRU / MRU / expected-reuse victims | 30–40 | 16.3.2 | 13.5.2 | pinned extremes as traps |
| 20 | pin-count vs dirty bit, all-pinned case | 27, 30 | 16.3.1 | 13.5.1 | |
| 21 | LRU and FIFO reference-string simulation | 32, 38 | 16.3.2 | 13.5.2 | |
| 22 | Clock simulation | 33–36 | 16.3.2 | — | SKS does not cover Clock |
| 23 | sequential flooding, MRU vs LRU | 37, 39 | 16.3.2 | 13.5.2 (nested-loop join) | |
| 24 | NSM vs DSM vs PAX, OLTP vs OLAP | 42, 54 | 16.9.2 (mention) | 13.6 | PAX is not on the slides |
| 25 | DBMS storage architecture, why not mmap | 4–5, 22, 28–29 | 16.3.1 | 13.1, 13.5.1 | |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — Latency pyramid

**Answer:** A–q, B–u, C–s, D–t, E–p, F–v, G–r. Volatile: **A, B, C**. HDD vs DRAM:
10 000 000 ns / 100 ns = **100 000 ×**.

```
  registers  0.5 ns  ┐
  cache      7 ns    │ VOLATILE ── all data lost on power off
  DRAM       100 ns  ┘
  ─────────────────────────────── volatility line
  SSD        150 µs  ┐
  HDD        10 ms   │ NON-VOLATILE ── data remain in the medium
  network    30 ms   │
  tape       1 s+    ┘
```

Price per byte falls and latency grows as you go down. The textbooks give other numbers
(E&N Table 16.1: DRAM 30 ns, SSD 50 µs, disk 10 ms). On a quiz, use the slide values.

### Q2 — Storage hierarchy

**Answer:** statements 1, 2, 3.

- ✅ Primary: "Goal: Fast Random Access · Volatile, Electronic Storage" (slide 9).
- ✅ Secondary: "persistence layer · Goal: High Throughput, Sequential Access", HDD and SSD.
  (The slide files SSDs under "magnetic storage". They are really flash, but they do belong
  to the secondary layer.)
- ✅ Tertiary: "archiving layer · Goal: Longevity · magnetic tapes, glass".
- ✗ SSD in primary storage: being electronic does not make it primary. It is non-volatile
  and sits below the volatility line, so it is secondary storage. The "since" clause
  describes the device correctly, but the conclusion does not follow.
- ✗ Cost per byte goes **down** but capacity goes **up**. Tape is cheap and huge.
- ✗ The CPU only works on primary storage. A page is copied into a buffer frame first
  (E&N 16.1).

### Q3 — NVM and glass

**Answer:** statements 1, 2, 3, 5.

- ✅ / ✅ / ✅ Slide 56: NVM "can be used for persistence as well as fast random access,
  orders of magnitude faster than SSDs, 10x slower than RAM … can simplify buffer management
  (dirty pages are now persisted) as well as fault tolerance".
- ✗ Glass is the **reverse**: "high-throughput writes (voxels of bits in glass) · slower
  reads: laser scanning, image analysis, decoding". Random reads may still beat tape.
- ✅ "Sustainability: no power necessary · Longevity: centuries (10k years) vs decades
  (magnetic)".
- ✗ Glass is a tertiary, archiving medium. Its reads are far too slow for a working set.

### Q4 — Disk geometry

**Answer:** 1 track · 2 cylinder · 3 sector · 4 block · 5 platter · (i) **T** · (ii) **F**.

```
  platter ── surface ── track ── sector           (physical)
  cylinder = track t on every surface             (no arm move inside it)
  block / page = k sectors, fixed at FORMAT time  (logical)
```

- (i) True. Slide 11: "Why Blocks: Blocks map to memory pages seamlessly (sector size can
  vary per hdd)".
- (ii) False. The heads do move together, but that is exactly why switching **cylinder**
  requires a seek. Only data inside one cylinder is reachable without one.

The slides give a sector size of 1–8 KB. Both textbooks say a sector is typically 512 B.
Either way the block is a multiple of the sector and is chosen at format time.

### Q5 — One random block

**Answer:** (a) **8.333 ms** · (b) **4.167 ms** · (c) **0.08 ms** · (d) **≈ 12.25 ms**
(12.247) · (e) **2 ms**.

```
  (a) 60 s / 7200 = 0.008333 s = 8.333 ms per rotation
  (b) average latency = half a rotation = 8.333 / 2 = 4.167 ms
  (c) 8000 B / 100 000 000 B/s = 0.00008 s = 0.08 ms
  (d) 8 + 4.167 + 0.08 = 12.247 ms         ◄── seek dominates, transfer is tiny
  (e) 60 / 15000 = 4 ms per rotation → 2 ms average
```

Typical slips: using a full rotation (8.33 ms) instead of half, or 8192 B instead of the
course's 8000 B. With 8192 B the transfer time would be 0.08192 ms. The difference is small
here, but it changes the answers on capacity questions.

### Q6 — Random vs sequential

**Answer:** (a) **≈ 6123 ms** (6.12 s) · (b) **≈ 52.17 ms** · (c) **≈ 117 ×**.

```
  random:     500 × (8 + 4.167 + 0.08) = 500 × 12.247   = 6123.3 ms
  sequential: 8 + 4.167 + 500 × 0.08   = 12.167 + 40    =   52.17 ms
  ratio:      6123.3 / 52.17                            ≈  117
```

The transfer component (40 ms) is the **same** in both cases. Sequential access wins because
it pays the seek and rotation once instead of 500 times. Forgetting the one initial seek and
rotation (answering 40 ms) is the common slip.

### Q7 — ⚠️ Disk claims with "since"

**Answer:** statements 2, 4, 6 (three of seven).

- ✗ Sequential reads have the **same** transfer time per block. What they save is the seek
  and rotation (Q6). This is the inversion that appeared in non-graded Q1.
- ✅ Log disk (slide 15, E&N 16.2.2 technique 5): sequential appends on their own spindle,
  so there are no seeks between log writes.
- ✗ One full rotation is the **worst** case. The average is half a rotation. The claim is
  wrong, and the "since" clause describes the worst case, not the average.
- ✅ Seek time is mechanical arm movement: 10–20 ms + 2 ms start/stop on slide 12.
- ✗ Read-ahead fetches the **next** pages, which helps scans. For random point lookups the
  prefetched pages are usually useless (SKS 12.6: "not very useful for random access").
- ✅ Double buffering (slide 14, E&N 16.3): overlap of CPU processing and I/O.
- ✗ An HDD stores bits as magnetisation, so it is non-volatile. Both the claim and its
  reason are false.

### Q8 — SSD / flash

**Answer:** statements 1, 2, 3, 6.

```
  read page   20–100 µs     ◄── fastest
  write page  ~100 µs
  erase block 2–5 ms        ◄── slowest; erase block = 128–256 pages
  erase limit ~10^5–10^6 cycles per block                (SKS 12.4)
```

- ✅ No in-place overwrite. Erase is done per erase block.
- ✅ Erase is the slowest operation and read the fastest, which is the read/write asymmetry.
- ✅ Wear levelling exists because erase cycles are limited.
- ✗ An SSD has no head. Any address is directly reachable, so contiguity matters far less
  (E&N 16.2.3). Slide 15 still batches and sorts writes for flash, but that is about
  erase/write cost, not head movement.
- ✗ Writes are slower than reads, and the "DRAM cache" reason is invented.
- ✅ Flash translation layer: remap, mark the old page deleted, garbage-collect later.

### Q9 — RAID levels

**Answer:** A–q, B–u, C–p, D–t, E–s, F–r, G–v.

```
  RAID 0   A1 A2 | A3 A4            stripe, no copy
  RAID 1   A  | A                   mirror
  RAID 4   D D D | P P P            parity on ONE disk ──► write hot-spot
  RAID 5   D D P / D P D / P D D    parity rotates
  RAID 6   D D P Q / ...            two redundancy blocks per stripe
  RAID 10  (A|A) (B|B) striped      mirror first, then stripe
  RAID 0+1 (A B) | (A B)            stripe first, then mirror
```

The slides say RAID 2–4 are deprecated. SKS (fn. 5) explains why 0+1 is weaker than 10
under failure: one dead disk idles its whole striped half.

### Q10 — Six 4 TB disks

**Answer:**

```
  level    usable   survives   efficiency   small write I/Os
  RAID 0   24 TB    0          100 %        1  (write the block)
  RAID 10  12 TB    1          50 %         2  (write both mirrors)
  RAID 5   20 TB    1          83.3 %       4  (read D, read P, write D, write P)
  RAID 6   16 TB    2          66.7 %       6  (read D, P, Q; write D, P, Q)
```

- RAID 10: 3 mirrored pairs give 6 × 4 / 2 = 12 TB. It can survive up to 3 failures if each
  hits a different pair, but two failures in the **same** pair lose data, so only 1 is
  guaranteed.
- RAID 5: one disk's worth of parity, (6 − 1) × 4 = 20 TB, 5/6 = 83.3 %.
- RAID 6: two disks' worth, (6 − 2) × 4 = 16 TB, 4/6 = 66.7 %.
- The RAID 5 small-write penalty is from SKS 12.5.5. The RAID 6 count of 6 follows the same
  read-modify-write logic with a second parity block. The textbooks do not state it.

### Q11 — MTBF and MTTDL

**Answer:** (a) **50 000 h** (≈ 5.7 years) · (b) **4 × 10⁹ h** (≈ 456 621 years) · (c)
**about every 50 000 h**.

```
  (a) MTBF(array) = MTBF / n = 400 000 / 8 = 50 000 h;  50 000 / 8760 ≈ 5.71 years
  (b) MTTDL = 400 000² / (2 × 20) = 1.6·10¹¹ / 40 = 4·10⁹ h
            4·10⁹ / 8760 ≈ 456 621 years
```

(c) ⚠️ The data is protected, but the hardware is not. Eight disks still produce a failure
about every 400 000 / 8 = 50 000 h. Redundancy raises the **mean time to data loss**, not the
rate at which disks die.

- ✗ 400 000 h: "the mirrors protect the data" is true, but it answers a different question.
- ✗ 800 000 h: "every block exists twice" doubles nothing about disk failures.
- ✗ "Practically never": that is the MTTDL, which is time to data loss, not time to the
  next disk replacement.

The slide wording "MTBF increases by number of disks (~MTBF' = MTBF / numdisks)" means
**failures** increase. The formula divides.

### Q12 — ⚠️ RAID claims with "since"

**Answer:** statements 1, 4, 5, 7 (four of seven).

- ✅ RAID 5 small write: 2 reads + 2 writes, with P_new = P_old ⊕ D_old ⊕ D_new (SKS 12.5.5).
- ✗ RAID 0 has "No Reliability" (slide 19). The MTBF becomes MTBF/4, and losing any one disk
  loses the array. The "quarter of the data" reason is true but argues the wrong way, the same
  trap as graded Q6 statement 1.
- ✗ Each mirror holds the **whole** block. RAID 1 gives "Faster Reads from disk with lowest
  seek/rot." but "No Gain for random block access" (slide 19). A single read never splits
  across mirrors.
- ✅ RAID 6 uses P + Q (Reed–Solomon) and survives two failures.
- ✅ RAID 4 has a dedicated parity disk, so every write hits it (SKS fn. 6). The slides list
  2–4 as deprecated.
- ✗ MTBF(array) = MTBF / 8, not × 8. Duplication raises MTTDL, not MTBF (compare Q11 c).
- ✅ Parity costs one disk of capacity instead of half the disks, and XOR rebuilds any one
  lost block (slide 21: "no need to duplicate all data").

### Q13 — Parity XOR

**Answer:** (a) **0001** · (b) **0110** · (c) **1000**, after reading **old D2** and
**old P**.

```
  (a)  1011 ⊕ 0110 = 1101;  1101 ⊕ 1100 = 0001        P = 0001
  (b)  D0 ⊕ D2 ⊕ P = 1011 ⊕ 1100 ⊕ 0001
                   = 0111 ⊕ 0001 = 0110               = old D1 ✓
  (c)  P_new = P_old ⊕ D2_old ⊕ D2_new
             = 0001 ⊕ 1100 ⊕ 0101 = 1101 ⊕ 0101 = 1000
       check: D0 ⊕ D1 ⊕ D2_new = 1011 ⊕ 0110 ⊕ 0101 = 1000 ✓
```

Reading old D2 and old P, then writing new D2 and new P, gives the four I/Os from Q10/Q12.

### Q14 — File organisations

**Answer:** (a) **2048 · 4096 · 12 · 1** · (b) 1 **heap**, 2 **sorted**, 3 **hashed**.

```
                         heap            sorted                 hashed
  equality on key        b/2 = 2048      ⌈log2 4096⌉ = 12       ≈ 1 (+ overflow)
                         b = 4096 if
                         not found
  range on key           b (full scan)   log2 b + matching      b (no order)
  insert                 O(1): last      slides: O(log B)       hash → bucket,
                         page + offset   E&N: expensive, shift   1 read + 1 write
                         known           ~half the blocks
  delete                 O(B) find +     O(log B) + marker /     ≈ 1
                         marker          reorganise
```

- Heap: "Ultra Fast inserts … O(1) · Slow Reads … O(B) · Slow Deletes O(B)" (slide 52). A
  missing key forces a scan of all b blocks.
- Sorted: binary search on blocks costs log2 b (E&N Table 16.3). The slides call
  writes/deletes O(log B), counting only the search. E&N points out that an insert into a
  truly sorted file shifts records, on average rewriting half the blocks, which is why
  overflow files exist.
- Hashed (E&N 16.8; not a separate file type on lecture 5's slides): about one block for
  equality on the hash key, no help for ranges.
- (b) Append-heavy and scan-only means heap. A range query on the organising attribute means
  sorted. Pure equality means hashed.

### Q15 — Blocking factor

**Answer:** R = **57 B** · bfr = **70** · unused = **10 B** · b = **1429** blocks.

```
  R   = 9 + 30 + 4 + 4 + 10 = 57 B
  bfr = ⌊4000 / 57⌋ = ⌊70.18⌋ = 70
  unused = 4000 − 70 × 57 = 4000 − 3990 = 10 B
  b   = ⌈100 000 / 70⌉ = ⌈1428.6⌉ = 1429
```

Floor for records per block (unspanned), ceiling for the number of blocks. Using 4096 B gives
bfr 71 and 1409 blocks. That would be right under binary KB, but this course uses decimal KB.
The lecture's own example: ⌊1000/36⌋ = 27 tuples per 1 KB page.

### Q16 — Spanned vs unspanned

**Answer:** unspanned **2** per block, **1000 B** wasted, **6000** blocks · spanned **4500**
blocks · mandatory **when R > B**.

```
  unspanned: ⌊4000/1500⌋ = 2;  4000 − 3000 = 1000 B wasted (25 %)
             ⌈12 000 / 2⌉ = 6000 blocks
  spanned:   ⌈12 000 × 1500 / 4000⌉ = ⌈4500⌉ = 4500 blocks  (avg 2.67 records/block)
```

- ✗ Variable length: such records can still be unspanned (slotted pages).
- ✅ If R > B, no block can hold the record, so it must span, with a pointer to the rest
  (E&N 16.4.3).
- ✗ Sorting has nothing to do with spanning.
- ✗ A full slot array means a new page is used. The lecture says that under unspanned
  organisation "New Page is used and complete tuple is added there".

### Q17 — Slotted page capacity

**Answer:** tuple **90 B** · cost **94 B** · usable **15 976 B** · **169** tuples · checks
**15 910** / **16 004** · free **90 B** · **5918** pages · one more? **No**.

```
  tuple   = 12 + 40 + 30 + 4 + 4        = 90 B
  cost    = 90 + 4 (slot)               = 94 B
  usable  = 16000 − 24                  = 15 976 B
  n       = ⌊15 976 / 94⌋ = ⌊169.96⌋    = 169

  24 + 169 × 94 = 15 910 ≤ 16 000 ✓
  24 + 170 × 94 = 16 004 > 16 000 ✗
  free = 16 000 − 15 910 = 90 B
  pages = ⌈1 000 000 / 169⌉ = ⌈5917.2⌉ = 5918
```

```
  ┌────────┬───────────────┬────────┬──────────────────────────┐
  │ header │ 169 slots     │  free  │ 169 records              │
  │  24 B  │ 676 B         │  90 B  │ 15 210 B                 │
  └────────┴───────────────┴────────┴──────────────────────────┘
```

The 90 free bytes would hold the record but not its 4-byte slot, so the 170th tuple does
**not** fit. 169.96 is very close to 170, and rounding up is the trap. Others: forgetting
the slot gives ⌊15976/90⌋ = 177; using 16384 B gives 174; forgetting the header gives 170.

### Q18 — Page layouts

**Answer:** statements 1, 2, 3, 7.

- ✅ RID = (page, slot).
- ✅ That is the whole point of the slot indirection (SKS 13.2.2: pointers must go to the
  header entry). Records can be compacted without breaking references.
- ✅ "Slots contain offsets to tuples (from page end)" (slide 46): the two areas grow towards
  each other.
- ✗ A fixed page array has **no** slots. Deletions leave holes, and variable-size tuples do
  not fit its fixed positions (slide 45). Those two problems are why slotted pages exist.
- ✗ Deletion "just empties the slot" (slide 46). Other records keep their slot numbers and
  so their RIDs.
- ✗ Log-structured arrays are "best for append/write workloads". Reads must "reconstruct"
  tuples backwards, and older versions are deleted only on compaction (slide 50). Both the
  claim and the reason are wrong.
- ✅ "BLOB/CLOB types are kept separately and tuple Page points to it" (slide 47).

### Q19 — Policies on Table B

**Answer:** FIFO **16** (yes) · LRU **12** (no) · MRU **13** (yes) · expected reuse
**15** (no).

```
  Step 1: strike pinned pages 11 (pin 1) and 14 (pin 2)
          candidates = 10, 12, 13, 15, 16

  FIFO  min firstloaded : 16 (8)    10 (40) 13 (31) 12 (55) 15 (70)  → 16, dirty → write
  LRU   min lastaccessed: 12 (88)   16 (120) 15 (150) 10 (210) 13 (305) → 12, clean
  MRU   max lastaccessed: 13 (305)                                      → 13, dirty → write
  ER    min access_count: 15 (6)    13 (9) 10 (17) 16 (55) 12 (140)     → 15, clean
```

Traps: page 11 has the smallest firstloaded (5), so it would be the FIFO answer if you
forgot the pin. Page 14 has the smallest lastaccessed (60) and access_count (2), so it would
be the LRU and ER answer. Both are pinned. The dirty bit only decides the write-back.

### Q20 — Pin-count vs dirty bit

**Answer:** (a) **Page 11** · (b) **10, 13, 16** · (c) **F**.

```
  pinned = {11, 14}     dirty = {10, 11, 13, 16}     pinned ∩ dirty = {11}
```

- (a) Page 14 is pinned but clean. 10, 13 and 16 are dirty but evictable. Pages
  10, 11, 13, 16 is the union trap from graded Q4.
- (b) Unpinned and dirty: 10, 13, 16.
- (c) A pinned page is never evicted, whatever its pin-count. If no frame is unpinned, the
  request waits, or the transaction may be aborted (E&N 16.3.1). SKS warns that pinning
  everything halts processing.

### Q21 — LRU vs FIFO trace

**Answer:** LRU **5 hits / 7 misses**, FIFO **3 hits / 9 misses**. At position 9, LRU evicts
**4** and FIFO evicts **9**. Final frames: LRU {7, 9, 4}, FIFO {7, 9, 4}.

```
  LRU (evict smallest last-use time)
  #  ref  result  evict  frames      last-use before eviction
  1   4   M        –     4
  2   7   M        –     4 7
  3   4   H              4 7
  4   1   M        –     4 7 1
  5   9   M        7     4 9 1       4@3  7@2  1@4  → 7
  6   4   H              4 9 1
  7   2   M        1     4 9 2       4@6  9@5  1@4  → 1
  8   9   H              4 9 2
  9   7   M        4     7 9 2       4@6  9@8  2@7  → 4   ◄
 10   4   M        2     7 9 4       7@9  9@8  2@7  → 2
 11   9   H              7 9 4
 12   4   H              7 9 4                hits at 3,6,8,11,12 = 5

  FIFO (evict earliest loaded)
  #  ref  result  evict  frames      load times before eviction
  1   4   M        –     4
  2   7   M        –     4 7
  3   4   H              4 7
  4   1   M        –     4 7 1
  5   9   M        4     9 7 1       4@1  7@2  1@4  → 4
  6   4   M        7     9 4 1       7@2  1@4  9@5  → 7
  7   2   M        1     9 4 2       1@4  9@5  4@6  → 1
  8   9   H              9 4 2
  9   7   M        9     7 4 2       9@5  4@6  2@7  → 9   ◄
 10   4   H              7 4 2
 11   9   M        4     7 9 2       4@6  2@7  7@9  → 4
 12   4   M        2     7 9 4                hits at 3,8,10 = 3
```

FIFO throws out page 4 at position 5 even though it is the most popular page. That is the
slide's warning: FIFO is "problematic for very popular pages". A hit refreshes LRU's
timestamp but never FIFO's load time.

### Q22 — Clock trace

**Answer:** 14 miss (evict **11**) · 12 **hit** · 15 miss (evict **10**) · 10 miss (evict
**12**) · 16 miss (evict **13**). Final: F0 **15(1)**, F1 **14(0)**, F2 **10(1)**, F3
**16(1)**, hand at **F0**.

```
  start   F0 10(1)  F1 11(0)  F2 12(1)  F3 13(1)   hand F0

  14  F0 10:1→0, F1 11:0 → evict 11, load 14(1)       hand F2
      F0 10(0)  F1 14(1)  F2 12(1)  F3 13(1)
  12  hit, bit already 1                              hand F2
  15  F2 12:1→0, F3 13:1→0, F0 10:0 → evict 10        hand F1
      F0 15(1)  F1 14(1)  F2 12(0)  F3 13(0)
  10  F1 14:1→0, F2 12:0 → evict 12, load 10(1)       hand F3
      F0 15(1)  F1 14(0)  F2 10(1)  F3 13(0)
  16  F3 13:0 → evict 13, load 16(1)                  hand F0
      F0 15(1)  F1 14(0)  F2 10(1)  F3 16(1)
```

Page 10 is evicted at ref 15 and is needed again right after. Clock only gives a page one
"second chance" per sweep, so it approximates LRU without timestamps. The slide example
works the same way: page 1's bit goes 1 → 0, then page 4 (bit 0) is replaced by page 5 with
bit 1.

### Q23 — Sequential flooding

**Answer:** LRU **0** hits · MRU **8** hits. Statements 1, 2, 3 are correct.

```
  MRU, 4 frames
  1 2 3 4    M M M M        frames 1 2 3 4
  5          M  evict 4     1 2 3 5
  1 2 3      H H H
  4          M  evict 3     1 2 4 5
  5 1 2      H H H
  3          M  evict 2     1 3 4 5
  4 5        H H            hits = 3 + 3 + 2 = 8, misses = 7

  LRU, 4 frames: the page needed next is always the one just evicted → 15 misses
```

- ✅ In a cyclic scan the least recently used page is the next one requested.
- ✅ With 2, 3 or 4 frames LRU (and Clock) gets 0 hits on this string. With 5 frames, all
  10 re-reads hit.
- ✅ This is the SKS nested-loop argument: the inner block just used is the last one needed
  again, so MRU is optimal. It pairs with toss-immediate for the outer relation.
- ✗ Slide 37: "LRU, Clock strategies are susceptible to sequential flooding". Reference bits
  only approximate LRU, so Clock inherits the problem.

### Q24 — NSM / DSM / PAX

**Answer:** (a) 1 **NSM**, 2 **DSM**, 3 **PAX** · (b) statements 1, 2, 3.

```
  NSM page   [id|name|age|country] [id|name|age|country] ...
  DSM pages  [id id id ...]  [name name ...]  [age age age ...]  ...
  PAX page   ┌ id-minipage   │ id id id      ┐
             │ name-minipage │ name name     │ one page = all attributes
             │ age-minipage  │ age age age   │ of the same tuples
             └ country-mini  │ ...           ┘
```

- NSM is "optimal for OLTP" (slide 54): one page read returns the whole row.
- DSM is used for OLAP aggregates ("AVG age per country"): only the needed columns are read.
- PAX (Ailamaki et al.) is **not on the slides**. SKS 13.6 (p. 615) describes it without the
  name as a "column-oriented layout within each disk block". It gives NSM's one-page tuple
  fetch with column-wise cache behaviour.
- ✅ DSM tuple reconstruction costs one page per attribute (SKS: "cost of tuple
  reconstruction").
- ✅ This is the PAX definition.
- ✅ DSM compresses better because each page holds a single type.
- ✗ OLAP touches few columns of many rows, so NSM drags every unused attribute through the
  buffer pool.
- ✗ A PAX page still holds every attribute, so a one-column scan reads **as many pages as
  NSM**. The gain is in CPU cache use, not disk I/O. SKS: it "cannot skip irrelevant blocks".

### Q25 — Storage architecture

**Answer:** (1) **Query Execution Engine** · (2) **Buffer Manager** (buffer pool) · (3)
**Disk Manager** (storage manager) · (4) **IO** · (b) statements 1, 2, 3.

The lecture's diagram (slides 4, 22, 41) stacks Query Execution Engine → Buffer Manager →
Disk Manager, split into volatile and non-volatile storage, with "Query Execution Time ≈ IO
Time · DBMS aims to minimise IO".

- ✅ / ✅ / ✅ Slide 29 gives these three reasons almost word for word.
- ✗ The OS can and does swap pages to disk ("OS can swap pages on disk automatically"). The
  problem is that it does so without knowing the DBMS's access patterns.
- ✗ "Virtual Memory is scarcely used for in-memory databases only · Disk-oriented databases
  do memory management manually."

</details>

---

## Rules this quiz exercises

```
  1.  Access = SEEK + ROTATION + TRANSFER. Average rotation = HALF a turn = 30/RPM s.
  2.  Random N blocks: N·(seek+rot+xfer). Sequential: (seek+rot) + N·xfer.
  3.  Sequential wins by skipping seeks; transfer time is identical.
  4.  Volatile = registers, cache, DRAM. HDD, SSD, tape, glass, NVM keep data.
  5.  Flash: no overwrite in place, erase per erase block, wear levelling; erase ≫ write > read.
  6.  Striping = speed, no safety. Mirroring/parity = safety. RAID 6 survives 2 failures.
  7.  MTBF(array) = MTBF / n. Redundancy raises MTTDL = MTTF² / (2·MTTR), not MTBF.
  8.  RAID 5 small write = 2 reads + 2 writes (P_new = P_old ⊕ D_old ⊕ D_new).
  9.  Heap: insert O(1), search b/2 (b if absent). Sorted: log2 b. Hash: ≈ 1 for equality.
 10.  bfr = ⌊B/R⌋, blocks = ⌈r/bfr⌉. Spanning is mandatory only when R > B.
 11.  Slotted page: n = ⌊(page − header) / (tuple + slot)⌋, decimal KB. Verify n and n+1.
 12.  Cross out pinned pages FIRST. The policy picks the victim; the dirty bit sets the cost.
 13.  FIFO = min load time, LRU = min last use, MRU/toss = max last use, ER = min count.
 14.  Cyclic scans larger than the pool flood LRU and Clock (0 hits); MRU is the cure.
 15.  OLTP → NSM, OLAP → DSM; PAX = columns inside one page (cache win, no I/O win).
 16.  ⚠️ In "X since Y" statements, check X and Y separately; a true Y can prop up a false X.
```
