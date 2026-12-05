# Chapter 22 — Database Recovery Techniques

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 9: Transaction Processing, Concurrency Control, and Recovery · pp. 813–840
> **IV1351 relevance:** Supports Lecture 6 (Transactions): how atomicity and durability are implemented (logging, WAL, checkpoints, ARIES).

## At a glance

- Recovery restores the database to the most recent consistent state before a failure, using information about changes kept in the system log (p. 814). Its main goal is to guarantee the atomicity of transactions (p. 833).
- Two main policies for noncatastrophic failure: deferred update (NO-UNDO/REDO) and immediate update (UNDO/REDO or UNDO/NO-REDO). Shadow paging is NO-UNDO/NO-REDO (pp. 814–815, 827).
- Write-ahead logging (WAL) plus the steal/no-steal and force/no-force buffer policies decide whether UNDO and/or REDO are needed. Typical systems use steal/no-force, which means UNDO/REDO (p. 817).
- Checkpoints (and fuzzy checkpoints) limit how far back in the log recovery has to go (pp. 818–819).
- ARIES is a practical steal/no-force algorithm with three phases: analysis, REDO (repeating history) and UNDO (with compensation log records) (pp. 827–831).
- Multidatabase transactions use two-phase commit. Catastrophic failures (disk crashes) are handled by backing up the database and, more often, the log (pp. 831–833).

## Section by section

### 22.1 Recovery Concepts

#### 22.1.1 Recovery Outline and Categorization of Recovery Algorithms

- Recovery restores the most recent consistent state before the failure, using change information kept in the system log (p. 814).
- Catastrophic failure (for example a disk crash): restore a past backup copy from archival storage (typically tape), then reconstruct a more current state by redoing the operations of committed transactions from the backed-up log, up to the time of failure (p. 814).
- Noncatastrophic failure (database on disk not physically damaged): identify changes that may cause inconsistency. Uncommitted transactions that wrote to disk are undone. Committed transactions whose writes have not reached disk may need to be redone. Only the online log on disk is needed, not an archival copy (p. 814).
- Deferred update: the database on disk is not physically updated until after commit. Updates are kept in the local workspace or DBMS cache and recorded persistently in the log before commit. No UNDO, possibly REDO, so it is called NO-UNDO/REDO (pp. 814–815).
- Immediate update: the database may be updated on disk before commit, but the operations must first be force-written to the log. A failed transaction must be rolled back (undone). In the general case both undo and redo are needed (UNDO/REDO), which is used most often in practice. If all updates must be on disk before commit, only undo is needed (UNDO/NO-REDO) (p. 815).
- UNDO and REDO must be idempotent: executing them several times has the same effect as executing them once. The whole recovery process should be idempotent, since the system may crash during recovery and the next attempt may repeat operations (p. 815).

#### 22.1.2 Caching (Buffering) of Disk Blocks

- Disk pages are cached in main memory buffers (the DBMS cache) and updated there before being written back. Although traditionally an OS function, the DBMS handles it by calling low-level OS routines because it matters so much for recovery (p. 815).
- A cache directory, for example entries of <Disk_page_address, Buffer_location, ...>, tracks which items are in the buffers. On a miss, the page is read from disk, possibly after replacing (flushing) another buffer (pp. 815–816).
- Dirty bit: set to 0 when the page is read in and to 1 as soon as the buffer is modified. A buffer is written back on flush only if its dirty bit is 1. The directory can also record the ids of the transactions that modified the buffer (p. 816).
- Pin-unpin bit: a page is pinned (1) if it cannot be written back to disk yet, for example until the transactions that changed it have committed (p. 816).
- In-place updating writes the buffer back to the same original disk location, overwriting old values, so there is a single copy of each block. It is used in most systems in practice (p. 816).
- Shadowing writes an updated buffer to a different disk location, so multiple versions are kept. Not typically used in practice (p. 816).
- Before image (BFIM) is the old value of an item; after image (AFIM) is the new value. With shadowing both can be kept on disk, so a log is not strictly necessary (p. 816).

#### 22.1.3 Write-Ahead Logging, Steal/No-Steal, and Force/No-Force

