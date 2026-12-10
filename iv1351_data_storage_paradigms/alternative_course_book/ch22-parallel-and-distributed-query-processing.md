# Chapter 22 — Parallel and Distributed Query Processing

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Eight: Parallel and Distributed Databases · pp. 1039–1093
> **IV1351 relevance:** **Outside the syllabus.** Parallel sort and join, exchange operators, distributed query processing; background for scaling discussions.
> **Main course book:** Elmasri & Navathe [Ch 23](../course_book/ch23-distributed-databases.md) (distributed query processing, semijoin) and [Ch 25](../course_book/ch25-mapreduce-and-hadoop.md) (MapReduce, joins in MapReduce, Spark).

## At a glance

- The chapter is about evaluating **read-only, decision-support queries** over very large data by spreading the work across many nodes. Parallel transaction processing is left to Chapter 23 (p. 1039).
- **Interquery parallelism** runs many queries at once and raises throughput. **Intraquery parallelism** splits one query and cuts its response time. The latter is split into **intraoperation** parallelism (one operator over many nodes, which scales best) and **interoperation** parallelism (different operators at once: pipelined and independent) (pp. 1039–1040).
- **Parallel sort** is done by range-partitioning sort or by parallel external sort-merge. **Parallel join** is done by partitioned join (equi-joins and outer joins) or by fragment-and-replicate (any join condition). The asymmetric case, **broadcast join**, is useful even for equi-joins when one relation is small (pp. 1041–1047).
- **Skew** is the main enemy. Balanced partition vectors, virtual-node partitioning, partial aggregation and work stealing are the remedies (pp. 1047–1050).
- The **exchange operator model** (from Volcano) puts all data movement into exchange operators. Every other operator runs on local data and is unaware of parallelism, so existing query engines can be reused (pp. 1055–1057).
- **Fault tolerance** at the scale of thousands of nodes needs more than restarting the query. MapReduce materializes map output locally and reduce output in replicated storage. Spark re-executes the lineage of lost RDDs (pp. 1059–1061).
- **Parallel query optimization** adds partitioning as a physical property and uses either a resource-consumption cost model or a response-time cost model. Colocation and materialized views speed up latency-sensitive queries (pp. 1064–1070).
- **Streaming** data is routed through DAGs or publish-subscribe systems such as Kafka, with at-least-once, at-most-once or exactly-once delivery. **Distributed query processing** covers data integration (GAV, LAV, wrappers), the **semijoin strategy** with Bloom filters, distributed optimization, and directory systems such as DNS and LDAP (pp. 1070–1086).

Notation: subscripts are written with an underscore, so `r ⋈_{r.A=s.B} s` is a theta join, `Π_{R1 ∩ R2}(r1)` a projection and `_{A}γ_{sum(B)}(r)` grouping on A with sum(B). The extraction loses subscripts; they are reconstructed from context.

## Section by section

### Chapter introduction

- Queries are assumed read only. The focus is decision support systems, where large amounts of data must be processed within acceptable response times. Early sections are relational; later ones cover other models (p. 1039).
- Transaction-processing systems run many small updating queries. Their parallelism is covered in Chapter 23 (p. 1039).

### 22.1 Overview

- **Interquery parallelism**: multiple queries execute in parallel across nodes. It increases transaction throughput but does not make an individual transaction faster than running it in isolation. Its main use is to scale up transaction processing (p. 1039).
- **Intraquery parallelism**: different parts of one query execute in parallel. It is essential for speeding up long-running queries and is the focus of the chapter (p. 1039).
- **Intraoperation parallelism**: each operation (select, join, aggregate) is processed in parallel across nodes. Because relations have many tuples, the degree of this parallelism can be very large, so it is "natural in a database system" (p. 1040).
- Example: if a relation is range-partitioned on attribute A and a sort on A is requested, each partition is sorted in parallel and the sorted partitions are concatenated (p. 1040).
- **Interoperation parallelism**: different operators of the query run in parallel. Either independent operators run at the same time, or one operator's output is pipelined into another running on a different node (p. 1040).
- The two forms are complementary. Intraoperation parallelism scales better, because a query has few operations compared with the number of tuples each processes. Interoperation parallelism still matters, especially on shared-memory systems with multiple cores (p. 1040).
- **Assumed architecture**: shared nothing with n nodes N1, N2, …, Nn. Each node may have a few disks, and RAID can be used within a node. Shared-nothing algorithms run on the other architectures too, since data transfer can go through shared memory or shared disks (pp. 1040–1041).
- Current systems are **hybrid**: each computer has multiple cores sharing memory, and the computers are organized shared-nothing. Each core can be treated as a node. Shared-memory optimizations are in Section 22.6 (p. 1041).

### 22.2 Parallel Sort

- If r is range-partitioned on the sort attributes, sort each partition and concatenate. Reading is n times faster because of parallel access (p. 1041).
- Otherwise there are two options: (1) range-partition r on the sort attributes and sort each partition; (2) use a parallel version of external sort-merge (p. 1041).

**22.2.1 Range-Partitioning Sort**

- Figure 22.1a. The sort can use a different set of nodes N1, …, Nm from those that store r (p. 1041).
  1. **Redistribute** tuples by range partitioning: tuples in the ith range go to node Ni, which stores them temporarily on local disk. Every node reads its tuples in parallel and sends each to its destination, while also receiving and storing tuples for its own partition. This step needs disk I/O and network communication (p. 1041).
  2. **Sort locally**, with no interaction between nodes. Running the same operation on different data sets in parallel is called **data parallelism**. The final merge is trivial: for 1 ≤ i < j ≤ m, all key values at Ni are less than those at Nj (p. 1042).
- A **balanced range-partition vector** (Section 21.3.1) gives each partition about the same number of tuples. **Virtual-node partitioning** (Section 21.3.2) also reduces skew: there are several times as many virtual nodes as real nodes, and mapping them round-robin to real nodes spreads skew out (p. 1042).

**22.2.2 Parallel External Sort-Merge**

- Figure 22.1b. The relation may be partitioned any way across N1, …, Nn (p. 1042):
  1. Each node Ni sorts the data available at Ni.
  2. The system merges the sorted runs to get the final output.
- The merge is parallelized (p. 1043): (1) each node range-partitions its sorted data, all with the same partition vector, across N1, …, Nm, sending tuples in sorted order; (2) each node merges the sorted streams it receives into one run; (3) the runs on N1, …, Nm are concatenated.
- **Execution skew trap**: done naively, every node first sends partition 1 to N1, then partition 2 to N2, and so on. Sending is parallel, but receiving becomes sequential. The fix is to break each sorted sequence S_{i,j} (from node i to node j) into blocks. Each node sends the first block to every Nj, then the second block to every Nj, and so on, so all nodes receive in parallel. Tuples go in blocks rather than one by one to reduce network overhead (p. 1043).

### 22.3 Parallel Join

- Parallel joins divide the tuples of the inputs over several nodes, compute part of the join locally at each, and collect the results. How to divide depends on the join algorithm (p. 1043).

**22.3.1 Partitioned Join**

- Works for **inner equi-joins** such as `r ⋈_{r.A=s.B} s`. Both relations are partitioned by **the same partitioning function** on their join attributes. The idea is the same as the partitioning step of hash join (p. 1043).
- With m nodes, r and s are split into r1, …, rm and s1, …, sm by either **range partitioning** (the same partition vector for both) or **hash partitioning** (the same hash function for both) on the join attributes (Figure 22.2, pp. 1043–1044).
- Each node Ni reads its local tuples of r, computes the destination partition rj of each tuple t, and sends t to Nj. At the same time it receives tuples and stores them on local disk, using separate send and receive threads. Then the same is done for s (p. 1044).
- After partitioning, **any join technique** can be used locally to compute ri ⋈ si (p. 1044).
- Partitioned join also works for **left, right and full outer joins**, each computed locally after partitioning on the join attributes. Natural joins work too, being an equijoin followed by a projection (p. 1044).
- If r or s is already partitioned on the join attributes, partitioning work drops greatly. Otherwise tuples must be repartitioned (p. 1044).
- **Local optimizations** process tuples as they arrive instead of writing them to disk and reading them back. These apply to any pipelined operator, not just parallel ones (p. 1045):
  - **Partitioned parallel hash join.** The received ri and si are repartitioned locally with a hash function h1(), which must differ from the h0() used across nodes. Local partitions are r_{i,j} and s_{i,j} for j = 1 … ni. Repartitioning can happen as tuples arrive. With s as build relation, each s_{i,j} is loaded and indexed in memory, and the index is probed with each tuple of r_{i,j} (p. 1045).
  - **Hybrid hash join** (Section 15.5.5.5) helps when a significant part of a partition fits in memory. The smaller build relation s is partitioned first, then the larger probe relation r. Tuples of s0 stay in memory with an index, and arriving r0 tuples probe it directly without touching disk (p. 1045).
  - **Partitioned parallel merge join**: si and ri are sorted and merged locally. Run generation can consume incoming tuples directly (p. 1045).
  - **Partitioned parallel nested-loop join** and **partitioned parallel indexed nested-loops join**: each Ni runs (indexed) nested loops on si and ri (pp. 1045–1046).

