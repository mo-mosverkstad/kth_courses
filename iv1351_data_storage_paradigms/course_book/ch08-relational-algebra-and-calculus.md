# Chapter 8 — The Relational Algebra and Relational Calculus

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 3: The Relational Data Model and SQL · pp. 239–288
> **IV1351 relevance:** Core for Lecture 2 and Quiz 1 (fundamental operators, algebraic laws, translating SQL to algebra); the algebra is also the basis of query optimisation (Lecture 8).

## At a glance

- The formal relational model has two query languages: the relational algebra (a procedural sequence of operations) and the relational calculus (a declarative statement of what the result must contain). Both were developed before SQL (pp. 239–240).
- The algebra matters for three reasons: it is the formal foundation of relational operations, it is the basis for implementing and optimizing queries inside an RDBMS, and some of its concepts are built into SQL (p. 239).
- Every algebra operation takes relations and returns a relation, so operations can be nested into relational algebra expressions. The algebra is a closed system (pp. 239, 261).
- Operations fall into set operations (∪, ∩, −, ×) and relation-specific ones (σ, π, ⋈, ÷, ρ). The set {σ, π, ∪, ρ, −, ×} is complete; all other original operations can be derived from it (pp. 240, 255).
- Extensions cover practical needs the original algebra cannot: generalized projection, aggregate functions with grouping (ℑ), recursive closure, outer joins and outer union (pp. 259–265).
- Tuple relational calculus (variables range over tuples) is the basis of SQL. Domain relational calculus (variables range over attribute values) is the basis of QBE. Basic algebra and safe calculus have identical expressive power (pp. 240–241, 268, 279).

Notation used in this summary: subscripts are written with an underscore, so `σ_{Dno=4}(EMPLOYEE)` is σ with subscript Dno=4, and `R ⋈_{A=B} S` is a join on A = B. The example database is COMPANY (Figure 5.6): EMPLOYEE, DEPARTMENT, DEPT_LOCATIONS, PROJECT, WORKS_ON, DEPENDENT.

## Section by section

### Chapter introduction (pp. 239–241)

- A data model needs operations as well as structures and constraints; for the formal relational model these are the relational algebra (p. 239).
- Most commercial RDBMSs offer no user interface for the algebra, but their internal modules are based on algebra operations (p. 240).
- SQL is based on tuple relational calculus but also incorporates operations from the algebra and its extensions (p. 240, footnote 1).

### 8.1 Unary Relational Operations: SELECT and PROJECT

#### 8.1.1 The SELECT Operation

- SELECT chooses the tuples that satisfy a selection condition: a filter, or a horizontal partition. It is not the SQL SELECT clause and is sometimes called RESTRICT or FILTER (p. 241, footnote 3).
- Clauses have the form `<attribute> <op> <constant>` or `<attribute> <op> <attribute>`, with op in {=, <, ≤, >, ≥, ≠}, combined with AND, OR, NOT. Unordered domains (e.g. Color) allow only = and ≠ (p. 242).
- The condition is applied to each tuple independently, so it cannot involve more than one tuple. In SQL it goes in the WHERE clause (p. 243).

#### 8.1.2 The PROJECT Operation

- PROJECT keeps certain columns and discards the rest: a vertical partition. Attributes appear in list order (pp. 243–244).
- Duplicate elimination makes the result a set. Without it the result would be a multiset (bag), which the formal model does not allow but SQL does (p. 244).

#### 8.1.3 Sequences of Operations and the RENAME Operation

- A query can be written as one nested in-line expression, or as a sequence of steps with named intermediate relations using assignment `←` (p. 245).
- Attributes can be renamed in an assignment by listing new names: `R(First_name, Last_name, Salary) ← π_{Fname, Lname, Salary}(TEMP)` (p. 245).
- Without renaming, SELECT keeps the attribute names and order of its input; PROJECT uses the names and order of the projection list (p. 245).
- The formal RENAME operator ρ has three forms (see Highlights). In SQL, renaming is done with AS aliases (pp. 245–246).

### 8.2 Relational Algebra Operations from Set Theory

#### 8.2.1 The UNION, INTERSECTION, and MINUS Operations

- These binary operations require union compatibility (type compatibility); the result takes the attribute names of the first relation (pp. 247–248).
- Example: SSNs of employees in department 5 or supervising someone there, as RESULT1 ∪ RESULT2; the duplicate 333445555 appears once (p. 247).
- SQL has UNION, INTERSECT, EXCEPT, plus multiset versions UNION ALL, INTERSECT ALL, EXCEPT ALL that keep duplicates (p. 249).

#### 8.2.2 The CARTESIAN PRODUCT (CROSS PRODUCT) Operation

- Also called CROSS JOIN, denoted ×. Operands need not be union compatible. On its own it is generally meaningless; it is useful when followed by a SELECT matching attributes from both sides (p. 249).
- The book stresses that algebra can be applied correctly and still produce results that make no sense; it is the user's job to apply meaningful operations (p. 251).
- SQL: CROSS JOIN, or two tables in FROM without a join condition in WHERE (p. 251).

### 8.3 Binary Relational Operations: JOIN and DIVISION

#### 8.3.1 The JOIN Operation

- JOIN (⋈) combines related tuples from two relations into single longer tuples; it is how relationships between relations are processed (p. 251).
- Example: manager name per department, `DEPARTMENT ⋈_{Mgr_ssn=Ssn} EMPLOYEE`. Mgr_ssn is a foreign key referencing Ssn, and referential integrity ensures matches exist (p. 251).
- Only combinations satisfying the join condition appear, unlike × which keeps all. A general condition of ANDed Ai θ Bj comparisons makes a THETA JOIN (p. 252).
- Tuples whose join attributes are NULL, or for which the condition is FALSE, do not appear, so JOIN does not necessarily preserve all information (p. 252).

