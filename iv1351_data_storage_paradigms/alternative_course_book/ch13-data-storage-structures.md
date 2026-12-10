# Chapter 13 — Data Storage Structures

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Five: Storage Management and Indexing · pp. 587–621
> **IV1351 relevance:** **Core.** Lecture 5 (Storage) and Quiz 3: fixed- and variable-length records, slotted pages, heap/sequential/multitable clustering/partitioning file organizations, buffer management and replacement policies, column stores.
> **Main course book:** Elmasri & Navathe [Ch 16](../course_book/ch16-disk-storage-file-structures-hashing.md) (records, blocking, file organizations, buffering).

## At a glance

- Chapter 12 covered the storage media. This chapter covers how data are **organized on those media and accessed**: records in files, files organized as heaps, sequences, clusters or partitions, the data dictionary, the database buffer, column stores, and main-memory layouts (pp. 587–588).
- Disks and SSDs are **block-structured**, but databases deal in **records**, usually much smaller than a block. Most databases use OS files as an intermediate layer, yet must stay aware of blocks for efficiency and recovery (p. 587).
- **Records in blocks.** The book assumes no record is larger than a block and that each record lies **entirely inside one block**. Fixed-length records use a **free list** threaded through deleted slots. Variable-length records use an **(offset, length)** prefix, a **null bitmap**, and the **slotted-page structure**. Large objects are stored separately with a pointer in the record (pp. 588–595).
- **File organizations.** Heap (anywhere, located with a **free-space map**), sequential (search-key order, pointer chain, **overflow blocks**, periodic reorganization), **multitable clustering** (records of several relations in one block, keyed on a **cluster key**), and **partitioning** by attribute value. B+-tree and hash file organizations are deferred to Chapter 14 (pp. 595–602).
- **Data dictionary** (system catalog) stores metadata, preferably as relations in the database itself, often non-normalized for fast access, and is cached in memory at startup (pp. 602–604).
- **Database buffer.** The **buffer manager** fetches blocks on request, evicts blocks (writing them only if modified), honours **pins** (pin count), offers **shared/exclusive buffer locks**, and does **forced output** for recovery. Database knowledge beats plain **LRU**: the nested-loop join example needs **toss-immediate** for the outer relation and **MRU** for the inner one (pp. 604–609).
- **Reordering of writes** can corrupt on-disk structures after a crash. File systems solve it with a **log disk / journaling**; databases use their own logging (Chapter 19) (pp. 609–610).
- **Column-oriented storage** stores each attribute separately. It gives reduced I/O, better cache use, better compression and vector processing for analytics, but costs tuple reconstruction, update/delete and decompression, so it suits data warehouses, not transaction processing. ORC and Parquet are columnar file formats; hybrid row/column stores exist. **Main-memory databases** drop the buffer manager and use direct record pointers (pp. 611–617).

## Section by section

### Chapter introduction

- Chapter 12 studied physical storage media (magnetic disks, SSDs, RAID). This chapter focuses on the organization of data on those media and how they are accessed (p. 587).

### 13.1 Database Storage Architecture

- Persistent data live on non-volatile storage, typically magnetic disk or SSD. Both are **block structured**: data are read or written in units of a block. Databases deal with **records**, usually much smaller than a block, although some attributes can be very large (p. 587).
- Most databases use **operating system files** as an intermediate layer that abstracts some block details. For efficient access and for recovery (Chapter 19), databases must still be aware of blocks (p. 587).
- Roadmap given by the book (pp. 587–588):
  - Section 13.2: how individual records are stored in files, taking block structure into account.
  - Section 13.3: how to organize a set of records in a file (sorted, in creation order, or arbitrary).
  - Section 13.4: the **data dictionary**, which holds schema and storage-organization data and is needed, for instance, to locate a relation's records given its name.
  - Section 13.5: the CPU can only access data in main memory. For databases larger than memory (the usual case), data are fetched from non-volatile storage and written back if updated, using a memory region called the **database buffer**.
  - Section 13.6: **column-oriented storage**, which stores all values of a column together and works very well for analytical query processing.
  - Section 13.7: **main-memory databases**, which store the whole database in memory and optimize data structures and algorithms for memory residency.
- Footnote 1: it is safe to rely on a main-memory database only if there is reasonable certainty the database will keep fitting in memory in the medium-term future, despite growth (p. 588).
- **Storage class memory**, non-volatile memory with direct access to individual bytes or cache lines, is under development, and main-memory architectures can be further optimized for it (p. 588).

### 13.2 File Organization

- A database is mapped into a number of **files** maintained by the OS, residing permanently on disk. A file is logically a **sequence of records**, and the records are mapped onto disk blocks (p. 588).
- Each file is logically partitioned into fixed-length **blocks**, the units of both **storage allocation and data transfer**. Most databases default to **4 to 8 kilobytes**, but many let the block size be set when a database instance is created; larger blocks can help some applications (p. 588).
- The set of records a block contains is determined by the physical data organization in use (p. 588).
- Two simplifying assumptions (p. 588):
  1. **No record is larger than a block.** Realistic for most data processing, such as the university example. Large items like images are handled in Section 13.2.3 by storing them separately with a pointer in the record.
  2. **Each record is entirely contained in a single block**, never partly in one block and partly in another. This simplifies and speeds up access.
- Tuples of different relations generally differ in size. One approach uses several files and stores records of **only one fixed length** in any given file. The alternative accommodates multiple record lengths in a file. Fixed-length files are easier, and many techniques carry over, so the book starts there (p. 589).

**13.2.1 Fixed-Length Records**

- The running example is an `instructor` file (p. 589):

```text
type instructor = record
                     ID varchar (5);
                     name varchar(20);
                     dept_name varchar (20);
                     salary numeric (8,2);
                  end
```

- Assume each character takes 1 byte and `numeric (8,2)` takes 8 bytes. Allocating the **maximum** number of bytes for each varchar attribute gives a record of **53 bytes** (5 + 20 + 20 + 8). The simple approach stores the first record in the first 53 bytes, the next in the next 53 bytes, and so on (Figure 13.1, p. 589).
- Figure 13.1 lists records 0–11: Srinivasan, Wu, Mozart, Einstein, El Said, Gold, Katz, Califieri, Singh, Crick, Brandt, Kim (p. 589).
- **Two problems** with the simple approach (p. 590):
  1. Unless the block size is a multiple of 53 (unlikely), some records **cross block boundaries**, so reading or writing such a record takes two block accesses.
  2. **Deletion is hard.** The freed space must be filled by another record, or deleted records must be marked so they can be ignored.
- Fix for problem 1: allocate only as many records to a block as fit entirely, i.e. block size divided by record size, **discarding the fractional part**. The remaining bytes of each block are left unused (p. 590).
- Deletion options (p. 590):
  - Move every following record ahead into the freed slot (Figure 13.2, record 3 deleted and all records moved). This moves a large number of records.
  - Move the **final record** into the freed slot (Figure 13.3, record 11 moved into slot 3).
- Moving records at all is undesirable because it costs extra block accesses. Since **insertions tend to be more frequent than deletions**, it is acceptable to leave the space open and reuse it on a later insert. A simple deletion marker is not enough, because free space is then hard to find on insertion. An additional structure is needed (p. 590).
- **File header and free list** (pp. 590–591): a number of bytes at the start of the file form a **file header**. It stores the address of the **first deleted record**; that record stores the address of the second available record, and so on. The stored addresses act as **pointers**, so the deleted records form a linked list called the **free list**. Figure 13.4 shows the file after records 1, 4 and 6 are deleted.
- **Insertion**: use the record the header points to and change the header to the next available record. If no space is available, add the record to the end of the file (p. 591).
- This is simple because a freed fixed-length slot is **exactly** the space a new record needs. With variable-length records this no longer holds: a new record may not fit a freed slot, or may fill only part of it (p. 592).

**13.2.2 Variable-Length Records**

