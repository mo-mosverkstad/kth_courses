# Lecture Quiz L5 — Database Storage

**22 questions · 19 points.** Built slide by slide from lecture 5 (`5. Storage.pdf`, 61 slides).
Every question cites the slides it tests. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Course conventions used throughout: **decimal KB** (1 KB = 1000 B, 2 KB = 2000 B, 8 KB = 8000 B,
12 KB = 12000 B, 32 KB = 32000 B), decimal TB/PB (1 PB = 1000 TB), `CHAR(n)` = n bytes, `INT` = 4 B.

---

## Reference data

### Figure R — the slide-21 RAID 5 layout (used by Q11)

```
     Disk 0     Disk 1     Disk 2     Disk 3
   ┌───────┐  ┌───────┐  ┌───────┐  ┌───────┐
   │  A1   │  │  A2   │  │  A3   │  │ [Ap]  │   stripe A
   │  B1   │  │  B2   │  │ [Bp]  │  │  B3   │   stripe B
   │  C1   │  │ [Cp]  │  │  C2   │  │  C3   │   stripe C
   │ [Dp]  │  │  D1   │  │  D2   │  │  D3   │   stripe D
   └───────┘  └───────┘  └───────┘  └───────┘
   [xp] = parity block of stripe x, e.g. Ap = A1 xor A2 xor A3
```

### Table P — page table, the slide 32/38/39/40 columns merged (used by Q14)

```
  ┌──────┬───────────┬───────────┬────────────┬────────────┬─────────────┐
  │ page │ pin-count │ dirty bit │ accesstime │ whenLoaded │ accessCount │
  ├──────┼───────────┼───────────┼────────────┼────────────┼─────────────┤
  │  21  │     0     │     1     │     52     │      8     │      40     │
  │  22  │     3     │     0     │     15     │      3     │       1     │
  │  23  │     0     │     0     │     77     │     30     │       6     │
  │  24  │     0     │     0     │     26     │     21     │     950     │
  │  25  │     1     │     1     │     90     │     44     │       2     │
  └──────┴───────────┴───────────┴────────────┴────────────┴─────────────┘
  larger time = more recent
```

---

## Q1. The two architecture diagrams. (1 pt) · slides 3–5, 22, 41

(a) Slide 3, "DBMS Architecture". Order the five boxes from top to bottom, and name the two boxes
the pink arrows point at (the part of the stack this lecture is about).

```
  boxes:  Relational Model · Actual Data: Memory, Files, Disks etc. · Applications ·
          RDBMS - Relational Database Management System · SQL

  top → bottom:  1 ________  2 ________  3 ________  4 ________  5 ________
  pink arrows point at:  ________________ and ________________
```

(b) Slide 4, "Database Storage Architecture" (repeated on slides 22 and 41). Fill in the blanks.

```
        DBMS                        (4)          Hardware Storage
   ┌──────────────────┐            ┌────┐
   │       …          │            │____│
   │  (1) ___________ │            │    │        ┌──────────────┐
   │        ▼         │            │    │   ┌───►│  (5) _______ │  RAM
   │  (2) ___________ │────────────┼────┼───┘    └──────▲───────┘
   │        ▼         │            │    │               │ IO Reads/Writes
   │  (3) ___________ │────────────┼────┼───┐    ┌──────▼───────┐
   └──────────────────┘            │    │   └───►│  (6) _______ │  HDDs, tape
                                   └────┘        └──────────────┘

   Query Execution Time ≈ (7) ________ Time  ⇒  DBMS aims to minimise (7)
```

(c) Slide 5. Complete:

```
  Most databases existing today are ________-oriented.
  Data is persisted in ________ memory and accessed and processed in ________ memory.
  "Module that maintains/organises files of a database"                      = ________ Manager
  "Module that decides how data moves between volatile and non-volatile memory" = ________ Manager
```

---

## Q2. The Storage 101 pyramid. (1 pt) · slides 6–8

(a) Order these seven media from fastest to slowest, as stacked on the slide, and mark where the
dotted "power off?" line runs.

```
  Hard Disk Drive · CPU Cache · Magnetic Tapes · CPU Registers ·
  Solid State Device (SSD) · Main Memory (DRAM) · Network Storage / Optical Disks

  1 ______  2 ______  3 ______  ┄┄ power-off line ┄┄  4 ______  5 ______  6 ______  7 ______
                                (check that it falls where you put it: after # ____ )
```

(b) The slide decorates the latency column with a rocket, a car and a horse cart. Make the analogy
exact: stretch the slide's latencies so that one CPU-register access (0.5 ns) takes **1 second**.

```
  DRAM (100 ns)              ____________ s   (≈ ______ min)
  SSD  (150k ns)             ____________ s   (≈ ______ days)
  HDD  (10M ns)              ____________ s   (≈ ______ days)
  Magnetic tape (1B+ ns)     ____________ s   (≈ ______ years)
```

(c) With the slide's numbers: an SSD access is ______ × slower than DRAM, and an HDD access is
≈ ______ × slower than an SSD.

---

## Q3. The storage hierarchy as worded on the slide. (0.5 pts) · slide 9

Fill in the grid with the slide's own phrases. Pick from the bank; every phrase is used once.

```
  bank:  archiving layer · persistence layer · active processing layer ·
         Fast Random Access · Longevity · High Throughput, Sequential Access ·
         Registers, Cache, DRAM · HDD, SSD · Magnetic Tapes, Glass

  ┌────────────┬──────────────────────┬───────────────────────────┬──────────────────────┐
  │ layer      │ nickname on slide    │ "Goal:"                   │ examples on slide    │
  ├────────────┼──────────────────────┼───────────────────────────┼──────────────────────┤
  │ Primary    │ ____________________ │ _________________________ │ ____________________ │
  │ Secondary  │ ____________________ │ _________________________ │ ____________________ │
  │ Tertiary   │ ____________________ │ _________________________ │ ____________________ │
  └────────────┴──────────────────────┴───────────────────────────┴──────────────────────┘

  The box beside the list says: "ALL database data is stored on ________ ________".
```

---

## Q4. HDD anatomy and the access drilldown. (1 pt) · slides 10–12

(a) Mark all statements that match slides 10–11.

```
[ ]  Magnetic grains form magnetic regions, and the head both detects (reads) the
     magnetisation direction and changes it.

[ ]  The sector is the logical access unit; the OS chooses its size when the disk
     is formatted.

[ ]  The slide gives the sector as 1–8 KB and says the sector borders (10%) are not
     magnetised.

[ ]  The DBMS works in blocks because blocks map to memory pages seamlessly, while
     the sector size can vary per HDD.

[ ]  From slide 11 on, "page" and "block" name different units: a page is a group
     of blocks.
```

(b) Use the slide-12 drilldown with these choices: controller signal **1 ms**, seek **12 ms** of
movement **+ 2 ms** start/stop, rotation at the slide's **5 ms** average, transfer "**~1 ms for a
32 KB Block**" (transfer time grows linearly with block size).

```
  total time for one random 32 KB block                 ____________ ms
  transfer time for one 8 KB block                      ____________ ms
  total time for one random 8 KB block                  ____________ ms
  share of that total spent on seek + start/stop + rotation   ______ %
  does the 8 KB total fall inside the slide's "~15-35ms per block"?   ( ) yes  ( ) no
```

(c) Which three delays does slide 12 label "Important Delays to Minimise"?
______________ · ______________ · ______________

---

## Q5. HDD Insights #1: random vs sequential. (1 pt) · slide 13

Use the Q4(b) numbers for 8 KB blocks. A scan reads **200** blocks.

Model: **random** = every block pays controller + seek + start/stop + rotation + transfer.
**Sequential** (the next block each time) = controller + seek + start/stop + rotation **once**, then
only the transfer of each block.

```
  (a) 200 randomly placed blocks            ____________ ms
  (b) 200 consecutive blocks                ____________ ms
  (c) speed-up of (b) over (a)              ≈ ____________ ×
```

(d) The sequential bar on slide 13 is not pure transfer. What does the note beside it say?

```
( )  "no seek at all on the next block"
( )  "still need to cross some tracks/sectors"
( )  "rotation is avoided by double buffering"
( )  "transfer dominates for sequential reads"
```

(e) Complete the slide's conclusion: "DBMS Storage Manager generally aims to arrange pages for
maximum ____________ ____________".

---