- With in-place updating a log is required. The BFIM must be recorded in a log entry and that entry flushed to disk before the BFIM is overwritten by the AFIM on disk. This is write-ahead logging, needed to make UNDO possible (p. 816).
- A REDO-type log entry holds the AFIM; an UNDO-type entry holds the BFIM. In an UNDO/REDO algorithm both are in one entry. When cascading rollback is possible, read_item entries count as UNDO-type entries (p. 817).
- The DBMS cache holds data, index and log file blocks. The log is a sequential, append-only file, and the cache typically holds its last n blocks. Under WAL, the log buffers holding the records for a data block update must be written to disk before the data block itself (p. 817).
- No-steal: a page updated by a transaction cannot be written to disk before the transaction commits (pinned). Steal: it may be written before commit, typically when the buffer manager needs a frame for another transaction. No-steal means UNDO is never needed (p. 817).
- Force: all pages updated by a transaction are written to disk before it commits. No-force: they need not be. Force means REDO is never needed (p. 817).
- Deferred update follows no-steal. Typical systems use steal/no-force (UNDO/REDO) (p. 817).
- The WAL protocol for an UNDO/REDO algorithm has two rules, given in the Highlights below (p. 818).
- The recovery subsystem may keep lists of active transactions and of committed and aborted transactions since the last checkpoint to make recovery more efficient (p. 818).

#### 22.1.4 Checkpoints in the System Log and Fuzzy Checkpointing

- A [checkpoint, list of active transactions] record is written periodically when the system writes all modified DBMS buffers to disk. Transactions whose [commit, T] entry is before the checkpoint never need their writes redone after a crash (p. 818).
- The interval is a system parameter: every m minutes, or every t committed transactions since the last checkpoint (p. 818).
- Steps: suspend transactions, force-write modified buffers, write and force-write the [checkpoint] record, resume (pp. 818–819).
- The checkpoint record may also include, for each active transaction, the addresses of its first and last log records, to make rollback easier (p. 819).
- Fuzzy checkpointing avoids the delay of step 1: processing resumes after a [begin_checkpoint] record is written, and an [end_checkpoint, ...] record is written when step 2 finishes. Until then, a pointer in a file on disk keeps pointing to the previous, still valid, checkpoint (p. 819).

#### 22.1.5 Transaction Rollback and Cascading Rollback

- A transaction that fails after updating the database but before commit must be rolled back. Its on-disk changes are restored to their BFIMs using undo-type log entries (p. 819).
- Cascading rollback: if T is rolled back, any S that read an item written by T must also be rolled back, then any R that read from S, and so on. It can occur when schedules are recoverable but not strict or cascadeless (p. 819).
- Cascading rollback is complex and time-consuming, so almost all recovery mechanisms are designed so that it is never required (p. 819).
- Only write_item operations are undone. read_item entries are logged only to detect cascading rollback. Since practical methods guarantee cascadeless or strict schedules, reads need not be logged at all (p. 821).
- Figure 22.1 gives the worked example (see Highlights) (pp. 819–821).

#### 22.1.6 Transaction Actions That Do Not Affect the Database

- Some actions, such as generating and printing messages or reports, do not affect the database. If the transaction fails, the user should not act on such reports (p. 821).
- Reports should be produced only after the commit point. A common approach is to issue the commands as batch jobs that run only after commit and are cancelled if the transaction fails (p. 821).

### 22.2 NO-UNDO/REDO Recovery Based on Deferred Update

- All actual updates to the database on disk are postponed until the transaction completes successfully and reaches its commit point. Updates live only in the log and cache buffers until then (p. 821).
- Only REDO-type log entries (AFIM) are needed. Practical only for short transactions that change few items; otherwise the pinned buffers can exhaust buffer space (pp. 821–822).
- Protocol: (1) a transaction cannot change the database on disk until it commits, so its changed buffers are pinned (no-steal); (2) it does not reach its commit point until all its REDO-type log entries are in the log and the log buffer is force-written to disk. Rule 2 restates WAL (p. 822).
- With strict two-phase locking and checkpoints, the procedure RDU_M applies (p. 822; see Highlights).
- Optimisation: redo only the last update of each item, scanning from the end of the log and keeping a list of redone items (p. 823).
- An aborted transaction (for example by deadlock detection) is simply resubmitted (p. 823).
- Drawbacks: limited concurrency, because write-locked items stay locked until commit, and possibly excessive buffer space. Benefit: operations never need to be undone, because nothing reaches disk before commit and no transaction reads uncommitted data, so there is no cascading rollback (p. 823).

### 22.3 Recovery Techniques Based on Immediate Update

