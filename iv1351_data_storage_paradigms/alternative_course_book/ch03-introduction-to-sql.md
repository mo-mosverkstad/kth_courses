# Chapter 3 — Introduction to SQL

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part One: Relational Languages · pp. 65–124
> **IV1351 relevance:** **Core.** Lecture 3 (SQL) and Project 2; the SQL half of Quiz 1.
> **Main course book:** Elmasri & Navathe [Ch 6](../course_book/ch06-basic-sql.md) (Basic SQL) and [Ch 7](../course_book/ch07-more-sql.md) (More SQL). This one chapter covers roughly what those two cover between them, minus views, assertions and triggers (which move to Chapter 4 and Chapter 5 here).

## At a glance

- SQL is called a query language but does much more: it defines the structure of data, modifies data, and specifies security constraints. The chapter presents the fundamental constructs, not a complete users' guide, and warns that individual implementations differ in detail or support only a subset (p. 65).
- History: IBM's **Sequel**, from the System R project in the early 1970s, renamed SQL. Standards: SQL-86 (ANSI/ISO), SQL-89, SQL-92, SQL:1999, SQL:2003, SQL:2006, SQL:2008, SQL:2011, SQL:2016 (p. 65).
- The language has seven named parts: DDL, DML, integrity, view definition, transaction control, embedded and dynamic SQL, authorization. Chapter 3 surveys basic DML and DDL; everything in it has been in the standard since SQL-92 (pp. 65–66).
- The three-clause core is `select … from … where …`. The operational reading order is **from, then where, then select** — the `from` clause alone defines a **Cartesian product**, `where` restricts it, `select` projects (pp. 71, 76, 78–79).
- SQL is a **multiset** language, not a set language: duplicates are retained by default because duplicate elimination is time-consuming. `distinct` forces elimination, `all` states retention explicitly (p. 72).
- Nulls add a third truth value, **unknown**. A tuple enters the result only if the `where` predicate is *true*; false and unknown both exclude it (pp. 89–90).
- Aggregation has a precisely defined five-step evaluation order (from → where → group by → having → select), and a hard rule: any non-aggregated attribute in `select` or `having` must appear in `group by` (pp. 94–96).
- Three interleaved "Note" boxes (Notes 3.1, 3.2, 3.3) build up the **multiset relational algebra** translation of SQL, which is how real systems represent queries internally for optimisation (pp. 80, 97, 108).

## Section by section

### Chapter introduction

- Chapters 3, 4 and 5 study SQL. Although called a query language, SQL can also define data structure, modify data, and specify security constraints (p. 65).
- The intent is to present SQL's fundamental constructs and concepts, not a complete users' guide. Individual implementations may differ in detail or support only a subset of the full language (p. 65).
- The authors strongly encourage running the queries on an actual database (p. 65).

### 3.1 Overview of the SQL Query Language

- IBM developed the original version as **Sequel**, part of the **System R** project in the early 1970s; the name later changed to SQL (Structured Query Language). SQL has clearly established itself as the standard relational database language (p. 65).
- Standards timeline (p. 65): SQL-86 (ANSI and ISO, 1986), SQL-89 (ANSI extended, 1989), SQL-92, SQL:1999, SQL:2003, SQL:2006, SQL:2008, SQL:2011, SQL:2016.
- The seven parts of the language (pp. 65–66):

| Part | What it provides |
|---|---|
| Data-definition language (DDL) | Commands for defining relation schemas, deleting relations, modifying relation schemas |
| Data-manipulation language (DML) | Query information; insert, delete and modify tuples |
| Integrity | DDL commands for integrity constraints; updates that violate them are disallowed |
| View definition | DDL commands for defining views |
| Transaction control | Commands specifying the beginning and end points of transactions |
| Embedded SQL and dynamic SQL | How SQL statements can be embedded in C, C++, Java |
| Authorization | DDL commands specifying access rights to relations and views |

- Chapter 3 surveys basic DML and DDL; every feature described has been part of the standard **since SQL-92**. Chapter 4 adds join expressions, views, transactions, integrity constraints, the type system and authorization. Chapter 5 adds programming-language access, functions and procedures, triggers, recursive queries, advanced aggregation and data-analysis features (p. 66).
- Most implementations support the standard features described here, but also support nonstandard features while omitting some advanced or recent ones; consult the system's manual (p. 66).

### 3.2 SQL Data Definition

- The SQL DDL specifies not only a set of relations but, per relation: the schema, the types of values of each attribute, the integrity constraints, the set of indices to be maintained, the security and authorization information, and the physical storage structure on disk (pp. 66–67).
- This section covers basic schema definition and basic types only; the rest is deferred to Chapters 4 and 5 (p. 67).

**3.2.1 Basic Types**

- Built-in types (p. 67):

| Type | Meaning |
|---|---|
| `char(n)` | Fixed-length character string of user-specified length n. Full form `character` |
| `varchar(n)` | Variable-length character string with user-specified **maximum** length n. Full form `character varying` |
| `int` | An integer — a finite, machine-dependent subset of the integers. Full form `integer` |
| `smallint` | A small integer, a machine-dependent subset of `int` |
| `numeric(p, d)` | Fixed-point number of p digits plus a sign, d of them right of the decimal point |
| `real`, `double precision` | Floating-point and double-precision floating-point, machine-dependent precision |
| `float(n)` | Floating-point with precision of **at least** n digits |

- `numeric(3,1)` stores 44.5 exactly, but neither 444.5 nor 0.32 can be stored exactly in such a field (p. 67).
- Every type may include the special **null** value, indicating an absent value that may exist but be unknown, or may not exist at all (p. 67).
- `char` vs `varchar` (pp. 67–68):
  - Storing `'Avi'` in a `char(10)` attribute appends seven spaces to make it 10 characters long; storing it in a `varchar(10)` attribute adds no spaces.
  - Comparing two `char` values of different lengths pads the shorter one before comparison.
  - Comparing `char` with `varchar` **may or may not** pad, depending on the system, so `A = B` can return false even when both hold `'Avi'`.
  - **Recommendation: always use `varchar` instead of `char`** to avoid these problems.
- `nvarchar` stores multilingual data in Unicode, but many databases allow Unicode (UTF-8) in `varchar` too (p. 68).

**3.2.2 Basic Schema Definition**

- A relation is defined with `create table` (p. 68):

```sql
create table department
    (dept_name  varchar(20),
     building   varchar(15),
     budget     numeric(12,2),
     primary key (dept_name));
```

- General form (p. 68):

```sql
create table r
    (A1 D1,
     A2 D2,
     ...,
     An Dn,
     <integrity-constraint1>,
     ...,
     <integrity-constraintk>);
```

  where each `Ai` is an attribute name and each `Di` the domain — the type plus optional constraints restricting the allowed values. The trailing semicolon is optional in many implementations (p. 68).
- The three constraints introduced here (pp. 68–69):
  - `primary key (Aj1, …, Ajm)` — the attributes form the primary key; they are required to be **nonnull and unique**. The specification is optional, but it is generally a good idea to specify a primary key for each relation.
  - `foreign key (Ak1, …, Akn) references s` — the values for any tuple in this relation must correspond to values of the **primary key** attributes of some tuple in `s`. Some systems, including MySQL, require the explicit form `foreign key (dept_name) references department(dept_name)`.
  - `not null` — excludes the null value from that attribute's domain.
- SQL **prevents any update that violates an integrity constraint**: a null in a primary-key attribute, a duplicate primary key, or a `course` insertion whose `dept_name` does not appear in `department`, are all flagged as errors (p. 69).
- A newly created relation is empty. `insert`, `update` and `delete` populate and change it (Section 3.9) (p. 69).
- `drop table r;` deletes all information about the relation — **all tuples and the schema**. It is more drastic than `delete from r;`, which keeps the relation but empties it. After a drop, nothing can be inserted unless the table is re-created (pp. 69–71).
- `alter table r add A D;` adds an attribute; **all existing tuples get null** for it. `alter table r drop A;` drops an attribute, but many systems do not support dropping attributes even though they allow dropping whole tables (p. 71).

### 3.3 Basic Structure of SQL Queries

- The basic structure is three clauses: `select`, `from`, `where`. A query takes the relations in `from` as input, operates on them as specified in `where` and `select`, and **produces a relation** as its result (p. 71).

