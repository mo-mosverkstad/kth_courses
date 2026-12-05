# Chapter 16 — Disk Storage, Basic File Structures, Hashing, and Modern Storage Architectures

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 7: File Structures, Hashing, Indexing, and Physical Database Design · pp. 541–600
> **IV1351 relevance:** Core for Lecture 5 (Storage) and Quiz 3 (disk cost model, RAID, buffer management, records per block); Section 16.8 hashing is read for Lecture 7 (Indexing) and Quiz 5 (extendible hashing).

## At a glance

- Databases are stored physically as files of records on disk. This chapter covers the physical level of the three-schema architecture: storage devices, how records are laid out in blocks, and the primary file organizations that decide where records go (p. 541).
- The block is the unit of transfer between disk and memory. Locating a block costs seek time + rotational delay + block transfer time, measured in milliseconds, so disk access is the main bottleneck. The goal of every file structure is to minimise block transfers and to place related data on contiguous blocks (p. 552).
- A buffer manager holds disk pages in a buffer pool, tracks a pin-count and dirty bit per page, and uses a replacement policy (LRU, clock, FIFO, MRU) when it needs a free buffer (pp. 557–560).
- Three primary file organizations: heap (cheap insert, linear search), sorted (binary search on the ordering key, expensive insert), and hashed (about one block access for equality search on the hash field). Extendible, dynamic and linear hashing let a hashed file grow and shrink (pp. 567–582).
- RAID uses striping for performance and mirroring or parity for reliability; levels 0–6 combine these differently (pp. 584–588).
- Modern enterprise storage: SAN, NAS, iSCSI and related IP protocols, automated storage tiering, and object-based storage (pp. 588–592).

## Section by section

### 16.1 Introduction

- Storage media form a hierarchy (p. 542):
  - Primary storage: operated on directly by the CPU (cache, main memory). Fast, limited capacity, contents lost on power failure or crash.
  - Secondary storage: magnetic disks, and increasingly flash memory used as a solid-state drive (SSD). Online storage of enterprise databases.
  - Tertiary storage: optical disks and tapes, removable, offline, used for archiving. Larger, cheaper, slower.
- Data in secondary or tertiary storage cannot be processed directly by the CPU; it must first be copied into primary storage (p. 542).

#### 16.1.1 Memory Hierarchies and Storage Devices

- Cache is static RAM; main memory is DRAM, which is cheap but volatile and slower than static RAM (p. 543).
- Volatile memory loses its contents on power outage; nonvolatile memory does not (p. 543, footnote 2).
- Main memory databases keep the whole database in memory with a disk backup; used in real-time applications such as telephone switching (p. 543).
- Flash memory sits between DRAM and disk, is nonvolatile, uses EEPROM, and must erase and rewrite a whole block at once. NAND and NOR variants (pp. 543–544).
- Optical drives (CD, DVD, Blu-ray, WORM disks) and optical jukeboxes are declining as tertiary storage; tapes and tape jukeboxes are used for archiving and backup (p. 544).
- Table 16.1 (p. 545) summarises the hierarchy. Selected access times: main memory 30 ns, SSD 50 μs, magnetic disk 10 ms, optical 180 ms, tape 10–80 s.

#### 16.1.2 Storage Organization of Databases

- Persistent data lives for long periods; transient data only during program execution (p. 545).
- Databases are kept on disk because they are too large for main memory, disk is nonvolatile, and disk storage costs an order of magnitude less per unit (p. 545).
- Physical database design means choosing the data organization technique that best fits the application from the options the DBMS offers (p. 546).
- Primary file organizations decide how records are physically placed: heap (unordered), sorted (sequential, on a sort key), hashed (hash function on a hash key), and tree structures such as B-trees. A secondary organization or auxiliary access structure (usually an index, Chapter 17) gives access on other fields (p. 546).

### 16.2 Secondary Storage Devices

#### 16.2.1 Hardware Description of Disk Devices

- A disk surface stores data in concentric circles called tracks. In a disk pack, tracks with the same diameter on all surfaces form a cylinder; data on one cylinder is retrieved much faster than data spread across cylinders (p. 547).
- Tracks are divided into sectors, hard-coded on the surface. Zone bit recording (ZBR) lets a range of cylinders share the same number of sectors per track. A common sector size is 512 bytes (pp. 547–549).
- The operating system divides tracks into equal-sized blocks (pages) during formatting. Block size is fixed at initialization, typically 512 to 8192 bytes. Blocks are separated by interblock gaps holding control information (pp. 549–550).
- A block's hardware address is (cylinder, track/surface, block number); modern drives also accept a single logical block address (LBA) from 0 to n (p. 550).
- A buffer is a contiguous reserved area in main storage that holds one block. Several contiguous blocks transferred as a unit form a cluster (pp. 550–551).
- The read/write head sits on an arm; all arms move in unison via an actuator. Drives rotate at a constant 5,400–15,000 rpm. Fixed-head disks avoid arm movement but are expensive and rare (p. 551).
- Interfaces: SCSI, SATA (now also NL-SAS), SAS. SAS is considered superior to SATA on IOPS per price (p. 551).
- Cost of locating and transferring a block (p. 552):
  - Seek time: move the head to the right track, 5–10 ms on desktops, 3–8 ms on servers.
  - Rotational delay (latency): wait for the block to rotate under the head. At 15,000 rpm one rotation is 4 ms, average delay 2 ms; at 10,000 rpm the average is 3 ms.
  - Block transfer time: actually transfer the data.
- Seek and rotational delay are much larger than transfer time. Transferring consecutive blocks on the same track or cylinder pays seek and rotational delay only once; manufacturers give a bulk transfer rate for this case (p. 552).
- Locating and transferring one block takes 9–60 ms; for contiguous blocks, subsequent blocks take only 0.4–2 ms each (p. 552).

#### 16.2.2 Making Data Access More Efficient on Disk

The book lists six techniques (pp. 552–553):

