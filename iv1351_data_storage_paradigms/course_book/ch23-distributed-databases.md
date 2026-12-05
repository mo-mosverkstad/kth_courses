# Chapter 23 — Distributed Database Concepts

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 10: Distributed Databases, NOSQL Systems, and Big Data · pp. 841–882
> **IV1351 relevance:** Outside the core IV1351 syllabus; extends transactions, concurrency control and query processing to distributed settings.

## At a glance

- A distributed database (DDB) is a collection of multiple logically interrelated databases distributed over a computer network; a DDBMS manages it while making the distribution transparent to the user (p. 842).
- Distributed design breaks relations into fragments (horizontal = sharding, vertical, or mixed), then allocates fragments, possibly replicated, to sites. Fragmentation and allocation are recorded in a fragmentation schema and an allocation schema (pp. 847–850).
- Concurrency control for replicated data either designates a distinguished copy that holds the locks (primary site, primary site with backup, primary copy) or uses voting among all copies (pp. 854–856).
- Atomic termination of distributed transactions uses two-phase commit (2PC); its blocking behaviour on coordinator failure motivates three-phase commit (3PC) (pp. 857–858).
- In distributed query processing, network transfer is often the dominant cost; the semijoin reduces a relation before it is shipped (pp. 860–863).
- DDBMSs are classified by distribution, autonomy and heterogeneity (pure distributed, federated, multidatabase/peer-to-peer). Catalogs can be centralized, fully replicated or partially replicated (pp. 865–866, 875).

Notation: subscripts are written with an underscore, so `σ_{Dno=5}(EMPLOYEE)` is a selection and `R ⋈_{A=B} S` a join; `⋉` is the semijoin. The running example is the COMPANY database (Figures 5.5/5.6).

## Section by section

### Chapter introduction (pp. 841–842)

- Distributed computing splits a big problem across cooperating networked sites; DDB technology merges database and distributed systems technology. Newer big data technologies (NOSQL, Chapter 24; map-reduce and cloud, Chapter 25) build on these concepts (pp. 841–842).

### 23.1 Distributed Database Concepts

#### 23.1.1 What Constitutes a DDB

- Minimum conditions (p. 842): connection of database nodes (sites) over a computer network; logical interrelation of the connected databases; possible absence of homogeneity (nodes need not be identical in data, hardware or software).
- Sites may be on a LAN (same building) or a WAN (geographically distributed); combinations are common (p. 842). Network type and topology affect query processing and design strategy, but for architecture it only matters that every site can communicate, directly or indirectly, with every other site. Network details are invisible to the end user (p. 843).

#### 23.1.2 Transparency

- Transparency extends hiding implementation details. In a centralized DB it means logical and physical data independence; a DDB adds new kinds (p. 843).
- Data organization transparency (distribution or network transparency): freedom from network operational details and data placement. It splits into location transparency (the command is independent of where the data is and where it was issued) and naming transparency (a named object is accessible unambiguously without specifying its location) (p. 843).
- Replication transparency: the user is unaware of copies stored at multiple sites (p. 843).
- Fragmentation transparency: the user is unaware of fragments (horizontal or vertical) (pp. 843–844).
- Design transparency and execution transparency: freedom from knowing how the DDB is designed and where a transaction executes (p. 844).
- Figure 23.1 shows EMPLOYEE, PROJECT and WORKS_ON fragmented by city (Chicago headquarters, San Francisco, Los Angeles, New York, Atlanta) with some replication (p. 844).

#### 23.1.3 Availability and Reliability

- Reliability: probability the system is running (not down) at a certain time point. Availability: probability the system is continuously available during a time interval (p. 844).
- Failure = deviation from specified behaviour; error = subset of system states that causes the failure; fault = cause of an error (p. 844).
- Reliability comes from fault tolerance (detect and remove faults before failure) or exhaustive design and testing. The recovery manager handles transaction, hardware and network failures (lost, corrupted or out-of-order messages, line failures) (pp. 844–845).
- In DDB discussions, "availability" is often used as an umbrella term for both (p. 845).

#### 23.1.4 Scalability and Partition Tolerance

- Scalability: how far the system can expand capacity while operating without interruption. Horizontal scalability adds nodes and redistributes data and load to them; vertical scalability expands the storage or processing power of individual nodes (p. 845).
- Network faults can partition nodes into groups that can talk internally but not across groups. Partition tolerance: the system can continue operating while the network is partitioned (p. 845).

#### 23.1.5 Autonomy

- Autonomy: the extent to which individual nodes can operate independently; high autonomy gives flexibility and customized maintenance (p. 845).
- Design autonomy (independent data model and transaction techniques), communication autonomy (each node decides what to share), execution autonomy (users act as they please) (p. 845).

#### 23.1.6 Advantages of Distributed Databases