**22.3.2 Fragment-and-Replicate Join**

- Partitioning does not work for every join. With an inequality such as `r ⋈_{r.a<s.b} s`, every tuple of r may join with some tuple of s, so there may be no nontrivial partitioning (p. 1046).
- **Asymmetric fragment-and-replicate join** (Figure 22.3a, p. 1046):
  1. Partition one relation, say r, with any technique, including round-robin.
  2. Replicate the other, s, across all nodes.
  3. Node Ni computes ri ⋈ s locally with any join technique.
- If r is already partitioned, only the replication of s is needed. This is also called **broadcast join**. It is useful **even for equi-joins** when s is small and r is large, since replicating s may be cheaper than repartitioning r (p. 1046).
- **Symmetric (general) fragment-and-replicate** (Figure 22.3b): partition r into n partitions r1, …, rn and s into m partitions s1, …, sm, using any techniques. m and n need not be equal, but there must be at least m ∗ n nodes. Asymmetric is the special case m = 1. Compared with the asymmetric version, it reduces the sizes of the relations at each node (p. 1046).
- Nodes are N_{1,1}, N_{1,2}, …, N_{1,m}, N_{2,1}, …, N_{n,m}. Node N_{i,j} computes ri ⋈ sj. ri is replicated to N_{i,1}, …, N_{i,m} (a row), and sj to N_{1,j}, …, N_{n,j} (a column). Any local join technique can be used (p. 1046). (The book writes "replicates si to nodes N1,i, …, Nn,i", indexing the column by i.)
- It works with **any join condition**, since every r tuple can be tested against every s tuple. But each r tuple is replicated m times and each s tuple n times (p. 1046).
- It costs more than partitioning, so it is used only when the join has no equi-join condition. Asymmetric fragment-and-replicate stays useful for equi-joins with a small relation (p. 1047).
- **Outer joins**: `r ⟕_θ s` can be computed by asymmetric fragment-and-replicate **if s is replicated**, for any θ. It cannot be computed locally if s is fragmented and r replicated: an r tuple may have no match in si but a match in sj, j ≠ i, so Ni cannot decide whether to emit it null-padded. For the same reason asymmetric fragment-and-replicate cannot compute the full outer join, and **symmetric fragment-and-replicate cannot compute any outer join** (p. 1047).

**22.3.3 Handling Skew in Parallel Joins**

- One heavily loaded node makes the whole join slow while others sit idle (p. 1047).
- For storage, a balanced vector equalizes tuple counts. For joins, **execution time** must be balanced. Hash partitioning with a good hash function usually balances well unless some join values are very frequent. Range partitioning is more vulnerable to join skew unless the ranges are chosen carefully. Footnote 1: use histograms on the join attributes; a heuristic is to estimate the cost at Ni as |ri| + |si| and balance that sum (p. 1048).
- **Virtual-node partitioning** with round-robin mapping spreads skewed virtual nodes across real nodes. These are **join skew avoidance** techniques, and virtual-node partitioning is very effective in most cases (p. 1048).
- With very high skew, such as values frequent in both inputs, giving a large join result, skew can remain even with virtual nodes (p. 1048).
- **Dynamic handling of join skew**: each real node schedules one virtual node at a time. An idle node copies the data for a waiting virtual node of a busy node and processes it, repeated while any node has waiting virtual nodes. This is **work stealing**. It is cheap in shared memory and needs data movement in shared-nothing systems, but is often worth it (p. 1048).

### 22.4 Other Operations

**22.4.1 Other Relational Operations**

- **Selection** σ_θ(r) (p. 1049):
  - θ is `ai = v` and r is partitioned on ai: runs at **a single node**.
  - θ is `l ≤ ai ≤ u` and r is range-partitioned on ai: runs at each node whose range **overlaps**.
  - Otherwise: runs in parallel at **all** nodes.
- **Duplicate elimination**: use either parallel sort, dropping duplicates as soon as they appear, or partition (range or hash) and eliminate duplicates locally (p. 1049).
- **Projection**: without duplicate elimination it is done as tuples are read in parallel. With duplicate elimination, use the techniques above (p. 1049).
- **Aggregation**: partition on the grouping attributes (hash or range) and aggregate locally. Skip the partitioning if r is already partitioned on them (p. 1049).
- **Partial aggregation** (pre-aggregation): for sum(B) grouped by A, each Ni first sums the B values of its local tuples, giving one partial-sum tuple per local A value. The partial results are partitioned on A and aggregated again. Fewer tuples cross the network. It extends easily to min and max. The book leaves count and avg as an exercise (p. 1049).
- **Aggregation skew** is easier than join skew because cost is proportional to input size, so a good hash function is usually enough. When a few group values are very frequent, partial aggregation is very effective. If it does not apply, skew can be handled dynamically by reassigning unprocessed key values, or unprocessed virtual nodes, from an overloaded node to others (pp. 1049–1050).

**22.4.2 Map and Reduce Operations**

- Recap from Section 10.3: map() runs on each input record and emits zero or more (key, value) records. The key is the **intermediate key**. The system groups records by intermediate key, and reduce() runs once per key over all its values (p. 1050).
- **map generalizes project**: both process one record at a time, but map can emit several records, or none, and its output carries a key that serves as a group-by attribute. Most reduce functions compute an aggregate, so reduce is essentially a **user-defined aggregation function** (p. 1050).
- Parallel file I/O comes from a distributed file system such as HDFS (Section 21.6) or a parallel storage system (Section 21.7), with data typically replicated on 3 machines (pp. 1050–1051).
- Map and reduce are parallelized like project and aggregation. Each node runs several **workers** (processes executing map and reduce), often one per core (p. 1051).
- Input is split into pieces, and processing one piece is a **task**. **Tasks correspond to virtual nodes, workers to real nodes.** A **scheduler** assigns a new task to each worker that finishes one, until all are assigned (Figure 22.4, p. 1051). Footnote 2: in Hadoop the scheduler runs on the **master node** and the others are **slave nodes** (p. 1051).
- Map output is **repartitioned on the reduce key**, by range or hash, into **reduce tasks**. This is identical to repartitioning for parallel aggregation. Within a reduce task, records are sorted or grouped by key and reduce() is called once per key (pp. 1051–1052).
- Virtual-node-style tasks reduce skew. Partial aggregation corresponds to **combiners**. Implementations also detect and handle skew dynamically and tolerate node failures (Section 22.5.4) (p. 1052).

### 22.5 Parallel Evaluation of Query Plans

- This section moves to plans with multiple operations: interoperator parallelism, then the exchange-operator model, which splits processing into data partitioning by exchange operators and local execution with no data exchange. The model is "surprisingly powerful" and widely used (p. 1052).

**22.5.1 Interoperation Parallelism**

- Two forms, described assuming each operator runs on a single node: pipelined and independent (p. 1052).
- **22.5.1.1 Pipelined Parallelism.** Operation B consumes A's output before A finishes. Sequentially this avoids writing intermediate results to disk. In parallel, A and B can also run simultaneously on different nodes or cores. This is **pipelined parallelism** (p. 1053).
- It does not scale well (p. 1053):
  1. Pipeline chains are rarely long enough for a high degree of parallelism.
  2. Operators that produce no output until all input is read, such as set difference, cannot be pipelined.
  3. When one operator costs much more than the others, the speedup is marginal.
- At high parallelism, partitioning is the more important source. The real reason to pipeline is the same as in sequential processing: **avoiding writes of intermediate results to disk** (p. 1053).
- **Pull (demand-driven) vs push (producer-driven)**: pull is widely used in centralized systems. **Push is greatly preferred in parallel systems** because producer and consumer can run in parallel (p. 1053).
- Push needs a buffer holding multiple tuples, or the producer stalls after one tuple. On one node the buffer can be in shared memory (Figure 22.5a). Across nodes there are two buffers, one at the producer and one at the consumer (Figure 22.5b) (pp. 1053–1054).
- Sending tuples in **batches** cuts the large per-message overhead. With a shared-memory buffer, mutual exclusion is needed, and batching also reduces that overhead. With pull, only one of producer or consumer runs at a time: no buffer contention, but no concurrency (p. 1054).
- **22.5.1.2 Independent Parallelism.** Operations that do not depend on each other run in parallel. For `r1 ⋈ r2 ⋈ r3 ⋈ r4`, compute `t1 ← r1 ⋈ r2` in parallel with `t2 ← r3 ⋈ r4`, then `t1 ⋈ t2`. The final join depends on both and cannot use independent parallelism. Like pipelining, this gives only a low degree of parallelism (pp. 1054–1055).

**22.5.2 The Exchange Operator Model**