- The database on disk can be updated immediately, without waiting for commit. Not every update has to go to disk early; some just may (pp. 823–824).
- UNDO-type entries (BFIM) must be logged, and a steal strategy is used (p. 824).
- UNDO/NO-REDO: all updates are on disk before commit, so committed transactions never need REDO. Uses steal/force (pp. 824–825).
- UNDO/REDO: a transaction may commit before all its changes are written. Uses steal/no-force; the most complex technique but the most commonly used in practice (p. 825).
- RIU_M (Recovery using Immediate Updates in a Multiuser environment) assumes checkpoints and strict schedules, for example from strict 2PL. Deadlocks can still force abort and UNDO (p. 825; see Highlights).
- Efficiency: REDO only the last update of each item (scan backward). Undo each item at most once by applying the earliest UNDO first, scanning forward from the beginning of the log and keeping a list of undone items (pp. 825–826).

### 22.4 Shadow Paging

- No log is needed in a single-user environment. In a multiuser environment a log may be needed for concurrency control (p. 826).
- The database is n fixed-size pages, and a directory of n entries points to them. When a transaction starts, the current directory is copied into a shadow directory, which is saved on disk and never modified during the transaction (p. 826).
- A write_item creates a new copy of the page in a previously unused block. The current directory points to the new block, the shadow directory still points to the old one (p. 826).
- Recovery: free the modified pages, discard the current directory and reinstate the shadow directory. Commit means discarding the previous shadow directory. It is NO-UNDO/NO-REDO (p. 827).
- Disadvantages: updated pages change location, which makes clustering hard; writing large directories at commit is costly; old pages need garbage collection; switching between current and shadow directories must be atomic. With concurrent transactions, logs and checkpoints must still be added (p. 827).

### 22.5 The ARIES Recovery Algorithm

- Used in many IBM relational products. Steal/no-force, based on three concepts: write-ahead logging, repeating history during redo, and logging changes during undo (p. 827).
- Three steps: analysis, REDO, UNDO. The REDO phase also redoes updates of transactions that did not commit (p. 827).
- Uses the log, the Transaction Table, the Dirty Page Table and checkpointing. The tables are written to the log at checkpoints (p. 828).
- The full mechanics and the Figure 22.5 example are in the Highlights below (pp. 828–831).

### 22.6 Recovery in Multidatabase Systems

- A multidatabase transaction accesses several databases, possibly on different kinds of DBMS (relational, object-oriented, hierarchical, network), each with its own recovery technique and transaction manager. This resembles distributed DBMSs (p. 831).
- Atomicity needs a two-level mechanism: a global recovery manager (coordinator) plus the local recovery managers. The coordinator usually runs the two-phase commit protocol (p. 831; see Highlights).

### 22.7 Database Backup and Recovery from Catastrophic Failures

- The earlier techniques assume the log (or shadow directory) survives on disk. Catastrophic failures such as disk crashes need a database backup: the whole database and the log are periodically copied to cheap offline storage such as tape (p. 832).
- Critical data (banking, insurance, stock market) is backed up in full and moved to physically separate safe locations, such as underground vaults. 9/11 (2001) and Hurricane Katrina (2005) raised awareness of disaster recovery (p. 832).
- The log is much smaller than the database, so it is backed up more often. A new log is started after each database backup (pp. 832–833).
- To recover: reload the latest database backup from tape, then redo all committed transactions recorded in the backed-up log (p. 833).

### 22.8 Summary

- Recovery exists to guarantee atomicity: a failed transaction must leave no lasting effect (p. 833).
- Concepts covered: caching, in-place updating vs shadowing, BFIM/AFIM, UNDO vs REDO, steal/no-steal, force/no-force, checkpointing and WAL (p. 833).
- Algorithms: deferred update (NO-UNDO/REDO, may need too much buffer space), immediate update (UNDO/REDO, plus the UNDO/NO-REDO variant), shadow paging (NO-UNDO/NO-REDO), ARIES, two-phase commit for multidatabases, and backups for catastrophic failure. The log can be backed up more often than the database (p. 833).

## Key terms

