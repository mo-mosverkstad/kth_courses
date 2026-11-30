# Non-Graded Quiz 3 — Storage Media, RAID, Buffer Management & Page Layout

4 questions. All answered correctly.

| Q | Topic | Answer |
|---|---|---|
| 1 | storage media properties | 2 of 5 statements |
| 2 | RAID levels | RAID 5 parity reconstruction |
| 3 | LRU buffer replacement | page 1 |
| 4 | slotted page capacity | 178 tuples |

Two of the four turn on the same insight: **seek time dominates disk cost**, which is why
sequential layout matters (Q1) and why a dedicated log disk is fast. The other two are a
policy question (Q3) and an arithmetic question where the trap is forgetting the slot
directory (Q4).

---

## Table of Contents

- [Part I — Concepts You Need](#part-i--concepts-you-need)
  - [1. The Memory Hierarchy](#1-the-memory-hierarchy)
  - [2. Disk Geometry and the Cost Model](#2-disk-geometry-and-the-cost-model)
  - [3. Blocks, Pages and Sectors](#3-blocks-pages-and-sectors)
  - [4. RAID](#4-raid)
  - [5. The Buffer Manager](#5-the-buffer-manager)
  - [6. Slotted Pages](#6-slotted-pages)
- [Part II — Question by Question](#part-ii--question-by-question)
- [Part III — Cheat Sheet](#part-iii--cheat-sheet)

---

# Part I — Concepts You Need

## 1. The Memory Hierarchy

```
            faster, smaller, more expensive
                        ▲
      ┌─────────────────┴──────────────────┐
      │ CPU registers                      │  ◄── VOLATILE
      │ L1 / L2 / L3 cache                 │      contents lost on power off
      │ Main memory (RAM)                  │
      ├────────────────────────────────────┤
      │ Flash / SSD                        │  ◄── NON-VOLATILE
      │ Magnetic disk (HDD)                │      contents SURVIVE power off
      │ Tape / optical (archival)          │
      └─────────────────┬──────────────────┘
                        ▼
            slower, larger, cheaper
```

```
  ┌──────────────────────────────────────────────────────────────────────┐
  │  HDD and SSD are BOTH non-volatile.                                  │
  │  Their mechanisms differ — magnetic domains vs. flash cells —        │
  │  but written data survives a power cut on both.                      │
  │                                                                      │
  │  Durability in ACID is possible precisely BECAUSE this layer exists. │
  └──────────────────────────────────────────────────────────────────────┘
```

### Access methods

```
  DIRECT / RANDOM ACCESS   any block addressable by position
                           HDD (cylinder/track/sector), SSD, RAM
  SEQUENTIAL ONLY          must pass over everything in between
                           TAPE
```

A hard disk is a **random-access device**. Tape is the sequential-only medium.

## 2. Disk Geometry and the Cost Model

```
            ┌─── spindle
            │
     ╔══════╪══════╗   platters stacked on one spindle
     ╚══════╪══════╝   each platter surface divided into TRACKS
     ╔══════╪══════╗   same-radius tracks across platters = a CYLINDER
     ╚══════╪══════╝   each track divided into SECTORS
            │
      arm ──┴──► read/write heads move together, in or out
```

### The three cost components

```
  ACCESS TIME = SEEK TIME + ROTATIONAL DELAY + TRANSFER TIME
                ▲▲▲▲▲▲▲▲▲   ▲▲▲▲▲▲▲▲▲▲▲▲▲▲▲   ▲▲▲▲▲▲▲▲▲▲▲▲▲
                arm moves    platter spins     bytes stream
                to the right until the sector  off the surface
                CYLINDER     is under the head

                DOMINANT     substantial       proportional to
                (mechanical) (~half a rev)     data volume
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  SEEK TIME DOMINATES. It is the one mechanical arm movement in the path. │
  │                                                                          │
  │  Which component is REDUCIBLE?                                           │
  │     seek + rotation  ─► REDUCIBLE by placing related blocks contiguously │
  │     transfer         ─► FIXED by how many bytes you asked for            │
  │                                                                          │
  │  Sequential access is fast because it AVOIDS repeated seeks, not         │
  │  because it reduces transfer cost.                                       │
  └──────────────────────────────────────────────────────────────────────────┘
```

### Why the storage manager cares

```
  RANDOM reads of N blocks   : N × (seek + rotation + transfer)
  SEQUENTIAL read of N blocks: 1 × (seek + rotation) + N × transfer
                                 └── paid ONCE ──┘

  A random block access costs roughly 15–35 ms on an HDD, almost all of
  it seek and rotation. That is why the DBMS storage manager arranges
  pages for maximum sequential access.
```

## 3. Blocks, Pages and Sectors

```
  SECTOR  smallest physically addressable unit, fixed by the MANUFACTURER
  BLOCK   the unit of I/O between disk and memory
          a MULTIPLE of the sector size, fixed when the disk is FORMATTED
  PAGE    the DBMS-level unit, usually one block
```

```
  ┌────────────────────────────────────────────────────────────────────────┐
  │  Block size DEPENDS ON the physical characteristics of the drive:      │
  │  it must be a multiple of the sector size and is set at format time.   │
  │  It cannot be changed dynamically afterwards.                          │
  └────────────────────────────────────────────────────────────────────────┘
```

## 4. RAID

**Redundant Array of Independent Disks.** Two orthogonal mechanisms:

```
  STRIPING  (RAID 0)  ─► spreads blocks across disks
                         GOAL: PERFORMANCE via parallel I/O
                         gives NO redundancy whatsoever

  MIRRORING (RAID 1)  ─► keeps identical copies
                         GOAL: RELIABILITY
                         also helps READS (either copy can serve)
                         does NOT help writes (both must be updated)

  PARITY    (RAID 5)  ─► one parity block per stripe, distributed
                         GOAL: reliability at LOW capacity cost
```

### Level by level

```
  ┌────────┬───────────────────┬──────────────┬─────────────────────────────┐
  │ Level  │ Mechanism         │ Redundancy   │ Notes                       │
  ├────────┼───────────────────┼──────────────┼─────────────────────────────┤
  │ RAID 0 │ striping only     │ NONE         │ x2 on SEQUENTIAL reads      │
  │        │                   │              │ NO gain for random blocks   │
  │        │                   │              │ MTBF' = MTBF / numdisks     │
  ├────────┼───────────────────┼──────────────┼─────────────────────────────┤
  │ RAID 1 │ mirroring         │ 1 disk       │ faster reads (pick the disk │
  │        │                   │              │ with lowest seek/rotation)  │
  │        │                   │              │ NO gain for random blocks   │
  │        │                   │              │ 50% capacity overhead       │
  ├────────┼───────────────────┼──────────────┼─────────────────────────────┤
  │ RAID 5 │ distributed parity│ 1 disk       │ only 1 disk of capacity     │
  │        │                   │              │ lost, not half              │
  ├────────┼───────────────────┼──────────────┼─────────────────────────────┤
  │ 0+1    │ stripe then mirror│ as RAID 1    │ faster than x2 seq. reads   │
  │        │                   │              │ random reads STILL not     │
  │        │                   │              │ improved                    │
  └────────┴───────────────────┴──────────────┴─────────────────────────────┘
```

### Parity reconstruction

```
  stripe across 4 disks:   D0   D1   D2   P = D0 ⊕ D1 ⊕ D2

  D1 fails?   D1 = D0 ⊕ D2 ⊕ P        ◄── XOR the survivors

  ⇒ RAID 5 survives ONE disk failure without duplicating every block.
    Capacity cost: one disk's worth of parity, versus 50% for mirroring.
```

### Reliability arithmetic

```
  More disks ⇒ MORE failures per unit time, not fewer:

      MTBF(array of n disks, no redundancy) = MTBF(single) / n

      4 disks at 100 000 h  ⇒  some disk fails every 25 000 h on average

  Redundancy changes the MEAN TIME TO DATA LOSS, not the array MTBF:

      MTTDL ≈ MTBF² / ( n(n−1) × MTTR )

  ⇒ striping alone makes things WORSE. Parity/mirroring is what buys
    survival, and it buys survival of ONE failure.
```

## 5. The Buffer Manager

The buffer pool caches disk pages in memory frames. Each frame carries metadata:

```
  ┌──────────────┬──────────────────────────────────────────────────────────┐
  │ PIN-COUNT    │ how many transactions are CURRENTLY using the page.     │
  │              │ > 0  ⇒ the page is IN USE and CANNOT be evicted         │
  │              │ = 0  ⇒ the page is an eviction CANDIDATE                │
  ├──────────────┼──────────────────────────────────────────────────────────┤
  │ DIRTY BIT    │ 1 ⇒ modified in memory, MUST be written back before     │
  │              │     the frame is reused                                  │
  │              │ 0 ⇒ clean, can simply be overwritten                     │
  ├──────────────┼──────────────────────────────────────────────────────────┤
  │ timestamps   │ lastaccessed_time, firstloaded_time, access_count        │
  └──────────────┴──────────────────────────────────────────────────────────┘
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  TWO SEPARATE QUESTIONS — never mix them up                              │
  │                                                                          │
  │  "WHICH page is evicted?"      ─► decided by the REPLACEMENT POLICY,     │
  │                                   restricted to pin-count = 0            │
  │  "What HAPPENS on eviction?"   ─► decided by the DIRTY BIT               │
  │                                   dirty ⇒ flush first; clean ⇒ discard   │
  │                                                                          │
  │  The dirty bit NEVER influences WHICH page is chosen.                    │
  └──────────────────────────────────────────────────────────────────────────┘
```

### Replacement policies

```
  LRU               evict the SMALLEST lastaccessed_time
                    (least recently used)
  MRU               evict the LARGEST lastaccessed_time
  FIFO              evict the SMALLEST firstloaded_time
                    (oldest resident, regardless of use)
  LFU               evict the SMALLEST access_count
  TOSS-IMMEDIATE    free a page as soon as its last reader finishes
                    ⇒ the MOST recently used unpinned page
  CLOCK             approximation of LRU using a reference bit
```

## 6. Slotted Pages

The standard page layout for variable- and fixed-length records.

```
  ┌─────────────────────────────────────────────────────────────────────┐
  │ HEADER │ slot │ slot │ slot │ ...        free        ... │ rec │ rec│
  │        │  1   │  2   │  3   │            space          │  2  │  1 │
  └─────────────────────────────────────────────────────────────────────┘
    fixed    ───── slot directory grows ──►   ◄── records grow ─────

  Each record needs TWO allocations:
      the record bytes themselves
      a SLOT REFERENCE in the directory (offset + length)
```

### The capacity formula

```
  header + n × (tuple_size + slot_size)  ≤  page_size

      ⇒  n  ≤  (page_size − header) / (tuple_size + slot_size)
      ⇒  n  =  FLOOR of that
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  THE CLASSIC MISTAKE: dividing by tuple_size alone.                      │
  │  The slot directory grows by one entry per record, so the real           │
  │  per-record cost is  tuple_size + slot_size.                             │
  └──────────────────────────────────────────────────────────────────────────┘
```

### Spanned vs unspanned

```
  UNSPANNED  a record must fit ENTIRELY within one page
             ⇒ leftover bytes at the end are WASTED  ⇒ take the FLOOR
  SPANNED    a record may continue on the next page
             ⇒ leftover bytes usable, but a pointer and extra I/O are needed
```

Fixed-length `char(n)` fields occupy exactly `n` bytes, so tuple size is just the sum.

---

# Part II — Question by Question

---

## Q1 — Statements about storage media ✅ two statements

**Mark these two:**

```
  ✅ "The cost of data access in a HDD is dominated by the SEEK TIME,
      which is the time it takes for the head to move to the right cylinder"

      ACCESS = SEEK + ROTATION + TRANSFER
               ▲▲▲▲
               the one mechanical arm movement; dominates the total

  ✅ "The block size in a HDD depends on the physical characteristics
      of the hard drive"

      block = a MULTIPLE OF THE SECTOR SIZE, and sector/track geometry
      is fixed by the manufacturer. Block size is chosen at FORMAT time
      and cannot be changed dynamically afterwards.
```

**Leave these three:**

```
  ✗ "If we power off a HDD then all its contents can be lost"

      A disk is NON-VOLATILE. That is the defining contrast with RAM,
      and the whole reason durability is achievable at all.

  ✗ "Sequential access on disk can minimise DATA TRANSFER costs since
      seek and rotation latencies are UNAVOIDABLE"

      ◄── THE SUBTLE ONE. It inverts the cost model.

         TRANSFER time is the UNAVOIDABLE part — fixed by byte count.
         SEEK and ROTATION are exactly what sequential access AVOIDS,
         by reading contiguous blocks instead of re-seeking per block.

           random:     N × (seek + rot + transfer)
           sequential: 1 × (seek + rot) + N × transfer
                           └── paid once, not per block ──┘

  ✗ "It is not possible to provide random access to blocks in a HDD"

      A disk IS a direct-access device: any block is addressable by
      cylinder/track/sector. TAPE is the sequential-only medium.
```

## Q2 — RAID, one correct statement ✅

**`In RAID 5 there is no need to duplicate each block since the parity blocks can be used to reconstruct any lost block.`**

```
  ✅ chosen

      stripe:  D0   D1   D2   P = D0 ⊕ D1 ⊕ D2

      lose D1  ⇒  D1 = D0 ⊕ D2 ⊕ P

      Single-disk fault tolerance at a cost of ONE disk's capacity,
      versus the 50% overhead that mirroring demands.
```

**Why the other three fail:**

```
  ✗ "Block and Bit Striping are used to mitigate failures in order to
     avoid a single point of failure"

      Striping targets PERFORMANCE through parallel I/O. RAID 0 has NO
      redundancy at all — it actively ADDS points of failure, since the
      loss of any one disk destroys the array.

  ✗ "With blocks A, B, C and striping (RAID 0) we effectively guarantee
     double the speed if we need to fetch block C from disk"

      Striping helps only when a request SPANS multiple disks so they
      can work in parallel. ONE block lives on ONE disk and is served
      at that disk's speed.

          RAID 0 :  x2 on SEQUENTIAL reads
                    NO gain for a single random block access

  ✗ "RAID 0+1 offers better reliability than RAID 1 since more disks
     are involved"

      "More disks" argues the WRONG WAY: more components means a higher
      chance that something fails (MTBF' = MTBF / numdisks).
      RAID 0+1 is as reliable as RAID 1, not more. And RAID 1+0 beats
      0+1, because 0+1 loses a whole stripe set when one of its disks dies.
```

## Q3 — LRU eviction ✅ **page 1**

```
  page │ lastaccessed │ dirty │ pinned
  ─────┼──────────────┼───────┼────────
    1  │  20 s ago    │   1   │  no      ◄── LEAST recently used
    2  │  15 s ago    │   —   │  no
```

```
  LRU evicts whichever page was accessed LONGEST AGO.

      page 1 : 20 s ago        ◄── older
      page 2 : 15 s ago

  Both are UNPINNED, so both are eligible.  ⇒ EVICT PAGE 1.
```

### The dirty bit is a distractor

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  The dirty bit does not affect WHICH page is chosen.                     │
  │  It only decides what must happen ON THE WAY OUT:                        │
  │                                                                          │
  │      page 1 dirty = 1  ⇒  FLUSH to disk, then reuse the frame            │
  │      a clean page      ⇒  simply overwrite it, no I/O                    │
  │                                                                          │
  │  Pinning WOULD have excluded a page from eviction — but neither page     │
  │  is pinned here.                                                         │
  └──────────────────────────────────────────────────────────────────────────┘
```

## Q4 — Slotted page capacity ✅ **178 tuples**

```
  page size   10000 B
  header          8 B
  slot ref        2 B  per record
  Publisher(PUB_NAME char(22), website char(32))
```

### The computation

```
  tuple size      =  22 + 32                     =  54 B
  per-record cost =  54 (tuple) + 2 (slot ref)   =  56 B

      8 + 56n  ≤  10000
           56n  ≤   9992
             n  ≤   178.43        ⇒   n = 178
```

### Verification

```
  178 × 56       = 9968 B     records + slot directory
  + header          8 B
  ─────────────────────────
  total          = 9976 B     ≤ 10000  ✓
  free            =  24 B     < 56, so a 179th record does NOT fit  ✓
```

### Layout picture

```
  ┌────────┬──────────────────────┬──────────┬───────────────────────────┐
  │ HEADER │ 178 slot refs        │   free   │ 178 records               │
  │   8 B  │ 178 × 2 = 356 B      │   24 B   │ 178 × 54 = 9612 B         │
  └────────┴──────────────────────┴──────────┴───────────────────────────┘
   └──────────────────────────  10000 B  ──────────────────────────────┘
```

### The trap

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  Dividing 9992 by 54 gives 185 — and that is WRONG.                      │
  │  It ignores the slot directory, which grows by 2 B for every record      │
  │  you add. The real divisor is 54 + 2 = 56.                               │
  │                                                                          │
  │      9992 / 54 = 185   ✗   forgot the slots                              │
  │      9992 / 56 = 178   ✓   tuple + its slot reference                    │
  └──────────────────────────────────────────────────────────────────────────┘
```

---

# Part III — Cheat Sheet

### Final answers

| Q | Answer |
|---|---|
| 1 | **seek time dominates access cost** + **block size depends on physical characteristics** |
| 2 | **RAID 5 parity reconstructs any lost block** |
| 3 | **page 1** (LRU; dirty bit only forces a write-back) |
| 4 | **178 tuples** |

### Rules worth memorising

```
  1.  ACCESS = SEEK + ROTATION + TRANSFER.  SEEK DOMINATES.
  2.  Seek and rotation are REDUCIBLE (contiguous layout).
      Transfer is FIXED by byte count.
  3.  HDD and SSD are both NON-VOLATILE. RAM is volatile.
  4.  HDD is a RANDOM-access device. Tape is sequential-only.
  5.  Block size = multiple of SECTOR size, set at FORMAT time.
  6.  STRIPING = performance, no redundancy. MIRRORING/PARITY = reliability.
  7.  RAID 0: x2 sequential reads, NO gain for random blocks, MTBF/n.
  8.  RAID 1: faster reads (pick the better disk), 50% capacity cost.
  9.  RAID 5: distributed parity, survives ONE failure, 1 disk of overhead.
 10.  More disks ⇒ LOWER array MTBF. Redundancy raises MTTDL, not MTBF.
 11.  Only pin-count = 0 pages can be evicted.
 12.  The replacement POLICY picks the victim; the DIRTY BIT decides the cost.
 13.  LRU = smallest lastaccessed. FIFO = smallest firstloaded.
      MRU / toss-immediate = largest lastaccessed.
 14.  Slotted page: per-record cost = tuple_size + slot_size.
 15.  UNSPANNED ⇒ take the FLOOR; leftover bytes are wasted.
```

### Procedure — buffer eviction

```
  1. Discard every page with pin-count > 0.  They are untouchable.
  2. Among the rest, apply the named policy to the right column:
         FIFO            ─► min firstloaded_time
         LRU             ─► min lastaccessed_time
         MRU / toss-imm. ─► max lastaccessed_time
         LFU             ─► min access_count
  3. Check the victim's dirty bit:
         dirty = 1 ⇒ write back first
         dirty = 0 ⇒ discard, no I/O
```

### Procedure — records per page

```
  1. tuple_size = sum of all fixed-length field widths
  2. per_record = tuple_size + slot_reference_size      ◄── do not skip this
  3. usable     = page_size − header_size
  4. n = floor(usable / per_record)                     ◄── unspanned
  5. VERIFY:  header + n × per_record ≤ page_size
              and the remainder < per_record
```