#### 8.3.2 Variations of JOIN: The EQUIJOIN and NATURAL JOIN

- EQUIJOIN: only = comparisons. The result always has pairs of attributes with identical values (p. 253).
- NATURAL JOIN (*): an EQUIJOIN with the superfluous second join attribute removed. Join attributes must have the same name in both relations, otherwise rename first; renaming Dnumber to Dnum makes Dnum the join attribute of PROJECT * DEPARTMENT (p. 253).
- The natural join condition equates every pair of same-named attributes and ANDs them; `DEPARTMENT * DEPT_LOCATIONS` gives one tuple per location (p. 253).
- These are inner joins (match-and-combine). Joins can be self-joins and n-way joins, e.g. `((PROJECT ⋈_{Dnum=Dnumber} DEPARTMENT) ⋈_{Mgr_ssn=Ssn} EMPLOYEE)` (pp. 254–255).
- SQL expresses joins via WHERE conditions, nested queries, or joined tables (added in SQL2 so join conditions are separate from selection conditions) (p. 255).

#### 8.3.3 A Complete Set of Relational Algebra Operations

- {σ, π, ∪, ρ, −, ×} is complete: every other original operation can be expressed with it (p. 255).
- Intersection, joins and natural join are derivable, but they are kept because they are convenient and very common (p. 255).

#### 8.3.4 The DIVISION Operation

- DIVISION (÷) handles "for all" queries, e.g. employees who work on all the projects John Smith works on (pp. 255–256).
- It is included for convenience; most SQL RDBMSs do not implement division directly, and SQL uses a roundabout NOT EXISTS formulation (p. 257).

#### 8.3.5 Notation for Query Trees

- A query tree (query evaluation or execution tree) has input relations as leaves and operations as internal nodes. A node runs when its operands are available and is replaced by its result; execution ends at the root (p. 257).
- The tree implies an execution order: node (1) must produce results before (2), and so on. Query trees return in Chapters 18–19 on query optimization (pp. 258–259).

### 8.4 Additional Relational Operations

- These enhance the expressive power of the original algebra for common commercial requests (p. 259).

#### 8.4.1 Generalized Projection

- `π_{F1, F2, …, Fn}(R)` where each Fi is a function over attributes, possibly with arithmetic and constants. Useful for reports with computed columns (p. 259).

#### 8.4.2 Aggregate Functions and Grouping

- Aggregate functions (SUM, AVERAGE, MAXIMUM, MINIMUM, COUNT) cannot be expressed in the basic algebra; grouping applies the function per group of tuples with equal grouping-attribute values (p. 260).
- Operator `<grouping attributes> ℑ <function list> (R)`. There is no agreed notation; some authors use a script A (p. 260).

#### 8.4.3 Recursive Closure Operations

- Applies to a recursive relationship such as employee–supervisor (Super_ssn). Retrieving supervisees at a fixed level needs repeated self-joins; at all levels needs a loop unless the maximum depth is known (p. 262).
- A transitive closure operation has been proposed; SQL3 includes syntax for recursive closure (p. 262).

#### 8.4.4 OUTER JOIN Operations

- Inner joins drop tuples with no match and tuples with NULL join attributes, which loses information (p. 263).
- Outer joins keep all tuples of R, of S, or of both, padding missing attributes with NULL. All three are in SQL2 (pp. 263–264).

#### 8.4.5 The OUTER UNION Operation

- Unions two relations that are only partially compatible, R(X, Y) and S(X, Z), into T(X, Y, Z). Tuples match if t1[X] = t2[X]; unmatched tuples are padded with NULL (p. 264).
- Equivalent to a FULL OUTER JOIN when the join attributes are all the common attributes (p. 265, footnote 11).

### 8.5 Examples of Queries in Relational Algebra

- Queries Q1–Q7 on the COMPANY database; each is given one way, and many equivalent formulations exist, e.g. the INTERSECTION in Q7 could be a NATURAL JOIN (pp. 265, 268). Full expressions are in Highlights.
- When queries are optimized, the system picks the sequence of operations that corresponds to an efficient execution strategy (p. 268, footnote 12).

### 8.6 The Tuple Relational Calculus

- Calculus is nonprocedural: one declarative expression states what to retrieve, not how. The algebra is procedural because its expressions fix an order, which influences the evaluation strategy (p. 268).
- Basic algebra and relational calculus have identical expressive power. A language is relationally complete if it can express any query expressible in relational calculus (p. 268).
- Most query languages are relationally complete and more expressive than either, thanks to aggregation, grouping and ordering (p. 268).

#### 8.6.1 Tuple Variables and Range Relations

- Simple query form `{t | COND(t)}`: all tuples t for which COND(t) is TRUE. `EMPLOYEE(t)` sets the range relation; `t.Salary` means t[Salary] (p. 269).
- An expression specifies: a range relation for each tuple variable (otherwise t ranges over the whole universe), a selection condition, and the requested attributes (p. 269).

#### 8.6.2 Expressions and Formulas in Tuple Relational Calculus

