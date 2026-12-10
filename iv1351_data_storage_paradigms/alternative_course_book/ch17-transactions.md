# Chapter 17 — Transactions

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Seven: Transaction Management · pp. 799–834
> **IV1351 relevance:** **Core.** Lecture 6 (Transactions) and Quiz 4: ACID, transaction states, schedules, conflict and view serializability, precedence graphs, recoverable and cascadeless schedules, isolation levels.
> **Main course book:** Elmasri & Navathe [Ch 20](../course_book/ch20-transaction-processing-concepts.md) (transaction processing concepts and theory).

## At a glance

- A **transaction** is a unit of program execution that accesses and possibly updates data items. It must appear to the user as a single, indivisible unit, and the system must keep the **ACID** properties: atomicity, consistency, isolation, durability (pp. 799–801).
- The chapter uses a **simple model** with only `read(X)` and `write(X)` and a bank example: Ti transfers $50 from A to B, and the invariant is that **A + B is unchanged** (pp. 801–803).
- Atomicity and durability rest on the **log** and on **stable storage**, and are the job of the **recovery system**. Isolation is the job of the **concurrency-control system**. Consistency of an individual transaction is the programmer's job (pp. 803–805).
- A transaction moves through five states: **active, partially committed, failed, aborted, committed**. A committed transaction can only be undone by a **compensating transaction**, which the user writes (pp. 805–807).
- Concurrency is allowed for **throughput and resource utilization** and **reduced waiting time**. Some interleavings are correct (schedule 3) and some lose consistency (schedule 4: A = $950, B = $2100, $50 created) (pp. 807–813).
- **Conflict serializability**: two operations conflict if they are from different transactions, on the same item, and at least one is a write. A schedule is conflict serializable iff its **precedence graph has no cycle**; a topological sort gives the serial order (pp. 813–817).
- **Recoverable** schedules commit the writer before the reader commits; **cascadeless** schedules commit the writer before the reader *reads*. Every cascadeless schedule is recoverable (pp. 819–821).
- SQL offers **serializable, repeatable read, read committed, read uncommitted**, all of which forbid dirty writes. They are implemented with **locking, timestamps, or multiple versions / snapshot isolation**. SQL statements add the **phantom phenomenon**, solved by treating predicates as data (**predicate locking**) (pp. 821–828).

## Section by section

### Chapter introduction

- Several operations often form a single unit from the user's point of view. A funds transfer from checking to savings is one operation for the customer but several inside the database. Either all must happen or, on failure, none (p. 799).
- Collections of operations that form a single logical unit of work are **transactions**. The system must ensure that either the whole transaction executes or none of it, and must manage concurrency so no inconsistency is introduced (p. 799).
- Concurrency example: a transaction computing the customer's total balance could see the checking balance before the debit and the savings balance after the credit, and obtain a wrong result (p. 799).
- Details of concurrency control are in Chapter 18 and of recovery in Chapter 19 (p. 799).

### 17.1 Transaction Concept

- A **transaction** is a unit of program execution that accesses and possibly updates various data items. It is usually initiated by a user program in SQL, or in C++/Java with JDBC/ODBC. It is delimited by **begin transaction** and **end transaction**, and consists of all operations between them (p. 799).
- The steps must appear as one indivisible unit: if the transaction fails for any reason (division by zero, OS crash, machine stop), any changes it made must be undone. This is hard because some changes may still be only in main-memory variables while others are already on disk. This "all-or-none" property is **atomicity** (pp. 799–800).
- Its actions must not appear separated by other database operations. Even one SQL statement makes many separate accesses, and a transaction may contain several statements, so the system must prevent interference from concurrent statements. This is **isolation** (p. 800).
- The actions must persist across crashes, or the system "forgets" the transaction. This is **durability** (p. 800).
- The requirement on transactions themselves: run atomically in isolation from a consistent database, a transaction must leave the database consistent. This goes beyond the SQL integrity constraints (primary key, referential integrity, check) to application-dependent constraints too complex for SQL. Ensuring it is the programmer's responsibility. This is **consistency** (p. 800).
- The four properties, stated concisely (pp. 800–801):
  - **Atomicity.** Either all operations of the transaction are reflected properly in the database, or none are.
  - **Consistency.** Execution of a transaction in isolation (no other transaction executing concurrently) preserves the consistency of the database.
  - **Isolation.** Even though multiple transactions may execute concurrently, for every pair Ti and Tj it appears to Ti that either Tj finished before Ti started or Tj started after Ti finished. Each transaction is unaware of the others.
  - **Durability.** After a transaction completes successfully, its changes persist, even if there are system failures.
- These are the **ACID properties** (p. 801).
- Isolation can hurt performance significantly, so some applications compromise on it. The chapter first studies strict ACID, then the compromises (p. 801).

### 17.2 A Simple Transaction Model

- SQL is complex, so the chapter starts with a simple language that focuses on when data move between disk and main memory. Insert and delete are ignored until Section 18.4. Data items hold a single number and are named by letters A, B, C (p. 801).
- Two operations (p. 801):
  - **read(X)** transfers data item X from the database to a variable, also called X, in a main-memory buffer belonging to the transaction.
  - **write(X)** transfers the value of the variable X in the transaction's buffer to the data item X in the database.
- In a real system `write` does not necessarily update the disk immediately; it may be stored elsewhere and executed later. For now the book assumes `write` updates the database immediately (Chapter 19 revisits this) (p. 801).
- The transfer transaction Ti (p. 802):

```text
Ti: read(A);
    A := A − 50;
    write(A);
    read(B);
    B := B + 50;
    write(B).
```

- The ACID properties, taken in a different order (pp. 802–804):
  - **Consistency.** The sum A + B must be unchanged, or money is created or destroyed. Ensuring this for one transaction is the application programmer's job, helped by automatic integrity-constraint checks (Section 4.4) (p. 802).
  - **Atomicity.** With A = $1000 and B = $2000, a failure after `write(A)` but before `write(B)` leaves A = $950 and B = $2000. $50 is destroyed and A + B is not preserved. This is an **inconsistent state**. Even a successful run passes through that state (A = $950, B = $2000) before reaching A = $950, B = $2050. The point of atomicity is that such a state is never visible outside the running transaction (p. 802).
  - The idea behind atomicity: the system keeps on disk the **old values** of data a transaction writes, in a file called the **log**. If the transaction does not complete, old values are restored so it looks as if it never executed. This is handled by the **recovery system** (Chapter 19) (p. 803).
  - **Durability.** Once the user has been told the transfer happened, no failure may lose it. Assuming for now that memory may be lost but disk is not, durability is guaranteed by either (1) writing the updates to disk before the transaction completes, or (2) writing enough information about the updates to disk to reconstruct them on restart. Also the recovery system's job (p. 803).
  - **Isolation.** Even with consistency and atomicity per transaction, interleaving can give an inconsistent state. A second transaction reading A and B between the two writes sees a wrong A + B, and may write values based on it, leaving the database inconsistent after both finish. Serial execution avoids this but gives up performance (Section 17.5). Isolation means the concurrent result is equivalent to some one-at-a-time order. It is the job of the **concurrency-control system** (Chapter 18) (pp. 803–804).

