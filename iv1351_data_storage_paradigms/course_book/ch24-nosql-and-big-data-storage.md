# Chapter 24 — NOSQL Databases and Big Data Storage Systems

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 10: Distributed Databases, NOSQL Systems, and Big Data · pp. 883–910
> **IV1351 relevance:** Context for the 'data storage paradigms' in the course title: document, key-value, column-family and graph stores as alternatives to the relational model.

## At a glance

- NOSQL is read as "Not Only SQL", not "NO to SQL": many applications need systems other than relational SQL systems to augment their data management (p. 883).
- Most NOSQL systems are distributed databases or distributed storage systems that stress semistructured data, high performance, availability, replication and scalability, rather than immediate consistency, powerful query languages and structured data (p. 883).
- Four main categories: document-based (MongoDB, CouchDB), key-value (DynamoDB, Voldemort, Redis), column-based / wide column (BigTable, Hbase) and graph-based (Neo4j). Hybrids, object databases and XML databases form extra categories (pp. 884–888).
- The CAP theorem says a replicated distributed system cannot guarantee consistency, availability and partition tolerance at the same time. NOSQL systems usually favour availability and partition tolerance and accept weaker consistency, typically eventual consistency (p. 889).
- Typical techniques: horizontal scaling, master-slave or master-master replication, sharding, hashing or range partitioning on keys, schema-less self-describing data, simple CRUD APIs without joins, and versioning (pp. 885–887).

## Section by section

### 24.1 Introduction to NOSQL Systems

#### 24.1.1 Emergence of NOSQL Systems (pp. 884–885)

- E-mail example (Gmail, Yahoo Mail): millions of users with thousands of messages each. A relational system may be inappropriate because (1) SQL systems offer too many services (powerful query language, concurrency control, etc.) the application may not need, and (2) the relational model may be too restrictive. Object-relational options still require schemas, which many NOSQL systems do not (p. 884).
- Facebook example: user profiles, relationships and posts (with images and videos) must be stored in a huge collection of data stores and shown to the right sets of users; such data often needs multiple types of storage systems (p. 884).
- Organisations built their own systems: Google BigTable (Gmail, Google Maps, Web indexing) led to column-based / wide column / column family stores, with Apache Hbase as an open source analogue; Amazon DynamoDB led to key-value (key-tuple, key-object) stores; Facebook's Cassandra mixes key-value and column-based concepts; MongoDB and CouchDB are document stores; Neo4J and GraphBase are graph databases (p. 884).
- OrientDB combines several categories; object databases and native XML databases can also be classed as NOSQL, though they may lack the performance and replication features (p. 885).

#### 24.1.2 Characteristics of NOSQL Systems (pp. 885–887)

Characteristics related to distributed databases and distributed systems (pp. 885–887):

- Scalability: NOSQL uses horizontal scalability (add more nodes as data grows) rather than vertical scalability (expand existing nodes). Scaling happens while the system is running, so data must be redistributed without interrupting operation (p. 885).
- Availability, replication and eventual consistency: data is replicated transparently over two or more nodes. Replication helps availability and read performance but makes writes cumbersome, since every copy must be updated; requiring serializable consistency would slow writes, so many systems use eventual consistency (pp. 885–886).
- Master-slave replication: writes go to the master and are propagated to slaves, usually with eventual consistency. Reads can be configured to go only to the master (like primary-copy concurrency control) or to slaves, with no guarantee of seeing the latest write (p. 886).
- Master-master replication: reads and writes at any replica; copies may be temporarily inconsistent, so a reconciliation method for conflicting concurrent writes is required (p. 886).
- Sharding of files: files with millions of records accessed by thousands of users cannot sit on one node. Sharding (horizontal partitioning) spreads the load; sharding plus replicating the shards improves both load balancing and availability (p. 886).
- High-performance data access: most accesses are by key (similar to an object id), not complex conditions. Hashing applies h(K) to key K and the value gives the location; range partitioning puts objects with Kimin ≤ K ≤ Kimax at location i and is preferred for range queries. Other indexes can locate objects on non-key attributes (pp. 886–887).

Characteristics related to data models and query languages: performance and flexibility over modelling power and complex querying (p. 887).

- Not requiring a schema: semistructured, self-describing data (JSON, XML). A partial schema may be allowed for storage efficiency. Without a schema, constraints must be programmed in the applications (p. 887).
- Less powerful query languages: access is through an API of CRUD (Create, Read, Update, Delete) or SCRUD (plus Search/Find) operations. A high-level language, if present, is a subset of SQL; many systems lack joins, which must be done in application code. Versioning: some systems store multiple versions of a data item with timestamps (p. 887).

#### 24.1.3 Categories of NOSQL Systems (pp. 887–888)