- General form `{t1.Aj, t2.Ak, …, tn.Am | COND(t1, …, tn, tn+1, …, tn+m)}`. Atoms: `R(ti)`; `ti.A op tj.B`; `ti.A op c` or `c op tj.B`, with op in {=, <, ≤, >, ≥, ≠} (p. 270).
- Rule 1: every atom is a formula. Rule 2: if F1 and F2 are formulas, so are (F1 AND F2), (F1 OR F2), NOT(F1), NOT(F2). A formula is also called a well-formed formula (WFF) (pp. 270–271, footnote 13).

#### 8.6.3 The Existential and Universal Quantifiers

- Quantifiers ∃ (existential) and ∀ (universal). A tuple variable is bound if it appears in an (∃t) or (∀t) clause, otherwise free (p. 271).
- Example: in F2 = (∃t)(d.Dnumber = t.Dno), d is free and t is bound; in F3 = (∀d)(d.Mgr_ssn = '333445555'), d is bound (p. 271).
- Rule 3: (∃t)(F) is TRUE if F is TRUE for at least one tuple assigned to free t. Rule 4: (∀t)(F) is TRUE if F is TRUE for every tuple in the universe (p. 271).

#### 8.6.4 Sample Queries in Tuple Relational Calculus

- The only free variables should be those to the left of the bar. In Q1, `d.Dname = 'Research'` is a selection condition and `d.Dnumber = t.Dno` a join condition (p. 272).
- Several tuple variables can range over the same relation (Q8: employee and supervisor both over EMPLOYEE) (p. 272).
- A UNION in algebra can usually be replaced by OR in calculus (Q4) (p. 273).

#### 8.6.5 Notation for Query Graphs

- A query graph represents select-project-join queries: relation nodes (single circles), constant nodes (double circles/ovals), edges for selection and join conditions, and retrieved attributes in square brackets (p. 273).
- It has no order of execution and there is exactly one graph per query, so it is more neutral than a query tree. Query trees are now preferred because optimizers must show the order of operations (pp. 273–274).

#### 8.6.6 Transforming the Universal and Existential Quantifiers

- Swap quantifier type with negation; AND and OR swap; negated formulas become unnegated and vice versa (p. 274). Equivalences listed in Highlights.

#### 8.6.7 Using the Universal Quantifier in Queries

- For ∀ to make sense, first make the formula TRUE for all tuples not of interest: `NOT(PROJECT(x)) OR …` excludes non-PROJECT tuples, `NOT(x.Dnum=5) OR …` excludes other departments, then state the condition F2 that must hold on the rest (pp. 274–275).
- `IF (x.Dnum=5) THEN F2` is written as `NOT(x.Dnum=5) OR F2` (p. 275).

#### 8.6.8 Safe Expressions

- A safe expression is guaranteed to yield a finite result; otherwise it is unsafe. `{t | NOT(EMPLOYEE(t))}` is unsafe (p. 276).
- The domain of an expression is all constants in it plus all values in tuples of the relations it references. An expression is safe if all values in its result come from its domain (pp. 276–277).

### 8.7 The Domain Relational Calculus

- Variables range over single values from attribute domains; a result of degree n needs n domain variables (p. 277).
- QBE (IBM T. J. Watson) was developed almost at the same time as SQL (IBM San Jose); the formal domain calculus was proposed after QBE (p. 277).
- Atoms: `R(x1, x2, …, xj)` (commas may be dropped, e.g. `R(x1 x2 x3)`); `xi op xj`; `xi op c` or `c op xj` (p. 277).
- Formulas, quantifiers and free/bound rules work as in tuple calculus (p. 278).
- Every basic algebra query can be expressed in domain or tuple calculus, and every safe calculus expression can be expressed in basic algebra (p. 279).
- QBE is available as part of IBM's Query Management Facility (QMF) for DB2; Appendix C gives an overview (p. 279).

### 8.8 Summary

- Recaps the unary operators, set operations and union compatibility, × leading to JOIN and its variants, query trees, the extensions (generalized projection, aggregation, recursion, outer join, outer union), and both calculi (pp. 279–280).
- Quantifiers give the calculus its expressive power, making it equivalent to basic algebra. Basic calculus has no analog of grouping and aggregation (p. 280).

## Key terms

| Term | Meaning |
|---|---|
| Relational algebra | Basic set of operations of the formal relational model; procedural, each operation returns a relation (p. 239) |
| Selection condition | Boolean expression of comparison clauses joined by AND/OR/NOT, evaluated per tuple (p. 242) |
| Selectivity | Fraction of tuples selected by a selection condition (p. 243) |
| Duplicate elimination | PROJECT's removal of duplicate tuples so the result is a set (p. 244) |
| Multiset (bag) | Collection of tuples that may contain duplicates; allowed in SQL, not in the formal model (p. 244) |
| In-line expression vs assignment (←) | One nested expression vs a sequence of named intermediate relations (p. 245) |
| Union (type) compatibility | Same degree and pairwise equal domains; required for ∪, ∩, − (p. 247) |
| Theta join | Join with a condition of ANDed Ai θ Bj comparisons (p. 252) |
| Equijoin | Join using only = comparisons (p. 253) |
| Natural join (*) | Equijoin on all same-named attributes, keeping one copy of each join attribute (p. 253) |
| Join selectivity | Expected join result size divided by nR · nS (p. 254) |
| Inner join | Match-and-combine join that drops unmatched tuples (p. 254) |
| Complete set | {σ, π, ∪, ρ, −, ×}, from which all other original operations derive (p. 255) |
| Division (÷) | Returns the Y-values of R that appear with every tuple of S (pp. 256–257) |
| Query tree | Tree with relations as leaves and operations as internal nodes; implies execution order (p. 257) |
| Generalized projection | Projection whose list contains functions of attributes (p. 259) |
| Aggregate function (ℑ) | Operator applying SUM/AVERAGE/MAXIMUM/MINIMUM/COUNT, optionally per group (p. 260) |
| Recursive (transitive) closure | Following a recursive relationship to all levels (p. 262) |
| Outer join | Join that keeps unmatched tuples of the left, right, or both relations, padded with NULL (pp. 263–264) |
| Outer union | Union of partially compatible relations, padding missing attributes with NULL (p. 264) |
| Nonprocedural language | States what to retrieve, not how (relational calculus) (p. 268) |
| Relationally complete | Can express any query expressible in relational calculus (p. 268) |
| Tuple variable / range relation | Variable ranging over tuples; R(t) names the relation it ranges over (p. 269) |
| Free / bound variable | Bound if quantified by ∃ or ∀, otherwise free (p. 271) |
| Query graph | Order-free graph of a select-project-join query (p. 273) |
| Safe expression | Calculus expression guaranteed to give a finite result, with all values from its domain (p. 276) |
| Domain variable | Variable ranging over values of an attribute domain (domain calculus) (p. 277) |