### 17.3 Storage Structure

- Storage media differ by speed, capacity and resilience to failure (Chapter 12). The book reviews volatile and non-volatile storage and adds stable storage (p. 804):
  - **Volatile storage**: does not usually survive crashes. Main memory, cache. Extremely fast, with direct access to any item.
  - **Non-volatile storage**: survives crashes. Secondary storage (magnetic disk, flash) for online use; tertiary storage (optical media, magnetic tape) for archival use. Slower than volatile, especially for random access, and still subject to failures that lose data.
  - **Stable storage**: information is never lost ("never" with a grain of salt: a black hole could envelop the earth). Theoretically impossible, but approximated by replicating information on several non-volatile media (usually disks) with **independent failure modes**, and updating carefully so a failure during an update loses nothing (Section 19.2.1).
- In practice the lines blur: some RAID controllers have battery backup, so some main memory survives crashes and power failures (p. 805).
- For **durability**, a transaction's changes must be written to stable storage. For **atomicity**, **log records must reach stable storage before any change is made to the database on disk**. How well durability and atomicity hold depends on how stable the stable storage really is: a single disk copy may be enough for some applications, valuable data needs multiple copies (p. 805).

### 17.4 Transaction Atomicity and Durability

- A transaction that does not complete successfully is **aborted**. Its changes must be undone; once they are, the transaction has been **rolled back**. Aborts are managed by the recovery scheme, typically with a log (p. 805).
- Each modification is first recorded in the log: the **transaction identifier**, the **data-item identifier**, the **old value** and the **new value**. Only then is the database modified. The log allows **redo** (for atomicity and durability) and **undo** (for atomicity after a failure during execution) (p. 805).
- A transaction that completes successfully is **committed**. A committed update transaction moves the database to a new consistent state that must persist through failures (p. 805).
- A committed transaction cannot be undone by aborting it. The only way is a **compensating transaction**: if a transaction added $20, the compensating one subtracts $20. Such a transaction cannot always be created, so writing and running it is **left to the user**, not the database system (p. 805).
- The abstract transaction model has five states (p. 806):
  - **Active**: the initial state, while executing.
  - **Partially committed**: after the final statement has been executed.
  - **Failed**: after discovering that normal execution can no longer proceed.
  - **Aborted**: after rollback, with the database restored to its state before the transaction started.
  - **Committed**: after successful completion.
- A transaction has **committed** only if it entered the committed state, and **aborted** only if it entered the aborted state. It has **terminated** if it has either committed or aborted (p. 806).
- In the partially committed state the transaction has finished executing but may still have to abort, since its output may still be in main memory and a hardware failure could prevent completion. The system then writes enough information to disk to recreate the updates after a failure; when the last of it is written, the transaction enters the committed state (p. 806).
- A transaction enters failed when it cannot proceed normally (hardware or logical errors). It is rolled back and enters aborted. Then the system can (pp. 806–807):
  - **Restart** it, only if the abort came from a hardware or software error not caused by the transaction's own logic. A restarted transaction is a **new transaction**.
  - **Kill** it, usually for an internal logical error that needs the program rewritten, bad input, or data not found.
