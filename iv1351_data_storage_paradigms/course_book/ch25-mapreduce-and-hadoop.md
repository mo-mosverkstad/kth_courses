# Chapter 25 — Big Data Technologies Based on MapReduce and Hadoop

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 10: Distributed Databases, NOSQL Systems, and Big Data · pp. 911–960
> **IV1351 relevance:** Outside the core IV1351 syllabus; context for large-scale data processing and storage paradigms.

## At a glance

- Big data means datasets whose size is beyond the ability of typical database software to capture, store, manage and analyze. It is characterized by volume, velocity, variety and veracity, with value added by some researchers (pp. 912, 914).
- Hadoop is an open source implementation of Google's MapReduce model. Its two core components are the MapReduce (MR) programming paradigm and runtime, and the Hadoop Distributed File System (HDFS) (p. 916).
- MapReduce programs are written as `map` and `reduce` functions over key-value pairs. The runtime takes care of parallelization, data distribution, load balancing and fault tolerance, mostly by re-executing tasks (pp. 917–918).
- HDFS is a master-slave file system. A NameNode holds the metadata and DataNodes hold replicated blocks (three copies by default) placed with rack awareness (pp. 922–924).
- Hadoop v2 (YARN) separates cluster resource management (ResourceManager, NodeManager) from job management (a per-application ApplicationMaster). Hadoop then becomes a platform for many data services: Tez, Giraph, HBase/Hoya, Spark, Storm (pp. 939–944, 949–950).
- Parallel RDBMSs beat early Hadoop by 3–6x in the Pavlo et al. study, but the two camps have converged. Hadoop keeps its advantages in cost, schema-on-read and fault tolerance (pp. 944–946).

## Section by section

### 25.1 What Is Big Data?

- The book defines big data as datasets beyond the reach of typical DBMS tools. Today that ranges from terabytes (10^12) through petabytes (10^15) to exabytes (10^18) (p. 914). What counts as "big" depends on the industry and on how the data is used.
- Gartner (2011) characterized big data by the three V's: volume, velocity and variety. Others added veracity and value (p. 914).
- **Volume** is the size of the data, often generated automatically: sensors, smart meters, card readers, the industrial internet of things (IIOT), gene sequencing (NGS), social networks, video. Enterprises stored more than 13 exabytes in 2010 (p. 914).
- **Velocity** is the speed at which data is created, accumulated, ingested and processed. Examples are stock trades, fraud detection over call records, and streaming tweets (p. 915).
- **Variety** covers structured data (relational tables, IMS hierarchies), semistructured data and unstructured data (e-mail, PDF, audio, video, clickstreams, Web content). XML dialects sit in between. The book calls unstructured data "the major challenge" (p. 915).
- **Veracity** combines the credibility of the source with the suitability of the data for its audience. Incoming data needs quality testing because it is often uncertain, incomplete or inaccurate (pp. 915–916).
- The chapter introduction lists the types of analytics: descriptive/predictive, prescriptive, social media, entity analytics and cognitive computing (pp. 912–913).

### 25.2 Introduction to MapReduce and Hadoop

#### 25.2.1 Historical Background

