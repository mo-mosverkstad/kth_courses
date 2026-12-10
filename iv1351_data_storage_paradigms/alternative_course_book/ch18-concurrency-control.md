# Chapter 18 — Concurrency Control

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Seven: Transaction Management · pp. 835–904
> **IV1351 relevance:** **Core.** Lecture 6 (Transactions) and Quiz 4: lock modes and compatibility, two-phase locking (basic, strict, rigorous), deadlock handling, multiple granularity, timestamp ordering, validation, multiversion schemes and snapshot isolation.
> **Main course book:** Elmasri & Navathe [Ch 21](../course_book/ch21-concurrency-control-techniques.md) (concurrency control techniques). View serializability and isolation levels are in E&N Ch 20.

## At a glance

- Isolation is not preserved automatically when transactions run concurrently, so the system uses **concurrency-control schemes**. No scheme is clearly best; in practice the most used are **two-phase locking** and **snapshot isolation**. Failures are ignored here and handled in Chapter 19 (p. 835).
- **Locking.** Shared (S) and exclusive (X) locks with a compatibility matrix, requested with `lock-S(Q)` / `lock-X(Q)` and released with `unlock(Q)`. **Two-phase locking** (growing then shrinking phase) guarantees conflict serializability, ordered by **lock points**, but neither deadlock freedom nor cascadelessness. **Strict 2PL** holds X locks to commit; **rigorous 2PL** holds all locks to commit (pp. 835–844).
- Locks are granted by a **lock manager** using a hash-based **lock table** of FIFO request lists, which also prevents starvation. The **tree protocol** is a non-two-phase protocol that is conflict serializable and deadlock-free (pp. 844–848).
- **Deadlocks** are handled by prevention (lock ordering, **wait–die**, **wound–wait**, timeouts) or by detection with a **wait-for graph** (deadlock iff cycle) plus recovery: victim selection, total or partial rollback, and a cap on how often a victim is chosen (pp. 849–853).
- **Multiple granularity** locks a tree of database / area / file / record with intention modes **IS, IX, SIX** and a 5 × 5 compatibility matrix; locks go root-to-leaf and are released leaf-to-root. **Lock escalation** replaces many tuple locks by one relation lock (pp. 853–857).
- **Inserts, deletes and predicate reads** cause the **phantom phenomenon**; the **index-locking protocol** turns phantom conflicts into conflicts on index leaves, and **next-key locking** refines it (pp. 857–861, 887).
- **Non-locking schemes**: **timestamp ordering** with W-/R-timestamps and **Thomas' write rule** (view serializable), **validation** (optimistic, read/validation/write phases), **multiversion timestamp ordering** and **multiversion 2PL** (pp. 861–872).
- **Snapshot isolation** (first committer wins / first updater wins) prevents lost updates but allows **write skew**, so it is not serializable; **serializable snapshot isolation** and `for update` fix this. Weaker levels in practice are **degree-two consistency** and **cursor stability**; user interactions are handled by version-number optimistic control. Advanced topics: online index creation, B+-tree **crabbing** and **B-link trees**, latch-free structures with CAS, operation locks, real-time systems (pp. 872–894).

## Section by section

### Chapter introduction

- Chapter 17 introduced isolation. Under concurrency, the system must control the interaction of transactions using a **concurrency-control scheme**. Failures are ignored in this chapter (p. 835).
- No one scheme is clearly the best; each has advantages. The most frequently used in practice are two-phase locking and snapshot isolation (p. 835).

### 18.1 Lock-Based Protocols

- To ensure isolation, items are accessed in a mutually exclusive way: a transaction may access an item only if it currently holds a lock on it (p. 835).

**18.1.1 Locks**

- Two modes (p. 835):
  1. **Shared (S)**: Ti can read but not write Q.
  2. **Exclusive (X)**: Ti can both read and write Q.
- A transaction requests the lock from the **concurrency-control manager** and proceeds only after the lock is granted (pp. 835–836).
- **Compatibility function**: mode A is **compatible** with mode B if Ti can be granted A on Q immediately although Tj (Tj ≠ Ti) holds B on Q. comp(A, B) is true iff A is compatible with B (Figure 18.1, p. 836). S is compatible with S but not with X, so many S locks can coexist and an X request waits until they are released (p. 836).
- Instructions: `lock-S(Q)`, `lock-X(Q)`, `unlock(Q)`. If the item is locked in an incompatible mode, Ti waits until all incompatible locks held by others are released (p. 836).
- A transaction must hold a lock as long as it accesses the item. Unlocking right after the last access is not necessarily desirable, since serializability may not be ensured (p. 836).
- **Banking example** (A = $100, B = $200): T1 transfers $50 from B to A; T2 displays A + B. Serially T2 shows $300. In **schedule 1** (Figure 18.4) T1 unlocks B too early and T2 shows **$250** (pp. 836–838).
- From now on the concurrency-control manager column is dropped: a lock is assumed granted just before the transaction's next action (pp. 837–838).
- **T3** and **T4** are T1 and T2 with unlocking delayed to the end (Figures 18.5, 18.6). The $250 result is no longer possible (p. 838).
- **Deadlock** (schedule 2, Figure 18.7): T3 holds X(B) and wants X(A); T4 holds S(A) and wants S(B). Neither can proceed; one must be rolled back, releasing its locks (pp. 838–839).
- Unlocking too early gives inconsistent states; not unlocking before requesting another lock can give deadlocks. Deadlocks are "a necessary evil" of locking and are preferable to inconsistent states, because they can be handled by rollback (p. 839).
- A **locking protocol** is a set of rules saying when a transaction may lock and unlock each item. It restricts the set of possible schedules to a proper subset of all serializable schedules (pp. 839–840).
- **Precedes**: Ti → Tj if for some Q, Ti held mode A on Q, Tj later held mode B on Q, and comp(A, B) = false. Then Ti must come before Tj in any equivalent serial schedule (similar to the precedence graph of Section 17.6) (p. 840).
- A schedule is **legal** under a protocol if it is a possible schedule for transactions that follow the protocol. A protocol **ensures conflict serializability** iff all legal schedules are conflict serializable, i.e., → is acyclic for all of them (p. 840).

**18.1.2 Granting of Locks**

- **Starvation**: T2 holds S on an item, T1 waits for X, and a stream of T3, T4, … keeps being granted compatible S locks. T1 never gets X and is **starved** (pp. 840–841).
- Avoidance: grant Ti's request for mode M on Q only if (1) no other transaction holds a lock on Q in a mode that conflicts with M, and (2) no other transaction is waiting for a lock on Q and made its request before Ti. A request is never blocked by a later request (p. 841).

**18.1.3 The Two-Phase Locking Protocol**

- **Two-phase locking**: (1) **growing phase**: may obtain locks, may not release any; (2) **shrinking phase**: may release locks, may not obtain any new ones. Once a transaction releases a lock it is in the shrinking phase (p. 841).
- T3 and T4 are two phase; T1 and T2 are not. Unlocks need not be at the end: in T3, `unlock(B)` could move to just after `lock-X(A)` (p. 841).
- **Lock point**: the point where a transaction obtains its final lock (end of the growing phase). Ordering transactions by lock points gives a serializability order, so 2PL ensures conflict serializability (proof left as Practice Exercise 18.1) (p. 841).
- 2PL does **not** ensure freedom from deadlock (T3 and T4 in schedule 2 are two phase) (p. 841).
- **Cascading rollback** may occur under 2PL. In Figure 18.8, the failure of T5 after T7's `read(A)` cascades to T6 and T7 (pp. 841–842).
- **Strict two-phase locking**: 2PL plus all **exclusive** locks held until commit. Uncommitted writes stay X-locked, so nobody can read them (p. 842).
- **Rigorous two-phase locking**: **all** locks held until commit. Transactions can be serialized in commit order (p. 842).
- **Lock conversion** (T8 reads a1…an and writes a1; T9 reads a1, a2 and displays a1 + a2). Under plain 2PL, T8 must X-lock a1 from the start, which serializes them. With conversion, T8 can S-lock a1 and **upgrade** later (Figure 18.9) (pp. 842–843).
- **upgrade** (S → X) is allowed only in the growing phase; **downgrade** (X → S) only in the shrinking phase. An upgrade waits if another transaction holds S on Q (p. 843).
- 2PL with conversion still generates only conflict-serializable schedules ordered by lock points; holding X locks to the end makes them cascadeless (p. 843).
- Some conflict-serializable schedules cannot be obtained with 2PL. Non-two-phase protocols need extra information about transactions or a structure/ordering on data items (p. 843).
- **Strict and rigorous 2PL (with lock conversions) are used extensively in commercial systems** (p. 843).
- **Automatic lock generation** (p. 844): `read(Q)` → `lock-S(Q)` then read; `write(Q)` → `upgrade(Q)` if Ti holds S on Q, otherwise `lock-X(Q)`, then write; all locks released after commit or abort.

**18.1.4 Implementation of Locking**

