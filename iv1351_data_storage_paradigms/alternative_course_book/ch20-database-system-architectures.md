# Chapter 20 — Database-System Architectures

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Eight: Parallel and Distributed Databases · pp. 961–1001
> **IV1351 relevance:** **Outside / supporting.** Background on centralized, client-server, parallel and distributed architectures and cloud services; touches the course's discussion of scaling and NoSQL.
> **Main course book:** Elmasri & Navathe [Ch 2](../course_book/ch02-database-system-concepts-and-architecture.md) (client/server architectures) and [Ch 23](../course_book/ch23-distributed-databases.md) (distributed databases).

## At a glance

- A database system's architecture is shaped by the hardware it runs on (processors, memory, networking) and by the need for parallelism and distribution. The chapter gives a high-level view; storage and indexing (Ch 21), query processing (Ch 22) and transaction processing (Ch 23) in parallel and distributed settings come later (pp. 961–962).
- **Centralized systems** run on one computer, from embedded single-user databases to multi-core servers. A few cores sharing memory is **coarse-grained parallelism**; many processors working on one task is **fine-grained parallelism** (pp. 962–963).
- **Server architectures** split into **transaction (query) servers**, the dominant kind, and **data servers / data storage systems**. A transaction server is a set of processes (server, lock manager, database writer, log writer, checkpoint, process monitor) sharing a buffer pool, lock table, log buffer and query-plan cache in **shared memory**, guarded by semaphores or the atomic instructions **test-and-set** and **compare-and-swap** (pp. 963–968).
- Clients hide network latency with **prefetching, data caching, lock caching** (with server **call back**) and **adaptive lock granularity** / **lock de-escalation** (pp. 968–970).
- **Parallel systems** are measured by **speedup** TS/TL and **scaleup** TS/TL (on an N-times bigger task), each linear or sublinear. Sequential parts (**Amdahl's law**), start-up costs, interference and **skew** limit both (pp. 971–974).
- Interconnects: **bus, ring, mesh, hypercube, tree-like (fat-tree)**. Architectures: **shared memory, shared disk, shared nothing, hierarchical**. Hierarchical, with shared-memory nodes linked shared-nothing, is the most widely used today (pp. 975–986).
- **Distributed databases** live at geographically separated **sites**, distinguish **local** from **global transactions**, give **data sharing** and **autonomy**, and are **homogeneous** or **heterogeneous / federated**. WANs add latency and **network partitions** (pp. 986–989). Atomicity across nodes needs **two-phase commit (2PC)** (pp. 989–990).
- **Cloud services** come as **IaaS, PaaS (including DBaaS) and SaaS**, run on **VMs** or cheaper **containers**, and trade elasticity and low up-front cost against security and legal-jurisdiction risks (pp. 990–995).

## Section by section

### Chapter introduction

- The architecture of a database system is greatly influenced by the underlying computer system, in particular processor and memory architecture and networking, and by requirements of parallelism and distribution. The chapter focuses on how hardware and parallel/distributed processing influence the architecture (p. 961).

### 20.1 Overview

- The earliest databases ran on a single physical machine supporting multitasking. Such **centralized database systems** are still widely used. An enterprise-scale application on one today may have **tens to thousands of users** and databases from **megabytes to hundreds of gigabytes** (p. 961).
- **Parallel database systems** were developed from the **late 1980s** to run tasks in parallel on many machines, for high-end enterprise applications whose transaction throughput, decision-support query time and storage needs exceeded centralized systems. They were designed for **hundreds of machines**. Growth today is driven even more by **web-scale applications** with millions to hundreds of millions of users and many **petabytes** of data (p. 961).
- **Parallel data storage systems** store and retrieve data mainly **by key**. Unlike parallel databases they give very limited transaction support and no declarative querying, but they run on **thousands to tens of thousands of machines**, a scale most parallel databases cannot handle (p. 961).
- Data are often generated and stored on different database systems, and queries and updates must cross them. This led to **distributed database systems**. Fault-tolerance techniques from distributed databases now also underpin the high reliability and availability of massively parallel database and storage systems (pp. 961–962).
- Order of the chapter: centralized, then parallel and distributed architectures. Chapter 21 covers parallel/distributed storage and indexing, Chapter 22 query processing, Chapter 23 transaction processing (p. 962).

### 20.2 Centralized Database Systems

- **Centralized database systems** run on a single computer system, from single-user systems on mobile devices or PCs to high-performance servers with multiple CPU cores, disks and a large main memory accessible by any core. They are widely used for enterprise-scale applications (p. 962).
- Two ways of using computers (p. 962):
  - **single-user systems**: smartphones and PCs, one person, usually one processor (with multiple cores) and one or two disks. Footnote 1: "disk" means hard disks as well as SSDs;
  - **multiuser systems**: multiple disks, much memory, multiple processors, serving many remote users. These are **server systems**.
- Databases for single-user systems usually lack many multiuser facilities: they may use very simple concurrency control, basic crash recovery (e.g. copying data before updating it) or none, and may not support SQL, offering an API instead. These are **embedded databases**, linked to a single application program and accessible only from it (p. 962).
- **Multiuser database systems** support full transactional features and are usually designed as **servers** that service requests from application programs, as SQL queries or as API calls to retrieve, store or update data (p. 962).
- Most general-purpose computers today have **one to four** multicore processors with **4 to 8** cores each, and main memory shared across all processors. Parallelism with such a small number of cores and shared memory is **coarse-grained parallelism** (pp. 962–963).
- Single-processor operating systems already support **multitasking** (time-shared processes whose actions interleave), and databases for them were long designed to let multiple processes or threads access shared structures concurrently. So databases for time-shared single-processor machines adapted **relatively easily** to coarse-grained parallel machines (p. 963).
- Such databases traditionally did **not** partition a single query across processors. They ran each query on one processor and several queries concurrently, giving **higher throughput** (more transactions per second) but **no faster individual transactions**. With even phones having multiple cores, they are evolving towards parallel processing of single queries (p. 963).
- Machines with **fine-grained parallelism** have many processors, and databases on them try to parallelize **single tasks** such as queries (p. 963).
- Parallel database systems, once specialized systems on special hardware, are increasingly the norm (Section 20.4) (p. 963).

### 20.3 Server System Architectures

- Server systems are broadly **transaction servers** and **data servers** (pp. 963–964):
  - **Transaction-server systems**, also called **query-server systems**, give clients an interface to request an action. The server executes it and sends back results. Clients ship transactions to the server, and results go back to clients, which display them. Requests use SQL or a specialized API.
  - **Data-server systems** let clients read or update data in units such as files, pages or objects. A file server offers a file-system interface. Database data servers offer much more: units smaller than a file (pages, tuples, objects), indexing, and transaction facilities so data are never left inconsistent if a client machine or process fails.
- The transaction-server architecture is **by far the more widely used**, although parallel data servers handle much web-scale traffic (p. 964).

**20.3.1 Transaction-Server Architecture**

- A typical transaction server consists of multiple processes accessing data in shared memory (Figure 20.1). The processes are (pp. 964–965):
  - **Server processes** receive user queries (transactions), execute them and send back results. Queries come from a user interface, from a user process running embedded SQL, or via JDBC, ODBC or similar protocols. Some systems use a **process per user session**; a few use **one process with multiple threads** for all sessions. A **thread** is like a process, but threads run within one process in the same virtual-memory space and can execute concurrently. Many systems use a **hybrid**: several processes, each with several threads.
  - **Lock manager process**: lock grant, lock release and deadlock detection.
  - **Database writer process**: one or more processes that continuously output modified buffer blocks to disk.
  - **Log writer process**: outputs log records from the log record buffer to stable storage. Server processes only add records to the buffer in shared memory and, if a **log force** is needed, ask the log writer to output them.
  - **Checkpoint process**: performs periodic checkpoints.
  - **Process monitor process**: watches the other processes and, if one fails, takes recovery action, such as aborting any transaction it was running and restarting it.
- **Shared memory** holds all shared data: the **buffer pool**, the **lock table**, the **log buffer** (records waiting to go to stable storage), and **cached query plans** reusable if the same query arrives again (p. 965).
- Because several processes read and update shared structures, there must be **mutual exclusion**: at most one process modifies a structure at a time, and no process reads it while another writes it (p. 965).
- Mutual exclusion can use OS **semaphores**, or, with less overhead, hardware **atomic instructions** **test-and-set** or **compare-and-swap**. All multiprocessor systems today support one of them (pp. 965–967).

**Note 20.1 — Atomic instructions** (p. 966)

- **test-and-set(M)** atomically (i) reads memory location M and (ii) sets it to 1, returning the value read. With M = 0 meaning "lock free", a process that gets 0 back has the lock (M is now 1); it releases by setting M to 0. A process that gets 1 back knows someone else holds it and may retry periodically. If two processes run it concurrently, one sees 0 and the other 1, because the read and set are atomic, so only one acquires the lock.
- **compare-and-swap(M, Vo, Vn)** atomically compares M with the old value Vo and, if equal, sets M to the new value Vn and returns success; otherwise it leaves M alone and returns failure. To lock, a process runs compare-and-swap(M, 0, id), with id nonzero and typically the process identifier. Benefit over test-and-set: reading M shows **which process holds the lock**.
- Atomic instructions give mutual exclusion, equivalent to **exclusive locks**, but **not shared locks**, so they cannot directly implement general database locking. They implement short-duration locks called **latches** (p. 967).
- To avoid message-passing overhead, many systems let server processes **update the lock table in shared memory directly** instead of messaging the lock manager. Mutual exclusion on the lock table uses a **mutex (latch)** built from test-and-set or compare-and-swap (p. 967).
- **Acquiring a lock** directly (p. 967):
  1. Acquire a mutex (latch) on the lock table.
  2. Check whether the lock can be allocated (Section 18.1.4). If so, mark it allocated; otherwise record the request in the lock's queue.
  3. Release the mutex.
- If the lock is not granted immediately, the transaction may periodically re-read the lock table (p. 967).
- **Releasing a lock** (p. 967):
  1. Acquire a mutex on the lock table.
  2. Remove the entry for the lock being released.
  3. Mark as allocated any pending requests on the data item that can now be granted (rules from Section 18.1.4).
  4. Release the mutex.
- Repeated checking is **busy waiting**. Lock-request code can instead wait on an OS **semaphore**, and release code signals it to notify waiters of the grant (p. 968).
- Even when locks are handled through shared memory, the **lock manager process is still used for deadlock detection** (p. 968).

**20.3.2 Data Servers and Data Storage Systems**

- Data servers were first built for **object-oriented databases**, which let programmers create, retrieve and update persistent objects from a programming language (p. 968).
- Target applications such as **CAD** did heavy computation (e.g. simulating a chip or building model). Doing it all at the server would overload it, so data live on a data server, are fetched to clients, processed there, and stored back. Clients supply the processing power; the server only stores and fetches (p. 968).
- More recently, **parallel data storage systems** handle very high volumes of data and transactions. They need not support SQL and instead offer APIs to store, retrieve and update data items, which may be tuples, JSON or XML objects, files or documents (p. 968).
- The book uses **data item** for tuples, objects, files and documents, and uses **data server** and **data storage system** interchangeably (p. 968).
- Data servers ship whole data items, or for very large items only specified parts (e.g. blocks) (p. 968).
- Earlier systems used **page shipping**, with a database page (possibly holding many items) as the unit. It is **not used today**, because storage systems no longer expose the storage layout to clients (p. 968).

**20.3.3 Caching at Clients**

- Client–server communication costs **milliseconds**, versus **less than 100 nanoseconds** for a local memory reference. The **network round-trip time** (**network latency**) can be **nearly a millisecond** even with the server in the same location (pp. 968–969).
- The same optimizations also help parallel databases, where data for a query may live on another machine (p. 969):
  - **Prefetching**: when the unit is a single small item, message overhead dominates, and repeated requests suffer latency. Send items likely to be needed soon along with the requested one; fetching items before they are requested is prefetching.
  - **Data caching**: data shipped for a transaction can be cached for that transaction and even after it, for later transactions at the same client. **Cache coherency** is the issue: the data may since have been updated or deleted by another client, so a message must still go to the server to check validity and get a lock, unless the application accepts **stale data**. New tuples inserted after caching are not in the cache either, so the server may have to be contacted to find them.
  - **Lock caching**: if data use is mostly partitioned among clients, locks can be cached too. A client that finds both the item and the needed lock in its cache proceeds without contacting the server. The server must track cached locks and, when a client requests a lock, **call back** conflicting locks from other clients that cached them. Machine failures complicate this.
  - **Adaptive lock granularity**: if each lock needs a round trip, a transaction can spend much time just locking. **Multi-granularity locking** helps: one page lock (coarse) instead of many data-item locks (fine). This works with little contention but hurts concurrency when contention is high (pp. 969–970).
- **Lock de-escalation** adaptively reduces granularity under contention. The data server asks the client to de-escalate; the client acquires finer-granularity locks and then releases the coarser one. Cached items not currently locked by any client transaction can simply be **dropped from the cache** instead of being locked finely (p. 970).

### 20.4 Parallel Systems

- Parallel systems improve processing and I/O speed by using many computers in parallel. In **parallel processing** many operations run simultaneously; in **serial processing** steps run sequentially (p. 970).
- A **coarse-grain parallel machine** has a small number of powerful processors; a **massively parallel** or **fine-grain parallel machine** uses thousands of smaller processors. Virtually all high-end servers offer coarse-grain parallelism, with up to **two or four processors of 20 to 40 cores** each (p. 970).
- Sharing memory among very many processors is not practical, so massively parallel computers are built from many computers, each with its own memory and often its own disks. Each is a **node** (p. 970).
- Systems of hundreds to thousands of nodes or more are housed in a **data center**, a facility housing many servers with high-speed networking inside and to the outside. Modern data centers may have **several hundred thousand servers** (p. 970).

**20.4.1 Motivation for Parallel Databases**

- Transaction requirements have grown, and the web created sites with millions of viewers, producing extremely large databases (p. 970).
- The driving force is applications that query databases of the order of **petabytes (1000 terabytes, or 10^15 bytes)** or process **thousands of transactions per second**. Centralized and client–server systems cannot handle them (p. 971). (The extraction shows "1015"; it is 10 to the 15th.)
- Web-scale applications often need **hundreds to thousands of nodes**, sometimes **tens of thousands** (p. 971).
- **Decision-support queries** (on what people buy, which links they click, when they call) can need **terabytes** of data, beyond single-node systems at the required rates (p. 971).
- The **set-oriented nature** of queries lends itself to parallelization (p. 971).
- Parallel machines are now cheap and common, and individual computers are themselves multicore parallel machines, so parallel databases are affordable even for small organizations (p. 971).
- Commercial parallel databases supporting hundreds of nodes have existed for decades, with many more products since the **mid-2000s**. Open-source platforms such as **HDFS**, **HBase**, **Hadoop Map-Reduce** and **Hive** are widely adopted (p. 971).
- Applications are typically built to run in parallel on several **application servers** that talk over a network to a (possibly parallel) database server. The architectures in this section also apply to parallel application processing (p. 971).

**20.4.2 Measures of Performance for Parallel Systems**

- Two main measures (p. 971): **throughput**, the number of tasks completed in a given time interval, and **response time**, the time to complete a single task from submission. Many small transactions gain throughput from running in parallel; large transactions gain response time and throughput by running their **subtasks** in parallel.
- **Speedup**: running a given task in less time by increasing parallelism. **Scaleup**: handling larger tasks by increasing parallelism (p. 972).
- **Speedup** = TS / TL, where TS is the task's time on the smaller machine and TL on the larger one. **Linear speedup** if speedup is N when the larger system has N times the resources; **sublinear speedup** if less than N (Figure 20.2, p. 972).
- Footnote 2: **superlinear speedup** (more than N) can occur, for example when data that did not fit in the smaller system's memory (or cache) fit in the larger one's, avoiding disk I/O or memory accesses (p. 972).
- **Scaleup**: task Q, task QN that is N times bigger. TS is Q's time on machine MS; TL is QN's time on machine ML that is N times larger. Scaleup = TS / TL. **Linear scaleup** if TL = TS; **sublinear** if TL > TS (Figure 20.3, pp. 972–973).
- Two kinds of scaleup, by how task size is measured (p. 973):
  - **Batch scaleup**: the database grows, and tasks are large jobs whose runtime depends on database size, e.g. a scan of a relation proportional to the database. Also scientific work, e.g. a weather simulation at N-times finer resolution or for an N-times longer period. Footnote 3: going from 200-metre cubes to 100-metre cubes multiplies the number of cubes by **8**.
  - **Transaction scaleup**: the transaction submission rate grows and the database grows in proportion. Relevant for small updates such as deposits and withdrawals, whose rate grows as accounts are created. Well suited to parallelism because transactions run concurrently and independently on separate nodes and each takes roughly the same time as the database grows.
- **Scaleup is usually the more important metric**: the goal is acceptable performance as database size and transaction count grow. Growing parallelism is a smoother growth path than replacing a centralized machine with a faster one. But absolute numbers matter: a linearly scaling machine may be slower than a sublinear one that is much faster to start with (pp. 973–974).
- Factors that reduce speedup and scaleup (p. 974):
  - **Sequential computation**: see Amdahl's and Gustafson's laws in Highlights.
  - **Start-up costs**: starting each process costs time; with thousands of processes, start-up can overshadow processing time.
  - **Interference**: processes compete for shared resources (system bus, shared disks, even locks), each new process slowing the others. Affects both speedup and scaleup.
  - **Skew**: the slowest step determines the task's time, and dividing work exactly evenly is hard. A task of size **100** split into **10** parts with one part of size **20** gives a speedup of only **5**, not 10.

**20.4.3 Interconnection Networks**

- Parallel components (processors, memory, disks) communicate via an **interconnection network** (Figure 20.4, p. 975):
  - **Bus**: all components send and receive on one communication bus. No longer used between nodes, still used for a few CPUs and memory units inside a node. Does not scale, because the bus carries one component's communication at a time; ring or mesh is now used even within a node as CPU and memory counts grow (pp. 975–976).
  - **Ring**: nodes in a circle, each linked to its two neighbours. Links transmit concurrently, so it scales better than a bus, but reaching another node may take **up to n/2 hops** on an n-node ring (communicating in either direction), and delay grows with ring size (p. 976).
  - **Mesh**: nodes in a grid, each linked to its adjacent nodes: up to **four** in 2-D, up to **six** in 3-D. Messages route through intermediate nodes. The number of links grows with the number of components, so capacity scales better. Used to connect cores within a processor, or processors in a server, where each core has its own memory bank and remote banks are fetched transparently over the mesh. No longer used between nodes, because the worst-case hop count grows with the **square root of the number of nodes** (p. 976).
  - **Hypercube**: components numbered in binary, connected if their numbers differ in **exactly one bit**. Each of n components connects to **log(n)** others, and any component is reachable in **at most log(n)** links. In a mesh a component may be **2(√n − 1)** links away (or **√n** if the mesh wraps around at the edges), so hypercube delays are much lower. Once used for massively parallel computers, no longer common (pp. 976–977).
  - **Tree-like**: data-center servers sit in **racks of up to about 40 nodes**. A **top-of-rack switch** (commonly **48-port**) connects a rack, typically at **1 to 10 Gbps** per server (40 to 100 Gbps at higher cost). Top-of-rack (**edge**) switches connect to an **aggregation switch**; aggregation switches connect to a **core switch**, which also connects to outside networks: a three-tier **tree topology**. Its weakness is limited inter-rack bandwidth; aggregation links support **10 to 40 Gbps** (100 Gbps available), and even parallel links saturate if many servers in a rack talk to other racks at full speed. Data centers therefore connect each edge switch to **multiple** aggregation switches and each aggregation switch to multiple core switches: a **tree-like topology**, also called a **fat-tree** topology (originally a fat tree meant higher-bandwidth edges higher up). Messages can use any of several paths, raising inter-rack bandwidth and giving **fault tolerance** to failure of one or a few switches. Three tiers handle **tens of thousands** of machines. Applications still do best when they **reduce inter-rack traffic**. The complex network is a **data center fabric** (pp. 977–978).
- Link technologies (p. 978):
  - **Ethernet**: dominant; mostly **1-gigabit** and **10-gigabit**, with **40** and **100-gigabit** at higher cost. Copper for short distances, optical fibre for longer.
  - **Fiber Channel**: for storage-to-computer links, mainly **storage area networks**; **16 Gbps** as of 2011, **32 and 128 Gbps** from 2016.
  - **Infiniband**: for data-center interconnects in high-performance computing needing high bandwidth **and very low latency**; **8 Gbps** links by 2007, **24 Gbps** by 2014, aggregated to **120 to 290 Gbps**. Latencies as low as **0.7 to 0.5 microseconds**, versus up to **hundreds of microseconds** for unoptimized Ethernet LANs and **several microseconds** for latency-optimized Ethernet.
- Latency reduction: let applications talk to the network hardware **directly, bypassing the operating system**, since the normal stack goes application → OS → hardware → hardware → OS → application. Or use **remote direct memory access (RDMA)**, letting a process read or write another node's memory directly without explicit message passing, over Infiniband, Ethernet or other technologies (pp. 978–979).

**20.4.4 Parallel Database Architectures**

- The most prominent models (Figure 20.5; M = memory, P = processor, disks as cylinders) (pp. 979–980):
  - **Shared memory**: all processors share a common memory.
  - **Shared disk**: nodes share a common set of disks; each has its own processor and memory. Sometimes called **clusters**.
  - **Shared nothing**: nodes share neither memory nor disk.
  - **Hierarchical**: a hybrid of the three; **the most widely used model today**.
- The figure draws networks abstractly; they are not necessarily buses. Meshes are used within a processor and tree-like networks between nodes (p. 980).

**20.4.5 Shared Memory**

- Processors access a common memory, typically through an interconnection network, and also share disks. Benefit: **extremely efficient communication**: any process reads shared data without software moving it, and memory writes (usually **under a microsecond**) are much faster than sending messages (pp. 980).
- Multicore processors with **4 to 8 cores** are common even in phones. Intel Xeon has up to **28 cores per CPU** with up to **8 CPUs per board**; Xeon Phi has around **72 cores** (as of 2018). Core counts grow because feature sizes shrink; transistors per area double roughly every **1½ to 2 years** (p. 980).
- Footnote 4: **Moore's law** is an observation and prediction, not a law. Processor clock speeds stopped rising in the **mid-2000s** because frequencies beyond a few gigahertz caused unreasonable power and heat. It is sometimes wrongly read as predicting faster processors (p. 980).
- Since a core needs no more gates than before, several fit on a chip; an on-chip processor is a **core**, giving a **multicore processor** (p. 980). Cores on a processor share memory, and several processors can share memory too. Memory sizes have also grown and per-byte cost fallen, making shared-memory parallelism increasingly important (p. 981).

**20.4.5.1 Shared-Memory Architectures**

- Earlier, all cores and memory banks shared **one bus**, which became the bottleneck: past a point, processors spend most time waiting for the bus (p. 981).
- Modern designs attach memory **directly to each processor** (fast local access), while each processor can still reach others' memory over a fast interprocessor network. Because access speed depends on which memory is accessed, this is a **non-uniform memory architecture (NUMA)** (Figure 20.6, p. 981).
- Specialized interconnects limit shared-memory systems to **at most a few hundred cores** (p. 982).
- Cache access takes **a few nanoseconds**, versus **nearly a hundred nanoseconds** for main memory, so large caches matter, especially in shared memory, to reduce shared-memory accesses. Waiting for data not in cache is a **cache miss** (p. 982).
- **Hyper-threading** (**hardware threads**): one physical core appears as two or more logical cores. Only one runs at a time, but when one blocks on a cache miss the core switches to another instead of idling (p. 982).
- Caches have levels: **L1** fastest and smallest; **L2** and **L3** slower but larger. Lower levels are usually shared among cores; in Figure 20.7, L1 and L2 are per core and L3 is shared by all 4 cores. Data move in **cache lines**, typically **64 consecutive bytes** (p. 982).

**20.4.5.2 Cache Coherency**

- With per-core caches, an update on one core may not be seen by another core holding an old value. Cached copies elsewhere must be **invalidated** on update (p. 983).
- Invalidation is often **lazy**: there are delays before invalidation messages are sent and before they are applied, because immediate invalidation would cost too much. So a read on another processor may miss a recent write (p. 983).
- Processors provide **memory barrier** instructions to order loads and stores around them. On x86, **sfence** (store barrier) waits until invalidations for all prior updates are sent; **lfence** (load barrier) ensures all received invalidations are applied; **mfence** does both (p. 983).
- Example: P1 updates A then B; P2 reads B then A. With coherent caches, if P2 sees the new B it must see the new A. Without coherence, writes may propagate out of order and P2 sees new B with old A. **sfence after each write and lfence before each read** guarantees a coherent view (p. 983).
- Programs that **acquire locks before access and release after update** need no extra code: lock release executes an **sfence** before unlocking, and lock acquisition executes an **lfence** right after locking, before reading. Language synchronization primitives likewise include barriers (pp. 983–984).
- Many processors use hardware shared/exclusive locking on **cache lines**. The **MESI protocol** tracks each line as **Modified** (updated after exclusive locking), **Exclusive** (locked but not yet modified, or already written back), **Shared**, or **Invalid**. A read takes a shared lock on the line; a write takes an exclusive lock first. Unlike database locks, memory lock requests **do not wait**: they **revoke** conflicting locks immediately. An exclusive request invalidates all cached copies and revokes shared locks; a shared request revokes any exclusive lock and fetches the latest copy (p. 984).
- In principle such a protocol gives "strong" coherence and makes barriers redundant, but optimizations such as delayed invalidation delivery give up that guarantee, so barriers are needed on many architectures (p. 984).

**20.4.6 Shared Disk**

- Each node has its own processors and memory, and all nodes reach all disks over an interconnection network. Two advantages over shared memory: it **scales to more processors**, and it offers cheap **fault tolerance**: if a node fails, others take over, since the database is on disks all nodes can reach (p. 984).
- **RAID** (Chapter 12) makes the disk subsystem itself fault tolerant and gives some I/O parallelism (p. 984).
- A **storage-area network (SAN)** is a high-speed LAN connecting large banks of storage devices to the nodes using them (Figure 20.8). Storage arrays present **logical disks** that hide the physical disks; a logical disk may be larger than any physical one and grow by adding disks. Nodes access them as if local. SANs are built with **redundancy** (multiple paths) so a link failure does not stop them (p. 985).
- SANs suit shared-disk systems, which have found acceptance where **high availability** matters more than very high parallelism (p. 985).
- Compared with shared memory, communication between nodes is slower (**up to a few milliseconds** without special hardware). The network bandwidth to storage is usually less than local-storage bandwidth, so **storage access can become a bottleneck** (p. 985).

**20.4.7 Shared Nothing**

- Each node has a processor, memory and one or more disks, and nodes communicate over a high-speed network. A node is the **server for the data on its own disks**, so local I/O does not cross a single shared network (pp. 985–986).
- Shared-nothing networks such as the tree-like network are designed to **scale**: capacity grows as nodes are added. So shared nothing **easily supports very many nodes** (p. 986).
- Drawbacks: **communication and nonlocal disk access cost more** than in shared memory or shared disk, because sending data involves software at both ends (p. 986).
- Widely used for very large data volumes, scaling to **thousands**, in extreme cases **tens of thousands**, of nodes (p. 986).

**20.4.8 Hierarchical**

- Combines the three. The top level is **shared nothing**: nodes on a network sharing no disks or memory. Each node may be a **shared-memory** system with a few processors, or a **shared-disk** system whose members are shared-memory systems. So: shared memory at the base, possibly shared disk in the middle, shared nothing at the top. Figure 20.5d shows shared-memory nodes joined shared-nothing (p. 986).
- Parallel database systems today typically run hierarchically: **shared-memory parallelism within each node, shared nothing between nodes** (p. 986).

### 20.5 Distributed Systems

- In a **distributed database system** the database is stored on nodes at **geographically separated sites**, communicating over high-speed private networks or the internet. They share **no main memory or disks** (Figure 20.9, p. 986).
- Main differences from shared-nothing parallel databases (pp. 987–988):
  - **Geographic separation**: lower bandwidth, higher latency, more failures than within a data center. Systems must be aware of latency, failures and physical data location; it is often desirable to keep a copy of data **near the end user**.
  - **Whole-data-center failure**: earthquakes, fires and other disasters can take out an entire data center. Distributed databases must keep working, which needs **replication across geographically separated data centers**. Replication techniques are similar in parallel and distributed databases, with different implementation details.
  - **Separate administration**: sites may keep some **autonomy**, often because the system integrates existing databases. Systems built for geographic distribution (rather than integration) may be centrally administered.
  - **Heterogeneous nodes**: nodes vary more in size and function; parallel database nodes tend to be similar.
  - **Local vs global transactions**: a **local transaction** accesses data only at the node where it was initiated; a **global transaction** accesses data at a different node, or at several nodes.
- Web-scale applications combine **parallelism within a data center** (for load) with **distribution across data centers** (for availability under disasters). At the low end these are distributed data storage systems offering only key-based storage and retrieval, with no schemas, query languages or transactions (the application must handle those). At the high end are distributed databases with schemas, queries and transactions, which are **centrally administered** (p. 988).
- Distributed databases built by **integrating existing systems** differ (p. 988):
  - **Sharing data**: users at one site can access data at others. Example: a distributed university where each campus stores its own data; without this, transferring student records between campuses needs an external mechanism.
  - **Autonomy**: each site keeps a degree of control over local data. A **global database administrator** is responsible for the whole system and delegates part of the job to a **local database administrator** per site; the degree of **local autonomy** depends on the design.
- **Homogeneous distributed database**: a common **global schema** (some relations stored only at some nodes), the **same** distributed DBMS software everywhere, and nodes that actively cooperate on transactions and queries (p. 988).
- **Federated** or **heterogeneous distributed database systems** link existing databases, each with its own schema and possibly different DBMS software. Sites may not know of each other and may offer limited cooperation (p. 988).
- Nodes communicate over **wide-area networks (WAN)**. WAN bandwidth exceeds LAN bandwidth but is shared and expensive, so applications usually get less. Latency can reach **a few hundred milliseconds** across the world from speed-of-light and router queuing delays, and **cannot be reduced beyond a point**, so geographically distributed applications must be designed around it (p. 989).
- WANs also suffer **network-link failures**. Two live sites that cannot communicate form a **network partition**, which hurts **availability**. Availability-vs-consistency trade-offs under partition are in Section 23.4. Footnote 5: **network partitioning** is not **data partitioning** (dividing data items into partitions stored at different nodes) (p. 989).

### 20.6 Transaction Processing in Parallel and Distributed Systems

- **Atomicity** is a key issue: a transaction on two nodes might commit at one and abort at the other. **Transaction commit protocols** prevent this; **two-phase commit (2PC)** is the most widely used (pp. 989–990).
- Key ideas of 2PC (details in Section 23.2.1): each node executes the transaction until it is **partially committed**, then leaves the decision to a single **coordinator**; the transaction is then in the **ready state** at that node. The coordinator **commits only if the transaction reached ready at every node** where it ran, otherwise (e.g. it aborted anywhere) it aborts. Every node must follow the decision. A node that fails while ready must, on recovery, be able to commit or abort according to the coordinator (p. 990, continuing from p. 989).
- **Concurrency control**: transaction managers at several nodes may have to coordinate. Locking can be done locally where the data are, but **deadlocks can span nodes**, so **deadlock detection must work across nodes**. Failures are more common, since links can fail as well as computers. **Replication**, the key to surviving failures, complicates concurrency control further. Locking methods are in Section 23.3, timestamp methods in Section 23.3.4 (p. 990).
- Standard transaction models are often unsuitable across databases that **cannot or will not cooperate** in protocols like 2PC. **Persistent messaging** is used instead (Section 23.2.3) (p. 990).
- Complex tasks spanning several databases and/or human interactions are coordinated by **workflow management systems** (p. 990).

### 20.7 Cloud-Based Services

- Traditionally enterprises bought and ran their own servers. That is costly: server-room infrastructure, handling air-conditioning, power, CPU and disk failures. Sudden demand increases are hard to meet, and capacity sits idle when demand falls (p. 990).
- In **cloud computing**, an enterprise's applications run on infrastructure managed by another company, typically in a data center shared by many enterprises. The provider may supply hardware and also platforms such as databases, and application software (p. 990).
- Vendors include Amazon, Microsoft, IBM and Google plus smaller ones. **Amazon** built infrastructure for internal use and then offered it as a service; cloud services became popular within a few years (p. 990).

**20.7.1 Cloud Service Models**

- Three models (Figure 20.10, pp. 991–993):
  - **Infrastructure-as-a-service (IaaS)**: the enterprise rents computing facilities, e.g. physical machines with disk storage. More often the provider gives **virtual machines (VMs)**, software-simulated machines, several per real computer. **Containers** are a cheaper alternative; multiple VMs run on a server and multiple containers on a VM or server. Large providers get **economies of scale**. Renting more machines at peak and releasing them at light load is **elasticity**. Adoption is wide, especially by fast-growing companies, but security risks limit use in high-security settings such as **banking**. The client installs and maintains its own software, **including the database**, and handles backup and restore (pp. 991–992).
  - **Platform-as-a-service (PaaS)**: the provider also deploys and manages platforms (data storage, databases, application servers). The client installs and maintains application software such as **ERP** systems (p. 992).
    - **Cloud-based data storage platforms**: the provider provisions storage and compute for the load. They store either **files** (a few MB to thousands of MB each, millions of files) or **data items** (hundreds of bytes to a few MB, billions of items); see Sections 21.6 and 21.7. Applications using them may run on the same or another cloud. Attraction: pay a fee, no hardware to buy or manage, and scale by paying more. Fees are based on **data stored, data input and data output** (pp. 992–993).
    - **Database-as-a-service (DBaaS)**: a database that clients can access and query with **SQL or other query languages**, unlike storage services. Early offerings ran on a **single node** (possibly large); parallel databases are now offered as a service too (p. 993).
  - **Software-as-a-service (SaaS)**: the provider supplies the application. The client handles no installation or upgrades and uses web or mobile-app front ends, with the application as back end (p. 993).
- **Virtual machines** date from the **1960s**, to share an expensive mainframe among users running different operating systems. They still share power and maintenance cost among users, and a VM can be shut down on one physical server and restarted on another with little delay, which helps recovery from hardware failure or upgrades (p. 993).
- Each VM runs a whole operating system, so overhead is **high**; a VM per service is expensive. But running several applications on one machine or VM causes two problems: (1) **network port conflicts**, and (2) **conflicting shared-library versions** (p. 993).
- **Containers** solve both: each has its **own IP address and shared libraries**, and may hold several processes. They are much cheaper than VMs because **many containers share one OS kernel**. Each container seems to have its own file system, but files live in a common underlying file system. Processes in a container interact via the file system and IPC; with other containers **only via network connections** (pp. 993–994).
- Figure 20.11: (a) applications sharing libraries and kernel on one machine; (b) each application in its own VM, managed by a **hypervisor**; (c) each application in its own container with its own libraries, sharing the kernel. A machine supports more containers than VMs (p. 994).
- Containers give cheap **elasticity**: deploy more containers quickly on existing VMs instead of starting new VMs (p. 994).
- A **microservices architecture** builds an application from small services, each a separate process with a **network API**. Containers fit it well (p. 994).
- **Docker** is a widely used container platform. **Kubernetes** adds a microservices platform: applications declare their container needs and it deploys and links containers. It manages **pods** (containers sharing storage and IP address but keeping their own shared libraries), controls elasticity by deploying more containers, and **load-balances** API requests from a single IP address across containers running copies of the service (p. 995).

**20.7.2 Benefits and Limitations of Cloud Services**

- Benefits: no large system-support staff, no large **up-front capital investment** for new enterprises, and resources added as needs grow, since vendors have very large clusters (p. 995).
- Limitations: data are held by another organization, with **security and legal-liability** risks. A vendor breach can expose client data and bring legal challenges from the client's customers, yet the client has **no direct control** over vendor security. Storing data or replicas abroad brings other **jurisdictions' privacy laws**: a **German company's data replicated on a server in New York** may fall under U.S. law instead of or as well as German or EU law, and the vendor might have to release data to the U.S. government without the client knowing where its data were. Vendors give varying control over geographic placement and replication (p. 995).
- Despite this, the market for cloud services is growing rapidly (p. 995).

### 20.8 Summary

The chapter's own recap (pp. 995–997):

- Centralized systems run on one computer; multiuser ones need full transaction support and act as servers accepting SQL or API requests.
- Coarse-grained parallelism: few cores. Fine-grained: many processors.
- Transaction servers have multiple processes sharing data such as the buffer in shared memory, plus system processes for lock and log management and checkpointing.
- Shared-memory access is controlled by mutual exclusion based on test-and-set or compare-and-swap.
- Data servers supply raw data to clients and cache data and locks at clients to reduce communication; parallel databases use similar optimizations.
- Parallel systems: multiple processors and disks on a fast network. Speedup and scaleup measure gains; interference, skew and start-up costs limit them.
- Interconnects: bus, ring, mesh, hypercube, tree-like.
- Architectures: shared memory, shared disk, shared nothing, hierarchical, trading scalability against communication speed.
- Modern shared memory is NUMA, and per-processor caches raise cache coherency.
- SANs connect large storage banks to multiple computers.
- A distributed database is a collection of partially independent database systems that (ideally) share a common schema and coordinate transactions that access nonlocal data.
- Cloud: IaaS gives a VM; PaaS adds data storage, database and application servers; SaaS adds the application.
- Cloud users must weigh technical, economic and legal issues around privacy, security and performance of remotely stored data.

## Key terms

| Term | Meaning |
|---|---|
| Centralized database system | Runs on a single computer system (p. 962) |
| Server system | Multiuser system with multiple disks, much memory and processors, serving remote users (p. 962) |
| Embedded database | Single-user database linked to one application and accessible only from it; may lack SQL (p. 962) |
| Coarse-grained parallelism | Parallelism with a small number of cores sharing memory (p. 963) |
| Fine-grained parallelism | Many processors; the database parallelizes single tasks (p. 963) |
| Throughput | Number of tasks completed in a given time interval (p. 971) |
| Response time | Time to complete a single task from submission (p. 971) |
| Transaction (query) server | Executes client-requested actions (SQL or API) and returns results (p. 963) |
| Data server / data storage system | Serves reads and updates of data items (files, pages, tuples, objects, documents) to clients (pp. 963–964, 968) |
| Server process | Receives, executes and answers user queries; per session, multithreaded, or hybrid (p. 965) |
| Thread | Like a process, but threads share one process's virtual-memory space (p. 965) |
| Lock manager / database writer / log writer / checkpoint / process monitor process | Background processes of a transaction server (p. 965) |
| Log force | Forces in-memory log contents to stable storage (p. 965) |
| Mutual exclusion | At most one process modifies a structure, and none reads while it is written (p. 965) |
| Semaphore | OS mechanism for mutual exclusion and waiting (pp. 965, 968) |
| Test-and-set | Atomically reads M and sets it to 1, returning the old value (p. 966) |
| Compare-and-swap | Atomically sets M to Vn if M = Vo; returns success or failure (p. 966) |
| Latch (mutex) | Short-duration lock built from atomic instructions (p. 967) |
| Busy waiting | Repeatedly checking the lock table for a grant (p. 968) |
| Page shipping | Older data-server scheme with a page as the unit of transfer; not used today (p. 968) |
| Network round-trip time / latency | Time to send a message and get a response; nearly 1 ms even locally (p. 969) |
| Prefetching | Fetching items before they are requested (p. 969) |
| Cache coherency | Ensuring cached copies are up to date (pp. 969, 983) |
| Lock caching / call back | Client keeps locks; server recalls conflicting cached locks (p. 969) |
| Lock de-escalation | Server asks client to replace a coarse lock with finer ones (p. 970) |
| Node | One computer, with its own memory and often disks, in a parallel system (p. 970) |
| Data center | Facility housing many servers with high-speed networking (p. 970) |
| Decision-support queries | Queries over large data volumes used to plan activities and pricing (p. 971) |
| Speedup | TS/TL for the same task on a smaller vs N-times larger system (p. 972) |
| Linear / sublinear / superlinear speedup | Speedup = N / < N / > N (p. 972) |
| Scaleup | TS/TL where TL is for an N-times bigger task on an N-times larger machine (p. 972) |
| Batch scaleup | Database size grows; large jobs depend on it (p. 973) |
| Transaction scaleup | Transaction rate and database size grow together (p. 973) |
| Amdahl's law | Speedup limit from the sequential fraction (p. 974) |
| Gustafson's law | The book's scaleup formula with a sequential fraction (p. 974) |
| Skew | Uneven division of work; the slowest part sets the time (p. 974) |
| Interconnection network | Network linking processors, memory and disks (p. 975) |
| Hypercube | Nodes numbered in binary, linked when numbers differ in one bit (p. 976) |
| Top-of-rack (edge) / aggregation / core switch | The three tiers of a data-center tree (p. 977) |
| Tree-like (fat-tree) topology | Edge switches linked to multiple aggregation switches, those to multiple core switches (p. 977) |
| Data center fabric | The complex interconnection network of a data center (p. 978) |
| RDMA | Remote direct memory access: read/write another node's memory without explicit messages (p. 979) |
| Shared memory / shared disk / shared nothing / hierarchical | The four parallel database architectures (pp. 979–980) |
| Cluster | Another name for a shared-disk system (p. 980) |
| Core / multicore processor | On-chip processor / chip with several (p. 980) |
| NUMA | Non-uniform memory architecture: memory local to each processor, remote access slower (p. 981) |
| Cache miss | Waiting for data not in cache (p. 982) |
| Hyper-threading (hardware threads) | One physical core appearing as several logical cores (p. 982) |
| Cache line | Unit of cache transfer, typically 64 bytes (p. 982) |
| Memory barrier (sfence, lfence, mfence) | Instructions ordering loads/stores around them (p. 983) |
| MESI protocol | Hardware cache-line states Modified, Exclusive, Shared, Invalid (p. 984) |
| Storage-area network (SAN) | High-speed LAN linking storage banks to nodes (p. 985) |
| Distributed database system | Database stored on nodes at geographically separated sites, sharing no memory or disks (p. 986) |
| Local / global transaction | Accesses only the initiating node / another node or several nodes (p. 988) |
| Global / local database administrator | Responsible for the whole system / delegated per-site responsibility (p. 988) |
| Homogeneous distributed database | Common global schema, same software, active cooperation (p. 988) |
| Federated / heterogeneous distributed database | Linked existing databases with own schemas and possibly different software (p. 988) |
| Network partition | Live sites that cannot communicate due to link failure (p. 989) |
| Two-phase commit (2PC) | Coordinator commits only if every node reached the ready state (pp. 989–990) |
| Ready state | Transaction partially committed at a node, awaiting the coordinator (p. 990) |
| Persistent messaging | Alternative to 2PC across non-cooperating databases (p. 990) |
| Workflow management system | Coordinates complex multi-database / human tasks (p. 990) |
| Cloud computing | Applications run on infrastructure managed by another company (p. 990) |
| IaaS / PaaS / SaaS | Rent infrastructure / also platforms / also the application (pp. 991–993) |
| Virtual machine (VM) | Software-simulated machine; several per real computer (p. 991) |
| Elasticity | Expanding or contracting capacity at short notice (p. 992) |
| Database-as-a-service | Queryable (e.g. SQL) database offered as a cloud platform (p. 993) |
| Container | Isolated application environment with own IP and libraries, sharing the OS kernel (pp. 993–994) |
| Hypervisor | Software layer managing VMs on a real machine (p. 994) |
| Microservices architecture | Application built as small services with network APIs (p. 994) |
| Pod | Kubernetes unit of containers sharing storage and IP address (p. 995) |

## Highlights — must know

### Speedup and scaleup (pp. 972–973)

| Measure | Setup | Formula | Linear | Sublinear |
|---|---|---|---|---|
| Speedup | Same task; TS on small machine, TL on machine with N times the resources | TS / TL | = N | < N |
| Scaleup | Task Q takes TS on MS; task QN (N times bigger) takes TL on ML (N times larger) | TS / TL | TL = TS (scaleup 1) | TL > TS |

- Speedup is about **response time for a fixed task**; scaleup is about **keeping time constant as the task grows**.
- **Batch scaleup**: database grows; large jobs (scans, simulations). **Transaction scaleup**: transaction rate and database grow together; small independent transactions.
- Scaleup is usually the more important metric for parallel databases (p. 973). Still compare absolute numbers (p. 974).
- Superlinear speedup is possible when data start fitting in memory or cache (p. 972, footnote 2).

### Amdahl's law and Gustafson's law (p. 974)

The extraction lost the fraction bars; the formulas below are reconstructed from the surrounding text.

Task takes time T sequentially; fraction p benefits from parallelism and runs on n nodes:

```text
total time = (1 − p)·T + (p / n)·T

                        1
speedup  =  ---------------------      (Amdahl's law)
              (1 − p) + (p / n)
```

- Example: with **p = 9/10**, the maximum speedup, even for very large n, is **10** (the extraction shows only "10"; 9/10 is the value that gives a limit of 1/(1 − p) = 10).

Scaleup with n times more resources on a problem n times larger, where fraction (1 − p) is sequential and grows with the problem:

```text
                        1
scaleup  =  ---------------------      (called Gustafson's law in the book)
              n(1 − p) + p
```

- Derivation from the definition: TS = T. On the n-times problem the sequential part takes n(1 − p)T, and the parallel part n·pT on n nodes takes pT, so TL = (n(1 − p) + p)T and TS/TL is the expression above.
- If the sequential part does **not** grow with problem size, its effect on scaleup shrinks as problems grow.

### Barriers to parallel efficiency (p. 974)

| Factor | What happens | Book example |
|---|---|---|
| Sequential computation | Non-parallel part caps speedup | p = 9/10 → max speedup 10 |
| Start-up costs | Process start-up overshadows work with thousands of processes | — |
| Interference | Competition for bus, shared disks, locks | — |
| Skew | Slowest part sets the time | Size 100 in 10 parts, one part 20 → speedup 5, not 10 |

### Transaction-server processes and shared memory (pp. 964–965)

| Process | Job |
|---|---|
| Server processes | Execute queries/transactions from UI, embedded SQL, JDBC, ODBC |
| Lock manager | Grant, release, deadlock detection |
| Database writer | Continuously write modified buffer blocks to disk |
| Log writer | Write log buffer to stable storage, on request for log force |
| Checkpoint | Periodic checkpoints |
| Process monitor | Detect failed processes, abort their transactions, restart them |

Shared memory holds: buffer pool, lock table, log buffer, cached query plans.

### Test-and-set vs compare-and-swap (Note 20.1, p. 966)

| | test-and-set(M) | compare-and-swap(M, Vo, Vn) |
|---|---|---|
| Atomic action | Read M, set M := 1, return old value | If M = Vo then M := Vn, return success; else return failure |
| Acquire lock (M = 0 free) | Got the lock if it returns 0 | compare-and-swap(M, 0, id) succeeds |
| Release | M := 0 | M := 0 |
| Extra | — | M shows which process holds the lock |

Both give exclusive locks (latches) only, not shared locks (p. 967).

### Locking via the shared lock table (p. 967)

- Acquire: latch the lock table → grant or enqueue (Section 18.1.4 rules) → unlatch.
- Release: latch → remove entry → grant pending compatible requests → unlatch.
- Avoid busy waiting with semaphores; deadlock detection stays with the lock manager process (p. 968).

### Client-side optimizations (pp. 969–970)

| Technique | Idea | Catch |
|---|---|---|
| Prefetching | Send likely-needed items with the requested one | — |
| Data caching | Keep shipped data across transactions | Must still validate with server and lock, unless stale data is acceptable; new tuples missing |
| Lock caching | Keep locks at the client | Server must call back conflicting cached locks; failures complicate it |
| Adaptive lock granularity | Coarse (page) lock instead of many item locks | Hurts concurrency under contention |
| Lock de-escalation | Server asks client to switch to finer locks | Unlocked cached items can just be evicted |

### Interconnection networks (pp. 975–978)

| Network | Links per node | Worst-case distance | Use today |
|---|---|---|---|
| Bus | One shared bus | — (one sender at a time) | Few CPUs/memory in a node |
| Ring | 2 | up to n/2 hops | Within nodes |
| Mesh (2-D / 3-D) | up to 4 / up to 6 | ∝ √n; 2(√n − 1), or √n with wraparound | Cores and processors in a server |
| Hypercube | log(n) | log(n) | No longer common |
| Tree-like (fat-tree) | Edge switch to multiple aggregation switches | Few switch hops | Data centers, tens of thousands of machines |

### Parallel architectures compared (pp. 979–986)

| Architecture | Shares | Strength | Weakness | Scale |
|---|---|---|---|---|
| Shared memory | Memory and disks | Extremely fast communication (memory writes < 1 µs) | Interconnect limits; cache coherency | At most a few hundred cores |
| Shared disk (cluster) | Disks (e.g. via SAN) | More processors than shared memory; cheap fault tolerance | Node communication up to a few ms; storage bandwidth bottleneck | Moderate; for high availability |
| Shared nothing | Nothing | Local I/O; scalable network | Costly communication and nonlocal disk access | Thousands, even tens of thousands of nodes |
| Hierarchical | Shared memory in nodes, shared nothing between | Combines the above | — | Most widely used today |

### Distributed vs shared-nothing parallel (pp. 987–988)

| Aspect | Distributed database | Shared-nothing parallel |
|---|---|---|
| Location | Geographically separated sites | One data center |
| Network | Lower bandwidth, higher latency, more failures | Fast, reliable |
| Failures handled | Whole data center (replicate across centers) | Nodes |
| Administration | May be separate, with site autonomy | Central |
| Nodes | Vary in size and function | Similar capacity |
| Transactions | Local vs global distinguished | — |

### 2PC in brief (p. 990)

1. Each node runs the transaction to **partially committed** → **ready state**.
2. Coordinator decides **commit** only if **all** nodes are ready; otherwise **abort**.
3. All nodes obey; a node that fails while ready must be able to finish either way after recovery.

### Cloud service models (pp. 991–993)

| Model | Provider supplies | Client manages |
|---|---|---|
| IaaS | Machines or VMs, storage (and containers) | OS-level software, including the database, backup and restore |
| PaaS | Also data storage, databases (DBaaS), application servers | Application software (e.g. ERP) |
| SaaS | Also the application | Just uses web/mobile interfaces |

VMs vs containers: a VM runs a whole OS (high overhead); containers share one kernel, each with own IP address and libraries, and start quickly (pp. 993–994).

### Numbers worth remembering

| Quantity | Value | Page |
|---|---|---|
| Local memory reference | < 100 ns | 969 |
| Network round trip, same location | nearly 1 ms | 969 |
| Cache vs main memory | few ns vs nearly 100 ns | 982 |
| Cache line | 64 bytes | 982 |
| WAN latency across the world | up to a few hundred ms | 989 |
| Infiniband latency | 0.7 to 0.5 µs | 978 |
| Rack | up to about 40 nodes, 48-port switch | 977 |
| Petabyte | 1000 TB = 10^15 bytes | 971 |

## Illustrations

Figure 20.1 — shared memory and process structure of a transaction server (p. 964):

```text
   user process      user process      user process
        | ODBC            | JDBC            |
   server process    server process    server process
        \                 |                 /
   +---------------- shared memory ----------------+     process monitor
   |  buffer pool                                  |     process
   |  query plan cache                             |
   |  log buffer              lock table           |     lock manager
   +-----------------------------------------------+     process
        |                     |                 |
   log writer            checkpoint        database writer
   process               process           process
        |                                       |
   log disks                                data disks
```

Figures 20.2 and 20.3 — speedup and scaleup (pp. 972–973):

```text
 speed                 linear            TS/TL
   |                 /                     |
   |               /    sublinear          |----------------- linear (TS/TL = 1)
   |             /   ___----               |   ----___
   |           / _--                       |          ---___  sublinear
   |         /-                            |                ---
   +-------------------- resources         +-------------------- problem size
                                                 (resources grow with it)
```

Figure 20.4 — interconnection networks (pp. 975–977). Hypercube labels are added here to show the one-bit rule:

```text
 (a) bus                       (b) ring
 ==+====+====+====+==            o --- o
   o    o    o    o            /         \
                              o           o
                               \         /
                                 o --- o

 (c) 2-D mesh                  (d) hypercube, 8 nodes
  o---o---o---o                     110 -------- 111
  |   |   |   |                     /|           /|
  o---o---o---o                  010 -------- 011 |
  |   |   |   |                   |  |         |  |
  o---o---o---o                   | 100 -------|-101
                                  | /          | /
                                 000 -------- 001

 (e) tree-like (three tiers)
        [core]        [core]            core switches
         |   \        /   |
         |    \      /    |
       [agg]   [agg]   [agg]   [agg]    aggregation switches
         | \  /  |       | \  /  |
         |  \/   |       |  \/   |
         |  /\   |       |  /\   |
       [ToR]  [ToR]    [ToR]  [ToR]     top-of-rack (edge) switches
        |||    |||      |||    |||
       rack   rack     rack   rack      (up to ~40 servers each)
```

Figure 20.5 — parallel database architectures (p. 979):

```text
 (a) shared memory              (b) shared disk
   P  P  P  P  P                  P+M  P+M  P+M  P+M  P+M
    \  \ | /  /                     \    \   |   /    /
     [ network ]                     [   network    ]
         |                             /    |    \
         M        disks              disk  disk  disk

 (c) shared nothing             (d) hierarchical
   [P M disk]   [P M disk]        [P P P P / M / disks]   [P P P P / M / disks]
        \          /                       \                 /
        [ network ]                         [   network     ]
        /          \                       /                 \
   [P M disk]   [P M disk]        [P P P P / M / disks]   [P P P P / M / disks]
                                  each node shared memory; nodes shared nothing
```

Figure 20.6 — modern shared-memory (NUMA) system (p. 981):

```text
  Memory --Ctrl-- CPU ========== CPU --Ctrl-- Memory
  Memory --Ctrl--  ||  \      /  ||  --Ctrl-- Memory
                   ||   I/O Ctrl ||
  Memory --Ctrl-- CPU ========== CPU --Ctrl-- Memory
                        I/O Ctrl
  each CPU has local memory banks; '=' is the fast interprocessor interconnect
```

Figure 20.7 — multilevel cache (p. 982):

```text
   Core 0     Core 1     Core 2     Core 3
  L1 cache   L1 cache   L1 cache   L1 cache
  L2 cache   L2 cache   L2 cache   L2 cache
  ---------------- shared L3 cache ---------------
```

Cache coherency without barriers (p. 983):

```text
 P1 (core 1)            P2 (core 2)
 write A := new
 write B := new
                        read B  -> new
                        read A  -> old   (possible if invalidations arrive out of order)

 fix: sfence after each write in P1, lfence before each read in P2
      (lock release does sfence; lock acquire does lfence)
```

Figure 20.8 — storage-area network (p. 985):

```text
  node --\
  node ---\                      /--- storage array
  node ----+== storage area ====+
  node ---/     network          \--- storage array
  node --/
```

Figure 20.9 — a distributed system (p. 987):

```text
     site A  ----------- network ----------- site C
                            |
                          site B
     (communication via network; no shared memory or disks)
```

2PC decision flow (p. 990):

```text
 node 1: run T -> partially committed -> READY --\
 node 2: run T -> partially committed -> READY ---+--> coordinator
 node 3: run T -> abort ------------------------ /        |
                                       all READY? ---- no --> ABORT everywhere
                                             |
                                            yes --> COMMIT everywhere
```

Figure 20.10 — cloud service models (p. 991):

```text
  Cloud clients: web browsers, mobile apps, ...
                 |  internet
  +------------------------------------------------+
  | Software-as-a-Service: enterprise apps, email,  |
  |   shared documents, ...                        |
  +------------------------------------------------+
  | Platform-as-a-Service: data storage, database,  |
  |   application server, ...                      |
  +------------------------------------------------+
  | Infrastructure-as-a-Service: containers,        |
  |   virtual machines, servers, storage           |
  +------------------------------------------------+
```

Figure 20.11 — application deployment alternatives (p. 994):

```text
 a) one machine            b) VMs                       c) containers
  App App App App         App  App     App  App        App+Libs  App+Libs
  [  Libraries   ]        Libraries   Libraries        App+Libs  App+Libs
  [  OS Kernel   ]        OS Kernel   OS Kernel        [   OS Kernel     ]
                          [     Hypervisor     ]
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 20 | Elmasri & Navathe |
|---|---|---|
| Centralized systems | §20.2: single-user vs multiuser, embedded databases, coarse- vs fine-grained parallelism | [Ch 2](../course_book/ch02-database-system-concepts-and-architecture.md) §2.5.1: mainframe does all processing, terminals only display |
| Client/server | §20.3: transaction (query) servers vs data servers, internal process structure, client caching | Ch 2 §2.5.2–2.5.4: two-tier (query/transaction/SQL server, ODBC/JDBC) and three-/n-tier with application servers; no internal process structure |
| Tiers | Mentions application servers talking to a database server (p. 971) | Three-tier presentation / business logic / database layers are central (Ch 2 §2.5.4, [Ch 23](../course_book/ch23-distributed-databases.md) §23.7.4) |
| Parallel architectures | §20.4.4–20.4.8: shared memory, shared disk (clusters), shared nothing, hierarchical; NUMA, caches, MESI | Ch 23 §23.7.1: shared memory (**tightly coupled**), shared disk (**loosely coupled**), shared-nothing; "shared-everything" footnote; no hierarchical model |
| Speedup, scaleup, Amdahl | §20.4.2 with formulas and the skew example | Not in the Ch 2 or Ch 23 summaries |
| Interconnects, data-center networks | §20.4.3: bus, ring, mesh, hypercube, fat-tree, Ethernet/Infiniband/RDMA | Not covered in Ch 2 or Ch 23 |
| Distributed DB definition | Nodes at geographically separated sites sharing no memory or disks (p. 986); summary: partially independent systems ideally sharing a schema (p. 996) | Collection of logically interrelated databases over a network, with transparency (Ch 23, p. 842) |
| Parallel vs distributed | Distributed: geographic separation, whole-data-center failures, autonomy, heterogeneous nodes, local vs global transactions | Shared-nothing nodes are symmetric and homogeneous; DDB nodes often heterogeneous (Ch 23 §23.7.1) |
| Homogeneous / federated | §20.5, brief | Ch 23 §23.6: homogeneous vs heterogeneous, autonomy spectrum, federated five-level schema (§23.7.3); Ch 2 §2.6 defines federated DBMS |
| Fragmentation, replication, allocation | Deferred to Ch 21 | Ch 23 §23.2 in depth |
| 2PC and distributed concurrency | §20.6 overview; detail in Ch 23 of this book | Ch 23 §23.3–23.4: 2PC, 3PC, distributed locking variants, coordinator failure |
| Cloud | §20.7: IaaS/PaaS/SaaS, DBaaS, VMs vs containers, Docker, Kubernetes, legal risks | Cloud and map-reduce in E&N Ch 25 (referenced from Ch 23); not in Ch 2 or Ch 23 |

Silberschatz is the better reference for **performance measures** (speedup, scaleup, Amdahl), **hardware** (NUMA, cache coherency, interconnects) and **cloud deployment** (containers, microservices). Elmasri goes further on **multi-tier client/server application design**, **distribution transparency**, **fragmentation** and the **federated schema architecture**. Note the terminology clash: E&N calls shared disk "loosely coupled", while Silberschatz calls shared-disk systems "clusters".

## Common pitfalls

- **Coarse-grained parallelism does not speed up single queries.** Traditional systems on multicore machines ran one query per processor, raising throughput only (p. 963).
- **Speedup and scaleup have the same formula, TS/TL, but different setups.** Speedup keeps the task fixed; scaleup grows task and machine together. Linear speedup means N; linear scaleup means TL = TS, i.e. a value of 1 (p. 972).
- **Linear scaleup is not automatically better.** A faster machine with sublinear scaleup may still win in absolute terms (p. 974).
- **Amdahl's limit is 1/(1 − p), regardless of n.** With p = 9/10 no number of nodes gets past 10 (p. 974).
- **Skew is about the slowest part, not the average.** One part of size 20 out of 100 halves the ideal speedup (p. 974).
- **Atomic instructions give only exclusive locks.** They implement latches, not general shared/exclusive database locks (p. 967).
- **Latches are not database locks.** A latch guards the lock table itself for a moment; database locks are held per transaction (p. 967).
- **Cached data must still be validated** with the server, unless stale data are acceptable, and newly inserted tuples are not in the cache (p. 969).
- **The interconnect in Figure 20.5 is not a bus.** It is drawn abstractly; meshes are used inside processors and tree-like networks between nodes (p. 980).
- **NUMA is still shared memory.** Every processor can reach all memory; only the speed differs (p. 981).
- **Lock-based code does not need explicit barriers.** Lock acquire and release already include lfence and sfence (pp. 983–984).
- **Shared nothing is not the same as distributed.** Distributed databases add geographic separation, data-center-level failures, autonomy and heterogeneous nodes (pp. 987–988).
- **Network partitioning is not data partitioning.** One is a communication failure, the other dividing data among nodes (p. 989, footnote 5).
- **In IaaS the client still runs the database**, including backup and restore. DBaaS is a PaaS offering (pp. 992–993).
- **Containers are not lightweight VMs with their own kernel.** They share the host OS kernel; that is why they are cheap (p. 994).

## Self-check

1. Name the six kinds of process in a transaction server and the four things kept in shared memory.
2. How does a process acquire a lock with test-and-set, and what advantage does compare-and-swap add?
3. Why can't atomic instructions directly implement database locking, and what are they used for instead?
4. Define speedup and scaleup, and say when each is linear.
5. A task has 90% parallelizable time. What is the maximum speedup by Amdahl's law?
6. A task of size 100 is split into 10 parts, but one part has size 20. What speedup is obtained?
7. In a hypercube with n nodes, how many links does each node have and what is the maximum distance? Compare with a mesh.
8. Give one advantage and one limitation of shared disk compared with shared memory, and say why shared nothing scales further.
9. List four differences between a distributed database and a shared-nothing parallel database.
10. In 2PC, when does the coordinator commit, and what must a node that crashed in the ready state be able to do?
11. What two problems do containers solve compared with running several applications on one machine, and why are they cheaper than VMs?

<details><summary>Answers</summary>

1. Server processes, lock manager process, database writer process, log writer process, checkpoint process and process monitor process. Shared memory holds the buffer pool, the lock table, the log buffer and cached query plans (pp. 964–965).
2. With M = 0 meaning free, the process runs test-and-set(M); if it returns 0 the process holds the lock and M is now 1. It releases by setting M to 0. compare-and-swap(M, 0, id) stores the process identifier on success, so reading M shows which process holds the lock (p. 966).
3. They support only mutual exclusion, equivalent to exclusive locks, not shared locks. They are used for short-duration locks called latches, for example a mutex on the shared lock table (p. 967).
4. Speedup = TS/TL for the same task on a smaller system and on one with N times the resources; linear if it equals N. Scaleup = TS/TL where TS is task Q on MS and TL is the N-times-bigger task QN on the N-times-larger ML; linear if TL = TS (p. 972).
5. Speedup = 1/((1 − p) + p/n). With p = 9/10, as n grows the limit is 1/(1/10) = 10 (p. 974).
6. Only 5 instead of 10, because the slowest part (size 20) sets the time for the whole task (p. 974).
7. Each node has log(n) links and any node is reached in at most log(n) links. In a mesh a node may be 2(√n − 1) links away, or √n with wraparound, so hypercube delays are much lower (p. 976).
8. Shared disk scales to more processors and gives cheap fault tolerance, since other nodes can take over a failed node's work. But node communication is slower (up to a few milliseconds), and the network bandwidth to storage can become a bottleneck. Shared nothing serves I/O from local disks and uses networks whose capacity grows with the number of nodes (pp. 984–986).
9. Sites are geographically separated (lower bandwidth, higher latency, more failures); the system must survive failure of a whole data center through cross-site replication; sites may be separately administered with autonomy; nodes vary more in size and function; and local and global transactions are distinguished (pp. 987–988).
10. Only if the transaction reached the ready state at every node where it executed; otherwise it aborts. A node that fails while ready must, on recovery, be able to either commit or abort according to the coordinator's decision (p. 990).
11. Network port conflicts and conflicting shared-library versions: each container has its own IP address and its own libraries. Containers are cheaper because many share one OS kernel, while each VM runs a whole operating system (pp. 993–994).

</details>
