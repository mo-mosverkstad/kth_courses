# Quiz 3 — Data Storage — Variant A (mirrors the teacher's non-graded quiz 3)

**4 questions · 4 pts.** Same shape and scope as the teacher's quiz. Scope: L5 · E&N ch 16 (not 16.8) · SKS ch 12, 13.

---

## Question 1
**1 pts**

Mark all correct statements about storage media.

[ ] Data held in main memory (DRAM) is lost when the power is switched off while data written on an SSD is kept.

[ ] The cost of reading a block from a hard disk drive is dominated by the rotational delay since the platter has to spin a full revolution for every read.

[ ] The sector is the physical access unit of a hard disk drive while the block is a logical unit that is set by the OS when formatting the disk.

[ ] Magnetic tapes belong to secondary storage since they maintain their data after a power outage.

[ ] Reading the next block of a file costs as much as reading any random block on the disk since the transfer time per block is the same.

---

## Question 2
**1 pts**

One of the following statements about RAID is correct.

( ) Mirroring (RAID 1) speeds up write operations since every block is written only to the disk that is currently idle.

( ) RAID 5 stores the parity blocks of all stripes on one dedicated disk which keeps the parity load balanced.

( ) If we stripe the blocks A B C and D of a file over two disks (RAID 0) a sequential read of the file can be about twice as fast, but if either disk fails the file is lost.

( ) RAID0+1 can survive the failure of any two disks since every block is stored twice.

---

## Question 3
**1 pts**

Assume that our buffer manager is using the First In First Out (FIFO) policy to evict pages. Currently in the page table there is page 1 that was loaded 40 seconds ago and last accessed 3 seconds ago, page 2 that was loaded 25 seconds ago and last accessed 18 seconds ago, and page 3 that was loaded 60 seconds ago and last accessed 30 seconds ago. Page 1 is unpinned and has a dirty bit of 0, page 2 is unpinned and has a dirty bit of 1, while page 3 is pinned by one transaction. Insert the number of the page that is going to be evicted.

[ ____ ]

---

## Question 4
**1 pts**

Assume that your files are organised based on slotted page array which contains a header (14B) and slot references of 2B each. Insert in the text below the number of tuples that you believe can fit completely in a 6000B slotted page array for the relation of Airline which defines three fields: CODE: char(3), name: char(28) and country: char(21).

[ ____ ]

---

## Answer sheet

| Q | Pts | Your answer |
|---|---|---|
| 1 | 1 | [ ] [ ] [ ] [ ] [ ] |
| 2 | 1 | ( ) ( ) ( ) ( ) |
| 3 | 1 | ____ |
| 4 | 1 | ____ |

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — statements 1 and 3

Indeed, DRAM sits above the volatility line and SSDs below it, and the slides define the sector as the physical unit and the block as the logical one.

- ✅ DRAM is volatile ("all data is lost" on power off), SSD is non-volatile secondary storage (L5 s.6, s.9; SKS 12.1).
- ✗ Seek dominates, not rotation: seek 10–20 ms + 2 ms start/stop, rotation 0–10 ms (5 ms on average, i.e. half a revolution, not a full one) (L5 s.12; E&N 16.2.1; SKS 12.3.2).
- ✅ "Physical Access Unit: Sector … Logical Access Unit: Block (>1 sectors). Blocks are set by OS when formatting" (L5 s.11; E&N 16.2.1).
- ✗ Tapes are non-volatile, but the slides put them in **tertiary** storage (archiving layer, goal: longevity). Secondary storage is HDD/SSD (L5 s.9; SKS 12.1).
- ✗ The transfer time is the same, but a random block also pays seek and rotation. Sequential access avoids most of it, which is why the storage manager "aims to arrange pages for maximum sequential access" (L5 s.13; E&N 16.2.1).

### Question 2 — the RAID 0 statement

Indeed, block striping gives "x2 Speed on sequential reads" and "No Reliability".

- ✗ Mirroring writes **both** disks ("Write Both"). It helps reads, not writes (L5 s.17, s.19; E&N 16.10.1).
- ✗ RAID 5 uses **distributed** parity per stripe group, which is what gives the "Balanced Parity Load". A dedicated parity disk is RAID 4, which the slides call deprecated (L5 s.21; SKS 12.5.3).
- ✅ Blocks A, C on one disk and B, D on the other: a sequential read uses both disks in parallel, but no block is stored twice, so losing either disk loses the file (L5 s.19; E&N 16.10.2).
- ✗ RAID 0+1 is "As Reliable as RAID 1", i.e. reliable to one disk failure. Two failures, one in each stripe set, lose data (L5 s.20; SKS 12.5.3).

### Question 3 — 1

Indeed, FIFO evicts the page loaded longest ago among the unpinned pages.

```
  page 3: loaded 60 s ago   pinned      ✗ cannot be evicted
  page 1: loaded 40 s ago   unpinned    ◄── loaded first among candidates
  page 2: loaded 25 s ago   unpinned
```

- 3 is the trap of skipping the pin check: pinned pages cannot be evicted (L5 s.30; E&N 16.3.1).
- 2 is the LRU answer (last accessed 18 s ago, the longest ago). FIFO looks at the load time, not the access time (L5 s.38; E&N 16.3.2).
- The dirty bits do not choose the victim. Page 1 is clean, so it is dropped with no write-back.

### Question 4 — 110

Indeed, each tuple costs its own bytes plus one slot reference.

```
  tuple        = 3 + 28 + 21          = 52 B
  per tuple    = 52 + 2 (slot)        = 54 B
  usable       = 6000 − 14 (header)   = 5986 B
  n            = ⌊5986 / 54⌋ = ⌊110.85⌋ = 110

  check: 14 + 110·54 = 5954 ≤ 6000,  14 + 111·54 = 6008 > 6000   (46 B left over)
```

- 115 forgets the slot references (⌊5986/52⌋).
- 111 forgets the header (⌊6000/54⌋).
- 111 is also what rounding 110.85 up gives; only complete tuples fit.

Source: L5 s.46, s.48–49 (⌊(8000 − 100)/((20 + 6 + 4) + 3)⌋ = 239); E&N 16.4.3; SKS 13.2.2.

</details>