- **Observable external writes** (writes to a user's screen, sending email) cannot be erased once seen. Most systems allow them only after the transaction is committed. One implementation stores the values in a special relation and performs the writes after commit; if the system fails after commit but before the external writes, they are carried out on restart from non-volatile storage (p. 807).
- Harder cases (p. 807):
  - **ATM cash dispensing**: if the system fails just before dispensing, dispensing on restart makes no sense since the user may have left. A compensating transaction (deposit the cash back) runs on restart.
  - **Web booking**: the server may crash or the network drop just after commit, so the external write never happens. The application must let the user reconnect and see whether the transaction succeeded.
- Letting active long-duration transactions display data to users is desirable but compromises atomicity (p. 807).

### 17.5 Transaction Isolation

- Allowing concurrent updates complicates consistency. Serial execution is easier, but there are two good reasons for concurrency (pp. 807–809):
  - **Improved throughput and resource utilization.** CPU and disks work in parallel, so while one transaction does I/O on one disk, another uses the CPU and a third uses another disk. **Throughput** (transactions executed per unit time) rises, and processor and disk **utilization** rise (less idle time).
  - **Reduced waiting time.** Serially, a short transaction may wait behind a long one, giving unpredictable delays. Concurrency on different parts of the database reduces these delays and the **average response time** (average time from submission to completion).
- The motivation is the same as for multiprogramming in an operating system (p. 809).
- **Note 17.1 — Trends in concurrency** (p. 808): early computers had one processor and only apparent concurrency through OS time-sharing. Modern systems have many processors, each called a **core**; chips with several cores share memory, and parallel database systems contain several such systems (Chapter 20). Parallelism serves two purposes: running parts of one long query in parallel, and running many (often small) queries concurrently for many users (Chapters 21–23).
- Concurrency can violate isolation and destroy consistency even when each transaction is correct. The system controls interaction through **concurrency-control schemes** (Chapter 18). The chapter uses **schedules** to identify executions that ensure isolation (p. 809).
- Two transactions on the bank database (p. 809):

```text
T1: read(A);                 T2: read(A);
    A := A − 50;                 temp := A * 0.1;
    write(A);                    A := A − temp;
    read(B);                     write(A);
    B := B + 50;                 read(B);
    write(B).                    B := B + temp;
                                 write(B).
```

- With A = $1000 and B = $2000 (pp. 810–812):
  - **Schedule 1** (Figure 17.2), T1 then T2: final A = **$855**, B = **$2145**. A + B preserved.
  - **Schedule 2** (Figure 17.3), T2 then T1: final A = **$850**, B = **$2150**. A + B preserved.
- **Schedules** are execution sequences: the chronological order in which instructions run. A schedule must contain all instructions of its transactions and preserve each transaction's internal order (in T1, `write(A)` before `read(B)`). The book includes `commit` in schedules to show entry into the committed state (p. 810).
- **Serial schedules** have the instructions of each transaction together. For n transactions there are **n!** serial schedules. Footnote 1: the total number of possible schedules is much larger than n! (p. 811).
- With concurrency, the OS may context-switch between transactions at unpredictable points, so many interleavings are possible (p. 811).
- **Schedule 3** (Figure 17.4) is concurrent but reaches the same state as schedule 1, so A + B is preserved (pp. 811–812).
- **Schedule 4** (Figure 17.5) ends with A = **$950**, B = **$2100**: $50 has been gained, A + B is not preserved, and the state is inconsistent (pp. 812–813).
- Left to the OS, inconsistent schedules are possible. The concurrency-control component must ensure every executed schedule leaves the database consistent, by making sure it is equivalent to a serial schedule. Such schedules are **serializable** (p. 812).

### 17.6 Serializability

- Serial schedules are serializable; interleaved ones are harder to judge. Since transactions are programs, analysing their exact operations is hard, so only **read** and **write** matter. Between `read(Q)` and `write(Q)` a transaction may do any computation on its local copy of Q. Commit is ignored until Section 17.7, so schedules may show only reads and writes (Figure 17.6) (pp. 812–813).
- The section focuses on **conflict serializability** (p. 813).
- Consecutive instructions I (of Ti) and J (of Tj), i ≠ j. On different items they can be swapped freely. On the same item Q there are four cases (pp. 813–814):
  1. I = read(Q), J = read(Q): order does not matter; both read the same value.
  2. I = read(Q), J = write(Q): order matters; it decides whether Ti reads Tj's value.
  3. I = write(Q), J = read(Q): order matters, for the same reason.
  4. I = write(Q), J = write(Q): order does not affect Ti or Tj, but it affects the value the next `read(Q)` sees, and, if no later write follows, the final value of Q in the database.
- Only read–read pairs can be reordered freely. I and J **conflict** if they are operations by different transactions on the same data item and at least one is a write (p. 814).
- In schedule 3, T1's `write(A)` conflicts with T2's `read(A)`. T2's `write(A)` does not conflict with T1's `read(B)` (different items) (p. 814).
- Swapping two consecutive, nonconflicting instructions of different transactions gives an equivalent schedule S′. Swapping T2's `write(A)` with T1's `read(B)` in schedule 3 gives **schedule 5** (Figure 17.7), which produces the same final state from any initial state (p. 814).
- Further swaps (p. 815):
  - T1's `read(B)` with T2's `read(A)`;
  - T1's `write(B)` with T2's `write(A)`;
  - T1's `write(B)` with T2's `read(A)`.
  
  The result is **schedule 6** (Figure 17.8), a serial schedule identical to schedule 1 with only reads and writes shown. So schedule 3 is equivalent to a serial schedule (p. 815).
- If S can be transformed into S′ by swaps of nonconflicting instructions, S and S′ are **conflict equivalent** (footnote 2: the name distinguishes this from other equivalences) (p. 815).
- Not all serial schedules are conflict equivalent: schedules 1 and 2 are not (p. 816).
- S is **conflict serializable** if it is conflict equivalent to a serial schedule. Schedule 3 is conflict serializable (equivalent to schedule 1) (p. 816).
- **Schedule 7** (Figure 17.9) of T3 and T4 is not conflict serializable: it is equivalent to neither <T3, T4> nor <T4, T3> (p. 816).
- **Precedence graph** G = (V, E). V is the set of transactions in the schedule. E has an edge Ti → Tj if one of these holds (p. 816):
  1. Ti executes write(Q) before Tj executes read(Q).
  2. Ti executes read(Q) before Tj executes write(Q).
  3. Ti executes write(Q) before Tj executes write(Q).
- An edge Ti → Tj means Ti must appear before Tj in any equivalent serial schedule (p. 816).
- Schedule 1's graph has the single edge T1 → T2; schedule 2's has T2 → T1 (Figure 17.10). Schedule 4's graph (Figure 17.11) has T1 → T2 (T1 reads A before T2 writes A) and T2 → T1 (T2 reads B before T1 writes B) (pp. 816–817).
- **Test**: a cycle means not conflict serializable; no cycle means conflict serializable. A serializability order is any linear order consistent with the graph's partial order, found by **topological sorting**. There may be several (Figure 17.12) (p. 817).
- Cycle detection based on depth-first search takes on the order of **n²** operations, n = number of transactions. Footnote 3: measured in edges (actual conflicts), DFS cycle detection is linear (p. 817).
- Schedules 1 and 2 have acyclic graphs; schedule 4 has a cycle and is not conflict serializable (p. 817).
- **Same outcome, not conflict equivalent.** T5 transfers $10 from B to A. In **schedule 8** (Figure 17.13), T5's `write(B)` conflicts with T1's `read(B)` (edge T5 → T1) and T1's `write(A)` conflicts with T5's `read(A)` (edge T1 → T5). The graph has a cycle, so schedule 8 is not conflict serializable. Yet schedule 8 and the serial <T1, T5> both end with A = **$960** and B = **$2040** (p. 817).
- Seeing that requires analysing the computation, not just reads and writes. Here it works because increment and decrement **commute**, but in general a transaction may be complex SQL or a Java program with JDBC, so such analysis is hard and expensive (p. 818).
- **View equivalence** is another definition based only on reads and writes, leading to **view serializability**. It is not used in practice because of its computational complexity; footnote 4: testing view serializability is **NP-complete**. Details are deferred to Chapter 18. Schedule 8 is **not view serializable** either (pp. 818–819).

### 17.7 Transaction Isolation and Atomicity

- So far no failures were assumed. If Ti fails, its effects must be undone for atomicity, and any Tj **dependent** on Ti (Tj read data written by Ti) must also be aborted. That restricts which schedules are allowed (p. 819).

**17.7.1 Recoverable Schedules**

- **Schedule 9** (Figure 17.14) is a **partial schedule** (no commit or abort for T6). T7 executes only `read(A)` and commits immediately, while T6 is still active. If T6 then fails, T7 (which read T6's A) must be aborted, but it has already committed. Recovery is impossible (pp. 819–820).
- Schedule 9 is **nonrecoverable**. A **recoverable schedule** is one where, for each pair Ti, Tj such that Tj reads a data item previously written by Ti, **the commit of Ti appears before the commit of Tj**. To be recoverable, T7 would have to delay its commit until after T6 commits (p. 820).

**17.7.2 Cascadeless Schedules**

- Even a recoverable schedule may force several rollbacks. In **schedule 10** (Figure 17.15), T8 writes A, T9 reads it and writes A, T10 reads T9's A. If T8 then fails, T9 must roll back (depends on T8), and T10 must roll back (depends on T9). A single failure causing a series of rollbacks is **cascading rollback** (p. 820).
- Cascading rollback undoes a lot of work. **Cascadeless schedules** prevent it: for each pair Ti, Tj such that Tj reads a data item previously written by Ti, **the commit of Ti appears before the read of Tj**. Every cascadeless schedule is also recoverable (p. 821).

### 17.8 Transaction Isolation Levels

- Serializability lets programmers ignore concurrency: if each transaction preserves consistency alone, serializability preserves it under concurrency. But serializability protocols may allow too little concurrency, so weaker levels are used, at the cost of more burden on the programmer (p. 821).
- SQL lets a transaction run nonserializably with respect to others, e.g. at **read uncommitted**, which allows reading data written by uncommitted transactions. Intended for long transactions whose results need not be precise and which would otherwise delay others (p. 821).
- The levels specified by the SQL standard (p. 821):
  - **Serializable** usually ensures serializable execution, but some systems implement it in a way that may, in certain cases, allow nonserializable executions.
  - **Repeatable read** allows only committed data to be read and requires that between two reads of a data item by a transaction, no other transaction may update it. It may still not be serializable: a search on a condition may find some of the data inserted by a committed transaction but not other data inserted by that same transaction.
  - **Read committed** allows only committed data to be read but does not require repeatable reads: between two reads, another transaction may update the item and commit.
  - **Read uncommitted** allows uncommitted data to be read. It is the lowest level SQL allows.
- **All** these levels disallow **dirty writes**: writes to a data item already written by another transaction that has not yet committed or aborted (p. 822).
- Many systems run at **read committed by default**. The level can be set explicitly, as the **first statement of a transaction** (p. 822):

```sql
-- Oracle, PostgreSQL, SQL Server
set transaction isolation level serializable;

-- Oracle also
alter session set isolation level = serializable;
```

  DB2 uses "change isolation level" with its own abbreviations (p. 822).
- Most databases commit each statement automatically. Autocommit must be off to group statements. **`start transaction`** makes subsequent statements, until `commit` or `rollback`, one transaction. SQL Server uses `begin transaction`; Oracle and PostgreSQL treat `begin` as `start transaction` (p. 822).
- JDBC: `setAutoCommit(false)` / `setAutoCommit(true)` on `Connection`, and `setTransactionIsolation(int level)` with `Connection.TRANSACTION_SERIALIZABLE`, `TRANSACTION_REPEATABLE_READ`, `TRANSACTION_READ_COMMITTED` or `TRANSACTION_READ_UNCOMMITTED` (the extraction shows the underscores as spaces) (p. 822).
- Ensuring serializability may make transactions wait or abort, so a designer may accept a weaker level for performance. This makes sense if the possible inconsistency is irrelevant to the application (pp. 822–823).
- If the implementation ensures serializability, users need not know its details beyond performance. But some systems implement a weaker level even when serializable is set; with weaker levels, explicit or implicit, the designer must know implementation details to avoid inconsistency (p. 823).

### 17.9 Implementation of Isolation Levels

- Concurrency-control policies ensure only acceptable schedules are generated, however the OS time-shares the CPU (p. 823).
- **Trivial policy**: lock the whole database before starting and release after commit. Only serial schedules result; they are trivially serializable, recoverable and cascadeless. But concurrency is nil and performance poor (p. 823).
- Goal: a high degree of concurrency while all generated schedules are **conflict or view serializable, recoverable and cascadeless**. Details are in Chapter 18 (p. 823).

**17.9.1 Locking**

- Lock only the data items accessed, holding locks long enough for serializability but not so long as to hurt performance. SQL statements whose items depend on a `where` clause complicate this (Section 17.10) (pp. 823–824).
- **Two-phase locking** (Chapter 18): a growing phase that acquires locks and releases none, then a shrinking phase that releases and acquires none. In practice locks are usually released only when the transaction commits or aborts (p. 824).
- **Shared** locks for reading and **exclusive** locks for writing. Many transactions may hold shared locks on an item at once; an exclusive lock is granted only if no other transaction holds any lock on it. With two-phase locking this allows concurrent reads while keeping serializability (p. 825).
- **Note 17.2 — Serializability in the real world** (p. 824): an online shop may show an item in stock that is gone by checkout, a **nonrepeatable read** from the database view. Airline seat selection shows a snapshot of seat availability while others change it; the transactions are not serializable (each traveler read data the other later updated, a cycle in the precedence graph), but conflicts are rare and resolved by retrying. Serializing seat selection per flight would cause long waits. The practical design splits the work into a user-interaction part and a database part that checks the chosen seats are still free and updates them. Serializability is ensured only for the transactions that run on the database without user interaction.

**17.9.2 Timestamps**

- Each transaction gets a **timestamp**, typically when it begins. Each data item has a **read timestamp** (largest timestamp of transactions that read it) and a **write timestamp** (timestamp of the transaction that wrote the current value). Conflicting accesses must follow timestamp order; when that is impossible, offending transactions are aborted and restarted with a new timestamp (p. 825).

**17.9.3 Multiple Versions and Snapshot Isolation**

- Keeping several versions lets a transaction read an older version instead of one written by an uncommitted transaction or by a transaction later in the serialization order. **Snapshot isolation** is a widely used multiversion technique (p. 825).
- Each transaction conceptually gets its own **snapshot** of the database when it begins, reads from it, and its updates appear only in its own version. Footnote 5: the database is not actually copied; versions are kept only for changed items (p. 825).
- When T becomes partially committed, it commits **only if no other concurrent transaction has modified data that T intends to update**; otherwise it aborts (p. 825).
- Reads never wait, read-only transactions cannot be aborted, and reads do not make later updates by others wait. Since most transactions are read-only or read more than they write, this often beats locking (p. 825).
- The problem: snapshot isolation provides **too much isolation**. In a serializable execution, either T sees all of T′'s updates or vice versa. Under snapshot isolation neither may see the other's. If T reads an item T′ updates and T′ reads an item T updates, both may miss each other's update and leave an inconsistent state no serial execution could produce (Chapter 18) (p. 826).
- Oracle, PostgreSQL and SQL Server offer snapshot isolation. Oracle, and PostgreSQL before 9.1, implement **serializable** using snapshot isolation, so in exceptional cases a nonserializable execution is allowed. SQL Server adds a separate level called **snapshot**. PostgreSQL after 9.1 uses **serializable snapshot isolation**, which keeps the benefits while ensuring serializability (p. 826).

### 17.10 Transactions as SQL Statements

- The simple model had a fixed set of data items. SQL `insert` creates and `delete` removes data. Both are writes, but they interact with other transactions differently (p. 826).
- Query: find instructors earning more than $90,000. In the sample `instructor` relation only **Einstein** and **Brandt** qualify (p. 826):

```sql
select ID, name
from instructor
where salary > 90000;
```

- Concurrently another user inserts James (p. 827):

```sql
insert into instructor values ('11111', 'James', 'Marketing', 100000);
```

- The result depends on whether the insert comes first. The transactions clearly conflict, but the simple model does not capture it. This is the **phantom phenomenon**: a conflict on "phantom" data (p. 827).
- In SQL, the tuples referenced are determined by a `where` predicate, so the same transaction may reference different items on different runs. With T = the query and T′ = the insert: if T′ comes first there is an edge T′ → T; if T comes first there is **no edge**, despite the phantom conflict forcing T before T′ (p. 827).
- So concurrency control must consider not only the tuples accessed but also the **information used to find them**, which inserts, deletes, or (for an index) updates to a search key can change. With locking, the structures tracking a relation's tuples and the index structures must be locked; index-locking protocols that keep concurrency high are in Section 18.4.3 (p. 827).
- Second example: the query above and (p. 827)

```sql
update instructor
set salary = salary * 0.9
where name = 'Wu';
```

- If the query scans the whole relation it reads Wu's tuple and conflicts with the update. With an index on salary it reaches only tuples with salary > 90000 and never touches Wu, whose salary is **$90,000** before and **$81,000** after the update. Conflict would then depend on a low-level query-processing choice unrelated to the statements' meaning (pp. 827–828).
- The alternative: treat an insert, delete or update as conflicting with a **predicate** on a relation if it could change the set of tuples the predicate selects. For "salary > 90000", raising Wu's salary above $90,000, or lowering Einstein's to $90,000 or below, would conflict. This is **predicate locking**, often implemented with locks on index nodes (Section 18.4.3) (p. 828).

### 17.11 Summary

- A transaction is a unit of program execution that accesses and possibly updates data; understanding it is key to correct updates under concurrency and failures (p. 828).
- ACID: atomicity (all or none, no partially executed state after failure), consistency (a transaction alone keeps a consistent database consistent), isolation (each transaction has the impression no other runs concurrently), durability (committed updates are not lost) (p. 828).
- Concurrency improves throughput and utilization and reduces waiting time (p. 828).
- Storage is volatile (RAM, lost on crash), non-volatile (disk, survives crashes but can be lost in disk crashes) or stable (never lost). Online stable storage is approximated by mirrored disks or other RAID; offline by multiple tape copies in physically secure locations (pp. 828–829).
- Serial execution preserves consistency. A schedule abstracts the key read and write actions. Concurrent schedules must be equivalent to some serial schedule; that is serializability, with conflict and view variants (p. 829).
- Serializability is ensured by concurrency-control policies. Conflict serializability is tested with a precedence graph (no cycles), but more efficient policies exist for enforcing it (p. 829).
- Schedules must be **recoverable** (if a sees b's effects and b aborts, a aborts too) and preferably **cascadeless**, ensured by reading only committed data (p. 829).
- Techniques: locking, timestamp ordering, snapshot isolation. Weaker isolation levels trade a risk of inconsistency for performance. SQL insert, delete and update need extra care because of the phantom phenomenon (pp. 829–830).

## Key terms

| Term | Meaning |
|---|---|
| Transaction | A unit of program execution that accesses and possibly updates various data items, delimited by begin transaction and end transaction (p. 799) |
| Atomicity | Either all operations of the transaction are reflected properly in the database, or none are (p. 800) |
| Consistency | Execution of a transaction in isolation preserves the consistency of the database; the programmer's responsibility (pp. 800, 802) |
| Isolation | For every pair Ti, Tj it appears to Ti that Tj finished before Ti started or started after Ti finished (p. 800) |
| Durability | After successful completion, changes persist even if there are system failures (p. 801) |
| ACID properties | The four properties above, named by their initials (p. 801) |
| read(X) / write(X) | Transfer item X from the database into the transaction's buffer variable X / from the buffer variable back to the database (p. 801) |
| Inconsistent state | A state that no longer reflects a real state of the world, e.g. A = $950, B = $2000 mid-transfer (p. 802) |
| Log | Disk file recording, for each modification, transaction id, item id, old value and new value, written before the database is modified (pp. 803, 805) |
| Recovery system | Component that ensures atomicity and durability (p. 803) |
| Concurrency-control system | Component that ensures isolation (p. 804) |
| Volatile storage | Does not usually survive crashes; main memory, cache (p. 804) |
| Non-volatile storage | Survives crashes; disk, flash, optical, tape; still subject to failure (p. 804) |
| Stable storage | Information never lost; approximated by replication on media with independent failure modes (p. 804) |
| Aborted / rolled back | Did not complete successfully / its changes have been undone (p. 805) |
| Committed | Completed successfully; its effects can no longer be undone by aborting (p. 805) |
| Compensating transaction | A transaction that undoes a committed one's effects, e.g. subtract $20 after adding $20; written by the user (p. 805) |
| Active | Initial state, while executing (p. 806) |
| Partially committed | State after the final statement has executed (p. 806) |
| Failed | State after normal execution is found impossible (p. 806) |
| Aborted (state) | After rollback, database restored to its prior state (p. 806) |
| Terminated | Committed or aborted (p. 806) |
| Restart / kill | Options after abort: rerun as a new transaction (external error) or abandon (internal logic error, bad input, missing data) (p. 807) |
| Observable external write | A write seen outside the database (screen, email), allowed only after commit (p. 807) |
| Throughput | Number of transactions executed in a given amount of time (p. 808) |
| Average response time | Average time for a transaction to complete after submission (p. 809) |
| Schedule | Chronological order of instruction execution, containing all instructions of its transactions in their internal order (p. 810) |
| Serial schedule | Each transaction's instructions appear together; n! of them for n transactions (p. 811) |
| Serializable schedule | A schedule equivalent to a serial schedule (p. 812) |
| Conflict | Two operations by different transactions on the same data item, at least one a write (p. 814) |
| Conflict equivalent | Transformable into each other by swaps of consecutive nonconflicting instructions (p. 815) |
| Conflict serializable | Conflict equivalent to some serial schedule (p. 816) |
| Precedence graph | Directed graph with transactions as vertices and Ti → Tj for each W–R, R–W, W–W pair on the same item with Ti first (p. 816) |
| Topological sorting | Finding a linear order consistent with the graph's partial order; gives the serializability order (p. 817) |
| View serializability | Serializability under view equivalence; NP-complete to test, not used in practice (p. 818) |
| Dependent transaction | Tj is dependent on Ti if Tj has read data written by Ti (p. 819) |
| Partial schedule | A schedule that omits the commit or abort of some transaction (p. 819) |
| Recoverable schedule | Whenever Tj reads an item previously written by Ti, Ti commits before Tj commits (p. 820) |
| Cascading rollback | A single transaction failure leading to a series of rollbacks (p. 820) |
| Cascadeless schedule | Whenever Tj reads an item previously written by Ti, Ti commits before Tj reads it (p. 821) |
| Serializable (level) | Usually ensures serializable execution; some systems allow nonserializable cases (p. 821) |
| Repeatable read | Only committed data read; no other transaction updates an item between two reads of it (p. 821) |
| Read committed | Only committed data read; repeatable reads not required (p. 821) |
| Read uncommitted | Uncommitted data may be read; lowest SQL level (p. 821) |
| Dirty write | A write to an item already written by another transaction that has not yet committed or aborted; forbidden at all levels (p. 822) |
| Two-phase locking | Acquire locks without releasing, then release without acquiring (p. 824) |
| Shared / exclusive lock | Lock for reading, compatible with other shared locks / lock for writing, granted only if no other lock is held (p. 825) |
| Read / write timestamp | Largest timestamp of readers / timestamp of the writer of the current value (p. 825) |
| Snapshot isolation | Each transaction reads its own snapshot from its start; commits only if no concurrent transaction modified data it intends to update (p. 825) |
| Serializable snapshot isolation | PostgreSQL (after 9.1) variant that keeps snapshot benefits while ensuring serializability (p. 826) |
| Phantom phenomenon | A conflict on "phantom" data, e.g. a predicate query and an insert of a matching tuple (p. 827) |
| Predicate locking | Treating a write as conflicting with a predicate if it could change the tuples the predicate selects (p. 828) |

## Highlights — must know

### ACID and who enforces it (pp. 800–804)

| Property | Definition (book wording) | Responsible |
|---|---|---|
| Atomicity | All operations reflected properly, or none | Recovery system (log, undo) |
| Consistency | A transaction executed in isolation preserves consistency | Application programmer (helped by integrity constraints) |
| Isolation | It appears to Ti that Tj finished before Ti started or started after Ti finished | Concurrency-control system |
| Durability | After successful completion, changes persist despite failures | Recovery system |

Durability is guaranteed by either writing the updates to disk before completion, or writing enough information to disk to reconstruct them on restart (p. 803). Log records must reach stable storage **before** the database on disk is changed (p. 805).

### The transfer and its invariant (p. 802)

Ti transfers $50 from A to B, invariant **A + B constant**. With A = $1000, B = $2000:

| Moment | A | B | A + B |
|---|---|---|---|
| Before Ti | 1000 | 2000 | 3000 |
| After write(A), before write(B) (failure point) | 950 | 2000 | 2950 (inconsistent) |
| After Ti | 950 | 2050 | 3000 |

### Transaction states (p. 806)

| State | Entered when |
|---|---|
| Active | Initial; while executing |
| Partially committed | Final statement executed (output may still be in memory) |
| Committed | Last of the recovery information written to disk |
| Failed | Normal execution can no longer proceed |
| Aborted | Rolled back, database restored; then restart (new transaction) or kill |

Terminated = committed or aborted. It is a description, not a sixth state (p. 806).

### Schedules 1–4: final values (pp. 810–813)

Initial A = $1000, B = $2000. T1 moves $50 from A to B; T2 moves 10% of A from A to B.

| Schedule | Kind | Final A | Final B | A + B |
|---|---|---|---|---|
| 1 (Fig. 17.2) | Serial T1, T2 | 855 | 2145 | 3000 |
| 2 (Fig. 17.3) | Serial T2, T1 | 850 | 2150 | 3000 |
| 3 (Fig. 17.4) | Concurrent, equivalent to schedule 1 | 855 | 2145 | 3000 |
| 4 (Fig. 17.5) | Concurrent, inconsistent | 950 | 2100 | 3050 ($50 gained) |

The final values are the book's. The intermediate values in the Illustrations section are computed from the instructions.

### The four instruction pairs on the same item Q (pp. 813–814)

| I (Ti) | J (Tj) | Order matters? | Why |
|---|---|---|---|
| read(Q) | read(Q) | No | Both read the same value |
| read(Q) | write(Q) | Yes | Decides whether Ti reads Tj's value |
| write(Q) | read(Q) | Yes | Decides whether Tj reads Ti's value |
| write(Q) | write(Q) | Yes | Affects the next read(Q) and, if last, the final value of Q |

Conflict = different transactions, same item, at least one write (p. 814).

### Precedence-graph test (pp. 816–817)

1. One vertex per transaction.
2. Edge Ti → Tj if, on some item Q, Ti does write(Q) before Tj's read(Q), or read(Q) before Tj's write(Q), or write(Q) before Tj's write(Q).
3. Cycle → not conflict serializable. No cycle → conflict serializable.
4. Topological sort gives a serializability order; there may be several.

Cost: order n² with DFS in terms of transactions, linear in terms of edges (p. 817).

| Schedule | Edges | Verdict |
|---|---|---|
| 1 | T1 → T2 | Conflict serializable (it is serial) |
| 2 | T2 → T1 | Conflict serializable (it is serial) |
| 3 | T1 → T2 (on A and on B) | Conflict serializable, equivalent to schedule 1 |
| 4 | T1 → T2 (read(A) before write(A)), T2 → T1 (read(B) before write(B)) | Cycle; not conflict serializable |
| 7 | T3 → T4 (read(Q) before write(Q)), T4 → T3 (write(Q) before write(Q)) | Cycle; not conflict serializable |
| 8 | T5 → T1 (on B), T1 → T5 (on A) | Cycle; not conflict serializable, not view serializable, but same result as <T1, T5> |

The edges for schedule 7 are derived from the graph rules; the book states only that it matches neither serial order (p. 816).

### Schedule 8 (pp. 817–819)

T5 transfers $10 from B to A. Schedule 8 and the serial <T1, T5> both end with **A = $960, B = $2040**. The equality comes from addition and subtraction commuting, which a read/write-based test cannot see. This shows that less stringent equivalences than conflict equivalence exist (p. 818).

### Recoverable vs cascadeless (pp. 820–821)

For every Tj that reads an item previously written by Ti:

| Property | Requirement |
|---|---|
| Recoverable | commit(Ti) before **commit**(Tj) |
| Cascadeless | commit(Ti) before **read**(Tj) |

Cascadeless ⇒ recoverable (p. 821). Schedule 9 is nonrecoverable; schedule 10 is (as far as shown) exposed to cascading rollback.

### SQL isolation levels (pp. 821–822)

| Level | What it guarantees (book) |
|---|---|
| Serializable | Usually serializable execution; some implementations allow exceptions |
| Repeatable read | Committed data only; no update by others between two reads of an item; may miss some of another committed transaction's inserts while seeing others |
| Read committed | Committed data only; an item may change between two reads |
| Read uncommitted | Uncommitted data may be read |
| All levels | No dirty writes |

The chapter does not print the standard's phenomena table. Mapping the definitions above onto the usual phenomena gives the following; the dirty-read and nonrepeatable-read columns follow directly from the book's wording, and the phantom column from the repeatable-read example and Section 17.10. Elmasri's Table 20.1 gives the same matrix:

| Level | Dirty read | Nonrepeatable read | Phantom |
|---|---|---|---|
| Read uncommitted | possible | possible | possible |
| Read committed | no | possible | possible |
| Repeatable read | no | no | possible |
| Serializable | no | no | no |

Defaults and syntax: many systems default to read committed; `set transaction isolation level …` must be the first statement of the transaction; `start transaction` groups statements once autocommit is off (p. 822).

### Implementation mechanisms (pp. 823–826)

| Mechanism | Idea | Trade-off |
|---|---|---|
| Lock whole database | One transaction at a time | Serial, recoverable, cascadeless, no concurrency |
| Two-phase locking with shared/exclusive locks | Growing then shrinking phase; locks usually held to commit/abort | Ensures serializability; readers share, writers exclude |
| Timestamps | Conflicting accesses follow timestamp order; read and write timestamps per item | Offenders abort and restart with a new timestamp |
| Snapshot isolation | Read own snapshot; commit only if no concurrent transaction modified items you intend to update | Reads never wait, read-only never aborts; can allow nonserializable executions |

### Phantom example (pp. 826–828)

- Query `salary > 90000` returns Einstein and Brandt. A concurrent insert of ('11111', 'James', 'Marketing', 100000) conflicts with it, but if the query runs first, the precedence graph has no edge.
- Wu's update from $90,000 to $81,000 conflicts with a full scan but not with an index lookup on salary. Predicate-based conflict removes this dependence on the access path.

## Illustrations

Transaction state diagram (Figure 17.1, p. 806):

```text
                         +----------------------+          +-------------+
                    +--->| partially committed  |--------->|  committed  |
                    |    +----------------------+          +-------------+
                    |               |
             +------------+         |
  start ---->|   active   |         |
             +------------+         |
                    |               v
                    |         +------------+          +-------------+
                    +-------->|   failed   |--------->|   aborted   |
                              +------------+          +-------------+
                                                       restart (new txn) or kill
```

Schedule 1 (Figure 17.2, p. 810), serial T1 then T2, A = 1000, B = 2000 at start. Values in the right-hand column are computed:

```text
 T1                 T2                    A      B
 read(A)                                 1000   2000
 A := A − 50
 write(A)                                 950
 read(B)
 B := B + 50
 write(B)                                       2050
 commit
                    read(A)
                    temp := A * 0.1             (temp = 95)
                    A := A − temp
                    write(A)              855
                    read(B)
                    B := B + temp
                    write(B)                    2145
                    commit                855   2145   sum 3000
```

Schedule 2 (Figure 17.3, p. 811), serial T2 then T1:

```text
 T1                 T2                    A      B
                    read(A)              1000   2000
                    temp := A * 0.1             (temp = 100)
                    A := A − temp
                    write(A)              900
                    read(B)
                    B := B + temp
                    write(B)                    2100
                    commit
 read(A)
 A := A − 50
 write(A)                                 850
 read(B)
 B := B + 50
 write(B)                                       2150
 commit                                   850   2150   sum 3000
```

Schedule 3 (Figure 17.4, p. 812), concurrent and equivalent to schedule 1:

```text
 T1                 T2                    A      B
 read(A)                                 1000   2000
 A := A − 50
 write(A)                                 950
                    read(A)                             (reads 950)
                    temp := A * 0.1             (temp = 95)
                    A := A − temp
                    write(A)              855
 read(B)                                                (reads 2000)
 B := B + 50
 write(B)                                       2050
 commit
                    read(B)                             (reads 2050)
                    B := B + temp
                    write(B)                    2145
                    commit                855   2145   sum 3000
```

Schedule 4 (Figure 17.5, p. 813), concurrent and inconsistent:

```text
 T1                 T2                    A      B
 read(A)                                 1000   2000    (T1 reads 1000)
 A := A − 50                                            (T1 local A = 950)
                    read(A)                             (T2 reads 1000)
                    temp := A * 0.1             (temp = 100)
                    A := A − temp
                    write(A)              900
                    read(B)                             (T2 reads 2000)
 write(A)                                 950           (T2's write is lost)
 read(B)                                                (T1 reads 2000)
 B := B + 50
 write(B)                                       2050
 commit
                    B := B + temp                       (2000 + 100)
                    write(B)                    2100    (T1's write is lost)
                    commit                950   2100   sum 3050
```

From schedule 3 to serial schedule 6 by swapping nonconflicting pairs (Figures 17.6–17.8, pp. 814–815):

```text
 Schedule 3 (r/w only)     Schedule 5                Schedule 6 (= schedule 1)
 T1         T2             T1         T2             T1         T2
 read(A)                   read(A)                   read(A)
 write(A)                  write(A)                  write(A)
            read(A)                   read(A)        read(B)
            write(A)       read(B)                   write(B)
 read(B)                              write(A)                  read(A)
 write(B)                  write(B)                             write(A)
            read(B)                   read(B)                   read(B)
            write(B)                  write(B)                  write(B)

 3 -> 5: swap T2 write(A) with T1 read(B)      (different items)
 5 -> 6: swap T1 read(B)  with T2 read(A)
         swap T1 write(B) with T2 write(A)
         swap T1 write(B) with T2 read(A)
```

Schedule 7 (Figure 17.9, p. 816):

```text
 T3          T4
 read(Q)
             write(Q)
 write(Q)
```

Precedence graphs (Figures 17.10 and 17.11, pp. 816–817):

```text
 (a) schedule 1          (b) schedule 2          schedule 4

  T1 ----> T2             T2 ----> T1             T1 ----A----> T2
                                                     <---B-----
  no cycle                no cycle                cycle: not conflict serializable
```

Topological sorting (Figure 17.12, p. 817). The figure's arrows are lost in the extraction; the edges below are reconstructed from the two orderings the book gives:

```text
 (a) graph               (b) order 1     (c) order 2

        Ti                   Ti              Ti
       /  \                  Tj              Tk
      v    v                 Tk              Tj
     Tj    Tk                Tm              Tm
       \  /
        vv
        Tm
```

Schedule 8 (Figure 17.13, p. 819). Intermediate values computed from A = 1000, B = 2000:

```text
 T1                 T5                    A      B
 read(A)                                 1000   2000
 A := A − 50
 write(A)                                 950
                    read(B)
                    B := B − 10
                    write(B)                    1990
 read(B)                                                (reads 1990)
 B := B + 50
 write(B)                                       2040
                    read(A)                             (reads 950)
                    A := A + 10
                    write(A)              960
                                          960   2040    same as serial <T1, T5>

 precedence graph:  T1 ----A----> T5      cycle, yet the result equals <T1, T5>
                       <---B-----
```

Schedule 9, nonrecoverable (Figure 17.14, p. 820):

```text
 T6          T7
 read(A)
 write(A)
             read(A)      <- reads T6's uncommitted A
             commit       <- commits while T6 is active
 read(B)
 ...         if T6 now fails, T7 cannot be aborted
```

Schedule 10, cascading rollback (Figure 17.15, p. 820):

```text
 T8          T9          T10
 read(A)
 read(B)
 write(A)
             read(A)                  T9 depends on T8
             write(A)
                         read(A)      T10 depends on T9
 abort                                -> roll back T8, then T9, then T10
```

Containment of the two recoverability classes (from the definitions, p. 821):

```text
+-----------------------------------------------------+
| all schedules                                       |
|   schedule 9 (nonrecoverable)                       |
|  +-----------------------------------------------+  |
|  | recoverable: writer commits before reader     |  |
|  |              commits                          |  |
|  |  +-----------------------------------------+  |  |
|  |  | cascadeless: writer commits before      |  |  |
|  |  |              reader reads               |  |  |
|  |  +-----------------------------------------+  |  |
|  +-----------------------------------------------+  |
+-----------------------------------------------------+
```

Phantom conflict (pp. 826–827):

```text
 T  (query)                               T' (insert)
 select ID, name from instructor
 where salary > 90000;
   -> Einstein, Brandt
                                          insert ('11111','James','Marketing',100000)

 T' first:  T' -> T in the precedence graph (T sees James)
 T first:   no edge at all, though T must be serialized before T'
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 17 | Elmasri & Navathe [Ch 20](../course_book/ch20-transaction-processing-concepts.md) |
|---|---|---|
| Running example | Bank accounts A and B, $50 transfer and 10% transfer, invariant A + B | Airline seats on flights X and Y with N and M reservations (§20.1.3) |
| Operations | `read(X)`, `write(X)`, `commit` | `read_item(X)`, `write_item(X)`, with the buffer steps spelled out (§20.1.2) |
| Schedule notation | Two-dimensional tables, one column per transaction, time going down | Linear strings such as `r1(X); w2(Y); c1` (§20.4.1) |
| States | Active, partially committed, failed, **aborted**, committed; "terminated" means committed or aborted | Active, partially committed, committed, failed, **terminated** as a state (Figure 20.4, §20.2.1) |
| Concurrency problems | Shown through schedule 4 and the A + B sum; no named list | Named: lost update, temporary update (dirty read), incorrect summary, unrepeatable read (§20.1.3) |
| Log and commit point | Brief (§17.4); details in Ch 19 | Log record types and commit point with force-writing (§20.2.2–20.2.3) |
| ACID responsibility | Consistency by the programmer; atomicity and durability by recovery; isolation by concurrency control | Same split; consistency by programmers plus the integrity-constraint module (§20.3) |
| Conflict and serializability | Conflict via the four read/write cases; conflict equivalence via **swapping nonconflicting instructions** | Conflict equivalence as "same order of every conflicting pair" (§20.5.1); same idea, different formulation |
| Precedence graph | Same name, same three edge rules, DFS cycle detection n² | Same, called precedence or serialization graph, Algorithm 20.1 (§20.5.2) |
| Commutative operations | Schedule 8 (T1, T5): same result, not conflict or view serializable | Schedule Sh debit-credit example (§20.5.5); also defines result equivalence |
| View serializability | Named only; NP-complete; details in Ch 18 | Defined with its three conditions, blind writes, schedule Sg; NP-hard (§20.5.4) |
| Recoverability | Recoverable and cascadeless only | Recoverable ⊇ cascadeless ⊇ **strict** (§20.4.2) |
| Isolation levels | Four SQL levels by guarantee; dirty writes forbidden at all; many systems default to read committed | Table 20.1 of dirty read / nonrepeatable read / phantom; default stated as SERIALIZABLE; also levels 0–3 (§20.3, §20.6) |
| SQL syntax | `set transaction isolation level`, `start transaction`, JDBC `setAutoCommit` / `setTransactionIsolation` | `SET TRANSACTION` with access mode and DIAGNOSTIC SIZE, embedded SQL example (§20.6) |
| Implementation preview | Locking (2PL, shared/exclusive), timestamps, snapshot isolation with its "neither sees the other's update" anomaly, vendor behaviour (Oracle, PostgreSQL 9.1, SQL Server) | Lists protocols (§20.5.3); snapshot isolation said to prevent phantoms (§20.6); details in Ch 21 |
| Phantoms | Predicate reads, the Einstein/Brandt/James and Wu examples, predicate locking | Defined in §20.6 with the WHERE-condition example |

Silberschatz is the better reference for **concrete numbers** (the A/B tables), the **swap-based** view of conflict equivalence, **compensating transactions and external writes**, and **how real systems implement "serializable"**. Elmasri goes further on **named anomalies**, the **log**, **strict schedules**, and the formal definition of **view serializability**.

## Common pitfalls

- **Treating "terminated" as a state in Silberschatz.** It only means committed or aborted. Elmasri does draw it as a state (pp. 806; E&N p. 754).
- **Thinking partially committed means safe.** The output may still be in memory; the transaction can still fail and abort (p. 806).
- **Expecting the DBMS to undo a committed transaction.** It cannot; a compensating transaction is the user's responsibility and is not always possible (p. 805).
- **Expecting serial schedules to give the same result.** Schedules 1 and 2 both preserve A + B but end in different states ($855/$2145 vs $850/$2150), and they are not conflict equivalent (pp. 810, 816).
- **Counting read–read as a conflict.** Only pairs with at least one write on the same item, from different transactions, conflict (p. 814).
- **Swapping instructions of the same transaction.** Only consecutive instructions of *different* transactions may be swapped (p. 814).
- **Reading "no cycle" as "serial".** No cycle means conflict serializable; the schedule can still be interleaved (schedule 3) (pp. 815–817).
- **Assuming "not conflict serializable" means "wrong result".** Schedule 8 ends in the same state as <T1, T5> because the operations commute (p. 817).
- **Mixing up recoverable and cascadeless.** Recoverable compares commit with *commit*; cascadeless compares commit with *read* (pp. 820–821).
- **Assuming SQL "serializable" always is.** Oracle and pre-9.1 PostgreSQL implement it with snapshot isolation, which can allow nonserializable executions (pp. 823, 826).
- **Thinking snapshot isolation is too weak because it isolates too little.** The book's point is the opposite: it isolates *too much*, so neither of two transactions may see the other's update (p. 826).
- **Forgetting that dirty writes are forbidden even at read uncommitted** (p. 822).
- **Setting the isolation level mid-transaction.** It must be the first statement (p. 822).
- **Assuming tuple-level conflicts catch everything.** Predicate queries conflict with inserts of matching tuples (phantoms), and whether an update conflicts can depend on the access path unless predicates are locked (pp. 827–828).

## Self-check

1. State the four ACID properties as the book defines them, and say which component is responsible for each.
2. With A = $1000 and B = $2000, what are A and B if Ti fails after `write(A)` and before `write(B)`, and why is that state a problem?
3. Name the five transaction states, and say when a transaction moves from partially committed to committed.
4. Give the final A and B for schedules 1, 2 and 4 with A = $1000 and B = $2000. Which is inconsistent and why?
5. Which of the four read/write pairs on the same item can be swapped, and what is the definition of a conflict?
6. Draw the precedence graph of schedule 4 and state the verdict.
7. Why is schedule 8 not conflict serializable even though it gives the same result as <T1, T5>?
8. Define recoverable and cascadeless schedules. Why is schedule 9 nonrecoverable?
9. What does repeatable read guarantee, and what can still go wrong under it? What do all four SQL levels forbid?
10. Explain the phantom phenomenon with the book's instructor example, and why the Wu update shows that tuple-level conflict detection is not enough.

<details><summary>Answers</summary>

1. Atomicity: all operations reflected or none. Consistency: a transaction run in isolation preserves consistency. Isolation: to Ti it appears that each Tj finished before Ti started or started after Ti finished. Durability: after successful completion the changes persist despite failures. Atomicity and durability belong to the recovery system, isolation to the concurrency-control system, and consistency of an individual transaction to the application programmer (pp. 800–804).
2. A = $950 and B = $2000, so $50 has been destroyed and A + B is no longer preserved. It is an inconsistent state that does not reflect the real world; atomicity ensures it is never visible outside the running transaction, using the log to restore old values (pp. 802–803).
3. Active, partially committed, failed, aborted, committed. After the final statement it is partially committed; it becomes committed when the last of the information needed to recreate its updates after a failure has been written to disk (p. 806).
4. Schedule 1: $855 / $2145. Schedule 2: $850 / $2150. Schedule 4: $950 / $2100. Schedule 4 is inconsistent: A + B = $3050, so $50 has been gained, because each transaction overwrites the other's write (pp. 810–813).
5. Only read(Q)/read(Q) can be swapped. Two operations conflict if they are by different transactions on the same data item and at least one is a write (pp. 813–814).
6. T1 → T2 (T1 reads A before T2 writes A) and T2 → T1 (T2 reads B before T1 writes B). The graph has a cycle, so schedule 4 is not conflict serializable (p. 817).
7. T5's write(B) precedes T1's read(B) (edge T5 → T1) and T1's write(A) precedes T5's read(A) (edge T1 → T5), giving a cycle. The result A = $960, B = $2040 matches <T1, T5> only because addition and subtraction commute, which a test based on reads and writes cannot see. Schedule 8 is also not view serializable (pp. 817–819).
8. Recoverable: if Tj reads an item previously written by Ti, Ti commits before Tj commits. Cascadeless: Ti commits before Tj reads it. In schedule 9, T7 reads T6's A and commits while T6 is active; if T6 then fails, T7 should be aborted but already committed (pp. 819–821).
9. Only committed data are read, and no other transaction may update an item between two reads of it by the transaction. It is still not necessarily serializable: a search may find some but not all of the tuples inserted by a committed transaction (a phantom). All four levels forbid dirty writes (pp. 821–822).
10. The query `salary > 90000` returns Einstein and Brandt. An insert of James at $100,000 conflicts with it, but if the query runs first there is no edge in the precedence graph, since James's tuple was never read. For the Wu update ($90,000 to $81,000), a full scan reads Wu's tuple and conflicts while an index lookup on salary does not, so conflict would depend on the access path. Treating writes as conflicting with predicates (predicate locking, often via index-node locks) fixes both (pp. 826–828).

</details>