- The **lock manager** can be a process receiving lock-request messages and replying with lock-grant messages or with rollback requests (on deadlock). Unlocks need only an acknowledgment but may trigger grants to waiting transactions (p. 844).
- **Lock table**: a hash table indexed on data-item name; each entry leads to a linked list of request records in arrival order, each noting the transaction, the requested mode and whether it has been granted. Overflow chaining links items that hash to the same entry (Figure 18.10, items I4, I7, I23, I44, I912). T23 holds locks on I912 and I7 and waits for I4 (pp. 844–845).
- The table should also have an index on transaction identifiers to find all locks a transaction holds (p. 844).
- Processing (pp. 844–845):
  - **Request**: append a record to the item's list (create the list if absent). Grant if the item is unlocked; otherwise grant only if compatible with all held locks **and** all earlier requests have been granted. Otherwise wait.
  - **Unlock**: delete the record; test the following record and grant if possible, then the next, and so on.
  - **Abort**: delete the transaction's waiting requests; after undo (Section 19.3), release all its locks.
- The algorithm is starvation-free because a request is never granted while an earlier one waits (p. 846). Section 20.3.1 gives a shared-memory alternative.

**18.1.5 Graph-Based Protocols**

- Impose a partial order → on D = {d1, …, dh}: if di → dj, any transaction accessing both must access di first. D becomes a directed acyclic **database graph**; this section restricts it to rooted trees (p. 846).
- **Tree protocol** (only `lock-X` allowed; each item locked at most once by Ti) (p. 846):
  1. The first lock by Ti may be on any data item.
  2. Subsequently, Q can be locked by Ti only if the parent of Q is currently locked by Ti.
  3. Data items may be unlocked at any time.
  4. An item locked and unlocked by Ti cannot be relocked by Ti.
- All legal schedules are conflict serializable, and the protocol is **deadlock-free** (pp. 846–847). Example transactions T10–T13 on the tree of Figure 18.11 and schedule of Figure 18.12; T10 holds locks on two disjoint subtrees (p. 847).
- It does not ensure recoverability or cascadelessness. Fix 1: hold X locks to the end (less concurrency). Fix 2 (recoverability only): record a **commit dependency** of Ti on the last writer of any uncommitted item Ti reads; Ti cannot commit before them and aborts if any of them aborts (p. 847).
- Advantages over 2PL: deadlock-free, so no rollbacks; earlier unlocking, so shorter waits. Disadvantages: may lock items not accessed (accessing A and J also locks B, D and H); without prior knowledge, transactions must lock the root. Schedules exist under 2PL that are impossible under the tree protocol, and vice versa (p. 848).

### 18.2 Deadlock Handling

- **Deadlock**: a set of waiting transactions {T0, …, Tn} where T0 waits for an item T1 holds, …, Tn−1 waits for Tn, and Tn waits for T0 (p. 849).
- The remedy is rollback, possibly **partial** (back to the point where it obtained a lock whose release resolves the deadlock) (p. 849).
- Two approaches: **deadlock prevention**, or **deadlock detection and recovery**. Prevention is used if deadlock probability is relatively high; otherwise detection and recovery is more efficient. Detection costs include maintaining information, running the algorithm, and losses from recovery (p. 849).

**18.2.1 Deadlock Prevention**

- Approach 1: order lock requests or acquire all locks together. Approach 2: roll back instead of waiting whenever a wait could cause deadlock (p. 849).
- **Lock everything before starting**, all or none. Drawbacks: hard to predict needed items; low data-item utilization (p. 849).
- **Ordering of items**: lock only in a sequence consistent with an ordering (the tree protocol is one, with a partial order). Variant: a **total order** with 2PL; once an item is locked, no item preceding it may be requested. Easy if the item set is known at start; no change to the 2PL machinery (pp. 849–850).
- **Preemption with timestamps**: each transaction gets a unique timestamp (counter or clock) at start, used only to decide wait vs roll back. Locking still does concurrency control. **A rolled-back transaction keeps its old timestamp** (p. 850).
  1. **Wait–die** (nonpreemptive): Ti requests an item held by Tj. Ti may wait only if TS(Ti) < TS(Tj) (Ti older); otherwise Ti is rolled back (dies).
  2. **Wound–wait** (preemptive): Ti may wait only if TS(Ti) > TS(Tj) (Ti younger); otherwise Tj is rolled back (wounded by Ti).
- Example with T14, T15, T16 = timestamps 5, 10, 15 (p. 850): wait–die: T14 requests from T15 → waits; T16 requests from T15 → rolled back. Wound–wait: T14 requests from T15 → T15 rolled back; T16 requests from T15 → waits.
- Main problem of both: unnecessary rollbacks (p. 850).
- **Lock timeouts**: wait at most a specified time, then roll back and restart. Between prevention and detection. Easy; works if transactions are short and long waits are likely deadlocks. Too long a timeout delays; too short wastes work on false rollbacks. Starvation is possible, so applicability is limited (pp. 850–851).

**18.2.2 Deadlock Detection and Recovery**

- The system must keep allocation and request information, run an algorithm to detect deadlock, and recover (p. 851).

**18.2.2.1 Deadlock Detection**

- **Wait-for graph** G = (V, E): V = transactions; edge Ti → Tj means Ti waits for Tj to release an item. Inserted on request, removed when Tj no longer holds an item Ti needs (p. 851).
- **A deadlock exists iff the wait-for graph contains a cycle**; every transaction on the cycle is deadlocked (p. 851).
- Figure 18.13: T17 → T18, T17 → T19, T19 → T18, T18 → T20. No cycle. Adding T20 → T19 (Figure 18.14) gives the cycle T18 → T20 → T19 → T18, so T18, T19, T20 are deadlocked (pp. 851–852).
- When to run detection depends on (1) how often deadlocks occur and (2) how many transactions they affect. In the worst case, run it on every request that cannot be granted immediately (p. 852).

**18.2.2.2 Recovery from Deadlock**

1. **Selection of a victim**: minimum cost, based on how long it has computed and has left, how many items it has used, how many more it needs, and how many transactions the rollback involves (p. 853).
2. **Rollback**: **total rollback** (abort and restart) or **partial rollback** as far as needed. Partial rollback requires recording lock requests/grants and updates, rolling back to the point where the first lock to be released was obtained (p. 853).
3. **Starvation**: the same victim may be picked forever. Ensure a transaction is picked only a small finite number of times; commonly include the number of rollbacks in the cost (p. 853).

### 18.3 Multiple Granularity

- Locking every tuple of a relation is slow and may overflow the lock table; locking the whole relation for a few tuples loses concurrency. A **hierarchy of granularities** (small nested in large), drawn as a tree, solves this (pp. 853–854).
- This tree differs from the tree protocol: a nonleaf node *represents the data of its descendants*, whereas in the tree protocol each node is an independent item (p. 854).
- Figure 18.15: **database** → **areas** (A1, A2) → **files** (Fa, Fb, Fc) → **records**. Each child belongs to exactly one parent (p. 854).
- Locking a node in S or X **implicitly** locks all descendants in the same mode (an X lock on Fc covers all its records) (pp. 854–855).
- To lock record rb6, Tj walks from the root to rb6 and is delayed if any node on the path is locked in an incompatible mode. (The text here says Ti has locked Fb, after earlier saying Fc; the point is the same) (p. 855).
- Locking the root for Tk would require searching the whole tree for descendant locks, which defeats the purpose. Hence **intention lock modes**: placed on all ancestors before a node is locked explicitly (p. 855).
  - **IS**: explicit locking at a lower level, with only shared locks.
  - **IX**: explicit locking at a lower level, with exclusive or shared locks.
  - **SIX**: the subtree is locked explicitly in shared mode, and explicit exclusive locking is done at a lower level.
- Compatibility matrix in Figure 18.16 and six protocol rules (p. 856), see Highlights. Locks are acquired top-down and released bottom-up; deadlock is possible (p. 856).
- Examples T21–T24 (p. 856), see Highlights. T21, T23 and T24 can run concurrently; T22 can run with T21 but not with T23 or T24.
- Useful for a mix of short transactions (few items) and long report transactions over whole files (p. 856).
- A relation scan locks at relation level; an index scan fetching few records takes an intention lock on the relation and tuple locks. If the lock table becomes overfull, the lock manager may do **lock escalation**: replace many lower-level locks by a single higher-level lock (p. 857).

### 18.4 Insert Operations, Delete Operations, and Predicate Reads

- New operations: **delete(Q)** and **insert(Q)** (with an initial value). Reading Q after deletion or before insertion, or deleting a nonexistent item, is a logical error (p. 857).

**18.4.1 Deletion**

- For Ii = delete(Q) and Ij of Tj consecutive in S (pp. 857–858):
  - Ij = read(Q): conflict. Delete first → logical error in Tj.
  - Ij = write(Q): conflict. Delete first → logical error in Tj.
  - Ij = delete(Q): conflict. Whichever comes second has the logical error.
  - Ij = insert(Q): conflict. If Q did not exist, delete first → error for Ti; if Q existed, insert first → error.
- **2PL**: an exclusive lock is required before deleting (p. 858).
- **Timestamp ordering**: like a write. If TS(Ti) < R-timestamp(Q) or TS(Ti) < W-timestamp(Q), reject and roll back Ti; otherwise execute (p. 858).

**18.4.2 Insertion**

- insert(Q) conflicts with delete, read and write on Q, and is treated like a write (p. 858):
  - **2PL**: Ti gets an exclusive lock on the newly created Q.
  - **Timestamp ordering**: R-timestamp(Q) and W-timestamp(Q) are set to TS(Ti).

