# Chapter 23 — Parallel and Distributed Transaction Processing

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Eight: Parallel and Distributed Databases · pp. 1097–1168
> **IV1351 relevance:** **Supporting.** Background for NoSQL consistency: two-phase commit, distributed locking, replication with weak consistency, CAP, BASE, eventual consistency, Paxos and Raft.
> **Main course book:** Elmasri & Navathe [Ch 23](../course_book/ch23-distributed-databases.md) (distributed transactions, 2PC/3PC, distributed concurrency control) and [Ch 24](../course_book/ch24-nosql-and-big-data-storage.md) (CAP, eventual consistency).

## At a glance

- Transaction processing in parallel and distributed databases must handle concurrency control and recovery plus **replication** and **independent node failures**. The techniques are the same for both; distributed systems just have higher latency, lower bandwidth and more frequent partitions and message delays (p. 1097).
- **Two-phase commit (2PC)** makes a global transaction commit at all nodes or abort at all nodes, using the log records `<prepare T>`, `<ready T>`, `<no T>`, `<commit T>` and `<abort T>`. Its main weakness is **blocking** when the coordinator fails while participants are in the ready state (pp. 1101–1105).
- Blocking is avoided by recording the commit decision with **fault-tolerant distributed consensus** (as in Google Spanner), or reduced by **three-phase commit**. **Persistent messaging** avoids distributed commit altogether, at the price of application-level error handling (pp. 1106–1110).
- Locking extends to distributed settings via a **single lock manager** or a **distributed lock manager**, and to replicated data via **primary copy**, **majority**, **biased** and **quorum consensus** (`Qr + Qw > S` and `2 ∗ Qw > S`) protocols. Deadlock detection needs a **global wait-for graph**, which can show **false cycles** (pp. 1111–1125).
- Timestamp ordering and validation work locally per node once timestamps are **globally unique** (local timestamp concatenated with the node identifier in the least significant position) and roughly synchronized (pp. 1116–1120).
- Replicas must satisfy **linearizability**. Majority reads/writes with **version numbers** tolerate both node failures and partitions; read cost is reduced by quorums, a primary copy with leases, or chain replication (pp. 1121–1128).
- Spanner-style **MV2PL with TrueTime** and **commit wait** gives globally consistent commit timestamps and **external consistency**. Local snapshot isolation at each node is not enough for global SI (pp. 1129–1132).
- The **CAP theorem** forces a choice between consistency and availability under partitions. **BASE** systems choose availability with **eventual consistency**, detect conflicts with **version vectors** and **Merkle trees**, and reconcile them. **Coordinator election** (leases, bully, randomized retry, terms) and **consensus** (Paxos, Raft, replicated state machines) tie it all together (pp. 1133–1161).

## Section by section

### Chapter introduction

- Chapters 18 and 19 covered concurrency control and recovery for centralized databases. Parallel and distributed databases also have to deal with replication of data and failures of some nodes (p. 1097).
- From the transaction-processing point of view, the main difference is that remote access latency is much higher, and bandwidth lower, in a distributed database than in a parallel database inside a single data center. Network partitions and message delays are less likely inside a data center but can still occur, and processing must stay correct (p. 1097).
- So most techniques are common to both. Whenever the chapter says a technique applies to distributed databases, it applies to parallel databases too unless stated otherwise (p. 1097).
- Roadmap: model (23.1), commit protocols (23.2), concurrency control (23.3), replication (23.4), extended protocols including multiversion and heterogeneous systems (23.5), weak consistency (23.6), coordinator selection (23.7) and distributed consensus with fault-tolerant services by log replication (23.8) (pp. 1097–1098).

### 23.1 Distributed Transactions

- Transactions must preserve ACID. **Local transactions** access and update data in only one local database. **Global transactions** access and update data in several local databases. Global transactions are much harder, since the failure of a participating node or a communication link may cause erroneous computations (p. 1098).

**23.1.1 System Structure**

- Multiple nodes, each failing independently, either in one data center (parallel) or geographically distributed (distributed). Isolation and atomicity problems and solutions are the same in both cases (p. 1098).
- Not applicable to a **shared-memory** parallel system whose components do not fail independently: either the whole system is up or it is down, and there is usually one log. Centralized techniques are preferable there (p. 1098).
- Each node has two subsystems (Figure 23.1, p. 1099):
  - The **transaction manager** manages the execution of transactions (or subtransactions) that access data stored at that node, whether local or part of a global transaction. It maintains a **log for recovery** and **participates in a concurrency-control scheme** (p. 1099).
  - The **transaction coordinator** coordinates the execution of transactions (local and global) initiated at that node. It is not needed in a centralized system. For each transaction it **starts the execution**, **breaks the transaction into subtransactions** and distributes them to the appropriate nodes, and **coordinates termination**, so the transaction is committed at all nodes or aborted at all nodes (pp. 1099–1100).

**23.1.2 System Failure Modes**

- Besides the centralized failures (software errors, hardware errors, disk crashes), the basic failure types are: **failure of a node**, **loss of messages**, **failure of a communication link**, and **network partition** (p. 1100).
- Message loss or corruption is handled by transmission-control protocols such as TCP/IP (p. 1100).
- If a link fails, messages must be rerouted. Sometimes there is no route left. A system is **partitioned** if it has been split into two or more subsystems, called **partitions**, that lack any connection between them. A partition may consist of a single node (p. 1100).

### 23.2 Commit Protocols

- For atomicity, all nodes where T executed must agree on the outcome: commit at all nodes or abort at all nodes. T's coordinator executes a **commit protocol**. Two-phase commit (2PC) is among the simplest and most widely used (p. 1100).

**23.2.1 Two-Phase Commit**

- T is initiated at node Ni with coordinator Ci (p. 1101).

**23.2.1.1 The Commit Protocol.** When all nodes where T executed inform Ci that T has completed, Ci starts 2PC (p. 1101). The exact rules are under Highlights. In short: phase 1 forces `<prepare T>` and sends `prepare T`. Each participant forces `<ready T>` and replies `ready T`, or writes `<no T>` and replies `abort T`. Phase 2 forces `<commit T>` (only if all replied ready) or `<abort T>`, then sends the verdict, which each participant logs and applies. A coordinator that times out waiting for responses may abort (p. 1101). Figure 23.2 shows a successful run with nodes N1 and N2 (p. 1102).

- A node may **unconditionally abort T at any time before** it sends `ready T`. After writing `<ready T>`, T is in the **ready state** at that node. `ready T` is a **promise** to follow the coordinator's order to commit or abort. The needed information must be in stable storage first, and **locks must be held until T completes**, even across a node failure (p. 1102).
- Unanimity is required, so T's fate is sealed as soon as one node responds abort. The coordinator is itself a participant, so it may abort unilaterally. The **final verdict is fixed when the coordinator writes it to the log and forces it to stable storage** (p. 1103).
- Some implementations add an `acknowledge T` message at the end of phase 2. When all acknowledgments arrive, the coordinator writes `<complete T>` and can then discard information about T. Before that it must remember the decision, because a node may ask for it (p. 1103).

**23.2.1.2 Handling of Failures** (pp. 1103–1105)

- **Failure of a participating node.** If the node fails before sending `ready T`, the coordinator assumes `abort T`. If it fails after the coordinator received `ready T`, the coordinator carries on normally. On recovery, node Nk inspects its log for each in-progress T. The cases are in the Highlights table, including the `querystatus T` broadcast when Ci is down. The node at Ci always has the needed information (pp. 1103–1104).
- **Failure of the coordinator.** The active participants decide if they can: a `<commit T>` anywhere means commit, an `<abort T>` anywhere means abort, and a node without `<ready T>` means Ci cannot have committed, so abort. If every active node has `<ready T>` and nothing more, they must **wait for Ci**. T may keep holding locks, possibly for hours or days, making data unavailable on active nodes too. This is the **blocking problem** (p. 1104).
- **Network partition.** (1) If the coordinator and all participants are in one partition, there is no effect. (2) Otherwise, nodes outside the coordinator's partition run the coordinator-failure protocol, and the coordinator's partition continues normally, treating the others as failed (pp. 1104–1105).
- The **major disadvantage of 2PC** is that coordinator failure can cause blocking (p. 1105).

**23.2.1.3 Recovery and Concurrency Control** (p. 1105)

- Restart recovery (e.g. Section 19.4) must treat **in-doubt transactions** specially. These are transactions with a `<ready T>` record but neither `<commit T>` nor `<abort T>`. Their status is found by contacting other nodes.
- Waiting for that before normal processing can be slow, and with a failed coordinator it may block. So the log record is written as **`<ready T, L>`**, where L is the list of all **write locks** held by T when the record is written. At recovery, after local recovery actions, the locks in L are **reacquired** for every in-doubt transaction. Then normal transaction processing starts, even before the in-doubt outcomes are known. Recovery is faster and never blocks. New transactions that conflict with those write locks still wait.

**23.2.2 Avoiding Blocking During Commit** (pp. 1106–1107)

- If multiple nodes take part in the commit decision, blocking can be avoided as long as a **majority** of them are alive and can communicate. This uses **fault-tolerant distributed consensus** (p. 1106).
- The **distributed consensus problem**: n nodes must agree on a decision (here, commit or abort T). All nodes must "learn" the same value even under node failures or partitions, and the protocol must not block while a majority remain alive and connected. Paxos and Raft are the two widely used protocols. Both rely on a **vote** that succeeds only with a majority (p. 1106).
- Instead of deciding locally, the coordinator initiates consensus on "committed" or "aborted" for T. T is declared committed only after consensus completes (p. 1106).
- Failure scenarios (pp. 1106–1107):
  - *Coordinator fails before informing all participants.* A new coordinator is chosen (Section 23.7). It asks the consensus nodes, of which a majority must respond, whether a decision was made, and informs the 2PC participants. If no decision was made, it re-runs the usual coordinator protocol and may abort T if a participant does not respond.
  - *Consensus fails to reach a decision.* This can be caused by node failures or by conflicting requests, e.g. a delayed commit from a failed coordinator racing an abort from a new one. Consensus guarantees that at most one request succeeds. If neither gets a majority, the new coordinator simply re-initiates the protocol.
