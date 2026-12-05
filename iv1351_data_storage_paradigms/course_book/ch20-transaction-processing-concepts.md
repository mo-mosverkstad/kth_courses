# Chapter 20 — Introduction to Transaction Processing Concepts and Theory

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 9: Transaction Processing, Concurrency Control, and Recovery · pp. 745–780
> **IV1351 relevance:** Core for Lecture 6 (Transactions) and Quiz 4 (ACID, anomalies, schedules, recoverability, serializability, isolation levels).

## At a glance

- A transaction is an executing program that forms a logical unit of database processing; it must be completed in its entirety or have no effect at all (pp. 745, 747, 752).
- Uncontrolled interleaving of concurrent transactions causes the lost update, temporary update (dirty read), incorrect summary and unrepeatable read problems; failures mid-transaction make recovery necessary (pp. 749–753).
- Transactions should have the ACID properties: atomicity and durability are enforced by the recovery subsystem, isolation by the concurrency control subsystem, and consistency by the programmers plus the integrity-constraint module (pp. 757–758).
- Schedules (histories) are classified by recoverability (recoverable ⊇ cascadeless ⊇ strict) and by serializability (conflict and view serializability); a serializable schedule is considered correct (pp. 759–772).
- Conflict serializability is tested with a precedence graph: no cycle means serializable, and a topological sort gives an equivalent serial order (Algorithm 20.1, pp. 767–770).
- SQL transactions start implicitly and end with COMMIT or ROLLBACK; SET TRANSACTION sets access mode, diagnostic size and isolation level, and each level permits a defined set of violations (Table 20.1, pp. 773–775).

Notation used in this summary: `r1(X)`, `w1(X)`, `c1`, `a1` are read_item, write_item, commit and abort by transaction T1 on item X (the book also uses `b` and `e` for begin and end, p. 759). Schedules are written left to right in time order.

## Section by section

### Chapter introduction (pp. 745–746)

- Transaction processing systems have large databases and hundreds of concurrent users: airline reservations, banking, credit card processing, online retail, stock markets, supermarket checkouts. They need high availability and fast response (p. 745).
- A transaction is typically implemented by a program with retrievals, insertions, deletions and updates (p. 745).
- The chapter covers the concurrency control problem (transactions interfering and producing incorrect results) and the recovery problem (transactions failing). Chapter 21 covers concurrency control protocols and Chapter 22 recovery techniques (pp. 745–746).

### 20.1 Introduction to Transaction Processing

#### 20.1.1 Single-User versus Multiuser Systems

- A DBMS is single-user if at most one user at a time can use it, and multiuser if many users can access the database concurrently. Single-user systems are mostly restricted to personal computers (p. 746).
- Concurrency comes from multiprogramming: the OS runs some commands from one process, suspends it, and runs commands from the next. With one CPU, concurrent execution is actually interleaved (pp. 746–747, Figure 20.1).
- Interleaving keeps the CPU busy during I/O and stops a long process from delaying others (p. 747).
- With multiple CPUs, parallel processing is possible. Most concurrency control theory is developed for interleaved concurrency, and the chapter assumes that model (p. 747).
- In a multiuser DBMS the stored data items are the primary resources accessed concurrently (p. 747).

#### 20.1.2 Transactions, Database Items, Read and Write Operations, and DBMS Buffers

- A transaction includes one or more database access operations (insert, delete, update, retrieve), embedded in a program or issued interactively in SQL. Boundaries can be set with explicit begin transaction and end transaction statements; one program may contain several transactions (p. 747).
- A transaction that only retrieves data is read-only; otherwise it is read-write (p. 748).
- The database is modelled as a collection of named data items. The size of an item is its granularity: a record, a whole disk block, or a single field value. The theory is independent of granularity (p. 748).
- The two basic operations are `read_item(X)` (read database item X into program variable X) and `write_item(X)` (write program variable X into database item X) (p. 748).
- `read_item(X)`: find the block containing X, copy the block into a main-memory buffer if not already there, copy X from the buffer into the program variable (p. 748).
- `write_item(X)`: find the block, copy it into a buffer if needed, copy X into the buffer, and store the updated block back to disk either immediately or later. Step 4 is what actually updates the database on disk (p. 748).
- When to flush a modified buffer is decided by the recovery manager together with the OS. When all buffers are occupied, a replacement policy such as LRU chooses a victim; a modified victim must be written back first (pp. 748–749).
- The read-set is the set of items a transaction reads; the write-set is the set it writes. For T1 in Figure 20.2 both are {X, Y} (p. 749).

#### 20.1.3 Why Concurrency Control Is Needed

- Example database: airline flights, each with a data item holding the number of reserved seats. T1 transfers N reservations from flight X to flight Y; T2 reserves M seats on flight X (pp. 749–750, Figure 20.2).
- A transaction, for concurrency control purposes, is a particular execution of a program with specific parameters (flight, date, number of seats) (pp. 749–750).
- Four problems are described: lost update, temporary update (dirty read), incorrect summary, and unrepeatable read. The schedules are in Highlights (pp. 750–752).
- Footnote 2 notes the common bank-account equivalent: a transfer from account X to Y and a deposit to X (p. 749).

#### 20.1.4 Why Recovery Is Needed