1. Buffering of data in memory to absorb the CPU/disk speed difference.
2. Proper organization of data on disk: related data on contiguous blocks, contiguous cylinders for a relation.
3. Reading data ahead of request (rest of the track); good for sequential access, counterproductive for random reads.
4. Proper scheduling of I/O requests, e.g. the elevator algorithm, so the arm moves in one direction.
5. Log disks that take all writes sequentially, eliminating seek time.
6. SSDs or flash (or battery-backed DRAM) as a fast nonvolatile write buffer for recovery.

#### 16.2.3 Solid-State Device (SSD) Storage

- SSDs (flash storage; enterprise flash drives, EFDs) are a controller plus interconnected NAND flash cards, often in HDD form factors (pp. 553–554).
- No moving parts: rugged, silent, faster access and higher transfer rates. Any address is directly addressable, so contiguous placement is not required and reorganization is not needed (p. 554).
- Writes go to different NAND cells (wear-leveling) instead of overwriting in place. The main barrier is cost: about 70–80 cents/GB versus 15–20 cents/GB for HDD (p. 554).
- DRAM-based SSDs are faster (about 10 μs vs 100 μs) but need a battery or adapter (p. 554).

#### 16.2.4 Magnetic Tape Storage Devices

- Tapes are sequential access: to reach block n you scan the preceding n − 1 blocks. Disks are random access (pp. 554–555).
- Interblock (interrecord) gaps are large (0.6 inch = 960 to 3,750 bytes), so many records are grouped per block (p. 555).
- Main role: backup and archiving. LTO-6 cartridges hold 2.5 TB at 160 MB/s with about 80 s average seek (p. 555). Robotic tape libraries such as the SL8500 scale to exabytes (p. 556).

### 16.3 Buffering of Blocks

- With known block addresses, several buffers can be reserved so the CPU processes one buffer while an independent disk I/O processor fills another (p. 556).
- Interleaved concurrency (one CPU, processes take turns) vs parallel execution (separate I/O processor or several CPUs). Buffering is most useful in the parallel case (Figure 16.3, p. 556).
- Double buffering: while block i is processed in buffer A, block i+1 is read into buffer B, and so on. It allows continuous reading or writing of consecutive blocks, removing seek and rotational delay for all but the first block (Figure 16.4, p. 557).

#### 16.3.1 Buffer Management

- The buffer manager is the DBMS component that answers data requests, decides which buffer to use and which pages to replace. It views memory as a buffer pool of pages; pool size is a DBA parameter (p. 557).
- Two kinds: managing main memory directly (most RDBMSs), or allocating buffers in virtual memory and leaving residency to the OS (main memory DBs, some OODBMSs) (p. 558).
- Goals: maximise the probability that a requested page is in memory; when reading a new block, replace the page least likely to be needed soon (p. 558).
- Per-page information (p. 558):
  - Pin-count: number of current users of the page. Zero means unpinned. Incrementing it is pinning. A pinned block should not be written to disk.
  - Dirty bit: 0 initially, set to 1 when the page is updated.
- On a request (p. 558): if the page is in the pool, increment its pin-count and return it. Otherwise:
  a. choose a page to replace via the policy and increment its pin-count;
  b. if its dirty bit is on, write it to disk; otherwise no write is needed;
  c. read the requested page into the freed space;
  d. pass the page's memory address to the requester.
- If no unpinned page exists, the requester waits; the transaction may wait or even be aborted (p. 558).
- Over-allocating virtual memory causes thrashing (p. 558).

#### 16.3.2 Buffer Replacement Strategies

- LRU: evict the page not used (read or written) for the longest time; needs a table of access times (p. 559).
- Clock: round-robin LRU variant. Each buffer has a flag; it is set to 1 on load and on access. The hand rotates, resetting 1s to 0, and replaces the first buffer it finds with 0 (writing it first if dirty) (p. 559).
- FIFO: evict the page that has occupied its buffer longest; records load time only. Cheaper than LRU, but may evict a constantly used page such as an index root (p. 559).
- LRU and clock do poorly for sequential scans of files larger than the buffer. FIFO can be modified to keep pinned blocks (e.g. index root); clock can give important buffers values above 1 (p. 559).
- Force-writing: writing blocks to disk even when their space is not needed, typically for log records ahead of modified pages (p. 559).
- MRU suits cases where the most recently used block is not needed again until the rest of the relation is processed (pp. 559–560).

### 16.4 Placing File Records on Disk

#### 16.4.1 Records and Record Types

- A record is a collection of related data values (fields); a record type or record format is the set of field names and data types (p. 560).
- Typical sizes: integer 4 bytes, long integer 8, real 4, Boolean 1, date 10 (YYYY-MM-DD), fixed string of k characters k bytes (p. 560).
- BLOBs (images, video, audio, free text) are stored separately in a pool of blocks, with a pointer in the record; CLOB/text is the character variant (pp. 560–561).

#### 16.4.2 Files, Fixed-Length Records, and Variable-Length Records

- A file is a sequence of records. Fixed-length records all have the same size; variable-length records arise from variable-length fields, repeating fields (repeating groups), optional fields, or mixed files of different record types (p. 561).
- The fixed-length EMPLOYEE record of Figure 16.5(a) is 71 bytes; field start positions are known (p. 561).
- Variable records can be forced into a fixed format (NULLs, maximum repetitions), wasting space (p. 561).
- Formats for variable-length fields: separator characters (such as ?, %, $) that do not appear in values, or a length prefix. For sparse optional fields, store `<field-name, field-value>` or better `<field-type, field-value>` pairs (pp. 561–562).
- Repeating fields need one separator between values and one to end the field; mixed files need a record type indicator per record (pp. 562–563).

#### 16.4.3 Record Blocking and Spanned versus Unspanned Records

- Blocking factor and unused space for fixed-length records of size R in blocks of size B, B ≥ R (p. 563):

```
bfr = ⌊B / R⌋                 records per block
unused space = B − (bfr * R)  bytes per block
```

