# Chapter 19 — Recovery System

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Seven: Transaction Management · pp. 907–956
> **IV1351 relevance:** **Supporting.** Lecture 6 (Transactions): log-based recovery, write-ahead logging, deferred vs immediate modification, undo/redo, checkpoints, ARIES.
> **Main course book:** Elmasri & Navathe [Ch 22](../course_book/ch22-recovery-techniques.md) (database recovery techniques: WAL, steal/force, deferred and immediate update, shadow paging, ARIES, backups).

## At a glance

- A **recovery scheme** restores the database to the consistent state that existed before a failure and so preserves the **atomicity and durability** of transactions. It must also support **high availability** by keeping a backup copy synchronized with the primary (p. 907).
- Failures are classified as **transaction failure** (logical or system error), **system crash** (volatile storage lost; the **fail-stop assumption** says non-volatile storage is not corrupted) and **disk failure** (pp. 907–908). Recovery algorithms have two parts: actions during normal processing and actions after a failure (p. 908).
- Recovery is **log-based**. An update log record `<Ti, Xj, V1, V2>` holds old and new values. A log record must be created **before** the database is modified, and a transaction **commits when its `<Ti commit>` record reaches stable storage** (pp. 913, 917).
- `redo(Ti)` sets items to new values and `undo(Ti)` restores old values while writing **redo-only** log records and finally `<Ti abort>`. After a crash, Ti is **undone** if the log has `<Ti start>` but neither commit nor abort, and **redone** if it has `<Ti start>` and either commit or abort (pp. 918–919).
- The recovery algorithm has a **redo phase** that scans forward from the last checkpoint and **repeats history** (also for incomplete and rolled-back transactions), building the **undo-list**, followed by an **undo phase** that scans backward and rolls back the undo-list (pp. 923–924).
- **Buffer management:** log records may be buffered but must obey the **write-ahead logging (WAL)** rule. Most systems use **steal** and **no-force** policies; checkpoints can be **fuzzy** (pp. 926–930).
- **Loss of non-volatile storage** is handled with periodic **archival dumps** plus redo from the log; **remote backup systems** provide high availability with **one-safe, two-very-safe and two-safe** commit (pp. 930–935).
- **Early lock release** (for B+-trees and similar structures) needs **logical undo** with operation-begin/operation-end records (pp. 935–941). **ARIES** adds LSNs, PageLSNs, a DirtyPageTable, physiological redo, CLRs and fuzzy checkpoints, with **analysis, redo and undo passes** (pp. 941–947). Section 19.10 covers main-memory databases (pp. 947–948).

## Section by section

### Chapter introduction

- Failures arise from disk crash, power outage, software error, fire in the machine room, even sabotage. Information may be lost, so the system must act **in advance** to preserve atomicity and durability (Chapter 17) (p. 907).
- The recovery scheme must also support **high availability**: the database should be usable for a very high percentage of time, including across machine failure and planned shutdowns. It must keep a backup copy synchronized with the primary so processing can continue on the backup (p. 907).

### 19.1 Failure Classification

- **Transaction failure** has two causes (p. 907):
  - **Logical error**: the transaction cannot continue because of an internal condition such as bad input, data not found, overflow or resource limit exceeded.
  - **System error**: the system has entered an undesirable state (e.g., deadlock), so the transaction cannot continue. It can be reexecuted later.
- **System crash**: a hardware malfunction or a bug in the database software or OS causes loss of volatile storage and halts transaction processing. Non-volatile storage stays intact (p. 908).
- **Fail-stop assumption**: hardware errors and software bugs bring the system to a halt but do not corrupt non-volatile storage. It is reasonable because well-designed systems have many internal hardware and software checks that halt the system on error (p. 908).
- **Disk failure**: a block loses its content through a head crash or a failure during data transfer. Copies on other disks, or archival backups on tertiary media such as DVD or tape, are used to recover (p. 908).
- **Recovery algorithms** have two parts (p. 908):
  1. Actions during normal transaction processing to ensure enough information exists for recovery.
  2. Actions after a failure to restore the database to a state that ensures consistency, atomicity and durability.

### 19.2 Storage

- Section 17.3 identified three storage categories: **volatile**, **non-volatile** and **stable**. Stable storage, or more accurately an approximation of it, is critical to recovery algorithms (p. 908).

**19.2.1 Stable-Storage Implementation**

- Replicate the information on several non-volatile media (usually disks) with **independent failure modes**, and update it in a controlled way so a failure during transfer cannot damage it (p. 909).
- RAID guarantees that the failure of a single disk, even during transfer, loses no data. The **mirrored disk** is the simplest and fastest form. RAID cannot guard against fire or flooding; off-site tape backups can, but lose updates since the tapes were last carried off-site. More secure systems write each stable block to a **remote site** over the network as well as locally (Section 19.7) (p. 909).
- A block transfer can end in **successful completion**, **partial failure** (destination block has incorrect information) or **total failure** (failure early enough that the destination block remains intact) (p. 909).
- The system keeps **two physical blocks per logical block** (both local for mirrored disks; one local, one remote for remote backup). Output proceeds (p. 909):
  1. Write the information onto the first physical block.
  2. When that completes successfully, write the same information onto the second physical block.
  3. The output is complete only after the second write completes successfully.
- **Recovery of a block pair** (p. 910): if both copies are the same and have no detectable error (errors such as partial writes are detected with a **checksum** per block), do nothing. If one has an error, replace it with the other. If both are error-free but differ, copy either one over the other. Either way a write to stable storage **succeeds completely or results in no change**.
- Comparing every pair is expensive. Tracking in-progress block writes in a small amount of **non-volatile RAM** means only those blocks need comparing on recovery (p. 910).
- The procedure extends to more copies, but two copies are usually a reasonable simulation of stable storage (p. 910).

**19.2.2 Data Access**

- The database resides permanently on non-volatile storage and only parts of it are in memory. (Main-memory databases still keep a copy on non-volatile storage.) It is partitioned into fixed-length **blocks**, the units of transfer. The book assumes **no data item spans two or more blocks** (p. 910).
- **Physical blocks** are on disk; **buffer blocks** reside temporarily in main memory in the **disk buffer** (p. 910).
- `input(B)` transfers physical block B to main memory; `output(B)` transfers buffer block B to disk and replaces the physical block (pp. 910–911; Figure 19.1).
- Each transaction Ti has a **private work area**, created at initiation and removed at commit or abort; its copy of X is written **xi** (p. 911).
  - `read(X)` assigns X to xi: (a) if block BX is not in memory, issue `input(BX)`; (b) assign the value of X from the buffer block to xi.
  - `write(X)` assigns xi to X in the buffer block: (a) if BX is not in memory, issue `input(BX)`; (b) assign xi to X in buffer BX.
- Neither operation requires a transfer **from** memory **to** disk (p. 911). A buffer block is written out when the buffer manager needs the space or the system wants the change reflected on disk. Issuing `output(B)` is a **force-output** (pp. 911–912).
- `write(X)` must come after the final write to xi. `output(BX)` need not follow `write(X)` immediately because BX may hold other items still in use. If the system crashes after `write(X)` but before `output(BX)`, the new value is lost; extra actions ensure committed updates survive (p. 912).

### 19.3 Recovery and Atomicity

- Example: Ti transfers $50 from A ($1000) to B ($2000). A crash after `output(BA)` but before `output(BB)` leaves A = $950, B = $2000 on disk, violating atomicity. Examining the database cannot tell which blocks had been output (p. 912).
- To achieve atomicity, first output to stable storage **information describing the modifications**, without modifying the database itself, and also store the **old value** of each updated item in case the transaction aborts (pp. 912–913).
- The most common technique is **log-based recovery**. **Shadow copying** is used by text editors but not by database systems (Note 19.1) (p. 913).

**19.3.1 Log Records**

- The **log** is a sequence of log records recording all update activity (p. 913). An **update log record** has four fields (p. 913):
  - **Transaction identifier** of the transaction that performed the write.
  - **Data-item identifier**, typically the disk location: block identifier plus offset within the block.
  - **Old value**, before the write.
  - **New value**, after the write.
