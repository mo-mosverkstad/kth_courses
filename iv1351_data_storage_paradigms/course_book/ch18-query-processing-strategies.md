# Chapter 18 — Strategies for Query Processing

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 8: Query Processing and Optimization · pp. 655–690
> **IV1351 relevance:** Core for Lecture 8 (Query Optimisation) and Quiz 5 (external merge sort, join algorithms and their costs).

## At a glance

- A high-level query is scanned, parsed and validated, turned into an internal query tree (or query graph), given an execution plan by the optimizer, turned into code, and run by the runtime database processor in interpreted or compiled mode (pp. 655–656).
- "Optimization" is a misnomer: the DBMS picks a reasonably efficient plan, not necessarily the optimal one, because finding the optimum is too expensive and the needed statistics are often missing (p. 656).
- External sorting (sort-merge) is the workhorse behind ORDER BY, sort-merge join, UNION/INTERSECTION and DISTINCT. It costs about 2b + 2b·⌈log_dM(nR)⌉ block accesses (pp. 660–662).
- SELECT can be done by linear search, binary search, or index/hash/bitmap/functional-index searches (S1–S7). Conjunctive conditions use one index, a composite index or intersection of record pointers (S8–S10). Disjunctive conditions are much harder (pp. 663–667).
- JOIN is the most time-consuming operation. Four methods: nested-loop (J1), index-based nested-loop (J2), sort-merge (J3) and partition-hash (J4). Cost depends on buffer space, choice of outer file and the join selection factor (pp. 668–676).
- Pipelining (stream-based processing, iterators with Open/Get_Next/Close) avoids writing temporary results to disk, unlike materialized evaluation. Section 18.8 surveys parallel query processing (pp. 681–687).

Notation used in this summary: b = number of file blocks, nB = number of available main-memory buffers (one buffer = one disk block), r = number of records, x = number of index levels, bRES = number of blocks of the join result. `R ⋈_{A=B} S` is an equijoin on R.A = S.B. The book writes semi-join and anti-join with the nonstandard notations `S=` and `A=`; here they are written `⋉` and `▷`. The example database is COMPANY (Figure 5.5).

## Section by section

### Chapter introduction (pp. 655–657)

- The scanner identifies tokens (SQL keywords, attribute names, relation names). The parser checks syntax against the grammar. Validation checks that all attribute and relation names are valid and meaningful in the schema (p. 655).
- An internal representation is then built, usually a query tree; alternatively a query graph, generally a directed acyclic graph (DAG) (p. 655).
- The DBMS devises an execution strategy or query plan. Choosing a suitable one among the many possible strategies is query optimization (p. 655).
- The query optimizer produces the execution plan, the code generator produces code for it, and the runtime database processor executes it in compiled or interpreted mode, reporting any runtime error (p. 655, Figure 18.1).
- "Planning of a good execution strategy" would be a more accurate name than optimization (p. 656).
- Navigational languages in legacy systems (network DML, hierarchical DL/1) leave the strategy to the programmer. Declarative languages such as SQL and OQL say what, not how, so the DBMS must optimize (p. 656).
- Only strategies that the DBMS access algorithms can implement, and that fit the query and the physical design, can be considered (p. 657).
- Chapter 19 covers the two optimization techniques: heuristic rules that reorder the query tree, and cost estimation of alternative plans (p. 657).

### 18.1 Translating SQL Queries into Relational Algebra and Other Operators

- An SQL query is translated into an equivalent extended relational algebra expression, represented as a query tree, which is then optimized (p. 657).
- SQL queries are decomposed into query blocks: a single SELECT-FROM-WHERE expression plus GROUP BY and HAVING if present. Nested queries become separate blocks. Aggregate operators must be in the extended algebra (pp. 657–658).
- Example: employees earning more than the highest salary in department 5. Inner block `ℑ_{MAX Salary}(σ_{Dno=5}(EMPLOYEE))`; outer block `π_{Lname,Fname}(σ_{Salary>c}(EMPLOYEE))`, where c is the inner result (p. 658).
- That inner block is uncorrelated, so it is evaluated once. Correlated nested subqueries are harder; advanced DBMSs use many techniques to unnest them (p. 658).

#### 18.1.1 Additional Operators Semi-Join and Anti-Join

- Both are types of join that are not part of the standard algebra of Chapter 8 (p. 659).
- Semi-join is used for unnesting EXISTS, IN and ANY subqueries. A row of T1 is returned as soon as T1.X finds a match with any value of T2.Y, without searching for further matches (p. 659).
- Example Q(SJ): count departments with an employee earning more than 200,000. The IN subquery is unnested into `D.Dnumber S= E.Dno AND E.Salary > 200000` (p. 659).
- This semi-join is not the same as the one used in distributed query processing (p. 659, footnote 5).
- Anti-join is used for unnesting NOT EXISTS, NOT IN and ALL subqueries. A row of T1 is rejected as soon as T1.x finds a match, and returned only if it matches no value of T2.y (p. 660).
- Example Q(AJ): count employees not working in departments in zip code 30332. An inner join would give wrong results, so the NOT IN is unnested with an anti-join (p. 660).

### 18.2 Algorithms for External Sorting

