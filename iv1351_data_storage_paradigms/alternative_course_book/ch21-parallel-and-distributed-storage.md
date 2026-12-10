# Chapter 21 — Parallel and Distributed Storage

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Eight: Parallel and Distributed Databases · pp. 1003–1036
> **IV1351 relevance:** **Supporting.** Background for the NoSQL part of the course: partitioning (round-robin, hash, range), skew, replication, distributed file systems and parallel key-value stores.
> **Main course book:** Elmasri & Navathe [Ch 23](../course_book/ch23-distributed-databases.md) (fragmentation, replication, allocation) and [Ch 24](../course_book/ch24-nosql-and-big-data-storage.md) (NoSQL, key-value stores, consistent hashing). HDFS is covered in [Ch 25](../course_book/ch25-mapreduce-and-hadoop.md).

## At a glance

- The chapter covers data storage and indexing in parallel database systems. The focus is on **shared-nothing** systems, but the techniques also apply to geographically distributed databases. "Data storage system" means both key-value stores and the storage/access layer of a parallel database (p. 1003).
- **Partitioning** in this book means **horizontal partitioning of tuples across nodes**. The three basic strategies are **round-robin**, **hash** and **range** partitioning. Round-robin suits full scans; hash suits point queries on the partitioning attribute; range suits point and range queries on it, but risks hot spots (pp. 1004–1007).
- **Skew** comes as attribute-value skew, partition skew and execution skew. The loss of speedup grows with the degree of parallelism. The remedies are **balanced range-partitioning vectors** (built by sorting or from a **histogram**), **virtual nodes**, and **dynamic repartitioning** by splitting **tablets**. **Consistent hashing** gives a fully distributed alternative (pp. 1007–1013).
- **Replication** is done per partition (tablet), usually two-way or three-way, with replicas spread within and across racks and data centers. A **master replica** per partition gives reads the latest value. Replicas are updated by **2PC**, **persistent messaging** (eventual consistency) or **consensus protocols** (pp. 1013–1016).
- **Parallel indexing**: a **local index** covers one node's tuples. A **global primary index** is just local indices on the partitioning attribute. A **global secondary index** is a separate relation ris = Π_{Ki,Kp,Ku}(r) partitioned on Ki, which acts as a materialized view (pp. 1017–1019).
- **Distributed file systems** (GFS, HDFS) split files into large blocks (typically 64 MB) and replicate each block, typically on three datanodes. A single **namenode** holds all metadata in memory. HDFS files are **write-once-read-many**: they can be appended to, but not updated (pp. 1019–1022).
- **Parallel key-value stores** offer `put`/`get` (plus range gets), flexible schemas (wide-column stores, document stores), elasticity, tablets with tablet servers and a master, and LSM trees on immutable files. Transactions are limited (often single-item or single-row atomicity), there are no declarative queries, and joins are done in application code or by materialization (pp. 1023–1031).

## Section by section

### Chapter introduction

- Chapter 20 showed that parallelism gives **speedup** (queries run faster with more processors and disks) and **scaleup** (larger workloads handled without longer response time by increasing the degree of parallelism). This chapter covers storage and indexing in parallel database systems (p. 1003).

### 21.1 Overview

- Partitioning is covered in 21.2–21.3, replication in 21.4 and parallel indexing in 21.5. The description focuses on **shared-nothing** parallel systems, but it also applies to **distributed database systems**, where data are stored in a geographically distributed manner (p. 1003).
- **Distributed file systems** run on many nodes and are a widely used way to store data in a parallel system (21.6) (p. 1003).
- Parallel storage and indexing are now widely used for **nonrelational data**: unstructured text and semi-structured XML or JSON. Such data are often kept in **parallel key-value stores**, which store data items with an associated key (21.7). The same partitioning techniques work for them (p. 1003).
- **Data storage system** is the book's umbrella term for key-value stores and for the data storage and access layer of parallel database systems. Query processing follows in Chapter 22, and transaction processing in Chapter 23 (p. 1003).

### 21.2 Data Partitioning

- In its simplest form, **I/O parallelism** reduces data retrieval time by partitioning data over multiple disks. Footnote 1: "disk" means any persistent storage device, including magnetic disks and SSDs (p. 1004).
- RAID partitions **blocks** across disks, usually round-robin: with n disks numbered 0 to n − 1, block i goes to disk **i mod n** (Section 12.5). Block-level partitioning gives no control over which tuples land on which node, so parallel databases partition at the level of **tuples** instead (p. 1004).
- With multiple nodes, each with several disks, parallel databases usually partition across **nodes** and leave it to each node's operating system to assign blocks to its local disks (p. 1004).
- **Horizontal partitioning**: the tuples of a relation are divided among many nodes so that each tuple resides on one node (p. 1004).
- **Vertical partitioning** (Section 13.6, columnar storage) is **orthogonal** to horizontal partitioning. Example: r(A, B, C, D) with primary key A can be split into r(A, B) and r(A, C, D) if many queries need B while C and D are large and rarely needed. After horizontal partitioning, the tuples at each node may also be stored vertically partitioned (p. 1004).
- Some vendors use "partitioning" for **intra-node partitioning**: r is split into physical relations r1, r2, …, rn on **one node**, and r becomes a view r1 ∪ r2 ∪ … ∪ rn. This keeps frequently accessed tuples apart from infrequently accessed ones and is different from partitioning across nodes (Section 25.1.4.3) (p. 1004).
- From here on, **partitioning** means horizontal partitioning across multiple nodes (p. 1004).

**21.2.1 Partitioning Strategies**

- There are n nodes, N1, N2, …, Nn. The extraction prints "N1, N1, … , Nn", an obvious typo (p. 1004). The three strategies (p. 1005):
  - **Round-robin**: scan the relation in any order and send the ith tuple to node N_((i−1) mod n)+1. This gives an even distribution: each node has approximately the same number of tuples.
  - **Hash partitioning**: one or more attributes are the **partitioning attributes**. A hash function with range {1, 2, …, n} is applied to them, and if it returns i the tuple goes to Ni. The book calls this a **declustering** strategy. Footnote 2: hash-function design is in Section 24.5.1.1.
  - **Range partitioning**: assigns contiguous attribute-value ranges to nodes, using a partitioning attribute A and a **partitioning vector** [v1, v2, …, v_(n−1)] with vi < vj whenever i < j. For t[A] = x: if x < v1, t goes to N1; if x ≥ v_(n−1), to Nn; if vi ≤ x < v_(i+1), to N_(i+1).
- **Figure 21.1**: the vector [15, 40, 75] maps values < 15 to Node 1, [15, 40) to Node 2, [40, 75) to Node 3 and [75, +∞] to Node 4 (p. 1005). The prose says "values > 75" go to Node 4, but the vector and the rule above put 75 itself on Node 4 too.
- **Maintaining the partitioning under updates** (pp. 1005–1006):
  1. **Insert**: send the tuple to the node chosen by the strategy.
  2. **Delete**: locate the tuple from its partitioning-attribute value (for round-robin, search **all** partitions), then delete it.
  3. **Update**: the location is unchanged under round-robin, or if no partitioning attribute changes. With range or hash partitioning and a changed partitioning attribute: (a) delete the original tuple from its old location, and (b) insert the updated tuple at the node the strategy now picks.

**21.2.2 Comparison of Partitioning Techniques**

- A partitioned relation can be read and written in parallel on all nodes, so transfer rates for whole-relation reads and writes are much faster (p. 1006).
- Three kinds of access (p. 1006):
  1. **Scanning** the entire relation.
  2. **Point queries**: locating tuples associatively, e.g. employee name = "Campbell".
  3. **Range queries**: e.g. 10000 < salary < 20000.
