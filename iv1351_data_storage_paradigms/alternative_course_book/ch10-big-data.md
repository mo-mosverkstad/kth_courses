# Chapter 10 — Big Data

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Four: Big Data Analytics · pp. 467–516
> **IV1351 relevance:** **Supporting.** Background for the NoSQL / big-data part of the course: distributed file systems, sharding, key-value stores, MapReduce, Spark, streaming and graph databases.
> **Main course book:** Elmasri & Navathe [Ch 24](../course_book/ch24-nosql-and-big-data-storage.md) (NoSQL and big data storage) and [Ch 25](../course_book/ch25-mapreduce-and-hadoop.md) (MapReduce and Hadoop).

## At a glance

- **Big Data** is data characterized by its size, the speed at which it is generated and the variety of formats. The book contrasts it with relational databases on **volume, velocity and variety**, and uses the term generically for "any data-processing need that requires a high degree of parallelism", relational or not (pp. 467–468).
- **Storage systems** come in four kinds: distributed file systems (GFS, HDFS), sharding across multiple databases, key-value storage systems (also called NoSQL systems), and parallel and distributed databases (pp. 472–473).
- **Key-value stores** are built on `put(key, value)` and `get(key)`. They scale to thousands of machines by giving up declarative querying, transactions and selection on non-key attributes. **Document stores** such as MongoDB also interpret the stored values (pp. 476–480).
- **Replication and consistency.** Updating replicated data runs into atomicity across machines and consistency under failure. No protocol can guarantee both availability and consistency when the network is partitioned, so systems trade one against the other (this is the CAP result, though the chapter does not use that name) (pp. 481–482).
- **MapReduce.** The programmer writes `map()` (applied to each input record and emitting (key, value) pairs) and `reduce()` (applied to all values of one reduce key). The system does the shuffle, parallelism and fault tolerance. Hadoop implements it in Java, and Hive, SCOPE and Pig compile SQL-like queries into MapReduce jobs (pp. 483–494).
- **Algebraic operations** (Spark, Tez) generalize the relational algebra to datasets of arbitrary record types. Spark's **RDD** is a resilient, distributed collection of records. Its operators are **lazily evaluated** as a tree or DAG that can be optimized before execution. **DataSet** adds records with named attributes (pp. 494–500).
- **Streaming data** is unbounded, so queries use **windows** (tumbling, hopping, sliding, session), continuous queries, stream SQL, algebraic operators routed by a DAG or **publish-subscribe** system (Storm, Kafka), or pattern matching (CEP). A **lambda architecture** sends one copy of the input to a stream processor and another to a database (pp. 500–508).
- **Graph databases** (Neo4j with Cypher) add path queries and efficient traversal on top of a node/edge model. Very large graphs are processed in parallel either with MapReduce/algebraic frameworks or with **bulk synchronous processing** (Pregel, Giraph, Spark GraphX) in **supersteps** (pp. 508–511).

## Section by section

### Chapter introduction

- Traditional relational applications deal with structured data from a single enterprise. Modern applications deal with data that are not necessarily relational, in volumes far larger than one enterprise would generate. Such data are often called **Big Data** (p. 467).

### 10.1 Motivation

- The web in the 1990s and 2000s produced data volumes far beyond enterprise data. Web servers logged which users visited which pages and when, in textual **log files**. Companies used this, linked with user profile data (age, gender, income level), to understand users and target ads. Shopping sites added browsing and purchase data, and the 2000s brought large growth in social-media data (p. 467).
- Storage and processing need a very high degree of parallelism. Much of the data is textual or semi-structured (Chapter 8) (p. 467).
- The three metrics (p. 468):
  - **Volume**: much more data than traditional databases, including traditional parallel databases, were designed for. Early parallel databases used tens to a few hundred machines, while new applications need **thousands** of machines.
  - **Velocity**: data arrive at very high rates and must be ingested and stored quickly. Many applications must process items as they arrive to detect and respond to events, which is what **streaming data systems** do.
  - **Variety**: not all data are relational. Semi-structured, textual and graph data are common. SQL has been extended for semi-structured data, but many computations cannot be easily expressed in SQL or evaluated efficiently that way. New languages and frameworks have been developed for them.
- Systems for Big Data use clusters of thousands, sometimes tens of thousands, of machines. A machine in a cluster is called a **node** (p. 468).

**10.1.1 Sources and Uses of Big Data**

- Web server logs were the first big source. With hundreds of millions (later billions) of users, large web companies generated multiple terabytes per day (pp. 468–469).
- Uses of web logs (p. 469): deciding which posts and news to show each user; deciding which ads to show to which users; structuring the web site so users find information easily; finding user preferences and trends for manufacturing and stocking decisions (part of **business intelligence**); and ad display and click-through data. A **click-through** is a user clicking an ad to get more information. A **conversion** is the user actually buying the advertised product or service. Sites are often paid per click-through or conversion, so these rates are key metrics.
- Other high-volume sources (pp. 469–470): mobile-app interaction data; transaction data from retail enterprises (Walmart used parallel databases even before the web); **sensor** data from equipment, vehicles and buildings, whose connection to the internet is called the **internet of things** (devices now outnumber humans on the internet); and metadata from communication networks (traffic monitoring, call information).
- Growth had been going on for decades, but the web created an **inflection point**, with sites serving hundreds of millions to billions of users (p. 470).
- Non-web companies buy and analyze data from others, such as web search histories annotated with profile information. Social media (Twitter) has high volume **and** high velocity. If a new ad draws a strong negative reaction, a company wants to detect it quickly and perhaps pull the ad (p. 470).

**10.1.2 Querying Big Data**

- SQL dominates relational querying, but Big Data has more query language options because of data variety and scale. Scaling needs parallel storage and processing, and building a parallel relational database that supports SQL and transactions on very many machines is not easy (pp. 470–471).
- Two categories of applications (pp. 471–472):
  1. **Transaction-processing systems that need very high scalability.** These run many short queries and updates. Relaxing full relational features makes scaling much easier, and many such applications manage without full database support. Data is stored and retrieved by key in a **key-value store**. Joins are done in application code or by a form of view materialization.
     - Social-network example: when a user logs in, show new posts from all her friends. Alternative 1: store one object per user (friends plus posts), find the friends and then query each friend's object. Alternative 2: when user u0 posts, send a message to the object of every friend ui with a summary of the post, so ui's feed is in one place. Alternative 1 costs more at query time. Alternative 2 costs more storage and more at write time. Footnote 1: as of 2018, Facebook appears to use the first alternative for its news feed to avoid the storage overhead of the second (p. 471).
  2. **Query-processing systems that need very high scalability and non-relational data**: log analysis, and document and knowledge storage and indexing (web keyword search). They must store many large files, support parallel querying over them, and run **arbitrary program code**, not just relational algebra or SQL (pp. 471–472).
- Text, image and video data used to be processed by stand-alone programs, much as organizational data were before DBMSs. At Big Data scale, parallel processing is critical, and writing parallel programs that handle failures (common at large scale) is hard (p. 472).
- The techniques in the chapter let complex tasks be specified while making parallelization easy. They free the programmer from parallelization, failure handling and load imbalance (p. 472).

### 10.2 Big Data Storage Systems

- Popular applications have hundreds of millions of users, and load can grow many-fold within a year or even months. Data must be partitioned across thousands of computing and storage nodes (p. 472).
- Four kinds of systems (pp. 472–473):
  - **Distributed file systems**: files stored across many machines behind a traditional file-system interface. Used for large files such as logs, and as a storage layer for record stores.
  - **Sharding across multiple databases**: records partitioned across systems, for example users across a collection of databases. Each database is a traditional centralized one that may know nothing about the others. **Client software** tracks the partitioning and routes queries.
  - **Key-value storage systems**: store and retrieve records by key, with perhaps limited query facilities. They are not full-fledged databases and are sometimes called **NoSQL systems**.
  - **Parallel and distributed databases**: a traditional database interface, with data stored across machines and queries processed in parallel.
- Details are in Chapter 21. This section is a user-level overview (p. 473).

**10.2.1 Distributed File Systems**