- Four advantages (p. 846): easier, more flexible application development (transparency); increased availability (faults isolated to their site, replication can hide a failure, survival of partitioning); improved performance (data localization, smaller local databases, interquery and intraquery parallelism); easier expansion via scalability.
- Transparency is a compromise between ease of use and overhead; it complements autonomy, which gives users tighter control of local databases (p. 846).

### 23.2 Data Fragmentation, Replication, and Allocation Techniques for Distributed Database Design

- Fragments are logical units assigned to sites; replication stores some data at more than one site; allocation assigns fragments or replicas to sites. This information lives in a global directory (p. 847).

#### 23.2.1 Data Fragmentation and Sharding

- Simplest unit is a whole relation; usually relations are split further (p. 847).
- Horizontal fragment (shard): a subset of tuples, specified by a condition on one or more attributes, e.g. EMPLOYEE with (Dno = 5), (Dno = 4), (Dno = 1); PROJECT with (Dnum = 5), (Dnum = 4), (Dnum = 1) (pp. 847–848).
- Derived horizontal fragmentation applies the partitioning of a primary relation (DEPARTMENT) to secondary relations related by a foreign key (EMPLOYEE, PROJECT) (p. 848).
- Vertical fragment: keeps only certain attributes. The split {Name, Bdate, Address, Sex} / {Ssn, Salary, Super_ssn, Dno} is improper because the fragments share no attribute; Ssn must be added to the first (p. 848).
- Horizontal fragment = `σ_{Ci}(R)`; reconstruction uses UNION. Vertical fragment = `π_{Li}(R)`; reconstruction uses OUTER UNION, or FULL OUTER JOIN (pp. 848–849).
- Mixed (hybrid) fragmentation: combining both, e.g. six EMPLOYEE fragments; reconstruct with UNION and OUTER UNION/OUTER JOIN in the right order (p. 849).
- General form `π_L(σ_C(R))`: C = TRUE, L ≠ ATTRS(R) gives vertical; C ≠ TRUE, L = ATTRS(R) gives horizontal; both differ gives mixed; C = TRUE and L = ATTRS(R) is the relation itself (p. 849).
- Fragmentation schema: a set of fragments covering all attributes and tuples so the database can be reconstructed. Disjointness (except repeated primary keys) is useful but not necessary (pp. 849–850).
- Allocation schema: maps each fragment to the site(s) storing it; a fragment at several sites is replicated (p. 849).

#### 23.2.2 Data Replication and Allocation

- Full replication (whole database at every site): high availability (works while one site is up) and fast reads, but drastically slower updates and more expensive concurrency control and recovery (pp. 849–850).
- No replication (nonredundant allocation): each fragment at exactly one site; fragments must be disjoint except for repeated primary keys (p. 850).
- Partial replication: anything in between; e.g. mobile workers carrying partially replicated databases and synchronizing periodically. A description of replication is a replication schema (p. 850).
- Data distribution (data allocation) depends on performance and availability goals and on transaction types and frequencies at each site. Read-mostly, high-availability workloads suit full replication; site-local access suits allocation at that site only; heavy updates argue for limited replication. Optimal allocation is a complex optimization problem (p. 850).

#### 23.2.3 Example of Fragmentation, Allocation, and Replication

- Three sites: site 1 is headquarters (whole database, including DEPENDENT); sites 2 and 3 serve departments 5 and 4 and mainly use Name, Ssn, Salary, Super_ssn of EMPLOYEE (pp. 850–851).
- Steps: horizontally fragment DEPARTMENT by Dnumber; derive fragments of EMPLOYEE, PROJECT, DEPT_LOCATIONS via Dno, Dnum, Dnumber; vertically fragment EMPLOYEE fragments to {Name, Ssn, Salary, Super_ssn, Dno}. Results: mixed fragments EMPD_5 and EMPD_4 (Figure 23.2), plus DEP_5, DEP_5_LOCS, PROJS_5, WORKS_ON_5 etc. All are replicated, since site 1 holds everything (p. 851).
- WORKS_ON (an M:N relationship) has no department attribute. An employee may work on another department's project, e.g. <333445555, 10, 10.0> (dept 5 employee, dept 4 project) (p. 851).
- Figure 23.3 fragments WORKS_ON into G1–G9: first by the employee's department (condition C), then by the controlling department of the project. G1 ∪ G2 ∪ G3 = tuples for dept 5 employees; G1 ∪ G4 ∪ G7 = tuples for dept 5 projects (pp. 851, 853).
- Site 2 stores G1, G2, G3, G4, G7; site 3 stores G4, G5, G6, G2, G8. G2 and G4 are replicated at both, so joins with local EMPLOYEE or PROJECT fragments are fully local (p. 851).

### 23.3 Overview of Concurrency Control and Recovery in Distributed Databases