- Sorting is needed for ORDER BY, sort-merge join, UNION and INTERSECTION, and duplicate elimination for DISTINCT. It can be avoided if a primary or clustering index gives ordered access (pp. 660–661).
- External sorting handles files on disk that do not fit in main memory. It uses a sort-merge strategy: sort small subfiles called runs, then merge them into larger sorted subfiles (p. 661).
- The buffer space is part of the DBMS cache and is divided into buffers the size of one disk block (p. 661).
- Sorting phase: read as many blocks as fit in the buffers, sort internally, write back as a run. nR = ⌈b/nB⌉ (p. 661).
- Merging phase: one or more merge passes, each with one or more merge steps. The degree of merging dM = min(nB − 1, nR); one buffer per run being merged plus one output buffer (p. 661).
- Worked example: b = 1,024, nB = 5 ⇒ 205 runs, dM = 4, four merge passes (p. 661). Details under Highlights.
- Cost ≈ 2b + 2b·log_dM(nR). The minimum is nB = 3 (dM = 2), giving the worst case 2b + 2b·log₂(nR) (pp. 662–663).

### 18.3 Algorithms for SELECT Operation

#### 18.3.1 Implementation Options for the SELECT Operation

- SELECT is a search operation. Some algorithms need specific access paths and work only for some condition types (p. 663).
- Example operations: OP1 `σ_{Ssn='123456789'}(EMPLOYEE)`, OP2 `σ_{Dnumber>5}(DEPARTMENT)`, OP3 `σ_{Dno=5}(EMPLOYEE)`, OP4 `σ_{Dno=5 AND Salary>30000 AND Sex='F'}(EMPLOYEE)`, OP5 `σ_{Essn='123456789' AND Pno=10}(WORKS_ON)`, OP6 `WHERE Dno IN (3, 27, 49)`, OP7 `WHERE ((Salary*Commission_pct) + Salary) > 15000` (pp. 663).
- Searching records is called a file scan; if it uses an index, an index scan. A selection is sometimes called a filter (p. 663, footnote 7).
- Methods S1–S7b are listed under Highlights. S1 applies to any file; S2 needs a sorted file; S3a, S4, S5 and S6 are index searches; S4 and S6 support range queries; S7a suits enumerated sets of values; S7b suits conditions on a function of attributes (p. 665).
- Binary search is rarely used in practice because ordered files usually come with a primary index (p. 664, footnote 8).

#### 18.3.2 Search Methods for Conjunctive Selection

- A conjunctive condition is several simple conditions joined by AND (p. 665).
- S8 uses one indexed condition and checks the rest; S9 uses a composite index; S10 intersects sets of record pointers from several secondary indexes (pp. 665–666).
- A record pointer (record identifier, record id) gives the record's disk address (p. 665, footnote 9).
- Bitmaps from bitmap indexes are AND-ed for conjunctive selection; record-id sets from functional indexes can be combined the same way (p. 666).
- Optimization of SELECT matters mostly for conjunctive conditions where several attributes have access paths. The optimizer picks the path retrieving the fewest records most efficiently, by estimated cost (p. 666).

#### 18.3.3 Search Methods for Disjunctive Selection

- A disjunctive condition (OR) is much harder. Example OP4′: `σ_{Dno=5 OR Salary>30000 OR Sex='F'}(EMPLOYEE)` (p. 666).
- The result is the union of the records satisfying each condition. If any one condition lacks an access path, a linear search is compelled (p. 666).
- Only if every simple condition has an access path can the records (or record ids) be retrieved per condition and then unioned to remove duplicates (p. 666).

#### 18.3.4 Estimating the Selectivity of a Condition

- The catalog holds per relation: number of rows rR (cardinality |r(R)|), tuple width R, number of blocks bR, blocking factor bfr (p. 667).
- Per attribute: number of distinct values NDV(A, R), and max(A, R), min(A, R). For a composite index on <A, B>, NDV(R, <A, B>) matters (p. 667).
- Statistics are kept reasonably accurate but not up-to-the-minute, because that overhead is too high in active databases (p. 667).
- Selectivity sl is the fraction of records satisfying a condition, between 0 and 1. The estimated number of matching records is |r(R)|·sl; the smaller, the more desirable to apply that condition first (pp. 667–668).
- Histograms give better estimates when values are not uniformly distributed (p. 668).

### 18.4 Implementing the JOIN Operation

- JOIN is one of the most time-consuming operations. The chapter considers only EQUIJOIN and NATURAL JOIN, and only two-way joins; multiway joins suffer a combinatorial explosion of join orderings (p. 668).
- Form considered: `R ⋈_{A=B} S`, with A and B domain-compatible. Examples: OP6 `EMPLOYEE ⋈_{Dno=Dnumber} DEPARTMENT`, OP7 `DEPARTMENT ⋈_{Mgr_ssn=Ssn} EMPLOYEE` (p. 668).

#### 18.4.1 Methods for Implementing Joins

- J1 nested-loop join (nested-block join): default brute force, no access paths needed (pp. 668–669).
- J2 index-based nested-loop join: loop over R and use an index or hash key on S.B to fetch matches (p. 669).
- J3 sort-merge join: scan both sorted files concurrently; sort them first with external sorting if needed. Each file is scanned once unless both A and B are nonkey. A variant uses secondary indexes on both attributes, but may be inefficient since records are scattered (p. 669, Figure 18.3a).
- J4 partition-hash join (hash-join): hash the smaller file into partitions (partitioning phase), then hash the other file with the same function to probe the matching bucket (probing phase) (p. 669).
- In practice J1–J4 access whole disk blocks, and the number of blocks read at once depends on the available buffers (p. 669).