- A **distributed file system** stores files across many machines while giving clients a **single-file-system view**, with file names and directories. Clients need not know where files are stored. It suits unstructured data stored as large files: web pages, server logs, images (p. 473).
- **Google File System (GFS)** (early 2000s) was the landmark system. The open-source **Hadoop File System (HDFS)** is based on the GFS architecture. Both are designed for large files, from tens of megabytes to hundreds of gigabytes or more (p. 473).
- Files are broken into **blocks**, and the blocks of one file can be spread over machines. Each block is **replicated** on multiple machines (typically **three**) so that one machine failure does not make the file inaccessible (p. 473).
- A file system provides a directory system, a mapping from file name to the sequence of block identifiers, and store/retrieve of a block by identifier. A distributed file system must also give the location (machine identifier) of each block. Because of replication, it gives a **set** of machine identifiers per block (pp. 473–474).
- **HDFS architecture** (Figure 10.1, pp. 474–475):
  - The **NameNode** server receives all file system requests. It stores the list of block identifiers for each file and, for each block, the machines holding copies. The machines that store blocks are **DataNodes**. The figure also shows a **BackupNode** holding the same metadata.
  - **Read**: the client sends the file name (e.g. `/home/avi/book/ch10`). The NameNode returns the block identifiers and the machines holding each block, and each block is fetched from one of them.
  - **Write**: the NameNode creates new block identifiers, assigns each to several (usually three) machines and returns the assignment. The client sends the block data directly to those machines.
- HDFS APIs exist in Java, Python and other languages. HDFS can also be connected to the local file system (given the NameNode address and port), which routes accesses to HDFS based on the file path (p. 475). Implementation details are in Section 21.6.

**10.2.2 Sharding**

- One database can handle an enterprise's transaction processing, but not applications with millions or billions of users (social media, large banks) (p. 475).
- **Sharding** is the partitioning of data across multiple databases or machines. It is done on **partitioning attributes**, also called **partitioning keys** or **shard keys**, usually user or account identifiers (p. 475).
- **Range partitioning**: each database handles a key range, e.g. keys 1–100,000 on the first, 100,001–200,000 on the second. **Hash partitioning**: a hash function maps a key value to a partition number (pp. 475–476).
- When sharding is done in application code, the application tracks key placement and routes queries. A query spanning databases cannot be submitted as a single query, so the application reads from each and computes the result. Updates across databases are harder still (Section 10.2.5) (p. 476).
- Limitations (p. 476): routing logic lives in the application; offloading data from an overloaded database is non-trivial; more databases mean more chance of failure; replication is needed, and managing consistent replicas is hard. Key-value stores address some of these issues.

**10.2.3 Key-Value Storage Systems**

- Web applications store billions, even trillions, of small records (a few KB to a few MB). One file per record is infeasible, because file systems are not designed for that many files (p. 476).
- A massively parallel relational database would be ideal, but supporting foreign keys and transactions across many machines is hard (p. 476).
- A **key-value storage system** (or key-value store) stores or updates a record (value) with an associated key and retrieves the record with a given key (p. 476).
- **Parallel key-value stores** partition keys across machines and route requests, replicate and keep replicas consistent, add machines on demand and balance load automatically. Applications do not have to handle these issues themselves, so key-value stores are more widely used than application-level sharding (pp. 476–477).
- Examples: Bigtable (Google), Apache HBase, Dynamo (Amazon), Cassandra (Facebook), MongoDB, Azure cloud storage (Microsoft), Sherpa/PNUTS (Yahoo!) (p. 477).
- Some stores treat values as uninterpreted bytes. Others require a specified data representation so that they can interpret values and run simple queries on them. These are **document stores**. MongoDB accepts JSON values (p. 477).
- Primitives: **`put(key, value)`** and **`get(key)`**. Bigtable also supports range queries on keys, and document stores support limited querying on values (p. 477).
- Key-value stores are **not full-fledged databases**: typically no declarative querying, no transactions, and no retrieval by selection on non-key attributes (some document stores do support it). These features are hard to support on very large clusters and are sacrificed for scalability (p. 477).
- The name **NoSQL** stresses the lack of SQL, which was first seen as a positive. Missing transactions and SQL complicate application development, so many key-value stores have since added SQL and transactions (p. 477).
- **MongoDB** (Figure 10.2, pp. 478–479): opened through the `mongo` JavaScript shell, with equivalent APIs in Java and Python. `use` opens or creates a database, `db.createCollection()` creates collections of documents, and a document is basically a JSON object. MongoDB generates identifiers (the `_id` attribute, indexed by default). `find()` returns all objects or those matching a JSON selection, `findOne()` returns one, `remove()` deletes matches and `drop()` drops the collection. Indices can be created on other attributes.
- MongoDB clusters shard data on a **partitioning attribute / shard key**. With `dept_name` as shard key, all students of one department sit on one machine. Each partition is replicated, and client requests go to a **router** that forwards them to the right partitions (p. 479).
- **Bigtable** (pp. 479–480): records can have multiple attributes, and the set of attribute names varies per record. The key of an attribute value is conceptually **(record-identifier, attribute-name)**, and each value is just a string to Bigtable. All attributes of a record are fetched with a **prefix-match** query on the record identifier. Entries are stored sorted by key, so a record's attributes are clustered together.
  - Hierarchical record identifiers: the URL `www.cs.yale.edu/people/silberschatz.html` is stored as `edu.yale.cs.www/people/silberschatz.html`, so all `cs.yale.edu` URLs share the prefix `edu.yale.cs` and lie in one consecutive key range (p. 479).
  - JSON maps onto Bigtable with attribute names such as `name.firstname`, `deptname`, `children[1].firstname`, `children[2].lastname`. One Bigtable instance serves many applications and tables by prefixing the application and table name to the record identifier (p. 480).
  - **Versions**: identified by timestamp or by an incrementing integer. Lookups request a version or take the highest. In Bigtable a key is **(record-identifier, attribute-name, timestamp)**. Bigtable is available as a Google service, and **HBase** is the open-source version (p. 480).

**10.2.4 Parallel and Distributed Databases**

- **Parallel databases** run on a **cluster** of machines, store data across them and process large queries with them. They date from the 1980s, before modern Big Data systems, and to the programmer they look like a single-machine database (p. 480).
- Early transaction-processing parallel databases used a few machines; analytical ones used tens to hundreds. Data are replicated. At that scale failures during a query are uncommon, and a query on a failed node is simply **restarted** using replicas (p. 480).
- On thousands of machines, long queries are likely to hit a failure, and a restart is likely to fail again. Techniques that redo only the failed machines' work were developed for **map-reduce** systems, but they add significant overhead. So most parallel relational databases still target tens to hundreds of machines and restart on failure (pp. 480–481). Query processing is in Chapter 22 and transactions in Chapter 23.

**10.2.5 Replication and Consistency**

- **Replication** ensures availability: a data item can be accessed despite failure of some machines storing it. Every update must reach all replicas, which is easy while all are up and connected (p. 481).
- Two problems when machines fail (p. 481):
  1. **Atomicity** of a transaction updating several machines: despite failures, either all its updates succeed or all items revert to their original values.
  2. Updating a replicated item when some replicas are on a failed machine. The requirement is **consistency**: all live replicas have the same value, and each read sees the latest version.
- Solutions to the second problem typically need a **majority** of replicas available. With 3 replicas, at most 1 may fail; with 5, even if 2 fail a majority remains. Under these assumptions writes do not block and reads see the latest value (p. 481).
- A **network partition** occurs when two live machines cannot communicate. It has been shown that **no protocol can ensure availability (reading and writing data) while also guaranteeing consistency in the presence of network partitions**. High-availability systems sacrifice consistency (reads may see old values, replicas may differ and the application must merge updates). Others prioritize consistency at the cost of possible non-availability. Details are in Chapter 23 (pp. 481–482).

**Note 10.1 — Building Scalable Database Applications** (p. 482)

- Developers choose between a single-server database and a scalable key-value store. As of 2018, **Google Cloud Spanner** (cloud only) and the open-source **CockroachDB** were the only databases offering SQL, atomic transactions and high scalability together.
- In practice applications combine the two. Frequently read relations queried by key (user accounts, profiles) go in a parallel key-value store; MongoDB can be used if other attributes need indexing. Relations used in complex queries go in a single-server relational database, which uses multiple cores but is limited to one machine.
- **Primary-replica replication**: update transactions run on the primary, and updates propagate to replicas that serve read-only queries possibly a few seconds behind. This handles a load larger than one server can.
- **In-memory caches** (memcached, Redis), replicated or partitioned, give fast, scalable read-only access. Updates go to the database, and the application must update the cache.

### 10.3 The MapReduce Paradigm

- **MapReduce** models a common pattern: `map()` is applied to each of many input records, then an aggregation `reduce()` is applied to the result. `map()` may specify **grouping keys**, and `reduce()` aggregates within each group. The idea comes from functional programming (Lisp had map and reduce) (p. 483).

**10.3.1 Why MapReduce?**

- **Word count**: count occurrences of each word across a large number of files in a directory. For one file, an in-memory word→count structure suffices. For tens of thousands of files of tens to hundreds of MB each, sequential processing is infeasible (p. 483).
- A hand-written parallel program would have to supply all the **"plumbing"**: starting jobs on machines, coordinating them, combining local counts and surviving machine failures, which are frequent with thousands of machines and long runs. It makes sense to write the plumbing once and reuse it (p. 483).
- The programmer supplies only `map()` and `reduce()` (and optionally read/write functions), and can mostly ignore the parallelism (pp. 483–484). Word count is a toy representative of text processing such as building **text indices** for search engines (p. 484).