- A node cut off from the majority may not learn the decision, so its transactions can block. Consensus can also keep replicas consistent (Section 23.8.4). The idea dates from the 1980s and is used in **Google Spanner** (p. 1107).
- **Three-phase commit (3PC)** extends 2PC to avoid blocking under certain assumptions. One variant avoids blocking if no partitions occur but can make **inconsistent decisions under partition**. Later extensions are safe under partitioning, using an idea similar to majority voting but tailored to atomic commit (p. 1107). The book gives no further protocol detail.

**23.2.3 Alternative Models of Transaction Processing** (pp. 1108–1110)

- Under 2PC, participants give up autonomy and wait for the coordinator while holding locks. This may be acceptable inside one organization but not across organizations (p. 1108).
- Bank example: a transfer as one 2PC transaction may need to update the total bank balance, so blocking would hurt almost all other transactions. A **paper check** instead deducts the amount, travels to the other bank and is deposited. It must be neither lost nor duplicated (p. 1108).
- **Persistent messages** are guaranteed to be delivered to the recipient **exactly once** (neither less nor more), regardless of failures, if the sending transaction commits. They are guaranteed **not** to be delivered if it aborts. Regular messages may be lost or delivered several times (p. 1108).
- **Error handling is harder** than with 2PC. If the target account was closed, the money must be sent back and credited, and if that fails, humans must be alerted. Exceptions are application-specific, so applications must contain the handling code (p. 1108).
- Few organizations would support 2PC for transactions from outside, so persistent messaging is important for transactions that cross organizational boundaries (p. 1109).
- Implementation on an unreliable network (Figure 23.3, pp. 1109–1110), detailed under Highlights: an outbox relation `messages_to_send`, a delivery process that resends until acknowledged, an inbox relation `received_messages` with duplicate detection and a processed flag, and timestamp-based deletion of old messages.
- **Workflows** model distributed transaction processing across multiple nodes, possibly with human steps (e.g. a loan application with credit checks, Section 9.6.1). Persistent messaging is the basis for workflows in a distributed environment (p. 1110).

### 23.3 Concurrency Control in Distributed Databases

- Each node takes part in a commit protocol. In this section data is **not replicated** and multiversion techniques are not considered (p. 1111).

**23.3.1 Locking Protocols**

- **23.3.1.1 Single Lock-Manager Approach** (p. 1111). One lock manager at a chosen node Ni receives all lock and unlock requests. Grants are sent back to the requesting node, and requests that cannot be granted are delayed. A read may use any replica, and a write must involve all replicas.
  - Advantages: **simple implementation** (two messages per lock request, one per unlock) and **simple deadlock handling** (Chapter 18 algorithms apply directly).
  - Disadvantages: **bottleneck** at Ni, and **vulnerability**: if Ni fails, the concurrency controller is lost, so processing stops or a backup takes over (Section 23.7).
- **23.3.1.2 Distributed Lock Manager** (p. 1112). Each node has a local lock manager for its own data items. A lock on Q at Ni is requested from Ni's lock manager. It needs two messages per lock and one per unlock and is simple, but deadlock handling is harder: there may be **internode deadlocks** with no deadlock at any single node.

**23.3.2 Deadlock Handling** (pp. 1112–1115)

- Prevention: **lock-ordering** techniques work unchanged. **Preemption/rollback** works unchanged. **Wait-die** is used in several distributed systems: older transactions may wait for younger ones, and a younger one that would wait for an older one is rolled back. A restarted transaction keeps its original start time to avoid starvation. **Timeouts** work unchanged. Prevention may cause unnecessary waits and rollbacks (pp. 1112–1113).
- Detection: each node keeps a **local wait-for graph** over all transactions (local or not) holding or requesting its local items. When Ti on N1 requests a resource at N2 held by Tj, the edge Ti → Tj goes into N2's graph. A cycle in any local graph means deadlock. **No local cycle does not mean no deadlock**: in Figure 23.4 each graph is acyclic, but their union (Figure 23.5) has a cycle (p. 1113).
- **Centralized deadlock detection**: a **deadlock-detection coordinator** maintains the global wait-for graph. The **real graph** is the true but unknown state. The **constructed graph** is the coordinator's approximation. Correct means a deadlock that exists is reported promptly, and a reported deadlock really exists (p. 1114).
- The global graph is rebuilt whenever an edge is inserted or removed locally, periodically after a number of local changes, or whenever the coordinator runs cycle detection. On a cycle, the coordinator picks a victim and tells all nodes to roll it back (p. 1114).
- Unnecessary rollbacks happen with (p. 1114):
  - **False cycles**, when an edge insertion arrives before an earlier removal (Figure 23.6, see Illustrations). The book notes that the false-cycle situation could not occur under two-phase locking, and false cycles are usually rare enough not to hurt performance.
  - A victim is picked while another transaction in the cycle was aborted for unrelated reasons. For example, N1 aborts T2 while the coordinator picks T3, so both roll back though only T2 had to.
- Distributed (multi-node) detection algorithms exist but are more complicated and expensive (p. 1115).

**23.3.3 Leases** (pp. 1115–1116)

- A node holding a lock may fail and never release it. A prepared transaction's exclusive locks cannot be released before the decision, but in many other cases revoking a lock is acceptable (p. 1115).
- A **lease** is a lock granted for a specific period of time. The holder can **renew** it in time. Otherwise it **expires** and the lock is released, so locks of failed or disconnected nodes free themselves. The holder compares the expiry time with its local clock (pp. 1115–1116).
- Use: guaranteeing **only one coordinator** at a time. The would-be coordinator takes an exclusive lease on a data item associated with the protocol and renews it while active. If it dies, the lease expires and another node can take over. This needs synchronized clocks, so the lock manager waits some **extra time** after expiry to allow for clock inaccuracy (p. 1116).
- Two timing gaps remain: the lease may expire between the clock check and the action, and a message may be delivered late. Messages carry sender timestamps, and messages older than a maximum delay are ignored. Before acting, a node checks that **the lease expiry is at least t′ in the future**, where t′ bounds the action's duration including maximum message delay (p. 1116).
- This assumes the lock manager itself is fault tolerant (Section 23.8.4) (p. 1116).

**23.3.4 Distributed Timestamp-Based Protocols** (pp. 1116–1117). The first task is generating unique timestamps.

**23.3.5 Generation of Timestamps** (pp. 1117–1118)

- **Centralized**: one node hands out timestamps from a logical counter or its clock. Easy, but its failure may block all processing (p. 1117).
- **Distributed**: global timestamp = **unique local timestamp concatenated with the unique node identifier** (Figure 23.7). With multiple threads, a thread identifier is concatenated with the node identifier. Consecutive local calls must return different values, incrementing if needed (p. 1117).
- **The node identifier goes in the least significant position**, so one node's timestamps are not always greater than another's (p. 1117).
- A fast node would still generate larger timestamps. Two fixes (pp. 1117–1118):
  1. Synchronize clocks with a **network time protocol**: a local clock that is ahead is slowed down, and one that is behind is sped up.
  2. A **logical clock LCi** per node (a counter incremented after each new local timestamp). When a transaction with timestamp `<x, y>` visits Ni and **x > LCi**, Ni sets **LCi = x + 1**. With regular message exchange, the clocks stay approximately synchronized.

**23.3.6 Distributed Timestamp Ordering** (p. 1118)

- Each transaction gets a globally unique timestamp at its origin node, which is sent with every request. Each node keeps read/write timestamps for its own items and runs the Section 18.5.2 checks **locally**, without communicating.
- Timestamps must be reasonably synchronized. Otherwise a transaction from a lagging node may fail the test, restart with a still-too-old timestamp and be **restarted repeatedly**.
- As centrally, Ti that read an uncommitted write of Tj cannot commit before Tj. This is enforced by making reads wait (via locking) or by commit dependencies. 2PC prolongs the wait: a prepared Ti's writes are uncommitted, so higher-timestamp readers wait.
- **Multiversion timestamp ordering** also runs locally at each node.

**23.3.7 Distributed Validation** (pp. 1119–1120)

- Three timestamps: **StartTS(Ti)**, the **validation timestamp TS(Ti)** (the serialization order) and **FinishTS(Ti)** (p. 1119).
- Distributed adaptation (pp. 1119–1120):
  1. Validation is done locally at each node.
  2. TS(Ti) can be assigned at any node, but the same value is used at all validating nodes. Transactions must be serializable in TS order.
  3. Validation of Ti checks every Tj with TS(Tj) < TS(Ti): either Tj finished before Ti started, or it has no conflicts. This assumes no lower-timestamped transaction enters validation later. A critical section guarantees that centrally, but not in a distributed setting. Fix: **roll back any transaction if, when it starts validation at a node, a transaction with a later timestamp had already started validation at that node**.
  4. Start and finish timestamps are assigned locally and must satisfy **StartTS(Ti) ≤ TS(Ti) ≤ FinishTS(Ti)**.
  5. With 2PC, a transaction is validated first and then enters the prepared state, and writes reach the database only at commit. A reader of an item written by a prepared Ti that uses the old value would be serialized after Ti and fail validation if Ti commits, so the read may as well wait. This is the same as locking with write locks acquired at validation.