- Popularized by the **Volcano** parallel database. The **exchange** operator repartitions data in a specified way, and **only the exchange operator moves data between nodes**. Every other operation works on local data as in a centralized system (p. 1055).
- Two components: a **partitioning scheme** at each source node and a **merging scheme** at each destination node (Figure 22.6, "Partition" and "Merge") (p. 1055).
- Partitioning options (p. 1055):
  1. Hash partitioning on specified attributes.
  2. Range partitioning on specified attributes.
  3. Replicating the input to all nodes, called **broadcasting**.
  4. Sending all data to a single node.
- Broadcasting serves asymmetric fragment-and-replicate. Sending to one node is usually the final step that gathers the result. Input may be **unpartitioned** (at a single site) or already partitioned (p. 1056).
- Merging options: **random merge** stores data in arrival order, which may be nondeterministic. **Ordered merge** exploits sorted inputs, for example after local sort followed by range repartitioning (p. 1056).
- Every parallel operator so far is a sequence of exchanges plus local operators that know nothing about parallelism (p. 1056):

| Parallel operator | Exchange-model implementation |
|---|---|
| Range-partitioning sort | Exchange with range partitioning and random merge, then local sort |
| Parallel external sort-merge | Local sort at sources, then exchange with range partitioning and ordered merge |
| Partitioned join | Exchange with the desired partitioning, then local join |
| Asymmetric fragment-and-replicate | Exchange broadcasting the smaller relation, then local join |
| Symmetric fragment-and-replicate | Exchange that partitions and partially broadcasts each partition, then local join |
| Aggregation | Exchange hash-partitioning on grouping attributes, then local aggregation. Partial aggregation adds one local aggregation **before** the exchange |

- This is **data parallelism**. The main benefit is that existing query engines run at each node with no significant code changes, which is why the model is widely used (p. 1057).
- Some operators benefit from knowing about parallelism: an indexed nested-loops join against an index in a parallel data store needs a remote access per lookup, and in shared memory a hash table or index may be shared by several processors (p. 1057).
- The exchange operator can provide **push between nodes** while local operators keep the **pull** iterator model. At a source it pulls tuples from its input and builds a batch per destination. At the destination, batches are merged into a buffer that local operators consume on demand (p. 1057).

**22.5.3 Putting It All Together**

- Query (Figure 22.7a): `_{r.C, s.D}γ_{sum(s.E)}(r ⋈_{r.A=s.B} s)` (p. 1057).
- **Sequential plan** (Figure 22.7b): hash join (HJ) in three stages (partition r on r.A, partition s on s.B, join corresponding partitions), then in-memory hash aggregation (HA), assuming the number of groups fits in memory. Pipelined: reading r into its partitioning stage, reading s into its stage, and the third HJ stage into HA (pp. 1057–1058).
- **Parallel plan** (Figure 22.7c): r and s are partitioned, but not on the join attributes. E1 repartitions r on r.A and E2 repartitions s on s.B. Each node runs a local hash join whose "Loc. Part." stages consume the exchange output in a pipeline. The HJ output is pipelined into **E3**, which partitions on (r.C, s.D), and then into HA, all as one pipelined stage that includes an exchange. **E4** collects results at one location. The local HJ and HA operators need not know about parallelism (pp. 1058–1059). Footnote 3: multiple boxes mean a relation stored on multiple nodes, and multiple circles an operation run on multiple nodes.
- **Plan with partial aggregation** (Figure 22.7d): HA1 does partial aggregation locally after HJ. HA1 outputs nothing until all its input is consumed, so the first pipelined stage holds only HJ and HA1. E3 and the final HA2 form the next stage, and E4 collects (pp. 1059–1060).
- Stages that depend on earlier ones start only after those finish. The independent exchange and partitioning stages for r and s can be scheduled concurrently. Stage order and the number of nodes per operation are usually decided in a scheduling phase before execution (p. 1059).

**22.5.4 Fault Tolerance in Query Plans**

- With hundreds of nodes, a failed query can simply be rerun after removing failed nodes, since storage-level replication keeps data available. With thousands or tens of thousands of nodes and queries running for hours, a failure during execution, and again during the rerun, becomes likely. Ideally only the failed node's work is redone (pp. 1059–1060).
- **MapReduce fault tolerance** (p. 1060):
  1. Each map writes its output to **local files**.
  2. Each reduce reads data from files on multiple nodes and starts processing **only after it has all its data**.
  3. Each reduce writes its output to a **replicated** distributed file system or storage system.
- Why: a failed map node's work is redone on a backup node, and reducers fetch from the backup. Other maps are unaffected. A reducer that fails before finishing is re-executed on a backup. A finished reducer never needs re-execution. Map output is kept local rather than replicated because replication would raise cost significantly, at the risk of re-running a map (p. 1060).
- **Straggler nodes** run very slowly rather than failing. One can delay the next step or the task's completion. They are treated like failed nodes and their tasks re-executed elsewhere, letting the original continue in case it finishes first. This significantly improves completion time (pp. 1060–1061).
- **Overhead**: a reduce stage cannot work until the map stage finishes, and the next map stage waits for the preceding reduce. So **no pipelining between stages**: data are always materialized, which slows computation. Footnote 4: redistribution from a finished map node may start early, but reduce computation waits for all maps (p. 1061).
- **Apache Spark** uses **Resilient Distributed Datasets (RDDs)**. Spark tracks the operations that created each RDD and re-executes them to regenerate a lost RDD. It also supports replication and stores local copies at **shuffle (exchange)** steps, so re-execution is limited to work done on failed nodes (p. 1061).
- Research on fault-tolerant pipelining: receivers track what they got from each source. After a source fails and its work is redone on a backup, re-received tuples are detected and eliminated. With data-parallel exchange plans, fault tolerance can be built as an **extension of the exchange operator** (p. 1061).

### 22.6 Query Processing on Shared-Memory Architectures

- Shared-nothing algorithms work in shared memory by treating each processor as owning a memory partition, but exploiting fast shared access can optimize execution significantly (pp. 1061–1062).
- The largest systems are hierarchical: shared nothing at the outer level, shared memory within each node (Section 20.4.8). These optimizations apply locally at each node (p. 1062).
- Parallelism uses **threads**, which share their entire memory (address space, footnote 5) and are scheduled by the OS (p. 1062).
- Optimizations (pp. 1062–1063):
  1. **Asymmetric fragment-and-replicate**: keep one copy of the small relation in shared memory instead of replicating it to every processor. This is especially useful with many processors.
  2. **Skew**: handing off work is cheap in shared memory. Use virtual-node partitioning and redistribute when a processor is overloaded, or let a processor that has finished take others' remaining virtual nodes (**work stealing**).
  3. **Hash join**, two ways: (a) partition so each build-partition hash index fits in a processor's share of memory, as in shared nothing; (b) partition into fewer pieces so the build index fits in the **common** shared memory, and build and probe it in parallel. Probing is easy: split the probe relation into many small pieces called **"morsels"** that processors take one at a time until none are left. Building is harder because processors may update the same part of the index. Locks have overhead, so **lock-free data structures** can be used.
- **NUMA** (Non-Uniform Memory Access): memory is split into banks linked to particular processors, and local access is cheaper. **NUMA-aware** algorithms keep a thread's data in local memory. The OS helps by scheduling a thread on the same core each time and allocating memory local to that core (p. 1063).
- These techniques complement cache-conscious index structures (Section 14.4.7) and algorithms. Since each core has its own cache, shared-structure updates must avoid stale values and race conditions. **Locking and fence instructions** (Section 20.4.5) are used together (pp. 1063–1064).
- **SIMD** (Single Instruction Multiple Data) runs the same instruction on many data items, typically array elements. GPUs, and Intel's Xeon Phi with SIMD instructions over multiple words, are used for parallel relational operations (p. 1064).

### 22.7 Query Optimization for Parallel Execution

- Harder than sequential optimization: the plan space is larger because partitioning of inputs and intermediate results must be chosen, and cost models must include partitioning cost, skew and resource contention (p. 1064).

**22.7.1 Parallel Query Plan Space**

- A sequential plan is an algebra tree of physical operators annotated with pipelining and materialization (Sections 15.1, 15.7). A parallel plan must also specify (pp. 1064–1065):
  - how each operation is parallelized: algorithm and partitioning of inputs and intermediate results (exchange operators can partition inputs, intermediate and final results);
  - scheduling: how many nodes per operation, which operations to pipeline within or across nodes, which to run sequentially, and which to run independently in parallel.
- **Partitioning example** (p. 1065): `r ⋈_{r.A=s.A ∧ r.B=s.B} s` can be partitioned on (r.A, s.A), on (r.B, s.B), or on (r.A, r.B) and (s.A, s.B). The last is likely best **for the join alone**, since it minimizes skew when the cardinalities of r.A, r.B, s.A or s.B are low.
- But for `_{r.A}γ_{sum(s.C)}(r ⋈_{r.A=s.A ∧ r.B=s.B} s)`, partitioning on (r.A, r.B) forces a repartition by r.A for the aggregate. Partitioning r and s on r.A and s.A computes **both join and aggregate without repartitioning**. This is particularly good if r.A and s.A have high cardinality and few duplicates (p. 1065).

**22.7.2 Cost of Parallel Query Evaluation**