- Reasons for variable-length records: variable-length fields such as strings (the most common), **repeating fields** such as arrays or multisets, and **multiple record types within a file** (p. 592).
- Any technique must solve two problems (p. 592):
  1. Represent a single record so individual attributes can be extracted easily, even if variable-length.
  2. Store variable-length records within a block so records in a block can be extracted easily.
- **Record representation** (p. 592): an initial **fixed-length part**, with the same structure for all records of the relation, followed by the contents of the variable-length attributes.
  - Fixed-length attributes (numbers, dates, fixed-length strings) get as many bytes as they need, in the fixed part.
  - Each variable-length attribute (e.g. `varchar`) is represented in the fixed part by a pair **(offset, length)**: offset is where its data begin within the record, length is its size in bytes.
  - The variable-length values are stored consecutively after the fixed part. So the fixed part stores a fixed amount of information per attribute, whether fixed- or variable-length.
- **Figure 13.5** (p. 592): an `instructor` record whose `ID`, `name` and `dept_name` are variable-length strings and whose `salary` is fixed-size. Offset and length take 2 bytes each (4 bytes per attribute); `salary` takes 8 bytes; each string takes as many bytes as it has characters. The exact layout is in the Highlights.
- **Null bitmap** (p. 593): indicates which attributes are null. If `salary` were null, the **fourth bit** would be 1 and the value in bytes 12–19 would be ignored. Four attributes fit in **1 byte** of bitmap; more attributes may need more bytes.
- Variant: store the null bitmap at the **beginning** of the record and store **no data at all** (neither value nor offset/length) for null attributes. This saves space at the cost of extra work to extract attributes. It is useful when records have many fields, most of them null (p. 593).
- **Slotted-page structure** (Figure 13.6, p. 593) for storing variable-length records in a block. Footnote 2: "page" is synonymous with "block". The **block header** contains:
  - the number of record entries in the header;
  - the end of free space in the block;
  - an array whose entries contain the **location and size** of each record.
- Records are allocated **contiguously from the end of the block**. Free space is contiguous, between the final header-array entry and the first record (p. 593).
- **Insert**: allocate space at the end of free space and add an entry with its size and location to the header (p. 593).
- **Delete**: free the space and set its entry to deleted (size −1, for example). The records **before** the deleted record are moved so the freed space is filled and all free space is again between the header array and the first record. The end-of-free-space pointer is updated (pp. 593–594).
- Records can grow or shrink the same way, as long as the block has space. Moving records is not too costly because a block is limited in size, typically 4 to 8 kilobytes (p. 594).
- The structure requires that **no pointers point directly to records**. Pointers must point to the **header entry** that holds the record's actual location. This indirection lets records move within the block to prevent fragmentation while still supporting (indirect) pointers to them (p. 594).

**13.2.3 Storing Large Objects**

- Images or audio may be several megabytes, video several gigabytes. SQL has `blob` and `clob` for binary and character large objects (p. 594).
- Many databases restrict a record to at most a block. Footnote 3: this simplifies buffer management, because a record split across blocks could land in different buffer areas and could not be guaranteed contiguous in memory (p. 594).
- Records may **logically** contain large objects, but the objects are stored **separately** from the short attributes, with a (logical) **pointer** in the record (p. 594).
- Large objects can be stored as **files in a file-system area managed by the database**, or as **file structures stored in and managed by the database**. In-database large objects can optionally use **B+-tree file organizations** (Section 14.4.1), which allow reading the whole object or given byte ranges, and inserting and deleting parts of it (p. 594).
- Performance concerns with very large objects in the database: efficiency of access through database interfaces, and the size of **database dumps** (backups) (p. 594).
- Many applications store very large objects such as video **outside the database** in a file system and keep the file name (a path) as an attribute. Drawbacks: names may point to files that no longer exist, a form of **foreign-key constraint violation**, and **database authorization does not apply** to file-system data (p. 594).
- Some databases integrate the file system so constraints hold (e.g. deleting a file is blocked while the database points to it) and authorizations are enforced. Files are reachable from both the file-system interface and SQL. Oracle does this with **SecureFiles** and **Database File System** (p. 595).

### 13.3 Organization of Records in Files

- A relation is a set of records; the question is how to organize them in a file. Options (p. 595):
  - **Heap file organization**: any record can go anywhere there is space; no ordering. Typically one file or a set of files per relation (Section 13.3.1).
  - **Sequential file organization**: records stored in sequential order of a "search key" (Section 13.3.2).
  - **Multitable clustering file organization**: records of several relations stored in the same file, and even the same block, to reduce the cost of certain joins (Section 13.3.3).
  - **B+-tree file organization**: the traditional sequential organization supports ordered access under inserts, deletes and updates, but efficiency suffers when there are many of them. The B+-tree file organization (Section 14.4.1) keeps ordered access efficient under many updates and gives very efficient access by search key.
  - **Hashing file organization**: a hash function on some attribute specifies the block a record goes in (Section 14.5).

**13.3.1 Heap File Organization**

- A record may be stored **anywhere** in the file for the relation. Once placed, it is usually not moved. Footnote 4: records may be moved occasionally, e.g. if the relation is sorted, but later inserts and updates may break that order again (p. 596).
- Inserting always at the end is one option, but space freed by deletions should be reused. The database must find blocks with free space **efficiently, without scanning all blocks** (p. 596).
- **Free-space map** (p. 596): a space-efficient structure, commonly an **array with 1 entry per block** of the relation. Each entry is a fraction f such that **at least** a fraction f of the block is free.
  - In **PostgreSQL**, an entry is 1 byte, and the stored value divided by **256** gives the free-space fraction.
  - The array is stored in a file whose blocks are fetched into memory as required (footnote 5: via the database buffer).
  - On insert, delete or size change, the entry is updated if the occupancy fraction changes enough to affect it.
- The worked example with 16 blocks and 3-bit entries (divide by 8), and its second level, is in the Highlights (pp. 596–597).
- To place a new record, scan the free-space map for a block with enough free space; if none exists, allocate a new block (p. 596).
- Scanning the map is much faster than fetching blocks but can still be slow for large files. A **second-level free-space map** has, say, 1 entry per 100 main entries, each storing the **maximum** of its 100 entries. Scanning it takes 1/100th of the time; once a suitable entry is found, its 100 main entries are examined, and a suitable block **must exist** there because the entry is a maximum. More levels can be added for very large relations (pp. 596–597).
- Writing the map to disk on every update would be very expensive, so it is **written periodically**. The on-disk map may therefore be outdated, for instance at startup (p. 597):
  - It may claim a block has free space when it does not. This is detected when the block is fetched, and handled by searching the map further.
  - It may claim a block has no free space when it does. This only wastes space.
  - To fix such errors, the relation is scanned periodically and the map is recomputed and written to disk.

**13.3.2 Sequential File Organization**

- A **sequential file** is designed for efficient processing of records in sorted order of some **search key**. A search key is any attribute or set of attributes; it **need not be the primary key, or even a superkey** (pp. 596–597).
- Records are **chained by pointers** in search-key order, and also stored **physically** in search-key order, or as close to it as possible, to minimize block accesses (p. 597).
- Figure 13.7 (p. 598) shows the `instructor` records stored in search-key order on `ID`.
- Sorted reading is useful for display and for some query-processing algorithms (Chapter 15) (p. 597).
- Maintaining physical order on insert and delete is costly because many records would move. **Deletion** uses pointer chains as before. **Insertion** follows two rules (pp. 597–598):
  1. Locate the record that comes **before** the new record in search-key order.
  2. If there is a free record (space left after a deletion) **in the same block**, insert there. Otherwise insert into an **overflow block**. In either case, adjust the pointers to keep the search-key chain.
