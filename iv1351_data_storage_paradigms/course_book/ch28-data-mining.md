# Chapter 28 — Data Mining Concepts

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 11: Advanced Database Models, Systems, and Applications · pp. 1069–1100
> **IV1351 relevance:** Outside the core IV1351 syllabus; context for the data-analytics part of the course overview.

## At a glance

- Data mining is the discovery of new information, as patterns or rules, from vast amounts of data; it must run efficiently on large files and databases and is popularly called business intelligence or data analytics (p. 1069).
- Data mining is one phase of the wider knowledge discovery in databases (KDD) process: selection, cleansing, enrichment, transformation/encoding, mining, reporting/display (p. 1070).
- The chapter goes deep on three techniques: association rules (Apriori, sampling, FP-growth, partition), classification (decision-tree induction with information gain) and clustering (k-means, BIRCH).
- Other approaches are surveyed briefly: sequential patterns, time-series patterns, regression, neural networks, genetic algorithms (pp. 1091–1093).
- It closes with application areas (marketing, finance, manufacturing, healthcare) and a survey of commercial tools, most of which access data through ODBC (pp. 1094–1096).

## Section by section

### 28.1 Overview of Data Mining Technology

#### 28.1.1 Data Mining versus Data Warehousing
- A data warehouse supports decision making with data; data mining can be used with it for certain types of decisions, and can also be applied to operational databases of individual transactions (p. 1070).
- Mining is more efficient if the warehouse holds aggregated or summarized data.
- Mining extracts new patterns that cannot be found by merely querying the warehouse, so mining applications should be considered early, during warehouse design.
- For terabyte/petabyte databases, successful mining depends first on building a data warehouse.

#### 28.1.2 Data Mining as a Part of the Knowledge Discovery Process
- KDD has six phases: data selection, data cleansing, enrichment, data transformation or encoding, data mining, and reporting and display (p. 1070).
- Running example: a specialty consumer-goods retailer's transactions (customer name, zip code, phone, purchase date, item code, price, quantity, total).
  - Selection: pick items/categories or stores in a region.
  - Cleansing: correct invalid zip codes, drop records with incorrect phone prefixes.
  - Enrichment: buy extra data (age, income, credit rating) and append to each record.
  - Transformation/encoding: reduce data, e.g. group item codes into product categories, zip codes into regions, incomes into ranges (p. 1071).
- If mining runs on an existing warehouse, cleaning has normally been done already by ETL.
- Possible results: association rules, sequential patterns, classification trees. Results can be reported as listings, graphics, summary tables, visualizations.

#### 28.1.3 Goals of Data Mining and Knowledge Discovery
- Prediction: how attributes will behave in the future (purchases under discounts, sales volume, seismic patterns predicting earthquakes) (p. 1071).
- Identification: detect the existence of an item, event or activity (intruders, genes in DNA sequences); authentication is a form of identification (p. 1072).
- Classification: partition data into classes (e.g. discount-seeking, rushed, loyal, brand-attached, infrequent shoppers); domain categories can also decompose the mining problem.
- Optimization: optimize use of limited resources and maximize outputs under constraints, like an operations-research objective function.
- No sharp line separates data mining from statistics, constrained optimization and machine learning.

#### 28.1.4 Types of Knowledge Discovered during Data Mining
- Knowledge is inductive or deductive; data mining addresses inductive knowledge (new rules and patterns from data), while deductive knowledge applies prespecified logical rules (p. 1072).
- Representations: unstructured (rules, propositional logic) or structured (decision trees, semantic networks, neural networks, class/frame hierarchies).
- Kinds of knowledge discovered (pp. 1072–1073):
  - Association rules (handbag => shoes).
  - Classification hierarchies (credit-worthiness ranges, store-location desirability, mutual-fund classes).
  - Sequential patterns (bypass surgery, then high blood urea, then likely kidney failure).
  - Patterns within time series (two stocks with the same closing-price pattern in 2014).
  - Clustering (segment a population into sets of similar elements).
- Most applications need a combination of these types.

### 28.2 Association Rules

