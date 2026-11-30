# Practice Quiz 3 — Storage Media, RAID, Buffer Management & Page Layout

**11 questions.** Non-graded quiz 3 and graded quiz 3 combined and interleaved.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

---

## Reference data — Table 1

Several questions below refer to this Lock Manager / buffer pool state.

```
  ┌─────────┬───────────┬───────────┬──────────────────┬─────────────────┬──────────────┐
  │ PAGE_ID │ pin-count │ dirty bit │ lastaccessed_time│ firstloaded_time│ access_count │
  ├─────────┼───────────┼───────────┼──────────────────┼─────────────────┼──────────────┤
  │    1    │     0     │     1     │        94        │       12        │       4      │
  │    2    │     2     │     1     │        23        │       15        │      44      │
  │    3    │     0     │     0     │       101        │       46        │      13      │
  │    4    │     0     │     1     │        44        │       32        │    4333      │
  │    5    │     0     │     0     │        23        │       19        │     222      │
  │    6    │     3     │     0     │        64        │        2        │  3423423     │
  └─────────┴───────────┴───────────┴──────────────────┴─────────────────┴──────────────┘
```

---

## Q1. Mark all correct statements about storage media.

```
[ ]  If we power off a hard disk drive then all its contents can be lost.

[ ]  The cost of data access in a hard disk drive is dominated by the seek time,
     which is the time it takes for the head to move to the right cylinder.

[ ]  The block size in a hard disk drive depends on the physical characteristics
     of the hard drive.

[ ]  Sequential access on disk can minimise data transfer costs since seek and
     rotation latencies are unavoidable.

[ ]  It is not possible to provide random access to blocks in a hard disk drive.
```

---

## Q2. Given the page table (Table 1), insert the id of the page that has to be written back to disk using the **FIFO** buffer replacement strategy.

```
  Answer:  Page ______

  Which column did you use?  ______________________________

  Which pages were excluded, and why?  ______________________________
```

---

## Q3. Assume that our buffer manager is using the least recently used (LRU) policy to evict pages. Currently in the page table there is **page 1** that was accessed **20 seconds ago** and **page 2** that was accessed **15 seconds ago**. Page 1 is unpinned and has a dirty bit of 1, while page 2 has no dirty bit and is also unpinned.

Insert the number of the page that is going to be evicted.

```
  Answer:  Page ______
```

---

## Q4. Mark all correct statements regarding storage media.

```
[ ]  In RAID 0 we effectively half the MTBF since there are two disks and thus we
     get more reliability.

[ ]  RAID 0+1 can offer double data access speeds for either sequential or random
     block reads.

[ ]  Mirroring does not improve throughput since we can only read from one disk
     at a time.

[ ]  Ordering our data across contiguous pages on disk makes no difference since
     a full sequential scan is unavoidable.

[ ]  If we use four hard disks with MTBF 100000 hours each in a RAID 5 array we
     effectively get an MTBF of 50000 since distributed parity can increase
     reliability.

[ ]  A secondary log hard disk can be used to speed up write operations.

[ ]  SSDs and HDDs can both maintain all data written even after a power outage.
```

---

## Q5. Given the page table (Table 1), insert the id of the page that has to be evicted using the **Least Recently Used** buffer replacement strategy.

```
  Answer:  Page ______

  Does it need a write-back?   ( ) yes   ( ) no      Why? ____________________
```

---

## Q6. Assume that your files are organised based on a slotted page array which contains a header (**8 B**) and slot references of **2 B** each.

Insert the number of tuples that you believe can fit completely in a **10000 B**
slotted page array for the relation `Publisher`, which defines two fields:
`PUB_NAME: char(22)` and `website: char(32)`.

```
  Answer:  ______________ tuples

  tuple size       = ______________
  per-record cost  = ______________
  usable space     = ______________
  computation      = ______________________________________________
```

---

## Q7. Given the page table (Table 1), insert the id of the page that has to be evicted using the **"Toss Immediately"** buffer replacement strategy.

```
  Answer:  Page ______

  Is the victim the most or the least recently used page?  ______________
```

---

## Q8. One of the following statements about RAID is correct.

```
( )  Block and Bit Striping are used to mitigate failures in order to avoid a
     single point of failure in a RAID array.

( )  If we have blocks A, B and C and we use striping (RAID 0) to distribute them
     we effectively guarantee double the speed if we need to fetch block C from
     disk.

( )  RAID 0+1 offers better reliability compared to RAID 1 since more disks are
     involved.

( )  In RAID 5 there is no need to duplicate each block since the parity blocks
     can be used to reconstruct any lost block.
```

---

## Q9. Given the page table (Table 1), select the option that represents all pages that **cannot be moved** but **have to eventually be flushed** back to disk.

```
( )  Page 6
( )  Pages 2 and 3
( )  Page 1
( )  Page 2
( )  Page 5
( )  Page 4
( )  Pages 1, 2 and 4
( )  Page 3
```

---

## Q10. Assume that your files are organised based on a slotted page array which contains a header (**11 B**) and slot references of **3 B** each.

Insert the number of tuples that can fit in a **16000 B** slotted page array for the
relation `Book`, which defines three fields: `ISBN: char(11)`, `title: char(26)` and
`author: char(22)`, using an **unspanned** organisation.

```
  Answer:  ______________ tuples

  tuple size       = ______________
  per-record cost  = ______________
  usable space     = ______________
  verification:  n     × per_record + header = ______________  ≤ 16000 ?
                 (n+1) × per_record + header = ______________  > 16000 ?
```

---

## Q11. Our application executes the following prepared statement in SQL quite often. Which of the following storage models would better suit our database?

```sql
SELECT AVG(StockUnits) FROM PRODUCT;
```

```
( )  N-Ary Storage Model
( )  Decomposition Storage Model
```

```
  Why?  ______________________________________________________________

        ______________________________________________________________
```

---
---

## Answer sheet

```
  Q1  ____________________   Q7  ____________________
  Q2  ____________________   Q8  ____________________
  Q3  ____________________   Q9  ____________________
  Q4  ____________________   Q10 ____________________
  Q5  ____________________   Q11 ____________________
  Q6  ____________________
```

---

## Where to check your answers

Look these up only after finishing.

| Practice Q | Source |
|---|---|
| Q1 | non-graded 3 · Q1 |
| Q2 | graded 3 · Q1 |
| Q3 | non-graded 3 · Q3 |
| Q4 | graded 3 · Q6 ⚠️ |
| Q5 | graded 3 · Q2 |
| Q6 | non-graded 3 · Q4 |
| Q7 | graded 3 · Q3 |
| Q8 | non-graded 3 · Q2 |
| Q9 | graded 3 · Q4 |
| Q10 | graded 3 · Q5 |
| Q11 | graded 3 · Q7 |

⚠️ Q4 is the one that was initially over-marked. Exactly two of the seven statements
are correct — read each "since …" justification clause, not just the claim.

Solutions: [`../non-graded-quiz3.md`](../non-graded-quiz3.md) and
[`../graded-quiz3.md`](../graded-quiz3.md)