- **Round-robin** is ideal for reading the entire relation sequentially. Point and range queries are complicated, since all n nodes must be searched (p. 1006).
- **Hash partitioning** is best for **point queries on the partitioning attribute**. If a relation is partitioned on telephone number, "Find the record of the employee with telephone number = 555-3333" hashes 555-3333 and searches only that node. Directing a query to one node saves the start-up cost of a multi-node query and leaves the other nodes free (p. 1006).
  - Hash partitioning is also good for full scans. With a good randomizing hash function and partitioning attributes that form a **key**, each node holds about the same number of tuples, so a scan takes about **1/n** of the single-node time (p. 1007).
  - It is not good for point queries on **nonpartitioning** attributes, or for **range queries**, because hash functions do not preserve proximity. Range queries must scan all nodes (p. 1007).
- **Range partitioning** is good for point and range queries on the partitioning attribute. The partitioning vector narrows the search to exactly the nodes that could hold matching tuples (p. 1007).
  - If the queried range holds few tuples, the query usually goes to one node, which gives **higher throughput** with good response time.
  - If the range holds many tuples (a larger fraction of the domain), many tuples come from a few nodes. This causes an **I/O bottleneck (hot spot)**, an example of **execution skew**. Hash and round-robin would engage all nodes and give a faster response time for about the same throughput.
- Partitioning also affects joins (Sections 22.3, 22.4.1). In general, **hash or range partitioning is preferred to round-robin** (p. 1007).
- Partitioning matters for **large** relations. Small relations are best left unpartitioned, since each node would get only a few tuples. Partitioning pays off only if each node gets at least a few disk blocks of data. Medium-sized relations can be partitioned across some of the nodes rather than all of them (p. 1007).

### 21.3 Dealing with Skew in Partitioning

- With any technique other than round-robin, a high percentage of tuples may land in some partitions and fewer in others. This is **data distribution skew** (pp. 1007–1008). It has two causes (p. 1008):
  - **Attribute-value skew**: some values appear in the partitioning attributes of many tuples, and all tuples with the same value end up in the same partition. This affects both range and hash partitioning.
  - **Partition skew**: load imbalance in the partitioning even without attribute skew. It is likely with a carelessly chosen range vector, and less likely with hash partitioning if the hash function is good.
- **Skew grows worse with parallelism** (p. 1008). 1000 tuples in 10 parts: if one partition has 200 tuples, the speedup is **5** instead of 10. 100 parts (10 tuples on average): if one partition has 40, the speedup is **25** instead of 100.
- **Execution skew** can occur even with an even data distribution, if queries hit some partitions more often. Example: partitioned by timestamp, with most queries on recent tuples, the partition holding the recent tuples gets a much higher load (p. 1008).

**21.3.1 Balanced Range-Partitioning Vectors**

- A **balanced range-partitioning vector** distributes tuples evenly across nodes (p. 1008).
- **Construction by sorting**: sort on the partitioning attributes and scan in order. After every 1/n of the relation has been read, add the partitioning-attribute value of the **next** tuple to the vector, where n is the number of partitions (p. 1008).
- The drawback is the I/O cost of the initial sort. A precomputed **histogram** (frequency table) reduces it. Figure 21.2 shows a histogram for an integer attribute with values 1 to 25 in buckets 1–5, 6–10, 11–15, 16–20 and 21–25 (the bar heights cannot be read from the extraction). Histograms are small, so several can be kept in the system catalog. If none is stored, one can be approximated by **sampling** tuples from a random subset of disk blocks, which is much faster than sorting (p. 1009).
- This approach handles data-distribution skew. Handling execution skew is left as Exercise 21.3 (p. 1009).
- The approach is **static**. Vectors can be recomputed and the data repartitioned when skew is detected, but repartitioning is costly, and doing it periodically adds load that disturbs normal processing. 21.3.2 and 21.3.3 give dynamic, less disruptive techniques (p. 1009).

**21.3.2 Virtual Node Partitioning**

- Pretend there are **several times as many virtual nodes as real nodes**. Any partitioning technique maps tuples and work to virtual nodes, and virtual nodes are then mapped to real nodes (pp. 1009–1010). Footnote 3: earlier editions said **virtual processor**. The term changed because it now means something else in virtual machines (p. 1010).
- **Round-robin mapping**: with real nodes 1 to n, virtual node i goes to real node **((i − 1) mod n) + 1**. A range with too many tuples is split over several virtual-node ranges, and their extra work is spread over several real nodes (p. 1010).
- **Load-aware mapping**: track the tuple count and load (e.g. accesses per second) of each virtual node, and map so that both are balanced across real nodes. This minimizes both data-distribution skew and execution skew (p. 1010).
- The mapping is stored and used for routing. With virtual nodes numbered by consecutive integers, it is an array `virtual_to_real_map[]` of m entries, where entry i holds the real node for virtual node i (p. 1010).
- **Elasticity of storage**: when a node is added, some virtual nodes migrate to it without affecting the others. If each virtual node holds little data, migration is fast and causes little disruption (p. 1010).

**21.3.3 Dynamic Repartitioning**

- Virtual nodes do not help much if the distribution **changes over time**. Example: with partitioning by timestamp, the last range keeps getting new records while the other ranges get none, so even a balanced initial partitioning becomes skewed (p. 1010).
- Recomputing the whole scheme would move a significant number of records from each partition to the one before it in timestamp order. That is unreasonably expensive for large data (pp. 1010–1011).
- **Dynamic repartitioning with virtual nodes**: **split** a virtual node in two when it has too many tuples or too much load, much like a B+-tree node split. Then migrate one half to another real node to rebalance (p. 1011).
- Example: the virtual node for 2017-01-01 to MaxDate becomes overfull. If half its tuples are before 2018-01-01, split it into [2017-01-01, 2018-01-01) and [2018-01-01, MaxDate], then move one half to another real node (p. 1011).
- This is very widely used today. In data storage systems a **table** is a collection of data items. Tables are partitioned into **tablets**, far more tablets than real nodes, so **tablets correspond to virtual nodes** (p. 1011).
- The **partition table** maps partitioning-key ranges to a tablet ID and to the real node holding the tablet (Figure 21.3, p. 1011).
- **Read requests** must give a value for the partitioning attribute. Without one, the request goes to all tablets. The key value v identifies the tablet whose range contains v, and the request goes to that tablet's real node, which uses a per-tablet index on the partitioning key. **Writes, inserts and deletes** are routed the same way (pp. 1011–1012).
- **Tablet split**: the key range is halved, and a new tablet takes half the range. Its records move from the original tablet, and the partition table is updated (p. 1012).
- **Tablet move**: if a real node is overloaded (by requests or by data), or holds much more data than another, or a new node joins, tablets move to other nodes and the partition table is updated (p. 1012).
- Figure 21.4 shows Figure 21.3 after Tablet6 is split (Tablet6 becomes [2017-01-01, 2018-01-01), and the new Tablet7 is ≥ 2018-01-01) and after Tablet1 moves from Node1 to Node0 (p. 1012).
- The partition table is usually kept at a **master node** but **replicated** for request volume, either to all **client nodes** or to multiple **routers** that forward client requests to the right real node (pp. 1012–1013).
- **Consistent hashing** is a fully distributed, hash-based alternative. Keys **and** node (or virtual-node) identifiers are hashed into a large space such as 32-bit integers. Key ki logically maps to the node nj with the highest h(nj) satisfying h(nj) < h(ki). The hash values are treated as a **cycle** like a clock face, with maxhash followed by 0, so ki maps to the node whose hash is closest when moving **anti-clockwise** from h(ki) (p. 1013).
- **Distributed hash tables (DHTs)** built on this idea need neither a master nor a router. Each node tracks a few peers, routing is cooperative, and new nodes join through peer-to-peer protocols (p. 1013).

### 21.4 Replication