**18.4.3 Predicate Reads and The Phantom Phenomenon**

- T30: `select count(*) from instructor where dept_name = 'Physics';` T31: `insert into instructor values (11111, 'Feynman', 'Physics', 94000);` (pp. 858–859).
- If T30 counts the new tuple, T31 precedes T30; if not, T30 precedes T31. In the second case they share no tuple yet still conflict, on a **phantom** tuple. Tuple-level concurrency control misses this: the **phantom phenomenon** (p. 859).
- Updates also cause phantoms: changing a tuple's dept_name to Physics conflicts with an index lookup that read only Physics tuples. In general, phantoms come from **predicate reads** conflicting with inserts or updates that make tuples satisfy the predicate (p. 859).
- Locking the accessed tuples is not enough; the **information used to find the tuples** must be locked. One way: a data item for the relation, S-locked by readers like T30 and X-locked by updaters like T31; index users lock the index itself (pp. 859–860).
- This is not multiple-granularity locking of the whole relation: tuple locks are still needed, and a tuple can be locked directly while another transaction holds X on the relation's data item. Drawback: low concurrency, since two inserts of different tuples cannot run concurrently (p. 860).
- **Index-locking protocol** (B+-tree indices; pp. 860–861):
  - Every relation must have at least one index.
  - Tuples are accessed only after finding them through an index; a relation scan counts as a scan of all leaves of one index.
  - A lookup (range or point) takes **shared locks on all index leaf nodes it accesses**.
  - An insert, delete or update of ti must update all indices on r and take **exclusive locks on all affected leaf nodes**: those containing (after insertion) or that contained (before deletion) the key; for updates, the leaves with the old key value and those with the new value.
  - Tuple locks are obtained as usual.
  - The rules of 2PL must be observed.
- It does not handle internal index nodes (Section 18.10.2). Locking a whole leaf causes false conflicts; **key-value locking** reduces them (p. 861).
- **Predicate locking**: shared locks on query predicates such as "salary > 90000"; inserts and deletes are checked against them, and updates check both old and new tuple values. Not used in practice: costlier than index locking with little extra benefit. Footnote 1: the shared-only version shown here is also called **precision locking** (p. 861).

### 18.5 Timestamp-Based Protocols

- Locking fixes the order of each conflicting pair at run time by the first incompatible lock. Timestamp ordering selects the order **in advance** (p. 861).

**18.5.1 Timestamps**

- Each Ti gets a unique fixed **TS(Ti)** before it starts; a later Tj gets TS(Ti) < TS(Tj). Implemented with the **system clock** or a **logical counter** (pp. 861–862).
- If TS(Ti) < TS(Tj), the schedule must be equivalent to a serial schedule with Ti before Tj (p. 862).
- Per item Q: **W-timestamp(Q)** = largest timestamp of any transaction that executed write(Q) successfully; **R-timestamp(Q)** = largest timestamp of any that executed read(Q) successfully (p. 862).

**18.5.2 The Timestamp-Ordering Protocol**

- Read and write rules on p. 862 (see Highlights). A rolled-back transaction gets a **new** timestamp and restarts (p. 863).
- T25 reads B, A and displays A + B; T26 transfers $50 from B to A and displays. Timestamps are assigned just before the first instruction. Schedule 3 (Figure 18.17) is possible with TS(T25) < TS(T26); it can also be produced by 2PL (pp. 863–864).
- Properties (p. 863): conflict serializable (conflicting operations in timestamp order); **deadlock-free** (no transaction waits); **starvation** of long transactions possible, so conflicting transactions may need temporary blocking; schedules may be **not recoverable**.
- Making it recoverable (pp. 863–864):
  - Perform all writes together at the end, atomically, so no one accesses written items meanwhile (recoverable and cascadeless).
  - Postpone reads of uncommitted items until the writer commits (recoverable and cascadeless).
  - Track uncommitted writes and let Ti commit only after the writers it read from commit, using commit dependencies (recoverable only).
- Applied only to tuples, it is vulnerable to phantoms. Extend it to treat each index node as a data item with read and write timestamps; this avoids phantoms even with predicate reads (p. 864).

**18.5.3 Thomas' Write Rule**

- Schedule 4 (Figure 18.18): T27 read(Q), T28 write(Q), T27 write(Q), with TS(T27) < TS(T28). Basic TO rolls back T27 because TS(T27) < W-timestamp(Q) = TS(T28) (pp. 864–865).
- The rollback is unnecessary: earlier transactions reading Q would be rolled back anyway, and later ones must read T28's value. So the obsolete write can be **ignored** (p. 865).
- **Thomas' write rule** changes only the second write test: if TS(Ti) < W-timestamp(Q) (and TS(Ti) ≥ R-timestamp(Q)), ignore the write instead of rolling back (p. 865).
- It allows schedules that are not conflict serializable but are **view serializable**, by deleting obsolete writes. Schedule 4 is impossible under 2PL, the tree protocol and basic TO; under Thomas' rule it is view equivalent to <T27, T28> (pp. 865–866).

### 18.6 Validation-Based Protocols

- With mostly read-only transactions, conflicts are rare and concurrency control overhead may be wasted; a monitoring scheme is needed to find out which transactions conflict (p. 866).
- Phases, in order (two for read-only, three for update transactions) (p. 866):
  1. **Read phase**: execute Ti; read into local variables; all writes go to temporary local variables.
  2. **Validation phase**: apply the validation test; abort if it fails.
  3. **Write phase**: copy local results to the database. Read-only transactions skip it.
- Phases of different transactions can interleave. Timestamps: **StartTS(Ti)**, **ValidationTS(Ti)**, **FinishTS(Ti)** (p. 866).
- Serialization order uses **TS(Ti) = ValidationTS(Ti)** (p. 868). The test (two conditions) is in Highlights.
- Schedule 6 (Figure 18.19) with TS(T25) < TS(T26): T26's writes happen after its validation, so T25 reads the old B and A; serializable (pp. 868–869).
- Guards against cascading rollbacks (actual writes happen only after commit). Starvation of long transactions is possible; block conflicting transactions temporarily to avoid it (p. 868).
- T is validated only against transactions that finished after T started and are serialized before T (p. 868).
- Called **optimistic concurrency control**; locking and timestamp ordering are **pessimistic** (p. 869).
- Using StartTS instead of ValidationTS keeps serializability, but Ti may have to wait in validation for an earlier Tj whose read and write sets are not yet complete (p. 869).

**Note 18.1 View Serializability** (pp. 867–868)

- S and S′ (same transactions) are **view equivalent** if, for every Q: (1) a transaction that reads the initial value of Q in S does so in S′; (2) a read(Q) that reads a value written by Tj in S reads the same write in S′; (3) the transaction that performs the final write(Q) in S does so in S′.
- **View serializable**: view equivalent to a serial schedule. Every conflict-serializable schedule is view serializable, but not vice versa.
- Schedule 5 (schedule 4 plus T29 write(Q)) is view equivalent to <T27, T28, T29> but not conflict serializable. T28 and T29 do **blind writes** (write without reading). Blind writes appear in every view-serializable schedule that is not conflict serializable.

### 18.7 Multiversion Schemes

- Earlier schemes delay or abort operations. Keeping old copies avoids that: each write(Q) creates a **new version**; a read is served by a version chosen to preserve serializability, and it must be found quickly (p. 869).

**18.7.1 Multiversion Timestamp Ordering**

- Each version Qk has **Content**, **W-timestamp(Qk)** (timestamp of the creator) and **R-timestamp(Qk)** (largest timestamp of any successful reader). A write by Ti creates a version with both timestamps set to TS(Ti); R-timestamp is raised on reads (p. 870).
- Rules (p. 870), see Highlights. Rule 1: read the latest version before you in time. Rule 2: abort a write that is "too late", i.e., one that some other transaction would have read (p. 870).
- **Valid interval** of version Qi with W-timestamp t: [t, ∞] if latest; otherwise [t, s) where s is the next version's timestamp. A read with timestamp ti returns the version whose interval contains ti (p. 870).
- Garbage collection: if two versions both have W-timestamps less than the timestamp of the oldest transaction in the system, the older one can be deleted (pp. 870–871).
- **Reads never fail and never wait.** Drawbacks: reads update R-timestamp (two potential disk accesses), and conflicts are resolved by rollback. Not recoverable or cascadeless as is; extend like basic TO (p. 871).

**18.7.2 Multiversion Two-Phase Locking**

- Separates **read-only** and **update** transactions (p. 871).
- Update transactions use **rigorous 2PL** and are serialized by commit order. Each version has one timestamp, taken from a **ts-counter** incremented during commit processing (p. 871).
- Read-only transactions read ts-counter at start and follow multiversion TO for reads: return the version with the largest timestamp ≤ TS(Ti) (p. 871).
- Update transactions: S lock then read the **latest** version; X lock then create a new version with timestamp **∞**. At commit (one at a time): set the timestamp of every created version to ts-counter + 1, then increment ts-counter, then commit (p. 871).
- Read-only transactions starting after Ti commits see its updates; earlier ones see the old values. **Read-only transactions never wait for locks**; schedules are recoverable and cascadeless (pp. 871–872).
- Garbage collection: two versions both with timestamp ≤ the timestamp of the oldest read-only transaction → delete the older (p. 872).