- Full validation is rare in distributed settings, but **optimistic concurrency control without read validation** (Section 18.9.3) is widely used. Each item has a **version number**, incremented on every update (not multiversioning, since only one version is stored, footnote 1). A **test-and-set** write succeeds only if the current version equals the given one. For example, a transaction that read version 7 writes conditionally on version 7, which becomes 8, and the write fails if the item has changed. This **prevents lost updates but does not guarantee serializability** (p. 1120).
- **HBase `checkAndPut()`** compares a column value instead of a version number, atomically. **`checkAndMutate()`** applies several modifications to a row after a condition check, as one atomic operation (p. 1120).

### 23.4 Replication

- High availability requires **robustness**, the ability to keep functioning during failures, which requires replication. The catalog records replica locations per data item or, with much lower overhead, per **partition** (p. 1121).

**23.4.1 Consistency of Replicas** (pp. 1121–1123)

- It is impossible to keep all copies equal when nodes fail or are disconnected. Instead, reads must see the latest value written. Formally this is **linearizability** (definition under Highlights). It concerns a **single data item** and is **orthogonal to serializability** (p. 1121).
- A node failure generally cannot be told apart from a network partition. Multiple links help but do not remove the problem. **Majority-based** protocols keep working without explicit failure handling, so failure detection, removal and reintegration can happen in the background (p. 1122).
- Alternative: update a **primary copy**, commit, and propagate later. This is **asynchronous replication** or **lazy propagation** (Section 23.6.2). Drawbacks: replicas may be out of date for some time, and if the primary fails before propagating, committed updates may be invisible, causing inconsistency. Benefit: exclusive locks can be released at commit on the primary (p. 1122).
- Geo-replication cost: a round trip to a remote data center takes from tens of milliseconds (nearby) to hundreds of milliseconds (other side of the world). Holding a lock that long limits updates of one item to about **10 to 100 transactions per second**. That is fine for, e.g., user data in a web application, but not for hot items, where asynchronous replication may be preferred (pp. 1122–1123).

**23.4.2 Concurrency Control with Replicas** (pp. 1123–1125). Here updates go to **all** replicas, and failures are deferred to 23.4.3.

- **23.4.2.1 Primary Copy.** One replica of Q is the primary copy, at exactly one **primary node**. Locks are requested there, so replicated data is handled like unreplicated data. If the primary node fails, Q is inaccessible even if other replicas are up (p. 1123).
- **23.4.2.2 Majority Protocol.** Lock requests go to **more than one-half of the n nodes** storing Q. The transaction does not operate on Q until it holds locks on a majority. It is decentralized and extends to failures (23.4.3.1). Disadvantages (pp. 1123–1124):
  - *Implementation*: at least `2(n/2 + 1)` messages per lock request and at least `(n/2 + 1)` per unlock. The extraction prints `n∕2` without brackets; `n/2 + 1` is the majority size, i.e. integer division.
  - *Deadlock handling*: besides global deadlocks, a deadlock can occur **on a single item**. With four nodes and full replication, T1 locks Q at N1 and N3 and T2 at N2 and N4, and each waits for a third lock. This is avoided by having **all nodes request replica locks in the same predetermined order**.
- **23.4.2.3 Biased Protocol.** **Shared locks**: request at **one** node with a replica. **Exclusive locks**: request at **all** nodes with a replica. Reads are cheaper than with the majority protocol, which matters when reads dominate. Writes are costlier, and deadlock handling is as complex as with the majority protocol (p. 1124).
- **23.4.2.4 Quorum Consensus Protocol.** A generalization of the majority protocol, with node weights, a read quorum Qr and a write quorum Qw satisfying `Qr + Qw > S` and `2 ∗ Qw > S` (see Highlights). Quorums can be tuned to make reads or writes cheaper. Higher weights can go to reliable nodes. It can **simulate the majority and biased protocols** and extends to failures (pp. 1124–1125).

**23.4.3 Dealing with Failures** (pp. 1125–1128)

- **Read one, write all copies**: writes go to all replicas and reads to any one. With 2PL, reads see the most recent write. But an unavailable node blocks writes (p. 1125).
- **"Read one, write all available"** proceeds without down nodes, but **does not guarantee consistency**. A temporarily unreachable node misses writes and does not know it must reintegrate, and under partition each side may update the same item (p. 1125).
- **23.4.3.1 Robustness Using the Majority-Based Protocol.** Each object stores a **version number** (rules under Highlights). Failures of either kind are tolerated as long as (1) the nodes available at commit contain a **majority of replicas of all objects written** and (2) reads read a **majority of replicas** to find version numbers. Otherwise the transaction aborts. **Reintegration is trivial**, since any read majority overlaps the last write majority (pp. 1125–1126). Limitations (p. 1126):
  1. Participant failure during 2PC. Fix: an extension that commits if a majority of replicas of a partition confirm they are prepared. Recovered nodes catch up by querying others.
  2. Coordinator failure during 2PC, which can block. Fix: consensus (Section 23.8.5).
  3. Reads must contact a majority (see 23.4.3.2).
- **23.4.3.2 Reducing Read Cost** (p. 1127):
  - Use **quorums** with a small read quorum and a large write quorum. A larger write quorum raises the chance of blocking updates. The special case of unit weights, Qr = 1 and Qw = n is read-any-write-all. It needs no version numbers, but **one failed replica stops all writes**.
  - Use the **primary copy** for all updates, so reads touch one node. A new primary must first get the latest version of all items. **At most one primary at a time** is ensured with leases. Keeping per-node logs consistent is solved by distributed consensus, and then **version numbers are not needed**. Consensus gives fault-tolerant replication (23.8.4).
  - **Chain replication**: replicas are ordered. An update goes to the first replica, which records it and forwards it down the chain, and it is complete when the **tail** has it. **Reads go to the tail.** A failed node requires reconfiguration of the chain and completion of incomplete updates (pp. 1127–1128).

**23.4.4 Reconfiguration and Reintegration** (p. 1128)

- A permanently failed node is removed, its tasks reassigned, and the catalog updated. Removing a node that only *appears* failed is safe: reads just stop going there.
- A recovered node must obtain current values from a live site's recovery log. Updates keep happening meanwhile. So locks are obtained on the partitions/items, logged updates up to that point are applied, and the node is added to the replica list **before the locks are released**. After that it receives updates directly.
- With majority-based protocols, a node can be reintegrated before catching up.
- The catalog must be consistent everywhere. A central catalog would be a bottleneck, so the catalog is partitioned and may be replicated, e.g. with the majority protocol.

### 23.5 Extended Concurrency Control Protocols

**23.5.1 Multiversion 2PL and Globally Consistent Timestamps** (pp. 1129–1131)

- **MV2PL** (Section 18.7.2): read-only transactions read a snapshot, and update transactions use 2PL and create versions stamped with **CommitTS(Ti)**. Only one transaction commits at a time, so a read-only Tj with StartTS(Tj) = CommitTS(Ti) sees all committed versions with timestamp ≤ CommitTS(Ti) (p. 1129).
- Distributed version with a **central coordinator** for start/commit timestamps works but limits scalability. **Google Spanner** pioneered a scalable MV2PL with real-clock timestamps (p. 1129).
- With perfect clocks and instant commit, a transaction could read any node's clock after getting all locks and before releasing any, use that as the commit timestamp, and read-only transactions could read the clock at start. There would be no central coordination (p. 1129).
- Real problems (p. 1130): (1) **clock skew**, so T2 writes x after T1 but gets a lower timestamp from another node; (2) **commit takes time**, so after a read-only T1 with start t1 reads x at N1, a T2 with CommitTS(T2) ≤ t1 (timestamp from N2) may still write x, which T1 missed.
- Spanner's fixes (pp. 1130–1131), detailed under Highlights: atomic clocks and GPS, drift tracking to bound uncertainty **ϵ** (typically < 10 msec) via the **TrueTime** API, **commit wait**, **external consistency**, and reads that wait for in-flight commits with timestamps ≤ the snapshot time. Read-only transactions may take a slightly earlier timestamp to avoid waiting, at the cost of freshness.

**23.5.2 Distributed Snapshot Isolation** (pp. 1131–1132)

- SI does not guarantee serializability but avoids many anomalies (Section 18.8) (p. 1131).
- **Local SI at each node is not enough.** T1 and T2 run concurrently at N1, where T1 writes x and T2 reads x, so T2 does not see T1's x. T1 also updates y at N2 and commits, and then T2 reads y at N2 and sees T1's update. T2 sees T1's y but not its x, which is impossible under single-node SI (p. 1131).
- Distributed SI protocols exist (details omitted). Some let local transactions run without global coordination, so only global transactions pay. They were prototyped on SAP HANA and HBase. Serializable extensions add timestamp checks, a central dependency graph with cycle checking, and so on (p. 1132).

**23.5.3 Concurrency Control in Federated Database Systems** (pp. 1132–1133)

- Federated (heterogeneous) systems link existing DBMSs under a software layer (Section 20.5). **Local transactions** run outside federated control, and **global transactions** run under it. Local autonomy means no software changes, so local systems cannot coordinate directly (p. 1132).
- Each local system must ensure its own schedule is serializable and guard against local deadlocks. **Local serializability does not imply global serializability**: T1 and T2 each update A at N1 and B at N2, and T2 may follow T1 at N1 while T1 follows T2 at N2. This holds even without concurrency among global transactions (pp. 1132–1133).
- The federation may not control local locking, e.g. one subtransaction commits and releases locks while another is still running. If all locals allow control and use 2PL, global 2PL is possible and lock points define the order. Mixed mechanisms break this (p. 1133).
- **Ticket** schemes: a special **ticket** item at each local DB is written by every global transaction there. This forces direct conflicts, and the order of ticket accesses controls the global serialization order (p. 1133).

### 23.6 Replication with Weak Degrees of Consistency

