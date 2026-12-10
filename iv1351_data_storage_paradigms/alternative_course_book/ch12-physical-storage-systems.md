# Chapter 12 — Physical Storage Systems

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Five: Storage Management and Indexing · pp. 559–584
> **IV1351 relevance:** **Core.** Lecture 5 (Storage) and Quiz 3: storage hierarchy, magnetic disk geometry and access time, flash/SSD, RAID levels, block access and buffering.
> **Main course book:** Elmasri & Navathe [Ch 16](../course_book/ch16-disk-storage-file-structures-hashing.md) (disk storage, file structures, hashing — especially 16.1 storage hierarchy, 16.2 disk devices and SSDs, 16.10 RAID, 16.11 SAN/NAS).

## At a glance

- The chapter starts the book's move below the logical level (Chapters 12–16). It covers the characteristics of storage media, with a focus on magnetic disks and flash-based SSDs, and how to build highly reliable storage out of many devices (p. 559).
- **Storage hierarchy**: cache → main memory → flash → magnetic disk → optical disk → magnetic tape. Cost per bit falls and access time grows going down. Primary = cache and main memory; secondary (online) = flash and magnetic disk; tertiary (offline) = tape and optical jukeboxes. Main memory and above are **volatile**; flash and below are **non-volatile** (pp. 559–562).
- **Interfaces**: SATA, SAS (servers), NVMe over PCIe (for SSDs); disks can also be remote via a **SAN** (block view, usually RAID-organized) or **NAS** (file-system view via NFS/CIFS). Cloud storage has tens to hundreds of ms latency (pp. 562–563).
- **Magnetic disk**: platters, tracks, sectors (typically 512 bytes), read–write heads on one disk arm, cylinders, a disk controller that checksums sectors and remaps bad ones. **Access time = seek time + rotational latency**; average seek ≈ 1/3 of worst case (ideal) or ≈ 1/2 in practice; average latency = 1/2 rotation. Random 4 KB IOPS 50–200; MTTF 500,000–1,200,000 hours (pp. 563–567).
- **Flash/SSD**: NAND flash, 4096-byte pages, read latency 20–100 μs, pages cannot be overwritten but must be erased in **erase blocks** (2–5 ms), with a limited number of erases. The **flash translation layer** remaps logical pages and does **wear leveling** (pp. 567–569).
- **RAID** improves reliability through redundancy (mirroring, parity) and performance through parallelism (block-level striping). Levels used in practice: 0, 1, 5, 6. Mirrored MTTF example: 100,000² / (2 × 10) = 500 × 10⁶ hours ≈ 57,000 years (pp. 570–577).
- **Disk-block access** is sped up by buffering, read-ahead, disk-arm scheduling (elevator algorithm), file organization (extents, defragmentation) and non-volatile write buffers (pp. 577–580).

## Section by section

### Chapter introduction

- Users should focus on the logical model; the goal of a database system is to simplify access to data without burdening users with physical details (p. 559).
- This chapter and Chapters 13–16 describe how the data models and languages are implemented. It begins with the underlying storage media, then shows how to build reliable storage from multiple devices (p. 559).

### 12.1 Overview of Physical Storage Media

- Media are classified by **speed** of access, **cost per unit of data**, and **reliability** (p. 559).
- **Cache**: fastest and most costly, small, managed by hardware. The database does not manage it, but implementors design query-processing data structures and algorithms with cache effects in mind (p. 559).
- **Main memory**: where data available to be operated on lives; general-purpose machine instructions operate on it. Tens of gigabytes on a PC, hundreds to thousands of gigabytes on large servers. Generally too small or too expensive for very large databases, but many enterprise databases fit. Contents are lost on power failure or crash, so it is **volatile** (pp. 559–560).
- **Flash memory**: **non-volatile**. Lower cost per byte than main memory, higher than magnetic disk. Used in cameras, phones, USB flash drives ("pen drives"), and increasingly replaces magnetic disks in PCs and servers (p. 560).
  - A **solid-state drive (SSD)** uses flash internally but offers a disk-like **block-oriented interface**. Block sizes typically 512 bytes to 8 kilobytes. As of 2018 a 1-terabyte SSD costs around $250 (p. 560).
- **Magnetic-disk storage** (hard disk drive, **HDD**): the primary medium for long-term online storage. Non-volatile; disk failures are rare compared with system crashes or power failures. Data must be moved from disk to main memory to be accessed, and modified data written back (p. 560).
  - As of 2018 sizes range from 500 gigabytes to 14 terabytes; a 1-terabyte disk costs about $50, an 8-terabyte disk around $150. Much cheaper than SSDs but supports fewer data access operations per second (p. 560).
- **Optical storage**: DVD, written and read with a laser. Blu-ray holds 27 to 128 gigabytes depending on layers. Usable for backups but too slow for active database data. Versions are read-only, write-once, or rewritable; write-once disks are **write-once, read-many (WORM)**. **Optical disk jukeboxes** load disks into a few drives by robot arm (pp. 560–561).
- **Tape storage**: mainly for backup and **archival data** (data that must be kept safely for a long time, often for legal reasons). Cheaper than disk and lasts many years, but access is sequential from the beginning, taking tens to hundreds of seconds. Hence **sequential-access storage**; disk and SSD are **direct-access storage** (p. 561).
  - Capacities of 1 to 12 terabytes; removable; drives are expensive but tapes are cheap. Use cases: archival video and scientific data up to many petabytes (1 petabyte = 10¹⁵ bytes; the extraction shows "1015"). **Tape libraries (jukeboxes)** automate storage and retrieval (p. 561).
- **Hierarchy** (Figure 12.1): higher levels expensive but fast; going down, cost per bit decreases and access time increases. If one system were both faster and cheaper than another, there would be no reason to use the other (p. 561).
- **Primary storage**: cache and main memory. **Secondary storage / online storage**: flash and magnetic disks. **Tertiary storage / offline storage**: magnetic tape and optical-disk jukeboxes (p. 561).
- From main memory up the media are volatile; from flash down they are non-volatile. Data must be written to non-volatile storage for safekeeping (Chapter 19 returns to this) (pp. 561–562).

### 12.2 Storage Interfaces

- Disks and SSDs connect through a high-speed interconnection, typically **Serial ATA (SATA)** or **Serial Attached SCSI (SAS)**; SAS is typically only used in servers (p. 562).
- SATA-3 "nominally supports 6 gigabytes per second" (as printed; the standard rate is 6 gigabits per second), allowing up to 600 megabytes per second. SAS version 3 supports 12 gigabits per second (p. 562).
- **Non-Volatile Memory Express (NVMe)** is a logical interface standard developed to better support SSDs, typically used with **PCIe**, which provides high-speed data transfer internal to computers (p. 562).
- **Storage area network (SAN)**: large numbers of disks connected by a high-speed network to a number of servers. The disks are usually organized as **RAID** to give the servers a logical view of a very large, very reliable disk (p. 562).
- SAN interconnects: **iSCSI** (SCSI commands over an IP network), **Fiber Channel (FC)** at 1.6 to 12 gigabytes per second depending on version, and **InfiniBand** (very low latency, high bandwidth) (p. 563).
- **Network attached storage (NAS)**: like SAN, but provides a **file system interface** using networked file-system protocols such as NFS or CIFS instead of appearing as a large disk (p. 563).
- **Cloud storage**: data stored in the cloud and accessed via an API. Latency of tens to hundreds of milliseconds if not co-located with the database, so not ideal as database storage; often used for storing objects. Section 21.7 covers it (p. 563).