- Spanned: part of a record stored in one block and the rest in another, with a pointer at the end of the first block. Required when a record is larger than a block (p. 563).
- Unspanned: records do not cross block boundaries; used for fixed-length records with B > R because each record starts at a known position (p. 563).
- Variable-length records can be either; spanning reduces lost space when records are large. With spanning, bfr is the average records per block (pp. 563–564).
- Number of blocks for r records (p. 564):

```
b = ⌈r / bfr⌉
```

#### 16.4.4 Allocating File Blocks on Disk

- Contiguous allocation: consecutive disk blocks; fast whole-file reads with double buffering, hard to expand (p. 564).
- Linked allocation: each block points to the next; easy to expand, slow to read (p. 564).
- Clusters of consecutive blocks linked together (file segments, extents); indexed allocation via index blocks; and combinations (p. 564).

#### 16.4.5 File Headers

- The file header (file descriptor) holds block addresses and record format descriptions: field lengths and order, type codes, separators, record type codes (p. 564).
- Without the block address, search is a linear search through the file blocks. A good file organization locates the right block with minimal transfers (p. 564).

### 16.5 Operations on Files

- Retrieval operations do not change data; update operations insert, delete or modify. Both use a selection (filtering) condition (p. 564).
- A complex condition is decomposed into a simple condition used to locate records; each located record is then checked against the full condition (p. 565).
- Record-at-a-time operations: Open, Reset, Find (Locate), Read (Get), FindNext, Delete, Modify, Insert, Close; Scan combines Find, FindNext and Read. The current record is the record the file pointer refers to (pp. 565–566).
- Set-at-a-time operations: FindAll, Find n, FindOrdered, Reorganize (p. 566).
- File organization (how records and blocks are placed and linked) is distinct from access method (the group of operations applied to a file) (p. 566).
- Static files are rarely updated; dynamic files change often; read-only files cannot be updated by end users. A single organization often cannot serve all applications well, so the DBA chooses based on the expected mix of operations (pp. 566–567).

### 16.6 Files of Unordered Records (Heap Files)

- Records are appended at the end of the file: a heap or pile file (p. 567).
- Insert is efficient: copy the last block (address kept in the header) into a buffer, add the record, rewrite (p. 567).
- Search is a linear search: on average b/2 blocks if exactly one record matches; all b blocks if none or several match (pp. 567–568).
- Deletion leaves unused space, or uses a deletion marker; both need periodic reorganization to reclaim space. Free slots can also be reused for inserts with extra bookkeeping (p. 568).
- Modifying a variable-length record may need delete plus insert (p. 568).
- Ordered reading requires a sorted copy (external sorting, Chapter 18) (p. 568).
- Relative (direct) file: with fixed-length unspanned records and contiguous allocation, record i is in block ⌊i/bfr⌋ at position (i mod bfr) (p. 568).

### 16.7 Files of Ordered Records (Sorted Files)

- Records are physically ordered on an ordering field; if it is also a key, it is the ordering key (p. 568).
- Advantages: ordered reading needs no sort; the next record is usually in the same block; binary search on the ordering key; range conditions are efficient because matching records are contiguous (p. 570).
- Binary search on blocks (Algorithm 16.1) accesses about log2(b) blocks whether or not the record is found (p. 570).
- No advantage for searches on nonordering fields; those need a linear search or another sorted copy (pp. 570–571).
- Insertion is expensive: on average half the records move, so half the blocks are read and rewritten. Options: free space per block, or an unordered overflow (transaction) file next to the main (master) file, merged periodically during reorganization (p. 571).
- With overflow, search becomes more complex: binary search the main file, then linear search the overflow file if not found (p. 571).
- Modifying the ordering field means delete plus insert (p. 571).
- Ordered files are rarely used without a primary index (indexed-sequential file). If the ordering attribute is not a key, it is a clustered file (pp. 571–572).

### 16.8 Hashing Techniques

- A hash file uses a hash (randomizing) function h on the hash field (the hash key if it is a key) to compute the address of the block holding the record. The search condition must be an equality condition on that single field. Most records need one block access (p. 572).

#### 16.8.1 Internal Hashing

- For internal files: a hash table of M slots, 0 to M − 1, with `h(K) = K mod M` (p. 572).
- Strings are converted to integers via character codes (Algorithm 16.2(a)). Other functions: folding, e.g. 235469 → (235 + 964) mod 1000 = 199; and digit picking, e.g. SSN 301-67-8923 → 172 using the 3rd, 5th and 8th digits (p. 574).
- The hash field space is usually much larger than the address space, so collisions occur. Collision resolution methods (pp. 574–575):
  - Open addressing: probe subsequent positions until an empty one is found (Algorithm 16.2(b)).
  - Chaining: overflow positions plus a pointer field per slot, forming a linked list (Figure 16.8(b)).
  - Multiple hashing: apply a second (third…) hash function, then open addressing.
- Chaining has the simplest algorithms; deletion under open addressing is tricky (p. 575).
- Keep the table 70–90% full, i.e. r/M between 0.7 and 0.9. A prime M distributes well with mod; some functions need M a power of 2 (p. 575).

#### 16.8.2 External Hashing for Disk Files

- External hashing maps a key to a relative bucket number; a bucket is one block or a cluster of contiguous blocks. A table in the file header maps bucket numbers to block addresses (Figure 16.9, p. 575).
- Collisions are less severe because a bucket holds many records. A full bucket uses chaining: a pointer to a linked list of overflow records, using record pointers (block address + position) (Figure 16.10, pp. 575–576).
- Order-preserving hash functions exist, e.g. the leftmost three digits of an invoice number, or the identity function on dense employee numbers (p. 577).
- Static hashing fixes M buckets. With m records per bucket, at most m * M records fit. Far fewer wastes space; far more causes long overflow chains. Changing M requires a new hash function and redistribution (p. 577).
- Searching on a nonhash field is as expensive as for a heap file. Deletion can move an overflow record into the bucket; a free list tracks empty overflow positions. Modifying the hash field may move the record to another bucket (p. 577).

#### 16.8.3 Hashing Techniques That Allow Dynamic File Expansion

