# Chapter 17 — Indexing Structures for Files and Physical Database Design

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 7: File Structures, Hashing, Indexing, and Physical Database Design · pp. 601–654
> **IV1351 relevance:** Core for Lecture 7 (Indexing; the lecture's reading list is Ch. 16.8 and Ch. 17) and Quiz 5 (primary/clustering/secondary indexes, index size, B+-trees, index choice).

## At a glance

- An index is an auxiliary access structure: an extra file on disk giving a secondary access path to records without changing where the records of the primary data file are placed (p. 601).
- Single-level ordered indexes come in three kinds: primary (ordering key field), clustering (ordering nonkey field) and secondary (any nonordering field). A file has at most one primary or one clustering index, never both, but can have many secondary indexes (pp. 602–603).
- A single-level index is an ordered file searched by binary search (log2 bi). A multilevel index treats each level as an ordered file and indexes it again, so each step cuts the search space by the fan-out fo instead of by 2 (p. 613).
- B-trees and B+-trees are dynamic multilevel indexes that leave room in each node and split/merge nodes as the file grows and shrinks. B+-trees keep data pointers only in the leaves, so internal nodes have a higher fan-out. Most DBMSs build all indexes as B+-trees (pp. 617, 625).
- Other structures cover other needs: composite (multi-attribute) indexes, partitioned hashing and grid files for multiple keys, hash indexes for equality, bitmap indexes for low-cardinality columns, and function-based indexes for expressions (Sections 17.4–17.5).
- Physical database design chooses file organizations and indexes from the job mix: queries, their frequencies, time constraints, update rates and uniqueness constraints (Section 17.7).

## Section by section

### 17.1 Types of Single-Level Ordered Indexes

- An index works like the index at the back of a textbook. It is defined on an indexing field (indexing attribute), and its values are kept ordered so a binary search is possible (p. 602).
- A primary index is on the ordering key field of an ordered file. A clustering index is on an ordering field that is not a key; the data file is then a clustered file. A secondary index is on any nonordering field (pp. 602–603).
- Index entries have the form <K(i), X>, where X can be a block address, a record address (block address plus record id/offset), or a logical address that is mapped to a physical one (p. 603).

#### 17.1.1 Primary Indexes

- A primary index is an ordered file of fixed-length entries <K(i), P(i)>. K(i) has the type of the primary (ordering) key and is the key of the first record in block i. P(i) points to that block (p. 603).
- There is one entry per data block. The first record of each block is the anchor record, or block anchor (p. 603). A footnote notes that the last record in each block can serve as the anchor instead.
- A dense index has an entry for every search key value (every record). A sparse (nondense) index has entries for only some values. A primary index is nondense (pp. 603–605). Some texts call it a clustered (primary) index.
- The index is much smaller than the data file: there are fewer entries than records, and each entry is short. A lookup costs ⌈log2 bi⌉ + 1 block accesses (p. 605).
- The record with key K lies in block P(i), where K(i) ≤ K < K(i + 1) (p. 605). This only works because the file is ordered on a key field.
- Main drawback: insertion and deletion. Moving records changes block anchors, so index entries must change too. Mitigations are an unordered overflow file, a linked list of overflow records per block, and deletion markers (p. 606).

#### 17.1.2 Clustering Indexes

- The clustering field is a nonkey ordering field. A clustering index has one entry per distinct value of that field, pointing to the first block containing that value (p. 606, Figure 17.2).
- A clustering index is nondense (sparse) (p. 606).
- To ease insertion, a whole block (or cluster of contiguous blocks) can be reserved for each clustering value, with the blocks of one value linked by block pointers (p. 606, Figure 17.3).
- Example 2 (p. 606): 300,000 records ordered by Zipcode with 1,000 distinct zip codes. Entries are 5 B + 6 B = 11 B, bfri = ⌊4096/11⌋ = 372, bi = ⌈1000/372⌉ = 3 blocks, binary search ⌈log2 3⌉ = 2 accesses. The index takes 11 KB and would normally be kept in memory.
- An index resembles the directory in dynamic or extendible hashing. The difference is that the index is searched on the field values themselves, while the hash directory is searched on the hash value (p. 607).

#### 17.1.3 Secondary Indexes

- A secondary index gives an extra access path to a file that already has a primary access method. The file may be ordered, unordered or hashed. Entries are <K(i), P(i)>, where P(i) is a block pointer or a record pointer (p. 609).
- On a key field (a secondary key, for example a UNIQUE attribute) there is one entry per record, so the index is dense. Block anchors cannot be used because the file is not ordered on this field (p. 609).
- A secondary index takes more space and longer search time than a primary index. The gain is still larger, because without it the only option is a linear search (b/2 block accesses on average) (p. 609).
- On a nonkey nonordering field there are three options (p. 611):
  - Option 1: duplicate index entries, one per record (dense).
  - Option 2: variable-length entries with a repeating pointer field <P(i,1), …, P(i,k)>.
  - Option 3, the most common: fixed-length entries, one per distinct value, each pointing to a block (or a cluster/linked list of blocks) of record pointers. This is one extra level of indirection, and the index is nondense (Figure 17.5).
- With option 3, a range query V1 ≤ K ≤ V2 can take the union of the block-pointer pools for V1..V2. Conditions over several nonkey attributes can be answered by combining record pointers from several secondary indexes (p. 611).
- A secondary index gives a logical ordering of the records by the indexing field (p. 611).

#### 17.1.4 Summary

- Table 17.1 classifies the index types by whether the field is a key and whether it orders the file. Table 17.2 compares the number of first-level entries, density and block anchoring (pp. 612–613). Both are reproduced under Highlights.

### 17.2 Multilevel Indexes

- Binary search over an index of bi blocks costs about log2 bi accesses. A multilevel index divides the search space by the index blocking factor bfri at each step. This bfri is called the fan-out, fo (p. 613).
- A search costs about logfo bi accesses. With 4096 B blocks, a 4-byte block pointer and a 9-byte key such as SSN, fo = ⌊4096/13⌋ = 315 (p. 613).
- The first (base) level is an ordered file with distinct K(i). Its own primary index, with one entry per first-level block, is the second level, and so on. Each level has ⌈r_previous/fo⌉ entries. The top level is the one that fits in a single block (p. 614).
- A search reads one block per level, so t accesses for t levels. A footnote points out that this numbering is the reverse of tree levels, where the root is level 0 (p. 614).
- The scheme works over primary, clustering or secondary indexes, as long as the first level has distinct K(i) and fixed-length entries (p. 614).
- Example 4 (p. 614) turns the dense secondary index of Example 3 into 3 levels: 4 block accesses instead of 12.
- With a nondense multilevel primary index you must read the data block to know whether the record exists. With a dense index the first level already tells you (pp. 614–616).
- An indexed sequential file is an ordered file with a multilevel primary index. IBM's ISAM uses a two-level index tied to the disk layout: a cylinder index points to track indexes, and each track is searched sequentially. Inserts go to an overflow area that is merged periodically, and the index is rebuilt on reorganization (p. 616, Figure 17.6).
- Algorithm 17.1 searches a nondense multilevel primary index (p. 616). Static multilevel indexes still have the insertion/deletion problem, which leads to dynamic multilevel indexes (B-trees, B+-trees) that leave free space in every block (p. 616).

### 17.3 Dynamic Multilevel Indexes Using B-Trees and B+-Trees

- Tree terminology (p. 617): a tree consists of nodes. The root has no parent. A leaf has no children, and every nonleaf node is an internal node. The root is at level 0 and each child is one level below its parent. A subtree is a node plus all its descendants. A tree whose leaves are at different levels is unbalanced (Figure 17.7).
- B-tree nodes are kept 50–100% full, and data pointers appear in both internal and leaf nodes. B+-trees keep data pointers only in leaves, which can give fewer levels and higher capacity (p. 617).

#### 17.3.1 Search Trees and B-Trees

- A search tree of order p has at most p − 1 search values and p pointers per node, <P1, K1, P2, …, Kq−1, Pq> with q ≤ p (p. 618). It has two constraints: K1 < K2 < … < Kq−1, and for every X in the subtree under Pi, Ki−1 < X < Ki (X < K1 for i = 1, Kq−1 < X for i = q).
- Plain search-tree insertion does not guarantee balance (all leaves at the same level). Balancing aims to minimise depth and make search time uniform. A second aim is to avoid nearly empty nodes after deletions (p. 619).
- B-tree of order p (p. 620):
  - Each node is <P1, <K1, Pr1>, P2, <K2, Pr2>, …, <Kq−1, Prq−1>, Pq>, with tree pointers Pi and data pointers Pri.
  - Keys are ordered within a node, with the same subtree rule as a search tree.
  - A node has at most p tree pointers and at least ⌈p/2⌉, except the root and the leaves. The root has at least 2 unless it is the only node.
  - A node with q tree pointers has q − 1 keys and q − 1 data pointers.
  - All leaves are at the same level, and their tree pointers are NULL.
- A B-tree on a nonkey field needs the option-3 style indirection, where Pri points to a block of record pointers (p. 620).
- Insertion: when a full node gets one more entry, it splits. The middle value moves up to the parent, and splits can propagate up to the root, which adds a level. Deletion that leaves a node less than half full combines it with neighbours, which can remove a level (pp. 620–621).
- After many random insertions and deletions, B-tree (and B+-tree) nodes are about 69% full, so splits and merges become rare (p. 621).
- Example 5 (pp. 621–622) computes the average capacity of a B-tree with p = 23 at 69% occupancy (see Highlights).
- B-trees are sometimes used as the primary file organization, with whole records in the nodes. This only suits small files with small records (p. 622).

#### 17.3.2 B+-Trees

- Data pointers live only in the leaves. The leaves hold an entry for every search value and are linked (Pnext, optionally also Pprevious) to give ordered access. Internal nodes repeat some key values to guide the search (pp. 622–624).
- Internal node of order p: <P1, K1, …, Pq−1, Kq−1, Pq>, q ≤ p. For every X in the subtree under Pi, Ki−1 < X ≤ Ki. Every internal node except the root has at least ⌈p/2⌉ pointers, and an internal root has at least 2 (p. 623).
- Leaf node: <<K1, Pr1>, …, <Kq−1, Prq−1>, Pnext>, with at least ⌈p/2⌉ values. All leaves are at the same level (p. 623).
- Internal nodes have no data pointers, so they hold more entries than B-tree nodes of the same size. That gives a larger order p and fewer levels. p is the internal order, and p_leaf is the maximum number of data pointers in a leaf (p. 624).
- Space for node bookkeeping (node type, entry count q, parent/sibling pointers) should be subtracted from B before computing p and p_leaf (pp. 624–625).
- Example 6 (order) and Example 7 (capacity, 255,507 record pointers against 65,535 entries for the B-tree) are on pp. 624–625. The higher capacity is why B+-trees are preferred, and Oracle, for example, creates all indexes as B+-trees (p. 625).
- Algorithm 17.2 (search) and Algorithm 17.3 (insert with a stack of parent nodes) are on pp. 625–627.
- Leaf split: keep the first j = ⌈(p_leaf + 1)/2⌉ entries, move the rest to a new leaf, and copy Kj up to the parent. Internal split: keep the entries up to Pj with j = ⌊(p + 1)/2⌋, and move Kj up without keeping a copy (p. 629).
- Every value in an internal node is also the rightmost value in the leaf level of the subtree to its left. Every key exists at the leaf level (p. 627). Figure 17.12 shows insertion of 8, 5, 1, 7, 3, 12, 9, 6 with p = 3 and p_leaf = 2.
- Deletion always removes the entry from the leaf. If the value also appears in an internal node, the value to its left in the leaf replaces it there. Underflow is handled first by redistributing with the left sibling, then with the right sibling, and failing that by merging (three nodes into two). Underflow can propagate upward and reduce the number of levels (p. 629, Figure 17.13).
- Variations (pp. 629–630):
  - A B*-tree requires every node to be at least two-thirds full.
  - A user-chosen fill factor between 0.5 and 1.0 can be set, possibly one for leaves and another for internal nodes.
  - Some designs let a node become empty before merging. Simulations show this wastes little space.

### 17.4 Indexes on Multiple Keys

- Running example: EMPLOYEE(Dno, Age, …) and the query Dno = 4 AND Age = 59, where both attributes are nonkey (p. 631).
- Strategies with single-attribute indexes: use the Dno index and then filter on Age, use the Age index and then filter on Dno, or intersect the pointer sets from both indexes. All three are inefficient if each condition alone matches many records but the combination matches few (p. 631).
- Some queries can be answered from an index alone, for example MIN/MAX(Age) from the Age index. MAX(Age) within Dno = 4 cannot be answered from the single-attribute indexes alone (p. 631).
- A search key made of several attributes is a composite key (p. 631).

#### 17.4.1 Ordered Index on Multiple Attributes

- An index on <A1, …, An> has n-tuples as keys, ordered lexicographically. For example, <3, n> comes before <4, m>, and the Dno = 4 keys run <4, 18>, <4, 19>, … (pp. 631–632).

#### 17.4.2 Partitioned Hashing

- Partitioned hashing extends static external hashing to multiple keys. Each of the n components hashes to its own sub-address, and the bucket address is their concatenation (p. 632).
- Example: Dno hashes to 3 bits ('100') and Age to 5 bits ('10101'), giving bucket 100 10101. Searching Age = 59 alone visits the 8 buckets *** 10101 (p. 632).
- It extends easily to more attributes, and high-order bits can be given to frequently used attributes. It needs no separate per-attribute structure. It cannot do range queries and does not keep records in key order (p. 632).

#### 17.4.3 Grid Files

- A grid file has one linear scale per search attribute, chosen to spread the records evenly. Each cell of the grid array points to a bucket (pp. 632–633, Figure 17.14, a 6 × 6 = 36-cell grid on Dno and Age).
- Dno = 4, Age = 59 maps to cell (1, 5). Range queries map to a set of cells, which is the main strength of grid files (p. 633).
- A grid file generalises to n dimensions. Costs are the space of the grid array and the reorganization needed for dynamic files (p. 633).

### 17.5 Other Types of Indexes

#### 17.5.1 Hash Indexes

- A hash index is a secondary structure that hashes on a key other than the one used to organize the data file. Entries <K, Pr> or <K, P> are stored in a dynamically expandable hash file (p. 633).
- Figure 17.15 example: a hash index on Emp_id with hash = (sum of digits) mod 10, over a file ordered by name. Emp_id 51024 goes to bucket 2, and that bucket's entry <51024, Pr> leads to the record (p. 634).

#### 17.5.2 Bitmap Indexes

- A bitmap index suits large relations and columns with few distinct values. Rows are numbered 0..n−1 by a row id that maps to block plus offset (pp. 634–635).
- There is one bit vector per distinct value V of column C. Bit i is 1 if row i has C = V, so m distinct values give m bitmaps (p. 635).
- Uses (pp. 635–636):
  - Equality: read the bitmap for the value.
  - AND of conditions: intersect the bitmaps.
  - OR of conditions: take their union.
  - COUNT: count the 1 bits.
  - Negation: take the complement.
- Example (p. 636): Sex = F AND Zipcode = 30022 gives 01011001 AND 01010010, which is rows 1 and 3. NOT Zipcode = 94040 complements 10000001, which is rows 1–6.
- Selectivity: if one column has 5 values and another 10, the combined condition has selectivity 1/50 (about 2%). For Sex = M, about 50% of rows qualify, and a full scan is better than the bitmap (p. 636).
- Space: 1 million rows give 125 KB per bitmap. 200 zip-code bitmaps add 25 bytes per row, which is 25% of the 100-byte-per-row data file (p. 636).
- Deletion uses an existence bitmap to avoid renumbering rows. Inserts must update every bitmap of every bitmap-indexed column. Large vectors are processed 32 or 64 bits per CPU instruction (p. 636).
- Bitmaps in B+-tree leaves: for a frequent value of a nonkey field, store a bitmap (n/8 bytes) instead of a list of record pointers. With 4-byte pointers and a value in 10% of rows, the pointers take 0.4n bytes against 0.125n for the bitmap. The break-even frequency is 1/32 (pp. 636–637).

#### 17.5.3 Function-Based Indexing

- A function-based index (Oracle and others) uses the result of a function or expression over one or more fields as the index key (p. 637).
- Example 1: `CREATE INDEX upper_ix ON Employee (UPPER(Lname));` lets `WHERE UPPER(Lname) = 'SMITH'` use the index. A B+-tree on the plain column cannot be used once a function is applied to it (p. 637).
- Example 2: an index on Salary + (Salary*Commission_pct) is used even when the query writes the terms in the reverse order (pp. 637–638).
- Example 3: a unique index over CASE expressions enforces conditional uniqueness, so a customer can use promotion 2 only once. Oracle does not store index entries whose keys are all NULL (p. 638).

### 17.6 Some General Issues Concerning Indexing

#### 17.6.1 Logical versus Physical Indexes

- A physical index stores physical addresses (block plus offset). These must be updated whenever a record moves, for example when a bucket splits under linear or extendible hashing (p. 638).
- A logical index stores <K, Kp>, where Kp is the value of the primary organization field. The lookup then goes through the primary organization. This adds a level of indirection at the cost of an extra search (pp. 638–639).

#### 17.6.2 Index Creation

- The common, non-standard command is `CREATE [UNIQUE] INDEX name ON table (col [ASC|DESC], …) [CLUSTER];`. CLUSTER on a key gives a primary-index variant, and CLUSTER on a nonkey gives a clustering-index variant. The default order is ASC (p. 639).
- Indexes can be created and dropped dynamically, hence the name access structure. Secondary indexes are usually chosen because they avoid physically reordering the file (p. 639).
- Bulk loading builds a B+-tree for a large file: create the leaf entries from all records, sort them, fill nodes to the fill factor, and build the upper levels at the same time. Primary and clustering indexes are harder to create dynamically because the file must be sorted (p. 639).
- Indexing strings: variable-length and long keys give an uneven, lower fan-out. Prefix compression stores only enough of the key in internal nodes to separate the subtrees, for example "Nac" and "Nay" around "Navathe" (p. 640).

#### 17.6.3 Tuning Indexes

- Revisit the initial choice of indexes when queries run too long for lack of an index, when indexes are never used, or when indexes are on attributes that change often. Execution plans are used to diagnose these cases (p. 640).
- Tuning options are dropping, creating, switching between clustered and nonclustered, and rebuilding to reclaim space after many deletions or overflows. Rebuilding a clustered index reorganizes the whole table. Updates are usually suspended during a drop or create (p. 640).
- Products differ. Sybase offers sparse clustering indexes as B+-trees. INGRES offers sparse clustering indexes as ISAM and dense ones as B+-trees. Some Oracle and DB2 versions support only dense clustering indexes (pp. 640–641).

#### 17.6.4 Additional Issues Related to Storage of Relations and Indexes

- An index can enforce a key constraint: the duplicate check happens during the index search on insert (p. 641).
- For duplicates on a nonkey field, some systems append a row id so that <key, Row_id> becomes a unique key. Deleting K then removes all its occurrences. Some products mark deletions and reclaim the space by garbage collection (p. 641).
- A fully inverted file has a secondary index on every field. The data file is then a heap, and Adabas is an example. IBM's VSAM is similar to a B+-tree (p. 641).
- Indexing hints are special comments starting with +, for example `SELECT /*+ INDEX (EMPLOYEE emp_dno_index) */ …`. The optimizer may ignore them if they are invalid (pp. 641–642).
- Column-based storage stores each column separately. This suits read-only warehouse queries. Benefits are vertical partitioning, column-wise and join indexes, and materialized views, together with compression techniques (null suppression, dictionary encoding, run-length encoding). Examples are MonetDB/X100, C-Store and Vertica, and wide-column stores such as Cassandra and HBase (p. 642).

### 17.7 Physical Database Design in Relational Databases

#### 17.7.1 Factors That Influence Physical Database Design

- Good physical design requires knowing the job mix: the queries, transactions and applications expected to run on the database (p. 643).
- A. Queries and transactions. For each retrieval, record the files accessed, the selection attributes and whether each condition is equality, inequality or range, the join attributes, and the retrieved attributes. Selection and join attributes are candidates for access structures. For each update, record the files, the operation type, the selection attributes and the changed attributes. Changed attributes are candidates for avoiding an index (pp. 643–644).
- B. Frequency of invocation. The 80–20 rule says roughly 80% of the processing comes from 20% of the queries, so it is enough to analyse that top 20% (p. 644).
- C. Time constraints. The selection attributes of time-critical queries are higher-priority candidates for primary access structures (p. 644).
- D. Update frequency. Keep access paths on frequently updated files to a minimum. For example, 10 indexes means 10 index updates on every insert (p. 644).
- E. Uniqueness constraints. Index every candidate key so the uniqueness check only needs the index (p. 644).

#### 17.7.2 Physical Database Design Decisions

- Each base relation is usually one file. At most one index per file can be primary or clustering, and any number of secondary indexes can be added (p. 645).
- Indexes speed up selections and joins but add overhead to inserts, deletes and updates. The gain must justify that overhead (p. 645).
- The five decisions (pp. 645–646):
  1. Whether to index an attribute. Index it if it is a key or appears in a selection (equality/range) or join condition. Several indexes can let some operations scan only the indexes.
  2. Which attributes to index. Use a composite index when attributes appear together, for example (Garment_style_#, Color). The attribute order must match the queries.
  3. Whether to cluster. There can be only one clustered index per table. Range queries benefit most from clustering. If a query is answered by an index search only, that index should not be the clustered one. A composite clustering index can help reports, for example (Zip_code, Store_id, Product_id).
  4. Hash index or tree index. B+-trees support equality and range. Hash indexes support equality, especially in joins, but not ranges.
  5. Whether to use dynamic hashing. It suits very volatile files but is offered by few commercial RDBMSs.

### 17.8 Summary

- The chapter covered three single-level ordered indexes, multilevel indexes (ISAM), and B-/B+-trees, which stabilise at about 69% occupancy, with B+-trees holding more entries per internal node (p. 646).
- It also covered multiple-key access (partitioned hashing, grid files), hash, bitmap and function-based indexes, logical indexes, index creation, bulk loading, string indexing, tuning, constraints, inverted files, hints, column stores, and physical design factors and decisions (pp. 646–647).

## Key terms

| Term | Meaning |
|---|---|
| Indexing field (attribute) | The field an index is built on. The index stores its values in order with pointers to blocks or records (p. 602). |
| Primary index | Ordered file of <K(i), P(i)> on the ordering key field of an ordered file, with one entry per data block (p. 603). |
| Block anchor / anchor record | The first record of a data block. Its key is the K(i) stored in the primary index (p. 603). |
| Dense vs nondense (sparse) index | A dense index has an entry for every search key value (every record). A sparse index has entries for only some values, e.g. one per block (p. 603). |
| Clustered file | A file physically ordered on a nonkey field, the clustering field (p. 606). |
| Clustering index | Index on the nonkey ordering field, with one entry per distinct value pointing to the first block holding it. Sparse (p. 606). |
| Secondary index | Index on a nonordering field. Dense if the field is a key. Many can exist per file (p. 609). |
| Secondary key | A nonordering key field with a unique value in every record, e.g. a UNIQUE attribute (p. 609). |
| Record pointer | Data pointer made of a block address plus a record offset/id within the block (pp. 603, 620). |
| Indirection (option 3) | The index entry points to a block of record pointers instead of to the data, so entries stay fixed-length with one per value (p. 611). |
| Single-level vs multilevel index | Single-level: one ordered index file searched by binary search. Multilevel: indexes on the index until the top level fits in one block (p. 613). |
| Fan-out (fo) | The index blocking factor bfri. Each multilevel step divides the search space by fo (p. 613). |
| First / second / top level | First (base) level: the original index. Second level: primary index on the first level. Top level t: the level that fits in one block (p. 614). |
| ISAM | IBM indexed sequential access method. An ordered file with a two-level (cylinder/track) primary index plus overflow (p. 616). |
| Search tree (order p) | Tree whose nodes hold at most p − 1 ordered keys and p subtree pointers, with values bounded by the neighbouring keys (p. 618). |
| Balanced tree | All leaves at the same level (p. 619). |
| B-tree | Balanced search tree with data pointers in every node. Nodes hold ⌈p/2⌉..p tree pointers, except the root and leaves (p. 620). |
| B+-tree | B-tree variant with data pointers only in linked leaves. Internal nodes hold only keys and tree pointers (p. 622). |
| Order p and p_leaf | p: maximum tree pointers in an internal node. p_leaf: maximum data pointers in a leaf node (p. 624). |
| Leaf node | Node without children. In a B+-tree it holds <K, Pr> for every key plus Pnext (pp. 617, 623). |
| Internal node | Nonleaf node. In a B+-tree it holds only keys and tree pointers to guide the search (pp. 617, 623). |
| Node occupancy | How full nodes are. At least half full by definition, about 69% on average after random updates (p. 621). |
| Splitting | Overflow handling: a full node splits in two and a key goes to the parent (copied up from a leaf, moved up from an internal node). Splits may propagate to a new root (p. 629). |
| Redistribution / merging | Underflow handling: borrow entries from a sibling, or else merge nodes. Merging may propagate upward and reduce the number of levels (p. 629). |
| Fill factor | Target fullness (0.5–1.0) for nodes when an index is built. A B*-tree requires at least 2/3 full (p. 629). |
| Multiple-key access / composite key | Access on a combination of attributes. A search key of several attributes is a composite key (p. 631). |
| Composite (multiattribute) index | Ordered index on <A1, …, An> with lexicographic ordering of the tuples (pp. 631, 645). |
| Partitioned hashing | Each key component hashes to part of the bucket address. Supports equality only (p. 632). |
| Grid file | n-dimensional grid of linear scales whose cells point to buckets. Good for multi-key range queries (pp. 632–633). |
| Hash index | Secondary access structure of <K, Pr>/<K, P> entries organized as a hash file on K (p. 633). |
| Bitmap index | One bit vector per distinct column value. Bit i is set if row i has that value (p. 635). |
| Function-based index | Index whose key is the result of a function or expression on columns, e.g. UPPER(Lname) (p. 637). |
| Physical vs logical index | Physical: entries hold disk addresses. Logical: entries <K, Kp> hold the primary-organization key instead (p. 638). |
| Bulk loading | Building an index on a large file by creating, sorting and filling the leaf entries and then building the upper levels (p. 639). |
| Covering index / index-only plan | Not the book's terms. The book describes queries "answered by doing an index search only" without retrieving data records, e.g. MIN/MAX(Age) from the Age index (pp. 631, 645). |
| Column-based storage | Storing each column of a relation separately. Suits read-only warehouse queries and enables column-wise indexes and compression (p. 642). |
| Physical database design | Choosing storage structures and access paths (file organizations, indexes) that give good performance for the job mix (pp. 643–645). |

## Highlights — must know

### Primary index (Example 1, p. 605)

- Entry <K(i), P(i)>: K(i) is the key of the block's first (anchor) record and P(i) is a block pointer. There is one entry per data block, so the index is sparse. A file has at most one primary index.
- Search rule: the record with key K is in block P(i), where K(i) ≤ K < K(i+1).

```
Data file:   r = 300,000 records, R = 100 B, B = 4,096 B, unspanned, fixed length
             bfr = ⌊B/R⌋ = ⌊4096/100⌋ = 40 records/block
             b   = ⌈r/bfr⌉ = ⌈300000/40⌉ = 7,500 blocks
             binary search on data file: ⌈log2 7500⌉ = 13 block accesses

Primary index: V = 9 B (ordering key), P = 6 B (block pointer)
             Ri   = V + P = 15 B
             bfri = ⌊B/Ri⌋ = ⌊4096/15⌋ = 273 entries/block
             ri   = b = 7,500 entries (one per data block)
             bi   = ⌈ri/bfri⌉ = ⌈7500/273⌉ = 28 index blocks
             cost = ⌈log2 bi⌉ + 1 = ⌈log2 28⌉ + 1 = 5 + 1 = 6 block accesses
             (index size 7500 × 15 B = 112.5 KB, can be kept in memory -> 1 access)
```

### Clustering index (Example 2, p. 606)

- Built on an ordering nonkey field, with one entry per distinct value pointing to the first block containing it. Sparse.
- A file can have either a primary index or a clustering index, never both, because it has only one physical ordering field (pp. 602–603).

```
1,000 distinct Zipcodes, entry = 5 B + 6 B = 11 B
bfri = ⌊4096/11⌋ = 372,  bi = ⌈1000/372⌉ = 3 blocks,  binary search = ⌈log2 3⌉ = 2
```

### Secondary index (Example 3, pp. 609–611)

- Built on a nonordering field. On a key field it is dense, with one entry per record, because block anchors cannot be used.
- On a nonkey field there are three options: (1) duplicate entries, dense; (2) variable-length entries with a list of pointers; (3) one fixed-length entry per value pointing to a block of record pointers, an extra level of indirection and nondense.

```
Same file, secondary key V = 9 B, P = 6 B
linear search without index: b/2 = 7500/2 = 3,750 block accesses (average)
Ri = 15 B,  bfri = ⌊4096/15⌋ = 273
ri = r = 300,000 entries (dense)
bi = ⌈300000/273⌉ = 1,099 index blocks
cost = ⌈log2 1099⌉ + 1 = 11 + 1 = 12 block accesses
```

The secondary index needs 12 accesses against 6 for the primary index, because the dense index has 1,099 blocks against 28. It is still far better than 3,750.

### Table 17.1 — Types of indexes based on the properties of the indexing field (p. 613)

| | Index field used for physical ordering of the file | Index field not used for physical ordering of the file |
|---|---|---|
| Indexing field is key | Primary index | Secondary index (Key) |
| Indexing field is nonkey | Clustering index | Secondary index (NonKey) |

### Table 17.2 — Properties of index types (p. 613)

| Type of index | Number of (first-level) index entries | Dense or nondense (sparse) | Block anchoring on the data file |
|---|---|---|---|
| Primary | Number of blocks in data file | Nondense | Yes |
| Clustering | Number of distinct index field values | Nondense | Yes/no (a) |
| Secondary (key) | Number of records in data file | Dense | No |
| Secondary (nonkey) | Number of records (b) or number of distinct index field values (c) | Dense or nondense | No |

(a) Yes if every distinct value of the ordering field starts a new block, no otherwise. (b) For option 1. (c) For options 2 and 3.

### Multilevel indexes (Example 4, p. 614; Algorithm 17.1, p. 616)

```
fo = bfri
r(j+1) = ⌈r(j) / fo⌉           (entries at the next level = blocks at this level)
t = ⌈log_fo(r1)⌉               (number of levels; top level fits in one block)
cost = t + 1 block accesses     (one block per level + one data block)

Example 4 (dense secondary index of Example 3 made multilevel):
fo = 273
b1 = 1,099 blocks
b2 = ⌈1099/273⌉ = 5 blocks
b3 = ⌈5/273⌉    = 1 block   -> top level, t = 3
cost = 3 + 1 = 4 block accesses   (vs 12 with single-level binary search)
```

Algorithm 17.1 searches a nondense multilevel primary index with t levels:

```
p <- address of top-level block of index
for j <- t step -1 to 1 do
    read index block at level j with address p
    find entry i with Kj(i) <= K < Kj(i+1)   (last entry: Kj(i) <= K suffices)
    p <- Pj(i)
read data file block p; search it for record with key = K
```

### B-trees and B+-trees

Node structure and constraints (pp. 620, 623):

```
B-tree node (order p):
  <P1, <K1,Pr1>, P2, <K2,Pr2>, ..., <Kq-1,Prq-1>, Pq>,   q <= p
  at most p tree pointers; at least ⌈p/2⌉ (except root and leaves);
  root >= 2 unless it is the only node; all leaves on the same level

B+-tree internal node (order p):
  <P1, K1, P2, K2, ..., Pq-1, Kq-1, Pq>,   q <= p      (tree pointers only)
  Ki-1 < X <= Ki in subtree Pi; at least ⌈p/2⌉ pointers (except root; root >= 2)

B+-tree leaf node (order p_leaf):
  <<K1,Pr1>, <K2,Pr2>, ..., <Kq-1,Prq-1>, Pnext>
  at least ⌈p/2⌉ values; all leaves on the same level; Pnext links leaves
```

Example 5: average capacity of a B-tree with p = 23 at 69% occupancy (pp. 621–622). The parameters are B = 512 B, data pointer 7 B, tree pointer 6 B, key 9 B. Each node has about 0.69 × 23 ≈ 16 pointers (fo = 16) and 15 keys.

```
Root:     1 node       15 key entries      16 pointers
Level 1:  16 nodes     240 key entries     256 pointers
Level 2:  256 nodes    3,840 key entries   4,096 pointers
Level 3:  4,096 nodes  61,440 key entries
two-level B-tree   : 3,840 + 240 + 15 = 4,095 entries (average)
three-level B-tree : 65,535 entries (average)
```

Example 6: order of a B+-tree with V = 9 B, B = 512 B, Pr = 7 B and P = 6 B (p. 624).

```
Internal node: p tree pointers + (p-1) keys must fit in a block
  (p * P) + ((p - 1) * V) <= B
  6p + 9(p - 1) <= 512   ->  15p <= 521   ->  p = 34    (B-tree with same sizes: 23)

Leaf node: p_leaf (key, record pointer) pairs + one next pointer
  (p_leaf * (Pr + V)) + P <= B
  16 * p_leaf + 6 <= 512  ->  16 p_leaf <= 506  ->  p_leaf = 31
```

Example 7: average capacity of that B+-tree at 69% occupancy (p. 625). Internal nodes have about 0.69 × 34 ≈ 23 pointers and 22 keys. Leaves hold about 0.69 × 31 ≈ 21 record pointers.

```
Root:        1 node        22 key entries       23 pointers
Level 1:     23 nodes      506 key entries      529 pointers
Level 2:     529 nodes     11,638 key entries   12,167 pointers
Leaf level:  12,167 nodes  12,167 × 21 = 255,507 data record pointers
```

The book calls this a three-level B+-tree (root, level 1 and level 2 above the leaf level). It holds 255,507 record pointers against 65,535 for the B-tree of Example 5. That difference is the main reason DBMSs prefer B+-trees (p. 625).

Search, insert and delete (pp. 625–630):

- Search (Algorithm 17.2) goes from the root to a leaf. At each internal node it follows P1 if K ≤ K1, Pq if K > Kq−1, and otherwise the Pi with Ki−1 < K ≤ Ki. In the leaf it finds (K, Pr) and reads the data block.
- Insert (Algorithm 17.3) finds the leaf while pushing parents on a stack, and inserts the entry if there is room. A full leaf splits: the first j = ⌈(p_leaf + 1)/2⌉ entries stay, the rest move to a new leaf, and Kj is copied into the parent. A full internal node splits at j = ⌊(p + 1)/2⌋, and Kj is moved up, not copied. Splitting may propagate up and create a new root.
- Delete always removes the entry from the leaf. A copy in an internal node is replaced by its left neighbour value. On underflow, redistribute with the left sibling, then the right, and otherwise merge. This may propagate and reduce the height.
- Nodes stabilise at about 69% full, so splits and merges become rare (p. 621).

### Other index types and when to use them

| Index | Supports | Best use (book) |
|---|---|---|
| Hash index (p. 633) | Equality on K | Secondary access by a key other than the file's organizing key; equality joins (p. 646) |
| Bitmap index (p. 634) | Equality, AND/OR/NOT, COUNT via bit operations | Large relations, columns with few distinct values, multi-key conditions. Not worth it when a value matches about 50% of rows (p. 636) |
| Function-based index (p. 637) | Predicates on an expression such as UPPER(Lname) | Queries that apply a function to a column; conditional uniqueness |
| Composite ordered index (p. 631) | Lexicographic search on <A1, …, An> | Attributes queried together, with attribute order matching the queries |
| Partitioned hashing / grid file (pp. 632–633) | Equality only / equality and ranges on several keys | Multi-key access |

### Physical design decisions (pp. 643–646)

- Inputs: the queries and transactions (selection, join and update attributes), invocation frequencies (80–20 rule), time constraints, update frequency, and uniqueness constraints.
- Whether to index: the attribute is a key or is used in a selection (equality/range) or join condition.
- Which attributes: use a composite index when attributes appear together, with column order matching the queries.
- Clustered or nonclustered: at most one primary or clustering index per table. Range queries benefit from clustering. An index used only for index-only answers should not be the clustered one.
- Hash or tree: B+-trees support equality and range queries. Hash indexes support only equality.
- Dynamic hashing: for very volatile files.

## Illustrations

A primary index whose entries hold the anchor record key of each block (after Figure 17.1, p. 604):

```
 Index file <K(i), P(i)>             Data file (ordered on Name)
 +----------------+-----+           +------------------------------+
 | Aaron, Ed      |  *--+---------> | Aaron, Ed      <- anchor     |  block 1
 | Adams, John    |  *--+--+        | Abbot, Diane                 |
 | Alexander, Ed  |  *--+-+|        | ...  Acosta, Marc            |
 | Allen, Troy    |  *  | ||        +------------------------------+
 | ...            |     | |+------> | Adams, John    <- anchor     |  block 2
 | Wong, James    |  *  | |         | Adams, Robin ... Akers, Jan  |
 | Wright, Pam    |  *  | |         +------------------------------+
 +----------------+-----+ +-------> | Alexander, Ed  <- anchor     |  block 3
   one entry per data block         | Alfred, Bob ... Allen, Sam   |
   (sparse / nondense)              +------------------------------+
```

A two-level primary index in ISAM style (after Figure 17.6, p. 615):

```
 Second (top) level      First (base) level         Data file (primary key)
 +----+                  +----+
 |  2 |----------------> |  2 |-----------------> [ 2,  5]
 | 35 |------+           |  8 |-----------------> [ 8, 12]
 | 55 |----+ |           | 15 |-----------------> [15, 21]
 | 85 |--+ | |           | 24 |-----------------> [24, 29]
 +----+  | | |           +----+
         | | +---------> | 35 |-----------------> [35, 36]
         | |             | 39 |-----------------> [39, 41]
         | |             | 44 |-----------------> [44, 46]
         | |             | 51 |-----------------> [51, 52]
         | |             +----+
         | +-----------> | 55 |-----------------> [55, 58]
         |               | 63 |-----------------> [63, 66]
         |               | 71 |-----------------> [71, 78]
         |               | 80 |-----------------> [80, 82]
         |               +----+
         +-------------> | 85 |-----------------> [85, 89]
                         +----+
```

The B+-tree of Figure 17.12 (p = 3, p_leaf = 2) after inserting 8, 5, 1, 7, 3, 12, 9. Internal nodes guide the search, and every key appears in a linked leaf with a data pointer (*):

```
                         +-----+
                         |  5  |                       root (internal)
                         +-----+
                        /       \
                 +-----+         +-----+
                 |  3  |         |  8  |               internal nodes
                 +-----+         +-----+
                /      \         /      \
        +-------+  +-----+  +-------+  +--------+
        | 1* 3* |->| 5*  |->| 7* 8* |->| 9* 12* |->    leaves linked by Pnext
        +-------+  +-----+  +-------+  +--------+
   rule: X <= Ki goes left of Ki; each internal key is the rightmost
         leaf value of the subtree to its left (3 ends leaf [1,3];
         5 ends the root's left subtree; 8 ends leaf [7,8])
```

A bitmap index on the low-cardinality attributes Sex and Zipcode (after Figure 17.16, p. 635):

```
 Row_id  Emp_id  Lname      Sex  Zipcode
   0     51024   Bass        M   94040
   1     23402   Clarke      F   30022
   2     62104   England     M   19046
   3     34723   Ferragamo   F   30022
   4     81165   Gucci       F   19046
   5     13646   Hanson      M   19046
   6     12676   Marcus      M   30022
   7     41301   Zara        F   94040

 Bitmaps (bit i = row i)       row: 01234567
   Sex = M                          10100110
   Sex = F                          01011001
   Zipcode = 19046                  00101100
   Zipcode = 30022                  01010010
   Zipcode = 94040                  10000001

 Sex = F AND Zipcode = 30022:  01011001 AND 01010010 = 01010000 -> rows 1, 3
 NOT Zipcode = 94040:          NOT 10000001          = 01111110 -> rows 1..6
```

## IV1351 notes

These are course conventions from the Lecture 7 slides and graded Quiz 5. They are not the book's wording.

- The terminology differs from the book. The lecture slides call the indexed key value the "anchor key" and the block pointer the "anchor". For example: "How big would a primary index be if anchor key: 9B and anchor: 6B?" The answer is ⌊4096/15⌋ = 273 entries per block, so ⌈7500/273⌉ = 28 index blocks. In the book, V = 9 B is the key and P = 6 B is the pointer. The numbers are the same; only the labels change.
- So when a quiz says "block anchors of N bytes", N is the pointer size, and the key size is the width of the indexed field itself.
- Graded Quiz 5 Q2 is a worked case. Submitting 8, which comes from treating the 9 B as the key, was marked wrong.

```
Book(ISBN char(11), title char(26), author char(22)), 2,574,883 records
Slotted pages: 16000 B, 11 B header, 3 B slot reference per record
"block anchors of 9 Bytes"  (9 B = pointer)

Data file:  record = 11 + 26 + 22 = 59 B, + 3 B slot = 62 B
            ⌊(16000 - 11)/62⌋ = ⌊15989/62⌋ = 257 records/page
            2,574,883 / 257 = 10019 blocks (exact)
Index:      entry = 11 (ISBN) + 9 (anchor) = 20 B, + 3 B slot = 23 B
            ⌊15989/23⌋ = 695 entries/page
            ⌈10019/695⌉ = 15 index blocks
```

- The course accepts this matching of queries to indexes:
  - Equality on a duplicated nonkey attribute with SELECT * (e.g. age = 30): a clustering index.
  - A range predicate (BETWEEN): a B+-tree.
  - Equality on a unique key (id = …): a hash table.
- The cost of looking up one record with a B+-tree on disk equals the height of the tree.

## Common pitfalls

- A primary index has one entry per data block (b entries), not one per record. Using r instead of b gives the dense secondary-index size (1,099 blocks instead of 28 in the book's example).
- A secondary index on a key field is dense, with one entry per record, because the file is not ordered on that field and block anchors cannot be used.
- A file can have at most one primary index or one clustering index, not both, because there is only one physical ordering. Secondary indexes are unlimited.
- The primary-index search rule K(i) ≤ K < K(i+1) assumes the ordering field is a key. On a nonkey ordering field, the anchor value can also appear at the end of the previous block (p. 605, footnote).
- Hash indexes and partitioned hashing answer only equality queries, not range queries. Use a B+-tree (or a clustered index) for ranges.
- B+-tree p and p_leaf are computed differently. Internal nodes hold p tree pointers and p − 1 keys. Leaves hold p_leaf (key, data pointer) pairs plus one Pnext pointer.
- Index levels in Section 17.2 count up from the base level (top = level t), while tree levels in Section 17.3 count down from the root (root = level 0).
- Bitmap indexes are for low-cardinality columns, but a condition matching about half the rows (Sex = M) is better served by a full scan.

## Self-check

1. A file has b = 7,500 blocks and r = 300,000 records. With 15 B index entries and 4096 B blocks, how many blocks do a primary index and a dense secondary key index need?
2. Why can a file not have both a primary index and a clustering index?
3. Make the 1,099-block dense secondary index multilevel with fo = 273. How many levels does it have, and how many block accesses does a lookup cost?
4. Compute the B+-tree internal order p and leaf order p_leaf for B = 512 B, V = 9 B, Pr = 7 B, P = 6 B.
5. When a B+-tree leaf splits, is the middle key copied or moved to the parent? What happens when an internal node splits?
6. Which index type does the book recommend for range queries, and why not a hash index?
7. Using the Figure 17.16 bitmaps, which rows satisfy Sex = F AND Zipcode = 30022?
8. Which secondary-index option for a nonkey field keeps fixed-length entries, and what does it cost?

<details><summary>Answers</summary>

1. Primary: ⌈7500/273⌉ = 28 blocks (one entry per data block). Dense secondary: ⌈300000/273⌉ = 1,099 blocks (one entry per record).
2. Both require the file to be physically ordered on the indexing field, and a file has only one physical ordering field (pp. 602–603).
3. b2 = ⌈1099/273⌉ = 5 and b3 = ⌈5/273⌉ = 1, so t = 3 levels and 3 + 1 = 4 block accesses (p. 614).
4. 6p + 9(p − 1) ≤ 512 gives p = 34. 16·p_leaf + 6 ≤ 512 gives p_leaf = 31 (p. 624).
5. In a leaf split, Kj with j = ⌈(p_leaf + 1)/2⌉ is copied into the parent and stays in the leaf. In an internal split, Kj with j = ⌊(p + 1)/2⌋ is moved up and not kept (p. 629).
6. A B+-tree, which supports both equality and range conditions. Hashing scatters keys and supports only equality (p. 646).
7. 01011001 AND 01010010 = 01010000, which is rows 1 and 3 (Clarke and Ferragamo) (p. 636).
8. Option 3: one fixed-length entry per distinct value, pointing to a block of record pointers. It costs one or more extra block accesses for the indirection level (p. 611).

</details>
