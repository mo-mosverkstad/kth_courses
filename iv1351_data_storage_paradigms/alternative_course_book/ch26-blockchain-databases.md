# Chapter 26 — Blockchain Databases

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Nine: Advanced Topics · pp. 1251–1282
> **IV1351 relevance:** **Outside the syllabus.** Blockchain as a tamper-resistant distributed ledger, its consensus mechanisms and relationship to databases.
> **Main course book:** Elmasri & Navathe has no blockchain chapter. Closest material: [Ch 23](../course_book/ch23-distributed-databases.md) (distributed transactions, 2PC, sharding, federated systems) and [Ch 30](../course_book/ch30-database-security.md) (encryption, digital signatures, PKI).

## At a glance

- A blockchain is, at its most basic level, a **linked list of blocks** whose pointers carry both the identifier and the **hash of the previous block**. It acts as an append-only, tamper-resistant log that several mutually distrusting parties maintain together (pp. 1251, 1253–1254).
- **Public** blockchains (Bitcoin) let any site join. **Permissioned** blockchains admit participants through a permissioning authority, which suits enterprises (p. 1253).
- The four properties are **decentralization, tamper resistance, irrefutability and anonymity**. Forks can be accidental (resolved by the longest-chain rule) or deliberate (**soft** or **hard** forks) (pp. 1257–1259).
- Cryptographic hash functions must be **collision resistant**, **irreversible** and **puzzle friendly**. SHA-256 is the standard. Public-key **digital signatures** give irrefutability (pp. 1259–1261, 1265).
- **Consensus**: **proof-of-work** (find a nonce so the block hash is below a target; Bitcoin aims for one block every **10 minutes**), **proof-of-stake**, and **Byzantine consensus** for permissioned chains. **PBFT** tolerates up to ⌊(n−1)/3⌋ malicious nodes (pp. 1256, 1263–1267).
- **Data management**: an index of unspent transactions, **Merkle trees** of transactions per block, and **Merkle-Patricia trees** for account state in Ethereum. Some chains (Corda, Hyperledger Fabric, BigchainDB) keep state in a database (pp. 1267–1269).
- **Smart contracts** are executable code on the chain. Ethereum bounds execution with **gas**, external data comes from trusted **oracles**, and autonomous contracts can become **DAOs** or issue **tokens** (pp. 1269–1273).
- **Performance** is far below a DBMS: Bitcoin does under 10 transactions per second, against tens of thousands for a traditional DBMS, and waiting for 6 blocks gives about **1 hour** of latency. Fixes are **sharding** and **off-chain processing** such as the Lightning network (pp. 1274–1276). Section 26.8 lists applications (pp. 1276–1279).

## Section by section

### Chapter introduction

- A blockchain provides an alternative data format for storing a database. Its paradigm for transaction processing allows a high level of decentralization (p. 1251).
- A **ledger** in finance is a book of accounts that tracks transactions. A bank's customer implicitly trusts the bank not to add unauthorized entries (such as an unauthorized withdrawal) or delete entries (such as a deposit) (p. 1251).
- **Blockchain-based distributed ledgers** are kept cooperatively by several parties. Each transaction is digitally signed as proof of authenticity, and once added, entries cannot be deleted or modified by one party without detection by the others (p. 1251).
- Blockchains underlie Bitcoin and other cryptocurrencies. Much of the technology dates from the 1980s and 1990s, but it became widely known in the 2010s through the cryptocurrency boom and bust (p. 1251).
- Business uses do not require complete trust in any one party. Examples: a corporation and its suppliers recording where products and components are, where one party may have an incentive to rewrite the record; and **real-estate deeds**, where fake deeds or selling one property several times can be detected. The security of the structure lets the public view such records without putting them at risk (pp. 1251–1252).
- The chapter takes a **database perspective**: how blockchain databases differ from traditional ones, how those features are implemented, and alternatives to Bitcoin-style algorithms better suited to enterprises. It does not cover the financial side of cryptocurrencies, wallets or exchanges (p. 1252).

### 26.1 Overview

- **Fiat currencies** are issued by a central bank and guaranteed by a government. Most holdings today are only entries in a bank's ledger, so users must trust whoever keeps the ledger (p. 1252).
- A **cryptocurrency** is created purely online and recorded so that no single organization or country must be totally trusted. The name comes from its reliance on encryption. Digital data is easy to copy, so any scheme must prevent **double spending**. Cryptocurrencies record transactions in ledgers stored on a secure, distributed infrastructure with no requirement to trust any one party. **Decentralization** and **trustlessness** are the two key concepts (p. 1252).
- Cryptocurrencies usually aim for transaction **anonymity**, like cash and unlike card payments. Because the chains are public, data analytics may compromise or limit it (p. 1252).
- **Bitcoin** emerged from a 2008 paper by Satoshi Nakamoto (a pseudonym for a person or group) and the open-source code of 2009. Many of its concepts are decades older. The work combined innovation with well-architected use of prior research. Its goal of an anonymous, trustless, fully distributed currency drove technical decisions that work less well for databases (pp. 1252–1253).
- What makes the linked list of blocks interesting is that it can be managed in a distributed way so that it is **highly tamper resistant**. No single participant can modify it except by **appending digitally signed records** (p. 1253).
- Absolute anonymity conflicts with accounting principles and regulation in business. This leads to two scenarios (p. 1253):
  - **Public blockchain**: any site may join and help maintain the chain (Bitcoin).
  - **Permissioned blockchain**: participation is not open to the public. Access is granted by a **permissioning authority**, which may be an enterprise, a consortium of enterprises, or a government agency.
- Bitcoin's ideas cost a lot of CPU power (and so electrical power) and cause high latency. Relaxing its strong assumptions about trustlessness and anonymity makes more efficient enterprise designs possible (p. 1253).
- **Cryptographic hash functions** differ from the indexing hash functions of Chapter 24. Given x, computing h(x) must be easy, but finding x from h(x) must be virtually impossible (p. 1253).
- When participants trust each other and can only fail, the consensus techniques of **Section 23.8** suffice, since a blockchain is at its core a log. Without trust or central control, they do not work: an attacker can create many systems, control the majority, and so tamper with the chain (pp. 1253–1254).
- The chapter treats Bitcoin's energy-intensive approach, then more efficient alternatives, then **Byzantine-consensus** algorithms. These tolerate some fraction of nodes that fail, lie and try to disrupt consensus, and suit permissioned enterprise chains (p. 1254).
- Blockchains store more than debit-credit transactions. Pairing the chain with a traditional database, or building it on one, speeds up queries. Operations can also be done **"off chain"** and added in bulk later (p. 1254).

### 26.2 Blockchain Properties

- Each block holds the pair **(pointer-to-previous-block, hash-of-previous-block)**. The first block is the **genesis block** (block 0 in Figure 26.1), set up by the chain's creator. Changing a block is detected by comparing its hash with the value stored in the next block. That stored value could also be changed, but then the next block must change too, and so on (p. 1254).
- Making tampering virtually impossible needs three things (p. 1255):
  1. a hash function with the right mathematical properties;
  2. the chain **replicated** across many independent nodes, so no single node or small group can tamper with it;
  3. a **distributed consensus algorithm** to agree on the current state. If a majority is honest, majority decisions keep the chain intact.
