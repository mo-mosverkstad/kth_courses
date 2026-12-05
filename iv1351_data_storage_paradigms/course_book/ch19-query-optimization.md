# Chapter 19 — Query Optimization

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 8: Query Processing and Optimization · pp. 691–744
> **IV1351 relevance:** Core for Lecture 8 (Query Optimisation): heuristic rewriting of query trees, cost-based optimisation, selectivity and cost estimates.

## At a glance

- Query optimization is the activity by which the DBMS's query optimizer selects the best *available* strategy for executing a query. "Optimization" is a misnomer: the chosen plan is not guaranteed to be the absolute best, only the most efficient one found with the available information in reasonable time (p. 691).
- Heuristic optimization rewrites the internal query tree with equivalence-preserving relational algebra rules. The main heuristic is to apply first the operations that reduce the size of intermediate results: push σ and π down, run the most restrictive operations first, and turn (σ, ×) into ⋈ (pp. 692, 700–701).
- Cost-based optimization estimates and compares the cost of alternative strategies using catalog statistics (r, b, bfr, x, NDV, selectivity sl, selection cardinality s) and histograms, and picks the cheapest estimate (pp. 710–713).
- Cost formulas for selection (S1–S10) and join (J1–J4) count block transfers. Join size is estimated through join selectivity js and join cardinality jc = js · |R| · |S| (pp. 714–719).
- Join ordering is the critical problem. Optimizers usually restrict the search to left-deep trees (n! orders) and use dynamic programming, as first done in System R (pp. 721–726).
- Real optimizers also rewrite SQL: subquery unnesting (to join, semi-join, anti-join), view merging, GROUP-BY view merging, star transformation, materialized views, and semantic query optimization based on schema constraints (pp. 702–710, 731–738).

Notation used in this summary: subscripts are written with an underscore, so `σ_{Dno=5}(EMPLOYEE)` is σ with subscript Dno=5 and `R ⋈_{A=B} S` is a join on A = B. The example database is COMPANY (Figure 5.5): EMPLOYEE, DEPARTMENT, PROJECT, WORKS_ON.

## Section by section

### Chapter introduction (pp. 691–692)

- The goal is the most efficient and cost-effective plan, given the schema and the content of the relations, found in a reasonable amount of time (p. 691).
- Most RDBMSs represent the query internally as a tree (p. 691).
- The chapter builds on Chapter 18 (algorithms for σ, π, ⋈, sorting, pipelining) and the catalog information of Section 18.3.4 (p. 691).

### 19.1 Query Trees and Heuristics for Query Optimization

- The scanner and parser produce an initial query representation. Heuristic rules turn it into an optimized representation, which corresponds to the execution strategy. A query execution plan is then generated based on the access paths available (p. 692).
- A main heuristic rule: apply SELECT and PROJECT before JOIN and other binary operations, because the result size of a binary operation is usually a multiplicative function of the input sizes, while σ and π reduce size (p. 692).
- A query tree represents a (extended) relational algebra expression; a query graph represents a relational calculus expression (p. 692).

#### 19.1.1 Notation for Query Trees and Query Graphs

- Query tree: input relations are leaf nodes, algebra operations are internal nodes. Execution runs an internal node whenever its operands are available and replaces it by its result; it starts at the leaves and ends when the root produces the query result (p. 692).
- Running example Q2: "For every project located in 'Stafford', retrieve the project number, the controlling department number, and the department manager's last name, address, and birthdate" (p. 693).
- A query tree fixes an order of operations; node (1) must begin before node (2), and so on (p. 694).
- Query graph: relation nodes (single circles), constant nodes (double circles/ovals), edges for selection and join conditions, retrieved attributes in square brackets above each relation. It has no execution order, and there is only one graph per query (p. 694).
- Query graphs were used in early systems such as INGRES, but query trees are now preferred because the optimizer must show the order of operations (p. 694).

#### 19.1.2 Heuristic Optimization of Query Trees

- Many different algebra expressions, and hence query trees, can be semantically equivalent (p. 694).
- The parser generates a standard initial (canonical) query tree without optimization: × of the FROM relations, then σ with the WHERE conditions, then π on the SELECT attributes (pp. 694–695).
- The canonical tree is very inefficient because of the × operations. With PROJECT, DEPARTMENT, EMPLOYEE of 100, 20 and 5,000 tuples (100, 50, 150 bytes), the product would have 10 million tuples of 300 bytes. It is never executed; the heuristic optimizer transforms it (p. 695).
- Worked example Q (employees born after 1957 working on 'Aquarius'), Figure 19.2 (a)–(e): push selections down, apply the more restrictive selection first, replace × + σ by ⋈, push projections down (pp. 695–697).
- The optimizer must know which transformation rules preserve equivalence. Relations with the same attributes in a different order are considered equivalent (p. 697).
- 15 general transformation rules are given without proof, plus De Morgan's laws for conditions (pp. 698–699). See Highlights.
- A six-step heuristic algebraic optimization algorithm applies those rules (pp. 700–701). See Highlights.

### 19.2 Choice of Query Execution Plans

#### 19.2.1 Alternatives for Query Evaluation

- An execution plan includes the access methods for each relation and the algorithms for each operator in the tree (p. 701).
- Example Q1: `π_{Fname,Lname,Address}(σ_{Dname='Research'}(DEPARTMENT) ⋈_{Dnumber=Dno} EMPLOYEE)`. A plan might use an index search for σ on DEPARTMENT, an index-based nested-loop join over the selected DEPARTMENT tuples (index on Dno of EMPLOYEE), and a scan of the join result for π (p. 701).
- Materialized evaluation stores each operation's result as a temporary relation. Pipelined evaluation forwards result tuples directly to the next operation, saving the cost of writing and re-reading intermediate results. Pipelining is generally preferred whenever feasible (pp. 701–702).
- Nested subqueries in WHERE (possibly correlated) and in FROM (equivalent to views) are transformed and rewritten by the optimizer, heuristically or cost-based (p. 702).

#### 19.2.2 Nested Subquery Optimization

- Uncorrelated example: `WHERE E1.Salary = (SELECT MAX(Salary) FROM EMPLOYEE E2)`. The inner block is evaluated once to give M, then the outer block runs with Salary = M. M may come from the highest value of a Salary index or from an up-to-date catalog (pp. 702–703).
- Correlated subquery: the inner query references outer variables and acts like a function evaluated per outer tuple. The naive strategy of evaluating it for every outer tuple is inefficient (p. 703).
- Example: `EXISTS (SELECT * FROM DEPARTMENT D WHERE D.Dnumber = E.Dno AND D.Zipcode=30332)` is rewritten as a join of EMPLOYEE and DEPARTMENT. Inner join is correct because D.Dnumber is unique, so each EMPLOYEE tuple matches at most one DEPARTMENT tuple (p. 703).
- Unnesting: removing the nested query and converting outer and inner query into one block. Queries with a subquery connected by IN or ANY can always be converted into a single-block query (p. 703).
- Q(SJ): `D.Dnumber IN (SELECT E.Dno FROM EMPLOYEE E WHERE E.Salary > 200000)` must be unnested with a semi-join, not an inner join, because one DEPARTMENT tuple may match several EMPLOYEE tuples. A subquery acts as a filter and cannot produce more rows than DEPARTMENT has (p. 704).
- Unnesting is also called decorrelation. NOT IN is unnested to an anti-join. Unnesting is widely used by SQL optimizers (p. 704).