- New problems compared with a centralized DBMS (p. 854): keeping multiple copies consistent (and re-syncing a recovered copy); failure of individual sites, which must be brought up to date before rejoining; failure of communication links, up to network partitioning; distributed commit, usually handled by 2PC; distributed deadlock across sites.

#### 23.3.1 Distributed Concurrency Control Based on a Distinguished Copy of a Data Item

- One copy of each item is the distinguished copy; its locks are kept there and all lock/unlock requests go to its site (p. 854).
- Primary site technique: one site is coordinator for all items. Simple extension of centralized locking (2PL still gives serializability), but a bottleneck and a single point of failure. Reads can use any copy after a Read_lock; after a Write_lock the DDBMS must update all copies before releasing the lock (p. 855).
- Primary site with backup site: lock information kept at both; the backup takes over on failure and a new backup is chosen. Slower lock acquisition (recorded at both sites); overload problem remains (p. 855).
- Primary copy technique: distinguished copies of different items at different sites, spreading the load. A site failure affects only transactions locking items whose primary copies are there; backups can be added (p. 855).
- Choosing a new coordinator: with no backup, all running transactions are aborted and restarted, and a new primary site and lock manager are created. With a backup, processing is suspended while it becomes primary and a new backup gets the lock information (p. 856).
- Election: if no backup exists or both are down, a site Y that repeatedly fails to reach the coordinator proposes itself to all running sites; with a majority of yes votes it declares itself coordinator. The algorithm also resolves simultaneous attempts (p. 856).

#### 23.3.2 Distributed Concurrency Control Based on Voting

- No distinguished copy: a lock request goes to all sites with a copy; each copy grants or denies its own lock (p. 856).
- A majority of grants means the transaction holds the lock and informs all copies; no majority within a time-out means it cancels and informs all sites (p. 856).
- Truly distributed, but higher message traffic than distinguished-copy methods, and very complex if site failures during voting are handled (p. 856).

#### 23.3.3 Distributed Recovery

- Even detecting a site failure is hard: if X gets no reply from Y, the message may have been lost, Y may be down, or Y's reply may have been lost (pp. 856–857). Distributed commit: a transaction updating several sites cannot commit until every site has recorded its local effects permanently in its local log; 2PC is used (p. 857).

### 23.4 Overview of Transaction Management in Distributed Databases

- Global and local transaction managers plus the concurrency control and recovery manager together guarantee ACID (p. 857).
- The global transaction manager (often the originating site) coordinates execution across sites. It exports BEGIN_TRANSACTION, READ, WRITE, END_TRANSACTION, COMMIT_TRANSACTION, ROLLBACK/ABORT: READ returns a valid local copy if available; WRITE makes updates visible at all replicas; ABORT leaves no effects anywhere; COMMIT records writes persistently at all copies (p. 857).
- The concurrency controller acquires/releases locks (blocking if needed); the runtime processor executes the operation; then locks are released and the transaction manager is updated (pp. 857–858).

#### 23.4.1 Two-Phase Commit Protocol

- 2PC (described in full in Section 22.6) needs a global recovery manager, the coordinator, in addition to local recovery managers and their logs and tables (p. 858).
- Its drawbacks led to 3PC (p. 858).

#### 23.4.2 Three-Phase Commit Protocol

- The main drawback of 2PC is that it is blocking: coordinator failure makes all participants wait, possibly while holding locks; outcomes can even become nondeterministic (p. 858).
- 3PC splits 2PC's second phase into prepare-to-commit and commit (p. 858).
- If the coordinator crashes in the commit subphase, another participant can finish the transaction by asking whether a prepare-to-commit was received; if not, it safely aborts (p. 858).
- A maximum time-out bounds commit/abort time, so locks are released on time-out; a participant without a precommit message aborts and releases locks (p. 858).

#### 23.4.3 Operating System Support for Transaction Management

- Benefits (pp. 858–859): the OS knows about DBMS semaphores (otherwise deactivating a lock-holding process blocks others); specialized hardware support for locking; common operations such as 2PC in the kernel so each DDBMS need not reimplement them.

### 23.5 Query Processing and Optimization in Distributed Databases

#### 23.5.1 Distributed Query Processing

- Four stages (pp. 859–860): (1) query mapping to an algebraic query on global relations via the global conceptual schema, ignoring distribution; (2) localization into queries on individual fragments using distribution and replication information; (3) global query optimization, choosing the closest-to-optimal candidate by a time cost combining CPU, I/O and communication (often dominant, especially over a WAN); (4) local query optimization with centralized techniques.
- Stages 1–3 run at a central control site; stage 4 locally (p. 860).

#### 23.5.2 Data Transfer Costs of Distributed Query Processing