- The DBMS must ensure that either all operations of a transaction complete and are recorded permanently (committed) or the transaction has no effect on the database or other transactions (aborted). Partial application is not permitted (p. 752).
- Failures are classified as transaction, system and media failures. Six reasons are listed: computer crash, transaction or system error, local errors or exception conditions, concurrency control enforcement, disk failure, and physical problems and catastrophes (pp. 752–753).
- Types 1–4 are more common; the system must keep enough information to recover from them quickly. Types 5–6 are rare and recovery from them is a major task (p. 753).

### 20.2 Transaction and System Concepts

#### 20.2.1 Transaction States and Additional Operations

- The recovery manager tracks the operations BEGIN_TRANSACTION, READ/WRITE, END_TRANSACTION, COMMIT_TRANSACTION and ROLLBACK (or ABORT) (pp. 753–754).
- END_TRANSACTION marks the end of reads and writes, but the system may still need to check whether the changes can be committed or the transaction must be aborted, for example for violating serializability (pp. 753–754).
- States: active → partially committed → committed → terminated, with failed reachable from active or partially committed (p. 754, Figure 20.4). See Illustrations.
- In the partially committed state some concurrency control protocols make extra checks, and some recovery protocols make sure the changes can be recorded permanently, usually by writing to the log (p. 754).
- Failed or aborted transactions may be restarted later as brand new transactions, automatically or by the user (p. 754).

#### 20.2.2 The System Log

- The log (also called the DBMS journal) records all operations that affect item values plus other information needed for recovery. It is a sequential, append-only disk file, affected only by disk or catastrophic failure (p. 755).
- Log entries go into main-memory log buffers first and are appended to the disk file when the buffer fills or other conditions occur. The log is periodically backed up to archival storage (tape) (p. 755).
- Log record types use a system-generated transaction id T: `[start_transaction, T]`, `[write_item, T, X, old_value, new_value]`, `[read_item, T, X]`, `[commit, T]`, `[abort, T]` (p. 755).
- Protocols that avoid cascading rollback (nearly all practical ones) do not need read entries, unless the log is also used for auditing. Some protocols need only old_value or only new_value (p. 755).
- Undo: trace backward through the log and reset items written by T to their old values. Redo: needed if updates are in the log but may not yet have reached the database on disk (pp. 755–756).

#### 20.2.3 Commit Point of a Transaction

- T reaches its commit point when all its database operations have executed successfully and their effect has been recorded in the log. After that T is committed, and its effect must be permanent; T writes `[commit, T]` to the log (p. 756).
- After a crash, transactions with `[start_transaction, T]` but no `[commit, T]` may have to be rolled back; committed transactions can be redone from their log records (p. 756).
- Only log entries already on disk survive a crash, so any part of the log not yet written must be written to disk before the transaction reaches its commit point. This is force-writing the log buffer (p. 756).

#### 20.2.4 DBMS-Specific Buffer Replacement Policies

- Domain separation (DS): the cache is divided into domains, one per page type (index, data, log), each using LRU. Better than plain LRU on average but static; variants add load balancing, e.g. GRU (Group LRU) with domain priorities (pp. 756–757).
- Hot set method: keeps the set of pages that an algorithm accesses repeatedly (e.g. the inner file of a nested-loop join) in memory until processing completes (p. 757).
- DBMIN: uses the query locality set model (QLSM) to estimate buffers needed per file instance in a query, and allocates buffers per locality set, analogous to an OS working set (p. 757).

### 20.3 Desirable Properties of Transactions

- ACID properties: atomicity, consistency preservation, isolation, durability (permanency). They should be enforced by the concurrency control and recovery methods (pp. 757–758).
- Atomicity is ensured by the recovery subsystem: undo the effects of a failed transaction, and make sure a committed transaction's writes eventually reach disk (p. 758).
- Consistency preservation is the responsibility of programmers and of the DBMS module that enforces integrity constraints. A consistent state satisfies schema constraints and any other constraints that should hold (p. 758).
- Isolation is enforced by the concurrency control subsystem. If no transaction makes its writes visible until it commits, the temporary update problem and cascading rollbacks are eliminated, but not all other problems (p. 758).
- Durability is the responsibility of the recovery subsystem (p. 758).
- Levels of isolation: level 0 does not overwrite the dirty reads of higher-level transactions; level 1 has no lost updates; level 2 has no lost updates and no dirty reads; level 3 (true isolation) adds repeatable reads. Snapshot isolation is another type (p. 758).

### 20.4 Characterizing Schedules Based on Recoverability

#### 20.4.1 Schedules (Histories) of Transactions

- A schedule (history) S of n transactions is an ordering of their operations. Operations of different transactions may interleave, but each Ti's operations appear in S in the same order as in Ti. A total order is assumed (p. 759).
- Shorthand: b, r, w, e, c, a with the transaction number as subscript; the item follows r and w in parentheses (p. 759).
- Two operations conflict if they belong to different transactions, access the same item, and at least one is a write (p. 759).
- Read-write conflict: swapping changes the value read. Write-write conflict: swapping changes the last value written. Two reads never conflict (p. 760).
- A complete schedule contains exactly the operations of T1..Tn, each ending with commit or abort, preserves each transaction's order, and orders every pair of conflicting operations. It may leave nonconflicting operations unordered, i.e. a partial order (p. 760).
- Because new transactions keep arriving, the book uses the committed projection C(S): only the operations of transactions whose commit is in S (p. 760).

#### 20.4.2 Characterizing Schedules Based on Recoverability

