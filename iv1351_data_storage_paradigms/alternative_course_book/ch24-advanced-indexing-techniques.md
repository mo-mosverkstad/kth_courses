# Chapter 24 — Advanced Indexing Techniques

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Nine: Advanced Topics · pp. 1175–1205
> **IV1351 relevance:** **Supporting.** Extends Lecture 7 (Indexing): Bloom filters, LSM trees, bitmap indices, spatial indices, and dynamic hashing (extendable and linear hashing).
> **Main course book:** Elmasri & Navathe [Ch 17](../course_book/ch17-indexing-and-physical-design.md) (bitmap and other indexes) and [Ch 16](../course_book/ch16-disk-storage-file-structures-hashing.md) §16.8 (extendible and linear hashing).

## At a glance

- Chapter 14 covered B+-trees in detail but only outlined hashing, write-optimized indices, bitmap indices and spatial indices. This chapter fills in those details: the LSM tree and its variants, bitmap indices, quadtrees and R-trees, and hashing with dynamic hashing (p. 1175).
- **Bloom filter**: a bitmap of a few times n bits (typically 10n) plus k hash functions. A 0 at any of the k positions proves absence; all 1s means "maybe present". With 10n bits and k = 7 the false-positive rate is about 1% (pp. 1175–1176).
- **LSM tree**: an in-memory B+-tree L0 plus on-disk B+-trees L1 … Lk, each about k times bigger than the one before. Entries move down by sequential merges, so random I/O on inserts is replaced by fewer sequential I/Os. Deletes and updates are inserted as special entries and resolved at lookup and merge time (pp. 1176–1179).
- **Stepped-merge index**: up to k trees per level, merged only when a level is full. Each entry is written once per level (write amplification about log_k(I/M) instead of (k/2)·log_k(I/M)), at the price of more tree lookups, which per-tree Bloom filters largely remove for point lookups (pp. 1179–1181).
- **Bitmap indices**: one bitmap per attribute value. Multi-key selections become and/or/not over bitmaps, computed a word (32 or 64 bits) at a time. Negation needs the **existence bitmap** (and the null bitmap). Counting 1-bits uses a 256-entry lookup table. Bitmaps can replace record-id lists in B+-tree leaves for very frequent values (pp. 1182–1186).
- **Spatial indices**: PR quadtrees and region quadtrees split space into four equal quadrants. **R-trees** are balanced, B+-tree-like trees of bounding boxes; boxes may overlap, so searches can follow several paths. Node splits use heuristics such as the **quadratic split** (pp. 1186–1190).
- **Hash indices**: static hashing with good hash functions, overflow chaining (closed addressing) versus open addressing. **Extendable hashing** uses the first i bits of a 32-bit hash value to index a bucket address table and splits one bucket at a time. Linear hashing is only named (pp. 1190–1203).
- Most databases use B+-trees, not hash indices, for disk-based data. Hash indices are mainly used in memory, for example in hash joins (p. 1203).

## Section by section

### Chapter introduction

- Chapter 14 introduced indexing and covered B+-trees in detail. Hashing, write-optimized indices, bitmap indices and spatial indices were only briefly outlined there. This chapter gives detailed coverage of the LSM tree and its variants, bitmap indices, quadtrees and R-trees, and hashing including dynamic hashing (p. 1175).

### 24.1 Bloom Filter

- A **Bloom filter** is a probabilistic data structure that checks membership of a value in a set using very little space, at a small risk of **overestimating** the set (p. 1175).
- It is basically a bitmap. For a set of n values the bitmap has a few times n bits, typically **10n**, and the filter has several hash functions associated with it (p. 1175).
- With one hash function h(): all bits start at 0. For each value v in the set, compute h(v), whose range is 1 to 10n, and set bit h(v) to 1 (p. 1175).
- Lookup of v: if bit h(v) = 0, v cannot possibly be in the set. If it is 1, v **may** be present. Another value v′ in the set with h(v′) = h(v) can set the bit, so the lookup gives a **false positive** (p. 1175).
- To reduce false positives, use **k independent hash functions** hᵢ(), i = 1..k, k > 1. Inserting v sets all k bits hᵢ(v). A query computes the same k positions. v is **absent if even one of the bits is 0**, otherwise it is judged potentially present (pp. 1175–1176).
- Example: with 10n bits and **k = 7** hash functions, the false-positive rate is **about 1%** (p. 1176). The chapter gives no closed-form false-positive formula, only this figure.
- There are no false negatives: a value that was inserted always finds all its bits set (follows from the description).

### 24.2 Log-Structured Merge Tree and Variants

- B+-trees are not efficient for workloads with a very high number of writes (Section 14.8). Chapter 14 briefly described the LSM tree (14.8.1) and the buffer tree (14.8.2). This section expands on the LSM tree, repeating some basic material (p. 1176).
- **Key idea**: replace random I/O operations during tree inserts, updates and deletes with a smaller number of sequential I/O operations (p. 1176).
- An LSM tree consists of several B+-trees: an in-memory tree **L0** and on-disk trees **L1, L2, …, Lk**, where k is called the **level**. Figure 24.1 shows k = 3 (p. 1176).
- A lookup searches each of L0, …, Lk separately and merges the results (assuming no updates or deletes for now) (p. 1176).

**24.2.1 Insertion into LSM Trees**

- A new record goes into the in-memory B+-tree L0, which gets a fairly large amount of memory. When L0 fills its memory, data moves to a B+-tree on disk (p. 1177).
- If L1 is empty, the whole of L0 is written to disk as the initial L1. Otherwise, the leaf level of L0 is scanned in increasing key order and merged with the leaf level of L1 (also scanned in key order). The merged entries build a **new** B+-tree bottom-up, which replaces the old L1. Either way, L0 is then emptied and accepts new inserts (p. 1177).
- All leaf entries of the old L1, including leaves with no updates, are copied to the new tree instead of being inserted into existing L1 nodes. Benefits (p. 1177):
  - the leaves of the new tree are sequentially located, avoiding random I/O in later merges;
  - the leaves are full, avoiding partially occupied leaves caused by page splits.
- Cost: the **entire contents of the tree are copied** each time entries move from L0 to L1 (p. 1177).
- On a distributed file system (Section 21.6) copying to a new tree is often unavoidable anyway, because most such systems do not support updates to an already created block (p. 1177).
- Sizing: the maximum size of L1 is k times the target size of L0, and each Li+1 is k times Li. When Li reaches its maximum it is merged into Li+1, and so on downwards (p. 1177).
- If each leaf of Li holds m entries, m/k entries map to a single leaf of Li+1. k is chosen so that m/k is reasonable, say 10. With M = size of L0, a tree at level Li has size **kⁱM**. The number of levels is roughly **r = log_k(I/M)**, where I is the total size of the index entries (p. 1177).
- I/O per insert: at each level, m/k inserts are done with one I/O, and each entry is inserted once per level, so the total is **(k/m)·log_k(I/M)** I/Os per insert. As long as **r = log_k(I/M) < m/k**, an LSM tree needs fewer I/Os per insert than direct B+-tree insertion (pp. 1177–1178).
- The book's example: "If, for example, r = 10 and k = 10, the in-memory index needs to be greater than 1% of the total index size to get a benefit". The benefit of fewer seeks exists even if L0 is much smaller (p. 1178).
- Even when r > m/k and there is no I/O-count benefit, sequential I/O still replaces random I/O (p. 1178).
- To avoid many levels, **range-partition** the relation and build one LSM tree per partition. This fits parallel systems, where partitions can be dynamically repartitioned when too large (Sections 21.2, 21.3.3). The price is one in-memory L0 per partition (p. 1178).

**24.2.2 Rolling Merges**