**10.3.2 MapReduce By Example 1: Word Count**

- The pseudocode is not in a specific language (p. 484).
- `map()` is invoked on each input record and emits zero or more items. By default **each line of each input file is a record**, and programmers may supply their own record-splitting function. For word count, `map()` emits `(word, 1)` for every word it finds (p. 484). Footnote 2: a real implementation strips non-alphabetic characters and lowercases before splitting on spaces.
- The input "One a penny, two a penny, hot cross buns." makes `map()` emit (p. 484):
  `("one",1), ("a",1), ("penny",1), ("two",1), ("a",1), ("penny",1), ("hot",1), ("cross",1), ("buns",1)`.
- In general `map()` outputs (key, value) pairs. The key is the **reduce key** (p. 485).
- The system **sorts (or at least groups)** all pairs by key and builds a (key, list) pair per key for `reduce()`. For the example (p. 485):
  `("a",[1,1]), ("buns",[1]), ("cross",[1]), ("hot",[1]), ("one",[1]), ("penny",[1,1]), ("two",[1])`.
- `reduce()` adds the counts and outputs `("one",1), ("a",2), ("penny",2), ("two",1), ("hot",1), ("cross",1), ("buns",1)`. It could just count the list elements, but adding the values allows later optimizations (combiners) (p. 485).
- In a parallel system, bringing all values for a key together means exchanging data between machines. This is the **shuffle step**: it exchanges data and then sorts the (key, value) pairs. That is why the example output is in alphabetical order (pp. 485–486).
- Reduce output goes to one or more files by default, but this can be controlled (p. 486).

**10.3.3 MapReduce by Example 2: Log Processing**

- A web access log (Figure 10.4) has lines of `date time filename`. The goal is to count accesses to each file in `slide-dir` between 2013/01/01 and 2013/01/31 (p. 486).
- `map()` splits the line into date, time and filename, and emits `(filename, 1)` if the date is in range and the filename starts with `http://db-book.com/slide-dir` (Figure 10.5). `reduce()` sums the values per filename (Figure 10.6) (pp. 486–487).
- Values are summed rather than counted because systems may do a **partial addition** per input file before redistribution, so values reaching `reduce()` need not be ones (p. 487).
- Figure 10.7 shows the flow: map inputs (mk_i, mv_i), map outputs (rk_i, rv_i), and reduce inputs where all rv's of one rk are grouped (pp. 487–488).

**10.3.4 Parallel Processing of MapReduce Tasks**

- The meaning of MapReduce code does not depend on parallelism, but the point is parallel execution. Each **map task** processes part of the data (some files or parts of a file). Each **reduce task** processes a subset of the reduce keys, though each `reduce()` call is still for one key (p. 488).
- Figure 10.8 (pp. 488–489): the **master** sends copies of the code to map and reduce tasks. Map tasks write output to **local files**, sorted and partitioned by reduce key, with **one file per reduce task** on each map node. Reduce tasks fetch these files over the network, merge and sort them, and feed keys and values to `reduce()`.
- File I/O must also be parallel, or the single machine holding the data becomes a bottleneck. A distributed file system such as HDFS, with data replicated (typically three copies), provides this. MapReduce also reads and writes HBase, MongoDB, Cassandra and Amazon Dynamo through **storage adapters** (p. 489).

**10.3.5 MapReduce in Hadoop**

- Hadoop is the widely used open-source MapReduce implementation in Java. APIs also exist for Python and C++ (p. 489).
- Hadoop needs **types** for the map input and output keys and values and for the reduce input and output keys and values. `map()` and `reduce()` are member functions of classes extending Hadoop's `Mapper` and `Reducer` (p. 489).
- Input formats split files into records. `TextInputFormat` makes each line a record. The compressed formats **Avro, ORC and Parquet** are widely used (Section 13.6), and the system decompresses them (p. 490).
- Input and output can live in HDFS so that many machines read and write in parallel (p. 490).
- **`combine()`** performs part of the reduce at the node where `map()` ran. For word count it is the same as `reduce()`, and `reduce()` still works on partial counts. It cuts network traffic: each map node sends one entry per word instead of many (p. 490).
- A program may chain **multiple MapReduce steps**, each with its own map and reduce. Each step's reduce output is written to the (distributed) file system and read back by the next. The numbers of map and reduce tasks can be controlled (p. 490).
- Figure 10.9 (word count in Hadoop, imports omitted) (pp. 490–492):
  - `Mapper` and `Reducer` are generic in four types: input key, input value, output key, output value.
  - `Map extends Mapper<LongWritable, Text, Text, IntWritable>`. The input key is a `LongWritable` (a long integer), the value is `Text` (all or part of a document), the output key is `Text` (a word) and the output value is `IntWritable`.
  - `map()` splits with `StringTokenizer` and calls `context.write(word, one)`, where `one` is an `IntWritable` with value 1.
  - The infrastructure collects all values for a key, typically by **sorting** the map output keys. The reduce input key type equals the map output key type, and the input value is an `Iterable<IntWritable>`.
  - A **Combiner** class's `combine()` runs on the output of a single map job and replaces many values for one key with one (the local count), reducing network traffic.
- `main()` sets the job parameters (pp. 492–493): `setMapperClass`/`setReducerClass`; `setOutputKeyClass(Text)`/`setOutputValueClass(IntWritable)`; `setInputFormatClass(TextInputFormat)`; `setOutputFormatClass(TextOutputFormat)`; input and output directories. The default `TextInputFormat` uses the **byte offset into the file** as map key and the line contents as value. Files may exceed **4 gigabytes**, so the offset is a `LongWritable`. Hadoop also sets the number of tasks and the memory per task.

**10.3.6 SQL on MapReduce**

- Many MapReduce uses cannot be expressed easily in SQL: word count, **inverted indices** for search engines, and Google's **PageRank** (p. 493).
- Many others could easily be written in SQL and run on a parallel database, which is easier for users. But the data sit in file systems, and loading them into a database costs significant time and space (p. 493).
- Relational operations as map/reduce (pp. 493–494):
  - **Selection**: a single `map()`, with no `reduce()` (or an identity reduce).
  - **Group by and aggregate γ**: one MapReduce step. `map()` emits the group-by values as reduce key, and `reduce()` computes the aggregate over the list.
  - **Equijoin r ⋈_{r.A=s.A} s**: one step. `map()` emits (r_i.A, r_i) and (s_i.A, s_i) with a tag for the source relation. `reduce()` gets all r and s tuples for one join value, separates them and outputs their cross product.
  - Multi-operation queries use several map/reduce stages.
- Writing relational queries this way is cumbersome. **Apache Hive** (from Facebook) and **SCOPE** (Microsoft) use SQL variants, and **Apache Pig** (Yahoo!) uses **Pig Latin**, a declarative language based on relational algebra. All read data directly from files, with user-defined functions converting input to records, and all compile queries to sequences of map and reduce tasks run on Hadoop. Far more queries are written in them today than directly in MapReduce (p. 494).
- Hive can now compile SQL to a **tree of algebraic operations** run on **Apache Tez** or **Spark**, which execute trees or DAGs of algebraic operations in parallel (p. 494).

### 10.4 Beyond MapReduce: Algebraic Operations

- Relational algebra models queries as trees of operations. The idea is extended to algebraic operators on datasets of records with **complex data types** (p. 494).

**10.4.1 Motivation for Algebraic Operations**

- Expressing a join through map and reduce functions is cumbersome, and a direct parallel join (Section 22.3) can be much more efficient. Even Hive benefits from direct join support (p. 495).
- Later-generation systems added joins (including outerjoins and semijoins) and analytics operators. A trained **machine-learning model** can be an operator that adds a predicted attribute to each record, and a learning algorithm an operator from training records to a model. Multi-step processing forms a **pipeline** or **tree** of operators (p. 495).
- These are algebraic operations taking one or more datasets as input and producing one or more datasets. Unlike the relational algebra (Section 2.6), inputs can be of **arbitrary types**, not just atomic columns, and expressions need the full power of a programming language (p. 495).
- **Apache Tez** is a low-level API for system implementors (Hive on Tez compiles SQL to it). Programmers build trees or **DAGs** of nodes with code per node. Input nodes read data, data is partitioned across machines and node code runs on each machine. The book does not cover it further (p. 495).
- **Apache Spark** provides higher-level APIs for application programmers (p. 496).

**10.4.2 Algebraic Operations in Spark**