#### 18.4.2 How Buffer Space and Choice of Outer-Loop File Affect Performance of Nested-Loop Join

- With nB buffers: nB − 2 for the outer file, 1 for the inner file, 1 for the result (p. 672).
- EMPLOYEE (bE = 2,000) vs DEPARTMENT (bD = 10), nB = 7: 6,000 vs 4,010 block reads. Use the file with fewer blocks as the outer loop (pp. 672–673).
- Add bRES writes for the result file; the same holds for all later join formulas (p. 673).
- Two result buffers allow double buffering (p. 672, footnote 12).

#### 18.4.3 How the Join Selection Factor Affects Join Performance

- The join selection factor is the fraction of records in one file that join with records in the other, for a given equijoin condition. It is different from join selectivity (Chapter 19) (p. 673, footnote 13).
- OP7 with J2: looping over EMPLOYEE costs 20,000 block accesses; looping over DEPARTMENT costs 260 (p. 673).
- For J2, put the smaller file, or the file with a match for every record (high join selection factor), in the single loop. An index can also be created specifically for the join (p. 673).
- J3 on already sorted files: one pass each, bE + bD = 2,010. With sorting: bE + bD + bE·log₂bE + bD·log₂bD (p. 674).

#### 18.4.4 General Case for Partition-Hash Join

- If the smaller file's hash table fits in memory the method is straightforward; otherwise partitions go to disk (p. 674).
- Partitioning phase: both files are split into M partitions with the same hash function on the join attributes, so Ri only needs to be joined with Si. Needs at least M + 1 buffers; two iterations, one per file (p. 674).
- Joining (probing) phase: M iterations, one per pair (Ri, Si). Needs at least (blocks of the smaller partition) + 2 buffers. An in-memory hash table with a different hash function speeds probing (pp. 674–675).
- Cost ≈ 3·(bR + bS) + bRES. The main difficulty is a uniform hash function; skew can make partitions too large for memory (p. 675).
- If nB > bR + 2 for the smaller file R, no partitioning is needed; cost is bR + bS + bRES (for OP6: bD + bE + bRES) (p. 675).

#### 18.4.5 Hybrid Hash-Join

- The joining phase for one partition is folded into the partitioning phase (p. 675).
- With h(K) = K mod M and M < nB, when partitioning the smaller file (DEPARTMENT), partition 1 stays wholly in memory; other partitions get one buffer each and spill to disk (pp. 675–676).
- While partitioning the larger file (EMPLOYEE), records hashing to partition 1 are joined immediately; the rest are written to disk. The probing phase then needs only M − 1 iterations (p. 676).
- Goal: join as many records as possible during partitioning, saving their write and re-read (p. 676).

### 18.5 Algorithms for PROJECT and Set Operations

- Algebra π removes duplicates; SQL `SELECT Salary FROM EMPLOYEE` does not (10,000 tuples even with 80 distinct salaries). SQL removes duplicates only with DISTINCT (p. 676).
- If the attribute list includes a key of R, the result has as many tuples as R. Otherwise duplicates are removed by sorting (duplicates become consecutive, Figure 18.3b) or by hashing into in-memory buckets (p. 676).
- CARTESIAN PRODUCT R × S yields n·m records with j + k attributes, so it should be replaced by joins during optimization (p. 677).
- UNION, INTERSECTION and SET DIFFERENCE apply to union-compatible relations and are usually implemented by sort-merge: sort both on the same attributes, then one scan each (Figure 18.3c–e) (p. 677).
- Hashing alternative: hash R into buckets, then probe with S. For ∪ do not insert duplicates; for ∩ output S records found in the bucket; for R − S remove the found record from the bucket (p. 677).

#### 18.5.1 Use of Anti-Join for SET DIFFERENCE (or EXCEPT or MINUS in SQL)

- `SELECT Dnumber FROM DEPARTMENT MINUS SELECT Dno FROM EMPLOYEE` (departments without employees) becomes `SELECT DISTINCT DEPARTMENT.Dnumber ... WHERE DEPARTMENT.Dnumber A= EMPLOYEE.Dno` (pp. 677–678).
- UNION, INTERSECT and EXCEPT work on sets; UNION ALL, INTERSECT ALL and EXCEPT ALL work on multisets (bags) (p. 678).
- `SELECT Dno FROM EMPLOYEE INTERSECT ALL SELECT Dnum FROM PROJECT` keeps duplicates (up to all 10,000 department numbers) and can be done with a semi-join `EMPLOYEE.Dno S= DEPARTMENT.Dnumber`. Without ALL, an extra duplicate-elimination step is needed (p. 678).

### 18.6 Implementing Aggregate Operations and Different Types of JOINs

#### 18.6.1 Implementing Aggregate Operations

