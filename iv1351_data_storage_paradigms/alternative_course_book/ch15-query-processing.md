# Chapter 15 — Query Processing

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Six: Query Processing and Optimization · pp. 689–740
> **IV1351 relevance:** **Core.** Lecture 8 (Query Optimisation) and Quiz 5: cost measures, selection algorithms A1–A10, external sort-merge, join algorithms and their costs, pipelining.
> **Main course book:** Elmasri & Navathe [Ch 18](../course_book/ch18-query-processing-strategies.md) (query processing strategies).

## At a glance

- Query processing is translation of a high-level query into physical-level expressions, query-optimizing transformations, and actual evaluation. The three basic steps are **parsing and translation**, **optimization** and **evaluation** (Figure 15.1, p. 689).
- A relational-algebra operation annotated with how to evaluate it is an **evaluation primitive**; a sequence of primitives is a **query-evaluation plan**. Choosing the cheapest plan is **query optimization** (Chapter 16) (p. 691).
- **Cost model.** An operation that transfers b blocks and performs S random I/O accesses costs **b ∗ t_T + S ∗ t_S** seconds. For a 2018 high-end magnetic disk, t_S = 4 ms and t_T = 0.1 ms per 4-KB block. CPU cost and the cost of writing the final result are left out (pp. 692–693).
- **Selection** is done by file scan (A1) or index scans (A2–A6), with cost formulas in Figure 15.3. Complex selections use one index (A7), a composite index (A8), intersection (A9) or union (A10) of record identifiers. PostgreSQL's **bitmap index scan** hedges between secondary-index scan and linear scan (pp. 695–700).
- **External sort-merge** creates ⌈b_r/M⌉ sorted runs and merges them in ⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉ passes, costing b_r(2⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉ + 1) block transfers (pp. 701–704).
- **Joins**: nested-loop, block nested-loop, indexed nested-loop, merge join (and hybrid merge join), hash join (with recursive partitioning, overflow handling and hybrid hash join), complex joins and spatial joins. The running example is student ⋈ takes with n_student = 5000, b_student = 100, n_takes = 10,000, b_takes = 400 (pp. 704–719).
- Duplicate elimination, projection, set operations, outer join and aggregation are all done by **sorting or hashing**; the two are dual (pp. 719–723, 735).
- Expressions are evaluated by **materialization** or **pipelining** (demand-driven iterators with open/next/close, or producer-driven). Sorting and hash join contain blocking steps; the **double-pipelined join** is pipelined on both inputs. Section 15.8 covers cache-conscious algorithms, query compilation and column stores (pp. 724–734).

## Section by section

### Chapter introduction

- Query processing covers translating queries in high-level languages into expressions usable at the physical level of the file system, query-optimizing transformations, and actual evaluation of queries (p. 689).

### 15.1 Overview

- Basic steps (Figure 15.1): (1) parsing and translation, (2) optimization, (3) evaluation (p. 689).
- SQL suits humans but not the system's internal representation. A more useful internal form is based on the **extended relational algebra** (p. 689).
- The parser checks syntax, verifies that relation names exist, and so on. It builds a **parse tree** and translates it into a relational-algebra expression. A view reference is replaced by the expression defining the view. Footnote 1: for **materialized views** the stored relation can be used instead; recursive views use a fixed-point procedure (p. 689).
- A query has many evaluation methods. `select salary from instructor where salary < 75000;` translates to either `σ_{salary<75000}(Π_salary(instructor))` or `Π_salary(σ_{salary<75000}(instructor))`, and each operation has several algorithms (scan every tuple, or use a B+-tree index on salary) (p. 690).
- Annotations state the algorithm or the index to use. An annotated operation is an **evaluation primitive**; a sequence of primitives that evaluates a query is a **query-execution plan** or **query-evaluation plan** (Figure 15.2 uses "index 1" for the selection). The **query-execution engine** executes the plan and returns the answer (p. 691).
- Users are not expected to write queries in the most efficient form; the system constructs a plan that minimizes cost. This is **query optimization** (Chapter 16) (p. 691).
- The steps are representative, not universal: several databases use an **annotated parse tree** instead of relational algebra (p. 691).
- The optimizer needs a rough cost estimate for each operation; the exact cost depends on parameters such as the memory actually available (p. 691).
- Several operations can be grouped into a **pipeline**, where each starts working on its input tuples while they are being generated (Section 15.7) (p. 691).

### 15.2 Measures of Query Cost

- Plans are compared by estimated cost: estimate each operation and combine them (p. 692).
- Resources: disk accesses, CPU time, and in parallel/distributed systems communication cost (p. 692).
- For large databases on magnetic disk, **I/O cost usually dominates**, so early models counted I/O only. With data on SSDs or in main memory, I/O no longer dominates and CPU should be counted. The book leaves CPU out to simplify, noting it can be approximated. PostgreSQL (as of 2018) has (i) a CPU cost per tuple, (ii) a CPU cost per index entry, (iii) a CPU cost per operator or function, each multiplied by the respective count; defaults are configurable (p. 692).
- **The model**: count block transfers and random I/O accesses (each needs a seek on magnetic storage). With average block transfer time t_T and average block-access time t_S (seek plus rotational latency), an operation that transfers b blocks and performs S random I/Os takes **b ∗ t_T + S ∗ t_S** seconds (p. 692).
- **Magnetic disk (2018, high end):** t_S = 4 ms, t_T = 0.1 ms, for 4-KB blocks at 40 MB/s (pp. 692–693).
- **Footnote 2:** t_T = block size ÷ transfer rate; t_S = (1/N) − t_T, where N is the number of random I/O operations per second (p. 693).
- **SSD:** t_S is the latency from request to first byte. Mid-range SATA SSD (2018): t_S ≈ 90 µs, t_T ≈ 10 µs per 4-KB block, about 10,000 random 4-KB reads/s and 400 MB/s sequential. PCIe 3.0x4: t_S 20–60 µs, about 2 GB/s (t_T ≈ 2 µs), about 50,000 to 15,000 random 4-KB reads/s depending on model (p. 693).
- **Footnote 3:** these are QD-1 (sequential request) figures. With 32–64 parallel requests (QD-32/QD-64) a SATA SSD does nearly 100,000 random 4-KB reads/s and PCIe over 350,000. Parallel requests are not modelled (p. 693).
- **Main memory:** reads happen per cache line, but for a 4-KB block t_T < 1 µs and t_S < 100 ns (p. 693).
- Systems should measure t_S and t_T at installation, or let users configure them (p. 693).
- Reads vs writes: on magnetic disks writes cost about **twice** as much as reads (sectors are read back to verify). On PCIe flash, write throughput may be about 50% lower, but SATA masks it. Erase costs are ignored (p. 693).
- **The estimates exclude the cost of writing the final result** of an operation to disk; it is added separately where needed (p. 693).
- Costs depend on the buffer size. Worst case: about one block per relation; best case: everything fits. The book uses **M**, the memory available to an operator, as a parameter. PostgreSQL's *effective cache size* defaults to 4 GB per query, split among concurrent operators (p. 694).
- Blocks may already be buffered; the model ignores this, so real cost may be lower. PostgreSQL's "hack": a random page read is costed at **1/10th** of its real cost, modelling 90% cache residence. Most systems assume all **internal B+-tree nodes are in memory**, so a traversal costs one random I/O for the leaf (p. 694).
- **Response time** (wall-clock) is hard to estimate because (1) it depends on buffer contents when the query starts and (2) with multiple disks it depends on how accesses are distributed. A plan with more reads spread over disks can finish faster, yet load the system more under concurrency. So optimizers usually minimize **total resource consumption**; the book's model is such a resource-consumption model (pp. 694–695).

### 15.3 Selection Operation

- The **file scan** is the lowest-level operator: search algorithms that locate and retrieve records satisfying a condition (p. 695).

**15.3.1 Selections Using File Scans and Indices**