- Figure 13.8 (p. 599): the file after inserting **(32222, Verdi, Music, 48000)**, which lands in an overflow block. This allows fast insertion but forces sequential processing to follow an order that does not match the physical order (p. 598).
- With few overflow records this works well. Over time the correspondence between search-key and physical order may be totally lost and sequential processing becomes much less efficient. The file must then be **reorganized** into physical sequential order. Reorganizations are costly and must be done when system load is low. Their frequency depends on how often records are inserted. If insertions are rare, the file can always be kept physically sorted and the **pointer field is not needed** (p. 598).
- The B+-tree file organization (Section 14.4.1) gives efficient ordered access under many inserts, deletes and updates **without expensive reorganizations** (p. 598).

**13.3.3 Multitable Clustering File Organization**

- Most relational systems store each relation in a separate file or set of files, so each block holds records of only one relation (p. 598).
- Storing several relations' records in one block can help. Example query (p. 599):

```sql
select dept_name, building, budget, ID, name, salary
from department natural join instructor;
```

- For each `department` tuple the system must find the `instructor` tuples with the same `dept_name`. However they are located (ideally via indices, Chapter 14), they must be transferred from disk. In the worst case each record is on a different block, costing one block read per record (p. 599).
- Concrete subset: `department` (Figure 13.9) has Comp. Sci. (Taylor, 100000) and Physics (Watson, 70000); `instructor` (Figure 13.10) has Srinivasan, Gold, Katz, Brandt (pp. 599–600).
- Figure 13.11 stores all `instructor` tuples for a `dept_name` **near** the `department` tuple for that `dept_name`. The two relations are **clustered on the key** `dept_name`. Each record is assumed to contain the identifier of its relation (not shown). The clustering value could be stored **only once** per group of tuples from both relations, reducing storage (p. 600).
- Reading a `department` tuple brings its whole block into memory, and that block also holds the matching `instructor` tuples. If a department has too many instructors for one block, the rest go on **nearby blocks** (p. 600).
- **Definition**: a **multitable clustering file organization** stores related records of two or more relations in each block. The **cluster key** is the attribute that defines which records are stored together, here `dept_name` (p. 600). Footnote 6: this is unrelated to "cluster" meaning a group of machines forming a parallel database.
- It speeds up some joins but can slow other queries. `select * from department;` needs **more block accesses** than with separate files, because each block holds far fewer `department` records. Chaining a relation's records with pointers helps locate them within a block but does **not** reduce the number of blocks read (p. 601).
- Whether to use it depends on which queries the designer expects to be most frequent. Careful use can give significant gains (p. 601).
- **Oracle** supports it: `create cluster` with a cluster key, and an extension of `create table` places a relation in a cluster with a given attribute as cluster key. Several relations can share a cluster (p. 601).

**13.3.4 Partitioning**

- **Table partitioning** splits a relation's records into smaller relations stored separately, typically on an attribute value. Example: a `transaction` relation partitioned by year into `transaction_2018`, `transaction_2019`, and so on (p. 601).
- Queries are written against `transaction` and translated into queries on the year-wise relations. Most accesses are for the current year with a year selection, and the optimizer can rewrite the query to read only the matching partition (p. 601):

```sql
select *
from transaction
where year = 2019
```

  reads only `transaction_2019`; a query without the selection reads all partitions.
- Costs that grow with relation size, such as **finding free space for a record**, shrink with smaller partitions (p. 601).
- Partitions can live on **different storage devices**: in 2019, `transaction_2018` and earlier, rarely accessed, on magnetic disk, and `transaction_2019` on SSD (pp. 601–602).

### 13.4 Data-Dictionary Storage

- Data about the relations, such as their schemas, is **metadata** ("data about data"). It is stored in the **data dictionary** or **system catalog** (p. 602).
- Information the system must store (p. 602):
  - names of the relations;
  - names of the attributes of each relation;
  - domains and lengths of attributes;
  - names and definitions of views;
  - integrity constraints (e.g. key constraints).
- Many systems also keep user data: user names, default schemas, passwords or other authentication information, and authorizations for each user (p. 602).
- The database may store **statistical and descriptive data**, such as the number of tuples in each relation or the number of distinct values per attribute (p. 602).
- It may note each relation's **storage organization** (heap, sequential, hash, …) and **location**: the OS file name(s) if relations are in OS files, or, if all relations share one file, the blocks of each relation in a structure such as a linked list (p. 602).
- For indices (Chapter 14): name of the index, name of the relation indexed, attributes on which it is defined, and type of index (pp. 602–603).
- All this forms a **miniature database**. Some systems use special-purpose structures, but it is generally preferable to store metadata **as relations in the database itself**, which simplifies the system and gives fast access with the full power of the database (p. 603).
- Figure 13.12 is a toy, illustrative catalog schema; real systems store far more (p. 603). See the Illustrations.
- `index_attributes` in `Index_metadata` holds a list of attributes as a string such as "dept_name, building". The relation is therefore **not in first normal form**. It could be normalized, but this form is likely more efficient. The data dictionary is often stored **non-normalized** for fast access (p. 603).
- To retrieve records of a relation, the system first consults `Relation_metadata` for its location and storage organization. The location and organization of `Relation_metadata` **itself** must be recorded elsewhere, e.g. in the database code or at a fixed location in the database (p. 604).
- Metadata are accessed frequently, so most databases read them into **in-memory data structures** at startup, before processing any queries (p. 604).

### 13.5 Database Buffer

- Server memory has grown and many medium-sized databases could fit, but a server has many demands on memory, and many large databases are much larger than memory. So data still reside primarily on disk and must be brought into memory to be read or updated, and updated blocks written back (p. 604).
- A major goal is to **minimize block transfers** between disk and memory, by keeping as many blocks as possible in memory to maximize the chance that an accessed block is already there (p. 604).
- The **buffer** is the part of main memory available for storing copies of disk blocks. Every block always has a copy on disk, but the disk copy may be **older** than the buffer version. The **buffer manager** is the subsystem that allocates buffer space (p. 604).

**13.5.1 Buffer Manager**

- Programs call the buffer manager when they need a block (pp. 604–605):
  - If the block is in the buffer, it returns the block's main-memory address.
  - Otherwise it allocates space, **throwing out** another block if necessary. The thrown-out block is written back **only if modified** since it was last written. It then reads the requested block into the buffer and returns its address.
  - These actions are transparent to the requesting programs.
- It looks like an OS virtual-memory manager, but the database may be larger than the machine's hardware address space, so memory addresses cannot address all blocks. It also needs more sophisticated techniques than typical virtual memory (p. 605):

**13.5.1.1 Buffer replacement strategy** (p. 605). When there is no room, a block must be **evicted**. Most operating systems use **least recently used (LRU)**: the least recently referenced block is written back and removed. Section 13.5.2 shows how databases can improve on this.

**13.5.1.2 Pinned blocks** (p. 605).
- If a concurrent process evicts a block while another process reads it, the reader sees incorrect data. If the block was being written when evicted, the writer damages the replacement block.
- Before reading a buffer block, a process executes a **pin** operation; the buffer manager **never evicts a pinned block**. When done, it executes **unpin**.
- Code must avoid pinning too many blocks: if all blocks are pinned, none can be evicted and no new block can be brought in, and the database cannot carry out any further processing.
- Several processes may read the same block, each pinning and unpinning. The block cannot be evicted until every pin is matched by an unpin. A **pin count** per buffer block implements this: pin increments, unpin decrements, and a page can be evicted **only if the pin count is 0**.

**13.5.1.3 Shared and Exclusive Locks on Buffer** (pp. 605–606).
- A process that adds or deletes a tuple may move page contents around, and no one else should read the page meanwhile. Buffer managers offer **shared** and **exclusive** locks on buffer blocks (a limited form of the locking in Chapter 18).
- Rules for locking (p. 606):
  - Any number of processes may hold **shared** locks at the same time.
  - Only one process may hold an **exclusive** lock, and while it does no other process may hold a shared lock. So an exclusive lock is granted only when no other process holds any lock on the block.
  - An exclusive request on a block already locked in shared or exclusive mode is kept **pending** until all earlier locks are released.
  - A shared request on an unlocked or shared-locked block may be granted; if another process holds an exclusive lock, it is granted only after that lock is released.