- MIN, MAX, COUNT, AVERAGE, SUM on a whole table: table scan or a suitable index (p. 678).
- MAX(Salary) with an ascending B+-tree on Salary: follow the rightmost pointer from root to the rightmost leaf; MIN follows the leftmost pointers. No records need to be retrieved (pp. 678–679).
- AVERAGE and SUM can use the index only if it is dense, or if each entry stores the number of associated records. COUNT(*) on a whole relation can come straight from the catalog (p. 679).
- GROUP BY: partition the table by sorting or hashing on the grouping attributes, then compute the aggregate per group. A clustering index on the grouping attribute means the records are already grouped (p. 679).

#### 18.6.2 Implementing Different Types of JOINs

- Outer joins: modify nested-loop or single-loop join with the left relation as the outer loop; pad unmatched tuples with NULLs. Sort-merge and hash join can also be extended (pp. 679–680).
- Outer join is a combination of inner join and anti-join (p. 680).
- Algebraic alternative for the left outer join: (1) inner join into TEMP1, (2) TEMP2 ← π(EMPLOYEE) − π(TEMP1), (3) pad TEMP2 with NULL, (4) TEMP1 ∪ TEMP2. Step 3 can be folded into step 2 and the union needs no duplicate elimination because the operands are disjoint (p. 680).
- Inner join plus anti-join is preferred over that sequence, which stores and processes temporary tables several times (pp. 680–681).
- Right outer join becomes a left outer join by swapping operands. Full outer join is usually computed by extending sort-merge or hash join for unmatched tuples on both sides (p. 681).
- Semi-join and anti-join let the DBMS run a join variant instead of evaluating a subquery many times. Semi-join stops at the first match and selects the tuple; anti-join stops at the first match and rejects it. Both extend the J1–J4 algorithms (p. 681).
- Non-equi-join (theta-join with <, >, ≥, ≤, ≠): all join methods apply except hash-based ones (p. 681).

### 18.7 Combining Operations Using Pipelining

- Executing one operation at a time and storing each temporary result on disk is materialized evaluation; each materialized result adds to the cost (p. 681).
- Combining several operations into one algorithm and avoiding temporary files is pipelining or stream-based processing. Example: a JOIN with two input SELECTs and a final PROJECT run as one algorithm with two inputs and one output, instead of four temporary files (pp. 681–682).
- Query execution code is often generated dynamically. Benefits: no cost or delay for writing intermediate results, and result tuples can be produced early (p. 682).

#### 18.7.1 Iterators for Implementing Physical Operations

- An operation that outputs one tuple at a time is an iterator, in contrast to materialization (p. 682).
- Interface: Open(), Get_Next(), Close(). Many iterators can be active at once, passing tuples up the tree (pp. 682–683).
- Pipelining works if a tuple can be fully processed on arrival. If input must be examined in several passes it has to be materialized, Open() does most of the work, and the benefit is lost. Some operators do not fit the iterator interface (p. 683).
- Access methods (B+-tree or hash index lookups) can also be iterators (p. 683).

### 18.8 Parallel Algorithms for Query Processing

- Three architectures: shared-memory (common memory, contention as processors are added), shared-disk (own memory, all disks via network; SAN and NAS; contention for network bandwidth), and shared-nothing (own memory and disk, data shipped by messages), which is the most common (pp. 683–684).
- Goals: linear speed-up (time falls linearly with more processors and disks) and linear scale-up (constant performance as processors and disks grow in proportion to data) (p. 684).

#### 18.8.1 Operator-Level Parallelism

- Horizontal partitioning: round-robin (tuple i to disk i mod n), range partitioning (described by a range vector) and hash partitioning (tuple i to disk h(i)) (p. 684).
- Sorting: if range-partitioned on the sort attribute, sort each partition in parallel and concatenate; otherwise repartition by range, or use a parallel external sort-merge (p. 684).
- Selection: an equality or range condition on the range-partitioning attribute only touches the relevant partitions; otherwise run on all processors and merge (p. 685).
- Projection without duplicate elimination runs in parallel as data is read; duplicate elimination uses sorting (p. 685).
- Join: (a) equality-based partitioned join with the same range vector or hash function on the join attribute for R and S, avoiding skew; (b) inequality join with partitioning and replication, asymmetric (replicate small S to all partitions of R) or symmetric (n·m processors); (c) parallel partitioned hash join using h1 to route tuples to processors and h2 for local buckets (pp. 685–686).
- Aggregation: partition on the grouping attribute and aggregate locally. Set operations: partition both relations with the same hash function, redistributing if needed (p. 686).

#### 18.8.2 Intraquery Parallelism

- Use a parallel algorithm per operation, and also run independent operations of the operator tree on separate processors (p. 687).
- Feeding output tuple by tuple into another operator gives pipelined parallelism. An operator that produces nothing until it has consumed all input blocks the pipelining (p. 687).

#### 18.8.3 Interquery Parallelism

- Running multiple queries in parallel. Hard in shared-nothing and shared-disk systems: locking, logging, cache coherency and concurrency control must be coordinated (p. 687).
- Goal is scale-up of the query/transaction rate. Shared-memory systems achieve it most easily. Shared-disk has more general applicability because data need not be partitioned (p. 687).

### 18.9 Summary

- Recaps the chapter: SQL to algebra, semi-join and anti-join, external sorting, selection methods and selectivity, the four join algorithms and the factors affecting them, hybrid hash join, projection, set operations, aggregation, outer/semi/anti/non-equi joins, pipelining and iterators, and parallel architectures with operator, intraquery and interquery parallelism (p. 688).