- Transferring intermediate and final results over the network is an added cost; reducing data transfer is an optimization criterion (p. 860).
- Worked example (Figure 23.4, pp. 860–862), detailed in Highlights below: EMPLOYEE at site 1 (1,000,000 bytes), DEPARTMENT at site 2 (3,500 bytes), queries Q and Q′, result at site 3 or site 2.

#### 23.5.3 Distributed Query Processing Using Semijoin

- Idea: send the joining column of R to S's site, join there, ship back only the join attribute plus required attributes of matching S tuples (p. 862).
- `R ⋉_{A=B} S` gives the same result as `π_R(R ⋈_{A=B} S)`; implemented by shipping `F = π_B(S)` to R's site and joining F with R (p. 863).
- The semijoin is not commutative: `R ⋉ S ≠ S ⋉ R` (p. 863).

#### 23.5.4 Query and Update Decomposition

- Without distribution transparency the user names fragments (e.g. PROJS_5 and WORKS_ON_5 at site 2 vs PROJECT and WORKS_ON at site 1) and must keep replicas consistent (p. 863).
- With full transparency the user queries the global schema; a query decomposition module splits the query into site subqueries and plans how to combine results, choosing a replica where needed (p. 863).
- The catalog stores, per fragment, an attribute list (vertical) and a guard condition (horizontal), or both (mixed). Site 1 fragments have guard TRUE and attribute list * (pp. 863–864).
- Figure 23.5 guards: EMPD5 has Dno = 5; DEP5, DEP5_LOCS have Dnumber = 5; PROJS5 has Dnum = 5; WORKS_ON5 has `Essn IN (π_Ssn(EMPD5)) OR Pno IN (π_Pnumber(PROJS5))` (p. 864).
- Update decomposition: inserting employee Alex B. Coleman (Dno = 4) becomes two inserts: the full tuple into EMPLOYEE at site 1 and the projected tuple into EMPD4 at site 3 (p. 864).
- Query decomposition for "names and hours of employees working on dept 5 projects", submitted at site 2 (p. 865):
  - `T1 ← π_Essn(PROJS5 ⋈_{Pnumber=Pno} WORKS_ON5)` at site 2; send Essn to site 1;
  - `T2 ← π_{Essn,Fname,Lname}(T1 ⋈_{Essn=Ssn} EMPLOYEE)` at site 1; send back;
  - `RESULT ← π_{Fname,Lname,Hours}(T2 * WORKS_ON5)` at site 2.
  - Alternative: send Q to site 1 and return the result; the optimizer picks the cheaper estimate.

### 23.6 Types of Distributed Database Systems

- Homogeneous DDBMS: all servers and all clients use identical software; otherwise heterogeneous (p. 865).
- Local autonomy: none if local sites cannot function standalone; some if local transactions may access a server directly (p. 865).
- Figure 23.6 classifies along distribution, autonomy and heterogeneity (pp. 865–866): A = traditional centralized (complete autonomy, no distribution or heterogeneity); B = pure distributed DB (looks centralized, single conceptual schema, zero local autonomy); C = federated database system (FDBS), autonomous servers with a shared global schema; D = multidatabase system (full autonomy, no global schema, built interactively as needed), or a peer-to-peer system with full autonomy and heterogeneity.
- FDBS and multidatabase are hybrids, and the distinction is not strictly followed; both are called FDBSs generically. Heterogeneous servers (relational, network, object, hierarchical) need a canonical system language and translators (pp. 866–867).

#### 23.6.1 Federated Database Management Systems Issues

- Sources of heterogeneity (p. 867): differences in data models (legacy, relational, object, files; same information as attribute, relation or value), constraints (e.g. ER relationships as referential integrity, triggers), and query languages (SQL-89, SQL-92, SQL-99, SQL:2008, vendor types and operators).
- Semantic heterogeneity: differences in meaning, interpretation and intended use of the same or related data; the biggest hurdle in designing global schemas (p. 867).
- Design autonomy parameters that drive it: universe of discourse (e.g. US vs Japanese customer accounts, currency), representation and naming, understanding and subjective interpretation (chief contributor), transaction and policy constraints, derivation of summaries (pp. 867–868).
- Enterprises use middleware, application servers (WebLogic, WebSphere) and ERP systems (SAP, J. D. Edwards) to route queries and data (p. 868).
- Component autonomies: communication (whether to communicate), execution (run local operations without interference and decide their order), association (whether and how much functionality and resources to share). Challenge: interoperation while preserving these (p. 868).

### 23.7 Distributed Database Architectures

#### 23.7.1 Parallel versus Distributed Architectures