## Highlights — must know

### SELECT σ (pp. 241–243)

- Unary; same attributes and degree as R; |σ_c(R)| ≤ |R|. Selectivity = fraction of tuples selected.
- Commutative, and a cascade of SELECTs collapses into one conjunction:

```text
σ_{<selection condition>}(R)
σ_{(Dno=4 AND Salary>25000) OR (Dno=5 AND Salary>30000)}(EMPLOYEE)

σ_{c1}(σ_{c2}(R))  =  σ_{c2}(σ_{c1}(R))
σ_{c1}(σ_{c2}(… σ_{cn}(R) …))  =  σ_{c1 AND c2 AND … AND cn}(R)
```

- SQL equivalent: `SELECT * FROM EMPLOYEE WHERE Dno=4 AND Salary>25000;`

### PROJECT π (pp. 243–245)

- Degree = number of attributes in the list; |π_L(R)| ≤ |R|, with equality if L is a superkey of R.
- Removes duplicates: in `π_{Sex, Salary}(EMPLOYEE)` the tuple <'F', 25000> appears once although it occurs twice in EMPLOYEE (p. 244).
- Cascade rule, valid only when list2 contains the attributes in list1 (otherwise the left side is incorrect). Commutativity does not hold for PROJECT (p. 244).

```text
π_{<attribute list>}(R)
π_{Lname, Fname, Salary}(EMPLOYEE)

π_{list1}(π_{list2}(R))  =  π_{list1}(R)      if list1 ⊆ list2
```

- SQL equivalent needs DISTINCT: `SELECT DISTINCT Sex, Salary FROM EMPLOYEE`.

### RENAME ρ (pp. 245–246)

```text
ρ_{S(B1, B2, …, Bn)}(R)   rename relation and attributes
ρ_{S}(R)                  rename relation only
ρ_{(B1, B2, …, Bn)}(R)    rename attributes only (Ai becomes Bi)

-- in-line vs step-by-step, same query
π_{Fname, Lname, Salary}(σ_{Dno=5}(EMPLOYEE))
DEP5_EMPS ← σ_{Dno=5}(EMPLOYEE);  RESULT ← π_{Fname, Lname, Salary}(DEP5_EMPS)
```

### UNION, INTERSECTION, MINUS (pp. 246–249)

- Require union compatibility: R(A1, …, An), S(B1, …, Bn), dom(Ai) = dom(Bi). Result uses R's attribute names.
- R ∪ S: tuples in R or S or both, duplicates eliminated. R ∩ S: tuples in both. R − S: tuples in R but not in S.

```text
R ∪ S = S ∪ R              R ∩ S = S ∩ R              (commutative)
R ∪ (S ∪ T) = (R ∪ S) ∪ T  (R ∩ S) ∩ T = R ∩ (S ∩ T)  (associative, so n-ary)
R − S ≠ S − R              (MINUS is not commutative in general)
R ∩ S = ((R ∪ S) − (R − S)) − (S − R)

RESULT ← π_{Ssn}(σ_{Dno=5}(EMPLOYEE)) ∪ π_{Super_ssn}(σ_{Dno=5}(EMPLOYEE))     -- p. 247, footnote 4
```

### CARTESIAN PRODUCT × (pp. 249–251)

- R(A1, …, An) × S(B1, …, Bm) = Q(A1, …, An, B1, …, Bm): degree n + m.
- |R × S| = nR · nS. No union compatibility required. Worked example in Illustrations.

### JOIN ⋈, EQUIJOIN, NATURAL JOIN * (pp. 251–255)

```text
R ⋈_{<join condition>} S
<join condition> ::= <cond> AND <cond> AND …     each <cond> is  Ai θ Bj,  θ ∈ {=, <, ≤, >, ≥, ≠}

DEPT_MGR ← DEPARTMENT ⋈_{Mgr_ssn=Ssn} EMPLOYEE
RESULT   ← π_{Dname, Lname, Fname}(DEPT_MGR)
PROJ_DEPT ← PROJECT * ρ_{(Dname, Dnum, Mgr_ssn, Mgr_start_date)}(DEPARTMENT)
DEPT_LOCS ← DEPARTMENT * DEPT_LOCATIONS
```

- Result has n + m attributes (natural join drops the duplicate join attributes) and between 0 and nR · nS tuples.
- Join selectivity = expected result size / (nR · nS). No condition means the join is a CARTESIAN PRODUCT.
- Theta join: any θ; equijoin: only =; natural join: equijoin on all same-named attributes, one copy kept.
- NULL join values and non-matching tuples are lost (inner join).