**Note 18.2 Multiversioning and Database Implementation** (p. 872)

- Primary-key enforcement must allow several records with the same key if they are versions of the same record.
- Deletion = a new version with a deleted marker; readers skip it.
- Foreign keys: a delete/update by a transaction with timestamp tsi violates the constraint only if a referencing version tr exists whose valid interval contains tsi.
- Indices may point to the latest version, which chains to earlier ones; an update of the indexed attribute needs separate entries for old and new values, removed when old versions are deleted.

### 18.8 Snapshot Isolation

- Used in Oracle, PostgreSQL and SQL Server; introduced in Section 17.9.3 (pp. 872–873).
- A transaction gets a **snapshot** of the database as of its start, containing only committed values. Read-only transactions never wait and are never aborted (p. 873).
- Updates are kept in a private workspace and **validated** before commit, then written. Commit and writing all updates must be atomic, so every snapshot contains all or none of T's updates (p. 873).

**18.8.1 Multiversioning in Snapshot Isolation**

- Timestamps: **StartTS(Ti)** and **CommitTS(Ti)** (when Ti requested validation), usually from a counter incremented when a transaction enters validation (p. 873).
- Each version has one (write) timestamp = **CommitTS** of its creator. A read returns the latest version with timestamp **≤ StartTS(Ti)**, so Ti sees exactly the transactions that committed before it started (p. 873).
- Footnote 2: implementations often create versions earlier with timestamp ∞ and fix it at validation. Footnote 3: many also store an **invalidation timestamp** (when the next version was created); the current version has ∞ (p. 873).

**18.8.2 Validation Steps for Update Transactions**

- Two concurrent writers of the same item would cause a **lost update**. Two variants prevent it: **first committer wins** and **first updater wins** (p. 874).
- Tj is **concurrent** with Ti if StartTS(Tj) ≤ StartTS(Ti) ≤ CommitTS(Tj), or StartTS(Ti) ≤ StartTS(Tj) ≤ CommitTS(Ti) (p. 874).
- First committer wins and first updater wins rules: see Highlights (pp. 874–875).
- Alternative for first updater wins: abort Ti as soon as it finds the write lock held by Tj (p. 875).

**18.8.3 Serializability Issues and Solutions**

- Long read-only analysis transactions do not block short update transactions, unlike 2PL (p. 875).
- Primary- and foreign-key constraints cannot be checked on a snapshot; they are checked on the **current state** during validation at commit (p. 875).
- **Snapshot isolation does not ensure serializability** (p. 875). Examples (pp. 876–877):
  - Figure 18.20: Ti sets A = B, Tj sets B = A. They write different items, so both commit under either policy, and A and B are swapped. Any serial order gives A = B. The precedence graph has a cycle Ti → Tj → Ti (each read an item before the other wrote it). This is **write skew**: each reads an item the other writes, with disjoint write sets.
  - Bank: checking $100, savings $200, constraint "sum not negative". T36 withdraws $200 from checking, T37 $200 from savings; each sees a sum of $100 after its own withdrawal on its snapshot, and they update different items, so both commit. The final sum is negative (300 − 400 = −$100; the extraction prints "$100", most likely a lost minus sign), violating the constraint, which no serial execution allows.
  - Bill numbers: two transactions each take max + 1 and create bills with the same number. This is a phantom conflict not detected by SI. Footnote 5: the SQL standard's "phantom" means nonrepeatable predicate reads, so the claim that SI avoids phantoms is not valid under this book's definition.
- Why problems are rare (pp. 877–878): (1) constraints are checked at commit on the current state (a primary key on bill number would catch it; primary keys made TPC-C free of nonserializability under SI); (2) transactions vulnerable on some items often conflict on others. Footnote 6: duplicate bill numbers did occur at I.I.T. Bombay.
- Some applications tolerate anomalies (an enrollment limit exceeded by one student); financial ones often do not (p. 878).
- Solutions (pp. 878–879):
  - **Serializable snapshot isolation (SSI)**, PostgreSQL since 9.1. SI does not track **read-write conflicts** (T1 writes a version, T2 then reads an earlier version: edge T2 → T1). Every nonserializable SI schedule has a transaction with **both an incoming and an outgoing read-write edge**; SSI detects this and rolls back one transaction. Cheaper than cycle detection, with some unnecessary rollbacks. PostgreSQL's phantom protection uses index locks that are not two-phase, are kept after commit for a while, and cause no deadlocks.
  - **Mixed isolation levels**: SQL Server can run long read-only transactions under SI and updaters under serializable.
  - **`for update`**: data read are treated as updated. In Figure 18.20, only one of the two transactions could then commit.
- Oracle (until at least 12c) and PostgreSQL before 9.1 implement **serializable** as snapshot isolation (p. 879).
- Formal methods can decide which conflicts to add, but only for a known, predetermined set of transactions (p. 879).

### 18.9 Weak Levels of Consistency in Practice

- Relates older terminology to the SQL levels (serializable, repeatable read, read committed, read uncommitted) and treats user interaction (p. 880).

**18.9.1 Degree-Two Consistency**

- Goal: avoid cascading aborts without necessarily ensuring serializability. Uses S and X; locks may be acquired any time and **S locks released any time**, but **X locks are held until commit or abort** (p. 880).
- Not serializable: in Figure 18.21, T32 reads Q before and after T33 writes it. Reads are not repeatable but no uncommitted value is read, so it is **one implementation of read committed** (p. 880).
- An index scan under degree-two consistency on r(A, B, C) with an index on B may **miss** a tuple whose B changes from v1 to v2 (visits v1's node after the delete and v2's node before the insert), or see **two versions** of it. 2PL would prevent this (pp. 880–881).

**18.9.2 Cursor Stability**

- For cursor iteration: the current tuple is S-locked and released once processed; modified tuples are X-locked until commit. This gives degree-two consistency, not serializability (p. 881).
- Used on heavily accessed relations; applications must be written to stay consistent anyway, so it is limited to simple constraints. **Snapshot isolation is a better alternative** to both when available (p. 881).

**18.9.3 Concurrency Control Across User Interactions**

- Airline seat selection as one transaction: 2PL would S-lock all seats while the user thinks (or abandons). Timestamps or validation abort A whenever B changes any seat. **Snapshot isolation** aborts A only if B chose the same seat, but must keep update information for long-lived concurrent transactions (pp. 881–882).
- Splitting into two transactions risks a lost update unless the second checks the seat is still free (p. 882).
- **Version-number scheme**: add a version attribute (initially 0). On first read of a tuple to be updated, remember its version (stand-alone read, locks released at once). At commit, atomically: for each updated tuple, if the version matches, write and increment by 1; otherwise abort. Commit if all checks succeed. A timestamp can replace the version number (p. 882).
- It implements **first committer wins** but reads need not form a snapshot and are not validated: **optimistic concurrency control without read validation**. It does not ensure serializability. Validating read versions too gives the optimistic scheme of Section 18.6 (p. 883).
- Easy to build on top of a database; used by **Hibernate** and other ORMs (called "optimistic concurrency control"; user-spanning transactions are **conversations** in Hibernate). Developers must restrict it to applications where nonserializability is harmless (p. 883).

### 18.10 Advanced Topics in Concurrency Control

- Special techniques for indices; simpler index control and latch-free structures in main memory; concurrency on operations such as increment; guarantees on completion time (p. 883).

**18.10.1 Online Index Creation**

- Locking the relation during a build that may take hours or days is unacceptable. **Online index creation** (p. 884):
  1. Build the index from a **snapshot**, logging all later updates.
  2. Apply the logged updates to the index while further updates continue.
  3. Take a **shared lock** on the relation, apply the remaining updates, update the metadata to show the index, release locks.
- The same applies to immediately maintained materialized views (p. 884).
- Schema changes: adding/deleting attributes uses a per-tuple version number, applied in the background or on access; adding constraints (e.g., unique ID) checks a snapshot, then the log, then a final catch-up under a shared lock (pp. 884–885).

**18.10.2 Concurrency in Index Structures**

- Treating indices like other data would create heavy contention. Index locks may be released early, non-two-phase; it is fine for the index structure to change between two lookups if the right tuples are returned (p. 885).
- **Operation serializability** for index operations: a concurrent execution is serializable if some serial order of the operations is consistent with what each operation saw and with the final index state (p. 885).
- **Crabbing protocol** (pp. 885–886):
  - Search: S-lock the root; going down, S-lock the child, then release the parent; repeat to the leaf.
  - Insert/delete: search as above (only S locks) to the leaf; X-lock the leaf and modify it; if a split, coalesce or redistribution is needed, X-lock the parent, do the work, release the node and siblings. If the parent also needs it, keep the parent's lock and propagate; otherwise release it.
- Named after crabs moving sideways. Deadlocks between descending searches and ascending splits are handled by restarting the search from the root (p. 886).
- **Latches**: locks held for a short duration, not two-phase, used for mutual exclusion on internal data structures (p. 886).
- **B-link trees**: every node (including internal ones) has a pointer to its **right sibling**, so a lookup during a split can also search the right sibling. Locks on only one internal node at a time; released before locking a child or a parent. Anomalies (e.g., the parent changed) are detected and handled. Deadlock-free, more concurrent than crabbing (pp. 886–887).
- **Key-value locking** locks individual key values instead of whole leaves. Naive use allows phantoms, so **next-key locking** is used: a lookup locks the keys in the range **and the next key** after the range; an insert locks the inserted value **and the next key**; a delete also locks the next key (p. 887).