- Merging a full level all at once causes bursts of I/O with idle I/O capacity in between. Instead, merging is continuous: a **rolling merge** (p. 1178).
- A few pages of Li are merged into the matching pages of Li+1 at a time and removed from Li, whenever Li is close to its target size. The next rolling merge restarts just after where the previous one stopped, so the scan is sequential, and wraps to the start of the tree at the end (p. 1178).
- Enough leaves are merged at a time that seek time is small compared with transfer time (p. 1178).

**24.2.3 Handling Deletes and Updates**

- A **delete** inserts a new **deletion entry** naming the index entry to be deleted. Inserting it is identical to inserting a normal entry (pp. 1178–1179).
- Lookups gain a step: they retrieve entries from all trees and merge them in key order. A deletion entry and its original entry have the same key, so both are found, and the deleted entry is filtered out of the result (p. 1179).
- During a merge, an entry in one tree and a matching deletion entry in the other meet (same key) and **both are discarded** (p. 1179).
- An **update** inserts an **update entry**. Lookups match it with the original entry and return the latest value. The update is actually applied during a merge, after which the update entry is discarded (p. 1179).

**24.2.4 The Stepped-Merge Index**

- A variant with **multiple trees per level** and a different insertion scheme (Figure 24.2). The name comes from an early paper. In the developer community, the basic LSM tree, the stepped-merge index and other variants are all called LSM trees; the book says "basic LSM tree" and "stepped-merge index" to be precise (p. 1179).

*24.2.4.1 Insertion Algorithm*

- Data first goes to an in-memory L0. When L0 is full it is **written to disk as-is**, not merged into L1. Repeating this gives several on-disk L0 trees, L0¹, L0², …, each a B+-tree written with sequential I/O only (p. 1180).
- Many trees make lookups expensive, so once a level Li has **k** trees, they are all merged into one new tree at level Li+1: their leaves are read sequentially, keys merged in sorted order, and the Li+1 tree built bottom-up. Reads and writes are sequential (p. 1180).
- After a merge, queries use the merged tree, and the originals are deleted once ongoing searches finish (p. 1180).
- **Benefit**: entries are written only once per level. In the basic LSM tree, each merge into Li+1 reads and rewrites the whole Li+1 tree, so on average each record is read and written back **k/2 times per level**, a total of **k·log_k(I/M)** I/Os. The stepped-merge index writes each record once per level and reads it once when merging into the next, about **2·log_k(I/M)** I/Os (p. 1180).
- **Write amplification** = total bytes written across all levels for inserting an entry, divided by the entry size. It is obtained from the I/O formulas by ignoring reads. For a B+-tree where each leaf gets on average one update before being written back, it is page size / entry size (p. 1180). Numbers in the Highlights.
- Like the basic LSM tree, the stepped-merge index needs **no random I/O** on insert, so B+-trees do even worse than the write-amplification figures suggest (p. 1181).
- Optimizations: while merging k trees at Li into Li+1, trees at levels Lj, j < i, can be merged in at the same time, so entries skip levels. With idle capacity, a level can be merged with fewer than k trees. In long quiet periods all levels could be merged into a single tree at some level r (p. 1181).

*24.2.4.2 Lookup Operations Using Bloom Filters*

- Every tree must be searched, so in the worst case a lookup visits k trees per level: **k·log_k(I/M)** tree lookups, versus **log_k(I/M)** for a basic LSM tree (p. 1181).
- Example: I = 100M and k = 5 gives **15 tree traversals** for stepped-merge versus **3** for the LSM tree. Usually a key is in only one tree, so all other traversals fail (p. 1181).
- For **point lookups**, most systems keep **one Bloom filter per tree**, built on the tree's keys. If the filter says absent, the tree is skipped; otherwise the tree is searched (p. 1181).
- With 10n bits and 7 hash functions (1% false positives), a lookup of a present key accesses on average just slightly more than one tree, so performance is only slightly worse than a regular B+-tree (p. 1181).
- Memory: about **10I bits** for I key values. Some filters may be kept on flash to save memory (p. 1181).
- **Range lookups cannot use Bloom filters** (there is no unique hash value), so all trees must be searched (p. 1181).

**24.2.5 LSM Trees For Flash Storage**

- LSM trees were designed for the write and seek costs of hard disks. Flash has no seek, so avoiding random I/O matters less (p. 1182).
- Flash does not allow in-place update: writing one byte rewrites the whole page to a new location, and the old location must eventually be erased, which is expensive. The lower write amplification of LSM variants therefore gives substantial benefits on flash (p. 1182).

### 24.3 Bitmap Indices

- A bitmap index is a specialized index for easy querying on **multiple keys**. Bitmaps work best for attributes with a **small number of distinct values** (p. 1182).
- Records must be numbered sequentially from, say, 0, and record n must be easy to retrieve. This is easy with fixed-size records on consecutive blocks: the record number translates to a block number and an offset in the block (p. 1182).
- Column-oriented storage (Section 13.6) stores attributes in arrays, so the attribute of the ith record is easy to reach. Bitmap indices are therefore particularly useful with columnar storage (p. 1182).
- Running example: relation **instructor_info** with `gender` ∈ {m, f} and `income_level` with 5 levels: L1: 0–9999, L2: 10,000–19,999, L3: 20,000–39,999, L4: 40,000–74,999, L5: 75,000–∞ (p. 1182).

**24.3.1 Bitmap Index Structure**

- A bitmap is an array of bits. In its simplest form, a bitmap index on attribute A of r has **one bitmap per value** A can take, each with as many bits as there are records. Bit i of the bitmap for vⱼ is 1 if record i has value vⱼ for A, else 0 (p. 1182).
- Figure 24.3 shows bitmaps for gender and income_level on five records (p. 1183); reproduced in the Highlights.
- A single-value selection such as gender = m is not helped much: it would let us read only matching records, but almost every disk block would be read anyway (p. 1183).
- Bitmaps pay off for **selections on multiple keys** (p. 1183):

```sql
select *
from instructor_info
where gender = 'f' and income_level = 'L2';
```

  Intersect (logical and) the bitmap for f (01101) with the bitmap for L2 (01000), giving **01000** (p. 1183).
- With 2 and 5 values, about 1 in 10 records satisfies a combined condition, and further conditions make the fraction smaller. The system finds the 1-bits in the intersection and fetches those records. If the fraction is large, scanning the whole relation is still cheaper (pp. 1183–1184).
- **Counting** is another important use: count the 1-bits in the intersection to answer "how many women have income level L2" without accessing the relation (p. 1184).
- **Size**: records are at least tens to hundreds of bytes, but take 1 bit in a bitmap, so one bitmap usually takes less than 1% of the relation. With 100-byte records, one bitmap is **1/8 of 1%** of the relation. An attribute with eight values needs eight bitmaps, together **1%** of the relation (p. 1184). (The extraction prints "18 of 1 percent"; the value is 1/8.)
- **Deletion** leaves gaps, because shifting records or record numbers would be too expensive. An **existence bitmap** has bit i = 0 if record i does not exist and 1 otherwise. **Insertion** must not change other records' numbers, so it appends at the end of the file or reuses deleted slots (p. 1184).

**24.3.2 Efficient Implementation of Bitmap Operations**

- Intersection can be a for-loop over bits, but it is much faster with **bit-wise and** instructions on 32- or 64-bit words: one instruction computes the and of 32 or 64 bits at once (p. 1184).
- 1 million records give 1 million bits per bitmap, "equivalently 128 kilobytes". Intersecting two bitmaps takes only **31,250** instructions with 32-bit words (p. 1184).
- **Union** (or of two conditions) works the same with bit-wise or (p. 1184).
- **Complement** handles negation such as `not (income_level = L1)`. Simply complementing the L1 bitmap is wrong if records were deleted (their 0-bits become 1) or if the attribute is null (0 in the L1 bitmap, 1 in the complement). So the complement is **intersected with the existence bitmap**, and, for nulls, also with the **complement of the bitmap for null** (p. 1185). Footnote 1: predicates such as `is unknown` complicate this further and generally need an extra bitmap tracking unknown results (p. 1185).
- **Counting 1-bits**: keep an array of 256 entries where entry i is the number of 1-bits in the binary form of i. For each byte of the bitmap, index the array and add to a running total. The number of additions is **1/8 of the number of tuples**. An array of 2¹⁶ = 65,536 entries indexed by pairs of bytes is faster still, at higher storage cost (p. 1185).
- The chapter does not describe bitmap compression schemes; Section 24.3.3 calls bitmaps in B+-tree leaves "a compressed storage mechanism" (p. 1186).