- **A1 (linear search):** scan every block and test every record. One initial seek; extra seeks for non-contiguous files are ignored. Works on any file, any ordering, any index availability, any condition (p. 695).
- Figure 15.3 gives costs; h_i is the B+-tree height, with a random I/O per node on the root-to-leaf path. Real optimizers keep internal nodes in memory (usually under 1% of nodes are nonleaf), so the formulas can set **h_i = 1** (p. 695).
- Indices are **access paths**. A **clustering index** (also **primary index**) lets records be read in an order matching the physical file order; any other index is a **secondary** or **nonclustering index** (p. 695).
- Searches using an index are **index scans** (p. 696).
- **A2 (clustering index, equality on key):** retrieves a single record (p. 697).
- **A3 (clustering index, equality on non-key):** multiple records, but stored consecutively because the file is sorted on the search key (p. 697).
- **A4 (secondary index, equality):** one record if on a key (cost as A2); if non-key, each record may be in a different block, worst case **(h_i + n) ∗ (t_S + t_T)**, possibly worse than linear search. A large buffer lowers the expected cost (p. 697).
- With a **B+-tree file organization**, A2 can save one access since records sit in the leaves. Secondary indices on such files store the B+-tree file's search-key values instead of record pointers (records move on splits/merges, footnote 4), so a lookup searches the secondary index and then the file organization; the formulas must be adjusted (p. 697).

**15.3.2 Selections Involving Comparisons**

- For σ_{A≤v}(r) (p. 698):
- **A5 (clustering index, comparison):** for A ≥ v, look up v and scan to the end of the file (A > v: start at the first tuple with A > v). Cost as A3. For A < v or A ≤ v no index lookup is needed: scan from the start up to (not including) the first tuple with A = v (resp. A > v) (p. 698).
- **A6 (secondary index, comparison):** scan the lowest-level index blocks from the smallest value up to v (<, ≤) or from v to the maximum (>, ≥), then fetch each record by pointer, possibly one I/O (seek + transfer) per record. Use only if very few records are selected (p. 698).
- If the number of matching tuples is not known accurately at compile time, either choice (secondary index or linear scan) may perform badly (p. 698).
- **Bitmap index scan** (PostgreSQL, footnote 5: not a scan using a bitmap index): create a bitmap with one bit per block of the relation, all 0. For each matching index entry set the bit of its block to 1. Then scan the relation linearly, fetching only blocks whose bit is 1, and scan within each fetched block for matches (pp. 698–699).
- In the worst case it is only slightly more expensive than linear scan, and only slightly more expensive than a secondary-index scan; in the best case it is much cheaper than both. So performance is never much worse than the best plan for that instance. A variant sorts the collected index entries instead; the bitmap can be cheaper than sorting (p. 699).

**15.3.3 Implementation of Complex Selections**

- **Conjunction** σ_{θ1 ∧ θ2 ∧ ⋯ ∧ θn}(r); **disjunction** σ_{θ1 ∨ θ2 ∨ ⋯ ∨ θn}(r), satisfied by the union of records satisfying each θi; **negation** σ_{¬θ}(r), the tuples for which θ is false, which without nulls is r minus σ_θ(r) (p. 699).
- **A7 (conjunctive selection using one index):** pick a θi with an access path, retrieve with one of A2–A6, test the remaining conditions in the buffer. Choose the θi and algorithm (A1–A6) with least cost for σ_θi(r); A7 costs what the chosen algorithm costs (pp. 699–700).
- **A8 (conjunctive selection using composite index):** equality on two or more attributes covered by a composite index; the index type decides whether A2, A3 or A4 is used (p. 700).
- **A9 (conjunctive selection by intersection of identifiers):** needs indices with record pointers on the fields involved. Scan each index for pointers, intersect them, fetch the records, and test any conditions without an index. Cost = sum of the individual index scans + cost of retrieving the records in the intersection. Sorting the pointer list first means (1) all records in one block are fetched with one I/O and (2) blocks are read in sorted order, minimizing disk-arm movement (p. 700).
- **A10 (disjunctive selection by union of identifiers):** if every condition has an access path, union the pointers and fetch. If even one condition lacks an access path, a linear scan is needed anyway, so the most efficient method is a linear scan testing the whole disjunction (p. 700).
- Selections with negation are left as Practice Exercise 15.6; the chapter gives no algorithm (p. 700).

### 15.4 Sorting

- Sorting matters because SQL can request sorted output and because joins and other operations are efficient on sorted inputs (p. 701).
- Sorting through an index orders the relation only **logically**; reading in that order can cost a seek plus transfer per record. Hence physical sorting is preferred. Relations that fit in memory can use quick-sort; the section treats the larger case (p. 701).

**15.4.1 External Sort-Merge Algorithm**

- Sorting relations that do not fit in memory is **external sorting**; the most common technique is **external sort–merge**. M is the number of main-memory buffer blocks available for sorting (p. 701).
- Stage 1 creates sorted **runs** of M blocks each. Stage 2 merges them; if N < M runs, one block per run plus one output block suffices, giving an **N-way merge** (pp. 701–702).
- If there are M or more runs, merging takes **multiple passes**. Each merge takes M − 1 runs (one buffer is for output) and each pass reduces the run count by a factor of M − 1, until fewer than M runs remain and a final pass produces the output (p. 702).
- Figure 15.4: one tuple per block (f_r = 1), memory of three blocks, two input and one output block during merging (p. 702).

**15.4.2 Cost Analysis of External Sort-Merge**

- Run creation reads and writes every block: 2b_r transfers. Initial runs: ⌈b_r/M⌉ (p. 702).
- To cut seeks, b_b blocks are read or written at a time per run, so ⌊M/b_b⌋ − 1 runs merge per pass and the number of merge passes is **⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉** (p. 702).
- Each pass reads and writes every block, except (1) the final pass does not write its result, and (2) runs not touched in a pass (ignored) (pp. 702–703).
- Block transfers: **b_r(2⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉ + 1)**. Figure 15.4 with b_b = 1: 12 ∗ (4 + 1) = 60 (p. 703).
- Seeks: run generation seeks for reading and writing each run; each merge pass needs about ⌈b_r/b_b⌉ seeks for reading and, since the output may be on the same disk, as many for writing, i.e. 2⌈b_r/b_b⌉ per pass except the final one (footnote 6 ignores one extra seek per run). Total: **2⌈b_r/M⌉ + ⌈b_r/b_b⌉(2⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉ − 1)**. Figure 15.4: 8 + 12 ∗ (2 ∗ 2 − 1) = 44 (pp. 703–704).

### 15.5 Join Operation

- An **equi-join** has the form r ⋈_{r.A=s.B} s, where A and B are attributes or sets of attributes (p. 704).
- Running example student ⋈ takes: n_student = 5000, b_student = 100, n_takes = 10,000, b_takes = 400 (p. 704).

**15.5.1 Nested-Loop Join**

- Computes the theta join r ⋈_θ s with two nested for loops (Figure 15.5); r is the **outer relation**, s the **inner relation**; t_r · t_s is the concatenation of the two tuples. Needs no index and works for any join condition. For a natural join, delete repeated attributes from t_r · t_s (p. 704).
- Examines n_r ∗ n_s pairs. Worst case (one block per relation in the buffer): **n_r ∗ b_s + b_r** block transfers and **n_r + b_r** seeks. Best case (both fit): **b_r + b_s** transfers and 2 seeks. If the smaller relation fits in memory, make it the inner relation for the same best-case cost (p. 705).
- Example, student outer: 5000 ∗ 10,000 = 50 ∗ 10⁶ pairs; worst case 5000 ∗ 400 + 100 = 2,000,100 transfers plus 5000 + 100 = 5100 seeks; best case 100 + 400 = 500 transfers plus 2 seeks. With takes outer: 10,000 ∗ 100 + 400 = 1,000,400 transfers plus 10,400 seeks, cheaper overall with t_S = 4 ms and t_T = 0.1 ms despite more seeks (p. 705).

**15.5.2 Block Nested-Loop Join**

- Pairs every block of the inner relation with every block of the outer relation (Figure 15.6) (p. 706).
- Worst case: **b_r ∗ b_s + b_r** transfers and **2 ∗ b_r** seeks. Use the smaller relation as the outer if neither fits. Best case (inner fits): b_r + b_s transfers and 2 seeks, choosing the smaller relation as inner (p. 706).
- Example: 100 ∗ 400 + 100 = 40,100 transfers plus 2 ∗ 100 = 200 seeks, versus 2,000,100 and 5100 for basic nested-loop. Best case still 500 transfers and 2 seeks (p. 706).
- Improvements (p. 707):
  - If the join attributes are a key of the inner relation, stop the inner loop at the first match.
  - Read **M − 2** blocks of the outer relation at a time (leaving room for the inner buffer and output). Inner scans drop from b_r to ⌈b_r/(M − 2)⌉; cost **⌈b_r/(M − 2)⌉ ∗ b_s + b_r** transfers and **2⌈b_r/(M − 2)⌉** seeks.
  - Scan the inner loop alternately forward and backward so buffered blocks are reused.
  - Use an index on the inner join attribute (Section 15.5.3).

**15.5.3 Indexed Nested-Loop Join**