**3.3.1 Queries on a Single Relation**

- "Find the names of all instructors" (p. 71):

```sql
select name
from instructor;
```

  The result is a single-attribute relation headed `name`, with 12 rows (Figure 3.2, p. 72).
- `select dept_name from instructor;` lists a department name **once per tuple** in which it appears, so `Comp. Sci.` appears three times, `Physics`, `Finance` and `History` twice each (Figure 3.3, p. 73).
- Formally a relation is a set, so duplicates would never appear. **In practice duplicate elimination is time-consuming, so SQL allows duplicates** in both database relations and query results. Footnote 1: a relation whose schema declares a primary key cannot contain duplicate tuples, since they would violate the constraint (p. 72).
- `distinct` forces elimination; `all` explicitly specifies retention. Since retention is the default, the book never writes `all` (pp. 72–73).
- The `select` clause may contain arithmetic expressions over `+`, `−`, `*`, `/` on constants or attributes (p. 73):

```sql
select ID, name, dept_name, salary * 1.1
from instructor;
```

  This shows what a 10% raise would look like; **it does not change the relation** (p. 73).
- The `where` clause keeps only rows satisfying a predicate (pp. 73–74):

```sql
select name
from instructor
where dept_name = 'Comp. Sci.' and salary > 70000;
```

  Result: Katz, Brandt (Figure 3.4, p. 74).
- `where` allows the logical connectives `and`, `or`, `not`, over expressions using the comparison operators `<`, `<=`, `>`, `>=`, `=`, `<>`, on strings and arithmetic expressions as well as special types such as dates (p. 74).

**3.3.2 Queries on Multiple Relations**

- "Retrieve the names of all instructors, along with their department names and department building name" needs `instructor` matched with `department` on `dept_name` (p. 74):

```sql
select name, instructor.dept_name, building
from instructor, department
where instructor.dept_name = department.dept_name;
```

- `dept_name` occurs in both relations, so the **relation name is used as a prefix** to disambiguate. `name` and `building` occur in only one relation and need no prefix. The convention requires that relations in the `from` clause have distinct names, which causes problems when two tuples of the *same* relation must be combined — solved by renaming (Section 3.4.1) (p. 75).
- Roles of the clauses (p. 75):
  - `select` lists the attributes desired in the result;
  - `from` lists the relations to be accessed;
  - `where` is a predicate over attributes of the relations in `from`.
- Typical form (pp. 75–76):

```sql
select A1, A2, ..., An
from r1, r2, ..., rm
where P;
```

  If `where` is omitted, P is true (p. 76).
- Although the clauses must be *written* in the order select, from, where, the easiest way to understand them is in **operational order: first from, then where, then select**. Footnote 2: in practice SQL may convert the expression into a more efficiently processable equivalent form (p. 76).
- The `from` clause by itself defines the **Cartesian product** of the listed relations, understandable as nested iteration (p. 76):

```
for each tuple t1 in relation r1
    for each tuple t2 in relation r2
        ...
            for each tuple tm in relation rm
                Concatenate t1, t2, ..., tm into a single tuple t
                Add t into the result relation
```

- The schema of `instructor × teaches` is (p. 76):

```
(instructor.ID, instructor.name, instructor.dept_name, instructor.salary,
 teaches.ID, teaches.course_id, teaches.sec_id, teaches.semester, teaches.year)
```

  which the book simplifies, dropping prefixes on attributes appearing in only one schema, to
  `(instructor.ID, name, dept_name, salary, teaches.ID, course_id, sec_id, semester, year)`.
- The Cartesian product by itself combines unrelated tuples, so every instructor pairs with every `teaches` row. The result can be extremely large and it rarely makes sense to create it (p. 76).
- Adding the matching predicate gives the meaningful query (p. 77):

```sql
select name, course_id
from instructor, teaches
where instructor.ID = teaches.ID;
```

  Result (Figure 3.7, p. 78): 15 rows. **Gold, Califieri and Singh do not appear**, because they have not taught any course; to include them one needs an **outer join** (Section 4.1.3) (p. 78). Brandt appears twice with CS-190 because he teaches two sections of it.
- Restricting further (p. 78):

```sql
select name, course_id
from instructor, teaches
where instructor.ID = teaches.ID and instructor.dept_name = 'Comp. Sci.';
```

  Since `dept_name` occurs only in `instructor`, the prefix could have been omitted (p. 78).
- **The meaning of an SQL query** (pp. 78–79):
  1. Generate a Cartesian product of the relations in `from`.
  2. Apply the `where` predicates to that result.
  3. For each surviving tuple, output the attributes (or expression results) in `select`.
  This states *what* the result is, not *how* it is executed; a real implementation generates, as far as possible, only the elements of the Cartesian product that satisfy the predicates (Chapters 15, 16) (p. 79).
- Scale warning: `instructor × teaches` for the sample relations is 12 ∗ 13 = **156 tuples**. With 200 instructors teaching three courses each (600 `teaches` tuples), the product is 200 ∗ 600 = **120,000 tuples** (p. 79).

### 3.4 Additional Basic Operations

**3.4.1 The Rename Operation**

- Result attribute names derive from the base relations' names, but that fails in three cases: two relations in `from` share an attribute name, so the result name is duplicated; an arithmetic expression in `select` has no name; or the derivable name is simply not the one wanted (p. 79).
- The `as` clause does the renaming, `old-name as new-name`, and can appear in **both the `select` and the `from` clauses** (p. 81). Footnote 3: Oracle does not permit `as` in the `from` clause — write `old-name new-name` — and `as` is optional in `select` (p. 81).

```sql
select name as instructor_name, course_id
from instructor, teaches
where instructor.ID = teaches.ID;
```

- Renaming relations shortens long names (p. 81):

```sql
select T.name, S.course_id
from instructor as T, teaches as S
where T.ID = S.ID;
```

- Renaming is **necessary** when comparing tuples within one relation, since the Cartesian product of a relation with itself cannot otherwise be disambiguated. "Find the names of all instructors whose salary is greater than at least one instructor in the Biology department" (p. 81):

```sql
select distinct T.name
from instructor as T, instructor as S
where T.salary > S.salary and S.dept_name = 'Biology';
```

  `instructor.salary` could not be used, since it would be unclear which reference is meant (p. 81).
- `T` and `S` are **aliases** — alternative names. The standard's term is **correlation name**; it is also commonly called a **table alias**, a **correlation variable**, or a **tuple variable** (p. 81).
- A better English phrasing would be "who earn more than the lowest paid instructor in the Biology department", which can be expressed directly in SQL (Section 3.8.2) (p. 82).

**3.4.2 String Operations**

- Strings are enclosed in single quotes; an embedded single quote is written twice: `'It''s right'` (p. 82).
- The standard says string equality is **case sensitive**, so `'comp. sci.' = 'Comp. Sci.'` is false. MySQL and SQL Server do not distinguish case by default, so it is true there; the behaviour can be changed at database or attribute level (p. 82).
- String functions: concatenation with `||`, substring extraction, length, `upper(s)`, `lower(s)`, `trim(s)` to remove trailing spaces. The exact set varies per system (p. 82).
- Pattern matching with `like` uses two special characters (p. 82):
  - **`%`** matches any substring;
  - **`_`** matches any single character.
- Patterns are case sensitive; footnote 4 excepts MySQL, and PostgreSQL's `ilike` (p. 82).
- The book's examples (p. 82):

| Pattern | Matches |
|---|---|
| `'Intro%'` | Any string beginning with "Intro" |
| `'%Comp%'` | Any string containing "Comp", e.g. `'Intro. to Computer Science'`, `'Computational Biology'` |
| `'___'` | Any string of exactly three characters |
| `'___%'` | Any string of at least three characters |

```sql
select dept_name
from department
where building like '%Watson%';
```

- To match a literal `%` or `_`, declare an **escape character** with the `escape` keyword (p. 83):

```sql
like 'ab\%cd%' escape '\'   -- all strings beginning with ab%cd
like 'ab\\cd%' escape '\'   -- all strings beginning with ab\cd
```

- `not like` searches for mismatches. Some implementations provide case-insensitive variants. PostgreSQL offers `similar to`, with Unix-regular-expression-like syntax, for more powerful matching (p. 83).