- Consistent protocols cost something and may block when many nodes fail or the network partitions. A node outside the majority partition can do neither writes nor reads. Many applications want more availability at the cost of consistency (pp. 1133–1134).

**23.6.1 Trading Off Consistency for Availability** (pp. 1134–1135)

- With more than two partitions, possibly none has a majority, so the system is unavailable for updates and maybe reads. Write-all-available gives availability without consistency (p. 1134).
- The **CAP theorem**: any distributed database can have at most two of **Consistency**, **Availability** and **Partition-tolerance**. Its consistency definition is under Highlights. It is similar to atomicity with each operation as a transaction, and **weaker than transaction atomicity**. Partitions cannot be prevented at scale, so availability or consistency must be sacrificed. The earlier schemes sacrifice availability (p. 1134).
- Social network example: three replica servers, a partition, and no majority anywhere. A user who can reach a server could read but not update. Inconsistency is less dangerous than in banking, so the designer may allow updates on accessible replicas (p. 1134).
- **BASE**: **Basically available, Soft state, Eventually consistent**, in contrast to ACID. Updates are allowed during partitions (e.g. write-all-available, similar to multimaster replication). Soft state means replicas may differ. Eventually consistent means that once partitioning is resolved, all replicas eventually become consistent (p. 1135).
- That requires identifying inconsistent copies. An older version is simply replaced. Independent updates of a common base are detected with **version vectors** (23.6.4) and merged in an application-meaningful way (23.6.5) (p. 1135).
- Inconsistent updates should be allowed only for disconnected nodes in tolerant applications. **Apache Cassandra** and **MongoDB** let applications set how many replicas a read or write needs. With a majority there is no write consistency problem. With fewer, updates proceed but may conflict. Where inconsistency hurts, designers use replication plus consensus and accept possible non-availability (p. 1135).

**23.6.2 Asynchronous Replication** (pp. 1135–1138)

- **Asynchronous replication**: updates are made at a **primary** (master) node and propagated later. The transaction commits once the primary is updated. This is also called **lazy propagation**. **Synchronous replication** propagates updates within the same transaction. Once committed at the primary, updates must eventually reach all replicas despite failures (p. 1136).
- Replica reads may be stale but cheap. Versions with timestamps allow **freshness** requests, e.g. not more than 10 minutes old, or else the read goes to the primary. Example: an **airline site** showing flight prices, which may be a few minutes old (p. 1136).
- **Transaction-consistent snapshots** at replicas: extend MV2PL so that a replica knows the latest **tsafe** such that it has received all updates with commit timestamp before it. Any snapshot read with timestamp t < tsafe can be served there. Spanner does this (p. 1136).
- **Master-slave replication**: replicas only apply the master's updates. It is used for running large queries off the primary, continuously, or periodically (e.g. nightly) for data warehouses. **Multimaster** (**update-anywhere**) **replication** allows updates at any replica, propagated synchronously (2PC) or asynchronously (p. 1137).
- Distributed storage systems keep a primary per partition. **PNUTS** lets each data item choose its primary, e.g. a node geographically close to the user (p. 1137).
- Propagation must be **guaranteed** and **in order**, since out-of-order delivery can make an earlier update overwrite a later one. **Persistent messaging** can be modified for ordered delivery, but the primary must know all replicas. **Publish-subscribe** is more flexible: one topic per partition, all replicas subscribe, every update is published, and delivery is in publish order. **Apache Kafka** and the **Yahoo Message Bus** (used by PNUTS) scale this out (p. 1137).
- If the primary fails, a new primary is chosen by election or by a master node. If the old primary committed but did not send an update, the new primary may read old values or make conflicting updates. Mitigation: replicate log records to a **backup** before commit, the **two-safe** protocol of Section 19.7. It is resilient to one failure, not two (p. 1138).
- Anomalies when reads and writes hit different replicas: not reading one's own write, or a later read returning an older version. These can be avoided in normal operation by sending one node's requests for an item to the **same replica**, which is guaranteed if a primary replica handles all actions on that item (p. 1138).

**23.6.3 Asynchronous View Maintenance** (pp. 1138–1140)

- Indices and materialized views are derived, replicated data. Many systems maintain them asynchronously, so they may be out of date (pp. 1138–1139).
- Requirements (pp. 1139–1140):
  1. Updates reach the maintenance subsystem **exactly once** despite failures. Pub-sub fits, with relation name (or tablet, or partition) as topic.
  2. Derived data becomes consistent with the base data. It cannot be consistent at all times, so the requirement is that **if there are no updates for a sufficient amount of time, the derived data must be consistent with the underlying data**. This is the **eventual consistency** requirement. Parallel view maintenance with the exchange operator (Section 22.7.5) and deferred maintenance (Section 16.5.1) apply locally.
  3. Reads should get a consistent view. Asynchronous systems typically do not give **transactionally consistent** views, and scans may not even be **operation-consistent**. Example: r(A, B, C) with key A, partitioned on B. An update of t1.B from v1 to v2 deletes the tuple at the v1 partition and inserts it at the v2 partition asynchronously. A concurrent scan can **miss t1 entirely** or **see both versions**, which is impossible with 2PL and synchronous propagation. Fix: **snapshot reads** with a sufficiently old timestamp under multiversioning.

**23.6.4 Detecting Inconsistent Updates** (pp. 1140–1142)

- Applications continue locally when disconnected, e.g. offline updates on mobile devices. Conflicting updates must be detected and resolved on reconnection (pp. 1140–1141).
- Items updated at one node only are easy to propagate. Read-only caches get **invalidation reports**. Version-numbering schemes do not prevent conflicts but guarantee a clash is **detected eventually** (p. 1141).
- **Version-vector scheme**: each node i stores with its copy of d a vector {V[j]}, one entry per node that could update d, and increments V[i] when it updates d. The comparison rules and worked example are under Highlights (pp. 1141–1142).
- It came from distributed file systems and matters for mobile devices and for storage systems that allow updates outside a majority partition. It **detects but does not reconcile**. For many items, finding which ones differ is done with Merkle trees (p. 1142).

**23.6.5 Resolving Conflicting Updates** (pp. 1142–1143)

- Detection happens when a read fetches copies from several replicas or in a background comparison. Resolution is also called **reconciliation** (p. 1142).
- There is no universal technique. Many applications re-execute on each node the operations done elsewhere during disconnection, which works if operations **commute**. Shopping-cart additions commute. Deletions do not commute with additions in general, but do if deletion only removes items already present (p. 1143).
- ATM withdrawals while disconnected are applied on reconnection. Order may differ but the balance is the same. They cannot be rejected for a negative balance, since money was already handed out, so that must be handled separately. In the worst case, humans resolve the conflict (p. 1143).

**23.6.6 Detecting Differences Between Collections Using Merkle Tree** (pp. 1143–1146)

- A **Merkle tree** (hash tree) detects differences between sets of items at different **replicas** efficiently. It is also used for sanity checks of supposedly consistent replicas. The construction, search cost and corruption check are under Highlights (pp. 1143–1145).
- The original use is **verification against malicious corruption**: the root hash is **digitally signed**. A whole relation is checked by recomputing up from the leaves. A single item is checked by recomputing its leaf and then each ancestor with the stored sibling hashes, comparing with the signed root (pp. 1145–1146).

### 23.7 Coordinator Selection

- Many algorithms need a coordinator. On failure, either a **backup** takes over or a new one is **elected** (p. 1146).

**23.7.1 Backup Coordinator** (pp. 1146–1147)

- The backup receives all messages sent to the coordinator, runs the same algorithms and keeps the same state (e.g. lock table), but **takes no action that affects other nodes**. On coordinator failure, it takes over immediately.
- Without a backup, a new coordinator must collect information from all nodes, and possibly abort and restart several or all active transactions.
- Trade-off: overhead during normal processing (duplicate execution, regular synchronization) for fast recovery.

**23.7.2 Election of Coordinator** (pp. 1147–1150)

- A designated chooser node just moves the problem. With a **fault-tolerant lock manager**, use **lock leases**: the coordinator holds a lease on an item associated with the task. A participant that suspects failure tries to get the lease, and the lock manager lets only one succeed (p. 1147).
- Failure suspicion uses **heart-beat** messages with acknowledgment timeouts. A dead coordinator cannot be told apart from a cut link, so the system must be correct even if a live coordinator is presumed dead (p. 1147).
- A fault-tolerant lock manager itself needs a coordinator, and leases cannot pick that one. **Election algorithms** solve this in a decentralized way (p. 1147).
- Single election: candidates (**proposers**) propose themselves. **Acceptors** vote, and a majority wins. **Learners** ask acceptors for votes. Split votes are possible (p. 1148).
  - **Node numbering / bully algorithm**: acceptors choose the highest-numbered candidate. Votes may still split, so the election reruns, and a candidate that sees a higher-numbered candidate withdraws from the next round. The highest-numbered candidate wins. If that candidate then fails and no coordinator was chosen in a round where a proposer withdrew, the proposer proposes itself again. Rounds are numbered: a candidate uses the maximum round seen plus 1, and a node votes for only one candidate per round but may change its vote in the next (p. 1148).
  - **Randomized retry**: with no majority, everyone waits a random time. If a coordinator was chosen meanwhile, it is accepted, otherwise the node proposes itself. With timeouts large compared with network latency, usually only one node proposes at a time. It is popularized by **Raft** and easier to reason about, including bounds on expected election time (p. 1148).