**24.3.3 Bitmaps and B+-Trees**

- For relations where a few values are extremely common and others rare, bitmaps can be combined with B+-trees. A B+-tree leaf normally keeps, per value, a list of record identifiers of at least 32 bits each. For a value that occurs in many records, store a bitmap instead (p. 1185).
- Example: value vᵢ occurs in **1/16** of the records, N records, 64-bit record identifiers. Bitmap = N bits. List = 64 · N/16 = **4N bits**. The bitmap wins (p. 1185).
- Break-even with 64-bit identifiers: if fewer than **1 in 64** records have the value, the list is smaller; if more, the bitmap is smaller (pp. 1185–1186).
- So bitmaps serve as compressed storage in B+-tree leaves for very frequent values (p. 1186).

### 24.4 Indexing of Spatial Data

- Spatial indices must support range and nearest-neighbor queries efficiently (Section 14.10.1). Chapter 14 gave an overview of k-d trees, quadtrees and R-trees and showed range queries on k-d trees. This section details quadtrees and R-trees only (p. 1186).
- Spatial indices must also index regions: line segments, rectangles, polygons. k-d trees and quadtrees have extensions for this, but an object that crosses a partitioning line must be **split** and stored in each subtree it touches, which wastes storage and slows queries. R-trees were developed for such objects (p. 1186).

**24.4.1 Quadtrees**

- A quadtree represents two-dimensional data; Figure 24.4 shows a division of space by a quadtree (p. 1186).
- Each node covers a rectangular region; the root covers the whole space. Each nonleaf node divides its region into **four equal-sized quadrants** and has four children. A leaf holds between zero and a fixed maximum number of points; if a region has more, children are created. In Figure 24.4 the maximum per leaf is 1 (p. 1187).
- This is a **PR quadtree**: it stores **points**, and space is divided by **regions**, not by the actual points stored (p. 1187).
- A **region quadtree** stores array (raster) data. A node is a leaf if all array values in its region are the same; otherwise it is split into four equal children. Each node corresponds to a subarray; leaves are a single element or many elements with one value (p. 1187).

**24.4.2 R-Trees**

- An **R-tree** indexes points, line segments, rectangles and other polygons. It is a **balanced** tree with the indexed objects in leaves, like a B+-tree, but each node has a **rectangular bounding box** instead of a range of values (p. 1187).
- Bounding box of a leaf: the smallest axis-parallel rectangle containing all objects in the leaf. Of an internal node: the smallest axis-parallel rectangle containing its children's boxes. Of an object: the smallest axis-parallel rectangle containing the object (p. 1187).
- Internal nodes store children's bounding boxes and child pointers. Leaves store the objects and optionally their bounding boxes, which speed up overlap checks: a query rectangle that misses an object's box cannot overlap the object. For rectangles the box is the object itself (p. 1187).
- Figure 24.5 shows rectangles A–I, bounding boxes BB1–BB3 and the tree. Boxes are drawn with extra space for clarity; really each side of a box touches at least one contained object or box (pp. 1187–1188).
- **Search**: sibling boxes may **overlap**, unlike ranges in B+-trees, k-d trees and quadtrees. A point search follows **every** child whose box contains the point, so several paths may be searched. An intersection query descends into every node whose rectangle intersects the given object (p. 1188).
- **Insert** (p. 1188):
  - Ideally pick a leaf with free space whose box contains the object's box, but such a leaf may not exist, and finding it may need exploring many children.
  - Heuristic: descending from the root, if some children's boxes contain the object's box, choose one **arbitrarily**. Otherwise choose the child whose box has the **maximum overlap** with the object's box.
  - At a full leaf, split (and propagate splits upward) as in a B+-tree. The tree stays balanced, and all bounding boxes are kept consistent (pp. 1188–1189).
- **Splitting** is the main difference from B+-trees. In one dimension a midpoint splits entries in half; in more dimensions it is not always possible to split into two sets with non-overlapping boxes. Heuristics: split S into S1 and S2 with **minimum total area** of bounding boxes, or with **minimum overlap**. These are expensive, so cheaper heuristics such as the **quadratic split** are used, named because it takes time quadratic in the number of entries (p. 1189). Algorithm in the Highlights.
- **Deletion**: like B+-tree deletion, borrowing from or merging with siblings when a node is underfull. Alternatively, redistribute all entries of underfull nodes to siblings to improve clustering (p. 1189). Variants are R*-trees and R+-trees (p. 1189).
- **Trade-offs**: R-trees store each object once and can easily keep nodes at least half full, so storage efficiency beats k-d trees and quadtrees. Querying may be slower because several paths are searched. Spatial joins are simpler with quadtrees, since all quadtrees on a region partition it the same way. R-trees are popular in spatial databases because of their storage efficiency and similarity to B-trees (pp. 1189–1190).

### 24.5 Hash Indices

- Extends Section 14.5 (p. 1190).

**24.5.1 Static Hashing**

- K = set of all search-key values, B = set of all bucket addresses, and a hash function h maps K to B. In a **hash index** buckets hold index entries with record pointers; in a **hash file organization** buckets hold the records. The book uses "hash index" for both from here on (p. 1190).
- Figure 24.6: a secondary hash index on `instructor` with search key ID. The hash function is the **sum of the digits of the ID modulo 8**, with eight buckets of size 2. One bucket has an **overflow bucket**. ID is a primary key, so each key has one pointer; in general several pointers per key are possible (p. 1190).
- Hash indices answer **point queries** efficiently but not **range queries** (lb, ub): a good hash function scatters values randomly, so there is no "next bucket in sorted order", and values in a range are spread across many or all buckets, so all buckets must be read (p. 1190).
- Deletion of key Kᵢ: compute h(Kᵢ), search that bucket, delete. With many duplicates of a key, many entries may need scanning, which can be **linear in the number of records** in the worst case (p. 1190).
- With static hashing the set of buckets is fixed at creation. If the relation grows far beyond expectations, overflow chains become long. The index can be rebuilt with a multiple of the buckets (say by a factor of 1.5 to 2) when the record count exceeds the estimate by some margin. Many systems do this for **in-memory** hash indices, but for large disk-resident relations it is disruptive, which motivates dynamic hashing (p. 1191).

*24.5.1.1 Hash Functions*

- Worst hash function: all keys to one bucket, so every lookup scans every record. Ideal: keys spread uniformly so every bucket has the same number of records (p. 1192).
- Desired properties, since the stored keys are not known at design time (p. 1192):
  - **Uniform**: each bucket gets the same number of search-key values from the set of all *possible* values.
  - **Random**: in the average case each bucket gets nearly the same number of values regardless of the actual key distribution; the hash value is not correlated with any externally visible ordering (alphabetic, length).
- Example 1: 26 buckets on `dept_name` by first letter. Simple, but not uniform, since more names start with B and R than with Q and X (p. 1192).
- Example 2: `salary` from $30,000 to $130,000 split into 10 ranges ($30,000–$40,000, $40,001–$50,000, …). Uniform over possible values but **not random**: salaries of $60,001–$70,000 are far more common than $30,001–$40,000, so records are unevenly spread. A random function spreads records evenly as long as each key occurs in only a small fraction of records; a key occurring in a large fraction overloads its bucket whatever the function (p. 1192).
- Typical hash functions compute on the binary representation of the key's characters. A simple one sums the character codes and takes the sum modulo the number of buckets. Figure 24.7 applies it with eight buckets on `dept_name`, taking the ith letter as integer i (p. 1193).
- A better string hash for string s of length n, s[i] = ith byte (p. 1193):