### Complete set and derived operations (pp. 255, 257)

```text
Complete set: {σ, π, ∪, ρ, −, ×}

R ∩ S               ≡ (R ∪ S) − ((R − S) ∪ (S − R))
R ⋈_{<cond>} S      ≡ σ_{<cond>}(R × S)
R * S               ≡ ρ, then ×, then σ, then π
R ÷ S               ≡ T1 − T2  (see DIVISION)
```

### DIVISION ÷ (pp. 255–257)

- R(Z) ÷ S(X) with X ⊆ Z and Y = Z − X. The result T(Y) contains t if R has tuples tR with tR[Y] = t and tR[X] = tS for every tS in S.
- Meaning: Y-values that appear in R combined with every tuple of S. Used for universal quantification ("all") queries.

```text
SMITH      ← σ_{Fname='John' AND Lname='Smith'}(EMPLOYEE)
SMITH_PNOS ← π_{Pno}(WORKS_ON ⋈_{Essn=Ssn} SMITH)
SSN_PNOS   ← π_{Essn, Pno}(WORKS_ON)
SSNS(Ssn)  ← SSN_PNOS ÷ SMITH_PNOS
RESULT     ← π_{Fname, Lname}(SSNS * EMPLOYEE)

-- division from π, ×, −
T1 ← π_Y(R)
T2 ← π_Y((S × T1) − R)
T  ← T1 − T2
```

### Table 8.1 — Operations of relational algebra (p. 258)

| Operation | Notation | Purpose |
|---|---|---|
| SELECT | σ_{cond}(R) | Tuples of R that satisfy the selection condition |
| PROJECT | π_{list}(R) | Only some attributes of R; removes duplicates |
| THETA JOIN | R1 ⋈_{cond} R2 | All combinations of R1 and R2 tuples satisfying the condition |
| EQUIJOIN | R1 ⋈_{cond} R2 or R1 ⋈_{(attrs1),(attrs2)} R2 | Theta join with only equality comparisons |
| NATURAL JOIN | R1 *_{cond} R2, R1 *_{(attrs1),(attrs2)} R2, or R1 * R2 | Equijoin without R2's join attributes; same-named attributes need not be specified |
| UNION | R1 ∪ R2 | Tuples in R1 or R2 or both; union compatible |
| INTERSECTION | R1 ∩ R2 | Tuples in both; union compatible |
| DIFFERENCE | R1 − R2 | Tuples in R1 not in R2; union compatible |
| CARTESIAN PRODUCT | R1 × R2 | Attributes of both, all combinations of tuples |
| DIVISION | R1(Z) ÷ R2(Y) | R(X) of tuples t[X] of R1 appearing with every tuple of R2, where Z = X ∪ Y |

### Extended operations (pp. 259–265)

```text
-- generalized projection
REPORT ← ρ_{(Ssn, Net_salary, Bonus, Tax)}(
           π_{Ssn, Salary − Deduction, 2000 * Years_service, 0.25 * Salary}(EMPLOYEE))

-- aggregate functions with grouping
<grouping attributes> ℑ <function list> (R)
ρ_{R(Dno, No_of_employees, Average_sal)}(Dno ℑ COUNT Ssn, AVERAGE Salary (EMPLOYEE))
Dno ℑ COUNT Ssn, AVERAGE Salary (EMPLOYEE)      -- columns Count_ssn, Average_salary
ℑ COUNT Ssn, AVERAGE Salary (EMPLOYEE)          -- no grouping: one tuple (8, 35125)
```

- Result has the grouping attributes plus one attribute per function; unnamed columns are `<function>_<attribute>` (p. 261).
- Duplicates are not eliminated before aggregation (so SUM and AVERAGE behave normally); NULLs are ignored. The result is a relation, not a scalar, keeping the algebra closed (p. 261).
- Results of the grouped example: Dno 5 → 4 employees, 33250; Dno 4 → 3, 31000; Dno 1 → 1, 55000 (p. 261).
- Recursive closure can only be written level by level; all levels need a loop unless the maximum depth is known (p. 262):

```text
-- recursive closure, two levels below James Borg
BORG_SSN              ← π_{Ssn}(σ_{Fname='James' AND Lname='Borg'}(EMPLOYEE))
SUPERVISION(Ssn1, Ssn2) ← π_{Ssn, Super_ssn}(EMPLOYEE)
RESULT1(Ssn)          ← π_{Ssn1}(SUPERVISION ⋈_{Ssn2=Ssn} BORG_SSN)
RESULT2(Ssn)          ← π_{Ssn1}(SUPERVISION ⋈_{Ssn2=Ssn} RESULT1)
RESULT                ← RESULT2 ∪ RESULT1
-- RESULT1 = {333445555, 987654321}; RESULT2 = {123456789, 999887777, 666884444, 453453453, 987987987}

-- outer joins
R ⟕ S   LEFT OUTER JOIN:  keep every tuple of R, pad S attributes with NULL
R ⟖ S   RIGHT OUTER JOIN: keep every tuple of S
R ⟗ S   FULL OUTER JOIN:  keep every tuple of both

TEMP   ← (EMPLOYEE ⟕_{Ssn=Mgr_ssn} DEPARTMENT)
RESULT ← π_{Fname, Minit, Lname, Dname}(TEMP)     -- non-managers get Dname = NULL

-- outer union of R(X, Y) and S(X, Z) gives T(X, Y, Z)
STUDENT(Name, Ssn, Department, Advisor)  OUTER UNION  INSTRUCTOR(Name, Ssn, Department, Rank)
  → STUDENT_OR_INSTRUCTOR(Name, Ssn, Department, Advisor, Rank)
```