- The hash value is treated as a bit string; records are distributed among buckets by the leading bits (p. 578).
- Extendible hashing (Fagin 1979) (pp. 578–580):
  - A directory of 2^d bucket addresses; d is the global depth. The first (high-order) d bits of the hash value index the directory.
  - Several directory entries can share a bucket. Each bucket stores a local depth d′, the number of bits its contents are based on.
  - Overflow of a bucket with d′ < d: split it into two buckets with local depth d′ + 1; redistribute its records; repoint the directory entries. No directory change in size.
  - Overflow of a bucket with d′ = d: the directory doubles (d + 1), each old entry becomes two entries with the same pointer, then the bucket splits.
  - Halving happens if d > d′ for all buckets after deletions.
  - Most retrievals cost two block accesses: directory, then bucket.
  - Advantages: performance does not degrade as the file grows; no space reserved for growth; small directory; splits reorganize one bucket. Maximum directory size is 2^k for k-bit hash values.
- Dynamic hashing (Larson 1978) is the precursor: a tree-structured directory with internal nodes (left pointer for bit 0, right for bit 1) and leaf nodes pointing to buckets (Figure 16.12, p. 580).
- Linear hashing (Litwin 1980): no directory (pp. 580–582). Details in the Highlights.

### 16.9 Other Primary File Organizations

#### 16.9.1 Files of Mixed Records

- Relationships are usually logical references via connecting fields (e.g. foreign keys) between records in distinct files (pp. 582–583).
- Object DBMSs and legacy hierarchical/network systems may implement relationships physically, by clustering related records of different types in a mixed file or by pointers, e.g. a DEPARTMENT record followed by its STUDENT records (p. 583).
- Each record in a mixed file carries a record type field, usually first (p. 583).

#### 16.9.2 B-Trees and Other Data Structures as Primary Organization

- A B-tree can serve as the primary organization (covered in Section 17.3.1); any data structure adapted to disk characteristics can be used (p. 583).
- Column-based storage of data has been proposed as a primary storage method for relations; it is introduced in Chapter 17 (p. 583).

### 16.10 Parallelizing Disk Access Using RAID Technology

- RAID: redundant arrays of inexpensive (now independent) disks. Motivation: disk access times improve less than 10% per year and transfer rates about 20%, while memory and CPUs improve much faster (p. 584).
- Data striping spreads data transparently over several disks so they act as one large fast disk (p. 584):
  - Bit-level striping: bits of a byte go to different disks; every disk takes part in every access, so accesses per second stay the same but data per unit time grows (fourfold with four disks).
  - Block-level striping: block j goes to disk (j mod m) in an m-disk array; also gives load balancing.

#### 16.10.1 Improving Reliability with RAID

- An array of n disks is n times as likely to fail as one disk (p. 585).
- Redundancy costs extra write I/O, computation and capacity (p. 585).
- Mirroring (shadowing): write to two identical disks treated as one logical disk. Reads go to the disk with shorter queuing, seek and rotational delay; read request rate doubles, but transfer rate per read stays the same (p. 585).
- Alternative: store redundant information such as parity or Hamming codes. Parity acts like a sum; a lost disk is reconstructed by something like subtraction. Redundancy can be concentrated on a few disks or distributed uniformly; distribution balances load better (p. 586).

#### 16.10.2 Improving Performance with RAID

- With 8-bit bytes, bit-level striping over eight disks gives an eightfold transfer rate; in a four-disk array bit n goes to disk (n mod 4) (p. 586).
- Block-level striping lets independent small requests run in parallel on different disks (less queuing) and parallelizes large requests (shorter response) (p. 586).
- More disks means more potential performance but less reliability: 100 disks have 1/100th the reliability of one, so redundancy is needed (p. 586).

#### 16.10.3 RAID Organizations and Levels

- Levels differ in striping granularity and redundancy pattern. Levels 1–5 were the original proposal; 0 and 6 were added later (p. 586).
- Level details and usage are in the Highlights table. Level 1 is easiest to rebuild and is used for transaction logs; levels 3 and 5 suit large-volume storage; levels 0, 1 and 5 are most popular; 0+1 combines striping and mirroring with at least four disks (pp. 587–588).
- Nonstandard levels exist (RAID 1.5, 7, RAID-DP, RAID-Z, …) but are out of scope (p. 588).

### 16.11 Modern Storage Architectures

- SATA and SAS have almost replaced SCSI in laptops and small servers; Fibre Channel (FC) dominates data-center storage networks (p. 588).

#### 16.11.1 Storage Area Networks

- Managing storage can cost more than the server; procurement is only 10–15% of total storage management cost (p. 588).
- In a SAN, storage peripherals are nodes on a high-speed network and can be attached to and detached from servers flexibly. FC networks encapsulate SCSI, so SAN devices appear as SCSI devices (p. 588).
- Topologies: point-to-point FC, FC switches, FC hubs and switches (pp. 588–589).
- Claimed advantages: many-to-many connectivity, up to 10 km server–storage separation, nondisruptive addition of devices, high-speed replication (synchronous locally, asynchronous for disaster recovery). Problems: multi-vendor integration and evolving standards (p. 589).

#### 16.11.2 Network-Attached Storage

- NAS devices are servers that only add storage for file sharing, reachable anywhere on the LAN through a NAS box or NAS head; they replace traditional file servers (p. 589).
- They typically support RAID 0, 1 and 5 and offer built-in authentication and alerts (pp. 589–590).
- SAN vs NAS: SAN usually uses Fibre Channel on a private network and is block-oriented; NAS uses the existing public LAN (Ethernet) and provides a file system interface via CIFS or NFS (p. 590).

#### 16.11.3 iSCSI and Other Network-Based Storage Protocols

- iSCSI is a block-storage protocol carrying SCSI commands over IP; clients are initiators. No special FC cabling, works over LAN, WAN or Internet (p. 590).
- Flow: OS builds SCSI commands, encapsulates (and possibly encrypts) them into IP packets over Ethernet; the receiver unpacks them for the SCSI controller. It is bidirectional (p. 590).
- Mostly adopted by small and medium businesses; large enterprises have invested in FC SANs (p. 590).
- FCIP (Fibre Channel tunneling) carries FC over IP between distant FC SANs; FCoE is "iSCSI without the IP" over reliable 10 GbE (pp. 590–591).