### 12.3 Magnetic Disks

- Magnetic disks provide the bulk of secondary storage. Web-scale databases need thousands to tens of thousands of disks (Chapter 21 covers partitioning across nodes) (p. 563).
- SSDs have grown and become cheaper, but their per-byte cost is around **six to eight times** that of magnetic disk. Disks remain preferred for very large volumes (video, images, rarely accessed user-generated data); SSDs are increasingly preferred for enterprise data (p. 563).

**12.3.1 Physical Characteristics of Disks**

- Each **platter** is flat and circular, both surfaces covered with magnetic material; platters are rigid metal or glass (Figures 12.2 and 12.3) (p. 563).
- A drive motor spins the disk at a constant high speed, typically **5400 to 10,000 revolutions per minute** depending on the model. A **read–write head** sits just above the surface (p. 563).
- The surface is divided into **tracks**, subdivided into **sectors**. A sector is the smallest unit that can be read or written. Sector size is typically **512 bytes**; current disks have **2 billion to 24 billion sectors**. Inner tracks are shorter, so outer tracks hold more sectors (p. 564).
- The head stores information magnetically as reversals of the direction of magnetization (p. 564).
- Each side of each platter has a head. All heads are mounted on one **disk arm** and move together. Platters on a spindle plus heads on an arm = **head–disk assemblies**. The ith tracks of all platters together form the **ith cylinder** (p. 565).
- Heads float **microns** above the surface, held up by the breeze from the spinning disk, so platters must be machined flat (p. 565).
- **Head crash**: the head touches the surface and scrapes off the recording medium. In older disks the airborne debris could crash other heads and destroy the whole disk. Current disks use a thin film of magnetic metal: much less susceptible to whole-disk failure, but susceptible to failure of individual sectors (p. 565).
- The **disk controller** interfaces between the computer and the drive hardware; in modern systems it is inside the drive. It accepts high-level read/write-sector commands and moves the arm and transfers data (p. 565).
- **Checksums**: the controller attaches a checksum computed from the data to each written sector. On read it recomputes and compares; on a mismatch it retries several times, then signals a read failure (p. 565).
- **Remapping of bad sectors**: if a sector is found damaged at formatting or on a write, the controller logically maps it to a different physical location from a pool of extra sectors. The remapping is recorded on disk or in non-volatile memory and the write goes to the new location (p. 565).

**12.3.2 Performance Measures of Disks**

- Main measures: **capacity, access time, data-transfer rate, reliability** (p. 565).
- **Access time**: from issuing a read/write request to when data transfer begins. The arm must move to the right track, then wait for the sector to rotate under it (p. 566).
- **Seek time**: time to reposition the arm; grows with distance. Typical **2 to 20 milliseconds**. Smaller disks have lower seek times (p. 566).
- **Average seek time**: average over uniformly distributed random requests. If all tracks have the same number of sectors and start/stop time is ignored, it is **one-third of the worst-case seek time**. Taking those factors into account, it is around **one-half of the maximum**. Currently **4 to 10 milliseconds** (p. 566).
  - Footnote 2: 2.5-inch disks have shorter arm movement and lower seek times than 3.5-inch disks, so they suited latency-sensitive use (now increasingly SSDs). 3.5-inch disks have lower cost per byte (p. 566).
- **Rotational latency time**: waiting for the sector to come under the head. Speeds range from **5400 rpm (90 rotations per second) to 15,000 rpm (250 rotations per second)**, i.e. **4 to 11.1 milliseconds per rotation**. On average half a rotation is needed, so **average latency = one-half of a full rotation** (p. 566).
- **Access time = seek time + latency**; average access times **5 to 20 milliseconds** (p. 566).
- **Data-transfer rate**: rate of retrieving or storing data once transfer starts. Maximum **50 to 200 megabytes per second**; inner tracks are significantly slower because they have fewer sectors. Example: a disk with a 100 MB/s maximum may sustain around **30 MB/s on inner tracks** (p. 566).
- I/O requests come from the file system or directly from the database. Each request names a **block number**. A **disk block** is a logical unit of allocation and retrieval, today typically **4 to 16 kilobytes**; data moves between disk and memory in blocks. "Page" often means block, though in flash they differ (pp. 566–567).
- **Sequential access pattern**: successive requests for successive blocks on the same or adjacent tracks; at most one seek for the first block, then none or short ones. Highest transfer rates (p. 567).
- **Random access pattern**: successive requests for randomly located blocks, each needing a seek. **I/O operations per second (IOPS)** = number of random block accesses a disk can satisfy per second; depends on access time, block size and transfer rate. With 4 KB blocks, current disks support **50 to 200 IOPS**. Transfer rate is much lower than with sequential access (p. 567).
- **Mean time to failure (MTTF)**: average time a system runs continuously without failure. Vendors claim **500,000 to 1,200,000 hours, about 57 to 136 years**. It is computed for new disks: with 1000 new disks and an MTTF of 1,200,000 hours, on average **one fails in 1200 hours**. It does not mean a disk lasts 136 years. Expected life span is about **5 years**, with higher failure rates after a few years (p. 567).
  - Footnote 3: **MTBF** (mean time between failures) is often used for disks, but technically applies to repairable systems: MTBF = MTTF + mean time to repair. Disks can almost never be repaired (p. 567).

### 12.4 Flash Memory

- Two types: **NOR flash** and **NAND flash**. NAND is used for data storage. Reading requires fetching an entire **page**, very commonly **4096 bytes**, into memory; pages are like disk sectors (p. 567).
- **SSDs** are built from NAND flash with the same block-oriented interface as disks (p. 568).
- **Read latency**: 20 to 100 microseconds for a page on SSD, versus **5 to 10 milliseconds** for a random disk access (p. 568).
- **Transfer rate**: limited mainly by the interconnect: around 500 MB/s with SATA, up to 3 GB/s with NVMe PCIe, versus a maximum of about 200 MB/s for magnetic disk. SSDs also use significantly less power (p. 568).
- **Writes**: writing a page takes about **100 microseconds**. A written page **cannot be overwritten directly**; it must be erased and rewritten. Erase works on an **erase block** (group of pages), takes **2 to 5 milliseconds**; an erase block is typically **256 kilobytes to 1 megabyte** with around **128 to 256 pages**. A page can be erased only about **100,000 to 1,000,000 times** before bit errors become likely (p. 568).
- **Logical-to-physical mapping**: an updated logical page is remapped to an already erased physical page; the old location is erased later. Each physical page stores its logical address in a small area; a remapped original is marked deleted. Scanning the pages recovers the mapping, which is replicated in an in-memory **translation table** (p. 568).
- **Garbage collection**: blocks with many deleted pages are periodically erased, after copying their nondeleted pages elsewhere and updating the table (p. 568).
- **Wear leveling**: pages erased many times get "cold data" (rarely updated); pages erased few times get "hot data" (frequently updated). Distributing erases evenly is done transparently by the flash controller. Worn-out pages are retired without affecting the rest (p. 568).
- The **flash translation layer** performs all of this. Above it, flash looks like magnetic disk with the same page/sector interface, only faster (p. 568).

