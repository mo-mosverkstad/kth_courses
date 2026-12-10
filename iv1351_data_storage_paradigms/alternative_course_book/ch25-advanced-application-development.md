# Chapter 25 — Advanced Application Development

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Nine: Advanced Topics · pp. 1209–1248
> **IV1351 relevance:** **Supporting.** Performance tuning (bottlenecks, indices, materialized views, schema tuning, set-oriented updates), benchmarks (TPC), and application testing; background for Project 3 performance work.
> **Main course book:** Elmasri & Navathe [Ch 17](../course_book/ch17-indexing-and-physical-design.md) (§17.6.3 tuning indexes, §17.7 physical database design) and [Ch 19](../course_book/ch19-query-optimization.md) (§19.2.2 subquery decorrelation, §19.2.4 materialized views). Concurrency-related tuning connects to [Ch 20](../course_book/ch20-transaction-processing-concepts.md) and [Ch 21](../course_book/ch21-concurrency-control-techniques.md).

## At a glance

- **Performance tuning** means finding and eliminating **bottlenecks** and adding hardware such as memory or disks. Applications often turn out slower than designed once built (p. 1209).
- Tuning works at **three levels**: schema and queries (developer-controlled, fairly system independent), database-system parameters (buffer size, checkpoint interval), and hardware (SSDs, more disks, RAID, memory, CPUs). The levels interact, so they must be considered together (p. 1214).
- **Physical-schema tuning** (indices, materialized views, horizontal partitioning) is the **least disruptive** kind because it does not touch application code. Commercial tools recommend it from the **workload** (pp. 1214–1218).
- **Query tuning**: check the plan with `explain`, refresh statistics with `analyze`, add indices, decorrelate nested subqueries, and **replace many small queries by one set-oriented query** (or JDBC batch update, stored procedures, bulk load, `merge`) (pp. 1219–1223).
- **Transaction tuning**: snapshot isolation against read-write contention; non-two-phase sequence counters (`create sequence`, `identity`, `serial`) against write-write **hot spots**; minibatch transactions and lock escalation for long transactions (pp. 1224–1227).
- **Hardware tuning** is driven by random I/O rate, not capacity. The break-even formula behind the **five-minute rule** gives about **4 hours** for 4-KB pages on hard disk as of 2018, about **7 minutes** for SSD, and "once a day" for keeping a page on SSD instead of hard disk. RAID 5 costs r + 4w I/Os against r + 2w for RAID 1 (pp. 1227–1230).
- **Benchmarks** must be combined by the **harmonic mean** of throughputs, not the arithmetic mean. The **TPC** family (TPC-C, TPC-E for OLTP; TPC-H, TPC-DS for decision support) measures TPS or queries per hour plus **price/performance**, under audit (pp. 1230–1234).
- The rest of the chapter covers **testing** (regression tests, mutants, test-database generation, obfuscation), **legacy migration** (wrappers, reverse engineering, big-bang vs chicken-little), **standards** (SQL versions, ODBC/JDBC/XA/OLE-DB, ODMG/JDO/ORM), and **LDAP directories** (DNs, DIT, queries, referrals) (pp. 1234–1243).

## Section by section

### Chapter introduction

- Chapters 6–9 showed how to design and build an application. A built application often runs slower than wanted or handles fewer transactions per second than required, which ranges from user dissatisfaction to an unusable system (p. 1209).
- Performance tuning finds and eliminates bottlenecks and adds hardware. Some steps are for the application developer, others for the database administrator (p. 1209).
- Benchmarks are standardized task sets that characterize database performance and give a rough idea of hardware and software needs even before an application is built (p. 1209).
- Testing needs generated database states and inputs and a check that outputs match expectations. Legacy systems are outdated but often mission critical; the chapter covers interfacing with them and migrating away (p. 1209).
- Standards matter because applications must communicate. Directory systems store user information and are used to authenticate users and find user categories such as student or instructor (pp. 1209–1210).

### 25.1 Performance Tuning

- Tuning adjusts parameters and design choices for a specific application. Schema and transaction design, database parameters such as buffer sizes, and hardware such as number of disks all affect performance and can all be adjusted (p. 1210).

**25.1.1 Motivation for Tuning**

Four real-world cases (pp. 1210–1211):

| Symptom | Cause found | Fix |
|---|---|---|
| Web delays and time-outs; CPU very high, disk and network negligible | A simple lookup on a large relation used a full relation scan | Add an index on the lookup attribute; the key problem "vanished immediately" |
| One query very slow | Unnecessarily complicated query with nested subqueries; optimizer chose a bad plan (seen in the plan) | Rewrite with joins, i.e. **decorrelate**; execution time greatly reduced |
| Application slow | Fetched many rows and issued **another query per row** | Replace with a single query fetching all data; an **order of magnitude** faster |
| Fine under light test load, stopped working under real load | JDBC connections were not closed; the database's connection limit was reached | Close connections (a bug fix, but common). **Connection pooling** is the related tuning step |

- In several cases the problem did not show up in testing, because the test database was much smaller or the test load (number of concurrent users) much lighter. **Performance testing must use realistic database sizes and realistic load** (p. 1211).

**25.1.2 Location of Bottlenecks**

- Performance is usually limited by one or a few components, the **bottlenecks**. If a program spends 80 percent of its time in a small loop and 20 percent elsewhere, speeding up the rest gives at most 20 percent, while speeding up the loop can give nearly 80 percent in the best case (p. 1211).
- Find the bottleneck first, then eliminate it. Removing one may expose another. In a **well-balanced system no single component is the bottleneck**; with a bottleneck, the other components are underutilized and could have been cheaper (p. 1211).
- Database query execution involves CPU, disk I/O and network. First use OS monitoring tools for CPU, disk and network usage; then monitor the database itself, e.g. which queries or **query templates** use the most resources, and whether there is **lock contention** (pp. 1211–1212).
- **Note 25.1 — Database performance monitoring tools** (p. 1212): PostgreSQL views `pg_stat_statements` and `pgpgrowlocks` (resource use of statements, lock contention); MySQL `show processinfo` (as printed); SQL Server stored procedures `sp_monitor`, `sp_who`, `sp_lock`; Oracle's SQL Tuning Guide describes similar views.
- Fixes discussed in the chapter: add indices or materialized views, rewrite queries, rewrite applications, add hardware (p. 1212).
- **Database as a queueing system.** A transaction requests services: entry into a server process, disk reads, CPU cycles, locks. Each service has a queue, and small transactions may spend most of their time waiting, especially in disk I/O queues. Each lockable item has its own queue in the concurrency-control manager. The disk manager may have one queue or one per disk. A **transaction queue** controls admission when requests exceed the allowed number of concurrent execution tasks (p. 1212, Figure 25.1 p. 1213).
- Bottlenecks show up as **long queues**, equivalently **high utilization**, for a service. Perfectly uniform arrivals would never wait, but real arrivals are random (p. 1212).
- With uniformly random arrivals, queue length (and waiting time) "goes up exponentially with utilization" and rises sharply near 100 percent. **Rule of thumb: about 70 percent utilization is good; above 90 percent is excessive** (p. 1213).

**25.1.3 Tuning Levels**

- Above the database (application dependent, not the focus): profile and rewrite CPU-heavy code, tune application-server parameters (including memory), run several application servers behind a **load balancer** that routes a given source to the same server for session continuity, connection pooling (Section 9.7.1), and Ajax/JavaScript interfaces (Section 9.5.1.3) (pp. 1213–1214).
- Database tuning has three levels (p. 1214):
  1. **Highest: schema and queries**, controlled by application developers: schema design, indices, transactions. Comparatively system independent.
  2. **Database-system parameters**, such as buffer size and checkpointing intervals; the set depends on the system. Well-designed systems tune as much as possible automatically, e.g. adjusting buffer size from page-fault rates.
  3. **Hardware**: replace hard disks with SSDs, add disks or use RAID if disk I/O is the bottleneck, add memory if the disk buffer is the bottleneck, more processors if CPU is.
- The levels interact: higher-level tuning can move the bottleneck from disk to CPU or back. **Order of work:** tune queries and the physical schema first, system parameters in parallel (if not automated), and then the logical schema and hardware if performance is still poor (p. 1214).

**25.1.4 Tuning of Physical Schema**