- Controlling who participates goes against public chains like Bitcoin, where nodes come and go and anyone can download the open-source code and try to add blocks. A majority vote can then be overwhelmed by an adversary who sets up many low-cost computers as nodes. This is a **Sybil attack** (p. 1255).
- Consensus methods trade **performance** (latency and throughput) against **robustness to adversarial attacks**, including Sybil attacks. Chapter 23 assumed one organization and **fail-stop** failures. Blockchain nodes may stay operational but behave adversarially. Permissioned chains control who participates but still cannot directly prevent malicious behavior (pp. 1255–1256).
- A **full node** takes part in consensus and keeps its own replica of the chain. A **light node** submits updates but lacks the storage or computing power for consensus (p. 1256).
- **Consensus categories** (pp. 1256–1257):
  - **Proof of work** (Section 26.4.1). Defeats Sybil attacks by making majority control very expensive. The next block is added by the first node to solve a hard mathematical problem. This is **mining** a block. It is robust as long as the adversary controls no more than **half the computing power** of the network. The cost is a huge amount of otherwise useless computation and electricity.
  - **Proof of stake** (Section 26.4.2). The next node to add a block is chosen based on the amount of the chain's currency it owns or holds in reserve.
  - **Byzantine consensus** (Section 26.4.3). Does not solve Sybil attacks, but works in non-public chains where node entry is controlled and a substantial majority is assumed honest. It uses message passing like Section 23.8, tolerates some malicious nodes, and needs significantly more messages.
  - **Other approaches**: proof of activity, proof of burn, proof of capacity, proof of elapsed time.
- **Forks.** Adding a new block to a block other than the most recent one is a **fork**. Forks can be malicious, and there are two nonmalicious sources (p. 1257):
  1. **Accidental forks**: two nodes add a block after the latest one almost simultaneously. The protocol rule is that nodes always add to the **end of the longest chain**, which probabilistically keeps such forks short. Blocks on the shorter fork are **orphaned**, and their contents are inserted into the real chain later if not already there.
  2. **Deliberate forks** that a majority of users agree on to change the protocol or data structure. This is rare and controversial. In a **soft fork** prior blocks are not invalidated, and old software accepts new blocks as valid, so a gradual transition is possible. In a **hard fork** old software considers new blocks invalid. If old software stays in use, a separate chain with different contents results.
- Because of orphaning, one may need to wait for several more blocks before assuming a block will not be orphaned (p. 1257).
- **Note 26.1 — Blockchain Fork Examples** (p. 1258):
  - *Hard fork, Bitcoin/Bitcoin Cash* (August 2017): a disputed block-size limit led to Bitcoin Cash with a larger limit. Bitcoin holders received an equal amount of Bitcoin Cash.
  - *Soft fork, Bitcoin SegWit* (segregated witness, August 2017): moves transaction-signature data (**witness data**) outside the block, allowing more transactions per block without changing the size limit. Witness data are needed only for validation. Old blocks stayed valid and un-upgraded nodes stayed largely compatible.
  - *Hard fork, Ethereum/Ethereum Classic*: a crowd-funded venture-capital smart contract had a design flaw that enabled a 2016 hack stealing ether worth tens of millions of U.S. dollars. A controversial hard fork refunded the funds. Opponents, believing in immutability, kept the original chain as Ethereum Classic.
- **Block contents** depend on the application. In cryptocurrencies, they are mostly currency-transfer transactions. A **digital signature** lets a user sign a transaction and every node verify it. This blocks fake transactions and stops participants from later denying involvement. That property is **irrefutability** (p. 1257).
- Transactions are broadcast to all nodes. A node adding a block includes all received transactions not yet on the chain (p. 1257).
- **Anonymity.** In a public chain, a user ID has no direct link to a real-world entity. De-anonymization can happen when a user transacts with someone already de-anonymized, or through data mining that correlates on-chain activity with real-world activity (p. 1258).
- **Smart contracts** are executable code stored on the chain. They can implement complex transactions, act later under given conditions, and encode agreements among users. Many contract languages are Turing complete, but Bitcoin's is more limited (p. 1258).
- **Property list** (p. 1259):
  - **Decentralization**: a public chain is controlled by majority consensus with no central authority. In a permissioned chain, central control is typically limited to access authorization and identity management.
  - **Tamper resistance**: changing block contents is infeasible without control of a majority of the network.
  - **Irrefutability**: user activity is signed cryptographically, and anyone can validate the signature.
  - **Anonymity**: user IDs are not tied directly to personally identifying information, though anonymity may be compromised indirectly. Permissioned chains may offer limited anonymity or none.
- Footnote 2: these properties apply to blockchains but not to most **cryptocurrency exchanges**, which hold customers' keys, so a hack of the exchange's database can steal private keys (p. 1259).

### 26.3 Achieving Blockchain Properties via Cryptographic Hash Functions

- The section covers hash functions whose inverse cannot feasibly be computed and whose collisions cannot feasibly be found, extends them to public-key encryption (first seen in Section 9.9), and shows how they give anonymity, irrefutability and tamper resistance. Mining comes in Section 26.4.1 (p. 1259).

**26.3.1 Properties of Cryptographic Hash Functions**

- Section 14.5 used hashing for data access. Here extra properties are needed (p. 1259).
- A hash function h maps a large domain to a **fixed-length bit string**. The domain is usually much larger than the range, and the distribution must be **uniform**, so every range value is equally probable for random input (p. 1259).
- **Collision resistant**: it is infeasible to find distinct x and y with h(x) = h(y). "Infeasible" means strong mathematical evidence, if not proof, that no method beats random guessing (pp. 1259–1260).
- **SHA-256** is the current standard and outputs 256 bits. The chance that a random y hashes to the same value as x is **1/2^256** (p. 1260).
- Footnote 3: **2^256 > 10^77**. At one guess per cycle, a 50 percent chance of success would take more than **10^67 seconds**, which is more than **10^59 years**. For comparison, the sun is predicted to envelop Earth within **10^10 years** (p. 1260).
- **Collision resistance gives tamper resistance.** To change block B without updating the next block, the change must leave h(B) unchanged, which is infeasible. Any tampering therefore requires changing **all newer blocks** (p. 1260).
- **Irreversibility**: given only h(x), it is infeasible to find x, that is, to compute h⁻¹(h(x)) (p. 1260).
- Footnote 4: this property has long been used for **storing passwords**. The system stores hashes, hashes the entered password and compares. A thief who steals the hashes still lacks the passwords (p. 1260).

**26.3.2 Public-Key Encryption, Digital Signatures, and Irrefutability**

- Section 9.9 described **private-key encryption** (a shared secret key) and **public-key encryption** (a public and a private key per user). Private-key schemes need the key shared at the outset. Public-key encryption lets users who have never met communicate securely, which is essential for worldwide blockchain communities (p. 1260).
- User Ui has public key **Ei** and private key **Di**. A message encrypted with Ei can be decrypted only with Di, and a message encrypted with Di only with Ei. To send x secretly to U2, U1 encrypts with E2, and only U2 holds D2. Given Ei, it must be infeasible to compute Di (irreversibility) (pp. 1260–1261).
- **Signing**: U1 encrypts document x with private key D1. Only U1 could have produced it, and anyone can verify by decrypting with E1. This is public proof that U1 signed x (p. 1261).
- Because each block holds the hash of its predecessor, a user can **sign an entire chain by signing the hash of the newest block** (p. 1261).