#### 16.11.4 Automated Storage Tiering

- AST automatically moves data between tiers (SATA, SAS, SSD) by policy: hot data up to SSD, cold data down to cheap SATA. EMC FAST is an example (p. 591).

#### 16.11.5 Object-Based Storage

- Data is managed as objects with metadata and a unique global identifier instead of files of blocks; no low-level capacity or RAID decisions for the user (p. 591).
- Suited to massive unstructured data; used by Facebook, Spotify, Dropbox, AWS S3, Azure; OpenStack Swift's API is essentially HTTP GET and PUT (pp. 591–592).
- Object-level locking makes it unclear how well it suits high-throughput transaction processing, so it is not yet mainstream for enterprise databases (p. 592).

### 16.12 Summary

- Disk blocks are expensive to access because of seek, rotational delay and transfer time; double buffering helps for consecutive blocks; the buffer manager and replacement policies handle requests (p. 592).
- Records can be fixed or variable length, spanned or unspanned, single or mixed type; the file header describes formats and block addresses (p. 592).
- Unordered files: simple insert, linear search. Ordered files: fast ordered reads and binary search, expensive insert, overflow file. Hashing: fastest equality access on the hash key; extendible, dynamic and linear hashing for growing files (pp. 592–593).
- RAID, SAN, NAS, iSCSI, tiering and object storage are the modern enterprise storage developments (p. 593).

## Key terms

| Term | Meaning |
|---|---|
| Memory hierarchy | Storage levels from fast, expensive, small (cache, DRAM) to slow, cheap, large (disk, optical, tape) (p. 543) |
| Primary storage | Media the CPU operates on directly: cache and main memory (p. 542) |
| Secondary storage | Online nonvolatile storage, mainly magnetic disks and SSDs (p. 542) |
| Tertiary storage | Removable offline media, optical disks and tapes, for archiving (p. 542) |
| Volatile / nonvolatile | Volatile memory loses its contents on power loss; nonvolatile (disk, flash) does not (pp. 543, 545) |
| Track | One concentric circle of data on a disk surface (p. 547) |
| Cylinder | The tracks with the same diameter on all surfaces of a disk pack (p. 547) |
| Sector | Hard-coded subdivision of a track, commonly 512 bytes (pp. 547–549) |
| Block (page) | Equal-sized unit set at formatting, 512–8192 bytes; the unit of transfer between disk and memory (pp. 549–550) |
| Seek time | Time to move the head to the correct track; 3–8 ms on servers (p. 552) |
| Rotational delay (latency) | Wait for the block to rotate under the head; on average half a revolution (p. 552) |
| Block transfer time | Time to transfer the block's data once positioned (p. 552) |
| Bulk transfer rate | Rate for transferring consecutive blocks, where seek and rotation are paid only once (p. 552) |
| Double buffering | Filling one buffer while the CPU processes the other, for continuous reading of consecutive blocks (p. 557) |
| Buffer manager / buffer pool | DBMS component that decides which buffers hold which pages and what to replace; the pool is its set of page frames (p. 557) |
| Pin-count | Number of current users of a buffered page; 0 = unpinned; pinned pages should not be written out (p. 558) |
| Dirty bit | Set to 1 when a buffered page is updated; a dirty page must be written back before reuse (p. 558) |
| LRU / clock / FIFO / MRU | Replacement policies: least recently used; round-robin flag-based LRU variant; oldest loaded; most recently used (pp. 559–560) |
| Record, field, record type | A record is a collection of field values; the record type is the field names plus data types (p. 560) |
| Fixed- / variable-length records | All records of equal size vs differing sizes due to variable, repeating or optional fields, or mixed types (p. 561) |
| Separator character | Special character that terminates a variable-length field or record (p. 561) |
| Blocking factor (bfr) | Records per block, ⌊B/R⌋ for fixed-length unspanned records (p. 563) |
| Spanned / unspanned | Whether a record may cross a block boundary (with a pointer to the rest) or not (p. 563) |
| File header | Descriptor holding block addresses and record format information (p. 564) |
| Heap (pile) file | Unordered file; new records appended at the end (p. 567) |
| Ordered (sorted, sequential) file / ordering key | File physically sorted on an ordering field; ordering key if that field is a key (p. 568) |
| Overflow (transaction) file | Unordered file collecting inserts to a sorted master file until reorganization (p. 571) |
| Hash field / hash key | Field the hash function is applied to; called hash key if it is a key (p. 572) |
| Internal vs external hashing | Hash table in memory (slots) vs disk file hashed into buckets (pp. 572, 575) |
| Bucket | Target unit of external hashing: one block or a cluster of contiguous blocks (p. 575) |
| Collision resolution | Open addressing, chaining, or multiple hashing when a hash address is occupied (pp. 574–575) |
| Static vs dynamic hashing | Fixed number of buckets M vs schemes letting the bucket count change (extendible, dynamic, linear) (pp. 577–578) |
| Global depth d / local depth d′ | Number of hash bits indexing the directory (2^d entries) / number of bits a bucket's contents share (p. 578) |
| Linear hashing / split pointer n | Directory-free scheme that splits buckets in linear order; n marks the next bucket to split (pp. 580–581) |
| Striping / mirroring | Distributing bits or blocks across disks for parallelism / writing identical copies to two disks (pp. 584–585) |
| MTBF | Mean time between failures; for an array it falls in proportion to the number of disks (p. 585) |
| SAN / NAS / iSCSI | Storage on a dedicated high-speed (FC) network; file-serving storage appliance on the LAN; SCSI block protocol over IP (pp. 588–590) |
| Column-based storage | Storing relations by column as a primary storage method; detailed in Chapter 17 (p. 583) |

## Highlights — must know

### Cost of a block access