#### 19.2.3 Subquery (View) Merging Transformation

- A subquery in FROM is an inline view. Merging the view's tables into the outer query block is view merging (subquery merging). It applies to inline and predefined views (p. 704).
- Example on EMP, DEPT, BLDG: with view V materialized, only join orders E,V / V,E and D,B / B,D are possible (4 candidates), and no index-based join on V.Dno exists. After merging, three tables in one FROM give more join orders and allow indexes on DEPT.Dno and BLDG.Bldg_id (p. 705).
- Simple select-project-join views can always be merged. Merging may be invalid for views with DISTINCT, OUTER JOIN, aggregation, GROUP BY, set operations, and so on (p. 705).
- GROUP-BY view merging: delaying GROUP BY until after joins helps if joins have low join selectivity; early GROUP BY helps by shrinking data for later joins. The optimizer compares costs with and without merging (pp. 705–706).
- Example: CP_BOUGHT_VIEW sums Qty_sold per (Custid, Productid) over all of SALES. Merged query QT joins CUST, PRODUCT, SALES, groups and uses `HAVING SUM(S.Qty_sold) > 50`. QT is cheaper: a single PRODUCT tuple ('Ring_234') filters SALES before grouping, and grouping on (Custid, Productid) barely reduces SALES anyway. P.rowid and C.rowid keep equivalence with the original (p. 706).

#### 19.2.4 Materialized Views

- A materialized view stores the result of the view's defining query. It is derived data; reading it is much cheaper than recomputing joins and aggregations (p. 707).
- Refresh strategies: immediate update, lazy update (on demand), periodic (deferred) update. Immediate update has large overhead (p. 707).
- Recomputing the whole view for every base update is prohibitively costly, so most RDBMSs use incremental view maintenance: apply only the net change. A modification is treated as delete followed by insert (pp. 707–708).
- Rules per view type (p. 708–709):
  - Join: inserting r_i gives `v_new = (r ⋈ s) ∪ (r_i ⋈ s)`; deleting r_d gives `v_new = (r ⋈ s) − (r_d ⋈ s)`.
  - Selection: `v_new = v_old ∪ σ_C(r_i)` on insert; `v_new = v_old − σ_C(r_d)` on delete.
  - Projection: needs a count per view tuple; the tuple is dropped when its count reaches zero (the <M, 50000>/<F, 50000> example).
  - Intersection: an inserted tuple enters v only if present in s; a deleted tuple is removed from v if present there.
  - Aggregation: COUNT and SUM keep a count per group; AVERAGE is maintained via SUM and COUNT; MAX/MIN keep (g, max, count), and deleting the current max forces a costly recomputation.
- A query component such as R ⋈ S or π_L(R) available as a materialized view can be used instead of recomputation. Conversely, if the materialized view has no indexes but a base relation does, the view may be replaced by its defining query (pp. 709–710).

### 19.3 Use of Selectivities in Cost-Based Optimization

- Cost-based query optimization estimates and compares the costs of different strategies and chooses the lowest estimate. First used in IBM's System R (Selinger et al., 1979) (p. 710).
- Estimates must be accurate, and the number of strategies considered must be limited. Full optimization suits compiled queries; interpreted (ad hoc) queries benefit from partial, less time-consuming optimization (p. 710).
- Cost functions are estimates, so the chosen plan may not be the absolute best (p. 710).
- Challenges: many equivalence rules may apply in cascade with no definitive convergence; a common metric (cost) is needed; search strategies keep cheap alternatives and prune costly ones; the scope is generally a query block (access paths, join orders, join methods, group-by methods); global optimization covers multiple blocks (pp. 710–711).

#### 19.3.1 Cost Components for Query Execution

- Five components: access cost to secondary storage (disk I/O), disk storage cost for intermediate files, computation (CPU) cost, memory usage cost (number of buffers), communication cost (p. 711).
- Large databases emphasize disk access; small in-memory databases emphasize computation; distributed databases emphasize communication. Weighting all components is difficult, so simple cost functions count only block transfers (p. 712).

#### 19.3.2 Catalog Information Used in Cost Functions

- Per file: number of records r, average record size R, number of blocks b, blocking factor bfr; the primary file organization (unordered, ordered with or without primary/clustering index, hashed) (p. 712).
- Per index: indexing attributes, number of levels x of each multilevel index, sometimes number of first-level index blocks b_I1 (p. 712).
- Per attribute: number of distinct values NDV(A, R) and attribute selectivity sl, the fraction of records satisfying an equality condition. Selection cardinality s = sl · r is the average number of records satisfying an equality condition (p. 712).
- Index levels change rarely; r changes on every insert/delete. The optimizer needs reasonably close, not up-to-the-minute values. Most systems also store histograms (p. 712).

#### 19.3.3 Histograms

- Histograms record the distribution of data in buckets (record count, sometimes distinct values per bucket). Without one, the best assumption is a uniform distribution between low and high values (p. 713).
- Equi-width: equal value subranges. Equi-height: each bucket holds roughly the same number of records; considered better because the uniform-within-bucket assumption holds better (p. 713).
- Finer granularity (more buckets) is always useful. Figure 19.4 shows a salary histogram with five buckets (30k–40k, 40k–70k, 70k–120k, 120k–200k, 200k–500k) that is neither equi-width nor equi-height (p. 713).

### 19.4 Cost Functions for SELECT Operation

- Cost functions for selection algorithms S1–S10 in block transfers, ignoring computation and storage (p. 714). Formulas are in Highlights.
- Dynamic programming may be used to find the least cost estimate without considering all strategies (p. 716).

#### 19.4.1 Example of Optimization of Selection Based on Cost Formulas

- EMPLOYEE: r_E = 10,000, b_E = 2,000, bfr_E = 5, with indexes on Salary (clustering), Ssn (secondary, key), Dno (secondary, nonkey), Sex (secondary) (p. 716).
- Operations OP1–OP4 are costed and the cheapest method chosen for each; for the conjunctive OP4 the optimizer picks the index on Dno and checks the rest in memory (pp. 716–717). Full figures in Highlights.
- With an attribute such as Zipcode with only five values, a bitmap index could be used; under uniform distribution s_Zipcode = 2,000, giving cost 2,000 (p. 717).