#### 28.2.1 Market-Basket Model, Support, and Confidence
- The database is a set of transactions, each a set of items; a market basket is the items bought in one supermarket visit (p. 1073).
- Rule form `X => Y` (LHS => RHS) with disjoint item sets; `LHS ∪ RHS` is the itemset (p. 1074).
- Support (prevalence) and confidence (strength) are the two common interest measures; definitions and the worked example are under Highlights.
- Mining decomposes into: (1) find all large (frequent) itemsets, where "large" means large support; (2) generate rules with minimum confidence from each large itemset.
- The number of distinct itemsets is 2^m for m items, so counting all of them is too expensive (p. 1075).
- Downward closure: every subset of a large itemset is large. Antimonotonicity: every superset of a small itemset is small, which prunes the search.

#### 28.2.2 Apriori Algorithm
- The first algorithm to use downward closure and antimonotonicity (p. 1075).
- Level-wise: frequent k-itemsets are extended to candidate (k+1)-itemsets, pruned, and counted with one database scan per level.
- Other algorithms differ in candidate generation and support counting (bitmaps, hash trees, multiple scans) (p. 1076).

#### 28.2.3 Sampling Algorithm
- Mine a main-memory-sized sample (e.g. with Apriori at a lowered minimum support) to get a superset of the frequent itemsets; then scan the rest of the database to compute exact supports (pp. 1076–1077).
- Negative border of a frequent-itemset collection S over items I: the minimal itemsets in PowerSet(I) that are not in S, i.e. sets not in S all of whose subsets are in S (p. 1077).
- Example: I = {A, B, C, D, E}, S = {{A}, {B}, {C}, {D}, {AB}, {AC}, {BC}, {AD}, {CD}, {ABC}}; negative border = {{E}, {BD}, {ACD}}.
- Supports of negative-border sets are counted during the full scan; if one turns out frequent, its supersets may be frequent too and a second pass is needed.

#### 28.2.4 Frequent-Pattern (FP) Tree and FP-Growth Algorithm
- Motivation: Apriori generates too many candidates; 1,000 frequent 1-itemsets yield C(1000, 2) = 499,500 candidate 2-itemsets (p. 1077).
- FP-growth builds a compressed FP-tree, then mines it divide-and-conquer on conditional FP-trees, avoiding large candidate generation.
- Support here is a count of transactions, not a fraction (p. 1078). Construction and mining steps are under Highlights.

#### 28.2.5 Partition Algorithm
- Split the database into nonoverlapping partitions that each fit in main memory; find local frequent itemsets per partition in one pass (e.g. with Apriori) (p. 1081).
- The minimum support is applied relative to the partition size.
- Pass 1: union of local frequent itemsets = global candidates (may contain false positives, never false negatives). Pass 2: count actual support over the whole database.
- Lends itself to parallel or distributed implementation.

#### 28.2.6 Other Types of Association Rules
- Association rules among hierarchies: items fall into taxonomies (Figure 28.3: beverages and desserts). Associations within a hierarchy are of no particular interest; associations across hierarchies, possibly at different levels, are, e.g. Healthy-brand frozen yogurt => bottled water, or Rich cream-brand ice cream => wine cooler (pp. 1081–1082).
- Multidimensional associations: rules over several attributes, e.g. `Time(6:30 … 8:00) => Items_bought(milk)` (p. 1082).
  - Categorical attributes: finite, unordered values (Items_bought). Quantitative attributes: numeric and ordered (Transaction_id, Time).
  - Quantitative attributes are partitioned into labeled intervals, either statically by domain knowledge (low/middle/high income) or by data distribution (e.g. equi-depth), merging adjacent fine partitions during mining; then Apriori-type algorithms apply (p. 1083).