- Spark's primary abstraction is the **Resilient Distributed Dataset (RDD)**: a collection of records stored across multiple machines. *Distributed* means stored on different machines. *Resilient* means records can be retrieved from other machines if one fails (p. 496).
- Operators take one or more RDDs and output an RDD. Record types are whatever the application wants. Spark also has a relational **DataSet** type. APIs exist for Java, Scala and Python, and the book uses Java (p. 496).
- Word count in Spark (Figure 10.10, pp. 496–498):
  - `JavaRDD<T>` holds records of type T, and `JavaPairRDD<K,V>` holds two-attribute records. `Tuple2`, `Tuple3` and `Tuple4` are widely used for multi-attribute records.
  - `spark.read().textFile(...)` makes one record per input line. The input may be a file or a directory, and the RDD is partitioned across machines but can be treated as a single data structure. The result is `lines`.
  - `map()` in Spark returns **one** record per input record. **`flatMap()`** calls a user function that returns an **iterator**, calls `next()` repeatedly and returns the **union** of all values across all inputs. Here the function is the Java 8 lambda `s -> Arrays.asList(s.split(" ")).iterator()`. The result is `words`, one word per record.
  - `mapToPair` makes `ones`, with `(word, 1)` per occurrence.
  - **`reduceByKey((i1, i2) -> i1 + i2)`** groups a pair RDD by its first attribute and aggregates the second with the lambda. Any binary function works **as long as it gives the same result regardless of the order in which it is applied**.
  - `saveAsTextFile()` writes multiple files if the RDD is partitioned.
- Parallelism (p. 498): RDDs may be partitioned across machines, and each operation runs in parallel on the local partitions. Operations may first **repartition** their input. `reduceByKey()` brings each group onto one machine.
- **Lazy evaluation** (pp. 498–499): calls do not execute immediately. They build a **tree of operations** (`textFile()` as leaf, `flatMap()` above it, then `mapToPair()`, and so on), like views that are defined but not yet executed. Evaluation is forced by actions such as `saveAsTextFile()` or `collect()`, which brings all records to one machine. The benefit is that a **query optimizer** can rewrite the tree before execution (Chapter 16). If one result feeds several operations, the structure is a **DAG** (more than one parent).
- **DataSet** (p. 499): many applications need records with attributes. DataSet works with **Parquet, ORC and Avro**, and Spark also has **JDBC connectors**. `Dataset<Row>` accesses columns by name. Parquet stores column names as metadata, so Spark can derive a schema. The example filters instructors with salary > 100000, joins with department on `dept_name`, groups by `building` and counts IDs.
- Spark can also compile **Hive SQL** into Spark operation trees (p. 500).
- Typed DataSets (p. 500): any class with `getAttrk()`/`setAttrk()` methods per attribute can be used, e.g. `Dataset<Instructor>` via `Encoders.bean(Instructor.class)`. Types are then known at **compile time**, records are more compact than `Row`, and `getSalary()` avoids the runtime cost of mapping `col("salary")` to a location.
- Spark also offers machine-learning operations on DataSets (p. 500).

### 10.5 Streaming Data

- Queries may be ad hoc, periodic (e.g. daily summaries) or **continuous**. **Streaming data** refers to data that arrive in a continuous fashion. Many domains need **real-time** processing, meaning as data arrive, with any delays guaranteed to be below some bound (p. 500).

**10.5.1 Applications of Streaming Data**

- **Stock market** (p. 501): each trade is a tuple. Traders look for patterns. Real-time requirements went from seconds to **tens of microseconds** today. Regulators use the same stream to detect illegal activity, so both need continuous pattern queries.
- **E-commerce** (p. 501): purchases and searches form streams. Uses include monitoring an ad campaign in real time, spotting sales spikes so more stock can be ordered, and blocking users who frequently return items.
- **Sensors** (p. 501): periodic readings monitor system health and raise alarms. Monitoring is often central in the cloud across very many systems, so parallel processing is essential.
- **Network data** (pp. 501–502): per-packet tuples arrive too fast without special hardware, so they are aggregated (source, destination, interval, total bytes). A sudden drop on a link suggests link failure. Traffic from many hosts to one or a few destinations suggests a denial-of-service attack. One host sending to many suggests propagating malware.
- **Social media** (p. 502): posts and tweets are routed to friends and followers, then ranked by preferences, past interactions or ad charges. Software consumers watch sentiment about a company or measure an ad campaign's impact.

**10.5.2 Querying Streaming Data**

- Stored data is **data-at-rest**. Streams are **unbounded**, so a query that must see all tuples (e.g. count all tuples) never produces a final result (p. 502).
- Two ways out (pp. 502–503): define **windows** on streams (by timestamp range or tuple count), inferring when a window is complete from timestamp information; or output results correct at a point in time and **update** them as tuples arrive.
- Four approaches (pp. 503–504):
  1. **Continuous queries**: the stream is treated as inserts to a relation, and SQL or relational algebra queries are registered to run continuously. The output is a stream of inserts, updates and deletes to the result. The drawback is that consumers are flooded with updates at high input rates, which is bad for aggregates.
  2. **Stream query languages**: SQL or the algebra is extended, with streams treated differently from relations. **Window operations** turn a stream into relations (e.g. one per hour), on which aggregation, selection and joins run. If timestamps increase, a time window is complete once a tuple past its end arrives. Streams without increasing timestamps carry **punctuations**, metadata tuples stating that all future tuples have a timestamp greater than some value.
  3. **Algebraic operators on streams**: user-defined operators run on each tuple. Tuples are routed between operators, outputs and databases, and operators keep **state** across tuples. This approach has seen widespread adoption.
  4. **Pattern matching**: rules of pattern plus action, executed when a subsequence of tuples matches. These are **complex event processing (CEP)** systems: Oracle Event Processing, Microsoft StreamInsight, FlinkCEP (Apache Flink).
- **Lambda architecture** (p. 504): many stream processors keep data in memory without persistence guarantees. A copy of the input goes to the stream processor and another to a database for later processing. This allows rapid development, but queries may have to be **written twice** in different languages, and streaming queries may not access stored data efficiently. Systems that combine streaming, persistent storage and queries across both avoid these problems.

**10.5.2.1 Stream Extensions to SQL**

- SQL window functions (Section 5.5.2) cannot specify e.g. per-hour windows directly, though one can compute an hour attribute and group on it. Streaming languages add window types (pp. 504–505):
  - **Tumbling window**: non-overlapping, adjacent windows of a given size (e.g. hourly).
  - **Hopping window**: fixed width, but adjacent windows can overlap (e.g. an hourly window computed every 20 minutes).
  - **Sliding window**: a window of given size (time or tuple count) around each incoming tuple. This kind is in the SQL standard.
  - **Session window**: per user, with a time-out interval. Each operation is within the time-out of the previous one. With a 5-minute time-out and operations at 10:00, 10:04 and 11:00, the first two form one session and the third another. A **maximum duration** can also close a session.
- Azure Stream Analytics example on `order(orderid, datetime, itemid, amount)`: total amount per item per hour with a tumbling window. Each output tuple's timestamp is the window end, read via `System.Timestamp` (p. 505).
- Streams have implicit timestamps and potentially unbounded tuples. **Relations** (customers, suppliers, items) have fixed content at any point. Windowed query results are relations (pp. 505–506).
- **Stream–relation joins** are allowed. The result is a stream whose tuples carry the stream tuple's timestamp. **Stream–stream joins** are allowed only with a condition bounding the time difference (e.g. at most 1 hour), since otherwise whole streams would have to be stored indefinitely (p. 506).

**10.5.3 Algebraic Operations on Streams**

- SQL is not a good fit for many stream applications. With algebraic operators, user code implements operations, and predefined ones (selection, windowed aggregation) are provided. The key implementation task is **fault-tolerant routing** of tuples between inputs, operators and outputs. Apache **Storm** and **Kafka** are widely used (p. 506).
- **DAG routing** (Figure 10.11a, pp. 506–507): operators are nodes and edges define tuple flow. A tuple is sent along all out-edges, and an operator receives from all in-edges. **Data-source** nodes inject tuples, and **data-sink** nodes emit them to a store, file system or elsewhere. Storm defines the graph in a configuration file and calls it a **topology**, with **spouts** (sources) and **bolts** (operators).
- **Publish-subscribe** (Figure 10.11b, p. 507): documents are published with a **topic**, and every subscriber to that topic gets a copy. Tuples are documents tagged with topics. Each source and each operator output has a unique topic, operators subscribe to their inputs' topics and publish to their own, and sinks subscribe to the topics they consume. The major benefit is that operators can be **added or removed** easily.
- **Apache Kafka** uses pub-sub. Tuples for a topic are kept for a **retention period** even with no subscriber, so delayed or failed consumers can still process them until it expires (p. 507). Parallel pub-sub is in Section 22.8.
- **Spark** uses **discretized streams**: the data for a time window become the input to the algebraic operators, which output when the window is consumed. The drawback is that discretization must happen before any operation (p. 508).
- **Storm** and **Flink** support **stream operations** (stream in, stream out). Map and select are straightforward, with each output inheriting the input timestamp. Aggregates and reduce need Flink's **window operation**, which outputs a stream whose timestamps are based on the window end (p. 508). Footnote 3: timestamps based on processing time make the output nondeterministic.

