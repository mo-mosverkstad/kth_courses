# Graded Quiz 3 — Buffer Replacement, Storage Media & Storage Models

7 questions. All answered correctly.

| Q | Topic | Answer |
|---|---|---|
| 1 | FIFO replacement | Page 1 |
| 2 | LRU replacement | Page 5 |
| 3 | Toss-immediate replacement | Page 3 |
| 4 | pinned **and** dirty | Page 2 |
| 5 | slotted page capacity, unspanned | 257 tuples |
| 6 | storage media statements | 2 of 7 correct |
| 7 | storage model for a column aggregate | Decomposition Storage Model |

Q6 was initially answered with three marks; the lecture deck (`5. Storage.pdf`, slides
12 and 15–21) settles it at **two**. That correction is written up in
[Part III](#part-iii--the-q6-correction).

---

## Table of Contents

- [Part I — Concepts You Need](#part-i--concepts-you-need)
  - [1. The Buffer Pool](#1-the-buffer-pool)
  - [2. Replacement Policies](#2-replacement-policies)
  - [3. Disk Cost Model](#3-disk-cost-model)
  - [4. RAID](#4-raid)
  - [5. Slotted Pages](#5-slotted-pages)
  - [6. NSM vs DSM](#6-nsm-vs-dsm)
- [Part II — Question by Question](#part-ii--question-by-question)
- [Part III — The Q6 Correction](#part-iii--the-q6-correction)
- [Part IV — Cheat Sheet](#part-iv--cheat-sheet)

---

# Part I — Concepts You Need

## 1. The Buffer Pool

The buffer manager keeps disk pages in memory frames. Each frame carries metadata, and
every question in this quiz is answered by reading the right column.

```
  ┌───────────────────┬──────────────────────────────────────────────────────┐
  │ pin-count         │ how many transactions are USING the page right now   │
  │                   │   > 0  ⇒ IN USE, cannot be moved or evicted          │
  │                   │   = 0  ⇒ eviction CANDIDATE                          │
  ├───────────────────┼──────────────────────────────────────────────────────┤
  │ dirty bit         │   1    ⇒ modified in memory, MUST be flushed         │
  │                   │   0    ⇒ clean, can be overwritten for free          │
  ├───────────────────┼──────────────────────────────────────────────────────┤
  │ lastaccessed_time │ larger = more recently touched                       │
  ├───────────────────┼──────────────────────────────────────────────────────┤
  │ firstloaded_time  │ smaller = longer resident in the pool                │
  ├───────────────────┼──────────────────────────────────────────────────────┤
  │ access_count      │ how often the page has been touched                  │
  └───────────────────┴──────────────────────────────────────────────────────┘
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  THREE INDEPENDENT QUESTIONS — keep them apart                          │
  │                                                                          │
  │  CAN this page be evicted?    ─► PIN-COUNT only                          │
  │  WHICH candidate is chosen?   ─► the REPLACEMENT POLICY's column         │
  │  What does eviction COST?     ─► the DIRTY BIT                           │
  │                                                                          │
  │  The dirty bit NEVER selects the victim. Pinning NEVER breaks a tie.     │
  └──────────────────────────────────────────────────────────────────────────┘
```

### The reference table used throughout this quiz

```
  PAGE │ pin-count │ dirty │ lastaccessed │ firstloaded │ access_count
  ─────┼───────────┼───────┼──────────────┼─────────────┼──────────────
    1  │     0     │   1   │      94      │     12      │      4
    2  │     2     │   1   │      23      │     15      │     44
    3  │     0     │   0   │     101      │     46      │     13
    4  │     0     │   1   │      44      │     32      │   4333
    5  │     0     │   0   │      23      │     19      │    222
    6  │     3     │   0   │      64      │      2      │ 3423423

  PINNED (untouchable): pages 2 and 6
  EVICTION CANDIDATES : pages 1, 3, 4, 5
```

Filtering out the pinned pages *first* is what makes Q1–Q3 straightforward. Pages 2 and
6 hold the extreme values in several columns and exist purely to catch anyone who skips
that step.

## 2. Replacement Policies

```
  POLICY            VICTIM = the candidate with ...
  ──────────────────────────────────────────────────────────────────────
  FIFO              SMALLEST firstloaded_time     (oldest resident)
  LRU               SMALLEST lastaccessed_time    (coldest)
  MRU               LARGEST  lastaccessed_time    (hottest)
  TOSS-IMMEDIATE    LARGEST  lastaccessed_time    (just finished with)
  LFU               SMALLEST access_count         (least popular)
  CLOCK             LRU approximation via a reference bit
```

### FIFO vs LRU — different columns

```
  FIFO asks "who arrived first?"     ─► firstloaded_time
  LRU  asks "who was used longest    ─► lastaccessed_time
            ago?"

  A page can be an ancient resident that is still hot (low firstloaded,
  high lastaccessed) — FIFO evicts it, LRU keeps it. That is exactly the
  difference the quiz probes with page 1.
```

### Toss-immediate

```
  Frees a page the moment its LAST TUPLE has been processed.

  ⇒ the victim is the page just finished with
  ⇒ i.e. the MOST recently used unpinned page

  Counter-intuitive but deliberate: it pairs with MRU and is used for
  scan-style access (nested-loop joins) where a page, once consumed,
  will not be needed again — so caching it would only pollute the pool.
```

## 3. Disk Cost Model

```
  ACCESS TIME = SEEK + ROTATIONAL DELAY + TRANSFER
                ▲▲▲▲
                arm moves to the cylinder — DOMINATES, it is mechanical

  REDUCIBLE : seek + rotation, by placing related pages CONTIGUOUSLY
  FIXED     : transfer, determined by how many bytes you asked for

      random     : N × (seek + rot + transfer)
      sequential : 1 × (seek + rot) + N × transfer
```

A random block access costs roughly 15–35 ms on an HDD, nearly all of it mechanical.
This is why the storage manager arranges pages for maximum sequential access, and why a
**dedicated log disk** is fast: log writes are pure sequential appends on their own
spindle, with no seek contention from data-page I/O.

## 4. RAID

```
  ┌────────┬──────────────────┬───────────────────────────────────────────────┐
  │ Level  │ Mechanism        │ What the lecture deck says                    │
  ├────────┼──────────────────┼───────────────────────────────────────────────┤
  │ RAID 0 │ block striping   │ "x2 Speed on sequential reads"                │
  │        │                  │ "No Reliability"                              │
  │        │                  │ "No Gain for random block access"             │
  ├────────┼──────────────────┼───────────────────────────────────────────────┤
  │ RAID 1 │ mirroring        │ "Faster Reads from disk with lowest seek/rot" │
  │        │                  │ "Reliable to x1 disk failure"                 │
  │        │                  │ "No Gain for random block access"             │
  ├────────┼──────────────────┼───────────────────────────────────────────────┤
  │ 0+1    │ stripe + mirror  │ "Faster than x2 seq. reads"                   │
  │        │                  │ "As Reliable as RAID 1"                       │
  │        │                  │ "Random Block Reads still not improved"       │
  ├────────┼──────────────────┼───────────────────────────────────────────────┤
  │ RAID 5 │ distributed      │ survives one failure at 1 disk of overhead    │
  │        │ parity           │ instead of mirroring's 50%                    │
  └────────┴──────────────────┴───────────────────────────────────────────────┘
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  "NO GAIN FOR RANDOM BLOCK ACCESS" appears under RAID 0, RAID 1 AND     │
  │  RAID 0+1. This course measures per-request latency, not aggregate      │
  │  throughput under concurrent load. A single random block lives on a     │
  │  single disk, so no arrangement of disks speeds up that one request.    │
  └──────────────────────────────────────────────────────────────────────────┘
```

### Reliability arithmetic

```
  MTBF(array) = MTBF(single) / numdisks       ◄── more disks is WORSE

      4 disks × 100 000 h  ⇒  some disk fails every 25 000 h
      100 HDDs             ⇒  1/100 the reliability of one disk

  Redundancy raises MEAN TIME TO DATA LOSS, not the array MTBF:

      MTTDL ≈ MTBF² / ( n(n−1) × MTTR )
```

## 5. Slotted Pages

```
  ┌──────────────────────────────────────────────────────────────────────┐
  │ HEADER │ slot │ slot │ ... │       free       │ ... │ rec │ rec     │
  └──────────────────────────────────────────────────────────────────────┘
   fixed    ──── directory grows ──►   ◄──── records grow ────

  per-record cost = tuple_size + slot_reference_size
  capacity        : header + n × per_record ≤ page_size
                    n = FLOOR((page_size − header) / per_record)
```

**Unspanned** means a record must fit entirely inside one page, so the remainder is
wasted — hence the floor.

## 6. NSM vs DSM

```
  N-ARY STORAGE MODEL (NSM) — row store
  ┌─────────────────────────────────────────────────────────────────┐
  │ [id|name|price|stock] [id|name|price|stock] [id|name|price|...] │
  └─────────────────────────────────────────────────────────────────┘
    whole tuples contiguous
    ✓ SELECT * WHERE id = ?      one page fetch gives the whole row
    ✗ SELECT AVG(stock)          drags every unused column through the pool

  DECOMPOSITION STORAGE MODEL (DSM) — column store
  ┌──────────────┐ ┌──────────────┐ ┌──────────────┐ ┌──────────────┐
  │ id id id id  │ │ name name .. │ │ price price  │ │ stock stock  │
  └──────────────┘ └──────────────┘ └──────────────┘ └──────────────┘
    each attribute contiguous
    ✓ SELECT AVG(stock)          reads ONLY the stock segment
    ✗ SELECT *                   must stitch the row from every segment
```

```
  MATCH THE MODEL TO THE WORKLOAD

      OLTP  : point reads/writes of whole tuples    ─► NSM
      OLAP  : aggregates over few columns, many rows ─► DSM

  DSM also compresses better (one type per segment) and vectorises
  aggregation well, because the values are adjacent in memory.
```

---

# Part II — Question by Question

---

## Q1 — FIFO: which page is written back? ✅ **Page 1**

```
  FIFO = evict the EARLIEST LOADED page, among EVICTION CANDIDATES.

  firstloaded_time, pinned pages struck out:

      page 6 :   2   ✗ pin-count 3  ─ oldest overall, but UNTOUCHABLE
      page 1 :  12   ✓ pin-count 0  ◄── oldest CANDIDATE
      page 2 :  15   ✗ pin-count 2
      page 5 :  19   ✓
      page 4 :  32   ✓
      page 3 :  46   ✓
```

```
  ⇒ VICTIM = page 1

  The question asks which page is WRITTEN BACK, and page 1's dirty bit
  is 1, so it genuinely must be flushed before its frame is reused.
```

```
  THE TRAP: page 6 has firstloaded_time = 2, by far the oldest. It is
  pinned three times, so it cannot be evicted at all. Filter by
  pin-count BEFORE looking at any other column.
```

## Q2 — LRU: which page is evicted? ✅ **Page 5**

```
  LRU = evict the SMALLEST lastaccessed_time, among candidates.

      page 5 :  23   ✓ pin-count 0   ◄── coldest CANDIDATE
      page 2 :  23   ✗ pin-count 2   ─ ties on 23, but UNTOUCHABLE
      page 4 :  44   ✓
      page 6 :  64   ✗ pin-count 3
      page 1 :  94   ✓
      page 3 : 101   ✓
```

```
  ⇒ VICTIM = page 5

  Page 5 is CLEAN (dirty = 0), so eviction costs nothing — the frame is
  simply overwritten with no disk write.
```

```
  Note how Q1 and Q2 give DIFFERENT answers from the same table:
      FIFO looks at firstloaded_time  ─► page 1
      LRU  looks at lastaccessed_time ─► page 5
  Page 1 is an old resident that is still relatively hot (lastaccessed 94).
  FIFO throws it out; LRU keeps it. That contrast is the point of the pair.
```

## Q3 — Toss-immediate: which page is evicted? ✅ **Page 3**

```
  TOSS-IMMEDIATE frees a page as soon as its last reader is done,
  so the victim is the MOST recently used unpinned page.

      page 3 : 101   ✓ pin-count 0   ◄── highest, and the max overall
      page 1 :  94   ✓
      page 6 :  64   ✗ pinned
      page 4 :  44   ✓
      page 2 :  23   ✗ pinned
      page 5 :  23   ✓
```

```
  ⇒ VICTIM = page 3

  It is also CLEAN (dirty = 0), which fits the name: it can be tossed
  with no write-back whatsoever.
```

```
  WHY "MOST recently used" and not least:
      the policy assumes the page has just been CONSUMED by a scan and
      will not be revisited. Keeping it would only pollute the pool.
      Toss-immediate is the companion of MRU, and the OPPOSITE of LRU.
```

## Q4 — Pinned **and** dirty ✅ **Page 2**

> Select the option representing all pages that **cannot be moved** but have to
> **eventually be flushed** back to disk.

```
  This is an INTERSECTION of two conditions, not a union.

      "cannot be moved"            = pinned (pin-count > 0)  ─► {2, 6}
      "must eventually be flushed" = dirty (dirty bit = 1)    ─► {1, 2, 4}

                 pinned                    dirty
              ┌──────────┐            ┌──────────────┐
              │    6     │            │   1      4   │
              │      ┌───┴────────────┴───┐          │
              │      │       page 2       │          │
              │      └───┬────────────┬───┘          │
              └──────────┘            └──────────────┘
                              ▲
                         INTERSECTION = { 2 }
```

```
  ⇒ ANSWER: Page 2    (pin-count 2, dirty 1)

  page 6 : pinned but CLEAN  ⇒ never needs flushing
  page 1 : dirty but UNPINNED ⇒ CAN be moved right now
  page 4 : dirty but UNPINNED ⇒ CAN be moved right now
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  THE TRAP OPTION is "Pages 1, 2 and 4" — that is the UNION of the        │
  │  dirty pages, ignoring the pinning requirement entirely. The word        │
  │  "but" in the question is the conjunction.                               │
  └──────────────────────────────────────────────────────────────────────────┘
```

## Q5 — Tuples per 16000 B slotted page ✅ **257 tuples**

```
  page size   16000 B
  header         11 B
  slot ref        3 B  per record
  Book(ISBN char(11), title char(26), author char(22))
  UNSPANNED
```

### Computation

```
  tuple size      = 11 + 26 + 22                  = 59 B
  per-record cost = 59 (tuple) + 3 (slot ref)     = 62 B

      11 + 62n  ≤  16000
           62n  ≤  15989
             n  ≤  257.88          ⇒   n = 257
```

### Verification both ways

```
  257 × 62 + 11 = 15934 + 11 = 15945 B   ≤ 16000   ✓  fits
  258 × 62 + 11 = 15996 + 11 = 16007 B   > 16000   ✗  does not fit

  free space = 16000 − 15945 = 55 B,  and 55 < 62
  ⇒ 257 is exactly the capacity
```

### Layout

```
  ┌────────┬────────────────────┬────────┬──────────────────────────────┐
  │ HEADER │ 257 slot refs      │  free  │ 257 records                  │
  │  11 B  │ 257 × 3 = 771 B    │  55 B  │ 257 × 59 = 15163 B           │
  └────────┴────────────────────┴────────┴──────────────────────────────┘
   └──────────────────────────  16000 B  ────────────────────────────┘
```

```
  TWO TRAPS
     dividing by 59 instead of 62  ⇒ 271, forgets the slot directory
     rounding 257.88 up to 258     ⇒ UNSPANNED forbids a partial record,
                                     so the 55 leftover bytes are wasted
```

## Q6 — Storage media statements ✅ **two correct**

**Mark these two:**

```
  ✅ "A secondary log hard disk can be used to speed up write operations"

      The deck's "HDD Insights — Writes" slide shows a dedicated Log Disk
      receiving SEQUENTIAL APPENDS, separate from the data disk.
      Its own spindle ⇒ no seek contention with data-page I/O
      ⇒ commits return at near-sequential speed.

  ✅ "SSDs and HDDs can both maintain all data written even after a power outage"

      Slide 10 groups both under non-volatile storage, below the
      volatility line in the memory hierarchy. Different mechanisms
      (flash cells vs. magnetic domains), same persistence guarantee.
```

**Leave these five:**

```
  ✗ "In RAID 0 we effectively half the MTBF since there are two disks
     and thus we get more reliability"

      The arithmetic is right — MTBF' = MTBF / numdisks (slide 16) — but
      the conclusion is INVERTED. Halved MTBF means failures arrive twice
      as often. Slide 19 lists RAID 0 as "No Reliability".

  ✗ "RAID 0+1 can offer double data access speeds for either sequential
     or random block reads"

      Slide 20: "Faster than x2 seq. reads / As Reliable as RAID 1 /
      Random Block Reads still not improved".
      The "either ... or" claims BOTH, and the random half is explicitly
      denied. Slide 19 repeats "No Gain for random block access" for
      RAID 0 and RAID 1 alike.

  ✗ "Mirroring does not improve throughput since we can only read from
     one disk at a time"

      Slide 19 (RAID 1): "Faster Reads from disk with lowest seek/rot. IO".
      Slide 17: "Multiplexed reads/writes across disks → Higher Access
      Throughput". Both copies are readable and the disks are independent.
      What mirroring does NOT help is WRITES — every write hits both disks.

  ✗ "Ordering our data across contiguous pages on disk makes no difference
     since a full sequential scan is unavoidable"

      Slide 12: the storage manager "generally aims to arrange pages for
      maximum sequential access", because sequential access avoids the
      seek and most of the rotation (~15–35 ms per random block).
      Ordering matters enormously.

  ✗ "four hard disks with MTBF 100000 hours each in RAID 5 gives an MTBF
     of 50000 since distributed parity can increase reliability"

      100000 / 4 = 25000 h, not 50000 (slide 16 formula; slide 17:
      "100 HDDs = 1/100 reliability"). And parity buys survival of ONE
      disk failure — it raises MEAN TIME TO DATA LOSS, not array MTBF.
      Wrong number AND wrong mechanism.
```

## Q7 — Storage model for `SELECT AVG(StockUnits) FROM PRODUCT` ✅ **DSM**

**Decomposition Storage Model (column store).**

```
  The query touches ONE attribute across EVERY row — the canonical
  OLAP access pattern.

  NSM (row store)
  ┌────────────────────────────────────────────────────────────────┐
  │ [id|name|desc|price|stock] [id|name|desc|price|stock] ...      │
  └────────────────────────────────────────────────────────────────┘
       ▲         ▲    ▲    ▲      only `stock` is wanted, but the whole
       └─────────┴────┴────┘      tuple is pulled into the buffer pool
       wasted I/O on every page

  DSM (column store)
  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌────────────────────────┐
  │ id ...   │ │ name ... │ │ price ...│ │ stock stock stock ...  │
  └──────────┘ └──────────┘ └──────────┘ └────────────────────────┘
                                          ▲
                                   read ONLY this segment
```

```
  DSM ADVANTAGES HERE
     • minimal I/O — only the StockUnits pages are fetched
     • better cache locality — values adjacent in memory
     • better compression — one data type per segment
     • vectorised aggregation over a dense array

  THE TRADEOFF WORTH KNOWING
     SELECT * FROM PRODUCT WHERE id = ?  favours NSM, because DSM would
     have to reassemble the row from every column segment.
     The question specifies this aggregate runs OFTEN, which settles it.
```

---

# Part III — The Q6 Correction

Q6 was first answered with **three** marks; the correct count is **two**. The extra mark
was on the RAID 0+1 statement.

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  INITIAL ANSWER (wrong):                                                 │
  │     ✓ RAID 0+1 doubles speed for sequential OR random reads              │
  │     ✓ secondary log disk speeds up writes                                │
  │     ✓ SSDs and HDDs persist after power loss                             │
  │                                                                          │
  │  CORRECTED ANSWER:                                                       │
  │     ✓ secondary log disk speeds up writes                                │
  │     ✓ SSDs and HDDs persist after power loss                             │
  └──────────────────────────────────────────────────────────────────────────┘
```

### Why the RAID 0+1 statement fails

```
  The lecture deck is explicit, and it is explicit THREE times:

      slide 19, RAID 0  :  "No Gain for random block access"
      slide 19, RAID 1  :  "No Gain for random block access"
      slide 20, RAID 0+1:  "Random Block Reads still not improved"

  RAID 0+1 is striping plus mirroring, so it inherits the limitation
  from both halves. The x2 figure applies to SEQUENTIAL reads only.

  THE WORDING MATTERS: "for either sequential or random block reads"
  asserts the speedup in BOTH cases. The sequential half is right; the
  random half is explicitly denied. A conjunction fails if one half fails.
```

### The reasoning behind the slides

```
  A single random block lives ENTIRELY ON ONE DISK.

      striping  ─► gives no parallelism for ONE block's fetch
      mirroring ─► lets you pick whichever copy has the lower
                   seek/rotational delay, which trims LATENCY
                   somewhat but is not a 2x throughput gain

  The error was reasoning about AGGREGATE THROUGHPUT under concurrent
  load — where mirroring genuinely does roughly double read capacity —
  rather than the PER-REQUEST framing the course uses.
```

### The pattern shared by statements 1, 3 and 5

```
  Each pairs a plausible number or mechanism with a conclusion pointing
  the wrong way:

    #1  MTBF/n is CORRECT arithmetic  ─► "thus more reliability"   ✗ inverted
    #3  "one disk at a time"           ─► false premise, and the deck
                                          credits RAID 1 with faster reads
    #5  parity DOES help reliability   ─► but 50000 matches no quantity;
                                          25000 h is time-to-first-failure,
                                          and MTTDL is far larger

  ⇒ READ THE JUSTIFICATION CLAUSE, not just the claim. On this question
    type the "since ..." half is where the error usually hides.
```

---

# Part IV — Cheat Sheet

### Final answers

| Q | Answer |
|---|---|
| 1 | **Page 1** — FIFO, oldest unpinned (firstloaded 12), and dirty so it must be flushed |
| 2 | **Page 5** — LRU, coldest unpinned (lastaccessed 23), clean |
| 3 | **Page 3** — toss-immediate takes the most recently used unpinned page (101), clean |
| 4 | **Page 2** — the only page both pinned and dirty |
| 5 | **257 tuples** |
| 6 | **secondary log disk** + **SSD/HDD persistence** |
| 7 | **Decomposition Storage Model** |

### Rules worth memorising

```
  1.  Filter out pin-count > 0 FIRST. Pinned pages are untouchable.
  2.  FIFO  = min firstloaded_time.
  3.  LRU   = min lastaccessed_time.
  4.  MRU / TOSS-IMMEDIATE = MAX lastaccessed_time.
  5.  LFU   = min access_count.
  6.  The POLICY picks the victim; the DIRTY BIT only sets the cost.
  7.  "Cannot be moved" = pinned.  "Must be flushed" = dirty.
      Both together = INTERSECTION.
  8.  Slotted page per-record cost = tuple_size + slot_size.
  9.  UNSPANNED ⇒ FLOOR; leftover bytes are wasted.
 10.  ACCESS = SEEK + ROTATION + TRANSFER; SEEK dominates.
 11.  Contiguous layout is the single biggest I/O win available.
 12.  A dedicated LOG DISK makes commits fast via sequential appends.
 13.  HDD and SSD are both NON-VOLATILE.
 14.  RAID 0: x2 sequential reads, NO random gain, NO reliability, MTBF/n.
 15.  RAID 1: faster reads, survives 1 failure, NO random gain, 50% overhead.
 16.  RAID 0+1: faster than x2 sequential, as reliable as RAID 1,
      random block reads STILL not improved.
 17.  MTBF(array) = MTBF/n. Redundancy raises MTTDL, not MTBF.
 18.  Single-column aggregate over many rows ⇒ DSM. Whole-tuple access ⇒ NSM.
```

### Procedure — any buffer replacement question

```
  1. Cross out every page with pin-count > 0.
  2. Identify the policy's column:
         FIFO ─► firstloaded      LRU ─► lastaccessed (min)
         MRU / toss ─► lastaccessed (max)      LFU ─► access_count
  3. Pick the extreme among the SURVIVING candidates.
  4. Report the dirty bit separately: flush needed, or free discard.
```

### Procedure — records per page

```
  1. tuple_size  = sum of fixed field widths  (char(n) is exactly n bytes)
  2. per_record  = tuple_size + slot_reference_size
  3. usable      = page_size − header_size
  4. n = floor(usable / per_record)
  5. VERIFY both directions:
         header + n     × per_record ≤ page_size
         header + (n+1) × per_record > page_size
```

### Storage model decision

```
  how many COLUMNS does the query touch?
      few  ─┬─ over MANY rows   ─► DSM (column store)
            └─ over ONE row     ─► either; NSM if the row is also fetched whole
      all / most ──────────────── ─► NSM (row store)

  aggregate + full scan + narrow projection  ─► DSM
  point lookup + SELECT *                     ─► NSM
```