- Negative associations: e.g. "60% of customers who buy potato chips do not buy bottled water" (60% is the confidence) (p. 1083).
  - Harder than positive rules: with 10,000 items there are 2^10,000 combinations, most never appearing.
  - Zero support for a pair is not surprising when the expected probability is (1/10,000) × (1/10,000) = 10^-8.
  - Low/zero-support combinations number in the billions, producing useless rules.
  - Remedy: use prior knowledge (hierarchies, known positive associations, brand distributions). Example: if Days chips buyers predominantly buy Topsy but not Joke or Wakeup, that is interesting (Figure 28.4) (pp. 1083–1084).
  - Example: Reduce/Healthy split 80–20 and Plain/Clear split 60–40 give an expected 48% for Reduce yogurt with Plain water among yogurt-and-water transactions; an observed 20% signals a significant negative association (p. 1084).

#### 28.2.7 Additional Considerations for Association Rules
- Very large itemset cardinality and transaction volumes (tens of millions per day) (p. 1084).
- Variability by location and season makes sampling difficult.
- Item classifications along multiple dimensions make domain-driven discovery (especially negative rules) hard.
- Variable data quality: missing, erroneous, conflicting and redundant data.

### 28.3 Classification
- Classification learns a model describing predetermined classes, e.g. poor/fair/good credit risk; it is supervised learning (p. 1085).
- A training set of already classified records carries a class label attribute; the model is usually a decision tree or set of rules.
- Issues: predictive accuracy on new data, computational cost, scalability.
- A decision tree is a graphical representation of classification rules; each root-to-leaf path is a rule (Figure 28.5: married and salary >= 50K => good risk).
- Decision-tree induction (Algorithm 28.3) partitions samples recursively on the attribute with the best splitting criterion, e.g. highest information gain (p. 1086). Full algorithm and worked example under Highlights.

### 28.4 Clustering
- Partitioning without a preclassified training sample: unsupervised learning (p. 1088).
- Goal: records within a group are similar to each other and dissimilar to records in other groups; groups are usually disjoint.
- Numeric data typically uses a distance-based similarity such as Euclidean distance.
- k-means (Algorithm 28.4) is the classic algorithm; it converges but possibly to a local optimum (p. 1089).
- Traditional algorithms assume data fits in memory; BIRCH scales to very large databases (p. 1090).
  - Hybrid: hierarchical clustering builds an in-memory tree, other clustering methods are applied to its leaf nodes.
  - Two inputs: available main memory and an initial cluster-radius threshold; memory holds each cluster's center and radius (clusters assumed spherical).
  - Records are read sequentially and inserted into the closest leaf; leaves may split. If memory runs out, the radius threshold is increased, which can merge nodes and reduce the number of clusters.
  - Linear computational complexity in the number of records.

### 28.5 Approaches to Other Data Mining Problems

#### 28.5.1 Discovery of Sequential Patterns
- Time-ordered transactions of a customer form a sequence of itemsets, e.g. {milk, bread, juice}, {bread, eggs}, {cookies, milk, coffee} (p. 1091).
- Support of a sequence S = percentage of the given set U of sequences of which S is a subsequence.
- Task: find all subsequences with at least a user-defined minimum support; S1, S2, S3, … predicts that a buyer of S1 will then buy S2, then S3.

#### 28.5.2 Discovery of Patterns in Time Series
- A time series is a sequence of events of a fixed type, e.g. daily closing prices of a stock (p. 1091).
- Example patterns: periods the stock rose or held steady for n days, the longest period with fluctuation at most 1%, the quarter with the largest gain or loss.
- Similarity measures between series identify companies whose stocks behave alike; this extends temporal data management (Chapter 26).

#### 28.5.3 Regression
- Regression is a special application of the classification rule: a function mapping variables to a target variable (p. 1091).
- Example relation `LAB_TESTS(patient ID, test 1, …, test n)` predicting survival probability P with a rule `(test 1 in range1) and … and (test n in rangen) ⇒ P = x` or `x < P ≤ y` (p. 1092).
- If `Y = f(X1, …, Xn)` and f is linear, deriving f from tuples is linear regression. Finding the function is equivalent to a data mining operation.

#### 28.5.4 Neural Networks
- From AI research; generalized regression with an iterative, curve-fitting method that infers a function from samples (p. 1092).
- Supervised networks reduce output error; unsupervised ones develop internal representations without sample outputs.
- Good at classification, hence useful in mining.
- Limitations: poor representation of what was learned, hard-to-understand quantitative outputs, non-unique internal representations, trouble modeling time series.