- Recoverable: no transaction T commits until every transaction T′ that wrote an item T reads has committed. Once committed, T never needs to be rolled back, so durability holds. A schedule where a committed transaction may have to be rolled back is nonrecoverable and should not be permitted (p. 761).
- T reads from T′ if T′ writes X and T later reads it, T′ has not aborted before the read, and no other (non-aborted) transaction writes X in between (p. 761).
- Cascading rollback (cascading abort): an uncommitted transaction must be rolled back because it read from a transaction that failed. Possible in recoverable schedules (p. 762).
- Cascadeless (avoids cascading rollback): every transaction reads only items written by committed transactions (p. 762).
- Strict: transactions can neither read nor write X until the last transaction that wrote X has committed or aborted. Undo is then just restoring the before image (BFIM) (p. 762).
- Every strict schedule is cascadeless and every cascadeless schedule is recoverable. Most recovery protocols allow only strict schedules (p. 762).

### 20.5 Characterizing Schedules Based on Serializability

#### 20.5.1 Serial, Nonserial, and Conflict-Serializable Schedules

- A schedule is serial if, for every transaction, all its operations run consecutively; otherwise it is nonserial. Every serial schedule is assumed correct because each transaction is consistency preserving on its own (p. 763).
- Serial schedules are unacceptable in practice: no CPU switching during I/O, and a long transaction delays all others (p. 764).
- A schedule of n transactions is serializable if it is equivalent to some serial schedule of the same n transactions. There are n! serial schedules (p. 765).
- Result equivalence (same final state) is the simplest but least satisfactory definition; it can hold by accident (p. 765, Figure 20.6).
- Equivalence is therefore based only on read_item and write_item operations: conflict equivalence (more common) and view equivalence (pp. 765–766).
- Two schedules are conflict equivalent if every pair of conflicting operations is in the same relative order in both. S is (conflict) serializable if it is conflict equivalent to some serial schedule (p. 766).
- Schedule D is equivalent to serial schedule A; schedule C is not equivalent to A or B (p. 766).
- Footnote 12: "serializable" in the book means conflict serializable. The SQL meaning (no dirty read, unrepeatable read or phantom) is different (p. 766).

#### 20.5.2 Testing for Serializability of a Schedule

- Most concurrency control methods do not test schedules. They use protocols that guarantee serializability; some guarantee it only in most cases to reduce overhead (p. 767).
- Algorithm 20.1 builds a precedence (serialization) graph from read and write operations and checks it for cycles (p. 767).
- An edge Ti → Tj means Ti must precede Tj in any equivalent serial schedule. Edges may be labelled with item names; labels do not matter for cycle checking (pp. 767–768).
- If there is no cycle, a topological sort of the graph gives an equivalent serial schedule. There may be several (p. 768, footnote 13; p. 770).
- Examples: schedules A–D (Figure 20.7) and three-transaction schedules E and F (Figure 20.8). See Highlights (pp. 768–770).

#### 20.5.3 How Serializability Is Used for Concurrency Control

- Serializable is not the same as serial. A serializable schedule gives the benefits of concurrency without giving up correctness (p. 770).
- Testing after the fact is impractical: the OS scheduler decides the interleaving, and a non-serializable result would have to be cancelled (pp. 770–771).
- Commercial DBMSs instead use protocols that guarantee serializability when followed. Since schedules have no clear start or end, serializability is defined on the committed projection C(S) (p. 771).
- Protocols named: two-phase locking (most common), snapshot isolation (serializable in most but not all cases, lower overhead), timestamp ordering, multiversion protocols, and optimistic (certification or validation) protocols (p. 771).

#### 20.5.4 View Equivalence and View Serializability

- View equivalence is less restrictive than conflict equivalence. Three conditions: same transactions and operations; each read reads the value from the same write (or the initial value) in both; the last write of each item is the same in both (p. 772).
- A schedule is view serializable if it is view equivalent to a serial schedule (p. 772).
- Under the constrained write assumption (no blind writes), conflict and view serializability are similar. A blind write is a write of X not preceded by a read of X in the same transaction (p. 772).
- With blind writes, schedule Sg is view serializable but not conflict serializable. Every conflict-serializable schedule is view serializable, but not the converse (p. 772).
- Testing view serializability is NP-hard (p. 772).

#### 20.5.5 Other Types of Equivalence of Schedules

- Serializability can be too restrictive. Debit-credit transactions add to or subtract from a balance; because these operations commute, some nonserializable schedules are correct (p. 773).
- Schedule Sh is nonserializable but correct given this semantic knowledge, as long as each (read, update, write) sequence on an item is not interrupted by conflicting operations (p. 773).
- Long-running design transactions (e.g. CAD of aircraft) use more relaxed schemes such as eventual consistency (Chapter 23) (p. 773).

### 20.6 Transaction Support in SQL

- An SQL transaction is a logical unit of work and is atomic. A single SQL statement is always atomic: it completes without error or leaves the database unchanged (p. 773).
- There is no explicit Begin_Transaction statement; transactions start implicitly. Every transaction must end explicitly with COMMIT or ROLLBACK (p. 774).
- SET TRANSACTION specifies access mode, diagnostic area size and isolation level (p. 774).
- Access mode: READ ONLY or READ WRITE. Default is READ WRITE, unless the isolation level is READ UNCOMMITTED, in which case READ ONLY is assumed (p. 774).
- DIAGNOSTIC SIZE n: how many conditions (errors, exceptions) about the most recently executed statement can be held at once (p. 774).
- ISOLATION LEVEL: READ UNCOMMITTED, READ COMMITTED, REPEATABLE READ or SERIALIZABLE. The default is SERIALIZABLE, though some systems default to READ COMMITTED (p. 774).
- Below SERIALIZABLE, dirty reads, nonrepeatable reads and phantoms may occur, as summarised in Table 20.1 (pp. 774–775).
- Snapshot isolation: a transaction sees committed values as of the snapshot taken when it starts, so phantoms do not occur (pp. 775–776).