### 10.6 Graph Databases

- Examples: computer networks (routers as nodes, links as edges), road networks (intersections, road links) and the web (pages, hyperlinks). In an E-R model every entity can be a node and every binary relationship an edge. Ternary relationships can be turned into binary ones (Section 6.9.4) (p. 508).
- Relational representation: `node(ID, label, node_data)` and `edge(fromID, toID, label, edge_data)`. Real schemas need multiple node and edge relations, one per type (pp. 508–509).
- **Graph databases** such as **Neo4j** add (p. 509): declaring relations as nodes or edges with special syntax; query languages for **path queries**, which are harder in SQL; efficient implementations of those queries; and graph visualization.
- **Cypher** example: CS instructors and their advisees, with the edge `advisor` pointing from student to instructor. The `match` pattern `(i:instructor)<-[:advisor]-(s:student)` traverses the edge **backwards**, which is basically a join of instructor, advisor and student. It then groups by instructor ID and name and **collects** student names into `advisees` (p. 509).
- **Recursive traversal**: `[:prereq *1..]` follows paths of one or more `prereq` edges, giving direct and indirect prerequisites. With a minimum of 0, a course would be its own prerequisite (pp. 509–510).
- As of 2018 Neo4j is **centralized** with no parallel processing. Very large graphs need parallelism: PageRank (Section 8.3.2.2) on the web graph (hundreds of billions of nodes, trillions of edges), and shortest paths or influence in social networks (billions of nodes and edges) (p. 510).
- Two approaches to parallel graph processing (pp. 510–511):
  1. **Map-reduce and algebraic frameworks**: graphs are stored as partitioned relations, and each algorithm step is a join run with MapReduce, Spark or a parallel database. This is inefficient for iterative long-path traversal because the **whole graph is read each iteration**.
  2. **Bulk synchronous processing (BSP)**: the graph stays **in memory**, with vertices partitioned across machines, and is not reread each iteration. Each vertex has state, and programmers write a method run per vertex. In each **superstep** the method consumes incoming messages, updates the vertex state and may send messages to neighbours. Messages sent in one superstep arrive in the next. Vertices may **vote to halt**, and when all vote to halt and no messages are sent, computation stops. The result is the state at each node.
- BSP is old but was popularized by Google's **Pregel** (fault tolerant). **Apache Giraph** is an open-source version. **Spark GraphX** offers a Pregel-based API plus operations such as map on vertices and edges, joining a graph with an RDD, and an aggregation where one user function creates messages to all neighbours and another aggregates them (p. 511).

### 10.7 Summary

- The summary restates the chapter (pp. 511–512): non-relational data at very large volumes; sensors and the internet of things; a wider variety of query languages; parallel storage and processing; distributed file systems; key-value (NoSQL) stores that are not full-fledged databases; parallel and distributed databases; the MapReduce paradigm and Hadoop; SQL-expressible MapReduce applications; algebraic operators on complex data types; streaming data needing real-time processing; and graphs as an important data type.

## Key terms

| Term | Meaning |
|---|---|
| Big Data | Data characterized by size, speed of generation and variety of formats; used generically for any processing need requiring a high degree of parallelism (pp. 467–468) |
| Volume / Velocity / Variety | Much more data than traditional databases handle; very high arrival rates; non-relational representations (p. 468) |
| Node | A machine in a cluster (p. 468) |
| Click-through / conversion | User clicks an ad for more information / user actually buys the advertised product or service (p. 469) |
| Internet of things | Connection of sensors and computing devices embedded in vehicles, buildings, machinery to the internet (p. 470) |
| Key-value store | System that stores or updates a value with an associated key and retrieves the value for a given key (pp. 471, 476) |
| Distributed file system | Stores files across many machines while giving clients a single-file-system view (p. 473) |
| GFS / HDFS | Google File System; the open-source Hadoop File System based on its architecture (p. 473) |
| NameNode / DataNode | HDFS server holding file → block → machine metadata / machines that store the blocks (p. 475) |
| Sharding | Partitioning of data across multiple databases or machines (p. 475) |
| Partitioning attribute / key, shard key | Attribute(s) on which sharding is done, often user or account ID (p. 475) |
| Range partitioning | Each database handles a range of key values (pp. 475–476) |
| Hash partitioning | A hash function maps a key value to a partition number (p. 476) |
| NoSQL system | Key-value store, so called because it typically does not support SQL (pp. 473, 477) |
| Document store | Key-value store that requires a data representation (e.g. JSON) so it can interpret values and run simple queries (p. 477) |
| `put(key, value)` / `get(key)` | The two primitive key-value operations (p. 477) |
| Bigtable key | (record-identifier, attribute-name, timestamp) (pp. 479–480) |
| Parallel database | Database running on a cluster, storing data and processing queries across machines; used like a single-machine database (p. 480) |
| Atomic execution | Despite failures, all of a transaction's updates succeed or all revert (p. 481) |
| Consistency (of replicas) | All live replicas have the same value and each read sees the latest version (p. 481) |
| Network partition | Two live machines cannot communicate with each other (p. 481) |
| Availability | The ability to read and write data (p. 481) |
| MapReduce | Paradigm: `map()` applied to each input record, `reduce()` aggregates map output per grouping key (p. 483) |
| Reduce key | The key attribute of a map output record, used to group for reduce (p. 485) |
| Shuffle step | Exchange of map output between machines, then sorting so all values of a reduce key are together (p. 486) |
| Map task / reduce task | Parallel unit processing part of the input / a subset of reduce keys (p. 488) |
| Storage adapter | Lets MapReduce read and write HBase, MongoDB, Cassandra, Dynamo (p. 489) |
| `combine()` / Combiner | Partial reduce at the map node; replaces many values for a key with one to cut network traffic (pp. 490, 492) |
| TextInputFormat | Hadoop default input format: key = byte offset (LongWritable), value = one line (pp. 490, 492–493) |
| Hive / SCOPE / Pig Latin | SQL variants (Facebook, Microsoft) and a relational-algebra-based declarative language (Yahoo!) compiled to MapReduce (p. 494) |
| Apache Tez | Low-level API for executing trees/DAGs of algebraic operations, aimed at system implementors (p. 495) |
| RDD | Resilient Distributed Dataset: collection of records stored across machines, recoverable from other machines on failure (p. 496) |
| `flatMap()` | Calls a user function returning an iterator per record and returns the union of all values (pp. 496–497) |
| `reduceByKey()` | Group by first attribute of a pair RDD and aggregate the second with a binary function (p. 498) |
| Lazy evaluation | Operations build a tree/DAG evaluated only when an action (e.g. `collect()`, `saveAsTextFile()`) demands it (pp. 498–499) |
| DataSet (Spark) | Spark type for records with attributes; `Dataset<Row>` or typed via a bean class (pp. 499–500) |
| Streaming data | Data that arrive in a continuous fashion (p. 500) |
| Real time | Processed as data arrive, with delays guaranteed below some bound (p. 500) |
| Data-at-rest | Data stored in a database, as opposed to streaming data (p. 502) |
| Window | Subset of a stream defined by timestamp range or number of tuples (p. 502) |
| Continuous query | Query registered to run continuously, outputting a stream of updates to its result (p. 503) |
| Punctuation | Metadata tuple stating all future tuples have a timestamp greater than some value (p. 503) |
| Complex event processing (CEP) | Pattern-matching rules (pattern + action) over subsequences of tuples (p. 504) |
| Lambda architecture | One copy of input to a stream-processing system, another to a database (p. 504) |
| Tumbling / hopping / sliding / session window | Adjacent non-overlapping; fixed width, overlapping; around each tuple; per user with time-out (p. 505) |
| Topology / spout / bolt | Storm's routing graph / data-source node / operator node (p. 507) |
| Publish-subscribe (pub-sub) | Data published with a topic is sent to all subscribers of that topic (p. 507) |
| Retention period | How long Kafka keeps tuples for a topic, even with no subscriber (p. 507) |
| Discretized stream | Spark's division of a stream into time windows fed to algebraic operators (p. 508) |
| Graph database | Database (e.g. Neo4j) with node/edge relations, path-query languages and efficient traversal (p. 509) |
| Cypher | Neo4j's query language (`match … where … return`) (p. 509) |
| Bulk synchronous processing (BSP) | Iterative vertex-centric graph computation with messages between neighbours (p. 510) |
| Superstep | One BSP iteration; messages sent are received in the next superstep (p. 510) |
| Pregel / Giraph / GraphX | Google's fault-tolerant BSP system / its open-source version / Spark's graph component (p. 511) |