#### 28.5.5 Genetic Algorithms
- Randomized search procedures modeled on biological evolution, introduced by Holland (p. 1093).
- Solutions are encoded as strings over an alphabet (like the A, C, T, G of DNA); strings are individuals; a fitness function decides survival; crossover combines parent strings; mutation occurs; the fittest survive over generations.
- Characteristics: a set of solutions per generation; string-space search is a large parallel search over encoded solutions; the memory of the search is only the current generation; randomized via probabilistic operators; near-optimal balance between knowledge acquisition and exploitation.
- Used for problem solving and clustering. Drawbacks: overproduction of solutions, random search, high processing demand.

### 28.6 Applications of Data Mining
- Marketing: consumer behavior from buying patterns, marketing strategy (advertising, store location, targeted mailing), segmentation, catalog/store-layout/campaign design (p. 1094).
- Finance: creditworthiness, segmentation of receivables, investment performance analysis, financing options, fraud detection.
- Manufacturing: optimizing machines, personnel and materials; design of processes, shop-floor layouts and products (e.g. automobiles from customer requirements).
- Healthcare: patterns in radiological images, clustering genes from microarray data, drug side effects and treatment effectiveness, hospital process optimization, patient wellness vs. doctor qualifications.

### 28.7 Commercial Data Mining Tools
- Common techniques: association rules, clustering, neural networks, sequencing, statistical analysis, decision trees, regression; advanced ones include genetic algorithms, case-based reasoning, Bayesian networks, nonlinear regression, combinatorial optimization, pattern matching, fuzzy logic (p. 1094).
- Most tools use ODBC to reach databases (Access, dBASE, Informix, Oracle, SQL Server); most run on Windows, a few on UNIX; Data Surveyor claims ODMG compliance (pp. 1094–1095).
- Mostly sequential single-machine processing, often client/server; some use parallel architectures and work as part of OLAP tools.

#### 28.7.1 User Interface
- Mostly GUIs; some offer sophisticated visualization (SGI's MineSet); text interfaces are rare, more common on UNIX (IBM's Intelligent Miner) (p. 1095).

#### 28.7.2 Application Programming Interface
- APIs are usually optional; most products do not expose internal functions. Common interfaces are C libraries and DLLs; some have proprietary database command languages (p. 1095).
- Table 28.1 lists 11 representative tools (p. 1096):

| Company | Product | Technique |
|---|---|---|
| AcknoSoft | Kate | Decision trees, case-based reasoning |
| Angoss | Knowledge SEEKER | Decision trees, statistics |
| Business Objects | Business Miner | Neural nets, machine learning |
| CrossZ | QueryObject | Statistical analysis, optimization algorithm |
| Data Distilleries | Data Surveyor | Comprehensive; can mix types of mining |
| DBMiner Technology | DBMiner | OLAP analysis, associations, classification, clustering |
| IBM | Intelligent Miner | Classification, association rules, predictive models |
| Megaputer Intelligence | PolyAnalyst | Symbolic knowledge acquisition, evolutionary programming |
| NCR | Management Discovery Tool (MDT) | Association rules |
| Purple Insight | MineSet | Decision trees, association rules |
| SAS | Enterprise Miner | Decision trees, association rules, neural nets, regression, clustering |

#### 28.7.3 Future Directions
- Tools incorporate the latest AI, statistics and optimization algorithms, with fast processing via distributed, client/server, parallel databases and warehousing (p. 1095).
- Trends: fuller Internet capabilities, hybrid approaches, parallel and distributed computing.
- Primary direction: mining terabytes and petabytes in big data systems (Chapter 25), e.g. Mahout on Hadoop; cloud-housed warehouses served via OLAP servers (pp. 1095–1096).
- ODBC is expected to dominate data extraction; nonstandard data (images, multimedia) must become mining sources (p. 1096).

### 28.8 Summary
- The chapter surveyed data mining as using database technology to discover knowledge, contrasted it with the broader KDD, detailed association rules, classification and clustering with algorithms and examples, and briefly covered neural networks and genetic algorithms and 11 commercial tools (p. 1097).