```
h(s) = s[0] * 31^(n-1) + s[1] * 31^(n-2) + ... + s[n-1]
```

  Computed by starting at 0 and, for each character from first to last, multiplying by 31 and adding the character. Fixed-size integers make every step implicitly modulo (largest integer + 1). The result modulo the number of buckets is used for indexing (p. 1193).
- A bad hash function can make lookup proportional to the number of keys; a good one gives a small constant average lookup time (p. 1194).

*24.5.1.2 Handling of Bucket Overflows*

- **Bucket overflow** occurs when the target bucket has no space (p. 1194). Causes:
  - **Insufficient buckets**: n_B must satisfy n_B > n_r / f_r (n_r records, f_r records per bucket), assuming n_r is known when h is chosen.
  - **Skew** (bucket skew): some buckets get more records, because (1) several records share a search key, or (2) h distributes keys nonuniformly.
- To reduce overflow, use **(n_r / f_r) · (1 + d)** buckets with a **fudge factor d ≈ 0.2**. About 20% of bucket space is wasted, but overflow is less likely (p. 1194).
- Overflows are still handled with **overflow buckets** chained to the main bucket; lookup must scan the chain (p. 1194).
- This structure is **closed addressing** (less commonly closed hashing). **Open addressing** (open hashing) keeps a fixed bucket set with no chains and puts records in another bucket of B, e.g. the next bucket with space in cyclic order (**linear probing**) or via further hash functions. It suits compiler symbol tables (lookups and inserts only), but deletion is troublesome, so closed addressing is preferred in databases and open addressing is of minor importance there (pp. 1194–1195).
- Drawback of static hashing: h must be fixed at implementation time. A large B wastes space; a small B gives buckets with many keys and overflows, and performance suffers as the file grows (p. 1195).

**24.5.2 Dynamic Hashing**

- With a fixed B, a growing database leaves three options (p. 1195):
  1. Choose h for the current file size: performance degrades as the database grows.
  2. Choose h for an anticipated future size: no degradation, but much space wasted initially.
  3. Periodically reorganize: choose a new h, rehash every record, build new buckets. Massive, time-consuming, and the file must be locked during it.
- **Dynamic hashing** techniques let h change as the database grows or shrinks. The section describes **extendable hashing**; other forms are left to the bibliographical notes (p. 1195).

*24.5.2.1 Data Structure*

- Extendable hashing **splits and coalesces buckets** as the database grows and shrinks, so space efficiency is retained. Reorganization touches one bucket at a time, so the overhead is low (p. 1195).
- h is uniform and random and produces **b-bit** integers, typically **b = 32**. There is not one bucket per hash value (2³² is over 4 billion); buckets are created on demand (p. 1196).
- Only **i** bits are used at any time, **0 ≤ i ≤ b**, as an offset into a **bucket address table**. i grows and shrinks with the database (p. 1196).
- Figure 24.8: the i above the table means i bits of h(K) select the table entry. Several consecutive entries may point to the same bucket; they share a hash prefix that may be shorter than i. Each bucket j stores **iⱼ**, the length of its common hash prefix. The number of table entries pointing to bucket j is **2^(i − iⱼ)** (p. 1196).

*24.5.2.2 Queries and Updates*

- **Lookup** of Kₗ: take the first i **high-order** bits of h(Kₗ), look up that table entry, follow its pointer (p. 1197).
- **Insert** of Kₗ: look up as above, reaching bucket j. If there is room, insert. If full, split the bucket and redistribute its records plus the new one, after deciding whether i must grow (p. 1197):
  - **i = iⱼ**: only one table entry points to j. Increment i, **doubling** the table; each entry becomes two entries with the same pointer. Allocate bucket z, point the second of j's two entries to z, set iⱼ = i_z = i, and rehash bucket j's records by the first i bits into j or z. Retry the insert. If all records in j and the new one share the same prefix, split again. With a good h, more than one split per insert is unlikely unless many records share a key. If all records in j have the same search key, no splitting helps and **overflow buckets** are used, as in static hashing (p. 1197).
  - **i > iⱼ**: several entries point to j, so split **without growing the table**. All these entries agree on the leftmost iⱼ bits. Allocate z, set iⱼ and i_z to the old iⱼ + 1, keep the **first half** of the entries pointing to j and point the rest to z, then rehash j's records into j or z. Retry; if it fails again, apply whichever case fits (pp. 1197–1198).
  - In both cases only the records of bucket j are rehashed (p. 1198).
- **Delete** of Kₗ: look up, reach bucket j, remove the key from the bucket and the record from the file. Remove the bucket if it becomes empty. Buckets may then be coalesced and the table halved; the exact rules are left as exercises. Halving a large table is expensive, so it may be worth doing only if the number of buckets falls greatly (p. 1198).
- **Worked example** (pp. 1198–1202): `instructor` file, search key `dept_name`, 32-bit hash values of Figure 24.9, initially empty (Figure 24.10), and the "unrealistic assumption" that a bucket holds **two records**. Full trace in the Highlights and the Illustrations.

*24.5.2.3 Static Hashing versus Dynamic Hashing*

- Advantages of extendable hashing: performance does not degrade as the file grows; minimal space overhead. The bucket address table has one pointer per hash value for the current prefix length, so it is small. No buckets are reserved for growth; they are allocated on demand (p. 1202).
- Disadvantages: an extra level of indirection (table, then bucket), which has only a minor effect. Static schemes avoid it but lose that small advantage as they fill. Also the cost of periodically **doubling** the table (pp. 1202–1203).
- **Linear hashing**, referenced in the bibliographical notes, avoids the extra level of indirection, at the possible cost of more overflow buckets (p. 1203). The chapter gives no algorithm for it.

**24.5.3 Comparison of Ordered Indexing and Hashing**

- Files can be organized as index-sequential or B+-tree files, hashed, or heap files. Supporting many schemes costs implementor code and system size (p. 1203).
- Most systems support B+-trees for disk-based data, many support B+-tree file organization, but **most do not support hash files or hash indices for disk-based data**. Reasons (p. 1203):
  - many applications benefit from **range queries**;
  - B+-trees handle growth gracefully by a series of cheap node splits, against the relatively high cost of doubling the bucket address table;
  - B+-trees have good worst-case bounds for **deletion with duplicate keys**, unlike hash indices.
- Hash indices are used for **in-memory** indexing when range queries are rare, especially for temporary in-memory indices in **hash join** (Section 15.5.5) (p. 1203).

### 24.6 Summary

- The LSM tree replaces random I/O during inserts, updates and deletes with fewer sequential I/Os (p. 1203).
- Bitmap indices are for multi-key querying on attributes with few distinct values; a bitmap index has one bitmap per value, each with one bit per record; they are useful for multi-key selections and for counting tuples (pp. 1203–1204).
- Spatial indices must support range and nearest-neighbor queries. A quadtree associates a rectangular region with each node. An R-tree is a balanced, B+-tree-like structure with a bounding box per node (p. 1204).
- Static hashing has a fixed set of bucket addresses and copes poorly with growth. Dynamic hashing lets h change; extendable hashing splits and coalesces buckets as the database grows and shrinks (p. 1204).

## Key terms