### 19.5 Cost Functions for the JOIN Operation

- Join size is estimated with join selectivity js, the ratio of join result size to Cartesian product size; then jc = js · |R| · |S| (pp. 717–718).
- Cost functions J1 (nested-loop), J2 (index-based nested-loop), J3 (sort-merge), J4 (partition-hash) all end with the cost of writing the result, `(js · |R| · |S|) / bfr_RS` (pp. 718–719).

#### 19.5.1 Join Selectivity and Cardinality for Semi-Join and Anti-Join

- Used when unnesting IN / NOT IN subqueries; they avoid exhaustive pairwise matching (p. 719).
- Semi-join (`T1.X IN (SELECT T2.Y FROM T2)`): `js = MIN(1, NDV(Y, T2) / NDV(X, T1))`, `jc = |T1| · js` (pp. 719–720).
- Anti-join (`T1.X NOT IN (SELECT T2.Y FROM T2)`): `js = 1 − MIN(1, NDV(T2.Y) / NDV(T1.X))`, `jc = |T1| · js`. For NOT IN, both T1.X and T2.Y must be non-null (p. 720).

#### 19.5.2 Example of Join Optimization Based on Cost Formulas

- OP6: `EMPLOYEE ⋈_{Dno=Dnumber} DEPARTMENT` with DEPARTMENT r_D = 125, b_D = 13, primary index on Dnumber (x = 1), js = 1/125, bfr_ED = 4. Five alternatives are costed; partition-hash join wins with 8,539 (pp. 720–721). Details in Highlights.
- More buffers change the picture: with 15 buffers the whole DEPARTMENT fits in memory and nested loop costs 4,513; with n_B = 10 it costs 6,513 (p. 721).

#### 19.5.3 Multirelation Queries and JOIN Ordering Choices

- Commutativity and associativity of ⋈ generate many equivalent join trees. A block joining n relations has n − 1 joins and n! join orders (including Cartesian products) (pp. 721–722).
- Optimizers prune by limiting trees to left-deep (or right-deep) trees and choosing the cheapest left-deep tree (p. 722).
- Left-deep: right child of each non-leaf node is a base relation. Right-deep: left child is a base relation. Bushy: either child of an internal node may be an internal node (p. 722).
- Left-deep trees have one shape and N! orders. Bushy shapes: `S(1) = 1`, `S(n) = Σ_{i=1}^{n−1} S(i) · S(n − i)`; bushy trees `P(n) = n! · S(n) = (2n − 2)! / (n − 1)!` (p. 722). Table 19.1 in Highlights.
- In left-deep trees the right child is the inner relation (nested loop) or probed relation (index nested loop). Advantages: amenable to pipelining, and a base relation as one input lets the optimizer use its access paths (p. 723).
- Key idea: choose an ordering that reduces the size of temporary results, pipelined or materialized (pp. 723–724).

#### 19.5.4 Physical Optimization

- Choosing a specific algorithm for each operation of the logical plan is physical optimization; based on relative costs it is cost-based physical optimization (p. 724).
- Top-down (choose per operation going down the tree) vs bottom-up (going up). The bottom-up strategy suits pipelining and is used in commercial RDBMSs (p. 724).
- Physical-level heuristics (p. 724):
  - Use index scans for selections wherever possible.
  - For a conjunctive condition, apply the selection with the smallest cardinality first.
  - If relations are already sorted on the join attributes, prefer sort-merge join.
  - For union/intersection of more than two relations, use associativity and take relations in ascending order of estimated cardinality.
  - If one join argument has an index on the join attribute, make it the inner relation.
  - Small left relation and large right relation with an index on the join column: try index-based nested-loop join.
  - Consider only join orders without Cartesian products, or with all joins before Cartesian products.
- With few relations (typically fewer than 6), most optimizers apply cost-based optimization directly (p. 724).

#### 19.5.5 Dynamic Programming Approach to Join Ordering

- Even n = 5 gives 120 left-deep and 1,680 bushy trees; left-deep trees are generally preferred: they suit nested-loop, index nested-loop and one-pass algorithms, and give fully pipelined plans. Inner tables must be materialized (p. 725).
- Dynamic programming solves subproblems once: develop the structure of an optimal solution, define its value recursively, compute bottom-up (p. 725).
- The result is "an optimal solution and not the absolute optimal solution" (p. 725).
- Example and interesting orders in Highlights. Complexity of the extended algorithm for the optimal left-deep tree is O(3^n) (p. 726).

### 19.6 Example to Illustrate Cost-Based Query Optimization

- Query Q2 with tree Figure 19.1(a) as output of heuristic optimization (projections not pushed down) and statistics from Figure 19.6 (pp. 726–727).
- Four left-deep join orders without Cartesian products are considered; join order (1) PROJECT ⋈ DEPARTMENT ⋈ EMPLOYEE is costed in detail, the others are left to the reader (pp. 726–728). Details in Highlights.

### 19.7 Additional Issues Related to Query Optimization

#### 19.7.1 Displaying the System's Query Execution Plan

- Most RDBMSs show the chosen plan with some form of `EXPLAIN <query>` (p. 729):
  - Oracle: `EXPLAIN PLAN FOR <SQL query>`; output into PLAN_TABLE; scripts UTLXPLS.SQL / UTLXPLP.SQL for serial/parallel plans.
  - IBM DB2: `EXPLAIN PLAN SELECTION [options] FOR <SQL-query>`; no plan table, explain tables are loaded.
  - SQL Server: `SET SHOWPLAN_TEXT ON`, `SET SHOWPLAN_XML ON`, `SET SHOWPLAN_ALL ON`.
  - PostgreSQL: `EXPLAIN [options] <query>` with ANALYZE, VERBOSE, COSTS, BUFFERS, TIMING, etc.

#### 19.7.2 Size Estimation of Other Operations

- Projection: SQL multiset result has |R| tuples; with DISTINCT, size of π_A(R) is NDV(A, R) (p. 729).
- Set operations on selections of the same relation become conjunction/disjunction/negation: `σ_{c1}(R) ∩ σ_{c2}(R) = σ_{c1 AND c2}(R)`, `σ_{c1}(R) ∪ σ_{c2}(R) = σ_{c1 OR c2}(R)`. Otherwise, upper bound of |r ∩ s| is min(|r|, |s|) and of |r ∪ s| is |r| + |s| (p. 730).
- Aggregation: `_Gℑ_{f(A)}(R)` has NDV(G, R) tuples (p. 730).
- Outer join: |R LEFT OUTER JOIN S| = |R ⋈ S| + |R anti-join S|; full outer join adds |S anti-join R| as well (p. 730).

#### 19.7.3 Plan Caching

- For parametric users running the same query with different constants, the best plan is computed once, cached, and reused (plan caching) (p. 730).
- Parametric query optimization produces several plans for different possible parameter value sets, all cached; at run time the cheapest applicable plan is used (p. 730).