- Four major categories (p. 888), compared in a table under Highlights: (1) document-based, with JSON documents accessed by document id or other indexes; (2) key-value stores, with fast access by key to a value that may be a record, object, document or more complex structure; (3) column-based or wide column, partitioning a table by column into column families (a form of vertical partitioning) stored in their own files, with versioning; (4) graph-based, where related nodes are found by traversing edges with path expressions.
- Additional categories: 5. hybrid NOSQL systems, 6. object databases (Chapter 12), 7. XML databases (Chapter 13). Keyword-based search engines can also be seen as large NOSQL big data stores (p. 888).

### 24.2 The CAP Theorem (pp. 888–889)

- With replication, an update to one copy must reach all copies consistently; otherwise T1 and T2 may update different copies of X, and T3 and T4 may read different values (p. 888). Distributed concurrency control can enforce serializability across replicas, but the overhead defeats the purpose of replicating for performance and availability. Consistency levels range from weak to strong; serializability is the strongest (p. 889).
- The three CAP properties, as defined in the book (p. 889):
  - Consistency: the nodes have the same copies of a replicated data item visible for various transactions.
  - Availability: each read or write request either succeeds or receives a message that it cannot be completed.
  - Partition tolerance: the system keeps operating when a network fault splits the nodes into two or more partitions that can only communicate internally.
- CAP consistency is not ACID consistency: CAP refers to agreement between replicated copies; ACID refers to not violating schema integrity constraints. They relate if replica consistency is treated as a constraint. The theorem itself and the choice NOSQL makes are under Highlights (p. 889).

### 24.3 Document-Based NOSQL Systems and MongoDB

- Document stores hold collections of similar documents. Documents resemble complex objects or XML documents, but no schema is required: they are self-describing. Documents in a collection may have different data elements, and new documents may add new ones. The system extracts element names, and users can request indexes on elements (p. 890).
- JSON is a popular document language; MongoDB and CouchDB are examples (p. 890).

#### 24.3.1 MongoDB Data Model (pp. 890–893)

- Documents are stored in BSON (Binary JSON), which adds data types and is more storage-efficient than JSON. Documents live in collections created with `createCollection`; a capped collection has upper limits on storage space (`size`) and number of documents (`max`), which help the system choose storage options (p. 890).
- Every document has a unique `_id` field (ObjectId), indexed automatically unless the user asks otherwise. It may be user-defined (like a primary key) or system-generated from timestamp (4 bytes), node id (3 bytes), process id (2 bytes) and counter (3 bytes); the book calls this a 16-byte Id value, though the listed parts add up to 12 bytes (p. 891).
- A collection has no schema. Users choose a normalized design (like relational tuples) or a denormalized one (like XML or complex objects). Interdocument references are made by storing ObjectIds of related documents (p. 891).
- Three design options for projects and workers (Figure 24.1, pp. 891–892): (a) the denormalized pattern, with workers embedded as an array of subdocuments in the project and no worker collection; (b) an embedded array of worker ids in the project, with worker documents in a separate "worker" collection; (c) normalized documents, similar to 1NF relations, where each worker document holds a `ProjectId`. Which to use depends on how the data will be accessed.
- Design (c) is not the general normalized design for an M:N relationship; that needs three collections ("project", "employee", "works_on"). In (c) an employee on several projects appears as several worker documents with different `_id` values (pp. 891, 893).
- Design trade-offs from Chapters 9, 12, 13 and 14 apply. Since there is no schema, design rules must be followed whenever documents are inserted (p. 893).

#### 24.3.2 MongoDB CRUD Operations (p. 893)

- `insert` takes a single document or an array of documents; `remove` deletes documents matching a Boolean condition; `update` selects documents by condition and uses a `$set` clause, or replaces a document while keeping its ObjectId; `find` returns documents for which the condition is true (p. 893).

#### 24.3.3 MongoDB Distributed Systems Characteristics (pp. 894–895)

- Updates to a single document are mostly atomic; multidocument transactions use two-phase commit for atomicity and consistency. Replication uses replica sets, a variation of master-slave: one primary copy of collection C on node N1 and at least one secondary on N2 (more on N3, N4, ... at higher storage and write cost) (p. 894).
- A replica set needs at least three participants. With one secondary, an arbiter runs on a third node; it holds no replica but votes in elections for a new primary. The member count n = i + 1 must be odd; if not, an arbiter is added (p. 894).
- All writes go to the primary and propagate to secondaries. The default read preference sends all reads to the primary, so reads see the latest value; reading from any replica improves read performance but may return stale data (p. 894).
- Sharding (horizontal partitioning) splits a collection into disjoint shards placed on different nodes, enabling horizontal scaling and load balancing (p. 894).
- Shard key: a field that must exist in every document and must be indexed (ObjectId qualifies). Its values are divided into chunks by range partitioning, which suits range queries since one node usually holds the whole range, or hash partitioning, which suits single-document lookups because it randomises distribution (p. 895).
- A query router tracks which nodes hold which shards and routes each CRUD operation accordingly; if it cannot tell, the query goes to all shard nodes. Sharding targets performance; replication targets availability when nodes fail (p. 895).