## Key terms

| Term | Meaning |
|---|---|
| Scanner | Identifies query tokens: SQL keywords, attribute names, relation names (p. 655). |
| Parser | Checks that the query follows the syntax rules of the query language (p. 655). |
| Validation | Checks that attribute and relation names are valid and meaningful in the schema (p. 655). |
| Query tree / query graph | Internal representation of a query; the graph is generally a DAG (p. 655). |
| Query execution plan | The chosen execution strategy for retrieving the query result (p. 655). |
| Code generation | The query code generator produces code to execute the plan (p. 655). |
| Interpreted vs compiled mode | Code executed directly, or stored and executed later whenever needed (p. 656). |
| Query block | One SELECT-FROM-WHERE (plus GROUP BY/HAVING); the unit of translation and optimization (p. 657). |
| External sorting | Sorting files too large for main memory (p. 661). |
| Sort-merge strategy | Sort small runs, then merge them into ever larger sorted subfiles (p. 661). |
| Run | A sorted subfile produced in the sorting phase or by a merge (p. 661). |
| Sorting phase | Runs that fit in the buffers are read, sorted internally and written back; nR = ⌈b/nB⌉ (p. 661). |
| Merging phase | Sorted runs are merged in one or more merge passes, each with one or more merge steps (p. 661). |
| Degree of merging dM | Number of runs merged per merge step; min(nB − 1, nR) (p. 661). |
| Number of passes | Merge passes needed: ⌈log_dM(nR)⌉ (p. 661). |
| File scan / index scan | Search over the records of a file; called an index scan when it uses an index (p. 663). |
| Conjunctive / disjunctive selection | Simple conditions combined with AND / with OR (pp. 665–666). |
| Selectivity sl | Fraction of records satisfying a condition, between 0 and 1 (p. 667). |
| J1 nested-loop join | For each outer record, read every inner record and test the join condition (pp. 668–669). |
| Block nested-loop | J1 executed over disk blocks, also called nested-block join (p. 669, footnote 11). |
| J2 index-based nested-loop join | Loop over one file; use an index or hash key on the other's join attribute (p. 669). |
| J3 sort-merge join | Scan both files sorted on the join attributes concurrently (p. 669). |
| J4 partition-hash join | Hash both files on the join attribute into partitions, then join matching partitions (p. 669). |
| Partitioning phase | Records of a file are hashed into partitions (buckets) (pp. 669, 674). |
| Probing phase | Records of the other file probe the matching partition; also called the joining phase (pp. 669, 674). |
| Hybrid hash join | Partition-hash variant that joins the first, memory-resident partition during partitioning (p. 675). |
| Join selection factor | Fraction of a file's records that join with records of the other file (p. 673). |
| Semi-join | Returns a left row at its first match; used to unnest EXISTS, IN, ANY (p. 659). |
| Anti-join | Returns a left row only if it has no match; used to unnest NOT EXISTS, NOT IN, ALL (p. 660). |
| Materialization | Storing each temporary result and passing it to the next operator (p. 681). |
| Pipelining | Combining operations so tuples stream between them without temporary files (p. 682). |
| Iterator | Operator implementation producing one tuple at a time via Open/Get_Next/Close (p. 682). |

## Highlights — must know

### Typical steps when processing a high-level query (Figure 18.1, p. 656)

```text
1. Query in a high-level language (e.g. SQL)
2. Scanning, parsing and validating      -> intermediate form of query (query tree / graph)
3. Query optimizer                       -> execution plan
4. Query code generator                  -> code to execute the query
       code executed directly            (interpreted mode)
       code stored and executed later    (compiled mode)
5. Runtime database processor            -> result of query (or a runtime error message)
```

### External sorting (Section 18.2, Figure 18.2, pp. 661–663)

Algorithm 18.1 is printed in this edition as Figure 18.2, "Outline of the sort-merge algorithm for external sorting" (p. 662):

```text
i ← 1;  j ← b;  k ← nB;  m ← ⌈j/k⌉          {b = file blocks, nB = buffers, m = number of runs}
{Sorting phase}
while (i ≤ m) do {
    read next k blocks (or the remaining blocks) into the buffer;
    sort the records in the buffer and write as a temporary subfile;
    i ← i + 1 }
{Merging phase: merge subfiles until only 1 remains}
i ← 1;  p ← ⌈log_{k−1} m⌉;  j ← m            {p = number of merge passes}
while (i ≤ p) do {
    n ← 1;  q ← ⌈j/(k−1)⌉                    {subfiles to write in this pass}
    while (n ≤ q) do {
        read next k−1 subfiles (or the remaining ones) one block at a time;
        merge and write as new subfile one block at a time;
        n ← n + 1 }
    j ← q;  i ← i + 1 }
```

Formulas (pp. 661–663):

```text
nR = ⌈b / nB⌉                      initial runs, each of nB blocks (last may be smaller)
dM = min(nB − 1, nR)               one buffer per input run + one output buffer
merge passes = ⌈log_dM(nR)⌉
cost ≈ 2b + 2b · log_dM(nR)        2b for the sorting phase (read + write each block),
                                   2b per merge pass (each pass reads and writes ~b blocks)
minimum nB = 3  ⇒  dM = 2, nR = ⌈b/3⌉
worst case    = 2b + 2b · log₂(nR)
```