- Written `<Ti, Xj, V1, V2>`: Ti wrote Xj, which had V1 before and V2 after. Other records: `<Ti start>`, `<Ti commit>`, `<Ti abort>` (p. 913).
- The log record for a write **must be created and added to the log before the database is modified**. Then the modification may be output, and it can be undone using the old-value field (p. 913).
- The log must reside in **stable storage**. For now every log record is assumed to be written to the end of the stable log as soon as it is created (relaxed in Section 19.5). The log can grow very large; Section 19.3.6 shows when it is safe to erase it (pp. 913–914).

**Note 19.1 — Shadow copies and shadow paging** (p. 914)

- A transaction makes a complete copy of the database and updates only the new copy; the original is the **shadow copy**. Abort deletes the new copy. A pointer **db-pointer** on disk identifies the current copy.
- Commit: ask the OS to write all pages of the new copy to disk (Unix `fsync`), then update db-pointer to the new copy, then delete the old copy. The transaction is committed when the updated db-pointer is written to disk.
- This depends on the db-pointer write being **atomic**; disks update a block or sector atomically, so db-pointer is stored at the beginning of a block.
- Used by text editors (save = commit, quit without saving = abort). Copying a large database is too expensive. **Shadow paging** copies only the page table and updated pages; the new page table points to original pages that were not updated, and commit atomically updates the page-table pointer. It does not work well with concurrent transactions and is not widely used in databases.

**19.3.2 Database Modification**

- A transaction modifies a data item in three steps: compute in its private memory; modify the data block in the disk buffer; the system executes `output` to write the block to disk (p. 915).
- A transaction **modifies the database** if it updates a disk buffer or the disk; private-memory updates do not count (p. 915).
- **Deferred-modification technique**: the transaction does not modify the database until it has committed. Overhead: local copies of all updated items, and reads of an updated item must use the local copy (p. 915).
- **Immediate-modification technique**: database modifications occur while the transaction is still active (p. 915).
- The chapter's algorithms support immediate modification and also work, unoptimized, with deferred modification (p. 915).
- A recovery algorithm must handle (p. 915): a committed transaction whose modifications are only in the disk buffer, and an active transaction that modified the database and must abort after a failure.
- Because every modification is preceded by a log record holding old and new values (pp. 915–916):
  - **undo** using a log record sets the item to the **old value**;
  - **redo** using a log record sets the item to the **new value**.

**19.3.3 Concurrency Control and Recovery**

- If T2 may modify X after T1 did but before T1 commits, undoing T1 by restoring X's old value would also undo T2. Recovery algorithms therefore usually require that **once a transaction modifies an item, no other transaction may modify it until the first commits or aborts** (p. 916).
- **Strict two-phase locking** ensures this (exclusive locks held until commit). Snapshot isolation and validation also take exclusive locks at validation and hold them until commit, so they satisfy it too. Section 19.8 relaxes it (p. 916).
- Deferred modification fits snapshot isolation and validation naturally; some snapshot-isolation implementations use immediate modification with a logical snapshot on demand (a copy with concurrent updates rolled back). Immediate modification fits 2PL, but deferred can also be used with 2PL (p. 916).

**19.3.4 Transaction Commit**

- A transaction **has committed when its commit log record, the last log record of the transaction, has been output to stable storage**; all earlier records are already there. If the crash happens before `<Ti commit>` reaches stable storage, Ti is rolled back. **Output of the block containing the commit record is the single atomic action that commits the transaction** (made atomic by the techniques of 19.2.1, footnote 1) (p. 917).
- Data blocks modified by the transaction need not be output at commit; they can be output later (Section 19.5.2) (p. 917).

**19.3.5 Using the Log to Redo and Undo Transactions**

- T0 transfers $50 from A to B; T1 withdraws $100 from C. The log is Figure 19.2 and one possible output order is Figure 19.3 (pp. 917–918; see Highlights). Footnote 2: that order is impossible with deferred modification, since T0 and T1 modify the database before committing (p. 917).
- **redo(Ti)** sets all items updated by Ti to the new values. Order matters: applying updates to an item in a different order leaves it wrong. Most algorithms, including 19.4, do not redo per transaction but make **a single forward scan**, redoing each record as encountered. This preserves order and reads the log only once (p. 918).
- **undo(Ti)** restores old values. In the 19.4 scheme it also writes **redo-only log records** for the updates it performs (no old value needed; the "old value" is the one written by the rolled-back transaction and the "new value" is the restored original). Order matters here too. When undo completes it writes `<Ti abort>` (pp. 918–919).
- undo(Ti) runs **only once** per transaction, so every transaction eventually has a commit or an abort record (p. 919).
- After a crash (p. 919):
  - **Undo** Ti if the log contains `<Ti start>` but neither `<Ti commit>` nor `<Ti abort>`.
  - **Redo** Ti if the log contains `<Ti start>` and either `<Ti commit>` or `<Ti abort>`. Redoing an aborted Ti replays the redo-only records of its undo, so the result is to undo Ti. This slight redundancy simplifies the algorithm and speeds up recovery.
- The three crash cases of Figure 19.4 are in the Highlights (pp. 919–920).

**19.3.6 Checkpoints**

- Without checkpoints the entire log must be searched, which is slow, and most transactions to be redone have already written their updates, so redo wastes time (p. 920).
- The simple scheme (a) permits no updates during the checkpoint and (b) outputs all modified buffer blocks. Steps (pp. 920–921):
  1. Output onto stable storage all log records in main memory.
  2. Output to disk all modified buffer blocks.
  3. Output onto stable storage a log record `<checkpoint L>`, where **L is the list of transactions active at the time of the checkpoint**.
- A transaction whose commit or abort record precedes the checkpoint needs no redo (p. 921).
- After a crash, search the log backward for the last `<checkpoint L>`. Let **T** = transactions in L plus all that started after the checkpoint. Undo every Tk in T with no commit/abort record; redo every Tk in T with a commit or abort record. Only the log from the last checkpoint on must be examined (p. 921).
- Example: of {T0, T1, …, T100}, the checkpoint took place during T67 and T69, while T68 and all lower-numbered transactions completed before it. Only T67, T69, …, T100 are considered: redo if completed (committed or aborted), undo otherwise (p. 921).
- Records before the earliest `<Ti start>` among transactions in L are not needed once the checkpoint completes and may be erased (pp. 921–922).
- Halting updates during a checkpoint is bothersome; a **fuzzy checkpoint** lets transactions update while buffer blocks are written out (Section 19.5.4). Section 19.9 gives a checkpoint that does not even output all modified blocks (p. 922).

### 19.4 Recovery Algorithm

- The algorithm requires that an item updated by an uncommitted transaction cannot be modified by any other transaction until the first commits or aborts (Section 19.3.3) (p. 922).

**19.4.1 Transaction Rollback**

- Rollback of Ti during normal operation (p. 922):
  1. Scan the log backward. For each `<Ti, Xj, V1, V2>`: (a) write V1 to Xj; (b) write a **redo-only** record `<Ti, Xj, V1>`. These are sometimes called **compensation log records**; they need no undo information because an undo is never undone.
  2. On finding `<Ti start>`, stop the scan and write `<Ti abort>`.
- Every update performed by or on behalf of the transaction, including restorations of old values, is now in the log (p. 922).

**19.4.2 Recovery After a System Crash**

- **Redo phase**: replay updates of **all** transactions by scanning **forward from the last checkpoint**, including transactions rolled back before the crash and those not committed at the crash. It also finds the incomplete transactions (p. 923):
  - a. undo-list := L from `<checkpoint L>`.
  - b. For `<Ti, Xj, V1, V2>` or redo-only `<Ti, Xj, V2>`, redo: write V2 to Xj.
  - c. On `<Ti start>`, add Ti to undo-list.
  - d. On `<Ti abort>` or `<Ti commit>`, remove Ti from undo-list.
  - At the end, undo-list holds all transactions that neither committed nor completed rollback.