## Key terms

| Term | Meaning |
|---|---|
| Knowledge discovery in databases (KDD) | Six-phase process of which data mining is one phase: selection, cleansing, enrichment, transformation/encoding, mining, reporting (p. 1070) |
| Data selection / cleansing | Choosing the data (items, categories, regions) to analyze; correcting or removing invalid data, e.g. bad zip codes |
| Enrichment / transformation (encoding) | Adding data from extra sources (age, income); reducing data by grouping, e.g. item codes into categories, incomes into ranges |
| Goals of data mining | Prediction, identification, classification, optimization (p. 1071) |
| Association rule | Rule `LHS => RHS` over disjoint item sets: buyers of LHS are likely to buy RHS (p. 1073) |
| Market-basket model | Database as transactions, each the set of items bought in one visit |
| Itemset | The set `LHS ∪ RHS` of items in a rule |
| Support (prevalence) | Fraction of transactions containing all items of the itemset |
| Confidence (strength) | `support(LHS ∪ RHS) / support(LHS)` (p. 1074) |
| Large / frequent itemset | Itemset whose support meets the minimum support threshold |
| Downward closure | Every subset of a large itemset is large; conversely (antimonotonicity) every superset of a small itemset is small (p. 1075) |
| Apriori | Level-wise frequent-itemset algorithm using downward closure (Algorithm 28.1) |
| Sampling algorithm | Mines an in-memory sample at lowered support, then verifies on the full database, checking the negative border (minimal non-frequent sets whose subsets are all frequent) (p. 1077) |
| Frequent-pattern (FP) tree | Compressed prefix tree of transactions' frequent items with an item header table |
| FP-growth | Mines the FP-tree recursively via conditional pattern bases and conditional FP-trees, no candidate generation |
| Partition algorithm | Local frequent itemsets per in-memory partition, then a global verification pass (p. 1081) |
| Multilevel / multidimensional associations | Rules across item taxonomies, possibly at different levels; or rules spanning several attributes, e.g. Time and Items_bought (pp. 1081–1082) |
| Negative association | Rule that buyers of X do not buy Y; needs domain knowledge to be interesting (p. 1083) |
| Classification | Supervised learning of a model for predetermined classes from labeled training data (p. 1085) |
| Decision tree | Tree representation of classification rules; each root-to-leaf path is a rule |
| ID3-style induction | Greedy top-down decision-tree building that splits on the highest-information-gain attribute (Algorithm 28.3; the book does not name it ID3) |
| Entropy / information gain | `I` = expected information to classify; `Gain(A) = I − E(A)` (p. 1086) |
| Clustering | Unsupervised grouping of similar records into (usually disjoint) groups (p. 1088) |
| k-means | Iterative assign-to-nearest-centroid and recompute-means clustering (Algorithm 28.4) |
| BIRCH | Scalable, linear-time hybrid clustering with an in-memory tree and radius threshold (p. 1090) |
| Sequential pattern | Frequent subsequence of time-ordered itemsets (p. 1091) |
| Time-series pattern discovery | Finding patterns and similarities in sequences of regularly sampled values |
| Regression | Predicting a target variable as a function of other variables; linear regression if f is linear |
| Neural network | Iterative curve-fitting learner (supervised or unsupervised) from AI (p. 1092) |
| Genetic algorithm | Randomized evolutionary search over string-encoded solutions with fitness, crossover, mutation (p. 1093) |

## Highlights — must know

### The KDD process
- Mining is only useful after significant preparation: selection, cleansing, enrichment and transformation precede it, and reporting/display follows (pp. 1070–1071).
- Discovered knowledge is inductive: association rules, classification hierarchies, sequential patterns, time-series patterns, clusters (pp. 1072–1073).

### Association rules: definitions and the market-basket example
Figure 28.1 (p. 1074):

| Transaction_id | Time | Items_bought |
|---|---|---|
| 101 | 6:35 | milk, bread, cookies, juice |
| 792 | 7:38 | milk, juice |
| 1130 | 8:05 | milk, eggs |
| 1735 | 8:40 | bread, cookies, coffee |