## Highlights — must know

### The three V's (p. 468)

| V | What it means | Consequence |
|---|---|---|
| Volume | Thousands of machines, not tens to hundreds | Parallel storage and processing |
| Velocity | Very high arrival rates; process items as they arrive | Streaming data systems |
| Variety | Semi-structured, textual, graph data | New languages and frameworks beyond SQL |

The chapter uses only three V's. It does not list veracity or value.

### Four kinds of Big Data storage (pp. 472–473)

| Kind | Interface | Who handles partitioning | Examples |
|---|---|---|---|
| Distributed file system | File names, directories | The file system (NameNode) | GFS, HDFS |
| Sharding across databases | Traditional DB per shard | Application / client software | Users partitioned by ID |
| Key-value store | `put`/`get`, maybe limited queries | The store (automatic, with replication and load balancing) | Bigtable, HBase, Dynamo, Cassandra, MongoDB, PNUTS |
| Parallel / distributed database | Traditional (SQL) | The database | Since the 1980s; tens to hundreds of nodes |

### What key-value stores give up (p. 477)

- Declarative querying (SQL or other).
- Transactions (atomic multi-update commit and concurrency control).
- Retrieval by selection on non-key attributes (some document stores do support it).
- Reason: these are hard on very large clusters and are sacrificed for scalability. Many stores have since added SQL and transactions back.

### Social-network feed: two join-free designs (p. 471)

| | Alternative 1 (pull) | Alternative 2 (push) |
|---|---|---|
| At read | Find friends, query each friend's object | All summaries already in the user's object |
| At write | Store post in own object | Send summary to every friend's object |
| Cost | Higher query-time cost | Higher storage and write cost |
| Used by | Facebook news feed (as of 2018, per footnote) | |

### Replication arithmetic (p. 481)

- Consistent update and read under failures typically needs a **majority** of replicas.
- 3 replicas → tolerate 1 failure. 5 replicas → tolerate 2 failures.
- Under a **network partition**, no protocol can guarantee both availability and consistency. You choose availability (stale reads, divergent replicas merged by the application) or consistency (possible non-availability).

### MapReduce word count (Figure 10.3, pp. 484–485)

```text
map(String record) {
    For each word in record
        emit(word, 1).
}

reduce(String key, List value_list) {
    String word = key;
    int count = 0;
    For each value in value_list
        count = count + value
    output(word, count)
}
```

Worked example on "One a penny, two a penny, hot cross buns.":

| Stage | Records |
|---|---|
| map output | ("one",1) ("a",1) ("penny",1) ("two",1) ("a",1) ("penny",1) ("hot",1) ("cross",1) ("buns",1) |
| after shuffle/sort | ("a",[1,1]) ("buns",[1]) ("cross",[1]) ("hot",[1]) ("one",[1]) ("penny",[1,1]) ("two",[1]) |
| reduce output | ("one",1) ("a",2) ("penny",2) ("two",1) ("hot",1) ("cross",1) ("buns",1) |

### Log processing (Figures 10.5 and 10.6, pp. 486–487)

```text
map(String record) {
    String attribute[3];
    break up record into tokens (based on space character), and
        store the tokens in array attributes
    String date = attribute[0];
    String time = attribute[1];
    String filename = attribute[2];
    if (date between 2013/01/01 and 2013/01/31
            and filename starts with "http://db-book.com/slide-dir")
        emit(filename, 1).
}

reduce(String key, List value_list) {
    String filename = key;
    int count = 0;
    For each value in value_list
        count = count + value
    output(filename, count)
}
```

### Word count in Hadoop (Figure 10.9, p. 491)

Imports are omitted, as in the book.

```java
public class WordCount {
    public static class Map extends Mapper<LongWritable, Text, Text, IntWritable> {
        private final static IntWritable one = new IntWritable(1);
        private Text word = new Text();

        public void map(LongWritable key, Text value, Context context)
                throws IOException, InterruptedException {
            String line = value.toString();
            StringTokenizer tokenizer = new StringTokenizer(line);
            while (tokenizer.hasMoreTokens()) {
                word.set(tokenizer.nextToken());
                context.write(word, one);
            }
        }
    }

    public static class Reduce extends Reducer<Text, IntWritable, Text, IntWritable> {
        public void reduce(Text key, Iterable<IntWritable> values, Context context)
                throws IOException, InterruptedException {
            int sum = 0;
            for (IntWritable val : values) {
                sum += val.get();
            }
            context.write(key, new IntWritable(sum));
        }
    }

    public static void main(String[] args) throws Exception {
        Configuration conf = new Configuration();
        Job job = new Job(conf, "wordcount");

        job.setOutputKeyClass(Text.class);
        job.setOutputValueClass(IntWritable.class);
        job.setMapperClass(Map.class);
        job.setReducerClass(Reduce.class);
        job.setInputFormatClass(TextInputFormat.class);
        job.setOutputFormatClass(TextOutputFormat.class);
        FileInputFormat.addInputPath(job, new Path(args[0]));
        FileOutputFormat.setOutputPath(job, new Path(args[1]));

        job.waitForCompletion(true);
    }
}
```

| Generic parameter | Mapper | Reducer |
|---|---|---|
| Input key | `LongWritable` (byte offset) | `Text` (word) |
| Input value | `Text` (line) | `IntWritable` (via `Iterable`) |
| Output key | `Text` (word) | `Text` (word) |
| Output value | `IntWritable` (1) | `IntWritable` (sum) |

### Relational operators as MapReduce (pp. 493–494)

| Operation | map() | reduce() |
|---|---|---|
| Selection σ | Emit the record if it satisfies the predicate | None (or identity) |
| Group by + aggregate γ | Emit (group-by values, record or attribute) | Compute aggregate over the list |
| Equijoin r ⋈_{r.A=s.A} s | Emit (r_i.A, r_i) and (s_i.A, s_i), each tagged with its source relation | Separate r and s tuples, output their cross product |

### Word count in Spark (Figure 10.10, p. 497)

The extraction printed the closing generic brackets of `List<Tuple2<String, Integer>>` as `»`. They are restored below.

```java
import java.util.Arrays;
import java.util.List;
import scala.Tuple2;
import org.apache.spark.api.java.JavaPairRDD;
import org.apache.spark.api.java.JavaRDD;
import org.apache.spark.sql.SparkSession;

public class WordCount {
    public static void main(String[] args) throws Exception {
        if (args.length < 1) {
            System.err.println("Usage: WordCount <file-or-directory-name>");
            System.exit(1);
        }
        SparkSession spark =
            SparkSession.builder().appName("WordCount").getOrCreate();

        JavaRDD<String> lines = spark.read().textFile(args[0]).javaRDD();
        JavaRDD<String> words = lines.flatMap(s -> Arrays.asList(s.split(" ")).iterator());
        JavaPairRDD<String, Integer> ones = words.mapToPair(s -> new Tuple2<>(s, 1));
        JavaPairRDD<String, Integer> counts = ones.reduceByKey((i1, i2) -> i1 + i2);

        counts.saveAsTextFile("outputDir"); // Save output files in this directory

        List<Tuple2<String, Integer>> output = counts.collect();
        for (Tuple2<String, Integer> tuple : output) {
            System.out.println(tuple);
        }
        spark.stop();
    }
}
```

The chapter gives Spark code in Java only. It says Python and Scala APIs exist (p. 496) but shows no Python example.

| MapReduce concept | Spark equivalent in Figure 10.10 |
|---|---|
| Input format splitting into lines | `spark.read().textFile()` |
| map() emitting many words | `flatMap()` |
| emit(word, 1) | `mapToPair(s -> new Tuple2<>(s, 1))` |
| shuffle + reduce() | `reduceByKey((i1, i2) -> i1 + i2)` |
| reduce output to files | `saveAsTextFile()` |

### Spark DataSet query (p. 499)

```java
Dataset<Row> instructor = spark.read().parquet("...");
Dataset<Row> department = spark.read().parquet("...");
instructor.filter(instructor.col("salary").gt(100000))
    .join(department, instructor.col("dept_name")
        .equalTo(department.col("dept_name")))
    .groupBy(department.col("building"))
    .agg(count(instructor.col("ID")));
```

The relational equivalent is selection salary > 100000, join on `dept_name`, then γ by `building` with count(ID). Typed form (p. 500):