- **Undo phase**: roll back every transaction in undo-list by scanning **backward from the end** (p. 923):
  - a. For a log record of a transaction in undo-list, perform undo actions exactly as in rollback of a failed transaction.
  - b. On `<Ti start>` for Ti in undo-list, write `<Ti abort>` and remove Ti.
  - c. Stop when undo-list is empty.
- Then normal processing resumes (p. 924).
- The redo phase repeats all update actions after the checkpoint whose records reached the stable log, in the original order, including those of incomplete transactions and of rollbacks. This is **repeating history**; it may look wasteful but simplifies recovery (p. 924). Figure 19.5 is traced in the Highlights (pp. 924–925).

**19.4.3 Optimizing Commit Processing**

- Commit requires forcing the log, and a separate flush per transaction is costly. **Group commit** waits until several transactions have completed, or a period has passed since one completed, and commits the group together. Log blocks hold records of several transactions, so there are fewer outputs per committed transaction (p. 925).
- Numbers (p. 925): on hard disk a block write takes about **5–10 ms**, so without group commit at most **100–200** commits per second; with 10 transactions per block, **1000–2000** per second. On flash a write takes about **100 µs**, giving **10,000** per second without and **100,000** with group commit. On flash it also reduces rewrites of the same page and hence expensive erase operations.
- Group commit slightly delays commit; at low commit rates it may not pay off, at high rates the overall delay is actually reduced (p. 925).
- Programmers can help: a bulk load doing one insert per transaction, each waiting for the previous one, gets no benefit from group commit and may be slowed down. Doing a **batch of inserts as a single transaction** writes their log records together in one page (p. 925).

### 19.5 Buffer Management

**19.5.1 Log-Record Buffering**

- Outputting each log record when created is costly: output is in blocks, a log record is much smaller than a block, and a stable-storage output may involve several physical outputs. So records go into a **log buffer** in main memory and several are output together. The order on stable storage must be **exactly** the order written to the buffer (p. 926).
- Additional requirements because buffered records can be lost (p. 926):
  - Ti enters the commit state after `<Ti commit>` has been output to stable storage.
  - Before `<Ti commit>` is output, all log records of Ti must have been output.
  - Before a block of data in main memory is output to the database, all log records pertaining to data in that block must have been output. This is the **write-ahead logging (WAL) rule**. Strictly, WAL requires only the **undo** information to be on stable storage; redo information may be written later, which matters where undo and redo are in separate records.
- Outputting log records earlier than necessary causes no problem, so the system writes whole blocks of log records, or a partially full block if there are not enough (pp. 926–927). Writing the buffered log to disk is a **log force** (p. 927).

**19.5.2 Database Buffering**

- If a modified block B1 must be evicted to bring in B2, B1 must be output first; this resembles OS virtual memory (p. 927).
- **Force policy**: force-output all modified blocks at commit. **No-force policy**: commit even if some modified blocks are not yet written. All algorithms in the chapter work with no-force; it gives faster commit and lets updates accumulate on a block. Most systems use **no-force** (p. 927).
- **No-steal policy**: blocks modified by an active transaction are not written to disk. **Steal policy**: modified blocks may be written even if the modifying transactions have not all committed. With WAL, all the chapter's algorithms work with steal. No-steal fails for transactions with many updates (the buffer fills with unevictable pages), so most systems use **steal** (pp. 927–928).
- WAL example and block-output locking protocol: see Highlights (pp. 927–928).
- Locks on buffer blocks are unrelated to concurrency-control locks; releasing them non-two-phase does not affect serializability. Such short-duration locks are **latches** (p. 928).
- Exclusive locks on all buffer blocks and on the log can also enforce "no updates during a checkpoint"; they are released after the checkpoint (p. 928).
- A background process cycles through the buffer writing modified blocks, minimizing **dirty blocks** (modified in the buffer but not yet output). Fewer blocks must be output at a checkpoint, and a non-dirty block is likely available for eviction (pp. 928–929).

**19.5.3 Operating System Role in Buffer Management**

- **Approach 1**: the DBMS reserves part of main memory as a buffer it manages itself. Drawback: inflexible memory use; the buffer must be small enough for other applications, and neither side can use the other's unused memory (p. 929).
- **Approach 2**: the DBMS implements its buffer in OS virtual memory. Ideally the OS would ask the DBMS to force-output blocks (so WAL holds), but almost all OSs keep full control and write pages to **swap space**. The DBMS must still manage transfers between database files and the buffer, and a block may be output **twice** (once by the OS to swap, once by the DBMS) with **one extra input** from swap (p. 929).
- One approach must be chosen unless the OS supports database logging requirements (p. 930).

**19.5.4 Fuzzy Checkpointing**

- The 19.3.6 checkpoint suspends updates and may take long with a large buffer. A **fuzzy checkpoint** lets updates resume once the checkpoint record is written, **before** modified buffer blocks are output (p. 930).
- A crash may leave a checkpoint incomplete. The position of the last **completed** checkpoint record is kept at a fixed disk location, **last-checkpoint**. Before writing the checkpoint record, the system lists all modified buffer blocks; last-checkpoint is updated only after all blocks in that list are output (p. 930).
- A block still must not be updated while being output, and WAL must be followed so (undo) log records for a block are on stable storage first (p. 930).

### 19.6 Failure with Loss of Non-Volatile Storage

- Rare but must be handled (discussion limited to disk). Periodically **dump** the whole database to stable storage, say once per day, e.g., to magnetic tapes. On loss of blocks, restore the latest dump and use the log to reach the most recent consistent state (p. 930).
- Dump with no active transactions (pp. 930–931):
  1. Output all log records in main memory onto stable storage.
  2. Output all buffer blocks onto the disk.
  3. Copy the contents of the database to stable storage.
  4. Output a log record `<dump>` onto stable storage.
- Steps 1, 2 and 4 match the checkpoint steps. Recovery restores the most recent dump and **redoes** all actions since it; **no undo** is needed. For a partial failure (a few blocks), only those blocks are restored and redone (p. 931).
- A dump is an **archival dump** (dumps can be archived to examine old states). An **SQL dump** writes DDL and insert statements and is useful for migrating to another instance or software version with a different physical layout (p. 931).
- The simple dump is costly (entire database copied; processing halted). **Fuzzy dump** schemes allow transactions to be active during the dump (p. 931).

### 19.7 High Availability Using Remote Backup Systems

- Centralized or client–server systems are vulnerable to fire, flood or earthquake. **High availability** means the unusable time is extremely short. Processing runs at the **primary site**; a **remote backup site** (or **secondary site**) holds a replica kept synchronized by **sending all log records** from the primary. It must be physically separate, e.g., in a different state; footnote 3: a different seismic zone (pp. 931–932; Figure 19.6).
- On primary failure the backup first performs recovery with its (perhaps outdated) data and the received log, using standard algorithms with minor changes, then processes transactions. Availability improves because recovery is possible even if all primary data are lost (p. 932).
- Design issues (pp. 932–934):
  - **Detection of failure**: communication-line failure can fool the backup. Use several links with independent failure modes (independent network connections, perhaps a modem over a telephone line), backed up by operators on the telephone.
  - **Transfer of control**: the backup becomes the new primary, manually or automatically. Queries are redirected by assigning the old primary's IP address to the new primary, or through a **high availability proxy** (possibly several). When the old primary recovers it applies the backup's log and acts as backup, or takes over again when the new primary "pretends to have failed".
  - **Time to recover**: the backup periodically processes redo records and checkpoints so old log can be deleted. In a **hot-spare** configuration it applies redo records continuously and, on failure, only rolls back incomplete transactions.
  - **Time to commit**: durability requires the log records to reach the backup before commit, which delays commit. Degrees of durability: **one-safe**, **two-very-safe**, **two-safe** (see Highlights).