| Term | Meaning |
|---|---|
| Bloom filter | Bitmap of about 10n bits plus k hash functions; answers "definitely absent" or "maybe present" for set membership (p. 1175) |
| False positive | A Bloom filter lookup that reports v as possibly present although v is not in the set (p. 1175) |
| LSM tree (log-structured merge tree) | In-memory B+-tree L0 plus on-disk B+-trees L1…Lk, each k times larger; entries move down by sequential merges (p. 1176) |
| Level (k) | The number of on-disk trees in an LSM tree (p. 1176); the same letter is also used for the size ratio between levels (p. 1177) |
| Rolling merge | Continuous merging of a few pages of Li into Li+1 at a time, resuming where the last merge stopped (p. 1178) |
| Deletion entry / update entry | Entries inserted to record a delete or update; resolved at lookup time and applied/discarded during merges (pp. 1178–1179) |
| Stepped-merge index | LSM variant with up to k trees per level; L0 is flushed to disk as a new tree and k trees at a level are merged into one at the next (pp. 1179–1180) |
| Write amplification | Total bytes written across all levels for inserting an entry, divided by the entry size (p. 1180) |
| Point lookup | Lookup of a given key value; can use per-tree Bloom filters (p. 1181) |
| Bitmap index | One bitmap per value of attribute A; bit i is 1 if record i has that value (p. 1182) |
| Existence bitmap | Bit i is 0 if record i does not exist (deleted), 1 otherwise (p. 1184) |
| Bitmap intersection / union / complement | Bit-wise and / or / not over bitmaps, used for and / or / not of conditions (pp. 1183–1185) |
| Quadtree | Tree where each nonleaf node divides its rectangular region into four equal quadrants (pp. 1186–1187) |
| PR quadtree | Quadtree storing points, with space divided by regions rather than by the points (p. 1187) |
| Region quadtree | Quadtree over array (raster) data; a node is a leaf if all values in its region are equal (p. 1187) |
| R-tree | Balanced tree with objects in the leaves and a bounding box per node; sibling boxes may overlap (p. 1187) |
| Bounding box | Smallest axis-parallel rectangle containing an object, or all objects/child boxes of a node (p. 1187) |
| Quadratic split | R-tree node-split heuristic seeded by the pair with maximum wasted space; quadratic time in the number of entries (p. 1189) |
| Hash index / hash file organization | Buckets hold index entries with record pointers / buckets hold the records themselves (p. 1190) |
| Point query / range query | Retrieve records with a given key value / with key in a range (lb, ub); hashing supports only the first efficiently (p. 1190) |
| Uniform / random distribution | Each bucket gets the same number of possible key values / bucket loads are even regardless of actual key distribution (p. 1192) |
| Bucket overflow | Target bucket has no space; caused by insufficient buckets or skew (p. 1194) |
| Bucket skew | Some buckets get more records than others, from duplicate keys or a nonuniform hash function (p. 1194) |
| Fudge factor d | Extra fraction of buckets, typically about 0.2: n_B = (n_r/f_r)(1 + d) (p. 1194) |
| Closed addressing (closed hashing) | Fixed bucket set with overflow chains (p. 1194) |
| Open addressing (open hashing) | Fixed bucket set, no overflow chains; full bucket sends the record to another bucket of B (p. 1194) |
| Linear probing | Open-addressing policy: use the next bucket in cyclic order that has space (p. 1194) |
| Dynamic hashing | Hashing where the hash function can change as the database grows or shrinks (p. 1195) |
| Extendable hashing | Dynamic hashing that uses the first i bits of a b-bit hash value to index a bucket address table and splits/coalesces buckets one at a time (pp. 1195–1196) |
| Bucket address table | Table of 2^i bucket pointers indexed by the first i bits of h(K) (p. 1196) |
| i / iⱼ | Number of hash bits used by the table / length of the common hash prefix of bucket j (p. 1196) |
| Linear hashing | Dynamic hashing that avoids the extra indirection of extendable hashing, possibly with more overflow buckets; only named (p. 1203) |

## Highlights — must know

### Bloom filter

- n values, bitmap of about 10n bits, k hash functions h₁…h_k (p. 1175).
- Insert v: set bits h₁(v), …, h_k(v) to 1.
- Query v: absent if **any** of the k bits is 0; otherwise "potentially present".
- **10n bits, k = 7 → about 1% false positives** (pp. 1176, 1181).
- No false negatives. The chapter states no formula for the false-positive probability.
- Use in LSM-style indices: one Bloom filter per tree, about 10I bits total for I keys; works for point lookups, **not** for range lookups (p. 1181).

### LSM tree cost model (pp. 1177–1178)

| Symbol | Meaning |
|---|---|
| M | Size of L0 |
| k | Size ratio between consecutive levels (Li+1 = k × Li) |
| m | Entries per leaf; m/k entries of Li land in one leaf of Li+1 (chosen ≈ 10) |
| I | Total size of the index entries |
| r | Number of levels ≈ log_k(I/M) |

```
size of level Li                 = k^i * M
number of levels r               ≈ log_k(I/M)
I/O per insert, basic LSM tree   = (k/m) * log_k(I/M)
LSM beats B+-tree I/O count when   r = log_k(I/M) < m/k
```

### Basic LSM tree vs stepped-merge index (pp. 1180–1181)

| | Basic LSM tree | Stepped-merge index |
|---|---|---|
| Trees per level | 1 | up to k |
| L0 when full | merged into L1 | written to disk as a new tree |
| I/O per record (inserts) | ≈ k·log_k(I/M) (read and written k/2 times per level) | ≈ 2·log_k(I/M) (written once, read once per level) |
| Write amplification | (k/2)·log_k(I/M) | log_k(I/M) |
| Worst-case tree lookups | log_k(I/M) | k·log_k(I/M) |

**The book's numbers** (pp. 1180–1181):

| Case | Value |
|---|---|
| B+-tree, 100 entries per page, one update per leaf write | write amplification **100** |
| k = 5, I = 100M | log₅(100) = **3 levels** |
| LSM tree, k = 5 | 5/2 × 3 = **7.5** |
| Stepped-merge, k = 5 | **3** |
| k = 10 | log₁₀(100) = **2 levels**; stepped-merge **2**, LSM tree **10** |
| Lookups, I = 100M, k = 5 | stepped-merge **15** tree traversals, LSM tree **3** |

(log₅ 100 ≈ 2.86; the book rounds to 3 levels.)

### Deletes and updates in an LSM tree (pp. 1178–1179)

1. Delete → insert a deletion entry with the same key. Update → insert an update entry.
2. Lookup merges results from all trees in key order; a deletion entry filters out its original, an update entry supplies the latest value.
3. Merge: entry + matching deletion entry → both discarded; entry + matching update entry → update applied, update entry discarded.

### Bitmap indices — Figure 24.3 (p. 1183)

| Record number | ID | gender | income_level |
|---|---|---|---|
| 0 | 76766 | m | L1 |
| 1 | 22222 | f | L2 |
| 2 | 12121 | f | L1 |
| 3 | 15151 | m | L4 |
| 4 | 58583 | f | L3 |

| Bitmap | Bits (records 0–4) |
|---|---|
| gender = m | 10010 |
| gender = f | 01101 |
| income_level = L1 | 10100 |
| income_level = L2 | 01000 |
| income_level = L3 | 00001 |
| income_level = L4 | 00010 |
| income_level = L5 | 00000 |

- `gender = 'f' and income_level = 'L2'`: 01101 AND 01000 = **01000** → record 1 (p. 1183).
- Negation: `not (income_level = L1)` = complement(L1) **AND existence bitmap** (**AND complement(null bitmap)** if nulls are possible) (p. 1185).

### Bitmap numbers (pp. 1184–1186)

| Fact | Value |
|---|---|
| One bitmap vs relation, 100-byte records | 1/8 of 1% |
| Eight bitmaps (8-valued attribute) | 1% of the relation |
| 1 million records | 1 million bits = "128 kilobytes" per bitmap |
| AND of two such bitmaps, 32-bit words | 31,250 instructions |
| Counting 1-bits, 256-entry table | additions = 1/8 of the number of tuples |
| Pair-of-bytes table | 2¹⁶ = 65,536 entries, faster, more memory |
| Value in 1/16 of N records, 64-bit RIDs | bitmap N bits vs list 64·N/16 = 4N bits |
| Break-even frequency, 64-bit RIDs | 1 in 64 (above → bitmap, below → list) |

