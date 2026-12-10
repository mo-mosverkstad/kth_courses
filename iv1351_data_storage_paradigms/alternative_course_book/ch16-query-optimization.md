# Chapter 16 — Query Optimization

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Six: Query Processing and Optimization · pp. 743–794
> **IV1351 relevance:** **Core.** Lecture 8 (Query Optimisation): equivalence rules, join ordering, selectivity and size estimation, cost-based plan choice, heuristics.
> **Main course book:** Elmasri & Navathe [Ch 19](../course_book/ch19-query-optimization.md) (query optimization) and [Ch 18](../course_book/ch18-query-processing-strategies.md) (query processing strategies).

## At a glance

- **Query optimization** is selecting the most efficient query-evaluation plan among the many possible strategies. Users are not expected to write efficient queries; the system builds a plan that minimizes evaluation cost. A good and a bad plan can differ by several orders of magnitude, so spending substantial time on optimization pays off even for a query run once (p. 743).
- Plan generation has three interleaved steps: (1) generate **logically equivalent expressions** with equivalence rules, (2) **annotate** them into alternative evaluation plans (algorithm per operator, indices, pipelining), (3) **estimate the cost** of each plan from catalog statistics and pick the cheapest (p. 745).
- Section 16.2 gives **16 numbered equivalence rules** (cascade of σ and Π, commutativity and associativity of joins, pushing σ and Π through joins, set operations, aggregation and outer joins). Outer joins are **not associative**, and σ does not always distribute over them (pp. 747–752).
- Section 16.3 estimates result sizes from catalog statistics n_r, b_r, l_r, f_r, V(A, r) and **histograms** (equi-width, equi-depth). Key estimates: σ_{A=a}(r) ≈ n_r / V(A, r); r ⋈ s ≈ n_r · n_s / max(V(A, r), V(A, s)) when the join attribute is a key of neither (pp. 758–766).
- Section 16.4: n relations have **(2(n − 1))!/(n − 1)!** join orders (1,680 for n = 5, over 17.6 billion for n = 10). A **dynamic-programming** algorithm (Figure 16.7) finds the best order in **O(3^n)**; restricted to **left-deep** trees (System R) it takes **O(n·2^n)**. Interesting sort orders, heuristics ("selections early", "projections early"), cost budgets and **plan caching** reduce the cost of optimization (pp. 766–774).
- Nested subqueries are **decorrelated** into joins, **semijoins** (exists / in) or **anti-semijoins** (not exists) to avoid per-tuple correlated evaluation (pp. 774–778).
- **Materialized views** store the view result and need **view maintenance**, ideally **incremental** using the *differential* of each operator (join, σ, Π with counts, count/sum/avg/min/max). The optimizer can rewrite queries to use them, or replace them by their definition (pp. 778–783).
- Advanced topics: top-K optimization, join minimization, optimization of updates and the **Halloween problem**, multiquery optimization and shared scans, parametric query optimization, adaptive query processing (pp. 783–787).

Notation used in this summary: subscripts are written inline or with an underscore, so `σ_{dept_name = "Music"}(instructor)` is σ with that predicate. ⟕, ⟖, ⟗ are left, right and full outer join; ⋉ is semijoin. The book prints anti-semijoin as ⋉ with a bar over it, which the extraction lost; it is written `▷` here. `G γ_A(E)` is aggregation with group-by attributes G and aggregate expressions A.

## Section by section

### Chapter introduction

- One aspect of optimization works at the relational-algebra level: find an equivalent but cheaper expression. Another chooses a detailed strategy: which algorithm per operation, which indices, and so on (p. 743).

### 16.1 Overview

- Running query: "Find the names of all instructors in the Music department together with the course title of all the courses that the instructors teach" (p. 743):

```text
Π_{name,title}(σ_{dept_name="Music"}(instructor ⋈ (teaches ⋈ Π_{course_id,title}(course))))
```

- Footnote 1: the projection of `course` on (course_id, title) is required because `course` shares `dept_name` with `instructor`. Without it the natural joins would return only Music-department courses, even when Music instructors teach courses of other departments (p. 743).
- `instructor ⋈ teaches ⋈ Π_{course_id,title}(course)` can be very large, yet only Music tuples and two of its nine attributes matter. Applying the selection to `instructor` first gives an equivalent expression with smaller intermediate results (Figure 16.1, p. 744):

```text
Π_{name,title}((σ_{dept_name="Music"}(instructor)) ⋈ (teaches ⋈ Π_{course_id,title}(course)))
```

- An **evaluation plan** defines exactly which algorithm is used for each operation and how their execution is coordinated. Figure 16.2 uses a hash join for one join and a merge join (after sorting on ID) for the other. Edges are pipelined unless marked materialized: pipelined output goes straight to the consumer, materialized output is written to disk and read back. Figure 16.2 has no materialized edges, though sort and hash join can be represented with suboperators linked by materialized edges (Section 15.7.2.2) (p. 744).
- The optimizer's job is to find a plan that computes the same result and is the least costly, or not much costlier than the least costly (p. 744).
- Even Figure 16.1(b) still joins all of `teaches` with `course`. Joining `teaches` with the Music instructors first and only then with `course` is better (p. 745):

```text
Π_{name,title}((σ_{dept_name="Music"}(instructor) ⋈ teaches) ⋈ Π_{course_id,title}(course))
```

- Regardless of how the query is written, finding the least-cost plan is the optimizer's job (p. 745).
- **Three steps**: (1) generate logically equivalent expressions, (2) annotate them in alternative ways to get alternative evaluation plans, (3) estimate each plan's cost and choose the cheapest. The steps are interleaved, and costs are estimated from statistics such as relation sizes and index depths (p. 745).
- Equivalence rules (Section 16.2) implement step 1. Section 16.3 estimates the statistics of each operation's result, which, combined with the Chapter 15 cost formulae, gives operation costs that are added up as in Section 15.7 (pp. 745–746).
- Since cost is an estimate, the chosen plan is not necessarily the cheapest, but with good estimates it is likely the cheapest or close to it (p. 746).

**Note 16.1 — Viewing query evaluation plans** (p. 746)

- Most systems show the chosen plan, best through the GUI. On the command line, variations of `explain <query>` are used:
  - **PostgreSQL**: `explain <query>`.
  - **Oracle**: `explain plan for`, which stores the plan in `plan_table`; `select * from table(dbms_xplan.display);` shows it.
  - **DB2**: similar to Oracle, but the program `db2exfmt` displays the stored plan.
  - **SQL Server**: `set showplan_text on` before submitting the query; the plan is then shown instead of executing the query.
  - **MySQL**: same `explain <query>` syntax, but the output table is hard to read; `show warnings` after `explain` gives a readable plan.
- Estimated costs are shown in the optimizer's own cost-model units, not seconds or I/Os. PostgreSQL shows two numbers: the estimated cost of the first result and of all results.

```sql
explain select name, title
from instructor natural join teaches natural join course
where instructor.dept_name = 'Music';
```

(The query above is only an example of the syntax; the note gives no specific query.)

### 16.2 Transformation of Relational Expressions

- Two relational-algebra expressions are **equivalent** if, on every **legal** database instance (one that satisfies all integrity constraints), they generate the same **set** of tuples. Tuple order is irrelevant (p. 747).
- SQL works on **multisets**. In the multiset version of the algebra, two expressions are equivalent if they generate the same **multiset** of tuples on every legal database. The chapter is based on the set algebra; extensions to the multiset version are left as exercises (p. 747).

**16.2.1 Equivalence Rules**

- An **equivalence rule** says expressions of two forms are equivalent, so either can replace the other. θ, θ1, θ2 denote predicates; L1, L2, L3 attribute lists; E, E1, E2 expressions. A relation name r is a special case of an expression (p. 747).
- Rules 1–16 are listed in full in Highlights. In brief (pp. 747–751):
  1. Cascade of σ. 2. σ is commutative. 3. Cascade of Π. 4. σ combines with × and theta join. 5. Theta join (and natural join) is commutative. 6. Natural join and theta join are associative. 7. σ distributes over theta join. 8. Π distributes over theta join (also for ⟕, ⟖, ⟗). 9. ∪ and ∩ are commutative. 10. ∪ and ∩ are associative. 11. σ distributes over ∪, ∩, −. 12. Π distributes over ∪. 13. σ distributes over aggregation when θ uses only group-by attributes. 14. Full outer join is commutative; ⟕ and ⟖ swap. 15. σ distributes over ⟕ / ⟖ on the preserved side. 16. Outer join becomes inner join under a **null-rejecting** selection.
- Commutativity (rule 5) changes attribute order. Since every attribute has a name, order matters only for display; a projection could reorder attributes, but the rules ignore attribute order for simplicity (pp. 748–749).
- Commutativity and associativity of joins are important for join reordering (p. 749).
- This is only a partial list (p. 751).
- **Outer joins break some join equivalences.** σ does not distribute into the null-padded side of an outer join (p. 751). The extraction reads "when the conditions specified in rule 15.a or rule 15.b do hold"; the example shows the case where they do *not* hold:

```text
σ_{year=2017}(instructor ⟕ teaches)
```

  An instructor who teaches nothing gets a tuple with null `year`. `null = 2017` is unknown, so σ removes it. Pushed down, `instructor ⟕ σ_{year=2017}(teaches)` is syntactically fine but keeps that instructor. What does hold is `σ_{year=2017}(instructor ⟕ teaches) ≡ σ_{year=2017}(instructor ⋈ teaches)` (rule 16) (p. 751).