### 24.4 NOSQL Key-Value Stores

- Focus on high performance, availability and scalability. The data model is simple, often with no query language, only operations for programmers (pp. 895–896). The key uniquely identifies a data item and locates it quickly. The value may be a byte string the application interprets, structured rows (tuples), or semistructured data such as JSON; so stores may hold unstructured, semistructured or structured data (p. 896).
- Defining characteristic: every value has a unique key, and retrieval by key must be very fast (p. 896).

#### 24.4.1 DynamoDB Overview (pp. 896–897)

- Amazon product, part of AWS/SDK, used as cloud data storage (p. 896).
- Data model: tables, items and attributes. A table has no schema; it holds self-describing items made of (attribute, value) pairs, single- or multivalued. Items may be given in JSON (p. 896).
- Creating a table requires a name and a primary key, which must exist in every item. The primary key is the key and the item is the value (p. 896).
- Hash type primary key: a single attribute used to build a hash index; items are not ordered on it. Hash and range type: a pair (A, B) where A is hashed and B orders items sharing an A value; such tables can have secondary indexes. Example: ItemID as hash and Date/Timestamp as range to keep multiple versions (p. 896).
- Because DynamoDB is proprietary, its distribution mechanisms are explained through Voldemort (p. 897).

#### 24.4.2 Voldemort Key-Value Distributed Data Store (pp. 897–899)

- Open source (Apache 2.0), based on DynamoDB, used by LinkedIn. Aims: performance, horizontal scalability, replication for availability, sharding for lower latency. All three are realised through consistent hashing (p. 897).
- Simple operations on a store `s`: `s.put(k, v)`, `s.delete(k)`, `v = s.get(k)`. At storage level keys and values are byte arrays (p. 897).
- High-level formatted values: values may be JSON; other formats need a user-provided Serializer class that converts to and from byte strings. Some built-in serializers exist (p. 897).
- Consistent hashing distributes the (k, v) pairs over the cluster nodes; details under Highlights and Illustrations (pp. 897–899).
- Consistency and versioning: concurrent writes are allowed, so replicas can hold different values for one key. Each write carries a vector clock value. On read, versioning and read repair reconcile versions; if the system cannot reconcile, several versions go back to the application, which reconciles them by application semantics and writes the result back (p. 899).

#### 24.4.3 Examples of Other Key-Value Stores (pp. 899–900)

- Oracle NoSQL Database: Oracle's key-value store (p. 899).
- Redis: caches data in main memory for performance, offers master-slave replication and high availability, and persists by backing the cache up to disk (p. 900).
- Apache Cassandra: hard to categorise; listed as column-based or key-value; used by Facebook and many others (p. 900).

### 24.5 Column-Based or Wide Column NOSQL Systems

- Google BigTable (used in Gmail) stores data on the Google File System (GFS). Apache Hbase is similar but usually uses HDFS (Hadoop Distributed File System), and can also use Amazon S3. Cassandra also fits here (p. 900).
- BigTable/Hbase is described as a "sparse multidimensional distributed persistent sorted map", where map means a collection of (key, value) pairs. Main difference from key-value stores: the key is multidimensional, typically table name, row key, column and timestamp; the column itself is column family plus column qualifier (p. 900).

#### 24.5.1 Hbase Data Model and Versioning (pp. 900–902)

- Concepts: namespaces, tables, column families, column qualifiers, columns, rows, data cells. A column is (column family:column qualifier). Data values are strings, stored self-describingly. Table, row and column do not mean exactly what they mean relationally (pp. 900–901).
- Tables and rows: each row has a unique row key; row keys are strings that must be lexicographically orderable (p. 901).
- Column families are named and fixed at table creation; they cannot be changed later. Column qualifiers are not declared at creation but appear dynamically as rows are inserted, which makes the model self-describing; programmers must still know which qualifiers belong to each family. A column family resembles vertical partitioning: columns accessed together are stored in the same files, each family in its own HDFS files (p. 901).
- Versions and timestamps: several versions per item, each with a long-integer timestamp of milliseconds since midnight 1 January 1970 UTC (like `java.util.Date.getTime()`, also used in MongoDB). Users may set timestamps explicitly in Date format (pp. 901–902).
- Cells: a cell's key is (table, rowid, columnfamily, columnqualifier, timestamp). Without a timestamp the latest version is returned, unless a default number of versions is set. Versions to retrieve and to keep are table-creation parameters. A namespace is a collection of tables used together, corresponding to a relational database (p. 902).

#### 24.5.2 Hbase CRUD Operations (p. 903)