- Shared memory (tightly coupled): processors share disk and primary memory. Shared disk (loosely coupled): share disk, own memory. These give parallel DBMSs, not DDBMSs (p. 869).
- Sharing both memories is also called shared-everything (p. 869, footnote 4).
- Shared-nothing: each processor has its own memory and disk, communicating over a high-speed interconnect. It resembles a DDB but nodes are symmetric and homogeneous, whereas DDB nodes are often heterogeneous; it is considered a parallel DB environment (p. 869).
- Figure 23.7: (a) shared-nothing, (b) centralized database with distributed access, (c) truly distributed database (pp. 869–870).

#### 23.7.2 General Architecture of Pure Distributed Databases

- Schema architecture (Figure 23.8): external views over a global conceptual schema (GCS, provides network transparency); each site has a local conceptual schema (LCS) and local internal schema (LIS). GCS, LCS and their mappings provide fragmentation and replication transparency (pp. 869–871).
- Components: global query compiler (checks constraints via global catalog), global query optimizer (uses global and local schemas, cost function of CPU, I/O, network latency and intermediate result sizes), global transaction manager coordinating with local transaction managers; each local DBMS has its own optimizer, transaction manager, execution engine and local catalog (p. 871).

#### 23.7.3 Federated Database Schema Architecture

- Five levels (Figure 23.9, after Sheth and Larson) (pp. 871–872): local schema (full conceptual schema of a component DB); component schema (local schema translated into the canonical or common data model, CDM, with command mappings); export schema (subset available to the FDBS); federated schema (global schema integrating all shareable export schemas); external schema (per user group or application).

#### 23.7.4 An Overview of Three-Tier Client/Server Architecture

- Full-scale DDBMSs are rare; distributed applications are built on client/server architectures, now typically three-tier (Figure 23.10): presentation layer (client; browser, HTML, JavaScript; HTTP), application layer (business logic, security checks; ODBC, JDBC, SQL/CLI) and database server (SQL processing; results possibly as XML) (pp. 872–874).
- The application server may use a data dictionary of data distribution to decompose a global query into site queries, collect results (possibly XML), and combine and format them (e.g. HTML) for the client. It also plans distributed execution, keeps replicas consistent via global concurrency control and ensures global atomicity via global recovery (p. 874).
- Distribution transparency: the application server runs global queries as if the database were centralized; some DDBMSs lack it (pp. 874–875).

### 23.8 Distributed Catalog Management

- Catalogs are databases of metadata about the DDB; efficient management affects autonomy, view management, distribution and replication (p. 875).
- Centralized catalogs: whole catalog at one site; easy, but hurts reliability, availability, autonomy and load distribution. Remote reads lock data at the central site, send it, and unlock on acknowledgment; all updates go through the central site (bottleneck for writes) (p. 875).
- Fully replicated catalogs: complete copy at every site; fast local reads, but updates are broadcast and run as transactions with centralized 2PC (p. 875).
- Partially replicated catalogs: each site holds complete catalog information for its local data and may cache remote entries (possibly stale). The system tracks the birth site and copy sites; changes propagate immediately to the birth site; refreshing stale caches can wait until access. Users may create synonyms for remote objects (p. 875).

### 23.9 Summary

- Recaps the chapter: reasons for distribution, transparency, availability/reliability, scalability and partition tolerance, autonomy, fragmentation/replication/allocation, distributed concurrency control and recovery, 2PC/3PC, distributed query processing and semijoin, DDBMS types, architectures and catalog management (p. 876).

## Key terms