### R-tree quadratic split (p. 1189)

```
input: overfull entry set S
1. pick seeds a, b in S maximising
       area(bounding box of {a, b}) - area(a) - area(b)     -- "wasted space"
   put a in S1, b in S2
2. repeat until all entries are assigned:
       for each remaining entry e:
           i_e1 = increase in bounding-box size of S1 if e is added to S1
           i_e2 = same for S2
       choose an e with maximum difference between i_e1 and i_e2
       add e to S1 if i_e1 < i_e2, else to S2
   stop early if one set has so many entries that all remaining ones must
   go to the other set for both to reach minimum occupancy;
   then add all unassigned entries to the set with fewer entries
```

- R-tree insert descent: choose any child whose box contains the object's box; if none, the child with **maximum overlap** (p. 1188).

### Static hashing formulas (pp. 1193–1194)

```
string hash:        h(s) = s[0]*31^(n-1) + s[1]*31^(n-2) + ... + s[n-1]   (then mod number of buckets)
minimum buckets:    n_B > n_r / f_r
buckets with slack: n_B = (n_r / f_r) * (1 + d),   d ≈ 0.2   (≈ 20% of bucket space empty)
```

### Figure 24.6 — hash index on ID, h = (sum of digits) mod 8, bucket size 2 (pp. 1190–1191)

| Bucket | Keys (as printed) |
|---|---|
| 0 | 76766 |
| 1 | 45565, 76543 |
| 2 | 22222 |
| 3 | 10101 |
| 4 | — |
| 5 | 15151, 58583 and 33456, 98345 (the second pair in the overflow bucket) |
| 6 | 83821 |
| 7 | 12121, 32343 |

Checking with the stated function: 1+5+1+5+1 = 13, 3+3+4+5+6 = 21, 5+8+5+8+3 = 29 and 9+8+3+4+5 = 29, all ≡ 5 (mod 8). So four keys land in bucket 5, although the text says "one of the buckets has three keys mapped to it". The figure's relation lists Gold's ID as 33465 but the bucket as 33456; both digit sums are 21.

### Figure 24.7 — hash organization on dept_name, 8 buckets (p. 1193)

| Bucket | Records |
|---|---|
| 0 | — |
| 1 | Mozart (Music) |
| 2 | El Said, Califieri (History) |
| 3 | Einstein, Gold (Physics), Kim (Elec. Eng.) |
| 4 | Wu, Singh (Finance) |
| 5 | Crick (Biology) |
| 6 | Srinivasan, Katz, Brandt (Comp. Sci.) |
| 7 | — |

### Extendable hashing rules (pp. 1196–1198)

```
h(K) = b-bit value (b = 32); use the first i HIGH-ORDER bits, 0 <= i <= b
bucket address table has 2^i entries
bucket j has local prefix length i_j <= i
entries pointing to bucket j = 2^(i - i_j)

lookup(K):  entry = first i bits of h(K); follow pointer

insert(K) into full bucket j:
  if i == i_j:      i := i + 1  (table doubles, each entry duplicated)
                    new bucket z; second of j's entries -> z
                    i_j := i_z := i
  else (i > i_j):   new bucket z; i_j := i_z := old i_j + 1
                    first half of j's entries stay on j, rest -> z
  rehash only the records of j into j or z; retry insert
  all records in j have the same key -> overflow bucket

delete(K):  remove; drop bucket if empty; coalescing and halving rules are an exercise
```

### Figure 24.9 — h(dept_name) (p. 1198)

| dept_name | h(dept_name) | First 3 bits |
|---|---|---|
| Biology | 0010 1101 1111 1011 0010 1100 0011 0000 | 001 |
| Comp. Sci. | 1111 0001 0010 0100 1001 0011 0110 1101 | 111 |
| Elec. Eng. | 0100 0011 1010 1100 1100 0110 1101 1111 | 010 |
| Finance | 1010 0011 1010 0000 1100 0110 1001 1111 | 101 |
| History | 1100 0111 1110 1101 1011 1111 0011 1010 | 110 |
| Music | 0011 0101 1010 0110 1100 1001 1110 1011 | 001 |
| Physics | 1001 1000 0011 1111 1001 1100 0000 0001 | 100 |

### Extendable hashing worked example (bucket capacity 2) (pp. 1198–1202)

| # | Insert | dept (prefix) | What happens | i after |
|---|---|---|---|---|
| 1 | 10101 Srinivasan | Comp. Sci. (1…) | into the single bucket | 0 |
| 2 | 12121 Wu | Finance (1…) | into the single bucket | 0 |
| 3 | 15151 Mozart | Music (0…) | bucket full, i = i₀ → i = 1, table 2 entries; bucket 0: Mozart; bucket 1: Srinivasan, Wu (Fig. 24.11) | 1 |
| 4 | 22222 Einstein | Physics (10…) | bucket "1" full, i = i₁ → i = 2, table 4 entries; 00, 01 → Mozart bucket; 10 → Wu, Einstein; 11 → Srinivasan (Fig. 24.12) | 2 |
| 5 | 32343 El Said | History (11…) | joins Srinivasan in bucket 11 | 2 |
| 6 | 33456 Gold | Physics (100) | bucket 10 full, i = i_j → i = 3, table 8 entries; 100 → Einstein, Gold; 101 → Wu (Fig. 24.13) | 3 |
| 7 | 45565 Katz | Comp. Sci. (111) | bucket {Srinivasan, El Said} full, but it has two pointers (i > i_j): split without growing the table; 110 → El Said; 111 → Srinivasan, Katz (Fig. 24.14) | 3 |
| 8–10 | Califieri, Singh, Crick | History, Finance, Biology | no overflow | 3 |
| 11 | 83821 Brandt | Comp. Sci. (111) | third record with exactly the same hash value: splitting cannot help, so an **overflow bucket** is used (Fig. 24.15) | 3 |
| 12 | 98345 Kim | Elec. Eng. (010) | remaining records inserted the same way; final structure Fig. 24.16 | 3 |

The per-bucket local depths and table pointers in Figures 24.11–24.16 were largely lost in the text extraction. The states drawn under Illustrations are reconstructed from Figure 24.9 and the insertion algorithm, and they match the bucket contents printed in each figure.

### Ordered indexing vs hashing (p. 1203)

| | B+-tree | Hash index |
|---|---|---|
| Point query | good | good (average constant time with a good h) |
| Range query | yes | no, all buckets must be read |
| Growth | many cheap node splits | static: overflow chains or full rebuild; extendable: periodic table doubling |
| Delete with many duplicates | good worst-case bound | can be linear in the number of records |
| Typical use | disk-based indices and file organizations | in-memory indices, hash join |

## Illustrations

**Figure 24.1 — LSM tree with three levels** (p. 1176):

```
   Memory   +------+
            |  L0  |      in-memory B+-tree (size M)
            +------+
 ---------------------------------------------------
   Disk     +----------+
            |    L1    |  ~ k * M
            +----------+
            +----------------+
            |       L2       |  ~ k^2 * M
            +----------------+
            +--------------------------+
            |            L3            |  ~ k^3 * M
            +--------------------------+

 L0 full -> merge leaves of L0 and L1 in key order -> build new L1 bottom-up -> empty L0
```

**Figure 24.2 — stepped-merge index** (p. 1179):

```
   Memory              L0
 ---------------------------------------------------
   Disk      L0^1   L0^2   ...   L0^k      k trees at level 0
               \      |           /        merged when there are k of them
       L1^1   L1^2   ...   L1^k            k trees at level 1
          \     |          /
       L2^1   L2^2   ...   L2^k            k trees at level 2
```

