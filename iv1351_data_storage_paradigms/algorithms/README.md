# Algorithms from Elmasri & Navathe, in C++

C++17 implementations of the algorithms in *Fundamentals of Database Systems*, 7th edition, with tests that reproduce the book's worked examples.

- **36 modules**, one `.cpp` file each, about 26,500 lines.
- **36 test programs** (about 11,900 lines), 5,561 checks, all passing.
- Every numbered **Algorithm** in the book, every pseudo-code **Procedure** and **Figure**, and the algorithms the book describes step by step in prose.

## Using a module

Each module is a single include-only file: there is no header and nothing to link. Include it and use the classes in its namespace.

```cpp
#include <iostream>
#include "bplus_tree.cpp"

int main() {
    dbbook::bplus::BPlusTree<int, int> tree(3, 2);   // p = 3, p_leaf = 2, as in Figure 17.12
    for (int k : {8, 5, 1, 7, 3, 12, 9, 6}) tree.insert(k, k);
    std::cout << tree.toString() << "\n";              // level by level
}
```

This prints the final tree of Figure 17.12, one level per `|`:

```
[5] | [3] [7 8] | [1 3] [5] [6 7] [8] [9 12]
```

The rules every module follows:

- **Namespaces:** everything lives in `dbbook::<module>` (for example `dbbook::fd`, `dbbook::bplus`), so all modules can be included together.
- **One class per data structure.** The book's algorithms on that structure are its member functions, for example `FDSet::closure` and `FDSet::minimalCover`, or `BPlusTree::search`, `insert` and `remove`.
- **Book citations:** every algorithm carries a comment such as `// Algorithm 17.3 (p. 626)`, and each file opens with a list of what it implements.
- **Include-only:** all functions are defined in class bodies or marked `inline`, so a module can be included in several translation units.
- **Dependencies:** standard library only, and no module includes another.

## Building and testing

Requires `g++` (C++17) and `make`. On this machine they run in WSL.

```bash
make                   # build and run all 36 tests, then the all-in-one link check
make test              # tests only
make test-bplus_tree   # one module: builds and runs tests/test_bplus_tree.cpp
make all-in-one        # include every module into two translation units and link them
make clean
```

Everything compiles with `-std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror`. The `all-in-one` target is what proves the modules are include-only: if two modules clashed, or a function were not `inline`, the link would fail.

From PowerShell:

```powershell
wsl -e make -C "/mnt/c/Users/EWANBIN/OneDrive - Ericsson/misc/backup2/Sanders.Wang/github/kth_courses/iv1351_data_storage_paradigms/algorithms"
```

## The book's numbered algorithms

| Book | What | File | Class::method |
|---|---|---|---|
| Algorithm 15.1 | closure X⁺ of X under F | `functional_dependencies.cpp` | `FDSet::closure` |
| Algorithm 15.2 | minimal cover | `functional_dependencies.cpp` | `FDSet::minimalCover` |
| Algorithm 15.2(a) | finding a key | `functional_dependencies.cpp` | `FDSet::findKey` |
| Algorithm 15.3 | nonadditive join test (matrix) | `functional_dependencies.cpp` | `Decomposition::nonadditiveJoin` |
| Algorithm 15.4 | 3NF synthesis, dependency-preserving | `functional_dependencies.cpp` | `Design::synthesize3NF` |
| Algorithm 15.5 | BCNF decomposition, nonadditive | `functional_dependencies.cpp` | `Design::decomposeBCNF` |
| Algorithm 15.7 | 4NF decomposition | `functional_dependencies.cpp` | `FourNFDesign::decompose` |
| Algorithm 16.1 | binary search on an ordering key | `file_organizations.cpp` | `SortedFile::binarySearchMain` |
| Algorithm 16.2(a) | mod hash of a character string | `static_hashing.cpp` | `InternalHashFile::mod_hash_string` |
| Algorithm 16.2(b) | collision resolution by open addressing | `static_hashing.cpp` | `InternalHashFile::open_addressing` |
| Algorithm 16.3 | search procedure for linear hashing | `linear_hashing.cpp` | `LinearHashFile::search_address`, `search` |
| Algorithm 17.1 | search in a nondense multilevel primary index | `ordered_indexes.cpp` | `MultilevelIndex::search` |
| Algorithm 17.2 | B+-tree search | `bplus_tree.cpp` | `BPlusTree::search` |
| Algorithm 17.3 | B+-tree insertion | `bplus_tree.cpp` | `BPlusTree::insert` |
| Algorithm 20.1 | testing conflict serializability | `schedule.cpp` | `Schedule::precedenceGraph`, `testConflictSerializability` |
| Algorithm 28.1 | Apriori | `data_mining.cpp` | `Apriori::run` |
| Algorithm 28.2 | FP-growth | `data_mining.cpp` | `FPTree::fp_growth` |
| Algorithm 28.3 | decision tree induction | `data_mining.cpp` | `DecisionTree::Build_tree` |
| Algorithm 28.4 | k-means clustering | `data_mining.cpp` | `KMeans::run` |