### 20.7 Summary

- The summary covers the transaction concept and its problems (20.1), states, log and commit point (20.2), ACID (20.3), schedules and recoverability (20.4), serializability with conflict and view equivalence (20.5), and SQL support with snapshot isolation (20.6) (p. 776).
- It restates the recoverability chain: recoverable schedules never undo a committed transaction; cascadeless schedules add that no abort forces other aborts; strict schedules allow recovery by simply restoring old values (p. 776).
- Serializability testing is impractical in a running system but is used to define and verify concurrency control protocols (p. 776).

## Key terms

| Term | Meaning |
|---|---|
| Single-user vs multiuser DBMS | At most one user at a time vs many users accessing the database concurrently (p. 746). |
| Interleaved vs parallel processing | One CPU alternating between processes vs several CPUs running processes simultaneously; the theory assumes interleaving (p. 747). |
| Transaction | An executing program that forms a logical unit of database processing, done entirely or not at all (pp. 747, 753). |
| Read-only / read-write transaction | Only retrieves data / also updates the database (p. 748). |
| read_item(X) / write_item(X) | Copy database item X into program variable X / copy program variable X into database item X, via main-memory buffers (p. 748). |
| Read-set / write-set | All items a transaction reads / writes (p. 749). |
| Lost update | Two transactions interleave so one's update to an item is overwritten by the other's (p. 750). |
| Temporary update (dirty read) | A transaction reads a value written by a transaction that later fails and is rolled back (p. 750). |
| Incorrect summary | An aggregate reads some items before and some after another transaction updates them (p. 750). |
| Unrepeatable read | A transaction reads the same item twice and gets different values because another transaction changed it in between (p. 752). |
| Types of failures | Crash; transaction or system error; local error or exception; concurrency control enforcement; disk failure; physical catastrophe (pp. 752–753). |
| Transaction states | Active, partially committed, committed, failed, terminated (p. 754). |
| System log (journal) | Sequential, append-only disk file of start, write, read, commit and abort records used for recovery (p. 755). |
| Commit point | All operations executed successfully and their effect recorded in the log; afterwards the effect must be permanent (p. 756). |
| Force-writing | Writing any unwritten part of the log buffer to disk before the transaction commits (p. 756). |
| ACID | Atomicity, consistency preservation, isolation, durability (pp. 757–758). |
| Schedule (history) | An ordering of the operations of n transactions that keeps each transaction's internal order (p. 759). |
| Conflicting operations | Different transactions, same item, at least one write (p. 759). |
| Complete schedule | Contains all operations, each transaction ends with commit or abort, keeps transaction order, orders all conflicting pairs (p. 760). |
| Recoverable / nonrecoverable | No T commits before every T′ it read from has committed / a committed transaction may have to be rolled back (p. 761). |
| Cascading rollback | An uncommitted transaction must be rolled back because it read from a failed transaction (p. 762). |
| Cascadeless schedule | Every transaction reads only items written by committed transactions (p. 762). |
| Strict schedule | No read or write of X until the last writer of X has committed or aborted (p. 762). |
| Serial schedule | Each transaction's operations run consecutively, with no interleaving (p. 763). |
| Serializable schedule | Equivalent to some serial schedule of the same transactions (p. 765). |
| Result equivalence | Same final database state; unsuitable because it can happen by accident (p. 765). |
| Conflict equivalence | Every pair of conflicting operations in the same relative order in both schedules (p. 765). |
| Conflict serializable | Conflict equivalent to some serial schedule (p. 766). |
| Precedence (serialization) graph | Directed graph with a node per transaction and an edge Ti → Tj when a conflicting operation of Ti precedes one of Tj (p. 767). |
| View equivalence / view serializable | Same reads-from relationships and same final writes / view equivalent to a serial schedule (p. 772). |
| Blind write | A write of X not preceded by a read of X in the same transaction (p. 772). |
| Debit-credit transactions | Transactions that add to or subtract from an item; commutativity makes some nonserializable schedules correct (p. 773). |
| Isolation levels (SQL) | READ UNCOMMITTED, READ COMMITTED, REPEATABLE READ, SERIALIZABLE (p. 774). |
| Phantom | A row inserted by another transaction that satisfies T1's WHERE condition and was not there when T1 started (p. 774). |
| Snapshot isolation | A transaction sees the committed values in the snapshot taken when it starts (p. 775). |

## Highlights — must know

### The four concurrency problems (pp. 749–752)

The transactions from Figure 20.2 (p. 750):

```
T1                          T2
read_item(X);               read_item(X);
X := X - N;                 X := X + M;
write_item(X);              write_item(X);
read_item(Y);
Y := Y + N;
write_item(Y);
```

Lost update, Figure 20.3(a). T2 reads X before T1 writes it, then T2's write overwrites T1's. With X = 80, N = 5, M = 4 the result should be X = 79 but is X = 84 (p. 750).

```
T1                          T2
read_item(X);
X := X - N;
                            read_item(X);
                            X := X + M;
write_item(X);
read_item(Y);
                            write_item(X);     <- overwrites T1's update of X
Y := Y + N;
write_item(Y);

Sa: r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);
```