| Term | Meaning |
|---|---|
| Recovery | Restoring the database to the most recent consistent state before a failure, using the system log (p. 814) |
| Catastrophic failure | Extensive damage such as a disk crash; handled by restoring a backup and redoing committed work from the backed-up log (pp. 814, 832) |
| Deferred update (NO-UNDO/REDO) | No physical update of the database on disk until after commit; only REDO may be needed (pp. 814–815) |
| Immediate update | The database on disk may be updated before commit, after logging by force-write; requires UNDO (p. 815) |
| UNDO/REDO | Immediate update where commit may precede writing all changes to disk; needs both operations; steal/no-force; most used in practice (pp. 815, 825) |
| UNDO/NO-REDO | Immediate update where all updates are on disk before commit; steal/force (pp. 815, 824–825) |
| Undo | Restore an item to its BFIM from the log (p. 825) |
| Redo | Set an item to its AFIM (new_value) from the log (p. 822) |
| Idempotent | Executing an operation many times has the same effect as once; required of UNDO, REDO and recovery as a whole (p. 815) |
| DBMS cache / buffers | Main memory buffers, controlled by the DBMS, holding data, index and log blocks, tracked by a cache directory (pp. 815, 817) |
| Dirty bit | Set to 1 when a buffer is modified; only dirty buffers are written back on flush (p. 816) |
| Pin-unpin bit | Pinned (1) means the page cannot be written back to disk yet (p. 816) |
| In-place updating | Write the buffer back to its original location, overwriting old values; used in most systems (p. 816) |
| Shadowing | Write the updated buffer to a different location, keeping multiple versions (p. 816) |
| Before image (BFIM) | Value of an item before the update; stored in UNDO-type log entries (pp. 816–817) |
| After image (AFIM) | Value of an item after the update; stored in REDO-type log entries (pp. 816–817) |
| Write-ahead logging (WAL) | The log record (BFIM) is flushed to disk before the AFIM overwrites the item on disk; all log records are forced before commit completes (pp. 816, 818) |
| Steal / no-steal | Whether an updated page may (steal) or may not (no-steal) be written to disk before its transaction commits (p. 817) |
| Force / no-force | Whether all updated pages are (force) or need not be (no-force) written to disk before commit (p. 817) |
| Checkpoint | Log record written after all modified buffers are force-written to disk; includes the list of active transactions (p. 818) |
| Fuzzy checkpointing | Resume processing after [begin_checkpoint]; write [end_checkpoint] when flushing is done; a pointer keeps the previous checkpoint valid meanwhile (p. 819) |
| Transaction rollback | Undoing the disk changes of a failed, uncommitted transaction using its undo-type log entries (p. 819) |
| Cascading rollback | Rolling back transactions that read values written by a rolled-back transaction, recursively (p. 819) |
| RDU_M | Recovery using Deferred Update in a Multiuser environment (NO-UNDO/REDO with checkpoints) (p. 822) |
| RIU_M | Recovery using Immediate Updates in a Multiuser environment (UNDO/REDO with checkpoints) (p. 825) |
| Shadow paging | Current and shadow page directories; recovery reinstates the shadow directory; NO-UNDO/NO-REDO (pp. 826–827) |
| ARIES | Steal/no-force algorithm based on WAL, repeating history during redo and logging during undo (p. 827) |
| Log sequence number (LSN) | Monotonically increasing number giving a log record's address on disk; each page stores the LSN of its latest change (pp. 828–829) |
| Transaction Table | Per active transaction: id, status, LSN of its most recent log record (p. 829) |
| Dirty Page Table | Per dirty page in the cache: page id and the LSN of the earliest update to that page (p. 829) |
| Analysis / REDO / UNDO phases | ARIES phases: rebuild the tables and find the REDO start point; reapply logged changes from LSN M; undo active transactions backward (pp. 827–829) |
| Compensation log record (CLR) | Log record written when an update is undone, so the undo is not repeated (pp. 829–830) |
| Two-phase commit | Coordinator protocol (prepare, then commit or roll back) that makes a multidatabase transaction commit everywhere or nowhere (pp. 831–832) |
| Backup | Periodic copy of the whole database and log to cheap offline storage such as tape (p. 832) |
| Archive / archival storage | Offline large-capacity storage (typically tape) holding backed-up copies of the database and log (pp. 814, 832) |

## Highlights — must know

### Recovery outline and classification (pp. 814–815)

- Catastrophic: restore the backup, then redo committed transactions from the backed-up log.
- Noncatastrophic: use the online log to undo the writes of uncommitted transactions and redo the writes of committed transactions that may not be on disk yet.

| Policy | Disk updated before commit? | UNDO needed? | REDO needed? | Name |
|---|---|---|---|---|
| Deferred update | No | No | Yes | NO-UNDO/REDO |
| Immediate update, general case | Possibly | Yes | Yes | UNDO/REDO (most common) |
| Immediate update, all writes on disk before commit | Yes, all of them | Yes | No | UNDO/NO-REDO |
| Shadow paging | New pages only, old pages kept | No | No | NO-UNDO/NO-REDO |