- Doug Cutting and Mike Carafella built Nutch, an open source Web crawler and indexer (p. 916).
- Google published the Google File System paper (2003) and the MapReduce paper (Dean & Ghemawat, 2004). These inspired a file system and processing framework written in Java (Google's MapReduce used C++). Nutch was ported onto it (p. 916).
- Cutting joined Yahoo in 2006, and Yahoo spun the storage and processing parts off as Hadoop, named after his son's toy elephant. Yahoo later grew to 42,000 nodes, and Hortonworks was spun off in 2011. Cloudera, founded in 2008, was the first commercial Hadoop company (p. 917).

#### 25.2.2 MapReduce

- Users write programs in a functional style. The programs are automatically parallelized over clusters of commodity hardware. The idea goes back to the map and reduce primitives of LISP (p. 917).
- The data model is the key-value pair. Map produces intermediate key-value pairs from each logical record, and reduce combines all values that share a key (p. 918).
- General form (p. 918): `map[K1,V1] : List[K2,V2]` and `reduce(K2, List[V2]) : List[K3,V3]`. The types may differ, but the map output types must match the reduce input types.
- Word count is the canonical example (pp. 918–919, see Highlights). The **context** object lets tasks get configuration, read HDFS, emit pairs and report status and counters (p. 920).
- Other examples (p. 920): **distributed grep** (map emits matching lines, reduce is the identity, effectively map-only with no shuffle); **reverse Web-link graph** (map emits (target, source), reduce emits `<target, list(source)>`); **inverted index** (map emits (word, document_id), reduce sorts and emits (word, list(document_id))).
- A **Job** consists of the map/reduce code (a jar), supporting artifacts, and a configuration. The core properties are the map task, reduce task, input path(s), input format, output path, output structure and reduce-side parallelism. Jobs are submitted to the JobTracker (pp. 920–921).

#### 25.2.3 Hadoop Releases

- The 1.x releases continue the 0.20 code base, adding security, HDFS/MR improvements for HBase and a better MR programming model (p. 921).
  The 2.x releases add YARN (a general resource manager extracted from the v1 JobTracker), a new MR runtime on top of YARN, and an improved HDFS with federation and higher availability (pp. 921–922).

### 25.3 Hadoop Distributed File System (HDFS)

#### 25.3.1 HDFS Preliminaries

- HDFS is patterned after the UNIX file system but relaxes some POSIX requirements to allow streaming access. It stores metadata on the NameNode and application data on DataNodes, which talk over TCP. Content is replicated as in GFS (pp. 921–922).
- Design assumptions (p. 922): **hardware failure** is the norm (automatic detection and recovery); **batch processing** (throughput over latency, full scans); **large datasets** (files of hundreds of GB to TB); **simple coherency model** (one writer, many readers, append-only).

#### 25.3.2 Architecture of HDFS

- In this master-slave design, the NameNode manages the namespace (files and directories as inodes with ownership, permissions, times and quotas) and the mapping of blocks to DataNodes. DataNodes, usually one per machine, serve reads and writes and create, delete and replicate blocks when the NameNode tells them to (p. 922).
- Three highlights (pp. 922–923): metadata operations are decoupled from data transfer; replication (default 3, higher for contended files such as job libraries) gives reliability and availability; network traffic is minimized (reads go to the closest replica, the first write copy goes to the client's own node).
- **NameNode** keeps the image (inodes plus block locations). Changes go to a write-ahead log called the **Journal**. Checkpoints persist the image without block locations. On restart, the last checkpoint is loaded and the journal replayed, so startup time is proportional to journal size. Both files are written to several volumes because corruption would be catastrophic (p. 923).
- **Secondary NameNodes** take either a checkpoint role (merging checkpoint and journal) or a backup role (an up-to-date journal copy that can take over). In v1 the takeover is manual (p. 923).
- **DataNodes** store each block as two native files, one for data and one for metadata (checksums and a generation stamp). They report through **heartbeats** carrying **Block Reports** (block id, generation stamp, length). Block locations are not part of the namespace image. In reply, the NameNode can tell a DataNode to replicate a block, remove a replica, reregister or shut down, or send an immediate block report (pp. 923–924).

#### 25.3.3 File I/O Operations and Replica Management in HDFS

- Writes use a single writer and append only. Data flows in 64-KB packets through a write pipeline. Data in the last block becomes visible only after `hflush`. Clients can read while a file is being written (p. 924).
- A checksum is stored for every block and verified by the client. When a block is corrupt, the NameNode re-replicates it and removes the bad copy. A read fails if the DataNode is unavailable, the checksum fails, or the replica has gone (p. 924).
- **Block placement**: racks share a switch (for example 1 Gb) under a faster top-level switch (for example 10 Gb). Distance is 0 on the same node, 2 on the same rack and 4 across racks. The policy keeps one replica on the writer's node and spreads the others across racks, which balances write cost against reliability and read bandwidth. Three replicas give the scheduler room to run tasks where the data is (p. 924).
- **Replica management**: a replication priority queue and a background thread create missing replicas across as many racks as possible. Over-replicated blocks are trimmed according to DataNode space utilization (pp. 924–925).

#### 25.3.4 HDFS Scalability

- Yahoo in 2010 (Shvachko), actual vs. target: 14 PB vs. 10 PB, 4,000 vs. 10,000 nodes, 15,000 vs. 100,000 clients, 60 M vs. 100 M files (p. 925).
- The NameNode uses about 200 bytes per block and 200 bytes per inode. 100 M files / 200 M blocks would need more than 60 GB of RAM. The rule of thumb is that **1 GB of NameNode RAM corresponds to about 1 PB of storage** (p. 925).
- Reads (68,750 block-location requests per second against a capacity of 126K) were fine. Writes (more than 41K create-block requests) were far above capacity, so the NameNode was the bottleneck. Hadoop v2 addresses this (pp. 925–926).

#### 25.3.5 The Hadoop Ecosystem

- **Pig** is a dataflow language whose scripts compile into a DAG of MR jobs. **Hive** is an SQL interface over MR with most of SQL-92 and a **SerDe** abstraction for record structure. **Oozie** schedules workflows. **Sqoop** moves data between relational databases and HDFS. **HBase** is a column-oriented key-value store on HDFS that supports both MR batch jobs and key lookups (p. 926).

### 25.4 MapReduce: Additional Details

#### 25.4.1 MapReduce Runtime

- MR is master-slave and usually runs on the same cluster as HDFS. The **JobTracker** (master) handles the job life cycle and schedules tasks with a pluggable scheduler. **TaskTrackers** (one per worker) run tasks in separate processes, send heartbeats and provide the **shuffle** service (p. 927).
- The job flow is submission, initialization, task assignment, execution and completion (pp. 927–928, see Highlights).
- Fault tolerance covers task, TaskTracker and JobTracker failures (p. 928).
- The shuffle runs in Map, Copy and Reduce phases (pp. 928–929).
- **Scheduling**: the original FIFO scheduler runs one job at a time, so short Hive queries wait behind long ML jobs. The **Fair Scheduler** shares capacity evenly among pools (for example one per user). The **Capacity Scheduler** serves multi-tenant enterprises with queues (hard and soft limits), ACLs, even sharing of excess capacity and per-tenant usage limits (pp. 929–930).

#### 25.4.2 Example: Achieving Joins in MapReduce

- Equi-join strategies are given for R(A, B) and S(B, C), both stored on HDFS (pp. 930–932). See Highlights for each one: sort-merge, map-side hash, partition, bucket, N-way map-side and simple N-way.
- For skewed join attributes, the Partitioner gives heavy values their own reduce tasks and hash-partitions the rest (pp. 931–932).
- **Apache Pig** (Yahoo Research) fills the "sweet spot" between declarative SQL and rigid procedural MR. Pig Latin scripts are sequences of transformations. Data is nested (atoms, tuples, bags, maps), UDFs are used heavily, and schemas can be bound late or never. Scripts compile into a series of MR jobs (pp. 932–933).

#### 25.4.3 Apache Hive

- Hive comes from Facebook. It makes Hadoop look like a DBMS, with DDL, a metadata repository (metastore), JDBC/ODBC access, an SQL compiler (parse, compile, optimize, execute) and a Thrift interface (pp. 933–934).
- Tables map to HDFS directories. Partitions (for example day, then hour) add directory levels, and **bucketing** hashes a column (for example Userid) into a fixed number of files (p. 934).
- SerDe and StorageHandlers expose file formats (CSV, JSON, SequenceFile, RCFile, ORC, Parquet, Avro) as rows and can push predicates down. A JDBC StorageHandler can map a table to an RDBMS (pp. 934–935).
- Optimizations include column pruning, predicate pushdown, converting sort-merge joins to map-side joins, partition pruning, join reordering, index rewrite and fewer MR jobs. Cost-based optimization was in progress. Hive can run on Tez, and Hive on Spark was in development (pp. 935–936).
- HiveQL gained subquery predicates, CTEs (`WITH`), windowed aggregates, rollups, grouping sets, full SQL types, Insert/Update for Change Data Capture (CDC), and grant/privilege DDL (p. 935).

#### 25.4.4 Advantages of the Hadoop/MapReduce Technology

- Parallel scans get around the disk seek limit. Scanning 100 TB at 50 Mbps takes about 24 days on 1 machine and about 35 minutes on 1,000. Large blocks (64 MB or more) make seek time negligible (p. 936).
- Semistructured and key-value data is handled without a predefined schema, which suits large log files (p. 936).
- Scalability is linear and the failure model is simple. Failed jobs can be rerun without a major impact (p. 936).

### 25.5 Hadoop v2 alias YARN

#### 25.5.1 Rationale behind YARN

- Problems with v1: the JobTracker was a bottleneck and a single point of failure, static map and reduce slots left the cluster underutilized, non-MR workloads did not fit (users ran long map-only jobs instead), and upgrading large clusters was hard (pp. 937–939).
- **Hadoop on Demand** (Torque/Maui) gave each job its own cluster. It was abandoned because it ignored data locality, allocated clusters statically and had high acquisition latency (pp. 937–938).
- JobTracker scalability failed beyond about 4,000 nodes: memory and locking problems, completed jobs held in memory (later moved to a Job History daemon), and heartbeat intervals of 40 s or more (p. 938).
- The MR model was a poor fit for iterative ML and for graph algorithms, which are better suited to bulk synchronous parallel (BSP) processing (p. 938).
- Design goals: keep scalability and locality awareness, add multitenancy and high utilization, remove the single point of failure, support more than MR without static slots, and stay backward compatible (p. 939).

#### 25.5.2 YARN Architecture

- The central idea is to separate resource management from job management. A per-application **ApplicationMaster** manages the work, and MapReduce becomes just one application (p. 939).
- The ResourceManager, the NodeManagers, ApplicationMasters and containers are covered in Highlights (pp. 939–942).
- Advantages: diverse data services, ApplicationMasters free to negotiate resources their own way, dynamic utilization, a highly scalable RM, multiple versions of an application running at once, and an AM failure affects only its own jobs (p. 941).
- The RM is still a single point of failure. On restart it recovers state from a persistent store, kills all containers and restarts the AMs. An active/passive RM was under way (p. 942).

#### 25.5.3 Other Frameworks on YARN

- **Apache Tez** (Hortonworks) runs jobs as DAGs. Vertices are tasks and edges are data flows, with pipeline, scatter-gather and broadcast patterns, and the DAG can change at runtime. Hive and Pig run on Tez. Example: a join followed by a GROUP BY normally takes two MR jobs with an HDFS write and read in between, while Tez streams rows from the join vertex to the group-by vertex (Map-Reduce-Reduce) (p. 943).
- **Apache Giraph** is an open source version of Google's Pregel for graph processing (for example PageRank) using the BSP model. On v1 it ran as long map-only jobs; on YARN it has an iterative model. Facebook uses it on a graph of about 1.3 billion users (p. 943).
- **Hoya** (HBase on YARN) provides elastic, on-demand HBase clusters, possibly with different versions. The Hoya AM launches the HBase Master and requests containers for RegionServers (pp. 943–944).

### 25.6 General Discussion

#### 25.6.1 Hadoop/MapReduce vs. Parallel RDBMS

- Pavlo et al. (2009) ran a 100-node benchmark. The parallel DBMSs took longer to load and tune but were 3–6x faster, thanks to B+-tree indexes, column storage, operating on compressed data and parallel query optimization (pp. 944–945).
- Hadoop has since caught up through ORC and Parquet, Hive cost-based optimization and Impala. Comparison areas are performance, upfront cost, semistructured data, higher-level languages and fault tolerance (pp. 945–946, see table in Highlights).

#### 25.6.2 Big Data in Cloud Computing

- The cloud gives elastic scale-out and scale-up, interchangeable resources that absorb failures, capacity for unpredictable peaks, S3-style storage feeding Pig, Hive and MR, operational instead of capital expenditure, and global availability (p. 947).
- **Netflix** uses Amazon S3 instead of HDFS, with Elastic MapReduce (EMR). S3 offers 99.999999999% durability, 99.99% availability and bucket versioning. Clusters become transient: a failed cluster is replaced in minutes without data loss (pp. 947–948).

#### 25.6.3 Data Locality Issues and Resource Optimization for Big Data Applications in a Cloud

- Shuffle traffic (every reducer reads every mapper's output) and the split between a storage cloud (S3) and a compute cloud (EC2) both hurt performance (p. 948).
- Remedies: locality-aware provisioning of virtual MR clusters (jobs classified into four data-size classes), caching with PACMan (in-memory) and MixApart (disk-based), privacy-conscious caching for encrypted data, and global rather than per-job optimization such as Google BigQuery and the Cura model (pp. 948–949).

#### 25.6.4 YARN as a Data Service Platform

- In v2, MR is one framework among many and is mainly used for batch ETL. Hadoop is increasingly seen as a **data lake**, where a significant portion of enterprise data lives and is processed (p. 949).
- The v1 "federation model" moved data out of HDFS into separate engines with statically divided machines. On YARN, services such as Actian Vectorwise, IBM Big SQL 3.0, Storm, SAS, Giraph and Hoya run next to the data (p. 950).

#### 25.6.5 Challenges Faced by Big Data Technologies

- **Heterogeneity** of information: integration is costly and provenance is rarely kept (Jagadish et al., 2014) (p. 951).
- **Privacy and confidentiality**: location data, transaction logs and clickstreams can reveal identity, and HIPAA is a rare case of strict enforcement (p. 951).
- The need for **visualization and better human interfaces**, and **inconsistent and incomplete information** made worse by many sources and crowdsourced data (pp. 951–952).

#### 25.6.6 Moving Forward

- YARN hosts many engines, but their programming models and metadata are not unified (p. 952).
- Large main memory and flash per node favor in-memory engines such as SAP HANA (p. 952).
- **Spark** (Databricks, from Berkeley AMPLab) is built on **Resilient Distributed Datasets (RDDs)** and offers Spark core, Spark-SQL, GraphX, MLLib and Spark-Streaming in one unified model. It runs on YARN (pp. 952–953).

### 25.7 Summary

- The chapter covers the GFS/MapReduce origins, HDFS architecture and scalability, the MR runtime, joins in MR, Pig and Hive, YARN and the frameworks built on it, and a general discussion of parallel DBMS vs. Hadoop, the cloud, locality, YARN as a platform, the open challenges and Spark (pp. 953–954). Claims that parallel DBMSs are superior for batch jobs are becoming less relevant because of YARN-era advances (p. 954).

## Key terms

| Term | Meaning |
|---|---|
| Big data | Datasets whose size exceeds the ability of typical DBMS tools to capture, store, manage and analyze (pp. 912, 914) |
| Volume | Size of the data managed, often generated automatically by sensors, devices and social media (p. 914) |
| Velocity | Speed at which data is created, accumulated, ingested and processed (p. 915) |
| Variety | Diversity of sources and of structured, semistructured and unstructured forms (p. 915) |
| Veracity | Credibility of the source plus the suitability of the data for its audience; relates to trust (pp. 915–916) |
| Value | Further V added by other researchers; named but not elaborated in the chapter (p. 914) |
| MapReduce (MR) | Programming model and fault-tolerant runtime that runs map and reduce functions in parallel on commodity clusters (pp. 917–918) |
| Map | Function `(K1,V1) -> List[(K2,V2)]` applied to each input record (p. 918) |
| Reduce | Function `(K2, List[V2]) -> List[(K3,V3)]` that combines all values sharing a key (p. 918) |
| Combiner | Pluggable reduce applied on the mapper side to cut the rows emitted per key (p. 929) |
| Partitioner | Pluggable interface that picks the reducer for a key, given the number of reducers (pp. 928–929) |
| Shuffle | Map, Copy and Reduce phases that deliver all rows for a key to one reducer, sorted (pp. 928–929) |
| Hadoop | Open source Java implementation of MR plus HDFS, originating from Nutch and Yahoo (pp. 916–917) |
| HDFS | Hadoop Distributed File System: append-only, batch-oriented, replicated block storage on commodity hardware (pp. 921–922) |
| NameNode | HDFS master holding the namespace (inodes) and block mapping, with a Journal and checkpoints (pp. 922–923) |
| DataNode | HDFS slave that stores blocks in its native file system and sends heartbeats and Block Reports (p. 923) |
| Blocks and replication | Files are split into large blocks, each replicated (default 3) across nodes and racks (pp. 923–924) |
| JobTracker / TaskTracker | Hadoop v1 MR master (job life cycle, scheduling) and per-worker slave (runs tasks, shuffle) (p. 927) |
| YARN | "Yet Another Resource Negotiator": Hadoop v2, which separates resource management from job management (pp. 936, 939) |
| ResourceManager (RM) | YARN cluster-wide allocator with a pluggable scheduler; unaware of the tasks themselves (pp. 939, 941) |
| NodeManager | Per-worker YARN daemon that launches and monitors containers and hosts auxiliary services such as the shuffle (pp. 940, 942) |
| ApplicationMaster (AM) | Per-application process that negotiates containers and manages its tasks and their failover (pp. 939–942) |
| Container | Lease from the RM for a certain amount of resources (currently only memory) on a node (pp. 939–940) |
| Pig / Pig Latin | Yahoo dataflow language with nested data and UDFs, compiled into MR jobs (pp. 932–933) |
| Hive / HiveQL | Facebook SQL layer on Hadoop with metastore, DDL, JDBC/ODBC, partitions, buckets and SerDe (pp. 933–936) |
| SerDe | Serialization/Deserialization plugin that exposes native file formats as rows (pp. 926, 934) |
| Sort-merge (reduce-side) join | Join through the shuffle, with the table tag in the key so the smaller table's rows arrive first (p. 930) |
| Map-side hash join | Each mapper loads the small table into a hash map and probes it with the large table's rows; no shuffle (p. 930) |
| Partition / bucket join | Join matching partitions of tables already partitioned on the join key, avoiding a shuffle (pp. 930–931) |
| Tez | YARN framework that runs jobs as DAGs of tasks, avoiding HDFS writes between stages (p. 943) |
| Spark | In-memory unified engine (core, SQL, GraphX, MLLib, Streaming) from Berkeley AMPLab (p. 952) |
| RDD | Resilient Distributed Dataset: a dataset that can be recomputed from its input or cached on disk or in memory (pp. 946, 953) |
| Parallel RDBMS vs MR | Pavlo et al.: DBMSs 3–6x faster; MR cheaper, schema-on-read and better at fault tolerance (pp. 944–946) |
| Data lake | Hadoop/HDFS as the place where a large share of enterprise data lives and is processed (p. 949) |

## Highlights — must know

### Big data characteristics

| V | Core idea | Examples from the book |
|---|---|---|
| Volume | Sheer size | Sensors, smart meters, IoT, NGS gene data, video (1 s of HD video is about 2,000 text pages) |
| Velocity | Rate of creation and processing | Stock trades, fraud detection over call records, streaming tweets |
| Variety | Many sources and structures | Clickstreams, geospatial data, images, e-mail, EDI, RFID; structured, semistructured and unstructured |
| Veracity | Trustworthiness | Uncertain, incomplete, inaccurate data needing quality and credibility checks |

### The MapReduce programming model: word count

The book's pseudocode, quoted from Dean and Ghemawat (2004) (pp. 918–919):

```text
Map (String key, String value):
    // key: document name, value: document contents
    for each word w in value:
        EmitIntermediate(w, "1");

Reduce (String key, Iterator values):
    // key: a word, values: a list of counts
    int result = 0;
    for each v in values:
        result += ParseInt(v);
    Emit(key, AsString(result));
```

The same example in the book's Hadoop-style notation, with types `LongWritable` and `Text` (p. 919):

```java
map[LongWritable, Text](key, value) : List[Text, LongWritable] = {
    String[] words = split(value)
    for (word : words) {
        context.out(Text(word), LongWritable(1))
    }
}

reduce[Text, Iterable[LongWritable]](key, values) : List[Text, LongWritable] = {
    LongWritable c = 0
    for (v : values) {
        c += v
    }
    context.out(key, c)
}
```

- Map receives each line as a value, splits it into words and emits `(word, 1)`. On each call it may emit zero or more pairs.
- Reduce receives a word and an iterator over its counts, adds them up and emits `(word, total)` (p. 920).

### The MapReduce runtime (Hadoop v1)

Job flow (pp. 927–928):

1. **Submission**: the client sends the job package (jar, extra files and archives, InputSplits) to the JobTracker.
2. **Initialization**: the job goes on the job queue. One map task is created per input split, and the number of reduce tasks comes from the configuration.
3. **Task assignment**: the scheduler gives tasks to TaskTrackers, which have fixed numbers of map and reduce slots. It takes input file location into account (data locality).
4. **Task execution**: the TaskTracker launches a task JVM, monitors it, coordinates cleanup and kills it on failure.
5. **Completion**: after the last task, a cleanup task removes intermediate files from HDFS and from local disks.

Shuffle (pp. 928–929):

- **Map phase**: output is buffered in memory (default 100 MB). A background thread partitions it by the Partitioner and sorts it by key, optionally with a secondary Comparator (used in joins to group rows by table). The Combiner may be applied. The result is one sorted local file per reducer.
- **Copy phase**: reducers pull their files from all mappers as they become available. The JobTracker announces them in heartbeat responses, and mapper listener threads serve them.
- **Reduce phase**: the files are merged, possibly in several stages, and streamed into the reduce function. The last N files are merged while streaming.

Fault tolerance (p. 928):

| Failure | Handling |
|---|---|
| Task (runtime exception, JVM crash, no progress updates) | TaskTracker reports to JobTracker, which reschedules the task |
| TaskTracker (crash or disconnect) | Its *completed* map tasks and all in-progress map and reduce tasks are rescheduled, because map output lives on the failed node's local disk |
| JobTracker | Not recoverable in v1. It is a single point of failure: manual restart, and all running jobs must be resubmitted |

- With deterministic map and reduce functions, the output equals that of a non-faulting sequential run. Each task writes to a private directory, and the JobTracker keeps only the first completion of a task. Outputs move to the job output directory when the job finishes (p. 928).

### HDFS architecture

- The NameNode holds the namespace and block map in memory and logs changes to the Journal (a WAL) with periodic checkpoints. DataNodes store blocks and send heartbeats with Block Reports. Block locations are rebuilt from these reports, not persisted in the image (pp. 922–924).
- **Read path**: the client asks the NameNode for block locations, then reads directly from the closest DataNode (replicas ordered by distance) and verifies checksums. On failure it tries another replica (pp. 922, 924).
- **Write path**: one writer, append-only. 64-KB packets travel down a pipeline of DataNodes. The first replica is on the writer's node and the others are spread across racks. Data is visible after `hflush` (p. 924).
- **Rack awareness**: distance is 0 on the same node, 2 on the same rack and 4 off-rack. Reads prefer local, then same rack, then remote. Writes minimize cross-rack traffic while keeping copies on other racks for availability (pp. 923–924).
- The NameNode is a scalability limit (about 1 GB RAM per PB stored; write-heavy loads overwhelm it) (pp. 925–926).

### Joins in MapReduce (R(A, B) join S(B, C) on B)

| Strategy | Idea | Requirement and cost |
|---|---|---|
| Sort-merge (reduce-side) | Map tags rows by table and hash-partitions on B. A custom sort puts the smaller table (tag 0) before the larger (tag 1). The reducer buffers the small rows and cross-products them with the large rows | General. Cost dominated by the shuffle (p. 930) |
| Map-side hash join | Mappers scan only the large table. Each loads the whole small table into an in-memory hash map on B and probes it | Small table fits in task memory. Cost is about one read of the large table (p. 930) |
| Partition join | Both tables are stored as p files with B mod p = i, so the ith file of R joins only the ith file of S. One partition count may be a multiple of the other | Tables pre-partitioned on the join key, for example the output of an earlier sort-merge join. Avoids the shuffle (pp. 930–931) |
| Bucket join | Only one side is partitioned. Mappers on the other side map-join against each partition | Mix of map-side and partition join (p. 931) |
| N-way map-side join | Fact table R(A, B, C, D) is hash-joined in the mappers against several in-memory dimension tables S(B, E) and T(C, F) | Dimension tables fit in memory; typical of data warehouses (p. 931) |
| Simple N-way join | Generalized sort-merge on the same key B: the reducer gets S rows, then T rows, then R rows (largest tag last), caches S and T and cross-products them with R | Rows of S and T per key fit in memory (p. 931) |

- **Skew**: heavy-hitter key values get dedicated reducers, and the remaining values are hash-partitioned (pp. 931–932).
- The book does not use the term "broadcast" or "replicated" join. Its **map-side hash join**, where every mapper reads the whole small table, is that strategy.

### Hive and Pig

The book's Pig Latin example, with its SQL equivalent (pp. 932):

```sql
SELECT category, AVG(pagerank)
FROM urls WHERE pagerank > 0.2
GROUP BY category HAVING COUNT(*) > 10**6
```

```text
good_urls  = FILTER urls BY pagerank > 0.2;
groups     = GROUP good_urls BY category;
big_groups = FILTER groups BY COUNT(good_urls) > 10**6;
output     = FOREACH big_groups GENERATE category, AVG(good_urls.pagerank);
```

| Aspect | Pig (Yahoo) | Hive (Facebook) |
|---|---|---|
| Style | Procedural dataflow script; each step is one transformation, resembling a query plan | Declarative SQL-like HiveQL |
| Data model | Nested: atoms, tuples, bags, maps; late or no schema binding | Tables mapped to HDFS directories with partitions and buckets; SerDe for formats |
| DBMS features | UDF library | DDL, metastore, JDBC/ODBC, Thrift, SQL compiler and optimizer, grants |
| Execution | Compiled to a series of MR jobs (later Tez) | MR, Tez, Spark in progress |
| Typical use | Ad hoc Web log and clickstream analysis | Data-warehouse aggregate queries, ETL/CDC |

### Hadoop v2 / YARN

- **Why it replaced the JobTracker**: the JobTracker combined resource management and job management. It became a bottleneck beyond about 4,000 nodes and was a single point of failure. Static map and reduce slots wasted capacity, and non-MR workloads did not fit. YARN splits those duties (pp. 937–939).
- **ResourceManager**: allocates resources only, using a pluggable scheduler (capacity or fairness), and tracks node life cycles. Interfaces: a client API to start AMs, an AM resource-negotiation protocol, and a NodeManager reporting protocol. It can reclaim containers, forcibly if needed. It does *not* run tasks, report application status, keep job history or recover failed tasks (pp. 939, 941–942).
- **Resource Request**: number of containers, resources per container (CPU, memory), locality preference (node, rack) and priority. If the preferred node is busy, the fallback is the same rack (p. 941).
- **ApplicationMaster**: one per application, itself launched in a container. For MR it takes over most JobTracker duties: launching map and reduce tasks, placement, task failover, counters and monitoring. Completed jobs go to a Job History Server. Example: the MR AM requests containers on all m nodes holding a split and drops or deprioritizes the rest once one is granted (pp. 940, 942).
- **NodeManager**: launches containers from a Container Launch Context (lease, command, jars and libs, environment, security tokens), enforces resource limits, reports node health, aggregates logs to HDFS, and runs auxiliary services such as the MR shuffle (pp. 940, 942).

### Parallel RDBMS vs MapReduce/Hadoop

| Area | Parallel RDBMS | Hadoop/MapReduce |
|---|---|---|
| Performance | 3–6x faster in Pavlo et al. (2009): B+-tree indexes, column stores, compressed execution, parallel optimization | Closed much of the gap with ORC and Parquet, Hive CBO, Tez and Impala (p. 945) |
| Load/tune | Slower to load and tune | Loading is cheap (pp. 945) |
| Upfront cost | Typically commercial | Mostly open source (YARN, Hive, Spark) (p. 945) |
| Semistructured data | Growing support (PostgreSQL key-value and JSON, XML) | Schema applied on read; handles CSV, JSON, XML (p. 945) |
| Language | SQL long a differentiator | HiveQL runs about 50 TPC-DS queries unmodified; UDFs; ML libraries (MADlib, Mahout) (p. 946) |
| Fault tolerance | Weaker; more work lost on failure | "Superior job of minimizing the amount of work lost" because intermediate files are materialized (p. 946) |

### General discussion

- **Spark and RDDs**: the RDD is a dataset that can be recreated from its input or cached on disk or in memory, so users trade fault tolerance against speed. In-memory forms range from serialized Java objects to columnar formats. One script can read HDFS, reshape the data with Spark-SQL, analyze it with MLLib and write the result back (pp. 946, 952–953).
- **Cloud**: elastic, interchangeable resources; operational instead of capital expenditure. The Netflix case runs S3 plus EMR with transient clusters (pp. 947–948).
- **Data locality**: the shuffle and storage/compute separation drive network load. Remedies are locality-aware VM provisioning, caching (PACMan, MixApart) and global optimization (BigQuery, Cura) (pp. 948–949).
- **YARN as a platform and data lake**: SQL engines, Storm, SAS, Giraph and HBase run next to HDFS data. MR is left for batch ETL (pp. 949–950).

## Illustrations

Word count data flow (after Figure 25.1, p. 919):

```text
 Input splits         MAP                 SHUFFLE / SORT               REDUCE           Output
 ------------   -----------------   ----------------------------   ----------------   -----------
 "the cat"  --> (the,1) (cat,1)  --\   partition by key, sort,    /-> cat: [1,1]   --> (cat,2)
                                    \  copy to reducers, merge   /    the: [1,1,1] --> (the,3)
 "the dog"  --> (the,1) (dog,1)  ----+--------------------------+
                                    /                            \
 "the cat"  --> (the,1) (cat,1)  --/  (optional combiner on the   \-> dog: [1]     --> (dog,1)
                                       map side: (the,2) etc.)
   Split 0..2    one map task per split    Map -> Copy -> Reduce      one file per reducer
```

HDFS layout (pp. 922–924):

```text
                    +-------------------------------------+
   Client --------> |              NameNode               |   metadata only:
   (1) where are    | namespace (inodes), block -> nodes  |   Journal (WAL) +
       blocks?      | Journal + Checkpoint on many vols   |   Checkpoint
                    +-------------------------------------+
                        ^ heartbeats + Block Reports | commands (replicate,
                        |                            v  remove, reregister...)
        Rack 1 (switch)                         Rack 2 (switch)
   +-------------+ +-------------+         +-------------+ +-------------+
   | DataNode A  | | DataNode B  |         | DataNode C  | | DataNode D  |
   | blk1 blk2   | | blk2 blk3   |         | blk1 blk3   | | blk1 blk2   |
   +-------------+ +-------------+         +-------------+ +-------------+
          ^ (2) client reads/writes block data directly from/to DataNodes
   Distance: same node = 0, same rack = 2, other rack = 4; default 3 replicas
```

YARN components (Figure 25.3 and pp. 939–942):

```text
   Client --submit application--> +----------------------------------+
                                  |        ResourceManager           |
                                  |  pluggable Scheduler (fair/cap.) |
                                  +----------------------------------+
                ResourceRequests ^   | container leases   ^ node status/heartbeats
                                 |   v                    |
   +-----------------------------+---------+   +----------+------------------+
   | NodeManager (node 1)                  |   | NodeManager (node 2)        |
   |  +------------------+  +-----------+  |   |  +-----------+ +-----------+|
   |  | ApplicationMaster|  | Container |  |   |  | Container | | Container ||
   |  | (e.g. MR AM)     |  | map task  |  |   |  | reduce    | | Tez task  ||
   |  +------------------+  +-----------+  |   |  +-----------+ +-----------+|
   |  aux services: MR shuffle, log aggr.  |   |  aux services               |
   +---------------------------------------+   +-----------------------------+
   AM -> NodeManager: Container Launch Context (lease, command, jars, env, tokens)

   Hadoop v1:  Pig | Hive -> MapReduce (resource mgmt + job mgmt) -> HDFS
   Hadoop v2:  Pig | Hive -> MR AM | Tez AM -> YARN (resource mgmt) -> HDFS
```

## Common pitfalls

- Treating "big data" as any large analysis. The book ties it to data beyond typical DBMS capability and to the V's, not to size alone (p. 914).
- Assuming every MR job needs a shuffle. Distributed grep is effectively map-only (identity reduce) and needs no shuffle or its cost (p. 920).
- Thinking a completed map task is safe when its TaskTracker dies. Map output lives on local disk, so completed map tasks are rescheduled too (p. 928).
- Believing HDFS supports in-place updates or low-latency access. It is append-only, single-writer and batch-throughput oriented (pp. 922, 924).
- Assuming YARN removed every single point of failure. The JobTracker SPOF is gone, but the ResourceManager is still one (it recovers state on restart) (p. 942).
- Using a map-side hash join when the "small" table does not fit in each task's memory. That case needs a sort-merge join, which pays the shuffle cost (p. 930).

## Self-check

1. Name the three original V's of big data and the one the chapter adds with a full description.
2. Give the general type signatures of map and reduce, and the one constraint between them.
3. What are the three phases of the MR shuffle, and where do the Partitioner and Combiner act?
4. How does HDFS place the three replicas of a block, and what network distances does it use?
5. In a reduce-side sort-merge join, why is the smaller table tagged 0?
6. Which HDFS component limits scalability, and what is the RAM rule of thumb?
7. Which v1 JobTracker responsibilities move to the ApplicationMaster in YARN, and what does the ResourceManager not do?
8. According to Pavlo et al., where did parallel DBMSs win, and which advantage does MR keep?

<details><summary>Answers</summary>

1. Volume, velocity and variety (Gartner, 2011). Veracity is the added V that the chapter describes: source credibility and suitability for the audience. Value is only named (pp. 914–916).
2. `map(K1,V1) -> List[(K2,V2)]` and `reduce(K2, List[V2]) -> List[(K3,V3)]`. The map output types must match the reduce input types (p. 918).
3. Map, Copy and Reduce. The Partitioner assigns keys to reducers, and the Combiner pre-reduces rows per key, both on the map side during buffering (pp. 928–929).
4. One replica goes on the writer's node and the others on other racks, with as many racks as possible. Distance is 0 on the same node, 2 on the same rack and 4 on another rack (p. 924).
5. Within each B value, the custom sort makes the reducer see the smaller table's rows first, so it can buffer them and cross-product them with the streaming larger-table rows (p. 930).
6. The NameNode, which holds all metadata in RAM and is overwhelmed by create-block requests. Roughly 1 GB of NameNode RAM per 1 PB of storage (pp. 925–926).
7. The AM launches map and reduce tasks, decides placement, handles task failover, keeps counters and offers monitoring. Job history moves to a Job History Server. The RM does not run tasks, report application status, keep history or recover failed tasks (pp. 940, 942).
8. DBMSs were 3–6x faster thanks to indexing, column storage, compressed execution and parallel optimization. MR keeps fault tolerance, minimizing lost work by materializing intermediate files. It also keeps cost and schema-on-read advantages (pp. 945–946).

</details>