- With many nodes, the chance that at least one fails is much higher. If the per-node failure probability is small, system failure probability grows **linearly** with the number of nodes. If one node fails once every **5 years**, a system of **100 nodes** has a failure every **18 days** (p. 1013).
- Systems must not lose data and must stay **available** (keep functioning) during a node failure (p. 1013).
- Tuples are replicated on **at least two nodes, often three**. Footnote 4: caching also replicates data, but only for speed. Cached data can be evicted at any time, so caching does not give availability (p. 1013).
- Tracking replicas per tuple would cost too much, so replication is done **per partition** (tablet, node or virtual node). Replica locations are recorded in the **partition table**. Figure 21.5 replicates every tablet of Figure 21.4 on two nodes (pp. 1013–1014).
- The system tracks failed nodes and automatically routes requests to backup replicas. Replicas that sit on a currently failed node are handled in 21.4.2 and Section 23.4 (p. 1014).

**21.4.1 Location of Replicas**

- Two-way replication survives one node failure, and three-way survives two. If all replicas fail, nothing can prevent loss or unavailability. **Low-cost commodity machines usually get three-way replication**, and more reliable machines get two-way (p. 1014).
- Failure modes: a single node; a whole **rack** (power supply or rack network switch); a whole **data center** (fire, flooding, large power failure) (p. 1014).
- **Within a data center**: single-node failures are the most common, so partitions are replicated to another node. In the tree-like data-center topology (Section 20.4.3), bandwidth within a rack is much higher than between racks, so a replica in the **same rack** saves inter-rack traffic. A replica on a **different rack** guards against rack failure (pp. 1014–1015).
- **Across data centers**: replicas in geographically separated data centers protect against earthquakes or storms that take out a whole region. Long-distance round trips hurt web applications, especially **Ajax** applications with many browser–server rounds. Users are therefore connected to the nearest application server, and one replica is placed in (or near) that data center (p. 1015).
- **Spread replicas to avoid execution skew on failure** (p. 1015). If all partitions of N1 are replicated only on N2 and N1 fails, N2 does twice the work of the other nodes. Instead, with 10 nodes and two-way replication, N1's partitions p1 … p9 get their second replicas on N2 … N10 (p1 on N2, p2 on N3, …, p9 on N10). If N1 fails, N2 through N10 share the extra work equally.

**21.4.2 Updates and Consistency of Replicas**

- Every update must be applied to **all replicas** of the partition. For data never updated after creation, any replica can be read. If all replicas are exclusive-locked and updated atomically (e.g. by **two-phase commit**, Section 23.2.1), a read at any replica (after a shared lock) sees the most recent version (p. 1015).
- If replicas are not updated atomically, they may differ for a while, and a read may see different values depending on the replica. Most applications need the latest version, since updates based on an old read can cause a **lost update** (pp. 1015–1016).
- **Master replica**: one replica of each partition is the master. All updates go to it and propagate to the others. Reads also go to it, so they see the latest version even before the other replicas catch up (p. 1016).
- If the master fails, a new master is assigned. It must have seen every update the old master performed, and it must finish propagating any updates the old master applied to only some replicas (Section 23.6.2) (p. 1016).
- The partition table records, per partition, the key range, the replica locations and **which replica is the current master** (p. 1016).
- **Three common ways to update replicas** (p. 1016):
  - **Two-phase commit (2PC)** (Section 23.2) applies a transaction's updates atomically across sites, and so across all replicas of a tuple. For now it assumes all replicas are reachable; handling failures is Section 23.4.
  - **Persistent messaging** (Section 23.2.3) guarantees delivery once a message is sent. An update is a persistent message to all replicas, so all replicas get it **eventually**. This is **eventual consistency of replicas**. During the delivery delay, replicas differ, so reads go to the **master replica** only. If the master's site fails, another replica takes over after applying all pending messages (Section 23.6.2).
  - **Consensus protocols** (Section 23.8) let replica updates proceed even when some replicas are unreachable, and they work **without a designated master**.

### 21.5 Parallel Indexing

- With virtual-node partitioning, "node" here means virtual node (tablet) (p. 1017).
- **Local index**: built on the tuples stored at one node, typically over all of that node's partitions of a relation. It is stored on the same node as the data (p. 1017).
- **Global index**: built on data stored across multiple nodes, and finds matching tuples wherever they are stored. Keeping it at one central location scales poorly, so its contents should themselves be **partitioned** across nodes (p. 1017).
- **Global primary index**: a global index on the **partitioning attributes** K. It is built simply by creating **local indices on K at each partition**. A lookup for k1 first finds the partition that could hold k1, then uses that partition's local index (p. 1017).
- Example: student partitioned on ID (Figure 21.6(a)). A query for ID **557** applies the partitioning function to find the partition, and that node's local index on ID finds the tuple. This works even if the partitioning attribute is not the primary key. It extends to **range queries only with range partitioning**; hash partitioning cannot support them (p. 1017).
- **Global secondary index**: the index attributes Ki differ from the partitioning attributes Kp. Sending the query to every partition's local index on Ki is very inefficient with many partitions, since all partitions are queried even if only a few hold matches (pp. 1017–1018).
- **Efficient construction, by example** (p. 1018): build `index_name`, a set of (name, ID) tuples with one per student tuple. Partition `index_name` on name and build a local index on name in each partition. Also build a global index on ID, the partitioning attribute (Figure 21.6(b)). A lookup by name uses `index_name`'s partitioning function to find the partition, the local index there to get the ID, and then the global index on ID to fetch the tuple.
- ID has no duplicates, so (name, ID) suffices. Otherwise extra attributes would be needed to identify tuples uniquely (p. 1018).
- **General scheme** (pp. 1018–1019). For r partitioned on Kp and a secondary index on Ki, create ris with:
  1. Ki and Kp.
  2. If Kp has duplicates, extra attributes Ku such that Kp ∪ Ku is a key for r.

  Partition ris on Ki and build a local index on Ki. Also build a local index on (Kp, Ku) on each partition of r.
- **Answering a query with Ki = v** (p. 1019):
  1. Find the relevant partition of ris with the partitioning function on Ki.
  2. Use the local index on Ki there to find the ris tuples with value v.
  3. Partition those tuples by Kp and send them to the corresponding nodes.
  4. At each node, use the local index on Kp ∪ Ku to find the matching r tuples.
- ris is a **materialized view**, ris = Π_{Ki,Kp,Ku}(r), and must be maintained on every insert, delete and update of r. An update at one node may change ris tuples at **other** nodes (p. 1019).
- Example (p. 1019): renaming ID 001 from Zhang to **Yang** updates (Zhang, 001) in Tablet8 to (Yang, 001). Both names fall in the same index partition, so no other partition is affected. Renaming to **Bolin** deletes (Zhang, 001) from Tablet8 and adds (Bolin, 001) to **Tablet6**.
- Updating the index in the same transaction as the base relation needs atomic commit across nodes (**2PC**, Section 23.2). **Persistent messaging** (Section 23.2.3) is an alternative if a somewhat out-of-date secondary index is acceptable (p. 1019).

### 21.6 Distributed File Systems

- A **distributed file system** stores files across a large collection of machines while giving clients a **single-file-system view**, with file names and directories. Clients need not know where files are stored (p. 1019).
- First-generation systems let clients access files on one or more file servers. Later-generation systems, the ones this section covers, distribute **file blocks** across very many nodes and support huge data volumes and many concurrent clients. The landmark is the **Google File System (GFS)** from the early 2000s. The open-source **Hadoop File System (HDFS)** is based on the GFS architecture and is now very widely used (p. 1020).
- They are designed for **large files** (tens of MB to hundreds of GB or more) but only **moderate numbers** of them, on the order of **millions** rather than billions. Parallel data storage systems instead hold **billions or more** items of tens of bytes to a few megabytes (p. 1020).
- Files are broken into **blocks**. A file's blocks can be partitioned across machines, and each block is replicated, **typically on three** machines (p. 1020).
- Two kinds of metadata (p. 1020):
  1. a **directory system** (hierarchy of directories and subdirectories);
  2. a mapping from **file name to the sequence of block identifiers**.

  A distributed file system must also give each block's **location**, and because of replication it gives a **set of node identifiers** per block ID.