#### 19.7.4 Top-k Results Optimization

- When only the top-k results by some order are wanted (LIMIT K clause or hints), producing the full result and sorting is naive. Strategies include generating results in sorted order and stopping after K tuples, or adding selection conditions based on the estimated highest value (p. 730).

### 19.8 An Example of Query Optimization in Data Warehouses

- Star schema: a large fact table referencing several small dimension tables. Star queries join the fact table with filtered dimensions, group on dimension columns and aggregate fact measures (QSTAR) (p. 731).
- Goal of star-transformation optimization: access only the reduced set of fact rows and avoid a full scan. Both variants are chosen by comparing costs of original and transformed queries (pp. 731–732).
- Classic star transformation: filter each dimension, take the Cartesian product of the filtered dimensions (they generally have no join predicates among them), then join with the fact table using B-tree indexes on its joining keys (p. 732).
- Bitmap index star transformation: requires bitmap indexes on the fact table's join keys. QSTAR becomes Q2STAR with `F.Fk_i IN (SELECT D_i.Pk FROM DIM_i WHERE …)` predicates (p. 732).
- Steps: retrieve bitmaps per key value from the dimension subquery; OR the bitmaps within a subquery; AND the merged bitmaps across subqueries; generate tuple-ids; fetch fact rows directly (p. 733).
- Joining back: dimension tables may need to be joined back to the fact rows. This is avoided when the subquery column is unique and the dimension's columns are not in SELECT/GROUP BY, as for DIM3 in Q2STAR (p. 733).

### 19.9 Overview of Query Optimization in Oracle

#### 19.9.1 Physical Optimizer

- Cost based since Oracle 7.1; scope is a single query block. It examines access paths, operator algorithms, join orders, join methods, parallel distribution methods, and picks the lowest estimated cost (p. 733).
- Cost is a relative number proportional to expected elapsed time, based on object statistics, estimated I/O and CPU usage, and memory. The goal is the best trade-off between lowest run time and least resource use (pp. 733–734).

#### 19.9.2 Global Query Optimizer

- Oracle integrates logical transformation and physical optimization into a global query optimizer for the entire query tree (Figure 19.7: parser, heuristic-based transformation, cost-based transformation, physical optimization, execution) (p. 734).
- The cost-based query transformation (CBQT) framework (Oracle 10g) copies and transforms the statement, costs each variant with the physical optimizer, and applies the transformations that yield an optimal plan, with strategies against combinatorial explosion (p. 734).
- Transformations include group-by and distinct subquery merging, subquery unnesting, predicate move-around, common subexpression elimination, join predicate push down, OR expansion, subquery coalescing, join factorization, subquery removal through window function, star transformation, group-by placement, and bushy join trees (p. 735).

#### 19.9.3 Adaptive Optimization

- A feedback loop from execution to the physical optimizer. Example: an index nested-loop join chosen from an estimated cardinality can be switched dynamically to hash join when actual cardinality diverges significantly (p. 735).
- Plan quality depends mainly on the accuracy of statistics and the sophistication of the cost model (p. 735).

#### 19.9.4 Array Processing

- Oracle extends SQL with a computation clause that treats a table as a multidimensional array with formulas, replacing multiple joins and UNIONs and giving more room for optimization (pp. 735–736).

#### 19.9.5 Hints

- Hints (query annotations, directives) embedded in SQL let developers override optimizer decisions caused by cost or cardinality mis-estimation (p. 736).
- Example: Sex has 2 values; without a histogram the optimizer assumes 50/50 and probably ignores the index. If only 100 of 10,000 employees are male, a hint for `Sex = 'M'` makes it use the index (p. 736).
- Hints can set the access path, join order, join method, and enable/disable a transformation (p. 736).

#### 19.9.6 Outlines

- Outlines preserve execution plans as a collection of hints; every statement automatically generates one. Used for plan stability, what-if analysis and performance experiments (p. 736).

#### 19.9.7 SQL Plan Management

- SPM (Oracle 11g) keeps old plans as stored outlines and only allows a new plan if it is verifiably better, preventing regressions from new statistics, parameters, software updates, etc. (pp. 736–737).

### 19.10 Semantic Query Optimization

- Uses schema constraints (unique attributes, more complex constraints) to rewrite a query into a more efficient one; can be combined with the other techniques (p. 737).
- Example 1: employees earning more than their supervisor. If a constraint says no employee earns more than the direct supervisor, the result is known to be empty and the query need not run (p. 737).
- Searching many constraints for applicable ones can itself be time-consuming (p. 737).
- Example 2: a join of EMPLOYEE and DEPARTMENT retrieving only EMPLOYEE attributes. Because EMPLOYEE.Dno is a foreign key to DEPARTMENT.Dnumber, DEPARTMENT can be removed and `EMPLOYEE.Dno IS NOT NULL` added (pp. 737–738).
- Active rules and metadata are gradually bringing these techniques into DBMSs (p. 738).

### 19.11 Summary

- Recap: query trees/graphs and heuristic rewriting (19.1); evaluation plans, pipelining vs materialization, subquery and view transformations, materialized views (19.2); cost-based optimization with catalog statistics and histograms (19.3); cost functions for selection and join with examples (19.4–19.6); plan display, size estimation, plan caching, top-k (19.7); star schema queries (19.8); Oracle (19.9); semantic optimization (19.10) (pp. 738–739).

## Key terms