The book's example (p. 661):

```text
b = 1,024 blocks, nB = 5 buffers
nR = ⌈1024/5⌉ = 205 runs of 5 blocks (the last run has only 4 blocks)
dM = min(5 − 1, 205) = 4            (four-way merging)
pass 1: 205 → 52    pass 2: 52 → 13    pass 3: 13 → 4    pass 4: 4 → 1
four merge passes  (= ⌈log₄ 205⌉)
```

Plugging the example into the cost formula (not computed in the book) gives 2·1024 + 2·1024·4 = 10,240 block accesses.

### SELECT algorithms (Section 18.3.1, pp. 663–665)

| Method | When it applies | Notes |
|---|---|---|
| S1 Linear search | Any file, any condition | Brute force: read every block, test every record. |
| S2 Binary search | Equality on a key attribute on which the file is ordered | e.g. OP1 if Ssn is the ordering attribute. |
| S3a Primary index | Equality on a key with a primary index | Retrieves at most one record. |
| S3b Hash key | Equality on a key with a hash key | Retrieves at most one record. |
| S4 Primary index, multiple records | >, ≥, <, ≤ on a key with a primary index | Find Dnumber = 5, then all following (or preceding) records. |
| S5 Clustering index | Equality on a nonkey attribute with a clustering index | e.g. Dno = 5 in OP3. |
| S6 Secondary (B+-tree) index | Equality (one record if key, many if nonkey) and >, ≥, <, ≤ | Range queries walk the ordered leaf entries. |
| S7a Bitmap index | Attribute in a set of values, e.g. Dno IN (3, 27, 49) | OR the bitmaps of the values. |
| S7b Functional index | Condition on an expression with a matching functional index | e.g. index on Salary + Salary·Commission_pct. |

Conjunctive selection (Section 18.3.2, pp. 665–666). The book labels these S8–S10:

```text
S8  Individual index: use one condition that has an access path (S2–S6) to retrieve
    records, then test each record against the remaining conditions.
S9  Composite index: two or more equality conditions on attributes covered by a
    composite index or hash structure, e.g. (Essn, Pno) on WORKS_ON for OP5.
S10 Intersection of record pointers: secondary indexes with record pointers on several
    attributes; intersect the record-pointer sets, fetch those records, then test any
    conditions without an index. Bitmaps are AND-ed the same way.
```

Disjunctive selection (Section 18.3.3, p. 666): the result is the union of the per-condition results. One condition without an access path forces S1. Otherwise retrieve records or record ids per condition and union them, removing duplicates.

Selectivity estimates (pp. 667–668), assuming uniform distribution:

```text
equality on a key attribute:           sl = 1 / |r(R)|
equality on a nonkey with i values:    sl = (|r(R)|/i) / |r(R)| = 1/i
range A ≥ v:                           sl = 0                                   if v > max(A,R)
                                       sl = (max(A,R) − v) / (max(A,R) − min(A,R))
estimated matching records = |r(R)| · sl
```

The condition with the smallest estimate is the most desirable to apply first.

### JOIN algorithms (Section 18.4, pp. 668–676)

J1 nested-loop join (pp. 668–669, 672):

```text
for each block of the outer file R (read nB − 2 blocks at a time):
    for each block of the inner file S (1 buffer):
        for each pair of records t in R-blocks, s in S-block:
            if t[A] = s[B] then append <t, s> to the result buffer (1 buffer);
            when the result buffer fills, write it to the result file
```

```text
cost (reads) = b_outer + ⌈b_outer / (nB − 2)⌉ · b_inner        + bRES writes for the result
```

The book's worked example, OP6 EMPLOYEE ⋈ DEPARTMENT, nB = 7, rD = 50, bD = 10, rE = 6,000, bE = 2,000 (pp. 672–673):

```text
EMPLOYEE outer:   bE + ⌈bE/(nB − 2)⌉ · bD = 2000 + ⌈2000/5⌉ · 10 = 6000 block reads
DEPARTMENT outer: bD + ⌈bD/(nB − 2)⌉ · bE = 10 + ⌈10/5⌉ · 2000  = 4010 block reads
⇒ use the file with fewer blocks as the outer-loop file; add bRES for writing the result.
```

J2 index-based nested-loop join and the join selection factor, OP7 DEPARTMENT ⋈_{Mgr_ssn=Ssn} EMPLOYEE, secondary indexes with x_Ssn = 4, x_Mgr_ssn = 2 (p. 673):

```text
loop over EMPLOYEE, probe Mgr_ssn index:  bE + rE · (x_Mgr_ssn + 1) = 2000 + 6000 · 3 = 20,000
loop over DEPARTMENT, probe Ssn index:    bD + rD · (x_Ssn + 1)     = 10 + 50 · 5    = 260
join selection factor: DEPARTMENT = 1 (every record joins), EMPLOYEE = 50/6000 ≈ 0.008
⇒ loop over the smaller file or the file with the high join selection factor.
```

J3 sort-merge join (Figure 18.3a, pp. 669–670, 674):