- Acquire/release protocol (p. 606):
  - **Pin first**, then lock; locks must be released **before unpinning**.
  - Get a **shared** lock before reading a buffer block; release it when done.
  - Get an **exclusive** lock before updating; release it after the update.
- These rules stop a block being updated while read and read while updated. They are needed for safe buffer access but are **not sufficient** to protect against concurrent-access problems; Chapters 17 and 18 add the rest (p. 606).

**13.5.1.4 Output of blocks** (pp. 606–607).
- A block could be output only when its space is needed, but it is better to write updated blocks **ahead of need**, so that a block already written out can be evicted when space is required, provided it is not pinned.
- For crash recovery (Chapter 19), the times a block may be written are restricted. Most recovery systems require that a block is **not written while an update on it is in progress**, so a process that writes a block to disk must obtain a **shared lock** on it.
- Most databases have a process that continually detects updated blocks and writes them back.

**13.5.1.5 Forced output of blocks** (p. 607).
- Writing a block to disk to ensure certain data on disk are in a consistent state is a **forced output**.
- Memory (and buffer) contents are lost in a crash, while disk data usually survive. Forced output works with logging so that when an updating transaction commits, enough data are on disk that its updates are not lost (details in Chapter 19).

**13.5.2 Buffer-Replacement Strategies**

- The goal is to **minimize disk accesses**. General-purpose programs cannot predict references, so operating systems use the past as a predictor: recently referenced blocks are likely to be referenced again, so the least recently referenced block is replaced. This is **LRU** (p. 607).
- A database can predict future references more accurately, because a user request has steps the system can inspect in advance. It has information about at least the **short-term future** (p. 607).
- **Nested-loop join example** (pp. 607–609): `select * from instructor natural join department;` processed by the procedure in Figure 13.13, with the two relations in separate files.
  - Once an `instructor` tuple is processed it is not needed again, so once a whole `instructor` block is processed it can be freed immediately, even though it was used recently. This is the **toss-immediate** strategy.
  - Every `department` block is examined once **per `instructor` tuple**. After a `department` block is processed, it will not be accessed again until all other `department` blocks have been. So the most recently used `department` block is the **last** to be re-referenced and the least recently used is the **next** one needed, the exact opposite of LRU's assumption.
  - The optimal strategy here is **most recently used (MRU)**: if a `department` block must be removed, choose the most recently used one (blocks being used are not eligible).
  - For MRU to work, the system must **pin** the `department` block being processed. After its final tuple is processed, it is unpinned and becomes the most recently used block (p. 609).
- The buffer manager can also use **statistical information** about how likely a request is to reference a relation. The **data dictionary** is among the most frequently accessed parts, since every query uses it, so its blocks should not be removed unless other factors require it. **Index blocks** may be accessed more often than the file itself and should in general be kept if alternatives exist (p. 609).
- The ideal strategy needs knowledge of current and future operations. **No single strategy handles all scenarios well**, and a surprisingly large number of systems use LRU despite its faults (p. 609).
- Other influences (p. 609):
  - **Concurrency control** (Chapter 18) may delay some requests. With that information, the buffer manager can keep blocks needed by active (non-delayed) requests at the expense of those needed by delayed ones.
  - **Crash recovery** (Chapter 19) imposes stringent constraints. The buffer manager may not simply write back a modified block, since that would destroy the old version; it must seek permission from the recovery subsystem, which may demand that other blocks be **force-output** first.

**13.5.3 Reordering of Writes and Recovery**

- Buffers let writes happen in memory and reach disk later, possibly in a different order. File systems also reorder writes. Such reordering can leave **inconsistent data on disk** after a crash (p. 609).
- File-system example (p. 610): a file system tracks a file's blocks with a linked list and appends a node by writing the node's data, then updating the previous node's pointer. If reordered so the pointer is written first and the system crashes before the node is written, the node contains whatever was on disk before: a **corrupted data structure**.
- Earlier file systems ran a **file system consistency check** on restart, causing long restart delays that grew with disk capacity (p. 610).
- Writing metadata in a carefully chosen order avoids many inconsistencies but rules out optimizations such as disk-arm scheduling. A **non-volatile write buffer** would allow in-order writes to NVRAM and reordering later, but most disks lack one (p. 610).
- Modern file systems use a **log disk**: for each write it stores the block number and data, **in the order performed**. Access is sequential, essentially eliminating seek time, and several consecutive blocks can be written at once, making log writes several times faster than random writes. The actual-location writes happen later and can be reordered to minimize arm movement (p. 610).
- After a crash, the system reads the log disk, carries out writes not yet completed, and then deletes those log records (p. 610).
- File systems that do this are **journaling file systems**. The log can share a disk with the data, which is cheaper but slower. Most modern file systems journal their **metadata** (e.g. file allocation information), which allows quick restart without consistency checks (p. 610).
- Application writes are usually **not** written to the log disk. Databases implement **their own logging** (Chapter 19) so the database can be recovered even if writes were reordered (p. 610).

### 13.6 Column-Oriented Storage

- Storing all attributes of a tuple together in a record is **row-oriented storage** (p. 611).
- In **column-oriented storage** (also **columnar storage**), each attribute is stored separately, with values from successive tuples at successive positions in the file (Figure 13.14) (p. 611).
- Simplest form: each attribute in a **separate file**, each file **compressed** (p. 611).
- To fetch the i-th row, take the value at the i-th position of each column. Fetching several attributes of one tuple therefore takes **multiple I/O operations**, so it suits queries that fetch many attributes from a few rows poorly (p. 611).
- **Benefits** for data analysis queries, which process many rows but few attributes (pp. 611–612):
  - **Reduced I/O**: unneeded attributes are never fetched, whereas a row store fetches them.
  - **Improved CPU cache performance**: a fetch brings a whole **cache line** of consecutive bytes into the CPU cache. In a row store those bytes may hold unneeded attributes, wasting memory bandwidth and cache space; in a column store adjacent bytes come from the same column and are usually all used.
  - **Improved compression**: values of the same type stored together compress much better than mixed-type rows. This cuts disk-retrieval time, often the dominant cost, and reduces memory use if compressed data are kept in memory.
  - **Vector processing**: CPUs can apply one operation in parallel to many array elements, e.g. comparing an attribute with a constant for a selection, or computing an aggregate over many values at once.
- Column stores are increasingly used in **data warehousing**. Indexing and query processing must be designed carefully to get the benefits; bitmap-based techniques (Section 14.9; more in Section 24.3) suit them (p. 612).
- Databases using columnar storage are **column stores**; row-oriented ones are **row stores** (p. 612).
- **Drawbacks**, which make column stores unsuitable for transaction processing (pp. 612–613):
  - **Cost of tuple reconstruction**: expensive when many columns are needed. Common in transaction processing; data analysis usually outputs only a few columns of the many in data-warehouse "fact tables".
  - **Cost of tuple deletion and update**: changing one tuple in a compressed unit means rewriting the whole compressed sequence. Data warehouses typically do not support updates, only appends of new tuples at the end and **bulk deletes** of many old tuples, so long sequences can be compressed together.
  - **Cost of decompression**: in the simplest schemes, reading requires decompressing from the beginning of the file. Transaction queries fetch few records, so many irrelevant ones would be decompressed.
- Analytic queries read many consecutive records, so decompression time is typically not wasted, but they should still skip records that fail selections. Compressed representations therefore allow decompression to **start at multiple points**, e.g. restarting compression every **10,000 values** and recording where each group starts. The i-th value is reached by going to the start of group **⌊i/10000⌋** and decompressing from there (p. 613).
- **ORC and Parquet** are columnar file formats used in big-data processing (p. 613). In ORC:
  - A sequence of tuples occupying several hundred megabytes is converted into a columnar unit called a **stripe**; an ORC file contains several stripes of around **250 megabytes** each.
  - Each stripe has **index data** followed by **row data**, and a stripe footer. Row data store the compressed first column, then the compressed second column, and so on. Index data store, for each attribute, the starting point within the stripe of each group of (say) 10,000 values (Figure 13.15, pp. 613–614).
  - The index gives quick access to a tuple or tuple sequence and lets queries with selections **skip groups** that cannot satisfy them. Stripe and file footers hold more information the book skips (footnote 7) (p. 614).