```text
support(LHS => RHS)    = (# transactions containing LHS ∪ RHS) / (# transactions)
confidence(LHS => RHS) = support(LHS ∪ RHS) / support(LHS)

support({milk, juice})   = 2/4 = 50%     confidence(milk => juice)  = 2/3 = 66.7%
support({bread, juice})  = 1/4 = 25%     confidence(bread => juice) = 1/2 = 50%

Rule generation: for large itemset X and Y ⊂ X, Z = X − Y;
  if support(X) / support(Z) > minimum confidence then Z => Y is valid.
```

- Support and confidence do not necessarily go hand in hand (p. 1074).

### Apriori (Algorithm 28.1, pp. 1075–1076)
1. Scan the database once; `support(ij) = count(ij) / m` for each item.
2. C1 = all items; L1 = items with support >= mins; k = 1.
3. Repeat: build C(k+1) by combining members of Lk that share k−1 items.
4. Keep only candidates all of whose k-subsets are in Lk (pruning by downward closure).
5. Scan the database once to count supports; members with support >= mins form L(k+1).
6. Stop when L(k+1) is empty; otherwise k = k + 1.

Example with mins = 0.5: C1 supports milk 0.75, bread 0.5, juice 0.5, cookies 0.5, eggs 0.25, coffee 0.25, so L1 = {milk, bread, juice, cookies}. C2 has six pairs; only {milk, juice} and {bread, cookies} reach 0.5. No 3-itemset has all 2-subsets in L2 (e.g. {milk, bread} is missing for {milk, juice, bread}), so the algorithm stops (p. 1076).

### FP-tree construction (p. 1078)
1. Scan 1: count frequent 1-itemsets (support as counts); sort in nonincreasing support.
2. Create a root labeled NULL.
3. Scan 2: for each transaction, sort its frequent items in that order into (head, tail).
4. If the current node has a child labeled head, increment that child's count; else create a child with count 1, linked to its parent and to the item header table.
5. If the tail is nonempty, recurse with the tail from that child.