**3.4.3 Attribute Specification in the Select Clause**

- `*` denotes "all attributes". `select instructor.*` selects all attributes of `instructor`; `select *` selects all attributes of the result relation of the `from` clause (p. 83).

**3.4.4 Ordering the Display of Tuples**

- `order by` sorts the result. Default is **ascending**; `asc` and `desc` are explicit, and ordering may use several attributes (pp. 83–84):

```sql
select name
from instructor
where dept_name = 'Physics'
order by name;

select *
from instructor
order by salary desc, name asc;
```

**3.4.5 Where-Clause Predicates**

- `between` simplifies a two-sided inequality; `not between` is the negation (p. 84):

```sql
select name
from instructor
where salary between 90000 and 100000;
-- equivalent to: where salary <= 100000 and salary >= 90000
```

- A **row constructor** `(v1, v2, …, vn)` denotes a tuple of arity n. Comparison operators work on tuples, ordered **lexicographically**: `(a1, a2) <= (b1, b2)` is true if `a1 <= b1` and `a2 <= b2`; two tuples are equal if all their attributes are equal (p. 84):

```sql
select name, course_id
from instructor, teaches
where (instructor.ID, dept_name) = (teaches.ID, 'Biology');
```

  Footnote 5: although part of SQL-92, some implementations, notably Oracle, do not support this syntax (p. 84).

### 3.5 Set Operations

- `union`, `intersect` and `except` correspond to the mathematical ∪, ∩ and −. The two base queries used throughout (p. 85):

```sql
-- c1: courses taught in Fall 2017
select course_id from section where semester = 'Fall' and year = 2017;
-- c2: courses taught in Spring 2018
select course_id from section where semester = 'Spring' and year = 2018;
```

- `c1` = {CS-101, CS-347, PHY-101} (Figure 3.8, p. 85).
  `c2` = {CS-101, CS-315, CS-319, CS-319, FIN-201, HIS-351, MU-199} (Figure 3.9, p. 86) — **CS-319 appears twice**, since two sections of it ran in Spring 2018.

**3.5.1 The Union Operation**

```sql
(select course_id from section where semester = 'Fall' and year = 2017)
union
(select course_id from section where semester = 'Spring' and year = 2018);
```

- Parentheses around each select-from-where are optional but aid reading; some databases do not allow them (p. 86).
- **`union` automatically eliminates duplicates**, unlike the `select` clause. Result (Figure 3.10, p. 87): CS-101, CS-315, CS-319, CS-347, FIN-201, HIS-351, MU-199, PHY-101 — eight rows, with CS-101 and CS-319 appearing once (pp. 86–87).
- `union all` retains duplicates; the number of duplicates in the result is the **total number of duplicates appearing in both c1 and c2**. With four ECE-101 sections in Fall 2017 and two in Spring 2018 there would be **six** ECE-101 tuples (pp. 86–87).

**3.5.2 The Intersect Operation**

```sql
(select course_id from section where semester = 'Fall' and year = 2017)
intersect
(select course_id from section where semester = 'Spring' and year = 2018);
```

- Result (Figure 3.11, p. 87): a single tuple, CS-101. `intersect` **automatically eliminates duplicates**: four + two ECE-101 sections would give **one** ECE-101 tuple (p. 87). Footnote 6: MySQL does not implement `intersect`; the work-around is subqueries (p. 87).
- `intersect all` retains duplicates, in a number equal to the **minimum** number of duplicates in c1 and c2: four + two gives **two** (p. 88).

**3.5.3 The Except Operation**

```sql
(select course_id from section where semester = 'Fall' and year = 2017)
except
(select course_id from section where semester = 'Spring' and year = 2018);
```

- Result (Figure 3.12, p. 88): CS-347, PHY-101 — exactly c1 without CS-101 (p. 88).
- `except` outputs all tuples from its first input that do not occur in the second — **set difference** — and automatically eliminates duplicates in the inputs *before* the difference. Four + two ECE-101 gives **no** ECE-101 at all (pp. 88–89). Footnote 7: Oracle uses `minus` instead of `except`, and Oracle 12c uses `multiset except` for `except all`; MySQL does not implement it (p. 88).
- `except all` retains duplicates: the number of copies in the result is **copies in c1 minus copies in c2, provided the difference is positive**. Four − two gives **two**; two or fewer in Fall against two in Spring gives **none** (p. 89).

### 3.6 Null Values

- The result of an arithmetic expression (`+`, `−`, `*`, `/`) is **null if any input is null**. If `r.A` is null for a tuple, `r.A + 5` is null for that tuple (p. 89).
- Comparisons are the real problem. `1 < null` cannot be true, since we do not know what null represents; but it cannot be false either, since then `not (1 < null)` would be true, which makes no sense. **SQL therefore treats the result of any comparison involving null as `unknown`** (other than `is null` and `is not null`), creating a third logical value (p. 89).
- The Boolean operators extend to `unknown` (p. 90):

| Operator | Rules |
|---|---|
| `and` | `true and unknown` = unknown; `false and unknown` = **false**; `unknown and unknown` = unknown |
| `or` | `true or unknown` = **true**; `false or unknown` = unknown; `unknown or unknown` = unknown |
| `not` | `not unknown` = unknown |

- If `r.A` is null then both `1 < r.A` and `not (1 < r.A)` evaluate to unknown (p. 90).
- **If the `where` predicate evaluates to either false or unknown, the tuple is not added to the result** (p. 90).
- Testing for nulls (p. 90):

```sql
select name
from instructor
where salary is null;
```

  `is not null` succeeds if the value is not null. `is unknown` and `is not unknown` test whether a comparison's result is unknown (footnote 8: not supported by several databases):

```sql
select name
from instructor
where salary > 10000 is unknown;
```

- For `select distinct`, two attribute values are treated as **identical if both are non-null and equal, or if both are null**. So `{('A',null), ('A',null)}` is two copies of one tuple and `distinct` keeps one. This is **different from predicate evaluation**, where `null = null` returns unknown rather than true. The same identical-tuple treatment is used for `union`, `intersect` and `except` (p. 90).

### 3.7 Aggregate Functions

- Aggregate functions take a collection (set or multiset) of values and return a single value. SQL offers **five** standard built-ins (p. 91):

| Name | Function |
|---|---|
| Average | `avg` |
| Minimum | `min` |
| Maximum | `max` |
| Total | `sum` |
| Count | `count` |

- `sum` and `avg` require a collection of numbers; the others also work on non-numeric types such as strings (p. 91). Footnote 9: most implementations offer additional aggregate functions.

**3.7.1 Basic Aggregation**

```sql
select avg(salary) as avg_salary
from instructor
where dept_name = 'Comp. Sci.';
```

- The result is a relation with one attribute and one tuple. Aggregation generates an awkward system-chosen attribute name, so `as` is used for a meaningful one (p. 91).
- Worked numbers: Computer Science salaries are $75,000, $65,000 and $92,000, so the average is **$232,000 / 3 = $77,333.33** (p. 91).
- **Retaining duplicates matters for averages.** Adding a fourth CS instructor on $75,000: eliminating duplicates would give the wrong $232,000 / 4 = $58,000 instead of the correct **$76,750** (pp. 91–92).
- Where duplicates must go, use `distinct` inside the aggregate (p. 92):

```sql
select count(distinct ID)
from teaches
where semester = 'Spring' and year = 2018;
```

  An instructor counts once regardless of how many sections they teach (p. 92).
- `count(*)` counts tuples (p. 92):

```sql
select count(*) from course;
```

- SQL **does not allow `distinct` with `count(*)`**. `distinct` is legal with `max` and `min` even though it changes nothing. `all` may replace `distinct` to specify retention, but it is the default (p. 92).

**3.7.2 Aggregation with Grouping**

- `group by` forms groups: tuples with the same value on all `group by` attributes go in one group (p. 92):

```sql
select dept_name, avg(salary) as avg_salary
from instructor
group by dept_name;
```

- Figure 3.13 (p. 93) shows the grouped tuples; the result (Figure 3.14, p. 93) is Biology 72000, Comp. Sci. 77333, Elec. Eng. 80000, Finance 85000, History 61000, Music 40000, Physics 91000.
- **Omitting `group by` treats the entire relation as a single group**, as in `select avg(salary) from instructor;` (p. 93).
- Grouping over a join (p. 94):