- Some column stores keep **groups of columns** that are often accessed together, giving a spectrum from pure column storage to pure row storage, chosen by workload (p. 614).
- Some benefits can be had in a row store by **decomposing** a relation, e.g. `instructor` into (ID, name), (ID, dept_name), (ID, salary). Queries on `name` then skip the other attributes, but `ID` is stored three times, wasting space (p. 615).
- Some systems use a **column-oriented layout within each disk block**, without compression (footnote 8: compressed blocks may not fit a block once decompressed, which requires significant changes including to buffer management). A block holds all attributes of a set of tuples, so fetching a whole tuple takes no extra disk accesses, which suits transaction processing, while gaining memory/cache efficiency and vector processing. It cannot skip irrelevant blocks or compress, so it sits **between** pure row and pure column storage (p. 615).
- **Hybrid row/column stores** such as **SAP HANA** have a row store for transaction processing and a column store for analysis. Tuples are created in the row store and migrated to the column store when no longer likely to be accessed row-wise (p. 615).
- Alternatively, transactional data in a row store are copied periodically (e.g. daily) to a **data warehouse** that may use column storage (p. 615).
- **Sybase IQ** was an early column store; others include C-Store, Vertica, MonetDB and Vectorwise (p. 615).

### 13.7 Storage Organization in Main-Memory Databases

- Many organizational databases now fit in memory. Giving the buffer enough memory to hold the whole database avoids read I/O, though updated blocks must still be written for persistence. That alone performs much better than a partially buffered database (p. 615).
- Tailoring storage and data structures to full memory residency improves performance further. A **main-memory database** has all data in memory and is designed to exploit that; in particular, it **does away entirely with the buffer manager** (p. 616).
- **Record access** (p. 616):
  - Disk-based: record pointers are a **block identifier plus an offset or slot number**. Following one means checking whether the block is in the buffer (usually via an in-memory hash index), finding it in the buffer, or fetching it. This costs significant CPU cycles.
  - Main-memory: **direct pointers** to records in memory, so access is just a pointer traversal. This works as long as records **do not move**; loading into and evicting from the buffer is no longer a reason for movement.
- Slotted pages move records within a block as others are deleted or resized, so direct pointers are impossible there (one level of indirection through the header is needed), and block locking may be required so a record is not moved while read. To avoid this, many main-memory databases **allocate records directly** in memory and ensure records never move due to updates to other records (p. 616).
- Direct allocation risks **memory fragmentation** when variable-size records are inserted and deleted repeatedly. Remedies: suitably designed memory management, or periodic **compaction**, which moves records but can be done **without acquiring locks on blocks** (p. 616).
- **In-memory column storage**: a column's values can be contiguous, but appends would force reallocation. Instead, the logical array for a column is divided into multiple **physical arrays**, with an **indirection table** of pointers to them (Figure 13.16). To find the i-th element, the indirection table locates the physical array containing it, and an offset within that array is computed (pp. 616–617).
- Other main-memory optimizations appear in later chapters (p. 616).

### 13.8 Summary

- A file is logically a sequence of records mapped onto disk blocks. One approach stores records of only one fixed length per file; another accommodates multiple lengths. The **slotted-page** method is widely used for varying-length records within a block (p. 617).
- Data move between disk and memory in blocks, so assign records to blocks so that **a single block contains related records**. Since disk accesses are usually the bottleneck, careful assignment pays significant performance dividends (p. 617).
- The **data dictionary** (system catalog) holds metadata: relation names, attribute names and types, storage information, integrity constraints, and user information (p. 617).
- Keep as many blocks as possible in memory. The **buffer** is the part of main memory for copies of disk blocks; the **buffer manager** allocates it (p. 618).
- **Column-oriented storage** gives good performance for many data-warehousing applications (p. 618).

## Key terms

| Term | Meaning |
|---|---|
| Block | Fixed-length storage unit of a file; the unit of both storage allocation and data transfer, typically 4–8 KB (p. 588) |
| Record | Logical unit a file is a sequence of; mapped onto disk blocks (p. 588) |
| Fixed-length record | Record whose attributes are all allocated their maximum size; 53 bytes for `instructor` (p. 589) |
| File header | Bytes at the start of a file holding information about the file, e.g. the address of the first deleted record (pp. 590–591) |
| Free list | Linked list of deleted records, starting from the file header, used to reuse space on insert (p. 591) |
| Variable-length record | Record with variable-length fields, repeating fields, or one of multiple record types in a file (p. 592) |
| (offset, length) pair | Fixed-part representation of a variable-length attribute: where its data start in the record and how many bytes it has (p. 592) |
| Null bitmap | Bits indicating which attributes of a record are null (p. 593) |
| Slotted-page structure | Block layout with a header (entry count, end of free space, array of record locations and sizes), records packed from the end, free space in the middle (p. 593) |
| Page | Synonym for block in this context (p. 593, footnote 2) |
| Large object (blob/clob) | Data much larger than a block; stored separately with a logical pointer in the record (p. 594) |
| Heap file organization | Any record can be placed anywhere there is space; no ordering (pp. 595–596) |
| Free-space map | Array with one entry per block giving a fraction f such that at least f of the block is free (p. 596) |
| Second-level free-space map | Map with one entry per group of main entries, each holding the group's maximum (p. 596) |
| Sequential file | File designed for processing records in sorted search-key order, chained by pointers and stored physically close to that order (p. 597) |
| Search key | Any attribute or set of attributes used to order records; need not be a primary key or superkey (p. 597) |
| Overflow block | Block that receives inserted records when the predecessor's block has no free record (pp. 597–598) |
| Reorganization | Rewriting a sequential file back into physical search-key order (p. 598) |
| Multitable clustering file organization | Stores related records of two or more relations in each block (p. 600) |
| Cluster key | Attribute defining which records are stored together, e.g. `dept_name` (p. 600) |
| Table partitioning | Splitting a relation's records into smaller separately stored relations, typically by attribute value (p. 601) |
| Metadata | Data about data, e.g. relation schemas (p. 602) |
| Data dictionary / system catalog | Structure storing relational schemas and other metadata (p. 602) |
| Buffer | Part of main memory available for storing copies of disk blocks (p. 604) |
| Buffer manager | Subsystem responsible for allocating buffer space (p. 604) |
| Evict | Remove a block from the buffer to make room (p. 605) |
| Pin / unpin | Operations that prevent / re-allow eviction of a buffer block (p. 605) |
| Pin count | Per-block counter incremented by pin, decremented by unpin; eviction only at 0 (p. 605) |
| Shared / exclusive lock (on buffer) | Buffer-block locks: many readers share; one exclusive updater with no other locks (p. 606) |
| Forced output | Writing a block to disk to put certain on-disk data in a consistent state (p. 607) |
| LRU | Least recently used: replace the block referenced least recently (pp. 605, 607) |
| Toss-immediate | Free a block's buffer space as soon as its final tuple has been processed (p. 608) |
| MRU | Most recently used: replace the most recently used block (p. 608) |
| Log disk | Disk storing a sequential log of writes (block number and data) in the order performed (p. 610) |
| Journaling file system | File system that supports a log disk (or on-disk log) for quick crash recovery (p. 610) |
| Row-oriented storage / row store | All attributes of a tuple stored together in a record (pp. 611–612) |
| Column-oriented (columnar) storage / column store | Each attribute stored separately, successive tuples' values at successive positions (pp. 611–612) |
| Cache line | Consecutive bytes fetched together from memory into the CPU cache (p. 612) |
| Vector processing | Applying one CPU operation in parallel to many array elements (p. 612) |
| ORC / Parquet | Columnar file representations used in big-data processing (p. 613) |
| Stripe | ORC's columnar unit of several hundred MB of tuples (around 250 MB), with index data, row data and footer (p. 613) |
| Hybrid row/column store | System with a row store for transactions and a column store for analysis, migrating tuples between them (e.g. SAP HANA) (p. 615) |
| Main-memory database | Database where all data reside in memory, designed to exploit that; no buffer manager (p. 616) |
| Indirection table | Table of pointers to the physical arrays that make up a logical in-memory column (p. 616) |
| Storage class memory | Non-volatile memory with direct byte or cache-line access, under development (p. 588) |