## Pseudo-code procedures, figures and step lists

| Book | What | File | Class::method |
|---|---|---|---|
| Ch. 9, Steps 1–7 | ER-to-relational mapping | `er_mapping.cpp` | `ERToRelationalMapper::step1_regularEntityTypes` … `step7_naryRelationship` |
| Ch. 9, Step 8 (8A–8D), Step 9 | specialization and category mapping | `er_mapping.cpp` | `ERToRelationalMapper::step8_specialization`, `step9_category` |
| Ch. 12, Steps 1–7 | EER-to-ODL mapping | `er_mapping.cpp` | `EERToODLMapper::odl` |
| Figure 18.2 | external sort-merge | `external_sort.cpp` | `ExternalSorter`, `SortMergePlanner` |
| Figure 18.3(a) | sort-merge join | `query_processing.cpp` | `JoinAlgorithms::j3SortMerge` |
| Figure 18.3(b)–(e) | PROJECT, UNION, INTERSECTION, DIFFERENCE by sorting | `query_processing.cpp` | `ProjectSetOps::projectBySort`, `unionBySort`, `intersectBySort`, `differenceBySort` |
| Section 19.1.3 | outline of heuristic algebraic optimization | `query_tree_heuristics.cpp` | `HeuristicOptimizer::step1_…` to `step6_…`, `optimize` |
| Section 19.5.5 | dynamic-programming join ordering | `cost_based_optimizer.cpp` | `JoinOrderOptimizer::dynamicProgramming` |
| Figure 21.1 | binary lock and unlock | `lock_manager.cpp` | `BinaryLockManager::lock_item`, `unlock_item` |
| Figure 21.2 | shared/exclusive locking | `lock_manager.cpp` | `LockManager::read_lock`, `write_lock`, `unlock` |
| Procedure RDU_M, REDO | deferred update (NO-UNDO/REDO) | `recovery.cpp` | `DeferredUpdateRecovery::RDU_M`, `REDO` |
| Procedure RIU_M, UNDO | immediate update (UNDO/REDO) | `recovery.cpp` | `ImmediateUpdateRecovery::RIU_M`, `UNDO` |

## Modules by chapter