### Caching (p. 816)

- Dirty bit 0 on read-in, 1 on modification; flush writes the page back only if it is dirty.
- Pin-unpin bit 1 means the page may not be written to disk yet, for example under no-steal.
- In-place updating overwrites the single copy on disk, so a log with BFIMs is required. Shadowing writes elsewhere and keeps both BFIM and AFIM on disk.

### The WAL protocol, stated exactly (p. 818)

For a recovery algorithm that needs both UNDO and REDO:

```
WAL rule 1: The before image of an item cannot be overwritten by its after
            image in the database on disk until all UNDO-type log entries for
            the updating transaction, up to this point, have been
            force-written to disk.

WAL rule 2: The commit operation of a transaction cannot be completed until
            all the REDO-type and UNDO-type log records for that transaction
            have been force-written to disk.
```

- Rule 1 makes UNDO possible; rule 2 makes REDO possible, and so makes the commit durable.
- In buffer terms, the log blocks holding the records for a data block update are written to disk before the data block (p. 817).

### Steal/no-steal and force/no-force (p. 817)

- No-steal means updated pages stay pinned until commit, so UNDO is never needed.
- Force means all updated pages are written before commit, so REDO is never needed.
- Typical systems use steal/no-force (UNDO/REDO):
  - Steal avoids needing a very large buffer space to hold every updated page in memory.
  - No-force lets a committed transaction's updated page stay in the buffer when another transaction needs it. This avoids writing (and possibly re-reading) a heavily updated page many times and can save many disk I/Os (pp. 817–818).

### Checkpoints and fuzzy checkpointing (pp. 818–819)

```
Taking a checkpoint:
  1. Suspend execution of transactions temporarily.
  2. Force-write all main memory buffers that have been modified to disk.
  3. Write a [checkpoint] record to the log, and force-write the log to disk.
  4. Resume executing transactions.
```

- Transactions committed before the checkpoint never need REDO.
- Fuzzy checkpointing: write [begin_checkpoint], resume transactions, flush buffers in the background, then write [end_checkpoint, ...]. A pointer file on disk points to the previous valid checkpoint until step 2 finishes, then switches to the new one.

### Transaction rollback and cascading rollback: Figure 22.1 (pp. 819–821)

Initial values A = 30, B = 15, C = 40, D = 20. The log at the point of the crash:

```
[start_transaction,T3]
[read_item,T3,C]
[write_item,T3,B,15,12]        *   B = 12
[start_transaction,T2]
[read_item,T2,B]                   T2 reads B written by uncommitted T3
[write_item,T2,B,12,18]        **  B = 18
[start_transaction,T1]
[read_item,T1,A]
[read_item,T1,D]
[write_item,T1,D,20,25]            D = 25
[read_item,T2,D]
[write_item,T2,D,25,26]        **  D = 26
[read_item,T3,A]
--- system crash ---
*  T3 is rolled back: it did not reach its commit point.
** T2 is rolled back: it read item B written by T3 (cascading rollback).
```

- Only the write_item operations (marked * and **) are undone. Reads are logged only to detect the cascade.
- In practice the cascade never happens because schedules are strict or cascadeless, so reads need not be logged.
- Actions that do not affect the database, such as reports, run as batch jobs after commit and are cancelled if the transaction fails (p. 821).

### NO-UNDO/REDO with deferred update: RDU_M (pp. 822–823)

Assumes strict 2PL and [checkpoint] entries in the log.

```
Procedure RDU_M (NO-UNDO/REDO with checkpoints)
  Lists: committed transactions since the last checkpoint (commit list)
         active transactions (active list)
  REDO all WRITE operations of the committed transactions from the log,
       in the order in which they were written into the log.
  Active, uncommitted transactions are effectively canceled and must be
       resubmitted.

Procedure REDO(WRITE_OP)
  Examine log entry [write_item, T, X, new_value];
  set X in the database to new_value (the AFIM).
```

- Figure 22.2 timeline: T1 committed before checkpoint t1, so no redo. T2 and T3 committed after t1 and before the crash at t2, so they are redone. T4 and T5 were active at the crash and are ignored, because none of their writes reached disk (no-steal) (p. 822).
- Figure 22.3 example: the log holds only new values, for example [write_item, T4, B, 15]. T1 committed before the checkpoint. T4 commits after it and is redone. T2 and T3 had not committed and are ignored (p. 824).