- Indices and materialized views are the **least disruptive** tuning since application code is unaffected (p. 1214).

**25.1.4.1 Tuning of Indices** (p. 1215)

- Queries are the bottleneck: create appropriate indices. Updates are the bottleneck: there may be too many indices; removing some may speed updates.
- Index type matters: hash, B+-tree, and write-optimized **LSM trees** (Section 24.2). Range queries favour B+-trees over hash; very high write load with low read load favours LSM trees.
- Only **one index per relation can be clustered** (the relation is stored sorted on it). Cluster the index that benefits the greatest number of queries and updates.
- Commercial **tuning wizards** use the **workload** (past queries and updates) to estimate the effect of indices and recommend them (Section 25.1.4.4).

**25.1.4.2 Using Materialized Views** (pp. 1215–1216)

- Materialized views speed up especially **aggregate** queries, e.g. total salary per department (Section 16.5).
- Costs: space, and more importantly **maintenance time**. **Immediate** maintenance updates the view inside the updating transaction, which runs slower. **Deferred** maintenance updates it later (when a query uses it, or periodically) and the view may be inconsistent meanwhile, but update transactions carry less burden.
- The DBA chooses the views and the maintenance policy. Manual selection (materialize frequent aggregates or joins) is tedious, and only the optimizer can estimate costs accurately, so manual choice becomes trial and error: materialize, run the workload, measure, repeat. Better: selection support integrated with the optimizer (Section 25.1.4.4).

**25.1.4.3 Horizontal Partitioning of Relation Schema** (pp. 1216–1217)

- Also useful in a centralized system. Example: a large relation with a date attribute where most operations touch recent months, partitioned per (year, month). A query with `date='2018-06-01'` only reads partitions that can contain such tuples.
- More importantly, indices can be **per partition**. A lookup on `ID` plus a date or date range only searches matching partitions' indices. Smaller indices mean faster lookup and faster insertion, and **the partition size never grows beyond some limit**, so such queries do not degrade over time.
- Cost: queries without a selection on the partitioning attribute must access every partition. Worth it if those queries are rare.
- Without built-in partitioning: replace r by physical relations r1, r2, …, rn and define the view r = r1 ∪ r2 ∪ … ∪ rn. If the optimizer knows each ri's defining predicate, it can rewrite a query with a selection on the partitioning attribute to use only the relevant ri. Indices must be created separately on each ri.

**25.1.4.4 Automated Tuning of Physical Design** (pp. 1217–1218)

- Tools suggest indices, materialized views and partitioning for parallel databases from the workload. The DBA can weight the importance of queries and, since tuning often happens on a small development database, specify the **expected database size and statistics**.
- Microsoft's Database Tuning Assistant allows **"what if"** questions: pick a view, and the optimizer estimates its effect on total workload cost and on individual query and update types.
- Implementation: enumerate alternatives and cost them with the optimizer over the workload. Steps:
  1. **Generate the workload** by recording queries and updates over a period.
  2. **Workload compression**: represent same-form updates or queries by one representative with a weight (number of occurrences); discard infrequent cheap queries; address the most expensive first.
  3. Use the optimizer to propose helpful indices and views, then search combinations. Exhaustive search is exponential, so **heuristics** reduce the space.
- **Greedy heuristic** (p. 1218): estimate the benefit of each candidate (optimizer cost estimation as a subroutine, maintenance cost included); pick the one with **maximum benefit** or **maximum benefit per unit space**; recompute the others' benefits; repeat until disk space for indices/views is exhausted or the maintenance cost of the remaining candidates exceeds their benefit to queries.
- Real tools add other techniques and also decide partitioning in parallel databases and physical storage mechanisms (p. 1218).
- **Note 25.2 — Tuning tools** (p. 1218): SQL Server's Database Engine Tuning Advisor and Oracle's SQL Tuning Advisor recommend indices, materialized views and partitioning for the DBA to accept. **Auto Tuning in Microsoft Azure SQL** creates and drops indices automatically. Risk: the optimizer may wrongly estimate a plan with a new index as cheaper and the query runs slower. **"Force last good plan"** monitors performance after a change and reverts to the old plan if it is still valid. Oracle also auto-tunes, e.g. whether to optimize a query for fetching the first few rows or all rows.

**25.1.5 Tuning of Queries**

- Performance can often be improved by rewriting queries or changing how the application issues them (p. 1219).

**25.1.5.1 Tuning of Query Plans** (pp. 1219–1220)

- Old optimizers were weak, so query formulation mattered a lot. Modern optimizers handle even badly written queries, but they still sometimes choose bad plans.
- **`explain`** shows the plan, the statistics used or computed, and the estimated cost of each part. Variants also execute the query and report actual tuple counts and times.
- **Incorrect statistics** are a frequent cause: if the optimizer thinks the join inputs are tiny, it may pick nested-loops join, which is very inefficient for large relations.
- Updating statistics on every update is too expensive, so systems update them periodically or on command. PostgreSQL and MySQL have **`analyze`** (MySQL: `analyze table`, footnote 1). `analyze instructor` recomputes statistics for `instructor`; `analyze` alone does all relations in PostgreSQL. **Run it after loading data or after many inserts/deletes.** Oracle and SQL Server track inserts and deletes and refresh statistics when the relation size changes by a significant fraction.
- **Missing indices** are another cause. Indices matter most for queries fetching a few rows from a large relation by a predicate, e.g. students in a department → index on `student.dept_name`. Join attributes are good candidates, e.g. `takes.ID` when joining `student` with `takes`. Primary-key indices are created automatically; the primary key of `takes` starts with `ID`, so it may serve that join.
- **Nested subqueries**: many optimizers handle them poorly. Without decorrelation (Section 16.4.4) a subquery runs repeatedly, causing much random I/O; decorrelation allows set-oriented joins. If the plan (Chapter 16) shows the optimizer failed to decorrelate, rewrite the query manually.

**25.1.5.2 Improving Set Orientation** (pp. 1220–1221)

- A query executed many times with different parameters pays communication overhead plus server processing each time. Example: a program loops over departments and runs

```sql
select sum(salary)
from instructor
where dept_name = ?
```

- Without a clustered index on `dept_name`, each call scans the relation; even with one, each value costs a random I/O. Instead run one query:

```sql
select dept_name, sum(salary)
from instructor
group by dept_name;
```

- This needs a **single scan** and a **single round of communication**; the client then steps through the result. Gains are large when `instructor` is large and there are many departments.
- **JDBC batch update** performs many inserts with one communication (Figure 25.2, p. 1221), reproduced as printed:

```java
PreparedStatement pStmt = conn.prepareStatement(
        "insert into instructor values(?,?,?,?)");
pStmt.setString(1, "88877");
pStmt.setString(2, "Perry");
pStmt.setInt(3, "Finance");
pStmt.setInt(4, 125000);
pStmt.addBatch( );
pStmt.setString(1, "88878");
pStmt.setString(2, "Thierry");
pStmt.setInt(3, "Physics");
pStmt.setInt(4, 100000);
pStmt.addBatch( );
pStmt.executeBatch( );
```

  The figure calls `setInt(3, …)` with a department-name string; parameter 3 (`dept_name`) is a string, so working code would use `setString(3, …)`.
- Only one round trip happens, when `executeBatch()` runs. Without batching (Figure 5.2) there are as many round trips as instructors. The database can also process the batch more efficiently than single-record inserts.
- **Stored procedures** cut communication and SQL compilation: queries are stored (possibly precompiled) at the server and clients invoke them (p. 1221).

**25.1.5.3 Tuning of Bulk Loads and Updates** (pp. 1221–1223)

- A **bulk load** done as separate `insert` statements is slow: each statement is parsed, and, more importantly, constraint checks and index updates per tuple cause many random I/Os. Done as one batch, checking and index maintenance are set oriented; **an order of magnitude or more** improvement is common.
- Systems provide **bulk import/export utilities** reading CSV or TSV text files, database-specific binary formats and XML. Names: PostgreSQL `pg_dump` / `pg_restore` (plus SQL `copy`), Oracle **SQL\*Loader**, DB2 `load`, SQL Server `bcp` (plus SQL `bulk insert`).
- **Bulk updates.** `funds_received(dept_name, amount)` holds funds per department (at most one tuple per department, for simplicity); add them to `department.budget`:

```sql
update department set budget = budget +
        (select amount
         from funds_received
         where funds_received.dept_name = department.dept_name)
    where exists(
        select *
        from funds_received
        where funds_received.dept_name = department.dept_name);
```

  The `where exists` restricts the update to departments with a matching tuple; the subquery in `set` computes the amount.
- The common pattern: a **master table** receives updates as a batch. SQL:2003 added **`merge`**:

```sql
merge into department as A
using (select *
       from funds_received) as F
     on (A.dept_name = F.dept_name)
when matched then
     update set budget = budget + F.amount;
```

- `when not matched then` permits inserts, e.g. a new department with a null building:

```sql
when not matched then
    insert values (F.dept_name, null, F.budget)
```

  (as printed; `funds_received` has `amount`, not `budget`). Footnote 2: inserting such tuples into an error relation would be better, but `merge` cannot do that. The clause is useful when a local relation is a copy of a master: matched records are updated old records, unmatched ones are new. Not all implementations support `merge` (p. 1223).

**25.1.6 Tuning of the Logical Schema** (pp. 1223–1224)

- **Vertical partitioning** within the chosen normal form (BCNF, 3NF): `course(course_id, title, dept_name, credits)` with key `course_id` can be split into

```
course_credit (course_id, credits)
course_title_dept (course_id, title, dept_name)
```

  Logically equivalent (since `course_id` is a key), different performance. If most accesses need only `course_id` and `credits`, the split is faster: `title` and `dept_name` are not fetched and more tuples fit in the buffer, especially if those attributes are large. If most accesses need both `dept_name` and `credits`, keep `course`: no join, less storage, `course_id` not replicated.
- **Column stores** (Section 13.6) take vertical partitioning to the limit, one file per attribute, without repeating the key (row i is entry i of each column). They suit data warehouses: less I/O, better cache use, better compression, CPU vector processing.
- **Denormalized relation**, e.g. the join of `instructor` and `department` with `dept_name`, `building`, `budget` repeated per instructor. Updates need more effort to stay consistent, but a frequent "instructor names with buildings" query is faster.
- **Materialized views give the same benefit** for some extra storage, and the **database, not the programmer, keeps the redundant data consistent**. So materialized views are preferable whenever supported.
- **Clustered file organization** (Section 13.3.3) stores records that match in a join on the same page, speeding the join without materializing it (p. 1224).

**25.1.7 Tuning of Concurrent Transactions** (pp. 1224–1227)

- Lock contention can hurt performance. Read-write contention is the more common case (pp. 1224–1225).
- **Read-write.** Bank example: small updates run continuously while a large statistics query scans a relation and may block all updates. Use **snapshot isolation** (Section 18.8) for large queries where available (Oracle, PostgreSQL, SQL Server). In SQL Server: `set transaction isolation level snapshot`. In Oracle and PostgreSQL, `serializable` has the same effect because they implement it with snapshot isolation (serializable snapshot isolation from PostgreSQL 9.1). Alternatives: run large queries in quiet periods (web sites may have none), or use a weaker level such as **read committed**, accepting results that are not guaranteed consistent if application semantics allow (p. 1225).
- **Write-write.** Very frequently updated items are **update hot spots**; they cause lock waits, and even under snapshot isolation frequent aborts from write-validation failures. Typical case: a **sequence counter** tuple read and incremented to assign unique IDs, locked two-phase (p. 1225).
- Releasing the counter lock early helps, but then the increment must **not be rolled back** on abort: if T1 increments, T2 increments, and T1 aborts, restoring or decrementing the counter would let a later transaction reuse T2's value (pp. 1225–1226).
- Databases provide sequence constructs with early, non-two-phase lock release and special undo handling. Standard: `create sequence counter1;`. Getting a value is not standardized: Oracle `counter1.nextval`, PostgreSQL `nextval('counter1')`, DB2 `nextval for counter1` (p. 1226).
- Alternative: the **`identity`** keyword on an integer attribute (usually the primary key) generates a new value when the insert leaves it unspecified, using a non-two-phase sequence internally. DB2 and SQL Server support it with varying syntax; PostgreSQL's **`serial`** type creates such a sequence transparently (p. 1226).
- Because sequence acquisition is not rolled back, **aborts leave gaps** (e.g. 1001 and 1003 but no 1002). Applications that forbid gaps (bill or receipt numbers) must not use these; a counter in an ordinary tuple locked two-phase has no gaps, because abort restores it and the next transaction gets the same number (p. 1226).
- **Long update transactions** can fill the system log (forcing rollback) and, with poor log design, block deletion of old log parts. Many systems limit updates per transaction. Splitting into **minibatch transactions** (e.g. a raise for every employee done per range of employee IDs) helps, with two cautions: concurrent updates may make the result differ from the single transaction, and after a failure some employees have the raise and others not, so the **remaining minibatches must be run as soon as the system recovers** (pp. 1226–1227).
- Long transactions can also **fill the lock table**. A single large scan gets a relation lock from the optimizer, but many small queries/updates collect many tuple locks. **Lock escalation** upgrades tuple locks to page or relation locks; with multiple-granularity locking (Section 18.3) the finer locks can then be dropped from the lock table. Without escalation, a transaction can explicitly take a relation lock (p. 1227).

**25.1.8 Tuning of Hardware** (pp. 1227–1230)

- Bottlenecks may be memory, I/O, CPU and network; the section covers memory and I/O. CPU count and model are chosen to meet requirements at acceptable cost; CPU and interconnect choice is outside database tuning (p. 1227).
- **Disk I/O rate.** A hard disk with about 10 ms access time and 25–100 MB/s transfer supports a little under **100 random 4-KB I/Os per second**. With **two I/Os per transaction**, one disk supports at most **50 transactions per second** (pp. 1227–1228).
- An SSD supports tens of thousands of random I/Os per second but costs more per unit capacity. For n transactions per second with two I/Os each, stripe data across at least **n/50 hard disks** (ignoring skew) or **n/5000 SSDs** if an SSD does 10,000 random I/Os per second. The limit is **access speed (disk-arm movement), not capacity** (p. 1228).
- Memory reduces I/O. If all data are in memory there is no disk I/O except writes. Cache frequently used data; caching rarely used data wastes expensive memory (p. 1228).
- **Break-even (five-minute rule) computation**, formulas in Highlights. Results (pp. 1228–1229):
  - 2018 prices ($50 for a 1-TB disk, $80 for 16 GB memory), 4-KB random pages on hard disk: **m ≈ 4 hours**. With 16-KB pages, **m ≈ 1 hour**.
  - 1980s/1990s values: **5 minutes** for 4-KB pages, hence the **five-minute rule**: cache data accessed more often than once in 5 minutes.
  - SSD (2018: about $500 for 800 GB, 67,000 random reads and 20,000 random writes per second), memory vs SSD: **about 7 minutes** for 4-KB pages.
  - Sequential access, 1 MB per read: **about 2.5 minutes** for hard disk, **1.6 seconds** for SSD, so caching sequential data rarely pays.
- These rules count only I/Os per second and ignore response time; some applications keep rarely used data in memory to meet response times below disk-access time (p. 1229).
- **Flash-as-buffer**: flash is a persistent buffer; each block has a permanent disk location but stays in flash while frequently used; when flash is full an infrequently used block is evicted and flushed to disk if updated. Rule of thumb: keep a 4-KB page on SSD instead of hard disk if it is accessed **more often than once a day**. The database cannot control placement in this setup (p. 1229).
- With direct access to both SSDs and disks, the DBA can map hot relations/indices to flash with a **tablespace** on flash. Finer-than-relation control needs database code changes (p. 1229).
- **RAID 1 vs RAID 5.** RAID 5 needs 2 reads and 2 writes per random write. For r random reads and w random writes per second: **RAID 5: r + 4w I/Os per second; RAID 1: r + 2w**. Divide by 100 I/Os per second per disk to get the number of disks. Often the (r + w)/100 disks (as printed) can hold two copies of all data anyway, so **RAID 1 needs fewer disks than RAID 5**. RAID 5 pays off only for very large storage with low (especially random) update rates (pp. 1229–1230).

**25.1.9 Performance Simulation** (p. 1230)