**26.3.3 Simple Blockchain Transactions**

- Chapter 17 defined a transaction as reads and writes on a single data store. A blockchain is closer to a **database log**, since it records the transactions rather than final values. The analogy breaks down because blockchain transactions are either fully independent or **depend explicitly** on each other. The model here is simple Bitcoin transactions (p. 1261).
- **Example: A pays B 10 units** (p. 1261). A bank would read A's balance, subtract 10, write it, then read B's balance, add 10 and write it. A Bitcoin-style transaction references **users and other transactions**. A finds past transactions T1, T2, …, Tn that paid A at least 10 in total. A creates transaction T that takes their outputs as input, pays 10 to B and the remainder back to A as **"change"**. T1, …, Tn are then treated as spent.
- A user's balance is the **set of unspent transactions that paid money to that user**. If T tries to spend the output of some T1 a second time, T is a **double-spend transaction**. Mining detects it by tracking all unspent transactions and checking that each input Ti of T is unspent. After T executes, each Ti is spent (pp. 1261–1262).
- Ethereum instead keeps **state per account**, including the balance, and transactions update that state (Section 26.5) (p. 1262).
- A Bitcoin-style transaction T specifies (p. 1262):
  - the input transactions T1, T2, …, Tn;
  - the users being paid and the amount for each (10 to B, the rest to A). Footnote 5: a real system may also pay the **miner**;
  - **A's signature**, proving A authorized it;
  - optionally executable code (Section 26.6);
  - data to be stored on the chain, under a chain-dependent size limit.
- **How this differs from a traditional DBMS** (pp. 1262–1263):
  - Existing data items are not modified. Transactions add information, so both the current state and its history are visible.
  - Ordering conflicts are prevented. A conflicting transaction is detected and deemed invalid when a block is added.
  - A transaction is created locally and becomes part of the shared chain only through mining, which is in effect a **deferred transaction commit**.
  - Dependencies are explicit. In terms of Chapter 17's precedence graph, the example has edges **T1 → T, T2 → T, …, Tn → T**.
  - There is **no explicit concurrency control**. The complete history and direct sequencing remove contention for the current value of a data item.
- Storing data on the chain makes it more than a tamper-resistant log, and with state (Section 26.5.2) a true database (p. 1263).

### 26.4 Consensus

- Every node holds a replica, so for each new block all nodes must agree on **which node may propose a block** and then on **the block itself** (p. 1263).
- A traditional distributed DBMS belongs to one organization, so it can run global concurrency control and **two-phase commit**. A public chain has no controlling organization. A permissioned chain may want decentralized control in everything except the permissioning of participants (p. 1263).
- Two broad categories (p. 1263):
  1. Nodes agree on **one node** to add the next block, typically with Byzantine consensus.
  2. The chain may **fork temporarily**. Nodes add to the **longest linear subchain**, and blocks off it are orphaned. The block rate is limited so orphaned branches stay short. These typically use proof-of-work or proof-of-stake.
- **Block validation** (pp. 1263–1264): each transaction must be well formed; it must not double-spend, so each node tracks the set of all unspent currency units and checks every input of T against it; and it must be correctly signed by the submitter. The chosen node propagates the block, and **every node validates it** before adding it to its local copy.
- **Paying miners** (p. 1264): (1) a fee paid by the system in **new coins**; (2) a fee included by the submitter as an extra transaction output, which encourages miners to include that transaction preferentially. The details vary by chain.

**26.4.1 Proof of Work**

- Designed for public chains with a continuously changing set of nodes. Adding cheap nodes does not help an attacker. The attacker needs a **majority of the network's total computation capacity**, which is much harder and costlier than a Sybil attack (p. 1264).
- **The puzzle** (p. 1265): to mine block B, a node must find a **nonce** that, concatenated to B and the hash of the previous block, hashes to a value **less than a preset target**. The nonce is typically **32 bits**.
  - With a 256-bit hash and a target as low as **4**, one nonce choice succeeds with probability **1/2^254**.
  - With a target of **2^255**, the chance is **50 percent**.
- The target is varied to control the system-wide mining rate as computing power grows from faster hardware or new nodes. **Bitcoin targets one block every 10 minutes**. **Ethereum** targeted **10 to 15 seconds** with proof-of-work, and as of late 2018 was moving to proof-of-stake with a slightly faster rate. If mining is faster than block propagation through the network, forks and orphaned blocks become more likely (p. 1265).
- **Puzzle friendliness**: there must be no better way to find a nonce than trying values in turn. Formally, given a value k, for any n-bit value y it is infeasible to find x such that **h(x‖k) = y** in time significantly less than **2^n**, where ‖ is bit-string concatenation (p. 1265).
- **Controversy** (p. 1265): domination is costly for an adversary in a large network, but energy use is huge. Estimates put Bitcoin mining at about **1 percent of the power consumed by the United States**, more than whole nations such as Ireland. This drives special-purpose mining chips and installations near cheap power. **Memory-intensive** proof-of-work keeps the cost barrier with less energy waste and is a research topic. Permissioned enterprise chains can use much cheaper consensus.
- A **mining pool** is a consortium of users that mine together and share the proceeds (p. 1266).

**26.4.2 Proof of Stake**

- Nodes holding a large stake in the chain's currency are chosen preferentially. This cannot be absolute, or the largest stakeholder would control the chain. Instead, the **probability of mining success, using proof-of-work, is made higher in proportion to stake**. Adjusting both stake requirements and difficulty keeps the block rate controlled (p. 1266).
- Schemes vary. They may measure the time a stake has been held, or require that some of the stake be held inactive for a future period (p. 1266).
- Tuning is hard. There are more parameters than with proof-of-work, and an adversary must not face **too little cost penalty** for adding blocks to a fork other than the longest one (p. 1266).

**26.4.3 Byzantine Consensus**

- **Message-based consensus** is widely used in distributed databases. It aims at a majority vote and is therefore vulnerable to Sybil attacks. In a **permissioned** chain the authority can refuse a user who adds too many nodes, so Sybil attacks are not possible. Not every user is honest, though (p. 1266).
- **Supply-chain example**: a supplier falsifies data for its own advantage and, when a fraud investigation starts, tries to fork the chain to cover it up. Adversarial behavior remains possible without Sybil attacks, and every form of it is hard to anticipate (p. 1266).
- **Byzantine failure**: a "failed" node may behave arbitrarily, and the non-failed nodes must be robust to all such misbehavior, including exactly the steps needed to sabotage the network. The **fail-stop model** allows only the absence of function, with no malicious behavior (pp. 1266–1267).
- Section 23.8's **Paxos** and **Raft** assume fail-stop but agree by **majority rule**. **2PC requires unanimity**. Byzantine consensus needs a majority rule that survives both failure and malice of a minority. Example: malicious node n1 tells n2 it wants to commit but tells n3 it wants to abort. This costs more messages, but far less than proof-of-work or proof-of-stake mining (p. 1267).
- Work began in the early 1980s. Theory relates the number of messaging rounds, the total messages, and the fraction of malicious nodes tolerated. Early algorithms assumed bounded message delivery or highly synchronous networks. Modern ones use realistic assumptions and **cryptographic signatures** against forged messages. Synchronization needs are reduced, but **truly asynchronous fault-tolerant consensus is provably impossible** (p. 1267).
- **Practical Byzantine Fault Tolerance (PBFT)** tolerates malicious failure of up to **⌊(n−1)/3⌋** nodes, with acceptable performance. The extraction prints the bound as "⌊ n−1 3 ⌋"; it is the floor of (n−1)/3 (p. 1267).