```sql
select dept_name, count(distinct ID) as instr_count
from instructor, teaches
where instructor.ID = teaches.ID and
      semester = 'Spring' and year = 2018
group by dept_name;
```

  Result (Figure 3.15, p. 94): Comp. Sci. 3, Finance 1, History 1, Music 1.
- **The grouping rule:** the only attributes that may appear in `select` *without* being aggregated are those present in `group by`. Anything else may appear only as an argument to an aggregate function, otherwise the query is erroneous (p. 94):

```sql
/* erroneous query */
select dept_name, ID, avg(salary)
from instructor
group by dept_name;
```

  Each instructor in a group can have a different `ID`, and only one tuple is output per group, so there is no unique way to choose which `ID` to output. SQL disallows it (p. 94).
- Comments are written `/* … */` or `-- …` (p. 94).

**3.7.3 The Having Clause**

- `having` states a condition on **groups** rather than tuples. SQL applies `having` predicates **after** groups have been formed, so aggregate functions may be used in it (p. 95):

```sql
select dept_name, avg(salary) as avg_salary
from instructor
group by dept_name
having avg(salary) > 42000;
```

  Result (Figure 3.16, p. 95): Physics 91000, Elec. Eng. 80000, Finance 85000, Comp. Sci. 77333, Biology 72000, History 61000 — Music (40000) is removed.
- The same rule as for `select` applies: any attribute in `having` without aggregation must appear in `group by` (p. 95).
- **The five-step meaning of an aggregating query** (pp. 95–96):
  1. Evaluate the `from` clause to get a relation.
  2. Apply the `where` predicate to that relation.
  3. Place surviving tuples into groups by `group by`; if absent, all surviving tuples form one group.
  4. Apply `having` to each group, removing groups that fail.
  5. Use the remaining groups to generate result tuples, applying the aggregate functions to get **one result tuple per group**.
- Both clauses together (p. 96):

```sql
select course_id, semester, year, sec_id, avg(tot_cred)
from student, takes
where student.ID = takes.ID and year = 2017
group by course_id, semester, year, sec_id
having count(ID) >= 2;
```

  All the needed information is in `takes` and `student`; **although the query is about sections, no join with `section` is needed** (p. 96).

**3.7.4 Aggregation with Null and Boolean Values**

- `sum(salary)` over a relation containing nulls does not return null; **the standard says `sum` ignores null values in its input** (p. 96).
- The general rule: **all aggregate functions except `count(*)` ignore null values** in their input collection. Because nulls are ignored, the collection may end up empty; `count` of an empty collection is **0**, and all other aggregates return **null** on an empty collection (p. 96).
- SQL:1999 introduced a Boolean type taking `true`, `false` and `unknown`. The aggregate functions `some` and `every` apply to a collection of Boolean values and compute the **disjunction (or)** and **conjunction (and)** respectively (p. 96).

### 3.8 Nested Subqueries

- A **subquery** is a select-from-where expression nested within another query. Common uses in the `where` clause: tests for set membership, set comparisons, and determining set cardinality (Sections 3.8.1–3.8.4). Subqueries can also be nested in the `from` clause (3.8.5), and **scalar subqueries** can appear wherever an expression returning a value can occur (3.8.7) (p. 98).

**3.8.1 Set Membership**

- `in` tests set membership, where the set is the collection of values produced by a `select`; `not in` tests absence (p. 98):

```sql
select distinct course_id
from section
where semester = 'Fall' and year = 2017 and
      course_id in (select course_id
                    from section
                    where semester = 'Spring' and year = 2018);
```

  `distinct` is needed here **because `intersect` removes duplicates by default** and this is the alternative formulation (p. 98).
- The example shows that the same query can be written several ways; this flexibility lets users think about the query in whatever way seems most natural, and **"there is a substantial amount of redundancy in SQL"** (pp. 98–99).

```sql
select distinct course_id
from section
where semester = 'Fall' and year = 2017 and
      course_id not in (select course_id
                        from section
                        where semester = 'Spring' and year = 2018);
```

- `in` and `not in` also work on **enumerated sets** (p. 99):

```sql
select distinct name
from instructor
where name not in ('Mozart', 'Einstein');
```

- Membership can be tested in an **arbitrary relation**, using a row constructor (p. 99):

```sql
select count(distinct ID)
from takes
where (course_id, sec_id, semester, year) in (select course_id, sec_id, semester, year
                                              from teaches
                                              where teaches.ID = '10101');
```

  Some implementations do not support the row-construction syntax; Section 3.8.3 gives an alternative (p. 99).

**3.8.2 Set Comparison**

- `> some` expresses "greater than at least one" (pp. 99–100):

```sql
select name
from instructor
where salary > some (select salary
                     from instructor
                     where dept_name = 'Biology');
```

- SQL also allows `< some`, `<= some`, `>= some`, `= some`, `<> some`. **`= some` is identical to `in`, whereas `<> some` is *not* the same as `not in`** (p. 100). Footnote 10: `any` is synonymous with `some`; early versions allowed only `any`, and `some` was added to avoid the English ambiguity of "any" (p. 100).
- `> all` expresses "greater than all" (p. 100):

```sql
select name
from instructor
where salary > all (select salary
                    from instructor
                    where dept_name = 'Biology');
```

- SQL also allows `< all`, `<= all`, `>= all`, `= all`, `<> all`. **`<> all` is identical to `not in`, whereas `= all` is *not* the same as `in`** (p. 100).
- "Find the departments that have the highest average salary" (p. 101):

```sql
select dept_name
from instructor
group by dept_name
having avg(salary) >= all (select avg(salary)
                           from instructor
                           group by dept_name);
```

**3.8.3 Test for Empty Relations**

- `exists` returns true if the argument subquery is nonempty (p. 101):

```sql
select course_id
from section as S
where semester = 'Fall' and year = 2017 and
      exists (select *
              from section as T
              where semester = 'Spring' and year = 2018 and
                    S.course_id = T.course_id);
```

- A subquery that uses a correlation name from an outer query is a **correlated subquery** (p. 101).
- **Scoping rule for correlation names:** in a subquery it is legal to use only correlation names defined in the subquery itself or in any query that contains it. If a name is defined both locally and in a containing query, **the local definition applies** — analogous to programming-language variable scoping (p. 101).
- `not exists` can **simulate set containment**: "relation A contains relation B" is written `not exists (B except A)`. The `contains` operator existed in some early relational systems but is not in the current standards (p. 101).
- "Find all students who have taken all courses offered in the Biology department" (p. 102):

```sql
select S.ID, S.name
from student as S
where not exists ((select course_id
                   from course
                   where dept_name = 'Biology')
                  except
                  (select T.course_id
                   from takes as T
                   where S.ID = T.ID));
```

  The first subquery is the set of Biology courses; the second is the courses student `S.ID` has taken; the outer select tests whether the student's set **contains** the Biology set (p. 102).
- The row-constructor query of 3.8.1 rewritten with `exists` (p. 102):

```sql
select count(distinct ID)
from takes
where exists (select course_id, sec_id, semester, year
              from teaches
              where teaches.ID = '10101'
                and takes.course_id = teaches.course_id
                and takes.sec_id = teaches.sec_id
                and takes.semester = teaches.semester
                and takes.year = teaches.year);
```

**3.8.4 Test for the Absence of Duplicate Tuples**

- `unique` returns true if the argument subquery contains **no duplicate tuples** (footnote 11: not yet widely implemented) (p. 103):

```sql
select T.course_id
from course as T
where unique (select R.course_id
              from section as R
              where T.course_id = R.course_id and R.year = 2017);
```

  "Find all courses that were offered at most once in 2017". If a course was not offered at all in 2017 the subquery is empty, and **`unique` evaluates to true on the empty set** (p. 103).
- Equivalent without `unique` (p. 103):

```sql
select T.course_id
from course as T
where 1 >= (select count(R.course_id)
            from section as R
            where T.course_id = R.course_id and R.year = 2017);
```

