# Quiz 3 — Data Storage — Variant B (mirrors the teacher's graded quiz 3)

**7 questions · 4.0 pts.** Same shape and scope as the teacher's quiz. Scope: L5 · E&N ch 16 (not 16.8) · SKS ch 12, 13.

Questions 1–4 use Table 1. Larger lastaccessed_time / firstloaded_time values are more recent timestamps.

**TABLE 1**

| PAGE_ID | pin-count | dirty bit | lastaccessed_time | firstloaded_time | access_count |
|---|---|---|---|---|---|
| 1 | 0 | 0 | 88 | 31 | 120 |
| 2 | 1 | 1 | 12 | 8 | 3 |
| 3 | 0 | 1 | 18 | 44 | 75 |
| 4 | 0 | 0 | 40 | 13 | 9 |
| 5 | 3 | 0 | 99 | 52 | 41 |
| 6 | 0 | 1 | 70 | 15 | 6 |

---

## Question 1
**0.5 pts**

Given the page table (Table 1) insert the id of the page that has to be written back to disk using the "Least Recently Used" buffer replacement Strategy.

[ ____ ]

---

## Question 2
**0.5 pts**

Given the page table (Table 1) insert the id of the page that has to be evicted using the "Expected Reuse" buffer replacement Strategy.

[ ____ ]

---

## Question 3
**0.5 pts**

Given the page table (Table 1) insert the id of the page that has to be evicted using the "Toss Immediately" buffer replacement Strategy.

[ ____ ]

---

## Question 4
**0.5 pts**

Given the page table (Table 1) select the option that represents all pages that can be evicted right now without having to be flushed back to disk.

( ) Page 5

( ) Pages 1, 4 and 5

( ) Page 1

( ) Pages 3 and 6

( ) Pages 1 and 4

( ) Page 4

( ) Pages 1, 3, 4 and 6

( ) Page 2

---

## Question 5
**0.5 pts**

Consider the relational table created with the following SQL statement in Microsoft SQL Server.

```sql
CREATE TABLE boarding_pass (
    pass_id     INT PRIMARY KEY,
    passenger   char(28) NOT NULL,
    seat        char(4) NOT NULL,
    fare        smallmoney NOT NULL,
    flight_id   INT NOT NULL,
    issue_date  DATE,
    checked_in  TINYINT
);
```

Assume that your files are organised based on slotted page array which contains a header (420B) and slot references of 3B each. Insert in the text below the number of boarding_pass tuples that you believe can fit in a 12 KB slotted page array using an unspanned organisation.

Hints: An INT takes 4 bytes, TINYINT 1 byte, smallmoney 4 bytes, DATE 3 bytes. Chars take as many bytes as characters specified.

[ ____ ]

---

## Question 6
**1 pts**

Mark all correct statements regarding storage media.

[ ] If we use six hard disks with MTBF 300000 hours each in a RAID 0 array we effectively get an MTBF of 1800000 hours since the load is spread over six disks

[ ] In RAID 5 the parity of every stripe is kept on the same dedicated disk which balances the parity load

[ ] In RAID 1 a block can be read from the mirror disk that offers the lowest seek and rotation time

[ ] Double buffering reduces the data transfer time of each block since two buffers are filled at the same time

[ ] With 10ms average seek, 5ms average rotation and 1ms transfer per block, reading 50 consecutive blocks takes about 65ms while reading 50 random blocks takes about 800ms

[ ] Non-volatile memory is faster than DRAM and can therefore replace main memory as the database buffer

[ ] Striping blocks over four disks guarantees four times faster access when we need to fetch a single random block

---

## Question 7
**0.5 pts**

Our application executes the following prepared statements in SQL quite often. Which of the following storage models would better suit our database?

```sql
SELECT * FROM ACCOUNT WHERE account_no = ?;
UPDATE ACCOUNT SET balance = balance - ? WHERE account_no = ?;
```

( ) N-Ary Storage Model

( ) Decomposition Storage Model

---

## Answer sheet

| Q | Pts | Your answer |
|---|---|---|
| 1 | 0.5 | ____ |
| 2 | 0.5 | ____ |
| 3 | 0.5 | ____ |
| 4 | 0.5 | ( ) ( ) ( ) ( ) ( ) ( ) ( ) ( ) |
| 5 | 0.5 | ____ |
| 6 | 1 | [ ] [ ] [ ] [ ] [ ] [ ] [ ] |
| 7 | 0.5 | ( ) ( ) |

---

## Answers

<details><summary>Open after finishing</summary>

Only pages with pin-count = 0 are eviction candidates: **1, 3, 4, 6**. Pages 2 and 5 are pinned
and hold the extreme values on purpose (L5 s.30; E&N 16.3.1; SKS 13.5.1).

### Question 1 — Page 3

Indeed, LRU evicts the unpinned page with the smallest lastaccessed_time.

```
  page 2: 12  pinned    ✗
  page 3: 18  unpinned  ◄── least recently used candidate, dirty = 1 → written back
  page 4: 40 · page 6: 70 · page 1: 88 · page 5: 99 (pinned)
```