```text
sort R on A; sort S on B; i ← 1; j ← 1
while i ≤ n and j ≤ m:
    if   R(i)[A] > S(j)[B]: j ← j + 1
    elif R(i)[A] < S(j)[B]: i ← i + 1
    else: output <R(i), S(j)>;
          output <R(i), S(l)> for following l with S(l)[B] = R(i)[A];
          output <R(k), S(j)> for following k with R(k)[A] = S(j)[B];
          i ← k; j ← l
```

```text
files already sorted:  bE + bD = 2000 + 10 = 2010 block accesses (OP6 or OP7)
files must be sorted:  bE + bD + bE·log₂(bE) + bD·log₂(bD)    (rough sort cost b·log₂ b)
```

J4 partition-hash join (pp. 669, 674–675):

```text
Partitioning phase (needs ≥ M + 1 buffers):
    hash every record of R on A into partitions R1..RM (one buffer each + one input buffer);
    hash every record of S on B into partitions S1..SM with the same function;
    flush full partition buffers to disk subfiles.
Probing (joining) phase, M iterations (needs ≥ blocks of smaller partition + 2 buffers):
    for i = 1..M: load Ri into memory (often as a hash table with a different hash function);
                  read Si one block at a time and probe Ri; write matches to the result.
```

```text
cost ≈ 3 · (bR + bS) + bRES      read + write each block while partitioning, read again to probe
if nB > bR + 2 (R the smaller file): no partitioning, cost = bR + bS + bRES
```

Hybrid hash join (pp. 675–676): with h(K) = K mod M, M < nB, keep partition 1 of the smaller file entirely in memory and give other partitions one buffer each. Records of the larger file that hash to partition 1 are joined at once. Only M − 1 partition pairs remain on disk, so the probing phase needs M − 1 iterations, saving the write and re-read of partition 1.

### PROJECT, set operations, aggregates, outer joins, semi-/anti-joins (pp. 676–681)

```text
PROJECT π_L(R):
    build T′ with t[L] for every t in R
    if L includes a key of R: T ← T′
    else: sort T′ (or hash it) and drop consecutive duplicates
UNION R ∪ S (sorted on the same attributes): merge, keep one copy when R(i) = S(j)
INTERSECTION R ∩ S: merge, output only tuples present in both
DIFFERENCE R − S: merge, output R(i) only when it has no equal S(j)
Hash variants: build buckets from R, probe with S (skip / output / delete on a match)
```

- R × S is expensive (n·m records of j + k attributes) and should be replaced by joins (p. 677).
- MINUS is mapped to an anti-join; INTERSECT ALL can be computed as a semi-join (pp. 677–678).
- MAX/MIN via the rightmost/leftmost path of a B+-tree; SUM/AVERAGE via a dense index; COUNT(*) from the catalog; GROUP BY via sorting or hashing on the grouping attributes, or free if a clustering index exists (pp. 678–679).
- Left outer join: left relation as the outer loop, NULL-pad unmatched tuples. Equivalent to inner join plus anti-join, which beats the four-step algebraic sequence (pp. 679–681).
- Semi-join and anti-join stop at the first match and extend the J1–J4 algorithms. Hash-based methods cannot handle non-equi-joins (p. 681).

### Pipelining vs materialization (Section 18.7, pp. 681–683)

| | Materialized evaluation | Pipelined (stream-based) evaluation |
|---|---|---|
| Intermediate results | Written to disk as temporary files, read back by the next operator | Passed tuple by tuple to the next operator |
| Cost | Extra writes and reads per temporary result | Avoids the intermediate writes |
| First result | Only after the preceding operators finish | Early, while other operators are still running |
| Implementation | Whole relations produced per operator | Iterators: Open(), Get_Next(), Close() |
| Limitation | — | Operators that need several passes over their input must materialize it |

## Illustrations

External sort-merge for the book's example (b = 1,024, nB = 5, dM = 4), p. 661:

```text
Sorting phase:  [5][5][5][5] [5][5][5][5] ... [5][5][5][4]        205 runs (last = 4 blocks)
                 \  |  |  /   \  |  |  /         \  |  |  /
Pass 1:            [20]         [20]      ...       [..]          52 runs
                      \    \    /    /
Pass 2:                    [80]           ...                     13 runs
                              \   \   /   /
Pass 3:                          [320]    ...                      4 runs
                                \    \    /    /
Pass 4:                           [1024 sorted]                    1 run
Each merge step: 4 input buffers (one block per run) + 1 output buffer = nB = 5
```

Nested-loop join buffer allocation with nB buffers, p. 672:

```text
                    main memory: nB buffers
 +--------------------------------------------------------------+
 |  outer file R: nB − 2 blocks  | inner S: 1 block | result: 1 |
 |  [R][R][R] ... [R]            |       [S]        |    [T]    |
 +--------------------------------------------------------------+
        ^ loaded ⌈bR/(nB−2)⌉ times     ^ whole S read      | flushed when full
        | (each R block read once)       once per R chunk  v
     disk: R                          disk: S           disk: result file (bRES)
```

Partition-hash join, partitioning then probing, pp. 674–675:

```text
PARTITIONING PHASE (M + 1 buffers)          PROBING PHASE (M iterations)
  R --input buffer--> h(A)                  for i = 1..M:
           +--> [R1 buf] --> disk R1          +------------------------+
           +--> [R2 buf] --> disk R2          | Ri in memory           |
           +--> ...                           | (hash table, h2 ≠ h)   |
           +--> [RM buf] --> disk RM          +------------------------+
  S --input buffer--> h(B)                        ^ probe
           +--> [S1 buf] --> disk S1          Si read one block at a time
           +--> ...                               |
           +--> [SM buf] --> disk SM              v
                                              result buffer --> result file
  cost: read + write R and S = 2(bR + bS)    cost: read R and S again = bR + bS
                                     total ≈ 3(bR + bS) + bRES
```

## IV1351 notes

These are course notes from IV1351 Lecture 8 and graded Quiz 5, kept separate from the book's text above.

External m-way merge sort with nB working-memory pages:

```text
sort phase:  ⌈b / nB⌉ runs of nB pages
each merge pass merges nB − 1 runs (one buffer is the output)
```

Graded Quiz 5 Q5, b = 5322, nB = 5:

```text
sort phase: 1065 runs of 5 pages
merge 1  →  267 runs of 20 pages
merge 2  →   67 runs of 80 pages
merge 3  →   17 runs of 320 pages
merge 4  →    5 runs of 1280 pages, the last run 202 pages
```

The same rule continues 5 → 2 → 1 run, consistent with ⌈log₄ 1065⌉ = 6 merge passes in total (this continuation is derived, not part of the graded answer).

Block nested-loop join cost, with M memory pages:

```text
cost = b_outer + ⌈b_outer / (M − 2)⌉ · b_inner
```

Graded Quiz 5 Q6, M = 12, B_R = 3600, B_S = 200:

```text
R outer:  3600 + ⌈3600/10⌉ · 200 = 3600 + 360 · 200 = 75,600
S outer:   200 + ⌈200/10⌉ · 3600 =  200 +  20 · 3600 = 72,200   ← cheaper: smaller relation outside
```

The simpler formula b_outer + b_outer · b_inner was marked wrong. The course formula also leaves out the book's bRES term for writing the result.

Partition hash join cost for the same numbers:

```text
3 · (B_R + B_S) = 3 · (3600 + 200) = 11,400
```

If the smaller relation fits entirely in memory, block nested-loop join reads each relation once and is preferable to partition hash or sort-merge (non-graded Quiz 5). This matches the book's remark that no partitioning is needed when nB > bR + 2 (p. 675).

## Common pitfalls

- Using nB instead of nB − 1 as the degree of merging. One buffer is always reserved for the merge output, so dM = min(nB − 1, nR).
- Forgetting the ceiling on the number of runs and passes. 205 runs with dM = 4 need four passes, not log₄ 205 ≈ 3.84.
- Counting only reads for external sorting. Every pass both reads and writes the file, hence 2b per pass.
- Choosing the larger file as the outer loop in J1. The inner file is reread once per chunk of nB − 2 outer blocks, so the smaller file belongs outside (4,010 vs 6,000 in the book).
- For J2, looping over the file with the low join selection factor. Probing an index for 6,000 employees who mostly manage nothing costs 20,000 accesses vs 260.
- Dropping the bRES term when the question asks for the book's total cost, or adding it when the course formula is expected.
- Assuming a disjunctive selection can use one index. If any OR-ed condition lacks an access path, a linear search is required.
- Applying hash join to inequality (theta) joins. Hash-based algorithms only work for equijoins.

## Self-check

1. What happens in scanning, parsing and validation, and what is produced next?
2. With b = 1,024 and nB = 5, how many initial runs, what dM and how many merge passes?
3. Why does the minimum buffer count nB = 3 give the worst-case external sort?
4. In the nested-loop join with nB buffers, how are they allocated, and which file should be outer?
5. What is the join selection factor and how does it guide the choice of loop file in J2?
6. Why does partition-hash join cost about 3(bR + bS), and when can partitioning be skipped?
7. What does hybrid hash join save compared with the general partition-hash join?
8. Which subqueries are unnested with a semi-join and which with an anti-join?

<details><summary>Answers</summary>

1. The scanner finds tokens, the parser checks the grammar, validation checks names against the schema. An internal query tree or query graph is produced, which the optimizer turns into an execution plan (p. 655).
2. nR = ⌈1024/5⌉ = 205 runs, dM = 4, and ⌈log₄ 205⌉ = 4 passes (205 → 52 → 13 → 4 → 1) (p. 661).
3. nB = 3 gives dM = 2 (two-way merging), the most merge passes: 2b + 2b·log₂(nR) (p. 663).
4. nB − 2 for the outer file, 1 for the inner file, 1 for the result. The file with fewer blocks should be outer (pp. 672–673).
5. The fraction of a file's records that join with the other file. Loop over the smaller file or the one with the high factor (DEPARTMENT, factor 1: 260 vs 20,000 accesses) (p. 673).
6. Each block is read and written once during partitioning and read again during probing, plus bRES. If nB > bR + 2 for the smaller file, the join runs in memory at bR + bS + bRES (p. 675).
7. The first partition of the smaller file stays in memory and is joined while the larger file is partitioned, so that partition is never written and reread; probing needs M − 1 iterations (p. 676).
8. Semi-join: EXISTS, IN, ANY. Anti-join: NOT EXISTS, NOT IN, ALL (pp. 659–660).

</details>