- The **resource consumption cost model** adds up CPU and I/O cost, plus network cost in a parallel system. It does not minimize an individual query's execution time, but it keeps optimization cheap and is widely used (p. 1065).
- For a data-parallel plan, local operations are costed with the Chapter 15 techniques, assuming the input is **uniformly partitioned with 1/n of it at each of n nodes**. Exchange cost depends on network topology, amount of data and bandwidth, again assuming equal load. The plan cost is the sum of operation costs (p. 1066).
- Two plans with the same resource consumption can differ greatly in time to completion. A **response-time cost model** estimates completion time better (p. 1066). The book's formulas are given in Highlights.
- Across nodes, response time must also account for **start-up costs** at multiple nodes and **skew**: **the slowest node determines the completion time of the operation**, so skew greatly affects performance (p. 1066). The book gives no closed formula for skew. It says estimating the slowest node's time is highly data dependent, and that number of distinct values, histograms and counts of the most frequent values of partitioning attributes estimate the potential for skew (p. 1066).

**22.7.3 Choosing a Parallel Query Plan**

- There are far more parallel plans than sequential ones, so heuristics are used (pp. 1066–1067):
  1. **Parallelize the best sequential plan.** Choose the sequential plan with a sequential cost model, or a simple one with some parallel aspects but no partitioning or scheduling. Then choose partitioning and scheduling cost-based. The existing optimizer is reused with minimal changes. The plan may not be optimal for parallel execution but works reasonably well in many cases.
  2. **Optimize assuming every operation runs on all nodes** (very small inputs on fewer). Independent scheduling is not considered. **Partitioning is treated as a physical property**, like sort order: just as sort operators are added for a required order, **exchange operators are added for a required partitioning**. Practical systems usually use the resource-consumption model, because response-time models make optimization costlier.
- **Physical storage design**: a relation can be stored partitioned on different attributes, even as replicas partitioned differently, e.g. r(A, B, C) partitioned on A with a replica partitioned on B. The optimizer picks the best replica. The DBA chooses an organization for the expected query mix (pp. 1067–1068).

**22.7.4 Colocation of Data**

- Queries touching small amounts of data on many nodes can be slower in parallel than on one node holding all the data. Some applications need very low latency (p. 1068).
- **Colocation** stores the data a query needs at one node. University example: partition `student` on ID, partition `takes` exactly the same way on ID, and replicate the small `course` relation to all nodes. Any query on these three for a single ID then runs locally at the node responsible for that ID (p. 1068).
- Without native colocation support, store an object containing related tuples under the shared key (student and takes records for an ID, keyed by ID) (p. 1068).
- If different queries need different partitionings, e.g. finding all students in a section needs `takes` partitioned on (course_id, year, semester, sec_id), keep **multiple copies** partitioned differently. They are modelled as indices and updated together. One copy of `takes` is colocated with `student` on ID, the other with `section` (p. 1068).
- Colocation extends to three or more relations if the rest are replicated or all share common join attributes. It helps single-value queries, but not every join query. Materialized views are more general (pp. 1068–1069).

**22.7.5 Parallel Maintenance of Materialized Views**

- Materialized views (Sections 4.2.3, 16.5) speed up queries at the cost of maintenance on update. In parallel databases they can be very large and are stored partitioned (p. 1069).
- **Simplest case**: an extra copy of a relation partitioned differently. Maintenance just sends updates to the right partition (p. 1069).
- **Indices** are materialized views. For a parallel secondary index on B of r(A, B, C), primary key A, including C: updating B of (a1, b1, c1) from b1 to b2 means **delete (b1, a1, c1) and insert (b2, a1, c1)**. Each update goes to the partition determined by the unique key (B, A) (p. 1069).
- **Partition plus local maintenance**: a view counting students per section groups `takes` by (course_id, year, semester, sec_id). Store it partitioned on those attributes, keep a copy of `takes` partitioned the same way, and maintain the aggregate locally as inserts and deletes arrive (p. 1069).
- **General approach** for an operator o parallelized by exchange: materialize o's output at each node **and** the input partitions sent to it. Route each update with the same partition function, then maintain the local result with standard nonparallel techniques. For a multi-operator query, a local change v is either the final output or is routed by the exchange above to the next operator, and so on to the root (pp. 1069–1070).
- Consistency under concurrent updates is in Section 23.6.3 (p. 1070).

### 22.8 Parallel Processing of Streaming Data

- Streams such as network monitoring or stock market data arrive too fast for one computer. Parallelism is needed at every stage, including entry: a system monitoring queries to Google or Bing search treats each search machine as a source, so there must be many **entry points** (pp. 1070–1071).
- **Lambda architecture**: incoming data are duplicated, with one copy to a storage system for later analysis and one to the streaming system. The λ shape depicts the fork. It is quick to build but duplicates effort, since programmers write queries for both systems. Newer efforts do both in one system (p. 1071).

**22.8.1 Routing of Tuples**

- **Logical routing** uses a **DAG** with operators as nodes. Each output tuple goes along all out-edges, and each operator receives from all in-edges. Entry points are **data source** nodes and exit points are **data sink** nodes (Figure 22.8a, pp. 1071–1072).
- **Apache Storm** defines the graph in a configuration file called a **topology**. Sources are **spouts** and operators are **bolts** (p. 1072).
- **Publish-subscribe (pub-sub)**: data are published with a **topic**, and every subscriber to that topic gets a copy. Each data source and each operator output gets a unique topic. Operators subscribe to their input topics and publish to their output topic, and sinks subscribe to the topics they consume. Operators are easy to add or remove (Figure 22.8b, p. 1072).
- **Apache Kafka** retains published tuples for a **retention period** even without subscribers, so delayed or failed consumers can catch up. Google's **Millwheel** and **Muppet** say "stream" for topic (p. 1072).
- **Physical routing**: each logical operator has multiple physical instances, and a partitioning function picks the instance. In Kafka a topic is split into **topic-partitions**, and each tuple goes to one of them. A **partition key** ensures that tuples with the same key reach the same partition (pp. 1072–1073).
- A Kafka **consumer group** is a logical operator, and its consumers are physical instances. Each tuple goes to one consumer in the group. All tuples of a topic-partition go to one consumer, and one consumer may get several partitions (many-to-one). **Kafka Streams** is a client library of algebraic stream operations (p. 1073).

**22.8.2 Parallel Processing of Stream Operations**

- Selection and projection run in parallel on different tuples. Grouping must bring a group's tuples to one machine. Pre-aggregation reduces the transfer, but group information must still reach one machine (p. 1073). Footnote 6: with windowing, a group is the tuples in a window with the same grouping values.
- **Windows** are usually time-based, or count-based. Once the system knows that future tuples will be past a window's end (e.g. 5-minute windows), that window's aggregates can be output. Windows, unlike groups, can overlap (pp. 1073–1074).
- With overlapping windows plus grouping, **partition on the grouping attributes only**, or tuples in several windows would be sent several times (p. 1074).
- **User-defined operators** are parallelized by giving each tuple a key and routing all tuples with a key to one instance (p. 1074).
- Operators keep **state**: window contents, fine-grained aggregates (per minute) for coarser ones (per hour), and local variables of user-defined operators. State stored **locally** is cheaper but riskier on failure than state in a parallel data-storage system (p. 1074).

**22.8.3 Fault Tolerance with Streaming Data**

- Re-executing queries does not fit streaming: applications are latency sensitive, and output is continuous, so re-execution could produce duplicate outputs (p. 1074).
- Delivery guarantees (p. 1074):
  - **at-least-once**: each tuple output at least once; duplicates possible during recovery;
  - **at-most-once**: no duplicates, but tuples may be lost on failure;
  - **exactly-once**: each tuple delivered exactly once regardless of failures. Most applications need this.
- Systems track what each operator processed and output, and drop duplicates by comparing with earlier output. This is valid only if normal processing guarantees no duplicates, or genuine duplicates would be removed (p. 1075).
- **Fault tolerance in the routing layer**: Kafka stores each topic-partition on two or more nodes and on disk. A failed operator is restarted elsewhere, with input consumption points recorded at least periodically, and input replayed from a point where it can produce all tuples not yet output. This is easy for stateless operators. Stateful ones must restore state: a window operator replays from the window start (p. 1075). (The extraction reads "operators without any state need to do extra work"; from context, *stateful* operators are meant.)
- **Checkpointing**: for large windows, periodically checkpoint state with the input positions processed, then restore the latest checkpoint and replay only later tuples. Local checkpoints block progress until the node recovers, while checkpoints in a distributed file system or parallel store let the work restart on another node (p. 1075).
- Without underlying support, operators can keep all output tuples until no consumer can need them (p. 1075).
- For low latency under failure, run **replicas** of each operator concurrently: a **primary copy** and a **hot-spare replica** (Section 19.7), without emitting duplicates (pp. 1075–1076).

### 22.9 Distributed Query Processing

- The need first came from querying geographically distributed databases. Today it comes from organizations whose data lives in many different databases and storage systems (p. 1076).

**22.9.1 Data Integration from Multiple Data Sources**