```
[start_transaction,T1]
[write_item,T1,D,20]
[commit,T1]
[checkpoint]
[start_transaction,T4]
[write_item,T4,B,15]
[write_item,T4,A,20]
[commit,T4]                  -> T4 redone (commit after the checkpoint)
[start_transaction,T2]
[write_item,T2,B,12]
[start_transaction,T3]
[write_item,T3,A,30]
[write_item,T2,D,25]
--- system crash ---         -> T2, T3 ignored (no commit point)
```

- Efficiency: scan from the end of the log and redo only the last update of each item.
- No undo is ever needed, for two reasons: nothing reaches disk before commit, and items stay locked until commit, so there is no cascading rollback.

### UNDO/REDO with immediate update: RIU_M (p. 825)

Assumes checkpoints and strict schedules, for example from strict 2PL.

```
Procedure RIU_M (UNDO/REDO with checkpoints)
  1. Use two lists: committed transactions since the last checkpoint,
     and active transactions.
  2. UNDO all write_item operations of the active (uncommitted)
     transactions, in the REVERSE of the order they were written into the log.
  3. REDO all write_item operations of the committed transactions from
     the log, in the order they were written into the log.

Procedure UNDO(WRITE_OP)
  Examine log entry [write_item, T, X, old_value, new_value];
  set X in the database to old_value (the BFIM).
```

- Efficient REDO: scan backward from the end and redo only the last update of each item, using a redone list.
- Efficient UNDO: scan forward from the beginning and apply the earliest UNDO of each item first, using an undone list, so each item is undone at most once (pp. 825–826).
- UNDO/NO-REDO is the steal/force variant; the book leaves it as an exercise.

### Shadow paging (pp. 826–827)

- At transaction start, copy the current directory into the shadow directory and save it on disk.
- Writes go to new pages; only the current directory is updated.
- Crash: free the new pages, discard the current directory and reinstate the shadow directory.
- Commit: discard the old shadow directory. NO-UNDO/NO-REDO.
- Costs: pages move on disk (bad clustering), writing large directories, garbage collection of old pages, the directory switch must be atomic, and multiuser use still needs logs and checkpoints.

### ARIES in detail (pp. 827–831)

Three principles (p. 827):
- Write-ahead logging.
- Repeating history: REDO retraces all actions before the crash, including those of uncommitted transactions, to reconstruct the exact state at the time of the crash. The active transactions are then undone.
- Logging during undo: CLRs prevent completed undo operations from being repeated if the system crashes during recovery.

