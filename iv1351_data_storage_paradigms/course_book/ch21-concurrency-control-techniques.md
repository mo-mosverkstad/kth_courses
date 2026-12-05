# Chapter 21 — Concurrency Control Techniques

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 9: Transaction Processing, Concurrency Control, and Recovery · pp. 781–812
> **IV1351 relevance:** Core for Lecture 6 (Transactions) and Quiz 4 (2PL variants, lock compatibility, deadlocks, wait-die/wound-wait, optimistic vs pessimistic control).

## At a glance

- Concurrency control protocols are sets of rules that guarantee the isolation (noninterference) of concurrent transactions, mostly by guaranteeing serializability of schedules (p. 781).
- Locking with shared/exclusive locks is not enough on its own; the two-phase locking (2PL) rule (all lock operations before the first unlock) guarantees serializability. Variants are basic, conservative, strict and rigorous 2PL (pp. 786–789).
- Locking brings deadlock and starvation. They are handled by prevention (conservative 2PL, item ordering, wait-die, wound-wait, no waiting, cautious waiting), detection with a wait-for graph plus victim selection, or timeouts (pp. 789–792).
- Lock-free alternatives: timestamp ordering (basic TO, strict TO, Thomas's write rule), multiversion schemes (MVTO, MV2PL with certify locks), validation (optimistic) control, and snapshot isolation (pp. 792–800).
- Practical issues: data item granularity and multiple granularity locking with intention locks (IS, IX, SIX), locking in B-tree indexes, the phantom problem (index and predicate locking), interactive transactions and latches (pp. 800–807).

## Section by section

### 21.1 Two-Phase Locking Techniques for Concurrency Control

- A lock is a variable associated with a data item that describes the item's status with respect to the operations that can be applied to it; generally there is one lock per data item. Locks synchronize access by concurrent transactions (p. 782).

#### 21.1.1 Types of Locks and System Lock Tables

- Binary locks have two states, locked (1) and unlocked (0), written LOCK(X). They are simple but too restrictive, so they are not used much (p. 782).
- Operations lock_item(X) and unlock_item(X) must be indivisible (critical sections). A waiting transaction is placed in a waiting queue for X (p. 783).
- Lock table: records <Data_item_name, LOCK, Locking_transaction> plus a waiting queue, kept only for locked items, for example as a hash file on item name. Items not in the table are unlocked. The lock manager subsystem keeps track of and controls access to locks (p. 783).
- Shared/exclusive (read/write) locks are a multiple-mode lock with operations read_lock(X), write_lock(X), unlock(X) and states read-locked, write-locked, unlocked (p. 784).
- The lock table record becomes <Data_item_name, LOCK, No_of_reads, Locking_transaction(s)>. For a write lock the holder is a single transaction; for a read lock it is a list of transactions (p. 784).
- Lock conversion: upgrade read to write if T is the only reader, otherwise wait; downgrade write to read. This requires transaction ids in the lock record (p. 786).
- Locking alone does not guarantee serializability (Figure 21.3) (p. 786).

#### 21.1.2 Guaranteeing Serializability by Two-Phase Locking

- 2PL: all locking operations precede the first unlock operation in the transaction. There is a growing (expanding) phase and a shrinking phase (p. 786).
- With conversion, upgrades must happen in the expanding phase and downgrades in the shrinking phase (pp. 786–787).
- If every transaction in a schedule follows 2PL, the schedule is serializable, so schedules need not be tested (p. 788).
- 2PL limits concurrency: items may be held after use, or locked before they are needed. 2PL permits only serializable schedules, but not every serializable schedule (p. 788).
- Variants: basic, conservative (static), strict and rigorous 2PL (pp. 788–789).
- The concurrency control subsystem usually generates the lock requests on behalf of transactions. Locking has high overhead because every read or write is preceded by a lock request (p. 789).

#### 21.1.3 Dealing with Deadlock and Starvation

- Deadlock: each transaction in a set of two or more is waiting for an item locked by another transaction in the set (p. 789).
- Prevention protocols: conservative 2PL, ordering of items, wait-die, wound-wait, no waiting, cautious waiting. A footnote says prevention protocols are not generally used in practice; detection and timeouts are more practical (pp. 790–791).
- Detection uses a wait-for graph. Deadlock exists if and only if the graph has a cycle. A victim is then aborted (pp. 791–792).
- Timeouts: abort a transaction that waits longer than a system-defined period, whether or not a deadlock exists (p. 792).
- Starvation: a transaction cannot proceed indefinitely while others continue. Remedies are fair queues (first-come-first-served), aging of priority, and raising the priority of repeatedly aborted victims (p. 792).

### 21.2 Concurrency Control Based on Timestamp Ordering

- 2PL produces schedules whose equivalent serial order follows the order in which transactions lock items. Timestamp ordering instead uses transaction timestamps to fix the equivalent serial order (pp. 792–793).

#### 21.2.1 Timestamps

- A timestamp TS(T) is a unique identifier created by the DBMS, usually assigned in submission order, so it acts as the transaction start time (p. 793).
- Timestamp-based techniques use no locks, so deadlocks cannot occur (p. 793).
- Generated by a counter (1, 2, 3, ..., periodically reset when no transactions are running) or by the system clock, ensuring no two values in the same clock tick (p. 793).

#### 21.2.2 The Timestamp Ordering Algorithm for Concurrency Control

- Timestamp ordering (TO) enforces the single equivalent serial order given by the timestamps. 2PL, by contrast, allows equivalence to some serial schedule (p. 793).
- Each item has read_TS(X) and write_TS(X): the timestamp of the youngest transaction that has successfully read or written X (p. 793).
- Basic TO checks every read and write against these values. On violation, T is aborted and resubmitted with a new timestamp. This can cause cascading rollback, so basic TO schedules are not guaranteed to be recoverable (p. 794).
- Basic TO schedules are conflict serializable. There is no deadlock, but cyclic restart (and so starvation) can occur (p. 794).
- Strict TO delays reads and writes until the writer of the item has committed or aborted. Thomas's write rule ignores obsolete writes (pp. 794–795).

### 21.3 Multiversion Concurrency Control Techniques

- These techniques keep old values (versions) of an item when it is written. A read is served from an appropriate version, so some reads that other techniques reject can be accepted (p. 795).
- Some multiversion algorithms use view serializability rather than conflict serializability (p. 795).
- The drawback is more storage. This cost disappears when old versions are kept anyway, for recovery, history, or in temporal databases (p. 795).
- Validation and snapshot isolation also keep versions (pp. 795–796).

#### 21.3.1 Multiversion Technique Based on Timestamp Ordering

- Versions X1, ..., Xk are kept, each with read_TS(Xi) (largest TS of a transaction that read it) and write_TS(Xi) (TS of its writer) (p. 796).
- A write creates a new version with read_TS = write_TS = TS(T) (p. 796).
- Reads always succeed. Writes may be rejected. For recoverability, T should not commit until every transaction that wrote a version T read has committed (p. 796).

#### 21.3.2 Multiversion Two-Phase Locking Using Certify Locks

- There are three modes: read, write, certify. Each item has a committed version X and, while a writer holds a write lock, a local version X′ (pp. 796–797).
- Others can read the committed version while one transaction holds the write lock. Before commit, the writer must upgrade all write locks to certify locks, which are incompatible with read locks (p. 797).
- Reads run concurrently with a single write. This avoids cascading aborts, but deadlocks may still occur (p. 797).

### 21.4 Validation (Optimistic) Techniques and Snapshot Isolation Concurrency Control

- Locking and TO check before each operation, which slows transactions. Optimistic (validation, certification) techniques do no checking while the transaction executes (p. 798).
- Some of these methods may allow anomalies that violate serializability. They have lower overhead than 2PL and are implemented in several relational DBMSs (p. 798).

#### 21.4.1 Validation-Based (Optimistic) Concurrency Control

- Updates go to local copies, which can be seen as keeping multiple versions. They are applied to the database only after the transaction is validated at its end (p. 798).
- There are three phases: read, validation, write (p. 798).
- Works well when there is little interference. Under heavy interference, many completed transactions are discarded and restarted (p. 799).
- Needs timestamps, read_sets and write_sets, and the start and end times of each phase for every transaction (p. 799).

#### 21.4.2 Concurrency Control Based on Snapshot Isolation

- A transaction sees the committed values in the database snapshot taken when it starts (in some cases, when the statement starts) (p. 799).
- Prevents phantoms, dirty reads and nonrepeatable reads, but rare serializability anomalies can occur. These are hard to detect and may corrupt the database (pp. 799–800).
- Reads need no read locks; writes need write locks. Performance is much better than 2PL for read-heavy transactions (p. 800).
- Older versions are kept in a tempstore, with pointers from updated items and garbage collection of versions no longer needed (p. 800).
- Variations are used in Oracle and PostgreSQL. With basic SI, programmers must analyse transactions for anomalies. Serializable snapshot isolation (SSI) guarantees serializability; PostgreSQL lets the user choose SI or SSI (p. 800).

### 21.5 Granularity of Data Items and Multiple Granularity Locking

- A data item can be a record, a field value, a disk block, a whole file, or the whole database. The choice affects concurrency control and recovery performance (pp. 800–801).

#### 21.5.1 Granularity Level Considerations for Locking

- Fine granularity means small items; coarse granularity means large items (p. 801).
- Larger items give less concurrency. Example: locking a whole block X to lock record B blocks another transaction that wants record C in the same block (p. 801).
- Smaller items mean more locks, more lock and unlock operations, a bigger lock table, and more read_TS and write_TS storage (p. 801).
- The best size depends on the transactions. Use record granularity for transactions that touch few records, and block or file granularity for transactions that touch many records in one file (p. 801).

#### 21.5.2 Multiple Granularity Level Locking

- The hierarchy is database, then files, then pages, then records (Figure 21.7). A lock may be requested at any level (p. 801).
- Without intention locks, granting a coarse lock would require checking every descendant for conflicts, which is inefficient (p. 802).
- There are intention locks IS, IX and SIX, a compatibility matrix (Figure 21.8), and six MGL protocol rules (pp. 802–803).
- Suited to a mix of short transactions (few records or fields) and long transactions (entire files) (p. 804).

### 21.6 Using Locks for Concurrency Control in Indexes

- Holding B-tree or B+-tree node locks until the shrinking phase blocks everyone, because every search starts at the root (p. 805).
- Searches can release a parent's read lock once the child's read lock is obtained, since higher nodes on the path are not used again (p. 805).
- Conservative insert: X-lock the root, then the child. If the child is not full, release the root's lock. Repeat down to the leaf (p. 805).
- Optimistic insert: take S locks down the path and an X lock on the leaf. If the leaf splits, upgrade the higher-level locks to X (p. 805).
- B-link tree: siblings are linked at every level. S locks are released before the child is accessed. A search that misses a key moved by a concurrent split follows the right-sibling link. Deletion merges hold locks on the merged nodes and their parent (pp. 805–806).

### 21.7 Other Concurrency Control Issues

#### 21.7.1 Insertion, Deletion, and Phantom Records

- Insert: under locking, the new item gets an exclusive lock, released when the protocol releases other write locks. Under TO, the new item's read_TS and write_TS are set to the creator's TS (p. 806).
- Delete: under locking, an exclusive lock is needed. Under TO, no later transaction may have read or written the item (p. 806).
- Phantom problem: a newly inserted record satisfies the condition of a set that another transaction is processing (p. 806).
- Solutions are index locking and the more general predicate locking. Under snapshot isolation, records inserted after the transaction starts are not seen (p. 807).

#### 21.7.2 Interactive Transactions

- A user may type input to T based on uncommitted output of T′ shown on screen. The DBMS cannot model this dependency. The fix is to postpone screen output until commit (p. 807).

#### 21.7.3 Latches

- Latches are locks held for a short duration that do not follow 2PL. Example: guaranteeing a page's physical integrity while it is written from the buffer to disk (p. 807).

### 21.8 Summary

- Strict and rigorous 2PL are the most common variants because of their better recoverability properties (pp. 807–808).
- In practice, timeouts and deadlock detection with wait-for graphs are common; no waiting and cautious waiting can also be used (p. 808).

## Key terms

| Term | Meaning |
|---|---|
| Lock | Variable associated with a data item describing its status with respect to possible operations; normally one per item (p. 782). |
| Binary lock | Two-state lock (locked = 1, unlocked = 0) that enforces mutual exclusion; too restrictive for practical DB use (p. 782). |
| Shared/exclusive (read/write) lock | Multiple-mode lock: many transactions may hold a shared (read) lock; one transaction holds an exclusive (write) lock (p. 784). |
| Lock table | Table of records for currently locked items (item name, lock state, number of readers, holders, waiting queue); items not listed are unlocked (pp. 783–784). |
| Lock manager | DBMS subsystem that tracks locks, enforces the locking rules and controls access to locks (p. 783). |
| Lock conversion | Changing a held lock's mode: upgrade read to write (only if T is the sole reader), or downgrade write to read (p. 786). |
| Lock compatibility table | Matrix showing whether a requested mode can be granted given a mode already held by another transaction (p. 797). |
| Two-phase locking (2PL) | Protocol where all lock operations precede the first unlock; guarantees serializability (pp. 786, 788). |
| Growing (expanding) / shrinking phase | First phase: locks may be acquired but not released. Second phase: locks may be released but not acquired (p. 786). |
| Basic 2PL | The plain two-phase rule with no further restriction on when locks are taken or released (p. 788). |
| Conservative (static) 2PL | Locks all items before execution starts by predeclaring the read-set and write-set; if any item is unavailable, locks nothing and waits. Deadlock-free (p. 788). |
| Strict 2PL | No exclusive (write) lock is released until after commit or abort; guarantees strict schedules. Not deadlock-free (pp. 788–789). |
| Rigorous 2PL | No lock of any kind is released until after commit or abort; strict schedules and easier to implement than strict 2PL (p. 789). |
| Deadlock | Each transaction in a set of two or more waits for an item locked by another transaction in the set (p. 789). |
| Deadlock prevention | Protocol that ensures a deadlock never arises, e.g. conservative 2PL, item ordering, wait-die, wound-wait, NW, CW (pp. 790–791). |
| Transaction timestamp TS(T) | Unique system-generated identifier in start order; the older transaction has the smaller timestamp (pp. 790, 793). |
| Wait-die | If Ti requests an item held by Tj: Ti older (TS(Ti) < TS(Tj)) waits; Ti younger dies (aborts) and restarts with the same timestamp (p. 790). |
| Wound-wait | If Ti requests an item held by Tj: Ti older wounds (aborts) Tj, which restarts with the same timestamp; Ti younger waits (p. 790). |
| No waiting / cautious waiting | NW: a transaction that cannot get a lock is aborted immediately and restarted after a delay. CW: Ti waits only if the holder Tj is not itself blocked, otherwise Ti aborts (p. 791). |
| Deadlock detection / wait-for graph | System checks whether a deadlock exists; graph with one node per running transaction and edge Ti → Tj when Ti waits for a lock held by Tj; deadlock iff cycle (pp. 791–792). |
| Victim selection | Choosing which deadlocked transactions to abort; prefer ones that have run briefly and made few changes (p. 792). |
| Timeout | Abort any transaction that waits longer than a system-defined period, assuming it may be deadlocked (p. 792). |
| Starvation | A transaction cannot proceed for an indefinite time while others continue normally (p. 792). |
| Timestamp ordering (basic TO) | Lock-free protocol enforcing the serial order of transaction timestamps on conflicting operations; aborts the later operation that arrives out of order (pp. 793–794). |
| read_TS(X) / write_TS(X) | Largest timestamp of any transaction that has successfully read / written item X (p. 793). |
| Strict TO | TO variant that delays a read or write of X until the transaction that wrote X has committed or aborted; strict and conflict serializable (p. 794). |
| Thomas's write rule | TO modification that ignores an obsolete write (write_TS(X) > TS(T)) instead of aborting; does not enforce conflict serializability (p. 795). |
| Multiversion concurrency control (MVTO) | Keeps several versions of each item, each with read_TS and write_TS; a read always gets the right version; a write may be rejected (pp. 795–796). |
| MV2PL with certify locks | Read, write and certify modes; readers use the committed version while one writer updates a local version; certify locks are needed before commit (pp. 796–797). |
| Validation (optimistic) concurrency control | No checks during execution; read phase on local copies, validation phase, then write phase or restart (pp. 798–799). |
| Snapshot isolation (SI) | Transaction reads the committed snapshot as of its start; no read locks; rare anomalies possible; SSI variant guarantees serializability (pp. 799–800). |
| Data item granularity | Size of the lockable item: field, record, block, file or database; fine = small, coarse = large (pp. 800–801). |
| Multiple granularity locking (MGL) | 2PL extension allowing locks at any level of a hierarchy (database, file, page, record) using intention locks (pp. 801–803). |
| Intention locks IS / IX / SIX | IS: shared locks will be requested on descendants. IX: exclusive locks will be requested on descendants. SIX: node locked shared, plus exclusive locks will be requested below (pp. 802–803). |
| Phantom problem / index and predicate locking | A newly inserted record satisfies another transaction's selection condition. Fixed by locking the index entry before records (index locking) or by locking all records satisfying a predicate (predicate locking, hard to implement efficiently) (pp. 806–807). |

## Highlights — must know

### Binary locks (pp. 782–784)

Lock and unlock operations (Figure 21.1, p. 783), reconstructed:

```text
lock_item(X):
B:  if LOCK(X) = 0                     (* item is unlocked *)
        then LOCK(X) <- 1              (* lock the item *)
    else begin
        wait (until LOCK(X) = 0
              and the lock manager wakes up the transaction);
        go to B
    end;

unlock_item(X):
    LOCK(X) <- 0;                      (* unlock the item *)
    if any transactions are waiting
        then wake up one of the waiting transactions;
```

Rules every transaction must obey (pp. 783–784):

1. T must issue lock_item(X) before any read_item(X) or write_item(X) in T.
2. T must issue unlock_item(X) after all read_item(X) and write_item(X) in T are completed.
3. T will not issue lock_item(X) if it already holds the lock on X. A footnote says this rule can be removed if lock_item grants the lock when the requester already holds it.
4. T will not issue unlock_item(X) unless it already holds the lock on X.

At most one transaction holds the lock on an item, so no two transactions can access the same item concurrently (p. 784).

### Shared/exclusive locks (pp. 784–786)

Operations (Figure 21.2, p. 785), reconstructed:

```text
read_lock(X):
B:  if LOCK(X) = "unlocked"
        then begin LOCK(X) <- "read-locked"; no_of_reads(X) <- 1 end
    else if LOCK(X) = "read-locked"
        then no_of_reads(X) <- no_of_reads(X) + 1
    else begin
        wait (until LOCK(X) = "unlocked"
              and the lock manager wakes up the transaction);
        go to B
    end;

write_lock(X):
B:  if LOCK(X) = "unlocked"
        then LOCK(X) <- "write-locked"
    else begin
        wait (until LOCK(X) = "unlocked"
              and the lock manager wakes up the transaction);
        go to B
    end;

unlock(X):
    if LOCK(X) = "write-locked"
        then begin LOCK(X) <- "unlocked";
                   wake up one of the waiting transactions, if any
             end
    else if LOCK(X) = "read-locked"
        then begin
            no_of_reads(X) <- no_of_reads(X) - 1;
            if no_of_reads(X) = 0
                then begin LOCK(X) <- "unlocked";
                           wake up one of the waiting transactions, if any
                     end
        end;
```

The system must enforce these rules (the book lists six; pp. 785–786):

1. T must issue read_lock(X) or write_lock(X) before any read_item(X) in T.
2. T must issue write_lock(X) before any write_item(X) in T.
3. T must issue unlock(X) after all read_item(X) and write_item(X) in T are completed. A footnote says this could be relaxed to allow unlock and later relock, but 2PL does not allow that.
4. T will not issue read_lock(X) if it already holds a read or write lock on X. This may be relaxed for downgrading.
5. T will not issue write_lock(X) if it already holds a read or write lock on X. This may be relaxed for upgrading.
6. T will not issue unlock(X) unless it already holds a read or write lock on X.

Lock compatibility matrix (Figure 21.6(a), p. 797). The column is the mode held by T and the row is the mode requested by T′ on the same item. Yes means T′ gets the lock; No means T′ waits.

| Requested \ Held | Read (S) | Write (X) |
|---|---|---|
| Read (S) | Yes | No |
| Write (X) | No | No |

Lock conversion (p. 786):

- Upgrade: T holds read_lock(X) and issues write_lock(X). This is granted if T is the only transaction holding a read lock on X; otherwise T waits.
- Downgrade: T holds write_lock(X) and issues read_lock(X).
- The lock record must store the ids of the holding transactions.

### Why locking alone is not enough (Figure 21.3, pp. 786–787)

The two transactions follow the locking rules but unlock early (T1 unlocks Y before locking X; T2 unlocks X before locking Y):

```text
T1                          T2
read_lock(Y);               read_lock(X);
read_item(Y);               read_item(X);
unlock(Y);                  unlock(X);
write_lock(X);              write_lock(Y);
read_item(X);               read_item(Y);
X := X + Y;                 Y := X + Y;
write_item(X);              write_item(Y);
unlock(X);                  unlock(Y);
```

Initial values are X = 20 and Y = 30. The serial schedule T1 then T2 gives X = 50, Y = 80. The serial schedule T2 then T1 gives X = 70, Y = 50.

Nonserializable schedule S (Figure 21.3(c)):

```text
T1                          T2
read_lock(Y);
read_item(Y);
unlock(Y);
                            read_lock(X);
                            read_item(X);
                            unlock(X);
                            write_lock(Y);
                            read_item(Y);
                            Y := X + Y;
                            write_item(Y);
                            unlock(Y);
write_lock(X);
read_item(X);
X := X + Y;
write_item(X);
unlock(X);

Result of S: X = 50, Y = 50   (matches neither serial result: nonserializable)
```

### Two-phase locking (pp. 786–788)

- Definition: a transaction follows 2PL if all its locking operations (read_lock, write_lock) precede its first unlock operation (p. 786). This is unrelated to two-phase commit.
- With conversion, upgrades occur only in the growing phase and downgrades only in the shrinking phase (pp. 786–787).
- The rewritten transactions T1′ and T2′ follow 2PL (Figure 21.4, p. 788):

```text
T1'                         T2'
read_lock(Y);               read_lock(X);
read_item(Y);               read_item(X);
write_lock(X);              write_lock(Y);
unlock(Y);                  unlock(X);
read_item(X);               read_item(Y);
X := X + Y;                 Y := X + Y;
write_item(X);              write_item(Y);
unlock(X);                  unlock(Y);
```

- Schedule S is now impossible. T1′ requests write_lock(X) before unlocking Y, so T2′'s read_lock(X) must wait until T1′ unlocks X. This can lead to deadlock (p. 787).
- Theorem: if every transaction in a schedule follows 2PL, the schedule is guaranteed to be serializable (p. 788). Section 21.2 adds that the equivalent serial order is the order in which transactions lock items (p. 792).

### 2PL variants compared (pp. 788–789)

| Variant | When locks are acquired | When locks are released | Deadlock-free? | Schedules guaranteed |
|---|---|---|---|---|
| Basic 2PL | Incrementally, as needed, during the growing phase | Any time after the lock point (shrinking phase); no new locks after the first unlock | No | Conflict serializable |
| Conservative (static) 2PL | All at once before execution begins, using the predeclared read-set and write-set; if any is unavailable, none are locked and T waits | After execution starts, T is already in its shrinking phase | Yes | Conflict serializable |
| Strict 2PL | Incrementally, as needed | Exclusive (write) locks only after commit or abort; shared locks may be released earlier (2PL rule still holds) | No | Conflict serializable and strict |
| Rigorous 2PL | Incrementally, as needed | All locks (shared and exclusive) only after commit or abort | No | Conflict serializable and strict |

- Strict 2PL is the most popular variant in practice. No other transaction can read or write an item written by T until T commits, which gives a strict schedule for recoverability (pp. 788–789).
- Conservative and rigorous are opposites. Conservative locks everything before starting, so once it starts it is in its shrinking phase. Rigorous unlocks nothing until it ends, so it stays in its expanding phase until it terminates (p. 789).
- Conservative 2PL is hard to use in practice because the read-set and write-set must be predeclared, which is not always possible (p. 788).

### Deadlock (pp. 789–792)

The book's example (Figure 21.5(a), p. 790) is a partial schedule of T1′ and T2′:

```text
T1'                         T2'
read_lock(Y);
read_item(Y);
                            read_lock(X);
                            read_item(X);
write_lock(X);   -- waits: X is read-locked by T2'
                            write_lock(Y);   -- waits: Y is read-locked by T1'
```

T1′ waits in the queue for X, which T2′ holds, and T2′ waits for Y, which T1′ holds. Neither, nor any other transaction, can access X or Y (p. 789).

#### Deadlock prevention protocols (pp. 790–791)

1. Conservative 2PL: lock all needed items in advance. If any cannot be obtained, lock none, wait, and try again. This further limits concurrency.
2. Item ordering: order all items in the database and lock them in that order. This is not practical, because the programmer or system must know the order.
3. Wait-die. Ti requests X, which Tj holds with a conflicting lock:
   - If TS(Ti) < TS(Tj) (Ti older), Ti is allowed to wait.
   - Otherwise (Ti younger), Ti dies: it is aborted and restarted later with the same timestamp.
4. Wound-wait. Ti requests X, which Tj holds with a conflicting lock:
   - If TS(Ti) < TS(Tj) (Ti older), Ti wounds Tj: Tj is aborted and restarted later with the same timestamp.
   - Otherwise (Ti younger), Ti is allowed to wait.
5. No waiting (NW): if a transaction cannot obtain a lock, it is aborted immediately and restarted after a delay. No transaction ever waits, so there is no deadlock, but aborts can be needless.
6. Cautious waiting (CW): Ti requests X, which Tj holds with a conflicting lock. If Tj is not blocked (not waiting for another item), Ti blocks and waits; otherwise Ti aborts.

Notes (p. 791):

- In wait-die, an older transaction may wait for a younger one; a younger transaction requesting an item held by an older one is aborted. Wound-wait does the opposite: a younger transaction waits for an older one; an older requester preempts the younger holder by aborting it.
- Both schemes abort the younger transaction, assuming this wastes less processing.
- Both are deadlock-free. In wait-die, transactions only wait for younger ones; in wound-wait, only for older ones. Either way no cycle can form. Both may abort transactions needlessly.
- Cautious waiting is deadlock-free. If Ti waits for Tj, then the blocking times satisfy b(Ti) < b(Tj). Blocking times form a total order, so no cycle can form.

Summary of the timestamp rules (Ti requests, Tj holds, the locks conflict):

| Scheme | Ti older than Tj | Ti younger than Tj |
|---|---|---|
| Wait-die | Ti waits | Ti aborts (dies), restarts with the same TS |
| Wound-wait | Tj aborts (wounded), restarts with the same TS | Ti waits |

#### Deadlock detection (pp. 791–792)

- Detection is attractive when interference is low: short transactions that each lock few items, or a light load. With long transactions that use many items, or a heavy load, prevention may be better.
- Wait-for graph: one node per executing transaction. Add an edge Ti → Tj when Ti waits for an item locked by Tj, and drop it when Tj releases the lock. Deadlock exists if and only if there is a cycle.
- When to check: on every edge insertion (which can cost too much), or based on criteria such as the number of executing transactions or how long transactions have been waiting.
- Victim selection: avoid transactions that have run long and done many updates. Prefer those with few changes (younger transactions).

#### Timeouts and starvation (p. 792)

- Timeouts: if a transaction waits longer than the timeout period, the system assumes it may be deadlocked and aborts it. This has low overhead and is simple.
- Starvation has two sources: unfair waiting, and victim selection that keeps picking the same transaction.
- Fixes: a first-come-first-served queue; priority that increases with waiting time; higher priority for transactions aborted many times.
- Wait-die and wound-wait avoid starvation because a restarted transaction keeps its original timestamp, so it eventually becomes the oldest.

### Timestamp ordering (pp. 793–795)

Basic TO (p. 794). On a violation, abort T, roll it back, and resubmit it with a new timestamp.

1. T issues write_item(X):
   1. If read_TS(X) > TS(T) or write_TS(X) > TS(T), abort and roll back T and reject the operation. A younger transaction has already read or written X.
   2. Otherwise, execute write_item(X) and set write_TS(X) = TS(T).
2. T issues read_item(X):
   1. If write_TS(X) > TS(T), abort and roll back T and reject the operation. A younger transaction has already written X.
   2. If write_TS(X) <= TS(T), execute read_item(X) and set read_TS(X) = max(TS(T), read_TS(X)).

Properties (p. 794):

- The later of two conflicting operations that arrive in the wrong order is rejected, so schedules are conflict serializable.
- There is no deadlock, but cyclic restart and starvation are possible.
- Cascading rollback is possible: if T rolls back, so must any T1 that used a value T wrote, and so on. Basic TO schedules are not guaranteed recoverable, so an extra protocol is needed for recoverable, cascadeless or strict schedules.

Strict TO (pp. 794–795):

- If T issues read_item(X) or write_item(X) with TS(T) > write_TS(X), the operation is delayed until the transaction T′ that wrote X (TS(T′) = write_TS(X)) has committed or aborted.
- This is implemented by simulating a lock on X until T′ finishes. It cannot deadlock, because T waits for T′ only if TS(T) > TS(T′).
- Schedules are strict and conflict serializable.

Thomas's write rule, a modified write check (p. 795):

1. If read_TS(X) > TS(T), abort and roll back T and reject the operation.
2. If write_TS(X) > TS(T), do not execute the write but continue processing. The write is outdated and obsolete; any real conflict would be caught by check 1.
3. Otherwise, execute write_item(X) and set write_TS(X) = TS(T).

### Multiversion techniques (pp. 795–797)

MVTO rules (p. 796):

1. T issues write_item(X). Let Xi be the version with the highest write_TS(Xi) <= TS(T). If read_TS(Xi) > TS(T), abort and roll back T. Otherwise create a new version Xj with read_TS(Xj) = write_TS(Xj) = TS(T).
2. T issues read_item(X). Find the version Xi with the highest write_TS(Xi) <= TS(T), return its value, and set read_TS(Xi) = max(TS(T), read_TS(Xi)).

- Reads always succeed. A write is rejected when a younger transaction T′ has already read the version that T's write should have superseded (p. 796).
- Cascading rollback is possible. For recoverability, T may not commit until every writer of a version T read has committed (p. 796).

MV2PL with certify locks (Figure 21.6(b), p. 797). The column is the mode held and the row is the mode requested.

| Requested \ Held | Read | Write | Certify |
|---|---|---|---|
| Read | Yes | Yes | No |
| Write | Yes | No | No |
| Certify | No | No | No |

- T acquires a write lock and writes a local version X′. Others keep reading the committed version X (p. 797).
- At commit, T must obtain certify locks (exclusive) on every write-locked item. This may wait until readers release their read locks. Then X is set to X′, X′ is discarded, and the certify locks are released (p. 797).
- Reads run concurrently with one write. Cascading aborts are avoided because only committed versions are read. Deadlocks can still occur (p. 797).

### Validation (optimistic) concurrency control (pp. 798–799)

Phases (p. 798):

1. Read phase: read committed values from the database. Updates go only to local copies (versions) in the transaction workspace.
2. Validation phase: check that applying the updates will not violate serializability.
3. Write phase: if validation succeeds, apply the updates to the database. Otherwise discard them and restart the transaction.

Validation test for Ti (p. 799). For every Tj that is recently committed or in its validation phase, at least one condition must hold. They are checked in order, cheapest first:

1. Tj completes its write phase before Ti starts its read phase.
2. Ti starts its write phase after Tj completes its write phase, and read_set(Ti) ∩ write_set(Tj) = ∅.
3. read_set(Ti) ∩ write_set(Tj) = ∅ and write_set(Ti) ∩ write_set(Tj) = ∅, and Tj completes its read phase before Ti completes its read phase.

If no condition holds for some Tj, validation fails and Ti is aborted and restarted later.

When it performs well: all checks are done at once, so execution has minimal overhead. If there is little interference, most transactions validate successfully. With much interference, many completed transactions are discarded and restarted, and optimistic techniques do not work well. The book notes that the low-interference assumption is generally true in many transaction processing workloads (p. 799).

### Snapshot isolation (pp. 799–800)

- A transaction reads committed values as of its start snapshot, with no read locks; writes take write locks, and old versions go to a tempstore. This prevents phantoms, dirty reads and nonrepeatable reads.
- Rare serializability anomalies remain, which SSI removes at some performance cost. Variations are used in Oracle and PostgreSQL.

### Multiple granularity locking (pp. 801–804)

Motivation (p. 802), using the hierarchy in Figure 21.7:

- T1 X-locks file f1, so every page and record in f1 is implicitly X-locked.
- T2 then requests S on record r1nj. The lock manager walks up from r1nj to p1n to f1 to db, finds the conflict, and blocks T2. This walk is cheap.
- If the requests come in the opposite order, granting T1's lock on f1 would require checking every descendant of f1, which is inefficient. Intention locks solve this.

Intention lock compatibility matrix (Figure 21.8, p. 803):

| | IS | IX | S | SIX | X |
|---|---|---|---|---|---|
| IS | Yes | Yes | Yes | Yes | No |
| IX | Yes | Yes | No | No | No |
| S | Yes | No | Yes | No | No |
| SIX | Yes | No | No | No | No |
| X | No | No | No | No | No |

MGL protocol rules (p. 803):

1. The lock compatibility in Figure 21.8 must be adhered to.
2. The root of the tree must be locked first, in any mode.
3. A node N can be locked by T in S or IS mode only if the parent of N is already locked by T in IS or IX mode.
4. A node N can be locked by T in X, IX or SIX mode only if the parent of N is already locked by T in IX or SIX mode.
5. T can lock a node only if it has not unlocked any node (this is the 2PL rule).
6. T can unlock a node N only if none of N's children are currently locked by T.

Locking proceeds from the root down to the target node. Unlocking proceeds from the locked node up to the root (p. 803).

Example (Figure 21.9, p. 804). T1 updates r111 and r211; T2 updates all records on page p12; T3 reads r11j and the whole file f2. A possible serializable schedule, showing only lock operations:

```text
T1              T2              T3
IX(db)
IX(f1)
                IX(db)
                                IS(db)
                                IS(f1)
                                IS(p11)
IX(p11)
X(r111)
                IX(f1)
                X(p12)
                                S(r11j)
IX(f2)
IX(p21)
X(r211)
unlock(r211)
unlock(p21)
unlock(f2)
                                S(f2)
                unlock(p12)
                unlock(f1)
                unlock(db)
unlock(r111)
unlock(p11)
unlock(f1)
unlock(db)
                                unlock(r11j)
                                unlock(p11)
                                unlock(f1)
                                unlock(f2)
                                unlock(db)

T3's S(f2) is granted only after T1 releases IX(f2): S and IX conflict.
```

### Index locking and the phantom problem (pp. 805–807)

- Holding index locks under 2PL blocks the whole index, because searches start at the root. Instead, release a parent's lock once the child is locked (reads), or once the child is known not to be full (conservative inserts). Optimistic inserts take S locks down the path and upgrade on a split. B-link trees use right-sibling links (p. 805).
- Phantom example: T inserts a new EMPLOYEE with Dno = 5 while T′ sums the Salary of all EMPLOYEE records with Dno = 5 (p. 806).
  - If the serial order is T then T′, the new salary must be included. If it is T′ then T, it must not.
  - The transactions logically conflict but share no record, since T′ may have locked all existing Dno = 5 records before the insert. The concurrency control protocol may not recognize the conflict.
- Index locking: lock the index entry (for example Dno = 5 in an index on Dno) before accessing records. T′ requests a read lock and T a write lock on the same entry, so the conflict is detected (p. 807).
- Predicate locking: lock all records satisfying an arbitrary predicate. It is more general but has proved difficult to implement efficiently (p. 807).

## Illustrations

Number of locks held over time for each 2PL variant. These sketches illustrate the definitions on pp. 788–789; the book has no such figure.

```text
Basic 2PL: gradual growth, lock point, gradual release (may end before commit)

locks
  |            ___
  |         __|   |__
  |      __|         |__
  |   __|               |__
  |__|                     |__________
  +-----------------------------------> time
  start       ^lock point          commit

Conservative (static) 2PL: everything locked before execution starts

locks
  |  ______
  | |      |__
  | |         |__
  | |            |__
  | |               |__
  +-+------------------+--------------> time
  start                      commit

Strict 2PL: gradual growth; read locks may go early; write locks drop at commit

locks
  |            ___
  |         __|   |__
  |      __|         |____
  |   __|                 |
  |__|                    |
  +-----------------------+-----------> time
  start                 commit/abort

Rigorous 2PL: gradual growth; every lock released at commit or abort

locks
  |               ________
  |         _____|        |
  |   _____|              |
  |__|                    |
  +-----------------------+-----------> time
  start                 commit/abort
```

Wait-for graph for Figure 21.5 (pp. 790, 792). The cycle means deadlock:

```text
           waits for X (held by T2')
     +--------------------------------+
     |                                v
   [T1']                            [T2']
     ^                                |
     +--------------------------------+
           waits for Y (held by T1')
```

Multiple granularity hierarchy (Figure 21.7, p. 802):

```text
                              db
                 _____________|_____________
                |                           |
                f1                          f2
       _________|_________         _________|_________
      |         |    ...  |       |         |    ...  |
     p11       p12       p1n     p21       p22       p2m
      |         |         |       |         |         |
  r111..r11j r121..r12j r1n1..r1nj r211..r21k r221..r22k r2m1..r2mk
```

## IV1351 notes

These are course conventions confirmed in Quiz 4. They are separate from the book's content.

- Naming: the course calls rigorous 2PL Strong Strict 2PL (SS2PL), meaning all locks are held until commit. "Strict 2PL (not strong)" holds only the write locks until commit.
- Lock-count-over-time signatures used in the quizzes:
  - A vertical rise at the start means conservative (all locks acquired up front).
  - A vertical fall exactly at commit means strong strict.
  - A sloped fall means non-strict.
  - A jagged, non-monotonic curve means naive (non-2PL) locking.
- Only conservative variants prevent deadlock. SS2PL guarantees repeatable reads and avoids cascading rollbacks, but it does not prevent phantom reads (that needs predicate or range locking) and can still deadlock.
- Deadlock and lock rules:
  - A deadlock exists if and only if the wait-for graph has a cycle.
  - A valid victim must lie on the cycle; a node with out-degree 0 is never a victim.
  - Only S/S locks are compatible.
  - The sole holder of an S lock can upgrade it to X.
  - A request for a lock the transaction already holds in a stronger mode is granted.
- With wait-die and wound-wait, the prevention rule applies only when the request conflicts. A compatible request (for example S on an item held in S) is simply granted.
- Pessimistic (locking) control is preferred under high contention; optimistic control under low contention.

## Common pitfalls

- Mixing up wait-die and wound-wait. In both, the older transaction is never the one aborted. In wait-die the requester either waits (if older) or dies (if younger). In wound-wait the older requester aborts the holder, and a younger requester waits. A restarted transaction keeps its original timestamp.
- Thinking strict 2PL is deadlock-free. Only conservative 2PL, among the 2PL variants, is deadlock-free. Strict and rigorous 2PL buy strict schedules (recoverability), not deadlock freedom.
- Confusing strict and rigorous 2PL. Strict holds only exclusive (write) locks until commit or abort; rigorous holds all locks.
- Assuming 2PL accepts every serializable schedule. It guarantees serializability, but some serializable schedules are forbidden (p. 788).
- Reading the TO write check as "write_TS(X) > TS(T)" only. Basic TO also aborts the writer when read_TS(X) > TS(T). A read is only rejected when write_TS(X) > TS(T).
- Believing Thomas's write rule preserves conflict serializability. It ignores obsolete writes and does not enforce conflict serializability (p. 795).
- Treating snapshot isolation as fully serializable. Basic SI prevents dirty reads, nonrepeatable reads and phantoms, but rare anomalies remain; SSI is needed for guaranteed serializability (pp. 799–800).
- Forgetting that MV2PL makes read and write compatible (Figure 21.6(b)), while in standard locking only read/read is compatible. Under MV2PL the cost moves to commit time, because certify locks conflict with everything (p. 797).

## Self-check

1. State the two-phase locking rule and name its two phases.
2. Under which 2PL variant are no locks of any kind released until commit or abort, and what class of schedule does it guarantee?
3. Ti (TS = 5) requests an item held by Tj (TS = 9) with a conflicting lock. What happens under wait-die, and what under wound-wait?
4. Under basic TO, T with TS(T) = 10 issues write_item(X), where read_TS(X) = 12 and write_TS(X) = 8. What happens? What would Thomas's write rule do if instead read_TS(X) = 8 and write_TS(X) = 12?
5. Which modes are compatible with an IX lock held on a node in multiple granularity locking?
6. Before T may lock a record in X mode under MGL, in which modes must its ancestors be locked?
7. Why does validation-based control perform poorly under heavy interference?
8. Give the book's two solutions to the phantom problem.

<details><summary>Answers</summary>

1. All locking operations (read_lock, write_lock) must precede the first unlock in the transaction. The phases are the growing (expanding) phase and the shrinking phase (p. 786).
2. Rigorous 2PL. It guarantees strict schedules, and conflict serializability as with any 2PL (p. 789).
3. Ti is older, since 5 < 9. Under wait-die, Ti waits. Under wound-wait, Ti wounds Tj: Tj is aborted and restarted with its original timestamp 9 (p. 790).
4. read_TS(X) = 12 > 10, so T is aborted, rolled back and resubmitted with a new timestamp. In the second case, read_TS(X) = 8 is not greater than 10 but write_TS(X) = 12 > 10, so Thomas's rule ignores the obsolete write and T continues (pp. 794–795).
5. IS and IX only. S, SIX and X conflict with IX (p. 803).
6. The root is locked first, and every ancestor on the path is locked in IX or SIX (rules 2 and 4, p. 803).
7. Transactions run to completion before validation. When interference is high, many of them fail validation, so their work is discarded and they must be restarted (p. 799).
8. Index locking, which locks the index entry for the condition value (for example Dno = 5) before accessing records, and predicate locking, which locks all records satisfying a predicate but is hard to implement efficiently. Snapshot isolation also avoids phantoms (p. 807).

</details>