- Most systems support replication to a backup, hot spares and quick switchover, and some allow several backups (local for machine failure, remote for disasters). Backups can run **read-only** queries, with snapshot isolation so updates are never blocked (p. 934).
- Remote backup also exists at file-system (NFS/NAS) and disk (SAN) level, but replication must keep the **WAL rule**: if the database forces a block and then performs other updates, the block must be forced at the backup before later updates are applied there (p. 934).
- Alternatives: a **distributed database** with replicated data (Chapter 23) gives higher availability but is more complex and expensive. Applications run on multiple load-balanced application servers that share session information, so a server failure does not force a new login (pp. 934–935).

### 19.8 Early Lock Release and Logical Undo Operations

- With the B+-tree concurrency-control algorithm of Section 18.10.2, locks are released early. T1 inserts (V1, R1) into a node, then T2 inserts (V2, R2) into the same node, moving (V1, R1), before T1 completes. Restoring the node's old contents would undo T2's insert, so the only way to undo T1 is to **execute a delete** (p. 935). Footnote 4: an entry is a key plus record identifier, or key plus record at the leaf level of a B+-tree file organization.

**19.8.1 Logical Operations**

- Operations that release locks early and need logical undo are **logical operations**. Early release matters for indices and other heavily used system structures: those tracking a relation's blocks, free space in a block, and free blocks in the database (p. 935).
- Conflict serializability extends to operations: two B+-tree inserts with different keys do not conflict even on overlapping parts of a page; insert and delete conflict with other inserts, deletes and reads on the same key (p. 935).
- Operations take **lower-level locks** (e.g., a short-term page lock) released on completion, while the transaction keeps **higher-level locks** on the key values in a two-phase manner (pp. 935–936).
- Once lower-level locks are released, undo must be a compensating operation, a **logical undo operation**. Lower-level locks must suffice for a later logical undo (Section 19.8.4) (p. 936).

**19.8.2 Logical Undo Log Records**

- Before an operation modifies an index, the transaction writes `<Ti, Oj, operation-begin>` (Oj a unique operation id; footnote 5: the position of this record can serve as the id). During the operation, normal update records with old and new values are written (needed if rollback happens before the operation completes). At the end it writes `<Ti, Oj, operation-end, U>`, where **U is undo information**, e.g., "delete this entry from this B+-tree" (p. 936).
- **Logical logging** records operations; **physical logging** records old/new values in **physical log records** (p. 936).
- Logical logging is used **only for undo**; **redo is exclusively physical**. After a crash, structures such as B+-trees may be inconsistent, and logical redo or undo requires an **operation consistent** state with no partial effects. Physical redo plus physical undo bring the parts accessed by a logical undo into an operation-consistent state first (pp. 936–937).
- An operation is **idempotent** if executing it several times gives the same result as once. Inserting into a B+-tree may not be idempotent; a physical log record is idempotent (p. 937).

**19.8.3 Transaction Rollback with Logical Undo**