Log records and LSNs (pp. 828–829):
- Every log record has a monotonically increasing LSN that indicates its address on disk. Each data page stores the LSN of the latest log record that changed it.
- Log records are written for update (write), commit, abort, undo (a compensation log record) and end (written when a transaction ends by commit or abort).
- Common fields: previous LSN for the transaction (links each transaction's records in reverse order), transaction ID and record type. Update records add page ID, length of the item, offset from the start of the page, BFIM and AFIM.

Tables, maintained by the transaction manager and rebuilt during analysis (p. 829):
- Transaction Table: one entry per active transaction with transaction ID, status and the LSN of its most recent log record.
- Dirty Page Table: one entry per dirty page in the cache with page ID and the LSN of the earliest update to that page.

Checkpointing in ARIES (pp. 828–829):
- Write begin_checkpoint, then end_checkpoint (with the Transaction Table and Dirty Page Table appended to the log), and write the LSN of begin_checkpoint to a special file.
- Fuzzy checkpointing is used, and the cache does not have to be flushed, because the two tables contain what recovery needs.
- If the crash happens during checkpointing, the special file still refers to the previous checkpoint.

The three phases (p. 829):

```
ANALYSIS
  Find the last begin_checkpoint via the special file; scan forward to end of log.
  At end_checkpoint: load the Transaction Table and Dirty Page Table.
  end record for T          -> delete T from the Transaction Table
  other record for T'       -> insert T' if absent; update its last LSN
  change to page P          -> insert P into the Dirty Page Table if absent;
                               update its LSN field
  Result: the information needed for REDO and UNDO is in the tables.

REDO  (repeat history)
  M = smallest LSN in the Dirty Page Table; scan forward from LSN M to end of log.
  For each logged change with LSN N to page P, skip it if:
    - P is not in the Dirty Page Table           (change already on disk), or
    - DPT entry for P has LSN > N                (change already present), or
    - after reading P from disk, N < LSN(P)      (change already applied).
  Otherwise reapply the change.
  Result: the database is in the exact state it was in at the crash.

UNDO
  undo_set = transactions active at the crash (from the Transaction Table).
  Scan backward from the end of the log, undoing their actions in reverse
  order and writing a compensating log record for each undone action,
  until every action of every transaction in undo_set has been undone.
```

- Changes with LSN < M must already be on disk or overwritten in the buffer, otherwise their pages would be in the Dirty Page Table.

The book's example, Figure 22.5 (pp. 830–831). (a) The log at the crash:

```
Lsn  Last_lsn  Tran_id  Type              Page_id
1    0         T1       update            C
2    0         T2       update            B
3    1         T1       commit
4                       begin checkpoint
5                       end checkpoint
6    0         T3       update            A
7    2         T2       update            C
8    7         T2       commit
--- crash ---
```

(b) Tables at the checkpoint and (c) after analysis:

```
(b) TRANSACTION TABLE              DIRTY PAGE TABLE
    Tran_id Last_lsn Status        Page_id Lsn
    T1      3        commit        C       1
    T2      2        in progress   B       2

(c) TRANSACTION TABLE              DIRTY PAGE TABLE
    Tran_id Last_lsn Status        Page_id Lsn
    T1      3        commit        C       1
    T2      8        commit        B       2
    T3      6        in progress   A       6
```

- Analysis starts at the begin_checkpoint record (location 4). Record 6 adds T3 to the Transaction Table and page A to the Dirty Page Table. Record 8 changes T2's status to committed.
- REDO: the smallest LSN in the Dirty Page Table is 1, so REDO starts at record 1. The updates with LSNs {1, 2, 6, 7} (pages C, B, A, C) are not less than the LSNs of those pages in the Dirty Page Table. Those pages are read again and the updates reapplied, assuming the LSNs stored on the pages are smaller.
- UNDO: only T3 is active. UNDO starts at log record 6, the last update of T3, and follows T3's backward chain (here only record 6).

### Two-phase commit for multidatabase recovery (pp. 831–832)

```
Phase 1 (prepare)
  When all participants report their part is done, the coordinator sends
  "prepare for commit". Each participant force-writes all log records and
  local recovery information to disk, then replies "ready to commit" (OK),
  or "cannot commit" (not OK) if the force-write fails or it cannot commit.
  No reply within a timeout interval counts as not OK.

Phase 2 (commit or roll back)
  All OK, and the coordinator's vote OK -> coordinator sends "commit";
    each participant writes [commit] to its log and updates the database
    if needed.
  Any not OK -> coordinator sends "roll back"; each participant undoes
    its local effect using its log.
```

- Net effect: either all participating databases commit or none do.
- A failure during or before phase 1 usually means rollback. A failure during phase 2 means a successful transaction can recover and commit.

### Backup and catastrophic failure (pp. 832–833)

- Periodically copy the whole database and the log to tape or other offline storage, kept in physically separate safe locations.
- Back up the log more often than the database, because it is much smaller. A new log starts after each database backup.
- Recovery: reload the latest database backup, then redo the committed transactions in the backed-up logs.

## Illustrations

Log with a checkpoint and a crash (timeline of Figure 22.2, p. 823), showing what each algorithm does:

```
            checkpoint (t1)                     crash (t2)
                 |                                  |
T1  |-----c      |                                  |
T2  |            |     |-----------------c          |
T3  |      |-----|-------------c                    |
T4  |            |  |---------------------------------X
T5  |            |                      |-----------X
                 |                                  |
c = commit, X = still active at crash

             RDU_M (deferred, NO-UNDO/REDO)   RIU_M (immediate, UNDO/REDO)
T1           nothing (committed before t1)    nothing (committed before t1)
T2, T3       REDO, forward log order          REDO, forward log order
T4, T5       ignored, resubmitted             UNDO, reverse log order
```

The book uses this timeline for RDU_M (p. 822). The RIU_M column applies the RIU_M rules on p. 825 to the same timeline.

Steal/force 2x2 table (rules from p. 817):

```
                  |  FORCE                     |  NO-FORCE
------------------+----------------------------+------------------------------
  NO-STEAL        |  NO-UNDO / NO-REDO         |  NO-UNDO / REDO
                  |                            |  (deferred update, 22.2)
------------------+----------------------------+------------------------------
  STEAL           |  UNDO / NO-REDO            |  UNDO / REDO
                  |  (immediate update, 22.3)  |  (immediate update, 22.3;
                  |                            |   ARIES; typical systems)
------------------+----------------------------+------------------------------
  no-steal => UNDO never needed      force => REDO never needed
```

Shadow paging after a transaction updated pages 2 and 5 (Figure 22.4, p. 826):

```
 Current directory          Database disk blocks         Shadow directory
 (after updating 2, 5)      (pages)                      (not updated)

   1 ------------------->   Page 1   <------------------------ 1
   2 ----------+            Page 2 (old) <-------------------- 2
   3 ----------|-------->   Page 3   <------------------------ 3
   4 ----------|-------->   Page 4   <------------------------ 4
   5 -------+  |            Page 5 (old) <-------------------- 5
   6 -------|--|-------->   Page 6   <------------------------ 6
            |  +-------->   Page 2 (new)
            +----------->   Page 5 (new)

 Crash:  discard current directory, free new pages, reinstate shadow.
 Commit: discard the shadow directory; old pages 2 and 5 become free.
```

In the book's figure the physical blocks are in arbitrary order. They are listed in page order here for readability.

## Common pitfalls

- Mixing up the two buffer policies. Steal concerns writing uncommitted pages and decides whether UNDO is needed. Force concerns writing at commit and decides whether REDO is needed (p. 817).
- Thinking WAL only means "log before data". It also requires all of a transaction's log records to be force-written before its commit completes (p. 818).
- Getting the order of operations wrong. UNDO goes in reverse log order, REDO in forward log order. The optimised variants scan the other way (REDO backward keeping the last update per item, UNDO forward applying the earliest) (pp. 825–826).
- Assuming that ARIES redoes only committed transactions. It repeats history, redoing all logged changes from LSN M, and then undoes the transactions that were active (pp. 827, 829).
- Starting the ARIES REDO phase at the checkpoint. It starts at the smallest LSN in the Dirty Page Table, which can be before the checkpoint (LSN 1 in Figure 22.5) (pp. 829, 831).
- Treating deferred update as free. It pins buffers until commit, so long transactions can run out of buffer space, and holding locks until commit limits concurrency (pp. 821–823).
- Undoing read_item operations. Only writes are undone; reads are logged only to detect cascading rollback, which strict or cascadeless schedules prevent (p. 821).
- Expecting the online log to help after a disk crash. Noncatastrophic techniques assume the log survives; catastrophic recovery needs backups (p. 832).

## Self-check

1. What do the steal and force rules each guarantee about recovery, and which combination do typical systems use?
2. State the two WAL rules for an UNDO/REDO algorithm.
3. Why must UNDO and REDO be idempotent?
4. In RIU_M, which transactions are undone and which are redone, and in what log order?
5. Why does deferred update never need UNDO, and what are its two drawbacks?
6. In ARIES, where does the REDO phase start, and when is a logged change skipped?
7. What is a compensation log record for?
8. In two-phase commit, what does a participant do when it receives "prepare for commit"?

<details><summary>Answers</summary>

1. No-steal means UNDO is never needed; force means REDO is never needed. Typical systems use steal/no-force (UNDO/REDO), which saves buffer space and avoids repeated I/O on heavily updated pages (pp. 817–818).
2. (1) The BFIM of an item cannot be overwritten by its AFIM on disk until all UNDO-type log entries of the transaction up to that point have been force-written to disk. (2) Commit cannot complete until all REDO-type and UNDO-type log records of the transaction have been force-written to disk (p. 818).
3. The system may crash during recovery, and the next attempt may repeat operations. The result must be the same as recovery without a crash (p. 815).
4. The write_item operations of active (uncommitted) transactions are undone in reverse log order. Those of transactions committed since the last checkpoint are redone in forward log order (p. 825).
5. Nothing reaches disk before commit, and with strict 2PL no transaction reads uncommitted data, so there is no cascading rollback. Drawbacks: limited concurrency (locks held until commit) and possibly excessive buffer space (p. 823).
6. It starts at the smallest LSN M in the Dirty Page Table. A change with LSN N to page P is skipped if P is not in the Dirty Page Table, if the table's LSN for P is greater than N, or if N < LSN(P) stored on the page read from disk (p. 829).
7. It is written when an update is undone, so the undo is not repeated if the system crashes during recovery (pp. 827, 829).
8. It force-writes all its log records and local recovery information to disk, then replies OK. If it cannot, it replies not OK. No reply before the timeout counts as not OK (p. 831).

</details>