- **HDFS architecture** (Figure 21.7), derived from GFS. Nodes that store blocks are **datanodes**. They map a block ID to a location in their local file system. Metadata could be partitioned, but unless carefully designed that performs badly. GFS and HDFS pragmatically keep all metadata on **one node**, the **namenode** (p. 1020).
- Every metadata read goes to the namenode, so disk accesses would limit throughput severely. The namenode therefore **caches all metadata in memory**, and memory size limits the number of files and blocks. HDFS uses **very large blocks (typically 64 MB)** to cut the number of blocks per file. Namenodes still support only **millions** of files, but with many gigabytes of memory and blocks of tens of megabytes, HDFS can comfortably manage **many petabytes** (pp. 1021–1022).
- With many datanodes, failures are frequent, so blocks are replicated. **Three datanodes** is the widely used choice for high availability without excessive storage overhead (p. 1022).
- **Read**: the client sends the file name to the namenode. The namenode returns the list of block IDs and the replica nodes for each block. The client contacts **any one replica** per block with the block ID, and if that replica does not respond, it tries another (p. 1022).
- **Write**: the client asks the namenode, which allocates blocks and chooses the datanodes for each replica, records the metadata and returns it. The client writes the block to all replicas. As an optimization, HDFS may put **two replicas in the same rack**: the client writes to one, and that one copies to the second. When all replicas have the block, the client gets an acknowledgment (p. 1022).
- **Consistency**: if one replica is updated and another is not (because of a failure), the value read depends on the replica, which is unacceptable. HDFS avoids this by **not allowing updates**. Files can be **appended** to, blocks are copied to replicas as they are written, and a file cannot be read until it is **closed** (all data written and all replicas written). This is the **write-once-read-many** access model. **GFS** allows updates and detects some inconsistent states caused by failures, but has **no transactional (atomic) updates** (p. 1022).
- Append-only is fine for many applications. Applications that need updates should use a data-storage system that supports them (p. 1022).

### 21.7 Parallel Key-Value Stores

- Web applications need to store **many billions** of small records (a few KB to a few MB) across **thousands of nodes**. File systems cannot hold that many small files. Parallel relational databases of the early 2000s did not scale that far and could not easily add nodes without disruption (p. 1023).
- A **key-value store** stores or updates a data item (**value**) with an associated **key** and retrieves it by key. Some treat values as uninterpreted bytes. Others allow a **schema**, which makes it possible to create and maintain **secondary indices** on specified attributes (p. 1023).
- Basic functions: **put(table, key, value)** and **get(table, key)**, and possibly range queries with **get(table, key1, key2)** (p. 1023).
- **Flexible schemas** (p. 1023):
  - Column names specified in a schema, as in relational stores.
  - Columns added to or deleted from **individual tuples**. These are **wide-column stores**, with put(table, key, columname, value) (which creates the column if needed), get(table, key, columname) and delete(table, key, columname).
  - A complex value, typically **JSON**. These are **document stores**.
- A (partial) schema lets the store evaluate **selection predicates** itself, and some stores use it for secondary indices. The book uses "key-value store" for all these types. Some people reserve it for schema-less stores with opaque byte values (pp. 1023–1024).
- **Elasticity**: nodes are added or removed incrementally by moving tablets on or off them (p. 1024).
- **Systems** (p. 1024):
  - Wide-column: Google **Bigtable**, Apache **HBase**, Apache **Cassandra** (originally from Facebook), Microsoft **Azure Table Storage**.
  - With a schema: Google **Megastore** and **Spanner**, Yahoo! **Sherpa/PNUTS**.
  - Document stores: **Couchbase**, Amazon **DynamoDB**, **MongoDB**.
  - Parallel in-memory stores widely used for caching: **Redis**, **Memcached**.
- Key-value stores are **not full-fledged databases**. They typically lack declarative querying (SQL or other), transactions, efficient retrieval by nonkey attributes (secondary indices), primary-key constraints on attributes other than the key, and foreign-key constraints (p. 1024).

**21.7.1 Data Representation**

- Example need: a **user profile** shared by many applications, with many attributes, frequent additions and some complex data. A simple relational representation is often not enough (p. 1024).
- Many stores support **JSON** (Section 8.1.2), which is flexible in both the set of attributes and their types. Others, such as **Bigtable**, define their own model, including records with very many optional columns (p. 1024).
- In **Bigtable** a record is split into attributes stored separately. The key is conceptually **(record-identifier, attribute-name)**, and each value is just a string. Fetching a whole record is a **prefix-match** (range) query on the record identifier, and get() returns attribute names with values. Entries are stored **sorted by key**, so a record's attributes are clustered (pp. 1024–1025).
- The record identifier can be hierarchical (to Bigtable it is just a string). A web-crawl store maps `www.cs.yale.edu/people/silberschatz.html` to `edu.yale.cs.www/people/silberschatz.html` so that pages cluster usefully (p. 1025).
- **Versions**: identified by timestamp or by an incrementing integer. Reads ask for a specific version or take the highest. In Bigtable the key has three parts: **(record-identifier, attribute-name, timestamp)** (p. 1025).
- **Columnar storage of rows**: each column stored separately with the row key, so a scan can fetch one column of all rows. Row storage would fetch unneeded columns (p. 1025).
- **Column family**: a group of columns stored together for a row, separate from other families. This is good when a set of columns is retrieved together. It beats pure columnar storage (columns fetched separately) and row storage (unneeded columns fetched) (p. 1025).

**21.7.2 Storing and Retrieving Data**

- **Tablet** = partition (21.3.3). The **tablet server** is the node that serves a tablet. It is one of the nodes holding a replica and plays the **master replica** role (pp. 1025). Footnote 5: HBase says **region** and **region server**. Footnote 6: in Bigtable and HBase, replication is done by the underlying distributed file system. Tablet data are files, and one node holding a replica of them is chosen as tablet server (p. 1025).
- The **master** stores the master copy of the partition information: per tablet, its key ranges, replica sites and current tablet server. It tracks tablet-server health, assigns a new tablet server from the replicas on failure, and reassigns tablets for load balance or when a node joins (p. 1026). Footnote 7: PNUTS calls it the **tablet controller** (p. 1026).
- A single master would be overloaded by routing, so routing is parallelized in one of two ways (p. 1026):
  - The partition information is replicated to **client sites**, and the client API decides the route (**Bigtable, HBase**).
  - It is replicated to **router sites**, and requests go to any router, which forwards them to the right tablet master (**PNUTS**).
- Routing information can be **stale** after a split or move. The target node then detects that the tablet was split or is no longer held there and returns the request to the router as misrouted. The router fetches fresh mapping information from the master and reroutes (p. 1026).
- **Figure 21.8** shows a cloud data-storage architecture loosely based on PNUTS. Bigtable/HBase have no separate routers. Their partitioning and tablet-server mapping live in GFS/HDFS, and clients read it from the file system (p. 1026).

**21.7.2.1 Geographically Distributed Storage**

- Some stores replicate, and some also partition, data across geographic locations, with different partitions replicated at different sets of locations (p. 1026).
- Motivations: **fault tolerance** against loss of a whole data center (fire, earthquake; earthquakes can take out every data center in a region), and keeping a copy **near the user**, since fetching across the world can cost **hundreds of milliseconds** (p. 1027).
- Cross-region latency is much higher than within a data center. Some stores make transactions **wait for remote confirmation**. Others replicate **asynchronously** and commit without waiting, which risks **losing updates** on failure before replication. Some let the **application choose** (p. 1027).
- Stores with geographic replication: Apache **Cassandra**, Google **Megastore** and **Spanner**, **Windows Azure storage**, Yahoo! **PNUTS/Sherpa** (p. 1027).

**21.7.2.2 Index Structure**