- For each outer tuple t_r, use an index on s to find matching tuples; works with existing or temporary indices. The lookup is a selection on s, e.g. ID = "00128" in takes (p. 707).
- Cost: **b_r(t_T + t_S) + n_r ∗ c**, where c is the cost of one selection on s using the join condition (estimated with Section 15.3). If both relations have indices, use the one with fewer tuples as outer (pp. 707–708).
- Example: student outer, takes has a clustering B+-tree on ID with 20 entries per node on average; 10,000 tuples give height 4, plus one access for the data. Cost 100 + 5000 ∗ 5 = **25,100 disk accesses**, each a seek and a transfer. Fewer transfers than block nested-loop (40,100 + 200 seeks), but more seeks, so the total cost is higher. With a selective selection on student, indexed nested-loop could be much faster (p. 708).

**15.5.4 Merge Join**

- The **merge-join** (**sort-merge-join**) algorithm computes natural joins and equi-joins on relations sorted on R ∩ S, much like the merge stage of merge sort (p. 708).
- **15.5.4.1 Merge-Join Algorithm.** One pointer per relation (Figure 15.7). A group of s tuples with the same join value is read into S_s, which must fit in memory; matching r tuples are processed as they are read. Oversized S_s can be handled with a block nested-loop join against the matching r tuples. Unsorted inputs are sorted first; extension to equi-joins is easy (pp. 708–710).
- **15.5.4.2 Cost Analysis.** One pass over each sorted file: **b_r + b_s** transfers; with b_b buffer blocks per relation, **⌈b_r/b_b⌉ + ⌈b_s/b_b⌉** seeks. With t_T = 0.1 ms and t_S = 4 ms, a 400-block (1.6 MB) buffer makes seek time 4 ms per 40 ms of transfer, i.e. 10% (p. 710).
- Example, already sorted on ID: 400 + 100 = 500 transfers; with b_b = 1 also 500 seeks (p. 710). Unsorted cases with M = 3 and M = 25 are worked out under Highlights (pp. 711–712).
- **15.5.4.3 Hybrid Merge Join.** With secondary indices on both join attributes, one can merge through the indices, but records are scattered, so each tuple may cost a block access. The **hybrid merge-join** merges a sorted relation with the leaf entries of a secondary B+-tree index on the unsorted one; the result (tuples + addresses) is sorted on address so the unsorted relation's tuples are fetched in physical order (p. 712).

**15.5.5 Hash Join**

- For natural joins and equi-joins. A hash function h maps JoinAttrs to {0, 1, …, n_h}; r is partitioned into r_0 … r_{n_h} and s into s_0 … s_{n_h} by i = h(t[JoinAttrs]). h should be random and uniform (Figure 15.9) (p. 712).
- **15.5.5.1 Basics.** Matching tuples hash to the same i, so r_i is compared only with s_i. Tuples with equal hash values must still be tested (different IDs may collide). After partitioning, each pair is joined by building an in-memory hash index on s_i (with a hash function different from h) and probing it with r_i tuples. s is the **build input**, r the **probe input**. Build and probe take a single pass (pp. 712–713).
- n_h must make each s_i plus its hash index fit in memory; probe partitions need not fit. Use the smaller relation as build input. n_h ≥ ⌈b_s/M⌉, somewhat more for the index space (p. 714).
- **15.5.5.2 Recursive Partitioning.** If n_h ≥ the number of memory blocks, partition in repeated passes, each pass splitting into at most as many partitions as there are output buffers and using a different hash function, until each build partition fits. Not needed if M > n_h + 1, i.e. M > (b_s/M) + 1, approximately **M > √b_s** (√ lost in the extraction, reconstructed). 12 MB of 4-KB blocks = 3K (3072) blocks, enough for relations up to 3K ∗ 3K blocks = 36 GB; a 1-GB relation needs just over √(256K) blocks, i.e. 2 MB (pp. 714–715).
- **15.5.5.3 Handling of Overflows.** **Hash-table overflow** in partition i: the hash index on s_i exceeds memory, caused by many equal join values or a poor hash function; partitioning is then **skewed**. A **fudge factor** of about 20% more partitions handles small skew. **Overflow resolution** (during build) repartitions an oversized s_i, and r_i, with a new hash function. **Overflow avoidance** partitions s into many small partitions and combines them so each fits; r is partitioned the same way. If many tuples share one join value, both may fail; use e.g. block nested-loop join on those partitions (p. 715).
- **15.5.5.4 Cost of Hash Join** (no overflow). Without recursion: **3(b_r + b_s) + 4n_h** transfers and **2(⌈b_r/b_b⌉ + ⌈b_s/b_b⌉) + 2n_h** seeks. With recursion: **2(b_r + b_s)⌈log_{⌊M/b_b⌋−1}(b_s/M)⌉ + b_r + b_s** transfers and **2(⌈b_r/b_b⌉ + ⌈b_s/b_b⌉)⌈log_{⌊M/b_b⌋−1}(b_s/M)⌉** seeks. Example takes ⋈ student with M = 20: 1500 transfers and 336 seeks (details under Highlights). If the whole build input fits, n_h = 0 and cost is b_r + b_s transfers and 2 seeks (pp. 715–717).
- Indexed nested-loop can be much cheaper than hash join when the outer relation is small and few tuples match; with a secondary index and a large outer relation it can be much worse. When the outer size is only known at run time (e.g. after a selection), some systems choose between the two dynamically (p. 717).
- **15.5.5.5 Hybrid Hash Join.** Useful when memory is large but the build relation does not fit. Partitioning needs (n_h + 1) ∗ b_b blocks; the rest, M − (n_h + 1) ∗ b_b, holds s_0 with its hash index. While partitioning r, r_0 tuples probe s_0 immediately and are discarded, saving a write and a read of every block of r_0 and s_0. With n_h ≈ b_s/M, it is most useful if M >> (b_s/M) ∗ b_b, i.e. **M >> √(b_s ∗ b_b)**. Example: 4-KB blocks, 5-GB build relation, b_b = 20: useful when memory is well above 20 MB. With 1 GB for the join, s_0 is nearly 1 GB and hybrid hash join is nearly 20% cheaper than hash join (pp. 717–718).

**15.5.6 Complex Joins**

- Nested-loop and block nested-loop handle any condition; the others need simple conditions (natural join, equi-join) (p. 718).
- Conjunction r ⋈_{θ1 ∧ θ2 ∧ ⋯ ∧ θn} s: compute one simpler join r ⋈_θi s and test θ1 ∧ ⋯ ∧ θ_{i−1} ∧ θ_{i+1} ∧ ⋯ ∧ θn as its tuples are generated (p. 718).
- Disjunction r ⋈_{θ1 ∨ θ2 ∨ ⋯ ∨ θn} s = (r ⋈_θ1 s) ∪ (r ⋈_θ2 s) ∪ ⋯ ∪ (r ⋈_θn s) (p. 718).

**15.5.7 Joins over Spatial Data**

- Spatial predicates (contains, overlaps, distance, nearest neighbour) have no simple sort order and cannot be hashed, so merge join and hash join do not apply. Nested loops always work but are slow on large data. Indexed nested-loop works with spatial indices (R-trees, k-d trees, k-d-B trees, quadtrees). Most major systems support spatial indexing (p. 719).

### 15.6 Other Operations

**15.6.1 Duplicate Elimination**

- **By sorting:** duplicates become adjacent. With external sort–merge, duplicates are removed during run creation and merging, reducing transfers. Worst case equals the sort cost (p. 719).
- **By hashing:** partition on a hash of the whole tuple, then build an in-memory hash index per partition, inserting a tuple only if absent. Cost equals partitioning and reading the build relation in a hash join (pp. 719–720).
- Because it is expensive, SQL removes duplicates only on explicit request (p. 720).

**15.6.2 Projection**

- Project each tuple, then remove duplicates. If the projection list includes a key, no duplicates exist. Generalized projection is done the same way (p. 720).

**15.6.3 Set Operations**

- **Sort-based:** sort both relations, one concurrent scan each. r ∪ s keeps one copy of tuples found in both; r ∩ s keeps tuples in both; r − s keeps r tuples absent in s. Cost **b_r + b_s** transfers if sorted in the same order, and in the worst case (one buffer block each) **b_r + b_s** seeks; add sorting if unsorted. Any common sort order works (p. 720).
- **Hash-based:** partition both with the same hash function, then per partition i (pp. 720–722):
  - r ∪ s: build an in-memory hash index on r_i; add s_i tuples only if absent; output the index.
  - r ∩ s: build on r_i; for each s_i tuple, probe and output it only if present.
  - r − s: build on r_i; for each s_i tuple, probe and delete it if present; output what remains.