- **Outer joins are not associative** (pp. 751–752). With r(A, B) = {(1, 1)}, s(B, C) = {(1, 1)} and t(A, C) empty:

```text
(r ⟕ s) ⟕ t  =  {(1, 1, 1)}        r ⟕ s = {(1, 1, 1)}, then ⟕ empty t keeps it
r ⟕ (s ⟕ t)  =  {(1, 1, null)}     s ⟕ t = {(null, 1, 1)}, which does not match r on A
```

  Similar examples exist for right and full outer join and for their theta versions.

**16.2.2 Examples of Transformations**

- Schemas: instructor(ID, name, dept_name, salary), teaches(ID, course_id, sec_id, semester, year), course(course_id, title, dept_name, credits) (p. 752).
- The Section 16.1 transformation is rule **7.a**. A rule only says two expressions are equivalent, not that one is better (p. 752).
- Rules can be applied one after another. Restrict the query to instructors who taught in 2017 (pp. 752–753):

```text
Π_{name,title}(σ_{dept_name="Music" ∧ year=2017}
               (instructor ⋈ (teaches ⋈ Π_{course_id,title}(course))))
```

  1. The predicate uses attributes of both `instructor` and `teaches`, so it cannot go straight to `instructor`. Rule **6.a** (associativity) gives `(instructor ⋈ teaches) ⋈ Π_{course_id,title}(course)`.
  2. Rule **7.a** moves σ onto `(instructor ⋈ teaches)`.
  3. Rule **1** splits it: `σ_{dept_name="Music"}(σ_{year=2017}(instructor ⋈ teaches))`.
  4. Rule **7.a** again ("perform selections early"): `σ_{dept_name="Music"}(instructor) ⋈ σ_{year=2017}(teaches)`.

  The text says both forms select `dept_name = "Music"` and "course id = 2017"; this is a slip for `year = 2017` (p. 753). Rule **7.b** gives the final form directly, and 7.b can itself be derived from rules 1 and 7.a (Figure 16.4, p. 753).
- A set of rules is **minimal** if no rule can be derived from the others. The Section 16.2.1 set is not minimal. Non-minimal sets increase the number of ways to generate the same expression, so optimizers use minimal sets (p. 754).
- **Pushing projections** (rules 8.a, 8.b). `σ_{dept_name="Music"}(instructor) ⋈ teaches` has schema (ID, name, dept_name, salary, course_id, sec_id, semester, year), but only `name` and `course_id` are needed later (p. 754):

```text
Π_{name,title}((Π_{name,course_id}((σ_{dept_name="Music"}(instructor)) ⋈ teaches))
               ⋈ Π_{course_id,title}(course))
```

**16.2.3 Join Ordering**

- A good join order reduces temporary results, so optimizers pay a lot of attention to it. `(r1 ⋈ r2) ⋈ r3 ≡ r1 ⋈ (r2 ⋈ r3)`, but the costs may differ (p. 754).
- Computing `teaches ⋈ Π_{course_id,title}(course)` first is likely large (one tuple per course taught). `σ_{dept_name="Music"}(instructor) ⋈ teaches` is probably small: a university has fewer instructors than courses, and few belong to Music (p. 755).
- Natural join is commutative (rule 5): `r1 ⋈ r2 ≡ r2 ⋈ r1` (p. 755).
- `(instructor ⋈ Π_{course_id,title}(course)) ⋈ teaches`: `instructor` and the projected `course` share no attributes, so the first join is a **Cartesian product** of a · b tuples (a instructors, b courses). Rules 5 and 6 turn it into `(instructor ⋈ teaches) ⋈ Π_{course_id,title}(course)` (p. 755).

**16.2.4 Enumeration of Equivalent Expressions**

- Figure 16.5, `genAllEquivalent(E)`: start with EQ = {E}; repeatedly match each expression in EQ with each rule; if a subexpression matches one side, add a copy with that subexpression transformed to the other side, unless already present; stop when nothing new is added. With a properly chosen rule set, EQ is finite and the process terminates (p. 756).
- Example: for `r ⋈ (s ⋈ t)`, commutativity on the subexpression gives `r ⋈ (t ⋈ s)`, and on the root gives `(s ⋈ t) ⋈ r` (p. 756).
- This is extremely costly in space and time. Two key ideas reduce it (pp. 756–757):
  1. **Shared subexpressions**: E′ and E1 differ only in e_i and its transformation, so representations that let both point to shared subexpressions save much space.
  2. **Not every expression need be generated**: with cost estimates, some can be skipped (Section 16.4).
- Some optimizers use rules **heuristically**: if a rule's left side matches a subtree, rewrite it to the right side, repeat until no rewrite applies. Rules must be chosen so cost decreases and rewriting terminates. Fast, but with no guarantee of the optimal plan (p. 757).
- Other optimizers focus on join-order selection (Section 16.4.1) (p. 757).

### 16.3 Estimating Statistics of Expression Results

- An operation's cost depends on the size and other statistics of its inputs; e.g. joining r with (s ⋈ t) needs an estimate of the size of s ⋈ t (p. 757).
- Estimates are computed bottom-up over the expression tree, and the resulting operation costs are summed (p. 757).
- Estimates are not very accurate because their assumptions may not hold, so the lowest *estimated* plan may not be the lowest *actual* plan. In practice it usually is the cheapest or close to it (p. 757).

**16.3.1 Catalog Information**

- Stored per relation (p. 758): n_r (tuples), b_r (blocks), l_r (tuple size in bytes), f_r (blocking factor), V(A, r) (distinct values of A, = size of Π_A(r); equals n_r if A is a key).
- V(𝒜, r) can also be kept for a set of attributes 𝒜, as the size of Π_𝒜(r) (the extraction lost the script symbol) (p. 758).
- If the tuples of r are stored together physically: b_r = ⌈n_r / f_r⌉ (p. 758).
- Index statistics such as B+-tree heights and number of leaf pages are also kept (p. 758).
- Updating statistics on every modification costs too much, so most systems update them during light load. They may be slightly stale but are usually accurate enough for **relative** plan costs (p. 758).
- **Histograms**: the attribute's values are divided into ranges, each with the number of tuples in it. Figure 16.6 is a histogram on an integer attribute with values 1 to 25. Another example: `age` of `person` split into 0–9, 10–19, …, 90–99 with a count per range (pp. 758–759).
- **Equi-width** histograms use equal-sized ranges (Figure 16.6). **Equi-depth** histograms adjust boundaries so each range has the same number of values; they store only the boundaries, e.g. **(4, 8, 14, 19)**: 1/5 of tuples have age < 4, 1/5 have 4 ≤ age < 8, and so on, the last 1/5 having age ≥ 19. The total number of tuples is also stored (the text says "with the equi-width histogram" at this point, apparently meaning the equi-depth one). Equi-depth histograms are preferred: better estimates and less space (p. 759).
- Histograms may also store the number of **distinct values** per range. Without that, the optimizer must assume a uniform distribution, each range having the same number of distinct values (p. 759).
- **Most-frequent values**: many databases store the n most frequent values (say 5 or 10) with their counts, e.g. ages 4, 7, 18, 19 and 23. The histogram then covers only the other values (p. 759).
- Histograms are small, so several attributes can have one (p. 760).

**16.3.2 Selection Size Estimation**

- **σ_{A=a}(r)**: use the stored count if a is a frequent value. Otherwise, without a histogram, assume uniform distribution: **n_r / V(A, r)** tuples, assuming a appears in some tuple. Uniformity is often unrealistic (`course_id` in `takes`: popular undergraduate courses have many more students), but it is a reasonable approximation (p. 760).
- With a histogram, use the range containing a: its frequency count instead of n_r and its distinct-value count instead of V(A, r) (p. 760).
- **σ_{A≤v}(r)** with min(A, r), max(A, r) in the catalog and uniform values: 0 if v < min(A, r); n_r if v ≥ max(A, r); otherwise n_r · (v − min(A, r)) / (max(A, r) − min(A, r)) (p. 760). A histogram gives a better estimate (left as exercise).
- If v is unknown at optimization time (e.g. in a stored procedure), assume **n_r / 2** tuples (pp. 760–762).
- **Complex selections** (p. 762):
  - **Conjunction** σ_{θ1∧θ2∧⋯∧θn}(r): with s_i the estimated size of σ_{θi}(r), the **selectivity** of σ_{θi}(r) is s_i / n_r. Assuming independence, the estimate is n_r · (s1 · s2 · ⋯ · sn) / n_r^n.
  - **Disjunction** σ_{θ1∨θ2∨⋯∨θn}(r): probability 1 − (1 − s1/n_r)(1 − s2/n_r)⋯(1 − sn/n_r), multiplied by n_r.
  - **Negation** σ_{¬θ}(r): without nulls, n_r minus the estimate for σ_θ(r). To account for nulls, also subtract the estimated number of tuples where θ is unknown, which needs extra catalog statistics.

**Note 16.2 — Computing and maintaining statistics** (p. 761)

- Statistics are conceptually materialized views, but exact maintenance is expensive and unnecessary: a few percent error gives a plan within a few percent of optimal.
- Statistics are often computed from a **random sample**; a few thousand tuples give a fairly accurate histogram even for hundreds of millions of records. A non-random sample can mislead, e.g. over-representing lower-paid instructors in a salary histogram.
- Some systems never update statistics automatically and rely on the DBA: `analyze` in Oracle and PostgreSQL, `runstats` in IBM DB2. Bad statistics can make optimizers choose very bad plans.
- DB2, Oracle and SQL Server update statistics automatically at certain times, e.g. when the tracked tuple count changes significantly, or when estimated and actual cardinalities of a scan differ significantly.