- Only low-level CRUD; complex operations such as joins between rows of different tables are the application's job. `create` makes a table with its column families (no qualifiers); `put` inserts new data or new versions; `get` retrieves one row; `scan` retrieves all rows (p. 903).

#### 24.5.3 Hbase Storage and Distributed System Concepts (p. 903)

- Each table is divided into regions, each holding a range of row keys (hence the need for ordered row keys). Each region has stores, one per column family. Regions are assigned to region servers (storage nodes). A master server monitors region servers, splits tables into regions and assigns them (p. 903).
- Hbase is built on Apache Zookeeper (naming, distribution, synchronisation, coordination, replication) and HDFS (distributed file services). Zookeeper can be replicated and keeps its data in main memory (p. 903).

### 24.6 NOSQL Graph Databases and Neo4j

- A graph is a collection of vertices (nodes) and edges; both can be labelled with entity or relationship types and both can carry data. Neo4j is open source and implemented in Java (pp. 903–904).

#### 24.6.1 Neo4j Data Model (pp. 904–905)

- Nodes and relationships, both with properties. Nodes may have zero, one or several labels; nodes with the same label form a collection used for querying (p. 904).
- Relationships are directed, with a start node, an end node and a relationship type (similar role to a label). Properties use a map pattern of `name : value` pairs in curly brackets, e.g. `{Lname : 'Smith', Fname : 'John', Minit : 'B'}` (p. 904).
- Comparison with ER/EER: nodes = entities, labels = entity types and subclasses, relationships = relationship instances, relationship types = relationship types, properties = attributes. Differences: Neo4j relationships are directed; a node may have no label; and the Neo4j model underlies an actual high-performance distributed database, whereas ER/EER is mainly for design. Multiple labels, e.g. `PERSON:EMPLOYEE:MANAGER`, resemble an entity type plus subclasses in EER (pp. 904–905).
- The arrow gives a relationship's direction, but it can be traversed either way. In Figure 24.4(b) only WorksOn relationships have a property (Hours) (p. 905).
- Paths: a traversal pattern from a start node through one or more relationships to end nodes; similar to path expressions in OQL and XPath/XQuery (p. 905).
- Optional schema: since Neo4j 2.0, indexes and constraints can be created on labels and properties, e.g. the equivalent of a key constraint on a property of a label. Every node gets an internal system-defined id; users can index properties of a label's nodes, e.g. Empid for EMPLOYEE, Dno for DEPARTMENT, Pno for PROJECT (p. 905).

#### 24.6.2 The Cypher Query Language of Neo4j (pp. 905–908)

- Cypher is high-level and declarative: it creates nodes and relationships, finds them by pattern, and deletes or modifies data. A query is made of clauses; the result of one clause can feed the next (p. 905).
- Main clauses (Figure 24.4(c), p. 907): MATCH (pattern), WITH (aggregates and query variables), WHERE, RETURN, ORDER BY, LIMIT, CREATE, DELETE, SET and REMOVE (property values and labels). Examples are under Highlights (pp. 907–908).

#### 24.6.3 Neo4j Interfaces and Distributed System Characteristics (p. 908)

- Enterprise and community editions both support the graph model and storage, Cypher, a high-performance native API, drivers for Java, Python, PHP and the REST API, and ACID properties. The enterprise edition adds caching, clustering of data and locking (p. 908).
- Graph visualization interface for showing a subset of nodes and edges, including query results (p. 908).
- Master-slave replication: one node in the cluster is master; data and indexes are fully replicated on every node; synchronisation methods are configurable. Also main memory caching of graph data, and logical logs for failure recovery (p. 908).

### 24.7 Summary (p. 909)

- Restates the chapter: NOSQL systems target efficient storage and retrieval of big data; the four categories; eventual consistency and the CAP theorem explain the emphasis on availability; some systems span several categories (p. 909).

## Key terms