```java
Dataset<Instructor> instructor = spark.read().parquet("...")
    .as(Encoders.bean(Instructor.class));
```

### MongoDB shell (Figure 10.2, p. 478)

The extraction turns underscores into spaces (`dept name`, `tot cred`, `id`). They are restored below to the university-schema names, and the system identifier to `_id`. `findOne` is printed with `"ID"` in the source, as here.

```javascript
show dbs                       // Shows available databases
use sampledb                   // Use database sampledb, creating it if it does not exist
db.createCollection("student") // Create a collection
db.createCollection("instructor")
show collections               // Shows all collections in the database

db.student.insert({ "id" : "00128", "name" : "Zhang",
    "dept_name" : "Comp. Sci.", "tot_cred" : 102, "advisors" : ["45565"] })
db.student.insert({ "id" : "12345", "name" : "Shankar",
    "dept_name" : "Comp. Sci.", "tot_cred" : 32, "advisors" : ["45565"] })
db.student.insert({ "id" : "19991", "name" : "Brandt",
    "dept_name" : "History", "tot_cred" : 80, "advisors" : [] })
db.instructor.insert({ "id" : "45565", "name" : "Katz",
    "dept_name" : "Comp. Sci.", "salary" : 75000,
    "advisees" : ["00128","12345"] })

db.student.find()                  // Fetch all students in JSON format
db.student.findOne({"ID": "00128"}) // Find one matching student

db.student.remove({"dept_name": "Comp. Sci."}) // Delete matching students
db.student.drop()                  // Drops the entire collection
```

### Streaming query approaches (pp. 503–504)

| Approach | Idea | Weakness or note |
|---|---|---|
| Continuous queries | Stream = inserts to a relation; registered SQL query emits result updates | Floods consumers at high rates; bad for aggregates |
| Stream query languages | Window operators turn streams into relations | Need increasing timestamps or punctuations |
| Algebraic operators | User-defined stateful operators, tuples routed between them | Widely adopted (Storm, Kafka, Flink, Spark) |
| Pattern matching (CEP) | Pattern + action rules | Oracle Event Processing, StreamInsight, FlinkCEP |

### Window types (p. 505)

| Window | Overlap | Defined by | Example |
|---|---|---|---|
| Tumbling | No, adjacent | Size | Hourly |
| Hopping | Yes | Width and hop | 1-hour window every 20 min |
| Sliding | Yes | Size around each tuple | In SQL standard |
| Session | No | User and time-out (and optional max duration) | Time-out 5 min: 10:00, 10:04 → one session; 11:00 → another |

Azure Stream Analytics tumbling window (p. 505). It is printed with `select item` and `group by itemid`, and with "window end" for `window_end` (underscore restored):

```sql
select item, System.Timestamp as window_end, sum(amount)
from order timestamp by datetime
group by itemid, tumblingwindow(hour, 1)
```