## Highlights — must know

### The two record-placement assumptions (p. 588)

1. No record is larger than a block (large objects are stored separately).
2. Each record is entirely contained in a single block.

Records per block for fixed-length records: block size divided by record size, **discarding the fractional part**, i.e. ⌊block size / record size⌋. The remainder of each block is unused (p. 590).

### Fixed-length instructor record (p. 589)

| Attribute | Declared type | Bytes allocated |
|---|---|---|
| ID | varchar(5) | 5 |
| name | varchar(20) | 20 |
| dept_name | varchar(20) | 20 |
| salary | numeric(8,2) | 8 |
| **Total** | | **53** |

Assumptions: 1 byte per character, 8 bytes for `numeric (8,2)`, maximum length allocated for each varchar.

### Deletion strategies for fixed-length records (pp. 590–591)

| Strategy | Figure | Cost / problem |
|---|---|---|
| Move every following record up one slot | 13.2 | Moves a large number of records |
| Move the final record into the hole | 13.3 | Still extra block accesses |
| Leave the hole, chain it into a **free list** from the file header | 13.4 | Chosen approach; insert reuses the head of the list, else appends at end of file |

A plain deletion marker is not enough, because free slots would be hard to find on insert (p. 590).

### Variable-length record layout, Figure 13.5 (pp. 592–593)

Instructor record (10101, Srinivasan, Comp. Sci., 65000). Offset and length are 2 bytes each; `salary` is 8 bytes; strings use one byte per character.

| Bytes | Content | Meaning |
|---|---|---|
| 0–3 | 21, 5 | `ID`: starts at byte 21, length 5 |
| 4–7 | 26, 10 | `name`: starts at byte 26, length 10 |
| 8–11 | 36, 10 | `dept_name`: starts at byte 36, length 10 |
| 12–19 | 65000 | `salary`, fixed 8 bytes |
| 20 | null bitmap | 1 byte (4 attributes); bit 4 set ⇒ salary null, bytes 12–19 ignored |
| 21–25 | 10101 | `ID` value |
| 26–35 | Srinivasan | `name` value |
| 36–45 | Comp. Sci. | `dept_name` value |

The fixed part (bytes 0–20) has the same structure for every `instructor` record. Variant: bitmap first, nothing at all stored for null attributes; saves space, costs extraction work; useful for many mostly-null fields (p. 593).

### Slotted-page structure (pp. 593–594)

- Header: **number of entries**, **end of free space**, array of **(location, size)** per record.
- Records packed from the **end** of the block; free space contiguous between the last header entry and the first record.
- Insert: allocate at the end of free space, add a header entry.
- Delete: mark the entry deleted (size −1), move the records before it to close the gap, update end of free space.
- External pointers point to the **header entry**, never directly to the record. This indirection is what allows records to move inside the block.

### File organizations (pp. 595–602)

| Organization | Placement | Insert | Main cost / issue |
|---|---|---|---|
| Heap | Anywhere with space; record usually not moved | Find a block via the free-space map, else allocate a new block | Locating free space; no order |
| Sequential | Physically in search-key order, plus pointer chain | Free slot in predecessor's block, else overflow block; fix pointers | Order degrades; costly reorganization at low load |
| Multitable clustering | Related records of several relations in one block, by cluster key | Near the matching cluster-key group | Speeds joins on the cluster key; scans of one relation read more blocks |
| Partitioning | Relation split into smaller relations by attribute value | Into the matching partition | Optimizer reads only needed partitions; smaller free-space search; partitions on different devices |
| B+-tree / hash | Chapter 14 (§14.4.1, §14.5) | | |

### Free-space map worked example (pp. 596–597)

16 blocks, 3 bits per entry; divide by 8 to get the free fraction of block i:

```text
block:   0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15
entry:   4  2  1  4  7  3  6  5  1  2  0  1  1  0  5  6
```

A value of 7 means at least 7/8 of the block is free.

Second-level map, 1 entry per 4 main entries, each the **maximum** of its group:

```text
group (blocks):  0–3   4–7   8–11  12–15
max entry:        4     7     2     6
```

(max(4,2,1,4) = 4, max(7,3,6,5) = 7, max(1,2,0,1) = 2, max(1,0,5,6) = 6.)

- Search the second level first; a matching entry guarantees a suitable block in its group, because the entry is a maximum.
- With 1 entry per 100 main entries, the second-level scan takes 1/100th of the time. More levels work the same way.
- PostgreSQL: 1-byte entries, divide by 256.
- The map is written periodically, so it can be stale: a false "free" is caught on fetch and the search continues; a false "full" only wastes space; periodic rescans recompute it.

### Sequential-file insertion rules (pp. 597–598)

1. Locate the record that precedes the new one in search-key order.
2. If there is a free record in that same block, insert there; otherwise insert into an overflow block. Either way, adjust pointers to keep the search-key chain.

Example: (32222, Verdi, Music, 48000) goes to an overflow block (Figure 13.8). Reorganize when physical order has drifted too far. If inserts are rare, keep the file sorted and drop the pointer field.

### Buffer manager essentials (pp. 604–607)

- On request: return the address if buffered; otherwise evict a block (write back **only if modified**), read the requested block, return its address.
- **Pinned** blocks are never evicted. Pin count: pin +1, unpin −1, evict only at 0. Pinning everything halts the database.
- Buffer lock protocol: **pin → lock → access → unlock → unpin**. Shared lock to read, exclusive to update; exclusive requires no other lock; pending requests wait for earlier locks.
- Writing a block to disk requires a **shared lock** on it, so it is not written mid-update.
- **Forced output** plus logging ensures committed updates survive a crash.
- The buffer manager needs the recovery subsystem's permission before writing a modified block; recovery may require other blocks to be force-output first.

### Replacement policies and the nested-loop join (pp. 607–609)

```text
for each tuple i of instructor do
   for each tuple d of department do
      if i[dept_name] = d[dept_name]
      then begin
               let x be a tuple defined as follows:
               x[ID] := i[ID]
               x[dept_name] := i[dept_name]
               x[name] := i[name]
               x[salary] := i[salary]
               x[building] := d[building]
               x[budget] := d[budget]
               include tuple x as part of result of instructor ⋈ department
           end
   end
end
```

(Figure 13.13, p. 608.)

| Relation | Access pattern | Best policy |
|---|---|---|
| `instructor` (outer) | Each tuple used once; a finished block is never needed again | **Toss-immediate** |
| `department` (inner) | Every block scanned once per outer tuple; the LRU block is the next needed | **MRU**, with the current block pinned until its last tuple is processed |

Also: keep **data-dictionary** blocks and **index** blocks in memory where possible; prefer blocks of non-delayed requests; obey recovery constraints. No single strategy is best, and many systems still use LRU (p. 609).

### Column-oriented storage (pp. 611–615)

| Benefits (analytics) | Drawbacks (transactions) |
|---|---|
| Reduced I/O | Cost of tuple reconstruction |
| Improved CPU cache performance | Cost of tuple deletion and update |
| Improved compression | Cost of decompression |
| Vector processing | |