- `not unique` tests for the existence of duplicates — "courses offered at least twice in 2017" (p. 103).
- **Formal definition:** the `unique` test fails if and only if the relation contains two distinct tuples t₁ and t₂ such that t₁ = t₂. Since `t₁ = t₂` fails if **any** field of either is null, `unique` can be true even when there are multiple copies of a tuple, as long as at least one attribute is null (p. 103).

**3.8.5 Subqueries in the From Clause**

- The key concept: any select-from-where expression returns a relation, so it can be inserted anywhere a relation can appear (p. 104):

```sql
select dept_name, avg_salary
from (select dept_name, avg(salary) as avg_salary
      from instructor
      group by dept_name)
where avg_salary > 42000;
```

  **No `having` clause is needed**, because the subquery computes the average and the former `having` predicate is now an ordinary `where` predicate of the outer query (p. 104).
- The subquery result can be named and its attributes renamed with `as` (p. 104):

```sql
select dept_name, avg_salary
from (select dept_name, avg(salary)
      from instructor
      group by dept_name)
     as dept_avg (dept_name, avg_salary)
where avg_salary > 42000;
```

- Implementation differences (p. 104): MySQL and PostgreSQL require **every** `from`-clause subquery to be named, even if the name is never referenced; Oracle allows naming (with `as` omitted) but **not** renaming of attributes — the work-around is to rename in the subquery's `select` clause.
- A query the `having` clause cannot express: "the maximum across all departments of the total of all instructors' salaries in each department" (p. 105):

```sql
select max(tot_salary)
from (select dept_name, sum(salary)
      from instructor
      group by dept_name) as dept_total (dept_name, tot_salary);
```

- `from`-clause subqueries **cannot use correlation variables from other relations in the same `from` clause** — unless prefixed by **`lateral`** (SQL:2003 onwards), which allows access to attributes of preceding tables or subqueries in the same `from` clause (p. 105):

```sql
select name, salary, avg_salary
from instructor I1, lateral (select avg(salary) as avg_salary
                             from instructor I2
                             where I2.dept_name = I1.dept_name);
```

  Only the more recent implementations support `lateral` (p. 105).

**3.8.6 The With Clause**

- `with` defines a **temporary relation whose definition is available only to the query in which the `with` clause occurs** (p. 105):

```sql
with max_budget (value) as
     (select max(budget)
      from department)
select budget
from department, max_budget
where department.budget = max_budget.value;
```

- Introduced in **SQL:1999**; supported by many but not all systems. Footnote 12: the evaluation engine need not physically create the relation, as long as the overall result is the same (p. 106).
- The same query could use a nested subquery in `from` or `where`, but `with` **makes the query logic clearer and lets the temporary relation be used in several places** (p. 106):

```sql
with dept_total (dept_name, value) as
     (select dept_name, sum(salary)
      from instructor
      group by dept_name),
     dept_total_avg (value) as
     (select avg(value)
      from dept_total)
select dept_name
from dept_total, dept_total_avg
where dept_total.value > dept_total_avg.value;
```

**3.8.7 Scalar Subqueries**

- A **scalar subquery** returns only one tuple containing a single attribute, and may occur wherever an expression returning a value is permitted (p. 106):

```sql
select dept_name,
       (select count(*)
        from instructor
        where department.dept_name = instructor.dept_name)
       as num_instructors
from department;
```

  The subquery is guaranteed to return a single value because it has a `count(*)` aggregate without `group by`. It also illustrates correlation variables — `department.dept_name` comes from the outer `from` clause (pp. 106–107).
- Scalar subqueries can occur in `select`, `where` and `having` clauses, and may be defined without aggregates. **It is not always possible to tell at compile time whether a subquery can return more than one tuple; if it does at run time, a run-time error occurs** (p. 107).
- Technically the type of a scalar subquery result is still a relation, but when used where a value is expected SQL **implicitly extracts** the value from the single attribute of the single tuple (p. 107).

**3.8.8 Scalar Without a From Clause**

- Some queries need a calculation but no relation. "The average number of sections taught per instructor, with sections taught by multiple instructors counted once per instructor" (p. 107):

```sql
(select count(*) from teaches) / (select count(*) from instructor);
```

- This is legal in some systems and an error in others for lack of a `from` clause (footnote 13: legal in SQL Server, not in Oracle). The work-around is a **dummy single-tuple relation**, conventionally `dual` — which Oracle predefines (p. 107):

```sql
select (select count(*) from teaches) / (select count(*) from instructor)
from dual;
```

- Dividing one integer by another gives an integer on most databases, losing precision; **multiply one subquery result by 1.0** before the division to get a floating-point result (p. 107).

### 3.9 Modification of the Database

**3.9.1 Deletion**

- Only **whole tuples** can be deleted; values on particular attributes cannot (p. 108):

```sql
delete from r
where P;
```

- The statement first finds all tuples t in r for which P(t) is true, then deletes them. Omitting `where` deletes all tuples (p. 108).
- A `delete` **operates on only one relation**; deleting from several needs one command each. The `where` predicate may be as complex as a `select`'s (p. 109).
- `delete from instructor;` empties the relation; the relation itself still exists (p. 109).
- Examples (p. 109):

```sql
delete from instructor where dept_name = 'Finance';

delete from instructor where salary between 13000 and 15000;

delete from instructor
where dept_name in (select dept_name
                    from department
                    where building = 'Watson');
```

- A `delete` may reference any number of relations in a nested select, including **the relation being deleted from** (pp. 109–110):

```sql
delete from instructor
where salary < (select avg(salary)
                from instructor);
```

- **Performing all the tests before performing any deletion is important.** If some tuples were deleted before others were tested, the average salary would change and the final result would depend on the processing order (p. 110).

**3.9.2 Insertion**

- Either specify a tuple or write a query whose result is the set of tuples. Inserted values must be in the corresponding attribute's domain, and tuples must have the correct number of attributes (p. 110):

```sql
insert into course
    values ('CS-437', 'Database Systems', 'Comp. Sci.', 4);
```

- Attribute names may be listed explicitly, in any order (p. 110):

```sql
insert into course (course_id, title, dept_name, credits)
    values ('CS-437', 'Database Systems', 'Comp. Sci.', 4);

insert into course (title, course_id, credits, dept_name)
    values ('Database Systems', 'CS-437', 4, 'Comp. Sci.');
```

- Insertion from a query (p. 110):

```sql
insert into instructor
    select ID, name, dept_name, 18000
    from student
    where dept_name = 'Music' and tot_cred > 144;
```

- **The system must evaluate the `select` fully before performing any insertion.** Otherwise `insert into student select * from student;` could insert an infinite number of tuples if the primary-key constraint were absent: the first tuple would be re-inserted, the copy found by the select, a third copy inserted, and so on forever. With full prior evaluation the statement merely duplicates every existing tuple (p. 111).
- Tuples may be given values on only some attributes; the rest are assigned **null** (p. 111):

```sql
insert into student
    values ('3003', 'Green', 'Finance', null);
```

- Most products have **bulk loader** utilities that read formatted text files and run much faster than an equivalent sequence of `insert` statements (p. 111).

**3.9.3 Updates**

- `update` changes a value in a tuple without changing all of them; the tuples to update can be chosen by a query (pp. 111–112):

```sql
update instructor
set salary = salary * 1.05;

update instructor
set salary = salary * 1.05
where salary < 70000;
```

- The `where` clause may contain any construct legal in a `select`'s `where`, including nested selects, and the nested select may reference the relation being updated. **As before, SQL tests all tuples first and carries out the updates afterward** (p. 112):

```sql
update instructor
set salary = salary * 1.05
where salary < (select avg(salary) from instructor);
```

- **Order matters** when the same tuple can match two statements. Giving instructors over $100,000 a 3% raise and all others 5% as two statements (p. 112):

```sql
update instructor set salary = salary * 1.03 where salary > 100000;
update instructor set salary = salary * 1.05 where salary <= 100000;
```

  Reversing the order would give an instructor just under $100,000 a raise of **over 8 percent** (p. 112).
- `case` performs both updates in one statement, avoiding the ordering problem (p. 113):

```sql
update instructor
set salary = case
                 when salary <= 100000 then salary * 1.05
                 else salary * 1.03
             end
```

- General form of `case` — it returns `resulti` for the **first** satisfied predicate, and `result0` if none is. `case` can be used anywhere a value is expected (p. 113):