- In the outer union example, a person who studies in Mathematics and teaches in Computer Science still appears twice, because Department differs. Renaming to MajorDept and WorkDept would match on (Name, Ssn) only (p. 265).

### Example queries Q1–Q7 in algebra (pp. 265–268)

```text
-- Q1: name and address of employees in the 'Research' department
RESEARCH_DEPT ← σ_{Dname='Research'}(DEPARTMENT)
RESEARCH_EMPS ← (RESEARCH_DEPT ⋈_{Dnumber=Dno} EMPLOYEE)
RESULT        ← π_{Fname, Lname, Address}(RESEARCH_EMPS)
-- in-line:
π_{Fname, Lname, Address}(σ_{Dname='Research'}(DEPARTMENT ⋈_{Dnumber=Dno}(EMPLOYEE)))

-- Q2: Stafford projects: number, controlling dept, manager's last name, address, birth date
STAFFORD_PROJS ← σ_{Plocation='Stafford'}(PROJECT)
CONTR_DEPTS    ← (STAFFORD_PROJS ⋈_{Dnum=Dnumber} DEPARTMENT)
PROJ_DEPT_MGRS ← (CONTR_DEPTS ⋈_{Mgr_ssn=Ssn} EMPLOYEE)
RESULT         ← π_{Pnumber, Dnum, Lname, Address, Bdate}(PROJ_DEPT_MGRS)

-- Q3: employees who work on ALL projects controlled by department 5
DEPT5_PROJS      ← ρ_{(Pno)}(π_{Pnumber}(σ_{Dnum=5}(PROJECT)))
EMP_PROJ         ← ρ_{(Ssn, Pno)}(π_{Essn, Pno}(WORKS_ON))
RESULT_EMP_SSNS  ← EMP_PROJ ÷ DEPT5_PROJS
RESULT           ← π_{Lname, Fname}(RESULT_EMP_SSNS * EMPLOYEE)

-- Q4: projects involving a 'Smith' as worker or as manager of the controlling dept
SMITHS(Essn)            ← π_{Ssn}(σ_{Lname='Smith'}(EMPLOYEE))
SMITH_WORKER_PROJS      ← π_{Pno}(WORKS_ON * SMITHS)
MGRS                    ← π_{Lname, Dnumber}(EMPLOYEE ⋈_{Ssn=Mgr_ssn} DEPARTMENT)
SMITH_MANAGED_DEPTS(Dnum) ← π_{Dnumber}(σ_{Lname='Smith'}(MGRS))
SMITH_MGR_PROJS(Pno)    ← π_{Pnumber}(SMITH_MANAGED_DEPTS * PROJECT)
RESULT                  ← (SMITH_WORKER_PROJS ∪ SMITH_MGR_PROJS)

-- Q5: employees with two or more dependents (needs ℑ; not basic algebra)
T1(Ssn, No_of_dependents) ← Essn ℑ COUNT Dependent_name (DEPENDENT)
T2                        ← σ_{No_of_dependents>2}(T1)
RESULT                    ← π_{Lname, Fname}(T2 * EMPLOYEE)

-- Q6: employees with no dependents (MINUS)
ALL_EMPS            ← π_{Ssn}(EMPLOYEE)
EMPS_WITH_DEPS(Ssn) ← π_{Essn}(DEPENDENT)
EMPS_WITHOUT_DEPS   ← (ALL_EMPS − EMPS_WITH_DEPS)
RESULT              ← π_{Lname, Fname}(EMPS_WITHOUT_DEPS * EMPLOYEE)
-- in-line:
π_{Lname, Fname}((π_{Ssn}(EMPLOYEE) − ρ_{Ssn}(π_{Essn}(DEPENDENT))) * EMPLOYEE)

-- Q7: managers with at least one dependent (INTERSECTION)
MGRS(Ssn)           ← π_{Mgr_ssn}(DEPARTMENT)
EMPS_WITH_DEPS(Ssn) ← π_{Essn}(DEPENDENT)
MGRS_WITH_DEPS      ← (MGRS ∩ EMPS_WITH_DEPS)
RESULT              ← π_{Lname, Fname}(MGRS_WITH_DEPS * EMPLOYEE)
```

- Q5 assumes dependents of one employee have distinct Dependent_name values. The book prints the condition as `> 2` although the query text says "two or more" (p. 267).
- Q1 alternatives: reverse the order of JOIN and SELECT, or rename and use NATURAL JOIN (p. 266).

### Tuple relational calculus (pp. 268–277)