## Q6. HDD Insights #2 and #3: the four pictures. (0.5 pts) · slides 14–15

Match each picture to what it shows. One description is not on slides 14–15.

```
  Picture                               Description
  A  (Double) Buffering                 p  pages 1, 2, 3 … are copied from disk into memory before
                                           they are requested; the CPU works on page 1
  B  Prefetching                        q  writes are first appended sequentially to their own disk,
                                           then sorted and written into the pages of a second disk
                                           that serves the reads
  C  Log Disk                           r  writes go to an SSD; the disc controller syncs them to an
                                           HDD, from which pages are read
  D  Writes on Flash/SSD                s  each write goes to two identical disks and reads come from
                                           the faster one
                                        t  while one CPU works on "page", the "next" page is already
                                           being read from disk into a second memory buffer

  A ___   B ___   C ___   D ___          On the Log Disk picture, the two words on the arrow from
                                         the log disk to the Read Disk are ________ and ________.
```

---

## Q7. HDDs — Failures. (0.5 pts) · slide 16

(a) The slide's own example: "x100 random disks of 200000h MTBF" gives an array MTBF of
____________ h.

(b) A data centre runs **250** disks with an MTBF of **300 000 h** each. Expected time until some
disk fails: ____________ h = ____________ days.

(c) With the same disks, what is the **smallest** number of disks for which a failure is expected
more often than once a week (MTBF' < 168 h)? ____________

(d) Mark all correct statements.

```
[ ]  The slide says disks wear down and break after a number of uptime hours and a
     number of operations.

[ ]  MTBF is approximated by the manufacturer based on average use.

[ ]  By the slide's formula, adding disks to a system lowers the time until the
     first disk failure.

[ ]  By the slide's formula, 100 disks of 200000 h MTBF fail on average every
     20 000 000 h, because the load is spread over 100 disks.
```

---

## Q8. The RAID figure: buses, the logical disk, and two kinds of striping. (1 pt) · slide 18

(a) Fill in the labels of the left half of the slide.

```
   ┌────┐ ┌────┐  …  ┌────┐   Many Physical HDDs
   └─┬──┘ └─┬──┘     └─┬──┘
     │ (1) ___________ │
   ┌─┴─────────────────┴─┐            ┌ ─ ─ ─ ─ ─ ┐
   │   (2) ____________  │ ┄┄┄┄┄┄┄┄┄  │ 1 (3) ____ │  HDD
   └──────────┬──────────┘            └ ─ ─ ─ ─ ─ ┘
              │ (4) ___________
            [CPU]

   RAID, as expanded on this slide: "Redundant Array of ____________ Disks"
```

(b) The slide's striping figure, redone. Disks are numbered from 0.

```
  bit striping, as in figure (a): bits b0 … b7 over 4 disks.  Disk holding b5:  Disk ____
                                                              Bits on Disk 3:   ____ and ____
  block striping, as in figure (b): file A = A1 … A6 over 3 disks, round robin.
                                                              Blocks on Disk 1: ____ and ____
```

(c) Mark all statements that match slide 18.

```
[ ]  Striping is listed under the heading "Performance".
[ ]  The slide claims "Multiplexed reads/writes across disks" and "Higher Access Throughput".
[ ]  The slide shows striping at bit level and at block level.
[ ]  The slide claims that 100 HDDs give 100 × the reliability of one HDD.
[ ]  The RAID controller hides the physical disks: the CPU sees one logical HDD.
```

---

## Q9. Draw the "File: A B C D" figure for a bigger file. (1 pt) · slides 18–20

The slides use a 4-block file A B C D. Your file has **8 blocks: A B C D E F G H**. Draw each
layout the way slides 19–20 do (blocks go round robin, starting at Disk 0).

```
  (a) RAID 0, block striping, 2 disks     Disk 0: ______________   Disk 1: ______________

  (b) RAID 1, mirroring, 2 disks          Disk 0: ______________   Disk 1: ______________

  (c) RAID 0+1, 4 disks (a RAID 0 pair, mirrored as on slide 20)
      Disk 0: ____________   Disk 1: ____________   Disk 2: ____________   Disk 3: ____________
```

Simplified timing model: one disk reads one block per time unit; disks work in parallel; ignore
seek and rotation.

```
  (d) read the whole file sequentially:  single disk ____ units · RAID 0 on 2 disks ____ units ·
      RAID 0 on 3 disks ____ units · RAID 0+1 with all 4 disks serving ____ units
  (e) read only block E (one random block):   single disk ____ unit(s) · RAID 0 on 2 disks ____ unit(s)
```

---

## Q10. What slides 17, 19 and 20 claim for mirroring, RAID 0, RAID 1 and RAID 0+1. (1 pt) · slides 17, 19–20

(a) The mirroring/shadowing picture (slide 17). Fill in the labels.

```
                 Write ________
   writes ──┬──────────► [disk] ──► "Read if other disk ________"
            │       ________ Disk
            └──────────► [disk] ──► "Read ________"
```

(b) For each property, tick every level the slides credit with it.

```
  ┌────┬──────────────────────────────────────────────┬────────┬────────┬──────────┐
  │    │ property                                     │ RAID 0 │ RAID 1 │ RAID 0+1 │
  ├────┼──────────────────────────────────────────────┼────────┼────────┼──────────┤
  │ 1  │ x2 speed on sequential reads (exactly)       │  [ ]   │  [ ]   │   [ ]    │
  │ 2  │ faster than x2 on sequential reads           │  [ ]   │  [ ]   │   [ ]    │
  │ 3  │ survives one disk failure                    │  [ ]   │  [ ]   │   [ ]    │
  │ 4  │ "No Reliability"                             │  [ ]   │  [ ]   │   [ ]    │
  │ 5  │ speeds up a random block access              │  [ ]   │  [ ]   │   [ ]    │
  └────┴──────────────────────────────────────────────┴────────┴────────┴──────────┘
```

---

## Q11. RAID 5 on the slide's four disks. (1 pt) · slide 21

Use Figure R (Reference data).

(a) Which disk holds the parity block of stripe C? Disk ____

(b) **Disk 2** fails. List the four blocks lost and the xor that rebuilds each from the survivors.

```
  lost block     rebuilt as
  ________   =   ______ xor ______ xor ______
  ________   =   ______ xor ______ xor ______
  ________   =   ______ xor ______ xor ______
  ________   =   ______ xor ______ xor ______
```

(c) Stripe C holds 8-bit blocks: **C1 = 11001010**, **C3 = 01110001**, **Cp = 00011101**.
Rebuild C2 = ____________

(d) Parity blocks per disk in Figure R: Disk 0 __ · Disk 1 __ · Disk 2 __ · Disk 3 __.
Which slide bullet does this illustrate? "________________________"

(e) Fraction of raw capacity holding data: 4-disk RAID 5 ______ %, the 4-disk RAID 0+1 of slide 20
______ %. Which slide bullet does the difference illustrate? "(________________________)"

(f) True or false: "RAID 2-4 have been deprecated." ( ) T ( ) F

---

## Q12. Buffer management walk-through with the slide-30 page table. (1 pt) · slides 23–27, 30

The DB buffer has **3 frames** ("fixed number of pages"), initially empty. Rules from slides 23 and 30:
`fetch p` loads p if absent and adds 1 to its pin-count · `update p` sets the dirty bit to 1 (p is
pinned) · `release p` subtracts 1 from the pin-count.

```
  step  1 fetch 4    2 fetch 7    3 update 7    4 fetch 9    5 fetch 4    6 release 9
```

(a) Fill in the page table after step 6, and label each row with slide 30's own label
("should be written but not yet", "cannot be evicted yet", "can be evicted").

```
  page │ pin-count │ dirty bit │ slide-30 label
  ─────┼───────────┼───────────┼──────────────────────────────
    4  │   ____    │   ____    │ ______________________________
    7  │   ____    │   ____    │ ______________________________
    9  │   ____    │   ____    │ ______________________________
```

(b) Step 7 is `fetch 2`. Which page is evicted? ______ Does it need a disk write first? ( ) yes ( ) no

(c) Then: `update 2`, `release 2`, `release 7`. Step 11 is `fetch 5`.

```
  eviction candidates now:                       ____________
  disk writes needed before page 5 can be read,
  whichever candidate is chosen:                 ____________
  the pinned page that stays in memory:          ____________
```

(d) Slide 27 asks "Can we write back pages 1,3 to disk?". Under slide 30's rule, may the buffer
manager write page 7 back to disk right after step 6? ( ) yes ( ) no — because ____________

---

## Q13. Operating Systems 101? — complete the slide. (0.5 pts) · slides 28–29

Fill in from the bank (two words are not used): `agnostic · prefetching · replacement policy ·
in-memory · manually · mmap · swap · infinite · disk-oriented · LRU`

```
  1  The OS can give the illusion of "________" memory through memory mapping (________).
  2  OS can ________ pages on disk automatically.
  3  BUT the OS is ________ of page access patterns (reads, writes).
  4  The DBMS can do better page ________ knowing what it needs next.
  5  The DBMS knows which thread/process is using which page and thus it can apply an
     optimal buffer ________.
  6  Virtual Memory is scarcely used, for ________ databases only.
  7  Disk-oriented databases do memory management ________.
```

---

## Q14. Read the policy off the victim. (1 pt) · slides 31–32, 38–40

Use Table P. Only pages with pin-count 0 may be evicted.

(a) Three eviction events are observed. For each, write **every** slide-31 policy (LRU, Toss
Immediate, Expected Reuse, Clock, FIFO) whose rule picks exactly that page. Write "cannot tell" for a
policy whose information is not in Table P.

```
  page 24 evicted  →  ____________________
  page 21 evicted  →  ____________________
  page 23 evicted  →  ____________________
  Clock            →  ____________________
```

(b) Of those victims, which one costs a disk write first? ______

(c) A student forgets to cross out pinned pages. What would they answer for LRU ____, FIFO ____,
Toss Immediate ____, Expected Reuse ____?

(d) Match each remark on the policy slides to its policy.

```
  1  "Data-agnostic policy (similar to that of OS virtual memory)"            ________
  2  "Less maintenance than LRU (no access timestamps)"                       ________
  3  "Problematic for very popular pages"                                     ________
  4  "Simple but effective if the access pattern is known (e.g., equijoin
      on blocks)"                                                              ________
  5  "Use Statistics about 'popularity of pages'"                             ________
  6  "Alternative to LRU with no timestamp"                                   ________
```

---

## Q15. Continue the slide's Clock. (1 pt) · slides 33–36

(a) On slides 33–36 ("Fetch page 5!"), which page is evicted, and what happens to page 1 on the way?
Evicted: page ____. Page 1: its bit goes from ____ to ____ and it stays.

(b) Start from the **end state of slide 36** (positions clockwise from the top):

```
                 top:  page 1  (bit 0)
   left: page 3 (bit 0)          right: page 5 (bit 1)   ◄── hand
                 bottom: page 2 (bit 1)
```

Rules, exactly as the slides animate them:
- hit: set the page's bit to 1; the hand does not move;
- miss: look at the frame under the hand. Bit 1 → set it to 0 and move the hand one frame clockwise.
  Bit 0 → evict that page, load the new page there with bit 1, and **leave the hand on it** (as on
  slide 36, where the hand points at the new page 5).

Reference string: **6, 1, 7, 8**

```
  ref │ hit/miss │ bits cleared (in order) │ evicted │ hand points at
  ────┼──────────┼─────────────────────────┼─────────┼───────────────
   6  │  ______  │  ____________________   │  _____  │  page _____
   1  │  ______  │  ____________________   │  _____  │  page _____
   7  │  ______  │  ____________________   │  _____  │  page _____
   8  │  ______  │  ____________________   │  _____  │  page _____

  final:  top ____(_)   right ____(_)   bottom ____(_)   left ____(_)
```

---

## Q16. Sequential flooding on the slide's "equijoin on blocks". (1 pt) · slides 37, 39

A block equijoin with **3 frames**, initially empty. Outer relation R has pages r1, r2; inner
relation S has pages s1, s2, s3. Request string (times 1–8):

```
  time   1   2   3   4   5   6   7   8
  page   r1  s1  s2  s3  r2  s1  s2  s3
```

- the current outer page stays pinned while S is scanned for it; r1 is released just before r2 is
  requested; inner pages are released right after they are read;
- accesstime = time of the page's latest request; whenLoaded = time it was loaded;
- LRU evicts the smallest accesstime, FIFO the smallest whenLoaded, Toss Immediate the **largest**
  accesstime (the latest page), always among unpinned pages only.

```
                              LRU                FIFO               Toss Immediate
  hits                        ____               ____               ____
  victims, in order           ______________     ______________     ______________
  frames after time 8         ______________     ______________     ______________
```

Mark all correct statements.

```
[ ]  Slide 37 calls this "sequential flooding": queries such as a block join or
     selecting a whole table access pages only once and bloat the buffer.

[ ]  Slide 37 names LRU and Clock as susceptible to sequential flooding.

[ ]  The trace shows that FIFO avoids sequential flooding.

[ ]  Toss Immediate bets that "the latest page will not be used again".

[ ]  Toss Immediate evicts the page with the smallest accesstime.
```

---

## Q17. Serialising tuples, the fixed page array, and when pages are not enough. (1 pt) · slides 43–45, 47

(a) Redo slide 43 with a new record and a **2 KB** page. Ignore the page's count field, as slide 43 does.

```
  TYPE book = RECORD
    ISBN  : CHAR(13);
    title : CHAR(40);
    year  : INT;
  END

  record size                     ____________ B
  tuples per page                 ____________
  bytes left unused per page      ____________ B
  pages for 2000 books            ____________
```

Why does the slide floor 27.78 to 27 instead of rounding to 28? (one line) ____________________

(b) A fixed page array holds Tuple 1 … Tuple 5 with "count : 5". Draw it after "Delete Tuple 2", the
way slides 44–45 do.

```
   ┌──────────────┐
   │ count : ____ │
   │ ____________ │
   │ ____________ │
   │ ____________ │
   │ ____________ │
   │ ____________ │
   └──────────────┘
```

Name the two problems slide 45 lists for this layout: ______________ · ______________

(c) Match each situation to the slide-47 mechanism (unspanned · spanned · overflow page ·
BLOB/CLOB).

```
  1  a 3000 B tuple does not fit in the 1200 B left on the page; the complete tuple
     is added to a new page                                            ____________
  2  1200 B of the tuple stay; the rest goes to a new page and the old part points
     to it                                                             ____________
  3  one very large VARCHAR value is moved to an extra page            ____________
  4  a 2 GB video is kept separately and the tuple's page points to it ____________
```

---

## Q18. Slotted page array: structure and capacity. (1 pt) · slides 46, 48–49

(a) Mark all statements that match slide 46.

```
[ ]  The slide calls the slotted page array "Mostly Used".
[ ]  Slots contain offsets to tuples, measured from the page end.
[ ]  Deleting a tuple just empties its slot.
[ ]  The header keeps track of #tuples + the offset to the last updated slot.
[ ]  The slot array grows from the end of the page and the tuples grow from the header.
[ ]  A deletion moves every later tuple up to close the gap.
```

(b) Redo slide 48 with a new record. A **12 KB** unspanned slotted page, a **64 B** header and slot
references of **4 B** each.

```
  TYPE boardgame = RECORD
    ID        : CHAR(16);
    Publisher : CHAR(9);
    Players   : INT;
    Price     : INT;
  END

  tuple size                                ____________ B
  per-tuple cost                            ____________ B
  usable bytes                              ____________ B
  tuples per page                           ____________
  check:  64 + n·cost        = ________  ≤ 12000 ?
          64 + (n+1)·cost    = ________  > 12000 ?
  free bytes on a full page                 ____________ B
  pages for 50 000 boardgames               ____________
```

(c) Two wrong answers you might get: forgetting the slot references gives ______, and forgetting
the header gives ______.

---

## Q19. Log-structured page array. (0.5 pts) · slide 50

A page of a key-value store (the slide names rocksdb and leveldb) holds these entries, oldest first.
The relation has the attributes X and Y.

```
  #1  ID=1 X=3
  #2  ID=2 Y=7
  #3  ID=1 Y=5
  #4  ID=2 X=1
  #5  ID=1 X=8
  #6  ID=3 X=2
  #7  ID=2 Y=9
  #8  ID=1 Y=6
```

```
  (a) reconstruct, in the slide's notation:
      ID=1 → <ID=1, X:____ Y:____>    ID=2 → <ID=2, X:____ Y:____>    ID=3 → <ID=3, X:____ Y:____>
  (b) reading backwards from #8, how many entries are read before ID=2 is complete?   ____
  (c) entries left after compaction ("older values written are deleted")              ____
  (d) the slide calls this the best option for ________/________ workloads (e.g., ________)
```

---

## Q20. File organisation: heap files and sorted files. (0.5 pts) · slides 51–53

A relation is stored in **B = 5000** pages. Count page accesses as the slides' O(·) suggests.

```
  heap file, insert a tuple (pointer to last page + offset known)       ______ page(s)
  heap file, find a tuple by key, worst case                            ______ pages
  heap file, delete a tuple: find it, then ______ write (a deletion ______)
  sorted file, find a tuple by key with binary search, worst case       ______ pages
  slide 53: sorted files are also known as ____________ ____________
  slide 51: the two file types are ________ files and ________ files
```

---

## Q21. NSM vs DSM with the slide's author record. (1 pt) · slides 42, 54

Take the slide-43 `author` record (ID CHAR(10), name CHAR(22), age INT) and add `country CHAR(14)`.
There are **2 000 000** authors and pages are **8 KB**. Pages are plain fixed arrays without headers,
as on slide 43. In DSM, a page holds only the values of one column (positions are implicit).

```
  SELECT country, AVG(age) FROM author GROUP BY country;        -- slide 54's "AVG age per country"

  NSM:  tuple size ______ B · tuples per page ______ · pages read ______
  DSM:  age values per page ______ · age pages ______
        country values per page ______ · country pages ______
        pages read ______
  NSM / DSM ≈ ______ ×
```

(b) Now `SELECT * FROM author WHERE ID = 'A000417352'`, with the tuple's position already known.
Pages read: NSM ______, DSM ______.

(c) Which model does slide 54 call "optimal for OLTP workloads"? ______ Which does it say is used for
OLAP databases? ______. Slide 42 asks which file arrangement suits "OLAP aggregates":
( ) "file paged by relation arranged by row" ( ) "file paged by relation arranged by column"

---

## Q22. New media: NVM and glass. (1 pt) · slides 55–59

(a) On "Storage Revisited" (slide 55), where is the NonVolatile Memory box drawn?

```
( )  between CPU cache and DRAM, above the power-off line
( )  between DRAM and SSD, straddling the power-off line
( )  between SSD and HDD, below the power-off line
( )  next to magnetic tapes, as a new tertiary medium
```

(b) Slide 56 says NVM is "10x slower than RAM". With slide 6's DRAM latency, NVM ≈ ______ ns, which
is ______ × faster than the slide's SSD. Does that fit "orders of magnitude faster than SSDs"?
( ) yes ( ) no

(c) Slide 56: NVM can simplify ________ management, because "dirty pages are now ________", as
well as ________ ________ of databases.

(d) Slide 57 asks "What about old Magnetic Tapes? Can we do better?" Slide 58's one-word answer:
______. Slide 59 credits the project to Microsoft under the name Project ______.

(e) A 1 PB archive is moved to glass. How many plates? ______

(f) Match slide 59's headings to its claims.

```
  1  Density          p  "no power necessary"
  2  Longevity        q  "information survives in other planets" (quartz engravings
                         not lost due to excessive heat, cold)
  3  Sustainability   r  "7TB per small glass plate"
  4  Durability       s  "centuries (10k years) vs decades (magnetic)"

  1 ___  2 ___  3 ___  4 ___
```

(g) True or false, per slide 59:

```
  (i)   Glass writes are slow but its reads are fast.                          ( ) T ( ) F
  (ii)  Writes are high-throughput: voxels of bits in glass.                   ( ) T ( ) F
  (iii) Random reads are potentially faster than on magnetic tapes.            ( ) T ( ) F
```

---
---

## Answer sheet

```
  Q1  (a) ____ ____ ____ ____ ____ · arrows ____ ____  (b) 1__ 2__ 3__ 4__ 5__ 6__ 7__  (c) ____
  Q2  (a) 1-7 ____________ line after #__  (b) ____ ____ ____ ____  (c) ____ ____
  Q3  grid ____________ · "stored on ____ ____"
  Q4  (a) ________  (b) ____ ____ ____ ____% ( )  (c) ____ ____ ____
  Q5  (a) ____  (b) ____  (c) ____  (d) ( )  (e) ____
  Q6  A__ B__ C__ D__ · ____ ____
  Q7  (a) ____  (b) ____ / ____  (c) ____  (d) ________
  Q8  (a) 1__ 2__ 3__ 4__ "____"  (b) ____ / ____ ____ / ____ ____  (c) ________
  Q9  (a) ____ ____  (b) ____ ____  (c) ____ ____ ____ ____  (d) __ __ __ __  (e) __ __
  Q10 (a) ____ ____ ____ ____  (b) 1__ 2__ 3__ 4__ 5__
  Q11 (a) __  (b) 4 rows  (c) ________  (d) __ __ __ __ "____"  (e) __% __% "____"  (f) ( )
  Q12 (a) table  (b) __ ( )  (c) ____ ____ ____  (d) ( ) ____
  Q13 1 ____ ____  2 ____  3 ____  4 ____  5 ____  6 ____  7 ____
  Q14 (a) ____ ____ ____ ____  (b) ____  (c) __ __ __ __  (d) 1__ 2__ 3__ 4__ 5__ 6__
  Q15 (a) __ __→__  (b) table · final ____
  Q16 hits __ __ __ · victims ____ ____ ____ · frames ____ ____ ____ · statements ________
  Q17 (a) ____ ____ ____ ____ · why ____  (b) drawing · ____ ____  (c) 1__ 2__ 3__ 4__
  Q18 (a) ________  (b) ____ ____ ____ ____ ____ ____ ____ ____  (c) ____ ____
  Q19 (a) ____ ____ ____  (b) ____  (c) ____  (d) ____
  Q20 ____ ____ ____ ____ ____ ____
  Q21 (a) ____ ____ ____ · ____ ____ ____ ____ ____ · ____  (b) ____ ____  (c) ____ ____ ( )
  Q22 (a) ( )  (b) ____ ____ ( )  (c) ____  (d) ____ ____  (e) ____  (f) ____  (g) ____
```

---

## Slide coverage

| slides | slide topic | question(s) |
|---|---|---|
| 1–2 | title, course map | (skipped: title / agenda) |
| 3 | DBMS architecture stack | Q1 |
| 4 | database storage architecture (DBMS · OS · hardware, IO time) | Q1 |
| 5 | disk-oriented databases, storage manager vs buffer manager | Q1 |
| 6–8 | Storage 101 pyramid: price, latency, volatility line | Q2 |
| 9 | storage hierarchy: primary / secondary / tertiary goals | Q3 |
| 10 | HDD magnetic disk storage | Q4 |
| 11 | HDD organisation: sector, block, "page" | Q4 |
| 12 | HDD access drilldown: seek, rotation, transfer | Q4, Q5 |
| 13 | HDD Insights #1: random vs sequential | Q5 |
| 14 | HDD Insights #2: double buffering, prefetching | Q6 |
| 15 | HDD Insights #3: log disk (sequential appends), writes on flash/SSD | Q6 |
| 16 | HDD failures, MTBF / numdisks | Q7 |
| 17 | mirroring / shadowing | Q6 (distractor s), Q10 |
| 18 | RAID: peripheral bus, controller, logical HDD, bit/block striping | Q8, Q9 |
| 19 | RAID 0 and RAID 1 with "File: A B C D" | Q9, Q10 |
| 20 | RAID 0+1 | Q9, Q10 |
| 21 | RAID 5, distributed parity, RAID 2–4 deprecated | Q11 |
| 22 | buffer management (architecture diagram again) | Q1 |
| 23 | Buffer Management 101: frame array, DB buffer, persisting modified pages | Q12 |
| 24–27 | Fetch page 1, 3, 2 walk-through; "Can we write back pages 1,3?" | Q12 |
| 28–29 | OS virtual memory (mmap) vs DBMS buffer management | Q13 |
| 30 | page table: pin-count, dirty bit, the three labels | Q12 |
| 31 | list of buffer replacement policies | Q14 |
| 32 | LRU table | Q14, Q16 |
| 33–36 | Clock animation, "Fetch page 5!" | Q15 |
| 37 | sequential flooding | Q16 |
| 38 | FIFO table | Q14, Q16 |
| 39 | Toss Immediate table | Q14, Q16 |
| 40 | Expected Reuse table | Q14 |
| 41 | file organisation (architecture diagram again) | Q1 |
| 42 | file organisation: no physical assumptions, row vs column arrangement | Q21 |
| 43 | serialising tuples: author record, ⌊1000/36⌋ = 27 | Q17, Q21 |
| 44–45 | fixed page array, delete Tuple 3, its two problems | Q17 |
| 46 | slotted page array | Q18 |
| 47 | when pages are not enough: unspanned, spanned, overflow, BLOB/CLOB | Q17 |
| 48 | slotted array capacity, ⌊(8000−100)/33⌋ = 239 | Q18 |
| 49 | "From your quiz" Publisher example | Q18 |
| 50 | log-structured page array | Q19 |
| 51 | file organisation: page operations, heap and sorted files | Q20 |
| 52 | heap files | Q20 |
| 53 | sorted files (clustered indexes) | Q20 |
| 54 | other storage models: NSM vs DSM | Q21 |
| 55 | Storage Revisited with NVM | Q22 |
| 56 | NVM: a new mainstream | Q22 |
| 57–58 | "Can we do better?" → glass | Q22 |
| 59 | glass for data archiving (Project Silica) | Q22 |
| 60–61 | summary, readings | (skipped: "we covered" / readings) |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — The two architecture diagrams · slides 3–5, 22, 41

**Answer:**
(a) Applications → SQL → Relational Model → RDBMS → Actual Data: Memory, Files, Disks etc. The pink
arrows point at **RDBMS** and **Actual Data**.
(b) (1) Query Execution Engine · (2) Buffer Manager · (3) Disk Manager · (4) OS · (5) Volatile ·
(6) Non-Volatile /Storage · (7) IO.
(c) disk-oriented · non-volatile · volatile · **Storage** Manager · **Buffer** Manager.

```
  DBMS                 OS     Hardware Storage
  Query Exec Engine
        ▼
  Buffer Manager  ─────┼────► Volatile (RAM)
        ▼              │           ▲  IO Reads/Writes
  Disk Manager    ─────┼────► Non-Volatile /Storage (HDDs, tape)
```

Explanation: slide 3 shows that SQL and the relational model are where earlier lectures lived. This
lecture moves down to the RDBMS internals and the "Actual Data". On slide 4 the **Buffer Manager's**
arrow goes to the volatile box and the **Disk Manager's** arrow to the non-volatile box. The OS sits
as a bar in between, and the IO arrow runs between the two hardware boxes. The slide's key sentence is
"Query Execution Time ≈ IO Time", so "DBMS aims to minimise IO". The same picture comes back as the
section divider on slides 22 (buffer management) and 41 (file organisation). Slide 5 is worded
"Storage Manager", while slide 4 says "Disk Manager". Both name the module that "maintains/organises
files of a database". A common slip is swapping the two definitions in (c). The one about moving
data "between volatile and non-volatile memory" is the buffer manager.

### Q2 — The Storage 101 pyramid · slides 6–8

**Answer:**
(a) CPU Registers · CPU Cache · Main Memory (DRAM) ┄ line ┄ SSD · Hard Disk Drive · Network
Storage / Optical Disks · Magnetic Tapes. The line falls after #3.
(b) DRAM **200 s** (≈ 3.33 min) · SSD **300 000 s** (≈ 3.47 days) · HDD **20 000 000 s**
(≈ 231.5 days) · tape **2 000 000 000 s** (≈ 63.4 years).
(c) **1500 ×** · **≈ 66.7 ×**.

```
  scale factor = 1 s / 0.5 ns  ⇒  multiply every latency (in ns) by 2 and read it as seconds
  DRAM   100 ns × 2 = 200 s                     = 3.33 min
  SSD    150 000 × 2 = 300 000 s / 86 400       = 3.47 days
  HDD    10 000 000 × 2 = 2·10^7 s / 86 400     = 231.5 days
  tape   10^9 × 2 = 2·10^9 s / (86 400 · 365)   = 63.4 years

  SSD / DRAM = 150 000 / 100      = 1500
  HDD / SSD  = 10 000 000 / 150 000 = 66.7
```

Explanation: the slide's dotted line sits between DRAM and SSD. Above it is "Volatile, All data is
lost" and below it is "Non-Volatile, Data remains in media". Price per byte falls as you go down
(from a long row of "$" signs at the registers to a single "$" at the tapes) and latency grows. The jump across the volatility line (DRAM →
SSD, 1500×) is the biggest gap in the pyramid. That is why the whole lecture is about IO. Slide 6
labels the fourth non-volatile level "Network Storage / Optical Disks", while slides 7–8 just say
"Network Storage". It is the same level.

### Q3 — The storage hierarchy as worded on the slide · slide 9

**Answer:**

```
  Primary    active processing layer   Fast Random Access                   Registers, Cache, DRAM
  Secondary  persistence layer         High Throughput, Sequential Access   HDD, SSD
  Tertiary   archiving layer           Longevity                            Magnetic Tapes, Glass
  "ALL database data is stored on disk files"
```

Explanation: the slide's own words, line for line. Two of them differ from the textbooks. The slide
files secondary storage under "Non-Volatile **Magnetic** Storage (e.g., HDD, SSD etc.)" and tertiary
under "Robust **Magnetic** Storage (Magnetic Tapes, Glass etc.)". An SSD is really flash and glass is
optical/quartz, so neither is magnetic (E&N 16.1). On a slide-recall question, use the slide's grouping:
SSD belongs to the **secondary** layer and glass to the **tertiary** one. A typical swap is giving
secondary storage the "Fast Random Access" goal. On this slide, secondary storage is about
throughput and sequential access.

### Q4 — HDD anatomy and the access drilldown · slides 10–12

**Answer:**
(a) statements 1, 3, 4.
(b) **21 ms** · **0.25 ms** · **20.25 ms** · **≈ 93.8 %** · **yes**.
(c) **Seek · Rotate · Transfer**.

```
  32 KB block: 1 (controller) + 12 + 2 (seek + start/stop) + 5 (rotation) + 1 (transfer) = 21 ms
  8 KB block : transfer = 8000 / 32000 × 1 ms = 0.25 ms
               1 + 12 + 2 + 5 + 0.25 = 20.25 ms
  share      : (12 + 2 + 5) / 20.25 = 19 / 20.25 = 0.938  → 93.8 %
  slide range: "~15-35ms per block"  → 20.25 is inside
```

Explanation:
- ✅ Slide 10: "Magnetic grains form magnetic regions … Head Detects (Reads) magnetisation direction
  and changes it too".
- ✗ The sector is the **physical** access unit. The block is the **logical** one, "set by OS when
  formatting" (slide 11).
- ✅ "Physical Access Unit: Sector (1-8KB). Sector Borders (10%) are not magnetised." The textbooks
  quote 512 B sectors. On this course, use the slide's range.
- ✅ "Why Blocks: Blocks map to memory pages seamlessly (sector size can vary per hdd)."
- ✗ The slide's banner says the opposite: "We will be using the term 'page' **instead of** block". For
  this course, page ≈ block (slides 23–30 write "pages ~blocks").

In (b), the transfer is the only part that shrinks with a smaller block. Shrinking the block from 32 KB
to 8 KB saves just 0.75 ms of 21 ms, because the mechanical delays dominate.

### Q5 — HDD Insights #1: random vs sequential · slide 13

**Answer:** (a) **4050 ms** · (b) **70 ms** · (c) **≈ 57.9 ×** · (d) "still need to cross some
tracks/sectors" · (e) "sequential access".

```
  random     : 200 × 20.25                  = 4050 ms
  sequential : (1 + 12 + 2 + 5) + 200 × 0.25 = 20 + 50 = 70 ms
  speed-up   : 4050 / 70                    = 57.86
```

Explanation: slide 13 draws a tall random-access bar (Seek ≫ Rotate > Transfer) next to a short
sequential bar. The sequential bar still has thin seek and rotate parts, with the note "still need to
cross some tracks/sectors". So the 70 ms model is the ideal case, and a real sequential read is a bit
slower. Both cases transfer the same 50 ms of data. Sequential access wins because it pays the
positioning once instead of 200 times. The slide's conclusion, "DBMS Storage Manager generally aims
to arrange pages for maximum sequential access", is why slide 15's log disk and slide 50's
log-structured pages exist.

### Q6 — HDD Insights #2 and #3: the four pictures · slides 14–15

**Answer:** A–t · B–p · C–q · D–r. The unused description is s (mirroring, slide 17). The arrow words
are **sort** and **write**.

Explanation: in **double buffering**, two CPUs each work on a buffer, "page" and "next", while the disk
fills "next". Processing and IO overlap. **Prefetching** copies page 1, 2, 3 … into memory before the
CPU asks for them. The CPU only touches page 1. The **log disk** takes all writes as "sequential
appends". Its contents are then sorted and written to the pages of the separate "Read Disk", which
serves the reads. **Writes on Flash/SSD** send writes to the SSD, and the "disc controller sync"
copies them to an HDD that delivers pages. Description s ("write both, read the faster disk") is
slide 17's mirroring picture, not a slide 14–15 insight.

### Q7 — HDDs — Failures · slide 16

**Answer:** (a) **2000 h** · (b) **1200 h = 50 days** · (c) **1786** · (d) statements 1, 2, 3.

```
  (a) 200000 / 100 = 2000 h                      (the slide's own example)
  (b) 300000 / 250 = 1200 h;  1200 / 24 = 50 days
  (c) 300000 / n < 168  ⇔  n > 300000 / 168 = 1785.7  ⇒  n = 1786
      check: 300000 / 1785 = 168.07 h (not yet < 168) · 300000 / 1786 = 167.97 h ✓
```

Explanation: the slide's formula is **MTBF' = MTBF / numdisks**. More disks mean failures come
**more often**. The slide's sentence "MTBF increases by number of disks" is loosely worded. The formula
next to it and the example (200000 → 2000 h) show the time between failures **dropping**, and that is
what to use. Statement 4 multiplies instead of dividing. Slide 18 repeats the point: "Reliability?
(100HDDs = 1/100 reliability)".

### Q8 — The RAID figure · slide 18

**Answer:**
(a) (1) **Peripheral Bus** · (2) **RAID Controller** · (3) **Logical** · (4) **Internal Bus** ·
"Redundant Array of **Inexpensive** Disks".
(b) b5 → **Disk 1** · Disk 3 holds **b3 and b7** · Disk 1 holds **A2 and A5**.
(c) statements 1, 2, 3, 5.

```
  bit striping, 4 disks (bit i → disk i mod 4)     block striping, 3 disks (Ai → disk (i−1) mod 3)
    Disk 0: b0 b4                                   Disk 0: A1 A4
    Disk 1: b1 b5   ◄ b5                            Disk 1: A2 A5   ◄
    Disk 2: b2 b6                                   Disk 2: A3 A6
    Disk 3: b3 b7   ◄
```

Explanation: in the slide's figure (a), Disk 0 holds A0|A4 and Disk 3 holds A3|A7, so bit i lands on
disk i mod 4. Figure (b) puts Block A1 … A4 one per disk. Many physical disks hang on the
**peripheral bus**. The **RAID controller** joins them into **1 logical HDD**, which the CPU reaches
over the **internal bus**. The slide expands RAID as "Inexpensive" disks. Many textbooks and vendors
say "Independent", but for slide recall use the slide's word. The slide spells striping "Stripping",
and both mean the same thing. Statement 4 is inverted: the slide says 100 HDDs give **1/100** the
reliability.

### Q9 — "File: A B C D" for 8 blocks · slides 18–20

**Answer:**
(a) Disk 0: A C E G · Disk 1: B D F H
(b) Disk 0: A B C D E F G H · Disk 1: A B C D E F G H
(c) Disk 0: A C E G · Disk 1: B D F H · Disk 2: A C E G · Disk 3: B D F H
(d) **8 · 4 · 3 · 2** units · (e) **1 · 1** unit.

```
  RAID 0+1 (slide 20)
        RAID 0 (striping)
     ┌─────────┬─────────┐
     │ A C E G │ B D F H │ ─┐
     ├─────────┼─────────┤  │ RAID 1 (mirror)
     │ A C E G │ B D F H │ ─┘
     └─────────┴─────────┘
  sequential: 8 / 2 = 4 units (RAID 0, "x2") · ⌈8/3⌉ = 3 · 8 / 4 = 2 units (0+1, "faster than x2")
  one random block E: lives on ONE disk → still 1 unit
```

Explanation: slide 19 puts A C on one disk and B D on the other (RAID 0), and the full A B C D on both
(RAID 1). Slide 20 mirrors the RAID 0 pair. In the simple model, all four disks of RAID 0+1 can serve a
long scan, so it can beat ×2. That matches the slide's "Faster than x2 seq. reads". Block E sits on
one disk in any of these layouts, so a single random block gets no speed-up. This is the slide's "No
Gain for random block access".

### Q10 — What slides 17, 19, 20 claim · slides 17, 19–20

**Answer:**
(a) Write **Both** · "Read if other disk **Fails**" · **Faster** Disk · "Read **Always**".
(b) 1 RAID 0 · 2 RAID 0+1 · 3 RAID 1 and RAID 0+1 · 4 RAID 0 · 5 **none**.

Explanation: slide 19, RAID 0: "x2 Speed on sequential reads · No Reliability · No Gain for random
block access". RAID 1: "Faster Reads from disk with lowest seek/rot. IO · Reliable to x1 disk
failure · No Gain for random block access". Slide 20, RAID 0+1: "Faster than x2 seq. reads · As
Reliable as RAID 1 · Random Block Reads still not improved". Row 5 is the trap, and the deck repeats it
three times. Graded quiz 3 Q6 was decided on exactly this point. In the mirroring picture, every
write goes to both disks, reads come from the faster one, and the other disk is read only if the first
fails. So mirroring helps reads and reliability, never writes.

### Q11 — RAID 5 on the slide's four disks · slide 21

**Answer:**
(a) Disk **1** (Cp).
(b) A3 = A1 xor A2 xor Ap · Bp = B1 xor B2 xor B3 · C2 = C1 xor Cp xor C3 · D2 = Dp xor D1 xor D3.
(c) C2 = **10100110**.
(d) 1 · 1 · 1 · 1 — "Balanced Parity Load".
(e) **75 %** · **50 %** — "(no need to duplicate all data)".
(f) **T**.

```
  C2 = C1 xor C3 xor Cp
       11001010
   xor 01110001  = 10111011
   xor 00011101  = 10100110
  check: C1 xor C2 xor C3 = 11001010 xor 10100110 xor 01110001 = 00011101 = Cp ✓

  RAID 5, 4 disks: 3 of 4 blocks per stripe are data → 75 %
  RAID 0+1, 4 disks: every block stored twice      → 50 %
```

Explanation: the slide's figure puts the parity on Disk 3, 2, 1, 0 for stripes A, B, C, D. Disk 2 holds
A3, **Bp**, C2 and D2, so one lost block is a parity block, rebuilt from its three data blocks. The
others are rebuilt from the two surviving data blocks plus the parity. Rotating the parity means no
single disk takes every parity write ("Balanced Parity Load"). One disk's worth of parity is enough for
one failure ("Reliable", "no need to duplicate all data"). The slide opens with "RAID 2-4 have been
deprecated".

### Q12 — Buffer management walk-through · slides 23–27, 30

**Answer:**

```
  (a) page │ pin │ dirty │ label
      ─────┼─────┼───────┼──────────────────────────────
        4  │  2  │   0   │ cannot be evicted yet
        7  │  1  │   1   │ should be written but not yet
        9  │  0  │   0   │ can be evicted
```

(b) page **9**, **no** write (clean).
(c) candidates **2 and 7** · **1** disk write · pinned page **4**.
(d) **no**: page 7 is pinned (pin-count 1), and slide 30 says pinned pages "cannot be
evicted/written back to disk".

```
  step              4        7        9        2
  1 fetch 4       (1,0)
  2 fetch 7       (1,0)    (1,0)
  3 update 7      (1,0)    (1,1)
  4 fetch 9       (1,0)    (1,1)    (1,0)
  5 fetch 4       (2,0)    (1,1)    (1,0)
  6 release 9     (2,0)    (1,1)    (0,0)
  7 fetch 2       (2,0)    (1,1)    evict    (1,0)    ◄ 9 is the only unpinned page, clean
  8 update 2      (2,0)    (1,1)             (1,1)
  9 release 2     (2,0)    (1,1)             (0,1)
 10 release 7     (2,0)    (0,1)             (0,1)
 11 fetch 5       candidates 2, 7 — both dirty ⇒ one write-back, then read 5
```

Explanation: this is slide 30's page table with new page numbers. The slide's three labels go with
(pin 1, dirty 1) → "should be written but not yet", (pin 2, dirty 0) → "cannot be evicted yet" and
(pin 0, dirty 0) → "can be evicted". The pin-count says **whether** a page may leave. The dirty bit
says **what leaving costs** ("Dirty pages have to eventually swap to disk"). Slide 27 shows the
moment this matters: the buffer is full, and the next fetch "probably" has to evict. The slide's rule
is stricter than some textbooks, which allow a pinned dirty page to be flushed in the background. On
this course, a pinned page is neither evicted nor written back.

### Q13 — Operating Systems 101? · slides 28–29

**Answer:** 1 infinite, mmap · 2 swap · 3 agnostic · 4 prefetching · 5 replacement policy ·
6 in-memory · 7 manually. Unused: disk-oriented, LRU.

Explanation: these are slide 29's sentences word for word. The OS could page the database in and out
through virtual memory. But it does not know the query's access pattern. The DBMS knows what it will
read next (better prefetching) and who holds which page (better replacement). So disk-oriented systems
manage their buffer themselves, and virtual memory is "scarcely used for in-memory databases only".
"LRU" is wrong in 5: slide 32 calls LRU the OS-like, data-agnostic policy, the very thing the DBMS
improves on.

### Q14 — Read the policy off the victim · slides 31–32, 38–40

**Answer:**
(a) 24 → **LRU** · 21 → **FIFO** · 23 → **Toss Immediate and Expected Reuse** · Clock → **cannot tell**
(Table P has no reference bits).
(b) page **21** (dirty).
(c) LRU **22** · FIFO **22** · Toss Immediate **25** · Expected Reuse **22**, all pinned.
(d) 1 LRU · 2 FIFO · 3 FIFO · 4 Toss Immediate · 5 Expected Reuse · 6 Clock.

```
  unpinned candidates: 21, 23, 24       (22 pin 3, 25 pin 1 are out)

                 21     23     24
  accesstime     52     77     26    LRU  = min → 24     Toss = max → 23
  whenLoaded      8     30     21    FIFO = min → 21
  accessCount    40      6    950    ER   = min → 23
  dirty           1      0      0    only 21 needs a write-back
```

Explanation: slides 32, 38, 39 and 40 each show one column and an arrow at the victim. LRU takes the
smallest accesstime (slide 32 → page 3, 34). FIFO takes the smallest whenLoaded (slide 38 → page 3, 12).
Toss Immediate takes the **latest** page (slide 39 → page 2, 48). Expected Reuse takes the least
popular page (slide 40 → page 2, 3, with "Mind that Page 1 cannot be evicted since it is pinned").
Page 23 is both the latest and the least popular, so two policies agree on it. Pinned pages 22 and 25
hold the extreme values in every column. They are there to catch anyone who skips the pin filter,
which is part (c).

### Q15 — Continue the slide's Clock · slides 33–36

**Answer:** (a) page **4** is evicted. Page 1's bit goes from **1 to 0** and it stays.

```
  (b) ref │ hit/miss │ cleared │ evicted │ hand
      ────┼──────────┼─────────┼─────────┼──────
       6  │ miss     │ 5, 2    │    3    │  6
       1  │ hit      │  —      │    —    │  6     (page 1 bit 0 → 1)
       7  │ miss     │ 6, 1    │    5    │  7
       8  │ miss     │ 7       │    2    │  8

  final:  top 1(0)   right 7(0)   bottom 8(1)   left 6(0)

  trace for ref 6:  hand at 5 (1→0) → 2 (1→0) → 3 (bit 0) evict, load 6 (bit 1), hand stays on 6
  trace for ref 7:  hand at 6 (1→0) → 1 (1→0, set by the hit) → 5 (bit 0) evict, load 7
  trace for ref 8:  hand at 7 (1→0) → 8 replaces 2 (bit 0, cleared during ref 6)
```

Explanation: on slides 33–36 the hand starts at page 1 (bit 1). It clears page 1's bit, moves
clockwise to page 4 (bit 0, shown red on slide 35), and replaces 4 with 5 (bit 1). It then points at
page 5. That is the slide's convention: the new page sits under the hand with its bit set, so the next
miss first takes that bit away. The earlier practice quiz advanced the hand past the new page, so its
traces look different. Use the slides' version here. Clock is "an alternative to LRU with no
timestamp": one bit per frame gives each recently used page a second chance. Page 1 shows it. The hit
at ref 1 sets its bit, so it survives the sweep at ref 7, and page 5 goes instead.

### Q16 — Sequential flooding on an equijoin · slides 37, 39

**Answer:**

```
                    LRU                FIFO               Toss Immediate
  hits              0                  0                  1 (s1 at time 6)
  victims           s1, r1, s2, s3, s1 s1, r1, s2, s3, s1 s2, s3, s1, s2
  frames after 8    r2, s2, s3         r2, s2, s3         r1, r2, s3
```

Statements 1, 2, 4.

```
  Toss Immediate trace (3 frames)
  t1 r1  miss            [r1*]
  t2 s1  miss            [r1*, s1]
  t3 s2  miss            [r1*, s1, s2]
  t4 s3  miss  evict s2  [r1*, s1, s3]        unpinned: s1(2) s2(3) → latest = s2
     release r1
  t5 r2  miss  evict s3  [r1, s1, r2*]        unpinned: r1(1) s1(2) s3(4) → latest = s3
  t6 s1  HIT             [r1, s1, r2*]
  t7 s2  miss  evict s1  [r1, s2, r2*]        unpinned: r1(1) s1(6)
  t8 s3  miss  evict s2  [r1, s3, r2*]        unpinned: r1(1) s2(7)
  (* = pinned)

  LRU: s3 evicts s1, r2 evicts r1, then every inner page evicts the one needed next ⇒ 0 hits
```

Explanation: with only two free frames for a three-page inner relation, LRU always throws out exactly
the page the next scan needs first. This is slide 37's "sequential flooding" ("Some queries access
pages only once … That bloats buffer with unneeded pages"), and the slide names LRU and Clock as
susceptible. FIFO does no better here (0 hits), so statement 3 is false. Toss Immediate keeps s1 from
the first scan and gets one hit, because it bets that "the latest page will not be used again". The
slide calls it "simple but effective if the access pattern is known (e.g., equijoin on blocks)". It
evicts the **largest** accesstime (slide 39 picks page 2 at 48), so statement 5 is false.

### Q17 — Serialising tuples, fixed page array, spanning · slides 43–45, 47

**Answer:**
(a) **57 B** · **35** tuples · **5 B** unused · **58** pages. Rows must be read in a single page read,
so no partial tuple is allowed (floor).
(b) count : **4**, then Tuple 1 · (empty) · Tuple 3 · Tuple 4 · Tuple 5. Problems: "Deletions leave
empty space in pages" · "Tuple size can be variable".
(c) 1 unspanned · 2 spanned · 3 overflow page · 4 BLOB/CLOB.

```
  record = 13 + 40 + 4 = 57 B
  ⌊2000 / 57⌋ = ⌊35.09⌋ = 35        35 × 57 = 1995 → 2000 − 1995 = 5 B unused
  pages  = ⌈2000 / 35⌉ = ⌈57.14⌉ = 58

   ┌──────────────┐
   │ count : 4    │
   │ Tuple 1      │
   │              │  ◄ hole left by Tuple 2
   │ Tuple 3      │
   │ Tuple 4      │
   │ Tuple 5      │
   └──────────────┘
```

Explanation: slide 43 does ⌊1000/36⌋ = 27 for the 36 B author record in a 1 KB (= 1000 B) page. The
same floor gives 35 here. Slide 45 shows the fixed array after "Delete Tuple 3": the count drops, but
Tuple 4 stays where it was and the gap remains. That gap, plus variable-length tuples, is why slide 46
introduces slotted pages. Slide 47: **unspanned** "does not split overflow tuples" (the complete tuple
goes to a new page). **Spanned** splits the tuple with a pointer from the old part to the new.
**Overflow pages** hold "very large varchar etc.". **BLOB/CLOB** values "are kept separately and tuple
Page points to it".

### Q18 — Slotted page array · slides 46, 48–49

**Answer:**
(a) statements 1, 2, 3, 4.
(b) **33 B** · **37 B** · **11936 B** · **322** · 64 + 322·37 = **11978** ≤ 12000 ✓ · 64 + 323·37 =
**12015** > 12000 ✓ · **22 B** free · **156** pages.
(c) forgot slots **361** · forgot header **324**.

```
  tuple   = 16 + 9 + 4 + 4                  = 33 B
  cost    = 33 + 4 (slot ref)               = 37 B
  usable  = 12000 − 64                      = 11936 B
  n       = ⌊11936 / 37⌋ = ⌊322.59⌋          = 322
  free    = 12000 − 11978                   = 22 B  (< 37, so no 323rd tuple)
  pages   = ⌈50000 / 322⌉ = ⌈155.28⌉         = 156

  traps:  ⌊11936 / 33⌋ = 361 (no slots)     ⌊12000 / 37⌋ = 324 (no header)
```

Explanation: this is the slide-48 formula ⌊(page − header)/(tuple + slot)⌋. The slide's videogame
gives ⌊(8000 − 100)/((20 + 6 + 4) + 3)⌋ = 239. Slide 49 is the same calculation from the course quiz.
The course uses **decimal KB**, so 12 KB = 12000 B, not 12288. Slide 46's figure draws the header and
slots 1, 2, 3 growing right from the start of the page. Tuples 1, 2, 4 fill from the page end
leftwards, so statement 5 is reversed. Deletion only empties a slot. Nothing is moved, so statement 6
is false.

### Q19 — Log-structured page array · slide 50

**Answer:** (a) <ID=1, X:8 Y:6> · <ID=2, X:1 Y:9> · <ID=3, X:2 Y:—> (Y never written) ·
(b) **5** · (c) **5** · (d) append/write · logging.

```
  read backwards for ID=2:  #8 (ID=1) · #7 Y=9 ✓ · #6 (ID=3) · #5 (ID=1) · #4 X=1 ✓  → 5 entries
  latest value per (ID, attribute):
     (1,X)=8 #5 · (1,Y)=6 #8 · (2,X)=1 #4 · (2,Y)=9 #7 · (3,X)=2 #6   → 5 entries survive
```

Explanation: the page stores **operations/changes**, not tuples. A read has to "reconstruct" the tuple
backwards from the newest entry. Slide 50's own example gives <ID=1, X:3. Y:2>. Writes are pure
appends, which makes this the "best option for append/write workloads (e.g., logging)". It is "used
for embedded databases (rocksdb, leveldb)". "Older values written are deleted on compaction", so
X=3, Y=7 and Y=5 disappear.

### Q20 — Heap files and sorted files · slides 51–53

**Answer:** **1** page · **5000** pages · **one** write, a deletion **marker** · **13** pages ·
**clustered indexes** · **heap** and **sorted**.

```
  heap insert   O(1): pointer to last page + offset known → 1 page
  heap find     O(B): linear scan, worst case all 5000 pages
  heap delete   O(B) to find + 1 write (deletion marker)
  sorted find   O(log B): ⌈log2 5000⌉ = ⌈12.29⌉ = 13 pages
```

Explanation: slide 52 lists "Ultra Fast inserts … O(1)", "Slow Reads … linear scan O(B)" and "Slow
Deletes: involves finding page O(B) and a write (deletion marker)". It adds that heap files work well
"in combination with Indexes". Slide 53: sorted files are "also known as clustered indexes", with reads
and writes/deletes in O(log B), like a binary search. Slide 51 frames both as files of pages that
support create, write, get and delete page operations and hold metadata about pages.

### Q21 — NSM vs DSM · slides 42, 54

**Answer:**
(a) NSM: **50 B** · **160** per page · **12 500** pages. DSM: **2000** age values per page · **1000**
age pages · **571** country values per page · **3503** country pages · **4503** pages. NSM/DSM
≈ **2.78 ×**.
(b) NSM **1** page · DSM **4** pages (one per column).
(c) **NSM** (N-ary) · **DSM** (Decomposition Storage Model) · "file paged by relation arranged by
**column**".

```
  NSM: tuple = 10 + 22 + 4 + 14 = 50 B;  ⌊8000/50⌋ = 160;  ⌈2 000 000 / 160⌉ = 12 500 pages
  DSM: age     ⌊8000/4⌋  = 2000 per page → ⌈2 000 000 / 2000⌉ = 1000 pages
       country ⌊8000/14⌋ =  571 per page → ⌈2 000 000 / 571⌉  = 3503 pages
       total 1000 + 3503 = 4503 pages
  ratio 12 500 / 4503 = 2.78
```

Explanation: slide 54 says "We mainly covered the N-ary storage model (Pages of tuples)", which is
"optimal for OLTP workloads". OLAP queries "involve access to columns of attributes (e.g., AVG age per
country)", so OLAP databases use DSM, where "Pages contain values of a single column across tuples".
The aggregate touches only 18 of every 50 bytes, and DSM reads only those columns. For a point lookup
of a whole tuple, the order flips: NSM has the row on one page, while DSM must stitch it from four.
Slide 42 asks the same question in file terms: "Key to good performance: Minimum IO → Depends on
workload".