- **Terms**: the round number is called a **term**. A successful election makes the winner coordinator for that term, and a failed election leaves a term without coordinator (p. 1149).
- A disconnected old coordinator may still think it is coordinator. At most one can have the majority. **Coordinator leases** are renewed by majority confirmation. A node votes for a new coordinator only after the last lease it confirmed has expired, so the new one cannot win before the old lease expires (p. 1149).
- Delayed messages from old coordinators are handled by **including the sender's current term in every message**. A message with an older term is ignored. A higher term means the receiver is behind and must find the current term and coordinator (p. 1149).
- Stateless coordinators take over immediately. Stateful ones rebuild state from persistent data and logs, which must themselves be replicated (pp. 1149–1150).

**23.7.2.1 Distributed Coordination Services** (p. 1150)

- **ZooKeeper** (widely used) and Google's **Chubby** are fault-tolerant coordination services built on consensus. They have a file-system-like API:
  - store small data in files in a hierarchical namespace (configuration, current coordinator);
  - **create and delete files** to implement locks, since creation fails if the file exists. Example: a tablet master locks a file named by the tablet id. With lock leases, the lock is released automatically if not renewed;
  - **watch** a file for changes, e.g. lock release.

### 23.8 Consensus in Distributed Systems

- Consensus is a key building block for fault-tolerant replicated updates. The section covers Paxos, Raft, replicated state machines and non-blocking 2PC (pp. 1150–1151).

**23.8.1 Problem Overview** (pp. 1151–1152)

- A single deciding node may block the system when it fails, so several nodes must take part (p. 1151).
- Basic problem: n **participants** agree on a decision such that **all learn the same value** despite node failures, message loss or partitions, and the protocol **does not block and terminates** as long as some majority remain alive and connected (p. 1151).
- Repeated decisions = **appending records to a log**. Each node has a copy, and the log must be uniquely defined. Logs may diverge temporarily. **Shared-log** protocols track an index before which all entries are agreed. Entries after it may be deleted and replaced, so they are not committed and cannot be used for decisions. Only the **committed prefix** is used (pp. 1151–1152).
- **Paxos** is popular but its details (especially multi-decision) are complicated. **Raft** was designed for understandability. Others exist, such as **Zab** in ZooKeeper (p. 1152).
- Voting intuition: at most one of several proposed values can get a majority, so two values cannot both be chosen. It tolerates failures of a minority. Split votes or failures may yield no decision, so voting is repeated (p. 1152).

**23.8.2 The Paxos Consensus Protocol** (pp. 1152–1155)

- Roles: **proposers**, **acceptors** (each votes for only one value), and **learners** (query acceptors, or are told). One node may play all roles. Failure of a majority of acceptors blocks the protocol (pp. 1152–1153).
- Two problems (p. 1153): (1) **split votes**, so further rounds must let acceptors change their choice; (2) a majority accepts, but some die before any learner hears, and a later round picks a different value, so different learners conclude different values. Acceptors must **log** their decisions.
- Split votes affect performance, not correctness. Paxos uses a **coordinator** that picks one proposed value. Coordinators have no local state, so a new one can be elected and take over immediately (p. 1153).
- The second problem is prevented by **numbered proposals** and the phases 1a/1b/2a/2b (Highlights). If a majority accepted v, any later proposal will carry v (p. 1154).
- A learner that finds no majority can ask a proposer for a fresh proposal. A previously chosen v would be rediscovered (p. 1154).
- **Multi-Paxos** extends this to a series of decisions. Real implementations must also handle adding and removing acceptors (pp. 1154–1155).

**23.8.3 The Raft Consensus Protocol** (pp. 1155–1158)

- A log-based protocol in which each node has a log replica. Atomic append to all replicas is impossible, so the protocol must (1) bring inconsistent replicas back in sync by **deleting and replacing** records, and (2) never treat an entry as **committed** until it will never be deleted (p. 1155).
- The coordinator is the **leader**, and the others are **followers**. Time is divided into **terms** (integers, increasing), each with at most one leader. Leaders are elected by **randomized retry**. Votes are per term, and nodes track **currentTerm** (p. 1155).
- An append request goes to the leader, which tags the record with its term, appends it and sends **AppendEntries** (parameters and follower steps under Highlights). With `true` from a majority, the append is reported successful (pp. 1156–1157).
- In Figure 23.9, entries up to index 6 are on the leader, follower 2 and follower 4, a majority of five, so leaderCommitIndex can become 6 (p. 1157).
- A stale leader N1 sending AppendEntries gets `false` plus a higher term from the majority, and steps down to follower (p. 1157).
- Outdated follower logs: step 2 returns false, and the leader retries from earlier and earlier positions until it reaches a point already in the follower's log (pp. 1157–1158).
- Leader change (p. 1158): (1) a candidate sends its log state, and a node votes for it only if the candidate's log is **at least as up-to-date** as its own (details omitted). So the new leader has every committed entry. (2) All others are forced to replicate the leader's log. A new leader may not declare old-term entries committed by counting replicas. Instead, it replicates a **new record in its current term**, and once that is on a majority, it and all earlier records are committed.
- Cluster membership changes need care too (p. 1158).

**23.8.4 Fault-Tolerant Services Using Replicated State Machines** (pp. 1158–1161)

- A **state machine** receives inputs, has stored state, makes a transition on each input and may output results. A **replicated state machine** runs on several nodes. Replicas stay consistent if (a) the machine is **deterministic** and (b) all replicas get **the same input in the same order**. The inputs are appended to a replicated log, and each committed entry is applied (p. 1159).
- Figure 23.10: a client sends `y ← 7` to the leader, which appends and replicates it. After a majority confirm, the leader declares it committed, applies it and informs followers, who apply it. Statuses (e.g. lock grants) are usually returned by the leader (pp. 1159–1160).
- **Fault-tolerant lock manager**: a deterministic centralized lock manager on every node. Lock and release requests go through e.g. Raft and are processed in log order. It survives while a majority is up (p. 1160).
- **Fault-tolerant key-value store**: `put()` is logged and applied on commit. With a leader, `get()` need not be logged and runs on the leader, after all preceding `put()`s on that item are committed. Without a leader, `get()` is logged too (p. 1160).
- **Spanner**: data is partitioned, and each partition is replicated over a **Paxos group** (Multi-Paxos, footnote 2) with a **group leader**. Each node runs two state machines, key-value store and lock manager. `get()` is not logged and runs at the leader. Reads as of a timestamp can run at any sufficiently up-to-date group member, via MV2PL (pp. 1160–1161).

**23.8.5 Two-Phase Commit Using Consensus** (p. 1161)

- The coordinator records its commit/abort decision in a **consensus-replicated log** instead of locally, so its failure does not block. A new coordinator checks the log for a decision, and if there is none, decides and records it via consensus.
- In Spanner, 2PC is started by the client and coordinated by the Paxos group leader of one partition. Other updated partitions are participants. Prepare/commit messages go to each partition's group leader, which records the decisions via consensus in its group. Non-leader failures are tolerated with a majority. A failed leader is replaced, and the new one has the replicated log and a consistent lock table (the lock manager is a replicated state machine). So **both coordinator and participant steps survive failures**.

### 23.9 Summary

- The summary recaps local vs global transactions, transaction managers and coordinators, failure types, 2PC and its blocking (reduced by consensus or 3PC), persistent messaging, distributed locking and deadlock detection, globally unique timestamps, linearizability, the primary copy/majority/biased/quorum protocols, majority with version numbers, reconfiguration, global timestamps for MV2PL and SI, CAP and eventual consistency with version vectors and Merkle trees, asynchronous replication ("must be used with great care, since they may result in nonserializable executions"), coordinator backup and election with ZooKeeper, and Paxos/Raft with replicated state machines (pp. 1162–1163).

## Key terms