- Random access in compressed columns: restart compression every 10,000 values (say); value i is found from group ⌊i/10000⌋ (p. 613).
- ORC: file of stripes (~250 MB), each with index data, row data (column after column, compressed), stripe footer; file footer at the end (pp. 613–614).
- Middle ground: column groups; row-store decomposition into (ID, name), (ID, dept_name), (ID, salary); columnar layout within a block without compression; hybrid row/column stores such as SAP HANA (pp. 614–615).

### Main-memory databases (pp. 615–617)

- No buffer manager. Direct in-memory record pointers instead of (block id, slot) plus buffer lookup.
- Records are allocated directly and never moved by updates to other records; fragmentation is handled by memory management or lock-free compaction.
- In-memory columns: logical array split into physical arrays reached through an indirection table.

## Illustrations

Fixed-length file and its free list after deleting records 1, 4 and 6 (Figure 13.4, p. 591). The extraction does not preserve the arrows; the chain below follows the text's description (header → first deleted record → next → …):

```text
 header ──┐
          │
record 0  │  10101  Srinivasan  Comp. Sci.  65000
record 1 ◄┘  [free] ──┐
record 2     15151  Mozart      Music       40000
record 3     22222  Einstein    Physics     95000
record 4 ◄────────────┘ [free] ──┐
record 5     33456  Gold        Physics     87000
record 6 ◄───────────────────────┘ [free] ── (end)
record 7     58583  Califieri   History     62000
record 8     76543  Singh       Finance     80000
record 9     76766  Crick       Biology     72000
record 10    83821  Brandt      Comp. Sci.  92000
record 11    98345  Kim         Elec. Eng.  80000
```

Variable-length record (Figure 13.5, p. 592):

```text
 Bytes 0      4      8      12           20  21     26           36          45
       +------+------+------+------------+---+------+------------+-----------+
       |21, 5 |26,10 |36,10 |   65000    |bmp| 10101| Srinivasan | Comp. Sci.|
       +------+------+------+------------+---+------+------------+-----------+
        ID     name   dept    salary      null  variable-length data
        (off,len) pairs       (8 bytes)   bitmap
       \__________ fixed-length part ___________/
```

Slotted page (Figure 13.6, p. 593):

```text
+-----------------------------------------------------------------------+
| Block header                    |                  |     Records       |
| #entries | end of free space    |                  |                   |
| [loc,size][loc,size][loc,size]  |   Free Space     | R3 | R2 |   R1    |
+-----------------------------------------------------------------------+
   entries grow  ──►                                 ◄── records grow
                                  ^
                                  end of free space
pointers to records point at header entries, not at the records
```

Sequential file with an overflow block after inserting Verdi (Figures 13.7–13.8, pp. 598–599). Arrows show the search-key chain implied by the insertion rules:

```text
main blocks                                         overflow block
10101  Srinivasan  Comp. Sci.  65000
12121  Wu          Finance     90000
15151  Mozart      Music       40000
22222  Einstein    Physics     95000  ──────────►  32222  Verdi  Music  48000
32343  El Said     History     60000  ◄─────────────────────────┘
33456  Gold        Physics     87000
45565  Katz        Comp. Sci.  75000
58583  Califieri   History     62000
76543  Singh       Finance     80000
76766  Crick       Biology     72000
83821  Brandt      Comp. Sci.  92000
98345  Kim         Elec. Eng.  80000
```

Multitable clustering on `dept_name` (Figure 13.11, p. 600):

```text
+------------------------------------------------------+
| Comp. Sci.  Taylor      100000                       |  department
| 10101       Srinivasan  Comp. Sci.   65000           |  instructor
| 45565       Katz        Comp. Sci.   75000           |  instructor
| 83821       Brandt      Comp. Sci.   92000           |  instructor
| Physics     Watson      70000                        |  department
| 33456       Gold        Physics      87000           |  instructor
+------------------------------------------------------+
(each record also carries an identifier of its relation, not shown)
```

Toy data dictionary (Figure 13.12, p. 603):

```text
Relation_metadata(relation_name, number_of_attributes, storage_organization, location)
Attribute_metadata(relation_name, attribute_name, domain_type, position, length)
User_metadata(user_name, encrypted_password, group)
Index_metadata(index_name, relation_name, index_type, index_attributes)
View_metadata(view_name, definition)
```

Buffer request flow (pp. 604–605):

```text
request(block B)
   │
   ├── B in buffer? ── yes ──► return address of B
   │
   no
   ▼
choose victim V (unpinned, pin count = 0) by replacement policy
   │
   ├── V modified since last write? ── yes ──► write V to disk
   ▼
read B from disk into V's frame ──► return address of B
```

Row vs column layout for `instructor` (Figure 13.14, p. 611):

```text
row store (one record per tuple):
[10101|Srinivasan|Comp. Sci.|65000][12121|Wu|Finance|90000][15151|Mozart|Music|40000] ...

column store (one file per attribute, each compressed):
ID:        10101, 12121, 15151, 22222, 32343, 33456, 45565, 58583, ...
name:      Srinivasan, Wu, Mozart, Einstein, El Said, Gold, Katz, Califieri, ...
dept_name: Comp. Sci., Finance, Music, Physics, History, Physics, Comp. Sci., ...
salary:    65000, 90000, 40000, 95000, 60000, 87000, 75000, 62000, ...
```

ORC file format (Figure 13.15, p. 614):

```text
+----------------+
| Stripe 1       |     Index Data ──► Col1 Index | Col2 Index | ... | Col5 Index
|   Index Data   |
|   Row Data     |     Row Data   ──► Col1 Data  | Col2 Data  | ... | Col5 Data
|   Stripe Footer|
+----------------+
| Stripe 2       |
|   Index Data   |
|   Row Data     |
|   Stripe Footer|
+----------------+
|   ...          |
| Stripe n       |
+----------------+
| File Footer    |
+----------------+
```

In-memory columnar representation (Figure 13.16, p. 617):