- Legacy systems and mergers leave different databases with different models, languages and concurrency control. Some sources are storage systems, files or cloud web services. Migration is expensive, so the alternative is a logical integrated view: a software layer giving logical but not physical integration, sometimes called a **federated database system** (p. 1076).
- Three approaches (pp. 1076–1077):
  - **Federated database approach**: a common **global schema** over each site's **local schema**, built by **schema integration**. Queries on the global schema are translated to local queries, and results are translated back and combined. Systems that support global queries but not updates are **mediator systems**.
  - **Data virtualization**: access to multiple sources with no common schema. Users know the different schemas but not where data are stored or how to combine them.
  - **External data**: the DBA provides schema, connection and authorization information for data in other databases. **Foreign tables** are views whose data live in an external source, readable and possibly updatable. The goal is access, not a full distributed database. **SQL MED** (Management of External Data) is the standard.
- SQL sources are accessed by ODBC/JDBC. Non-SQL stores such as HBase use their APIs (p. 1077).
- A **wrapper** gives a view of a source's data in a desired schema, such as the global schema, and can give a relational view of nonrelational sources (web services, flat files like web logs, directories). Wrappers translate queries to the local schema and results back. They are provided by sites or written as part of the federated system (p. 1077).
- **Data warehouses** (Section 11.2) are the main alternative for decision support only: periodic or continuous import, cleaning, and centralized schema. Costs: expensive at scale, and queries miss the latest data. Benefits: more efficient queries, with no load on the sources (pp. 1077–1078).
- **Data lake**: data in multiple storage systems and formats, including files, queried from one system. No up-front preprocessing, but more effort when writing queries (p. 1078).

**22.9.2 Schema and Data Integration**

- Schema integration is hard mainly because of **semantic heterogeneity**: the same attribute names may mean different things (p. 1078).
- **Global-as-view (GAV)**: views at each site transform local data to the global schema, and the global relation is the **union of those views** (p. 1078). Worked example in Highlights.
- GAV makes **queries** easy to translate. **Updates** are harder, since the translation may not be unique (Section 4.2) (p. 1079).
- **Local-as-view (LAV)**: each site's local data are defined as a **view on the global relation**. It handles duplication across sites and update translation. Example: `student` split by dept_name, Comp. Sci. at s3 and the rest at s4. The optimizer can then send a Comp. Sci. query only to s3 (pp. 1079–1080).
- **Data-level differences**: unsupported types; physical representation (8-bit ASCII vs 16-bit Unicode, floating-point formats, big- vs little-endian integers); semantics (length in inches vs millimeters). One representation must be chosen, and conversions are put in the mapping views (p. 1080).
- **Different names for the same entity**: "Cologne" vs "Köln". Fixes: globally unique naming (ISO codes for countries and states/provinces, the GeoNames database at www.geonames.org) mapped in the views, or declared **name equivalences**, as in the **Linked Data** project over RDF (Section 8.1.4), where querying is more complicated (p. 1080).
- The views can also materialize the global data into a warehouse, where updates must then be propagated (p. 1080).

**22.9.3 Query Processing Across Multiple Data Sources**

- Naively, all required data are fetched to one database. A highly selective condition should instead be **pushed to the source** if it supports it (pp. 1080–1081).
- Sources differ in capability: storage systems may only select on keys, web sources may restrict or require selections on certain fields, and SQL sources can do joins and aggregation. Queries are split between source and issuing site. Cost is local execution plus data transfer, and over a low-bandwidth WAN, transfer must be minimized (p. 1081).
- **22.9.3.1 Join Locations and Join Ordering.** For `r1 ⋈ r2 ⋈ r3` with ri at Si and the result needed at SI (p. 1081):
  - ship all three to SI and optimize locally (Chapter 16 techniques);
  - ship r1 to S2, compute `temp1 = r1 ⋈ r2`, ship temp1 to S3, compute `temp2 = temp1 ⋈ r3`, ship temp2 to SI;
  - the same with S1, S2, S3 in other roles, and other strategies.
- No strategy is always best. Factors: data volume shipped, the per-block transmission cost between sites, and relative processing speeds. Shipping everything to SI loses useful indices at S2 and S3, which would have to be re-created (extra processing and disk access) or replaced by a costlier join. The optimizer chooses by cost estimates of intermediate sizes, transmission and processing (pp. 1081–1082).
- **22.9.3.2 Semijoin Strategy.** For `r1 ⋈ r2` with the result at S1: if many r2 tuples join with nothing, shipping r2 wastes network. The five-step strategy, its proof, the semijoin definitions and the Bloom-filter implementation are in Highlights (pp. 1082–1084).
- **22.9.3.3 Distributed Query Optimization.** Four extensions (p. 1084):
  1. Record **data location as a physical property**, like sort order. An exchange operation moves data between sites as a sort creates an order.
  2. Track **where each operator executes**, considering alternative sites per algorithm. An operator's inputs must have the property of being at that site.
  3. Consider **semijoins** to cut transfer. As naive logical rules they blow up the search space, so as a heuristic they are applied **only on database tables, never on intermediate join results**.
  4. Use **schema information** to restrict the sites involved: with the LAV split, a selection `dept_name = 'Comp. Sci.'` need not involve s4. If s5 is a replica of s3, run at whichever is cheaper, not both.

**22.9.4 Distributed Directory Systems**

- A **directory** lists information about a class of objects such as persons. It is used to look up an object, or in reverse, to find objects meeting a requirement. Directory access protocols standardize access (p. 1084).
- **DNS** maps domain names such as db-book.com or www.cs.yale.edu to IP addresses, which the network routes on. **LDAP** (Lightweight Directory Access Protocol) is widely used for organizational data (pp. 1084–1085).
- Why not just a relational database with JDBC/ODBC (p. 1085)?
  1. Directory protocols are simplified for limited access types and evolved in parallel with database access standards.
  2. They support **hierarchical naming**, like file system paths: yale.edu belongs to Yale, iitb.ac.in to IIT Bombay, and cs.yale.edu and math.yale.edu are Yale subdomains.
  3. Most important for distribution: data are **stored and controlled in a distributed, hierarchical manner**. Yale's DNS server holds Yale's machines, and possibly delegates to the CS and Math servers. Queries are **forwarded automatically** to the site holding the data, and replication keeps data available.
- LDAP organizational data includes employee identifier, name, email, organization unit, room, phone and an (encrypted) password. LDAP directories are widely used for **authentication** (Section 25.5) (p. 1085).
- Such directories are often centralized today, and some implementations store data in relational databases. The standardized representation and protocol keep them in wide use (p. 1086).

### 22.10 Summary

- The summary restates the chapter (pp. 1086–1088): hybrid architectures; interquery vs intraquery parallelism; intraoperation parallelism as the key to scaling; sort, selection, duplicate elimination, projection and aggregation as the most parallelizable operations; range-partitioning sort and parallel external sort-merge; parallel joins; skew remedies (balanced partitioning vectors, histograms, virtual nodes); MapReduce, its fault tolerance and algebraic extensions, with **Hive** compiling SQL into MapReduce; pipelined (push, with buffers) and independent parallelism; the exchange operator; fault tolerance for very large systems; shared-memory optimizations; resource-consumption vs response-time cost models, partitioning and materialized views; parallel streaming with publish-subscribe (Kafka) and exactly-once semantics; data integration with external data, GAV and LAV; Bloom-filter semijoins; and distributed directory systems.

## Key terms