| Term | Meaning |
|---|---|
| Local / global transaction | Accesses data in one local database / in several local databases (p. 1098) |
| Transaction manager | Per node: manages (sub)transactions on local data, keeps the log, takes part in concurrency control (p. 1099) |
| Transaction coordinator | Per node: starts transactions initiated there, splits them into subtransactions, coordinates termination (pp. 1099–1100) |
| Partitioned system | Split into two or more subsystems (partitions) with no connection between them; a partition can be one node (p. 1100) |
| Two-phase commit (2PC) | Commit protocol: prepare/vote phase, then decision phase (p. 1101) |
| Ready state | T at a node after `<ready T>` is written; a promise to obey the coordinator (p. 1102) |
| Blocking problem | Active nodes all have only `<ready T>` and must wait for the failed coordinator, while T holds resources (p. 1104) |
| In-doubt transaction | Has `<ready T>` but neither `<commit T>` nor `<abort T>` in the log (p. 1105) |
| `<ready T, L>` | Ready record listing the write locks L, reacquired at recovery (p. 1105) |
| Distributed consensus | n nodes learn the same decision despite failures; no blocking while a majority is up and connected (p. 1106) |
| Three-phase commit (3PC) | 2PC extension that avoids blocking under certain assumptions; basic variant unsafe under partition (p. 1107) |
| Persistent message | Delivered exactly once if the sender commits, never if it aborts (p. 1108) |
| Workflow | Distributed processing with multiple nodes and possibly human steps; built on persistent messaging (p. 1110) |
| Single lock-manager approach | One node handles all lock requests (p. 1111) |
| Distributed lock manager | Each node manages locks on its own items (p. 1112) |
| Local / global wait-for graph | Per-node graph / union of all local graphs (pp. 1113–1114) |
| Real vs constructed graph | True system state vs the detector's approximation (p. 1114) |
| False cycle | Cycle in the constructed graph caused by message ordering, not a real deadlock (p. 1114) |
| Lease | A lock granted for a specific period, renewable, expiring automatically (p. 1115) |
| Logical clock LCi | Per-node counter advanced to x + 1 when a transaction with timestamp `<x, y>` and x > LCi visits (p. 1118) |
| Test-and-set (version) | Write conditional on the item still having a given version number; prevents lost updates (p. 1120) |
| checkAndPut() / checkAndMutate() | HBase atomic conditional single / multiple row modifications (p. 1120) |
| Robustness | Ability to continue functioning during failures (p. 1121) |
| Linearizability | Linear order of operations on an item, consistent with real time, where each read sees the latest preceding write (p. 1121) |
| Asynchronous replication / lazy propagation | Commit at the primary, propagate to replicas afterwards (pp. 1122, 1136) |
| Synchronous replication | Updates propagated to replicas within the same transaction (p. 1136) |
| Primary copy / primary node | The replica of Q where locks for Q are managed (p. 1123) |
| Majority protocol | Lock more than half of the n replicas (p. 1123) |
| Biased protocol | Shared lock at one replica, exclusive lock at all replicas (p. 1124) |
| Quorum consensus | Weighted read/write quorums with Qr + Qw > S and 2 ∗ Qw > S (p. 1124) |
| Read one, write all (copies) | Read any replica, write all (p. 1125) |
| Read one, write all available | Skip down replicas on write; not consistent (p. 1125) |
| Chain replication | Ordered replicas, updates flow head to tail, reads at the tail (p. 1127) |
| Reintegration | Bringing a recovered node up to date and back into the replica lists (p. 1128) |
| MV2PL | Multiversion 2PL: snapshot reads for read-only, 2PL plus versions for updates (p. 1129) |
| True time / TrueTime | Time from an absolutely accurate clock / Spanner API returning time plus uncertainty bound (p. 1130) |
| Commit wait | Wait while holding locks until true time ≥ commit timestamp tc (pp. 1130–1131) |
| External consistency | Serialization order consistent with real-world commit order (p. 1131) |
| Federated database system | Heterogeneous DDB layered on existing DBMSs (p. 1132) |
| Ticket | Item written by every global transaction at a local DB to force conflicts (p. 1133) |
| CAP theorem | At most two of consistency, availability, partition-tolerance (p. 1134) |
| BASE | Basically available, soft state, eventually consistent (p. 1135) |
| Soft state | Database state not precisely defined; replicas may differ (p. 1135) |
| Eventually consistent | Once partitioning is resolved, all replicas eventually become consistent (p. 1135) |
| Master-slave replication | Replicas only apply updates the master sends (p. 1137) |
| Multimaster (update-anywhere) replication | Updates allowed at any replica (p. 1137) |
| Two-safe protocol | Commit only after the log record is replicated at a backup (p. 1138) |
| Eventual consistency (view maintenance) | With no updates for long enough, derived data becomes consistent with base data (p. 1139) |
| Version vector | Per-copy vector {V[j]} of update counts per node (p. 1141) |
| Reconciliation | Resolving conflicting updates into one version (p. 1142) |
| Merkle tree (hash tree) | Tree of hashes for detecting differences between replicated collections (p. 1143) |
| Backup coordinator | Shadows the coordinator's state and takes over on failure (p. 1146) |
| Election algorithm | Decentralized choice of a new coordinator (p. 1147) |
| Proposer / acceptor / learner | Proposes a value / votes / finds out the majority value (pp. 1148, 1152–1153) |
| Bully algorithm | Election in which the highest-numbered candidate wins (p. 1148) |
| Randomized retry | Random waits before re-proposing, popularized by Raft (p. 1148) |
| Term | Election round number; a coordinator is coordinator for a term (p. 1149) |
| ZooKeeper / Chubby | Fault-tolerant distributed coordination services (p. 1150) |
| Committed prefix | Log prefix that is agreed and may be used for decisions (p. 1152) |
| Multi-Paxos | Paxos for a series of decisions (p. 1154) |
| Leader / follower (Raft) | Coordinator / other participants (p. 1155) |
| AppendEntries | Raft RPC from leader to followers (p. 1156) |
| Replicated state machine | Deterministic state machine replicated via a consensus log (p. 1159) |
| Paxos group | Spanner's replica set for one partition, with a group leader (p. 1160) |

## Highlights — must know

### 2PC protocol rules (p. 1101)