### 26.5 Data Management in a Blockchain

- Users can track their own unspent transactions, but a node validating a block must check whether each input was already spent. Searching back to the first block is far too costly (p. 1267).
- Some chains, notably Ethereum, keep a **state per account** with the balance (in **Ether**) and associated storage. This is closer to a DBMS, but simply storing it in a database would not keep the properties of Section 26.2 (pp. 1267–1268).

**26.5.1 Efficient Lookup in a Blockchain**

- Validating a Bitcoin-style transaction means checking three things (p. 1268):
  1. **Well formed**: proper data format, sum of inputs equals sum of outputs, and so on. Straightforward.
  2. **Signed by the submitter**: the signature, made with the user's private key, decrypts with the user's public key to the transaction. Not highly costly.
  3. **Inputs not yet spent**: each input transaction must be looked up, and it may be arbitrarily old. Without a good lookup method, this is prohibitively costly.
- It suffices for each node to keep an **index on all unspent transactions**, whose entries point to the transaction's location in the chain (p. 1268).
- Bitcoin stores the transactions of a block in a **Merkle tree** (Section 23.6.6), which allows efficient verification of a collection that a malicious user may have corrupted. Optimizations include **truncating subtrees that contain only spent transactions**, which saves a lot of space. Major chains grow faster than **one gigabyte per month** (p. 1268).
- **Light nodes** keep only the **root hash**. A full node supplies the requested data plus the hashes needed to check them against that root (p. 1268).

**26.5.2 Maintaining Blockchain State**

- Ethereum keeps a state holding each account's balance, and transactions move ether between accounts. Miners serialize transactions into blocks, so the concurrency-control protocols of Chapter 18 are not needed (p. 1269).
- Each block holds its transactions and also the **state after executing them**. Copying the whole state into every block would be wasteful, since a block changes only a small part of it (p. 1269).
- State is stored in a Merkle-tree style too, so unchanged parts can be referenced by pointer plus hash from earlier blocks. Nodes must also be insertable and deletable, so Ethereum and others use a **Merkle-Patricia tree**. It supports **efficient key-based search**. Instead of deleting or inserting nodes, a **new root** is created that references and reuses subtrees of earlier, immutable trees. Since parent pointers cannot be added, a leaf-to-root path is obtained by **reversing a root-to-leaf path** (p. 1269).
- **Corda, Hyperledger Fabric and BigchainDB** store state in a database and allow it to be queried. Fabric and BigchainDB use **NoSQL** databases, Corda an **embedded-SQL** database. **Ethereum state is in a key-value store** (p. 1269).

### 26.6 Smart Contracts

- Transactions may include executable code. Chains differ in the languages offered and, more importantly, in their power. Some are **Turing complete**, able to express all possible computations, and others are more limited (p. 1269).

**26.6.1 Languages and Transactions**

- **Bitcoin** has a language of limited power for conditional funds transfers. Its key instruction is **multisig**, which requires **m of n** specified users to approve a transfer. This enables **escrow** (a trusted third party resolves disputes) and grouping several transactions between two users into one, which matters because each addition costs time and fees. Off-chain systems extend this idea (Section 26.7) (pp. 1269–1270).
- **Ethereum** and most enterprise chains offer a Turing-complete language, often a familiar language or a close variant. Bitcoin's language cannot express an infinite loop, but a Turing-complete one can. A malicious transaction could loop forever or run very long and consume miner resources. Testing for termination, the **halting problem**, is unsolvable in general. The fix is that submitters **pay the miner for execution, up to an upper bound** (p. 1270).
- **Gas**, named after automobile fuel. Each instruction consumes a fixed amount of gas. Three parameters govern consumption (p. 1270):
  1. **Gas price**: ether offered to the miner per unit of gas.
  2. **Transaction gas limit**: upper bound on the transaction's gas. A transaction that exceeds it is **aborted. The miner keeps the payment**, but the actions are never committed.
  3. **Block gas limit**: a system limit on the sum of the transaction gas limits in one block.
- A gas price that is too low may mean a long wait for a willing miner. One that is too high overpays. A gas limit that is too low risks failure. One set too high (fear of "running out of gas") may make miners reluctant, since it takes too large a share of the block gas limit. Designers must optimize for both cost and mining speed (pp. 1270–1271).
- **Ordering**: Bitcoin-style ordering is explicit. Ethereum has no input transactions, so for transactions from the **same account** it uses an **account nonce**. This is a sequence number per transaction, the numbers must be consecutive, no two may be equal, and a transaction is accepted only after the one with the previous number. For **different accounts**, the second must be designed to fail validation until the first is processed (p. 1271).
- Miners run the contract code of transactions they include, and all full nodes run the code of all mined transactions. Code therefore runs safely on a **virtual machine** in the style of the JVM. Ethereum has the **EVM**. **Hyperledger** runs code in **Docker containers** (p. 1271).

**26.6.2 External Input**

- **Crop-insurance example**: a contract pays a farmer depending on rainfall in the growing season. Future rainfall cannot be hard-coded, so input comes from an external source trusted by all parties, an **oracle**. Footnote 6: the term comes from ancient Greek culture and is unrelated to the company (p. 1271).
- Oracles compromise trustlessness, but only the contract's parties must agree on them, and that agreement then becomes immutable in the contract (p. 1271).
- **Oracle corruption** after deployment is a real problem. It could be left to the legal system, but ideally dispute settlement is coded in, for instance periodic **certification messages** from the parties with defined actions if a party fails to recertify the oracle (pp. 1271–1272).
- **Direct external output** is problematic because it would happen during execution, before the transaction is on the chain. Ethereum lets contracts **emit events** that are logged on the chain, and their public visibility can trigger external activity (p. 1272).

**26.6.3 Autonomous Smart Contracts**

- In Ethereum and other chains, contracts can be independent entities with their own **account, balance and storage**. Users and other contracts can use their services and send or receive currency (p. 1272).
- A contract that runs indefinitely and autonomously is a **distributed autonomous organization (DAO)**. DAOs are hard to control, **bug fixes cannot be installed**, and legal and regulatory questions remain open. Still, entities that communicate, store data and do business independently are one of the most powerful features of blockchains. In enterprises, contracts operate under some control by an organization or consortium. Footnote 7: "The DAO" was a specific crowdfunded venture that failed through a bug (Note 26.1) (p. 1272).
- A contract can create a currency on top of another. These higher-level units are **tokens**, and creating them is an **initial coin offering (ICO)**. Ethereum is a common base, and token users can reuse its infrastructure, especially **wallet** software. The **ERC-20** standard is widely used. Newer ones are ERC-223, ERC-621, ERC-721, ERC-777 and ERC-827 (p. 1272).
- ICOs became an important funding method but also led to scams and government regulation attempts (p. 1272).
- Contracts can create **trustless autonomous service providers** controlled by (often open-source) code. A fully autonomous contract cannot be stopped or modified, so **bugs last forever**, and it runs as long as it raises enough currency (for Ethereum, enough ether for gas). A compromise is to let the creator send a **self-destruct message** (pp. 1272–1273).