```
access time for one random block = seek time + rotational delay + block transfer time

average rotational delay = (time per revolution) / 2 = (60 / rpm) / 2 seconds
  15,000 rpm: 4 ms per rotation  ->  2 ms average delay     (p. 552)
  10,000 rpm: 6 ms per rotation  ->  3 ms average delay     (p. 552)

one random block:            9–60 ms
each further contiguous block: 0.4–2 ms                      (p. 552)
```

- Seek time (3–10 ms) and rotational delay dominate; transfer time is small. That is why the number of block accesses, not CPU work, is the cost measure for file structures (p. 552).
- Random access pays seek + rotation per block. Sequential access to consecutive blocks on the same track or cylinder pays them only for the first block, then runs at the bulk transfer rate (p. 552).
- Hence the basic goal of storage organization: place related information on contiguous blocks, use contiguous cylinders for a relation, read ahead, schedule I/O with the elevator algorithm (pp. 552–553). Contiguous allocation plus double buffering makes whole-file reads fast (p. 564).
- SSDs remove the mechanical delays, so contiguous placement is not needed there (p. 554).

### Buffer management

- Buffer pool of pages, managed by the buffer manager; each page has a pin-count and a dirty bit (pp. 557–558).
- Request handling: hit → increment pin-count; miss → pick a victim with the policy, write it back only if dirty, read the new page, return its address. If every page is pinned, the request waits or the transaction aborts (p. 558).
- Policies the book lists (pp. 559–560):

| Policy | Evicts | Bookkeeping | Weakness / note |
|---|---|---|---|
| LRU | Page unused for the longest time | Access time per page | Overhead; poor for sequential scans larger than the pool |
| Clock | First buffer with flag 0 as the hand rotates (1s are reset to 0 on the way) | One flag per buffer | Round-robin LRU approximation; important pages can get values > 1 |
| FIFO | Page loaded longest ago | Load time only | Can throw out a hot page such as an index root; can be modified to keep pinned blocks |
| MRU | Most recently used page | Access time | Good when the most recent block is not needed until the rest of the relation is processed |

### Records and blocking

```
bfr    = ⌊B / R⌋              (fixed-length, unspanned; B ≥ R)          (p. 563)
unused = B − bfr * R          bytes wasted per block                    (p. 563)
b      = ⌈r / bfr⌉            blocks for r records                      (p. 564)
record i (relative file): block ⌊i / bfr⌋, slot (i mod bfr)             (p. 568)
```

- Illustration using the book's 71-byte EMPLOYEE record (p. 561) with an assumed B = 512 bytes: bfr = ⌊512/71⌋ = 7, unused = 512 − 497 = 15 bytes per block; 30,000 records need ⌈30000/7⌉ = 4286 blocks.
- Spanned organization stores the remainder of a record in another block with a block pointer P at the end of the first block. Mandatory when R > B; for variable-length records, bfr becomes an average (pp. 563–564).

### File organizations compared

Table 16.3 (p. 572), average blocks to access a specific record in a file of b blocks:

| Organization | Access/search method | Average blocks |
|---|---|---|
| Heap (unordered) | Sequential scan (linear search) | b/2 |
| Ordered | Sequential scan | b/2 |
| Ordered | Binary search | log2 b |

Wider comparison drawn from Sections 16.6–16.8:

| | Heap | Sorted | Hashed (external, static) |
|---|---|---|---|
| Insert | Cheap: append to last block (p. 567) | Expensive: half the blocks rewritten on average; overflow file helps (p. 571) | Hash to bucket; overflow chain if full (p. 575) |
| Equality search on key | b/2 average, b if not found (p. 568) | ⌈log2 b⌉ with binary search (p. 570) | Usually 1 block, plus overflow chain (p. 572) |
| Range search on key | Full scan | Efficient, records contiguous (p. 570) | No help unless order-preserving (p. 577) |
| Search on other field | Linear | Linear (p. 571) | Linear, as heap (p. 577) |
| Deletion | Deletion marker + periodic reorganization (p. 568) | Deletion marker + reorganization (p. 571) | Remove; pull up an overflow record (p. 577) |

### Hashing

Internal hashing with the mod function, and load guidance (pp. 572, 575):

```
h(K) = K mod M               M slots/buckets, address 0 .. M−1
target load: 0.7 ≤ r / M ≤ 0.9, M preferably prime
```

External hashing example from Figure 16.10 (p. 576), consistent with h(K) = K mod 10:

```
Bucket 0: 340, 460
Bucket 1: 321, 761, 91   -> overflow: 981
Bucket 2: 22, 72, 522    -> overflow: 182 -> 652
...
Bucket 9: 399, 89
```

- Static hashing's problem: capacity is fixed at m * M records. Too few records waste space; too many create long overflow chains and slow retrieval; fixing it needs a new M, a new function and full redistribution (p. 577).

Extendible hashing (pp. 578–580):

```
directory size = 2^d           (d = global depth)
directory index = first d bits of h(K)
bucket local depth d′ ≤ d;  2^(d − d′) directory entries point to it
lookup = 2 block accesses (directory, bucket)
```

- Insert into a full bucket with d′ < d: split into two buckets of depth d′ + 1, redistribute by the extra bit, repoint the entries. Directory unchanged.
- Insert into a full bucket with d′ = d: double the directory (d + 1, each entry copied), then split as above.
- Merge/halve: after deletions, if d > d′ for every bucket, the directory can be halved.
- The book's walk-through on Figure 16.11 (d = 3): the bucket for prefix 01 (d′ = 2) overflows → split into 010 and 011 with d′ = 3, entries 010 and 011 now point to different buckets, no doubling. If instead the bucket for 111 (d′ = 3 = d) overflows → new buckets 1110 and 1111 with d′ = 4, the directory doubles to d = 4 (pp. 578–579).

Dynamic hashing (Larson): same bucket idea, but the directory is a binary tree; walk the bits of the hash value from the root (0 = left, 1 = right) to a leaf pointing at the bucket (p. 580).