**Note 12.1 — Storage class memory** (p. 569)

- Alternative non-volatile memories allow direct byte or word access, avoiding page-unit reads/writes and NAND erase overhead. They are called **storage class memory**.
- **3D-XPoint** (Intel and Micron) lies between main memory and flash in cost per byte, latency and capacity. Intel Optane SSDs shipped in 2017; Optane persistent memory modules were announced in 2018.

**SSD performance measures** (p. 569)

1. **Random block reads per second** with 4 KB blocks: typical 2018 values about **10,000 IOPS**. SSDs handle parallel requests, commonly 32: a SATA flash disk supports nearly **100,000** random 4 KB reads per second with 32 parallel requests; NVMe PCIe SSDs over **350,000**. **QD-1** means no parallelism, **QD-n** n-way parallelism; **QD-32** is the most commonly quoted.
2. **Sequential read and write transfer rates**: **400 to 500 MB/s** with SATA 3; **2 to 3 GB/s** with NVMe over PCIe 3.0x4.
3. **Random block writes per second** with 4 KB blocks: about **40,000** at QD-1 and around **100,000 IOPS** at QD-32 (some models higher).

- **Hybrid disk drives** combine magnetic storage with a smaller amount of flash used as a cache for frequently accessed data; frequently read, rarely updated data is ideal (p. 569).
- Modern SAN and NAS systems can mix disks and SSDs and use SSDs as a cache for data residing on disks (p. 570).

### 12.5 RAID

- Web, database and multimedia storage needs have grown so fast that many disks are needed. Many disks allow parallel reads/writes and redundant storage, so one disk failure does not lose data (p. 570).
- **Redundant arrays of independent disks (RAID)**: disk-organization techniques for improved performance and reliability. The I originally stood for **inexpensive**. Today larger disks are cheaper per megabyte, so RAID is used for reliability, performance, and easier management, not economy (p. 570).

**12.5.1 Improvement of Reliability via Redundancy**

- The chance that some disk out of N fails is much higher than for one specific disk. With MTTF 100,000 hours (slightly over 11 years), the MTTF of some disk in an array of 100 is **100,000 / 100 = 1000 hours, around 42 days** (p. 570).
- **Redundancy**: store extra information, not needed normally, used to rebuild lost data after a disk failure. This raises the effective MTTF if only failures that cause data loss or non-availability are counted (p. 570).
- **Mirroring** (or **shadowing**): duplicate every disk. A logical disk is two physical disks; every write goes to both; reads can use either. Data is lost only if the second disk fails before the first is repaired (p. 571).
- **Mean time to repair**: average time to replace a failed disk and restore its data. Assuming independent failures, MTTF 100,000 hours and repair 10 hours, the **mean time to data loss** of a mirrored pair is **100,000² / (2 × 10) = 500 × 10⁶ hours, or 57,000 years** (the extraction shows "100, 0002 ∕(2 ∗ 10) = 500 ∗ 106"). The book does not derive it (p. 571).
- Independence does not really hold: power failures, earthquakes, fires and floods can hit both disks, and aging raises the chance of a second failure during repair. Still, mirrored systems with mean time to data loss of **500,000 to 1,000,000 hours (55 to 110 years)** are available (p. 571).
- **Power failure during writes**: if both copies of a block are being written when power fails, both may be inconsistent. Solution: write one copy first, then the other, so one copy is always consistent; restart requires extra recovery actions (Practice Exercise 12.6) (p. 571).

**12.5.2 Improvement in Performance via Parallelism**

- With mirroring, the **rate of read requests doubles** (either disk can serve a read); each read's transfer rate is unchanged (p. 571).
- **Data striping** improves transfer rate. **Bit-level striping** splits the bits of each byte across disks: with eight disks, bit i of each byte goes to disk i. Every disk participates in every access, so accesses per second stay about the same as one disk, but each access reads eight times as much data (p. 571).
- **Block-level striping**: logical blocks numbered from 0; with n disks, logical block i goes to **disk (i mod n) + 1**, at physical block **⌊i/n⌋**. With eight disks, logical block 0 is physical block 0 of disk 1; logical block 11 is physical block 1 of disk 4. Large reads fetch n blocks in parallel; a single-block read has one disk's transfer rate but leaves n − 1 disks free (p. 572).
- Block-level striping supports more block reads per second and lower single-block latency, so **bit-level striping is not used in any practical system** (p. 572).
- Two goals of parallelism (p. 572):
  1. Load-balance multiple small (block) accesses to increase throughput.
  2. Parallelize large accesses to reduce their response time.

**12.5.3 RAID Levels**

- Mirroring is reliable but expensive; striping is fast but not reliable. Parity-based schemes combine striping with **parity blocks** for cheaper redundancy (p. 572).
- **Parity block**: for a set of blocks, bit i of the parity block is the **XOR** of bit i of all blocks in the set. A lost block is recovered by XOR-ing the remaining blocks with the parity block (p. 572).
- On each block write, the set's parity must be recomputed, either (i) by reading all other blocks in the set, or (ii) by XOR-ing the old parity with the old and new value of the updated block (p. 572).
- Footnote 4: there are **7 RAID levels, 0 to 6**; levels 2, 3 and 4 are no longer used and not covered (p. 572). Figure 12.4 shows the four used in practice; P = error-correcting bits, C = second copy; each depicts four disks' worth of data (pp. 572–573).
- **RAID level 0**: block-level striping without redundancy. Figure 12.4a: array of size 4 (p. 573).
- **RAID level 1**: disk **mirroring with block striping**. Figure 12.4b: four disks of data plus four copies (p. 573).
  - Some vendors call mirroring with striping **RAID 1+0** or **RAID 10**, and use RAID 1 for mirroring without striping. Mirroring without striping over an array: with M blocks per disk, logical blocks 0 to M − 1 on disk 0, M to 2M − 1 on disk 1, and so on, each disk mirrored (p. 573).
  - Footnote 5: **RAID 0+1** stripes into a RAID 0 array and mirrors that array. If a disk fails, its whole RAID 0 array becomes unusable (no data loss, since the mirror array works). This is inferior to RAID 1 under failure, because in RAID 1 the other disks keep being used, whereas in RAID 0+1 they sit idle (p. 573).
- **RAID level 5**: **block-interleaved distributed parity**. Data and parity spread over all **N + 1** disks; for each set of N logical blocks, one disk holds parity and N hold data, with parity on different disks for different sets, so all disks serve reads (p. 573).
  - With five disks, parity block Pk for logical blocks 4k, 4k+1, 4k+2, 4k+3 is stored on **disk k mod 5**; the other four disks hold the data blocks (the layout table is in the Highlights) (p. 574).
  - A parity block cannot cover blocks on its own disk, or a disk failure would lose data and parity together (p. 574).
  - Footnote 6: in **RAID 4** all parity is on one disk, which is useless for reads and overloaded under many random writes (p. 573).