| Term | Meaning |
|---|---|
| Interquery parallelism | Multiple queries executed in parallel across nodes; raises throughput, not individual response time (p. 1039) |
| Intraquery parallelism | Parts of one query executed in parallel across nodes (p. 1039) |
| Intraoperation parallelism | A single operation processed in parallel across nodes (p. 1040) |
| Interoperation parallelism | Different operators of a query executed in parallel; pipelined or independent (p. 1040) |
| Data parallelism | The same operation executed in parallel on different data sets (p. 1042) |
| Range-partitioning sort | Range-partition on the sort key, then sort each partition locally (p. 1041) |
| Parallel external sort-merge | Sort locally, then range-partition the sorted runs and merge at receivers (pp. 1042–1043) |
| Virtual-node partitioning | Many more virtual than real nodes, mapped (e.g. round-robin) to real nodes to spread skew (p. 1042) |
| Partitioned join | Both inputs partitioned by the same function on the join attributes, then joined locally (pp. 1043–1044) |
| Partitioned parallel hash join | Partitioned join using hash join locally, with local hash h1() ≠ h0() (p. 1045) |
| Asymmetric fragment-and-replicate / broadcast join | Partition one relation, replicate the other to all nodes (p. 1046) |
| Symmetric fragment-and-replicate | r in n parts, s in m parts, node N_{i,j} joins ri with sj; needs m ∗ n nodes (p. 1046) |
| Join skew avoidance | Partitioning chosen to balance join work, e.g. virtual nodes (p. 1048) |
| Work stealing | An idle processor takes queued work from a busy one (p. 1048) |
| Partial aggregation | Aggregate locally before repartitioning, then aggregate the partial results (p. 1049) |
| Intermediate key | The key of a (key, value) record emitted by map() (p. 1050) |
| Task / worker | Unit of processing one input piece (≈ virtual node) / process executing map or reduce (≈ real node) (p. 1051) |
| Reduce task | One partition of map output, by reduce key, assigned to a worker (p. 1052) |
| Combiner | MapReduce counterpart of partial aggregation (p. 1052) |
| Pipelined parallelism | Producer and consumer operators running simultaneously on different nodes or cores (p. 1053) |
| Push vs pull model | Producer-driven vs demand-driven pipelining; push is preferred in parallel systems (p. 1053) |
| Independent parallelism | Parallel execution of operations that do not depend on one another (p. 1054) |
| Exchange operator | Repartitions data (hash, range, broadcast, to one node); the only operator moving data between nodes (p. 1055) |
| Random merge / ordered merge | Destination stores tuples in arrival order / merges sorted inputs preserving order (p. 1056) |
| Straggler node | A node that runs very slowly instead of failing (p. 1060) |
| Resilient Distributed Dataset (RDD) | Spark collection whose creating operations are tracked so it can be regenerated (p. 1061) |
| Morsel | Small piece of the probe relation processed one at a time by shared-memory threads (p. 1063) |
| NUMA | Non-Uniform Memory Access: memory banks linked to processors, local access cheaper (p. 1063) |
| SIMD | Single Instruction Multiple Data, e.g. GPUs (p. 1064) |
| Resource consumption cost model | Sum of CPU, I/O and network costs of the plan (pp. 1065–1066) |
| Response-time cost model | Estimates time to completion, e.g. max(CPU, I/O) with overlap (p. 1066) |
| Colocation | Storing tuples a query needs together at one node (p. 1068) |
| Lambda architecture | Incoming stream forked to storage and to a streaming system (p. 1071) |
| Topology / spout / bolt | Apache Storm's graph / source node / operator node (p. 1072) |
| Publish-subscribe (pub-sub) | Data published with a topic and delivered to all topic subscribers (p. 1072) |
| Retention period | How long Kafka keeps tuples for a topic, even without subscribers (p. 1072) |
| Topic-partition / consumer group | Kafka partition of a topic / logical operator whose consumers are physical instances (p. 1073) |
| At-least-once / at-most-once / exactly-once | Stream output delivery guarantees (p. 1074) |
| Hot-spare replica | Concurrently running operator copy taking over from the primary (p. 1076) |
| Federated database system | Software layer giving logical integration without physical integration (p. 1076) |
| Global schema / local schema / schema integration | Common schema / each source's schema / building the first from the second (p. 1076) |
| Mediator system | Supports a common schema and queries, but not updates (p. 1077) |
| Data virtualization | Access to many sources without enforcing a common schema (p. 1077) |
| External data / foreign table | Data in external sources accessible from a database / a view whose data live externally (p. 1077) |
| SQL MED | SQL standard part for Management of External Data (p. 1077) |
| Wrapper | Provides a view of a source in a desired schema and translates queries and results (p. 1077) |
| Data lake | Data in many systems and formats, queried from one system without preprocessing (p. 1078) |
| Global-as-view (GAV) | Global relation defined as a union of views over local data (p. 1078) |
| Local-as-view (LAV) | Local data defined as views on the global relation (p. 1079) |
| Semijoin `r1 ⋉ r2` | `Π_{R1}(r1 ⋈ r2)`: tuples of r1 that contribute to the join (p. 1082) |
| Bloom filter | Bitmap-based probabilistic structure overapproximating a set; false positives, no false negatives (p. 1083) |
| Directory | Listing of information about a class of objects; DNS and LDAP are examples (pp. 1084–1085) |

## Highlights — must know

### Forms of parallelism

| Form | What runs in parallel | Scales? | Main use |
|---|---|---|---|
| Interquery | Different queries | Yes, in throughput | Transaction processing (p. 1039) |
| Intraoperation | One operator over partitions | Best (many tuples) | Large decision-support queries (p. 1040) |
| Pipelined (interop.) | Producer and consumer | Poorly | Avoiding disk writes of intermediates (p. 1053) |
| Independent (interop.) | Unrelated subexpressions | Poorly | Low degrees of parallelism (p. 1055) |

### Parallel join choices

| Technique | Join conditions | Outer joins | When |
|---|---|---|---|
| Partitioned join (range or hash on join attrs, same function for both) | Equi-joins, natural joins | Left, right and full | Default for equi-joins (pp. 1043–1044) |
| Asymmetric fragment-and-replicate (broadcast) | Any θ | `r ⟕_θ s` only if s is replicated; never full outer | One small relation, even for equi-joins (pp. 1046–1047) |
| Symmetric fragment-and-replicate | Any θ | None | Non-equi joins of two large relations; each r tuple copied m times, each s tuple n times (pp. 1046–1047) |

### Selection placement (p. 1049)

| Predicate | Partitioning of r | Nodes involved |
|---|---|---|
| `ai = v` | On ai | One |
| `l ≤ ai ≤ u` | Range on ai | Those whose range overlaps [l, u] |
| Anything else | Any | All |

### Partial aggregation (p. 1049)

For `_{A}γ_{sum(B)}(r)`:

1. At each Ni, compute `_{A}γ_{sum(B)}(local r)`: one tuple per local A value.
2. Exchange: hash- or range-partition those partial sums on A.
3. At each Ni, sum the partial sums per A.

It works for sum, min and max. In MapReduce terms it is a **combiner**.

### Response-time cost formulas (p. 1066)

| Situation | Resource consumption | Response time |
|---|---|---|
| One operation overlapping CPU and I/O | CPU cost + I/O cost | **max(CPU cost, I/O cost)** |
| o1, o2 pipelined on one node (CPU c1, c2; I/O io1, io2) | c1 + io1 + c2 + io2 | **max(c1 + c2, io1 + io2)** |
| o1, o2 executed sequentially | c1 + io1 + c2 + io2 | **max(c1, io1) + max(c2, io2)** |
| Operation over many nodes | sum of node costs (uniform 1/n assumed) | start-up cost plus **the slowest node's completion time** (skew) |

The last row is prose in the book, not a formula. Resource-consumption costing assumes each of n nodes gets 1/n of the input, and exchange cost is estimated from topology, data volume and bandwidth with equal load (p. 1066).

### Exchange operator (pp. 1055–1057)

- Partition at sources: hash, range, **broadcast**, or all to one node. Merge at destinations: **random** or **ordered**.
- Only exchange moves data, so local operators are unchanged. It gives push between nodes and pull within a node.
- In optimization, exchange operators are added for a required **partitioning property**, as sorts are added for a required **sort order** (p. 1067). In distributed optimization, location is the property (p. 1084).

### Parallel plan for `_{r.C, s.D}γ_{sum(s.E)}(r ⋈_{r.A=s.B} s)` (pp. 1057–1060)

| Exchange | Partitions on | Purpose |
|---|---|---|
| E1 | r.A | Bring r to join partitions |
| E2 | s.B | Bring s to join partitions |
| E3 | (r.C, s.D) | Bring groups together for aggregation |
| E4 | to one site | Collect the result |

With partial aggregation, HA1 runs before E3 and HA2 after it. Because HA1 is blocking, the pipelined stage ends at HA1.

### Partitioning choice example (p. 1065)

- For the join `r ⋈_{r.A=s.A ∧ r.B=s.B} s` alone: partition on (r.A, r.B) and (s.A, s.B), which gives the least skew.
- For `_{r.A}γ_{sum(s.C)}(r ⋈_{r.A=s.A ∧ r.B=s.B} s)`: partition on r.A and s.A. There is no repartition before the aggregate, which is good if r.A and s.A have high cardinality and few duplicates.

### MapReduce fault tolerance (pp. 1060–1061)

| Stage output | Stored where | On failure |
|---|---|---|
| Map | Local files (replication too costly) | Redo the map on a backup node; reducers fetch from it |
| Reduce | Replicated distributed FS / storage | Redo only unfinished reducers; finished ones never rerun |

The cost is no pipelining between stages, since everything is materialized. Stragglers are re-executed elsewhere. Spark instead uses RDD lineage, plus replication and local copies at shuffles.

### Stream delivery semantics (p. 1074)

| Semantics | Duplicates? | Loss? |
|---|---|---|
| At-least-once | Possible during recovery | No |
| At-most-once | No | Possible |
| Exactly-once | No | No (what most applications require) |

### GAV example (pp. 1078–1079)

- Site s1: `student1(ID, name, dept_name)` and `studentCreds(ID, tot_cred)`.
- Site s2: `student2(ID, name, tot_cred)` and `studentDept(ID, dept_name)`.
- Global: `student(ID, name, dept_name, tot_cred)`.

```sql
create view student_s1(ID, name, dept_name, tot_cred) as
    select ID, name, dept_name, tot_cred
    from student1, studentCreds
    where student1.ID = studentCreds.ID;

create view student_s2(ID, name, dept_name, tot_cred) as
    select ID, name, dept_name, tot_cred
    from student2, studentDept
    where student2.ID = studentDept.ID;

-- global student = student_s1 union student_s2
```