Linear hashing (Litwin) (pp. 580–582):

```
h_j(K)     = K mod (2^j * M),  j = 0, 1, 2, ...      (h_i = K mod M, h_{i+1} = K mod 2M)
n          = next bucket to split, starts at 0
load factor l = r / (bfr * N)       N = current number of buckets

search (Algorithm 16.3):
  m ← h_j(K)
  if m < n then m ← h_{j+1}(K)      -- bucket m was already split
  search bucket m and its overflow chain
```

- Any overflow (or a load factor above a threshold such as 0.9) splits bucket n, not necessarily the overflowing one: its records are redistributed between bucket n and new bucket n + M using h_{i+1}; then n is incremented. Records that hash to bucket 0 under h_i go to 0 or M under h_{i+1}, which makes this work (pp. 580–581).
- Splits occur in linear order 0, 1, 2, …; overflow records are eventually redistributed by these delayed splits (p. 581).
- When n reaches M, all buckets use h_{i+1}; n resets to 0 and the next round uses h_{i+2} = K mod 4M (p. 582).
- Buckets can be recombined in linear order when the load falls below a threshold such as 0.7. Advantages: stable load factor and no directory (p. 582).
- Illustration (not from the book): M = 4, n = 1 (bucket 0 already split). K = 13: 13 mod 4 = 1, not < 1, so bucket 1. K = 12: 12 mod 4 = 0 < 1, so use 12 mod 8 = 4, bucket 4.

### RAID

Reliability, the book's MTBF reasoning (p. 585):

```
MTBF(array of n disks) ≈ MTBF(disk) / n
  200,000 h per disk, 100 disks      -> 2,000 h  ≈ 83.3 days
  1,400,000 h (Seagate 10K), 1,000   -> 1,400 h  ≈ 58.33 days

mean time to data loss, mirrored, 100 disks, MTBF 200,000 h, repair 24 h:
  (200,000)^2 / (2 * 24) = 8.33 * 10^8 h ≈ 95,028 years
```

- Performance: striping raises transfer rate (bit-level: all disks serve each request) and parallelism (block-level: independent small requests on different disks; large requests split across disks). Block j → disk (j mod m) (pp. 584, 586).
- Mirroring doubles the rate of read requests and lets each read use the disk with the shortest delay, but a single read's transfer rate is unchanged (p. 585).

RAID levels as described on pp. 587–588:

| Level | Striping | Redundancy | Book's notes |
|---|---|---|---|
| 0 | Data striping, evenly over two or more disks | None | Best write performance (no duplication); reads not as good as level 1 |
| 1 | — | Mirroring on two disks | Reads go to disk with shortest seek and rotation; easiest rebuild; used for transaction logs |
| 2 | Not stated in the book | Hamming codes (memory-style) | Error detection and correction; e.g. 3 redundant disks for 4 data disks |
| 3 | Not stated in the book | Single parity disk | Controller identifies the failed disk; higher transfer rates; large-volume storage |
| 4 | Block-level | Parity (not distributed, unlike 5) | — |
| 5 | Block-level | Parity distributed across all disks | Large-volume storage; with level 0 and 1 the most popular |
| 6 | Block-level | P + Q (Reed-Solomon), two redundant disks | Survives up to two disk failures |
| 0+1 | Striping | Mirroring | Combination; minimum of four disks |

### Modern storage

- SAN: storage devices as nodes of a dedicated high-speed (Fibre Channel) network, flexibly attached to many servers; block-level, appear as SCSI devices; up to 10 km reach (pp. 588–589).
- NAS: file-serving appliance on the existing LAN via a NAS head, CIFS/NFS interface, OS-independent clients (pp. 589–590).
- iSCSI: SCSI block commands over IP/Ethernet from initiators; cheap, long distance, no FC cabling; alternatives FCIP and FCoE (pp. 590–591).
- Column-based storage of relations: mentioned as a proposed primary storage method, discussed in Chapter 17 (p. 583).

## Illustrations

Disk geometry (after Figures 16.1 and 16.2, p. 548):

```
        top view of one surface                 side view of a disk pack

           .-~~~~~~~-.                          spindle
        .-'  .-~~~-.  '-.   <- track (outer)       |      actuator
       /   .' .-.   '.   \                    ====|====  <-arm-[]  surface 0
      |   |  | o |   |   |  <- spindle        ====|====  <-arm-[]  surface 1
       \   '. '-'   .'   /                    ====|====  <-arm-[]  surface 2
        '-.  '-~~~-'  .-'                     ====|====  <-arm-[]  surface 3
           '-._____.-'                             |
        sector = arc of a track             cylinder = same track on all
        block  = sectors set at format      surfaces (heads move in unison)
```

Records in blocks, unspanned vs spanned (after Figure 16.6, p. 563):

```
(a) Unspanned
Block i    | Record 1 | Record 2 | Record 3 | unused |
Block i+1  | Record 4 | Record 5 | Record 6 | unused |

(b) Spanned
Block i    | Record 1 | Record 2 | Record 3 | Record 4 (part) | P |--+
Block i+1  | Record 4 (rest) | Record 5 | Record 6 | Record 7 ... | P |<-+
           P = pointer to the block holding the rest of the record
```

Extendible hashing, before and after splitting a bucket with d′ = d (after Figure 16.11, pp. 578–579):

```
Before: global depth d = 3

  000 --> [ bucket 000  d'=3 ]
  001 --> [ bucket 001  d'=3 ]
  010 --+
  011 --+-> [ bucket 01   d'=2 ]
  100 --+
  101 --+-> [ bucket 10   d'=2 ]
  110 --> [ bucket 110  d'=3 ]
  111 --> [ bucket 111  d'=3 ]   <- overflows, d' = d, so the directory doubles

After: global depth d = 4 (16 entries; each old entry xyz becomes xyz0 and xyz1)

  0000,0001 --> [ 000  d'=3 ]
  0010,0011 --> [ 001  d'=3 ]
  0100..0111 -> [ 01   d'=2 ]
  1000..1011 -> [ 10   d'=2 ]
  1100,1101 --> [ 110  d'=3 ]
  1110 -------> [ 1110 d'=4 ]   new
  1111 -------> [ 1111 d'=4 ]   new
```