```sql
case
    when pred1 then result1
    when pred2 then result2
    ...
    when predn then resultn
    else result0
end
```

- Scalar subqueries are useful in the `set` clause. Setting `tot_cred` to the sum of credits of successfully completed courses, where success means a grade that is neither `'F'` nor null (p. 113):

```sql
update student
set tot_cred = (
    select sum(credits)
    from takes, course
    where student.ID = takes.ID and
          takes.course_id = course.course_id and
          takes.grade <> 'F' and
          takes.grade is not null);
```

- A student who completed nothing gets **null**, not 0. To get 0, wrap the aggregate in `case` (p. 113):

```sql
select case
           when sum(credits) is not null then sum(credits)
           else 0
       end
```

- Many systems support **`coalesce`** (Section 4.5.2) as a concise replacement: `coalesce(sum(credits), 0)` returns the aggregate if it is not null, and 0 otherwise (p. 114).

### 3.10 Summary

The chapter's own recap (p. 114): SQL is the most influential commercially marketed relational query language; its parts include DDL and DML. The DDL creates relations with specified schemas, attribute names and types, and integrity constraints such as primary-key and foreign-key constraints. Query constructs are `select`, `from` and `where`. SQL can rename attributes and relations, and order results by sorting. It supports `union`, `intersect` and `except`, corresponding to ∪, ∩ and −. Queries over nulls are handled by adding the truth value **unknown**. Aggregation can be applied per group. Nested subqueries are supported in the `where` and `from` clauses, and scalar subqueries wherever a value-returning expression is permitted. Constructs exist for updating, inserting and deleting.

## Key terms

| Term | Meaning |
|---|---|
| Sequel | The original IBM name for SQL, from the System R project of the early 1970s (p. 65) |
| DDL | Data-definition language: defines relation schemas, deletes relations, modifies schemas (p. 65) |
| DML | Data-manipulation language: queries, inserts, deletes and modifies tuples (p. 66) |
| `char(n)` / `varchar(n)` | Fixed-length / variable-maximum-length character string; the book recommends always using `varchar` (pp. 67–68) |
| `numeric(p, d)` | Fixed-point number of p digits plus sign, d of them after the decimal point (p. 67) |
| `float(n)` | Floating-point number with precision of **at least** n digits (p. 67) |
| `nvarchar` | Type for multilingual data in Unicode (p. 68) |
| Null value | A special value in every type, indicating an absent value that may exist but be unknown, or may not exist at all (p. 67) |
| `primary key` | Named attributes form the primary key; they must be nonnull and unique (pp. 68–69) |
| `foreign key … references s` | The values must correspond to values of the primary-key attributes of some tuple of s (p. 69) |
| `not null` | Excludes null from an attribute's domain (p. 69) |
| `drop table` vs `delete from` | Deletes tuples **and** schema vs deletes only tuples (pp. 69–71) |
| `alter table r add A D` | Adds an attribute; all existing tuples get null for it (p. 71) |
| `distinct` / `all` | Force duplicate elimination / state duplicate retention (the default) (pp. 72–73) |
| Cartesian product (of `from`) | The `from` clause alone concatenates every combination of tuples from the listed relations (p. 76) |
| `as` clause | Renames attributes or relations; usable in both `select` and `from` (p. 81) |
| Correlation name | The standard's term for a relation alias; also called table alias, correlation variable, tuple variable (p. 81) |
| `like`, `%`, `_` | Pattern matching; `%` matches any substring, `_` any single character; case sensitive (p. 82) |
| `escape` | Declares an escape character so `%` and `_` can be matched literally (p. 83) |
| `order by` … `asc` / `desc` | Sorts the result; ascending is the default; multiple attributes allowed (pp. 83–84) |
| `between` / `not between` | Inclusive two-sided range comparison and its negation (p. 84) |
| Row constructor | `(v1, …, vn)` denotes a tuple of arity n; tuple comparison is lexicographic (p. 84) |
| `union` / `intersect` / `except` | ∪, ∩, −; all three **eliminate duplicates automatically** (pp. 85–89) |
| `union all` / `intersect all` / `except all` | Retain duplicates: sum of copies / minimum of copies / difference of copies if positive (pp. 86–89) |
| `unknown` | The third truth value, result of any comparison involving null (p. 89) |
| `is null` / `is not null` / `is unknown` | Test for a null value, for a non-null value, for an unknown comparison result (p. 90) |
| Aggregate function | Takes a collection of values and returns a single value; the five are `avg`, `min`, `max`, `sum`, `count` (p. 91) |
| `count(*)` | Counts tuples; `distinct` may **not** be used with it (p. 92) |
| `group by` | Places tuples with equal values on the listed attributes into one group (p. 92) |
| `having` | A predicate applied to **groups**, after grouping, so it may use aggregates (p. 95) |
| Subquery | A select-from-where expression nested within another query (p. 98) |
| `in` / `not in` | Test set membership / absence; also work on enumerated sets (pp. 98–99) |
| `some` / `all` | Set comparison: at least one member / every member. `any` is a synonym for `some` (pp. 100) |
| `exists` / `not exists` | True if the argument subquery is nonempty / empty (p. 101) |
| Correlated subquery | A subquery that uses a correlation name from an outer query (p. 101) |
| `unique` / `not unique` | True if the argument subquery has no duplicate tuples / has duplicates; true on the empty set (p. 103) |
| `lateral` | Prefix allowing a `from`-clause subquery to access attributes of preceding entries in the same `from` clause (p. 105) |
| `with` clause | Defines a temporary relation available only to the query containing it; SQL:1999 (pp. 105–106) |
| Scalar subquery | A subquery returning one tuple with one attribute, usable wherever a value is expected (p. 106) |
| `dual` | Conventional dummy single-tuple relation, predefined by Oracle, for `from`-less calculations (p. 107) |
| Bulk loader | Utility that inserts a large set of tuples from formatted text files, much faster than `insert` statements (p. 111) |
| `case` | Returns the result of the first satisfied predicate; usable anywhere a value is expected (p. 113) |
| `coalesce` | Returns its first non-null argument; `coalesce(sum(credits), 0)` (p. 114) |
| Multiset relational algebra | A version of relational algebra defined over multisets, used to give SQL's duplicate semantics a formal basis (p. 80) |
| Semijoin ⋉ / antijoin | Extended operations outputting tuples of r that have / do not have a matching tuple in s; used to rewrite `exists` / `not exists` (p. 108) |

## Highlights — must know

### The operational order of an SQL query

For a query without aggregation (pp. 78–79):

1. Cartesian product of the relations in `from`.
2. Apply the `where` predicates.
3. Output the `select` list.

For a query with aggregation (pp. 95–96):

1. `from` → a relation.
2. `where` → filter tuples.
3. `group by` → form groups (no `group by`: one group containing everything).
4. `having` → remove groups.
5. `select` → one result tuple per group, applying the aggregates.

**Clauses must be written** `select … from … where … group by … having … order by`, but they are **evaluated** in the order above. The `select` clause is evaluated last, which is why an alias defined in `select` generally cannot be used in `where`.

### The duplicate-semantics table

| Construct | Duplicates |
|---|---|
| `select` | **Retained** by default (p. 72) |
| `select distinct` | Eliminated (p. 72) |
| `union` / `intersect` / `except` | **Eliminated** automatically (pp. 86–89) |
| `union all` | Copies in c1 **plus** copies in c2 (p. 87) |
| `intersect all` | **Minimum** of copies in c1 and c2 (p. 88) |
| `except all` | Copies in c1 **minus** copies in c2, if positive; otherwise none (p. 89) |

Worked example (pp. 87–89): four ECE-101 sections in Fall 2017, two in Spring 2018.

| Query | ECE-101 tuples in result |
|---|---|
| `union` | 1 |
| `union all` | 6 |
| `intersect` | 1 |
| `intersect all` | 2 |
| `except` | 0 |
| `except all` | 2 |

### Three-valued logic (p. 90)

| `and` | true | false | unknown |
|---|---|---|---|
| **true** | true | false | unknown |
| **false** | false | false | **false** |
| **unknown** | unknown | **false** | unknown |