| Term | Meaning |
|---|---|
| Query optimizer | DBMS component that selects the best available strategy for executing a query, not necessarily the absolute optimum (p. 691) |
| Query tree | Tree for an extended algebra expression: relations as leaves, operations as internal nodes, executed bottom-up (p. 692) |
| Query graph | Neutral representation of a relational calculus expression: relation and constant nodes, condition edges, no execution order; one graph per query (p. 694) |
| Canonical (initial) query tree | Tree produced directly from SELECT-FROM-WHERE: × of FROM relations, then σ of WHERE, then π of SELECT list; never executed (pp. 694–695) |
| Heuristic optimization | Rewriting the query tree with equivalence rules guided by heuristics such as reducing intermediate result sizes first (pp. 692, 701) |
| Cost-based optimization | Estimating the cost of alternative strategies with cost functions and choosing the lowest estimate; from System R (p. 710) |
| Equivalence (transformation) rules | Rules that turn an algebra expression into an equivalent one producing the same result (pp. 697–699) |
| Selection pushdown | Moving σ operations as far down the tree as their attributes allow (book: "moving SELECT operations down the query tree") (pp. 695, 700) |
| Join ordering | Choosing the order in which the relations of an n-way join are joined; n! orders for n relations (pp. 721–722) |
| Left-deep tree | Join tree in which the right child of every non-leaf node is a base relation; pipelining-friendly (p. 722) |
| Right-deep tree | Join tree in which the left child of every internal node is a base relation (p. 722) |
| Bushy tree | Join tree in which either child of an internal node may be an internal node (p. 722) |
| r, b, bfr | Number of records, number of blocks, blocking factor (records per block) of a file (p. 712) |
| x, b_I1 | Number of levels of a multilevel index; number of first-level index blocks (p. 712) |
| NDV(A, R) | Number of distinct values of attribute A in relation R (p. 712) |
| Selectivity sl | Fraction of records satisfying an equality condition on an attribute; 1/NDV under uniformity (pp. 712, 716) |
| Selection cardinality s | Average number of records satisfying an equality condition: s = sl · r (p. 712) |
| Histogram | Catalog structure storing value distribution in buckets; equi-width or equi-height (p. 713) |
| Join selectivity js | \|R ⋈_c S\| / (\|R\| · \|S\|), between 0 and 1 (p. 717) |
| Join cardinality jc | Estimated join result size: jc = js · \|R\| · \|S\| (p. 718) |
| Cost components | Access (disk I/O), disk storage, computation (CPU), memory usage, communication costs (p. 711) |
| Materialized vs pipelined evaluation | Storing each intermediate result as a temporary relation vs forwarding tuples directly to the next operation (pp. 701–702) |
| Physical optimization | Choosing a concrete algorithm for each logical operation; bottom-up in commercial systems (p. 724) |
| Dynamic programming | Optimization technique solving each subproblem once; used for join ordering in System R (pp. 725–726) |
| Interesting join (sort) order | Result order useful for a later sort-merge join, GROUP BY or final sort; kept per subset in dynamic programming (p. 726) |
| Unnesting (decorrelation) | Converting a nested subquery and its outer query into one block, using join, semi-join or anti-join (pp. 703–704) |
| View (subquery) merging | Merging tables of an inline or predefined view into the outer query block to enlarge the plan space (pp. 704–705) |
| Star transformation | Rewriting star-schema queries so only relevant fact rows are accessed, classic or bitmap-index based (pp. 731–733) |
| Materialized view | Stored result of a view's defining query, kept current by incremental view maintenance (pp. 707–708) |
| Semantic query optimization | Using schema constraints to rewrite or short-circuit a query (p. 737) |
| Adaptive optimization | Oracle feedback loop from execution to optimizer that can change a plan at run time (p. 735) |
| Oracle optimizer | Cost-based physical optimizer plus global optimizer with CBQT framework, hints, outlines and SPM (pp. 733–737) |

## Highlights — must know

### Query trees vs query graphs, and the canonical tree

- A query tree fixes an order of execution; a query graph does not, and there is exactly one graph per query. Optimizers prefer trees because they must express the order of operations (p. 694).
- Q2 as algebra (p. 693):

```text
π_{Pnumber, Dnum, Lname, Address, Bdate}(
    ((σ_{Plocation='Stafford'}(PROJECT)) ⋈_{Dnum=Dnumber} DEPARTMENT)
        ⋈_{Mgr_ssn=Ssn} EMPLOYEE )
```

- The canonical tree for an SQL SELECT-PROJECT-JOIN query: apply × to the FROM relations, then σ with the whole WHERE condition, then π with the SELECT attributes (pp. 694–695).

```text
π_{P.Pnumber, P.Dnum, E.Lname, E.Address, E.Bdate}
  σ_{P.Dnum=D.Dnumber AND D.Mgr_ssn=E.Ssn AND P.Plocation='Stafford'}
    ((P × D) × E)          -- Figure 19.1(b), p. 693
```

### General transformation rules (pp. 698–699)

| # | Rule | Statement |
|---|---|---|
| 1 | Cascade of σ | `σ_{c1 AND c2 AND … AND cn}(R) ≡ σ_{c1}(σ_{c2}(…(σ_{cn}(R))…))` |
| 2 | Commutativity of σ | `σ_{c1}(σ_{c2}(R)) ≡ σ_{c2}(σ_{c1}(R))` |
| 3 | Cascade of π | `π_{List1}(π_{List2}(…(π_{Listn}(R))…)) ≡ π_{List1}(R)` (all but the last can be ignored) |
| 4 | Commuting σ with π | If c involves only A1…An of the projection list: `π_{A1…An}(σ_c(R)) ≡ σ_c(π_{A1…An}(R))` |
| 5 | Commutativity of ⋈ and × | `R ⋈_c S ≡ S ⋈_c R`; `R × S ≡ S × R` (attribute order does not matter) |
| 6 | Commuting σ with ⋈ (or ×) | If c involves only R: `σ_c(R ⋈ S) ≡ (σ_c(R)) ⋈ S`. If c = c1 AND c2 with c1 on R and c2 on S: `σ_c(R ⋈ S) ≡ (σ_{c1}(R)) ⋈ (σ_{c2}(S))` |
| 7 | Commuting π with ⋈ (or ×) | L = {A1…An (of R), B1…Bm (of S)}; if c uses only attributes in L: `π_L(R ⋈_c S) ≡ (π_{A1…An}(R)) ⋈_c (π_{B1…Bm}(S))`. If c needs extra attributes An+1…An+k, Bm+1…Bm+p, add them and apply a final π_L. For × it always applies |
| 8 | Commutativity of set operations | ∪ and ∩ are commutative; − is not |
| 9 | Associativity of ⋈, ×, ∪, ∩ | `(R θ S) θ T ≡ R θ (S θ T)` with the same θ throughout |
| 10 | Commuting σ with set operations | For θ ∈ {∪, ∩, −}: `σ_c(R θ S) ≡ (σ_c(R)) θ (σ_c(S))` |
| 11 | π commutes with ∪ | `π_L(R ∪ S) ≡ (π_L(R)) ∪ (π_L(S))` |
| 12 | Converting (σ, ×) into ⋈ | If c is a join condition: `σ_c(R × S) ≡ R ⋈_c S` |
| 13 | Pushing σ with set difference | `σ_c(R − S) = σ_c(R) − σ_c(S)`, or to one relation only: `σ_c(R − S) = σ_c(R) − S` |
| 14 | Pushing σ to one argument of ∩ | If all attributes of c are from R: `σ_c(R ∩ S) = σ_c(R) ∩ S` |
| 15 | Trivial transformations | If S is empty, `R ∪ S = R`; if c is true for all of R, `σ_c(R) = R` |

Conditions can also be rewritten with De Morgan's laws (p. 699):

```text
NOT (c1 AND c2) ≡ (NOT c1) OR (NOT c2)
NOT (c1 OR c2)  ≡ (NOT c1) AND (NOT c2)
```

### Heuristic algebraic optimization algorithm (pp. 700–701)