- **RAID level 6**: the **P + Q redundancy** scheme. Like level 5, but uses error-correcting codes such as **Reed–Solomon codes** instead of plain parity. **Two bits of redundant data per four bits of data** (versus one parity bit in level 5); tolerates **two disk failures** (p. 574).
  - With six disks, Pk and Qk for blocks 4k to 4k+3 are on disks **k mod 6** and **(k + 1) mod 6**; the other four disks hold the data. (The text refers to "Figure 12.4g"; the figure panel is 12.4d.) (p. 574)
- Vendors offer variants with differing terminology, including **nested schemes** that build several RAID arrays (each level 1, 5 or 6) and stripe data across them (p. 574).

**12.5.4 Hardware Issues**

- **Software RAID**: RAID implemented with only software changes. **Hardware RAID**: special-purpose hardware support (p. 574).
- Hardware RAID can use **non-volatile RAM** to record writes before performing them; after a power failure it completes incomplete writes from NVRAM before normal operation (p. 575).
- Software RAID must detect partially written blocks: for RAID 1, scan all blocks for differing pairs; for RAID 5, recompute and compare parity for each set. Scans are slow and run in the background; the array is **resynchronizing (resynching)**. Normal I/O continues, but a disk failure during this phase can lose blocks with incomplete writes. Hardware RAID lacks this limitation (p. 575).
- **Latent failure** or **bit rot**: a successfully written sector later becomes unreadable (manufacturing defects, corruption from repeated writes to an adjacent track). If undetected, a single disk failure plus a latent failure on another disk can lose data (p. 575).
- **Scrubbing**: during idle periods the controller reads every sector of every disk; unreadable sectors are recovered from the other disks and written back (the disk controller remaps a physically damaged sector) (p. 575).
- **Hot swapping**: replacing faulty disks without powering off; the controller reconstructs the data onto the new disk. Reduces mean time to repair, important for **24 × 7** systems. Many implementations keep a **spare disk** per array (or set of arrays) used immediately on failure, so the failed disk can be replaced at leisure (pp. 575–576).
- Power supply, controller or interconnect could be a **single point of failure**. Good implementations have redundant power supplies with battery backup, multiple disk interfaces and multiple interconnections (p. 576).

**12.5.5 Choice of RAID Level**