RAID 0, 1 and 5 (after Figures 16.13 and 16.14, pp. 585, 587):

```
RAID 0: block-level striping, block j -> disk (j mod 4)
  Disk 0   Disk 1   Disk 2   Disk 3
  [A1]     [A2]     [A3]     [A4]
  [A5]     [A6]     [A7]     [A8]

RAID 1: mirroring
  Disk 0     Disk 1
  [File A]   [File A]
  [File B]   [File B]
  [File C]   [File C]

RAID 5: block striping with distributed parity (p = parity block)
  Disk 0   Disk 1   Disk 2   Disk 3
  [A1]     [A2]     [A3]     [Ap]
  [B1]     [B2]     [Bp]     [B3]
  [C1]     [Cp]     [C2]     [C3]
  [Dp]     [D1]     [D2]     [D3]
```

## IV1351 notes

These are course conventions confirmed by graded Quizzes 3 and 5. They go beyond, or slightly differ from, the book's presentation.

- Slotted pages: the course charges each record its size plus a slot reference, and subtracts a page header. Records are unspanned, so take the floor:

```
records per page = ⌊(page_size − header) / (record_size + slot_ref_size)⌋

Graded Quiz 3: page 16000 B, header 11 B, slot refs 3 B, records 59 B
  ⌊(16000 − 11) / (59 + 3)⌋ = ⌊15989 / 62⌋ = ⌊257.9⌋ = 257 records per page
```

- Buffer replacement as the course tests it:
  - Pinned pages (pin-count > 0) cannot be evicted.
  - FIFO evicts the page with the smallest first-loaded time.
  - LRU evicts the page with the smallest last-accessed time.
  - MRU / toss-immediate evicts the page with the largest last-accessed time.
  - The dirty bit only decides whether a write-back is needed, never which page is chosen.
- RAID as the lecture slides state it:
  - RAID 0: "x2 speed on sequential reads, no reliability, no gain for random block access".
  - RAID 1: "faster reads from the disk with lowest seek/rotation, no gain for random block access".
  - RAID 0+1: "faster than x2 sequential reads, as reliable as RAID 1, random block reads still not improved".
  - Array MTBF = MTBF / number of disks.
- Extendible hashing in the quizzes uses the d least significant bits in one question and the leading bits in another (the book uses high-order bits). Read the figure to see which bits a bucket is grouped by. A full bucket whose local depth equals the global depth forces the directory to double.

## Common pitfalls

- Using ⌈⌉ for records per block. Unspanned records cannot be split, so bfr uses the floor; the number of blocks b = ⌈r/bfr⌉ uses the ceiling.
- Forgetting that average rotational delay is half a revolution, not a full one (15,000 rpm → 2 ms, not 4 ms).
- Assuming sequential and random reads cost the same. Only the first of a run of contiguous blocks pays seek and rotation.
- Treating the dirty bit as a replacement criterion. It only determines whether the victim is written back; pinned pages are the ones that cannot be chosen.
- Doubling the extendible hashing directory on every split. It doubles only when the overflowing bucket has d′ = d; with d′ < d the bucket splits and entries are repointed.
- In linear hashing, splitting the bucket that overflowed. The bucket at the split pointer n is split, in linear order; the overflowing bucket keeps its overflow chain until its turn.
- Thinking mirroring speeds up a single read's transfer. It doubles the number of reads served and lets each read pick the less busy disk, but one read still runs at single-disk transfer rate.
- Mixing up SAN and NAS: SAN is block-level storage on a dedicated (usually FC) network; NAS serves files over the existing LAN via NFS/CIFS.

## Self-check

1. A disk spins at 10,000 rpm. What is the average rotational delay?
2. B = 512 bytes, fixed-length unspanned records of R = 71 bytes, r = 30,000 records. Find bfr, unused bytes per block, and b.
3. A file has b = 4096 blocks. How many block accesses on average to find one record by key in a heap file, and with binary search on a sorted file?
4. In an extendible hashing file with d = 3, a bucket with d′ = 2 overflows. Does the directory double? What are the new local depths?
5. Linear hashing with M = 4 and split pointer n = 1. Which bucket holds K = 8 and K = 13?
6. A disk has MTBF 200,000 hours. What is the MTBF of an array of 100 such disks, and what does mirroring change?
7. Using the course formula, how many 100-byte records fit on an 8192-byte page with a 24-byte header and 4-byte slot references?
8. Name one advantage and one disadvantage of extendible hashing compared with static external hashing.

<details><summary>Answers</summary>

1. One revolution takes 60/10,000 s = 6 ms; the average delay is half that, 3 ms (p. 552).
2. bfr = ⌊512/71⌋ = 7; unused = 512 − 7 * 71 = 15 bytes; b = ⌈30000/7⌉ = 4286 blocks.
3. Heap: b/2 = 2048 on average. Sorted with binary search: log2 4096 = 12 (Table 16.3, p. 572).
4. No. Since d′ < d, the bucket splits into two buckets with d′ = 3 and the directory entries that pointed to it are repointed (p. 578).
5. K = 8: 8 mod 4 = 0 < n = 1, so use 8 mod 8 = 0, bucket 0. K = 13: 13 mod 4 = 1, not < 1, so bucket 1 (Algorithm 16.3, p. 582).
6. 200,000 / 100 = 2,000 hours, about 83.3 days. With mirroring and a 24-hour repair time, mean time to data loss becomes (200,000)^2 / (2 * 24) ≈ 8.33 * 10^8 hours (p. 585).
7. ⌊(8192 − 24) / (100 + 4)⌋ = ⌊8168 / 104⌋ = ⌊78.5⌋ = 78 records.
8. Advantage: performance does not degrade as the file grows, and splits reorganize only one bucket. Disadvantage: two block accesses (directory + bucket) instead of one (pp. 579–580).

</details>