- 2 is the trap of ignoring the pin-count: it has the oldest access but is pinned.
- The dirty bit does not pick the victim; it only means page 3 must be flushed before its frame is reused.

Source: L5 s.32; E&N 16.3.2; SKS 13.5.2.

### Question 2 — Page 6

Indeed, Expected Reuse evicts the least popular unpinned page, i.e. the smallest access_count.

```
  page 2: 3   pinned    ✗
  page 6: 6   unpinned  ◄── least popular candidate
  page 4: 9 · page 5: 41 (pinned) · page 3: 75 · page 1: 120
```

- 2 again ignores the pin ("Mind that Page 1 cannot be evicted since it is pinned", L5 s.40).
- 4 is the FIFO answer (smallest firstloaded_time among candidates, 13). Expected Reuse reads access_count.

Source: L5 s.40.

### Question 3 — Page 1

Indeed, Toss Immediately evicts the unpinned page with the **largest** lastaccessed_time, the one just finished with.

```
  page 5: 99  pinned    ✗
  page 1: 88  unpinned  ◄── most recently used candidate, clean → no write-back
  page 6: 70 · page 4: 40 · page 3: 18 · page 2: 12 (pinned)
```

- 5 ignores the pin.
- 3 is the LRU answer: Toss Immediately is the opposite end of the same column.

Source: L5 s.39 ("Evict the one with higher access time"); E&N 16.3.2 (MRU); SKS 13.5.2 (toss-immediate, MRU).

### Question 4 — Pages 1 and 4

Indeed, "can be evicted right now" = pin-count 0, and "without being flushed" = dirty bit 0. Both must hold.

```
  unpinned           → {1, 3, 4, 6}
  clean (dirty = 0)  → {1, 4, 5}
  intersection       → {1, 4}
```

- Pages 1, 4 and 5: the union trap; page 5 is clean but pinned three times.
- Pages 3 and 6: unpinned but dirty, so they must be written back first.
- Pages 1, 3, 4 and 6: all candidates, ignoring the dirty bit.
- Page 1 or Page 4 alone: incomplete. Pages 2 and 5 are pinned.

Source: L5 s.30 (pin 0 / dirty 0 = "can be evicted"); E&N 16.3.1.

### Question 5 — 227

Indeed, with decimal KB the page is 12000 B and each tuple costs its bytes plus one slot.

```
  tuple      = 4 + 28 + 4 + 4 + 4 + 3 + 1 = 48 B
  per tuple  = 48 + 3 (slot)              = 51 B
  usable     = 12000 − 420 (header)       = 11580 B
  n          = ⌊11580 / 51⌋ = ⌊227.06⌋    = 227

  check: 420 + 227·51 = 11997 ≤ 12000,  420 + 228·51 = 12048 > 12000   (3 B left over)
```

- 241 forgets the slot references (⌊11580/48⌋).
- 235 forgets the header (⌊12000/51⌋).
- 232 uses 12 KB = 12288 B; the course uses 1 KB = 1000 B.
- 228 rounds up; unspanned means only complete tuples fit.

Source: L5 s.46–48; exam lab medicine_inventory question; E&N 16.4.3; SKS 13.2.2.

### Question 6 — statements 3 and 5

Indeed, a mirror lets the controller read from the faster disk, and the cost model charges seek and rotation once for consecutive blocks but once per block for random ones.

- ✗ MTBF' = MTBF / numdisks = 300000 / 6 = **50000 h**, not ×6. RAID 0 has "No Reliability" (L5 s.16, s.19; E&N 16.10.1).
- ✗ RAID 5 has **distributed** parity per stripe group, which is what balances the parity load. A dedicated parity disk is RAID 4, which is deprecated (L5 s.21; SKS 12.5.3).
- ✅ RAID 1: "Faster Reads from disk with lowest seek/rot. IO" (L5 s.19; E&N 16.10.1).
- ✗ Double buffering overlaps processing of one block with the read of the next, so seek and rotation are paid only for the first block. The transfer time of each block does not change (L5 s.14; E&N 16.3).
- ✅ Consecutive: 10 + 5 + 50·1 = 65 ms. Random: 50·(10 + 5 + 1) = 800 ms (L5 s.12–13; SKS 12.3.2).
- ✗ Non-volatile memory is "10x slower than RAM" (and orders of magnitude faster than SSDs) (L5 s.56).
- ✗ A single random block lives on one disk: "No Gain for random block access" (L5 s.19; E&N 16.10.2).

### Question 7 — N-Ary Storage Model

Indeed, both statements read or write a **whole tuple** found by its key, the OLTP pattern. NSM stores the tuple contiguously, so one page access serves each request.

- DSM keeps each column on its own pages, so `SELECT *` has to fetch one page per column of ACCOUNT to rebuild a single row. DSM suits OLAP aggregates over few columns of many rows (e.g. `AVG(balance)`).

Source: L5 s.42, s.54 ("The N-ary storage model is optimal for OLTP workloads"); SKS 13.6.

</details>