- A **performance-simulation model** tests performance before installation. Each service of Figure 25.1 (CPU, each disk, buffer, concurrency control) is modeled, often only by its **service time** (e.g. average disk-access time).
- Each service has a queue; a transaction is a series of requests served per policy (e.g. first come, first served). Services operate in parallel as in a real system.
- Experiments: vary arrival rates (behavior under load), vary service times (sensitivity), vary system parameters (tuning on the model).

### 25.2 Performance Benchmarks

- As servers standardize, performance differentiates vendors. **Performance benchmarks** are suites of tasks that quantify performance (p. 1230).

**25.2.1 Suites of Tasks** (p. 1231)

- Implementations vary, so one system may win one task and lose another; a single task is insufficient.
- **Combining numbers.** System A runs T1 at 99 TPS and T2 at 1 TPS; system B runs both at 50 TPS; the workload is an equal mix. The arithmetic averages are both 50, but 50 transactions of each type take A **about 50.5 seconds** and B **2 seconds**.
- Use **time to completion** for the workload: A takes 50.5/100 = **0.505 s per transaction**, B **0.02 s**. In throughput, A averages **1.98 TPS**, B **50 TPS**. With equally likely types, this is the **harmonic mean** of the throughputs: 1.98 for A, 50 for B, so **B is about 25 times faster**.

**25.2.2 Database-Application Classes** (pp. 1231–1232)