**18.10.3 Concurrency Control in Main-Memory Databases**

- With no disk I/O bottleneck, concurrency-control cost matters. Index operations are fast, so a **single latch on the whole index** can pay off (p. 887).
- **Latch-free data structures** use atomic instructions. The plain list `insert()` (Figure 18.22) loses a node if two processes read the same `head` (p. 888).
- **CAS(var, oldval, newval)**: atomically, if var = oldval, set var = newval and return success; else return failure (p. 888).
- `insert_latchfree` and `delete_latchfree` (Figure 18.23) retry in a loop until CAS succeeds. Deletion at the head suffers the **ABA problem**; fix with a (pointer, counter) pair and a 128-bit double compare-and-swap (pp. 888–889).
- Use library implementations (Boost for C++, Java's ConcurrentLinkedQueue) rather than your own; on many-core CPUs latch-free versions significantly outperform latching ones (p. 890).

**18.10.4 Long-Duration Transactions**

- Interactive transactions have: **long duration**, **exposure of uncommitted data**, **subtasks** (abort a subtask alone), **recoverability** (do not lose human work on a crash), and **performance** measured as fast, predictable response time rather than throughput (pp. 890–891).
- Snapshot isolation and optimistic control without read validation are partial solutions; the latter was designed for this case. Longer transactions make conflicts more likely, motivating other correctness notions (p. 891).

**18.10.5 Concurrency Control with Operations**

- Figure 18.24 is not conflict serializable but preserves A + B. Correctness depends on (1) the consistency constraints and (2) the properties of the operations (p. 891).
- Example: `sales(date, custID, itemID, amount)` with materialized view `daily_sales_total(date, total_amount)`; 2PL on the view row would serialize all sales (p. 892).
- **increment(v, n)** adds n to v without exposing v; run serially per variable with a short exclusive latch (or CAS), not two-phase. Increments commute, so they do not conflict; rollback uses the **compensating operation** increment(v, −n). Reading v conflicts with increments (p. 892).
- **Increment lock** (I) is compatible with itself but not with S or X (Figure 18.25, pp. 892–893).
- B+-tree insert with early lock release: the compensating action is a delete, giving a correct but possibly differently structured tree (p. 893).
- **increment_conditional(v, n)** succeeds only if the result is ≥ 0 (e.g., booking 3 tickets: increment_conditional(avail_tickets, −3)). Executed under a short exclusive lock, compensated by +n if payment fails. Two such operations are **not** compatible (with one ticket left the order decides who succeeds); systems accept this loss of serializability for concurrency (pp. 893–894).

**18.10.6 Real-Time Transaction Systems**

- Deadlines (plant management, traffic control, scheduling): **hard** (serious problems if missed), **firm** (zero value after the deadline), **soft** (diminishing value). Such systems are **real-time systems** (p. 894).
- Waiting may miss a deadline; preempting the lock holder may make it miss its own. Main-memory databases are often used; extended locking gives priority to early deadlines, and **optimistic protocols** were found to miss fewer deadlines (p. 894).

### 18.11 Summary

- Concurrency-control schemes either delay an operation or abort its transaction: locking, timestamp ordering, validation and multiversion schemes (pp. 894–895).
- 2PL ensures serializability but not deadlock freedom. **In the absence of information on how items are accessed, 2PL is both necessary and sufficient for serializability.** Strict 2PL releases X locks only at the end (recoverable, cascadeless); rigorous 2PL releases all locks only at the end (p. 895).
- Deadlock: prevent by ordering or by timestamp-based preemption (wound–wait is the preemptive scheme), or detect with a wait-for graph (deadlock iff cycle) and roll back (p. 895).
- Multiple granularity: root-to-leaf locking, leaf-to-root release, intention modes for concurrency (p. 895).
- Timestamp ordering fixes the order in advance; validation suits read-mostly workloads; multiversion reads always succeed (MVTO writes may roll back; MV2PL writes may wait or deadlock) (p. 896).
- Snapshot isolation is multiversion and validation-based, needs no read-only declaration, and is not serializable; SSI is (p. 896).
- Delete needs an X lock; insert gets an X lock; phantoms need locks on the data used to find tuples, e.g., index locking (p. 896).
- Degree-two consistency and cursor stability are weak levels; version-number validation handles user interactions; B+-tree techniques allow nonserializable index access while keeping the structure correct; latch-free structures serve main-memory databases (p. 897).

## Key terms

| Term | Meaning |
|---|---|
| Concurrency-control scheme | Mechanism controlling the interaction among concurrent transactions to preserve isolation (p. 835) |
| Shared (S) lock | Holder can read but not write the item (p. 835) |
| Exclusive (X) lock | Holder can read and write the item (p. 835) |
| Compatible / comp(A, B) | Mode A can be granted immediately despite another transaction's mode B lock; comp(A, B) is true iff so (p. 836) |
| Deadlock | Set of transactions each waiting for an item held by another in the set (pp. 838, 849) |
| Locking protocol | Rules for when a transaction may lock and unlock each item (p. 839) |
| Legal schedule | Possible schedule for transactions following a given protocol (p. 840) |
| Starvation | A transaction never makes progress, e.g., an X request repeatedly overtaken by S requests, or a repeatedly chosen victim (pp. 841, 853) |
| Two-phase locking (2PL) | Growing phase (only acquire) then shrinking phase (only release) (p. 841) |
| Lock point | Point where a transaction obtains its final lock; ordering by lock points is a serializability order (p. 841) |
| Strict 2PL | 2PL with all exclusive locks held until commit (p. 842) |
| Rigorous 2PL | 2PL with all locks held until commit; serializable in commit order (p. 842) |
| Upgrade / downgrade | S → X (growing phase only) / X → S (shrinking phase only) (p. 843) |
| Lock manager / lock table | Process granting locks; hash table on item name with linked lists of requests in arrival order (p. 844) |
| Database graph | DAG from a partial order on data items (p. 846) |
| Tree protocol | X-only, lock parent before child, unlock any time, no relocking; serializable and deadlock-free (p. 846) |
| Commit dependency | Ti read an uncommitted write of Tj, so Ti may commit only after Tj commits (p. 847) |
| Wait–die | Nonpreemptive: requester waits only if older, else dies (p. 850) |
| Wound–wait | Preemptive: requester waits only if younger, else the holder is rolled back (p. 850) |
| Lock timeout | Waiting at most a fixed time, then rolling back (p. 850) |
| Wait-for graph | Edge Ti → Tj when Ti waits for Tj; deadlock iff cycle (p. 851) |
| Total / partial rollback | Abort and restart / roll back only as far as needed to break the deadlock (p. 853) |
| Multiple granularity | Hierarchy of nested data granularities, lockable at any level (p. 854) |
| Intention modes IS, IX, SIX | Explicit S locks below / explicit X or S locks below / subtree S-locked plus X locks below (p. 855) |
| Lock escalation | Replacing many lower-level locks by one higher-level lock (p. 857) |
| Phantom phenomenon | Conflict between a predicate read and an insert/update on a tuple neither transaction shared (p. 859) |
| Index-locking protocol | Shared locks on accessed index leaves, exclusive locks on affected leaves, plus 2PL (p. 860) |
| Predicate locking (precision locking) | Shared locks on query predicates checked by inserts, deletes and updates (p. 861) |
| TS(Ti) | Unique fixed timestamp assigned before Ti starts (p. 861) |
| W-timestamp(Q) / R-timestamp(Q) | Largest timestamp of a transaction that successfully wrote / read Q (p. 862) |
| Timestamp-ordering protocol | Executes conflicting reads and writes in timestamp order, rolling back violators (p. 862) |
| Thomas' write rule | Ignore an obsolete write instead of rolling back (p. 865) |
| View equivalence / view serializable | Same initial reads, same reads-from, same final writes / view equivalent to a serial schedule (p. 867) |
| Blind write | Write without a preceding read of the item (p. 868) |
| Validation (optimistic) protocol | Read, validation, write phases; StartTS, ValidationTS, FinishTS (pp. 866, 869) |
| Multiversion timestamp ordering | Versions with content, W- and R-timestamp; reads never fail (p. 870) |
| Valid interval | [t, s) of a version, or [t, ∞] for the latest (p. 870) |
| Multiversion 2PL | Rigorous 2PL for updaters, versions stamped from ts-counter, read-only transactions read by timestamp (p. 871) |
| Snapshot isolation | Read from a snapshot of committed data as of StartTS; validate writes at CommitTS (p. 873) |
| First committer wins / first updater wins | Abort if a concurrent transaction already wrote the item / write locks decide the winner (pp. 874–875) |
| Write skew | Two transactions each read what the other writes, with disjoint write sets (p. 876) |
| Serializable snapshot isolation (SSI) | SI plus detection of a transaction with incoming and outgoing read-write edges (p. 878) |
| Degree-two consistency | S locks released any time, X locks held to commit; an implementation of read committed (p. 880) |
| Cursor stability | Current cursor tuple S-locked, modified tuples X-locked to commit (p. 881) |
| Optimistic CC without read validation | Version-number check of updated tuples at commit (p. 883) |
| Online index creation | Build from a snapshot, replay the log, catch up under a shared lock (p. 884) |
| Operation serializability | Serial order of index operations consistent with their results and the final index (p. 885) |
| Crabbing protocol | Lock child, then release parent while descending; X-lock parents only on splits/merges (p. 885) |
| Latch | Short-duration lock not held two-phase (p. 886) |
| B-link tree | B+-tree where every node has a right-sibling pointer (p. 886) |
| Key-value / next-key locking | Locks on key values; plus the next key to prevent phantoms (p. 887) |
| CAS / ABA problem | Atomic compare-and-swap / a CAS succeeding wrongly because the value returned to its old value (pp. 888–889) |
| Compensating operation | Operation undoing another, e.g., increment(v, −n) (p. 892) |
| Increment lock | Compatible with itself, not with S or X (p. 892) |
| Hard / firm / soft deadline | Serious failure / zero value / diminishing value after the deadline (p. 894) |

## Highlights — must know

### Lock-compatibility matrix comp (Figure 18.1, p. 836)

| | S | X |
|---|---|---|
| **S** | true | false |
| **X** | false | false |

### Lock granting without starvation (p. 841)

Grant Ti's request for mode M on Q provided that:

- no other transaction holds a lock on Q in a mode that conflicts with M, and
- no other transaction is waiting for a lock on Q and made its request before Ti.

### 2PL and its variants (pp. 841–843)

| Variant | Rule | Serializable | Deadlock-free | Cascadeless |
|---|---|---|---|---|
| Basic 2PL | Growing phase, then shrinking phase | Yes (conflict), order = lock points | No | No (Figure 18.8) |
| Strict 2PL | 2PL + all X locks held until commit | Yes | No | Yes |
| Rigorous 2PL | 2PL + all locks held until commit | Yes, in commit order | No | Yes |
| 2PL with conversion | upgrade only when growing, downgrade only when shrinking | Yes, by lock points | No | Yes if X locks held to end |

- Strict and rigorous 2PL with lock conversions are what commercial systems use (p. 843).
- Without information about access patterns, 2PL is necessary and sufficient for serializability (p. 895).

### Tree protocol rules (p. 846)

Only `lock-X`; each item locked at most once per transaction.

1. The first lock by Ti may be on any data item.
2. Subsequently, Q can be locked by Ti only if the parent of Q is currently locked by Ti.
3. Data items may be unlocked at any time.
4. A data item locked and unlocked by Ti cannot subsequently be relocked by Ti.

Conflict serializable and deadlock-free, but not recoverable or cascadeless as stated (p. 847).

### Wait–die vs wound–wait (p. 850)

Ti requests an item held by Tj. A rolled-back transaction **keeps its old timestamp**.

| Scheme | Ti older (TS(Ti) < TS(Tj)) | Ti younger (TS(Ti) > TS(Tj)) |
|---|---|---|
| Wait–die (nonpreemptive) | Ti waits | Ti rolled back (dies) |
| Wound–wait (preemptive) | Tj rolled back (wounded) | Ti waits |

Worked example: T14, T15, T16 have timestamps 5, 10, 15.

| Request | Wait–die | Wound–wait |
|---|---|---|
| T14 requests item held by T15 | T14 waits | T15 rolled back, item goes to T14 |
| T16 requests item held by T15 | T16 rolled back | T16 waits |

### Deadlock detection and recovery (pp. 851–853)

- Deadlock exists **iff** the wait-for graph has a cycle.
- Victim cost factors: (a) time computed and time remaining, (b) items used, (c) items still needed, (d) number of transactions involved in the rollback.
- Partial rollback goes back to where the first of the locks to be released was obtained.
- Avoid starvation by counting rollbacks in the cost.

### Multiple-granularity compatibility matrix (Figure 18.16, p. 855)

| | IS | IX | S | SIX | X |
|---|---|---|---|---|---|
| **IS** | true | true | true | true | false |
| **IX** | true | true | false | false | false |
| **S** | true | false | true | false | false |
| **SIX** | true | false | false | false | false |
| **X** | false | false | false | false | false |

### Multiple-granularity locking protocol (p. 856)

Ti locking node Q must follow:

1. Observe the lock-compatibility function of Figure 18.16.
2. Lock the root of the tree first, in any mode.
3. Lock Q in **S or IS** only if Ti currently has the parent of Q locked in **IX or IS**.
4. Lock Q in **X, SIX or IX** only if Ti currently has the parent of Q locked in **IX or SIX**.
5. Lock a node only if Ti has not previously unlocked any node (Ti is two phase).
6. Unlock Q only if Ti currently has none of the children of Q locked.

Acquire top-down, release bottom-up; deadlock is possible.

Examples on Figure 18.15 (p. 856):

| Transaction | Action | Locks (in order) |
|---|---|---|
| T21 | Read record ra2 in Fa | IS(DB), IS(A1), IS(Fa), S(ra2) |
| T22 | Modify record ra9 in Fa | IX(DB), IX(A1), IX(Fa), X(ra9) |
| T23 | Read all records of Fa | IS(DB), IS(A1), S(Fa) |
| T24 | Read entire database | S(DB) |

T21, T23, T24 can run concurrently. T22 can run with T21, but not with T23 (S(Fa) vs IX(Fa)) or T24 (S(DB) vs IX(DB)).

### Index-locking protocol (pp. 860–861)

1. Every relation has at least one index.
2. Tuples are found only through an index (a relation scan = scan of all leaves of one index).
3. Lookups take **S locks on all index leaf nodes accessed**.
4. Insert/delete/update take **X locks on all affected leaf nodes** (containing the key after insert / before delete; old and new key for update), in all indices.
5. Tuple locks as usual.
6. Follow 2PL.

### Timestamp-ordering protocol (p. 862)

**Ti issues read(Q):**

- If TS(Ti) < W-timestamp(Q): Ti would read an already overwritten value → reject, roll back Ti.
- If TS(Ti) ≥ W-timestamp(Q): execute; R-timestamp(Q) := max(R-timestamp(Q), TS(Ti)).

**Ti issues write(Q):**

- If TS(Ti) < R-timestamp(Q): the value was needed earlier and assumed never produced → reject, roll back Ti.
- If TS(Ti) < W-timestamp(Q): Ti writes an obsolete value → reject, roll back Ti.
- Otherwise: execute; W-timestamp(Q) := TS(Ti).

A rolled-back transaction gets a **new** timestamp (p. 863). Conflict serializable, deadlock-free, starvation possible, not necessarily recoverable.

Delete follows the write tests; insert sets R-timestamp(Q) = W-timestamp(Q) = TS(Ti) (p. 858).

### Thomas' write rule (p. 865)

Ti issues write(Q):

1. If TS(Ti) < R-timestamp(Q): reject and roll back Ti.
2. If TS(Ti) < W-timestamp(Q): obsolete write → **ignore it**.
3. Otherwise: execute; W-timestamp(Q) := TS(Ti).

Only rule 2 differs. The result is view serializable but possibly not conflict serializable.

### Validation test (p. 868)

TS(Ti) = ValidationTS(Ti). For **all** Tk with TS(Tk) < TS(Ti), one of these must hold:

1. **FinishTS(Tk) < StartTS(Ti)**: Tk finished before Ti started.
2. **The write set of Tk does not intersect the read set of Ti**, and Tk finishes its write phase before Ti starts validation: **StartTS(Ti) < FinishTS(Tk) < ValidationTS(Ti)**.

Otherwise Ti is aborted.

### Multiversion timestamp ordering (p. 870)

Let Qk be the version of Q whose W-timestamp is the largest W-timestamp ≤ TS(Ti).

1. read(Q): return the content of Qk.
2. write(Q): if TS(Ti) < R-timestamp(Qk), roll back Ti. If TS(Ti) = W-timestamp(Qk), overwrite Qk. Otherwise (the text writes "if TS(Ti) > R-timestamp(Qk)"), create a new version of Q.

Reads never fail or wait; writes may cause rollback.

### Multiversion 2PL commit (p. 871)

```text
update transaction Ti, commit processing (one at a time):
    for every version created by Ti: timestamp := ts-counter + 1   (was ∞)
    ts-counter := ts-counter + 1
    commit
read-only transaction: TS := ts-counter at start;
    read version with largest timestamp <= TS
```

### Snapshot isolation (pp. 873–875)

- Read: latest version with timestamp ≤ StartTS(Ti). Version timestamp = CommitTS of creator.
- Concurrent: StartTS(Tj) ≤ StartTS(Ti) ≤ CommitTS(Tj), or StartTS(Ti) ≤ StartTS(Tj) ≤ CommitTS(Ti).

**First committer wins** (at validation, after CommitTS is assigned):

- For each item d Ti intends to write, check for a version of d with timestamp between StartTS(Ti) and CommitTS(Ti).
- If any is found, Ti aborts; otherwise Ti commits and writes its updates.

**First updater wins** (write locks only for updates; reads take no locks):

- If the write lock is free: acquire it; if the item was updated by any concurrent transaction, Ti aborts; otherwise Ti proceeds.
- If a concurrent Tj holds the lock: Ti waits until Tj commits or aborts. If Tj aborts, Ti gets the lock and does the same check. If Tj commits, Ti aborts.
- Locks are released at commit or abort.

Both prevent lost updates; neither prevents write skew.

### Snapshot isolation anomalies and fixes (pp. 876–879)

| Anomaly | Example | Why SI misses it |
|---|---|---|
| Write skew | Ti: A = B; Tj: B = A (Figure 18.20) | Disjoint write sets |
| Write skew on constraint | T36, T37 each withdraw $200 from checking ($100) and savings ($200) | Each checks the sum on its own snapshot |
| Phantom | Two bills with max + 1 as number | Insert vs predicate read is not a write-write conflict |

Fixes: SSI (PostgreSQL ≥ 9.1), per-transaction isolation levels (SQL Server), `select … for update`:

```sql
select *
from instructor
where ID = 22222
for update;
```

### Degree-two consistency and cursor stability (pp. 880–881)

| Scheme | S locks | X locks | Guarantees |
|---|---|---|---|
| Degree-two consistency | Acquire any time, release any time | Held until commit/abort | No dirty reads (read committed); not serializable |
| Cursor stability | Current cursor tuple only, released after processing | Modified tuples until commit | Degree-two consistency |

### Increment lock (Figure 18.25, p. 893)

| | S | X | I |
|---|---|---|---|
| **S** | true | false | false |
| **X** | false | false | false |
| **I** | false | false | true |

### Concurrency-control schemes compared

Assembled from the chapter's statements:

| Scheme | Order fixed by | Conflict handled by | Deadlock | Notes |
|---|---|---|---|---|
| 2PL | Lock points | Waiting | Possible | Strict/rigorous for cascadelessness (pp. 841–842) |
| Tree protocol | Data-item tree | Waiting | Free | May lock unneeded items (pp. 846–848) |
| Timestamp ordering | TS at start | Rollback, new TS | Free | Starvation possible (p. 863) |
| Validation | ValidationTS | Abort at validation | Free | Optimistic, cascadeless (pp. 868–869) |
| MVTO | TS at start | Rollback on late write | Free | Reads never fail (p. 871) |
| MV2PL | Commit order (ts-counter) | Waiting (updaters) | Possible for updates | Read-only never waits (pp. 871, 896) |
| Snapshot isolation | StartTS / CommitTS | Abort at validation or on lock | — | Not serializable (p. 875) |

## Illustrations

Schedule 1 (Figure 18.4, p. 838). T1 unlocks B early; T2 displays $250 instead of $300 (A = 100, B = 200).

```text
T1                  T2                  concurrency-control manager
lock-X(B)
                                        grant-X(B, T1)
read(B)
B := B - 50
write(B)
unlock(B)
                    lock-S(A)
                                        grant-S(A, T2)
                    read(A)
                    unlock(A)
                    lock-S(B)
                                        grant-S(B, T2)
                    read(B)
                    unlock(B)
                    display(A + B)      -- 100 + 150 = 250
lock-X(A)
                                        grant-X(A, T1)
read(A)
A := A + 50
write(A)
unlock(A)
```

Schedule 2 (Figure 18.7, p. 840). Deadlock between the two-phase T3 and T4.

```text
T3                  T4
lock-X(B)
read(B)
B := B - 50
write(B)
                    lock-S(A)
                    read(A)
                    lock-S(B)       -- waits for T3 (X on B)
lock-X(A)                           -- waits for T4 (S on A)
```

Partial schedule under 2PL with cascading rollback (Figure 18.8, p. 842). If T5 fails after T7's read(A), T6 and T7 must roll back.

```text
T5                  T6                  T7
lock-X(A)
read(A)
lock-S(B)
read(B)
write(A)
unlock(A)
                    lock-X(A)
                    read(A)
                    write(A)
                    unlock(A)
                                        lock-S(A)
                                        read(A)
```

Lock conversion (Figure 18.9, p. 843). T8 and T9 share a1 and a2 until T8 upgrades.

```text
T8                  T9
lock-S(a1)
                    lock-S(a1)
lock-S(a2)
                    lock-S(a2)
lock-S(a3)
lock-S(a4)
                    unlock(a1)
                    unlock(a2)
lock-S(an)
upgrade(a1)
```

Lock table (Figure 18.10, p. 845). Hash buckets with overflow chaining; each item has a request list in arrival order. The text confirms T23 holds I7 and I912 and waits on I4; the granted/waiting shading of the other entries is not recoverable from the extraction.

```text
bucket ──► I7 ──► I23                 I7  : [T23 granted]
bucket ──► I912                       I23 : [T1] [T8] [T2]
bucket ──► I4                         I912: [T23 granted]
bucket ──► I44                        I4  : [T1] [T23 waiting]
                                      I44 : [T8]
```

Tree-structured database graph (Figure 18.11, p. 847). Edges from the text: accessing A and J requires A, B, D, H, J; T10 locks B, then E and D, then G. The parent of I is not certain from the extraction (it is drawn under F/E).

```text
              A
            /   \
           B     C
          / \     \
         D   E     F
        / \         \
       G   H         I
           |
           J
```

Serializable schedule under the tree protocol (Figure 18.12, p. 848).

```text
T10             T11             T12             T13
lock-X(B)
                lock-X(D)
                lock-X(H)
                unlock(D)
lock-X(E)
lock-X(D)
unlock(B)
unlock(E)
                                lock-X(B)
                                lock-X(E)
                unlock(H)
lock-X(G)
unlock(D)
                                                lock-X(D)
                                                lock-X(H)
                                                unlock(D)
                                                unlock(H)
                                unlock(E)
                                unlock(B)
unlock(G)
```

Wait-for graphs (Figures 18.13 and 18.14, p. 852).

```text
Figure 18.13 (no cycle)            Figure 18.14 (cycle)

T17 ──► T18 ──► T20                T17 ──► T18 ──► T20
  \      ▲                           \      ▲       │
   ▼     │                            ▼     │       │
   T19 ──┘                            T19 ──┘ ◄─────┘
                                   cycle: T18 → T20 → T19 → T18
```

Granularity hierarchy (Figure 18.15, p. 854).

```text
                         DB
                  /              \
                A1                A2
              /    \                \
            Fa      Fb               Fc
          / | \     | \             | \
       ra1 ra2..ran rb1..rbk      rc1..rcm
```

Schedule 3 (Figure 18.17, p. 864), possible under timestamp ordering with TS(T25) < TS(T26), and also under 2PL.

```text
T25                 T26
read(B)
                    read(B)
                    B := B - 50
                    write(B)
read(A)
                    read(A)
display(A + B)
                    A := A + 50
                    write(A)
                    display(A + B)
```

Schedule 4 (Figure 18.18, p. 865) and schedule 5 (Note 18.1, p. 867). Under Thomas' write rule T27's write is ignored; schedule 5 is view equivalent to <T27, T28, T29> but not conflict serializable.

```text
Schedule 4                      Schedule 5
T27         T28                 T27         T28         T29
read(Q)                         read(Q)
            write(Q)                        write(Q)
write(Q)                        write(Q)
                                                        write(Q)
```

Schedule 6 under validation (Figure 18.19, p. 869). T26's writes reach the database only after it validates, so T25 sees old B and A.

```text
T25                 T26
read(B)
                    read(B)
                    B := B - 50
                    read(A)
                    A := A + 50
read(A)
<validate>
display(A + B)
                    <validate>
                    write(B)
                    write(A)
```

Write skew under snapshot isolation (Figure 18.20, p. 876). Both commit; A and B are swapped. (The printed explanation of the cycle names item A for both edges; the edges are Ti → Tj because Ti read B before Tj wrote B, and Tj → Ti because Tj read A before Ti wrote A.)

```text
Ti                  Tj
read(A)
read(B)
                    read(A)
                    read(B)
A = B
                    B = A
write(A)
                    write(B)
```

Degree-two consistency (Figure 18.21, p. 880). T32's two reads of Q return different values.

```text
T32                 T33
lock-S(Q)
read(Q)
unlock(Q)
                    lock-X(Q)
                    read(Q)
                    write(Q)
                    unlock(Q)
lock-S(Q)
read(Q)
unlock(Q)
```

Crabbing down a B+-tree (p. 885), drawn from the protocol text.

```text
search:   S(root) → S(child) → release root → S(grandchild) → release child → ... → leaf
insert:   same S-crabbing to the leaf → X(leaf), insert
          leaf splits?  → X(parent), split, release leaf and sibling
          parent splits? → keep X(parent), X(its parent), ... else release parent
```

Latch-free insertion and deletion on a list (Figures 18.22 and 18.23, pp. 888–889).

```c
insert(value, head) {            /* unsafe with concurrent inserts */
    node = new node
    node->value = value
    node->next = head
    head = node
}

insert_latchfree(head, value) {
    node = new node
    node->value = value
    repeat
        oldhead = head
        node->next = oldhead
        result = CAS(head, oldhead, node)
    until (result == success)
}

delete_latchfree(head) {
    /* not quite safe: ABA problem */
    repeat
        oldhead = head
        newhead = oldhead->next
        result = CAS(head, oldhead, newhead)
    until (result == success)
}
```

A non-conflict-serializable schedule that preserves A + B (Figure 18.24, p. 891).

```text
T1                  T2
read(A)
A := A - 50
write(A)
                    read(B)
                    B := B - 10
                    write(B)
read(B)
B := B + 50
write(B)
                    read(A)
                    A := A + 10
                    write(A)
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 18 | Elmasri & Navathe [Ch 21](../course_book/ch21-concurrency-control-techniques.md) |
|---|---|---|
| Lock operations | `lock-S(Q)`, `lock-X(Q)`, `unlock(Q)`; comp(A, B) matrix | `read_lock(X)`, `write_lock(X)`, `unlock(X)` (§21.1.1); also binary locks, which Silberschatz omits |
| 2PL variants | Basic, strict, rigorous; lock points; 2PL with conversion | Basic, **conservative**, strict, rigorous (§21.1.2). Silberschatz has no "conservative 2PL" name, but describes locking all items in one step as a prevention scheme (p. 849) |
| Lock manager | Detailed lock table (hash + request lists), FIFO granting that prevents starvation | Lock table record formats; fair queues and aging for starvation (§21.1.3) |
| Graph-based protocols | Tree protocol with commit dependencies | Not covered |
| Deadlock prevention | Ordering, wait–die, wound–wait, timeouts | Same plus **no waiting** and **cautious waiting** (§21.1.3) |
| Deadlock detection | Wait-for graph, victim cost factors, partial rollback | Wait-for graph and victim selection; no partial rollback |
| Timestamp ordering | W-timestamp / R-timestamp; three recoverability options | read_TS / write_TS (§21.2); **strict TO** as a named variant |
| Thomas' write rule | Same three rules, with view-serializability justification (Note 18.1) | Same rules (§21.2.2); view serializability is in E&N Ch 20 |
| Multiversion | MVTO; MV2PL with **ts-counter** and read-only/update split | MVTO; MV2PL with **certify locks** (§21.3.2), a different scheme |
| Validation | Two conditions using StartTS, ValidationTS, FinishTS | Three conditions on read/write sets and phases (§21.4.1) |
| Snapshot isolation | Full: first committer / first updater wins, write skew, SSI, `for update` | Brief (§21.4.2); says SI prevents phantoms, while Silberschatz (footnote 5, p. 877) says that claim holds only for the SQL standard's narrower meaning |
| Multiple granularity | DB / area / file / record; same IS/IX/S/SIX/X matrix and six rules; lock escalation | DB / file / page / record (§21.5.2); same matrix and rules; worked T1–T3 schedule |
| Index concurrency | Crabbing, B-link trees, key-value and **next-key locking** | Conservative and optimistic inserts, B-link trees (§21.6) |
| Phantoms | Index-locking protocol rules, predicate (precision) locking | Index locking and predicate locking (§21.7.1) |
| Weak consistency | Degree-two consistency, cursor stability, version-number optimistic CC (Hibernate) | Not covered (isolation levels in Ch 20) |
| Other | Online index creation, latch-free structures/CAS/ABA, increment locks, long-duration and real-time transactions | Interactive transactions and latches (§21.7.2–21.7.3) |

- Wait–die and wound–wait are defined identically: in both books the older transaction is never the one rolled back, and the restarted transaction keeps its timestamp.
- The course's "strong strict 2PL (SS2PL)" (see the IV1351 notes in the E&N file) is Silberschatz's **rigorous 2PL**; "strict 2PL (not strong)" is Silberschatz's **strict 2PL**.
- Silberschatz is the better reference for **snapshot isolation anomalies**, the **lock-table implementation**, and **index concurrency**. Elmasri has the wider list of deadlock-prevention schemes and the certify-lock version of MV2PL.

## Common pitfalls

- **2PL does not prevent deadlock or cascading rollback.** T3/T4 deadlock (schedule 2); T5/T6/T7 cascade (Figure 18.8). Strict 2PL fixes cascades, not deadlocks (pp. 841–842).
- **Strict vs rigorous.** Strict holds only X locks to commit; rigorous holds all locks and serializes in commit order (p. 842).
- **Upgrade only when growing, downgrade only when shrinking** (p. 843).
- **Wait–die vs wound–wait.** Wait–die: an older requester waits, a younger one dies. Wound–wait: an older requester wounds the holder, a younger one waits (p. 850).
- **Timestamps on restart differ by scheme.** In wait–die/wound–wait the rolled-back transaction keeps its old timestamp; in timestamp ordering it gets a new one (pp. 850, 863).
- **Timestamp ordering is deadlock-free but not starvation-free or recoverable** as stated (p. 863).
- **Thomas' write rule only changes the W-timestamp test**; a write with TS(Ti) < R-timestamp(Q) is still rejected (p. 865).
- **Multiple-granularity parent rules.** S/IS need the parent in IS or IX; X/SIX/IX need the parent in IX or SIX. A parent in S does not allow locking children (p. 856).
- **IX and S are incompatible**, so a writer of one record blocks a reader of the whole file (T22 vs T23, p. 856).
- **Multiple-granularity tree ≠ tree protocol.** In the former, an inner node stands for all its descendants; in the latter each node is an independent item (p. 854).
- **Locking the relation's data item for phantoms is not a relation lock.** Tuples still need locks, and direct tuple access is still allowed (p. 860).
- **Snapshot isolation is not serializable**, even when the system calls it "serializable" (Oracle up to 12c, PostgreSQL before 9.1) (pp. 875, 879).
- **First committer wins and first updater wins both stop lost updates, not write skew** (pp. 874–876).
- **Degree-two consistency is not 2PL**: S locks can be dropped early, so reads are not repeatable (p. 880).
- **Validation is cascadeless but can starve long transactions** (p. 868).
- **Latches are not two-phase locks**; they protect internal structures for a short time (p. 886).

## Self-check

1. In schedule 1 (A = $100, B = $200), what does T2 display and why?
2. State the two phases of 2PL and the definition of lock point. What does the lock point give you?
3. Under strict 2PL and rigorous 2PL, which locks are held until commit, and what extra property does each give over basic 2PL?
4. T14, T15, T16 have timestamps 5, 10, 15. Under wait–die and wound–wait, what happens when T14 requests an item held by T15, and when T16 requests an item held by T15?
5. The wait-for graph has edges T17 → T18, T17 → T19, T19 → T18, T18 → T20. Is there a deadlock? What if T20 → T19 is added?
6. T22 modifies record ra9 in file Fa. List its locks in order. Why can it not run concurrently with T23, which reads all of Fa?
7. Why do T30 (`count(*)` of Physics instructors) and T31 (insert Feynman into Physics) conflict, and how does the index-locking protocol make the conflict visible?
8. State the timestamp-ordering rules for write(Q), and how Thomas' write rule changes them. What happens to T27 in schedule 4 under each?
9. State the two validation conditions for Ti against an earlier-validated Tk.
10. Give the write-skew example of Figure 18.20 and two ways to prevent it.

<details><summary>Answers</summary>

1. $250. T1 writes B = 150 and unlocks B before updating A; T2 reads A = 100 and B = 150. T1 unlocked B too early, so T2 saw an inconsistent state (pp. 837–838).
2. Growing phase: may obtain but not release locks. Shrinking phase: may release but not obtain locks. The lock point is where the transaction obtains its final lock; ordering transactions by lock points gives a serializability order (p. 841).
3. Strict: all exclusive locks until commit, so no one reads uncommitted data and schedules are cascadeless. Rigorous: all locks until commit, so transactions are serializable in commit order (p. 842).
4. Wait–die: T14 waits; T16 is rolled back. Wound–wait: T15 is rolled back and the item goes to T14; T16 waits (p. 850).
5. No cycle, so no deadlock (Figure 18.13). Adding T20 → T19 creates T18 → T20 → T19 → T18, so T18, T19 and T20 are deadlocked (p. 852).
6. IX(DB), IX(A1), IX(Fa), X(ra9). T23 holds S on Fa, and S is incompatible with IX (Figure 18.16) (p. 856).
7. If T30 counts the new tuple T31 must precede it, otherwise T30 precedes T31, so they conflict on a phantom tuple although they share no tuple. With an index on dept_name, T30 takes S locks on the leaves it reads (including the one with "Physics") and T31 needs an X lock on the leaf where "Physics" is inserted, so they conflict on a real lock (pp. 859–860).
8. If TS(Ti) < R-timestamp(Q), reject and roll back; if TS(Ti) < W-timestamp(Q), reject and roll back; otherwise write and set W-timestamp(Q) = TS(Ti). Thomas' rule ignores the write in the second case. T27 is rolled back under basic TO, while under Thomas' rule its write is ignored, giving a schedule view equivalent to <T27, T28> (pp. 862, 864–866).
9. Either FinishTS(Tk) < StartTS(Ti), or the write set of Tk does not intersect the read set of Ti and StartTS(Ti) < FinishTS(Tk) < ValidationTS(Ti) (p. 868).
10. Ti and Tj both read A and B; Ti sets A = B and writes A, Tj sets B = A and writes B. They write different items, so SI commits both and swaps the values, which no serial order does. Prevention: serializable snapshot isolation (detects a transaction with incoming and outgoing read-write edges), or `select … for update` on the reads so the transactions appear to update both items and only one commits. Running updaters under the serializable level (SQL Server) also works (pp. 876–879).

</details>