Temporary update (dirty read), Figure 20.3(b). T1 writes X, T2 reads the temporary value, then T1 fails and X must be rolled back. The value T2 read is dirty data (p. 750).

```
T1                          T2
read_item(X);
X := X - N;
write_item(X);
                            read_item(X);      <- reads uncommitted X
                            X := X + M;
                            write_item(X);
read_item(Y);
  ... T1 fails, X must be restored to its old value

Sb: r1(X); w1(X); r2(X); w2(X); r1(Y); a1;
```

Incorrect summary, Figure 20.3(c). T3 sums reservations while T1 runs. It reads X after N is subtracted and Y before N is added, so the total is off by N (pp. 750–751).

```
T1                          T3
                            sum := 0;
                            read_item(A);
                            sum := sum + A;
                            ...
read_item(X);
X := X - N;
write_item(X);
                            read_item(X);      <- sees X after the subtraction
                            sum := sum + X;
                            read_item(Y);      <- sees Y before the addition
                            sum := sum + Y;
read_item(Y);
Y := Y + N;
write_item(Y);
```

Unrepeatable read. T reads an item twice and another transaction T′ changes it between the reads, e.g. a customer checks seat availability and the reservation re-reads the seat count before completing (p. 752). The book gives no schedule; the pattern is:

```
r1(X); ... w2(X); ... r1(X);     -- T1's two reads of X return different values
```

### Failures, states, log and commit point (pp. 752–756)

| # | Failure type | Example |
|---|---|---|
| 1 | Computer failure (system crash) | Hardware, software or network error; main memory failure |
| 2 | Transaction or system error | Integer overflow, division by zero, bad parameters, logic error, user interrupt |
| 3 | Local errors or exception conditions | Data not found, insufficient balance (not a failure if programmed as an exception) |
| 4 | Concurrency control enforcement | Abort for a serializability violation or to break a deadlock; usually restarted later |
| 5 | Disk failure | Blocks lost through read/write malfunction or head crash |
| 6 | Physical problems and catastrophes | Power or air-conditioning failure, fire, theft, sabotage, overwriting disks, wrong tape mounted |

Types 1–4 are common and need fast recovery; 5–6 are rare (p. 753).

State transitions (Figure 20.4, p. 754):

- Begin transaction → active. Reads and writes happen in the active state.
- End transaction → partially committed. Concurrency control checks and force-writing of the log happen here.
- Checks succeed → commit point reached → committed. Changes must survive any failure.
- Abort while active, or a failed check in partially committed → failed. Writes may need to be rolled back.
- Committed or failed → terminated. The transaction leaves the system and its system-table information is removed.

Log records (p. 755):

```
[start_transaction, T]
[write_item, T, X, old_value, new_value]
[read_item, T, X]
[commit, T]
[abort, T]
```

Commit point rule (p. 756). T is committed once all its operations have succeeded and are recorded in the log; it then writes `[commit, T]`. On recovery, transactions with a start record but no commit record may be undone; those with a commit record can be redone. The log buffer must be force-written to disk before commit.

### ACID and who enforces it (pp. 757–758)