- **Note 15.1 Answering Keyword Queries** (p. 721): an **inverted index** maps keyword K_i to a sorted list S_i of document identifiers (e.g. "Silberschatz" → d1; d9; d21), compressed and often reached through a B+-tree. A query K_1, …, K_n computes S_1 ∩ S_2 ∩ ⋯ ∩ S_n by merging the sorted lists; the merge can output documents with at least k of the n keywords. Lists can store inverse document frequency, PageRank, term frequency and positions for TF–IDF, proximity and PageRank scoring; search engines optimize for finding the top few answers.

**15.6.4 Outer Join**

- takes ⟕ student adds, for each takes tuple with no matching student, a tuple padded with nulls for the student attributes (p. 722).
- **Strategy 1:** compute r ⋈_θ s as q1, then r − Π_R(q1) gives the non-participating r tuples; pad them with nulls and add to q1. r ⟖_θ s = s ⟕_θ r. r ⟗_θ s: compute the join and add the extra tuples of both sides (p. 722).
- **Strategy 2:** modify the join algorithms. Nested-loop extends easily to left outer join (pad unmatched outer tuples) but not to full outer join. Merge join extends to full, left and right outer join by padding nonmatching tuples from both or one side; sortedness makes mismatches easy to detect. Cost equals the join's, except for the larger result (not counted). Hash-join extension is Exercise 15.21 (pp. 722–723).

**15.6.5 Aggregation**

```sql
select dept_name, avg (salary)
from instructor
group by dept_name;
```

- Implemented like duplicate elimination (sort or hash), but on the grouping attributes, gathering groups instead of discarding duplicates. Cost equals duplicate elimination for min, max, sum, count, avg (p. 723).
- **On-the-fly aggregation:** for sum, min, max replace two tuples of a group by one holding the sum/min/max; for count keep a running count; avg = sum ÷ count computed on the fly (p. 723).
- If the result fits in memory (only one tuple per group with on-the-fly aggregation), a sorted tree or hash index suffices: **b_r transfers and 1 seek** instead of **3b_r transfers and up to 2b_r seeks** (p. 723).

### 15.7 Evaluation of Expressions

- Evaluating one operation at a time and storing each result in a temporary relation (usually on disk) is **materialization**; passing results directly to the next operation is **pipelining**. Costs differ substantially, and some cases allow only materialization (p. 724).

**15.7.1 Materialization**

- Operator tree for Π_name(σ_{building="Watson"}(department) ⋈ instructor) (Figure 15.11). Evaluate the lowest operations first, store results in temporary relations, and move up to the root. This is **materialized evaluation** (pp. 724–725).
- Its cost is the sum of the operation costs **plus the cost of writing intermediate results**. Blocks written: b_r = n_r/f_r (f_r is the blocking factor of the result); seeks ≈ ⌈b_r/b_b⌉ for an output buffer of b_b blocks (p. 725).
- **Double buffering**: two buffers, one being filled by the algorithm while the other is written, overlapping CPU and I/O. More output buffer blocks reduce seeks (p. 725).

**15.7.2 Pipelining**

- **Pipelined evaluation** combines operations so each result tuple is passed to the next operation, e.g. Π_{a1,a2}(r ⋈ s) passes join tuples straight to the projection (p. 725).
- Benefits: (1) no reading and writing of temporary relations (an operator whose input is pipelined should not be charged for reading it from disk); (2) results start appearing quickly if the root is pipelined with its inputs (p. 726).
- **15.7.2.1 Implementation of Pipelining.** Reuse per-operation code rather than writing one combined operation. In Figure 15.11 all three operations can be pipelined; memory needs are low but inputs are not all available at once (p. 726).
  - **Demand-driven pipeline:** the system repeatedly requests tuples from the top operation; each operation computes the next tuple(s) on request, requesting from its pipelined inputs as needed (p. 726).
  - **Producer-driven pipeline:** operations generate tuples eagerly, each as a separate process or thread taking a stream of tuples from its inputs (p. 726).
  - Demand-driven operations are **iterators** with **open()**, **next()** and **close()**; the iterator keeps state between calls. A linear-scan selection's open() starts a file scan and its state records the scan position. A merge-join iterator's open() opens (and sorts if needed) its inputs; next() returns the next matching pair (p. 727).
  - Producer-driven: a buffer between each pair of adjacent operations; operations run concurrently, filling output buffers until full and waiting for the parent to consume. Switching happens only when an output buffer is full or an input buffer is empty. Operations can run on distinct processors (p. 727).
  - Producer-driven **pushes** data up the tree (eager); demand-driven **pulls** it from the top (lazy). Demand-driven is more common because it is easier to implement; producer-driven is useful for parallel systems, is more efficient on modern CPUs (fewer function calls), and is increasingly used by systems that generate machine code (pp. 727–728).
- **15.7.2.2 Evaluation Algorithms for Pipelining.** **Pipelined edges** vs **blocking** (**materialized**) **edges**. Operators linked by pipelined edges run concurrently. A plan is split into **pipeline stages** (subtrees with only pipelined edges), executed one stage at a time (p. 728).
  - **Blocking operations** such as sorting cannot output anything until all input is seen (footnote 7: unless the input is known to be sorted or partially sorted). Yet they run in stages: sort-merge = run generation (pipelined with its input) + merge (pipelined with its consumer), joined by a non-pipelined edge (p. 728).
  - Join is not inherently blocking, but algorithms may be: **indexed nested-loop** is pipelined on its outer input and blocking on its indexed input. **Hash join** blocks on both inputs; it has three steps (partition first input, partition second input, build-probe). Partitioning is pipelined with its input and build-probe with its consumer; the edges between them are blocking (pp. 728–729).
  - **Hybrid hash join** is partially pipelined on the probe input: fully if the build input fits in memory, nearly if most of it fits (p. 729).
  - Figure 15.12: join of r and s followed by aggregation, planned with hash join (Part., Part., HJ-BP) and in-memory hash aggregation (HA-IM) (p. 729).
  - Each materialized edge adds a write cost and a read cost for the consumer, except between suboperators of one operator (e.g. run generation and merge), where it is already counted (pp. 729–730).
  - If both inputs are sorted and the join is an equi-join, **merge join** is pipelined on both inputs and output. Otherwise use the **double-pipelined join** (Figure 15.13): tuples of both inputs go into one queue with end markers End_r and End_s; each r tuple joins with the s tuples seen so far and vice versa. With hash indices on r and s it is the **double-pipelined hash-join**. When memory fills, tuples so far are r_0, s_0; later tuples go to r_1, s_1 on disk after probing s_0 and r_0; finally r_1 is joined with s_1 by any method (pp. 730–731).

**15.7.3 Pipelines for Continuous-Stream Data**

- **Data streams** (e.g. sensor data) are queried by **continuous queries**, which need non-blocking pipelined algorithms; **producer-driven pipelines** suit them best (p. 731).
- Aggregation with **tumbling windows** (fixed intervals such as 1 minute or 1 hour) uses an in-memory hash index per window. A window's result is output once no more tuples for it can arrive: with timestamp-ordered arrival, a tuple of the next window signals this; otherwise streams carry **punctuations** stating that all future tuples have a timestamp greater than a given value (p. 731).

### 15.8 Query Processing in Memory

- The earlier algorithms minimize I/O. This section minimizes memory-access cost (cache-conscious algorithms, query compilation) and covers column stores. The techniques also help disk-resident data once it is in the buffer (pp. 731–732).

**15.8.1 Cache-Conscious Algorithms**

- Cache data can be accessed up to 100 times faster than memory. Typical: L1 ~64 KB, ~1 ns; L2 ~256 KB, ~5 ns; L3 ~10 MB, 10–15 ns; memory 50–100 ns. Cache lines are about 64 bytes. Unlike the buffer pool, the cache is controlled by hardware, not the database (p. 732).
- Techniques (pp. 732–733):
  - **Sorting in memory:** merge-sort with runs sized to fit in cache (a few MB for L3), sort each run in memory, then merge; merging is sequential and therefore cache-efficient. For relations larger than memory, use large external runs sorted with this in-memory technique.
  - **Hash join:** partition so each build partition plus its index fits in cache; for relations larger than memory, first partition so each pair of partitions fits in memory.
  - **Attribute layout:** store attributes accessed together (group-by and aggregated attributes) consecutively so one cache line serves both.