- The item header table has per frequent item: item identifier, support count, node link (start of the list of that item's tree nodes).
- Example with minimum support 2: frequent items milk 3, bread 2, cookies 2, juice 2. Resulting tree in Figure 28.2 (p. 1079), drawn under Illustrations.

### FP-growth (Algorithm 28.2, pp. 1079–1080)
1. Call FP-growth(tree, alpha = NULL).
2. If the tree is a single path P: for each combination beta of nodes in P, output `beta ∪ alpha` with support = minimum support of nodes in beta.
3. Else, for each header item i (lowest support first): output `beta = i ∪ alpha` with support i.support; build beta's conditional pattern base (prefix paths ending in i) and conditional FP-tree; if it is non-empty, recurse FP-growth(beta_tree, beta).

Example: juice has prefix paths (milk, bread, cookies: 1) and (milk: 1), so its conditional tree is milk: 2, giving {milk, juice}: 2. Cookies has paths (milk, bread: 1) and (bread: 1), so bread: 2, giving {bread, cookies}: 2. Bread's conditional tree is empty; milk has an empty pattern base. Result: {milk: 3}, {bread: 2}, {cookies: 2}, {juice: 2}, {milk, juice: 2}, {bread, cookies: 2}, the same as Apriori (p. 1080).

### Decision-tree induction (Algorithm 28.3, p. 1086)
1. Create node N. If all records share class C, return N as a leaf labeled C.
2. If no attributes remain, return N as a leaf labeled with the majority class.
3. Select the attribute Ai with highest information gain; label N with Ai.
4. For each known value vj of Ai: add branch Ai = vj; Sj = records with Ai = vj.
5. If Sj is empty, add a leaf with the majority class; else attach Build_tree(Sj, attributes − Ai).

```text
I(s1, ..., sn) = − Σ_{i=1..n} pi · log2(pi)              pi = si / s
E(A)           =   Σ_{j=1..m} ((s1j + ... + snj) / s) · I(s1j, ..., snj)
                   with pij = sij / sj inside I
Gain(A)        =   I(s1, ..., sn) − E(A)
```

Training data, Figure 28.6 (p. 1087):

| RID | Married | Salary | Acct_balance | Age | Loanworthy |
|---|---|---|---|---|---|
| 1 | no | >=50K | <5K | >=25 | yes |
| 2 | yes | >=50K | >=5K | >=25 | yes |
| 3 | yes | 20K…50K | <5K | <25 | no |
| 4 | no | <20K | >=5K | <25 | no |
| 5 | no | <20K | <5K | >=25 | no |
| 6 | yes | 20K…50K | >=5K | >=25 | yes |

```text
I(3,3) = −0.5·log2(0.5) − 0.5·log2(0.5) = 1
Married=yes: s11=2, s21=1 → I = 0.92;  Married=no: s12=1, s22=2 → I = 0.92
E(Married)      = 3/6·0.92 + 3/6·0.92 = 0.92    Gain(Married)      = 0.08
E(Salary)       = 0.33                          Gain(Salary)       = 0.67
E(Acct_balance) = 0.92                          Gain(Acct_balance) = 0.08
E(Age)          = 0.54                          Gain(Age)          = 0.46
```

- Salary wins and becomes the root. <20K (RIDs 4, 5) is all "no" and >=50K (RIDs 1, 2) is all "yes", so both become leaves (p. 1087).
- For 20K…50K (RIDs 3, 6): Gain(Married) = 0, Gain(Acct_balance) = 1, Gain(Age) = 1. Age is chosen; <25 gives "no" {3}, >=25 gives "yes" {6} (Figure 28.7, p. 1088).

### k-means (Algorithm 28.4, p. 1089)
1. Randomly choose k records as initial centroids m1, …, mk.
2. Assign each record to the cluster whose centroid is nearest.
3. Recompute each cluster's centroid as the mean of its records.
4. Repeat steps 2–3 until no change (converges, possibly to a local optimum).

```text
Distance(rj, rk) = sqrt( (rj1 − rk1)^2 + (rj2 − rk2)^2 + ... + (rjn − rkn)^2 )
Error            = Σ_{i=1..k} Σ_{rj ∈ Ci} Distance(rj, mi)^2
Centroid of Ci   = ( (1/n) Σ_{rj ∈ Ci} rj1 , ... , (1/n) Σ_{rj ∈ Ci} rjm )
```

Example, Figure 28.8 (Age, Years_of_service): RID1 (30, 5), RID2 (50, 25), RID3 (50, 15), RID4 (25, 5), RID5 (30, 10), RID6 (55, 25); k = 2, initial centroids RID3 (C1) and RID6 (C2) (p. 1089).
- Iteration 1: RID1 (22.4 vs 32.0) to C1; RID2 (10.0 vs 5.0) to C2; RID4 (25.5 vs 36.6) to C1; RID5 (20.6 vs 29.2) to C1. New means C1 = (33.75, 8.75), C2 = (52.5, 25) (p. 1090).
- Iteration 2: C1 = {1, 4, 5}, C2 = {2, 3, 6}; means (28.3, 6.7) and (51.7, 21.7).
- Iteration 3: no record moves; terminate.

### Other approaches, applications, tools
- Sequential patterns, time series, regression, neural networks and genetic algorithms extend mining beyond rules/trees/clusters (pp. 1091–1093).
- Main payoff areas: marketing, finance, manufacturing, healthcare (p. 1094).
- Commercial tools mostly use GUIs, ODBC, optional C/DLL APIs; the future is big data (Mahout on Hadoop), cloud warehouses and multimedia sources (pp. 1094–1096).

## Illustrations

KDD pipeline (p. 1070):

```text
 raw files /      +-----------+   +-----------+   +------------+   +----------------+   +--------+   +-----------+
 operational ---> | selection |-->| cleansing |-->| enrichment |-->| transformation |-->| mining |-->| reporting |
 databases        +-----------+   +-----------+   +------------+   |  / encoding    |   +--------+   | / display |
                                                                   +----------------+                +-----------+
                  (preprocessing; done by ETL if mining a warehouse)                     rules, patterns, trees, clusters
```

Apriori level-wise generation on Figure 28.1, mins = 0.5 (p. 1076):

```text
C1: milk .75  bread .50  juice .50  cookies .50  eggs .25  coffee .25
                       | keep support >= 0.5
L1: {milk} {bread} {juice} {cookies}
                       | join pairs, count
C2: {milk,bread} .25  {milk,juice} .50  {bread,juice} .25
    {milk,cookies} .25  {bread,cookies} .50  {juice,cookies} .25
                       | keep support >= 0.5
L2: {milk,juice}  {bread,cookies}
                       | join + prune: e.g. {milk,juice,bread} needs {milk,bread} in L2 -> no
C3: (empty)  -> terminate
```

FP-tree for Figure 28.1, minimum support 2 (Figure 28.2, p. 1079):

```text
Header table            NULL
item    sup            /    \
milk     3        milk:3    bread:1
bread    2        /    \        \
cookies  2   bread:1  juice:1  cookies:1
juice    2       |
             cookies:1
                 |
             juice:1
(node links chain all nodes of the same item from the header table)
```

Decision tree learned from Figure 28.6 (Figure 28.7, p. 1088):

```text
                  Salary
         /          |           \
     < 20K     20K...50K       >= 50K
       |            |             |
  "no" {4,5}       Age       "yes" {1,2}
                 /     \
              < 25     >= 25
               |         |
           "no" {3}   "yes" {6}
```

## Common pitfalls

- Confusing support with confidence: support is about how often the whole itemset `LHS ∪ RHS` occurs; confidence divides by support(LHS) and depends on the rule's direction (milk => juice is 66.7%, but support of {milk, juice} is 50%).
- "Large itemset" means large support, not many items (p. 1074).
- In Apriori, joining Lk is not enough; candidates whose k-subsets are not all in Lk must be pruned before counting.
- In FP-growth, support is a count of transactions, not a fraction, and header items are processed from lowest support upward (pp. 1078, 1080).
- The partition algorithm can produce false positives but never false negatives; the sampling algorithm may miss itemsets, which the negative border detects (pp. 1077, 1081).
- Classification is supervised (needs labeled training data); clustering is unsupervised. k-means can stop at a local optimum and depends on the initial centroids.

## Self-check

1. Name the six KDD phases in order.
2. Using Figure 28.1, what are the support of {milk, juice} and the confidence of milk => juice?
3. What does downward closure say, and how does Apriori use it?
4. For I = {A, B, C, D, E} and S = {{A}, {B}, {C}, {D}, {AB}, {AC}, {BC}, {AD}, {CD}, {ABC}}, what is the negative border?
5. Why can the partition algorithm's first pass give false positives but no false negatives?
6. Why was Salary chosen as the root in the loanworthy example?
7. In the k-means example, what are the final clusters and their means?
8. What two parameters does BIRCH take, and what happens when memory runs out?

<details><summary>Answers</summary>

1. Data selection, data cleansing, enrichment, data transformation/encoding, data mining, reporting and display.
2. Support = 2/4 = 50%; confidence = support({milk, juice}) / support({milk}) = 0.5 / 0.75 = 66.7%.
3. Every subset of a large itemset is large (equivalently, supersets of small itemsets are small). Apriori only generates (k+1)-candidates whose k-subsets are all in Lk, pruning everything else before counting.
4. {{E}, {BD}, {ACD}}.
5. An itemset frequent in one partition may fall below threshold globally (false positive), but an itemset frequent in the whole database must be frequent in at least one partition, so it cannot be missed.
6. It has the highest information gain: Gain(Salary) = 0.67 versus 0.46 (Age) and 0.08 (Married, Acct_balance).
7. C1 = {1, 4, 5} with mean (28.3, 6.7); C2 = {2, 3, 6} with mean (51.7, 21.7).
8. Available main memory and an initial cluster-radius threshold; if memory is insufficient the radius threshold is increased, which may merge nodes and reduce the number of clusters.

</details>