| `or` | true | false | unknown |
|---|---|---|---|
| **true** | true | true | **true** |
| **false** | true | false | unknown |
| **unknown** | **true** | unknown | unknown |

`not unknown` = unknown. The book states the three cases per connective directly: `true and unknown` = unknown, `false and unknown` = false, `unknown and unknown` = unknown; `true or unknown` = true, `false or unknown` = unknown, `unknown or unknown` = unknown.

**A tuple enters the result only if the `where` predicate is true.** False and unknown both exclude it (p. 90).

**But `distinct` and the set operations treat two nulls as identical** when comparing corresponding attributes, which is *not* how predicates treat them (`null = null` is unknown) (p. 90).

### Nulls and aggregates (p. 96)

- All aggregate functions **except `count(*)`** ignore nulls in their input.
- Because nulls are dropped, the collection can become empty.
- `count` of an empty collection = **0**.
- Every other aggregate on an empty collection = **null**.

### Aggregation worked numbers

- Computer Science salaries 75000, 65000, 92000 → `avg` = 232000 / 3 = **77,333.33** (p. 91).
- Add a fourth CS instructor at 75000. With duplicates eliminated: 232000 / 4 = 58,000 — **wrong**. Correct: **76,750** (pp. 91–92).
- `select dept_name, avg(salary) group by dept_name` (Figure 3.14, p. 93):

| dept_name | avg_salary |
|---|---|
| Biology | 72000 |
| Comp. Sci. | 77333 |
| Elec. Eng. | 80000 |
| Finance | 85000 |
| History | 61000 |
| Music | 40000 |
| Physics | 91000 |

  With `having avg(salary) > 42000` only Music (40000) is removed (Figure 3.16, p. 95).

### The grouping rule

Any attribute in the `select` clause (or the `having` clause) that is **not** inside an aggregate function **must** appear in the `group by` clause. Otherwise the query is erroneous, because each group could contain several different values and only one tuple is output per group (pp. 94–95).

```sql
/* erroneous query */
select dept_name, ID, avg(salary)
from instructor
group by dept_name;
```

### Set-comparison equivalences (p. 100)

| Form | Equivalent to | Form | Equivalent to |
|---|---|---|---|
| `= some` | `in` | `<> some` | **not** `not in` |
| `<> all` | `not in` | `= all` | **not** `in` |

`any` is a synonym for `some`.

### The two division / containment patterns

`not exists` with `except` simulates containment, "A contains B" = `not exists (B except A)` (pp. 101–102):

```sql
select S.ID, S.name
from student as S
where not exists ((select course_id from course where dept_name = 'Biology')
                  except
                  (select T.course_id from takes as T where S.ID = T.ID));
```

### The `unique` predicate's null trap (p. 103)

`unique` fails iff there exist two distinct tuples t₁, t₂ with t₁ = t₂. Since `t₁ = t₂` fails when **any** field is null, `unique` can return **true** even with multiple identical copies present, provided at least one attribute is null. It also returns **true on the empty set**.

### Why updates and deletes must be evaluated in two phases

- `delete from instructor where salary < (select avg(salary) from instructor);` — all tests must run before any deletion, or the average shifts mid-way and the result depends on tuple processing order (p. 110).
- `insert into student select * from student;` — the select must be fully evaluated first, or the insert could loop forever (absent a primary-key constraint) (p. 111).
- Two sequential `update` statements on overlapping ranges are order-dependent: 3% then 5% would give someone just under $100,000 **over 8 percent**. `case` in a single statement removes the hazard (pp. 112–113).

### Multiset relational algebra (Notes 3.1, 3.2, 3.3)

**Part 1 (p. 80).** SQL allows duplicates, so a multiset version of the algebra is defined:

1. If there are c₁ copies of t₁ in r₁ and t₁ satisfies σ_θ, there are c₁ copies of t₁ in σ_θ(r₁).
2. For each copy of t₁ in r₁ there is a copy of Π_A(t₁) in Π_A(r₁).
3. If there are c₁ copies of t₁ in r₁ and c₂ copies of t₂ in r₂, there are **c₁ ∗ c₂** copies of t₁.t₂ in r₁ × r₂.

Worked example: r₁ = {(1, a), (2, a)} with schema (A, B) and r₂ = {(2), (3), (3)} with schema (C). Then Π_B(r₁) = {(a), (a)} and Π_B(r₁) × r₂ = {(a,2), (a,2), (a,3), (a,3), (a,3), (a,3)}.

A basic query `select A1,…,An from r1,…,rm where P` is equivalent to

```
Π_{A1, A2, …, An}( σ_P( r1 × r2 × ⋯ × rm ) )
```

> The relational algebra **select** operation corresponds to the SQL **`where`** clause, not to the SQL `select` clause. The book calls the difference in meaning "an unfortunate historical fact" (p. 80).

**Part 2 (p. 97).** `union`/`intersect`/`except` map to the set versions of ∪, ∩, −; `union all`/`intersect all`/`except all` map to the multiset versions. The extended **aggregate operation γ** applies aggregate functions:

```
dept_name γ average(salary) (instructor)            -- average salary per department
γ average(salary) (instructor)                       -- whole relation as one group
dept_name γ average(salary) as avg_salary (instructor)  -- naming the aggregated value
```

(Earlier editions used the symbol 𝒜 for this operation.) And

```sql
select A1, A2, sum(A3)
from r1, r2, ..., rm
where P
group by A1, A2 having count(A4) > 2
```

is equivalent to

```
t1 ← σ_P(r1 × r2 × ⋯ × rm)
Π_{A1, A2, SumA3}( σ_{countA4 > 2}( A1,A2 γ sum(A3) as SumA3, count(A4) as countA4 (t1) ) )
```

**Part 3 (p. 108).** Subqueries have **no directly equivalent relational-algebra operation**. Most can be rewritten without subqueries. Two extended operations help:

- **Semijoin** r ⋉_{r.A = s.B} s outputs all tuples of r that have at least one matching tuple in s.
- **Antijoin** (written with a barred semijoin symbol, sometimes ▷) outputs all tuples of r that have **no** matching tuple in s.

They add no expressive power but are implemented very efficiently, and they rewrite many `exists` / `not exists` subqueries. Rewriting is in general not straightforward, so implementations extend the algebra by letting σ and Π invoke subqueries in their predicates and projection lists.

## Illustrations

How the three clauses compose, for `select name, course_id from instructor, teaches where instructor.ID = teaches.ID`:

```
   from instructor, teaches
   -----------------------------------------------
   | 12 instructor tuples × 13 teaches tuples    |
   |              = 156 tuples                   |
   -----------------------------------------------
                      |
                      v  where instructor.ID = teaches.ID
   -----------------------------------------------
   |  15 tuples (one per teaches row)            |
   -----------------------------------------------
                      |
                      v  select name, course_id
   -----------------------------------------------
   |  Srinivasan CS-101   Katz     CS-101        |
   |  Srinivasan CS-315   Katz     CS-319        |
   |  Srinivasan CS-347   Crick    BIO-101       |
   |  Wu         FIN-201  Crick    BIO-301       |
   |  Mozart     MU-199   Brandt   CS-190        |
   |  Einstein   PHY-101  Brandt   CS-190        |
   |  El Said    HIS-351  Brandt   CS-319        |
   |                      Kim      EE-181        |
   -----------------------------------------------
   Gold, Califieri and Singh are absent: they teach nothing.
```

(Figures 3.6 and 3.7, pp. 77–78.)

The five-step evaluation of an aggregating query (pp. 95–96):

```
  from     ->  relation R0
                   |
  where    ->  R1 = tuples of R0 satisfying P
                   |
  group by ->  G1, G2, ... Gk      (no group by: a single group G1 = R1)
                   |
  having   ->  keep only the Gi satisfying the group predicate
                   |
  select   ->  one tuple per surviving group,
               aggregates computed over that group
```

Three-valued logic as a lattice of what gets into the result:

```
      predicate value      tuple in result?
      ------------------   ----------------
      true                 yes
      false                no
      unknown              no          <-- the one that surprises people
```

Why nested `delete` must be two-phase (p. 110):

