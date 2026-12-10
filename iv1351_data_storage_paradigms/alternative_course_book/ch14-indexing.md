# Chapter 14 — Indexing

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Five: Storage Management and Indexing · pp. 623–683
> **IV1351 relevance:** **Core.** Lecture 7 (Indexing) and Quiz 5: ordered indices, dense/sparse, multilevel, B+-trees (structure, queries, insertion, deletion, cost), hashing, bitmap indices.
> **Main course book:** Elmasri & Navathe [Ch 17](../course_book/ch17-indexing-and-physical-design.md) (indexing) and [Ch 16](../course_book/ch16-disk-storage-file-structures-hashing.md) §16.8 (hashing).

## At a glance

- Many queries touch only a small fraction of a file's records. An **index** lets the system find those records directly instead of reading every tuple. The two basic kinds are **ordered indices** (sorted search-key values) and **hash indices** (values spread over buckets by a hash function) (pp. 623–624).
- Every technique is judged on **access types, access time, insertion time, deletion time and space overhead**. A **search key** is the attribute(s) used to look records up, which is not the same "key" as in primary/candidate key (p. 624).
- A **clustering (primary) index** has a search key that also defines the file's sequential order; a **nonclustering (secondary) index** does not. A **dense** index has an entry for every search-key value; a **sparse** one only for some, and only a clustering index can be sparse. Secondary indices must be dense (pp. 625–626, 632).
- **Multilevel indices** put a sparse outer index on the index itself, replacing a ⌈log2(b)⌉-block binary search by about one block read per level (pp. 628–630).
- The **B+-tree** is a balanced multilevel index that stays efficient under inserts and deletes. Nodes hold up to n pointers and n − 1 keys. Leaves hold ⌈(n − 1)/2⌉ to n − 1 values, nonleaf nodes ⌈n/2⌉ to n pointers, and a lookup visits at most ⌈log⌈n/2⌉(N)⌉ nodes. With n = 100 and 1 million keys, that is 4 nodes (pp. 634–640).
- Inserts **split** full nodes, and deletes **coalesce** or **redistribute** underfull ones. Both cost I/O proportional to log⌈n/2⌉(N). Real systems make every search key unique by appending a **uniquifier** such as the primary key (pp. 641–650).
- Extensions cover B+-tree file organization, secondary indices that store primary-key values, prefix compression, bulk loading, B-trees, flash and main memory. **Static hashing** with overflow chaining supports equality only (pp. 650–661).
- Beyond single-key indices the chapter covers composite and covering indices, `create index`, write-optimized **LSM trees** and **buffer trees**, **bitmap indices**, and spatial/temporal indexing with **k-d trees, quadtrees and R-trees** (pp. 661–676).

## Section by section

### Chapter introduction

- Queries such as "Find all instructors in the Physics department" or "Find the total number of credits earned by the student with ID 22201" reference only a fraction of the records. Reading every `instructor` or `student` tuple for them is inefficient. Extra structures associated with files let the system locate such records directly (p. 623).

### 14.1 Basic Concepts

- A database index works like the index at the back of a textbook. The words are sorted, and the index is much smaller than the book. To fetch a student record by ID, the system looks up an index to find the disk block holding the record and then fetches that block (p. 623). Footnote 1: "disk" means any persistent storage device, magnetic disk or SSD.
- Without indices every query would read the entire contents of every relation it uses (p. 623).
- A plain sorted list of student IDs would not work well on large databases: (i) the index would itself be very big, (ii) search would still be time-consuming, and (iii) keeping the list sorted under inserts and deletes is very expensive (p. 624).
- Two basic kinds (p. 624):
  - **Ordered indices**, based on a sorted ordering of the values.
  - **Hash indices**, based on a uniform distribution of values across a range of buckets. A **hash function** decides the bucket.
- No technique is best. Each is evaluated on (p. 624):
  - **Access types**: which accesses it supports efficiently, such as records with a specified value or records in a value range.
  - **Access time**: time to find a data item or set of items.
  - **Insertion time**: time to find the place to insert plus time to update the index structure.
  - **Deletion time**: time to find the item plus time to update the index structure.
  - **Space overhead**: extra space of the index. A moderate amount is usually worth sacrificing for performance.
- A file often has several indices (search a book by author, subject or title). A **search key** is an attribute or set of attributes used to look up records. This meaning of "key" differs from primary key, candidate key and superkey, an (unfortunately) established duplicate meaning. Several indices on a file means several search keys (p. 624).

### 14.2 Ordered Indices

- An **ordered index** stores search-key values in sorted order and associates each with the records that contain it (p. 625).
- If the file is sequentially ordered, a **clustering index** is one whose search key also defines the sequential order of the file. Clustering indices are also called **primary indices**. The name suggests an index on the primary key, but such indices can be built on **any** search key. The clustering index's key is often, but not necessarily, the primary key (p. 625).
- Indices whose search key specifies an order different from the file's sequential order are **nonclustering** or **secondary indices**. "Clustered"/"nonclustered" are common synonyms (p. 625).
- Files ordered sequentially on a search key with a clustering index on it are **index-sequential files**, one of the oldest schemes. They serve both sequential processing of the whole file and random access to single records (p. 625).
- Figure 14.1 is the running example: the `instructor` file sorted on ID (p. 625).

**14.2.1 Dense and Sparse Indices**

- An **index entry** (index record) is a search-key value plus pointers to one or more records with that value. A record pointer is a disk-block identifier plus an offset within the block (p. 626).
- **Dense index**: an entry for **every search-key value** in the file (p. 626).
  - In a dense **clustering** index the entry points to the **first** record with that value. The others follow it sequentially, because the file is sorted on the same key.
  - In a dense **nonclustering** index the entry must store a list of pointers to **all** records with that value.
- **Sparse index**: entries for only some search-key values. It can be used **only if the relation is sorted on the search key**, i.e. only for a clustering index. Each entry has a value and a pointer to the first record with that value. To locate a record, find the entry with the **largest search-key value ≤ the wanted value**, start at its record and follow the file pointers (p. 626).
- Lookup of ID "22222": with the dense index (Figure 14.2) follow the pointer straight to the record, and since ID is a primary key the search is complete. The sparse index (Figure 14.3) has entries 10101, 32343, 76766 and no entry for 22222. The last entry before it is 10101, so follow that and read sequentially (p. 626).
- A printed dictionary's page headers (first word on each page) form a sparse index (p. 626).
- Figure 14.4 is a **dense clustering index on dept_name**, with the file sorted on dept_name. Otherwise it would be a nonclustering index. For History, follow the pointer to the first History record and continue until a different department appears (pp. 626–627).
- Dense indices are generally faster to search. Sparse indices need less space and less maintenance on inserts and deletes (p. 627).
- A good compromise is a **sparse index with one entry per block**. The dominant cost is bringing a block into memory, and scanning a block once it is in memory is negligible. Unless the record is on an overflow block (Section 13.3.2), this minimizes block accesses while keeping the index small (pp. 627–628). The scheme extends easily to values whose records span several blocks (p. 628).

**14.2.2 Multilevel Indices**

- A dense index on 1,000,000 tuples, with 100 entries per 4-kilobyte block, occupies 10,000 blocks. With 100,000,000 tuples it occupies 1,000,000 blocks, or 4 gigabytes. Such indices are stored as sequential files on disk (p. 628).
- If the index does not fit in memory, which also has other demands, a lookup needs several disk-block reads. Binary search over b blocks reads up to ⌈log2(b)⌉ blocks. The reads are non-adjacent, so each is a random I/O (pp. 628–629).
- For 10,000 blocks, binary search needs 14 random reads. At 10 milliseconds each that is 140 milliseconds, only seven searches a second per disk. With overflow blocks, binary search works only on the non-overflow blocks, so the cost can be higher. Sequential search reads b blocks, though sequential reads are cheaper and can sometimes win (p. 629).
- Fix: treat the index like any sequential file and build a **sparse outer index** on it (now the **inner index**), Figure 14.5. Index entries are always sorted, so the outer index can be sparse. Binary-search the outer index for the largest value ≤ the target, follow it to an inner index block, scan that block for the largest value ≤ the target, and follow its pointer to the data block (pp. 629–630).
- Numbers: 10,000 inner blocks need 10,000 outer entries, which take just **100 blocks**. With the outer index in memory, a search reads **one** index block instead of 14, so **14 times** as many searches per second (p. 630).
- With 100,000,000 tuples the inner index has 1,000,000 blocks and the outer 10,000 blocks, or 40 megabytes. If that is too much memory, add another level, and repeat as needed. Indices with two or more levels are **multilevel indices** (p. 630). Footnote 2: early indices mapped levels to track, cylinder and disk, which no longer makes sense.
- Multilevel indices are closely related to tree structures (Section 14.3) (p. 630).

**14.2.3 Index Update**