### LAV example (p. 1079)

```sql
create view student_s3 as
    select *
    from student
    where student.dept_name = 'Comp. Sci.';

create view student_s4 as
    select *
    from student
    where student.dept_name != 'Comp. Sci.';
```

A query for Comp. Sci. students only needs site s3 (p. 1080, p. 1084).

### Semijoin strategy (pp. 1082–1083)

To compute `r1 ⋈ r2`, with r1 at S1, r2 at S2, schemas R1 and R2, and the result at S1:

1. Compute `temp1 ← Π_{R1 ∩ R2}(r1)` at S1.
2. Ship temp1 from S1 to S2.
3. Compute `temp2 ← r2 ⋈ temp1` at S2.
4. Ship temp2 from S2 to S1.
5. Compute `r1 ⋈ temp2` at S1. This equals `r1 ⋈ r2`.

**Correctness**: step 5 computes `r1 ⋈ r2 ⋈ Π_{R1 ∩ R2}(r1)`. Since join is associative and commutative, this is `(r1 ⋈ Π_{R1 ∩ R2}(r1)) ⋈ r2`. Since `r1 ⋈ Π_{R1 ∩ R2}(r1) = r1`, the result is `r1 ⋈ r2` (p. 1082).

**Definitions** (p. 1082):

```text
r1 ⋉ r2    ≝  Π_{R1}(r1 ⋈ r2)          natural semijoin
r1 ⋉_θ r2  ≝  Π_{R1}(r1 ⋈_θ r2)        theta semijoin
```

In step 3, `temp2 = r2 ⋉ r1`. The strategy pays when few r2 tuples contribute, which is likely if r1 results from a selection. The cost is shipping `Π_{R1 ∩ R2}(r1)`, and the gain is shipping only `r2 ⋉ r1` instead of all of r2. For many relations it extends to a series of semijoin steps chosen by the optimizer (p. 1083).

**Bloom-filter overapproximation** (p. 1083):

1. Take a bitmap b of m bits, all 0.
2. Hash the join attributes of each r1 tuple into 0 … (m − 1) and set that bit.
3. Send b, which is much smaller than r1, to r2's site.
4. Keep each r2 tuple whose hashed bit is 1. The result is a superset of `r2 ⋉ r1`.
5. Ship the result to S1 and compute `r1 ⋈ result`. The join removes false positives.

- **False positive**: v2 hashes to the same bit as v1 ∈ r1, so r2 tuples with v2 pass. A tuple whose value **is** in r1 is never rejected, which ensures correctness.
- Size the filter at a few times the estimated number of distinct join values. With k > 1 independent hash functions, set k bits, and a value is absent if any of its k bits is 0.
- **With 10n bits for n distinct join values and k = 7 hash functions, the false positive rate is about 1%** (pp. 1083–1084).

### Distributed optimizer extensions (p. 1084)

1. Location is a physical property, and exchange moves data between sites.
2. Operator execution site is a choice per algorithm.
3. Semijoins are applied only on base tables, never on intermediate join results (heuristic).
4. Schema information (LAV partitioning, replicas) prunes the sites involved.

## Illustrations

Parallel sorting (Figure 22.1, p. 1042):

```text
(a) Range-partitioning sort              (b) Parallel external sort-merge

 r1 ──┐            ┌─> r1' ─ local sort    r1 ─ local sort ──┐            ┌─> merge ─ r1'
 r2 ──┼─ range  ───┼─> r2' ─ local sort    r2 ─ local sort ──┼─ range  ───┼─> merge ─ r2'
 r3 ──┤ partition  ├─> r3' ─ local sort    r3 ─ local sort ──┤ partition  ├─> merge ─ r3'
 rn ──┘            └─> rm' ─ local sort    rn ─ local sort ──┘ (sorted    └─> merge ─ rm'
                                                                streams)
 1. range partition  2. local sort        1. local sort    2. range partition and merge
```

Sending in blocks to avoid sequential receiving (p. 1043):

```text
naive:    round 1: all nodes -> N1   round 2: all nodes -> N2   ...  (one receiver at a time)
blocked:  round 1: every Ni sends block 1 of S_{i,j} to every Nj
          round 2: every Ni sends block 2 of S_{i,j} to every Nj  ...  (all receive in parallel)
```

Partitioned parallel join (Figure 22.2, p. 1044):

```text
 r1 ──┐        ┌─ r1'   s1' ─┐        ┌── s1
 r2 ──┼─ part ─┼─ r2'   s2' ─┼─ part ─┼── s2
 r3 ──┤        ├─ r3'   s3' ─┤        ├── s3
 rn ──┘        └─ rm'   sm' ─┘        └── sn
 Step 1: partition r   Step 2: partition s (same function)
 Step 3: each node Ni computes ri' ⋈ si'
```

Fragment-and-replicate (Figure 22.3, p. 1047):

```text
(a) Asymmetric                     (b) Symmetric: s split into s1..sm (columns),
                                       r split into r1..rn (rows)
  r1 ─ N1 ┐                              s1     s2     s3   ...   sm
  r2 ─ N2 │                        r1  N1,1   N1,2   N1,3   ...  N1,m
  r3 ─ N3 ├── all of s at each     r2  N2,1   N2,2   N2,3   ...  N2,m
  .    .  │   node (broadcast)     r3  N3,1   N3,2   ...
  rn ─ Nn ┘                        .
                                   rn  Nn,1   ...                Nn,m
                                   ri copied along row i, sj copied down column j
```

Parallel MapReduce job (Figure 22.4, p. 1051):

```text
                     User Program
                  copy |  copy  | copy
                       v        v
                     Master
           assign map /          \ assign reduce
 Input partitions    v            v                     Output files
  Part 1 ─┐
  Part 2 ─┼─ read ─> Map 1 ─┐  local     ┌─> Reduce 1 ─ write ─> File 1
  Part 3 ─┤          Map 2 ─┼─ write ──> │   Reduce 2 ─────────> File 2
  Part p ─┘          Map n ─┘ intermediate   Reduce m ─────────> File m
                               files  (remote read, sort)
```

Producer and consumer with buffers (Figure 22.5, p. 1054):

```text
(a) same node:      producer ──> [ shared-memory buffer ] ──> consumer

(b) across network: producer ──> [ buffer ] ══ network ══> [ buffer ] ──> consumer
                    (tuples sent in batches)
```

Exchange operator (Figure 22.6, p. 1055):

```text
 r1 ─ Partition ─┐         ┌─ Merge ─ r1'
 r2 ─ Partition ─┼── all ──┼─ Merge ─ r2'      Partition: hash | range | broadcast | to one node
 r3 ─ Partition ─┤ to all  ├─ Merge ─ r3'      Merge:     random | ordered
 rn ─ Partition ─┘         └─ Merge ─ rm'
```

Parallel plans (Figure 22.7, p. 1058; [ ] = pipelined stage, E = exchange):

```text
(b) sequential:   [ r ─ Loc.Part. ]
                  [ s ─ Loc.Part. ]
                  [ HJ ─ HA ] ─ result

(c) parallel:     [ r ─ E1(r.A) ─ Loc.Part. ]
                  [ s ─ E2(s.B) ─ Loc.Part. ]
                  [ HJ ─ E3(r.C,s.D) ─ HA ] ─ E4(collect) ─ Result

(d) with partial  [ r ─ E1(r.A) ─ Loc.Part. ]
    aggregation:  [ s ─ E2(s.B) ─ Loc.Part. ]
                  [ HJ ─ HA1 ]
                  [ E3(r.C,s.D) ─ HA2 ] ─ E4(collect) ─ Result
```

Stream routing (Figure 22.8, p. 1071):

```text
(a) DAG                                 (b) Publish-subscribe

 Source ─┐                               Source ─┐                ┌─> Op ─> Op ─┐
 Source ─┴─> Op ─┐                       Source ─┤   ┌──────────┐ │             ├─> Sink
 Source ────────>├─> Op ──> Sink         Source ─┼──>│ pub-sub  │<┤             ├─> Sink
 Source ─┬─> Op ─┘                       Source ─┤   │ system   │ │             ├─> Sink
 Source ─┘     └──> Op ──> Sink          Source ─┘   └──────────┘ └─> Op ─> Op ─┘
                                         every source and operator output is a topic;
                                         operators and sinks subscribe, operators publish
```

Semijoin strategy (pp. 1082–1083):

```text
      S1 (holds r1, wants r1 ⋈ r2)                     S2 (holds r2)
  1. temp1 = Π_{R1∩R2}(r1)
     (or a Bloom-filter bitmap b) ──── 2. ship ────>
                                                   3. temp2 = r2 ⋈ temp1  (= r2 ⋉ r1,
                                                      superset if Bloom filter)
                                 <──── 4. ship ────
  5. r1 ⋈ temp2  = r1 ⋈ r2
```

Data integration layers (pp. 1076–1079):