**16.3.3 Join Size Estimation**

- **Cartesian product** r × s: n_r · n_s tuples, each of l_r + l_s bytes (p. 763).
- **Natural join** r ⋈ s, r(R), s(S) (p. 763):
  - R ∩ S = ∅: same as r × s.
  - R ∩ S is a key for R: each s tuple joins with at most one r tuple, so |r ⋈ s| ≤ n_s (symmetric for a key of S). If R ∩ S is a **foreign key** of S referencing R, |r ⋈ s| = n_s exactly.
  - R ∩ S = {A} is a key for neither: assume uniform values. Each r tuple produces n_s / V(A, s) tuples, giving **n_r · n_s / V(A, s)**; reversing roles gives **n_r · n_s / V(A, r)**. If V(A, r) ≠ V(A, s) there are probably dangling tuples, and the **lower** estimate is probably more accurate.
- The estimate can be too high if the A values of r and s have few values in common, but this is rare since dangling tuples are usually few. Uniformity is the bigger assumption; with histograms on both join attributes using the same ranges, apply the formula per range (rows and distinct values in the range) and sum (pp. 763–764). Different ranges are left as an exercise.
- **Theta join** r ⋈_θ s: rewrite as σ_θ(r × s) and combine the product and selection estimates (p. 764).
- **Worked example** student ⋈ takes (p. 764): n_student = 5000, n_takes = 10000, V(ID, takes) = 2500 (only half the students took a course, four courses each on average; unrealistic, but it shows the estimates hold), V(ID, student) = 5000 (ID is the key). Because `takes.ID` is a non-null foreign key, the size is exactly n_takes = 10000. Without foreign-key information: 5000 · 10000 / 2500 = 20000 and 5000 · 10000 / 5000 = 10000; the lower one, 10000, matches.

**16.3.4 Size Estimation for Other Operations**

- **Projection** Π_A(r): V(A, r), since projection removes duplicates (p. 764).
- **Aggregation** G γ_A(r): V(G, r), one tuple per distinct G value (p. 764).
- **Set operations** on selections of the same relation: rewrite as disjunction, conjunction or negation, e.g. σ_{θ1}(r) ∪ σ_{θ2}(r) = σ_{θ1∨θ2}(r). Otherwise (upper bounds): |r ∪ s| = |r| + |s|, |r ∩ s| = min(|r|, |s|), |r − s| = |r| (pp. 764–765).
- **Outer join** (upper bounds): |r ⟕ s| = |r ⋈ s| + |r|; ⟖ symmetric; |r ⟗ s| = |r ⋈ s| + |r| + |s| (p. 765).

**16.3.5 Estimation of Number of Distinct Values**

- Distinct-value counts are needed for intermediate results too, since each level's estimates feed the next (p. 765).
- For selections, V(A, σ_θ(r)) (p. 765):
  - θ forces A to one value (A = 3): 1.
  - θ forces A to one of a set of values (A = 1 ∨ A = 3 ∨ A = 4): the number of values.
  - θ is A op v: V(A, r) · s, where s is the selectivity.
  - Otherwise, assuming independence: min(V(A, r), n_{σθ(r)}).
- For joins, V(A, r ⋈ s) (pp. 765–766):
  - All of A from r: min(V(A, r), n_{r⋈s}); likewise for s.
  - A has A1 from r and A2 from s: min(V(A1, r) · V(A2 − A1, s), V(A1 − A2, r) · V(A2, s), n_{r⋈s}). A1 − A2 and A2 − A1 are the attributes only from r and only from s.
- Projection and grouping attributes keep their distinct counts. For sum, count, avg, assume all values distinct. For min(A), max(A): min(V(A, r), V(G, r)) with G the grouping attributes (p. 766).

### 16.4 Choice of Evaluation Plans

- Each operation can be implemented by different algorithms; an evaluation plan fixes them and their coordination. Its cost comes from Section 16.3 statistics and the Chapter 15 algorithm costs (p. 766).
- A **cost-based optimizer** explores the space of equivalent plans and picks the one with the least estimated cost. Section 16.4.1 covers the simpler join-order and join-algorithm case; 16.4.2 sketches a general equivalence-rule optimizer; 16.4.3 covers heuristics (p. 766).

**16.4.1 Cost-Based Join-Order Selection**

- The most common SQL query joins a few relations with join predicates and selections in `where` (p. 767).
- For r1 ⋈ r2 ⋈ ⋯ ⋈ rn with n = 3 there are **12** join orderings (listed in Highlights). In general **(2(n − 1))!/(n − 1)!**: 1680 for n = 5, 665,280 for n = 7, more than 17.6 billion for n = 10 (p. 767).
- Not all need be generated. For (r1 ⋈ r2 ⋈ r3) ⋈ r4 ⋈ r5 there are 12 orders for the inner part and 12 for joining its result with r4 and r5: 144 combinations. Once the best order for {r1, r2, r3} is known, the costlier ones can be ignored, so only **12 + 12** need examining. This is the idea behind **dynamic programming**, which stores and reuses results (p. 767).
- **Figure 16.7, `FindBestPlan(S)`**, for S = {r1, …, rn} with selections and join conditions, relations uniquely named (pp. 767–768). Full pseudocode in Highlights. It applies selections when relations are accessed; it is easiest to read with natural joins, but works with any join condition (the join of two subexpressions includes all conditions linking them) (p. 768).
- `bestplan` is an associative array indexed by sets of relations, holding cost and plan; cost is initialized to ∞ (p. 769).
- One relation: record the best access, an **index scan** or a **relation scan**, plus a selection for conditions not ensured by the index. Footnote 2: if an index contains all attributes the query uses, an **index-only scan** retrieves values without fetching tuples (p. 769).
- More than one relation: try every division into two disjoint subsets, recursively find each subset's best plan, and try every join algorithm. Indexed nested-loops join with P1 or P2 as inner, and hash join with P1 or P2 as build input, count as separate algorithms (p. 769).
- The join cost excludes reading inputs, which are assumed pipelined from preceding operators. Indexed nested loops is different: no scan of the inner input, and the index lookup cost is included in the join cost (p. 769).
- Time complexity **O(3^n)** (p. 769).
- **Interesting sort orders**: a sort order is interesting if a later operation could use it, e.g. r1 ⋈ r2 ⋈ r3 sorted on attributes shared with r4 or r5, but not on attributes shared only by r1 and r2. Merge join may cost more but give such an order. `bestplan` is then indexed by [S, o]; the sort cost is added for sort-merge join only when an input is not already sorted (p. 770).
- There are 2^n subsets and few interesting orders, so about 2^n expressions are stored and cost stays O(3^n). For n = 10 that is about **59,000** versus 17.6 billion, and storage is one join order per interesting order of each of **1024** subsets. Common joins have fewer than 10 relations (p. 770).
- **Two improvements** (p. 770): Figure 16.7 considers each division twice (either half can be S1); only run the loop when the alphabetically smallest relation of S1 is smaller than that of S − S1. It also considers Cartesian products (e.g. S = {r1, r3} with no join condition); generating only Cartesian-product-free divisions saves a great deal of time.

**16.4.2 Cost-Based Optimization with Equivalence Rules**

- Join-order selection handles inner joins of a set of relations. Aggregation, outer join and nested queries need equivalence rules, which can be added for new operators such as top-K (p. 771).
- **Physical equivalence rules** transform a logical operation (join) into a physical one (hash join, nested-loops join). Adding them lets the enumeration of Section 16.2.4 generate all evaluation plans (p. 771).
- Making this efficient requires (p. 771):
  1. A space-efficient representation that avoids copying shared subexpressions.
  2. Efficient detection of duplicate derivations of the same expression.
  3. Dynamic programming by **memoization**: store the optimal plan of a subexpression the first time and return it on later requests.
  4. Pruning: track the cheapest plan found so far for each subexpression and drop costlier ones.