| Term | Meaning |
|---|---|
| NOSQL | "Not Only SQL": systems that augment relational SQL systems for big data, usually distributed, schema-less and highly available (p. 883) |
| Emergence motivation | Huge data volumes (e-mail, social media); SQL offers too many unneeded services and the relational model can be too restrictive (p. 884) |
| Horizontal scalability | Growing the system by adding nodes while it runs; contrasted with vertical scalability (bigger nodes) (p. 885) |
| Availability (NOSQL) | Continuous operation achieved by transparent replication on two or more nodes (p. 885) |
| Master-slave replication | All writes at the master, propagated to slaves; reads at master only or also at slaves (possibly stale) (p. 886) |
| Master-master replication | Reads and writes at any replica; needs reconciliation of conflicting writes (p. 886) |
| Sharding | Horizontal partitioning of a file's records across nodes for load balancing (p. 886) |
| Hashing / range partitioning | Locating an object by h(K), or by which key range Kimin ≤ K ≤ Kimax holds K; range suits range queries (p. 886) |
| Schema not required | Self-describing semistructured data (JSON, XML); constraints move into application code (p. 887) |
| Less powerful query languages | CRUD (Create, Read, Update, Delete) or SCRUD (plus Search) API operations, at most a subset of SQL; joins often left to the application (p. 887) |
| Versioning | Storing several timestamped versions of a data item (p. 887) |
| CAP theorem | Consistency, availability and partition tolerance cannot all be guaranteed at once with replication (p. 889) |
| Eventual consistency | Relaxed consistency where replicas become the same over time; common in NOSQL (pp. 886, 889) |
| Document store | Stores collections of similar self-describing documents, e.g. JSON; MongoDB, CouchDB (p. 890) |
| MongoDB collection / document | Documents (in BSON) grouped in collections, each with a unique `_id` ObjectId (pp. 890–891) |
| Embedding vs referencing | Denormalized subdocuments inside a document vs storing ObjectIds of related documents (p. 891) |
| Replica set | MongoDB master-slave variant: one primary, secondaries, possibly an arbiter; odd member count (p. 894) |
| Shard key | Indexed field present in every document, used for range or hash partitioning into chunks (p. 895) |
| Key-value store | Each value has a unique key and key lookup is very fast; value format varies (p. 896) |
| DynamoDB | Amazon key-value store; schema-less tables of items; hash or hash-and-range primary key (p. 896) |
| Voldemort | Open source DynamoDB-style store using consistent hashing; put/get/delete (p. 897) |
| Consistent hashing | Hash values on a ring; an item goes to the next node clockwise from h(k) (pp. 897–899) |
| Vector clock / read repair | Write version stamps and read-time reconciliation of divergent replicas (p. 899) |
| Wide column store | Column-based system; key = table, row key, column, timestamp; BigTable, Hbase, Cassandra (p. 900) |
| Column family / column qualifier | Family fixed at table creation and stored in its own files; qualifiers added dynamically per row (p. 901) |
| Region / region server | Range of row keys of a table / storage node holding regions, coordinated by a master server (p. 903) |
| Graph database | Data as nodes and edges, both labelled and carrying data (p. 903) |
| Neo4j node, relationship, label, property | Nodes with zero or more labels; directed typed relationships; properties as name:value maps (p. 904) |
| Cypher | Neo4j's declarative query language built from clauses such as MATCH, WHERE, RETURN (p. 905) |

## Highlights — must know

### Why NOSQL emerged

- Applications such as free e-mail and social media hold vast data for millions of users. SQL systems may offer too many services the application does not need, and the structured relational model may be too restrictive; even object-relational systems require schemas. Google (BigTable), Amazon (DynamoDB) and Facebook (Cassandra) therefore built their own systems, and others followed with MongoDB, CouchDB and Neo4j (p. 884).

### General characteristics

| Distributed-system characteristics | Data-model / query characteristics |
|---|---|
| Horizontal scalability while operational | Schema not required (self-describing JSON/XML) |
| Availability through replication; eventual consistency | Less powerful query languages: CRUD/SCRUD APIs, no joins |
| Master-slave and master-master replication | Versioning with timestamps |
| Sharding of files (horizontal partitioning) | |
| High-performance access by key: hashing or range partitioning | |

### CAP theorem

- As the book states it: "it is not possible to guarantee all three of the desirable properties—consistency, availability, and partition tolerance—at the same time in a distributed system with data replication." The designer must choose two of the three (p. 889).
- Traditional SQL applications usually prioritise consistency through ACID. NOSQL data stores accept weaker consistency and guarantee availability and partition tolerance, often adopting eventual consistency (p. 889).

### The four categories compared

| Category | Data model | Example systems | Query style | Typical use (from the chapter) |
|---|---|---|---|---|
| Document-based | Collections of self-describing JSON/BSON documents with `_id` | MongoDB, CouchDB | CRUD (`insert`, `find`, `update`, `remove`) with Boolean conditions; indexes on fields | Objects stored whole, e.g. a project with embedded workers (pp. 890–893) |
| Key-value | Unique key mapped to a value (bytes, tuple, JSON) | DynamoDB, Voldemort, Oracle NoSQL, Redis | `put`, `get`, `delete` by key; often no query language | Fast lookup by key at scale; Voldemort at LinkedIn (pp. 896–897) |
| Column-based / wide column | Sparse sorted map; key = table, row key, column family:qualifier, timestamp | BigTable, Hbase, Cassandra | Low-level `create`, `put`, `get`, `scan` | Huge data stores such as Gmail; versioned values (pp. 900–903) |
| Graph-based | Nodes and directed relationships, both with properties; node labels | Neo4j, GraphBase | Declarative Cypher with pattern matching over paths | Highly connected data traversed through relationships (pp. 903–908) |