| Property | Meaning | Enforced by |
|---|---|---|
| Atomicity | Performed entirely or not at all | Recovery subsystem (undo a failed transaction's effects) |
| Consistency preservation | A complete, interference-free execution takes the database from one consistent state to another | Programmers who write the transactions, and the DBMS integrity-constraint module |
| Isolation | Appears to run in isolation; not interfered with by concurrent transactions | Concurrency control subsystem |
| Durability (permanency) | A committed transaction's changes persist and are not lost through any failure | Recovery subsystem |

The book's isolation levels before SQL (p. 758):

| Level | Guarantees |
|---|---|
| 0 | Does not overwrite the dirty reads of higher-level transactions |
| 1 | No lost updates |
| 2 | No lost updates and no dirty reads |
| 3 (true isolation) | Level 2 plus repeatable reads |

### Conflicting operations (pp. 759–760)

Two operations conflict if and only if all three hold:

1. They belong to different transactions.
2. They access the same item X.
3. At least one of them is a write_item(X).

In Sa = `r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);`:

| Pair | Conflict? | Reason |
|---|---|---|
| r1(X), w2(X) | Yes | Read-write on X |
| r2(X), w1(X) | Yes | Read-write on X |
| w1(X), w2(X) | Yes | Write-write on X |
| r1(X), r2(X) | No | Both reads |
| w2(X), w1(Y) | No | Different items |
| r1(X), w1(X) | No | Same transaction |

- Read-write conflict: swapping `r1(X); w2(X)` to `w2(X); r1(X)` changes the value T1 reads (p. 760).
- Write-write conflict: swapping `w1(X); w2(X)` to `w2(X); w1(X)` changes the final value of X (p. 760).

### Recoverability hierarchy (pp. 761–762)

```
strict  ⊆  cascadeless  ⊆  recoverable
```

| Condition | Rule |
|---|---|
| Recoverable | T does not commit until every T′ that wrote an item T read has committed |
| Cascadeless | T reads only items written by committed transactions |
| Strict | T neither reads nor writes X until the last writer of X has committed or aborted |

The book's example schedules:

```
Sa : r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);
Sa': r1(X); r2(X); w1(X); r1(Y); w2(X); c2; w1(Y); c1;
Sb : r1(X); w1(X); r2(X); w2(X); r1(Y); a1;
Sc : r1(X); w1(X); r2(X); r1(Y); w2(X); c2; a1;
Sd : r1(X); w1(X); r2(X); r1(Y); w2(X); w1(Y); c1; c2;
Se : r1(X); w1(X); r2(X); r1(Y); w2(X); w1(Y); a1; a2;
Sf : w1(X, 5); w2(X, 8); a1;          (X was 9 originally)
```

| Schedule | Classification | Book's reasoning |
|---|---|---|
| Sa, Sb (partial) | Recoverable | Satisfy the definition (p. 761) |
| Sa′ | Recoverable, though it has the lost update problem | Lost update is a serializability issue, not recoverability (p. 761) |
| Sc | Nonrecoverable | T2 reads X from T1 and commits before T1; if T1 aborts, committed T2 would have to be aborted (p. 761) |
| Sd | Recoverable, not cascadeless | c2 is postponed until after c1; r2(X) would have to wait for T1 to commit to make it cascadeless (pp. 761–762) |
| Se | Recoverable, with cascading rollback | T1 aborts, so T2, which read X from T1, must also abort; allowed because T2 has not committed (pp. 761–762) |
| Sf | Cascadeless, not strict | T2 writes X before T1, the last writer, has finished. Restoring the before image 9 when T1 aborts wipes out T2's value 8 (p. 762) |

The reason strict schedules make recovery simple: undoing an aborted write just means restoring the before image (BFIM). Sf shows why this can fail when the schedule is only cascadeless (p. 762).

### Serializability (pp. 763–772)

Figure 20.5 schedules, with X = 90, Y = 90, N = 3, M = 2. The expected result is X = 89, Y = 93 (p. 764).

```
A (serial, T1 then T2): r1(X); w1(X); r1(Y); w1(Y); r2(X); w2(X);
B (serial, T2 then T1): r2(X); w2(X); r1(X); w1(X); r1(Y); w1(Y);
C (nonserial):          r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);   -> X = 92, Y = 93 (wrong)
D (nonserial):          r1(X); w1(X); r2(X); w2(X); r1(Y); w1(Y);   -> X = 89, Y = 93 (correct)
```

- Serial vs nonserial: A and B run each transaction consecutively; C and D interleave (p. 763).
- C is the lost update schedule. D is correct (pp. 764–765).
- Result equivalence is unsuitable. In Figure 20.6, S1 does `X := X + 10` and S2 does `X := X * 1.1`. Both give 110 when X = 100, but not for other initial values, and they are different transactions anyway (pp. 765–766).
- Conflict equivalence: same relative order of every conflicting pair. D is conflict equivalent to A because `r1(Y); w1(Y)` do not conflict with `r2(X); w2(X)` and can be moved ahead of them (p. 766).
- C is not conflict serializable: `r2(X)` before `w1(X)` blocks T1-then-T2, and `w1(X)` before `w2(X)` blocks T2-then-T1 (p. 766).

Algorithm 20.1, testing conflict serializability of S (p. 767):

```
1. For each transaction Ti in S, create a node Ti.
2. For each case where Tj executes read_item(X)  after Ti executes write_item(X): add edge Ti -> Tj.
3. For each case where Tj executes write_item(X) after Ti executes read_item(X):  add edge Ti -> Tj.
4. For each case where Tj executes write_item(X) after Ti executes write_item(X): add edge Ti -> Tj.
5. S is serializable if and only if the graph has no cycles.
```

- A cycle means no equivalent serial schedule exists. No cycle means a topological sort gives an equivalent serial order: start with a node with no incoming edges and never violate an edge (pp. 767–770).
- Figure 20.7: A has T1 → T2, B has T2 → T1, C has edges both ways (cycle, not serializable), and D has T1 → T2 only (serializable, equivalent to A) (p. 768).

Three-transaction example, Figure 20.8 (pp. 769–770):

```
T1: r1(X); w1(X); r1(Y); w1(Y);
T2: r2(Z); r2(Y); w2(Y); r2(X); w2(X);
T3: r3(Y); r3(Z); w3(Y); w3(Z);

E: r2(Z); r2(Y); w2(Y); r3(Y); r3(Z); r1(X); w1(X); w3(Y); w3(Z); r2(X); r1(Y); w1(Y); w2(X);
F: r3(Y); r3(Z); r1(X); w1(X); w3(Y); w3(Z); r2(Z); r1(Y); w1(Y); r2(Y); w2(Y); r2(X); w2(X);
```

- E has edges T1 → T2 (X), T2 → T1 (Y), T2 → T3 (Y, Z), T3 → T1 (Y). Cycles: X(T1 → T2), Y(T2 → T1); and X(T1 → T2), YZ(T2 → T3), Y(T3 → T1). Not serializable; no equivalent serial schedule (p. 770).
- F has edges T3 → T1 (Y), T3 → T2 (Y, Z), T1 → T2 (X, Y). No cycle; the only equivalent serial schedule is T3, T1, T2 (p. 770).
- Figure 20.8(f) shows a graph with two equivalent serial schedules, T1, T2, T3 and T2, T1, T3 (p. 770).

View equivalence: S and S′ are view equivalent if (p. 772):

1. They contain the same transactions and the same operations.
2. Every ri(X) reads the value written by the same wj(X), or the initial value, in both.
3. The last write of each item Y is by the same wk(Y) in both.

Blind writes separate the two notions (p. 772):

```
T1: r1(X); w1(X);    T2: w2(X);    T3: w3(X);
Sg: r1(X); w2(X); w1(X); w3(X); c1; c2; c3;
```

- w2(X) and w3(X) are blind writes.
- Sg is view equivalent to the serial schedule T1, T2, T3. In both, T1 reads the initial X and T3 writes X last.
- Sg is not conflict serializable: r1(X) before w2(X) gives T1 → T2, and w2(X) before w1(X) gives T2 → T1, which is a cycle.
- Conflict serializable ⇒ view serializable, but not conversely. Without blind writes (the constrained write assumption) the two definitions are similar. Testing view serializability is NP-hard.

Debit-credit (semantic) correctness (p. 773):

```
T1: r1(X); X := X - 10; w1(X); r1(Y); Y := Y + 10; w1(Y);
T2: r2(Y); Y := Y - 20; w2(Y); r2(X); X := X + 20; w2(X);

Sh: r1(X); w1(X); r2(Y); w2(Y); r1(Y); w1(Y); r2(X); w2(X);
```

Sh is not serializable, since it has T1 → T2 on X and T2 → T1 on Y. It is still correct because addition and subtraction commute and no (read, update, write) sequence on an item is interrupted by a conflicting operation.

### SQL transaction support (pp. 773–776)

- Transactions start implicitly and must end with COMMIT or ROLLBACK. Each single SQL statement is atomic (pp. 773–774).
- `SET TRANSACTION` sets three characteristics: access mode (READ ONLY / READ WRITE), DIAGNOSTIC SIZE n, and ISOLATION LEVEL (p. 774).
- Default access mode is READ WRITE, but READ ONLY is assumed under READ UNCOMMITTED. Default isolation is SERIALIZABLE, though some systems default to READ COMMITTED (p. 774).
- SQL's SERIALIZABLE means no dirty read, no unrepeatable read and no phantoms. That is not identical to the Section 20.5 definition (p. 774).

The violations (p. 774):

- Dirty read: T1 reads an uncommitted update of T2. If T2 aborts, T1 has read a value that never existed.
- Nonrepeatable read: T1 reads a value, T2 then updates it, and T1 sees a different value on re-reading.
- Phantom: T1 reads rows satisfying a WHERE condition, and T2 then inserts a row r that also satisfies it. Whether T1 should see r depends on the equivalent serial order (T1 first: no; T2 first: yes).

Table 20.1 (p. 775). Yes means the violation is possible:

| Isolation level | Dirty read | Nonrepeatable read | Phantom |
|---|---|---|---|
| READ UNCOMMITTED | Yes | Yes | Yes |
| READ COMMITTED | No | Yes | Yes |
| REPEATABLE READ | No | No | Yes |
| SERIALIZABLE | No | No | No |

The book's sample transaction (p. 775). It inserts an employee and gives everyone in department 2 a 10% raise; any error rolls back both statements:

```sql
EXEC SQL WHENEVER SQLERROR GOTO UNDO;
EXEC SQL SET TRANSACTION
    READ WRITE
    DIAGNOSTIC SIZE 5
    ISOLATION LEVEL SERIALIZABLE;
EXEC SQL INSERT INTO EMPLOYEE (Fname, Lname, Ssn, Dno, Salary)
    VALUES ('Robert', 'Smith', '991004321', 2, 35000);
EXEC SQL UPDATE EMPLOYEE
    SET Salary = Salary * 1.1 WHERE Dno = 2;
EXEC SQL COMMIT;
GOTO THE_END;
UNDO: EXEC SQL ROLLBACK;
THE_END: ... ;
```

- The DBA or programmers can relax serializability for performance when the application allows it (p. 775).
- Snapshot isolation: a transaction, or in some cases a statement, sees only the data committed when it started. Later inserts, deletes and updates are invisible, so phantoms cannot occur. The protocol is covered in Chapter 21 (pp. 775–776).

## Illustrations

Transaction state diagram (Figure 20.4, p. 754):

```
                      read_item / write_item
                          +------+
                          |      |
                          v      |
 BEGIN_TRANSACTION   +-----------+   END_TRANSACTION   +---------------------+   COMMIT   +-----------+
 ------------------->|  ACTIVE   |-------------------->| PARTIALLY COMMITTED |----------->| COMMITTED |
                     +-----------+                     +---------------------+            +-----------+
                           |                                      |                             |
                           | ABORT                                | ABORT                       |
                           v                                      |                             v
                     +-----------+                                |                      +------------+
                     |  FAILED   |<-------------------------------+                      | TERMINATED |
                     +-----------+                                                       +------------+
                           |                                                                    ^
                           +--------------------------------------------------------------------+
```

Precedence graph for schedule D, serializable and equivalent to T1, T2 (Figure 20.7(d), p. 768):

```
D: r1(X); w1(X); r2(X); w2(X); r1(Y); w1(Y);

          X
   T1 ---------> T2          no cycle -> serializable, serial order: T1, T2
```

Precedence graph for schedule C, not serializable (Figure 20.7(c), p. 768):

```
C: r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);

          X   (r1(X) before w2(X); w1(X) before w2(X))
   T1 ---------> T2
      <---------
          X   (r2(X) before w1(X))

   cycle T1 -> T2 -> T1  -> not conflict serializable
```

Precedence graphs for the three-transaction schedules E and F (Figure 20.8(d), (e), p. 770):

```
Schedule E (not serializable)            Schedule F (serializable)

        X                                         X, Y
  T1 ------> T2                             T1 ---------> T2
   ^  <------ |                              ^             ^
   |    Y     | Y, Z                       Y |             | Y, Z
   | Y        v                              |             |
   +-------- T3                             T3 ------------+

  cycles: T1 -> T2 -> T1                    no cycle; topological sort
          T1 -> T2 -> T3 -> T1              gives T3, T1, T2
```

Recoverability set nesting (pp. 761–762). Placements of Sa′ and Sb in the inner sets are applied from the definitions here; the book only states that both are recoverable:

```
+--------------------------------------------------------------------------+
| All schedules                                                            |
|                                                                          |
|  +----------------------+   +------------------------------------------+ |
|  | Nonrecoverable       |   | Recoverable          Sb, Sd, Se          | |
|  |   Sc                 |   |                                          | |
|  +----------------------+   |  +------------------------------------+  | |
|                             |  | Cascadeless        Sf, Sa'          |  | |
|                             |  |                                    |  | |
|                             |  |  +------------------------------+  |  | |
|                             |  |  | Strict                       |  |  | |
|                             |  |  | (simple BFIM undo works)     |  |  | |
|                             |  |  +------------------------------+  |  | |
|                             |  +------------------------------------+  | |
|                             +------------------------------------------+ |
+--------------------------------------------------------------------------+
```

## IV1351 notes

These are course notes, separate from the book's content, with results confirmed in Quiz 4.

- A lost update is the pattern `R1(X) R2(X) W1(X) W2(X)`, with both reads before either write. A dirty read is `W1(X) R2(X)` followed by T1 aborting. A lost-update schedule is neither conflict nor view serializable.
- To avoid cascading aborts, a transaction must commit before any other transaction reads what it wrote.
- When choosing an isolation level, pick the weakest level that forbids what must not happen. A read-modify-write deposit needs at least REPEATABLE READ, because READ COMMITTED allows lost updates. A large report that must not include uncommitted data, but may miss some events, needs READ COMMITTED.
- A transaction should contain all of an operation's database calls and nothing more, so no user interaction inside it. Reads need transactions too: a read outside any transaction takes no locks and can see a half-finished write.

## Common pitfalls

- Swapping atomicity and isolation. Atomicity is all-or-nothing in the face of failure and is the recovery subsystem's job. Isolation is non-interference between concurrent transactions and is the concurrency control subsystem's job (p. 758).
- Thinking durability comes from locking. Durability is provided by the recovery subsystem (log, force-writing at commit, redo), not by concurrency control (pp. 756, 758).
- Thinking consistency is fully automatic. The book assigns it to the programmers plus the integrity-constraint module (p. 758).
- Getting the hierarchy backwards. The correct order is strict ⊂ cascadeless ⊂ recoverable. A recoverable schedule can still cascade (Se), and a cascadeless one can still break BFIM undo (Sf) (p. 762).
- Treating recoverable as correct. Sa′ is recoverable yet has a lost update. Recoverability and serializability are independent questions (p. 761).
- Assuming view serializable implies conflict serializable. Only the reverse holds; Sg, with blind writes, is view but not conflict serializable (p. 772).
- Confusing serial with serializable, or the book's "serializable" with SQL's SERIALIZABLE. The latter is defined by the absence of dirty reads, nonrepeatable reads and phantoms (pp. 770, 774).
- Adding edges for read-read pairs, or for pairs within the same transaction, when drawing a precedence graph. Only conflicting pairs produce edges (pp. 759, 767).

## Self-check

1. What three conditions must hold for two operations to conflict?
2. Classify `Sc: r1(X); w1(X); r2(X); r1(Y); w2(X); c2; a1;` and explain why.
3. Why is `Sf: w1(X, 5); w2(X, 8); a1;` cascadeless but not strict, and what goes wrong on recovery?
4. Draw the precedence graph for `r1(X); r2(X); w1(X); r1(Y); w2(X); w1(Y);`. Is it conflict serializable?
5. Which DBMS subsystem enforces each ACID property?
6. Why is result equivalence not used to define serializability?
7. Give a schedule that is view serializable but not conflict serializable, and name the feature that makes this possible.
8. Which violations are possible at READ COMMITTED and REPEATABLE READ according to Table 20.1?

<details><summary>Answers</summary>

1. They belong to different transactions, they access the same item, and at least one of them is a write (p. 759).
2. Nonrecoverable. T2 reads X written by T1 and commits before T1. When T1 then aborts, the committed T2 would have to be rolled back (p. 761).
3. No transaction reads uncommitted data, so it is cascadeless. T2 writes X while T1, the last writer, has not finished, so it is not strict. Undoing w1 restores the before image 9 and destroys T2's value 8 (p. 762).
4. Edges T1 → T2 (r1(X) before w2(X), and w1(X) before w2(X)) and T2 → T1 (r2(X) before w1(X)). That is a cycle, so the schedule is not conflict serializable. This is schedule C, the lost update (pp. 766, 768).
5. Atomicity: recovery. Consistency: programmers plus integrity-constraint enforcement. Isolation: concurrency control. Durability: recovery (p. 758).
6. Two schedules can reach the same final state by accident for particular initial values, as with `X + 10` and `X * 1.1` at X = 100, even when they run different transactions (p. 765).
7. `Sg: r1(X); w2(X); w1(X); w3(X); c1; c2; c3;` is view equivalent to T1, T2, T3, but its precedence graph has the cycle T1 → T2 → T1. Blind writes make this possible (p. 772).
8. READ COMMITTED: nonrepeatable reads and phantoms. REPEATABLE READ: phantoms only (p. 775).

</details>