- The approach was pioneered by the **Volcano** research project; the **SQL Server** optimizer is based on it (p. 771). (Its successor Cascades is named only in the chapter's Further Reading, which this summary does not cover.)

**16.4.3 Heuristics in Optimization**

- Cost-based optimization is itself costly, so optimizers use heuristics (pp. 771–772).
- **Perform selection operations as early as possible.** A heuristic optimizer applies it without checking cost. It usually, not always, helps: for σ_θ(r ⋈ s) with θ on s only, if r is tiny, s has an index on the join attributes but not on θ's attributes, selecting early forces a scan of all of s; joining through the index and filtering afterwards is cheaper. The dynamic-programming algorithm handles this case (p. 772).
- **Perform projections early.** Selections usually go before projections, since they can shrink relations greatly and enable index access. This heuristic also does not always reduce cost (p. 772).
- Join-order optimizers typically apply heuristic transformations to non-join constructs and cost-based join ordering to subexpressions with only joins and selections (p. 772).
- **System R** (footnote 3: one of the first SQL implementations; pioneered cost-based join ordering) considers only **left-deep join orders**, where the right operand of each join is one of the initial relations. They suit pipelining: the right operand is stored, so only one input per join is pipelined (pp. 772–773).
- Considering all left-deep orders takes O(n!); with dynamic programming System R finds the best in **O(n·2^n)**, compared with O(3^n) for all orders. System R pushes selections and projections down heuristically (p. 773).
- An **Oracle** heuristic (in some versions): for an n-way join consider n left-deep plans, each starting with a different relation, repeatedly choosing the "best" next relation by ranking access paths; choose nested-loop or sort-merge per join; finally pick a plan minimizing the number of nested-loop joins without an index on the inner relation and the number of sort-merge joins (p. 773).
- System R and its successor **Starburst** use a hierarchical procedure based on SQL's **nested blocks**, optimizing each block separately. IBM DB2 and Oracle follow this with extensions for aggregation. For compound queries (∪, ∩, −) each component is optimized separately and the plans combined (pp. 773–774).
- **Cost budget**: optimization stops when the budget is exceeded and returns the best plan so far. The budget may be set dynamically: smaller if a cheap plan has been found, larger if the best plan is expensive. Optimizers often first apply cheap heuristics, then start full cost-based optimization with a budget based on the heuristic plan (p. 774).
- **Plan caching**: many applications run the same query with different constants (e.g. a student's registered courses for each student ID). The query is optimized once with the first constants and the cached plan is reused with new constants, even though the optimal plan might differ. Footnote 4: for one student ID the plan is almost certainly the same, but a range of IDs could have different optimal plans for small and large ranges (p. 774).
- Cost-based optimization overhead is usually more than offset by execution savings, especially for queries run regularly, so most commercial systems have relatively sophisticated optimizers (p. 774).

**16.4.4 Optimizing Nested Subqueries**

- SQL conceptually treats `where` subqueries as functions taking parameters (**correlation variables** from the outer query) and returning a value or a set (pp. 774–775). Example: names of instructors who taught in 2019:

```sql
select name
from instructor
where exists (select *
              from teaches
              where instructor.ID = teaches.ID
                and teaches.year = 2019);
```

- Conceptually SQL forms the product of the outer `from` relations and tests the `where` predicates per tuple. In practice join and selection predicates are applied first, and subquery predicates later, by invoking the subquery as a function (p. 775).
- **Correlated evaluation** (invoking the subquery per outer tuple) is inefficient and may cause many random I/Os, so optimizers transform subqueries into joins where possible, and otherwise optimize them separately and evaluate them correlated (p. 775).
- `Π_name(instructor ⋈_{instructor.ID=teaches.ID ∧ teaches.year=2019} teaches)` is **not** correct: with multiset semantics an instructor with several 2019 sections appears several times; with set semantics two instructors with the same name appear once instead of twice. The set version would be correct if the output contained the key ID (pp. 775–776).
- The **multiset semijoin** r ⋉_θ s: a tuple r_i appearing n times in r appears n times in the result if at least one s_j satisfies θ with it, otherwise not at all. The set version is Π_R(r ⋈_θ s) (p. 776). The query becomes:

```text
Π_name(instructor ⋉_{instructor.ID=teaches.ID ∧ teaches.year=2019} teaches)
≡ Π_name(instructor ⋉_{instructor.ID=teaches.ID} (σ_{teaches.year=2019}(teaches)))
```

  The `in` form (`where instructor.ID in (select teaches.ID from teaches where teaches.year = 2019)`) translates to the same expression (p. 776).
- The **multiset anti-semijoin** (anti-join) r ▷_θ s: r_i appears n times if **no** s_j satisfies θ with it, otherwise not at all. It handles `not exists` (pp. 776–777):

```text
Π_name(instructor ▷_{instructor.ID=teaches.ID} (σ_{teaches.year=2019}(teaches)))
```

- General form (p. 777), with P_2^1 the predicates referencing only the subquery relations s_i and P_2^2 those also referencing the outer r_i (the extraction flattened the superscripts):

```sql
select A
from r1, r2, ..., rn
where P1 and exists (select *
                     from s1, s2, ..., sm
                     where P21 and P22);
```

```text
Π_A((σ_{P1}(r1 × r2 × … × rn)) ⋉_{P_2^2} σ_{P_2^1}(s1 × s2 × … × sm))
```

  For `not exists` use anti-semijoin; for `in`, add the corresponding predicate to the semijoin predicate (p. 777).
- **Decorrelation** is replacing a nested query by a join, semijoin or anti-semijoin. Semijoin and anti-semijoin are implemented by modified join algorithms (p. 777).
- **Scalar subquery with aggregation**: instructors with more than one section in 2019 (p. 777):

```sql
select name
from instructor
where 1 < (select count(*)
           from teaches
           where instructor.ID = teaches.ID
             and teaches.year = 2019);
```

```text
Π_name(instructor ⋉_{(instructor.ID=TID) ∧ (1<cnt)}
       (ID as TID γ_{count(*) as cnt}(σ_{year=2019}(teaches))))
```

  The correlation predicate moves into the semijoin condition, the aggregation is grouped by ID, and `1 < (subquery)` becomes a semijoin predicate (pp. 777–778).
- Decorrelation is harder with aggregation or scalar subqueries, and sometimes impossible: a scalar subquery returning more than one row raises a runtime exception, which a decorrelated query cannot reproduce. Ideally decorrelation is cost-based; some optimizers express it as equivalence rules on extended algebra. Many optimizers decorrelate only a little, so avoid complex nested subqueries where possible (p. 778).

### 16.5 Materialized Views

- A **materialized view** has its contents computed and stored. It is redundant data, but reading it is often much cheaper than recomputing it (p. 778).

```sql
create view department_total_salary(dept_name, total_salary) as
select dept_name, sum(salary)
from instructor
group by dept_name;
```

  Materialized, a department's total is a single-tuple lookup instead of reading and summing all its instructors. Footnote 5: for total sales per product over tens of millions of sales tuples the difference can be many orders of magnitude (pp. 778–779).

**16.5.1 View Maintenance**

- **View maintenance** keeps a materialized view consistent with the underlying data (p. 779).
- Options: manually written code in every update path (error prone); triggers on insert, delete and update, simplistically recomputing the whole view; or **incremental view maintenance**, modifying only the affected parts (p. 779).
- Modern systems maintain declared materialized views incrementally without user triggers (p. 779).
- **Immediate view maintenance** runs as part of the updating transaction (most systems). **Deferred view maintenance** postpones it (e.g. nightly), reducing update overhead, but the view may be inconsistent with its base relations (p. 779).

**16.5.2 Incremental View Maintenance**

- Updates are treated as delete followed by insert, so only inserts and deletes matter. The inserts and deletes to a relation or expression are its **differential** (pp. 779–780).
- **16.5.2.1 Join**, v = r ⋈ s (p. 780): inserting i_r gives r_new = r_old ∪ i_r and v_new = v_old ∪ (i_r ⋈ s); deleting d_r gives v_new = v_old − (d_r ⋈ s). Changes to s are symmetric.
- **16.5.2.2 Selection**, v = σ_θ(r): v_new = v_old ∪ σ_θ(i_r) and v_new = v_old − σ_θ(d_r) (p. 780).
- **Projection**, v = Π_A(r), is harder. With R = (A, B) and r = {(a, 2), (a, 3)}, Π_A(r) = {(a)}. Deleting (a, 2) must not delete (a), since it is still derived from (a, 3). Keep a **count** per projected tuple: on delete decrement and remove at 0; on insert increment, or add with count 1 (pp. 780–781).
- **16.5.2.3 Aggregation** (pp. 781–782):
  - **count**, v = G γ_{count(B)}(r): insert adds (t.G, 1) or increments; delete decrements and removes the group at 0.
  - **sum**, v = G γ_{sum(B)}(r): insert adds (t.G, t.B) with count 1, or adds t.B and increments the count; delete subtracts t.B and decrements, removing the group at 0. Without the count, a sum of 0 cannot be told apart from an emptied group.
  - **avg**: cannot be updated directly (it depends on the group size), so maintain sum and count and divide.
  - **min, max**: inserts are easy. Deleting the current minimum requires looking at the other tuples of the group; an ordered index on (G, B) helps find the new minimum efficiently.
- **16.5.2.4 Other operations**: for v = r ∩ s, an insert into r is added to v if present in s; a delete from r is removed from v if present. Union and difference are similar. Outer joins are like joins with extra work for s tuples that lose or gain matches in r (p. 782).
- **16.5.2.5 Handling expressions**: derive incremental changes bottom-up. For E1 ⋈ E2 with i_r inserted into r used only in E1, if D1 is the set inserted into E1, then D1 ⋈ E2 is inserted into E1 ⋈ E2 (p. 782).

**16.5.3 Query Optimization and Materialized Views**

- Materialized views can be treated as ordinary relations, with two extra opportunities (pp. 782–783):
  - **Rewriting queries to use materialized views**: with v = r ⋈ s, the query r ⋈ s ⋈ t may run faster as v ⋈ t. The optimizer must recognize this.
  - **Replacing a materialized view by its definition**: with v = r ⋈ s unindexed, s indexed on the common attribute B, r indexed on A, the query σ_{A=10}(v) may be best as σ_{A=10}(r) ⋈ s using the indices on r.A and s.B, rather than a full scan of v.

**16.5.4 Materialized View and Index Selection**

- **Materialized view selection** asks which views to materialize, based on the **workload** (a sequence of queries and updates reflecting typical load). A simple criterion is to minimize total workload time including view maintenance; DBAs weight queries and updates by importance (p. 783).
- Indices are similar (derived data, speed up queries, slow updates), so **index selection** is a related but simpler problem, treated in Sections 25.1.4.1 and 25.1.4.2 (p. 783).
- Tools: Microsoft SQL Server Database Tuning Assistant, IBM DB2 Design Advisor, Oracle SQL Tuning Wizard (p. 783).

### 16.6 Advanced Topics in Query Optimization

**16.6.1 Top-K Optimization**

- Queries sorted on some attributes may need only the top K results, via a `limit K` clause, other syntax, or an optimizer hint (p. 784).
- Computing everything, sorting and keeping K wastes most of the work when K is small. Approaches: pipelined plans producing results in sorted order; or estimating the highest value of the sort attributes in the top K and adding a selection to eliminate larger values, discarding extras and re-executing with a changed condition if too few tuples result (p. 784).

**16.6.2 Join Minimization**

- Queries through views may join more relations than needed. If view v joins `instructor` and `department` but a query uses only `instructor` attributes, and `instructor.dept_name` is a **not null** foreign key referencing `department`, the join can be dropped: it neither removes `instructor` tuples nor duplicates them. This is **join minimization** (p. 784).

**16.6.3 Optimization of Updates**

- Update queries often have subqueries in `set` and `where` (p. 784).
- An update with a selection on the updated column (e.g. a 10 percent raise for all employees with salary ≥ $100,000), evaluated by an index scan, may reinsert the updated tuple ahead of the scan, so it is seen and updated again, infinitely in this case. Similar issues arise with subqueries affected by the update (p. 784).
- This is the **Halloween problem** (first recognized on a Halloween day at IBM). It is avoided by first evaluating the queries defining the update, collecting the affected tuples, and updating tuples and indices last, at extra cost. Optimizers check whether it can occur: not if index attributes are unaffected, nor if values decrease while the index is scanned in increasing order. Then updates can proceed during the scan (p. 785).
- Large updates can be **batched** and applied per index, sorted in that index's order to reduce random I/O (p. 785).

**16.6.4 Multiquery Optimization and Shared Scans**

- **Multiquery optimization** exploits common subexpressions within a batch of queries, or repeated within one complex query, evaluating them once (p. 785).
- **Common subexpression elimination** (standard in compilers) computes and stores a shared subexpression and reuses it. Multiquery optimization can do better by choosing a set of plans that share more, even if not each query's individually cheapest plan (p. 785).
- **Shared scans** read a relation once from disk and pipeline it to every query that scans it, useful when many queries scan one large relation, typically a "fact table" (pp. 785–786).

**16.6.5 Parametric Query Optimization**

- Plan caching (Section 16.4.3) reuses a plan chosen for, say, the Music department for every other department. That is reasonable only if the optimal plan does not depend much on the constants (p. 786).
- In **parametric query optimization** the query is optimized without parameter values; the optimizer outputs several plans, each optimal for some possible parameter value, and stores them. At execution the cheapest stored plan for the given values is used, which is much faster than reoptimization (p. 786).

**16.6.6 Adaptive Query Processing**

- Estimates are approximations, so a chosen plan may perform very badly (p. 786).
- **Adaptive operators** choose the algorithm at run time: SQL Server's adaptive join checks the outer input's size and chooses nested loops or hash join (p. 786).
- Systems may monitor execution; if early statistics differ greatly from estimates, abort, reoptimize with the collected statistics (so the old plan is not chosen again) and restart, while avoiding repeated aborts. Ideally total cost stays close to that of the plan chosen with exact statistics (pp. 786–787).

### 16.7 Summary

- Query optimization finds a good strategy by transforming the user's query into an equivalent, cheaper one. Disk transfers are slow relative to memory and CPU, so it is worth spending considerable processing on choosing a plan (p. 787).
- Equivalence rules generate equivalent expressions systematically; the first step is finding an equivalent expression estimated to cost less (p. 787).
- Strategy choice depends on relation sizes and value distributions; systems store the number of tuples, record size and number of distinct values per attribute, and histograms often computed by sampling (p. 787).
- Statistics allow estimating result sizes and operation costs, which matters especially when several indices are available (p. 787).
- Alternative plans are generated by equivalence rules and the cheapest chosen; heuristics such as "perform selections as early as possible", "perform projections early" and "avoid Cartesian products" cut optimization cost (p. 788).
- Materialized views speed up queries and need incremental maintenance via differentials; related issues are optimizing with them and selecting them. Advanced techniques include top-K, join minimization, update optimization, multiquery and parametric optimization (p. 788).

## Key terms

| Term | Meaning |
|---|---|
| Query optimization | Selecting the most efficient query-evaluation plan among the possible strategies (p. 743) |
| Evaluation plan | Specification of the algorithm for each operation and how operations are coordinated (pp. 744, 766) |
| Pipelined / materialized edge | Output passed directly to the consumer / written to disk and read back (p. 744) |
| `explain` | Command showing the plan chosen for a query, with estimated costs in optimizer units (p. 746) |
| Equivalent expressions | Generate the same set (multiset, for SQL) of tuples on every legal database instance (p. 747) |
| Equivalence rule | Statement that two expression forms are equivalent, usable in either direction (p. 747) |
| Cascade of σ / of Π | Rule 1 / rule 3: split a conjunctive selection / keep only the outermost projection (pp. 747–748) |
| Null rejecting | θ1 evaluates to false or unknown whenever E2's attributes are null, so an outer join under σ_θ1 can become an inner join (p. 751) |
| Minimal rule set | A set where no rule can be derived from the others (p. 754) |
| Statistics n_r, b_r, l_r, f_r | Tuples, blocks, tuple size in bytes, blocking factor of r (p. 758) |
| V(A, r) | Number of distinct values of A in r, i.e. size of Π_A(r) (p. 758) |
| Histogram | Value ranges with the number of tuples in each (p. 758) |
| Equi-width / equi-depth histogram | Equal-sized ranges / boundaries chosen so each range has the same number of values (p. 759) |
| Selectivity | Probability s_i / n_r that a tuple satisfies θ_i (p. 762) |
| Join order | Order (and tree shape) in which the joins of r1 ⋈ ⋯ ⋈ rn are computed (p. 767) |
| Dynamic programming | Storing and reusing optimal subresults; here, best plan per subset of relations (p. 767) |
| Index scan / relation scan | Accessing tuples through an index / scanning the whole relation (p. 769) |
| Index-only scan | Answering from the index alone when it contains all needed attributes (p. 769) |
| Interesting sort order | A sort order of a subresult that a later operation could use (p. 770) |
| Physical equivalence rule | Rule transforming a logical operation into a physical algorithm (p. 771) |
| Memoization | Storing the optimal plan of a subexpression when first optimized and returning it on later requests (p. 771) |
| Heuristic | Rule that usually, but not always, reduces cost, applied without cost checks (p. 772) |
| Left-deep join order | Right operand of each join is one of the initial relations (p. 773) |
| Cost budget | Limit on optimization effort; the best plan so far is returned when exceeded (p. 774) |
| Plan caching | Reusing a plan optimized for the first constants when the query is run with other constants (p. 774) |
| Correlation variable | Outer-query variable used in a nested subquery (p. 775) |
| Correlated evaluation | Evaluating a subquery by invoking it for each outer tuple (p. 775) |
| Semijoin r ⋉_θ s | r tuples (with their multiplicity) that have at least one θ-match in s (p. 776) |
| Anti-semijoin (anti-join) | r tuples (with their multiplicity) that have no θ-match in s (p. 776) |
| Decorrelation | Replacing a nested query by a join, semijoin or anti-semijoin (p. 777) |
| Materialized view | View whose contents are computed and stored (p. 778) |
| View maintenance | Keeping a materialized view up to date with the underlying data (p. 779) |
| Incremental view maintenance | Updating only the affected parts of a materialized view (p. 779) |
| Immediate / deferred view maintenance | Within the updating transaction / later, e.g. at night (p. 779) |
| Differential | The inserts and deletes to a relation or expression (p. 780) |
| Workload | Sequence of queries and updates reflecting typical system load (p. 783) |
| Top-K query | Query needing only the first K results in some order (p. 784) |
| Join minimization | Dropping relations from a join that do not affect the result (p. 784) |
| Halloween problem | An update affecting the execution of the query that drives the update (p. 785) |
| Multiquery optimization | Exploiting common subexpressions across or within queries (p. 785) |
| Shared scan | One disk scan of a relation pipelined to several queries (p. 785) |
| Parametric query optimization | Optimizing without parameter values, storing plans optimal for different values (p. 786) |
| Adaptive query processing | Choosing operators or changing the plan at execution time (p. 786) |

## Highlights — must know

### The 16 equivalence rules (pp. 747–751)

| # | Rule | Statement |
|---|---|---|
| 1 | Cascade of σ | σ_{θ1∧θ2}(E) ≡ σ_{θ1}(σ_{θ2}(E)) |
| 2 | σ commutative | σ_{θ1}(σ_{θ2}(E)) ≡ σ_{θ2}(σ_{θ1}(E)) |
| 3 | Cascade of Π | Π_{L1}(Π_{L2}(…(Π_{Ln}(E))…)) ≡ Π_{L1}(E), where L1 ⊆ L2 ⊆ … ⊆ Ln |
| 4a | σ with × | σ_θ(E1 × E2) ≡ E1 ⋈_θ E2 (definition of theta join) |
| 4b | σ with ⋈_θ | σ_{θ1}(E1 ⋈_{θ2} E2) ≡ E1 ⋈_{θ1∧θ2} E2 |
| 5 | ⋈_θ commutative | E1 ⋈_θ E2 ≡ E2 ⋈_θ E1 (so natural join too; attribute order ignored) |
| 6a | Natural join associative | (E1 ⋈ E2) ⋈ E3 ≡ E1 ⋈ (E2 ⋈ E3) |
| 6b | Theta join associative | (E1 ⋈_{θ1} E2) ⋈_{θ2∧θ3} E3 ≡ E1 ⋈_{θ1∧θ3} (E2 ⋈_{θ2} E3), θ2 on E2 and E3 only; conditions may be empty, so × is associative |
| 7a | σ over ⋈_θ | σ_{θ1}(E1 ⋈_θ E2) ≡ (σ_{θ1}(E1)) ⋈_θ E2, θ1 on E1 only |
| 7b | σ over ⋈_θ | σ_{θ1∧θ2}(E1 ⋈_θ E2) ≡ (σ_{θ1}(E1)) ⋈_θ (σ_{θ2}(E2)), θ1 on E1, θ2 on E2 |
| 8a | Π over ⋈_θ | Π_{L1∪L2}(E1 ⋈_θ E2) ≡ (Π_{L1}(E1)) ⋈_θ (Π_{L2}(E2)), θ uses only L1 ∪ L2 |
| 8b | Π over ⋈_θ | Π_{L1∪L2}(E1 ⋈_θ E2) ≡ Π_{L1∪L2}((Π_{L1∪L3}(E1)) ⋈_θ (Π_{L2∪L4}(E2))), L3 / L4 = join attributes of E1 / E2 not in L1 / L2. Similar for ⟕, ⟖, ⟗ |
| 9 | ∪, ∩ commutative | E1 ∪ E2 ≡ E2 ∪ E1; E1 ∩ E2 ≡ E2 ∩ E1. Set difference is not |
| 10 | ∪, ∩ associative | (E1 ∪ E2) ∪ E3 ≡ E1 ∪ (E2 ∪ E3); same for ∩ |
| 11 | σ over set ops | a. σ_θ(E1 ∪ E2) ≡ σ_θ(E1) ∪ σ_θ(E2); b. same for ∩; c. same for −; d. σ_θ(E1 ∩ E2) ≡ σ_θ(E1) ∩ E2; e. σ_θ(E1 − E2) ≡ σ_θ(E1) − E2. d/e do not hold with ∪ |
| 12 | Π over ∪ | Π_L(E1 ∪ E2) ≡ (Π_L(E1)) ∪ (Π_L(E2)), same schema |
| 13 | σ over aggregation | σ_θ(G γ_A(E)) ≡ G γ_A(σ_θ(E)) when θ uses only attributes in G |
| 14a | ⟗ commutative | E1 ⟗ E2 ≡ E2 ⟗ E1 |
| 14b | ⟕ / ⟖ exchange | E1 ⟕ E2 ≡ E2 ⟖ E1 (⟕ and ⟖ are not commutative) |
| 15 | σ over outer join | θ1 on E1 only: a. σ_{θ1}(E1 ⟕_θ E2) ≡ (σ_{θ1}(E1)) ⟕_θ E2; b. σ_{θ1}(E2 ⟖_θ E1) ≡ E2 ⟖_θ (σ_{θ1}(E1)) |
| 16 | Outer → inner join | θ1 null rejecting on E2: a. σ_{θ1}(E1 ⟕_θ E2) ≡ σ_{θ1}(E1 ⋈_θ E2); b. σ_{θ1}(E2 ⟖_θ E1) ≡ σ_{θ1}(E2 ⋈_θ E1) |

Reconstruction notes: rule 13 is printed with a missing parenthesis; rule 14a is printed `E1 ⟗ E2 ≡ E2 ⟗ E2` and rule 16b ends `E2 ⋈θ E2`, both typos for E1 on the right.

- **Null rejecting** (rule 16): e.g. θ1 = `A < 4` with A from E2 is unknown when A is null. More generally θ1 = θ11 ∧ θ21 ∧ … ∧ θk1 with at least one term `e1 relop e2`, where e1, e2 are arithmetic or string expressions using at least one attribute of E2 and relop ∈ {<, ≤, =, ≥, >} (p. 751).
- **Set vs multiset**: all rules are stated for set semantics. SQL needs the multiset versions, which are left as exercises (p. 747). This is why naive decorrelation fails (p. 775).

### Number of join orders (p. 767)

The 12 orders for n = 3:

```text
r1 ⋈ (r2 ⋈ r3)   r1 ⋈ (r3 ⋈ r2)   (r2 ⋈ r3) ⋈ r1   (r3 ⋈ r2) ⋈ r1
r2 ⋈ (r1 ⋈ r3)   r2 ⋈ (r3 ⋈ r1)   (r1 ⋈ r3) ⋈ r2   (r3 ⋈ r1) ⋈ r2
r3 ⋈ (r1 ⋈ r2)   r3 ⋈ (r2 ⋈ r1)   (r1 ⋈ r2) ⋈ r3   (r2 ⋈ r1) ⋈ r3
```

| n | (2(n − 1))! / (n − 1)! | Source |
|---|---|---|
| 3 | 4!/2! = 12 | book |
| 5 | 8!/4! = 1,680 | book |
| 7 | 12!/6! = 665,280 | book |
| 10 | 18!/9! > 17.6 billion | book |

| Search | Time | Source |
|---|---|---|
| DP over all join orders (Figure 16.7) | O(3^n); with interesting orders still O(3^n); n = 10 ≈ 59,000 | pp. 769–770 |
| All left-deep orders, exhaustive | O(n!) | p. 773 |
| Left-deep orders with DP (System R) | O(n·2^n) | p. 773 |
| Subsets stored | 2^n (1024 for n = 10) | p. 770 |

### Size estimation formulas (pp. 758–766)

```text
b_r = ⌈n_r / f_r⌉                                   (tuples stored together)

σ_{A=a}(r)        ≈ n_r / V(A, r)                    (uniform; a occurs in r)
                    histogram: range count / distinct values in range
                    frequent value: its stored count
σ_{A≤v}(r)        = 0                                 if v < min(A, r)
                  = n_r                               if v ≥ max(A, r)
                  ≈ n_r · (v − min(A, r)) / (max(A, r) − min(A, r))   otherwise
                  ≈ n_r / 2                           if v unknown at optimization time
selectivity of σ_{θi}(r) = s_i / n_r
σ_{θ1∧…∧θn}(r)    ≈ n_r · (s1 · s2 · … · sn) / n_r^n
σ_{θ1∨…∨θn}(r)    ≈ n_r · [1 − (1 − s1/n_r) · (1 − s2/n_r) · … · (1 − sn/n_r)]
σ_{¬θ}(r)         ≈ n_r − size(σ_θ(r))   (minus tuples where θ is unknown, if nulls)

r × s             = n_r · n_s tuples of l_r + l_s bytes
r ⋈ s, R ∩ S = ∅          = n_r · n_s
R ∩ S key of R            ≤ n_s      ( = n_s if R ∩ S is a foreign key of S referencing R )
R ∩ S = {A}, no key       ≈ min(n_r · n_s / V(A, s),  n_r · n_s / V(A, r))
                          = n_r · n_s / max(V(A, r), V(A, s))
r ⋈_θ s                   = size of σ_θ(r × s)

Π_A(r)            = V(A, r)
G γ_A(r)          = V(G, r)
r ∪ s ≤ |r| + |s|,   r ∩ s ≤ min(|r|, |s|),   r − s ≤ |r|
r ⟕ s ≤ |r ⋈ s| + |r|,   r ⟗ s ≤ |r ⋈ s| + |r| + |s|

V(A, σ_θ(r)) = 1 (A = const);  k (A in k values);  V(A, r) · s (A op v);
               else min(V(A, r), n_{σθ(r)})
V(A, r ⋈ s)  = min(V(A, r), n_{r⋈s})   if A all from r
             = min(V(A1, r) · V(A2 − A1, s), V(A1 − A2, r) · V(A2, s), n_{r⋈s})
min(A), max(A) in aggregation: min(V(A, r), V(G, r));  sum, count, avg: all distinct
```

(The conjunction formula's denominator is printed as "nnr" in the extraction, i.e. n_r^n; the A ≤ v fraction lost its layout.)

### Worked example: student ⋈ takes (p. 764)

| Statistic | Value |
|---|---|
| n_student | 5000 |
| n_takes | 10000 |
| V(ID, takes) | 2500 |
| V(ID, student) | 5000 (key) |

| Method | Estimate |
|---|---|
| Foreign key: `takes.ID` references `student`, not null (part of the primary key of `takes`) | exactly n_takes = 10000 |
| n_student · n_takes / V(ID, takes) | 5000 · 10000 / 2500 = 20000 |
| n_student · n_takes / V(ID, student) | 5000 · 10000 / 5000 = 10000 ← lower, chosen |

### FindBestPlan (Figure 16.7, p. 768)

```text
procedure FindBestPlan(S)
    if (bestplan[S].cost ≠ ∞)            /* bestplan[S] already computed */
        return bestplan[S]
    if (S contains only 1 relation)
        set bestplan[S].plan and bestplan[S].cost based on the best way of
            accessing S using selection conditions (if any) on S.
    else for each non-empty subset S1 of S such that S1 ≠ S
        P1 = FindBestPlan(S1)
        P2 = FindBestPlan(S − S1)
        for each algorithm A for joining the results of P1 and P2
            // For indexed-nested loops join, the outer relation could be P1 or P2.
            // Similarly for hash-join, the build relation could be P1 or P2.
            // We assume the alternatives are considered as separate algorithms.
            // We assume cost of A does not include cost of reading the inputs.
            if algorithm A is indexed nested loops
                Let Po and Pi denote the outer and inner inputs of A
                if Pi has a single relation ri, and ri has an index on the join attributes
                    plan = "execute Po.plan; join results of Po and ri using A",
                           with any selection condition on Pi performed as
                           part of the join condition
                    cost = Po.cost + cost of A
                else /* Cannot use indexed nested loops join */
                    cost = ∞
            else
                plan = "execute P1.plan; execute P2.plan;
                        join results of P1 and P2 using A"
                cost = P1.cost + P2.cost + cost of A
            if cost < bestplan[S].cost
                bestplan[S].cost = cost
                bestplan[S].plan = plan
    return bestplan[S]
```

- Extensions: index `bestplan` by [S, o] for interesting sort orders, adding sort cost for merge join only when an input is unsorted (p. 770).
- Optimizations: consider each split once (smallest relation of S1 < smallest of S − S1); skip Cartesian-product splits (p. 770).
- 144 vs 12 + 12: once the best plan for {r1, r2, r3} is known, its costlier orders never need to be combined with the orders for r4 and r5 (p. 767).

### Heuristics and practice (pp. 771–774)

| Technique | What it does | Caveat |
|---|---|---|
| Selections early | Push σ down | Can lose: tiny r, index on join attribute of s but not on θ (p. 772) |
| Projections early | Push Π down | Not always cheaper (p. 772) |
| Avoid Cartesian products | Named in the Summary (p. 788) | — |
| Left-deep only (System R) | O(n·2^n) with DP; one pipelined input per join | May miss bushy plans (p. 773) |
| Oracle n-plan heuristic | n left-deep plans, greedy next relation by access path | Final choice heuristic (p. 773) |
| Per-block optimization (System R, Starburst, DB2, Oracle) | Optimize each nested block separately | (pp. 773–774) |
| Cost budget | Stop when exceeded; set from a heuristic plan | (p. 774) |
| Plan caching | Reuse plan for new constants | Optimal plan may differ (p. 774) |

### Decorrelation (pp. 775–778)

| SQL | Algebra |
|---|---|
| `where exists (… instructor.ID = teaches.ID and teaches.year = 2019)` | Π_name(instructor ⋉_{instructor.ID=teaches.ID} σ_{teaches.year=2019}(teaches)) |
| `where instructor.ID in (select teaches.ID … year = 2019)` | same semijoin expression |
| `where not exists (…)` | Π_name(instructor ▷_{instructor.ID=teaches.ID} σ_{teaches.year=2019}(teaches)) |
| `where 1 < (select count(*) … )` | Π_name(instructor ⋉_{(instructor.ID=TID) ∧ (1<cnt)} (ID as TID γ_{count(*) as cnt}(σ_{year=2019}(teaches)))) |

Why not a plain join: multiset join repeats instructors with several 2019 sections; set join merges two instructors with the same name. Semijoin keeps r's multiplicity exactly (pp. 775–776).

### Incremental maintenance rules (pp. 780–782)

| View | Insert i_r into r | Delete d_r from r |
|---|---|---|
| v = r ⋈ s | v_new = v_old ∪ (i_r ⋈ s) | v_new = v_old − (d_r ⋈ s) |
| v = σ_θ(r) | v_new = v_old ∪ σ_θ(i_r) | v_new = v_old − σ_θ(d_r) |
| v = Π_A(r) | count + 1, or add (t.A) with count 1 | count − 1, remove at 0 |
| G γ_{count(B)}(r) | add (t.G, 1) or count + 1 | count − 1, remove group at 0 |
| G γ_{sum(B)}(r) | add (t.G, t.B) with count 1, or sum + t.B, count + 1 | sum − t.B, count − 1, remove at 0 |
| G γ_{avg(B)}(r) | maintain sum and count; avg = sum / count | same |
| G γ_{min(B)}(r) / max | easy, like sum | if the min/max is deleted, rescan the group; index on (G, B) helps |
| v = r ∩ s | add if present in s | delete from v if present |

## Illustrations

Figure 16.1, equivalent expressions (p. 744):

```text
(a) Initial expression tree              (b) Transformed expression tree

        Π name,title                            Π name,title
             |                                       |
     σ dept_name=Music                               ⋈
             |                                 /          \
             ⋈                     σ dept_name=Music       ⋈
          /     \                         |             /      \
  instructor     ⋈                   instructor    teaches   Π course_id,title
               /    \                                              |
         teaches   Π course_id,title                             course
                        |
                      course
```

Figure 16.2, an evaluation plan for Figure 16.1(b) (p. 745):

```text
                 Π name,title   (sort to remove duplicates)
                       |
                 ⋈ (merge join)
                /              \
           sort ID            sort ID
              |                  |
   σ dept_name=Music        ⋈ (hash join)
     (use index 1)          /           \
          |             teaches     Π course_id,title
      instructor                          |
                                        course
   all edges pipelined
```

Figure 16.3, three equivalences pictured (p. 748):

```text
Rule 5:      ⋈θ                 ⋈θ
            /  \       ≡       /  \
          E1    E2           E2    E1

Rule 6.a:      ⋈                ⋈
              / \              / \
             ⋈   E3    ≡     E1   ⋈
            / \                  / \
          E1   E2              E2   E3

Rule 7.a:     σθ                     ⋈
               |                    / \
               ⋈        ≡         σθ   E2
              / \                  |
            E1   E2               E1
           (if θ only has attributes from E1)
```

Figure 16.4(b), tree after multiple transformations (p. 753):

```text
                    Π name,title
                         |
                         ⋈
                    /         \
                   ⋈        Π course_id,title
               /       \             |
  σ dept_name=Music   σ year=2017  course
          |                |
     instructor         teaches
```

Equi-width vs equi-depth histogram over values 1–25 (Figure 16.6 and p. 759; the figure's bar heights are not recoverable from the extraction):

```text
equi-width (Figure 16.6):  [1–5] [6–10] [11–15] [16–20] [21–25]   + count per range
equi-depth (p. 759):        <4 | 4–7 | 8–13 | 14–18 | ≥19          each range = 1/5 of tuples
                            stored as boundaries (4, 8, 14, 19) + total tuple count
```

Dynamic-programming recursion of FindBestPlan for S = {r1, r2, r3} (derived from Figure 16.7, not a book figure):

```text
FindBestPlan({r1,r2,r3})
 ├─ split {r1} | {r2,r3}  → best({r1}) + best({r2,r3}) + join cost
 ├─ split {r2} | {r1,r3}  → ...
 ├─ split {r3} | {r1,r2}  → ...
 └─ (mirror splits, skipped by the ri < rj check)
 best({r2,r3}) computed once, stored in bestplan, reused if needed again
```

Figure 16.8, left-deep and non-left-deep join trees (p. 773). Panel (a) is as described in the text; panel (b) is reconstructed from the figure's layout and may differ in detail:

```text
(a) Left-deep join tree                (b) Non-left-deep join tree

              ⋈                                  ⋈
             / \                              /     \
            ⋈   r5                           ⋈       ⋈
           / \                              / \     / \
          ⋈   r4                           ⋈   r3  r4  r5
         / \                              / \
        ⋈   r3                          r1   r2
       / \
     r1   r2
 right input of every join is a base relation
```

Halloween problem (p. 784; the salary values in the index line are illustrative, the book gives only the update):

```text
update: salary := salary * 1.1 where salary >= 100000, driven by an index scan on salary

index on salary (ascending)  ... 100000 ... 105000 ... 110000 ... 121000 ...
                                   ^ scan here
tuple 100000 → updated to 110000 → reinserted AHEAD of the scan → seen again → 121000 → ...
fix: collect affected tuples first, update last;  or safe if index attrs unchanged,
     or values decrease while scanning in increasing order
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 16 | Elmasri & Navathe |
|---|---|---|
| Framing | Optimization as three interleaved steps: equivalent expressions, annotation into plans, cost estimation (§16.1) | Ch 18 intro and §19.1: scanner/parser → query tree → heuristic rewrite → plan; "optimization" called a misnomer (p. 691) |
| Equivalence rules | 16 rules, including aggregation (13), outer joins (14–16), null-rejecting predicates, and the non-associativity of ⟕ (§16.2.1) | 15 general transformation rules plus De Morgan's laws (§19.1.2); no rules for aggregation or outer joins. Numbering differs, e.g. E&N rule 12 (σ + × → ⋈) is Silberschatz rule 4a, E&N rule 6 is rule 7 |
| Heuristic algorithm | Heuristics stated as rules of thumb (selections early, projections early) with a counterexample (§16.4.3) | Six-step heuristic algebraic optimization algorithm with the EMPLOYEE/WORKS_ON/PROJECT worked example (§19.1.2) |
| Statistics notation | n_r, b_r, l_r, f_r, V(A, r) | r, b, R, bfr, NDV(A, R), selectivity sl, selection cardinality s (§19.3.2) |
| Histograms | Equi-width vs equi-depth; most-frequent values; sampling (Note 16.2) | Equi-width vs equi-height, equi-height considered better (§19.3.3) |
| Selection size | n_r / V(A, r); range formula; conjunction, disjunction, negation formulas (§16.3.2) | s = r / NDV(A, R); range ≈ half the records or from histogram (§19.3.2); no disjunction formula in the summary |
| Join size | min of n_r · n_s / V(A, s) and n_r · n_s / V(A, r), with student ⋈ takes numbers (§16.3.3) | js = 1 / max(NDV(A, R), NDV(B, S)), jc = js · \|R\| · \|S\| (§19.5): same rule in selectivity form; also semi-/anti-join selectivity (§19.5.1), absent here |
| Cost formulas for σ and ⋈ | In Chapter 15, not here | S1–S10 and J1–J4 in §19.4–19.5 with EMPLOYEE/DEPARTMENT worked costs |
| Join order count | (2(n − 1))!/(n − 1)! join orders (§16.4.1) | Same formula for bushy trees, plus n! left-deep and Table 19.1 (§19.5.3) |
| DP join ordering | Full pseudocode (Figure 16.7) over all splits: O(3^n); left-deep (System R) O(n·2^n) | 5-way example 6 + 6 vs 36; states O(3^n) for the extended left-deep algorithm (§19.5.5): the two books attribute O(3^n) to different search spaces |
| Equivalence-rule optimizers | Physical equivalence rules, memoization, Volcano, SQL Server (§16.4.2) | Not covered in this form; Oracle's CBQT framework instead (§19.9) |
| Nested subqueries | Semijoin/anti-semijoin defined with multiset semantics, general translation, scalar aggregate subquery (§16.4.4) | Unnesting to join, semi-join, anti-join (§19.2.2); view merging and GROUP-BY view merging (§19.2.3), not in this chapter |
| Materialized views | Incremental rules per operator, query rewriting, view/index selection tools (§16.5) | Same incremental rules, refresh strategies immediate/lazy/periodic (§19.2.4) |
| Plan display | Note 16.1: `explain` per system | §19.7.1: `EXPLAIN` per system, with more PostgreSQL options |
| Plan caching, parametric, top-K | §16.4.3, §16.6.5, §16.6.1 | §19.7.3, §19.7.4 |
| Join minimization | §16.6.2 (not-null foreign key) | Semantic query optimization §19.10 gives the same FK-based join elimination |
| Updates, Halloween problem, multiquery, shared scans, adaptive processing | §16.6.3–16.6.6 | Not covered in the Ch 19 summary |
| Data warehouses, Oracle internals | — | Star transformation (§19.8), Oracle optimizer overview (§19.9) |
| Query processing algorithms | Silberschatz Ch 15 | [Ch 18](../course_book/ch18-query-processing-strategies.md): external sort, S1–S10, J1–J4, pipelining (§18.7) |

Silberschatz is the better reference for **equivalence rules with outer joins and aggregation**, the **exact size-estimation formulas** (including disjunction and distinct-value propagation), the **full DP pseudocode**, and **multiset-correct decorrelation**. Elmasri gives the **block-access cost formulas** with worked numbers, the **six-step heuristic algorithm**, and **semantic / warehouse-specific** transformations.

## Common pitfalls

- **Equivalent does not mean cheaper.** A rule only states equivalence; cost decides which side to use (p. 752).
- **Equivalence is per legal instance and per set vs multiset.** SQL needs multiset equivalence; a set-valid rewrite can change duplicate counts (pp. 747, 775).
- **σ cannot be pushed into the null-padded side of an outer join.** σ_{year=2017}(instructor ⟕ teaches) ≠ instructor ⟕ σ_{year=2017}(teaches); the null-rejecting selection lets the outer join become an inner join instead (p. 751).
- **Outer joins are not associative**, unlike inner joins (pp. 751–752).
- **Set difference is not commutative**, and σ_θ(E1 − E2) ≡ σ_θ(E1) − E2 does not hold with ∪ in place of − (p. 750).
- **Pick the lower join estimate**, n_r · n_s / max(V(A, r), V(A, s)), not the higher one (p. 763).
- **Conjunction divides by n_r^n, not n_r**: the n selectivities are multiplied, then multiplied by n_r (p. 762).
- **Disjunction is not a plain sum**: use 1 − Π(1 − s_i/n_r) (p. 762).
- **Join-order count**: (2(n − 1))!/(n − 1)! counts all orders, including the commuted ones; n! counts only left-deep orders (pp. 767, 773).
- **O(3^n) vs O(n·2^n)**: the first is DP over all join orders, the second System R's DP over left-deep orders (pp. 769, 773).
- **DP join cost excludes reading inputs**, except that indexed nested loops includes the index lookups and does not scan the inner (p. 769).
- **"Selections early" is a heuristic**, not a theorem; it can lose when the join can use an index and the selection cannot (p. 772).
- **A plain join is not a correct decorrelation of `exists`**: use semijoin; `not exists` needs anti-semijoin (pp. 775–777).
- **Projection and sum views need counts** to know when a tuple or group disappears; avg is maintained as sum and count (pp. 780–782).
- **Deferred view maintenance can leave the view inconsistent** with its base relations (p. 779).
- **Plan caching reuses a plan for new constants**, which may be suboptimal; parametric optimization stores several plans (pp. 774, 786).

## Self-check

1. State rules 7.a and 16.a and explain why σ_{year=2017}(instructor ⟕ teaches) cannot be rewritten as instructor ⟕ σ_{year=2017}(teaches).
2. Show with the book's r, s, t that left outer join is not associative.
3. Using the student ⋈ takes statistics, compute both uniform estimates of the join size. Which is chosen, and how does it compare with the foreign-key answer?
4. Give the estimate for σ_{A≤v}(r) in all three cases, and the estimate when v is unknown at optimization time.
5. Write the estimated sizes of a conjunctive and of a disjunctive selection in terms of s_i and n_r.
6. How many join orders are there for 3, 5, 7 and 10 relations? Why does dynamic programming need only 12 + 12 instead of 144 checks for (r1 ⋈ r2 ⋈ r3) ⋈ r4 ⋈ r5?
7. What is an interesting sort order, and how does it change the `bestplan` array?
8. Give the time complexities of Figure 16.7 and of System R's left-deep search, and one reason left-deep trees are convenient.
9. Why is Π_name(instructor ⋈_{instructor.ID=teaches.ID ∧ teaches.year=2019} teaches) not a correct translation of the `exists` query, and what is?
10. How is a materialized view G γ_{sum(B)}(r) maintained on insert and delete, and why is a count stored?
11. What is the Halloween problem, and when can the optimizer skip the expensive fix?

<details><summary>Answers</summary>

1. 7.a: σ_{θ1}(E1 ⋈_θ E2) ≡ (σ_{θ1}(E1)) ⋈_θ E2 when θ1 uses only E1. 16.a: σ_{θ1}(E1 ⟕_θ E2) ≡ σ_{θ1}(E1 ⋈_θ E2) when θ1 is null rejecting on E2. In the outer join an instructor who teaches nothing gets a null `year`; `null = 2017` is unknown, so σ removes the tuple. After pushing σ into `teaches`, the left outer join still pads and keeps that instructor. The correct rewrite is σ_{year=2017}(instructor ⋈ teaches) (pp. 749, 751).
2. r(A, B) = {(1, 1)}, s(B, C) = {(1, 1)}, t(A, C) empty. (r ⟕ s) ⟕ t = {(1, 1, 1)}. s ⟕ t = {(null, 1, 1)}, and r ⟕ that = {(1, 1, null)} because A = 1 does not match null (p. 752).
3. 5000 · 10000 / 2500 = 20000 and 5000 · 10000 / 5000 = 10000. The lower, 10000, is chosen, and it equals the exact foreign-key answer n_takes = 10000 (p. 764).
4. 0 if v < min(A, r); n_r if v ≥ max(A, r); otherwise n_r · (v − min(A, r)) / (max(A, r) − min(A, r)). If v is unknown, n_r / 2 (pp. 760–762).
5. Conjunction: n_r · (s1 · s2 · … · sn) / n_r^n. Disjunction: n_r · [1 − (1 − s1/n_r)(1 − s2/n_r)…(1 − sn/n_r)] (p. 762).
6. (2(n − 1))!/(n − 1)!: 12, 1680, 665,280, and more than 17.6 billion. Once the best order for {r1, r2, r3} is found, the other 11 need not be combined with the 12 orders for joining r4 and r5, so 12 + 12 suffice (p. 767).
7. A sort order of a subresult that could be useful for a later operation, e.g. r1 ⋈ r2 ⋈ r3 sorted on attributes shared with r4 or r5. `bestplan` is indexed by [S, o] so that the best plan for each subset and each interesting order is kept (p. 770).
8. O(3^n) for Figure 16.7 (also with interesting orders); O(n·2^n) for System R's DP over left-deep orders (O(n!) without DP). In a left-deep tree the right operand of each join is a stored relation, so only one input per join is pipelined (pp. 769–770, 773).
9. With multiset semantics an instructor teaching several 2019 sections appears several times; with set semantics two instructors with the same name appear once instead of twice. The correct form uses the multiset semijoin: Π_name(instructor ⋉_{instructor.ID=teaches.ID} (σ_{teaches.year=2019}(teaches))) (pp. 775–776).
10. Insert t: if group t.G is absent, add (t.G, t.B) with count 1; otherwise add t.B to the sum and 1 to the count. Delete t: subtract t.B and 1; remove the group when the count is 0. Without the count, a sum of 0 cannot be told apart from a group whose last tuple was deleted (p. 781).
11. An update affects the execution of the query that drives it, e.g. a 10 percent raise for salaries ≥ $100,000 driven by an index scan reinserts updated tuples ahead of the scan, updating them again (infinitely here). The fix collects affected tuples first and updates last. It can be skipped when the update does not affect index attributes, or when values decrease while the index is scanned in increasing order (pp. 784–785).

</details>