```text
{t | COND(t)}
{t | EMPLOYEE(t) AND t.Salary>50000}
{t.Fname, t.Lname | EMPLOYEE(t) AND t.Salary>50000}
Q0: {t.Bdate, t.Address | EMPLOYEE(t) AND t.Fname='John' AND t.Minit='B' AND t.Lname='Smith'}
Q1: {t.Fname, t.Lname, t.Address | EMPLOYEE(t) AND (∃d)(DEPARTMENT(d)
       AND d.Dname='Research' AND d.Dnumber=t.Dno)}
Q2: {p.Pnumber, p.Dnum, m.Lname, m.Bdate, m.Address | PROJECT(p) AND EMPLOYEE(m)
       AND p.Plocation='Stafford' AND ((∃d)(DEPARTMENT(d)
       AND p.Dnum=d.Dnumber AND d.Mgr_ssn=m.Ssn))}
Q8: {e.Fname, e.Lname, s.Fname, s.Lname | EMPLOYEE(e) AND EMPLOYEE(s) AND e.Super_ssn=s.Ssn}
Q3′ (SOME project of dept 5):
    {e.Lname, e.Fname | EMPLOYEE(e) AND ((∃x)(∃w)(PROJECT(x) AND WORKS_ON(w)
       AND x.Dnum=5 AND w.Essn=e.Ssn AND x.Pnumber=w.Pno))}
Q4: {p.Pnumber | PROJECT(p) AND (((∃e)(∃w)(EMPLOYEE(e) AND WORKS_ON(w)
       AND w.Pno=p.Pnumber AND e.Lname='Smith' AND e.Ssn=w.Essn))
     OR ((∃m)(∃d)(EMPLOYEE(m) AND DEPARTMENT(d) AND p.Dnum=d.Dnumber
       AND d.Mgr_ssn=m.Ssn AND m.Lname='Smith')))}
Q3 (ALL projects of dept 5):
    {e.Lname, e.Fname | EMPLOYEE(e) AND ((∀x)(NOT(PROJECT(x)) OR NOT(x.Dnum=5)
       OR ((∃w)(WORKS_ON(w) AND w.Essn=e.Ssn AND x.Pnumber=w.Pno))))}
Q3A: {e.Lname, e.Fname | EMPLOYEE(e) AND (NOT (∃x)(PROJECT(x) AND (x.Dnum=5)
       AND (NOT (∃w)(WORKS_ON(w) AND w.Essn=e.Ssn AND x.Pnumber=w.Pno))))}
Q6:  {e.Fname, e.Lname | EMPLOYEE(e) AND (NOT (∃d)(DEPENDENT(d) AND e.Ssn=d.Essn))}
Q6A: {e.Fname, e.Lname | EMPLOYEE(e) AND ((∀d)(NOT(DEPENDENT(d)) OR NOT(e.Ssn=d.Essn)))}
Q7:  {e.Fname, e.Lname | EMPLOYEE(e) AND ((∃d)(∃p)(DEPARTMENT(d) AND DEPENDENT(p)
       AND e.Ssn=d.Mgr_ssn AND p.Essn=e.Ssn))}
```

- Range relation: `R(t)`. Free variables appear left of the bar only; quantified variables are bound.
- Selection conditions compare to constants; join conditions compare two variables.
- Quantifier transformations (p. 274):

```text
(∀x)(P(x))            ≡ NOT (∃x)(NOT (P(x)))
(∃x)(P(x))            ≡ NOT (∀x)(NOT (P(x)))
(∀x)(P(x) AND Q(x))   ≡ NOT (∃x)(NOT (P(x)) OR NOT (Q(x)))
(∀x)(P(x) OR Q(x))    ≡ NOT (∃x)(NOT (P(x)) AND NOT (Q(x)))
(∃x)(P(x) OR Q(x))    ≡ NOT (∀x)(NOT (P(x)) AND NOT (Q(x)))
(∃x)(P(x) AND Q(x))   ≡ NOT (∀x)(NOT (P(x)) OR NOT (Q(x)))
(∀x)(P(x))            ⇒ (∃x)(P(x))
NOT (∃x)(P(x))        ⇒ NOT (∀x)(P(x))
```

- Safe expression: finite result, all result values from the expression's domain (constants in the expression plus values in referenced relations). `{t | NOT(EMPLOYEE(t))}` is unsafe (pp. 276–277).

### Domain relational calculus (pp. 277–279)

```text
{x1, x2, …, xn | COND(x1, x2, …, xn, xn+1, …, xn+m)}

EMPLOYEE(q r s t u v w x y z) = (Fname, Minit, Lname, Ssn, Bdate, Address, Sex, Salary, Super_ssn, Dno)
DEPARTMENT(l m n o)           = (Dname, Dnumber, Mgr_ssn, Mgr_start_date)
PROJECT(h i j k)              = (Pname, Pnumber, Plocation, Dnum)
DEPENDENT(l m n o p)          = (Essn, Dependent_name, Sex, Bdate, Relationship)

Q0:  {u, v | (∃q)(∃r)(∃s)(∃t)(∃w)(∃x)(∃y)(∃z)
        (EMPLOYEE(qrstuvwxyz) AND q='John' AND r='B' AND s='Smith')}
Q0A: {u, v | EMPLOYEE('John', 'B', 'Smith', t, u, v, w, x, y, z)}      -- QBE-style shorthand
Q1:  {q, s, v | (∃z)(∃l)(∃m)(EMPLOYEE(qrstuvwxyz) AND DEPARTMENT(lmno)
        AND l='Research' AND m=z)}
Q2:  {i, k, s, u, v | (∃j)(∃m)(∃n)(∃t)(PROJECT(hijk) AND EMPLOYEE(qrstuvwxyz)
        AND DEPARTMENT(lmno) AND k=m AND n=t AND j='Stafford')}
Q6:  {q, s | (∃t)(EMPLOYEE(qrstuvwxyz) AND (NOT(∃l)(DEPENDENT(lmnop) AND t=l)))}
Q6A: {q, s | (∃t)(EMPLOYEE(qrstuvwxyz) AND ((∀l)(NOT(DEPENDENT(lmnop)) OR NOT(t=l))))}
Q7:  {s, q | (∃t)(∃j)(∃l)(EMPLOYEE(qrstuvwxyz) AND DEPARTMENT(hijk)
        AND DEPENDENT(lmnop) AND t=j AND l=t)}
```