### Q22 — New media: NVM and glass · slides 55–59

**Answer:**
(a) between DRAM and SSD, **straddling the power-off line**.
(b) **1000 ns** · **150 ×** · **yes** (about two orders of magnitude).
(c) **buffer** management · "dirty pages are now **persisted**" · **fault tolerance**.
(d) **Glass** · Project **Silica**.
(e) **143** plates.
(f) 1 r · 2 s · 3 p · 4 q.
(g) (i) **F** · (ii) **T** · (iii) **T**.

```
  NVM ≈ 10 × 100 ns = 1000 ns;   150 000 / 1000 = 150 ×  (10^2.18)
  1 PB = 1000 TB;  1000 / 7 = 142.86  →  ⌈142.86⌉ = 143 plates
```

Explanation: slide 55 places the NVM box in the gap between DRAM and SSD, drawn across the dotted
volatility line. Slide 56 explains why: it "can be used for persistence as well as fast random access".
Since a dirty page in NVM is already persistent, the buffer manager's write-back problem and the
database's fault tolerance get simpler. Slides 57–58 ask whether tapes can be beaten and answer
"GLASS". Slide 59 (Project Silica, "copyright Microsoft 2023") lists 7 TB per small plate, "centuries
(10k years) vs decades (magnetic)", "no power necessary", and data that "survives in other planets".
Glass is the reverse of a fast-read medium. It has "high-throughput writes (voxels of bits in glass)"
but "slower reads: laser scanning, image analysis, decoding", "but random reads potentially faster
than magnetic tapes". It fits the tertiary layer and its goal of "Longevity" (slide 9).