**26.6.4 Cross-Chain Transactions**

- Transferring currency between chains raises two problems: the currencies differ, and both chains must agree on the state of the cross-chain transaction at all times (p. 1273).
- In distributed databases, one organization can use 2PC. **Federated systems** (Section 23.5.3) make coordination harder, and blockchain autonomy and immutability raise the barrier further (p. 1273).
- The simplest solution is a **trusted intermediary**, much like a fiat-currency exchange (p. 1273).
- If both users have accounts on both chains, a **trustless** transaction can be built from one transaction on each chain, designed so that adding one to its chain makes its contract code reveal a secret that ensures the others cannot be canceled. Techniques include **time-lock transactions** that reverse after some time unless specific events occur, and **cross-chain exchange of Merkle-tree headers** for validation. A risk is that a mined transaction ends up on an orphaned fork, though mitigations exist (p. 1273).
- More generally, a contract can implement a **market like a stock exchange** that matches buyers and sellers and acts as the trusted intermediary. Cross-chain transactions remain an area of active research (p. 1273).

### 26.7 Performance Enhancement

- Three major components (p. 1274):
  1. **Consensus management**: proof-of-work, proof-of-stake, Byzantine or hybrid. It **dominates transaction-processing performance**.
  2. **State-access management**: from a simple index by account or user ID, to key-value stores, to a full SQL interface.
  3. **Smart-contract execution**: runs (possibly compiled) contract code, typically virtualized for security and safety.
- **Throughput**: traditional DBMSs reach peak rates on the order of **tens of thousands** of simple funds transfers per second. **Bitcoin processes less than 10 per second** and **Ethereum slightly more than 10 per second**. Proof-of-work limits blocks per unit time (Bitcoin targets one block every 10 minutes). A block holds many transactions, so the rate is well above 1 per 10 minutes but still limited. Footnote 8: Ethereum's architects were contemplating a fork for faster, lower-overhead mining (p. 1274).
- **Latency (response time)** is often more important. Bitcoin's rate of about 1 block per 10 minutes is a start, and on top of that one waits for later blocks to reduce orphaning risk. With the usual recommendation of **6 blocks**, true latency is **1 hour**. That is unacceptable for interactive work, whereas a DBMS commits in **milliseconds** (p. 1274).
- These problems mainly come from consensus overhead in public chains. Permissioned chains can use faster Byzantine consensus, but other issues remain (p. 1274).

**26.7.1 Enhancing Consensus Performance**

- Two approaches (p. 1275):
  1. **Sharding**: distribute block mining to allow parallelism.
  2. **Off-chain transaction processing**: trusted systems process transactions internally, then group them into a **single transaction** on the chain, either periodically or only when the agreement ends.
- **Sharding** partitions the **accounts** into shards mined separately in parallel. A transaction spanning shards runs one transaction per shard plus a system-internal **cross-shard transaction** to ensure both parts commit, at low overhead. Smaller miner sets per shard are cheaper to attack, but there are ways to mitigate this (p. 1275).
- **Off-chain** processing needs a separate system. The best known is the **Lightning network**, which speeds transactions and can process some cross-chain transactions. It promises DBMS-level throughput and latency at the cost of some **anonymity and immutability** (transactions can commit off-chain and then be rejected at the chain). More frequent confirmation to the chain reduces the immutability loss but also the speed-up (p. 1275).

**26.7.2 Enhancing Query Performance**

- Some chains offer little more than an index on user or account IDs, enough for simple transfers. Complex contracts may need general queries, including the equivalent of **joins** (Chapter 16). Separating state-access management from the execution engine limits database-style optimization, and structures like the Merkle-Patricia tree limit the choice of join algorithms (p. 1275).
- Chains built on a traditional or NoSQL database allow higher-level queries over state, but the storage format may lack the cryptographic protection of a true blockchain. A good compromise is a database hosted by a **trusted provider**, with updates going to both the database and the chain, so anyone can **validate the database against the blockchain** (p. 1276).

**26.7.3 Fault-Tolerance and Scalability**

- In a DBMS, failure performance is the recovery manager's performance, and **ARIES** (Section 19.9) minimizes recovery time. A blockchain is designed for **continuous operation during failures and attacks**, perhaps at lower performance, so throughput and latency must also be measured under failure or attack (p. 1276).
- **Scalability** (Chapter 20). In **2PC**, a transaction that accesses, say, **five** nodes needs only those five to agree, however large the system grows (unless scaling adds a replica site). Under **Byzantine consensus**, every transaction needs a **majority of the non-failed nodes**, so the number that must agree starts larger and grows faster as the network scales (p. 1276).

### 26.8 Emerging Applications

- Good candidates (p. 1276): **high-value data**, possibly historical, that must be safe from malicious change, with **mostly append** updates; and **several cooperating parties** that trust each other somewhat but not fully and want a shared, signed, tamper-safe record. The parties may include the general public.
- Sometimes the blockchain adds a new capability. Sometimes it does cheaply what was previously possible only at prohibitive cost (p. 1277).
- **Academic certificates and transcripts**: put on a public chain, secured by the student's public key and signed by the university. Only the student can read them, and the student authorizes access. **MIT** prototyped this in **2017** (p. 1277).
- **Accounting and audit**: signed ledger entries give a benefit like double-entry bookkeeping, are tamperproof even against insiders and hackers who control the database, and allow **continuous** rather than periodic audit if the auditor participates (p. 1277).
- **Asset management**: public real-estate records on a chain with updates signed by the parties. The same applies to stocks and bonds, avoiding the need to trust a **depository** (p. 1277).
- **E-government**: one government chain removes duplicated agency records. **Estonia** uses its chain for taxation, voting, health and **"e-Residency"** (p. 1277).
- **Foreign-currency exchange**: an intermediary cryptocurrency for fast exchange with irrefutable traceability. **Ripple** offers this with **XRP** (p. 1277).
- **Health care**: a unified chain for distributed update, with protection unlockable by the patient's private key, giving emergency access to the full record. The records themselves may be **off chain**, with the chain as the trusted access mechanism (pp. 1277–1278).
- **Insurance claims**: capture data from many sources (scene, contractors, witnesses) and distribute it quickly, accurately and securely (p. 1278).
- **Internet of Things**: devices act as nodes that pass transactions without reaching a central server. So many entries may suggest replacing the chain with a **directed acyclic graph**. **Iota** calls its graph a **tangle** (p. 1278).
- **Loyalty programs and aggregation of transactions**: theme parks, video games or large retailers use internal cryptocurrencies on a proprietary permissioned chain, pegged to a fiat currency. This saves card fees and captures customer data. The same applies to loyalty points such as frequent-flyer miles, spreading the workload among partners (p. 1278).
- **Supply chain**: every participant logs every action, so individual items rather than crates are tracked. Recalls can be pinpointed quickly, and immutability prevents after-the-fact falsification (p. 1278).
- **Tickets for events**: when A resells a ticket to B, double-spending (selling the same ticket twice) is easily detected on a chain. Tickets can be verified if the organizer signs them, on a chain or not (p. 1279).
- **Trade finance**: letters of credit issued against bills of lading, with title transferred to the buyer, involve seller, buyer, both banks and a shipping company. Paper documents shipped worldwide cause delays. A chain keeps them digital and automates the process (p. 1279).