- Only u and v are free in Q0. Quantifying only variables used in conditions and dropping commas are abbreviations, not correct formal notation (p. 278, footnotes 14–15).
- `m = z` (two variables) is a join condition; `l = 'Research'` (variable vs constant) is a selection condition (p. 278).

## Illustrations

Query tree for Q2 (Figure 8.9, p. 259). Execution goes bottom-up: (1) before (2) before (3).

```text
                 π P.Pnumber, P.Dnum, E.Lname, E.Address, E.Bdate
                                   |
                         (3) ⋈ D.Mgr_ssn = E.Ssn
                            /              \
             (2) ⋈ P.Dnum = D.Dnumber       E  (EMPLOYEE)
                 /              \
  (1) σ P.Plocation='Stafford'   D  (DEPARTMENT)
                |
                P  (PROJECT)
```

Cross product vs join (Figure 8.5, pp. 250–252). EMPNAMES has 3 tuples, DEPENDENT has 7.

```text
EMPNAMES                          DEPENDENT (Essn, Dependent_name, …)
Fname     Lname    Ssn            333445555 Alice    333445555 Theodore
Alicia    Zelaya   999887777      333445555 Joy      987654321 Abner
Jennifer  Wallace  987654321      123456789 Michael  123456789 Alice
Joyce     English  453453453      123456789 Elizabeth

EMPNAMES × DEPENDENT          → 3 · 7 = 21 tuples, every dependent with every employee
σ_{Ssn=Essn}(EMPNAMES × DEPENDENT)
  = EMPNAMES ⋈_{Ssn=Essn} DEPENDENT
                              → 1 tuple:
Fname     Lname    Ssn        Essn       Dependent_name
Jennifer  Wallace  987654321  987654321  Abner
```

Division, abstract case (Figure 8.8(b), p. 256). X = {A}, Y = {B}.

```text
R (A, B)        S (A)        T = R ÷ S (B)
a1 b1           a1           b1
a2 b1           a2           b4
a3 b1           a3
a4 b1
a1 b2           b1: with a1, a2, a3  -> kept
a3 b2           b2: missing a2       -> dropped
a2 b3           b3: missing a1       -> dropped
a3 b3           b4: with a1, a2, a3  -> kept
a4 b3
a1 b4
a2 b4
a3 b4
```

In the COMPANY version (Figure 8.8(a), p. 256), SMITH_PNOS = {1, 2} and only employees 123456789 and 453453453 work on both projects, so SSNS contains exactly those two Ssns.

## Common pitfalls

- PROJECT is not commutative, and `π_{list1}(π_{list2}(R)) = π_{list1}(R)` only holds when list1 ⊆ list2; otherwise the left side is not even a valid expression (p. 244). SELECT is commutative.
- |R × S| is nR · nS (a product, not a sum), and the degree is n + m. A join result lies anywhere between 0 and nR · nS tuples (pp. 249, 254).
- Set operations need union compatibility; × and joins do not. MINUS is not commutative, while ∪ and ∩ are commutative and associative (pp. 247–249).
- Natural join equates all attributes with the same name, not just the one you had in mind. Rename first when names differ, or when same-named attributes mean different things (the outer union Department example) (pp. 253, 265).
- Division returns values that appear with every tuple of the divisor, not with any. For "some" use a join; for "all" use ÷ or a universal quantifier (pp. 256–257, 272).
- Inner joins silently drop unmatched tuples and NULL join values. Use an outer join when every tuple must appear (pp. 252, 263).
- Formal PROJECT and set operations eliminate duplicates; aggregate functions do not, and they ignore NULLs (pp. 244, 261).
- In calculus, a universal quantifier must exclude irrelevant tuples with `NOT(R(x)) OR …`, and negation without a range, as in `{t | NOT(EMPLOYEE(t))}`, produces an unsafe, infinite result (pp. 275–276).

## Self-check

1. What is the degree and maximum cardinality of R ⋈_{c} S if R has degree 4 with 10 tuples and S has degree 3 with 6 tuples?
2. Why can `π_{Sex, Salary}(EMPLOYEE)` return fewer tuples than EMPLOYEE, and when is that impossible?
3. Write R ∩ S using only operations from the complete set.
4. Express R ÷ S using π, × and −.
5. Which of σ, π, ∪, ∩, − are commutative?
6. Rewrite (∀x)(P(x)) using ∃.
7. In Q2 of the tuple calculus, which tuple variables are free and which are bound?
8. Why is `{t | NOT(EMPLOYEE(t))}` not allowed?

<details><summary>Answers</summary>

1. Degree 4 + 3 = 7; at most 10 · 6 = 60 tuples (the join's maximum is the Cartesian product size).
2. PROJECT eliminates duplicates, and (Sex, Salary) is not a key, e.g. <'F', 25000> occurs twice. If the projection list is a superkey, the result has the same number of tuples as R.
3. `R ∩ S ≡ (R ∪ S) − ((R − S) ∪ (S − R))`.
4. `T1 ← π_Y(R); T2 ← π_Y((S × T1) − R); T ← T1 − T2`.
5. σ (applied in sequence), ∪ and ∩. π and − are not commutative.
6. `NOT (∃x)(NOT (P(x)))`.
7. p and m are free (they appear left of the bar); d is bound to ∃.
8. It is unsafe: it yields all tuples in the universe that are not EMPLOYEE tuples, an infinite set with values outside the expression's domain.

</details>