</details>

---

## What this lecture wants you to remember

```
  1. Query execution time ≈ IO time. The buffer manager talks to VOLATILE memory,
     the disk manager to NON-VOLATILE storage; the power-off line runs DRAM | SSD.
  2. Primary = fast random access · secondary = high throughput, sequential access ·
     tertiary = longevity. ALL database data lives in disk files.
  3. Sector = physical unit, block = logical unit set at format time; the course
     says "page" for block. Sizes are decimal: 8 KB = 8000 B.
  4. HDD access = seek + rotation + transfer (~15–35 ms); seek and rotation dominate,
     so arrange pages for maximum sequential access (log disk = sequential appends).
  5. MTBF' = MTBF / numdisks — 100 disks ⇒ 1/100 reliability.
  6. RAID 0: x2 seq, no reliability · RAID 1: faster reads, survives 1 failure ·
     RAID 0+1: >x2 seq, as reliable as RAID 1 · NONE helps a random block access.
  7. RAID 5: block striping + rotating parity (xor); survives 1 failure, balanced
     parity load, no full duplication. RAID 2–4 are deprecated.
  8. Pin-count > 0 ⇒ cannot be evicted OR written back. Dirty ⇒ must eventually be
     written. Cross out pinned pages before applying any policy.
  9. LRU = min accesstime · FIFO = min whenLoaded · Toss Immediate = MAX accesstime ·
     Expected Reuse = min accessCount · Clock = reference bits, hand stays on new page.
 10. Sequential flooding hurts LRU and Clock; Toss Immediate fits known scan patterns.
 11. Slotted page: n = ⌊(page − header) / (tuple + slot)⌋; deletions just empty slots.
 12. NSM (rows) for OLTP, DSM (columns) for OLAP; NVM sits between DRAM and SSD;
     glass = 7 TB/plate, 10k years, no power, fast writes, slow reads.
```