### 26.9 Summary

- Blockchains give privacy, anonymity and decentralization that are hard to achieve with a traditional database (p. 1279).
- Public chains are openly accessible. Permissioned chains are managed by an organization for an enterprise or group of enterprises (p. 1279).
- Public chains mainly use proof-of-work and proof-of-stake, where miners compete for a currency reward. Many permissioned chains use Byzantine consensus (p. 1279).
- The node adding a block validates it first, then all full nodes validate it (p. 1279).
- Key properties include irrefutability and tamper resistance. Cryptographic hash functions need collision resistance, irreversibility and puzzle friendliness (p. 1279).
- Public-key encryption gives both encryption and digital signatures (p. 1280).
- Proof-of-work needs heavy computation to guess a nonce that meets the hash target. Proof-of-stake is based on currency ownership. Hybrids are possible (p. 1280).
- Smart contracts are executable code. They may be independent entities with their own data and account, encode business agreements, provide ongoing services, and get outside input from trusted oracles (p. 1280).
- Chains that keep state can act like a database and benefit from indexing and access optimization, within the limits of the chain structure (p. 1280).

## Key terms

| Term | Meaning |
|---|---|
| Ledger | A book of financial accounts that keeps track of transactions (p. 1251) |
| Blockchain-based distributed ledger | Ledger kept cooperatively by several parties. Each transaction is digitally signed, and entries cannot be deleted or modified by one party without detection (p. 1251) |
| Cryptocurrency | Currency created purely online and recorded so that no single organization or country must be totally trusted (p. 1252) |
| Double spending | Spending the same digital money twice, which every cryptocurrency must prevent (pp. 1252, 1261) |
| Public blockchain | Blockchain any site may join and help maintain, e.g. Bitcoin (p. 1253) |
| Permissioned blockchain | Blockchain whose participation is granted by a permissioning authority (enterprise, consortium or government agency) (p. 1253) |
| Genesis block | The initial block (block 0), set up by the chain's creator (p. 1254) |
| Sybil attack | Overwhelming a majority-based scheme by setting up many low-cost nodes (p. 1255) |
| Fail-stop | Failure model where a node or link only stops working and never behaves maliciously (pp. 1255, 1267) |
| Full node / light node | Full: takes part in consensus and keeps a replica. Light: submits updates but lacks storage or power for consensus (p. 1256) |
| Mining | Adding the next block by being the first to solve a hard mathematical problem (p. 1256) |
| Fork | Adding a new block to a block other than the most recent one (p. 1257) |
| Orphaned block | Block on a shorter fork, not part of the chain. Its contents are re-inserted later if missing (p. 1257) |
| Soft fork / hard fork | Soft: old software still accepts new blocks. Hard: old software considers new blocks invalid, and a separate chain can result (p. 1257) |
| Irrefutability | Participants cannot deny a transaction they signed (pp. 1257, 1259) |
| Smart contract | Executable code stored on the blockchain (p. 1258) |
| Collision resistant | Infeasible to find distinct x, y with h(x) = h(y) (p. 1259) |
| SHA-256 | Standard cryptographic hash, 256-bit output (p. 1260) |
| Irreversibility | Given only h(x), infeasible to find x (p. 1260) |
| Public / private key | Ei and Di of user Ui. Whatever one encrypts, only the other decrypts (p. 1260) |
| Digital signature | Document encrypted with the signer's private key, verifiable with the public key (p. 1261) |
| Double-spend transaction | Transaction that tries to spend an already spent output (p. 1261) |
| Nonce (mining) | Value, typically 32 bits, that makes the block's hash fall below the target (p. 1265) |
| Target | Preset bound that the block hash must be below. It is varied to control the mining rate (p. 1265) |
| Puzzle friendliness | Given k, for any n-bit y, infeasible to find x with h(x‖k) = y in time much less than 2^n (p. 1265) |
| Mining pool | Consortium that mines together and shares the proceeds (p. 1266) |
| Proof of stake | Mining success probability raised in proportion to currency stake (p. 1266) |
| Byzantine failure | A failed node may behave arbitrarily, including deliberate sabotage (p. 1266) |
| PBFT | Practical Byzantine Fault Tolerance. Tolerates up to ⌊(n−1)/3⌋ malicious nodes (p. 1267) |
| Merkle tree | Hash tree of a block's transactions allowing efficient verification (p. 1268) |
| Merkle-Patricia tree | Merkle-tree variant with key-based search and reuse of immutable subtrees, used for Ethereum state (p. 1269) |
| Multisig | Bitcoin instruction requiring m of n specified users to approve a transfer (pp. 1269–1270) |
| Gas | Ethereum's unit of execution cost. Each instruction consumes a fixed amount (p. 1270) |
| Gas price / transaction gas limit / block gas limit | Ether per gas unit / bound per transaction / bound on the sum of transaction limits in a block (p. 1270) |
| Account nonce | Consecutive per-account sequence number that forces mining order (p. 1271) |
| EVM | Ethereum's virtual machine for contract code (p. 1271) |
| Oracle | External data source trusted by all parties to a contract (p. 1271) |
| DAO | Distributed autonomous organization. A contract that operates indefinitely and autonomously (p. 1272) |
| Token / ICO | Currency built on top of another chain / the process of creating one (p. 1272) |
| Sharding | Partitioning accounts into shards mined in parallel (p. 1275) |
| Off-chain processing | Trusted system processes transactions and posts them as one grouped chain transaction (p. 1275) |
| Lightning network | Best-known off-chain system. It also handles some cross-chain transactions (p. 1275) |
| Tangle | Iota's DAG structure replacing the chain (p. 1278) |

## Highlights — must know

### Blockchain vs. traditional database transactions (pp. 1261–1263)

| Aspect | Traditional DBMS | Bitcoin-style blockchain |
|---|---|---|
| What a transaction references | Data items (balances) | Users and earlier transactions |
| Update style | Read, modify, write current values | Append only. History stays visible |
| Balance | Stored value | Set of unspent transactions paying the user |
| Commit | Immediate (ms) | Deferred, through mining |
| Dependencies | Implicit, found by the scheduler | Explicit: edges T1 → T, …, Tn → T |
| Concurrency control | Locking, timestamps, etc. | None explicit. Conflicts become invalid transactions |

### The four properties (p. 1259)

| Property | How it is achieved |
|---|---|
| Decentralization | Majority consensus. Permissioned chains centralize only authorization and identity |
| Tamper resistance | Hash pointers plus collision resistance plus replication and consensus |
| Irrefutability | Digital signatures with the private key, checked with the public key |
| Anonymity | User IDs not tied to identity, but can be broken by linking or data mining |

### Cryptographic hash function requirements

| Requirement | Statement | Role |
|---|---|---|
| Uniform distribution | Each range value equally probable for random input (p. 1259) | Basic hashing |
| Collision resistance | Infeasible to find x ≠ y with h(x) = h(y) (p. 1259) | Tamper resistance |
| Irreversibility | Infeasible to find x from h(x) (p. 1260) | Signatures, passwords |
| Puzzle friendliness | Given k, finding x with h(x‖k) = y for n-bit y takes about 2^n time (p. 1265) | Proof-of-work fairness |