| Ch | File | Main classes | Checks |
|---|---|---|---|
| 8 | `relational_algebra.cpp` | `Relation` (σ π ρ ∪ ∩ − × ⋈ ÷, ℑ aggregates, outer joins, recursive closure), `TupleCalculus` | 283 |
| 9, 12 | `er_mapping.cpp` | `ERSchema`, `RelationalSchema`, `ERToRelationalMapper`, `EERToODLMapper` | 94 |
| 14, 15 | `functional_dependencies.cpp` | `FDSet`, `RelationSchema` (2NF/3NF/BCNF tests), `Decomposition`, `Design`, `FourNFDesign` | 62 |
| 16 | `file_organizations.cpp` | `DiskAccessCost`, `RecordBlocking`, `HeapFile`, `SortedFile`, `FileAccessCost` | 44 |
| 16 | `buffer_manager.cpp` | `BufferManager` (pin-count, dirty bit; LRU, FIFO, MRU, toss-immediate, clock) | 32 |
| 16 | `raid.cpp` | `Striping`, `Mirror`, `ParityArray` (RAID 4/5), `Reliability` | 21 |
| 16 | `static_hashing.cpp` | `InternalHashFile`, `ExternalHashFile` | 120 |
| 16 | `extendible_hashing.cpp` | `ExtendibleHashFile` (most- or least-significant bits) | 123 |
| 16 | `dynamic_hashing.cpp` | `DynamicHashFile` | 61 |
| 16 | `linear_hashing.cpp` | `LinearHashFile` | 117 |
| 17 | `ordered_indexes.cpp` | `IndexSizing`, `PrimaryIndex`, `ClusteringIndex`, `SecondaryIndex`, `MultilevelIndex` | 64 |
| 17 | `multikey_indexes.cpp` | `CompositeIndex`, `PartitionedHashing`, `GridFile`, `HashIndex`, `BitmapIndex`, `FunctionBasedIndex`, `LogicalIndex` | 50 |
| 17 | `btree.cpp` | `BTree` | 82 |
| 17 | `bplus_tree.cpp` | `BPlusTree` | 121 |
| 18 | `external_sort.cpp` | `SortMergePlanner`, `ExternalSorter` | 100 |
| 18 | `query_processing.cpp` | `BlockRelation`, `SelectAlgorithms` (S1–S10), `JoinAlgorithms` (J1–J4, hybrid hash, outer, semi, anti), `ProjectSetOps`, `Aggregates`, `Pipeline` | 81 |
| 19 | `query_tree_heuristics.cpp` | `QueryNode`, `HeuristicOptimizer` (transformation rules), `Evaluator` | 81 |
| 19 | `cost_based_optimizer.cpp` | `Catalog`, `Histogram`, `SelectivityEstimator`, `SelectCostModel`, `JoinCostModel`, `JoinOrderOptimizer`, `SemanticOptimizer` | 249 |
| 20 | `schedule.cpp` | `Schedule` (conflicts, recoverability, conflict and view serializability, anomalies), `PrecedenceGraph`, `IsolationLevels` | 191 |
| 21 | `lock_manager.cpp` | `BinaryLockManager`, `LockManager`, `TwoPhaseLockingScheduler` (basic, conservative, strict, rigorous), `DeadlockPrevention`, `WaitForGraph` | 233 |
| 21 | `multigranularity_locking.cpp` | `MultipleGranularityLockManager` (IS/IX/S/SIX/X), `IndexLockCoupling`, `IndexRangeLockManager` | 126 |
| 21 | `timestamp_ordering.cpp` | `TimestampOrderingScheduler` (basic, strict, Thomas's write rule) | 91 |
| 21 | `multiversion_cc.cpp` | `MultiversionTO`, `MultiversionTwoPhaseLocking`, `SnapshotIsolation` | 115 |
| 21 | `optimistic_validation.cpp` | `ValidationScheduler` | 59 |
| 22 | `recovery.cpp` | `Log`, `BufferCache` (steal/force, WAL), `DeferredUpdateRecovery`, `ImmediateUpdateRecovery`, `ShadowPaging`, `Aries`, `TwoPhaseCommit`, `CatastrophicRecovery` | 1174 |
| 23 | `distributed_db.cpp` | `Fragmentation`, `AllocationSchema`, `TransferCostModel`, `SemijoinStrategy`, `PrimarySiteLocking`, `PrimaryCopyLocking`, `VotingLocking`, `TwoPhaseCommit`, `ThreePhaseCommit` | 100 |
| 24 | `consistent_hashing.cpp` | `ConsistentHashRing`, `HashSharding`, `RangeSharding` | 287 |
| 25 | `mapreduce.cpp` | `MapReduceJob`, `BookExamples`, `JoinStrategies`, `HdfsCluster` | 366 |
| 26 | `active_rules.cpp` | `RuleEngine`, `Trigger` (ECA rules) | 19 |
| 26 | `temporal_db.cpp` | `TimeInterval`, `ValidTimeRelation`, `TransactionTimeRelation`, `BitemporalRelation`, `AttributeVersionedObject` | 51 |
| 26 | `spatial_index.cpp` | `Rect`, `Polygon`, `RTree`, `QuadTree` | 26 |
| 26 | `datalog.cpp` | `DatalogProgram` (naive and semi-naive evaluation) | 22 |
| 27 | `information_retrieval.cpp` | `TextPreprocessor`, `InvertedIndex`, `BooleanRetrieval`, `VectorSpaceModel`, `BM25`, `QueryProcessor`, `Evaluation`, `PageRank`, `HITS` | 211 |
| 28 | `data_mining.cpp` | `Apriori`, `AssociationRules`, `SamplingAlgorithm`, `PartitionAlgorithm`, `FPTree`, `DecisionTree`, `KMeans` | 172 |
| 29 | `data_warehouse.cpp` | `DataCube` (roll-up, drill-down, slice, dice, pivot, CUBE), `StarSchema`, `BitmapIndex`, `JoinIndex`, `EtlPipeline`, `MaterializedView` | 176 |
| 30 | `database_security.cpp` | `DiscretionaryAccessControl`, `BellLaPadula`, `MultilevelRelation`, `RoleBasedAccessControl`, `RowLevelPolicy`, `LoginQuery`, `StatisticalDatabase`, `FlowControl`, `ToyRSA` | 357 |

Chapters 1–7, 10, 11 and 13 give no algorithms (introduction, ER modelling, SQL, application programming, XML), so they have no module. Chapter 8's operators, the Chapter 9 and 12 mapping steps and the Chapter 14–15 design algorithms are covered above.

## What the tests check

- **The book's worked examples, with its numbers.** For example, Example 1's 28-block primary index, the Figure 17.12 B+-tree after every insertion, the Figure 22.5 ARIES tables, the OP1–OP6 cost comparisons, the Figure 28.1 Apriori levels and the COMPANY queries Q1–Q7.
- **IV1351 quiz cases, labelled as course conventions.** These include:
  - the slotted-page capacities (257 and 178 records);
  - the buffer-eviction table;
  - both extendible-hashing quiz questions;
  - Quiz 5's index of 15 blocks, its sort trace (1065 → 267 → 67 → 17 → 5) and its join costs (75,600 / 72,200 / 11,400);
  - every Quiz 4 schedule, lock table and wait-for graph.
- **Properties and cross-checks.** Every join algorithm returns the same tuples as a naive nested loop. FP-growth, partition and sampling find the same itemsets as Apriori. Each recovery method leaves the database equal to replaying only the committed writes. Every schedule a protocol accepts is conflict serializable. Rewritten query trees return the same rows as the original, and the dynamic-programming join order equals brute force.

## Where the book is wrong or ambiguous

These were found while testing. Each one is explained in a comment next to the test that covers it.

| Where | Issue | What the code does |
|---|---|---|
| Example 5, B-tree order (p. 621) | the book's own inequality gives p = 24, but the text states 23 | `orderFromBlockSize` gives 24; 23 if 6 bytes are reserved per node |
| Figure 17.13 (p. 630) | its starting tree is not the Figure 17.12 result | the test loads the drawn tree with `BPlusTree::fromLevels` |
| LOTS1A, Algorithm 15.4 | the book lists keys {P} and {L,C}; {L,A} is also a key | `allCandidateKeys` reports all three |
| k-means example (p. 1089) | RID 4 distances printed as 25.5 / 36.6; they are 26.9 / 36.1 | correct values used; the clusters still match the book |
| Average precision (p. 1046) | the formula divides by \|D_q\| = 10; the worked example divides by 6 | both versions provided |
| Figure 19.2 SQL (p. 695) | `E.Essn = W.Ssn` doesn't fit the schema | `W.Essn = E.Ssn` |
| Section 19.4 cost examples | OP3, OP4 and OP6 leave out the "+1" of the secondary-index formula | `countRecordPointerBlock` flag; off reproduces the book's numbers |
| Section numbering | extendible, dynamic and linear hashing are in 16.8.3, not 16.9 | comments cite 16.8.3 |

## Not implemented

Each module's opening comment lists what it leaves out and why. In short, these are descriptive passages that give no procedure to code:

- multimedia databases (26.4);
- negation in Datalog, whose semantics the book doesn't give;
- domain relational calculus (8.7), where a direct evaluator is exponential and the tuple calculus already covers the same ground;
- BIRCH and the other data-mining approaches in 28.5 (only sequential-pattern support is implemented);
- parallel query processing architectures (18.8);
- B*-trees;
- serializable snapshot isolation;
- symmetric ciphers (DES/AES), kept as descriptions; RSA is implemented as a teaching toy that is not secure.

Course-specific conventions, such as the lecture slides' "anchor" terminology, are kept in the tests and clearly labelled, not built into the book's algorithms. The matching notes are in [`../course_book/`](../course_book/README.md) and [`../quiz/`](../quiz/README.md).