```text
               queries on global schema  student(ID, name, dept_name, tot_cred)
                              |
              federated system / mediator
               /              |                \
         wrapper           wrapper           wrapper
            |                 |                 |
   GAV:  student_s1 ∪     student_s2        (files, web services, HBase ...)
         (view over       (view over
          student1 ⋈       student2 ⋈
          studentCreds)    studentDept)
   LAV:  student_s3 = σ_{dept_name='Comp. Sci.'}(student)
         student_s4 = σ_{dept_name≠'Comp. Sci.'}(student)
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz et al. Ch 22 | Elmasri & Navathe |
|---|---|---|
| Parallel vs distributed | Parallel: shared nothing, data partitioned, decision-support queries. Distributed (22.9): integrating heterogeneous sources | Ch 23.7.1: shared memory and shared disk are parallel DBMSs. Shared nothing resembles a DDB but its nodes are symmetric and homogeneous |
| Parallel operators | Full treatment: parallel sort, partitioned join, fragment-and-replicate, aggregation with partial aggregation, skew, work stealing | No chapter on parallel relational operators. The closest material is Ch 25.4.2, joins in MapReduce |
| Joins in MapReduce | Map and reduce as generalized project and user-defined aggregation; combiners = partial aggregation | Ch 25.4.2: sort-merge, map-side hash (≈ broadcast join), partition, bucket and N-way joins; heavy skewed values get their own reduce tasks |
| Exchange operator, push/pull, response-time cost | Covered (22.5.2, 22.7.2) | Not covered. Ch 25.5.3 Tez streams rows between DAG vertices, the same idea as pipelining across stages |
| Fault tolerance | Local map output, replicated reduce output, stragglers, Spark RDD lineage | Ch 25.4.1: task, TaskTracker and JobTracker failures, re-execution. Ch 25.6 introduces Spark and RDDs |
| Distributed query processing stages | Locations and execution sites as physical properties in an extended optimizer (22.9.3.3) | Ch 23.5.1: four stages (query mapping, localization, global optimization, local optimization) |
| Data transfer cost | Strategies for `r1 ⋈ r2 ⋈ r3` across three sites, in prose with no numbers | Ch 23.5.2: worked byte counts for EMPLOYEE (1,000,000 bytes) and DEPARTMENT (3,500 bytes) |
| Semijoin | `r1 ⋉ r2 ≝ Π_{R1}(r1 ⋈ r2)`, five-step strategy with proof, **Bloom-filter** overapproximation (10n bits, k = 7 ≈ 1%) | Ch 23.5.3: `R ⋉_{A=B} S` = `π_R(R ⋈_{A=B} S)`, ship `π_B(S)`. Notes it is not commutative. No Bloom filters |
| Federation / integration | Federated, data virtualization, external data (SQL MED, foreign tables), wrappers, **GAV vs LAV**, data lakes | Ch 23.6: federated vs multidatabase systems and autonomy. Ch 23.7.3: Sheth–Larson five-level schema (local, component, export, federated, external) |
| Streaming | Routing (DAG, pub-sub, Kafka), windows, exactly-once, checkpoints | Only names Storm and Spark-Streaming as YARN frameworks (Ch 25.5.3, 25.6) |
| Directories | DNS, LDAP (22.9.4) | Not covered in Ch 23/25 |

Terminology: Silberschatz says "site" in 22.9 and "node" elsewhere. Elmasri & Navathe's "query localization" corresponds roughly to the LAV-based site pruning here.

## Common pitfalls

- Thinking interquery parallelism speeds up a query. It raises throughput only. Each query runs no faster than in isolation (p. 1039).
- Using different partitioning functions for r and s in a partitioned join. Both must use the same range vector or the same hash function (p. 1044).
- Reusing the cross-node hash function h0() for the local hash join. h1() must differ from h0() (p. 1045).
- Believing partitioned join handles inequality joins. Only fragment-and-replicate works for arbitrary θ (p. 1046).
- Dismissing broadcast join for equi-joins. When one relation is small, replicating it can beat repartitioning the large one (p. 1046).
- Computing `r ⟕_θ s` with r replicated and s fragmented. A node cannot decide locally to null-pad. Symmetric fragment-and-replicate supports no outer join at all (p. 1047).
- Balancing tuple counts and calling it skew-free. Joins need balanced **execution time**, and frequent values in both inputs can still cause skew (p. 1048).
- Expecting pipelined parallelism to scale. Chains are short, blocking operators break them, and one dominant operator limits speedup (p. 1053).
- Assuming pull is right for parallel pipelines. Push is preferred, and exchange can provide push between nodes while local operators still pull (pp. 1053, 1057).
- Forgetting that a blocking operator ends a pipelined stage: with partial aggregation, HA1 ends the first stage (p. 1059).
- Treating resource-consumption cost as time to completion. Response time uses max() over overlapped resources, and the slowest node decides a parallel operation's time (p. 1066).
- Thinking MapReduce replicates map output. It is stored locally to save cost, and only reduce output is replicated (p. 1060).
- Mixing up GAV and LAV. In GAV the global relation is a view over local data. In LAV local data are views over the global relation (pp. 1078–1079).
- Thinking a Bloom filter can drop genuine join partners. It only gives false positives, which the final join removes (p. 1083).
- Applying semijoins everywhere in the optimizer. As a heuristic they are applied only to base tables, never to intermediate join results (p. 1084).

## Self-check

1. What is the difference between intraoperation and interoperation parallelism, and which scales better?
2. Describe parallel external sort-merge, and explain the execution skew problem in its merge phase and its fix.
3. Why can partitioned join not compute `r ⋈_{r.a<s.b} s`, and what does symmetric fragment-and-replicate cost in replication?
4. Which outer joins can asymmetric fragment-and-replicate compute, and under what condition?
5. Explain partial aggregation for sum(B) grouped by A, and name its MapReduce counterpart.
6. List the four partitioning options of the exchange operator and the two merge options. How is parallel external sort-merge expressed with it?
7. Give the response-time cost of two operations pipelined on one node, and of the same two run sequentially.
8. How does MapReduce achieve fault tolerance, and what overhead does this impose?
9. Write the five steps of the semijoin strategy for `r1 ⋈ r2` with the result at S1, and the definition of `r1 ⋉ r2`.
10. How does a Bloom filter implement `r2 ⋉ r1`, and what false-positive rate does the book quote?

<details><summary>Answers</summary>

1. Intraoperation parallelism runs one operation over many nodes. Interoperation parallelism runs different operators at once, pipelined or independent. Intraoperation scales better because a query has few operations but each processes many tuples (p. 1040).
2. Each node sorts its local data. The sorted data are range-partitioned with one shared vector and sent in sorted order. Receivers merge the incoming streams, and the runs are concatenated. Naively every node sends to N1 first, then N2, so receiving is sequential. The fix is to split each S_{i,j} into blocks and send block 1 to every Nj, then block 2, and so on, so all nodes receive in parallel (pp. 1042–1043).
3. With an inequality, every r tuple may join with some s tuple, so there may be no nontrivial partitioning where ri joins only si. Symmetric fragment-and-replicate needs at least m ∗ n nodes and replicates each r tuple m times and each s tuple n times (pp. 1046–1047).
4. `r ⟕_θ s`, for any θ, if s is replicated and r fragmented. It cannot do this with s fragmented, and it cannot compute the full outer join. Symmetric fragment-and-replicate computes no outer join (p. 1047).
5. Each node sums B per A value over its local tuples. The partial sums are partitioned on A and summed again, so fewer tuples are sent. It extends to min and max, and it corresponds to combiners in MapReduce (pp. 1049, 1052).
6. Partitioning is by hash, by range, by broadcast, or to a single node. Merging is random or ordered. Parallel external sort-merge is local sorting at the sources followed by an exchange with range partitioning and ordered merge (pp. 1055–1056).
7. Pipelined: max(c1 + c2, io1 + io2). Sequential: max(c1, io1) + max(c2, io2) (p. 1066).
8. Map output is written to local files. Reducers start only when they have all their data, and reduce output goes to replicated storage. A failed map is redone on a backup, and only unfinished reducers rerun. Stragglers are re-executed elsewhere. The overhead is that stages cannot be pipelined, because data are always materialized (pp. 1060–1061).
9. (1) `temp1 ← Π_{R1 ∩ R2}(r1)` at S1; (2) ship temp1 to S2; (3) `temp2 ← r2 ⋈ temp1` at S2; (4) ship temp2 to S1; (5) `r1 ⋈ temp2` at S1. The definition is `r1 ⋉ r2 ≝ Π_{R1}(r1 ⋈ r2)`, and in step 3, temp2 = r2 ⋉ r1 (p. 1082).
10. Hash the join attributes of each r1 tuple into an m-bit bitmap and set those bits. Send the bitmap to r2's site and keep r2 tuples whose bit is set. This gives a superset of r2 ⋉ r1, and the final join removes the false positives. With 10n bits for n distinct values and k = 7 hash functions, the false-positive rate is about 1% (pp. 1083–1084).

</details>