- On a cache miss the core stalls; multiple threads per core (Chapter 22) keep it busy (p. 733).

**15.8.2 Query Compilation**

- With data in memory, CPU is the bottleneck. Interpreting a plan costs repeated metadata lookups (e.g. attribute offsets) and per-record function calls. Main-memory databases **compile query plans** to machine code or byte-code, making offsets constants and merging functions; compiled code runs up to **10 times** faster (p. 733).

**15.8.3 Column-Oriented Storage**

- Selections on one or few attributes are much cheaper in a column store; retrieving many attributes costs more (and may add seeks on disk). Column stores suit **vector-processing** instructions, which compilers can generate (p. 734).

### 15.9 Summary

- Recaps: translation to relational algebra with view replacement; the optimizer's role; selection by scan, indices, and unions/intersections; external sort–merge; join choices (block nested-loop when the result is almost a Cartesian product, indexed nested-loop with indices, merge join when sorted, hash join by partitioning); duplicate elimination, projection, set operations and aggregation by sorting or hashing; outer joins as join extensions; **hashing and sorting are dual**; materialization vs pipelining (pp. 734–735).

## Key terms

| Term | Meaning |
|---|---|
| Evaluation primitive | A relational-algebra operation annotated with instructions on how to evaluate it (p. 691). |
| Query-evaluation plan (query-execution plan) | A sequence of primitive operations that evaluates a query (p. 691). |
| Query-execution engine | Executes a query-evaluation plan and returns the answers (p. 691). |
| Query optimization | Constructing the plan that minimizes the cost of query evaluation (p. 691). |
| t_T | Average time to transfer one block (p. 692). |
| t_S | Average block-access time (seek + rotational latency); for SSDs, the latency to the first byte (pp. 692–693). |
| M | Number of memory blocks available to an operator (p. 694). |
| File scan | Lowest-level operator: search algorithm that locates and retrieves records satisfying a condition (p. 695). |
| Access path | An index structure, giving a path through which data are located (p. 695). |
| Clustering (primary) index | Index whose order corresponds to the physical order of the file (p. 695). |
| Secondary (nonclustering) index | Any index that is not clustering (p. 695). |
| Index scan | Search algorithm that uses an index (p. 696). |
| Bitmap index scan | PostgreSQL hybrid: mark blocks with matching index entries in a per-block bitmap, then scan only marked blocks (pp. 698–699). |
| External sorting | Sorting relations that do not fit in memory (p. 701). |
| Run | Sorted portion of a relation produced in the first stage of sort–merge (p. 701). |
| N-way merge | Merging N runs at once (p. 702). |
| Equi-join | Join of the form r ⋈_{r.A=s.B} s (p. 704). |
| Outer / inner relation | In a nested-loop join, the relation of the outer / inner loop (p. 704). |
| Block nested-loop join | Nested-loop variant pairing every inner block with every outer block (p. 706). |
| Indexed nested-loop join | Nested-loop join with index lookups on the inner relation instead of scans (p. 707). |
| Merge join (sort-merge join) | Join of relations sorted on the join attributes by a merge-like process (p. 708). |
| Hybrid merge join | Merge of a sorted relation with leaf entries of a secondary B+-tree on the other, then sort on addresses (p. 712). |
| Build input / probe input | In hash join, the relation whose partitions are indexed in memory (s) / the relation used to probe (r) (p. 713). |
| Recursive partitioning | Partitioning in repeated passes until each build partition fits in memory (p. 715). |
| Hash-table overflow | The hash index on s_i is larger than main memory (p. 715). |
| Skew | Some partitions have many more tuples than average (p. 715). |
| Fudge factor | Extra partitions, usually about 20%, to absorb small skew (p. 715). |
| Overflow resolution / avoidance | Repartitioning an overflowing partition during build / partitioning into small pieces and combining them so none overflow (p. 715). |
| Hybrid hash join | Keeps s_0 in memory during partitioning so r_0 and s_0 are never written out (p. 717). |
| Inverted index | Maps each keyword to a sorted list of identifiers of documents containing it (p. 721). |
| Materialized evaluation | Each intermediate result is created (materialized) and used by the next level (p. 725). |
| Double buffering | Two output buffers, one filled while the other is written (p. 725). |
| Pipelined evaluation | Results of one operation are passed to the next without a temporary relation (p. 725). |
| Demand-driven / producer-driven pipeline | Tuples generated lazily on request / eagerly by concurrent processes or threads (p. 726). |
| Iterator | Operation implemented with open(), next(), close() (p. 727). |
| Pipelined edge / blocking (materialized) edge | Plan edge along which tuples flow concurrently / edge whose input must be complete first (p. 728). |
| Pipeline stage | Subtree of a plan with only pipelined edges (p. 728). |
| Blocking operation | Operation that may not output anything until all input has been examined, e.g. sorting (p. 728). |
| Double-pipelined (hash) join | Join pipelined on both inputs via a shared queue; with hash indices, the double-pipelined hash-join (pp. 730–731). |
| Continuous query | Query over a data stream that responds as data arrive (p. 731). |
| Punctuation | Stream marker saying all future tuples have timestamps above a given value (p. 731). |
| Query compilation | Compiling plans to machine code or byte-code to avoid interpretation overhead (p. 733). |

## Highlights — must know

### The cost model (pp. 692–694)

```text
cost = b · t_T + S · t_S        b = block transfers, S = random I/O accesses (seeks)
```