### MongoDB data model and CRUD

Capped collections (pp. 890–891; the book's second command has a stray extra closing parenthesis, dropped here) and the Figure 24.1 design options (p. 892):

```javascript
db.createCollection("project", { capped : true, size : 1310720, max : 500 } )
db.createCollection("worker",  { capped : true, size : 5242880, max : 2000 } )

// (a) denormalized: project document with an array of embedded workers
{ _id: "P1", Pname: "ProductX", Plocation: "Bellaire",
  Workers: [ { Ename: "John Smith",    Hours: 32.5 },
             { Ename: "Joyce English", Hours: 20.0 } ] }

// (b) project document with an embedded array of worker ids
{ _id: "P1", Pname: "ProductX", Plocation: "Bellaire", WorkerIds: [ "W1", "W2" ] }
{ _id: "W1", Ename: "John Smith",    Hours: 32.5 }
{ _id: "W2", Ename: "Joyce English", Hours: 20.0 }

// (c) normalized project and worker documents (not fully normalized for M:N)
{ _id: "P1", Pname: "ProductX", Plocation: "Bellaire" }
{ _id: "W1", Ename: "John Smith",    ProjectId: "P1", Hours: 32.5 }
{ _id: "W2", Ename: "Joyce English", ProjectId: "P1", Hours: 20.0 }
```

Inserting the documents of (c), Figure 24.1(d), and the general CRUD formats (p. 893); `update` takes a selection condition plus a `$set` clause:

```javascript
db.project.insert( { _id: "P1", Pname: "ProductX", Plocation: "Bellaire" } )
db.worker.insert( [ { _id: "W1", Ename: "John Smith",    ProjectId: "P1", Hours: 32.5 },
                    { _id: "W2", Ename: "Joyce English", ProjectId: "P1", Hours: 20.0 } ] )

db.<collection_name>.insert(<document(s)>)
db.<collection_name>.remove(<condition>)
db.<collection_name>.find(<condition>)
```

### Voldemort's consistent hashing (pp. 897–899)

- h(k) is an integer in 0 to Hmax = 2^n − 1; the range is laid out evenly on a ring. Nodes are placed on the ring pseudorandomly, usually at several positions each (p. 897).
- An item (k, v) is stored on the first node clockwise from h(k). In Figure 24.2(a), A and B have two positions each and C, with more capacity, has three (p. 898).
- Horizontal scaling: a new node D takes one or more positions; only a limited share of items moves, and it may come from several nodes (in Figure 24.2(b), range 4 moves from B and C) (p. 899).
- Replication: replicas go on the successive nodes clockwise. Sharding is built in. When a node fails, its load goes to the nodes that follow it on the ring. Larger nodes get more positions and more items (p. 899).

### Hbase data model and storage (pp. 900–903)

Figure 24.3 examples (p. 902):

```text
(a) create 'EMPLOYEE', 'Name', 'Address', 'Details'

(b) put 'EMPLOYEE', 'row1', 'Name:Fname', 'John'
    put 'EMPLOYEE', 'row1', 'Name:Lname', 'Smith'
    put 'EMPLOYEE', 'row1', 'Name:Nickname', 'Johnny'
    put 'EMPLOYEE', 'row1', 'Details:Job', 'Engineer'
    put 'EMPLOYEE', 'row1', 'Details:Review', 'Good'
    put 'EMPLOYEE', 'row2', 'Name:Fname', 'Alicia'
    put 'EMPLOYEE', 'row2', 'Name:Lname', 'Zelaya'
    put 'EMPLOYEE', 'row2', 'Name:MName', 'Jennifer'
    put 'EMPLOYEE', 'row2', 'Details:Job', 'DBA'
    put 'EMPLOYEE', 'row2', 'Details:Supervisor', 'James Borg'
    put 'EMPLOYEE', 'row3', 'Name:Fname', 'James'
    put 'EMPLOYEE', 'row3', 'Name:Minit', 'E'
    put 'EMPLOYEE', 'row3', 'Name:Lname', 'Borg'
    put 'EMPLOYEE', 'row3', 'Name:Suffix', 'Jr.'
    put 'EMPLOYEE', 'row3', 'Details:Job', 'CEO'
    put 'EMPLOYEE', 'row3', 'Details:Salary', '1,000,000'

(c) create <tablename>, <column family>, <column family>, ...
    put <tablename>, <rowid>, <column family>:<column qualifier>, <value>
    scan <tablename>            -- all data in a table
    get <tablename>, <rowid>    -- one item (row)
```

- Each row uses different qualifiers within the same families: the data is self-describing. The Address family is declared but unused in the sample rows (p. 902).
- Storage: table, then regions (row-key ranges), then stores (one per column family), all on region servers under a master server, on top of HDFS and Zookeeper (p. 903).

### Neo4j data model and Cypher (pp. 904–908)

Figure 24.4(a) and (b), creating nodes and relationships (p. 906). Syntax as printed in the book, with `...` marking omitted data; Hours values appear both quoted and unquoted in the original:

```cypher
CREATE (e1: EMPLOYEE, {Empid: '1', Lname: 'Smith', Fname: 'John', Minit: 'B'})
CREATE (e2: EMPLOYEE, {Empid: '2', Lname: 'Wong', Fname: 'Franklin'})
CREATE (e3: EMPLOYEE, {Empid: '3', Lname: 'Zelaya', Fname: 'Alicia'})
CREATE (e4: EMPLOYEE, {Empid: '4', Lname: 'Wallace', Fname: 'Jennifer', Minit: 'S'})
CREATE (d1: DEPARTMENT, {Dno: '5', Dname: 'Research'})
CREATE (d2: DEPARTMENT, {Dno: '4', Dname: 'Administration'})
CREATE (p1: PROJECT, {Pno: '1', Pname: 'ProductX'})
CREATE (p2: PROJECT, {Pno: '2', Pname: 'ProductY'})
CREATE (p3: PROJECT, {Pno: '10', Pname: 'Computerization'})
CREATE (p4: PROJECT, {Pno: '20', Pname: 'Reorganization'})
CREATE (loc1: LOCATION, {Lname: 'Houston'})
CREATE (loc2: LOCATION, {Lname: 'Stafford'})
CREATE (loc3: LOCATION, {Lname: 'Bellaire'})
CREATE (loc4: LOCATION, {Lname: 'Sugarland'})
CREATE (e1) -[ : WorksFor ]-> (d1)
CREATE (e3) -[ : WorksFor ]-> (d2)
CREATE (d1) -[ : Manager ]-> (e2)
CREATE (d2) -[ : Manager ]-> (e4)
CREATE (d1) -[ : LocatedIn ]-> (loc1)
CREATE (d1) -[ : LocatedIn ]-> (loc3)
CREATE (d1) -[ : LocatedIn ]-> (loc4)
CREATE (d2) -[ : LocatedIn ]-> (loc2)
CREATE (e1) -[ : WorksOn, {Hours: '32.5'} ]-> (p1)
CREATE (e1) -[ : WorksOn, {Hours: '7.5'} ]-> (p2)
CREATE (e2) -[ : WorksOn, {Hours: '10.0'} ]-> (p1)
CREATE (e2) -[ : WorksOn, {Hours: 10.0} ]-> (p2)
CREATE (e2) -[ : WorksOn, {Hours: '10.0'} ]-> (p3)
CREATE (e2) -[ : WorksOn, {Hours: 10.0} ]-> (p4)
...
```

Figure 24.4(d), example queries (p. 907), with the book's explanations (pp. 907–908):

```cypher
// 1. locations of department 5 (MATCH + RETURN, variables d and loc)
MATCH (d : DEPARTMENT {Dno: '5'}) -[ : LocatedIn ]-> (loc)
RETURN d.Dname, loc.Lname
// 2. projects and hours for the employee with Empid = 2
MATCH (e: EMPLOYEE {Empid: '2'}) -[ w: WorksOn ]-> (p)
RETURN e.Ename, w.Hours, p.Pname
// 3. employees and hours on the project with Pno = 2
MATCH (e) -[ w: WorksOn ]-> (p: PROJECT {Pno: 2})
RETURN p.Pname, e.Ename, w.Hours
// 4. all employees and their projects, sorted by Ename
MATCH (e) -[ w: WorksOn ]-> (p)
RETURN e.Ename, w.Hours, p.Pname
ORDER BY e.Ename
// 5. as 4, but only the first 10 answers
MATCH (e) -[ w: WorksOn ]-> (p)
RETURN e.Ename, w.Hours, p.Pname
ORDER BY e.Ename
LIMIT 10
// 6. employees on more than two projects, with their project counts (WITH + aggregation + WHERE)
MATCH (e) -[ w: WorksOn ]-> (p)
WITH e, COUNT(p) AS numOfprojs
WHERE numOfprojs > 2
RETURN e.Ename, numOfprojs
ORDER BY numOfprojs
// 7. as 5, but returns nodes and relationships, so it can be shown as a graph
MATCH (e) -[ w: WorksOn ]-> (p)
RETURN e, w, p
ORDER BY e.Ename
LIMIT 10
// 8. add a Job property to an employee node
MATCH (e: EMPLOYEE {Empid: '2'})
SET e.Job = 'Engineer'
```

## Illustrations

Consistent hashing ring (after Figure 24.2, pp. 898–899). Items whose h(k) lands on an arc are stored at the next node clockwise; C has three positions because it has more capacity. In (b), node D takes over arcs that used to belong to B and C (range 4).

```text
 (a) nodes A, B, C                         (b) node D added
          0 / Hmax                                  0 / Hmax
             A                                         A
        .--------.                                .--------.
      C            B      clockwise ->          C            D   <- range 4 (from B)
     |              |                          |              B
     A              C                          A              C
      B            .                            B            D   <- range 4 (from C)
        '----C---'                                '----C---'
```

A project document with embedded vs referenced worker subdocuments (Figure 24.1(a) and (b), p. 892). Inside the boxes, 32.5 and 20.0 abbreviate the `Hours` fields, which in (b) sit in the worker documents:

```text
 EMBEDDED (denormalized)               REFERENCED (array of ids)
 "project" collection only             "project" collection
 +-------------------------------+     +-------------------------------+
 | _id: "P1", Pname: "ProductX", |     | _id: "P1", Pname: "ProductX", |
 | Plocation: "Bellaire",        |     | Plocation: "Bellaire",        |
 | Workers: [                    |     | WorkerIds: [ "W1", "W2" ] ----+--+
 |  {Ename:"John Smith",    32.5}|     +-------------------------------+  |
 |  {Ename:"Joyce English", 20.0}|     "worker" collection                v
 | ]                             |     +-------------------------------+
 +-------------------------------+     | _id:"W1", Ename:"John Smith"  |
                                       | _id:"W2",Ename:"Joyce English" |
                                       +-------------------------------+
```

A small property graph from the Neo4j COMPANY example (Figure 24.4(b), p. 906):

```text
 (e1:EMPLOYEE {Empid:'1'}) --[:WorksOn {Hours:'32.5'}]--> (p1:PROJECT {Pno:'1'})
         |                                                    ^
    [:WorksFor]                                               |
         v                                                    |  [:WorksOn {Hours:'10.0'}]
 (d1:DEPARTMENT {Dno:'5'}) --[:Manager]-----------------> (e2:EMPLOYEE {Empid:'2'})
         |
    [:LocatedIn]
         v
 (loc1:LOCATION {Lname:'Houston'})
```

Relationships are directed (arrow heads) but can be traversed in either direction (p. 905).

## Common pitfalls

- Reading NOSQL as "no SQL". The book says "Not Only SQL": these systems augment relational systems rather than replace them (p. 883).
- Treating CAP consistency as ACID consistency. CAP is about replicated copies agreeing; ACID consistency is about not violating schema integrity constraints (p. 889).
- Assuming "no schema" means no design. The structure still depends on how data is accessed, the normalisation trade-offs still apply, and with no schema to enforce them the rules must be followed on every insert (pp. 891, 893).
- Taking Figure 24.1(c) as the normalized M:N design. A many-to-many employee-project relationship needs three collections: project, employee and works_on (p. 891).
- Confusing sharding and replication. Sharding is horizontal partitioning for load balancing and scalability; replication is copying for availability. They are used together (pp. 886, 895).

## Self-check

1. Name the two groups of NOSQL characteristics and give two examples from each.
2. State the CAP theorem. Which two properties do NOSQL systems usually guarantee, and which consistency model do they often adopt?
3. How does master-slave replication differ from master-master replication, and what extra mechanism does master-master need?
4. Which two properties must a MongoDB shard key have, and when is range partitioning better than hash partitioning?
5. In consistent hashing, where is an item (k, v) stored, and what happens when a new node is added?
6. What makes up the key of an Hbase cell, and which parts of the schema are fixed at table creation?
7. Give two differences between the Neo4j graph model and the ER/EER model.

<details><summary>Answers</summary>

1. Distributed-system characteristics: scalability, availability/replication/eventual consistency, replication models, sharding, high-performance key access. Data-model characteristics: no schema required, less powerful query languages, versioning (pp. 885–887).
2. Consistency, availability and partition tolerance cannot all be guaranteed at once in a replicated distributed system. NOSQL systems usually guarantee availability and partition tolerance and often use eventual consistency (p. 889).
3. Master-slave sends all writes to the master and propagates them to slaves. Master-master allows writes at any replica, so copies can be temporarily inconsistent and a reconciliation method for conflicting writes is needed (p. 886).
4. It must exist in every document and must be indexed. Range partitioning is better when range queries are common, since one node usually holds the whole range; hash partitioning suits single-document lookups (p. 895).
5. At the first node clockwise on the ring from h(k). A new node takes one or more ring positions, and only a limited share of items moves to it, possibly from several existing nodes (pp. 898–899).
6. (table, rowid, columnfamily, columnqualifier, timestamp). The column families are fixed at creation; qualifiers are added dynamically as rows are inserted (pp. 901–902).
7. Neo4j relationships are directed, while ER relationships are not; a Neo4j node may have no label, while every ER entity must belong to an entity type; and the Neo4j model underlies an actual distributed database, while ER/EER is mainly for design (p. 904).

</details>