| Step | Who | Action |
|---|---|---|
| Phase 1 | Coordinator Ci | Add `<prepare T>` to the log, **force** the log to stable storage, send `prepare T` to all nodes where T executed |
| Phase 1, vote no | Participant TM | Add `<no T>` to the log, reply `abort T` |
| Phase 1, vote yes | Participant TM | Add `<ready T>`, **force** the log (with all of T's records), reply `ready T` |
| Phase 2 | Ci | Commit iff `ready T` from **all** participants, otherwise abort. Add `<commit T>` or `<abort T>` and **force** the log. "At this point, the fate of the transaction has been sealed." |
| Phase 2 | Ci → all | Send `commit T` or `abort T` |
| Phase 2 | Participant | Record `<commit T>` or `<abort T>` in its log, then commit or abort |
| Timeout | Ci | If some node has not answered within a prespecified interval after `prepare T`, Ci may abort |
| Optional | Participant / Ci | Participant sends `acknowledge T`; after all acks, Ci writes `<complete T>` and may forget T (p. 1103) |

### Participant recovery after failure (pp. 1103–1104)

| Log of recovering node Nk contains | Action |
|---|---|
| `<commit T>` | redo(T) |
| `<abort T>` | undo(T) |
| `<ready T>` (no decision) | Ask Ci. If Ci is up, redo or undo per its answer. If Ci is down, send `querystatus T` to all nodes; if none knows, keep resending periodically (postponed) |
| No control record (abort, commit, ready) | Nk failed before answering `prepare T`, so Ci must have aborted: undo(T) |

### Coordinator failure, decided by active participants (p. 1104)

| Situation at active nodes | Decision |
|---|---|
| Some node has `<commit T>` | Commit T |
| Some node has `<abort T>` | Abort T |
| Some node lacks `<ready T>` | Ci cannot have committed, so abort T rather than wait |
| All have `<ready T>` and nothing else | **Wait for Ci** (blocking problem) |

### Persistent messaging protocol (Figure 23.3, pp. 1109–1110)

- **Sending node**: the transaction writes the message, with a **unique message identifier**, to `messages_to_send` (outbox) instead of sending it. A delivery process sends committed messages (concurrency control hides uncommitted ones, and abort deletes them). It **deletes a message only after an acknowledgment**, resends periodically, and after a long time declares it undeliverable and invokes application exception code. Result: delivered **if and only if** the transaction commits.
- **Receiving node**: a transaction adds the message to `received_messages` (inbox) **if not already present**, with processed = false. The acknowledgment is sent **after that transaction commits**, or if the message was already present. Acking before commit could lose the message, and skipping the duplicate check allows multiple delivery.
- **Processing**: one transaction processes a message and sets processed = true, which gives exactly-once processing.
- **Deletion**: received messages must not simply be deleted, since a late duplicate would go undetected. Messages carry timestamps, received messages older than a cutoff are discarded, and recorded ones older than the cutoff can be deleted.

### Unique distributed timestamps (pp. 1117–1118)

```
global unique timestamp = [ local unique timestamp | node (+ thread) identifier ]
                            most significant          least significant
Logical clock rule: transaction with timestamp <x, y> visits Ni and x > LCi  ⇒  LCi := x + 1
```

### Distributed validation constraint (p. 1119)

- StartTS(Ti) ≤ TS(Ti) ≤ FinishTS(Ti). TS(Ti) is the same at all nodes. Roll back a transaction if, when it starts validation at a node, a later-timestamped transaction had already started validation there.

### Linearizability (p. 1121)

Given a set of read and write operations on a data item:
1. there must be a linear ordering of the operations such that each read in the ordering sees the value written by the most recent write preceding it (or the initial value if there is none), and
2. if o1 finishes before o2 begins (by external time), o1 must precede o2 in the linear order.

### Replica concurrency-control protocols (pp. 1123–1125)

| Protocol | Shared lock / read | Exclusive lock / write | Notes |
|---|---|---|---|
| Primary copy | At primary node | At primary node | Simple. Primary failure makes Q inaccessible |
| Majority | > n/2 replicas | > n/2 replicas | ≥ 2(n/2 + 1) msgs per lock, ≥ (n/2 + 1) per unlock. Single-item deadlock, avoided with a fixed lock order |
| Biased | 1 replica | All replicas | Cheap reads, costly writes |
| Quorum consensus | Total weight ≥ Qr | Total weight ≥ Qw | `Qr + Qw > S` and `2 ∗ Qw > S`, S = total weight of nodes holding the item |
| Read one, write all | Any 1 | All | = quorum with unit weights, Qr = 1, Qw = n. One failure blocks writes |

Why the quorum conditions: `Qr + Qw > S` makes every read quorum overlap every write quorum. `2 ∗ Qw > S` makes any two write quorums overlap. The book states the conditions without this justification; it follows from them.

### Majority protocol with version numbers (pp. 1125–1126)

- Lock a **majority** of the n replicas of a before operating on it. Commit replica updates atomically with 2PC.
- **Read**: among the locked replicas, take the value with the **highest version number** (optionally write it back to lower-versioned replicas).
- **Write**: find the highest version number like a read. **New version = highest + 1**. Write all locked replicas and set their version to the new number.
- Tolerates failures if (1) the nodes available at commit hold a majority of replicas of every object written and (2) reads read a majority. Otherwise abort. Reintegration needs no action.

### Spanner TrueTime and commit wait (pp. 1130–1131)

- Local clock t′, uncertainty ϵ: **t′ − ϵ ≤ t ≤ t′ + ϵ**, ϵ typically < 10 msec.
- After all locks are acquired at all nodes, the coordinator reads t′ and sets **tc = t′ + ϵ**. It **waits, holding locks, until true time t ≥ tc**, an interval of **2ϵ**.
- Guarantee: if T1 has commit timestamp tc, then at true time tc, T1 held all its locks. So a version x_t really was the value of x at true time t, and snapshots at time t are well-defined. This gives **external consistency**.
- A snapshot read at t1 waits until no transaction with timestamp ≤ t1 is still committing, including prepared 2PC transactions. Read-only transactions can choose an earlier timestamp to avoid waiting.

### CAP consistency definition (p. 1134)

An execution of a set of reads and writes on replicated data is **consistent** if its result is the same as if the operations were executed on a **single node**, in a **sequential order consistent with the order of operations issued by each process (transaction)**.

### Version-vector comparison (pp. 1141–1142)

| Condition on Vi, Vj | Meaning | Action |
|---|---|---|
| Vi[k] = Vj[k] for all k | Copies identical | None |
| Vi[k] ≤ Vj[k] for all k, vectors not identical | Copy at i is older | i replaces its copy and its vector with j's |
| ∃ k, m: Vi[k] < Vj[k] and Vi[m] > Vj[m] | **Inconsistent**: independent updates | Merge (maybe manually); set V[k] = max(Vi[k], Vj[k]) for each k; the writing node l increments V[l] by 1 and writes item + V |

Worked example (nodes N1, N2, N3; vector [V1, V2, V3]):

| Step | N1 | N2 | N3 |
|---|---|---|---|
| Created at N1 | [1, 0, 0] | | |
| Replicated to N2, updated at N2 | [1, 0, 0] | [1, 1, 0] | |
| Replicated to N3 | | [1, 1, 0] | [1, 1, 0] |
| Concurrent updates at N2 and N3 | | [1, 2, 0] | [1, 1, 1] |

- N1 [1, 0, 0] vs N2 [1, 1, 0]: N2 is newer. N2 vs N3: V2[2] = 2 > V3[2] = 1 but V2[3] = 0 < V3[3] = 1, so they are **inconsistent**.

### Merkle tree (pp. 1143–1145)

- h1(key) gives an n-bit leaf id, with 2^n within a small factor of the number of items. h2(value) gives a long hash. h3(collection of hashes) is order-independent, e.g. sort first.
- Leaf k stores h3 over {h2(vi) : h1(ki) = k}. An index maps h2 values back to items.
- An internal node at depth j has a j-bit id. Node k has children 2k and 2k + 1, and stores h3(v_2k, v_2k+1). Leaves are at depth n, the root at depth 0.
- With a good long hash (e.g. SHA1, 160 bits), equal hashes mean equal contents. Compare the roots, then descend only into differing children, then compare key/value lists at the leaves.
- Cost **O(m log2 N)** (m = differing items, N = total items). A K-ary tree has log_K N levels but sends more data per node. It is preferred when latency is high relative to bandwidth.

### Paxos (single decision) (pp. 1153–1154)

1. Each proposal has a number; different proposals have different numbers.
2. **Phase 1a**: the proposer sends `prepare(n)` to acceptors.
3. **Phase 1b**: an acceptor that already responded to a higher number than n ignores it. Otherwise it **remembers n** and responds with the **highest proposal number m < n it has accepted, with its value v**, or says it has accepted nothing. Responding ≠ accepting.
4. **Phase 2a**: if a **majority** responded, the proposer picks its own value if none was accepted, or else **the v with the highest m**. It sends `accept(v, n)`.
5. **Phase 2b**: an acceptor that has responded to a prepare with **n1 > n** ignores it. Otherwise it **accepts v with number n**.

- Why it works: accepting with number n needs a majority P that answered prepare(n). An earlier majority A that accepted v (number m) intersects P, so the common node reports v with m. A higher-numbered earlier proposal p > n that was accepted by even one node means a majority answered p and so will not answer n. Hence **once a majority accepts v, every later proposal is for v** (p. 1154).

### Raft AppendEntries (pp. 1156–1157)

Parameters: **term** (leader's term), **previousLogEntryPosition**, **previousLogEntryTerm**, **logEntries** (array), **leaderCommitIndex** (all records at that index or earlier are committed, i.e. confirmed on a majority).

Follower steps:
1. If the term in the message is less than currentTerm, return false.
2. If the log has no entry at the previous log entry position whose term matches, return false.
3. If an existing entry at the log position differs from the first record in the message, delete it and all following entries.
4. Append any records in logEntries not already in the log.
5. If leaderCommitIndex > commitIndex, set commitIndex = min(leaderCommitIndex, index of last entry in log).
6. Return true.

Leader election safety: vote only for a candidate whose log is at least as up-to-date. Old-term entries become committed only via a new current-term entry reaching a majority (p. 1158).

## Illustrations

System architecture (Figure 23.1, p. 1099):

```
   computer 1                         computer n
 +-------------+                    +-------------+
 |    TC1      |  transaction       |    TCn      |
 | coordinator |  <-------------->  | coordinator |
 +-------------+                    +-------------+
 |    TM1      |  transaction       |    TMn      |
 |  manager    |  manager           |  manager    |
 +-------------+                    +-------------+
```

Successful 2PC (Figure 23.2, p. 1102):

```
 Coordinator Ci                   Node N1                  Node N2
 force <prepare T>
     |---- prepare T ------------->|                         |
     |---- prepare T --------------------------------------->|
     |                       force <ready T>           force <ready T>
     |<--- ready T ----------------|                         |
     |<--- ready T ------------------------------------------|
 force <commit T>      (fate sealed here)
     |---- commit T -------------->|                         |
     |---- commit T ---------------------------------------->|
     |                       force <commit T>          force <commit T>
 (optional: <-- acknowledge T from each; then write <complete T>)
```

Blocking window (p. 1104):

```
 participant:  ...write <ready T>  ---- Ci crashes ----  ? commit or abort ?
               can abort freely    |  must wait: holds write locks L
               before this point   |  until Ci recovers (or querystatus succeeds)
```

Non-blocking 2PC with consensus (pp. 1106, 1161):

```
 Coordinator ---prepare/ready (normal phase 1)---> participants
 Coordinator ---"T = committed" request---> consensus nodes (majority vote)
                                    <--- decision recorded in replicated log
 Coordinator ---commit T---> participants
 If coordinator dies: new coordinator reads decision from a majority of
 consensus nodes; if none, re-runs phase 1 and records a new decision.
```

Persistent messaging (Figure 23.3, p. 1109):

```
 Sending node                                   Receiving node
 [Txn: DB updates + insert msg]                 [Txn: process unprocessed msg,
        |                                              set processed = true]
        v                                                     ^
 messages_to_send (outbox)                       received_messages (inbox)
        |                                                     ^
 Delivery process: send new msgs,  ---- msg ---->  Receiving process: txn inserts
 resend old ones periodically;                     msg if not present (by msg id);
 delete msg on ack            <---- ack -------   ack only after that txn commits
```

Local and global wait-for graphs (Figures 23.4 and 23.5, p. 1113). The extracted figure lost its arrows, so they are not redrawn. Site S1's graph contains T1, T2, T3 and T5, and site S2's graph contains T2, T3 and T4. T2 and T3 appear at both sites. Each local graph is acyclic, but the union (Figure 23.5, over T1, T2, T3, T4, T5) contains a cycle, so there is a deadlock that no single site can see.

False cycle (Figure 23.6, p. 1114). The S2 edge T3 → T1 is inferred from the text's cycle T1 → T2 → T3; the figure's arrows did not survive extraction:

```
 site N1:  T1 -> T2              site N2:  T3 -> T1
 1. T2 releases its resource at N1:  "remove T1 -> T2" sent from N1
 2. T2 requests resource held by T3 at N2:  "insert T2 -> T3" sent from N2
 If (2) reaches the coordinator before (1):
 coordinator graph:   T1 -> T2 -> T3 -> T1     false cycle, needless rollback
```

Unique timestamp (Figure 23.7, p. 1117):

```
 +---------------------------+----------------+
 |  local unique timestamp   | site identifier|   = global unique identifier
 +---------------------------+----------------+
```

Majority single-item deadlock (four nodes, full replication, p. 1124):

```
 Q replicas:   N1      N2      N3      N4
 X-lock by:    T1      T2      T1      T2
 T1 has 2/4, T2 has 2/4, both need a 3rd  -> deadlock
 (prevented if every transaction locks replicas in order N1, N2, N3, N4)
```

Chain replication (p. 1127):

```
 update -> [head] -> [replica 2] -> ... -> [tail]   <- reads served here
           records & forwards            update complete when tail has it
```

Spanner commit wait (pp. 1130–1131):

```
 local clock   t'                        tc = t' + ϵ          t' + 2ϵ
 true time  [t'-ϵ ........ t'+ϵ]
            |<-- all locks held ------------------------------>| release locks
            read t', set tc                    wait 2ϵ until true time >= tc
```

Merkle tree (Figure 23.8, p. 1144), drawn with the prose's convention (leaf = h3 over the h2 hashes). The printed figure labels the functions the other way round:

```
 items: h1(i1)=00 h1(i2)=01 h1(i3)=11 h1(i4)=00 h1(i5)=10 h1(i6)=11 h1(i7)=10

                         root: h3(v0, v1)
                 /                              \
        0: h3(v00, v01)                    1: h3(v10, v11)
          /          \                       /           \
 00: {i1, i4}    01: {i2}            10: {i5, i7}     11: {i3, i6}
```

Paxos message flow (pp. 1153–1154):

```
 Proposer (via coordinator)            Acceptors A1..Ak (need majority)
   |--- 1a prepare(n) ------------------->|
   |<-- 1b promise: (m, v) or "none" -----|  ignore if already answered > n
   |  choose v with highest m, else own value
   |--- 2a accept(v, n) ----------------->|
   |                                      |  2b accept unless answered prepare n1 > n
 Learners <-------- accepted (v, n) ------|  majority accepted v => v chosen
```

Raft logs (Figure 23.9, p. 1156). Top number = term, below = entry:

```
 log index     1      2      3      4      5      6      7
 leader      1:x←2  1:z←2  1:x←3  2:x←4  3:x←1  3:y←6  3:z←4
 follower 1  1:x←2  1:z←2  1:x←3  2:x←4  3:x←1
 follower 2  1:x←2  1:z←2  1:x←3  2:x←4  3:x←1  3:y←6  3:z←4
 follower 3  1:x←2  1:z←2  1:x←3
 follower 4  1:x←2  1:z←2  1:x←3  2:x←4  3:x←1  3:y←6
             |<------------ committed entries ------------>|  (1..6: leader, f2, f4 = 3 of 5)
```

Raft AppendEntries round (pp. 1156–1157):

```
 client --append--> Leader (term t): append record tagged t
 Leader --AppendEntries(t, prevPos, prevTerm, entries, leaderCommitIndex)--> followers
 followers --true / false(+currentTerm)--> Leader
   majority true  -> record committed, report success to client
   false: stale term -> leader steps down; log mismatch -> retry from earlier prevPos
```

Replicated state machine (Figure 23.10, p. 1159):

```
 Client --(y ← 7)--> Leader
  Leader            Follower           Follower
  Consensus module  Consensus module   Consensus module
  Log: x←2 z←2 x←3 y←4 y←7   (same log at each node)
  State: x 3, y 7, z 3       (as printed in the figure)
 Leader declares a record committed after it is replicated at a majority;
 each replica updates its state machine only after the record is committed.
```

The figure prints state z = 3, but the visible log only contains z ← 2. The example is meant to show identical logs and states on all replicas.

## Compared with Elmasri & Navathe

| Topic | Silberschatz et al. (this chapter) | Elmasri & Navathe |
|---|---|---|
| 2PC | Full protocol with log records `<prepare T>`, `<ready T>`, `<no T>`, `<commit T>`, `<abort T>`, `<complete T>`, failure cases and `<ready T, L>` (23.2.1) | Ch 23.4.1 points to Ch 22.6 (multidatabase recovery) and describes only the vote and commit phases |
| 3PC | One paragraph: avoids blocking under assumptions, unsafe under partition in the basic variant (p. 1107) | Ch 23.4.2 gives more detail: prepare-to-commit (precommit) phase, timeouts |
| Non-blocking commit | Consensus-recorded decision (Spanner), 23.2.2 and 23.8.5 | Not covered |
| Distinguished-copy locking | Single lock manager, primary copy (23.3.1, 23.4.2.1) | Primary site, primary site with backup, primary copy (23.3.1) |
| Voting | Majority, biased and quorum consensus (`Qr + Qw > S`, `2 ∗ Qw > S`) protocols | "Voting" with majority grants (23.3.2); no biased or quorum protocols |
| Coordinator replacement | Backup coordinator, leases, bully, randomized retry, terms, ZooKeeper/Chubby (23.7) | Backup site and a majority-vote election, briefly (23.3.1, p. 856) |
| Distributed deadlock | Local/global wait-for graphs, false cycles (23.3.2) | Mentioned as a problem (23.3) |
| CAP | Consistency defined as an execution equivalent to a single-node sequential order (p. 1134) | Ch 24.2: consistency = nodes see the same copies; stresses that CAP-C ≠ ACID-C |
| Weak consistency | BASE, asynchronous/lazy replication, eventual consistency, version vectors with exact rules, reconciliation, Merkle trees | Ch 24.1.2 eventual consistency, master-slave and master-master replication; Ch 24.4.2 Voldemort vector clocks and read repair |
| Terminology | Multimaster / update-anywhere, version vector, primary copy | Master-master, vector clock, distinguished copy |
| Consensus | Paxos phases 1a–2b, Raft AppendEntries, replicated state machines | Not covered (ZooKeeper only named as HBase infrastructure, Ch 24.5) |
| Not in this chapter | Fragmentation, allocation, distributed query processing, catalog schemes (in other SKS chapters) | Ch 23.2, 23.5, 23.8 |

Both books agree that 2PC blocks on coordinator failure, that primary-copy locking is simple but has a single point of failure, and that NoSQL systems trade consistency for availability under partitions.

## Common pitfalls

- **The fate of T is sealed when the coordinator forces `<commit T>` or `<abort T>`**, not when messages are sent or acknowledged (p. 1101).
- **A participant may abort on its own only before sending `ready T`.** After `<ready T>` it must obey the coordinator and keep its locks (p. 1102).
- **Blocking happens only when every active node has `<ready T>` and nothing else.** If any active node lacks `<ready T>`, they can safely abort (p. 1104).
- **`<complete T>` is optional** and only lets the coordinator forget T. It is not part of the commit decision (p. 1103).
- **No cycle in any local wait-for graph does not mean no deadlock.** Only the global graph shows it, and the global graph can also show false cycles (pp. 1113–1114).
- **The node identifier goes in the least significant bits** of a global timestamp. Putting it first makes one node's timestamps always larger (p. 1117).
- **Quorum consensus needs both conditions.** `Qr + Qw > S` alone does not stop two concurrent writes on disjoint write sets. `2 ∗ Qw > S` does (p. 1124).
- **"Read one, write all available" is not consistent** under link failures or partitions (p. 1125).
- **Linearizability is about one data item** and is orthogonal to serializability (p. 1121).
- **Version-number test-and-set prevents lost updates but not non-serializable schedules** (p. 1120).
- **Local snapshot isolation at each node does not give global SI** (p. 1131).
- **Version vectors detect conflicts; they do not resolve them.** Reconciliation is application-specific (pp. 1142–1143).
- **CAP's C is not ACID's C** (it is single-copy-equivalent behaviour of operations), and **BASE's "eventually consistent" says nothing about how long** convergence takes (pp. 1134–1135).
- **Leases depend on clock synchronization.** Holders must check a safety margin t′, and lock managers wait extra time (p. 1116).
- **In Paxos, responding to a prepare is not accepting** (p. 1154). **In Raft, an entry is committed only once it is on a majority**, and a new leader cannot commit old-term entries just by counting replicas (pp. 1156, 1158).

## Self-check

1. List the 2PC log records written by coordinator and participants in a successful run, in order, and say which are forced.
2. A participant recovers and finds `<ready T>` in its log but no decision, and the coordinator is down. What does it do?
3. The coordinator fails. Active nodes N1 and N2 both have `<ready T>`, and N3 has no `<ready T>`. What happens to T, and why?
4. What is `<ready T, L>` for?
5. Give the quorum consensus conditions. With unit weights and S = 5, is Qr = 2, Qw = 4 legal? Is Qr = 3, Qw = 3? Is Qr = 1, Qw = 4?
6. Why can the majority protocol deadlock on a single item, and how is that prevented?
7. In the majority protocol with version numbers, how are reads and writes performed, and why is reintegration trivial?
8. Explain Spanner's commit wait and what it guarantees.
9. Compare version vectors [2, 1, 0] and [1, 1, 1]. Then compare [1, 1, 0] and [1, 2, 0].
10. In Paxos phase 2a, which value must the proposer send, and why does this prevent two different values from being chosen?

<details><summary>Answers</summary>

1. Coordinator: `<prepare T>` (forced). Each participant: `<ready T>` (forced, with all of T's records). Coordinator: `<commit T>` (forced, fate sealed). Each participant: `<commit T>` on receiving `commit T`. Optionally `acknowledge T` messages and then `<complete T>` at the coordinator (pp. 1101–1103).
2. It sends `querystatus T` to all nodes. Any node that knows whether T committed or aborted tells it, and it redoes or undoes T. If no node knows, the decision is postponed and it periodically resends `querystatus` until a node with the information (at least Ci's node) recovers (pp. 1103–1104).
3. Abort T. A node without `<ready T>` cannot have sent `ready T`, so Ci cannot have decided commit. It may have decided abort, and aborting is preferable to waiting (p. 1104).
4. L lists T's write locks at the time of the record. On restart the locks of in-doubt transactions are reacquired, so normal processing can resume before their outcome is known. Recovery is faster and never blocks (p. 1105).
5. `Qr + Qw > S` and `2 ∗ Qw > S` (p. 1124). (2, 4): 6 > 5 and 8 > 5, legal. (3, 3): 6 > 5 and 6 > 5, legal (the majority protocol). (1, 4): 5 is not > 5, illegal, because a read could miss the latest write.
6. Two transactions can each lock part of the replicas, e.g. T1 at N1 and N3 and T2 at N2 and N4 with four replicas, and each waits for a third lock. It is prevented by requesting replica locks in the same predetermined order at all nodes (pp. 1123–1124).
7. Lock a majority. Reads return the value with the highest version among the locked replicas. Writes find the highest version, set new = highest + 1, and write all locked replicas with that version. Every read majority intersects the last write majority, so the latest version is always found and stale nodes need no catch-up (pp. 1125–1126).
8. After acquiring all locks, read local time t′ and use tc = t′ + ϵ. Keep holding the locks until true time ≥ tc, which means waiting 2ϵ. At true time tc, the transaction held all its locks, so timestamps match real commit order (external consistency) and snapshots at a time t are well-defined (pp. 1130–1131).
9. [2, 1, 0] vs [1, 1, 1]: entry 1 is larger in the first and entry 3 is larger in the second, so the copies are inconsistent. Merge with max to [2, 1, 1], and the writing node increments its own entry. [1, 1, 0] vs [1, 2, 0]: every entry ≤ and the vectors differ, so the first is older and is replaced (pp. 1141–1142).
10. If any responding acceptor has already accepted a value, the proposer sends the one with the highest accepted number m. Otherwise it may send its own value. A value accepted by a majority A shares a node with any prepare-majority P, so every later proposal learns and re-proposes that value (p. 1154).

</details>