| Device (book's figures) | t_S | t_T (4-KB block) | Other |
|---|---|---|---|
| High-end magnetic disk, 2018 | 4 ms | 0.1 ms | 40 MB/s |
| Mid-range SATA SSD, 2018 | ≈ 90 µs | ≈ 10 µs | ~10,000 random reads/s, 400 MB/s sequential |
| PCIe 3.0x4 SSD | 20–60 µs | ≈ 2 µs | ~2 GB/s, 50,000 to 15,000 random reads/s |
| Main memory | < 100 ns | < 1 µs | — |

- Not counted: CPU cost, cost of writing the **final result**, buffer hits. Internal B+-tree nodes are usually assumed memory-resident (set h_i = 1).

### Selection algorithms — Figure 15.3 (p. 696) and pp. 697–700

| Algorithm | Cost | Reason |
|---|---|---|
| A1 Linear search | t_S + b_r ∗ t_T | One initial seek plus b_r transfers |
| A1 Linear search, equality on key | Average t_S + (b_r/2) ∗ t_T | Stop at the first (only) match; worst case still b_r transfers |
| A2 Clustering B+-tree, equality on key | (h_i + 1) ∗ (t_T + t_S) | Traverse the height plus one I/O for the record; each I/O is a seek and a transfer |
| A3 Clustering B+-tree, equality on non-key | h_i ∗ (t_T + t_S) + t_S + b ∗ t_T | One seek per level, one seek for the first block, b blocks with the key read sequentially |
| A4 Secondary B+-tree, equality on key | (h_i + 1) ∗ (t_T + t_S) | Like a clustering index |
| A4 Secondary B+-tree, equality on non-key | (h_i + n) ∗ (t_T + t_S) | n records fetched, a seek per record; very high if n is large |
| A5 Clustering B+-tree, comparison | h_i ∗ (t_T + t_S) + t_S + b ∗ t_T | Identical to A3 |
| A6 Secondary B+-tree, comparison | (h_i + n) ∗ (t_T + t_S) | Identical to A4 non-key |

Complex selections (not in Figure 15.3; costs as stated in the text):

| Algorithm | Method | Cost |
|---|---|---|
| A7 Conjunction, one index | Use the cheapest θi with A1–A6, test the rest in memory | Cost of the chosen algorithm |
| A8 Conjunction, composite index | Search a multi-attribute index directly | That of A2, A3 or A4, depending on the index type |
| A9 Conjunction, intersection of identifiers | Intersect record pointers from several indices, fetch, test the rest | Sum of index scans + retrieving the records; cheaper if pointers are sorted first |
| A10 Disjunction, union of identifiers | Union pointers from all indices, fetch | Only if every condition has an access path; otherwise linear scan |
| Negation σ_¬θ(r) | Tuples where θ is false (r − σ_θ(r) without nulls) | No algorithm given (Practice Exercise 15.6) |
| Bitmap index scan | Bitmap of blocks with matches, then skip-scan | No formula; worst case slightly above linear scan or secondary-index scan, best case much cheaper |

### External sort-merge (pp. 701–704)

```text
Stage 1 – create runs:
    i = 0;
    repeat
        read M blocks of the relation, or the rest of the relation, whichever is smaller;
        sort the in-memory part of the relation;
        write the sorted data to run file R_i;
        i = i + 1;
    until the end of the relation

Stage 2 – merge (N < M runs):
    read one block of each of the N files R_i into a buffer block in memory;
    repeat
        choose the first tuple (in sort order) among all buffer blocks;
        write the tuple to the output, and delete it from the buffer block;
        if the buffer block of any run R_i is empty and not end-of-file(R_i)
            then read the next block of R_i into the buffer block;
    until all input buffer blocks are empty
```

```text
initial runs          = ⌈b_r / M⌉
runs merged per pass  = ⌊M / b_b⌋ − 1                 (M − 1 when b_b = 1)
merge passes          = ⌈log_{⌊M/b_b⌋−1}(b_r / M)⌉
block transfers       = b_r (2⌈log_{⌊M/b_b⌋−1}(b_r / M)⌉ + 1)        final write not counted
seeks                 = 2⌈b_r / M⌉ + ⌈b_r / b_b⌉ (2⌈log_{⌊M/b_b⌋−1}(b_r / M)⌉ − 1)
```

Figure 15.4 (b_r = 12, M = 3, b_b = 1): 4 runs, ⌈log₂(12/3)⌉ = 2 passes, 12 ∗ (4 + 1) = **60 transfers**, 8 + 12 ∗ (2 ∗ 2 − 1) = **44 seeks** (pp. 703–704).

### Join cost formulas (pp. 705–717)

| Algorithm | Block transfers | Seeks |
|---|---|---|
| Nested-loop, worst case | n_r ∗ b_s + b_r | n_r + b_r |
| Nested-loop, best case (both fit / inner fits) | b_r + b_s | 2 |
| Block nested-loop, worst case | b_r ∗ b_s + b_r | 2 ∗ b_r |
| Block nested-loop, best case (inner fits) | b_r + b_s | 2 |
| Block nested-loop with M − 2 outer blocks | ⌈b_r/(M − 2)⌉ ∗ b_s + b_r | 2⌈b_r/(M − 2)⌉ |
| Indexed nested-loop | total time b_r(t_T + t_S) + n_r ∗ c | (c = cost of one selection on s) |
| Merge join, sorted inputs | b_r + b_s | ⌈b_r/b_b⌉ + ⌈b_s/b_b⌉ |
| Hash join, no recursion | 3(b_r + b_s) + 4n_h | 2(⌈b_r/b_b⌉ + ⌈b_s/b_b⌉) + 2n_h |
| Hash join, recursive partitioning | 2(b_r + b_s)⌈log_{⌊M/b_b⌋−1}(b_s/M)⌉ + b_r + b_s | 2(⌈b_r/b_b⌉ + ⌈b_s/b_b⌉)⌈log_{⌊M/b_b⌋−1}(b_s/M)⌉ |
| Hash join, build input fits (n_h = 0) | b_r + b_s | 2 |

- Hash join sizing: n_h ≥ ⌈b_s/M⌉; no recursion if M > √b_s (approx.). Hybrid hash join pays off if M >> √(b_s ∗ b_b).
- In 3(b_r + b_s): 2(b_r + b_s) for reading and writing during partitioning, b_r + b_s for build and probe; 4n_h covers partially filled blocks (2n_h per relation) and is usually ignored (p. 716).

### The student ⋈ takes worked examples (n_student = 5000, b_student = 100, n_takes = 10,000, b_takes = 400)

| Method | Block transfers | Seeks | Page |
|---|---|---|---|
| Nested-loop, student outer, worst | 5000 ∗ 400 + 100 = 2,000,100 | 5000 + 100 = 5100 | 705 |
| Nested-loop, takes outer, worst | 10,000 ∗ 100 + 400 = 1,000,400 | 10,400 | 705 |
| Nested-loop, best case | 100 + 400 = 500 | 2 | 705 |
| Block nested-loop, worst (student outer) | 100 ∗ 400 + 100 = 40,100 | 2 ∗ 100 = 200 | 706 |
| Block nested-loop, best | 500 | 2 | 706 |
| Indexed nested-loop (clustering B+-tree on takes.ID, height 4) | 100 + 5000 ∗ 5 = 25,100 disk accesses, each a seek + transfer | (included) | 708 |
| Merge join, already sorted, b_b = 1 | 400 + 100 = 500 | 500 | 710 |
| Sort + merge join, M = 3 | 9100 | 8932 (as printed) | 711 |
| Sort + merge join, M = 25 | 2500 | 1640, then 251 with more buffers | 711–712 |
| Hash join, M = 20 | 3(100 + 400) = 1500 | 2(⌈100/3⌉ + ⌈400/3⌉) = 336 | 716–717 |

Sort + merge join with **M = 3** (p. 711):

```text
sort takes:   ⌈log_{3−1}(400/3)⌉ = 8 passes
              400 ∗ (2⌈log_{3−1}(400/3)⌉ + 1) = 6800 transfers, + 400 to write the result
              2 ∗ ⌈400/3⌉ + 400 ∗ (2 ∗ 8 − 1) = 6268 seeks, + 400 for writing  = 6668 seeks
sort student: ⌈log_{3−1}(100/3)⌉ = 6 passes
              100 ∗ (2⌈log_{3−1}(100/3)⌉ + 1) = 1300 transfers, + 100 to write it out
              2 ∗ ⌈100/3⌉ + 100 ∗ (2 ∗ 6 − 1) = 1168 seeks, + 100 for writing  = 1268 seeks
merge:        400 + 100 = 500 transfers and 500 seeks
total:        9100 block transfers plus 8932 seeks (book's total)
```

The transfers add up (6800 + 400 + 1300 + 100 + 500 = 9100). The three seek subtotals as printed add up to 6668 + 1268 + 500 = 8436, not 8932. Quote the book's figure but expect the discrepancy.

Sort + merge join with **M = 25** (pp. 711–712):

```text
sort takes:   one merge step, 400 ∗ (2⌈log_24(400/25)⌉ + 1) = 1200 transfers
sort student: 300 transfers
write sorted output: 400 + 100 = 500;  merge reads them back: 500
total transfers = 2500
seeks (one buffer block per run):
    takes:   2 ∗ ⌈400/25⌉ + 400 + 400 = 832
    student: 2 ∗ ⌈100/25⌉ + 100 + 100 = 208
    merge-join reads: 400 + 100
    book's total: 1640 seeks            (the listed parts sum to 1540)
more buffers:
    student with 5 blocks per run and output: 2 ∗ ⌈100/25⌉ + ⌈100/5⌉ + ⌈100/5⌉ = 48 (from 208)
    merge join with 12 blocks each:          ⌈400/12⌉ + ⌈100/12⌉ = 43 (from 500)
    book's total: 251 seeks
⇒ 2500 block transfers plus 251 seeks
```

The book gives no breakdown of the 251; only the 48 and 43 are shown.

Hash join takes ⋈ student with **M = 20** (pp. 716–717): student (build) is split into 5 partitions of 20 blocks, which fit in memory, in one pass; takes into 5 partitions of 80 blocks. Ignoring partially filled blocks: 3(100 + 400) = **1500** transfers. With b_b = 3 (input buffer plus five outputs fit): 2(⌈100/3⌉ + ⌈400/3⌉) = **336** seeks.

Applying the disk figures t_T = 0.1 ms, t_S = 4 ms (derived, not computed in the book): block nested-loop ≈ 40,100 ∗ 0.1 + 200 ∗ 4 = 4810 ms; indexed nested-loop ≈ 25,100 ∗ 4.1 ≈ 102,910 ms. This is the book's point that indexed nested-loop has fewer transfers but costs more (p. 708).

### Recursive partitioning and hybrid hash join numbers (pp. 715, 718)

```text
no recursion needed if M > n_h + 1  ⇔  M > (b_s/M) + 1  ≈  M > √b_s
12 MB / 4 KB = 3K (3072) blocks  →  partitions relations up to 3K ∗ 3K blocks = 36 GB
1 GB = 256K blocks                →  needs just over √(256K) = 512 blocks = 2 MB

hybrid hash join: memory for s_0 = M − (n_h + 1) ∗ b_b
useful if M >> (b_s/M) ∗ b_b  ⇔  M >> √(b_s ∗ b_b)
4-KB blocks, 5-GB build relation, b_b = 20  →  useful if memory ≫ 20 MB
1 GB given to the join  →  s_0 ≈ 1 GB, about 20% cheaper than hash join
```

The √ signs are missing in the extracted text and are reconstructed from the arithmetic.

### Other operations (pp. 719–723)

| Operation | Sort-based | Hash-based | Cost |
|---|---|---|---|
| Duplicate elimination | Remove adjacent duplicates during run creation and merging | Partition on whole tuple; insert into per-partition hash index only if absent | Sort cost / build-relation part of hash join |
| Projection | Project, then remove duplicates (not needed if a key is kept) | Same | As duplicate elimination |
| r ∪ s, r ∩ s, r − s | One concurrent scan of sorted inputs | Build on r_i, probe with s_i | b_r + b_s transfers (+ b_r + b_s seeks worst case) if sorted |
| Outer join | Extended merge join (left, right, full) | Exercise 15.21 | Same as the join, plus the larger output |
| Aggregation | Sort on grouping attributes | Hash on grouping attributes | As duplicate elimination; b_r transfers, 1 seek if groups fit in memory (vs 3b_r and up to 2b_r seeks) |

### Materialization vs pipelining (pp. 724–731)

| | Materialization | Pipelining |
|---|---|---|
| Intermediate results | Temporary relations, usually on disk | Passed tuple by tuple |
| Extra cost | Writing b_r = n_r/f_r blocks, ⌈b_r/b_b⌉ seeks, and reading them back | None for the pipelined edge |
| First results | After lower operations finish | Early |
| Always applicable | Yes | No: blocking steps force materialization |

Blocking behaviour of algorithms (p. 728–729):

| Algorithm | Pipelined on | Blocking on |
|---|---|---|
| External sort-merge | Input (run generation), output (merge) | Between run generation and merge |
| Indexed nested-loop | Outer input | Indexed (inner) input |
| Hash join | Inputs into partitioning; build-probe into consumer | Partitioning → build-probe |
| Hybrid hash join | Probe input fully if build fits in memory, nearly if most fits | Build input |
| Merge join (both inputs sorted, equi-join) | Both inputs and output | — |
| Double-pipelined join | Both inputs and output | — |

## Illustrations

Steps in query processing (Figure 15.1, p. 690):

```text
query ──► [parser and translator] ──► relational-algebra expression
                                              │
                                              ▼
                                         [optimizer] ◄── statistics about data
                                              │
                                              ▼
query output ◄── [evaluation engine] ◄── execution plan
                         ▲
                         │
                       data
```

Query-evaluation plan for `select salary from instructor where salary < 75000` (Figure 15.2, p. 691):

```text
            π salary
               │
   σ salary < 75000; use index 1
               │
           instructor
```

External sort-merge on 12 one-tuple blocks with M = 3 (Figure 15.4, p. 703):

```text
initial      create runs    merge pass–1    merge pass–2
relation     (3 blocks)     (2-way)         (2-way)
g 24         a 19           a 19            a 14
a 19         d 31           b 14            a 19
d 31         g 24           c 33            b 14
c 33         ----           d 31            c 33
b 14         b 14           e 16            d  7
e 16         c 33           g 24            d 21
r 16         e 16           ----            d 31
d 21         ----           a 14            e 16
m  3         d 21           d  7            g 24
p  2         m  3           d 21            m  3
d  7         r 16           m  3            p  2
a 14         ----           p  2            r 16
             a 14           r 16
             d  7                           sorted output
             p  2
```

Block nested-loop buffer layout with M blocks (p. 707):

```text
 memory: M blocks
 +----------------------------------------------+-------------+------------+
 | outer r: M − 2 blocks [Br][Br] ... [Br]      | inner s: 1  | output: 1  |
 +----------------------------------------------+-------------+------------+
   loaded ⌈b_r/(M − 2)⌉ times                    s scanned once per load
   transfers = ⌈b_r/(M − 2)⌉ ∗ b_s + b_r          seeks = 2⌈b_r/(M − 2)⌉
```

Merge join on relations sorted on a1 (Figure 15.8, p. 710):

```text
   r                   s
pr→ a1  a2          ps→ a1  a3
    a   3               a   A
    b   1               b   G
    d   8               c   L
    d   13              d   N
    f   7               m   B
    m   5
    q   6
```

Walking through Figure 15.7 on these gives (a, 3, A), (b, 1, G), (d, 8, N), (d, 13, N), (m, 5, B). The book leaves the walk-through to the reader; this result is derived.

Hash partitioning (Figure 15.9, p. 713):

```text
   r ──h(JoinAttrs)──► r_0  r_1  r_2  r_3  r_4        partitions of r  (probe)
                        │    │    │    │    │
                        ⋈    ⋈    ⋈    ⋈    ⋈         r_i only meets s_i
                        │    │    │    │    │
   s ──h(JoinAttrs)──► s_0  s_1  s_2  s_3  s_4        partitions of s  (build:
                                                      in-memory hash index each)
```

Hybrid hash join memory during partitioning (p. 717):

```text
 +------------------+-----------------------------+--------------------------------+
 | input: b_b       | n_h output buffers: b_b each | s_0 + hash index:              |
 |                  | (s_1 … s_nh written to disk) | M − (n_h + 1) ∗ b_b blocks     |
 +------------------+-----------------------------+--------------------------------+
 while partitioning r: r_0 tuples probe s_0 at once and are discarded;
 r_1 … r_nh are written to disk and joined later.
```

Operator tree for Π_name(σ_{building="Watson"}(department) ⋈ instructor) (Figure 15.11, p. 724):

```text
                 Π name
                   │
                   ⋈
                 ╱   ╲
  σ building = "Watson"   instructor
           │
       department
```

Pipelined plan with hash join and in-memory hash aggregation (Figure 15.12b, p. 729). Pipelined edges `──`, blocking edges `══`, stages in brackets:

```text
 [ r ── Part. ]═══╗
                  ╠══► [ HJ-BP ── HA-IM ]
 [ s ── Part. ]═══╝

 (a) logical query: r ⋈ s, then γ (aggregation)
```

Double-pipelined join (Figure 15.13, p. 730):

```text
done_r := false; done_s := false; r := ∅; s := ∅; result := ∅;
while not done_r or not done_s do
    if queue is empty, then wait until queue is not empty;
    t := top entry in queue;
    if t = End_r then done_r := true
    else if t = End_s then done_s := true
    else if t is from input r then
        r := r ∪ {t};  result := result ∪ ({t} ⋈ s);
    else /* t is from input s */
        s := s ∪ {t};  result := result ∪ (r ⋈ {t});
```

Hash join (Figure 15.10, p. 714):

```text
/* Partition s */  for each tuple t_s in s: i := h(t_s[JoinAttrs]); H_si := H_si ∪ {t_s}
/* Partition r */  for each tuple t_r in r: i := h(t_r[JoinAttrs]); H_ri := H_ri ∪ {t_r}
/* Join */         for i := 0 to n_h:
                       read H_si and build an in-memory hash index on it;
                       for each tuple t_r in H_ri:
                           probe the index for all t_s with t_s[JoinAttrs] = t_r[JoinAttrs];
                           for each matching t_s: add t_r ⋈ t_s to the result
```

## Compared with Elmasri & Navathe

The comparison is with Elmasri & Navathe Ch 18, "Strategies for Query Processing" (pp. 655–690).

| Topic | Silberschatz Ch 15 | Elmasri & Navathe Ch 18 |
|---|---|---|
| Cost model | **Time**: b ∗ t_T + S ∗ t_S, with block transfers and seeks counted separately, real device timings for HDD, SSD and memory (Section 15.2) | **Block accesses** only, no seeks. Join formulas add b_RES for writing the result (Sections 18.2, 18.4) |
| Writing the result | Not counted (p. 693) | Counted for joins as + b_RES (Section 18.4.2) |
| Buffer notation | M memory blocks, b_b blocks per run/partition buffer | n_B buffers |
| Sort cost | b_r(2⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉ + 1). The +1 instead of +2 is because the final pass's output is not written | 2b + 2b·log_dM(n_R), with d_M = min(n_B − 1, n_R) and n_R = ⌈b/n_B⌉ (Section 18.2). Same merge degree M − 1 when b_b = 1 |
| Selection | A1–A10 with Figure 15.3 time formulas | S1–S10 (S1 linear, S2 binary search, S3a/S3b primary index/hash, S4 primary index range, S5 clustering index, S6 secondary B+-tree, S7a bitmap index, S7b functional index; S8–S10 conjunctive) (Section 18.3) |
| Mapping | A1 ≈ S1; A2 ≈ S3a; A3 ≈ S5; A5 ≈ S4; A4/A6 ≈ S6; A7 ≈ S8; A8 ≈ S9; A9 ≈ S10; A10 = Elmasri's disjunctive rule (18.3.3) | Elmasri also has binary search, hash keys, bitmap and functional indexes; Silberschatz has the bitmap index *scan* |
| Selectivity estimation | Deferred to Chapter 16 | In Section 18.3.4 |
| Joins | Nested-loop, block nested-loop, indexed nested-loop, merge, hybrid merge, hash (recursive, overflow), hybrid hash, complex, spatial | J1 nested-loop (block-based, n_B − 2 outer blocks), J2 index-based nested-loop, J3 sort-merge, J4 partition-hash, hybrid hash (Section 18.4) |
| Block nested-loop | ⌈b_r/(M − 2)⌉ ∗ b_s + b_r transfers | b_outer + ⌈b_outer/(n_B − 2)⌉ · b_inner (+ b_RES). Same count, and the same formula as IV1351 Quiz 5 |
| Hash join | 3(b_r + b_s) + 4n_h transfers, plus seeks, recursive-partitioning formulas, fudge factor, overflow resolution/avoidance | ≈ 3·(b_R + b_S) + b_RES; skew mentioned (18.4.4) |
| Choice of outer relation | Smaller relation outer for block nested-loop when neither fits; fewer tuples outer for indexed nested-loop | Same advice, plus the **join selection factor** (18.4.3) |
| Semi-join / anti-join | Not covered | Section 18.1.1 and 18.5.1 |
| Aggregates via indexes | Sort/hash plus on-the-fly aggregation | Also MIN/MAX via B+-tree paths, COUNT(*) from catalog (18.6.1) |
| Pipelining | Materialization, double buffering, demand- vs producer-driven, open/next/close, pipelined vs blocking edges, pipeline stages, double-pipelined join, streams | Materialized vs pipelined evaluation, iterators Open/Get_Next/Close (18.7) |
| Parallel processing | Deferred to Chapters 21–23 | Section 18.8 |
| In-memory processing | Cache-conscious algorithms, query compilation, column stores (15.8) | Not covered; Elmasri only mentions compiled vs interpreted mode of the generated code (p. 655) |

Where they agree: one buffer goes to merge output, so M − 1 (n_B − 1) runs merge per pass; the smaller relation is the better outer in block nested-loop; hash join is roughly three passes over both inputs; hash-based methods need equality conditions; disjunctive selection falls back to a linear scan if any condition lacks an index.

## Common pitfalls

- **Mixing the cost models.** Silberschatz gives time (b ∗ t_T + S ∗ t_S) with seeks counted separately; Elmasri and the IV1351 quizzes count block accesses. A Silberschatz-style answer must report both transfers and seeks.
- **The sort formula's "+1".** b_r(2·passes + 1) already excludes writing the final output. Adding b_r for the write (as in the merge-join example, "400 more transfers to write out the result") is a separate term.
- **Log base.** The merge degree is ⌊M/b_b⌋ − 1, not M. With M = 3 and b_b = 1 the base is 2, and the argument is b_r/M (number of initial runs), not b_r.
- **Ceilings.** ⌈log₂(400/3)⌉ = 8, not 7.06. ⌈400/3⌉ = 134 in the seek count.
- **Nested-loop worst case is n_r ∗ b_s + b_r** (per tuple of r), while block nested-loop is b_r ∗ b_s + b_r (per block of r). Swapping n_r and b_r is the most common error.
- **Seek counts differ:** nested-loop n_r + b_r; block nested-loop 2b_r; with M − 2 blocks 2⌈b_r/(M − 2)⌉.
- **Indexed nested-loop is not automatically better.** 25,100 accesses each with a seek cost more than 40,100 transfers + 200 seeks at t_S = 4 ms.
- **Build vs probe.** s (the smaller input) is the build input and its partitions must fit in memory; probe partitions need not.
- **A4/A6 with many matches** can exceed linear search: (h_i + n) ∗ (t_T + t_S) with a seek per record.
- **A10 needs an access path on every disjunct.** One missing index forces a linear scan.
- **Clustering = primary index** in this book (p. 695); a "secondary" index is any non-clustering index.
- **Sorting is blocking, but not end to end.** Run generation pipelines with its input and the merge with its output; only the edge between them blocks.
- **Hash join is blocking on both inputs;** indexed nested-loop is blocking only on its indexed input.
- **The printed seek totals for the unsorted merge-join examples** (8932 and 1640) do not equal the sums of the listed parts (8436 and 1540). Quote the printed figure but know the parts.

## Self-check

1. What are the three basic steps of query processing, and what is an evaluation primitive?
2. State the cost model and the book's t_S and t_T for a 2018 high-end magnetic disk and a mid-range SATA SSD.
3. Give the Figure 15.3 cost of A3 and of A4 on a non-key, and explain the difference.
4. When is A10 applicable, and what happens otherwise? How does a bitmap index scan work?
5. Give the formulas for the number of merge passes, block transfers and seeks of external sort-merge, and evaluate them for Figure 15.4.
6. Compute the worst-case block nested-loop join cost of student ⋈ takes with student as outer, and the improved cost with M blocks of memory.
7. Why is the indexed nested-loop join (25,100 accesses) more expensive than block nested-loop in the book's example?
8. Give the hash-join cost without recursive partitioning, and reproduce the M = 20 example for takes ⋈ student.
9. When is recursive partitioning unnecessary, and when is hybrid hash join most useful?
10. Distinguish demand-driven and producer-driven pipelines, and say which parts of hash join are blocking.

<details><summary>Answers</summary>

1. Parsing and translation, optimization, evaluation (p. 689). An evaluation primitive is a relational-algebra operation annotated with instructions on how to evaluate it, e.g. which algorithm or index to use; a sequence of them is a query-evaluation plan (p. 691).
2. b ∗ t_T + S ∗ t_S for b block transfers and S random I/Os (p. 692). Disk: t_S = 4 ms, t_T = 0.1 ms (4-KB block, 40 MB/s). SATA SSD: t_S ≈ 90 µs, t_T ≈ 10 µs (pp. 692–693).
3. A3: h_i ∗ (t_T + t_S) + t_S + b ∗ t_T, one seek per level, one seek for the first block, then b consecutive blocks. A4 non-key: (h_i + n) ∗ (t_T + t_S), because each of the n records may be in a different block and needs its own seek and transfer (p. 696).
4. Only if every disjunct has an access path: union the pointers and fetch. If one lacks it, a linear scan testing the whole condition is the most efficient method (p. 700). Bitmap index scan: one bit per block, set bits for blocks of matching index entries, then scan the relation fetching only set blocks (pp. 698–699).
5. Passes ⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉; transfers b_r(2⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉ + 1); seeks 2⌈b_r/M⌉ + ⌈b_r/b_b⌉(2⌈log_{⌊M/b_b⌋−1}(b_r/M)⌉ − 1). Figure 15.4: 2 passes, 12 ∗ (4 + 1) = 60 transfers, 8 + 12 ∗ 3 = 44 seeks (pp. 702–704).
6. 100 ∗ 400 + 100 = 40,100 transfers plus 2 ∗ 100 = 200 seeks (p. 706). With M blocks: ⌈b_r/(M − 2)⌉ ∗ b_s + b_r transfers and 2⌈b_r/(M − 2)⌉ seeks (p. 707).
7. Each of the 100 + 5000 ∗ 5 = 25,100 accesses needs a seek as well as a transfer, and seeks (4 ms) are far more expensive than transfers (0.1 ms). It wins only if a selection on student cuts the outer relation sharply (p. 708).
8. 3(b_r + b_s) + 4n_h transfers and 2(⌈b_r/b_b⌉ + ⌈b_s/b_b⌉) + 2n_h seeks (p. 716). M = 20: student into 5 partitions of 20 blocks, takes into 5 of 80; 3(100 + 400) = 1500 transfers; b_b = 3 gives 2(⌈100/3⌉ + ⌈400/3⌉) = 336 seeks (pp. 716–717).
9. When M > n_h + 1, i.e. M > (b_s/M) + 1, approximately M > √b_s (p. 715). Hybrid hash join is most useful when M >> √(b_s ∗ b_b); e.g. well above 20 MB for a 5-GB build relation with b_b = 20 (p. 718).
10. Demand-driven: the top operator is repeatedly asked for tuples and pulls from its inputs lazily, implemented as iterators with open(), next(), close(). Producer-driven: each operator is a process or thread that eagerly pushes tuples into a buffer for its parent (pp. 726–727). Hash join: the partitioning steps are pipelined with their inputs and build-probe with its consumer, but the edges from the two partitioning steps to build-probe are blocking (pp. 728–729).

</details>