1. Using Rule 1, break up SELECTs with conjunctive conditions into a cascade of SELECTs, for more freedom in moving them down different branches.
2. Using Rules 2, 4, 6, 10, 13, 14, move each SELECT as far down the tree as its attributes allow. A one-table condition (selection) goes all the way to that leaf; a two-table condition (join condition) goes to just after the two tables are combined.
3. Using Rules 5 and 9, rearrange the leaf nodes: first place the relations with the most restrictive SELECTs so they execute first (fewest tuples, smallest absolute size, or, more practically, smallest selectivity from the catalog); second, make sure the leaf order does not cause Cartesian products.
4. Using Rule 12, combine a CARTESIAN PRODUCT with a following SELECT into a JOIN when the condition is a join condition.
5. Using Rules 3, 4, 7, 11, break down and move projection lists down the tree as far as possible, creating new PROJECTs; keep only attributes needed in the result and in subsequent operations.
6. Identify subtrees that represent groups of operations that can be executed by a single algorithm.

A Cartesian product is acceptable in some cases, for example when each relation has a single tuple after a selection on a key (p. 700, footnote 5).

Summary heuristic (p. 701): apply first the operations that reduce the size of intermediate results. Do σ early to cut tuples and π early to cut attributes, by moving them down the tree; execute the most restrictive σ and ⋈ before similar operations, by reordering leaves while avoiding Cartesian products.

### Worked example: EMPLOYEE / WORKS_ON / PROJECT (pp. 695–697, 701)

Query Q: "Find the last names of employees born after 1957 who work on a project named 'Aquarius'."

```sql
SELECT E.Lname
FROM   EMPLOYEE E, WORKS_ON W, PROJECT P
WHERE  P.Pname='Aquarius' AND P.Pnumber=W.Pno AND E.Essn=W.Ssn
       AND E.Bdate > '1957-12-31';
```

(The book writes the EMPLOYEE/WORKS_ON condition as `Essn=Ssn`.)

| Figure | Algorithm step | Change |
|---|---|---|
| 19.2(a) | — | Canonical tree: π over one σ over (EMPLOYEE × WORKS_ON) × PROJECT |
| 19.2(b) | Steps 1–2 | Selections moved down: σ_Bdate onto EMPLOYEE, σ_Pname onto PROJECT, join conditions placed just above their × |
| 19.2(c) | Step 3 | EMPLOYEE and PROJECT swapped so the more restrictive σ_{Pname='Aquarius'} runs first (it retrieves a single record) |
| 19.2(d) | Step 4 | Each × followed by a join condition replaced by ⋈ |
| 19.2(e) | Step 5 | π operations pushed down to keep only needed attributes |
| — | Step 6 | Subtree rooted at π_Essn grouped into one algorithm, its result feeding the rest |

The selections reduce tuples (rows); the projections reduce attributes (columns) of intermediate relations (p. 695).

### Cost components, catalog information, selectivity and cardinality

- Cost components (p. 711): access cost to secondary storage, disk storage cost, computation cost, memory usage cost, communication cost. Simple cost functions count only block transfers (p. 712).
- Catalog parameters (p. 712): r, R (record size), b, bfr, primary file organization, indexes and their attributes, x, b_I1, NDV(A, R), sl.
- Estimates used throughout (pp. 712, 714, 716):

```text
s  = sl · r                          selection cardinality
equality on a key attribute:         s = 1            (sl = 1/r)
equality on a nonkey attribute A:    sl = 1 / NDV(A, R),  s = r / NDV(A, R)
range condition (>, ≥, <, ≤):        default assumption: about half the records qualify;
                                     better: compute s from a histogram, or from
                                     uniform distribution between low and high values
```

- Join selectivity and cardinality (pp. 717–718):

```text
js = |R ⋈_c S| / |R × S| = |R ⋈_c S| / (|R| · |S|),      0 ≤ js ≤ 1
no join condition:   js = 1 (join = Cartesian product);   no matching tuples: js = 0
R.A = S.B, A key of R:  |R ⋈ S| ≤ |S|, js ≤ 1/|R|
     B foreign key of S referencing A, NOT NULL:  js = 1/|R|, result has |S| records
R.A = S.B, B key of S:  |R ⋈ S| ≤ |R|, js ≤ 1/|S|
simple formula:      js = 1 / max(NDV(A, R), NDV(B, S))
join cardinality:    jc = |R ⋈_c S| = js · |R| · |S|
```

- Histograms (p. 713): without them assume uniform distribution; equi-height buckets are considered better than equi-width; more buckets is always useful.

### Cost functions for SELECT (pp. 714–715)

Notation: C_Si cost in block accesses; r, b, bfr; sl_A, s_A = sl_A · r; x_A; b_I1A; NDV(A, X).

```text
S1  Linear search             C_S1a = b
                              C_S1b = b/2 (equality on key, record found); b if not found
S2  Binary search             C_S2  = log2 b + ⌈s/bfr⌉ − 1   (= log2 b on a key, s = 1)
S3a Primary index, 1 record   C_S3a = x + 1
S3b Hash key, 1 record        C_S3b = 1 (static or linear hashing); 2 (extendible hashing)
S4  Ordering index, range     C_S4  = x + b/2                (about half the records)
S5  Clustering index, equal.  C_S5  = x + ⌈s/bfr⌉
S6  Secondary B+-tree index   key, equality:      x + 1
                              nonkey, equality:   C_S6a = x + 1 + s   (worst case)
                              range:              C_S6b = x + b_I1/2 + r/2
S7  Conjunctive selection     S1, or one of S2–S6 for one condition, check the rest in
                              memory buffers; or intersect record-pointer sets of indexes
S8  Composite index           as S3a, S5 or S6a depending on index type
S9  Bitmap index              bit vectors of r bits (r/8 bytes); s blocks for s records
S10 Functional index          like S6, index on a function of several attributes
```

C_S6b "can be very costly"; the r/2 factor can be refined with a histogram (p. 715).

### Example: cost-based choice of selection method (pp. 716–717)

EMPLOYEE: r_E = 10,000, b_E = 2,000, bfr_E = 5. Access paths:

| Index | Type | Statistics |
|---|---|---|
| Salary | clustering | x = 3, s = 20, sl = 0.002 |
| Ssn | secondary, key | x = 4, s = 1, sl = 0.0001 |
| Dno | secondary, nonkey | x = 2, b_I1 = 4, NDV = 125, sl = 0.008, s = 80 |
| Sex | secondary | x = 1, NDV = 2, s = 5,000 |

| Operation | Alternatives (cost) | Chosen |
|---|---|---|
| OP1 `σ_{Ssn='123456789'}(EMPLOYEE)` | S1b = 1,000; S6a = x + 1 = 5 | S6a (5) |
| OP2 `σ_{Dno>5}(EMPLOYEE)` | S1a = 2,000; S6b = 2 + 4/2 + 10,000/2 = 5,004 | Linear search (2,000) |
| OP3 `σ_{Dno=5}(EMPLOYEE)` | S1a = 2,000; S6a = 2 + 80 = 82 | S6a (82) |
| OP4 `σ_{Dno=5 AND Salary>30000 AND Sex='F'}(EMPLOYEE)` | S1a = 2,000; Dno first: 82; Salary first: S4 = 3 + 2,000/2 = 1,003; Sex first: 1 + 5,000 = 5,001 | Index on Dno (82), then check Salary and Sex in memory |