- Records in each tablet are indexed on the key, and clustering on the key supports range queries. A **B+-tree file organization** is a good option (p. 1028).
- **Bigtable and HBase** run on distributed file systems with **immutable files**, so B+-trees, which need in-place updates, cannot be used (p. 1028).
- They use the **stepped-merge variant of the LSM tree** (Section 14.8.1, more in Section 24.2). It never updates existing trees, but creates new ones from new data or by merging, so it fits immutable files. It also supports clustered storage and very high insert and update rates. **Cassandra** and **WiredTiger** (MongoDB's storage structure) also use LSM trees (p. 1028).

**21.7.3 Support for Transactions**

- Support is mostly limited. Typically there are atomic updates on a **single data item**, with updates to that item **serialized**. This trivially gives serializability at the level of individual operations, but **not at the level of transactions**, since a transaction may touch several items (p. 1028).
- **Megastore** and **Spanner** give full **ACID transactions across nodes**. Most stores do not support multi-item transactions. Some offer **test-and-set** for limited concurrency control (p. 1028).

**21.7.3.1 Concurrency Control**

- Megastore and Spanner use **locking**. Spanner also supports versioning and timestamp-based snapshots, using multiversion concurrency control (Section 23.5.1) (p. 1028).
- Bigtable, PNUTS/Sherpa and MongoDB support atomic operations on **single data items** (which may have several columns, or be JSON documents in MongoDB) (p. 1028).
- **HBase** and **PNUTS** provide atomic **test-and-set**: an update happens only if the item's current version equals a given version number, and the test and the set are atomic. This enables a limited form of **validation-based** concurrency control (Section 23.3.7) (p. 1029).
- HBase has `incrementColumnValue()` (atomic read-and-increment), `checkAndPut()` (atomic conditional update), and atomic stored procedures called **coprocessors**, which run on a single data item (p. 1029).

**21.7.3.2 Atomic Commit**

- **Bigtable, HBase and PNUTS** commit multiple updates to a **single row** atomically, but none supports atomic updates **across rows** (p. 1029).
- Therefore **none of them supports secondary indices**, since the index update could not be made atomic with the data update (p. 1029).
- **PNUTS** supports secondary indices and materialized views with **deferred updates**. The index or view update goes into a messaging service and is guaranteed to be delivered and applied, but until then the index can be inconsistent. There is no transactional guarantee, and only **best-effort** timing (Section 23.6.3) (p. 1029).
- **Megastore and Spanner** commit transactions spanning multiple items on multiple nodes atomically, using **2PC** (p. 1029).

**21.7.3.3 Dealing with Failures**

- If a tablet server fails, the **master** detects it and assigns another node that holds a copy of the tablet (p. 1029).
- The new server must recover the tablet's state. Updates are **logged**, the log is **replicated**, and the new master site uses the log to bring its copy up to date before serving reads and updates (pp. 1029–1030).
- **Bigtable**: mapping information is in an index structure, and both the index and the tablet data are in the file system. Tablet data updates are not flushed immediately, but **log data are**. The file system replicates its data, so a new server has up-to-date log data (p. 1030).
- **Sherpa/PNUTS** replicates tablets explicitly and implements the log as a **persistent messaging system** that replicates log records. A new tablet server first applies all pending log records from the previous one (p. 1030).
- **Bigtable and HBase** rely on **GFS/HDFS** for replication. Neither file system supports atomic update of all replicas. They support **appends** copied to all replicas, and an append succeeds only when applied to all. Failures can leave **incomplete appends** on some replicas, which are detected by **sequence numbers** and cleaned up (p. 1030).
- **PNUTS** logs updates through persistent messaging. **Megastore and Spanner** use **distributed consensus** (Section 23.8), which needs a **majority** of replicas available. **Cassandra and MongoDB** let the user choose how many replicas must be available for an update. A low setting can cause **conflicting updates** that must be resolved later (Section 23.6) (p. 1030).

**21.7.4 Managing Without Declarative Queries**

- Key-value stores have no SQL and not even primitives like joins. Many applications only store and retrieve by key, e.g. a user profile keyed by user identifier (pp. 1030–1031).
- Joins are done in **application code** or by **view materialization**. Example: a social network shows each user new posts from all her friends, which conceptually is a join (p. 1031).
  - **Application join**: find the user's friends, then query each friend's data object for recent posts.
  - **Push on write**: when a user posts, a message updates each friend's data object with a summary of the post, so a check for updates finds everything in one place.
- Trade-off: the first costs more **at query time**; the second costs more **storage and write time** (p. 1031).

**21.7.5 Performance Optimizations**

- Data placement is hidden from the client. Partitioning relations that are often joined independently can be suboptimal. Partitioning them **identically on the join attributes** lets the join run in parallel at each site **without data transfer** (Section 22.7.4) (p. 1031).
- Some systems let the designer store tuples of one relation in the **same partitions** as the tuples they reference (usually via a foreign key). The set of tuples stored together for one entity is an **entity group** (p. 1031).
- **Stored functions/procedures** (e.g. in HBase) run at the partition holding the tuple or entity group instead of fetching the data. They help most when tuples are large and results are small (p. 1031).
- Many systems can automatically **delete old versions** after some time, or delete items older than a given period (p. 1031).

### 21.8 Summary

- Parallel databases have gained significant commercial acceptance over the past 20 years. Data storage and indexing are two important aspects of them (p. 1032).
- Partitioning distributes data among nodes. In I/O parallelism, relations are partitioned among disks for faster retrieval. The three common techniques are round-robin, hash and range partitioning (p. 1032).
- Skew is a major problem, especially at high parallelism. Balanced partitioning vectors, histograms and virtual node partitioning reduce it (p. 1032).
- Systems must survive node failures. Tuples are replicated on at least two, often three, nodes (p. 1032).
- Indices are local (built on and stored with one node's tuples) or global (built on data across nodes) (p. 1032).
- A distributed file system stores files on many machines behind a single-file-system view (p. 1032).
- Parallel key-value stores serve web applications with many billions of small records, storing and retrieving values by key (p. 1032).

## Key terms

| Term | Meaning |
|---|---|
| I/O parallelism | Reducing retrieval time by partitioning data over multiple disks (p. 1004) |
| Horizontal partitioning | Tuples of a relation divided among nodes, each tuple on one node; "partitioning" in this book (p. 1004) |
| Vertical partitioning | Splitting a relation into column subsets sharing the key, e.g. r(A, B) and r(A, C, D); orthogonal to horizontal (p. 1004) |
| Intra-node partitioning | Vendor use of "partitioning": r split into r1 … rn on one node, r a union view (p. 1004) |
| Round-robin partitioning | ith tuple to node N_((i−1) mod n)+1 (p. 1005) |
| Hash partitioning | Hash partitioning attributes to {1, …, n}; tuple to Ni (p. 1005) |
| Range partitioning / partitioning vector | Contiguous value ranges per node defined by [v1, …, v_(n−1)] (p. 1005) |
| Point query / range query | Lookup by specific value / by value range of an attribute (p. 1006) |
| Hot spot | I/O bottleneck at a few nodes when a range query hits many tuples there (p. 1007) |
| Data distribution skew | Uneven numbers of tuples across partitions (p. 1008) |
| Attribute-value skew | Many tuples share a partitioning-attribute value, so they land together (p. 1008) |
| Partition skew | Load imbalance in the partitioning even without attribute skew (p. 1008) |
| Execution skew | Some partitions accessed far more than others (pp. 1007–1008) |
| Balanced range-partitioning vector | Vector that spreads tuples evenly; built by sorting or from a histogram (p. 1008) |
| Histogram | Precomputed frequency table of attribute values, possibly estimated by sampling (p. 1009) |
| Virtual node | One of many more logical partitions than real nodes, mapped to real nodes; formerly "virtual processor" (pp. 1009–1010) |
| Elasticity of storage | Adding (or removing) nodes as load changes by migrating virtual nodes/tablets (pp. 1010, 1024) |
| Dynamic repartitioning | Splitting overfull virtual nodes and migrating halves (p. 1011) |
| Table / tablet | Collection of data items / one of its partitions; tablets act as virtual nodes (p. 1011) |
| Partition table | Maps key ranges to tablet ID and node(s); later also replicas and current master (pp. 1011, 1016) |
| Router | Site holding a copy of the partition table that forwards requests to the right node (pp. 1012–1013, 1026) |
| Consistent hashing | Keys and node IDs hashed onto a cyclic space; key goes to nearest node anti-clockwise (p. 1013) |
| Distributed hash table | Peer-to-peer consistent-hashing system without master or router (p. 1013) |
| Master replica | Replica that receives all updates and reads for a partition (p. 1016) |
| Eventual consistency | All replicas eventually receive every update (via persistent messaging) (p. 1016) |
| Consensus protocol | Replica-update protocol that tolerates unreachable replicas and needs no designated master (p. 1016) |
| Local index | Index on tuples at one node, stored on that node (p. 1017) |
| Global index | Index on data across nodes, itself partitioned (p. 1017) |
| Global primary index | Global index on the partitioning attributes; local indices on K at each partition (p. 1017) |
| Global secondary index | Global index on Ki ≠ Kp, via ris = Π_{Ki,Kp,Ku}(r) partitioned on Ki (pp. 1017–1019) |
| Distributed file system | Files stored across many machines behind a single-file-system view (p. 1019) |
| Namenode / datanode | HDFS metadata node (all metadata in memory) / nodes storing blocks (p. 1020) |
| Write-once-read-many | File appended, closed, then read; no updates (HDFS) (p. 1022) |
| Key-value store | Stores/updates a value with a key and retrieves by key; put/get (p. 1023) |
| Wide-column store | Key-value store allowing columns to be added to or deleted from individual rows (p. 1023) |
| Document store | Key-value store whose values have complex (typically JSON) structure (p. 1023) |
| Column family | Group of columns stored together per row, separate from other families (p. 1025) |
| Tablet server / master | Node serving a tablet (region server in HBase) / site holding partition info and assigning tablet servers (tablet controller in PNUTS) (pp. 1025–1026) |
| Test-and-set | Atomic conditional update if current version equals a given version (p. 1029) |
| Coprocessor | HBase term for an atomically executed stored procedure on one data item (p. 1029) |
| Entity group | All tuples related to one entity stored in the same partition (p. 1031) |

## Highlights — must know

### Partitioning strategies and their rules (p. 1005)

| Strategy | Placement rule |
|---|---|
| Round-robin | ith tuple → N_((i−1) mod n)+1 |
| Hash | h(partitioning attrs) = i ∈ {1, …, n} → Ni |
| Range | x < v1 → N1; x ≥ v_(n−1) → Nn; vi ≤ x < v_(i+1) → N_(i+1) |

Figure 21.1 example: vector [15, 40, 75] gives Node 1 [−∞, 15), Node 2 [15, 40), Node 3 [40, 75), Node 4 [75, +∞].

### Which strategy for which access (pp. 1006–1007)

| Access | Round-robin | Hash | Range |
|---|---|---|---|
| Full scan | Ideal; even spread | Good: ~1/n of single-node time if hash is random and attrs form a key | Fine |
| Point query on partitioning attr | All n nodes | One node (e.g. telephone = 555-3333) | One node via vector |
| Point query on other attrs | All nodes | All nodes | All nodes |
| Range query on partitioning attr | All n nodes | All nodes (no proximity) | Only the relevant nodes; risk of hot spot if range is large |

Rule of thumb: hash or range is preferred over round-robin. Don't partition small relations. Partition medium relations over a subset of nodes (p. 1007).

### Updating a partitioned relation (pp. 1005–1006)

- Insert: route by strategy. Delete: locate by partitioning value (round-robin: search all). Update of a partitioning attribute under hash/range: **delete + reinsert** at the new node.

### Skew arithmetic (p. 1008)

| Tuples | Partitions | Ideal speedup | Largest partition | Actual speedup |
|---|---|---|---|---|
| 1000 | 10 | 10 | 200 | 5 |
| 1000 | 100 | 100 | 40 | 25 |

Speedup = tuples / largest partition, so the loss from skew grows with parallelism.

### Failure arithmetic (p. 1013)

- One node fails once every 5 years. 100 nodes → a failure about every 18 days (5 × 365 / 100 ≈ 18). System failure probability grows linearly with the number of nodes.

### Balanced range vector by sorting (p. 1008)

```text
sort r on partitioning attributes
scan in sorted order
after each 1/n of r has been read:
    append partitioning value of the NEXT tuple to the vector
```

Cheaper: build it from a histogram (stored in the catalog, or estimated from a random sample of blocks) (p. 1009).

### Virtual nodes and tablets (pp. 1010–1012)

- Round-robin virtual→real map: virtual node i → real node ((i − 1) mod n) + 1. Stored as `virtual_to_real_map[m]`.
- Load-aware map: balance both tuple counts and accesses per second.
- Dynamic repartitioning: split an overfull tablet's key range in half (like a B+-tree split), move records, update the partition table. Move tablets off overloaded nodes or onto new ones.

Partition table before and after (Figures 21.3 and 21.4). "Value" is the exclusive upper bound of the tablet's range:

| Value | Fig 21.3 tablet / node | Fig 21.4 tablet / node | Fig 21.5 replicas |
|---|---|---|---|
| 2012-01-01 | Tablet0 / Node0 | Tablet0 / Node0 | Node0, Node1 |
| 2013-01-01 | Tablet1 / Node1 | Tablet1 / **Node0** (moved) | Node0, Node2 |
| 2014-01-01 | Tablet2 / Node2 | Tablet2 / Node2 | Node2, Node0 |
| 2015-01-01 | Tablet3 / Node2 | Tablet3 / Node2 | Node2, Node1 |
| 2016-01-01 | Tablet4 / Node0 | Tablet4 / Node0 | Node0, Node1 |
| 2017-01-01 | Tablet5 / Node1 | Tablet5 / Node1 | Node1, Node0 |
| 2018-01-01 | — | Tablet6 / Node1 (split) | Node1, Node2 |
| MaxDate | Tablet6 / Node1 | **Tablet7** / Node1 (new) | Node1, Node2 |

### Consistent hashing (p. 1013)

- Hash keys and node IDs into the same large space (e.g. 32-bit integers), treated as a cycle (maxhash followed by 0).
- Key ki → node nj with the largest h(nj) < h(ki), wrapping around. Equivalently, the nearest node moving anti-clockwise from h(ki).
- DHTs: no master, no router. Each node knows a few peers, and joins are peer-to-peer.

### Replication essentials (pp. 1013–1016)

- Replicate **partitions**, not tuples. Use 2 copies (reliable machines) or 3 copies (commodity machines).
- Placement: same rack (cheap bandwidth) + different rack (rack failure) + other data center (disaster, user latency).
- Spread a node's partition replicas over many nodes (10 nodes: p1…p9 of N1 on N2…N10) to avoid execution skew on failure.
- Latest-value reads: send all updates and reads to the **master replica**. The partition table records the current master.

| Update method | Atomic? | Needs master? | Notes |
|---|---|---|---|
| Two-phase commit | Yes, all replicas | — | Assumes replicas reachable (failures: Section 23.4) |
| Persistent messaging | No; **eventual consistency** | Reads at master | New master applies pending messages first |
| Consensus protocols | Yes, despite unreachable replicas | No designated master needed | Section 23.8; majority required (p. 1030) |

### Global secondary index algorithm (pp. 1018–1019)

- Build ris(Ki, Kp, Ku), partitioned on Ki, with a local index on Ki, plus a local index on (Kp, Ku) at each partition of r.
- Lookup Ki = v: (1) partition of ris by Ki → (2) local index on Ki → (3) route the (Kp, Ku) values to r's partitions by Kp → (4) local index on Kp ∪ Ku.
- ris = Π_{Ki,Kp,Ku}(r) is a materialized view. Keep it in sync with 2PC, or with persistent messaging if some staleness is acceptable.
- Example: Zhang → Yang stays in Tablet8. Zhang → Bolin moves from Tablet8 to Tablet6.

### HDFS facts (pp. 1020–1022)

| Property | Value / behaviour |
|---|---|
| Origin | GFS (Google, early 2000s); HDFS open-source, same architecture |
| File sizes / counts | Tens of MB to hundreds of GB; millions of files, not billions |
| Block size | Typically 64 MB |
| Replication | Typically three datanodes; two may share a rack |
| Metadata | Single namenode, entire metadata cached in memory |
| Capacity | Many petabytes with GBs of memory and tens-of-MB blocks |
| Update model | Append only; readable after close; write-once-read-many |
| GFS difference | Allows updates, detects some inconsistencies; no atomic updates |

### Key-value store API (p. 1023)

```text
put(table, key, value)
get(table, key)
get(table, key1, key2)                 -- range query on keys
put(table, key, columname, value)      -- wide-column stores
get(table, key, columname)
delete(table, key, columname)
```

### Transaction support by system (pp. 1028–1030)

| System | Atomicity / concurrency | Replication / recovery |
|---|---|---|
| Bigtable | Single item; multi-update atomic within one row; no secondary indices | GFS replication; log flushed to file system |
| HBase | Single row; test-and-set, `incrementColumnValue()`, `checkAndPut()`, coprocessors | HDFS replication; regions/region servers |
| PNUTS/Sherpa | Single row; test-and-set; deferred secondary indices/views | Explicit tablet replication; persistent messaging as log |
| MongoDB | Single item (JSON document); LSM via WiredTiger | User chooses how many replicas needed |
| Cassandra | — (LSM tree) | User chooses how many replicas needed; geo-replication |
| Megastore, Spanner | Full ACID across nodes; locking, 2PC; Spanner MVCC and snapshots | Distributed consensus, majority of replicas |

## Illustrations

Range partitioning vector (Figure 21.1, p. 1005):

```text
vector: [ 15 , 40 , 75 ]

  -inf ........ 15 ........ 40 ........ 75 ........ +inf
  |  Node 1     |  Node 2   |  Node 3   |  Node 4     |
  [-inf, 15)    [15, 40)    [40, 75)    [75, +inf]
```

Virtual nodes mapped round-robin to 3 real nodes ((i − 1) mod n) + 1 (p. 1010):

```text
virtual:  V1  V2  V3  V4  V5  V6  V7  V8  V9
real:     R1  R2  R3  R1  R2  R3  R1  R2  R3
virtual_to_real_map[] = [1, 2, 3, 1, 2, 3, 1, 2, 3]
```

Tablet split (Figure 21.3 → Figure 21.4, pp. 1011–1012):

```text
before:  ... | Tablet5 [2016-01-01,2017-01-01) | Tablet6 [2017-01-01, MaxDate] |
after:   ... | Tablet5 [2016-01-01,2017-01-01) | Tablet6 [2017-01-01,2018-01-01) | Tablet7 [2018-01-01, MaxDate] |
also:    Tablet1 moved Node1 -> Node0
```

Consistent hashing ring (p. 1013). A key belongs to the first node found moving anti-clockwise, i.e. the node with the largest hash below the key's hash:

```text
                 0 / maxhash
                     |
          h(n3) *    |    * h(n1)
                \    |   /
                 \   |  /       h(k) between h(n1) and h(n2)
                  ( ring )      -> k is mapped to n1
                 /        \
          h(n4) *          * h(n2)
                     
   clockwise = increasing hash; walk back (anti-clockwise) from h(k)
```

Replica spreading with 10 nodes, two-way replication (p. 1015):

```text
N1 holds p1 p2 p3 ... p9
second copies:  p1->N2  p2->N3  p3->N4 ... p9->N10
N1 fails  =>  N2..N10 each take 1/9 of N1's extra load
```

Global primary and secondary index on `student` (Figure 21.6, p. 1018). Tuples are (ID, name, dept_name, tot_cred):

```text
(a) primary index on ID (partition table split values include 231, 765)
 Tablet1: 001 Zhang Comp.Sci. 102 | 123 Shankar Comp.Sci. 32 | 199 Brandt History 80
 Tablet2: 231 Chavez Finance 110  | 445 Peltier Physics 56   | 456 Levy Physics 46
 Tablet3: 543 Williams Comp.Sci. 54 | 557 Sanchez Music 38  | 705 Snow Physics 0
 Tablet4: 765 Brown Comp.Sci. 58  | 766 Aoi Elec.Eng. 6 | 987 Bourakis Elec.Eng. 98 | 989 Tanaka Biology 120

(b) secondary index index_name(name, ID), partitioned on name (split values Chavez, Shankar)
 Tablet6 (< Chavez):          Aoi 766, Bourakis 987, Brandt 199, Brown 765
 Tablet7 ([Chavez, Shankar)): Chavez 231, Levy 456, Peltier 445, Sanchez 557
 Tablet8 (>= Shankar):        Shankar 123, Snow 705, Tanaka 989, Williams 543, Zhang 001

lookup name = 'Sanchez':  partition fn -> Tablet7 -> ID 557
                          -> primary partitioning on ID -> Tablet3 -> tuple
```

The figure's partition table for (a) shows 231 and 765. A third split value between Tablet2 and Tablet3 is not legible in the extraction.

HDFS architecture (Figure 21.7, p. 1021):

```text
                 +----------------------------+        +-----------------------------+
   metadata ops  |  NameNode                  |        |  BackupNode                 |
 Client <------> |  metadata (name, replicas) |  ----> |  metadata (name, replicas)  |
                 +----------------------------+        +-----------------------------+
   |   ^
   |   | block read                  DataNodes (blocks)
   |   +------------------  [DN][DN][DN]  ---replication--->  [DN][DN][DN]
   +--- block write ------>    Rack 1                            Rack 2
```

HDFS read and write flow (p. 1022):

```text
READ:  client --filename--> namenode
       namenode --[block IDs + replica nodes]--> client
       client --block ID--> any replica (retry another if no answer)

WRITE: client --> namenode: allocate blocks, choose datanodes, record metadata
       client --> replica 1 --(same rack copy)--> replica 2 ; also other replica(s)
       all replicas done --> ack to client ; file readable only after close
```

Cloud data storage architecture, loosely PNUTS (Figure 21.8, p. 1027):

```text
   Requests    Requests    Requests
      |           |           |
   +--------------------------------+        +------------------------------+
   |            Routers             | <----> | Tablet controller (master)   |
   +--------------------------------+        | master copy of partition     |
      |           |           |              | table / tablet mapping       |
   +--------------------------------+        +------------------------------+
   |  Tablet servers [T][T][T][T]   |
   +--------------------------------+
 misrouted request -> returned to router -> router refreshes mapping from master -> reroute
```

Bigtable key structure and row-key reversal (pp. 1024–1025):

```text
key = (record-identifier, attribute-name, timestamp)

www.cs.yale.edu/people/silberschatz.html  -->  edu.yale.cs.www/people/silberschatz.html
get(record-id) = prefix-match range query; entries sorted by key cluster a record's attributes
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 21 | Elmasri & Navathe |
|---|---|---|
| Terminology for splitting relations | **Partitioning** (horizontal, across nodes); vertical partitioning is a separate, orthogonal idea tied to columnar storage (p. 1004) | **Fragmentation**: horizontal (= sharding), vertical, mixed, plus derived horizontal fragmentation, with σ/π definitions and reconstruction by UNION / OUTER UNION (Ch 23, §23.2.1) |
| How rows are assigned | Algorithmic strategies: round-robin, hash, range, with a cost comparison for scans, point and range queries | Fragments defined by predicates (e.g. Dno = 5) and placed by a design-time **allocation schema** (§23.2.1–23.2.3). Hashing vs range partitioning on keys appears briefly in Ch 24, §24.1.2 |
| Skew, histograms, virtual nodes, tablet splits | Covered in depth (§21.3) | Not treated as such. HBase regions split and are assigned by a master (§24.5.3); MongoDB shards/chunks (§24.3) |
| Consistent hashing | Short definition: nearest node anti-clockwise; DHTs (p. 1013) | Worked through for Voldemort with a ring, an item going to the next node **clockwise**, and multiple positions per node (§24.4.2). Same idea, opposite direction convention |
| Replication | Per-partition replicas, rack/data-center placement, spreading to avoid failure skew; master replica; 2PC, persistent messaging, consensus | Full / partial / no replication and allocation (§23.2.2); primary-site / primary-copy and voting concurrency control (§23.3.1–23.3.2); master-slave vs master-master and eventual consistency (§24.1.2); CAP theorem (§24.2) |
| Parallel indexing | Local vs global, global primary vs global secondary index as a materialized view | No equivalent section |
| Distributed file systems | GFS/HDFS: namenode, datanodes, 64 MB blocks, 3 replicas, write-once-read-many (§21.6) | HDFS in much more detail in Ch 25, §25.3: Journal, checkpoints, BackupNode, block reports, rack-aware placement, scalability numbers |
| Key-value stores | One umbrella term covering wide-column and document stores; emphasis on tablets, routing, LSM trees, transaction support, failures | Four NOSQL categories (document, key-value, column-based, graph) with system tours: MongoDB, DynamoDB, Voldemort, HBase, Neo4j (Ch 24) |
| CAP theorem | Not named in this chapter (consistency trade-offs are deferred to Ch 23) | Central in §24.2 |
| Graph databases | Not covered | Neo4j and Cypher (§24.6) |

- Both books agree that NoSQL / key-value stores trade declarative queries, joins and multi-item transactions for scale and availability, and both cite BigTable/HBase on GFS/HDFS, Cassandra, MongoDB and DynamoDB.
- Elmasri's "sharding" is the same as Silberschatz's horizontal partitioning across nodes. Elmasri's "vertical fragmentation" is Silberschatz's "vertical partitioning". Silberschatz warns that some vendors use "partitioning" for **intra-node** splits, which neither Elmasri fragmentation nor Silberschatz partitioning means.

## Common pitfalls

- **Partitioning ≠ vendor "partitioning".** In this book, partitioning means spreading tuples across **nodes**. Splitting a table into r1 … rn on one node is intra-node partitioning (p. 1004).
- **Vertical vs horizontal.** They are orthogonal. You can horizontally partition first and then store each node's tuples vertically partitioned (p. 1004).
- **Hash partitioning does not help range queries**, and neither strategy helps point queries on nonpartitioning attributes (p. 1007).
- **Range partitioning is not always better.** A query over a large range concentrates work on a few nodes (hot spot). Hash or round-robin would give faster response (p. 1007).
- **Round-robin delete searches all partitions**, since the location cannot be computed from the value (p. 1006).
- **Updating a partitioning attribute** under hash/range may move the tuple: delete and reinsert (p. 1006).
- **Even data ≠ even load.** Execution skew can occur with perfectly balanced partitions, e.g. recent-timestamp queries (p. 1008).
- **Virtual nodes alone do not fix drift** in the distribution over time. Dynamic splitting of tablets is needed (p. 1010).
- **Caching is not replication for availability.** Cached data can be evicted at any time (p. 1013).
- **Replicating a node wholesale to one backup** doubles that backup's load on failure. Spread the replicas (p. 1015).
- **Eventual consistency does not let you read any replica.** With persistent messaging, reads go to the master replica for a consistent version (p. 1016).
- **A global primary index needs no extra structure.** It is just local indices on the partitioning attribute. A global secondary index is a separately partitioned relation that must be maintained (pp. 1017–1019).
- **HDFS files cannot be updated**, only appended, and they are readable only after close. GFS allows updates but without atomicity (p. 1022).
- **Single-item serial updates are not transaction serializability.** A transaction may touch several items (p. 1028).
- **Consistent-hashing direction**: Silberschatz maps a key to the nearest node anti-clockwise (largest hash below the key). Elmasri's Voldemort description goes clockwise. Read each book's convention carefully (p. 1013).

## Self-check

1. A relation of 1000 tuples is split into 10 partitions, and the largest has 200 tuples. What speedup do you get, and what happens with 100 partitions if the largest has 40?
2. Using the vector [15, 40, 75], on which node do the values 14, 15, 74 and 75 go?
3. Which partitioning strategy would you pick for (a) frequent full scans only, (b) point lookups on telephone number, (c) queries like 10000 < salary < 20000 over small ranges? Why is (c) risky for large ranges?
4. Describe how to build a balanced range-partitioning vector by sorting, and how to avoid the sort.
5. What is a tablet, what does the partition table hold, and what happens when a tablet becomes too large or a node overloaded?
6. With 10 nodes and two-way replication, how should the second replicas of N1's partitions p1 … p9 be placed, and why?
7. Name three ways to keep replicas up to date and the consistency property each gives.
8. Explain how a global secondary index on `name` for `student` (partitioned on ID) answers a query, and what happens to the index when Zhang (ID 001) is renamed Bolin.
9. Why does HDFS keep all metadata in memory on one namenode, and how does it keep that metadata small?
10. Why do Bigtable and HBase use LSM trees instead of B+-trees, and why do they not support secondary indices?

<details><summary>Answers</summary>

1. Speedup is bounded by the largest partition: 1000/200 = **5** instead of 10. With 100 partitions (average 10), a 40-tuple partition gives 1000/40 = **25** instead of 100. The loss grows with parallelism (p. 1008).
2. 14 → Node 1 (x < 15). 15 → Node 2 ([15, 40)). 74 → Node 3 ([40, 75)). 75 → Node 4 (x ≥ v_(n−1) = 75) (p. 1005).
3. (a) Round-robin: ideal for sequential reads of the whole relation. (b) Hash on telephone number: the query goes to one node. (c) Range partitioning on salary: only the nodes covering the range are used, often one node, which gives higher throughput. For large ranges, many tuples come from a few nodes, creating a hot spot (execution skew). Hash or round-robin would engage all nodes and respond faster (pp. 1006–1007).
4. Sort on the partitioning attributes, scan in order, and after every 1/n of the relation append the next tuple's partitioning value to the vector. To avoid the sort, use a histogram stored in the catalog, or one approximated by sampling a random subset of disk blocks (pp. 1008–1009).
5. A tablet is a partition of a table. There are many more tablets than real nodes, so tablets act as virtual nodes. The partition table maps key ranges to tablet ID and node(s), and later also replica locations and the current master. An oversized tablet's key range is split in two, records move to the new tablet, and the table is updated. Tablets on overloaded nodes, or on nodes with much more data, move to other nodes, again with a table update (pp. 1011–1012, 1016).
6. p1 on N2, p2 on N3, …, p9 on N10. If N1 fails, N2 … N10 share its extra work equally instead of one node doing double work, which avoids execution skew during the failure (p. 1015).
7. Two-phase commit: atomic update of all replicas. Persistent messaging: eventual consistency, with reads at the master replica. Consensus protocols: consistent updates even when some replicas are unreachable, without a designated master (they need a majority, p. 1030) (p. 1016).
8. `index_name(name, ID)` is partitioned on name and has a local index on name. The partitioning function finds the index partition, the local index gives the ID, and the global (primary) index on ID finds the student tuple. Renaming Zhang to Bolin deletes (Zhang, 001) from Tablet8 and inserts (Bolin, 001) into Tablet6. The update spans nodes, so it needs 2PC, or persistent messaging if a slightly stale index is acceptable (pp. 1018–1019).
9. All metadata reads go to the namenode. If they needed disk accesses, very few requests per second could be served, so the whole metadata is cached in memory. Very large blocks (typically 64 MB) reduce the number of blocks to track. This limits HDFS to millions of files but still allows many petabytes (pp. 1020–1022).
10. They run on GFS/HDFS, whose files are immutable, and B+-trees need in-place updates. The stepped-merge LSM tree only creates new trees or merges old ones, and it supports clustering and high insert rates. They commit atomically only within a single row, so a secondary-index update could not be made atomic with the data update (pp. 1028–1029).

</details>