```
   phase 1: mark       phase 2: delete
   ---------------     ---------------
   avg = 76766         remove all marked tuples
   mark t if t.salary < avg

   NOT: delete t as soon as it is found to be below avg,
        because avg would then change while scanning,
        and the result would depend on scan order.
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 3 | Elmasri & Navathe |
|---|---|---|
| Scope | One chapter covering DDL, basic queries, set ops, nulls, aggregation, subqueries, updates | Split: [Ch 6](../course_book/ch06-basic-sql.md) (DDL, basic retrieval, INSERT/DELETE/UPDATE) and [Ch 7](../course_book/ch07-more-sql.md) (nulls, nested queries, joins, aggregation, views, assertions, triggers, schema change) |
| Running example | `university`: instructor, student, course, section, takes, teaches, department | `COMPANY`: EMPLOYEE, DEPARTMENT, DEPT_LOCATIONS, PROJECT, WORKS_ON, DEPENDENT |
| Case convention | Keywords and identifiers in lowercase (`select name from instructor`) | Keywords uppercase, attributes mixed case (`SELECT Fname FROM EMPLOYEE`) |
| Three-valued logic | Stated as three rules per connective (pp. 89–90) | Given as full truth tables (Table 7.1, E&N p. 208) — same semantics, and the same rule that only TRUE selects a tuple |
| Joined-table syntax | Deferred entirely to Section 4.1 | In Ch 7 (NATURAL JOIN, INNER/LEFT/RIGHT/FULL OUTER JOIN, CROSS JOIN) |
| Views, assertions, triggers | Views and assertions in Ch 4; triggers in Ch 5 | All in Ch 7 (§7.2 assertions and triggers, §7.3 views) |
| Schema change | `alter table add` / `drop` only, briefly (p. 71) | A dedicated section 7.4 with CASCADE / RESTRICT semantics |
| `CREATE INDEX` | Deferred to Section 4.6 | Noted in §6.5 as vendor-specific and outside standard SQL |
| `unique` predicate | Covered (§3.8.4), with the null subtlety | Not covered |
| `lateral` | Covered (§3.8.5) | Not covered |
| `with` clause | Covered (§3.8.6) | Covered in §7.1 (including recursive WITH) |
| Division / "for all" | `not exists` with `except` (p. 102) | The same NOT EXISTS pattern, Q3A/Q3B in §7.1 |
| `coalesce` | Mentioned, detail deferred to §4.5.2 | Not emphasised |
| Formal grounding | Three Note boxes building the multiset relational algebra and the σ/Π/γ translation, plus semijoin and antijoin | No equivalent; E&N keeps the algebra in its own Ch 8 and only notes clause-to-operator analogies |

Things to take from each: Silberschatz is the better reference for **duplicate semantics** (the `all` variants are tabulated with worked counts), for the **formal algebra translation**, and for the **evaluation-order rules**. Elmasri is the better reference for **joined-table syntax**, **views** and **schema evolution**, because Silberschatz postpones all three.

Terminology to keep straight: both books warn that the SQL `SELECT` clause is a *projection*, not the algebra's select (σ), which is the `WHERE` clause. Silberschatz states it bluntly in Note 3.1; Elmasri states it at the top of §6.3.

## Common pitfalls

- **Forgetting the join predicate** in `where` gives the full Cartesian product. For the sample data that is 156 tuples; for 200 instructors teaching three courses each it is 120,000 (p. 79).
- **`select` retains duplicates, but the set operations do not.** Rewriting an `intersect` as `in` requires adding `distinct` by hand to match (p. 98).
- **`unknown` is not `false`** — but both keep a tuple out of the result. The asymmetry shows up under `not`: `not (1 < null)` is unknown, not true (pp. 89–90).
- **Nulls are compared differently by predicates and by `distinct`/set operations.** `null = null` is unknown in a predicate, but two nulls count as identical when eliminating duplicates (p. 90).
- **`count(*)` counts nulls; everything else ignores them.** And `count` of an empty collection is 0 while every other aggregate returns null (p. 96).
- **`distinct` inside an aggregate changes the answer.** For `avg` it usually makes it wrong (232000/4 = 58000 instead of 76750); for `count(distinct ID)` it is the whole point (pp. 91–92).
- **`distinct` cannot be used with `count(*)`** (p. 92).
- **A non-aggregated attribute not in `group by` is an error**, not a silently-picked value (p. 94).
- **`<> some` is not `not in`, and `= all` is not `in`.** Only `= some` ≡ `in` and `<> all` ≡ `not in` hold (p. 100).
- **`unique` is true on an empty subquery result**, which is what makes "offered at most once" work, and it can also be true despite duplicates if a field is null (p. 103).
- **`having` runs after grouping; `where` runs before.** Putting an aggregate in `where` is an error; putting a row condition in `having` is usually a mistake (pp. 95–96).
- **`drop table` is not `delete from`.** The former removes the schema too (pp. 69–71).
- **`alter table add` fills existing rows with null**, so the new attribute cannot be declared `not null` at that point (p. 71).
- **Sequential `update` statements over overlapping ranges are order-dependent.** Use `case` (pp. 112–113).
- **Integer division loses precision** in `(select count(*) …) / (select count(*) …)`; multiply by 1.0 (p. 107).
- **`char` vs `varchar` comparisons** can return false for the same logical value, because padding behaviour across the two types is implementation-dependent. Use `varchar` (pp. 67–68).

## Self-check

1. In what order are the `from`, `where` and `select` clauses evaluated, and why does writing order differ from evaluation order?
2. Four ECE-101 sections ran in Fall 2017 and two in Spring 2018. How many ECE-101 tuples appear in the result of `union all`, `intersect all` and `except all`?
3. Why does SQL retain duplicates by default, and what guarantees a relation has none?
4. What is the value of `false and unknown`, and of `false or unknown`? Which of the two keeps a tuple in the result?
5. Which aggregate function does **not** ignore nulls, and what does each aggregate return on an empty collection?
6. Why is `select dept_name, ID, avg(salary) from instructor group by dept_name` rejected?
7. Which of `= some`, `<> some`, `= all`, `<> all` are equivalent to `in` or `not in`?
8. Give the `not exists` idiom for "relation A contains relation B", and name the query it is used for in this chapter.
9. Why must `delete from instructor where salary < (select avg(salary) from instructor)` test every tuple before deleting any?
10. What does `lateral` permit that an ordinary `from`-clause subquery cannot do?

<details><summary>Answers</summary>

1. Evaluation order is **from, then where, then select**: `from` builds the Cartesian product, `where` filters it, `select` projects. The clauses must be *written* select-from-where, which is simply SQL syntax; the authors note that reading them in operational order is the easiest way to understand them (pp. 76, 78–79).
2. `union all`: **6** (sum of copies). `intersect all`: **2** (minimum). `except all`: **2** (difference, since 4 − 2 > 0). For comparison, the duplicate-eliminating `union`, `intersect` and `except` give 1, 1 and 0 (pp. 87–89).
3. Because duplicate elimination is time-consuming, so SQL allows duplicates in both stored relations and query results. A relation whose schema includes a **primary-key declaration** cannot contain duplicate tuples, since they would violate the constraint (p. 72, footnote 1).
4. `false and unknown` = **false**; `false or unknown` = **unknown**. Neither keeps the tuple: a tuple enters the result **only** if the predicate is *true* (p. 90).
5. **`count(*)`** does not ignore nulls; all other aggregates do. On an empty collection `count` returns **0** and every other aggregate returns **null** (p. 96).
6. `ID` is neither in the `group by` clause nor inside an aggregate. Each instructor in a `dept_name` group can have a different `ID`, and only one tuple is output per group, so there is no unique way to choose which `ID` to output. SQL disallows such cases (p. 94).
7. `= some` ≡ `in`, and `<> all` ≡ `not in`. The other two are **not** equivalent: `<> some` is not `not in`, and `= all` is not `in` (p. 100).
8. "A contains B" is `not exists (B except A)`. It is used for "Find all students who have taken all courses offered in the Biology department" (pp. 101–102).
9. If some tuples were deleted before the others had been tested, the average salary would change part-way through, and the final result would depend on the order in which tuples were processed (p. 110).
10. `lateral` lets a `from`-clause subquery access attributes of **preceding tables or subqueries in the same `from` clause** — ordinarily forbidden. The chapter's example prints each instructor's name, salary and department average by correlating the subquery with `instructor I1` (p. 105).

</details>