- Factors (p. 576):
  - monetary cost of extra disk storage;
  - performance in number of I/O operations per second;
  - performance when a disk has failed;
  - performance during **rebuild** (while a failed disk's data is rebuilt on a new disk).
- Rebuild is easiest for **RAID 1** (copy from the other disk); other levels must read all other disks in the array. Rebuild time is a large part of repair time, so it affects mean time to data loss (p. 576).
- **RAID 0**: only in a few high-performance applications where data safety is not critical (p. 576).
- **RAID 1**: popular for storing **log files** in a database system, since it offers the **best write performance** (p. 576).
- **RAID 5**: lower storage overhead than level 1 but higher write time overhead; preferred where data are **read frequently and written rarely** (p. 576).
- Capacities once doubled every **13 months**, and cost per byte fell at about the same rate, so mirroring's extra cost is now relatively small for moderate storage needs (still significant for video storage). Access speeds have not improved much while required IOPS has grown a lot, especially for web servers (p. 576).
- **RAID 5 random write**: **2 block reads** (old block and old parity) plus **2 block writes**. Large sequential writes are cheap because parity can be computed from the new blocks without reads. Hence **RAID 1 is the level of choice** for moderate storage and high random I/O (p. 577).
- **RAID 6**: better reliability than 1 or 5 (survives two failures); normal-operation performance similar to 5; higher storage cost than 5. Used where data safety is very important, and increasingly so because latent sector failures can go undetected for a long time; a different disk failing meanwhile is effectively a two-disk failure for that sector, which loses data under RAID 1 or 5 but not 6 (p. 577).
- **Triple mirroring** survives two failures; rare in RAID but used in distributed file systems, where machine failure is far more likely than disk failure (p. 577).
- Other design decisions: number of disks per array and bits protected per parity bit. More disks → higher transfer rate, higher cost. More bits per parity bit → lower space overhead, but higher chance of a second failure before repair (p. 577).

**12.5.6 Other RAID Applications**

- RAID ideas extend to flash inside SSDs, tape arrays, and wireless broadcast. Flash pages lose data more often than disk sectors, so **SSDs implement RAID internally**. Tape RAID recovers from one damaged tape. Broadcast splits a block into units plus a parity unit so a lost unit can be reconstructed (p. 577).

### 12.6 Disk-Block Access

- The database system generates disk I/O requests, mostly from query processing. A request names a disk identifier and a logical block number, or a file identifier and block number if data is in OS files. Transfer is in blocks (pp. 577–578).
- Random access needs a seek per request: longer access time, fewer IOPS. Techniques aim to minimize accesses, especially random ones. This matters most for magnetic disks; SSDs suffer less but still benefit (p. 578).
- **Buffering**: blocks read are kept in an in-memory **buffer** for future requests. Done by both the OS and the database (Section 13.5) (p. 578).
- **Read-ahead**: on accessing a block, consecutive blocks from the same track are read into memory even without pending requests. Helps sequential access by saving seek and rotational latency per block; not very useful for random access (p. 578).
- **Scheduling**: request blocks of one cylinder in the order they pass under the heads; across cylinders, order to minimize arm movement. **Disk-arm–scheduling algorithms** do this. The **elevator algorithm**: the arm moves outward, stopping at each track with requests, until no requests lie farther out; then reverses inward until no requests lie farther in; then starts a new cycle (pp. 578–579).
  - Disk controllers usually do this reordering because they know block layout, rotational position and arm position. The interface must allow a queue of requests, and results may return out of order (p. 579).
- **File organization**: place blocks to match expected access, e.g. a sequential file on adjacent cylinders. Disks hide exact locations but number adjacent blocks consecutively, so the OS stores files sequentially by allocating consecutive block numbers (p. 579).
  - OSs allocate an **extent** (some number of consecutive blocks) at a time. Extents need not be adjacent; sequential access needs **one seek per extent** instead of one per block (p. 579).
  - Small appends over time make a file **fragmented** (blocks scattered). Remedies: back up and restore the whole disk (restore writes files contiguously), or utilities (e.g. in Windows) that move blocks to reduce fragmentation (p. 579).
- **Non-volatile write buffers**: update-intensive applications such as transaction processing depend on disk-write latency, because updates must reach disk to survive crashes (p. 579).
  - **Non-volatile random-access memory (NVRAM)** keeps its contents on power failure; formerly battery-backed RAM, now mainly flash. The controller writes the block to the NVRAM buffer and immediately reports success, then writes to disk later in an order that minimizes arm movement (e.g. elevator) (pp. 579–580).
  - Reordering writes without a non-volatile buffer could leave the database inconsistent after a crash, since recovery (Chapter 19) depends on writes happening in the specified order. The database sees a delay only if the NVRAM buffer is full. On recovery, pending NVRAM writes are written to disk. NVRAM buffers are in some high-end disks but more often in RAID controllers (p. 580).
- Higher-level optimizations, i.e. query-processing algorithms that minimize random access, are covered in Chapter 15 (p. 580).
- This edition's Section 12.6 does not include a separate "log disk" technique (Elmasri & Navathe 16.2.2 does).

### 12.7 Summary

- Storage types are classified by access speed, cost per unit, and reliability: cache, main memory, flash, magnetic disks, optical disks, magnetic tapes (p. 580).
- Magnetic disks are mechanical: the head must move to the cylinder and the rotation must bring the sector under it, so latency is high (p. 580).
- SSDs have much lower latency and higher bandwidth, but higher cost per byte (p. 580).
- Disk failures can lose data; keeping multiple copies reduces the risk. Mirroring reduces it greatly; RAID adds striping for throughput on large accesses and redundancy for reliability (p. 580).
- RAID organizations differ in cost, performance and reliability; RAID 1 (mirroring) and RAID 5 are the most commonly used (p. 580).
- Block-access optimizations: read-ahead, buffering, disk-arm scheduling, prefetching, non-volatile write buffers (p. 580).

## Key terms

| Term | Meaning |
|---|---|
| Volatile / non-volatile storage | Contents lost / retained on power failure or crash; main memory and above are volatile, flash and below non-volatile (pp. 560, 562) |
| Primary storage | Fastest media: cache and main memory (p. 561) |
| Secondary (online) storage | Flash memory and magnetic disks (p. 561) |
| Tertiary (offline) storage | Magnetic tape and optical-disk jukeboxes (p. 561) |
| Solid-state drive (SSD) | Flash-based storage with a disk-like block-oriented interface (p. 560) |
| Block-oriented interface | Interface that stores and retrieves data in units of a block (p. 560) |
| Hard disk drive (HDD) | Magnetic disk drive, the primary medium for long-term online storage (p. 560) |
| WORM | Write-once, read-many optical disk (p. 561) |
| Sequential- vs direct-access storage | Tape must be read from the start; disk and SSD can read any location (p. 561) |
| Archival data | Data that must be stored safely for a long time, often for legal reasons (p. 561) |
| SATA / SAS / NVMe | Disk interfaces: Serial ATA; Serial Attached SCSI (servers); Non-Volatile Memory Express for SSDs over PCIe (p. 562) |
| Storage area network (SAN) | Many disks on a high-speed network serving several servers, presented as a large reliable disk (p. 562) |
| Network attached storage (NAS) | Networked storage presenting a file-system interface (NFS, CIFS) (p. 563) |
| Platter | Flat circular disk with magnetic material on both surfaces (p. 563) |
| Track / sector | Concentric ring on a surface / its subdivision, the smallest unit read or written, typically 512 bytes (p. 564) |
| Read–write head / disk arm | Head over each surface / single assembly holding all heads, moving together (p. 565) |
| Head–disk assembly | Platters on a spindle plus heads on a disk arm (p. 565) |
| Cylinder | The ith tracks of all platters together (p. 565) |
| Head crash | Head contacts the surface and scrapes off the recording medium (p. 565) |
| Disk controller | Interface between computer and drive; executes sector commands, checksums, remaps bad sectors (p. 565) |
| Checksum | Value computed from sector data, stored and verified on read to detect corruption (p. 565) |
| Remapping of bad sectors | Logically mapping a damaged sector to a spare physical location (p. 565) |
| Access time | Time from request to start of data transfer = seek time + rotational latency (p. 566) |
| Seek time / average seek time | Time to move the arm to the track / its average over uniform random requests (p. 566) |
| Rotational latency time | Wait for the sector to rotate under the head; on average half a rotation (p. 566) |
| Data-transfer rate | Rate of reading/writing once transfer begins (p. 566) |
| Disk block | Logical unit of storage allocation and retrieval, typically 4–16 KB (p. 566) |
| Sequential / random access pattern | Successive requests for successive blocks / for randomly located blocks (p. 567) |
| IOPS | I/O operations per second: random block accesses satisfied per second (p. 567) |
| MTTF | Mean time to failure: average continuous running time without failure (p. 567) |
| MTBF | Mean time between failures; for repairable systems = MTTF + mean time to repair (p. 567) |
| NAND / NOR flash | The two flash types; NAND is used for data storage (p. 567) |
| Page (flash) | Unit of flash read/write, commonly 4096 bytes (p. 567) |
| Erase block | Group of pages erased together, 256 KB–1 MB, 128–256 pages (p. 568) |
| Translation table | In-memory copy of the logical-to-physical page mapping (p. 568) |
| Wear leveling | Evenly distributing erase operations across physical blocks (p. 568) |
| Flash translation layer | Software layer doing remapping, erasing and wear leveling so flash looks like a disk (p. 568) |
| Storage class memory | Non-volatile memory with byte/word access, e.g. 3D-XPoint (p. 569) |
| QD-1 / QD-n | SSD rate without parallelism / with n parallel requests (p. 569) |
| Hybrid disk drive | Magnetic disk with a small flash cache (p. 569) |
| RAID | Redundant arrays of independent (originally inexpensive) disks (p. 570) |
| Redundancy | Extra information used to rebuild lost data after a failure (p. 570) |
| Mirroring (shadowing) | Duplicating every disk; each write goes to both (p. 571) |
| Mean time to repair | Average time to replace a failed disk and restore its data (p. 571) |
| Mean time to data loss | MTTF of a redundant system where failure means loss of data (p. 571) |
| Bit-level / block-level striping | Splitting bits of each byte / logical blocks across disks (pp. 571–572) |
| Parity block | Block whose bit i is the XOR of bit i of all blocks in its set (p. 572) |
| RAID 0 / 1 / 5 / 6 | Striping without redundancy / mirroring with striping / block-interleaved distributed parity / P + Q redundancy (pp. 573–574) |
| RAID 1+0 (10), RAID 0+1 | Vendor names for mirroring with striping / mirroring a striped array (p. 573) |
| Software / hardware RAID | RAID in software only / with special-purpose hardware such as NVRAM (p. 574) |
| Resynchronizing (resynching) | Background scan after power failure to find and fix partially written blocks (p. 575) |
| Latent failure (bit rot) | Loss of successfully written data on a sector (p. 575) |
| Scrubbing | Reading every sector during idle time and repairing unreadable ones (p. 575) |
| Hot swapping | Replacing disks without turning power off (p. 575) |
| Rebuild | Reconstructing a failed disk's data on a new disk (p. 576) |
| Buffer | In-memory area holding blocks read from disk for future requests (p. 578) |
| Read-ahead | Reading consecutive blocks before they are requested (p. 578) |
| Elevator algorithm | Disk-arm scheduling that sweeps outward then inward, serving requests on the way (p. 578) |
| Extent | Run of consecutive blocks allocated to a file at once (p. 579) |
| Fragmentation | A file's blocks scattered over the disk (p. 579) |
| NVRAM / non-volatile write buffer | Non-volatile RAM that absorbs writes and acknowledges them immediately (p. 579) |

## Highlights — must know

### The storage hierarchy

| Level | Medium | Volatile? | Class | Notes from the book |
|---|---|---|---|---|
| 1 | Cache | Yes | Primary | Fastest, most costly, hardware-managed (p. 559) |
| 2 | Main memory | Yes | Primary | Tens of GB (PC) to thousands of GB (servers) (pp. 559–560) |
| 3 | Flash memory | No | Secondary (online) | 1 TB SSD ≈ $250 (2018) (p. 560) |
| 4 | Magnetic disk | No | Secondary (online) | 500 GB–14 TB; 1 TB ≈ $50, 8 TB ≈ $150 (p. 560) |
| 5 | Optical disk | No | Tertiary (offline) | Blu-ray 27–128 GB (p. 560) |
| 6 | Magnetic tape | No | Tertiary (offline) | 1–12 TB, sequential, tens to hundreds of seconds to access (p. 561) |

Going down: cost per bit decreases, access time increases (p. 561).

### Magnetic disk numbers

| Quantity | Value | Page |
|---|---|---|
| Rotation speed | typically 5400–10,000 rpm (12.3.1); range 5400 rpm (90 rps) to 15,000 rpm (250 rps) (12.3.2) | 563, 566 |
| Time per rotation | 4 ms to 11.1 ms | 566 |
| Sector size | typically 512 bytes | 564 |
| Sectors per disk | 2 billion to 24 billion | 564 |
| Seek time | 2–20 ms | 566 |
| Average seek time | 4–10 ms | 566 |
| Average access time | 5–20 ms | 566 |
| Max transfer rate | 50–200 MB/s (100 MB/s max → ~30 MB/s inner tracks) | 566 |
| Block size | 4–16 KB | 566 |
| Random IOPS (4 KB) | 50–200 | 567 |
| Claimed MTTF | 500,000–1,200,000 hours ≈ 57–136 years | 567 |
| Expected life span | about 5 years | 567 |

### Access-time formulas

```
access time            = seek time + rotational latency                       (p. 566)
average seek time      ≈ 1/3 × worst-case seek     (equal sectors per track,
                                                    start/stop time ignored)
                       ≈ 1/2 × maximum seek        (start/stop accounted for)  (p. 566)
average rotational latency = 1/2 × time for one full rotation                 (p. 566)

time per rotation = 60 / rpm seconds
   5,400 rpm =  90 rps -> 11.1 ms per rotation -> 5.55 ms average latency
  15,000 rpm = 250 rps ->  4   ms per rotation -> 2    ms average latency
```

The rotation times are the book's (p. 566); the halved values follow from its "one-half of a rotation" rule.

- Then data transfer begins at the data-transfer rate. For random 4 KB reads, positioning dominates, which is why disk IOPS is only 50–200 (pp. 566–567).

### MTTF reasoning

```
MTTF claim 1,200,000 h, 1000 new disks  ->  one failure every 1,200,000 / 1000 = 1200 h   (p. 567)

array of N disks:   MTTF(some disk fails) = MTTF(disk) / N
  100,000 h, 100 disks  ->  100,000 / 100 = 1000 h  ≈ 42 days                            (p. 570)

mirrored pair, independent failures:
  mean time to data loss = MTTF² / (2 × MTTR)
  100,000² / (2 × 10) = 500 × 10⁶ h  ≈ 57,000 years                                      (p. 571)

realistic mirrored systems: 500,000 – 1,000,000 h  ≈ 55 – 110 years                       (p. 571)
```

- The formula is stated by example only; the book does not derive it (p. 571).

### Flash and SSD numbers

| Quantity | Value | Page |
|---|---|---|
| NAND page | commonly 4096 bytes | 567 |
| Page read latency | 20–100 μs (disk random access: 5–10 ms) | 568 |
| Page write | about 100 μs | 568 |
| Erase (whole erase block) | 2–5 ms | 568 |
| Erase block size | 256 KB–1 MB, 128–256 pages | 568 |
| Erase limit per page | about 100,000–1,000,000 | 568 |
| Transfer rate | ~500 MB/s (SATA) up to 3 GB/s (NVMe PCIe); disk max ~200 MB/s | 568 |
| Random 4 KB reads | ~10,000 IOPS QD-1; ~100,000 QD-32 (SATA); > 350,000 (NVMe PCIe) | 569 |
| Sequential read/write | 400–500 MB/s (SATA 3); 2–3 GB/s (NVMe, PCIe 3.0x4) | 569 |
| Random 4 KB writes | ~40,000 QD-1; ~100,000 IOPS QD-32 | 569 |
| Cost per byte vs disk | around 6–8 × higher | 563 |

Flash translation layer, in short (p. 568):

1. A logical page update is written to an already erased physical page; the mapping changes.
2. The old physical page is marked deleted; each physical page records its logical address.
3. Blocks with many deleted pages are erased after copying live pages elsewhere.
4. Wear leveling puts cold data on heavily erased pages and hot data on lightly erased ones.

### Interfaces and networked storage

| Name | What it is | Numbers |
|---|---|---|
| SATA (SATA-3) | Disk interface | "6 gigabytes per second" nominal (as printed), up to 600 MB/s (p. 562) |
| SAS (v3) | Server disk interface | 12 gigabits per second (p. 562) |
| NVMe | Logical interface for SSDs, used with PCIe | — (p. 562) |
| iSCSI | SCSI commands over IP (SAN) | — (p. 563) |
| Fiber Channel | SAN interconnect | 1.6–12 GB/s by version (p. 563) |
| InfiniBand | Low-latency, high-bandwidth SAN interconnect | — (p. 563) |
| SAN | Networked disks seen as one large reliable (RAID) disk | — (p. 562) |
| NAS | Networked storage with a file-system interface (NFS, CIFS) | — (p. 563) |
| Cloud storage | Accessed via API | tens to hundreds of ms latency (p. 563) |

### Block-level striping

```
n disks, logical block i  ->  disk (i mod n) + 1,  physical block ⌊i / n⌋      (p. 572)

n = 8:  block  0 -> disk 1, physical block 0
        block 11 -> disk (11 mod 8) + 1 = 4, physical block ⌊11/8⌋ = 1
```

### Parity

```
parity bit i = b1[i] XOR b2[i] XOR ... XOR bN[i]                                (p. 572)
lost block   = XOR of the remaining blocks and the parity block

new parity on a write, option (ii):
  P_new = P_old XOR D_old XOR D_new
```

### RAID levels compared

| Level | Organization | Survives | Book's verdict |
|---|---|---|---|
| 0 | Block striping, no redundancy | 0 failures | Only for a few high-performance uses where safety is not critical (pp. 573, 576) |
| 1 | Mirroring with block striping (vendors: 1+0 / 10) | 1 failure per mirrored pair | Best write performance; used for log files; easiest rebuild; choice for moderate storage + high random I/O (pp. 573, 576–577) |
| 5 | Block-interleaved distributed parity over N + 1 disks | 1 failure | Lower storage overhead than 1; preferred for read-mostly data; random write = 2 reads + 2 writes (pp. 573, 576–577) |
| 6 | P + Q redundancy (Reed–Solomon), 2 redundant bits per 4 data bits | 2 failures | Best reliability; performance like 5; higher storage cost than 5; for safety-critical data (pp. 574, 577) |
| 2, 3, 4 | — | — | Not used in practice; 4 = all parity on one disk (pp. 572–573) |

RAID 5 layout with five disks, parity Pk for blocks 4k..4k+3 on disk k mod 5 (p. 574):

```
         disk 0  disk 1  disk 2  disk 3  disk 4
set 0:    P0      0       1       2       3
set 1:    4       P1      5       6       7
set 2:    8       9       P2      10      11
set 3:    12      13      14      P3      15
set 4:    16      17      18      19      P4
```

Choice factors (p. 576): extra-disk cost; IOPS requirements; performance with a failed disk; performance during rebuild.

### Hardware RAID features

| Feature | Purpose | Page |
|---|---|---|
| NVRAM write log | Complete interrupted writes after power failure (no resync needed) | 575 |
| Resynchronizing | Software RAID's background scan for inconsistent blocks after power failure | 575 |
| Scrubbing | Detect and repair latent sector failures in idle time | 575 |
| Hot swapping | Replace disks without power-off; lowers mean time to repair | 575 |
| Spare disk | Immediate replacement on failure | 575 |
| Redundant power, interfaces, interconnects | Remove single points of failure | 576 |

### Disk-block access techniques

| Technique | Idea | Helps | Page |
|---|---|---|---|
| Buffering | Keep read blocks in memory | Repeated access | 578 |
| Read-ahead | Read following blocks of the track early | Sequential, not random | 578 |
| Scheduling | Order requests to minimize arm movement (elevator) | Many queued requests | 578–579 |
| File organization | Consecutive blocks, extents, defragmentation | Sequential scans | 579 |
| Non-volatile write buffers | NVRAM acknowledges writes, controller reorders them | Update-intensive workloads | 579–580 |

## Illustrations

Storage device hierarchy (Figure 12.1, p. 562):

```
            cache            ^  faster, more expensive per bit
         main memory         |       (volatile above this line)
  ------------------------------------------------------------
         flash memory        |       (non-volatile from here down)
        magnetic disk        |
         optical disk        |
        magnetic tapes       v  slower, cheaper per bit

  primary   = cache, main memory
  secondary = flash, magnetic disk           (online)
  tertiary  = optical jukeboxes, tape        (offline)
```

Schematic of a magnetic disk (after Figure 12.2, p. 564):

```
                spindle
                   |              arm assembly
     platter --> ==|==  <--- head ======+
                   |                    |
     platter --> ==|==  <--- head ======+==== arm (all heads move together)
                   |                    |
     platter --> ==|==  <--- head ======+
                   |
   top view of one surface:
        .-----------------.
       /  .-----------.    \      track t  = one ring
      |  /  .-----.    \    |     sector s = arc of a track (512 B)
      | |  ( spin )     |   |     cylinder c = track t on every platter
      |  \  '-----'    /    |
       \  '-----------'    /      outer tracks hold more sectors
        '-----------------'
```

Anatomy of one random disk read:

```
request issued
   |-- seek time --------|-- rotational latency --|-- transfer --|
   (arm moves to track)   (sector rotates under)   (data-transfer rate)
   |<------------ access time ------------------->|
```

RAID levels with four disks' worth of data (after Figure 12.4, p. 573):

```
(a) RAID 0: nonredundant striping
    [D] [D] [D] [D]

(b) RAID 1: mirrored disks
    [D] [D] [D] [D]   [C] [C] [C] [C]

(c) RAID 5: block-interleaved distributed parity
    [D/P] [D/P] [D/P] [D/P] [D/P]        P blocks rotate over all five disks

(d) RAID 6: P + Q redundancy
    [D/P/Q] x 6 disks                    P and Q blocks rotate over all six disks
```

RAID 6 placement derived from the text's rule (Pk on disk k mod 6, Qk on disk (k + 1) mod 6, p. 574). This table is computed from the rule, not copied from the figure:

```
         disk 0  disk 1  disk 2  disk 3  disk 4  disk 5
set 0:    P0      Q0      0       1       2       3
set 1:    4       P1      Q1      5       6       7
set 2:    8       9       P2      Q2      10      11
```

Flash write path through the flash translation layer (p. 568):

```
update logical page L
   |
   v
write new data to an erased physical page p2, record L in p2's tag area
mark old physical page p1 "deleted"; translation table: L -> p2
   |
   v (later, in background)
erase block with many deleted pages:
   copy its live pages elsewhere, update table, erase block (2–5 ms)
wear leveling: hot data -> rarely erased pages, cold data -> often erased pages
```

Elevator algorithm (p. 578):

```
inner track                                         outer track
  0    5    10   15   20   25   30   35   40   45
  arm starts at 10, moving outward; requests at 3, 18, 27, 41

  10 --> 18 --> 27 --> 41   (no more requests farther out: reverse)
                41 --> 3    (no more requests farther in: reverse, new cycle)
```

The track numbers are an illustration of the described behavior, not an example from the book.

Non-volatile write buffer (pp. 579–580):

```
DB requests write(block)
      |
      v
controller --> NVRAM buffer --> "write done" to OS immediately
                    |
                    v  later, reordered (e.g. elevator)
                  disk
after crash: pending NVRAM writes are flushed to disk
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 12 | Elmasri & Navathe Ch 16 |
|---|---|---|
| Hierarchy | Six levels, primary/secondary/tertiary, volatile split between main memory and flash (pp. 561–562) | Same three classes (16.1); Table 16.1 gives access times (main memory 30 ns, SSD 50 μs, disk 10 ms, tape 10–80 s) |
| Disk delay terms | Seek time, **rotational latency**, data-transfer rate, IOPS (pp. 566–567) | Seek time, **rotational delay**, block transfer time, bulk transfer rate (16.2.1) |
| Average seek | Explicit: ≈ 1/3 worst case ideally, ≈ 1/2 in practice (p. 566) | Gives seek ranges only (5–10 ms desktop, 3–8 ms server) |
| Rotation examples | 5400 rpm → 11.1 ms, 15,000 rpm → 4 ms per rotation (p. 566) | 15,000 rpm → 2 ms average, 10,000 rpm → 3 ms average (16.2.1) |
| Reliability measure | **MTTF**, with footnote that MTBF = MTTF + repair time (p. 567) | **MTBF**; the IV1351 slides also use array MTBF = MTBF / n |
| Array failure example | 100,000 h / 100 disks = 1000 h ≈ 42 days (p. 570) | 200,000 h / 100 disks = 2000 h ≈ 83.3 days (16.10.1) |
| Mirrored data-loss example | 100,000² / (2 × 10) = 500 × 10⁶ h ≈ 57,000 years (p. 571) | 200,000² / (2 × 24) = 8.33 × 10⁸ h ≈ 95,028 years (16.10.1). Same formula, different inputs |
| Block striping | Block i → disk (i mod n) + 1, physical block ⌊i/n⌋ (disks numbered from 1) (p. 572) | Block j → disk (j mod m) (disks numbered from 0) (16.10) |
| RAID levels | Only 0, 1, 5, 6; 2–4 declared obsolete; RAID 1 = mirroring *with* striping; 1+0 vs 0+1 discussed (pp. 572–574) | All of 0–6 plus 0+1; RAID 1 = mirroring on two disks (16.10.3) |
| RAID operations | Scrubbing, latent failures, resync, hot swap, spare disks, RAID 5 write = 2 reads + 2 writes (pp. 575–577) | Not covered at this depth |
| Flash / SSD | Detailed: NAND pages, erase blocks, FTL, wear leveling, IOPS at QD-1/QD-32 (pp. 567–569) | Shorter (16.2.3): controller + NAND, wear-leveling, cost per GB, DRAM SSDs |
| Interfaces and networks | SATA, SAS, NVMe/PCIe, SAN, NAS, iSCSI, FC, InfiniBand, cloud storage (pp. 562–563) | SAN, NAS, iSCSI, FCIP, FCoE, automated storage tiering, object storage (16.11) — wider |
| Block-access techniques | Buffering, read-ahead, elevator scheduling, extents/fragmentation, NVRAM write buffers (pp. 578–580) | Six techniques in 16.2.2, which also include a **log disk**; plus double buffering (16.3) |
| Buffer manager | Deferred to Section 13.5 (p. 578) | In this chapter: buffer pool, pin-count, dirty bit, LRU/clock/FIFO/MRU (16.3) |
| Records, files, hashing | Chapters 13, 14 and 24 | Same chapter (16.4–16.9) |
| Tape | Generic (1–12 TB, tape libraries) (p. 561) | LTO-6 2.5 TB at 160 MB/s, SL8500 library (16.2.4) |

Where they agree: block is the transfer unit; positioning dominates random access; mirroring doubles read rate but not single-read transfer rate; RAID 1 suits logs; RAID 5 is a common choice for read-heavy bulk storage; SAN is block-level, NAS is file-level.

## Common pitfalls

- Average rotational latency is **half** a rotation, not a full one: 15,000 rpm gives 4 ms per rotation and 2 ms average latency.
- Average seek is **one-third** of worst case only under the idealized assumptions (equal sectors per track, no start/stop time). With those included the book says about **one-half** (p. 566).
- Access time is seek + latency and ends when transfer **begins**; it does not include transfer time (p. 566).
- MTTF of 1,200,000 hours does **not** mean a disk lasts 136 years. It is a failure rate for new disks; real life span is about 5 years (p. 567).
- Adding disks without redundancy **lowers** reliability: MTTF of "some disk fails" is MTTF / N (p. 570).
- In this book RAID 1 means mirroring **with** striping. Vendors may call that 1+0 or 10, and RAID 0+1 is a different, weaker arrangement under failure (p. 573).
- RAID 5 parity is **distributed**; a single dedicated parity disk is RAID 4, which is not used (p. 573).
- RAID 5 is cheap on storage but **expensive for random writes** (2 reads + 2 writes); that is why RAID 1 is preferred for high random I/O and log files (pp. 576–577).
- Striping alone (RAID 0) gives **no** reliability. Mirroring alone gives no extra single-read transfer rate, only more reads per second (pp. 571–572).
- Block-level striping in this chapter numbers disks from 1 ((i mod n) + 1), while the RAID 5/6 layouts use disk k mod 5 / k mod 6, i.e. from 0. Check which convention a question uses.
- A flash page cannot be overwritten in place; updates go to a new erased page and erasing happens per **erase block**, not per page (p. 568).
- Flash "page" (4 KB read unit) and flash "block" (erase block of 128–256 pages) differ from a disk "block" (logical allocation unit, 4–16 KB) (pp. 567–568).
- SAN presents a **disk**; NAS presents a **file system** (pp. 562–563).
- Read-ahead helps sequential access, not random access (p. 578).
- Reordering writes is only safe with a **non-volatile** write buffer; otherwise crash recovery's write-order assumptions break (p. 580).

## Self-check

1. Name the six media of Figure 12.1 in order and say which are volatile and which are primary, secondary and tertiary storage.
2. A disk rotates at 15,000 rpm and has a worst-case seek of 12 ms. Using the book's idealized rule, estimate the average seek time and the average rotational latency.
3. Why can a disk with a 100 MB/s maximum transfer rate deliver only about 30 MB/s on some tracks?
4. Vendors claim an MTTF of 1,200,000 hours. What does that mean for a population of 1000 new disks, and why is it not a 136-year lifetime?
5. Compute the MTTF of some disk failing in an array of 100 disks with MTTF 100,000 hours, and the mean time to data loss of a mirrored pair with MTTF 100,000 hours and mean time to repair 10 hours.
6. With block-level striping over 8 disks, where is logical block 11 stored?
7. In a 5-disk RAID 5 array, on which disk is parity block P3 stored, and which data blocks does it protect?
8. Why does a single random block write in RAID 5 cost four I/Os, and which RAID level does the book recommend for log files?
9. Why can a flash page not simply be overwritten, and what does the flash translation layer do about it?
10. What are scrubbing and hot swapping, and what problem does each address?

<details><summary>Answers</summary>

1. Cache, main memory, flash memory, magnetic disk, optical disk, magnetic tapes. Cache and main memory are volatile and primary; flash and magnetic disk are non-volatile secondary (online); optical-disk jukeboxes and tape are non-volatile tertiary (offline) (pp. 561–562).
2. Average seek ≈ 1/3 × 12 ms = 4 ms (the book notes it is closer to 1/2, i.e. 6 ms, once start/stop time is counted). 15,000 rpm = 250 rotations per second = 4 ms per rotation, so average latency = 2 ms (p. 566).
3. Inner tracks are shorter and hold fewer sectors, so less data passes under the head per rotation. The book's example is a 100 MB/s disk sustaining around 30 MB/s on inner tracks (pp. 564, 566).
4. On average one of the 1000 disks fails every 1,200,000 / 1000 = 1200 hours. The figure is computed from the failure probability of new disks; real disks last about 5 years and fail more often once a few years old (p. 567).
5. 100,000 / 100 = 1000 hours, around 42 days (p. 570). Mirrored: 100,000² / (2 × 10) = 500 × 10⁶ hours, about 57,000 years, assuming independent failures (p. 571).
6. Disk (11 mod 8) + 1 = 4, physical block ⌊11/8⌋ = 1 (p. 572).
7. Disk 3 mod 5 = 3 (counting disks from 0); it covers logical blocks 4·3 to 4·3 + 3, i.e. 12, 13, 14, 15 (p. 574).
8. The controller must read the old data block and old parity block (2 reads), then write the new data block and new parity block (2 writes). RAID 1 is recommended for log files because it offers the best write performance (pp. 576–577).
9. Flash pages must be erased before being rewritten, and erasure works only on a whole erase block (256 KB–1 MB, 2–5 ms) and is limited to about 100,000–1,000,000 cycles. The flash translation layer remaps logical pages to already erased physical pages, marks old pages deleted, erases blocks later after copying live pages, and does wear leveling (p. 568).
10. Scrubbing reads every sector during idle periods and rebuilds unreadable ones from the other disks, catching latent failures (bit rot) before a second failure turns them into data loss. Hot swapping replaces failed disks without powering off, lowering mean time to repair for 24 × 7 systems (p. 575).

</details>