Note that for OP2 the index is worse than a full scan (p. 717).

### Cost functions for JOIN (pp. 718–719)

Join `R ⋈_{A=B} S`, R has b_R blocks, S has b_S blocks, result blocking factor bfr_RS.

```text
Result write cost W = (js · |R| · |S|) / bfr_RS

J1  Nested-loop (R outer, 3 buffers)   C_J1  = b_R + (b_R · b_S) + W
    with n_B buffers                   C_J1  = b_R + (⌈b_R / (n_B − 2)⌉ · b_S) + W
J2  Index-based nested-loop (index on B of S, levels x_B)
    secondary index                    C_J2a = b_R + (|R| · (x_B + 1 + s_B)) + W
    clustering index                   C_J2b = b_R + (|R| · (x_B + (s_B / bfr_B))) + W
    primary index                      C_J2c = b_R + (|R| · (x_B + 1)) + W
    hash key on B                      C_J2d = b_R + (|R| · h) + W
        h ≈ 1 (static/linear), 2 (extendible); typically 1.2–1.5 in practice
J3  Sort-merge (files already sorted)  C_J3a = b_R + b_S + W   (+ sorting cost if needed)
J4  Partition-hash join                C_J4  = 3 · (b_R + b_S) + W
```

### Example: cost-based choice of join method (pp. 720–721)

OP6: `EMPLOYEE ⋈_{Dno=Dnumber} DEPARTMENT`. DEPARTMENT: r_D = 125, b_D = 13, primary index on Dnumber with x = 1; js_OP6 = 1/|DEPARTMENT| = 1/125 (Dnumber is a key; equals 1/max(125, 125)); bfr_ED = 4, so W = ((1/125) · 10,000 · 125) / 4 = 2,500.

| # | Method | Computation | Cost |
|---|---|---|---|
| 1 | J1, EMPLOYEE outer | 2,000 + (2,000 · 13) + 2,500 | 30,500 |
| 2 | J1, DEPARTMENT outer | 13 + (13 · 2,000) + 2,500 | 28,513 |
| 3 | J2c, EMPLOYEE outer (primary index on Dnumber) | 2,000 + (10,000 · 2) + 2,500 | 24,500 |
| 4 | J2a, DEPARTMENT outer (secondary index on Dno) | 13 + (125 · (2 + 80)) + 2,500 | 12,763 |
| 5 | J4 partition-hash | 3 · (13 + 2,000) + 2,500 | 8,539 (chosen) |

Buffers matter: with 15 or more buffers, case 2 holds all of DEPARTMENT in memory and costs b_E + b_D + W = 4,513; with n_B = 10, case 2 costs 13 + (⌈13/8⌉ · 2,000) + 2,500 = 6,513, better than case 4 (p. 721).

### Join ordering: left-deep trees and dynamic programming (pp. 721–726)

- n relations give n! join orders. Optimizers usually consider only left-deep trees: they have one shape, are amenable to pipelining, and expose the access paths of the base relation in each join (pp. 722–723).

Table 19.1 (p. 722):

| N | Left-deep trees N! | Bushy shapes S(N) | Bushy trees (2N − 2)!/(N − 1)! |
|---|---|---|---|
| 2 | 2 | 1 | 2 |
| 3 | 6 | 2 | 12 |
| 4 | 24 | 5 | 120 |
| 5 | 120 | 14 | 1,680 |
| 6 | 720 | 42 | 30,240 |
| 7 | 5,040 | 132 | 665,280 |

Dynamic programming example for a 5-way join r1 ⋈ r2 ⋈ r3 ⋈ r4 ⋈ r5 (pp. 725–726):

```text
r1 ⋈ r2 ⋈ r3 ⋈ r4 ⋈ r5 = (r1 ⋈ r2 ⋈ r3) ⋈ r4 ⋈ r5
step 1: evaluate the 3! = 6 left-deep options for temp1 = (r1 ⋈ r2 ⋈ r3); keep the best
step 2: evaluate the 6 options for (temp1 ⋈ r4 ⋈ r5) using that best temp1
exhaustive combination: 6 · 6 = 36;   DP: 6 + 6 = 12;   all left-deep trees: 5! = 120
```

- The chosen temp1 plan is not revisited, which makes this "a sort of greedy optimization" (p. 726).
- Interesting join orders: a result order useful for a later sort-merge join; System R also counted grouping attributes of a later GROUP BY and a sort order at the root. For temp1, the interesting orders match the join attributes needed for r4 or r5 (p. 726).
- The extended algorithm keeps the best plan per subset and interesting order: 2^n subsets (32 for n = 5, 1,024 for n = 10), complexity O(3^n) (p. 726).

### Worked example of cost-based optimization for Q2 (pp. 726–728)

Statistics (Figure 19.6): PROJECT 2,000 rows in 100 blocks, Plocation NDV 200; DEPARTMENT 50 rows in 5 blocks, no index; EMPLOYEE 10,000 rows in 2,000 blocks; index PROJ_PLOC nonunique (Blevel 1, 200 distinct keys); EMP_SSN unique (Blevel 1, 10,000 keys). Blevel excludes the leaf level, so x = 2.

Left-deep join orders without Cartesian products (pp. 726–727):

```text
1. PROJECT    ⋈ DEPARTMENT ⋈ EMPLOYEE
2. DEPARTMENT ⋈ PROJECT    ⋈ EMPLOYEE
3. DEPARTMENT ⋈ EMPLOYEE   ⋈ PROJECT
4. EMPLOYEE   ⋈ DEPARTMENT ⋈ PROJECT
```

Costing join order (1), materialized approach (pp. 727–728):

1. σ_{Plocation='Stafford'}(PROJECT): selectivity = 1/Num_distinct = 1/200, so 2,000/200 = 10 records. Index PROJ_PLOC: 2 index + 10 data blocks = 12; table scan = 100. Index chosen.
2. TEMP1: bfr = 2,000/100 = 20 rows/block, so the 10 rows fit in 1 block.
3. TEMP1 ⋈ DEPARTMENT by nested loop with TEMP1 outer: TEMP1 fits in buffers, so read DEPARTMENT's 5 blocks once: 6 block accesses, plus writing TEMP2. Dnumber is a key, so TEMP2 has 10 rows; at 5 rows/block it occupies 2 blocks.
4. TEMP2 ⋈ EMPLOYEE by single-loop join probing EMP_SSN with each Mgr_ssn: x + 1 = 3 accesses per lookup, 10 lookups = 30, plus 2 blocks of TEMP2 = 32.
5. Final projection pipelined, no extra block accesses. The total for order (1) is the sum of these costs; the other three orders are estimated similarly and the cheapest chosen.