| Term | Meaning |
|---|---|
| Distributed database (DDB) | Collection of multiple logically interrelated databases distributed over a computer network (p. 842) |
| DDBMS | Software that manages a DDB while making distribution transparent to the user (p. 842) |
| Data organization transparency | Also distribution/network transparency; freedom from network details and data placement (p. 843) |
| Location transparency | Command is independent of where data resides and where the command is issued (p. 843) |
| Naming transparency | A named object can be accessed unambiguously without specifying its location (p. 843) |
| Replication / fragmentation transparency | User is unaware of copies / of fragments (pp. 843–844) |
| Design / execution transparency | Freedom from knowing how the DDB is designed / where a transaction executes (p. 844) |
| Reliability vs availability | Probability of running at a time point vs continuously available over an interval (p. 844) |
| Horizontal vs vertical scalability | Adding nodes vs expanding capacity of individual nodes (p. 845) |
| Partition tolerance | Ability to keep operating while the network is partitioned (p. 845) |
| Autonomy | Extent to which nodes operate independently: design, communication, execution (and association in FDBSs) (pp. 845, 868) |
| Horizontal fragment (shard) | Subset of tuples defined by a predicate, `σ_C(R)` (pp. 847–848) |
| Derived horizontal fragmentation | Partitioning of a primary relation applied to secondary relations via foreign keys (p. 848) |
| Vertical fragment | Subset of attributes, `π_L(R)`, which must include the primary key (p. 848) |
| Mixed (hybrid) fragment | `π_L(σ_C(R))` with C ≠ TRUE and L ≠ ATTRS(R) (p. 849) |
| Complete horizontal fragmentation | Every tuple satisfies C1 OR … OR Cn; often also disjoint (no tuple satisfies Ci AND Cj) (p. 848) |
| Complete vertical fragmentation | L1 ∪ … ∪ Ln = ATTRS(R) and Li ∩ Lj = PK(R) for i ≠ j (p. 848) |
| Fragmentation schema | Set of fragments covering all attributes and tuples from which the DB can be reconstructed (p. 849) |
| Allocation schema | Mapping from each fragment to the site(s) storing it (p. 849) |
| Full / partial / no replication | Whole DB at every site / some fragments replicated / each fragment at one site (nonredundant) (pp. 849–850) |
| Primary site / primary copy | Distinguished copies (the copies whose sites hold the locks) all at one site / spread over sites (pp. 854–855) |
| Election | Procedure where a site gaining a majority of yes votes becomes the new coordinator (p. 856) |
| Voting method | Lock granted if a majority of copies grant it; no distinguished copy (p. 856) |
| Two-phase commit (2PC) | Atomic commit protocol with a coordinator; blocking on coordinator failure (pp. 857–858) |
| Three-phase commit (3PC) | Splits 2PC's second phase into prepare-to-commit and commit; non-blocking with time-outs (p. 858) |
| Semijoin `R ⋉_{A=B} S` | Same result as `π_R(R ⋈_{A=B} S)`; ships only `π_B(S)` (p. 863) |
| Homogeneous vs heterogeneous DDBMS | All servers and clients use identical software, or not (p. 865) |
| Federated DB system (FDBS) | Autonomous component DBMSs with a shared global (federated) schema (p. 866) |
| Multidatabase system | Full local autonomy; no global schema, built interactively as needed (p. 866) |
| Semantic heterogeneity | Differences in meaning, interpretation and intended use of the same or related data (p. 867) |
| Distributed catalog schemes | Centralized, fully replicated, partially replicated (p. 875) |

## Highlights — must know

### Transparency kinds (pp. 843–844)

- Data organization (location + naming), replication, fragmentation, design and execution transparency: the user need not know where data or commands are, that copies or fragments exist, how the DDB is designed, or where a transaction runs.

### Fragmentation and its correctness (pp. 847–849)

| Type | Definition | Book example | Reconstruction |
|---|---|---|---|
| Horizontal | `σ_{Ci}(R)` | EMPLOYEE by Dno = 5, 4, 1; PROJECT by Dnum = 5, 4, 1 | UNION |
| Derived horizontal | Fragment secondary relations by primary's partitioning via FK | DEPARTMENT → EMPLOYEE, PROJECT | UNION |
| Vertical | `π_{Li}(R)`, each Li includes PK | L1 = {Ssn, Name, Bdate, Address, Sex}, L2 = {Ssn, Salary, Super_ssn, Dno} | OUTER UNION or FULL OUTER JOIN |
| Mixed | `π_L(σ_C(R))` | EMPD_5, EMPD_4 (six EMPLOYEE fragments in general) | UNION and OUTER UNION/OUTER JOIN in order |

- Completeness: horizontal requires every tuple to satisfy some Ci; vertical requires the projection lists to cover ATTRS(R).
- Reconstruction: the fragments must allow the relation (and the whole database, for a fragmentation schema) to be rebuilt; this is why every vertical fragment needs the primary key.
- Disjointness: horizontal requires no tuple to satisfy two conditions; vertical fragments may overlap only on PK(R). The book calls disjointness useful but not necessary for a fragmentation schema (pp. 849–850).
- Counter-examples: (Salary > 50000) and (Dno = 4) are neither complete nor disjoint; L1 = {Name, Address}, L2 = {Ssn, Name, Salary} violate both vertical conditions (p. 849).

### Allocation and replication trade-offs (pp. 849–850)

| Strategy | Availability | Reads | Updates / CC and recovery |
|---|---|---|---|
| Full replication | Highest; runs while any site is up | Fast, local | Drastically slower; most expensive |
| Partial replication | In between | Local where replicated | Moderate |
| No replication (nonredundant) | Lowest | May need remote access | Cheapest; fragments disjoint except PKs |

### Data transfer costs and the semijoin (Figure 23.4, pp. 860–863)

Setup: EMPLOYEE at site 1, 10,000 records × 100 bytes = 1,000,000 bytes (Ssn 9, Fname 15, Lname 15, Dno 4 bytes). DEPARTMENT at site 2, 100 records × 35 bytes = 3,500 bytes (Dnumber 4, Mgr_ssn 9, Dname 10 bytes). Result records are 40 bytes.