**Bloom filter lookup** (schematic of the description on pp. 1175–1176, not a book figure):

```
 bitmap (10n bits):  0 1 0 0 1 1 0 1 0 0 1 0 ...
                       ^     ^   ^
 query v:  h1(v), h2(v), ..., hk(v)
   any bit = 0  -> v definitely not in the set (skip this tree)
   all bits = 1 -> v may be in the set (search the tree)
```

**Bitmap intersection for `gender = 'f' and income_level = 'L2'`** (p. 1183):

```
 record:          0 1 2 3 4
 gender = f       0 1 1 0 1
 income = L2      0 1 0 0 0
                  ---------  AND
 result           0 1 0 0 0   -> fetch record 1 (22222); count of 1-bits = 1
```

**Negation with the existence bitmap** (rule from p. 1185; the bits are invented for illustration, assuming record 2 has been deleted):

```
 income = L1          1 0 1 0 0
 complement           0 1 0 1 1
 existence bitmap     1 1 0 1 1
                      ---------  AND
 not (income = L1)    0 1 0 1 1
```

**Figure 24.4 — quadtree.** The figure shows a square region recursively divided into four equal quadrants, with at most one point per leaf (PR quadtree). The point positions cannot be recovered from the extraction, so it is not redrawn here (pp. 1186–1187).

**Figure 24.5 — an R-tree** (p. 1188). The left side of the figure shows rectangles A–I in space, with BB1 enclosing A, B, C; BB2 enclosing D, E, F; BB3 enclosing G, H, I. The tree:

```
                 +-------+-------+-------+
   root          |  BB1  |  BB2  |  BB3  |
                 +---+---+---+---+---+---+
                     |       |       |
          +----------+    +--+       +----------+
          v               v                     v
     +---+---+---+   +---+---+---+         +---+---+---+
     | A | B | C |   | D | E | F |         | G | H | I |
     +---+---+---+   +---+---+---+         +---+---+---+
 Sibling boxes may overlap, so a point query may descend into several children.
```

**Figure 24.8 — general extendable hash structure** (p. 1196):

```
  hash prefix  i
  +-------+
  | 00..  |------------------->  bucket 1  [i1]
  | 01..  |-------------------/
  | 10..  |------------------->  bucket 2  [i2]
  | 11..  |------------------->  bucket 3  [i3]
  |  ...  |                       ...
  +-------+
  bucket address table          entries pointing to bucket j = 2^(i - ij)
```

**Extendable hashing on instructor by dept_name, bucket capacity 2** (pp. 1198–1202). `[n]` is the bucket's local prefix length iⱼ.

Figure 24.10 — initial, empty:

```
 i = 0
 +-------+
 |       |-----> [0] (empty)
 +-------+
```

Figure 24.11 — after three insertions:

```
 i = 1
 +-----+
 |  0  |-----> [1] 15151 Mozart      Music       40000
 |  1  |-----> [1] 10101 Srinivasan  Comp. Sci.  65000
 +-----+           12121 Wu          Finance     90000
```

Figure 24.12 — after four insertions (Einstein):

```
 i = 2
 +-----+
 | 00  |--+--> [1] 15151 Mozart      Music       40000
 | 01  |--+
 | 10  |-----> [2] 12121 Wu          Finance     90000
 |     |           22222 Einstein    Physics     95000
 | 11  |-----> [2] 10101 Srinivasan  Comp. Sci.  65000
 +-----+
```

After five insertions, El Said (History, 11…) joins Srinivasan in bucket 11.

Figure 24.13 — after six insertions (Gold):

```
 i = 3
 +-----+
 | 000 |--+
 | 001 |--+--> [1] 15151 Mozart      Music       40000
 | 010 |--+
 | 011 |--+
 | 100 |-----> [3] 22222 Einstein    Physics     95000
 |     |           33456 Gold        Physics     87000
 | 101 |-----> [3] 12121 Wu          Finance     90000
 | 110 |--+--> [2] 10101 Srinivasan  Comp. Sci.  65000
 | 111 |--+        32343 El Said     History     60000
 +-----+
```

Figure 24.14 — after seven insertions (Katz; split without doubling):

```
 i = 3
 +-----+
 | 000 |--+
 | 001 |--+--> [1] 15151 Mozart      Music       40000
 | 010 |--+
 | 011 |--+
 | 100 |-----> [3] 22222 Einstein    Physics     95000
 |     |           33456 Gold        Physics     87000
 | 101 |-----> [3] 12121 Wu          Finance     90000
 | 110 |-----> [3] 32343 El Said     History     60000
 | 111 |-----> [3] 10101 Srinivasan  Comp. Sci.  65000
 +-----+           45565 Katz        Comp. Sci.  75000
```

Figure 24.15 — after 11 insertions (Califieri, Singh, Crick, then Brandt into an overflow bucket):

```
 i = 3
 +-----+
 | 000 |--+
 | 001 |--+--> [1] 15151 Mozart      Music       40000
 | 010 |--+        76766 Crick       Biology     72000
 | 011 |--+
 | 100 |-----> [3] 22222 Einstein    Physics     95000
 |     |           33456 Gold        Physics     87000
 | 101 |-----> [3] 12121 Wu          Finance     90000
 |     |           76543 Singh       Finance     80000
 | 110 |-----> [3] 32343 El Said     History     60000
 |     |           58583 Califieri   History     62000
 | 111 |-----> [3] 10101 Srinivasan  Comp. Sci.  65000 ---> overflow: 83821 Brandt Comp. Sci. 92000
 +-----+           45565 Katz        Comp. Sci.  75000
```

Figure 24.16 — final structure after all instructor records (Kim, Elec. Eng. 010…, splits the Mozart/Crick bucket):