- **OLTP** needs high concurrency and fast commit processing; **decision support** (including OLAP) needs good query-evaluation algorithms and optimization. Some architectures target one (Teradata's parallel systems target decision support), others balance both.
- Applications mix the two, so the best system depends on the mix. Even the harmonic mean is unsafe when transactions **interfere**, e.g. a long decision-support transaction holding locks that block updates. **Use the harmonic mean only if transactions do not interfere.**

**25.2.3 The TPC Benchmarks** (pp. 1232–1234)

- The **Transaction Processing Performance Council (TPC)** defines the benchmarks in detail: relations, tuple sizes, and the **number of tuples as a multiple of the claimed transactions per second** (higher rates imply more accounts).
- Metric: **throughput in transactions per second (TPS)**, with **response time within bounds**. Cost is measured as **price per TPS**. Numbers may not be claimed without an **external audit**, including full ACID support (p. 1232).
- **TPC-A** (1989): bank teller withdrawal/deposit updating bank, teller and customer balances plus an audit-trail record, including terminal communication. **TPC-B**: TPC-A without users, communication and terminals, testing the back-end server and OS. Neither is used today (pp. 1232–1233).
- **TPC-C**: order entry (enter and deliver orders, record payments, check order status, monitor stock). Still widely used for OLTP (p. 1233).
- **TPC-E**: OLTP, modeled on a brokerage firm whose customers generate transactions and which interacts with financial markets (p. 1233).
- **TPC-D**: decision support (A, B, C must not be used for that). Sales/distribution schema with parts, suppliers, customers, orders. Relation sizes are ratios; **scale factor 1 = 1-GB database, scale factor 10 = 10 GB**. **17 SQL queries**, some with aggregation and nesting. Users found materialized views sped them up greatly, which suits known periodic reports but must count maintenance cost (p. 1233).
- **TPC-H** (H for ad hoc; the extraction shows a garbled symbol): refinement of TPC-D with the same schema, **22 queries, 16 from TPC-D**, plus "two updates, a set of inserts, and a set of deletes". It **prohibits materialized views and other redundant information** and **permits indices only on primary and foreign keys**, modeling queries not known in advance. **TPC-R** (reporting, no longer used) allowed materialized views (p. 1233).
- **TPC-DS**: follow-up to TPC-H; decision support for a retail product supplier with customers, orders, products and several sales channels (stores, online). Two schema subparts for ad hoc and reporting, a query workload and a data-maintenance workload (p. 1233).
- **Metrics for TPC-H and TPC-DS** (p. 1234): the **power test** runs queries and updates one at a time; 3600 / geometric mean of execution times gives queries per hour. The **throughput test** runs several streams in parallel, each executing all 22 queries, plus a parallel update stream; total run time gives queries per hour. **Composite queries-per-hour = √(power × throughput)**; **price/performance = system price / composite metric**.
- Others: **TPC-DI** (data integration), **TPCx-HS** (big data on Hadoop/Spark), **TPCx-IoT** (internet-of-things back ends) (p. 1234).

### 25.3 Other Issues in Application Development

- Two issues: testing and migration (p. 1234).

**25.3.1 Testing Applications** (pp. 1234–1235)

- A **test suite** is a collection of **test cases**. Programs change, and a bug introduced by a change is a **program regression**. Expected outputs are stored with each case; **regression testing** reruns every case after each change and checks the outputs.
- For database applications a test case is **a database state plus an input** to a specific interface.
- SQL bugs are subtle: a join r ⋈ s where a left outer join r ⟕ s was meant differs only if the test database has an r tuple with no matching s tuple. Small changes like this are **mutations**; a test case that gives different outputs for the intended query and the mutant **kills the mutant**. Suites should kill most common mutants (p. 1234).
- For updating test cases the expected output includes the **database state**. Test cases share a large common state, so after an update the **state must be restored**, or later tests fail spuriously (pp. 1234–1235).
- **Performance testing** needs a test database of real size: existing data, or generated data. Generators respect primary- and foreign-key constraints, can produce meaningful-looking values (real names), and can follow given distributions (e.g. most students 18–25, most faculty 25–65) (p. 1235).
- When real data go to an external tester, sensitive values (credit-card numbers, social security numbers, dates of birth) are **obfuscated**, usually by random replacement, updating all references if the value is a primary key. If behavior depends on the value (date of birth), make small random changes instead (p. 1235).

**25.3.2 Application Migration** (pp. 1235–1236)

- **Legacy systems** are older application systems still in use because replacing them is costly and risky: in-house applications to be replaced by commercial products, network or hierarchical databases, Cobol on file systems. They may hold valuable data and support critical applications (p. 1235).
- Replacement is expensive: millions of lines of code over decades, data to port to a different schema, staff retraining, and switchover without disruption (pp. 1235–1236).
- **Interoperation instead**: a **wrapper** on the legacy system makes it look relational, may offer ODBC or OLE-DB, and translates relational queries and updates (p. 1236).
- **Reverse engineering** reads the legacy code to derive a schema (E-R or object-oriented) and the implemented procedures, since legacy systems lack high-level documentation. The design is reviewed and improved, not just reimplemented, and much coding replaces UI and reporting. The whole process is **re-engineering** (p. 1236).
- After building and testing, the new system is populated from the legacy data. The **big-bang approach** switches abruptly; risks are unfamiliar interfaces and undiscovered bugs or performance problems that can disrupt sales and purchases; some switchovers failed and the legacy system was reused. The **chicken-little approach** replaces functionality incrementally (new UI over old back end, or vice versa, or new system for decoupled functions); the two coexist, which needs wrappers and **costs more to develop** (p. 1236).

### 25.4 Standardization

- Standards define interfaces: language syntax and semantics, API functions, or data models. Independently built clients and servers, and heterogeneous databases exchanging data, depend on them (p. 1237).
- **Formal standards** come from standards organizations or industry groups through a public process. **De facto standards** are dominant products accepted without formal recognition. **Anticipatory** standards lead the market (much of SQL-92 and SQL:1999); **reactionary** standards codify existing features (SQL-89 standardized integrity checking already in IBM SAA SQL) (p. 1237).
- Committees include vendors, user groups, ISO, ANSI and professional bodies such as IEEE. Proposals are discussed, revised, publicly reviewed and voted on; new versions appear every few years until the standard becomes irrelevant (p. 1237).
- The 7th edition's Section 25.4 has three subsections (SQL, connectivity, object databases); it has no separate XML-standards subsection.

**25.4.1 SQL Standards** (pp. 1237–1238)

- ANSI and ISO with vendors led the work. **SQL-86** first; IBM **SAA** SQL in 1987; then **SQL-89** and **SQL-92**. **SQL:1999** added many features seen earlier in the book.
- **SQL:2003**: minor extension; some SQL:1999 OLAP features (Section 11.3.3) were issued as an amendment before it.
- **SQL:2006**: XML-related features.
- **SQL:2008**: minor extensions such as to `merge`.
- **SQL:2011**: temporal extensions (time periods on tuples, optionally from existing columns, period-based primary keys, period deletes and updates that may modify periods and insert or delete tuples, operators such as `overlaps` and `contains`), further `merge` and window extensions, and the `fetch` clause to limit results.
- **SQL:2016**: JSON support and the `listagg` aggregate (concatenates a group's attribute values into a string).
- Most new features are supported by few systems, and most systems support non-standard features (p. 1238).

**25.4.2 Database Connectivity Standards** (pp. 1238–1239)

- **ODBC** is a widely used client–database standard with APIs in several languages. **JDBC** for Java was modeled on it (p. 1238).
- ODBC is based on the **SQL Call Level Interface (CLI)** of X/Open and the SQL Access Group, with extensions. It defines a CLI, an SQL syntax, and rules on permissible call sequences, plus **conformance levels**: **core** (connect, prepare and execute statements, get results or status, manage transactions), **level 1** (catalog retrieval and more), **level 2** (arrays of parameter values, more detailed catalog information) (pp. 1238–1239).
- ODBC can connect to several data sources at once, but transactions on each are independent; **ODBC does not support two-phase commit** (p. 1239).
- **X/Open XA** defines transaction primitives (begin, commit, abort, prepare-to-commit) that a transaction manager uses for distributed **two-phase commit**. XA is independent of data model and client interface, so one transaction can span relational and object-oriented databases (p. 1239).
- **OLE-DB** (Microsoft, C++) targets non-database sources (flat files, email stores) with limited query/update facilities; it offers connect, session, commands and results as a **rowset**. **ADO** and **ADO.NET** access relational and other sources such as OLE-DB sources (p. 1239).

**25.4.3 Object Database Standards** (pp. 1239–1240)

- OODB standards were vendor driven. **ODMG** standardized the data model and language interfaces and is no longer active. **JDO** standardizes Java persistence. Other attempts were not widely adopted.
- **Object-relational mapping** (relational back end, object API) is popular: **Hibernate** (Java), the **Django** data layer (Python). There are no widely accepted formal standards here (p. 1240).

### 25.5 Distributed Directory Systems

- Employee data (name, designation, ID, address, email, phone, fax) are often shared via **directories** that users browse and search. A **directory** lists information about a class of objects; it supports lookup of a specific object and the reverse, finding objects meeting a requirement (p. 1240).
- A major use is **authentication**: applications check passwords against the directory and read user category and authorizations, so many applications share one directory service. Directories also store other data, e.g. browser bookmarks and settings reachable from home and work (p. 1240).

**25.5.1 Directory Access Protocols** (pp. 1240–1241)

- Web interfaces suit humans; programs need protocols. The most widely used is **LDAP (Lightweight Directory Access Protocol)** (p. 1240).
- Why not JDBC/ODBC? (1) directory protocols are **simplified** for a limited type of access and evolved in parallel; (2) more importantly, they give **hierarchical naming**, like file-system paths, which tells a distributed directory which server holds what, e.g. Bell Laboratories employees in Murray Hill vs Bangalore, each site autonomous, and queries can be **forwarded automatically** between sites (pp. 1240–1241).
- Several directory implementations store their data in relational databases (p. 1241).

**25.5.2 LDAP: Lightweight Directory Access Protocol** (p. 1241)

- A directory system is one or more servers serving clients through the system's API; the protocol also defines a data model and access control. ISO's **X.500** is complex and little used; LDAP gives many X.500 features with less complexity. Microsoft **Active Directory** is based on LDAP; open-source implementations also exist.

**25.5.2.1 LDAP Data Model** (pp. 1241–1242)

- Directories store **entries** (like objects). Each has a unique **distinguished name (DN)** made of **relative distinguished names (RDNs)**, e.g. `cn=Silberschatz, ou=Computer Science, o=Yale University, c=USA`: person name, organizational unit, organization, country. The order follows **postal address order**, the reverse of file path names. The allowed RDNs are defined by the directory schema.
- Attributes: binary, string, time, plus `tel` and `PostalAddress` (lines separated by `$`). **Attributes are multivalued by default**, unlike the relational model.
- **Object classes** define attribute names and types, with inheritance. An entry may belong to several classes, with no need for a single most-specific class.
- Entries form a **directory information tree (DIT)** by DN. Leaves usually represent specific objects; internal nodes represent organizational units, organizations or countries. A child's DN contains all the parent's RDNs plus one or more more (all entries under `c=USA` have RDN `c` = USA).
- The full DN need not be stored; it is generated by walking up the DIT collecting RDN=value pairs. An entry with several DNs (a person in two organizations) is handled by a leaf **alias** pointing into another branch.

**25.5.2.2 Data Manipulation** (pp. 1242–1243)

- LDAP defines **no DDL or DML**, but a **network protocol** for data definition and manipulation, used through an API or vendor tools. **LDIF** (LDAP Data Interchange Format) is a file format for storing and exchanging data.
- Queries are just **selections and projections, no joins**. A query specifies: a **base** (a DIT node by its DN); a **search condition** (Boolean combination of per-attribute conditions: equality, wildcard matching, system-dependent approximate equality); a **scope** (base only, base and children, or the entire subtree); **attributes to return**; and **limits** on results and resource consumption. It may also say whether to dereference aliases; if not, alias entries can be returned. Implementations offer an API and may offer web services.

**25.5.2.3 Distributed Directory Trees** (p. 1243)

- An organization's data may be split into several DITs. A DIT's **suffix** is the RDN=value sequence identifying what it stores, appended to the DN built by walking to its root, e.g. `o=Nokia, c=USA` and `o=Nokia, c=India`.
- A node can hold a **referral** to another DIT: under `o=Nokia, c=USA` the node `ou=Bell Labs` refers to Bell Labs' own DIT.
- On a query, a server may return the referral and the client re-issues the query transparently, or the server queries the referred DIT itself and merges results. Hierarchical naming splits control; referrals integrate all directories into a **single virtual directory**.
- Organizations often split by geography or by organizational unit (not an LDAP requirement). Many implementations support **master–slave and multimaster replication** of DITs.

### 25.6 Summary

- Tuning of parameters and higher-level design (schema, indices, transactions) matters; it is best done by finding and eliminating bottlenecks (p. 1243).
- Tuning happens at the schema/query, parameter, and hardware levels; systems have many tunable parameters such as buffer sizes (p. 1244).
- Indices, materialized views and horizontal partitioning give large benefits; automated, workload-based tools help. Vertical partitioning and columnar storage help OLAP (p. 1244).
- Snapshot isolation and early-release sequences reduce read-write and write-write contention (p. 1244).
- Hardware tuning covers memory size, SSD vs magnetic disk, and increasingly the number of CPU cores (p. 1244).
- Benchmarks, especially TPC suites, compare systems under different workloads (p. 1244).
- Testing catches errors and checks performance goals (p. 1244).
- Legacy systems must be interfaced and migrated carefully (p. 1244).
- Formal SQL standards and de facto standards such as ODBC and JDBC support interoperation (p. 1244).
- Distributed directories can be viewed as distributed databases; LDAP is used for authentication and employee information (p. 1244).

## Key terms

| Term | Meaning |
|---|---|
| Performance tuning | Finding and eliminating bottlenecks and adding appropriate hardware (p. 1209) |
| Bottleneck | One of the few components that primarily limit overall performance (p. 1211) |
| Well-balanced system | A system in which no single component is the bottleneck (p. 1211) |
| Query template | The same query executed repeatedly with different constants (p. 1211) |
| Connection pooling | Keeping connections open for reuse by later transactions to avoid open/close cost (pp. 1211, 1214) |
| Queueing system / queueing theory | Model of the database as services with queues; bottlenecks show as long queues and high utilization (pp. 1212–1213) |
| Transaction queue | Queue controlling admission when requests exceed the allowed concurrent execution tasks (p. 1212) |
| Load balancer | Routes requests to one of several application servers, same source to the same server (p. 1214) |
| Workload | History of queries and updates used by tuning tools (pp. 1215, 1217) |
| Tuning wizard | Commercial tool recommending indices and clustering from the workload (p. 1215) |
| Immediate / deferred view maintenance | Update the materialized view inside the updating transaction / later, allowing temporary inconsistency (p. 1215) |
| Horizontal partitioning | Splitting a relation's tuples into partitions, e.g. per (year, month) (p. 1216) |
| Workload compression | Representing the workload by few weighted representative queries and updates (p. 1217) |
| Greedy heuristic (index/view selection) | Repeatedly choose the candidate with maximum benefit (or benefit per unit space), then recompute (p. 1218) |
| Force last good plan | Azure SQL feature reverting to the previous plan if performance worsens after a change (p. 1218) |
| `explain` | Command showing the query plan, statistics and cost estimates (p. 1219) |
| `analyze` | PostgreSQL/MySQL command recomputing statistics (`analyze table` in MySQL) (p. 1219) |
| Decorrelation | Rewriting a nested subquery with joins so it is not executed repeatedly (pp. 1210, 1220) |
| Batch update (JDBC) | `addBatch()` / `executeBatch()` sending many statements in one communication (p. 1221) |
| Stored procedure | Queries stored, possibly precompiled, at the server and invoked by clients (p. 1221) |
| Bulk load | Loading a large volume of data; best done by a bulk-import utility (pp. 1221–1222) |
| CSV / TSV | Comma- / tab-separated values file formats (p. 1222) |
| Master table | Table to which a batch of updates must be applied (p. 1222) |
| `merge` | SQL:2003 construct with `when matched then update` and `when not matched then insert` (pp. 1222–1223) |
| Vertical partitioning | Splitting a relation's attributes into relations sharing the key (p. 1223) |
| Column store | Each attribute stored in a separate file; key need not be repeated (p. 1224) |
| Denormalized relation | Stored join with repeated data; faster reads, harder consistency (p. 1224) |
| Snapshot isolation | Queries run on a snapshot so updates proceed concurrently (p. 1225) |
| Update hot spot | Data item updated so frequently that it causes lock waits or aborts (p. 1225) |
| Sequence counter | Counter with early, non-two-phase lock release whose increments are not rolled back; `create sequence` (pp. 1225–1226) |
| `identity` / `serial` | Attribute declaration / PostgreSQL type auto-generating unique values via an internal sequence (p. 1226) |
| Minibatch transactions | A large update split into small transactions over ranges (p. 1227) |
| Lock escalation | Upgrading many tuple locks to page or relation locks (p. 1227) |
| Five-minute rule | 1980s/1990s rule: cache data in memory if accessed more often than once in 5 minutes (p. 1229) |
| Flash-as-buffer | Flash used as a persistent buffer in front of disk, frequently used blocks kept in flash (p. 1229) |
| Tablespace | Feature mapping relations and indices to particular storage, e.g. flash (p. 1229) |
| Performance-simulation model | Model of services, queues and service times for experiments before installation (p. 1230) |
| Service time | Time to finish a request once processing has begun (p. 1230) |
| Performance benchmark | Suite of standardized tasks quantifying performance (pp. 1230–1231) |
| Harmonic mean | n / (1/t1 + … + 1/tn); correct average of throughputs for equally likely, non-interfering types (pp. 1231–1232) |
| OLTP / decision support / OLAP | High-rate update transactions / analytical querying (pp. 1231–1232) |
| TPC | Transaction Processing Performance Council (p. 1232) |
| TPS / price per TPS | Transactions per second / cost of the system per unit throughput (p. 1232) |
| Scale factor | TPC-D/H database size in GB (1 → 1 GB, 10 → 10 GB) (p. 1233) |
| Power test / throughput test | Sequential queries scored by 3600 / geometric mean / parallel streams scored by total time (p. 1234) |
| Composite query-per-hour metric | √(power × throughput) (p. 1234) |
| Test suite / test case | Collection of test cases / database state plus input to an interface (p. 1234) |
| Program regression / regression testing | Bug introduced by a change / rerunning all test cases and checking expected outputs (p. 1234) |
| Mutation / kill the mutant | Small erroneous change to a query / a test giving different output on the intended query and the mutant (p. 1234) |
| Obfuscation | Replacing sensitive values with random ones, or perturbing them slightly (p. 1235) |
| Legacy system | Older-generation application system still in use despite being obsolete (p. 1235) |
| Wrapper | Layer making a legacy system appear to be a relational database (p. 1236) |
| Reverse engineering / re-engineering | Deriving schema and processes from legacy code / the whole redesign-and-rebuild process (p. 1236) |
| Big-bang / chicken-little approach | Abrupt switchover / incremental replacement with coexistence (p. 1236) |
| Formal / de facto standard | Developed through a public process / accepted through market dominance (p. 1237) |
| Anticipatory / reactionary standard | Leads the market / codifies features vendors already have (p. 1237) |
| ODBC / JDBC | Client–database API standard / Java counterpart modeled on ODBC (p. 1238) |
| SQL CLI | Call Level Interface by X/Open and SQL Access Group, basis of ODBC (p. 1238) |
| Conformance levels | ODBC core, level 1, level 2 (p. 1239) |
| X/Open XA | Transaction primitives enabling two-phase commit across databases (p. 1239) |
| OLE-DB / rowset | Microsoft C++ API for non-database sources / its set of result rows (p. 1239) |
| ADO / ADO.NET | Microsoft data-access APIs over relational and OLE-DB sources (p. 1239) |
| ODMG / JDO | Former OODB vendor standards group / Java persistence standard (p. 1239) |
| Object-relational mapping | Object API over a relational back end, e.g. Hibernate, Django (pp. 1239–1240) |
| Directory | Listing of information about a class of objects, searchable both ways (p. 1240) |
| LDAP | Lightweight Directory Access Protocol (pp. 1240–1241) |
| X.500 | ISO directory access protocol; complex, little used (p. 1241) |
| Entry / DN / RDN | Directory object / unique distinguished name / its relative components (p. 1241) |
| Directory information tree (DIT) | Tree of entries organized by DN (p. 1242) |
| Alias | Leaf pointing to an entry in another branch (p. 1242) |
| LDIF | LDAP Data Interchange Format (p. 1242) |
| Base / scope | DIT node a query starts from / base only, base and children, or whole subtree (p. 1242) |
| Suffix | RDN=value pairs identifying what a DIT stores (p. 1243) |
| Referral | Node pointing to another DIT (p. 1243) |

## Highlights — must know

### Tuning order and levels (p. 1214)

| Level | Who | Examples | Notes |
|---|---|---|---|
| Schema and queries | Application developer | schema design, indices, transactions, query rewrites | Comparatively system independent |
| Database-system parameters | DBA (or automatic) | buffer size, checkpoint interval | System specific; good systems self-tune |
| Hardware | DBA / ops | SSDs, more disks, RAID, memory, CPUs | Fix the bottleneck resource |

Do queries and physical schema first, parameters in parallel, then logical schema and hardware.

### Bottleneck and utilization rules (pp. 1211–1213)

- 80 % of time in one loop: optimizing the rest gives ≤ 20 %, optimizing the loop up to nearly 80 %.
- Queue length rises sharply with utilization near 100 %. **~70 % utilization is good, > 90 % is excessive.**

### Disk throughput arithmetic (pp. 1227–1228)

| Quantity | Value |
|---|---|
| Hard disk access time | about 10 ms |
| Transfer rate | 25–100 MB/s |
| Random 4-KB I/Os per second | a little under 100 |
| Transactions per second per disk (2 I/Os each) | at most 50 |
| Disks for n TPS | n/50 hard disks, or n/5000 SSDs at 10,000 IOPS |

### Five-minute rule break-even (p. 1228)

A reduction of one I/O per second saves

```
(price per disk drive) / (access per second per disk)
```

A page accessed once in m seconds saves 1/m times that. Storing a page in memory costs

```
(price per megabyte of memory) / (pages per megabyte of memory)
```

Break-even point:

```
 1     price per disk drive            price per megabyte of memory
--- × ----------------------------- = ------------------------------
 m     access per second per disk      pages per megabyte of memory
```

Rearranged for m (the fraction 1/m is reconstructed from the extraction's "m1"):

```
      price per disk drive × pages per megabyte of memory
m = -------------------------------------------------------
      access per second per disk × price per megabyte of memory
```

If a page is accessed more often than once in m seconds, buy enough memory to cache it.

| Comparison (book's values) | Assumptions | Break-even |
|---|---|---|
| Memory vs hard disk, 2018, random 4-KB pages | $50 per 1-TB disk, $80 per 16 GB memory | **≈ 4 hours** |
| Same, 16-KB pages | | **≈ 1 hour** |
| Memory vs hard disk, 1980s/1990s, 4-KB pages | | **5 minutes** (the five-minute rule) |
| Memory vs SSD, 2018, random 4-KB pages | $500 per 800-GB SSD, 67,000 random reads/s, 20,000 random writes/s | **≈ 7 minutes** |
| Memory vs hard disk, sequential, 1 MB per read | | **≈ 2.5 minutes** |
| Memory vs SSD, sequential | | **1.6 seconds** |
| SSD vs hard disk, 4-KB page (flash-as-buffer sizing) | | **once a day** |

The book states the results only; it does not show the intermediate arithmetic. The rules ignore response time (p. 1229).

### RAID 1 vs RAID 5 (pp. 1229–1230)

| | I/Os per second for r random reads, w random writes |
|---|---|
| RAID 5 (2 reads + 2 writes per random write) | r + 4w |
| RAID 1 | r + 2w |

Disks needed = I/O rate / 100. When the I/O-driven disk count already holds two copies of the data, RAID 1 needs **fewer** disks than RAID 5. RAID 5 only for very large data with low random update rates.

### Harmonic mean of throughputs (p. 1231)

```
                     n
H = ---------------------------------
     1/t1 + 1/t2 + ... + 1/tn
```

| | T1 TPS | T2 TPS | Arithmetic mean | Time for 50 + 50 | s per txn | Harmonic mean |
|---|---|---|---|---|---|---|
| System A | 99 | 1 | 50 | ≈ 50.5 s | 0.505 | **1.98** |
| System B | 50 | 50 | 50 | 2 s | 0.02 | **50** |

B is about **25 times** faster. Valid only if the transactions do not interfere (p. 1232).

### TPC benchmarks (pp. 1232–1234)

| Benchmark | Class | Model | Key facts |
|---|---|---|---|
| TPC-A (1989) | OLTP | Bank teller deposit/withdrawal | Includes terminals; not used today |
| TPC-B | OLTP | TPC-A without terminals/communication | Back end + OS; not used today |
| TPC-C | OLTP | Order entry | Still widely used |
| TPC-E | OLTP | Brokerage firm | More recent |
| TPC-D | Decision support | Sales/distribution (parts, suppliers, customers, orders) | 17 queries; scale factor = GB |
| TPC-H | Decision support, ad hoc | Same schema as TPC-D | 22 queries (16 from TPC-D) plus updates; no materialized views; indices only on primary and foreign keys |
| TPC-R | Reporting | Variant of TPC-H | Allowed materialized views; no longer used |
| TPC-DS | Decision support | Retail supplier, multiple sales channels | Ad hoc + reporting parts; query and data-maintenance workloads |
| TPC-DI, TPCx-HS, TPCx-IoT | Other | Data integration, Hadoop/Spark, IoT | |

Rules: tuple counts scale with claimed TPS; response time must be bounded; price per TPS reported; external audit including ACID.

TPC-H / TPC-DS metrics:

```
power metric        = 3600 / geometric mean of query execution times (s)    [queries per hour]
throughput metric   = queries per hour from total time of parallel streams (+ update stream)
composite metric    = sqrt(power × throughput)
price/performance   = system price / composite metric
```

### Set orientation (pp. 1220–1223)

| Instead of | Use | Why |
|---|---|---|
| A parameterized query per department | One `group by` query | One scan, one round trip |
| One `insert` per row over JDBC | `addBatch()` … `executeBatch()` | One round trip, batch processing |
| Many separate client queries | Stored procedures | Less communication and compilation |
| Single-row inserts for a load | Bulk-import utility | Set-oriented checks and index maintenance; ≥ 10× |
| `update … where exists (…)` against a batch | `merge … when matched / when not matched` | Simpler master-table merge |

### Read-write vs write-write contention (pp. 1224–1227)

| Problem | Remedy | Caveat |
|---|---|---|
| Large query blocks updates | Snapshot isolation (`set transaction isolation level snapshot` in SQL Server; `serializable` in Oracle/PostgreSQL) | — |
| No snapshot isolation | Quiet periods, or read committed | Web sites may have no quiet period; results may be inconsistent |
| Sequence-counter hot spot | `create sequence`, `identity`, `serial` (early lock release, increment not undone) | **Gaps** on abort; not for receipt/bill numbers |
| Log fills from long update | Minibatch transactions | Not equivalent under concurrency; must finish remaining batches after recovery |
| Lock table fills | Lock escalation or explicit relation lock | Less concurrency |

### Logical schema options (pp. 1223–1224)

| Option | Good when | Cost |
|---|---|---|
| Vertical split `course_credit` + `course_title_dept` | Most accesses need only `course_id`, `credits` | Join when both needed; `course_id` stored twice |
| Keep `course` | Most accesses need `dept_name` and `credits` | Fetches unneeded attributes |
| Denormalized `instructor` ⋈ `department` | Frequent instructor-with-building queries | Programmer must keep it consistent |
| Materialized view of the same join | Same queries, system supports it | Extra storage; **preferred** since the DB keeps it consistent |

### LDAP query components (pp. 1242–1243)

1. Base (DN of a DIT node)
2. Search condition (Boolean combination: equality, wildcard, approximate equality)
3. Scope (base, base and children, entire subtree)
4. Attributes to return
5. Limits on number of results and resource consumption
6. (Optional) whether to dereference aliases

## Illustrations

Queues in a database system (Figure 25.1, p. 1213, redrawn from the figure labels):

```
                          concurrency-control manager
                          [lock queue][lock queue] ...    (one queue per lockable item)
                               ^          |
                     lock request      lock grant
                               |          v
 transaction  --> [transaction queue] --> transaction manager --> CPU manager
   source                                     |      ^
                                   page request      page reply
                                              v      |
                                          buffer manager
                                              |      ^
                                   page request      page reply
                                              v      |
                                          disk manager [queue] ...  (one or per-disk queues)
```

Utilization vs waiting (qualitative, p. 1213):

```
 queue length
   |                                        *
   |                                       *
   |                                     *
   |                                 *
   |                        *
   |   *   *    *    *
   +----------------------------+-----+------> utilization
   0                           70%   90%  100%
                             "good" "excessive"
```

Round trips with and without set orientation (pp. 1220–1221):

```
per-row queries / inserts            group by / executeBatch()
client        server                 client        server
  |--- q(dept 1) --->|                 |--- 1 query or batch --->|
  |<-- result -------|                 |<-- all results ---------|
  |--- q(dept 2) --->|
  |<-- result -------|                 1 round trip, 1 scan
  ...   n round trips, n scans or random I/Os
```

Horizontal partitioning by month with per-partition indices (p. 1216):

```
 r = r_2018_04 ∪ r_2018_05 ∪ r_2018_06 ∪ ...
        |            |           |
     idx(ID)      idx(ID)     idx(ID)        small, bounded size

 query: ID = x and date = '2018-06-01'  -> only r_2018_06 and its index
 query: ID = x (no date)                -> every partition (slow)
```

Gap from a non-rolled-back sequence (p. 1226):

```
 T_a: nextval -> 1001   commit   -> tuple 1001
 T_b: nextval -> 1002   ABORT    -> (counter not restored)
 T_c: nextval -> 1003   commit   -> tuple 1003
 stored identifiers: 1001, 1003      (no 1002)
```

Migration strategies (p. 1236):

```
 big-bang:       legacy ========|  new system ===========>
                          switchover day (high risk)

 chicken-little: legacy ==============================|
                 wrappers  <-->  new UI / new module  ======>
                 (coexistence, incremental, higher development cost)
```

Directory information tree and distributed DITs (pp. 1241–1243):

```
                         c=USA
                           |
                   o=Yale University
                           |
                 ou=Computer Science
                           |
                    cn=Silberschatz
 DN = cn=Silberschatz, ou=Computer Science, o=Yale University, c=USA
      (leaf first, like a postal address)

 DIT suffix o=Nokia, c=USA            DIT suffix o=Nokia, c=India
        |                                     |
   ou=Bell Labs  --referral-->  DIT for Bell Labs
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 25 | Elmasri & Navathe |
|---|---|---|
| Index tuning | §25.1.4.1: add indices if queries are the bottleneck, drop if updates are; hash vs B+-tree vs LSM; one clustered index; tuning wizards | [Ch 17](../course_book/ch17-indexing-and-physical-design.md) §17.6.3: revisit indexes that are missing, unused, or on volatile attributes; drop, create, switch clustering, rebuild |
| Physical design inputs | Workload recorded and compressed for automated tools (§25.1.4.4) | §17.7.1: job-mix analysis (queries, frequencies, time constraints, update frequencies, uniqueness), with the **80–20 rule** about queries |
| Physical design decisions | Indices, materialized views, horizontal partitioning, tablespaces | §17.7.2: five decisions (whether/which to index, clustering, hash vs tree, dynamic hashing) |
| Query plans | `explain`, `analyze`, stale statistics, manual decorrelation | [Ch 19](../course_book/ch19-query-optimization.md) §19.2.2 unnesting/decorrelation and §19.3 catalog statistics and histograms; §17.6.4 **optimizer hints** (`/*+ INDEX … */`), which Silberschatz does not discuss here |
| Materialized views | Tuning trade-off, immediate vs deferred maintenance, automated selection | §19.2.4: view maintenance and use by the optimizer |
| Column stores, vertical partitioning | §25.1.6 with the `course` split example | §17.6.4 column-based storage |
| Denormalization | Denormalized join vs materialized view; MV preferred | Ch 1 §1.6.1 controlled redundancy (denormalization) |
| Contention | Snapshot isolation, sequences and gaps, minibatches, lock escalation | Ch 20 §20.6 isolation levels and snapshot isolation; Ch 21 §21.4 SI/SSI and §21.5 multiple-granularity locking (no lock-escalation or sequence-gap discussion) |
| Connectivity standards | ODBC conformance levels, XA, OLE-DB, ADO | Ch 10 §10.3: SQL/CLI as standardized ODBC, JDBC programming in detail |
| Object standards | ODMG inactive, JDO, ORM (Hibernate, Django) | Ch 12 §12.3–12.6: ODMG 3.0 object model, ODL, OQL, C++ binding in depth |
| Hardware sizing, five-minute rule, RAID 1 vs 5 cost | §25.1.8 | Not in Ch 17 or Ch 19 |
| Benchmarks (harmonic mean, TPC) | §25.2 | Not in Ch 17 or Ch 19 |
| Testing, legacy migration, LDAP | §25.3, §25.5 | Not in Ch 17 or Ch 19 |

Silberschatz is the practical reference for **diagnosing** problems (bottlenecks, `explain`/`analyze`, set orientation, contention) and for **sizing** (five-minute rule, RAID, TPC). Elmasri is more systematic about the **physical-design decision process** from a job mix and adds optimizer hints.

## Common pitfalls

- **Tuning a non-bottleneck buys little.** With 80 % of time in one loop, the rest can give at most 20 % (p. 1211).
- **Two different "80/20" rules.** Silberschatz's is about time spent in a code loop; E&N's 80–20 rule is about 20 % of queries causing 80 % of processing.
- **Testing on a small database or light load hides problems** that appear in production (p. 1211).
- **Running a resource near 100 % utilization is not efficient**: waits explode. Aim for about 70 % (p. 1213).
- **More indices are not always better**: if updates are the bottleneck, dropping indices helps (p. 1215).
- **Stale statistics cause bad plans.** Run `analyze` after bulk loads or many inserts/deletes in PostgreSQL/MySQL (p. 1219).
- **A query in a loop is not "just one query".** It pays a round trip and possibly a scan per iteration. Use `group by`, batch update, or stored procedures (pp. 1220–1221).
- **`executeBatch()`, not `addBatch()`, is when communication happens** (p. 1221).
- **Denormalize by hand only if materialized views are unavailable**; otherwise the system maintains consistency for you (p. 1224).
- **Sequences and `identity` columns leave gaps** on abort. Do not use them where gap-free numbering is required (p. 1226).
- **Minibatches are not atomic as a whole**; after a crash the remaining batches must be run (p. 1227).
- **The five-minute rule is a historical number.** With 2018 prices the hard-disk break-even is about 4 hours (4-KB pages) and about 7 minutes for SSD; the chapter gives no separate "one-minute rule" (pp. 1228–1229).
- **RAID 5 is not automatically cheaper.** At high random-write rates RAID 1 needs fewer disks (p. 1230).
- **Never average throughputs arithmetically** across transaction types: use the harmonic mean, and only if the types do not interfere (pp. 1231–1232).
- **TPC-H forbids materialized views and allows indices only on primary and foreign keys**; TPC-D results could be inflated by materialized views (p. 1233).
- **ODBC does not do two-phase commit**; XA is the standard for that (p. 1239).
- **LDAP DNs read leaf-first** (postal order), the opposite of file paths, and LDAP attributes are multivalued by default (pp. 1241–1242).
- **LDAP queries have no joins**: only selection and projection over a base and scope (p. 1242).

## Self-check

1. An application is fine in testing but stops working under real load. What cause does the chapter report, and what related optimization does it mention?
2. Name the three levels of database tuning and the order in which the chapter suggests working through them.
3. Why does horizontal partitioning by month keep lookup performance stable as data grows, and what kind of query becomes slower?
4. Rewrite "loop over departments and run `select sum(salary) from instructor where dept_name = ?`" in a set-oriented way, and say why it is faster.
5. How many round trips does the code in Figure 25.2 make, and at which call?
6. Why must a non-two-phase sequence counter not be rolled back on abort, and what side effect does that have?
7. Write the five-minute-rule break-even equation and give the book's 2018 values for hard disk and SSD with 4-KB pages.
8. An application does r random reads and w random writes per second. How many I/Os per second do RAID 1 and RAID 5 need?
9. System A runs T1 at 99 TPS and T2 at 1 TPS; system B runs both at 50 TPS. Compute both harmonic means and the speed ratio.
10. List the parts of an LDAP query, and explain what a referral does.

<details><summary>Answers</summary>

1. Programmers had forgotten to close JDBC connections, so the database's connection limit was reached and the application could not connect. The related tuning optimization is connection pooling, which keeps connections open for later transactions (pp. 1210–1211).
2. Schema and queries (highest, developer controlled), database-system parameters such as buffer size and checkpoint interval, and hardware. Tune queries and physical schema first, parameters in parallel if not automated, then logical schema and hardware if performance is still poor (p. 1214).
3. Each partition, and its own index, stays below a size limit regardless of total data size, so index lookup and insertion stay fast for queries that select on the date. Queries without a selection on the partitioning attribute must access every partition (p. 1216).
4. `select dept_name, sum(salary) from instructor group by dept_name;` needs one scan of `instructor` and one round of communication instead of one query, scan or random I/O, and round trip per department (p. 1220).
5. One round trip, when `executeBatch()` is executed. Without batching, there is one per instructor inserted (p. 1221).
6. If T1 increments, then T2 increments, and T1 aborts and restores or decrements the counter, T2's value would be reused later. So increments are not undone, and aborted transactions leave gaps, such as 1001 and 1003 without 1002 (pp. 1225–1226).
7. (1/m) × (price per disk drive / access per second per disk) = (price per megabyte of memory / pages per megabyte of memory). With 2018 prices, m ≈ 4 hours for hard disk (≈ 1 hour with 16-KB pages) and ≈ 7 minutes for SSD; the 1980s/1990s value was 5 minutes (pp. 1228–1229).
8. RAID 1: r + 2w. RAID 5: r + 4w, because each random write needs 2 reads and 2 writes. Divide by 100 I/Os per second to get the number of disks (pp. 1229–1230).
9. A: 2 / (1/99 + 1/1) ≈ 1.98 TPS. B: 2 / (1/50 + 1/50) = 50 TPS. B is about 25 times faster. Equivalently, 50 transactions of each type take A about 50.5 s and B 2 s (p. 1231).
10. A base (DN of a DIT node), a search condition, a scope (base, base and children, or entire subtree), attributes to return, and limits on results and resources, optionally with alias dereferencing. A referral is a node pointing to another DIT; the server returns it so the client queries the other DIT transparently, or the server queries it itself and merges the results, integrating the directories into one virtual directory (pp. 1242–1243).

</details>