- Q: `π_{Fname,Lname,Dname}(EMPLOYEE ⋈_{Dno=Dnumber} DEPARTMENT)`, 10,000 result rows (400,000 bytes).
- Q′: `π_{Fname,Lname,Dname}(DEPARTMENT ⋈_{Mgr_ssn=Ssn} EMPLOYEE)`, 100 result rows (4,000 bytes).

Result site 3 (holds neither relation):

| Strategy | Q bytes | Q′ bytes |
|---|---|---|
| 1. Ship both to site 3 | 1,003,500 | 1,003,500 |
| 2. Ship EMPLOYEE to site 2, result to site 3 | 1,400,000 | 1,004,000 |
| 3. Ship DEPARTMENT to site 1, result to site 3 | 403,500 | 7,500 |

Strategy 3 wins both, by an overwhelming margin for Q′ (p. 861).

Result site 2: shipping EMPLOYEE to site 2 costs 1,000,000 for both; shipping DEPARTMENT to site 1 and the result back costs 403,500 (Q) and 7,500 (Q′) (p. 862).

Semijoin strategy, result at site 2 (p. 862):

1. Ship `F = π_Dnumber(DEPARTMENT)` = 4 × 100 = 400 bytes (Q), or `F′ = π_Mgr_ssn(DEPARTMENT)` = 9 × 100 = 900 bytes (Q′) to site 1.
2. Join with EMPLOYEE at site 1 and ship back `π_{Dno,Fname,Lname}` = 34 × 10,000 = 340,000 bytes (Q), or `π_{Mgr_ssn,Fname,Lname}` = 39 × 100 = 3,900 bytes (Q′).
3. Join with DEPARTMENT at site 2.

Totals: 340,400 bytes for Q (little gain, since every employee joins) and 4,800 bytes for Q′ (only 100 of 10,000 employees needed).

### Distributed concurrency control (pp. 854–856)

| Method | Where locks live | Pros | Cons |
|---|---|---|---|
| Primary site | One site for all items | Simple extension of centralized locking; 2PL gives serializability | Bottleneck; failure paralyzes the system |
| Primary site + backup | Primary and backup both | Faster recovery from primary failure | Slower locking; overload remains |
| Primary copy | Distinguished copies spread over sites | Spreads load; failure affects only some transactions | Coordinator per item must be found and replaced on failure |
| Voting | Every copy; majority needed | Truly distributed | More messages; very complex with failures |

- Write_lock rule: the DDBMS updates all copies before releasing the lock (p. 855).
- Coordinator failure: abort and restart all transactions (no backup), promote the backup (with backup), or run an election (majority vote) (p. 856).

### Two-phase and three-phase commit (pp. 857–858)

The chapter defers full 2PC detail to Section 22.6; what it states here:

- 2PC: a coordinator (global recovery manager) keeps recovery information besides the local recovery managers.
  1. Vote phase: participants record local effects permanently in their local logs and vote.
  2. Commit phase: if all vote yes, the coordinator has them commit; otherwise the transaction aborts.
  - Blocking: if the coordinator fails, participants wait, possibly holding locks.
- 3PC:
  1. Vote phase, as in 2PC.
  2. Prepare-to-commit: if all voted yes, the coordinator tells participants to enter the prepare-to-commit state (precommit message). Receiving it tells a participant that all others voted yes.
  3. Commit: identical to the 2PC commit phase.
  - If the coordinator crashes, another participant can complete the transaction by asking whether a prepare-to-commit was received; if not, it aborts. Time-outs bound the wait so locks are released; no precommit means abort and release locks.

### Types of DDB systems and architectures (pp. 865–874)

- Homogeneous vs heterogeneous software; degree of local autonomy; Figure 23.6 points A (centralized), B (pure distributed), C (federated), D (multidatabase / peer-to-peer).
- Parallel (shared memory, shared disk, shared nothing) vs distributed: shared-nothing nodes are symmetric and homogeneous, DDB nodes often are not.
- Pure DDB schema architecture: external views → GCS → LCS → LIS per site.
- FDBS five levels: local → component (CDM) → export → federated → external.
- Three-tier client/server: presentation, application (business logic), database server.

### Catalog management (p. 875)

| Scheme | Reads | Updates | Autonomy |
|---|---|---|---|
| Centralized | Remote reads lock at central site | All via central site (bottleneck) | Poor |
| Fully replicated | Local, fast | Broadcast; centralized 2PC | Restricted |
| Partially replicated | Local for own data; cached remote entries may be stale | Propagated to the birth site | Better |

## Illustrations

Horizontal vs vertical fragmentation of EMPLOYEE (book examples, pp. 847–849):