```
 i = 3
 +-----+
 | 000 |--+--> [2] 15151 Mozart      Music       40000
 | 001 |--+        76766 Crick       Biology     72000
 | 010 |--+--> [2] 98345 Kim         Elec. Eng.  80000
 | 011 |--+
 | 100 |-----> [3] 22222 Einstein    Physics     95000
 |     |           33456 Gold        Physics     87000
 | 101 |-----> [3] 12121 Wu          Finance     90000
 |     |           76543 Singh       Finance     80000
 | 110 |-----> [3] 32343 El Said     History     60000
 |     |           58583 Califieri   History     62000
 | 111 |-----> [3] 10101 Srinivasan  Comp. Sci.  65000 ---> overflow: 83821 Brandt Comp. Sci. 92000
 +-----+           45565 Katz        Comp. Sci.  75000
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 24 | Elmasri & Navathe |
|---|---|---|
| Name of the scheme | **extendable** hashing (p. 1195) | **extendible** hashing (Fagin 1979), Ch 16 §16.8 (pp. 578–580) |
| Directory | bucket address table | directory |
| Bits used by the directory | i (the "hash prefix"); table has 2^i entries | global depth d; directory has 2^d entries |
| Bits shared by a bucket | iⱼ, the length of bucket j's common hash prefix | local depth d′ |
| Split rule | i = iⱼ → double the table; i > iⱼ → split without doubling | d′ = d → double the directory; d′ < d → split without doubling. Same rule, different symbols |
| Which bits | first i high-order bits | leading (high-order) bits. The IV1351 quizzes have also used least-significant bits, see Ch 16 "IV1351 notes" |
| Shrinking | coalescing and halving left as an exercise (p. 1198) | halve the directory when d > d′ for every bucket |
| "Dynamic hashing" | umbrella term for hashing whose function can change; extendable hashing is one form (p. 1195) | the name of Larson's 1978 tree-directory scheme, alongside extendible and linear hashing |
| Linear hashing | only named: no indirection, possibly more overflow buckets (p. 1203) | full treatment (Litwin 1980): h_j(K) = K mod 2^j·M, split pointer n, splits in linear order, Algorithm 16.3 (pp. 580–582) |
| Collision handling | closed addressing (overflow chains) vs open addressing / linear probing; closed preferred for databases (p. 1194) | open addressing, chaining, multiple hashing (Ch 16, pp. 574–575) |
| Bitmap index | one bitmap per value, existence bitmap, word-at-a-time and/or, complement with existence and null bitmaps, 256-entry counting table (pp. 1182–1185) | Ch 17 §17.5.2: same structure and operations, existence bitmap, 32/64-bit word processing (pp. 634–636) |
| Bitmap sizing | 1 million records → "128 kilobytes" per bitmap | 1 million rows → 125 KB per bitmap |
| Bitmaps in B+-tree leaves | 64-bit record ids, break-even 1 in 64 (pp. 1185–1186) | 4-byte pointers, break-even 1/32 (pp. 636–637) |
| Bitmap example | instructor_info (gender, income_level), f AND L2 = 01000 | EMPLOYEE (Sex, Zipcode), 01011001 AND 01010010 |
| LSM tree, stepped-merge index, write amplification, Bloom filters | covered (pp. 1175–1182) | not in Ch 16 or Ch 17 |
| Spatial indices | quadtrees (PR, region) and R-trees with quadratic split (pp. 1186–1190) | not in Ch 17; Ch 17 §17.4 has grid files and partitioned hashing for multi-key access instead |
| Disk-based hash indices | most databases do not support them; hashing mainly in memory and for hash joins (p. 1203) | Ch 17 §17.7 notes dynamic hashing suits volatile files but few commercial RDBMSs offer it |

- Both books agree on the essentials examined in IV1351: hashing serves equality but not range queries, the extendible/extendable split rule (double only when the overflowing bucket already uses all directory bits), and bitmap AND/OR/NOT with an existence bitmap.
- For linear hashing, use Elmasri Ch 16. This chapter does not give the algorithm.

## Common pitfalls

- A Bloom filter can give **false positives but not false negatives**. "All k bits set" means only "maybe present".
- Bloom filters help only **point lookups**. Range lookups on a stepped-merge index must still search every tree (p. 1181).
- In an LSM tree a delete does **not** remove anything immediately. It inserts a deletion entry; the original disappears only when the two meet in a merge (pp. 1178–1179).
- Basic LSM tree vs stepped-merge: the basic tree rewrites the next level on every merge (k/2 times per level), while stepped-merge writes once per level but needs up to k lookups per level. Do not mix up which variant pays on writes and which on reads.
- Complementing a bitmap is not enough for `not`: deleted records and nulls would show up as 1s. AND with the existence bitmap (and with the complement of the null bitmap) (p. 1185).
- Bitmap indices do not speed up a single low-selectivity condition like `gender = 'm'`; nearly every block is read anyway. They pay off for combinations of conditions and for counting (pp. 1183–1184).
- R-tree bounding boxes of siblings **can overlap**, so a search may follow several paths. In B+-trees, k-d trees and quadtrees the ranges do not overlap (p. 1188).
- In extendable hashing, a full bucket doubles the table **only if i = iⱼ**. If i > iⱼ the bucket splits and the table stays the same size (p. 1197).
- Splitting never fixes a bucket whose records all have the **same hash value**, such as the three Comp. Sci. records. That case uses an overflow bucket (pp. 1197, 1202).
- Only the records of the split bucket are rehashed, not the whole file (p. 1198).
- "Closed addressing" here means overflow **chaining**; "open addressing" means probing other buckets. The names are easy to swap (p. 1194).
- "Extendable" (Silberschatz) and "extendible" (Elmasri) are the same scheme. In Silberschatz, i is the global prefix length and iⱼ the local one; in Elmasri these are d and d′.

## Self-check

1. A Bloom filter has 10n bits. How many hash functions does the book use to get a false-positive rate of about 1%, and what does a lookup conclude if one of the bits is 0?
2. In a basic LSM tree, what happens when L0 is full and L1 is not empty? Name the two benefits of building a new L1.
3. Give the formula for I/O operations per insert in a basic LSM tree and the condition under which it beats a B+-tree.
4. With k = 5 and I = 100M, compute the write amplification of a basic LSM tree and of a stepped-merge index, and the number of tree traversals each needs for a lookup in the worst case.
5. How are deletes and updates handled in an LSM tree, at insert, lookup and merge time?
6. Using Figure 24.3, compute the bitmap for `gender = 'f' and income_level = 'L2'`. Why can't `not (income_level = L1)` be computed by complementing the L1 bitmap alone?
7. A value occurs in 1/16 of N records and record identifiers are 64 bits. Compare the bitmap and list sizes in a B+-tree leaf. What is the break-even frequency?
8. Describe how the quadratic split chooses its two seed entries and how it assigns the rest.
9. In extendable hashing, how many bucket-address-table entries point to bucket j? What happens on overflow when i = iⱼ, and when i > iⱼ?
10. In the instructor example, why does inserting Katz not double the table, and why does inserting Brandt need an overflow bucket?

<details><summary>Answers</summary>

1. k = 7 hash functions. If any of the k bits is 0, the value is definitely not in the set (pp. 1176, 1181).
2. The leaf levels of L0 and L1 are scanned in key order and merged, and the merged entries build a new B+-tree bottom-up that replaces L1. L0 is then emptied. Benefits: the new tree's leaves are sequentially located (no random I/O in later merges), and the leaves are full (no partially occupied leaves from page splits). The cost is copying the whole tree each time (p. 1177).
3. (k/m)·log_k(I/M) I/Os per insert. It needs fewer I/Os than direct B+-tree insertion as long as r = log_k(I/M) < m/k (pp. 1177–1178).
4. log₅(100) = 3 levels. LSM tree: 5/2 × 3 = 7.5. Stepped-merge: 3. Lookups: stepped-merge 5 × 3 = 15 traversals, LSM tree 3 (pp. 1180–1181).
5. A delete inserts a deletion entry and an update inserts an update entry, exactly like a normal insert. A lookup merges entries from all trees; a deletion entry filters out its original, and an update entry supplies the latest value. During a merge, an entry and its deletion entry are both discarded, and an update is applied and its update entry discarded (pp. 1178–1179).
6. 01101 AND 01000 = 01000, which is record 1. Deleted records and records with a null income_level are 0 in the L1 bitmap and would become 1 in its complement. The complement must be ANDed with the existence bitmap and with the complement of the null bitmap (pp. 1183, 1185).
7. Bitmap: N bits. List: 64 · N/16 = 4N bits, so the bitmap is smaller. Break-even is 1 in 64 records: below it the list is smaller, above it the bitmap is (pp. 1185–1186).
8. Seeds are the pair a, b whose joint bounding box has the maximum wasted space, i.e. area(box(a, b)) − area(a) − area(b). Put a in S1 and b in S2. Then, one entry per iteration, pick the entry with the maximum difference between its bounding-box increases for S1 and S2, and add it to the set with the smaller increase. Stop when all are assigned, or when one set must take all remaining entries for both to reach minimum occupancy (p. 1189).
9. 2^(i − iⱼ) entries (p. 1196). If i = iⱼ: increment i (the table doubles), create bucket z, set iⱼ = i_z = i, and rehash j's records. If i > iⱼ: create z, set iⱼ = i_z = old iⱼ + 1, keep the first half of j's entries on j and point the rest to z, and rehash j's records. Either way, retry the insert (pp. 1197–1198).
10. When Katz (prefix 111) arrives, the full bucket {Srinivasan, El Said} has local prefix length 2 < i = 3, so two table entries (110, 111) point to it, and it splits without growing the table (p. 1201). Brandt is the third Comp. Sci. record. All three have exactly the same hash value, so no number of extra bits separates them, and an overflow bucket is used (p. 1202).

</details>