SHA-256 numbers (p. 1260): match probability 1/2^256; 2^256 > 10^77; more than 10^67 seconds, or 10^59 years, for a 50 percent chance at one guess per cycle.

### Proof-of-work numbers (pp. 1265, 1274)

| Quantity | Value |
|---|---|
| Nonce size | typically 32 bits |
| Hash size | 256 bits |
| Success per nonce, target 4 | 1/2^254 |
| Success per nonce, target 2^255 | 50 percent |
| Bitcoin block interval | 10 minutes |
| Ethereum (proof-of-work) block interval | 10 to 15 seconds |
| Recommended confirmation depth | 6 blocks, about 1 hour latency |
| Bitcoin throughput | less than 10 transactions per second |
| Ethereum throughput | slightly more than 10 per second |
| Traditional DBMS throughput | tens of thousands per second |
| Bitcoin mining energy | about 1 percent of U.S. power consumption |
| Adversary threshold | must not control more than half the computing power (p. 1256) |

### Consensus mechanisms compared

| Mechanism | Setting | Sybil defence | Cost / weakness |
|---|---|---|---|
| Proof of work | Public | Cost of computation | Huge energy use, high latency (pp. 1264–1265) |
| Proof of stake | Public | Cost of holding stake | Hard to tune, possible cheap forking (p. 1266) |
| Byzantine (PBFT) | Permissioned | Permissioning authority | More messages. Every transaction needs a majority of non-failed nodes (pp. 1266–1267, 1276) |
| Paxos / Raft (Section 23.8) | One organization | None needed | Fail-stop only (p. 1267) |
| 2PC | One organization | None needed | Needs unanimity (p. 1267) |

### PBFT bound (p. 1267)