- Rollback scans backward and processes Ti's records as follows (pp. 937–938):
  1. Physical log records are handled as before (except those skipped below). **Incomplete** logical operations are undone using their physical log records.
  2. On `<Ti, Oj, operation-end, U>`: (a) roll back the operation using U, logging its updates just like normal updates (physical undo information, not redo-only records); at the end write `<Ti, Oj, operation-abort>` instead of an operation-end record; (b) skip all records of Ti until `<Ti, Oj, operation-begin>`, then continue normally.
  3. On `<Ti, Oj, operation-abort>`, skip all preceding records (including Oj's operation-end) until `<Ti, Oj, operation-begin>`. This only happens if the transaction had been partly rolled back earlier; since logical operations may not be idempotent, a logical undo must not be performed twice.
  4. On `<Ti start>`, rollback is complete; add `<Ti abort>`.
- Physical undo information is logged during logical undo because a crash may interrupt it; restart recovery then undoes the partial undo physically and performs the logical undo again. Skipping physical records after an operation-end prevents stale old values from being used (p. 937).
- If a crash occurs during a logical operation, its operation-end is missing and its physical records roll it back (p. 938).
- Figure 19.7 (rollback) and Figure 19.8 (crash recovery) are traced in the Highlights (pp. 938–940).

**19.8.4 Concurrency Issues in Logical Undo**

- If the logical undo of T1's completed O1 could conflict at the data-item level with T2's incomplete O2, and neither committed before the crash, physical undo of O2 (with records before and after O1's operation-end) may overwrite O1's logical undo with old values. This cannot happen if O1 holds all lower-level locks needed for its logical undo (p. 940).
- If both the operation and its logical undo access a single page (**physiological operations**, Section 19.9), the requirement is easily met; otherwise it depends on the operation, e.g., B+-tree updates might take a short-term lock on the root. **Multilevel recovery** relaxes the requirement (pp. 940–941).

### 19.9 ARIES

- ARIES is the state of the art. The algorithms of 19.4 and 19.8 are simplified models of it. ARIES reduces recovery time and checkpoint overhead, avoids redoing many already-applied operations and logs less, at the price of complexity (p. 941).
- Four major differences (p. 941):
  1. Uses a **log sequence number (LSN)** per log record and stores LSNs in pages to show which operations have been applied.
  2. Supports **physiological redo**: the page is identified physically, but the operation may be logical within the page. Deleting a record from a slotted page (Section 13.2.2) shifts other records; physical logging would log all shifted bytes, physiological logging just logs the deletion.
  3. Uses a **dirty page table** to minimize unnecessary redos.
  4. Uses **fuzzy checkpointing** that records only dirty-page information and does not write dirty pages at checkpoint time; it flushes them continuously in the background.

**19.9.1 Data Structures**

- **LSN**: unique, increasing in log order, and usable to locate the record on disk: the log is split into numbered **log files**, and the LSN is a file number plus offset (p. 942).
- **PageLSN**: each update on a page stores its log record's LSN in the page. During redo, records with LSN ≤ PageLSN are not executed on that page. PageLSN ensures **idempotence** for physiological redo (p. 942).
- Pages must not be flushed while an update is in progress; ARIES uses **latches** on buffer pages and releases them only after the update is done and its log record written (p. 942).
- **PrevLSN**: LSN of the transaction's previous log record, so its records can be fetched backward (p. 942).
- **Compensation log records (CLRs)**: redo-only records written during rollback; they also play the role of operation-abort records. A CLR's **UndoNextLSN** gives the LSN of the next record to undo, skipping already rolled-back records (p. 942).
- **DirtyPageTable**: pages updated in the buffer, each with PageLSN and **RecLSN**. RecLSN is set to the current end of log when the page enters the table (first modification in the buffer); the page leaves the table when flushed (p. 942).
- **Checkpoint log record**: the DirtyPageTable plus the list of active transactions with each one's **LastLSN**. A fixed disk position notes the LSN of the last complete checkpoint record (p. 943).
- Figure 19.9 is reproduced under Illustrations. The last record that updated page 4894 is 7567. RecLSN is the end of log when the page was added and is ≥ the page's PageLSN on stable storage (pp. 943–944).

**19.9.2 Recovery Algorithm**

- Three passes (p. 944): **analysis** (which transactions to undo, which pages were dirty at the crash, the LSN where redo starts), **redo** (repeats history from that point), **undo** (rolls back incomplete transactions).
- **19.9.2.1 Analysis pass** (p. 944): find the last complete checkpoint, read its DirtyPageTable, set **RedoLSN** = minimum RecLSN in it (or the checkpoint's LSN if no dirty pages). Set undo-list to the checkpoint's transactions with their last LSNs. Scan forward: add transactions not in undo-list, delete those whose end record is found, track each transaction's last record, and add newly updated pages to DirtyPageTable with RecLSN = that record's LSN.
- **19.9.2.2 Redo pass** (pp. 944–945): scan forward from RedoLSN. For each update record: skip it if the page is **not in DirtyPageTable** or the record's LSN is **less than the page's RecLSN**; otherwise fetch the page and redo the record if **PageLSN < LSN**. If the first test is negative the page need not even be fetched. Non-idempotent physiological records must not be redone if already reflected.
- **19.9.2.3 Undo pass and transaction rollback** (p. 945): one backward scan over records of transactions in undo-list, starting from each one's last LSN. Each undone update produces a **physiological CLR** with UndoNextLSN = the update's PrevLSN. A CLR's UndoNextLSN tells the next record to undo; for other records PrevLSN does. The next record processed is the **maximum** next-LSN across all transactions in undo-list.
- Figure 19.10 example is traced in the Highlights (pp. 945–946).

**19.9.3 Other Features**

- **Nested top actions**: operations not undone even on rollback, e.g., allocating a page to a relation (others may have stored records there). Implemented with a dummy CLR whose UndoNextLSN skips the operation's records (p. 946).
- **Recovery independence**: some pages can be recovered and used while others are still being recovered; failed disk pages can be recovered without stopping processing on others (pp. 946–947).
- **Savepoints**: partial rollback to a savepoint, useful for deadlock handling (roll back far enough to release needed locks, then restart from there) and for handling some errors (p. 947).
- **Fine-grained locking**: works with index concurrency control allowing tuple-level locks on indices (p. 947).
- **Recovery optimizations**: prefetching pages listed in DirtyPageTable during redo; **out-of-order redo** postponed until a page is fetched while other records are processed (p. 947).

### 19.10 Recovery in Main-Memory Databases

- Memory contents are lost on failure and shutdown, so data must also be on persistent storage. Traditional algorithms apply: log to stable storage, reload from disk on recovery and apply the log, still write modified blocks and checkpoint to bound log replay (p. 947).
- Optimizations (pp. 947–948):
  - Indices can be rebuilt quickly, so many systems do **no redo logging for index updates**. Undo logging for abort is still needed but can be kept in memory, not written to stable storage.
  - Several systems do **redo-only logging**, with periodic checkpoints that either keep uncommitted data off disk or avoid in-place updates by keeping multiple record versions. Recovery reloads the checkpoint and redoes. Versions from uncommitted transactions are garbage collected eventually.
  - Fast recovery is crucial, so recovery runs **in parallel on multiple cores**, with data and log partitioned so each core recovers one partition.
- **Note 19.2 — Non-volatile RAM** (p. 948): **storage class memory (SCM)** offers word-level access with RAM-like latency and bandwidth, survives power failure like flash, and lies between RAM and flash in capacity and cost. Specialized recovery can avoid redo logging but may use undo logging for aborts; atomic updates to NVRAM must be considered.

### 19.11 Summary

- Systems fail (disk crash, power failure, software error) and transactions fail (integrity violation, deadlock). The recovery scheme detects failures and restores a prior state (pp. 948–949).
- Volatile data are lost on a crash, non-volatile data occasionally (disk crash), stable data never. Online stable storage is approximated with mirrored disks or RAID; offline with multiple tape copies in a secure location (p. 949).
- The log is in stable storage; a transaction commits when its commit record is output. Old values serve rollback, new values serve redo. With **deferred modification, log records do not need old values** (p. 949).
- Checkpoints reduce log search and redo. Modern algorithms **repeat history** in the redo pass, then undo incomplete transactions in reverse order, writing redo-only records and an abort record (pp. 949–950).
- Main memory holds a log buffer, a database buffer and a **system buffer** (system object code and transactions' local work areas). Log records must reach stable storage before `<Ti commit>` and before a data block containing their data is output (p. 950).
- Remote backups give high availability; early lock release needs logical undo with higher-level locks retained; periodic dumps handle loss of non-volatile storage; ARIES uses LSNs, continuous page flushing and logical undo (pp. 950–951).

## Key terms

| Term | Meaning |
|---|---|
| Recovery scheme | Part of the DBMS that restores the database to the consistent state that existed before a failure (p. 907) |
| High availability | The database is usable for a very high percentage of time (p. 907) |
| Logical error / system error | The two causes of transaction failure: internal condition (bad input, overflow, …) vs. undesirable system state such as deadlock (p. 907) |
| Fail-stop assumption | Hardware errors and software bugs halt the system without corrupting non-volatile storage (p. 908) |
| Recovery algorithm | Normal-processing actions that record enough information plus post-failure actions that restore consistency, atomicity and durability (p. 908) |
| Stable storage | Approximated by replicating information on non-volatile media with independent failure modes and controlled updates (pp. 908–909) |
| Partial / total failure | Transfer failure leaving the destination block incorrect / intact (p. 909) |
| Physical block / buffer block | Block on disk / block temporarily in main memory (p. 910) |
| Disk buffer | Memory area where buffer blocks reside (p. 910) |
| input(B) / output(B) | Transfer physical block B to memory / buffer block B to disk (pp. 910–911) |
| read(X) / write(X) | Move X between the buffer block and the transaction's local variable xi (p. 911) |
| Force-output | Issuing output(B) for buffer B (p. 912) |
| Log | Sequence of log records recording all update activity (p. 913) |
| Update log record | `<Ti, Xj, V1, V2>`: transaction, data-item identifier, old value, new value (p. 913) |
| Shadow copy / shadow paging | Update a complete copy and switch db-pointer atomically / copy only page table and updated pages (p. 914) |
| Deferred modification | Transaction does not modify the database until it has committed (p. 915) |
| Immediate modification | Database modifications occur while the transaction is still active (p. 915) |
| Undo / redo (of a log record) | Set the item to the old / new value in the record (p. 916) |
| Committed (log-based) | Commit log record has been output to stable storage (p. 917) |
| Redo-only log record | `<Ti, Xj, V>` written during undo; no old value needed (pp. 918, 922) |
| Compensation log record | Another name for the redo-only records written during rollback (p. 922) |
| Checkpoint | `<checkpoint L>` written after flushing log records and modified blocks; L = active transactions (pp. 920–921) |
| Undo-list | Transactions to roll back, built during the redo phase (p. 923) |
| Repeating history | Redo phase replays all logged updates after the checkpoint in original order, including incomplete and rolled-back transactions (p. 924) |
| Group commit | Commit several waiting transactions with one log write (p. 925) |
| Log buffer | Main-memory buffer collecting log records before output (p. 926) |
| Write-ahead logging (WAL) rule | All log records for data in a block are on stable storage before the block is output; strictly only undo information (p. 926) |
| Log force | Writing the buffered log to disk (p. 927) |
| Force / no-force policy | Modified blocks are / need not be output at commit (p. 927) |
| Steal / no-steal policy | Blocks modified by uncommitted transactions may / may not be written to disk (p. 927) |
| Latch | Short-duration lock, e.g., on a buffer block, unrelated to concurrency control (p. 928) |
| Dirty block | Modified in the buffer but not yet output (p. 928) |
| Swap space | Disk space the OS uses for virtual-memory pages not in main memory (p. 929) |
| Fuzzy checkpoint | Checkpoint during which transactions may update while blocks are written (pp. 922, 930) |
| last-checkpoint | Fixed disk location holding the position of the last completed checkpoint record (p. 930) |
| Archival dump | Copy of the database contents to stable storage, with a `<dump>` record (p. 931) |
| SQL dump | DDL and insert statements that re-create the database (p. 931) |
| Fuzzy dump | Dump that allows active transactions (p. 931) |
| Primary / remote backup (secondary) site | Site doing processing / site holding a synchronized replica fed by log records (p. 931) |
| Hot spare | Backup that applies redo records continuously for near-instant takeover (p. 933) |
| One-safe / two-very-safe / two-safe | Durability degrees for commit with a remote backup (pp. 933–934) |
| Logical operation | Operation that releases locks early and needs logical undo, e.g., B+-tree insert (p. 935) |
| Logical undo operation | Compensating operation used once lower-level locks are released (p. 936) |
| Logical / physical logging | Logging operations with undo information U / logging old and new values (p. 936) |
| Operation consistent | Database state with no partial effects of any operation (p. 936) |
| Idempotent | Executing several times gives the same result as once (p. 937) |
| Physiological operation / redo | Page identified physically, operation logical within the page (pp. 940–941) |
| LSN | Log sequence number; file number plus offset (p. 942) |
| PageLSN | LSN of the last log record applied to the page (p. 942) |
| PrevLSN | LSN of the transaction's previous log record (p. 942) |
| CLR / UndoNextLSN | ARIES compensation log record / its pointer to the next record to undo (p. 942) |
| DirtyPageTable / RecLSN | Pages updated in the buffer / end of log when the page entered the table (p. 942) |
| LastLSN | LSN of a transaction's last log record, stored in the checkpoint (p. 943) |
| RedoLSN | Minimum RecLSN in the checkpoint's DirtyPageTable; where redo starts (p. 944) |
| Nested top action | Operation that is not undone on rollback, implemented with a dummy CLR (p. 946) |
| Storage class memory (SCM) | Word-addressable non-volatile RAM (p. 948) |

## Highlights — must know

### Undo and redo rules after a crash (p. 919)

| Log contains | Action |
|---|---|
| `<Ti start>`, no `<Ti commit>`, no `<Ti abort>` | **undo(Ti)** |
| `<Ti start>` and `<Ti commit>` | **redo(Ti)** |
| `<Ti start>` and `<Ti abort>` | **redo(Ti)** (replays the redo-only records of its undo, so the net effect is undo) |

With a checkpoint, apply the rules only to T = transactions in L plus those started after `<checkpoint L>` (p. 921).

### Bank example, T0 and T1 (pp. 916–920)

```
T0: read(A);              T1: read(C);
    A := A - 50;              C := C - 100;
    write(A);                 write(C).
    read(B);
    B := B + 50;
    write(B).
```

Initial values A = 1000, B = 2000, C = 700. Figure 19.2 (log) and Figure 19.3 (one possible output order):

```
Figure 19.2                    Figure 19.3
                               Log                    Database
<T0 start>                     <T0 start>
<T0, A, 1000, 950>             <T0, A, 1000, 950>
<T0, B, 2000, 2050>            <T0, B, 2000, 2050>
<T0 commit>                                           A = 950
<T1 start>                                            B = 2050
<T1, C, 700, 600>              <T0 commit>
<T1 commit>                    <T1 start>
                               <T1, C, 700, 600>
                                                      C = 600
                               <T1 commit>
```

Figure 19.4, the same log at three crash times:

```
(a)                      (b)                      (c)
<T0 start>               <T0 start>               <T0 start>
<T0, A, 1000, 950>       <T0, A, 1000, 950>       <T0, A, 1000, 950>
<T0, B, 2000, 2050>      <T0, B, 2000, 2050>      <T0, B, 2000, 2050>
                         <T0 commit>              <T0 commit>
                         <T1 start>               <T1 start>
                         <T1, C, 700, 600>        <T1, C, 700, 600>
                                                  <T1 commit>
```

| Case | Crash just after | Recovery actions | Result A, B, C |
|---|---|---|---|
| (a) | log record for `write(B)` of T0 | undo(T0) | 1000, 2000 (C unchanged) |
| (b) | log record for `write(C)` of T1 | undo(T1), redo(T0) | 950, 2050, 700 |
| (c) | `<T1 commit>` | redo(T0), redo(T1) | 950, 2050, 600 |

### Checkpoint procedure (simple, non-fuzzy) (pp. 920–921)

```
1. Output onto stable storage all log records currently in main memory.
2. Output to the disk all modified buffer blocks.
3. Output onto stable storage a log record <checkpoint L>
   (L = transactions active at the time of the checkpoint).
No updates (buffer writes or log records) while the checkpoint is in progress.
```

### Transaction rollback (normal operation) (p. 922)

```
scan the log backward:
  for each <Ti, Xj, V1, V2>:
      write V1 to Xj
      append redo-only record <Ti, Xj, V1>
  on <Ti start>:
      stop; append <Ti abort>
```

### Recovery after a crash (pp. 923–924)

```
REDO PHASE (forward from the last <checkpoint L>)
  undo-list := L
  <Ti, Xj, V1, V2> or <Ti, Xj, V2>   -> write V2 to Xj
  <Ti start>                          -> add Ti to undo-list
  <Ti commit> or <Ti abort>           -> remove Ti from undo-list

UNDO PHASE (backward from the end of the log)
  record of Ti in undo-list           -> undo as in rollback
                                         (write V1, log <Ti, Xj, V1>)
  <Ti start> for Ti in undo-list      -> log <Ti abort>, remove Ti
  stop when undo-list is empty
```

### Figure 19.5 traced (pp. 924–925)

Before the crash T1 committed and T0 was completely rolled back. The checkpoint lists {T0, T1}.

```
Beginning of log (older)
<T0 start>
<T0, B, 2000, 2050>
<T1 start>
<checkpoint {T0, T1}>          <- redo pass starts here
<T1, C, 700, 600>
<T1 commit>
<T2 start>
<T2, A, 500, 400>
<T0, B, 2000>                  (T0 rollback during normal operation)
<T0 abort>                     <- end of log at crash
<T2, A, 500>                   } log records added
<T2 abort>                     } during recovery (newer)
```

| Step | Record | undo-list after |
|---|---|---|
| Redo starts | `<checkpoint {T0, T1}>` | {T0, T1} |
| Redo | `<T1, C, 700, 600>`: C := 600 | {T0, T1} |
| Redo | `<T1 commit>` | {T0} |
| Redo | `<T2 start>` | {T0, T2} |
| Redo | `<T2, A, 500, 400>`: A := 400 | {T0, T2} |
| Redo | `<T0, B, 2000>`: B := 2000 | {T0, T2} |
| Redo | `<T0 abort>` | {T2} |
| Undo | `<T2, A, 500, 400>` found going backward: A := 500, log `<T2, A, 500>` | {T2} |
| Undo | `<T2 start>` found: log `<T2 abort>` | {} → recovery complete |

### Buffering rules and WAL (p. 926)

1. Ti enters the commit state after `<Ti commit>` has been output to stable storage.
2. Before `<Ti commit>` is output, all log records of Ti must have been output.
3. **WAL**: before a block of data in main memory is output to the database, all log records pertaining to data in that block must have been output (strictly, only the undo information).

WAL example (pp. 927–928): the log holds `<T0 start>`, `<T0, A, 1000, 950>`. T0 issues `read(B)`, memory is full and A's block is evicted. Without WAL a crash would leave A = 950, B = 2000, C = 700, an inconsistent state. WAL forces `<T0, A, 1000, 950>` to stable storage first, so recovery can restore consistency.

Block output protocol (p. 928):

```
writer:  X-lock the block -> update the item -> release the lock immediately
output of block B1:
  1. obtain an exclusive lock on B1 (no write in progress)
  2. output log records until all records pertaining to B1 are stable
  3. output B1 to disk
  4. release the lock once the output has completed
```

### Buffer policies (pp. 927–928)

| Policy | Meaning | Chapter's algorithms | Most systems |
|---|---|---|---|
| Force | Output all modified blocks at commit | — | — |
| No-force | Commit with modified blocks still in buffer | work correctly | **used** |
| No-steal | Never write blocks of active transactions | fails for large update transactions | — |
| Steal | May write uncommitted changes (with WAL) | work correctly | **used** |

### Group commit numbers (p. 925)

| Log device | Block write | Commits/s without group commit | With 10 transactions per block |
|---|---|---|---|
| Hard disk | 5–10 ms | 100–200 | 1000–2000 |
| Flash | ~100 µs | 10,000 | 100,000 |

### Remote backup: degrees of durability (pp. 933–934)

| Scheme | Commits when commit record is stable at | Drawback |
|---|---|---|
| One-safe | primary | committed updates may not reach the backup before takeover; may look lost and conflict with later backup updates, needing human intervention |
| Two-very-safe | primary **and** backup | no processing if either site is down; availability lower than single-site, though data loss is much less likely |
| Two-safe | both if both are active; primary only if only primary is active | slower commit than one-safe; benefits generally outweigh the cost |

### Dump and recovery from loss of non-volatile storage (pp. 930–931)

```
1. Output all log records in main memory onto stable storage.
2. Output all buffer blocks onto the disk.
3. Copy the contents of the database to stable storage.
4. Output a log record <dump> onto stable storage.
Recovery: restore the most recent dump, redo all actions since it. No undo.
```

### Logical undo: rollback with Figure 19.7 (pp. 938–939)

Records exactly as printed. The figure prints `<T0, O2, operation-begin>` although the matching operation-end is `<T1, O2, …>` and the text attributes O2 to T1, so the begin record is presumably T1's. It also prints `<T0, abort>` and `<T1, commit>` with commas.

```
<T0 start>
<T0, B, 2000, 2050>
<T0, O1, operation-begin>
<T0, C, 700, 600>                    if T0 aborts before O1 ends, undo of C is physical
<T0, O1, operation-end, (C, +100)>   T0 releases lower-level lock; logical undo adds 100 to C
<T1 start>
<T0, O2, operation-begin>            (sic)
<T1, C, 600, 400>                    T1 can update C: T0 released its lower-level lock
<T1, O2, operation-end, (C, +200)>   T1 releases lower-level lock on C
                                     -- T0 decides to abort --
<T0, C, 400, 500>                    logical undo of O1 adds 100 to C (logged physically)
<T0, O1, operation-abort>            O1 undo complete
<T0, B, 2000>                        B was not lock-released early: physical undo
<T0, abort>
<T1, commit>
```

T1's O2 (subtracting 200, C 600 → 400) persists although O1 is undone (p. 939).

### Logical undo: crash recovery with Figure 19.8 (pp. 939–940)

```
<T0 start>
<T0, B, 2000, 2050>
<T0 commit>
<T1 start>
<T1, B, 2050, 2100>
<T1, O4, operation-begin>
<checkpoint {T1}>                    <- redo pass starts
<T1, C, 700, 400>
<T1, O4, operation-end (C, +300)>
<T2 start>
<T2, O5, operation-begin>
<T2, C, 400, 300>                    <- end of log at crash
<T2, C, 400>                         } records added during recovery
<T2 abort>                           }
<T1, C, 400, 700>                    }
<T1, O4, operation-abort>            }
<T1, B, 2050>                        }
<T1 abort>                           }
```

| Undo-pass step (backward) | Action |
|---|---|
| `<T2, C, 400, 300>` | O5 incomplete: physical undo, C := 400, log redo-only `<T2, C, 400>` |
| `<T2, O5, operation-begin>`, `<T2 start>` | add `<T2 abort>`, remove T2 |
| `<T1, O4, operation-end (C, +300)>` | logical undo adds 300 to C, logged physically `<T1, C, 400, 700>`, then `<T1, O4, operation-abort>` |
| `<T1, C, 700, 400>` | skipped (part of completed O4) until O4's operation-begin |
| `<T1, B, 2050, 2100>` | physical undo, log `<T1, B, 2050>` |
| `<T1 start>` | add `<T1 abort>`; undo-list empty, done |

The undo-list is {T1, T2} at the end of the redo pass (p. 939).

### ARIES redo test (pp. 944–945)

```
for each update log record with LSN n on page P, scanning forward from RedoLSN:
  if P not in DirtyPageTable or n < RecLSN(P):  skip (no need to fetch P)
  else fetch P; if PageLSN(P) < n: redo, else skip
```

### ARIES example, Figure 19.10 (pp. 945–946)

```
7562: <T143, 7200.2, 60, 80>
7563: <T145 begin>
7564: <T145, 4894.1, 20, 40>
7565: <T143, 7200.2, 60>             CLR (UndoNextLSN: dashed arrow toward 7562)
7566: <T143 commit>
7567: <T145, 4894.1, 40, 60>
7568: checkpoint
        Txn   lastLSN                PageID PageLSN RecLSN
        T145  7567                   4894   7567    7564
                                     7200   7565    7565
7569: <T146 begin>
7570: <T146, 2390.4, 50, 90>
7571: <T146 commit>                  <- end of log at crash
```

- **Analysis** starts at 7568 (the last-checkpoint pointer). RedoLSN = min(7564, 7565) = **7564**, which is earlier than the checkpoint because ARIES checkpoints do not flush pages. DirtyPageTable at the end: **4894, 7200** (from the checkpoint) and **2390** (added by 7570). T146 ends with a commit, so undo-list = **{T145}** (p. 945).
- **Redo** starts at 7564 and redoes records whose pages are in DirtyPageTable, subject to the PageLSN test (p. 945).
- **Undo** handles only T145: start at its LastLSN 7567 and go backward until its start record at 7563 (the text says `<T145 start>`; the figure prints `<T145 begin>`) (p. 946).

## Illustrations

Figure 19.1, block storage operations (p. 911):

```
   main memory                       disk
  +-------------+   input(A)     +-------------+
  |             | <------------- |     A       |
  |     B       | -------------> |     B       |
  +-------------+   output(B)    +-------------+
```

Data movement between the transaction's work area, the buffer and the disk (pp. 910–911):

```
 work area of Ti        disk buffer (buffer blocks)        disk (physical blocks)
 +---------+  write(X)  +-----------+    output(BX)      +-----------+
 |  xi     | ---------> |  BX: X    | -----------------> |  BX       |
 |         | <--------- |           | <----------------- |           |
 +---------+  read(X)   +-----------+    input(BX)       +-----------+
```

Stable-storage output with two physical copies (pp. 909–910):

```
write copy 1 --ok--> write copy 2 --ok--> output complete
on recovery, per block pair:
  equal, no error         -> nothing
  one has error (checksum)-> overwrite it with the other
  both fine, different    -> copy either one over the other
```

Figure 19.6, remote backup architecture (p. 932):

```
+-----------+        log records        +-----------+
|  primary  | ======== network =======> |  backup   |
|   (DB)    |                           |   (DB)    |
+-----------+                           +-----------+
```

Figure 19.9, ARIES data structures (p. 943). The log is shown newest on top. The buffer copy of page 7200 and the stable copy of page 9923 have no PageLSN in the extracted figure, so they are left blank here.

```
DATABASE BUFFER                          DIRTY PAGE TABLE
+-----------+ +-----------+              PageID  PageLSN  RecLSN
| 7567      | | 2345      |              4894    7567     7564
| Page 4894 | | Page 9923 |              7200    7565     7565
+-----------+ +-----------+
+-----------+                            LOG BUFFER (PrevLSN, UndoNextLSN not shown)
| Page 7200 |                            7567: <T145, 4894.1, 40, 60>
+-----------+                            7566: <T143, commit>
- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
STABLE DATA                              STABLE LOG
+-----------+ +-----------+              7565: <T143, 7200.2, 60, 80>
| 4566      | | 4404      |              7564: <T145, 4894.1, 20, 40>
| Page 4894 | | Page 7200 |              7563: <T145 begin>
+-----------+ +-----------+
+-----------+
| Page 9923 |
+-----------+
```

Page 4894: buffer PageLSN 7567 > stable PageLSN 4566, and RecLSN 7564 ≥ 4566 (pp. 943–944).

ARIES passes over the Figure 19.10 log (p. 946):

```
LSN:   7562  7563  7564  7565  7566  7567  7568  7569  7570  7571 (crash)
                                             |------ analysis ------->
                   |---------------- redo -------------------------->
             <----------- undo (T145 only: 7567 -> 7564 -> 7563) ----
```

ARIES undo order across transactions (p. 945):

```
next record to process = max over Ti in undo-list of next(Ti)
  next(Ti) = UndoNextLSN   if the last record seen for Ti is a CLR
           = PrevLSN       otherwise
each undone update -> CLR with UndoNextLSN = PrevLSN of that update
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 19 | Elmasri & Navathe Ch 22 |
|---|---|---|
| Failure types | Transaction (logical/system error), system crash with fail-stop assumption, disk failure (19.1) | Catastrophic vs noncatastrophic (22.1.1); failure types in Ch 20 |
| Log record notation | `<Ti start>`, `<Ti, Xj, V1, V2>`, `<Ti commit>`, `<Ti abort>`, redo-only `<Ti, Xj, V>` | `[start_transaction, T]`, `[write_item, T, X, old, new]`, `[commit, T]`; BFIM/AFIM, UNDO-type and REDO-type entries (22.1.2–22.1.3) |
| Deferred update | "Deferred modification"; the chapter's algorithm is built for immediate modification and merely also works with deferred; old values then unnecessary (19.3.2, 19.11) | "Deferred update", **NO-UNDO/REDO**, algorithm RDU_M with no-steal (22.2) |
| Immediate update | "Immediate modification"; one algorithm (redo phase then undo phase) | **UNDO/REDO** (steal/no-force, RIU_M) and **UNDO/NO-REDO** (steal/force) (22.3) |
| Steal/force | Defined in 19.5.2; most systems steal + no-force | Same terms in 22.1.3, mapped explicitly to which of UNDO/REDO is needed |
| WAL | Three log-buffering rules; WAL strictly needs only undo info (19.5.1) | Two-rule WAL protocol for UNDO/REDO (22.1.3) |
| Redo of aborted transactions | Redone (repeating history) even in the simple algorithm of 19.4 | RIU_M redoes committed and undoes active transactions; repeating history appears with ARIES (22.5) |
| Checkpoints | `<checkpoint L>`; fuzzy checkpoint with last-checkpoint pointer (19.3.6, 19.5.4) | `[checkpoint, list]`; fuzzy with begin_checkpoint/end_checkpoint and a pointer file (22.1.4) |
| Cascading rollback | Avoided by requiring strict-2PL-like locking (19.3.3) | Discussed with the Figure 22.1 example (22.1.5) |
| Shadow paging | Short Note 19.1; not widely used | Full section 22.4 (NO-UNDO/NO-REDO) |
| ARIES | LSN, PageLSN, PrevLSN, CLR with UndoNextLSN, DirtyPageTable with RecLSN, LastLSN in checkpoint, physiological redo, nested top actions, savepoints (19.9) | LSN, Transaction Table, Dirty Page Table, begin/end checkpoint, three principles, Figure 22.5 example (22.5) |
| Archival backup | Archival dump, `<dump>` record, SQL dump, fuzzy dump (19.6) | Database and log backup to tape, log backed up more often (22.7) |
| Only in Silberschatz | Stable-storage implementation, group commit, OS buffer role, remote backup and one/two-safe commit, logical undo with operation-begin/end, main-memory recovery and NVRAM | — |
| Only in Elmasri | — | Multidatabase recovery with two-phase commit (22.6; Silberschatz covers 2PC with distributed transactions), actions that do not affect the database (22.1.6) |

The ARIES redo skip tests agree: Elmasri skips if the DPT entry's LSN > N or N < LSN(P); Silberschatz skips if LSN < RecLSN or PageLSN ≥ LSN. Elmasri's REDO starting point "smallest LSN in the Dirty Page Table" is Silberschatz's RedoLSN.

## Common pitfalls

- **Commit is a log event, not a data write.** Ti is committed when `<Ti commit>` is on stable storage; its data blocks may be output later under no-force (p. 917).
- **Aborted transactions are redone.** If `<Ti abort>` is in the log, redo replays the redo-only records of its undo, so the net effect is undo (p. 919).
- **undo-list starts from L, not empty.** Then add on `<Ti start>` and remove on commit or abort during the forward redo scan (p. 923).
- **Redo is forward, undo is backward.** Redo scans forward from the last checkpoint; undo scans backward from the end of the log (p. 923).
- **Steal needs undo, no-force needs redo.** WAL makes steal safe; the log's new values make no-force safe (pp. 926–927).
- **WAL is about the order of log versus data block,** not about forcing data at commit. Strictly only undo information must precede the block (p. 926).
- **Latches are not locks.** Buffer-block latches are short and released non-two-phase without affecting serializability (p. 928).
- **Redo-only / compensation records are never undone** (p. 922). In the logical-undo scheme, however, updates done during a logical undo are logged with physical undo information, so a crash during the undo can be handled (p. 937).
- **Logical logging is undo-only.** Redo stays physical (19.8) or physiological (ARIES), because logical operations need an operation-consistent state (pp. 936, 941).
- **ARIES redo may start before the checkpoint.** RedoLSN is the minimum RecLSN, and ARIES does not flush pages at checkpoints (p. 945).
- **The PageLSN test is "redo only if PageLSN < LSN".** Physiological records are not idempotent, so applying one twice corrupts the page (pp. 942, 945).
- **Two-very-safe lowers availability.** It refuses commits if either site is down; two-safe falls back to primary-only commit (pp. 933–934).
- **Recovery from a dump uses only redo** (p. 931).
- **Fuzzy checkpoints update last-checkpoint late,** only after all listed modified blocks are output (p. 930).

## Self-check

1. State the fail-stop assumption and why the book considers it reasonable.
2. When exactly is a transaction committed in log-based recovery, and which single action commits it?
3. In the T0/T1 example (A = 1000, B = 2000, C = 700), what are the recovery actions and final values if the crash occurs just after the log record for `write(C)`?
4. Why does the algorithm redo a transaction whose log contains `<Ti abort>`?
5. Trace the undo-list through the redo phase of Figure 19.5. What is undone in the undo phase and what is logged?
6. State the three log-buffering rules, including WAL. What does WAL strictly require?
7. Why do most systems use steal and no-force, and what does each imply for recovery?
8. Compare one-safe, two-very-safe and two-safe commit.
9. Why can a B+-tree insert not be undone physically once lower-level locks are released, and how does rollback treat `<Ti, Oj, operation-end, U>`?
10. In Figure 19.10, what are RedoLSN, the final DirtyPageTable and the undo-list after the ARIES analysis pass, and why is RedoLSN before the checkpoint?

<details><summary>Answers</summary>

1. Hardware errors and software bugs bring the system to a halt but do not corrupt non-volatile storage. It is reasonable because well-designed systems have many internal hardware and software checks that halt the system on error (p. 908).
2. When its commit log record, the last log record of the transaction, has been output to stable storage. Output of the block containing that record is the single atomic action that commits it (p. 917).
3. Log (b): undo(T1), since `<T1 start>` has no commit or abort, and redo(T0), since T0 has start and commit. Final A = 950, B = 2050, C = 700 (pp. 919–920).
4. If `<Ti abort>` is in the log, so are the redo-only records written by its undo. Replaying them in order ends with Ti's modifications undone. This slight redundancy simplifies the algorithm and speeds recovery (p. 919).
5. {T0, T1} at the checkpoint → `<T1 commit>` gives {T0} → `<T2 start>` gives {T0, T2} → `<T0 abort>` gives {T2}. The undo phase finds `<T2, A, 500, 400>`, restores A to 500 and logs `<T2, A, 500>`; at `<T2 start>` it logs `<T2 abort>` and stops (pp. 924–925).
6. Ti commits after `<Ti commit>` is stable; all of Ti's records are stable before `<Ti commit>`; all records pertaining to a data block are stable before that block is output (WAL). Strictly WAL needs only the undo information to be stable; redo information may come later (p. 926).
7. No-force gives faster commit and lets updates accumulate on a block; it requires redo. No-steal fails for transactions with many updates because the buffer fills with unevictable pages; steal requires undo and WAL. The chapter's algorithms work with both (pp. 927–928).
8. One-safe commits when the commit record is stable at the primary; updates may be lost at takeover. Two-very-safe waits for primary and backup; no processing if either is down. Two-safe acts like two-very-safe when both are up and like one-safe when only the primary is up, giving better availability without lost transactions, at a slower commit than one-safe (pp. 933–934).
9. Another transaction may have changed the same node (e.g., inserted (V2, R2), moving (V1, R1)), so restoring old contents would undo its work. Rollback instead applies the undo information U (e.g., a delete), logging its updates physically, writes `<Ti, Oj, operation-abort>` and skips Ti's records until `<Ti, Oj, operation-begin>` (pp. 935, 937).
10. RedoLSN = 7564 (minimum of RecLSNs 7564 and 7565). DirtyPageTable = {4894, 7200, 2390}, with 2390 added by LSN 7570. Undo-list = {T145}. RedoLSN precedes the checkpoint (7568) because ARIES checkpointing does not flush modified pages to stable storage (p. 945).

</details>