```text
Indirection Table           physical arrays
+---------+
|  ptr 0  | ──────────────► [Col1 Data][Col2 Data][Col3 Data][Col4 Data][Col5 Data]
|  ptr 1  | ──────────────► [Col1 Data][Col2 Data][Col3 Data][Col4 Data][Col5 Data]
|  ptr 2  | ──────────────► [Col1 Data][Col2 Data][Col3 Data][Col4 Data][Col5 Data]
+---------+
element i: indirection table → physical array holding i → offset within it
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 13 | Elmasri & Navathe [Ch 16](../course_book/ch16-disk-storage-file-structures-hashing.md) |
|---|---|---|
| Disk hardware, cost model, RAID | Not here (Silberschatz Ch 12) | §16.2 and §16.10: seek, rotational delay, transfer time; RAID levels |
| Records per block | "Divide block size by record size, discard the fractional part" (p. 590); no named formula | §16.4.3: **blocking factor** bfr = ⌊B/R⌋, unused space B − bfr·R, blocks b = ⌈r/bfr⌉ |
| Spanned vs unspanned | Only unspanned: records entirely in one block, none larger than a block; large objects stored separately (p. 588) | §16.4.3: names both **spanned** (pointer to the rest in another block, mandatory when R > B) and **unspanned** |
| Variable-length fields | (offset, length) in a fixed-length prefix plus a **null bitmap** (pp. 592–593) | §16.4.2: separator characters, length prefix, `<field-type, field-value>` pairs, record type indicator |
| Records within a block | **Slotted-page** structure with header indirection (p. 593) | Not in the book's chapter; the course's slotted-page formula is in the IV1351 notes of the Ch 16 summary |
| Deletion in fixed-length files | Move records, or **free list** from the file header (pp. 590–591) | Deletion marker plus periodic reorganization; free slots can be reused with extra bookkeeping (§16.6) |
| Heap file | "Heap file organization": record anywhere with space, located by a **free-space map** (two levels, PostgreSQL detail) (p. 596) | §16.6 "files of **unordered** records (heap or pile file)": append at the end, linear search b/2 blocks |
| Sorted file | "Sequential file": search key need not be a key; pointer chain, **overflow blocks**, reorganization (pp. 597–598) | §16.7 "files of **ordered** records": ordering field/key, binary search log2(b), separate overflow (**transaction**) file merged with the **master** file |
| Records of several relations | **Multitable clustering** file, cluster key, Oracle `create cluster` (pp. 598–601) | §16.9.1 **mixed records** file with a record type field; presented for object and legacy systems |
| Partitioning | §13.3.4, by attribute value (p. 601) | Not in Ch 16 |
| Catalog | §13.4: catalog relations, non-normalized, cached at startup | Not in Ch 16 |
| Buffer manager | Pin count, **shared/exclusive buffer locks**, output and **forced output** (pp. 604–607) | §16.3.1: pin-count and **dirty bit**, request algorithm, double buffering |
| Replacement policies | LRU, **toss-immediate**, MRU, with the nested-loop join argument; dictionary and index blocks kept (pp. 607–609) | §16.3.2: LRU, **clock**, **FIFO**, MRU; force-writing of log records |
| Write reordering | §13.5.3: log disk and journaling file systems | §16.2.2 lists log disks as an efficiency technique |
| Column stores | §13.6: benefits, drawbacks, ORC/Parquet, hybrids | §16.9.2 only mentions column-based storage, deferred to Ch 17 |
| Main-memory DBs | §13.7: no buffer manager, direct pointers, indirection table | §16.1.1: brief mention (whole database in memory with disk backup) |
| Hashing file organization | Deferred to Ch 14 §14.5 | §16.8: internal, external, extendible, dynamic and linear hashing |

Terminology to keep straight: Silberschatz says **heap** and **sequential** file organization where E&N says **unordered (heap)** and **ordered (sorted)** files; Silberschatz's **search key** corresponds to E&N's **ordering field**; Silberschatz's **multitable clustering** is close to E&N's **mixed file**, while E&N's "clustered file" (§16.7) means a file ordered on a non-key field. Silberschatz is the better source for slotted pages, the null bitmap, free-space maps, buffer locks, column stores and main-memory layout; E&N is the source for the blocking-factor arithmetic, the disk cost model, the clock and FIFO policies, and hashing.

## Common pitfalls

- **Rounding records per block up.** Records may not cross blocks, so take the floor; the leftover bytes stay unused (p. 590).
- **Thinking a deletion marker alone is enough.** It leaves free slots hard to find on insert; the free list fixes that (p. 590).
- **Pointing directly at records in a slotted page.** External pointers must go to the header entry, or records could not be moved within the block (p. 594).
- **Moving the wrong records on slotted-page delete.** The records *before* the deleted one (toward the start of free space) are shifted, since records grow from the end of the block (pp. 593–594).
- **Reading a free-space map entry as "exactly f free".** It means *at least* f free (p. 596).
- **Treating the second-level map as an average.** It stores the maximum, which is why a suitable block is guaranteed in its group (pp. 596–597).
- **Assuming the free-space map is always accurate.** It is written periodically and can be stale in both directions (p. 597).
- **Requiring the search key to be a key.** It need not be a primary key or even a superkey (p. 597).
- **Believing multitable clustering is free.** It speeds the clustered join but makes a scan of one relation read more blocks; pointer chains do not reduce that (p. 601).
- **Confusing multitable clustering with a cluster of machines** (p. 600, footnote 6).
- **Assuming LRU is always good.** For the inner relation of a nested-loop join, LRU evicts exactly the block needed next; MRU is optimal there (p. 608).
- **Forgetting to pin under MRU.** The block being processed must be pinned, or MRU would evict it immediately (p. 609).
- **Confusing pins with locks.** A pin prevents eviction; buffer locks prevent concurrent read/update. Pin first, lock second; unlock before unpinning (pp. 605–606).
- **Thinking buffer locks give transaction isolation.** They make buffer access safe but are not sufficient for concurrency control (p. 606).
- **Writing a modified block whenever convenient.** Writing requires a shared lock and, under recovery constraints, permission from the recovery subsystem (pp. 607, 609).
- **Recommending a column store for OLTP.** Tuple reconstruction, updates/deletes and decompression make it unsuitable for transaction processing (pp. 612–613).
- **Assuming a main-memory database is just a big buffer.** It removes the buffer manager and changes record allocation and pointers (p. 616).

## Self-check

1. Why is the fixed-length `instructor` record 53 bytes, and what two problems arise when records are simply stored back to back?
2. Describe how the free list is used on insertion and why a deletion marker alone is not enough.
3. In Figure 13.5, what do the first 12 bytes contain, where is the null bitmap, and what does setting its fourth bit mean?
4. What does the slotted-page header contain, and why must pointers refer to header entries?
5. Using the free-space map `4 2 1 4 7 3 6 5 1 2 0 1 1 0 5 6` (3 bits, divide by 8), derive the second-level map with one entry per 4 entries and explain why a match there guarantees a suitable block.
6. State the two insertion rules of a sequential file and what happens to the file over time.
7. What query does multitable clustering of `department` and `instructor` on `dept_name` speed up, and what query does it slow down?
8. In the nested-loop join of Figure 13.13, which replacement strategy suits each relation and why?
9. Give the rules for pinning and for shared/exclusive buffer locks, including their order.
10. List the four benefits and three drawbacks of column-oriented storage, and say how ORC lets a query skip data.

<details><summary>Answers</summary>

1. ID 5 + name 20 + dept_name 20 bytes (maximum varchar lengths at 1 byte per character) plus 8 bytes for `numeric (8,2)` = 53. Unless the block size is a multiple of 53, some records cross block boundaries and need two block accesses; and deletion is hard because the hole must be filled or marked (pp. 589–590).
2. The file header holds the address of the first deleted record, which holds the address of the next, forming the free list. An insert uses the record the header points to and moves the header to the next one; if the list is empty, the record goes at the end of the file. A marker alone makes free space hard to find at insert time (pp. 590–591).
3. Bytes 0–11 hold (offset, length) pairs: (21, 5) for ID, (26, 10) for name, (36, 10) for dept_name. Bytes 12–19 hold salary 65000. Byte 20 is the null bitmap. Setting the fourth bit means salary is null and bytes 12–19 are ignored (pp. 592–593).
4. The number of record entries, the end of free space, and an array with the location and size of each record. Records are moved within the block on deletion or resizing to keep free space contiguous, so outside pointers must go through the header entry, which is updated when the record moves (pp. 593–594).
5. Groups of four: max(4,2,1,4) = 4, max(7,3,6,5) = 7, max(1,2,0,1) = 2, max(1,0,5,6) = 6, giving `4 7 2 6`. Each entry is the maximum of its group, so if it shows enough free space, at least one block in the group has that much (pp. 596–597).
6. Locate the record preceding the new one in search-key order; if that block has a free record, insert there, otherwise in an overflow block; adjust the pointer chain either way. Over time physical order and search-key order diverge, sequential processing slows, and the file must be reorganized at low load (pp. 597–598).
7. It speeds up `select dept_name, building, budget, ID, name, salary from department natural join instructor;` because each department's block also holds its instructors. It slows `select * from department;` because department records are spread over more blocks (pp. 599–601).
8. `instructor` (outer): toss-immediate, because a finished block is never needed again. `department` (inner): MRU, because each block is not needed again until all other department blocks have been scanned, so the least recently used block is the next one needed. The current department block must be pinned (pp. 608–609).
9. Pin before any operation; the pin count must be 0 for eviction. Lock after pinning and release before unpinning. Shared lock to read, exclusive lock to update. Any number of shared locks may coexist; an exclusive lock is granted only when no other lock is held; conflicting requests wait until earlier locks are released (pp. 605–606).
10. Benefits: reduced I/O, improved CPU cache performance, improved compression, vector processing. Drawbacks: cost of tuple reconstruction, of tuple deletion and update, and of decompression. ORC stripes have index data storing, per attribute, the start of each group of about 10,000 values, so queries can start decompression mid-stripe and skip groups that cannot satisfy their selections (pp. 611–614).

</details>