### Semantic query optimization and query transformations in practice

- Semantic optimization uses constraints: a "no employee earns more than the supervisor" constraint makes the query's result empty without execution; a foreign key lets the optimizer drop DEPARTMENT from a join and add `Dno IS NOT NULL` (pp. 737–738).
- Unnesting: correlated EXISTS → join; IN/ANY → single block; IN with possible duplicates → semi-join; NOT IN → anti-join (pp. 703–704).
- View merging enlarges the join-order space and enables index-based joins; GROUP-BY view merging is decided by cost (pp. 705–706).
- Star transformation (classic or bitmap) avoids full fact-table scans; chosen by cost (pp. 731–733).
- Materialized views avoid recomputation and are kept current incrementally (pp. 707–710).
- Oracle's CBQT framework applies many such transformations by costing transformed copies of the query (p. 734).

## Illustrations

Figure 19.2(a), canonical tree for Q (p. 696):

```text
                     π Lname
                        |
   σ Pname='Aquarius' AND Pnumber=Pno AND Essn=Ssn AND Bdate>'1957-12-31'
                        |
                        ×
                      /   \
                     ×     PROJECT
                   /   \
           EMPLOYEE     WORKS_ON
```

Figure 19.2(c), after moving selections down and applying the most restrictive selection first (p. 696):

```text
                      π Lname
                         |
                   σ Essn=Ssn
                         |
                         ×
                      /     \
             σ Pnumber=Pno   σ Bdate>'1957-12-31'
                   |                |
                   ×             EMPLOYEE
                 /   \
  σ Pname='Aquarius'  WORKS_ON
          |
       PROJECT
```

Figure 19.2(e), final tree after replacing × + σ by ⋈ and pushing projections down (p. 697):

```text
                           π Lname
                              |
                        ⋈ Essn=Ssn
                       /           \
                 π Essn             π Ssn, Lname
                    |                   |
             ⋈ Pnumber=Pno       σ Bdate>'1957-12-31'
              /          \              |
       π Pnumber      π Essn, Pno    EMPLOYEE
           |               |
  σ Pname='Aquarius'    WORKS_ON
           |
        PROJECT
```

Join tree shapes for four relations (after Figure 19.5, p. 723):

```text
 (a) Left-deep                (b) Right-deep              (c) Bushy

            ⋈                     ⋈                           ⋈
           / \                   / \                        /    \
          ⋈   R4               R1   ⋈                      ⋈      ⋈
         / \                       / \                    / \    / \
        ⋈   R3                   R2   ⋈                  R1  R2 R3  R4
       / \                           / \
      R1  R2                        R3  R4

 right child always a        left child always a       either child may be
 base relation               base relation             an internal node
```

## Common pitfalls

- Thinking the optimizer finds the optimal plan. It finds the best plan among those it considers, using estimates; "optimization" is a misnomer (pp. 691, 710).
- Executing or costing the canonical tree as if it were a real plan. It exists only as a starting point; its Cartesian products make it hopeless (p. 695).
- Pushing a join condition all the way to a leaf. Only single-table conditions go to the leaf; a two-table condition goes just above the point where the two tables are combined (p. 700).
- Reordering leaves only by restrictiveness and creating a Cartesian product between unrelated relations. Step 3 must also avoid Cartesian products, except when each side has a single tuple (p. 700).
- Assuming an index is always cheaper. For OP2 (`Dno > 5` on a nonkey secondary index) the index costs 5,004 versus 2,000 for a linear scan (p. 717).
- Forgetting the cost of writing the join result, `(js · |R| · |S|) / bfr_RS`, or ignoring the number of buffers; nested-loop cost drops from 28,513 to 4,513 when the outer relation fits in memory (pp. 718, 721).
- Unnesting an IN subquery into an inner join when the inner side can have duplicate matches. This changes the result; a semi-join is needed (p. 704).
- Trusting the uniform-distribution assumption on skewed attributes such as Sex; histograms or hints are needed (pp. 713, 736).

## Self-check

1. What does the canonical query tree for an SQL SELECT-FROM-WHERE query look like, and why is it never executed?
2. Which transformation rule lets the optimizer replace a × followed by σ with a ⋈, and in which algorithm step is it used?
3. List the six steps of the heuristic algebraic optimization algorithm.
4. EMPLOYEE has r = 10,000 and NDV(Dno) = 125. What are sl and s for `Dno = 5`, and what is the S6a cost with x = 2 as computed in the book?
5. Give the formula for join selectivity and the simple estimate for an equi-join R.A = S.B.
6. For OP6, which join method wins and at what estimated cost? Why does the result-write term equal 2,500?
7. Why do optimizers prefer left-deep join trees, and how many left-deep and bushy trees exist for 5 relations?
8. How does semantic query optimization simplify a query that joins EMPLOYEE and DEPARTMENT but only uses EMPLOYEE attributes?

<details><summary>Answers</summary>

1. × of all FROM relations, then one σ with the WHERE condition, then π on the SELECT attributes. The Cartesian products are huge (10 million tuples of 300 bytes in the PROJECT/DEPARTMENT/EMPLOYEE example), so it is only a starting point for transformation (pp. 694–695).
2. Rule 12: `σ_c(R × S) ≡ R ⋈_c S` when c is a join condition; used in step 4 (pp. 699–700).
3. (1) Break up conjunctive selections (Rule 1); (2) move selections down; (3) reorder leaves so the most restrictive selections run first while avoiding Cartesian products; (4) combine × and σ into ⋈; (5) move projections down; (6) identify subtrees executable by a single algorithm (pp. 700–701).
4. sl = 1/125 = 0.008, s = 10,000/125 = 80. The book computes C_S6a as x + s = 2 + 80 = 82, versus 2,000 for a linear scan (pp. 716–717).
5. `js = |R ⋈_c S| / (|R| · |S|)`, with 0 ≤ js ≤ 1; simple estimate `js = 1 / max(NDV(A, R), NDV(B, S))`, and jc = js · |R| · |S| (pp. 717–718).
6. Partition-hash join J4: 3 · (13 + 2,000) + 2,500 = 8,539. The join produces (1/125) · 10,000 · 125 = 10,000 tuples, written at 4 per block = 2,500 blocks (pp. 720–721).
7. They have one shape, keep the search space at n! instead of (2n − 2)!/(n − 1)!, allow fully pipelined plans, and expose the base relation's access paths in each join. For 5 relations: 120 left-deep, 1,680 bushy (pp. 722–725).
8. Because EMPLOYEE.Dno is a foreign key referencing DEPARTMENT.Dnumber, DEPARTMENT is removed and the condition `EMPLOYEE.Dno IS NOT NULL` is added (p. 738).

</details>