```
EMPLOYEE (Ssn, Name, Bdate, Address, Sex, Salary, Super_ssn, Dno)

Horizontal: split by rows, sigma_C(EMPLOYEE)       rebuild with UNION
+-----------------------------------------------+
| rows with Dno = 5   -> fragment 1 (site 2)    |
|-----------------------------------------------|
| rows with Dno = 4   -> fragment 2 (site 3)    |
|-----------------------------------------------|
| rows with Dno = 1   -> fragment 3 (site 1)    |
+-----------------------------------------------+
complete: every row in some fragment; disjoint: no row in two

Vertical: split by columns, pi_L(EMPLOYEE)         rebuild with OUTER UNION / FULL OUTER JOIN
+------------------------------------+   +----------------------------------+
| L1: Ssn | Name | Bdate | Address | |   | L2: Ssn | Salary | Super_ssn |Dno|
|     Sex                            |   |                                  |
+------------------------------------+   +----------------------------------+
      L1 U L2 = ATTRS(EMPLOYEE),  L1 n L2 = {Ssn} = PK

Mixed: pi_L(sigma_C(EMPLOYEE)), e.g. EMPD_5 =
       pi_{Fname,Minit,Lname,Ssn,Salary,Super_ssn,Dno}(sigma_{Dno=5}(EMPLOYEE))
```

Two-phase commit message exchange (as summarized in the chapter; full protocol in Section 22.6), with the 3PC extra round:

```
 Coordinator                         Participants (sites 1..n)
     |                                       |
     |---- Phase 1: request vote ----------->|  each site writes local effects
     |                                       |  to its log on disk
     |<--- vote YES / NO --------------------|
     |                                       |
     |  all YES?  -> global COMMIT           |
     |  any NO    -> global ABORT            |
     |                                       |
     |---- Phase 2: COMMIT or ABORT -------->|  apply decision, release locks
     |<--- acknowledge ----------------------|
     |
  Blocking: if the coordinator fails after the vote, participants
  that voted YES must wait for it to recover (locks still held).

 3PC inserts a round between vote and commit:
     |---- prepare-to-commit (precommit) --->|  "everyone voted YES"
     |<--- ack ------------------------------|
     |---- COMMIT -------------------------->|
  No precommit before time-out -> participant aborts and releases locks.
```

## Common pitfalls

- Forgetting the primary key in every vertical fragment: the split {Name, Bdate, Address, Sex} / {Ssn, Salary, Super_ssn, Dno} cannot be rejoined (p. 848).
- Reconstructing vertical fragments with UNION; horizontal uses UNION, vertical uses OUTER UNION or FULL OUTER JOIN (pp. 848–849).
- Assuming full replication is always better: it speeds reads and availability but drastically slows updates and makes concurrency control and recovery costlier (p. 850).
- Treating the semijoin as always worthwhile or as commutative: for Q it saved little because all employees joined, and `R ⋉ S ≠ S ⋉ R` (pp. 862–863).
- Confusing reliability (up at a time point) with availability (continuously up over an interval) (p. 844).
- Calling shared-nothing parallel systems distributed databases: their nodes are symmetric and homogeneous, unlike typical DDB nodes (p. 869).

## Self-check

1. Name the three minimum conditions for a database to be distributed.
2. What two conditions must projection lists L1 … Ln satisfy for a complete vertical fragmentation?
3. Which operations reconstruct a relation from complete horizontal, vertical and mixed fragmentations?
4. In the primary site technique, what must happen before a Write_lock is released?
5. How does a site become the new coordinator through election?
6. Why is 2PC called blocking, and how does 3PC address this?
7. For Q′ with the result at site 2, how many bytes does the semijoin strategy transfer, and why so few?
8. What distinguishes a federated database system from a multidatabase system?

<details><summary>Answers</summary>

1. Nodes connected over a computer network; logical interrelation of the connected databases; possible absence of homogeneity among nodes (p. 842).
2. L1 ∪ L2 ∪ … ∪ Ln = ATTRS(R), and Li ∩ Lj = PK(R) for any i ≠ j (p. 848).
3. Horizontal: UNION. Vertical: OUTER UNION (or FULL OUTER JOIN). Mixed: UNION and OUTER UNION/OUTER JOIN in the appropriate order (pp. 848–849).
4. The DDBMS must update all copies of the data item (p. 855).
5. A site Y that repeatedly fails to reach the coordinator sends all running sites a proposal that Y become coordinator; with a majority of yes votes it declares itself the new coordinator (p. 856).
6. If the coordinator fails, all participants wait until it recovers, possibly holding locks. 3PC adds a prepare-to-commit phase so another participant can complete or safely abort, and time-outs ensure locks are released (p. 858).
7. 4,800 bytes: 900 bytes of Mgr_ssn values to site 1 and 3,900 bytes of matching (Mgr_ssn, Fname, Lname) back, because only 100 of 10,000 employees are managers (p. 862).
8. An FDBS has a global (federated) schema shared by applications; a multidatabase system has full local autonomy and no global schema, constructing one interactively as needed (p. 866).

</details>