PBFT tolerates malicious failure of up to f = ⌊(n−1)/3⌋ of n nodes. Rearranged (this is arithmetic, not the book's wording), tolerating f malicious nodes requires **n ≥ 3f + 1**. For example, n = 4 tolerates 1, and n = 7 tolerates 2.

### Validating a transaction (pp. 1264, 1268)

1. Well formed: format, sum of inputs equals sum of outputs. Cheap.
2. Signed by the submitter: decrypt the signature with the public key. Not highly costly.
3. Inputs unspent: look up in the **index of unspent transactions**. Prohibitive without an index.

### Ethereum gas (p. 1270)

- Gas price is the ether per gas unit. The transaction gas limit stops runaway code: on overrun, the transaction aborts and **the miner keeps the fee**. The block gas limit caps the sum of transaction gas limits in a block.
- Gas solves the halting-problem risk of Turing-complete contracts by bounding paid execution.

### Forks (p. 1257, Note 26.1 p. 1258)

| Kind | Old software sees new blocks as | Example |
|---|---|---|
| Accidental | Resolved by longest-chain rule. Shorter branch orphaned | Two near-simultaneous blocks |
| Soft | Valid | Bitcoin SegWit, Aug 2017 |
| Hard | Invalid, so a separate chain can result | Bitcoin Cash, Aug 2017; Ethereum Classic, 2016 hack |

### Scalability: 2PC vs Byzantine (p. 1276)

A 2PC transaction touching five nodes needs those five, regardless of system size. A Byzantine-consensus transaction needs a majority of all non-failed nodes, a number that starts larger and grows with the network.

## Illustrations

Figure 26.1, blockchain data structure (p. 1255). Each block stores the hash of the previous block alongside its data:

```text
  block 0              block 1               block n
  (genesis)
 +--------+        +-------------+       +----------------+
 |  data  | <----- | h(block 0)  |  ...  | h(block n - 1) |
 |        |        |  data       |       |  data          |
 +--------+        +-------------+       +----------------+
                pointer + hash of the previous (older) block
```

Tampering ripple (p. 1260). Changing block k breaks the stored hash in k+1, so every newer block must be rewritten:

```text
 [k] modified --> h(k) changes --> [k+1] stored hash wrong --> rewrite [k+1]
                                   --> h(k+1) changes --> rewrite [k+2] --> ... --> [n]
```

Bitcoin-style transaction, A pays B 10 (p. 1261). The book gives no amounts for the inputs. The numbers below only illustrate the pattern:

```text
 inputs (unspent outputs paying A)        T (signed by A)          outputs
   T1: 6 to A  ----------------------+
   T2: 7 to A  ----------------------+--> [   T   ] --+--> 10 to B
                                                      +-->  3 to A ("change")
 After T is mined: T1 and T2 are spent. Precedence edges T1 -> T, T2 -> T.
```

Accidental fork and the longest-chain rule (pp. 1257, 1263):

```text
 ... -- [b5] -- [b6] -- [b7a] -- [b8] -- [b9]    <- longest chain, kept
               \
                -- [b7b]                         <- orphaned; its transactions
                                                    re-enter the chain later
```

Proof-of-work mining loop (p. 1265):

```text
 for nonce in 0 .. 2^32 - 1:
     v = h( B || h(previous block) || nonce )
     if v < target:  broadcast B; every node validates it   # block mined
 target lower  -> harder (e.g. target 4: 1/2^254 per try)
 target 2^255  -> 50% per try
```

Merkle tree of a block's transactions (Section 23.6.6, referenced on p. 1268). The chapter itself has no figure. This is the standard shape:

```text
                       root = h(H12 || H34)        <- light node keeps only this
                      /                    \
            H12 = h(H1||H2)          H34 = h(H3||H4)
             /        \                /        \
        H1=h(t1)   H2=h(t2)       H3=h(t3)   H4=h(t4)
 To prove t3 to a light node, a full node sends t3, H4 and H12.
```

Byzantine equivocation (p. 1267):

```text
        "commit"           "abort"
  n2 <----------- n1 -----------> n3        n1 is malicious
  Fail-stop protocols (Paxos, Raft) assume n1 would just stay silent.
  PBFT survives up to floor((n-1)/3) such nodes.
```

Three components of a blockchain system (p. 1274):

```text
 +---------------------------------------------------------------+
 | Smart-contract execution   (EVM, Docker containers)           |
 +---------------------------------------------------------------+
 | State-access management    (index | key-value store | SQL)    |
 +---------------------------------------------------------------+
 | Consensus management       (PoW | PoS | Byzantine | hybrid)   |  <- dominates
 +---------------------------------------------------------------+     performance
```

Off-chain processing (p. 1275):

```text
  tx1, tx2, ..., txk  --> trusted off-chain system (e.g. Lightning)
                             | periodically, or at end of agreement
                             v
                    one grouped transaction --> blockchain
```

## Compared with Elmasri & Navathe

Elmasri & Navathe has **no blockchain chapter**. Their closest material is distributed transactions in Ch 23 and cryptography in Ch 30.

| Topic | Silberschatz et al., Ch 26 | Elmasri & Navathe |
|---|---|---|
| Atomic commit | 2PC needs unanimity and assumes one controlling organization (pp. 1263, 1267) | 2PC with a coordinator, blocking on coordinator failure, and 3PC ([Ch 23](../course_book/ch23-distributed-databases.md) §23.4.1–23.4.2; full 2PC in §22.6) |
| Majority agreement | Paxos/Raft (fail-stop) vs Byzantine consensus (malicious nodes). PBFT bound ⌊(n−1)/3⌋ | Only fail-stop mechanisms: coordinator election by majority vote and voting-based locking (§23.3.1–23.3.2). No Byzantine failures |
| Sharding | Accounts partitioned into shards mined in parallel, with cross-shard transactions (p. 1275) | Horizontal fragmentation, called sharding, allocated to sites (§23.2.1) |
| Multi-organization coordination | Cross-chain transactions, compared with federated systems (p. 1273) | Federated and multidatabase systems, autonomy (§23.1.5, §23.6–23.7) |
| Continuous operation | Replication and consensus keep running under failure or attack (p. 1276) | Availability, reliability, partition tolerance (§23.1.3–23.1.4) |
| Public-key encryption | Ei / Di, encrypt with the recipient's public key (p. 1260) | Diffie-Hellman 1976, six ingredients, RSA ([Ch 30](../course_book/ch30-database-security.md) §30.7.3) |
| Digital signatures | Encrypt with the private key, verify with the public key. Sign a whole chain by signing the newest hash (p. 1261) | Signature depends on message, timestamp and the signer's secret (§30.7.4) |
| Trust in keys | Public chains have no central authority. Permissioned chains have a permissioning authority (p. 1253) | Certification authority (CA) signs certificates binding keys to identities, i.e. PKI (§30.7.5) |
| Tamper evidence | Hash-linked append-only log, replicated | Audit trail in the system log (§30.1.4). Not cryptographically protected |
| Hash functions | Cryptographic: collision resistance, irreversibility, puzzle friendliness | Hashing for file organization ([Ch 16](../course_book/ch16-disk-storage-file-structures-hashing.md)), message-digest function in certificates (§30.7.5) |

- **Terminology**: Silberschatz calls the fail-stop protocols "consensus" (Section 23.8, Paxos, Raft). Elmasri & Navathe's Ch 23 has no consensus section and speaks of election and voting instead.
- **Covered only here**: proof-of-work, proof-of-stake, Merkle and Merkle-Patricia trees, smart contracts, gas, oracles, forks, Lightning.
- **Covered only there**: 3PC, DES/AES and symmetric ciphers, digital certificate fields.

## Common pitfalls

- **Cryptographic hash vs index hash.** Hash functions for indexing (Section 14.5, Chapter 24) need speed and spread. Cryptographic ones also need collision resistance, irreversibility and puzzle friendliness (pp. 1253, 1259).
- **Two kinds of nonce.** The **mining nonce** (typically 32 bits) is guessed to meet the hash target (p. 1265). The Ethereum **account nonce** is a consecutive sequence number that orders an account's transactions (p. 1271).
- **Byzantine consensus does not stop Sybil attacks.** It only works where entry is controlled (permissioned chains). Proof-of-work and proof-of-stake are the Sybil defences (p. 1256).
- **Proof-of-work security is about computing power, not node count.** The adversary must not control more than half the network's computing power (p. 1256).
- **Proof-of-stake in this book still mines.** Stake raises the probability of success with proof-of-work. It does not hand the next block to the largest stakeholder (p. 1266).
- **Soft vs hard fork** depends on whether **old** software accepts **new** blocks. Soft means yes, hard means no (p. 1257).
- **A mined block is not final at once.** It may be orphaned, hence the 6-block wait and about 1 hour latency in Bitcoin (pp. 1257, 1274).
- **The PBFT bound is a floor**: up to ⌊(n−1)/3⌋, so n = 6 still tolerates only 1, not 2 (p. 1267).
- **Exceeding the gas limit** aborts the transaction, and the miner **keeps the payment** (p. 1270).
- **A balance in Bitcoin is not a stored number.** It is the set of unspent transactions paying the user. Ethereum does keep per-account state (pp. 1261–1262). The book does not use the acronym "UTXO" or the term "sidechain".
- **Blockchain anonymity is pseudonymity in practice.** IDs are not tied to identity but can be de-anonymized (p. 1258).
- **A blockchain on top of a database** queries faster but may lose cryptographic protection, unless the database is validated against the chain (p. 1276).

## Self-check

1. What does each pointer in a blockchain contain, and why does that make tampering detectable?
2. Distinguish a public blockchain from a permissioned one, and say which consensus approach fits each.
3. What is a Sybil attack, and how does proof-of-work defend against it?
4. State the three properties a cryptographic hash function needs and the blockchain feature each supports.
5. A wants to pay B 10 units in a Bitcoin-style system. Describe transaction T and how a node detects double spending.
6. In proof-of-work, what is the success probability per nonce for target 4 and for target 2^255 with a 256-bit hash? What is Bitcoin's target block interval?
7. How many malicious nodes can PBFT tolerate among n = 10 nodes? How does that differ from what Paxos/Raft and 2PC assume?
8. Name the three Ethereum gas parameters and what happens when a transaction exceeds its gas limit.
9. Why is Bitcoin's practical latency about one hour, and what two approaches improve consensus performance?
10. What is the difference between a soft fork and a hard fork? Give one example of each.

<details><summary>Answers</summary>

1. The identifier of the previous block and its hash. Changing a block changes its hash, which no longer matches the value in the next block. Fixing that requires changing every newer block, and collision resistance rules out a change that keeps the hash (pp. 1254, 1260).
2. Public: any site may join (Bitcoin), so proof-of-work or proof-of-stake is used. Permissioned: a permissioning authority grants access, so Byzantine consensus can be used (pp. 1253, 1256, 1279).
3. An adversary creates many cheap nodes to win majority votes. Proof-of-work makes block addition depend on computing power, so the attacker would need a majority of the network's total computation capacity (pp. 1255, 1264).
4. Collision resistance gives tamper resistance. Irreversibility gives public-key signatures and irrefutability (and password storage). Puzzle friendliness keeps mining fair, so no shortcut beats trying nonces (pp. 1259–1260, 1265, 1279).
5. T lists input transactions T1…Tn that paid A at least 10, pays 10 to B and the remainder to A as change, carries A's signature, and may carry data. Nodes keep an index of unspent transactions and check that every input of T is unspent. If one is spent, T is a double-spend and invalid (pp. 1261–1262, 1264, 1268).
6. 1/2^254 for target 4, and 50 percent for target 2^255. Bitcoin targets one block every 10 minutes (p. 1265).
7. ⌊(10−1)/3⌋ = 3. Paxos and Raft assume fail-stop nodes and use majority rule. 2PC requires unanimity. Neither handles nodes that lie (p. 1267).
8. Gas price, transaction gas limit, block gas limit. Exceeding the limit aborts the transaction, nothing is committed, and the miner keeps the payment (p. 1270).
9. One block about every 10 minutes, plus waiting for 6 blocks so the block is unlikely to be orphaned, gives about 1 hour. Improvements are sharding (accounts partitioned into shards mined in parallel) and off-chain processing such as the Lightning network (pp. 1274–1275).
10. In a soft fork, old software still accepts new blocks (Bitcoin SegWit, August 2017). In a hard fork, old software rejects new blocks, so a separate chain can result (Bitcoin Cash, August 2017; Ethereum Classic after the 2016 hack) (pp. 1257–1258).

</details>