- Every index must be updated on insert and delete, and on an update that touches its search-key attribute (e.g. an instructor's department changes). An update is modelled as delete-then-insert, so only insertion and deletion need algorithms (p. 630).
- **14.2.3.1 Insertion** (pp. 630–631). First look up the record's search-key value.
  - Dense: (1) if the value is not in the index, insert an entry at the right position. (2) Otherwise, (a) if the entry stores pointers to all records with the value, add a pointer to the new record; (b) if it stores only a pointer to the first record, place the new record after the others with the same value.
  - Sparse (one entry per block): if a new block is created, insert its first search-key value into the index. If the new record has the least value in its block, update the entry pointing to the block. Otherwise do nothing.
- **14.2.3.2 Deletion** (pp. 631–632). First look up the record.
  - Dense: (1) if it was the only record with that value, delete the entry. (2) Otherwise, (a) with pointers to all records, delete the pointer to this record; (b) with a pointer to the first record only, if the deleted record was that first record, point the entry at the next record.
  - Sparse: (1) if no entry has the deleted record's value, do nothing. (2) Otherwise, (a) if it was the only record with that key, replace the entry with one for the next search-key value. If the next value already has an entry, delete instead of replacing. (b) Otherwise, if the entry points to the deleted record, point it at the next record with the same value.
- Multilevel: update the lowest level as above. To the second level the lowest level is just a file of records, so apply the same rules level by level (p. 632).

**14.2.4 Secondary Indices**

- Secondary indices **must be dense**, with an entry for every search-key value and a pointer to **every record**. A clustering index can be sparse because intermediate values are reachable by a sequential scan. With a secondary index, records with intermediate values could be anywhere in the file (p. 632).
- A secondary index on a candidate key looks like a dense clustering index, except the records pointed to by successive values are not stored sequentially (p. 632).
- If the secondary search key is not a candidate key, pointing at the first record is not enough. The remaining records could be anywhere, so the index needs pointers to **all** of them (p. 632).
- A **nonunique search key** is one where two or more records can have the same values for the indexed attributes (p. 632).
- One implementation for nonunique secondary keys: each index pointer points to a **bucket** that holds pointers to the file, an extra level of indirection (Figure 14.6, secondary index on dept_name). Drawbacks: access is slower, since the indirection may cost a random I/O, and a key with few or no duplicates wastes space if a whole block is allocated to its bucket (pp. 632–633).
- A sequential scan in clustering order is efficient. A scan in secondary-key order likely reads a new block for each record, which is very slow. A file cannot (except in rare cases) be physically ordered on both keys (p. 633).
- Insert and delete for secondary indices follow the dense-index rules with pointers to every record. Every index on a file must be updated whenever the file is modified. Secondary indices speed up queries on other keys but impose significant overhead on modification, so the designer weighs query versus update frequency (p. 633).

**14.2.5 Indices on Multiple Keys**

- A **composite search key** contains more than one attribute and is a tuple (a1, …, an) over indexed attributes A1, …, An. The index structure is otherwise the same (p. 633).
- Values are ordered **lexicographically**: (a1, a2) < (b1, b2) if a1 < b1, or a1 = b1 and a2 < b2. This is basically alphabetic ordering of words (p. 634).
- Example: an index on `takes` with key (course_id, semester, year) finds all students registered for a course in a given semester and year. Other uses come in Section 14.6.2 (p. 634).

### 14.3 B+-Tree Index Files

- The index-sequential organization degrades as the file grows, both for lookups and for sequential scans. Reorganization fixes it, but frequent reorganization is undesirable (p. 634).
- The **B+-tree** is the most widely used structure that stays efficient despite inserts and deletes. It is a **balanced tree**: every root-to-leaf path has the same length. Each nonleaf node other than the root has between **⌈n/2⌉ and n children**, with n fixed for the tree. The root has between 2 and n children (p. 634).
- It costs some insert/delete time and space, since nodes may be up to half empty. Both overheads are acceptable because file reorganization is avoided (p. 634).

**14.3.1 Structure of a B+-Tree**

- Assume for now that search keys are unique (p. 634).
- A node (Figure 14.7) has up to **n − 1 search-key values K1, …, Kn−1** and **n pointers P1, …, Pn**. Keys are sorted: if i < j then Ki < Kj (p. 634).
- **Leaf nodes**: for i = 1, …, n − 1, Pi points to the file record with key Ki. Pn is special (p. 635). Figure 14.8 shows a leaf for `instructor` on `name` with n = 4: Brandt, Califieri, Crick, plus the next-leaf pointer.
- **Leaf occupancy**: up to **n − 1** values and at least **⌈(n − 1)/2⌉** values. With n = 4 a leaf holds at least two and at most three values (p. 635).
- If Li is left of Lj, every value in Li is less than every value in Lj. Used as a dense index (the usual case), every search-key value appears in some leaf (p. 635).
- **Pn chains the leaves** in search-key order, which allows efficient sequential processing (p. 635).
- **Nonleaf nodes** form a multilevel (sparse) index on the leaves. They have the same structure, but all pointers point to tree nodes. A nonleaf node holds up to **n** pointers and at least **⌈n/2⌉**. The number of pointers in a node is its **fanout**. Nonleaf nodes are also called **internal nodes** (p. 635).
- In a node with m pointers (m ≤ n): for i = 2, …, m − 1, Pi points to the subtree with values **< Ki and ≥ Ki−1**. Pm covers values ≥ Km−1, and P1 values < K1 (p. 636).
- The **root** may have fewer than ⌈n/2⌉ pointers but at least two, unless the tree is a single node. A B+-tree satisfying these rules can be built for any n (p. 636).
- Figure 14.9 is the complete tree for `instructor` with n = 4, and Figure 14.10 the tree with n = 6, which is shorter. Null pointers are omitted (p. 636).
- Balance is required. The "B" stands for "balanced", and balance gives good lookup, insert and delete performance (p. 637).
- **Duplicates**: storing each key once per record (Ki ≤ Kj) creates duplicates in internal nodes and complicates updates. Storing a bucket of pointers per key is complicated and inefficient for very frequent keys. **Most implementations make keys unique**: for a nonunique attribute ai of r with primary key Ap, index the composite (ai, Ap) instead. Any attributes that make it unique will do. For example, index `instructor` on (name, ID). The book's examples show `name` as if it had no duplicates (p. 637).

**14.3.2 Queries on B+-Trees**

- `find(v)` (Figure 14.11) starts at the root. At each node it finds the smallest i with Ki ≥ v. If Ki = v it goes to P(i+1); if Ki > v it goes to Pi. If there is no such i, then v > Km−1 and it goes to Pm, the last non-null pointer. At the leaf it returns Pi if some Ki = v, else null (pp. 637–638). Pseudocode is under Highlights.
- **Range queries** on [lb, ub], e.g. salary in [50000, 100000]: `findRange(lb, ub)` (Figure 14.12) traverses as for find(lb), then walks that and the following leaves collecting pointers for lb ≤ C.Ki ≤ ub. It stops when C.Ki > ub or the keys run out (p. 638).
- A real implementation gives an iterator interface like JDBC's ResultSet, with a `next()` that takes one step and remembers where it stopped (pp. 638–639).
- **Cost**: with N records the root-to-leaf path is no longer than **⌈log⌈n/2⌉(N)⌉** (p. 639).
- Node size is typically one 4-kilobyte disk block. With 12-byte keys and 8-byte pointers n is around 200, and with a conservative 32-byte key around 100. With **n = 100** and **1 million** keys a lookup needs **⌈log50(1,000,000)⌉ = 4** nodes. The root is usually in the buffer, so typically **three or fewer** blocks are read (pp. 639–640).
- B+-trees are **fat and short**; binary trees are thin and tall. A balanced binary tree needs about ⌈log2(N)⌉ accesses, around **20** for N = 1,000,000, against 4. With about 10 milliseconds per magnetic-disk read this matters a lot. Flash reads a 4-kilobyte page in around 10 to 100 microseconds, so the gap is smaller but still significant (p. 640).
- A single-value lookup on a unique key needs **one more random I/O** to fetch the record (p. 640).
- A range query that retrieves M pointers reads at most **⌈M/(n/2)⌉ + 1** leaf nodes, since each leaf has at least n/2 pointers and even two pointers may straddle two pages. Then come the record fetches: up to **M random I/Os** for a secondary index, far fewer for a clustered index (p. 640).
- With the composite (ai, Ap), all tuples with ai = v are found by `findRange(lb, ub)` with **lb = (v, −∞)** and **ub = (v, ∞)**, where −∞ and ∞ are the smallest and largest Ap values (pp. 640–641).

**14.3.3 Updates on B+-Trees**

- Updates are delete-plus-insert. Inserts may **split** a node that becomes too large, and deletes may **coalesce** (combine) nodes that become too small (fewer than ⌈n/2⌉ pointers), always keeping balance (p. 641).
- Ignoring overflow and underflow: insertion finds the leaf as in find() and inserts the (key, record pointer) entry in order. Deletion finds the leaf, searching across equal keys for the entry that points to the deleted record, removes it, and shifts later entries left (p. 641).
- **14.3.3.1 Insertion** (pp. 641–645):
  - Inserting **"Adams"** into Figure 14.9: it belongs in leaf (Brandt, Califieri, Crick), which is full. Split it into (Adams, Brandt) and (Califieri, Crick), Figure 14.13. **General rule: take the n values (the n − 1 in the leaf plus the new one), put the first ⌈n/2⌉ in the existing node and the rest in a new node** (pp. 641–642).
  - Insert the new leaf's smallest key, "Califieri", with a pointer to it into the parent. The parent had room (Figure 14.14). Otherwise the parent splits, and in the worst case every node up to the root splits. **A root split makes the tree deeper** (p. 642).
  - **Nonleaf split**, inserting **"Lamport"** into Figure 14.14: leaf (Gold, Katz, Kim) splits, and the new right leaf holds (Kim, Lamport). The entry (Kim, n1) must go to the parent (Califieri, Einstein, Gold), which is full. Conceptually expand it, add the entry, then split. The original keeps the **first three pointers** and the new node gets the **remaining two**. Keys between pointers that stay (Califieri, Einstein) stay. Keys between pointers that move (Kim) move. The key **between** the two groups, **"Gold"**, goes to **neither** node. Instead (Gold, n2) is inserted into the parent, here the root, which has space (Figure 14.15) (pp. 642–643).
  - General technique: find leaf l, insert, and on a split insert the new node into l's parent, recursing until no split occurs or a new root is created (pp. 643–644).
  - Pseudocode: `insert` (Figure 14.16) with `insert_in_leaf` and `insert_in_parent` (Figure 14.17). The path from root to leaf, recorded during the initial search, gives `parent(N)` efficiently. A temporary area T holds the node being split. Copying straight into the new node is faster, but T keeps the code simple (pp. 644–645).
- **14.3.3.2 Deletion** (pp. 645–647):
  - Delete **"Srinivasan"** from Figure 14.14. Its leaf is left with only "Wu". Since n = 4 and **1 < ⌈(n − 1)/2⌉**, merge with a sibling or redistribute. Here the leaf is **merged with its left sibling** (Mozart, Singh), and the empty node is deleted along with its parent entry (Srinivasan, n3) (p. 645).
  - The parent now has one pointer and no keys, and **1 < ⌈n/2⌉** for n = 4, so it is underfull. Coalescing with its sibling (Califieri, Einstein, Gold) is impossible: together they have **five pointers against a maximum of four**. So **redistribute**: move the sibling's rightmost pointer (to leaf Gold…) into the underfull node, so each has at least ⌈n/2⌉ = 2. The separating value comes from the parent: **"Mozart" moves down** into the right node, and **"Gold" moves up** into the parent (Figure 14.18) (pp. 645–646).
  - Delete **"Singh" and "Wu"** from Figure 14.18. The second deletion underfills the leaf. Merging is not possible, so redistribute: "Kim" moves into the node with "Mozart", and the parent separator changes from "Mozart" to "Kim" (Figure 14.19) (p. 646).
  - Delete **"Gold"** from Figure 14.19. The underfull leaf merges with its sibling. The parent (holding "Kim") is left with one pointer and merges with its sibling, pulling **"Gold" down** from the root. The root is left with one child and no key, so **it is deleted and its child becomes the root. Depth decreases by 1** (Figure 14.20) (pp. 646–647).
  - A key in a nonleaf node may no longer exist at any leaf: "Gold" is still in a nonleaf node of Figure 14.20 (p. 647).
  - Deletion recurses up until the root is reached, a parent stays adequately full, or redistribution is applied (p. 647).
  - Figure 14.21 pseudocode. "Too few pointers/values" means **fewer than ⌈n/2⌉ pointers** for nonleaf nodes and **fewer than ⌈(n − 1)/2⌉ values** for leaves. It borrows a single entry, though repartitioning equally also works. In leaves the pointer P precedes K; in nonleaf nodes P follows K (p. 647).

**14.3.4 Complexity of B+-Tree Updates**

- Worst-case insertion I/O is proportional to **log⌈n/2⌉(N)**, where n is the maximum number of pointers in a node and N the number of records. Deletion is the same, provided there are no duplicate keys. Cost is proportional to tree height, hence low (pp. 647–649).
- In practice it is better. With fanout 100, a leaf's parent is 100 times more likely to be accessed than the leaf, and nonleaf nodes are just over 1/100th of the leaf count. Most nonleaf nodes are therefore in the buffer, and a lookup typically needs **one or two I/Os** (p. 649).
- With fanout 100, only **1 in 100 to 1 in 50** insertions cause a split, so an insert averages just over one I/O (p. 649).
- Nodes are only guaranteed half full. With **random-order inserts they average more than two-thirds full**, and with **sorted-order inserts only half full** (p. 649).

**14.3.5 Nonunique Search Keys**

- The extra attribute that makes a key unique is a **uniquifier attribute**: a record-id, the primary key, or any attribute unique among records with the same key value (p. 649).
- Search on the original key uses a range search, or a variant of findRange that ignores the uniquifier (p. 649).
- Alternatives that change the tree itself (pp. 649–650):
  - Store each key once with a **bucket (list) of record pointers**. This is space efficient but needs code for variable-size buckets and buckets bigger than a leaf. Buckets in separate blocks cost an extra I/O.
  - Store the key **once per record**. Leaves split normally, but internal-node split and search get complicated because two leaves may hold the same key, and space overhead is higher.
- Both have **inefficient deletion**. Finding the entry for one specific record may scan many equal keys across many leaves, so worst-case deletion is **linear** in the number of records. With unique composite keys deletion is a single root-to-leaf traversal, logarithmic. Most systems therefore handle only unique keys and add record-ids automatically (p. 650).

### 14.4 B+-Tree Extensions

**14.4.1 B+-Tree File Organization**

- Index-sequential files degrade because records end up out of order in overflow blocks. A **B+-tree file organization** stores the **records themselves in the leaves** (Figure 14.22). Records are bigger than pointers, so a leaf holds fewer records than a nonleaf node holds pointers, but leaves must still be at least half full (pp. 650–651).
- Insert locates the block via the largest key ≤ v, stores the record if there is space, and otherwise splits the block as in B+-tree insertion. Delete removes the record. If block B falls below half full, its records are redistributed with an adjacent block B′. With fixed-size records each block holds at least half its maximum (p. 651).
- Space matters more here. **Involve more siblings in redistribution.** On insert into a full node, first try moving entries to an adjacent node. If that is full too, split and spread the entries over three nodes, each about two-thirds full: **at least ⌊2n/3⌋ entries**, where n is the node's maximum (pp. 651–652).
- On delete, if occupancy falls below ⌊2n/3⌋, borrow from a sibling. If both siblings have ⌊2n/3⌋, redistribute the three nodes' entries into two and delete the third. This works because the total, **3⌊2n/3⌋ − 1**, is less than 2n. With three adjacent nodes each is guaranteed **⌊3n/4⌋**. In general, **m nodes (m − 1 siblings) guarantee ⌊(m − 1)n/m⌋** entries each, at higher update cost (p. 652).
- Adjacent leaves can be scattered on disk. A fresh build can allocate mostly contiguous blocks, but sequentiality erodes with updates, and an **index rebuild** may be needed (p. 652).
- Large objects (clobs, blobs, up to multiple gigabytes) can be split into records numbered sequentially or by byte offset and stored in a B+-tree file organization keyed on that number (p. 652).

**14.4.2 Secondary Indices and Record Relocation**

- In a B+-tree file organization a leaf split moves records, so every secondary index pointing to them must be updated. That can take tens or hundreds of I/Os per split (p. 652).
- The widely used fix: secondary indices store the **primary-index search-key values** instead of record pointers. A secondary index on dept_name stores lists of instructor IDs. Relocation then changes no secondary index, but lookups take two steps, secondary index then primary index (pp. 652–653).

**14.4.3 Indexing Strings**

- Strings are variable length and can be long, which lowers fanout and raises height. With variable-length keys, a node splits when there is no **space** left, and merging or redistribution depends on the fraction of space used, not on entry counts (p. 653).
- **Prefix compression**: nonleaf nodes store only a prefix sufficient to separate the subtrees. "Silb" can stand in for "Silberschatz" if the closest values on either side are "Silas" and "Silver" (p. 653).

**14.4.4 Bulk Loading of B+-Tree Indices**

- Insert cost is proportional to height, typically five or less even for large relations (p. 653).
- Building a nonclustering index larger than memory by inserting tuple by tuple causes a random read and a random write per entry. With 100 million records at about 10 milliseconds per I/O, that is **at least 1 million seconds**, counting only leaf reads. Reading the whole relation (100 bytes per record, 50 megabytes per second) takes **just 200 seconds** (pp. 653–654).
- **Bulk loading** inserts many entries at once: create a temporary file of index entries, **sort** it on the search key (Section 15.4), and insert in sorted order. Each leaf is written once and never read back if the tree started empty. With 100 entries per leaf that is **1 million** mostly sequential I/Os, about 1 millisecond each against 10 for random I/O. The build drops from up to 1,000,000 seconds to **well under 1000 seconds** (p. 654).
- **Bottom-up construction** for an empty tree: pack the sorted entries into full blocks to form the leaf level, then build each upper level from the minimum value and pointer of each node below, until the root (p. 654).
- Systems use sorting and bottom-up construction for `create index`, but normal insertion for single tuples. Some advise dropping indices (other than the primary-key index) before a huge batch insert and re-creating them afterwards (pp. 654–655).

**14.4.5 B-Tree Index Files**

- A **B-tree** eliminates redundant storage of keys. In Figure 14.9, "Einstein", "Gold", "Mozart" and "Srinivasan" appear in both nonleaf and leaf nodes. In a B-tree each key appears once (Figure 14.23), but every nonleaf key needs an **extra pointer** to its record or bucket (p. 655).
- Many manuals and practitioners say "B-tree" for what the book calls a B+-tree. The book keeps the original definitions (p. 655).
- Figure 14.24: a leaf is P1 K1 … Pn−1 Kn−1 Pn. A nonleaf node is P1 B1 K1 P2 B2 K2 … Pm−1 Bm−1 Km−1 Pm, where the Bi are bucket or record pointers. Nonleaf nodes hold m − 1 keys with **m < n** (pp. 655–656).
- Some lookups finish before a leaf, but about n times as many keys sit at the leaf level, so the gain is small. Lower fanout can make the tree deeper. Lookup is still logarithmic (p. 656).
- Deletion is harder: a deleted key Ki in a nonleaf node is replaced by the **smallest key in the subtree of Pi+1**, and an underfull leaf then needs fixing. Insertion is only slightly harder than in a B+-tree (p. 656).
- The space gain is marginal for large indices, so pretty much all systems use B+-trees, even when they call them B-trees (p. 656).

**14.4.6 Indexing on Flash Storage**

- Standard B+-trees work on SSDs, with acceptable update performance and much better lookups. Random page reads take around **20 to 100 microseconds** against **5 to 10 milliseconds** on magnetic disk (pp. 656–657).
- Flash has **no in-place update**. Every update is a copy+write of a whole page (20 to 100 microseconds), and old pages are erased later in blocks of pages, taking **2 to 5 milliseconds** per erase (p. 657).
- The best node size matches the flash page, which is smaller than a disk block. Trees get taller, but fast random reads keep the read impact small (p. 657).
- Bulk loading still pays off, since bottom-up construction reduces page writes. Flash-oriented alternatives buffer updates in internal nodes or create and merge multiple trees (LSM). Both are outlined in Section 14.8 (p. 657).

**14.4.7 Indexing in Main Memory**

- B+-trees index in-memory data unchanged, but memory is costly, so the space-saving techniques of 14.4.1 help. Deep pointer-chasing structures are acceptable in memory (pp. 657–658).
- Cache and memory behave like memory and disk. Cache lines are about **64 bytes**, a cache hit takes **1 or 2 nanoseconds** and a miss **50 to 100 nanoseconds**. B+-trees with **cache-line-sized nodes** beat binary trees and large-node trees (p. 658).
- For partly memory-resident data: keep large nodes for disk, but organize the data inside each node as a tree of cache-line-sized nodes (p. 658).

### 14.5 Hash Indices

- Hashing is widely used for in-memory indices, either transient (e.g. for a join, Section 15.5.5) or permanent in main-memory databases. Hash file organizations are not widely used (p. 658).
- A **bucket** is a unit of storage holding one or more records: a linked list of entries in memory, or a linked list of disk blocks on disk. In a hash file organization buckets hold records rather than pointers (p. 659).
- Formally, K is the set of search-key values, B the set of bucket addresses, and a **hash function h** maps K to B. In memory the buckets are an array of pointers, the ith at offset i, each heading a linked list (p. 659).
- Insert: compute h(Ki) and add the entry to that bucket's list. This most widely used variant is **overflow chaining**, also called **closed addressing** (less commonly **closed hashing**). **Open addressing** does not support deletes efficiently and is not considered further (p. 659).
- Lookup: compute h(Ki) and search that bucket, checking each record's key, because e.g. h(K5) = h(K7) puts both keys in one bucket (p. 659).
- **No range queries**: l ≤ v ≤ u cannot be answered efficiently with a hash index (p. 659).
- Delete: compute h(Ki), find the record in the bucket, and remove it from the list (p. 659).
- On disk, a full bucket causes **bucket overflow**, handled by **overflow buckets** chained in a linked list. Lookup must search bucket h(k) and its overflow chain (Figure 14.25) (pp. 659–660).
- Overflow comes from too few buckets or from **skew**, either many records with the same key or a non-uniform hash function. Choose hash functions so the distribution is uniform and random (p. 660).
- Number of buckets: **(nr/fr) ∗ (1 + d)**, where nr is the number of records, fr the records per bucket, and d a **fudge factor, typically around 0.2**. That leaves about 20 percent of bucket space empty but lowers overflow probability (p. 660).
- **Static hashing** fixes the number of buckets at creation, so the record count must be known. Far more records than buckets make lookups slow. Rebuilding, e.g. with twice as many buckets when records reach twice the bucket count, can disrupt processing. **Dynamic hashing** techniques (**linear hashing**, **extendable hashing**) grow incrementally (Section 24.5) (p. 661).

### 14.6 Multiple-Key Access

**14.6.1 Using Multiple Single-Key Indices**

- With indices on dept_name and salary, the query below has three strategies (pp. 661–662):

```sql
select ID
from instructor
where dept_name = 'Finance' and salary = 80000;
```

  1. Use the dept_name index and check salary = 80000 on each record.
  2. Use the salary index and check the department on each record.
  3. Use both indices to get two pointer sets and **intersect** them.
- Only strategy 3 exploits both indices, but even it is poor when there are many Finance records, many $80,000 records and few with both. A **bitmap index** can speed the intersection (Section 14.9) (p. 662).

**14.6.2 Indices on Multiple Keys**

- A composite (dept_name, salary) B+-tree answers the equality query efficiently. It also answers `dept_name = 'Finance' and salary < 80000` as a range query, and `dept_name = 'Finance'` alone as a range from (Finance, −∞) to (Finance, +∞) (pp. 662–663).
- It does poorly on `dept_name < 'Finance' and salary < 80000`. For each department before Finance it finds matching salaries, but the records are likely in different blocks, causing many I/Os. A comparison on the **first** attribute does not correspond to a range on the search key. Bitmap indices (14.9) and the **R-tree** (14.10.1) help with such queries (p. 663).

**14.6.3 Covering Indices**

- **Covering indices** store values of extra (non-search-key) attributes with the record pointer, so some queries are answered from the index alone. A nonclustering index on `instructor.ID` that also stores salary answers salary queries without touching the record (p. 663).
- An index on (ID, salary) would do the same, but a covering index keeps the search key small, giving larger fanout and possibly lower height (p. 663).

### 14.7 Creation of Indices

- SQL has no standard syntax, but most systems support (p. 664):

```sql
create index <index-name> on <relation-name> (<attribute-list>);
drop index <index-name>;

create index dept_index on instructor (dept_name);
```

- `create unique index` declares a candidate key. Systems with several index types let you specify the type. The query processor uses indices automatically (p. 664).
- Indices help most on selection and join attributes. For σID=12345(takes), an index on takes.ID gets the pointers in a few I/Os and the records in a few tens. Without it the whole relation is read (p. 664).
- Every index slows updates, so too many indices hurt (p. 664).
- Example: a query takes 1 second without an index and 10 milliseconds with one. A registration system used by a thousand students an hour, with 10 such queries each, needs **10,000 seconds** of query time per hour, which is 3600 seconds, so the system is unresponsive. With indices it needs **100 seconds**. Create important indices before going live (pp. 664–665).
- Most systems automatically index the **primary key**, which is used to check the constraint on every insert. Indexing **foreign keys** is often a good idea too. For takes ⋈ σname=Shankar(student), an index on takes.ID helps (p. 665).
- **Index tuning wizards or advisors** recommend indices from the workload. Some cloud systems create indices automatically (p. 665).

### 14.8 Write-Optimized Index Structures

- B+-trees perform poorly under **random writes**. If writes do not follow index order, each touches a different leaf, costing a random read plus a write. At 10 milliseconds per access, that is **no more than 100 writes/inserts per second per disk**, and that estimate is optimistic. On SSDs a page write eventually costs an erase (pp. 665–666).
- The **log-structured merge tree (LSM tree)** and its variants are widely adopted. The **buffer tree** works with many search-tree structures (p. 666).

**14.8.1 LSM Trees**

- An LSM tree is several B+-trees: an in-memory **L0** and on-disk **L1, …, Lk**, where k is the level (Figure 14.26, k = 3). A lookup searches every tree and merges the results (p. 666).
- Inserts go into L0. When L0 fills its memory, it is written to disk as L1 if L1 is empty. Otherwise L0's leaves are merged with L1's leaves in key order into a **new B+-tree built bottom-up**, which replaces the old L1. L0 is then emptied (pp. 666–667).
- Copying the whole old L1 instead of updating it in place gives (1) **sequentially located leaves** and (2) **full leaves** (p. 667).
- The cost is copying everything on each merge. Two remedies (p. 667):
  1. **Multiple levels**, where Li+1 has a maximum size k times that of Li. Each record is written at most k times per level. The number of levels is proportional to **logk(I/M)**, where I is the number of entries and M the number that fit in L0.
  2. Up to **b trees per level**. A flushed L0 becomes a new L1 tree, and b trees at level Li are merged into one Li+1 tree. This is the **stepped-merge index**. Inserts are cheaper but queries search more trees. **Bloom filters** (Section 24.1) cheaply detect that a key is absent from a tree.
- Deletes insert a **deletion entry**. Lookups filter out entries with a matching deletion entry, and merges discard both. Updates insert an **update entry**. Lookups return the latest value, and a merge applies the update (pp. 667–668).
- LSM trees were designed for magnetic disks. On SSDs the main gain is **fewer writes**, since flash has no in-place updates (p. 668).
- Used in Google's **BigTable** and **Apache HBase**, which run on append-only distributed file systems. Also in Cassandra, AsterixDB and MongoDB, in MySQL (MyRocks), and in SQLite4 and LevelDB (p. 668).

**14.8.2 Buffer Tree**

- Each internal node, including the root, has a **buffer** (Figure 14.27). Inserts go into the root's buffer. When a buffer fills, its records are **sorted** and pushed one level down: into a child's buffer if the child is internal, which may cascade, or into the leaf as usual, with normal splits. An internal-node split also splits its buffer by key (pp. 668–669).
- Lookups also check the buffer of each internal node on the path. Range lookups check the buffers above every leaf accessed (p. 669).
- If a buffer holds k times as many records as there are children, about k records are pushed to each child at a time, so the child's read and write cost is amortized over k records (p. 669).
- Deletes and updates use deletion/update entries, or normal B+-tree algorithms at higher I/O cost (p. 669).
- Buffer trees have better worst-case I/O bounds and much faster reads than LSM trees. Their writes are random, so they lose on magnetic disks for write-heavy loads, but they can win on SSDs because they write less overall. The buffering idea works for any tree index, e.g. bulk loading R-trees. PostgreSQL's **GiST** implements buffer trees (pp. 669–670).

### 14.9 Bitmap Indices

- Bitmap indices are designed for easy querying on **multiple keys**, though each is built on one key. Records must be numbered sequentially from, say, 0, and record n must be easy to fetch, e.g. with fixed-size records in consecutive blocks (p. 670).
- They suit attributes with a small number of values (e.g. 2 to 20). Example: relation `instructor_info` with gender (m/f) and income_level in five levels: **L1: 0–9999, L2: 10,000–19,999, L3: 20,000–39,999, L4: 40,000–74,999, L5: 75,000–∞** (pp. 670–671).
- A **bitmap** is an array of bits. A bitmap index on attribute A has one bitmap per value vj. Bit i is 1 if record i has value vj, else 0 (p. 670).
- A single-value selection (all m) gains little, since likely every block is read anyway. The gain is for **selections on multiple keys** (p. 671).
- `where gender = 'f' and income_level = 'L2'`: AND the bitmaps, **01101 AND 01000 = 01000** (p. 671).
- With 2 × 5 values about 1 in 10 records match both conditions, and more conditions give smaller fractions. Fetch the records for the 1 bits. If the fraction is large, a full scan is cheaper (p. 672). Aggregates, faster bitmap operations and hybrid B+-tree/bitmap indices are in Section 24.3.

### 14.10 Indexing of Spatial and Temporal Data

- Hash indices and B+-trees do not suit data with two or more dimensions, or tuples with time intervals (p. 672).

**14.10.1 Indexing of Spatial Data**

- Spatial data are points or regions in two or more dimensions: a restaurant's (latitude, longitude), a farm's polygon (p. 672).
- A B+-tree on (latitude, longitude) answers exact-point queries but not "within 500 meters", "within a rectangle" (both **range queries**) or "nearest restaurant" (a **nearest neighbor query**) (p. 672).
- **k-d tree**: each level splits space in two along one dimension, cycling through dimensions, with about half the points on each side. Splitting stops below a maximum number of points per node. In Figure 14.29 the maximum per leaf is 1, and the line numbers give the tree level of each node (pp. 672–673).
- Rectangular range search, e.g. x in 50–80 and y in 40–70, runs recursively. At an internal node split on x at xi (left < xi, right ≥ xi), recurse into both children if the range contains xi, else only into the side containing the range. At a leaf, return the entries inside the range. Nearest neighbor search is also efficient but not described (pp. 673–674).
- The **k-d-B tree** gives each internal node multiple children, the way a B-tree extends a binary tree, and suits secondary storage better (p. 674).
- **Quadtrees** divide 2-D space into four quadrants per node (Section 24.4.1) (p. 674).
- Regions (segments, polygons) crossing a partition line get split and stored in several subtrees, which is inefficient (p. 674).
- **R-tree**: a balanced tree with objects in the leaves, like a B+-tree, but each node has a **bounding box**, the smallest axis-parallel rectangle containing its objects (leaf) or its children's boxes (internal). Internal nodes store children's bounding boxes and pointers (p. 674). Figure 14.30 shows rectangles A–I under bounding boxes BB1, BB2, BB3 (pp. 674–675).
- Unlike R*-trees and interval trees, R-trees store **one copy** per object and are easily kept at least half full. Queries may search multiple paths, but storage efficiency and similarity to B-trees make them popular (p. 675).

**14.10.2 Indexing Temporal Data**

- Temporal tuples carry a valid-time interval (Section 7.10), e.g. a course_id whose title changes over time. An interval has a start and an end, each closed or open. "Valid now" uses end time infinity, e.g. **9999-12-31** (p. 675).
- A valid period with gaps is represented by several tuples, each with one interval (p. 676).
- An index on a alone may return many tuples whose intervals miss the time point t1. Better is a **spatial index (R-tree)** over two dimensions, a and time, where each tuple is a line segment (p. 676).
- Infinite end times break bounding boxes. Fix: keep **current tuples** in a B+-tree on (a, start time) and non-current ones in an R-tree, and search both. The current-tuple search is a range query with a = v and start ts ≤ ti (p. 676).
- The **interval B+-tree** gives better guarantees, but most systems reuse R-trees. Temporal primary-key constraints (same key, non-overlapping intervals) can be checked with temporal indices (p. 676).

### 14.11 Summary

The chapter's own recap (pp. 677–678):

- Indices reduce the cost of queries that touch few records. Dense indices have entries for every search-key value; sparse ones for some.
- An index whose key's sort order matches the relation's is clustering; others are nonclustering (secondary). Secondary indices speed other queries but add modification overhead.
- Index-sequential files degrade as they grow, and B+-trees fix that. B+-tree height is proportional to the logarithm, to base N, of the number of records, where each nonleaf node stores N pointers (often around 50 or 100). They are much shorter than AVL-style binary trees.
- Lookup, insert and delete are all logarithmic. B+-trees index files and can also organize records in a file.
- B-trees avoid redundant key storage but are more complex and have lower fanout, so B+-trees are almost universally preferred.
- Hashing is used in memory and on disk. Multi-attribute selections can intersect record identifiers from several indices.
- LSM and buffer trees handle high random write rates. Bitmap indices are compact for few-valued attributes, and their fast intersections suit multi-attribute queries.
- R-trees (with R+- and R*-tree variants) are the multidimensional extension of B-trees. Quadtrees help spatial joins. Temporal data uses spatial indices or the interval B+-tree.

## Key terms

| Term | Meaning |
|---|---|
| Ordered index | Index storing search-key values in sorted order (pp. 624–625) |
| Hash index | Index distributing values over buckets via a hash function (p. 624) |
| Search key | Attribute or set of attributes used to look up records in a file; not the same as primary/candidate key (p. 624) |
| Clustering index / primary index | Index whose search key also defines the sequential order of the file; may be on any search key (p. 625) |
| Nonclustering / secondary index | Index whose search key specifies an order different from the file's (p. 625) |
| Index-sequential file | File ordered sequentially on a search key, with a clustering index on it (p. 625) |
| Index entry (index record) | Search-key value plus pointers to records with that value; pointer = block id + offset (p. 626) |
| Dense index | Index entry for every search-key value in the file (p. 626) |
| Sparse index | Index entries for only some search-key values; clustering indices only (p. 626) |
| Inner / outer index | The original index and the sparse index built on it (p. 629) |
| Multilevel index | Index with two or more levels (p. 630) |
| Nonunique search key | Two or more records can have the same values for the indexed attributes (p. 632) |
| Composite search key | Search key with more than one attribute, ordered lexicographically (pp. 633–634) |
| B+-tree | Balanced tree index; nonleaf nodes (except root) have ⌈n/2⌉ to n children, the root 2 to n (p. 634) |
| Fanout | Number of pointers in a node (p. 635) |
| Internal node | Nonleaf node (p. 635) |
| Range query | Query for all records with key in [lb, ub] (p. 638) |
| Uniquifier attribute | Extra attribute (record-id, primary key, …) added to make a search key unique (p. 649) |
| B+-tree file organization | Leaf nodes store records instead of pointers (p. 651) |
| Prefix compression | Storing only a distinguishing prefix of keys in nonleaf nodes (p. 653) |
| Bulk loading | Inserting a large number of entries into an index at once (p. 654) |
| Bottom-up B+-tree construction | Building leaves from sorted entries, then each higher level from minimum values (p. 654) |
| B-tree | Like a B+-tree but each key appears once; nonleaf keys carry extra record/bucket pointers (p. 655) |
| Bucket | Unit of storage holding one or more records (p. 659) |
| Hash function | Function h from search-key values K to bucket addresses B (p. 659) |
| Overflow chaining / closed addressing | Bucket entries (and overflow buckets) kept in a linked list (pp. 659–660) |
| Open addressing | Alternative hashing scheme; unsuitable for most DB indexing (poor deletes) (p. 659) |
| Bucket overflow / skew | Bucket lacks space; uneven distribution of records across buckets (pp. 659–660) |
| Static hashing | Number of buckets fixed at index creation (p. 661) |
| Dynamic hashing | Incremental growth of bucket count; linear and extendable hashing (p. 661) |
| Covering index | Index storing extra attribute values with the pointers (p. 663) |
| Index tuning wizard / advisor | Tool recommending indices from the workload (p. 665) |
| LSM tree | In-memory L0 plus on-disk B+-trees L1…Lk, merged bottom-up (p. 666) |
| Stepped-merge index | LSM variant with up to b trees per level (p. 667) |
| Buffer tree | B+-tree with a buffer at each internal node (pp. 668–669) |
| Bitmap / bitmap index | Array of bits; one bitmap per attribute value, bit i set if record i has it (p. 670) |
| k-d tree | Tree splitting space in two per level, cycling dimensions (p. 673) |
| Quadtree | Tree dividing 2-D space into four quadrants per node (p. 674) |
| R-tree | Balanced tree with a bounding box per node, objects in leaves (p. 674) |
| Nearest neighbor query | Find the object closest to a point (p. 672) |

## Highlights — must know

### Definitions to state exactly

- **Clustering index**: "an index whose search key also defines the sequential order of the file". Also called a **primary index**, though it need not be on the primary key (p. 625).
- **Dense index**: "an index entry appears for every search-key value in the file". **Sparse index**: "an index entry appears for only some of the search-key values", and it is usable only when the relation is sorted on the search key (p. 626).
- **Secondary indices must be dense** (p. 632).
- **Sparse lookup rule**: find the entry with the largest search-key value ≤ the target, then scan forward (p. 626).

### B+-tree occupancy rules (n = maximum pointers per node)

| Node | Keys | Pointers | Minimum |
|---|---|---|---|
| Any node (Figure 14.7) | up to n − 1 (K1 < … < Kn−1) | up to n (P1 … Pn) | — |
| Leaf | ⌈(n − 1)/2⌉ … n − 1 values | Pi → record for Ki; Pn → next leaf | ⌈(n − 1)/2⌉ values |
| Internal (nonleaf, not root) | one fewer than pointers | ⌈n/2⌉ … n | ⌈n/2⌉ pointers |
| Root | — | 2 … n | 2 pointers (unless the tree is one node) |

| n | Leaf values | Internal pointers |
|---|---|---|
| 4 (Figures 14.9, 14.14–14.20) | 2 … 3 | 2 … 4 |
| 6 (Figure 14.10) | 3 … 5 | 3 … 6 |

Subtree rule (p. 636): Pi (2 ≤ i ≤ m − 1) covers Ki−1 ≤ key < Ki. P1 covers key < K1, and Pm covers key ≥ Km−1. So a separator equal to v sends the search **right**, to Pi+1.

### find and findRange (Figures 14.11 and 14.12, pp. 638–639)

```text
function find(v)
/* Assumes no duplicate keys, and returns pointer to the record with
 * search key value v if such a record exists, and null otherwise */
    Set C = root node
    while (C is not a leaf node) begin
        Let i = smallest number such that v ≤ C.Ki
        if there is no such number i then begin
            Let Pm = last non-null pointer in the node
            Set C = C.Pm
        end
        else if (v = C.Ki) then Set C = C.Pi+1
        else Set C = C.Pi        /* v < C.Ki */
    end
    /* C is a leaf node */
    if for some i, Ki = v
        then return Pi
        else return null ;       /* No record with key value v exists */
```

```text
function findRange(lb, ub)
/* Returns all records with search key value V such that lb ≤ V ≤ ub. */
    Set resultSet = {};
    Set C = root node
    while (C is not a leaf node) begin
        ... same descent as find, using lb ...
    end
    /* C is a leaf node */
    Let i be the least value such that Ki ≥ lb
    if there is no such i
        then Set i = 1 + number of keys in C;   /* To force move to next leaf */
    Set done = false;
    while (not done) begin
        Let n = number of keys in C.
        if (i ≤ n and C.Ki ≤ ub) then begin
            Add C.Pi to resultSet
            Set i = i + 1
        end
        else if (i ≤ n and C.Ki > ub)
            then Set done = true;
        else if (i > n and C.Pn+1 is not null)
            then Set C = C.Pn+1, and i = 1      /* Move to next leaf */
        else Set done = true;                   /* No more leaves to the right */
    end
    return resultSet;
```

Inside findRange, n is redefined locally as the number of keys in C, so C.Pn+1 is the next-leaf pointer.

### Cost formulas and the book's numbers

| Quantity | Formula / value | Page |
|---|---|---|
| Binary search on a b-block index | ⌈log2(b)⌉ random block reads | 628 |
| 10,000-block index | 14 reads × 10 ms = 140 ms, 7 searches/s | 629 |
| Outer index over 10,000 inner blocks | 10,000 entries = 100 blocks; 1 index read instead of 14 | 630 |
| 100,000,000 tuples | inner 1,000,000 blocks (4 GB); outer 10,000 blocks (40 MB) | 628, 630 |
| B+-tree root-to-leaf path | ≤ ⌈log⌈n/2⌉(N)⌉ nodes | 639 |
| n from a 4 KB node | 12 B key + 8 B pointer → n ≈ 200; 32 B key → n ≈ 100 | 639–640 |
| n = 100, N = 1,000,000 | ⌈log50(1,000,000)⌉ = 4 nodes; root buffered → ≤ 3 reads | 640 |
| Balanced binary tree, N = 1,000,000 | ⌈log2(N)⌉ ≈ 20 node accesses | 640 |
| Fetch the record (unique key) | + 1 random I/O | 640 |
| Range query, M pointers | ≤ ⌈M/(n/2)⌉ + 1 leaves, + up to M random I/Os for a secondary index | 640 |
| Insert / delete worst case | ∝ log⌈n/2⌉(N) I/Os | 647 |
| Splits with fanout 100 | 1 in 100 to 1 in 50 inserts | 649 |
| Fill factor | > 2/3 with random inserts; 1/2 with sorted inserts | 649 |
| 3-node redistribution | ≥ ⌊2n/3⌋ entries; 3⌊2n/3⌋ − 1 < 2n; 3 siblings → ⌊3n/4⌋; m nodes → ⌊(m − 1)n/m⌋ | 652 |
| Tuple-at-a-time build, 100 M records | ≥ 1,000,000 s; scan relation: 200 s (100 B, 50 MB/s) | 654 |
| Bulk load | 1 M leaves × ~1 ms sequential; well under 1000 s | 654 |
| Hash buckets | (nr/fr) ∗ (1 + d), d ≈ 0.2 | 660 |
| LSM levels | ∝ logk(I/M) | 667 |
| B+-tree random writes on disk | ≤ 100 writes/inserts per second per disk (10 ms) | 666 |

### Insertion algorithm (Figures 14.16 and 14.17, pp. 643–644)

```text
procedure insert(value K, pointer P)
    if (tree is empty) create an empty leaf node L, which is also the root
    else Find the leaf node L that should contain key value K
    if (L has less than n − 1 key values)
        then insert_in_leaf (L, K, P)
        else begin /* L has n − 1 key values already, split it */
            Create node L′
            Copy L.P1 … L.Kn−1 to a block of memory T that can
                hold n (pointer, key-value) pairs
            insert_in_leaf (T, K, P)
            Set L′.Pn = L.Pn ; Set L.Pn = L′
            Erase L.P1 through L.Kn−1 from L
            Copy T.P1 through T.K⌈n/2⌉ from T into L starting at L.P1
            Copy T.P⌈n/2⌉+1 through T.Kn from T into L′ starting at L′.P1
            Let K′ be the smallest key-value in L′
            insert_in_parent(L, K′, L′)
        end

procedure insert_in_leaf (node L, value K, pointer P)
    if (K < L.K1)
        then insert P, K into L just before L.P1
        else begin
            Let Ki be the highest value in L that is less than or equal to K
            Insert P, K into L just after L.Ki
        end

procedure insert_in_parent(node N, value K′, node N′)
    if (N is the root of the tree)
        then begin
            Create a new node R containing N, K′, N′  /* N and N′ are pointers */
            Make R the root of the tree
            return
        end
    Let P = parent (N)
    if (P has less than n pointers)
        then insert (K′, N′) in P just after N
        else begin /* Split P */
            Copy P to a block of memory T that can hold P and (K′, N′)
            Insert (K′, N′) into T just after N
            Erase all entries from P; Create node P′
            Copy T.P1 … T.P⌈(n+1)/2⌉ into P
            Let K′′ = T.K⌈(n+1)/2⌉
            Copy T.P⌈(n+1)/2⌉+1 … T.Pn+1 into P′
            insert_in_parent(P, K′′, P′)
        end
```

Split rules in one place:

| Split | Left keeps | Right gets | Goes to parent |
|---|---|---|---|
| Leaf (n values in T) | first ⌈n/2⌉ values | the rest | **copy** of smallest key in new leaf (K′) |
| Nonleaf (n + 1 pointers in T) | T.P1 … T.P⌈(n+1)/2⌉ | T.P⌈(n+1)/2⌉+1 … T.Pn+1 | K′′ = T.K⌈(n+1)/2⌉, **moved**, kept in neither half |

### Deletion algorithm (Figure 14.21, p. 648)

```text
procedure delete(value K, pointer P)
    find the leaf node L that contains (K, P)
    delete_entry(L, K, P)

procedure delete_entry(node N, value K, pointer P)
    delete (K, P) from N
    if (N is the root and N has only one remaining child)
    then make the child of N the new root of the tree and delete N
    else if (N has too few values/pointers) then begin
        Let N′ be the previous or next child of parent(N)
        Let K′ be the value between pointers N and N′ in parent(N)
        if (entries in N and N′ can fit in a single node)
            then begin /* Coalesce nodes */
                if (N is a predecessor of N′) then swap_variables(N, N′)
                if (N is not a leaf)
                    then append K′ and all pointers and values in N to N′
                    else append all (Ki, Pi) pairs in N to N′; set N′.Pn = N.Pn
                delete_entry(parent(N), K′, N); delete node N
            end
        else begin /* Redistribution: borrow an entry from N′ */
            if (N′ is a predecessor of N) then begin
                if (N is a nonleaf node) then begin
                    let m be such that N′.Pm is the last pointer in N′
                    remove (N′.Km−1, N′.Pm) from N′
                    insert (N′.Pm, K′) as the first pointer and value in N,
                        by shifting other pointers and values right
                    replace K′ in parent(N) by N′.Km−1
                end
                else begin
                    let m be such that (N′.Pm, N′.Km) is the last pointer/value
                        pair in N′
                    remove (N′.Pm, N′.Km) from N′
                    insert (N′.Pm, N′.Km) as the first pointer and value in N,
                        by shifting other pointers and values right
                    replace K′ in parent(N) by N′.Km
                end
            end
            else … symmetric to the then case …
        end
    end
```

- Order of preference: **coalesce if the two nodes fit in one, otherwise redistribute** (borrow one entry).
- Nonleaf coalesce pulls the parent separator K′ **down** into the merged node. Nonleaf redistribution **rotates** a key through the parent: the sibling's last key goes up and K′ comes down.
- "Too few": fewer than ⌈n/2⌉ pointers (nonleaf) or fewer than ⌈(n − 1)/2⌉ values (leaf).

### Worked examples (n = 4) at a glance

| Step | Figure | What happens |
|---|---|---|
| Insert Adams | 14.13, 14.14 | Leaf (Brandt, Califieri, Crick) splits into (Adams, Brandt) and (Califieri, Crick); "Califieri" inserted into parent (Einstein, Gold) → (Califieri, Einstein, Gold) |
| Insert Lamport | 14.15 | Leaf (Gold, Katz, Kim) → (Gold, Katz) + (Kim, Lamport); parent overfull → (Califieri, Einstein) + (Kim); "Gold" moves up to root → (Gold, Mozart) |
| Delete Srinivasan (from 14.14) | 14.18 | Leaf (Wu) merges into (Mozart, Singh); parent underfull, 5 pointers > 4 → redistribute; "Gold" up to root, "Mozart" down |
| Delete Singh, Wu | 14.19 | Leaf underfull, cannot merge → borrow "Kim"; separator "Mozart" → "Kim" |
| Delete Gold | 14.20 | Leaf merges → (Katz, Kim, Mozart); parent merges with sibling, "Gold" pulled down; root has one child → removed; height − 1 |

### Hashing essentials (pp. 659–661)

- h: K → B. Lookup computes h(Ki) and checks every record in the bucket, because different keys can collide.
- Overflow chaining (closed addressing) is the standard. Open addressing is rejected because of deletes.
- Number of buckets = (nr/fr) ∗ (1 + d), with d ≈ 0.2, leaving about 20% empty.
- Equality only, no range queries. Static hashing needs the record count up front. Dynamic schemes are linear and extendable hashing (Section 24.5).

### Bitmap example (Figure 14.28, pp. 670–671)

| Record | ID | gender | income_level |
|---|---|---|---|
| 0 | 76766 | m | L1 |
| 1 | 22222 | f | L2 |
| 2 | 12121 | f | L1 |
| 3 | 15151 | m | L4 |
| 4 | 58583 | f | L3 |

Bitmaps: m = 10010, f = 01101; L1 = 10100, L2 = 01000, L3 = 00001, L4 = 00010, L5 = 00000.
gender = 'f' AND income_level = 'L2': 01101 AND 01000 = **01000** → record 1 (ID 22222).

## Illustrations

Sparse index, one entry per block (after Figure 14.3, p. 627). The figure shows the entries 10101, 32343 and 76766 pointing into the sorted instructor file:

```
 sparse index          instructor file (sorted on ID)
 +-------+             +-------+------------+------------+-------+
 | 10101 |-----------> | 10101 | Srinivasan | Comp. Sci. | 65000 |
 |       |             | 12121 | Wu         | Finance    | 90000 |
 |       |             | 15151 | Mozart     | Music      | 40000 |
 |       |             | 22222 | Einstein   | Physics    | 95000 |  <- lookup 22222:
 | 32343 |-----------> | 32343 | El Said    | History    | 60000 |     largest entry <= 22222
 |       |             | 33456 | Gold       | Physics    | 87000 |     is 10101, then scan
 |       |             | 45565 | Katz       | Comp. Sci. | 75000 |
 |       |             | 58583 | Califieri  | History    | 62000 |
 |       |             | 76543 | Singh      | Finance    | 80000 |
 | 76766 |-----------> | 76766 | Crick      | Biology    | 72000 |
 +-------+             | 83821 | Brandt     | Comp. Sci. | 92000 |
                       | 98345 | Kim        | Elec. Eng. | 80000 |
                       +-------+------------+------------+-------+
```

Secondary index on the noncandidate key dept_name, with buckets (after Figure 14.6, p. 633). The bucket contents are reconstructed from the file, since the extraction does not show the arrows:

```
 index          buckets of record pointers     instructor file (sorted on ID)
 Biology    ->  [76766]
 Comp. Sci. ->  [10101, 45565, 83821]          records are in ID order, so the
 Elec. Eng. ->  [98345]                        three Comp. Sci. records sit in
 Finance    ->  [12121, 76543]                 different places in the file
 History    ->  [32343, 58583]
 Music      ->  [15151]
 Physics    ->  [22222, 33456]
```

Two-level sparse index (after Figure 14.5, p. 629):

```
  outer index          inner index              data
 (in memory)          (index blocks)           (data blocks)
 +--------+          +--------------+         +--------------+
 |  k1  *-+--------> | index block 0|--+----> | data block 0 |
 |  k2  *-+--+       |  ...         |  +----> | ...          |
 |  ...   |  |       +--------------+         +--------------+
 +--------+  +-----> | index block 1|-------> | data block 1 |
                     |  ...         |         | ...          |
                     +--------------+         +--------------+
```

B+-tree for instructor, n = 4 (Figure 14.9, p. 636). Leaves are chained left to right through Pn, and each leaf value points to its instructor record:

```
                                 [ Mozart ]
                       _________/          \_________
                      /                              \
             [ Einstein | Gold ]                [ Srinivasan ]
             /         |        \                 /          \
 [Brandt Califieri Crick] [Einstein El Said] [Gold Katz Kim] [Mozart Singh] [Srinivasan Wu]
           L1                     L2               L3              L4             L5
                 L1 -> L2 -> L3 -> L4 -> L5   (leaf chain)
```

B+-tree for instructor, n = 6 (Figure 14.10, p. 636), one level shorter:

```
                          [ El Said | Mozart ]
                         /         |          \
 [Brandt Califieri Crick Einstein] [El Said Gold Katz Kim] [Mozart Singh Srinivasan Wu]
```

After inserting "Adams" (Figure 14.14, p. 642):

```
                                       [ Mozart ]
                          ____________/          \____________
                         /                                    \
           [ Califieri | Einstein | Gold ]                [ Srinivasan ]
           /         |          |        \                 /          \
 [Adams Brandt] [Califieri Crick] [Einstein El Said] [Gold Katz Kim] [Mozart Singh] [Srinivasan Wu]
```

After inserting "Lamport" (Figure 14.15, p. 643). "Gold" moved up and is in neither split half:

```
                                   [ Gold | Mozart ]
                  ________________/       |         \________________
                 /                        |                          \
     [ Califieri | Einstein ]          [ Kim ]                  [ Srinivasan ]
     /          |           \          /     \                   /          \
 [Adams Brandt] [Califieri Crick] [Einstein El Said] [Gold Katz] [Kim Lamport] [Mozart Singh] [Srinivasan Wu]
```

After deleting "Srinivasan" from Figure 14.14 (Figure 14.18, p. 645): merge at the leaf, redistribution at the internal level ("Gold" up, "Mozart" down):

```
                                  [ Gold ]
                       __________/        \__________
                      /                              \
          [ Califieri | Einstein ]                 [ Mozart ]
          /          |           \                 /         \
 [Adams Brandt] [Califieri Crick] [Einstein El Said] [Gold Katz Kim] [Mozart Singh Wu]
```

After deleting "Singh" and "Wu" (Figure 14.19, p. 646): leaf redistribution, separator "Mozart" → "Kim":

```
                                  [ Gold ]
                       __________/        \__________
                      /                              \
          [ Califieri | Einstein ]                  [ Kim ]
          /          |           \                 /       \
 [Adams Brandt] [Califieri Crick] [Einstein El Said] [Gold Katz] [Kim Mozart]
```

After deleting "Gold" (Figure 14.20, p. 647): two merges, the root is removed, and the height drops by one. "Gold" survives only as a separator:

```
                    [ Califieri | Einstein | Gold ]
                   /           |          |        \
       [Adams Brandt] [Califieri Crick] [Einstein El Said] [Katz Kim Mozart]
```

B+-tree file organization, with records (key, value) in the leaves (Figure 14.22, p. 651):

```
                                   [ I ]
                       ___________/     \___________
                      /                             \
                  [ C | F ]                      [ K | M ]
                 /    |    \                    /    |    \
 [(A,4)(B,8)] [(C,1)(D,9)(E,4)] [(F,7)(G,3)(H,3)] [(I,4)(J,8)] [(K,1)(L,6)] [(M,4)(N,8)(P,6)]
```

B-tree equivalent of Figure 14.9 (Figure 14.23, p. 655). Each key appears once, and nonleaf keys carry their own record pointer:

```
                   [ Einstein* | Katz* | Singh* ]        * = pointer to that record
                  /           |       |          \
 [Brandt Califieri Crick] [El Said Gold] [Kim Mozart] [Srinivasan Wu]
```

Typical node layouts (Figures 14.7 and 14.24, pp. 634, 656):

```
B+-tree node:      | P1 | K1 | P2 | ... | Pn-1 | Kn-1 | Pn |
B-tree leaf:       | P1 | K1 | P2 | ... | Pn-1 | Kn-1 | Pn |
B-tree nonleaf:    | P1 | B1 | K1 | P2 | B2 | K2 | ... | Pm-1 | Bm-1 | Km-1 | Pm |   (m < n)
                     Pi = tree pointer, Bi = bucket or file-record pointer
Buffer-tree node:  | p1 k1 p2 k2 p3 k3 p4 k4 p5 k5 p6 |  + Buffer   (Figure 14.27)
```

Disk-based hashing with overflow chaining (after Figure 14.25, p. 660):

```
 bucket 0  [ .... ]
 bucket 1  [ full ] --> [ overflow ] --> [ overflow ]   overflow buckets for bucket 1
 bucket 2  [ .... ]
 bucket 3  [ .... ]
```

LSM tree with three levels (Figure 14.26, p. 666):

```
   memory   [ L0 ]   in-memory B+-tree, receives all inserts
   -------- | -------------------------------------------
   disk     [ L1 ]   merged with L0 when L0 fills (bottom-up rebuild)
            [ L2 ]   up to k times larger than L1
            [ L3 ]   up to k times larger than L2
```

R-tree (after Figure 14.30, p. 675). The left side of the figure shows rectangles A–I in three dashed bounding boxes; only the tree is drawn here:

```
                 [ BB1 | BB2 | BB3 ]
                 /       |        \
          [A B C]     [D E F]     [G H I]
```

Figure 14.29 (k-d tree division of space, p. 673) cannot be rebuilt from the extracted text. It shows points in 2-D space divided by lines labelled with the tree level (1, 2, 3) of the node each line represents, with at most one point per leaf.

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 14 | Elmasri & Navathe |
|---|---|---|
| Index classes | Two classes: **clustering = primary** (key defines file order, on **any** search key, key or not) and **nonclustering = secondary** (p. 625) | Three classes, Table 17.1: **primary** (ordering **key** field), **clustering** (ordering **nonkey** field), **secondary** (nonordering field) ([Ch 17](../course_book/ch17-indexing-and-physical-design.md) §17.1) |
| Dense / sparse | Dense = entry for every **search-key value**. So Figure 14.4 (one entry per dept_name on a sorted file) is a *dense* clustering index, and secondary indices "must be dense" (pp. 626, 632) | Dense = entry for every search key value (every record). A clustering index (one entry per distinct value) is listed as **nondense**, and secondary nonkey option 3 (bucket of pointers) is nondense (Table 17.2) |
| Index entry pointer | Search-key value plus a **record** pointer (block id + offset). A sparse entry points to the first record with that value (p. 626) | Primary index entry <K(i), P(i)>: K(i) is the key of the block's first record (the **anchor record / block anchor**), P(i) a **block** pointer (§17.1.1) |
| "Anchor" terminology | Not used. The book says "index entry", "search-key value" and "pointer", with one entry per block as the recommended compromise (pp. 626–628) | Book: the anchor is the first *record* of a block. **IV1351 slides**: "anchor" = the block **pointer**, "anchor key" = the key. In Silberschatz terms, the course's anchor key is the index entry's search-key value and the course's anchor is its pointer |
| B+-tree order | **n** = maximum **pointers** per node, leaf or nonleaf. Up to n − 1 keys. Leaf holds ⌈(n − 1)/2⌉ to n − 1 values (+ next pointer Pn). Nonleaf holds ⌈n/2⌉ to n pointers. Root 2 to n (pp. 634–636) | **p** = internal order: at most p tree pointers and p − 1 keys, at least ⌈p/2⌉ pointers (root ≥ 2). **p_leaf** = maximum number of (key, data pointer) pairs in a leaf, plus Pnext. The book writes the leaf minimum as "at least ⌈p/2⌉ values". p and p_leaf are computed separately from block size (Examples 6–7, pp. 623–625) |
| Separator convention | Pi covers Ki−1 ≤ X < Ki. Equality goes **right** (Pi+1). The separator is the **smallest** key of the right subtree (pp. 636–638) | Pi covers Ki−1 < X ≤ Ki. Equality goes **left**. Each internal key is the **rightmost** leaf value of the left subtree (§17.3.2) |
| Leaf split | Keep the first ⌈n/2⌉ of n values, copy the smallest key of the new leaf up (p. 642) | Keep j = ⌈(p_leaf + 1)/2⌉, copy Kj (the last kept key) up (p. 629) |
| Nonleaf split | Keep ⌈(n + 1)/2⌉ pointers, move T.K⌈(n+1)/2⌉ up (p. 644) | Split at j = ⌊(p + 1)/2⌋, move Kj up without a copy (p. 629) |
| Deletion order | **Coalesce first** if the nodes fit in one, otherwise borrow one entry. Deleted keys may remain as separators ("Gold", Figure 14.20) (pp. 646–648) | **Redistribute first** (left sibling, then right), merge as a last resort. A copy of the deleted key in an internal node is replaced (p. 629) |
| Fill factor | Random inserts give more than 2/3 full; sorted inserts half full (p. 649) | About 69% after random inserts and deletes (p. 621) |
| Cost | ⌈log⌈n/2⌉(N)⌉ nodes + 1 record I/O; the n = 100, N = 1 M example gives 4 (pp. 639–640) | Levels from fo; Example 7 capacity (255,507 pointers, 3 levels); single-level cost ⌈log2 bi⌉ + 1 |
| Multilevel index | Outer/inner index, 10,000 → 100 blocks example (pp. 629–630) | fo-based levels, ISAM cylinder/track index (§17.2). Silberschatz mentions track/cylinder levels only in a footnote (p. 630) |
| Duplicate keys | Uniquifier (ai, Ap) is the standard. Deletion with duplicates can be linear (pp. 637, 649–650) | Options 1–3 for nonkey secondary indexes; some systems append Row_id (§17.6.4) |
| Secondary index with primary-key values | §14.4.2, to survive record relocation | **Logical index** <K, Kp>, §17.6.1 |
| Bulk loading, prefix compression | §14.4.3–14.4.4 ("Silb" between "Silas" and "Silver") | §17.6.2 ("Nac"/"Nay" around "Navathe") |
| B-tree | Figures 14.23–14.24, with an extra pointer Bi per nonleaf key. Notes that industry says "B-tree" for B+-tree (p. 655) | §17.3.1, data pointers Pri in every node; Example 5 capacity |
| Hashing | §14.5: overflow chaining (closed addressing), (nr/fr)(1 + d) buckets, static hashing. Linear and **extendable** hashing deferred to Section 24.5 | [Ch 16](../course_book/ch16-disk-storage-file-structures-hashing.md) §16.8: internal hashing (mod, folding, open addressing, chaining, multiple hashing), external hashing, **extendible** hashing (global/local depth), dynamic and linear hashing in detail |
| Multiple keys | Three strategies, composite B+-tree, **covering indices** (§14.6) | Same three strategies, composite index, **partitioned hashing**, **grid files** (§17.4) |
| Bitmap | `instructor_info`, gender × income_level (Figure 14.28) | EMPLOYEE Sex × Zipcode, existence bitmap, space figures, bitmaps in B+-tree leaves (§17.5.2) |
| Only in Silberschatz | Flash and main-memory indexing, LSM trees, buffer trees, k-d/k-d-B trees, quadtrees, R-trees, temporal indexing | — |
| Only in Elmasri | — | Function-based indexes, index hints, tuning, physical design decisions (§17.5.3, §17.6.3–17.7) |

For Quiz 5 the arithmetic comes from Elmasri (bfr, bi, p and p_leaf). Silberschatz is the better reference for the **step-by-step B+-tree insertion and deletion** with exact pseudocode and for write-optimized structures. When moving between the books, convert the node-size parameter. In a Silberschatz node with n pointers the leaf holds n − 1 keys. Elmasri's p_leaf counts the (key, data pointer) pairs directly.

## Common pitfalls

- **"Primary index" does not mean "index on the primary key"** in Silberschatz. It is a synonym for clustering index, on whatever key orders the file (p. 625).
- **Sparse indices only work on clustering indices.** A secondary index must be dense (pp. 626, 632).
- **"Dense" differs between the books.** Silberschatz calls a one-entry-per-department index on a dept-sorted file dense (Figure 14.4). Elmasri calls the same clustering index nondense.
- **Mixing up the two minimums.** Leaves need ⌈(n − 1)/2⌉ **values**, and nonleaf nodes need ⌈n/2⌉ **pointers**. For n = 4 both are 2, but for n = 6 they are 3 values and 3 pointers, and for n = 5 they are 2 values and 3 pointers (pp. 635, 647).
- **n counts pointers, not keys.** A node with n = 4 holds three keys (p. 634).
- **Leaf split copies the separator up; nonleaf split moves it up.** In the Lamport example "Gold" ends up only in the root, while "Califieri" stays in both a leaf and an internal node (pp. 642–643).
- **Equality goes right in Silberschatz's find.** If v = Ki, follow Pi+1. Elmasri's convention goes left (p. 638).
- **A key in an internal node need not exist in a leaf** after deletions ("Gold", Figure 14.20) (p. 647).
- **The cost bound uses base ⌈n/2⌉, not n.** It is the worst case with half-full nodes, ⌈log50(1,000,000)⌉ = 4 for n = 100. The summary's "base N" uses N for pointers per node, whereas §14.3.2 uses N for records (pp. 639, 677).
- **Do not forget the extra I/O to fetch the record**, and up to M random I/Os for a range on a secondary index (p. 640).
- **Sorted inserts leave nodes half full**, while random inserts fill them above two-thirds (p. 649).
- **Hash indices cannot answer range queries**, and colliding keys share a bucket, so every record's key must be checked (p. 659).
- **"Closed addressing" is chaining**, not probing. Open addressing is the probing scheme the book rejects (p. 659).
- **Bitmap indices do not help single-value selections** much. Their payoff is ANDing several conditions (p. 671).
- **A composite index (dept_name, salary) does not help `dept_name < … and salary < …`**, because a comparison on the first attribute is not a range on the composite key (p. 663).
- **"B-tree" in vendor manuals usually means B+-tree** (p. 655).

## Self-check

1. For a B+-tree with n = 4, state the minimum and maximum number of values in a leaf and of pointers in an internal node and in the root.
2. Using the sparse index of Figure 14.3, how is the record for ID 22222 found?
3. Why must a secondary index be dense while a clustering index may be sparse?
4. With 4 KB nodes, n = 100 and 1,000,000 search-key values, how many nodes does a B+-tree lookup access, and how does that compare with a balanced binary tree?
5. Describe what happens when "Adams" and then "Lamport" are inserted into the tree of Figure 14.9.
6. After deleting "Srinivasan" from Figure 14.14, why is the underfull internal node redistributed rather than coalesced, and which keys move?
7. Why do most systems index (name, ID) instead of name, and how are all tuples with name = v retrieved?
8. Compute the result of gender = 'f' AND income_level = 'L2' on Figure 14.28.
9. How many buckets does the book recommend for a static hash index, and why can a hash index not answer salary between 50000 and 100000?
10. A Quiz 5 question says "anchor key: 9B and anchor: 6B". Translate it into Silberschatz's index-entry terms.
11. Why are LSM trees attractive both for BigTable/HBase and for SSDs?

<details><summary>Answers</summary>

1. Leaf: at least ⌈(n − 1)/2⌉ = 2 and at most n − 1 = 3 values. Internal node: at least ⌈n/2⌉ = 2 and at most n = 4 pointers. Root: at least 2 pointers (unless the tree is one node) and at most 4 (pp. 634–636).
2. There is no entry for 22222. The largest entry ≤ 22222 is 10101, so follow its pointer and read the file sequentially until 22222 is found (p. 626).
3. A clustering index's file is sorted on the key, so records with intermediate values are found by scanning forward from the nearest entry. In a secondary index's file, records with intermediate values can be anywhere, so every value, and for nonunique keys every record, needs a pointer (p. 632).
4. At most ⌈log50(1,000,000)⌉ = 4 nodes, typically three or fewer disk reads because the root is buffered, plus one I/O for the record. A balanced binary tree needs about ⌈log2(N)⌉ ≈ 20 node accesses (pp. 639–640).
5. Adams: leaf (Brandt, Califieri, Crick) is full, so the four values split into (Adams, Brandt) and (Califieri, Crick), and "Califieri" is inserted into the parent, which becomes (Califieri, Einstein, Gold) (Figure 14.14). Lamport: leaf (Gold, Katz, Kim) splits into (Gold, Katz) and (Kim, Lamport). (Kim, n1) overfills the parent, which splits into (Califieri, Einstein) with three pointers and (Kim) with two. "Gold" goes to neither half and is inserted into the root, giving (Gold, Mozart) (Figure 14.15) (pp. 641–643).
6. The node has one pointer and its sibling (Califieri, Einstein, Gold) has four. Together that is five pointers, against a maximum of four, so they cannot coalesce. The sibling's rightmost pointer (to the Gold leaf) moves over, "Mozart" comes down from the parent into the right node, and "Gold" goes up into the parent (Figure 14.18) (pp. 645–646).
7. Duplicate keys complicate updates, and deleting one record among many duplicates can cost time linear in the number of records. Appending the primary key (a uniquifier) makes keys unique, so deletion is one root-to-leaf traversal. All tuples with name = v are fetched with findRange((v, −∞), (v, ∞)) (pp. 637, 640, 649–650).
8. f = 01101 and L2 = 01000, so the AND is 01000: only record 1 (ID 22222) qualifies (p. 671).
9. (nr/fr) ∗ (1 + d) with d ≈ 0.2, which leaves about 20% of the space empty to reduce overflow (p. 660). Hashing spreads values over buckets without preserving order, so values l ≤ v ≤ u are not stored together (p. 659).
10. Silberschatz has no "anchor". The index entry is a search-key value plus a pointer, so the 9 B "anchor key" is the search-key value and the 6 B "anchor" is the pointer. With one entry per block (the recommended sparse index), the key is the least value in the block (pp. 626–628). Elmasri's own "anchor record" is the first record of the block (see the Ch 17 IV1351 notes).
11. LSM trees never update in place. They write new, sequential, full B+-trees on merge, which fits append-only distributed file systems (BigTable, HBase). On SSDs, which also lack in-place update and need costly erases, the reduced number of page writes gives the benefit (pp. 667–668).

</details>