Join rules (p. 506): stream ⋈ relation gives a stream (with the stream tuple's timestamp); stream ⋈ stream needs a bounded time difference (e.g. ≤ 1 hour).

### Cypher (pp. 509–510)

```cypher
match (i:instructor)<-[:advisor]-(s:student)
where i.dept_name = 'Comp. Sci.'
return i.ID as ID, i.name as name, collect(s.name) as advisees
```

```cypher
match (c1:course)-[:prereq *1..]->(c2:course)
return c1.course_id, c2.course_id
```

`*1..` means paths of one or more `prereq` edges. A minimum of 0 would make each course its own prerequisite. Underscores in `dept_name` and `course_id` are restored from the extraction's spaces.

### Parallel graph processing (pp. 510–511)

| | MapReduce / algebraic | Bulk synchronous processing |
|---|---|---|
| Graph storage | Relations in a parallel store | In memory, vertices partitioned |
| Each iteration | Joins; whole graph reread | Superstep: per-vertex method, messages to neighbours |
| Termination | — | All vertices vote to halt and no messages sent |
| Systems | MapReduce, Spark, parallel DBs | Pregel, Giraph, Spark GraphX |
| Weakness | Inefficient for long iterative traversals | — |

## Illustrations

### HDFS architecture (Figure 10.1, p. 474)

```text
                 +--------------------------------+        +-----------------------------+
   Metadata ops  |            NameNode            |        |         BackupNode          |
 Client -------->| metadata: name -> block ids,   |------->| metadata (name, replicas..) |
                 | block id -> replica machines   |        +-----------------------------+
                 +--------------------------------+
                                 |
          block read             | (block locations)
 Client <------------+           v
                     |   +------------- DataNodes --------------+
                     +---| [blk][blk][blk]   |   [blk][blk][blk] |
 Client ------------>    |      Rack 1      <-->     Rack 2      |
          block write    +----------- replication --------------+
```

Read: the client asks the NameNode for block IDs and locations, then fetches each block from one replica. Write: the NameNode assigns new block IDs to (usually) three DataNodes, and the client sends the data to them directly (p. 475).

### Flow of keys and values (Figure 10.7, p. 488)

```text
 map inputs        map outputs           reduce inputs
 (key, value)                            (key, list of values)

 mk1  mv1  ---->   rk1  rv1     \        rk1  rv1, rv7, ...
                   rk7  rv2      \       rk2  rv8, rvi, ...
 mk2  mv2  ---->   rk3  rv3       >--->  rk3  rv3, ...
                   rk1  rv7      /       rk7  rv2, ...
                   rk2  rv8     /        ...
 mkn  mvn  ---->   rk2  rvi    /         rki  ..., rvn, ...
                   rki  rvn
                     (shuffle: group/sort by reduce key)
```

### Parallel MapReduce job (Figure 10.8, p. 489)

```text
                         User Program
                     copy /   |copy   \ copy
                         v    v        v
                           Master
                 assign map /    \ assign reduce
                           v      v
 Input file     +-------+              +----------+       Output files
 partitions     | Map 1 |--local write | Reduce 1 |--write--> File 1
  Part 1 ------>|       |   (sorted,   |          |
  Part 2        +-------+  partitioned +----------+
  Part 3 ------>| Map 2 |  per reducer)| Reduce 2 |--write--> File 2
  Part 4        +-------+       \      +----------+
   ...          | Map n |  Intermediate  remote read,  ...
  Part n ------>|       |  files    ---> sort       | Reduce m |--> File m
                +-------+
```

The source figure labels the second reducer "Reduce 1" as well. It is drawn here as Reduce 2 for clarity.

### Spark operator tree for word count (pp. 498–499)

```text
        saveAsTextFile() / collect()     <- action forces evaluation
                    |
              reduceByKey(+)             <- repartitions by word
                    |
           mapToPair(s -> (s,1))
                    |
        flatMap(split line into words)
                    |
           textFile(args[0])             <- leaf: reads file/directory
```

### Lambda architecture (p. 504)

```text
                    +--> stream-processing system --> fast results (in memory, no persistence)
 incoming stream ---+
                    +--> database (persistent) ------> later / batch queries
   problems: queries written twice; streaming queries cannot use stored data efficiently
```

### Stream routing: DAG vs publish-subscribe (Figure 10.11, pp. 506–507)

```text
 (a) DAG                                   (b) Publish-subscribe

 Source --> Op --+                          Source --publish(t1)--+          +--subscribe--> Op --publish(t3)--+
 Source --> Op --+--> Op --> Sink           Source --publish(t2)--+-> Pub-Sub +--subscribe--> Op --publish(t4)--+
 Source --> Op ----> Op ---> Sink           Source --publish(..)--+   System  +--subscribe--> Sink (t3)
                                                                             +--subscribe--> Sink (t4)
 tuple sent on all out-edges;              each source/operator output has a unique topic;
 Storm: topology, spouts, bolts            operators added/removed easily (Kafka, retention period)
```

### BSP superstep (p. 510)

```text
 superstep k:   each vertex v: read messages sent in step k-1
                               update state(v)
                               send messages to neighbours  ---> delivered in step k+1
                               optionally vote to halt
 stop when:     all vertices voted to halt AND no messages in flight
 result:        state at each vertex
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 10 | Elmasri & Navathe |
|---|---|---|
| Definition of Big Data | Volume, velocity, variety; "any need requiring a high degree of parallelism" (pp. 467–468) | Ch 25.1: volume, velocity, variety **plus veracity** (and value). Defines it as datasets beyond typical DBMS tools |
| NoSQL framing | Key-value stores "sometimes called NoSQL systems" because they lack SQL; many later added SQL and transactions (p. 477) | Ch 24: "Not Only SQL", with four categories: document, key-value, column-based/wide column, graph (Ch 24.1.3) |
| CAP | States the result (no availability + consistency under partitions) without the name "CAP"; majority-of-replicas rule (pp. 481–482) | Ch 24.2 names the CAP theorem, defines C, A, P and distinguishes CAP consistency from ACID consistency. Discusses eventual consistency |
| MongoDB | Shell example on the university schema, shard key, router (pp. 478–479) | Ch 24.3: BSON, `_id`/ObjectId parts, three design options, replica sets with arbiters, range vs hash shard chunks. Much more detail |
| Bigtable / HBase | Key = (record-id, attribute-name, timestamp); reversed-URL prefix trick; JSON flattening (pp. 479–480) | Ch 24.5: HBase column families, qualifiers, regions, region servers, Zookeeper |
| Key-value internals | Not covered here (deferred to Ch 21) | Ch 24.4: DynamoDB, Voldemort, consistent hashing, vector clocks |
| HDFS | NameNode, DataNodes, BackupNode, 3 replicas, read/write protocol (pp. 473–475) | Ch 25.3: Journal, checkpoints, heartbeats, block reports, rack-aware placement, scalability numbers. Much deeper |
| MapReduce | Pseudocode word count and log processing, shuffle, combiner, full Hadoop Java code (pp. 483–493) | Ch 25.2 and 25.4: general type signature, JobTracker/TaskTracker runtime, schedulers, many join strategies, YARN (25.5) |
| SQL on MapReduce | Selection, group-by, join as map/reduce; Hive, SCOPE, Pig (pp. 493–494) | Ch 25.4.2–25.4.3: Pig Latin data model, Hive metastore, partitions and buckets, SerDe, optimizations |
| Spark | Full section: RDDs, `flatMap`, `reduceByKey`, lazy evaluation, DataSet, Java code (pp. 496–500) | Ch 25.6.6: short overview of RDDs and Spark components only |
| Tez | Low-level DAG API, Hive on Tez (p. 495) | Ch 25.5.3: Tez on YARN with a join + group-by example |
| Streaming | Full section 10.5: windows, continuous queries, punctuations, CEP, Storm, Kafka, Flink, lambda architecture | Not covered beyond naming Storm as a YARN service (Ch 25.6.4) |
| Graph databases | Neo4j/Cypher on the university schema; parallel graph processing via BSP, Pregel, Giraph, GraphX (pp. 508–511) | Ch 24.6: Neo4j data model, labels, Cypher clause list on the COMPANY schema. Giraph only briefly in Ch 25.5.3 |
| Parallel DB vs Hadoop | Parallel DBs target tens to hundreds of nodes and restart failed queries (pp. 480–481) | Ch 25.6.1: Pavlo et al. benchmark (3–6x faster parallel DBMSs) and convergence |

In short, E&N goes deeper on NoSQL store internals and Hadoop/YARN mechanics. Silberschatz is broader, covering Spark's algebraic model, streaming and BSP graph processing, and it uses its university schema in every example.

## Common pitfalls

- **Sharding vs key-value store.** With application-level sharding, the application routes queries and manages rebalancing and replicas. A parallel key-value store does all this automatically (pp. 476–477).
- **"NoSQL" does not mean "no SQL ever".** Many key-value stores later added SQL and transactions (p. 477).
- **Replica consistency is not transaction atomicity.** Section 10.2.5 separates the two problems: atomic multi-machine updates, and consistent updates of replicated items (p. 481).
- **A partition is not a machine failure.** A network partition means *live* machines cannot communicate. Availability and consistency cannot both be guaranteed under partitions (p. 481).
- **Reduce sums, not counts.** With a combiner or partial addition, values reaching `reduce()` are not all 1, so counting list elements would be wrong (pp. 485, 487).
- **The shuffle is not user code.** The system exchanges and sorts map output by reduce key. Sorted output is a side effect (p. 486).
- **Map output goes to local files, not HDFS.** Reducers fetch it remotely. Reduce output, and the output between chained MapReduce steps, goes to the distributed file system (pp. 488, 490).
- **The Hadoop map key is a byte offset, not a line number.** It is a `LongWritable` because files may exceed 4 GB (pp. 492–493).
- **The text and the code differ on one method name.** The bullet on p. 493 says `addOutputPath`, but the code uses `FileOutputFormat.setOutputPath` (p. 491).
- **Spark `map()` vs `flatMap()`.** `map()` returns exactly one record per input. `flatMap()` returns any number, via an iterator (pp. 496–497).
- **Spark calls do not run immediately.** They build an operator tree or DAG, and only actions such as `collect()` or `saveAsTextFile()` trigger evaluation (pp. 498–499).
- **`reduceByKey` needs an order-insensitive function.** It must give the same result regardless of application order (p. 498).
- **Hopping vs sliding windows.** Hopping windows have fixed boundaries that advance by a hop. Sliding windows are centred on each incoming tuple (p. 505).
- **Stream–stream joins need a time bound.** Without one, entire streams would have to be stored (p. 506).
- **BSP messages are delayed one superstep.** They are received in the *next* iteration, not the same one (p. 510).
- **Neo4j (as of 2018) is centralized.** Parallel graph processing uses BSP systems or MapReduce/Spark instead (p. 510).

## Self-check

1. Name the three V's and say which one motivates streaming data systems.
2. Describe what the HDFS NameNode stores and how a file write proceeds.
3. Give two limitations of sharding done in application code that parallel key-value stores address.
4. With 5 replicas and majority-based updates, how many machine failures can be tolerated? What can no protocol guarantee under a network partition?
5. Trace word count on "One a penny, two a penny, hot cross buns." through map output, shuffle output and reduce output.
6. Why does the word-count `reduce()` add the values instead of counting them, and what does a combiner achieve?
7. How is an equijoin r ⋈_{r.A=s.A} s implemented in a single MapReduce step?
8. What do "resilient" and "distributed" mean in RDD, and why is Spark's lazy evaluation useful?
9. Distinguish tumbling, hopping and session windows. With a 5-minute time-out, how many sessions do operations at 10:00, 10:04 and 11:00 form?
10. What is a superstep in bulk synchronous processing, and why is BSP more efficient than MapReduce for iterative graph algorithms?

<details><summary>Answers</summary>

1. Volume, velocity and variety. **Velocity**: data must be processed as they arrive to detect and respond to events, which is what streaming data systems do (p. 468).
2. For each file it stores the list of block identifiers, and for each block the machines holding copies. On a write, it creates new block IDs, assigns each to several (usually three) DataNodes and returns the assignment. The client then sends the block data to those machines (p. 475).
3. Any two of these: the application must track partitioning and route queries; offloading data from an overloaded database is non-trivial; more databases mean more failures; replicas must be managed and kept consistent; cross-database queries must be assembled by the application. Parallel key-value stores partition, route, replicate, add machines and balance load automatically (pp. 476–477).
4. Two failures, since a majority of 3 remains (p. 481). No protocol can ensure availability while also guaranteeing consistency in the presence of network partitions (p. 481).
5. Map output: ("one",1) ("a",1) ("penny",1) ("two",1) ("a",1) ("penny",1) ("hot",1) ("cross",1) ("buns",1). Shuffle output: ("a",[1,1]) ("buns",[1]) ("cross",[1]) ("hot",[1]) ("one",[1]) ("penny",[1,1]) ("two",[1]). Reduce output: ("one",1) ("a",2) ("penny",2) ("two",1) ("hot",1) ("cross",1) ("buns",1) (pp. 484–485).
6. Optimizations such as a combiner or partial addition per input file mean the values reaching `reduce()` may not be 1 (pp. 485, 487). A combiner performs part of the reduce at the map node, so each map node sends one entry per word, which cuts network traffic (pp. 490, 492).
7. `map()` emits (r_i.A, r_i) for each r tuple and (s_i.A, s_i) for each s tuple, tagged with the source relation. `reduce()` is called per join-attribute value, separates the r and s tuples, and outputs their cross product (p. 494).
8. Distributed: the records are stored on different machines. Resilient: if a machine fails, the records can be retrieved from other machines (p. 496). Lazy evaluation builds a tree or DAG of operations that runs only when an action demands it, so a query optimizer can first rewrite it into a faster equivalent (pp. 498–499).
9. Tumbling windows are adjacent and non-overlapping. Hopping windows have a fixed width but overlap (e.g. a 1-hour window every 20 minutes). A session window is per user and contains operations each within the time-out of the previous one. The example gives **two** sessions: {10:00, 10:04} and {11:00} (p. 505).
10. A superstep is one iteration. Each vertex's method consumes the messages sent in the previous superstep, updates the vertex state and may send messages to neighbours, which receive them in the next superstep. Computation stops when all vertices vote to halt and no messages are sent. BSP keeps the graph in memory, partitioned by vertex, so it is not reread each iteration. MapReduce-style approaches typically read the whole graph in every iteration (p. 510).

</details>
