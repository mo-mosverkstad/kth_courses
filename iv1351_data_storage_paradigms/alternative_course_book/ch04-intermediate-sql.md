# Chapter 4 — Intermediate SQL

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part One: Relational Languages · pp. 125–180
> **IV1351 relevance:** **Core.** Lecture 3 (SQL) and Project 2: joins, views, integrity constraints and index definition. Section 4.7 (Authorization) also backs Project 3.
> **Main course book:** Elmasri & Navathe [Ch 7](../course_book/ch07-more-sql.md) (joined tables, views, assertions), [Ch 5](../course_book/ch05-relational-model-and-constraints.md) (constraints) and [Ch 30](../course_book/ch30-database-security.md) (GRANT / REVOKE, roles, row-level security).

## At a glance

- The chapter continues SQL with more complex queries, view definition, transactions, integrity constraints, more data-definition detail, and authorization (p. 125).
- **Joins.** `natural join` equates all same-named attributes; `join … using (…)` equates only the listed ones; `join … on <predicate>` takes any predicate. Any join type (inner, left/right/full outer) combines with any join condition (Figure 4.7, pp. 127–136).
- **Outer joins** keep tuples that would be "lost" in a join and pad them with nulls. For outer joins, **`on` and `where` behave differently**: `on` is part of the join, `where` filters afterwards (pp. 131–135).
- **Views** are virtual relations. The system stores the defining query, not its result, and substitutes it wherever the view is used (*view expansion*). **Materialized views** store the result and need *view maintenance*. Only simple views are updatable (pp. 137–143).
- **Transactions** end with `commit work` or `rollback work`. Many systems auto-commit each statement by default (pp. 143–145).
- **Integrity constraints**: `not null`, `unique`, `check`, primary and foreign keys with `on delete/update cascade | set null | set default`, named constraints, deferred checking, and assertions. A `check` is satisfied unless it is **false**, so unknown passes (pp. 145–153).
- **Types and schemas**: date/time and `interval`, `cast`, `coalesce`, defaults, `clob`/`blob`, `create type` vs `create domain`, identity columns, `create table … like` / `as`, and the catalog → schema → relation naming hierarchy (pp. 153–163).
- **Indices** are physical, not part of the SQL standard, but almost universally supported with `create index` (pp. 164–165). **Authorization** covers privileges, roles, view authorization, `references`, `with grant option`, the authorization graph, cascading revocation, `granted by current_role`, and row-level authorization (pp. 165–173).

## Section by section

### Chapter introduction

- The chapter covers more complex SQL queries, view definition, transactions, integrity constraints, more on SQL data definition, and authorization (p. 125).

### 4.1 Join Expressions

- Chapter 3 combined relations with the Cartesian product (except in set operations). The join operations let some queries be written more naturally and express some that are hard with the Cartesian product alone (p. 125).
- All examples use `student` (Figure 4.1) and `takes` (Figure 4.2). `takes` has a **null grade** for student 98988 in BIO-301, section 1, Summer 2018, meaning the grade has not been awarded yet (pp. 125–126).

**4.1.1 The Natural Join**

- `select name, course_id from student, takes where student.ID = takes.ID;` outputs only students who have taken some course (p. 126).
- The matching condition most often equates **all attributes with matching names**, so SQL provides `natural join` for that common case (p. 127).
- Natural join considers only pairs of tuples with the same value on the attributes that appear in **both** schemas. `student natural join takes` has **22 tuples** (Figure 4.3). Common attributes appear **only once**, and the attribute order is: common attributes first, then those only in the first relation, then those only in the second (p. 127).

```sql
select name, course_id
from student natural join takes;
```

- Footnote 1: `cross join` is the keyword form of the Cartesian product, so `from student, takes` equals `from student cross join takes` (p. 127).
- Conceptually the natural join expression in `from` is replaced by the relation it evaluates to, and then `where` and `select` run on it. Footnote 2: because of this, some systems do not let you write `student.ID` or `takes.ID` for the join attributes in the result. Some allow it, and some allow it for every attribute except the join attributes (p. 128).
- A `from` clause may chain natural joins, `from r1 natural join r2 natural join … natural join rm`. More generally it is `from E1, E2, …, En`, where each Ei is a relation or a natural-join expression (pp. 128–129).
- **The danger of natural join** (p. 129):

```sql
-- correct
select name, title
from student natural join takes, course
where takes.course_id = course.course_id;

-- NOT the same result
select name, title
from student natural join takes natural join course;
```

  `student natural join takes` contains `dept_name` (the student's department), and `course` also has `dept_name`. The second query therefore also equates them, which **drops every (student, course) pair where the student takes a course outside their own department** (p. 129).
- **`join … using`** specifies exactly which columns to equate (pp. 129–130):

```sql
select name, title
from (student natural join takes) join course using (course_id);
```

  `r1 join r2 using (A1, A2)` matches t1 and t2 if t1.A1 = t2.A1 and t1.A2 = t2.A2. Even if both relations have an attribute A3, t1.A3 = t2.A3 is not required. Both relations must have attributes with the listed names (p. 129).

**4.1.2 Join Conditions**

- The `on` condition allows a general predicate over the relations being joined. It is written like a `where` predicate and placed at the end of the join expression (p. 130):

```sql
select *
from student join takes on student.ID = takes.ID;
```

- This is almost `student natural join takes`, but `ID` appears **twice** in the result. It is equivalent to `select * from student, takes where student.ID = takes.ID;`. To show `ID` once, list the attributes explicitly (p. 130):

```sql
select student.ID as ID, name, dept_name, tot_cred,
       course_id, sec_id, semester, year, grade
from student join takes on student.ID = takes.ID;
```

- `on` can express any SQL predicate, so it is richer than natural join. For an inner join, the `on` predicate can always be moved to `where`, so `on` may look redundant. It is kept for two reasons (pp. 130–131):
  1. For **outer joins**, `on` conditions behave differently from `where` conditions.
  2. A query is often more readable with the join condition in `on` and the other conditions in `where`.

**4.1.3 Outer Joins**

- `select * from student natural join takes;` loses students who took no course. **Snow (ID 70557)** is in `student` but not in `takes`, so Snow is missing from the result (p. 131).
- The **outer join** preserves the tuples that a join would lose by creating result tuples containing nulls (p. 131). There are three forms (pp. 131–132):
  - **left outer join**: preserves tuples only of the relation named **before** (to the left of) the operator;
  - **right outer join**: preserves tuples only of the relation named **after** it;
  - **full outer join**: preserves tuples of **both** relations.
- Joins that do not preserve nonmatched tuples are called **inner joins** (p. 132).
- **How a left outer join is computed** (p. 132): first compute the inner join. Then, for every tuple t of the left relation that matches no tuple of the right relation, add a tuple r whose left-side attributes come from t and whose other attributes are null.

```sql
select *
from student natural left outer join takes;
```

  Figure 4.4 includes `(70557, Snow, Physics, 0, null, null, null, null, null)` (pp. 132–133). Footnote 3: the book writes nulls as `null`, but most systems show a blank field.
- "Find all students who have not taken a course" (p. 132):

```sql
select ID
from student natural left outer join takes
where course_id is null;
```

- The right outer join is symmetric. `takes natural right outer join student` gives the same result except for **attribute order** (Figure 4.5, pp. 132–134).
- The full outer join is the left plus the right: it pads unmatched tuples from both sides. In other words, it is **the union of a left outer join and the corresponding right outer join**. Footnote 4: MySQL implements only left and right outer join, so a full outer join must be written that way there (p. 133).
- Full outer join example: "Display a list of all students in the Comp. Sci. department, along with the course sections, if any, that they have taken in Spring 2017; all course sections from Spring 2017 must be displayed, even if no student from the Comp. Sci. department has taken the course section" (p. 134):

```sql
select *
from (select *
      from student
      where dept_name = 'Comp. Sci.')
     natural full outer join
     (select *
      from takes
      where semester = 'Spring' and year = 2017);
```

  Result (Figure 4.6, p. 135): Zhang (null section), Shankar CS-190, Williams CS-190, Brown (null section), and a row for ID 76653 with null student attributes and the section ECE-181 (printed so in the figure; `takes` lists it as EE-181).
- `on` works with outer joins as well. `student left outer join takes on student.ID = takes.ID` is the left natural outer join except that `ID` appears twice (p. 135).
- **Why `on` and `where` differ for outer joins** (p. 135). The outer join adds null-padded tuples only for tuples that do not contribute to the corresponding inner join. `on` is part of the outer-join specification, and `where` is not:

```sql
select *
from student left outer join takes on true
where student.ID = takes.ID;
```

  With `on true` every pair matches, so no null-padded tuples are generated and the outer join is just the Cartesian product. Every Snow row then has different `student.ID` and `takes.ID`, so `where` removes them all and **Snow never appears**. The version with the predicate in `on` does include Snow's padded tuple (p. 135). Footnote 5: systems without the constant `true` can use a tautology such as `1=1`.

**Note 4.1 — SQL and multiset relational algebra, part 4** (p. 136). The algebra has left outer join ⟕θ, right outer join ⟖θ and full outer join ⟗θ, plus natural join ⋈ and the natural versions ⟕, ⟖, ⟗. The definitions match SQL's.

**4.1.4 Join Types and Conditions**

- Normal joins are called **inner joins**. The keyword `inner` is optional, and `join` without `outer` means an inner join (p. 136):

```sql
select * from student join takes using (ID);
-- is equivalent to
select * from student inner join takes using (ID);
```

  Likewise `natural join` equals `natural inner join` (p. 136).
- **Any join type can be combined with any join condition** (Figure 4.7, p. 136):

| Join types | Join conditions |
|---|---|
| inner join | natural |
| left outer join | on <predicate> |
| right outer join | using (A1, A2, …, An) |
| full outer join | |

### 4.2 Views

- Not every user should see every relation. A clerk may need an instructor's ID, name and department but not the salary: `select ID, name, dept_name from instructor;` (p. 137).
- Apart from security, users may want a personalized collection of "virtual" relations that matches their intuition, e.g. all Physics sections in Fall 2017 with building and room number (p. 137).
- Computing and storing such query results goes stale when the underlying data changes, so in general it is a bad idea (with exceptions studied later). SQL instead lets a **virtual relation** be defined by a query. It is not precomputed and stored but computed whenever it is used. This extends the `with` clause idea beyond a single query (p. 137).

**4.2.1 View Definition**

```sql
create view v as <query expression>;
```

- `<query expression>` is any legal query expression (p. 138).

```sql
create view faculty as
    select ID, name, dept_name
    from instructor;

create view physics_fall_2017 as
    select course.course_id, sec_id, building, room_number
    from course, section
    where course.course_id = section.course_id
      and course.dept_name = 'Physics'
      and section.semester = 'Fall'
      and section.year = 2017;
```

- The database stores the **query expression** associated with the view, and the view's tuples are created on demand by computing it (p. 138).
- Users can be given access to views instead of, or as well as, relations (Section 4.7) (p. 138).
- **Views vs `with`:** a view stays available until explicitly dropped. A `with` subquery is local to the query in which it is defined (p. 138).

**4.2.2 Using Views in SQL Queries**

- A view name may appear anywhere a relation name may appear (pp. 138–139):

```sql
select course_id
from physics_fall_2017
where building = 'Watson';
```

- Attribute names can be given explicitly, which is needed when an expression such as `sum(salary)` has no name (p. 139):

```sql
create view departments_total_salary(dept_name, total_salary) as
    select dept_name, sum(salary)
    from instructor
    group by dept_name;
```

- Views are usually implemented by storing the definition, not the result. **Wherever a view relation appears in a query, it is replaced by the stored query expression**, so the view is recomputed every time the query is evaluated (p. 139).
- A view may be defined using another view (p. 139):

```sql
create view physics_fall_2017_watson as
    select course_id, room_number
    from physics_fall_2017
    where building = 'Watson';
```

  This is equivalent to inlining the definition of `physics_fall_2017` as a subquery in the `from` clause (p. 139).

**4.2.3 Materialized Views**

- Some systems store view relations but keep them up to date when the underlying relations change. These are **materialized views** (p. 140).
- If `departments_total_salary` were materialized, queries on it could run much faster. But inserting or deleting an `instructor` tuple, or updating a salary, means the stored result must be updated (p. 140).
- Keeping it current is **materialized view maintenance**, or just **view maintenance** (Section 16.5). The options (p. 140):
  - **immediate**: when any underlying relation is updated;
  - **lazy**: when the view is accessed;
  - **periodic**: the contents may be **stale** in between, so the view should not be used when the application needs up-to-date data;
  - some systems let the DBA choose per view.
- Materialization helps views that are used often, and applications that need fast answers to aggregate queries over large relations, since the aggregate is much smaller than its source. The benefit must be weighed against storage cost and update overhead (p. 140).
- **SQL does not define a standard way to declare a view materialized.** Many systems have their own extensions (p. 140).

**4.2.4 Update of a View**

- A modification expressed through a view must be translated into a modification of the actual relations, and this causes serious problems (p. 140).
- `insert into faculty values ('30765', 'Green', 'Music');` must become an insertion into `instructor`, which needs a salary. There are two reasonable options (p. 141):
  - reject the insertion with an error;
  - insert `('30765', 'Green', 'Music', null)` into `instructor`.
- A worse case is a view over a join (p. 141):

```sql
create view instructor_info as
    select ID, name, building
    from instructor, department
    where instructor.dept_name = department.dept_name;

insert into instructor_info
    values ('69987', 'White', 'Taylor');
```

  With no instructor 69987 and no department in Taylor, the only possible inserts are `('69987', 'White', null, null)` into `instructor` and `(null, 'Taylor', null)` into `department` (Figure 4.8). **The view still does not contain `('69987', 'White', 'Taylor')`**, because null does not join with null. There is no way to get the intended effect using nulls (pp. 141–142).
- So modifications through views are generally not permitted except in limited cases, and systems differ (p. 141). **In general an SQL view is updatable if all of the following hold** for its defining query (pp. 141–142):
  1. The `from` clause has only **one** database relation.
  2. The `select` clause contains only attribute names of that relation, with **no expressions, aggregates, or `distinct`**.
  3. Any attribute **not** listed in `select` can be set to null, meaning it has no `not null` constraint and is not part of a primary key.
  4. The query has **no `group by` or `having`**.
- Under these rules updates, inserts and deletes are allowed on (p. 143):

```sql
create view history_instructors as
    select *
    from instructor
    where dept_name = 'History';
```

- A problem remains. Inserting `('25566', 'Brown', 'Biology', 100000)` into `history_instructors` succeeds in `instructor`, but the tuple **does not appear in the view**. SQL allows this by default (p. 143).
- **`with check option`** at the end of the view definition makes the system reject an insert whose tuple fails the view's `where` condition. Updates whose new value fails the condition are rejected too (p. 143).
- SQL:1999 has more complex rules that allow updates through a larger class of views, too complex to cover here (p. 143).
- An alternative, often preferable, is an **`instead of` trigger** (Section 5.3), which replaces the default insert, update and delete on a view with actions designed for that case (p. 143).

### 4.3 Transactions

- A **transaction** is a sequence of query and/or update statements. The standard says it **begins implicitly** when an SQL statement is executed. It must end with one of (p. 143):
  - **`commit work`**: makes the transaction's updates permanent. A new transaction then starts automatically.
  - **`rollback work`**: undoes all the transaction's updates, restoring the state before its first statement.
- The keyword `work` is optional in both (p. 143).
- Commit is like saving an edited document, and rollback is like quitting the edit session without saving. **After `commit work`, `rollback work` cannot undo the effects.** If there is a failure (an error in a statement, a power outage, a crash) before commit, the system guarantees the effects are rolled back. After a crash, the rollback happens on restart (pp. 143–144).
- Examples (p. 144):
  - a bank transfer, where a crash after the debit and before the credit leaves balances inconsistent (or the reverse order);
  - keeping `student.tot_cred` in step with `takes` when a grade is recorded.
- By committing only after all steps are done, or rolling everything back, the database presents a transaction as **atomic** (indivisible): either all its effects are reflected or none are (p. 144).
- If a program ends without either command, the updates are committed or rolled back, and **the standard does not say which** (implementation dependent) (p. 144).
- **Autocommit.** In many implementations, including MySQL and PostgreSQL, each SQL statement is by default a transaction of its own and is committed as soon as it runs. It must be turned off to run a multi-statement transaction, often with `set autocommit off`. Footnote 6: JDBC and ODBC have a standard way to turn it on and off (Sections 5.1.1, 5.1.3) (p. 144).
- SQL:1999 also allows `begin atomic … end`, where the enclosed statements form one transaction committed by default on reaching `end`. Only some systems (e.g. SQL Server) support it. MySQL and PostgreSQL support `begin` but not `end`, so the transaction must be closed with `commit work` or `rollback work` (p. 145).
- **Oracle** does *not* auto-commit DML by default, so forgetting `commit` means all changes are rolled back on disconnect. Footnote 7: Oracle does automatically commit DDL. Local configuration may override the default (p. 145).
- Further properties: Chapter 17; implementation: Chapters 18 and 19 (p. 145).

### 4.4 Integrity Constraints

- **Integrity constraints** ensure that changes by *authorized* users do not cause a loss of data consistency. They guard against accidental damage, while **security constraints** guard against access by *unauthorized* users (p. 145).
- Examples (p. 145): an instructor name cannot be null; no two instructors share an ID; every `dept_name` in `course` matches one in `department`; a department budget must exceed $0.00.
- An integrity constraint can in general be an arbitrary predicate, but those can be costly to test, so most systems only allow constraints that can be tested with minimal overhead. Functional dependencies, another kind, come in Chapter 7 (p. 145).
- Constraints are usually declared in `create table`, but can be added later with `alter table table-name add constraint`. The system first checks that the relation satisfies the constraint. If it does, the constraint is added; otherwise the command is rejected (p. 146).

**4.4.1 Constraints on a Single Relation**

- Besides the primary key, `create table` may include `not null`, `unique` and `check(<predicate>)` (p. 146).

**4.4.2 Not Null Constraint**

- Null belongs to every domain, so by default it is legal for every attribute. For some attributes it is inappropriate, e.g. a `student` with a null `name`, or a null department `budget` (p. 146):

```sql
name   varchar(20)   not null
budget numeric(12,2) not null
```

- `not null` is an example of a **domain constraint**. Any modification that would insert a null there generates an error (p. 146).
- **SQL prohibits nulls in the primary key**, so a primary-key attribute does not need an explicit `not null` (p. 146).

**4.4.3 Unique Constraint**

```sql
unique (Aj1, Aj2, ..., Ajm)
```

- The listed attributes form a **superkey**: no two tuples can be equal on all of them. However, **`unique` attributes may be null** unless they are explicitly declared `not null`. A null equals no other value, so this treatment matches the `unique` construct of Section 3.8.4 (p. 147).

**4.4.4 The Check Clause**

- `check(P)` on a relation declaration requires every tuple to satisfy predicate P. It is commonly used to restrict attribute values, in effect creating a powerful type system. For example, `check (budget > 0)` on `department` (p. 147).
- It can simulate an enumerated type (p. 147):

```sql
create table section
    (course_id    varchar(8),
     sec_id       varchar(8),
     semester     varchar(6),
     year         numeric(4,0),
     building     varchar(15),
     room_number  varchar(7),
     time_slot_id varchar(4),
     primary key (course_id, sec_id, semester, year),
     check (semester in ('Fall', 'Winter', 'Spring', 'Summer')));
```

- **Nulls and `check`:** a `check` clause is satisfied **if it is not false**, so clauses that evaluate to **unknown are not violations**. If nulls are not wanted, a separate `not null` is needed (p. 147).
- A `check` may stand alone or be part of an attribute declaration (Figure 4.9). By convention, single-attribute constraints go with the attribute and more complex ones at the end of `create table` (pp. 147–149).
- By the standard, the predicate may be arbitrary and **may include a subquery**, but **none of the widely used products allows a subquery in `check`** (p. 149).

**4.4.5 Referential Integrity**

- A referential-integrity constraint requires values in the referencing relation to appear in the referenced relation. A foreign key is the form where the referenced attributes are a primary key (Section 2.3) (p. 149).
- By default a foreign key references the **primary-key** attributes. The attributes can also be listed explicitly (p. 149):

```sql
foreign key (dept_name) references department(dept_name)
```

  Footnote 8: some systems, notably MySQL, require the explicit list.
- The listed referenced attributes **must be declared a superkey** of the referenced relation, with either `primary key` or `unique`. The more general referential constraint, where the referenced columns are not a candidate key, **cannot be specified directly in SQL**. The standard's alternative constructs (Section 4.4.8) are not supported by any widely used system (p. 149).
- The foreign key and the referenced attributes must be **compatible**: the same number of attributes, with compatible data types (p. 149).
- Short form on an attribute: `dept_name varchar(20) references department` (p. 150).
- **The default response to a violation is to reject the action**, that is, roll back the transaction. A foreign key may instead specify a repair when a *delete or update on the referenced relation* violates it (p. 150):

```sql
create table course
    (...
     foreign key (dept_name) references department
         on delete cascade
         on update cascade,
     ...);
```

  - `on delete cascade`: deleting a `department` tuple deletes the `course` tuples that refer to it.
  - `on update cascade`: updating the referenced `dept_name` updates `course.dept_name` to the new value.
  - `set null` sets the referencing field to null, and `set default` sets it to the domain's default value.
- Over a chain of foreign keys, a delete or update at one end can propagate along the whole chain. **If a cascade causes a violation that a further cascade cannot handle, the system aborts the transaction**, undoing all its changes including the cascaded ones (p. 150).
- **Nulls in foreign keys:** foreign-key attributes may be null unless declared `not null`. If **all** foreign-key columns of a tuple are non-null, the usual definition applies. **If any column is null, the tuple automatically satisfies the constraint.** SQL has constructs to change this behaviour, which the book does not cover (p. 150).

**4.4.6 Assigning Names to Constraints**

- `constraint <name>` before a constraint names it, so it can be dropped later (p. 151):

```sql
salary numeric(8,2), constraint minsalary check (salary > 29000),

alter table instructor drop constraint minsalary;
```

- Without a name, one must first find the system-assigned name using system-specific features. In Oracle, the system table `user_constraints` holds it (p. 151).

**4.4.7 Integrity Constraint Violation During a Transaction**

- A constraint may be violated temporarily inside a transaction. Example: `person(name, spouse)` with `spouse` a foreign key on `person`. Inserting John (spouse Mary) and Mary (spouse John) violates the constraint after the first insert, **whichever comes first**, and satisfies it after the second (p. 151).
- **`initially deferred`** on a constraint makes it checked at the **end of the transaction**, not at intermediate steps (p. 151).
- **`deferrable`** means it is checked immediately by default but can be deferred. Inside a transaction, `set constraints constraint-list deferred` defers the listed constraints to the end of that transaction. **Constraints in the list must have names** (p. 151).
- The default is immediate checking, and **many implementations do not support deferred checking** (p. 151).
- A work-around, if `spouse` can be null: insert both with null spouses and update them afterwards. This needs more programming and fails if the attribute cannot be null (pp. 151–152).

**4.4.8 Complex Check Conditions and Assertions**

- With subqueries in `check`, the `time_slot_id` referential constraint could be written as below. It would have to be checked not only when `section` changes but also when `time_slot` changes (a delete or modification there) (p. 152):

```sql
check (time_slot_id in (select time_slot_id from time_slot))
```

- "Every section has at least one instructor" cannot be a foreign key from `section` to `teaches`, because `(course_id, sec_id, semester, year)` is **not a candidate key of `teaches`**. A subquery `check` could enforce it if supported (p. 152).
- Complex checks protect integrity but **may be costly to test**, since modifications to the referenced relations also trigger re-evaluation (p. 152).
- An **assertion** is a predicate expressing a condition the database should always satisfy (p. 152). Examples:
  - each student's `tot_cred` equals the sum of credits of courses completed successfully;
  - an instructor cannot teach in two different classrooms in the same semester and time slot. Footnote 9: "cannot teach two courses in the same slot" may not hold because of cross-listed courses.

```sql
create assertion <assertion-name> check <predicate>;
```

```sql
create assertion credits_earned_constraint check
(not exists (select ID
             from student
             where tot_cred <> (select coalesce(sum(credits), 0)
                                from takes natural join course
                                where student.ID = takes.ID
                                  and grade is not null and grade <> 'F')))
```

  (Figure 4.10, p. 153.)
- **SQL has no "for all X, P(X)" construct**, so it is written as "**not exists** X such that **not** P(X)" (p. 153).
- When an assertion is created, the system tests it. From then on, any modification is allowed only if it does not violate the assertion. This can add **significant overhead**, so assertions should be used with great care. Some vendors omit general assertions or support only specialised forms that are easier to test (p. 153).
- **None of the widely used systems supports subqueries in `check` or `create assertion`.** Equivalent functionality can be built with **triggers** (Section 5.3), which also shows how to enforce the `time_slot_id` constraint (p. 153).

### 4.5 SQL Data Types and Schemas

**4.5.1 Date and Time Types in SQL**

| Type | Meaning |
|---|---|
| `date` | Calendar date: four-digit year, month, day |
| `time` | Time of day in hours, minutes, seconds. `time(p)` sets the number of fractional second digits (default 0). `time with timezone` stores the zone |
| `timestamp` | Date plus time. `timestamp(p)` sets fractional digits (default **6**). `with timezone` stores the zone |

```sql
date '2018-04-25'
time '09:30:00'
timestamp '2018-04-25 10:29:01.45'
```

- Dates must be written **year, month, day**. Footnote 10: many systems accept more flexible string conversions (p. 154).
- `extract (field from d)` returns `year`, `month`, `day`, `hour`, `minute` or `second`; `timezone_hour` and `timezone_minute` give the zone (p. 154).
- Current-time functions (p. 154):
  - `current_date`;
  - `current_time` (with time zone) and `localtime` (without);
  - `current_timestamp` (with time zone) and `localtimestamp` (without).
- MySQL also has `datetime`, which is not adjustable for time zone. Time handling has many special cases (standard vs daylight/summer time), and systems differ in the range they can represent (p. 154).
- The **`interval`** type: if x and y are dates, `x − y` is an interval, the number of days from x to y. Adding or subtracting an interval to a date or time gives a date or time (p. 154).

**4.5.2 Type Conversion and Formatting Functions**

- `cast (e as t)` converts expression e to type t. Example: `ID` is `varchar(5)`, so ordering by it puts 11111 before 9. Casting fixes the order (p. 155):

```sql
select cast(ID as numeric(5)) as inst_id
from instructor
order by inst_id
```

- Display formatting is **conversion of format, not of type**, and varies by system: MySQL `format`; Oracle and PostgreSQL `to_char`, `to_number`, `to_date`; SQL Server `convert` (p. 155).
- **`coalesce`** takes any number of arguments, **all of the same type**, and returns the **first non-null** one (p. 155):

```sql
select ID, coalesce(salary, 0) as salary
from instructor
```

- Because of the same-type rule, `coalesce` cannot show a null salary as `'N/A'`. Oracle's **`decode`** can. It has no type-matching requirement, and **null matches null** (pp. 155–156):

```sql
decode (value, match-1, replacement-1, match-2, replacement-2, ...,
        match-N, replacement-N, default-replacement);

select ID, decode(salary, null, 'N/A', salary) as salary
from instructor
```

**4.5.3 Default Values**

```sql
create table student
    (ID        varchar(5),
     name      varchar(20) not null,
     dept_name varchar(20),
     tot_cred  numeric(3,0) default 0,
     primary key (ID));

insert into student(ID, name, dept_name)
    values ('12789', 'Newman', 'Comp. Sci.');
```

- An insert that omits `tot_cred` gets 0 (p. 156).

**4.5.4 Large-Object Types**

- **`clob`** holds character large objects and **`blob`** binary ones. "lob" means "Large OBject" (p. 156):

```sql
book_review clob(10KB)
image       blob(10MB)
movie       blob(2GB)
```

- Retrieving a whole large object into memory is inefficient or impractical. Applications instead fetch a **locator** with SQL and use it from the host language to read the object **in small pieces**, much like reading a file with `read` calls. JDBC supports this (pp. 156–158).

**Note 4.2 — Temporal validity** (p. 157)

- To keep salary histories, add start and end dates. These are the **valid time** values. There may then be several `instructor` tuples with the same `ID`; keys for temporal data are discussed in Section 7.10.
- Oracle 12c syntax declares the interval and queries it:

```sql
create table instructor
    (...
     start_date date,
     end_date   date,
     period for valid_time (start_date, end_date),
     ...);

select name, salary, start_date, end_date
from instructor as of period for valid_time '20-JAN-2014';

select name, salary, start_date, end_date
from instructor versions period for valid_time between '20-JAN-2014' and '30-JAN-2014';
```

- Oracle 12c can also run stored procedures as of a time period. These constructs make the queries easier to write, but the queries can be written without them.

**4.5.5 User-Defined Types**

- SQL has two forms of user-defined types: **distinct types** (covered here) and **structured data types** with nested records, arrays and multisets (Section 8.2) (p. 158).
- At the implementation level both instructor names and department names are strings, but "find instructors with the same name as a department" is not meaningful. Assigning a name to a department name, or comparing dollars with pounds, is almost surely a programming error. A good type system should catch these (p. 158).

```sql
create type Dollars as numeric(12,2) final;
create type Pounds  as numeric(12,2) final;

create table department
    (dept_name varchar(20),
     building  varchar(15),
     budget    Dollars);
```

- Footnote 11: `final` is not really meaningful here but is required by SQL:1999. Some implementations let it be omitted (p. 158).
- **Assigning a `Dollars` value to a `Pounds` variable is a compile-time error**, even though both are `numeric(12,2)` (p. 158).
- Strong typing also rejects `department.budget + 20`. Use `cast (department.budget to numeric(12,2))` (sic, as printed), do the arithmetic, and cast back to `Dollars` to store it (p. 159).
- `drop type` and `alter type` exist (p. 159).
- **Domains** (SQL-92, before user-defined types arrived in SQL:1999) add integrity constraints to an underlying type (p. 159):

```sql
create domain DDollars as numeric(12,2) not null;
```

- **Two significant differences between types and domains** (p. 159):
  1. **Domains can have constraints** (e.g. `not null`) **and default values**. User-defined types cannot, because they are also meant for procedural extensions of SQL, where constraints may not be enforceable.
  2. **Domains are not strongly typed**: a value of one domain can be assigned to another as long as the underlying types are compatible.
- `check` on a domain (pp. 159–160):

```sql
create domain YearlySalary numeric(8,2)
    constraint salary_value_test check(value >= 29000.00);

create domain degree_level varchar(10)
    constraint degree_level_test
        check (value in ('Bachelors', 'Masters', 'Doctorate'));
```

  The optional constraint name is what the system reports when an update violates it (p. 160).

**Note 4.3 — Support for types and domains** (p. 160)

| System | `create type` (distinct) | `create domain` |
|---|---|---|
| PostgreSQL | different syntax and interpretation | supported |
| IBM DB2 | as `create distinct type` | not supported |
| SQL Server | a version supporting domain constraints, like `create domain` | — |
| Oracle | neither, as described | neither |

- All four support object-oriented type systems through other forms of `create type`. SQL also defines structured types, subtypes with inheritance, references to tuples, arrays and multisets (Section 8.2).

**4.5.6 Generating Unique Key Values**

- Some keys (`dept_name`) carry real-world information. Others (`ID`) are created purely for identification, which raises the question of how to make new unique values. Checking all existing IDs harms performance. A table holding the largest ID issued so far is an alternative (pp. 160–161).
- Systems manage this automatically. Syntax close to Oracle and DB2, which works only for **numeric** types (p. 161):

```sql
ID number(5) generated always as identity

insert into instructor (name, dept_name, salary)
    values ('Newprof', 'Comp. Sci.', 100000);
```

- With `always`, an insert must not supply the key, so the attribute list is specified. With **`by default`**, you may supply your own value or let the system generate one. The generated value can be read with an ordinary select (p. 161).
- Other systems: PostgreSQL `serial`, MySQL `auto_increment`, SQL Server `identity`. Options may include minimum and maximum, starting value and increment (p. 161).
- **`create sequence`** creates a counter object separate from any relation. Each request for the next value increments it, which gives identifiers unique **across** relations, such as `student.ID` and `instructor.ID` (p. 161).

**4.5.7 Create Table Extensions**

```sql
create table temp_instructor like instructor;

create table t1 as
    (select *
     from instructor
     where dept_name = 'Music')
with data;
```

- `like` copies the schema. Footnote 12: not supported everywhere (p. 162).
- `create table … as` (SQL:2003) creates a table from a query. Column names and types are inferred, or listed after the table name. By the standard, **omitting `with data` creates an empty table**, but many implementations populate it anyway (p. 162).
- **`create table … as` vs `create view`:** both are defined by a query, but the **table's contents are fixed at creation**, while a **view always reflects the current query result** (p. 162).

**4.5.8 Schemas, Catalogs, and Environments**

- Early file systems were flat; modern ones have directories and full path names. Early databases likewise had one name space for all relations. Modern systems use a **three-level hierarchy: catalogs contain schemas, and schemas contain SQL objects** such as relations and views. Some implementations say *database* instead of *catalog* (pp. 162–163).
- A user must **connect** with a user name and usually a password. Each user has a **default catalog and schema**, unique to that user and set for the connection, like a home directory on login (p. 163).
- A relation's full name is three-part, e.g. `catalog5.univ_schema.course`. The catalog can be omitted if it is the default, and the schema too if it is the default, leaving just `course` (p. 163).
- Several catalogs and schemas let applications and users work without name clashes, and let production and test versions run on the same system (p. 163).
- The default catalog, schema and **user identifier** (also called the **authorization identifier**) form the **SQL environment** of each connection. All DDL and DML runs in the context of a schema (p. 163).
- `create schema` and `drop schema` exist. Most systems create a schema automatically for each user account, named after it, and it becomes that user's default. **Creating and dropping catalogs is implementation dependent** and not in the standard (p. 163).

### 4.6 Index Definition in SQL

- Many queries touch only a small fraction of records, e.g. "all instructors in Physics" or "the salary of instructor 22201". Reading every record is inefficient (p. 164).
- An **index** on an attribute is a data structure that lets the system find tuples with a specified value of that attribute **without scanning all tuples**. An index can also be built on a list of attributes, e.g. `(name, dept_name)` (p. 164).
- **Indices are not required for correctness.** They are redundant data structures and part of the **physical schema**, not the logical schema (p. 164).
- They matter for efficient transactions (queries and updates) and for efficiently **enforcing primary-key and foreign-key constraints**. A system could choose indices automatically, but space cost and update overhead make the right choice hard, so most implementations give the programmer DDL control (p. 164).
- **The syntax is widely supported but not part of the SQL standard**, which restricts itself to the logical schema (p. 164):

```sql
create index <index-name> on <relation-name> (<attribute-list>);

create index dept_index on instructor (dept_name);
```

- The attribute list is the **search key**. The query processor uses a suitable index automatically (pp. 164–165).
- `create unique index dept_index on instructor (dept_name);` declares `dept_name` a **candidate key**, which is probably not wanted here. If it is not already a candidate key, index creation fails; once created, inserts violating it fail. `unique` here is redundant where the standard `unique` constraint is supported (p. 165).

```sql
drop index <index-name>;
```

- Many systems let you choose the index type, such as **B+-tree or hash** (Chapter 14), and some let one index per relation be declared **clustered**, so the relation is stored sorted on its search key (p. 165).

### 4.7 Authorization

- Authorizations on data: read, insert, update, delete. Each is a **privilege**. A user may have all, none, or some of them on parts of the database such as a relation or a view (p. 165).
- Every query or update is checked against the user's authorizations first, and rejected if not authorized (p. 166).
- There are also **schema** authorizations (create, modify, drop relations). A user may **grant** an authorization to others or **revoke** one granted earlier (p. 166).
- The **database administrator** holds the ultimate authority, like an OS superuser (p. 166).

**4.7.1 Granting and Revoking of Privileges**

- Standard privileges: `select`, `insert`, `update`, `delete`. **`all privileges`** is short for all of them. **A user who creates a relation automatically gets all privileges on it** (p. 166).

```sql
grant <privilege list>
on <relation name or view name>
to <user/role list>;

grant select on department to Amit, Satoshi;
grant update (budget) on department to Amit, Satoshi;
```

- **`update`** may be restricted to listed attributes, given in parentheses after `update`. Without a list it covers all attributes (pp. 166–167).
- **`insert`** may also list attributes. Inserts may then specify only those, and the rest get their defaults or null (p. 167).
- **`delete`** allows deleting tuples (p. 167).
- **`public`** means all current and future users (p. 167).
- By default a grantee **cannot** pass the privilege on; see 4.7.5 (p. 167).
- **SQL authorization works on entire relations or specified attributes, not on specific tuples** (p. 167).

```sql
revoke <privilege list>
on <relation name or view name>
from <user/role list>;

revoke select on department from Amit, Satoshi;
revoke update (budget) on department from Amit, Satoshi;
```

**4.7.2 Roles**

- Every instructor needs the same authorizations. Granting them one by one to each new instructor is tedious. It is better to specify an *instructor* set of authorizations once and record which users are instructors (p. 167).
- **Roles**: authorizations are granted to roles exactly as to users, and each user is granted a (possibly empty) set of roles. Examples: `instructor`, `teaching_assistant`, `student`, `dean`, `department_chair` (p. 168).
- A shared `instructor` user ID is the worse alternative. It hides **which** instructor made an update, which is a security risk, and when someone leaves, a new password must be distributed securely to everyone. Roles let users connect with their **own** user ID (p. 168).

```sql
create role instructor;
grant select on takes to instructor;

create role dean;
grant instructor to dean;
grant dean to Satoshi;
```

- Roles can be granted to users **and to other roles**. A user's or role's privileges are (p. 168):
  - all privileges granted directly; plus
  - all privileges granted to roles granted to it, **directly or indirectly through other roles**.
- Chains are allowed. If `teaching_assistant` is granted to `instructor` and `instructor` to `dean`, then `dean` inherits all three roles' privileges, and a user holding `dean` gets all of them in a session (pp. 168–169).
- Role-based authorization is not specific to SQL (p. 169).

**4.7.3 Authorization on Views**

- A staff member may see Geology salaries only, so they get no direct access to `instructor`, only to a view (p. 169):

```sql
create view geo_instructor as
    (select *
     from instructor
     where dept_name = 'Geology');

select * from geo_instructor;
```

- The query processor replaces the view by its definition, producing a query on `instructor`. So **authorization must be checked on the user's query before views are replaced by their definitions** (p. 169).
- **A view's creator gets only the privileges that give no additional authorization** beyond what they already have. They cannot get `update` on the view without `update` on the underlying relations. If no authorization at all could be granted on the view, the creation is denied. Creating `geo_instructor` requires `select` on `instructor` (p. 169).
- **`execute`** can be granted on functions and procedures (Section 5.2). By default, like views, they run with **the creator's privileges**, as if the creator had invoked them. From SQL:2003, **`sql security invoker`** in the definition makes them run with the **invoker's** privileges, which allows libraries of functions that run under the caller's authorization (pp. 169–170).

**4.7.4 Authorizations on Schema**

- In the standard's primitive schema mechanism, **only the schema owner can modify the schema**: create or delete relations, add or drop attributes, add or drop indices (p. 170).
- The **`references`** privilege allows declaring foreign keys that reference given attributes, granted per attribute like `update` (p. 170):

```sql
grant references (dept_name) on department to Mariano;
```

- **Why it is a privilege:** a foreign key restricts deletes and updates on the referenced relation. If Mariano's relation r references `department` and contains a Geology tuple, the Geology department can no longer be deleted without changing r. Defining a foreign key **restricts other users' future activity** (p. 170).
- `references` on `department` is also needed to create a `check` constraint whose subquery references `department`, for the same reason (p. 170).

**4.7.5 Transfer of Privileges**

- By default a grantee cannot pass the privilege on. **`with grant option`** allows it (pp. 170–171):

```sql
grant select on department to Amit with grant option;
```

- The **creator** of a relation, view or role holds all privileges on it, including the right to grant (p. 171).
- An **authorization graph** records the passing of a specific authorization. Nodes are users, and there is an edge Ui → Uj if Ui granted the authorization to Uj. The **root is the database administrator** (p. 171).
- In Figure 4.11 (update on `teaches`), the DBA grants to U1, U2 and U3. U1 grants to U4, and both U1 and U2 grant to U5 (p. 171).
- **A user has an authorization if and only if there is a path from the root (the DBA) to that user's node** (p. 171).

**4.7.6 Revoking of Privileges**

- Revoking from U1 also revokes U4 (whose only path is through U1). **U5 keeps** the authorization through U2. If U2 later revokes from U5, U5 loses it (pp. 171–172).
- **Devious users.** U2 grants to U3, and U3 grants back to U2. When the DBA revokes from U2, it might seem U2 keeps it through U3. But there is no longer any path from the root to U2 or U3, so **SQL revokes it from both** (p. 172).
- Revocation that makes others lose privileges too is **cascading revocation**, the default in most systems. **`restrict`** prevents it: the system returns an error if any cascade would happen and does nothing. **`cascade`** states the default explicitly (p. 172):

```sql
revoke select on department from Amit, Satoshi restrict;

revoke grant option for select on department from Amit;
```

  The second form revokes **only the grant option**, not the privilege. Some systems do not support it; there you revoke the privilege and grant it again without the option (p. 172).
- **When cascading is wrong.** Satoshi, as dean, grants `instructor` to Amit. If `dean` is later revoked from Satoshi (perhaps he leaves), Amit should keep `instructor` (p. 172).
- So SQL allows a grant to be made **by a role**. Each session has a **current role**, null by default (except in special cases), set with `set role role_name`. The role must have been granted to the user, otherwise `set role` fails. Adding `granted by current_role` to a grant (when the current role is not null) makes the role the grantor (p. 172).
- If Satoshi grants `instructor` to Amit with current role `dean` and `granted by current_role`, then revoking Satoshi's roles (including `dean`) **does not** revoke grants whose grantor is the role `dean`, even though Satoshi executed them. Amit keeps `instructor` (p. 173).

**4.7.7 Row-Level Authorization**

- The privileges so far work at the level of relations or views. Some systems offer fine-grained, **tuple-level** authorization, e.g. letting a student see only their own `takes` rows. The book describes Oracle; PostgreSQL and SQL Server have similar mechanisms with different syntax (p. 173).
- **Oracle Virtual Private Database (VPD).** The administrator associates a function with a relation. The function returns a **predicate that is added automatically to every query using the relation**. The predicate may call `sys_context`, which returns the user on whose behalf the query runs (p. 173):

```sql
ID = sys_context('USERENV', 'SESSION_USER')
```

- **Pitfall:** the added predicate can change a query's meaning significantly. A student asking for the average grade over all courses gets the average of **her own** grades. The answer is "right" for the rewritten query but not for the query she thought she submitted (p. 173).

### 4.8 Summary

The chapter's own recap (pp. 173–175):

- SQL supports several join types (natural, inner, outer) and join conditions.
  - Natural join is convenient but **query semantics can change if a new attribute is added to the schema**.
  - `join … using` equates some but not necessarily all same-named attributes.
  - `join … on` puts a join predicate in the `from` clause.
  - Outer joins keep tuples that a join predicate would otherwise drop, padded with nulls.
- Views hide unneeded information and gather data from several relations into one.
- Transactions are committed or rolled back, and rollback undoes all their updates.
- Integrity constraints keep authorized changes from losing consistency. Referential integrity, domain constraints (including no-null rules) and assertions are the forms covered.
- The DDL supports built-in types such as date and time, and user-defined domain types.
- Indices matter for query processing and constraint enforcement. They are not in the standard but are widely supported.
- Authorization distinguishes users by the access they have. Roles assign privileges according to a user's role in the organization.

## Key terms

| Term | Meaning |
|---|---|
| Natural join | Join that equates all attributes with the same name in both schemas, keeping each once (p. 127) |
| `cross join` | Keyword form of the Cartesian product (p. 127) |
| `join … using (A1, …)` | Join equating only the listed same-named attributes (p. 129) |
| `join … on <predicate>` | Join with an arbitrary predicate; join attributes appear twice (p. 130) |
| Inner join | A join that does not preserve unmatched tuples; `inner` is optional and the default (pp. 132, 136) |
| Left / right / full outer join | Preserves unmatched tuples of the left / right / both relations, padding with nulls (pp. 131–133) |
| View | A virtual relation defined by a query, computed when used rather than stored (pp. 137–138) |
| `create view v as <query>` | Defines a view; attribute names can be given explicitly (pp. 138–139) |
| View expansion | Replacing a view in a query by its stored definition (p. 139) |
| Materialized view | A view whose result is stored and kept up to date (p. 140) |
| (Materialized) view maintenance | Keeping a materialized view current: immediately, lazily, or periodically (stale in between) (p. 140) |
| Updatable view | A view that allows insert, update and delete; requires one relation, plain attributes, nullable omitted attributes, no grouping (pp. 141–142) |
| `with check option` | Rejects view inserts or updates whose tuple fails the view's `where` condition (p. 143) |
| `instead of` trigger | Trigger that replaces default modifications on a view (p. 143) |
| Transaction | A sequence of queries and updates; begins implicitly, ends with commit or rollback (p. 143) |
| `commit work` / `rollback work` | Make updates permanent / undo all updates of the current transaction (p. 143) |
| Atomic | Either all of a transaction's effects are reflected, or none (p. 144) |
| Autocommit | Each statement committed as its own transaction; the default in MySQL and PostgreSQL (p. 144) |
| `begin atomic … end` | SQL:1999 grouping of statements into one transaction (p. 145) |
| Integrity constraint | Guards against accidental loss of consistency by authorized users (p. 145) |
| Security constraint | Guards against access by unauthorized users (p. 145) |
| Domain constraint | A constraint on the values an attribute may take, e.g. `not null` (p. 146) |
| `unique` | The listed attributes form a superkey; nulls allowed unless `not null` (p. 147) |
| `check (P)` | Every tuple must satisfy P; satisfied unless P is false (p. 147) |
| Referencing / referenced relation | The relation holding the foreign key / the relation it points to (p. 149) |
| `on delete/update cascade` | Propagate deletes or key updates to referencing tuples (p. 150) |
| `set null` / `set default` | On violation, set the referencing field to null / its default (p. 150) |
| `constraint <name>` | Names a constraint so it can be dropped (p. 151) |
| `initially deferred` | Check the constraint at the end of the transaction (p. 151) |
| `deferrable` / `set constraints … deferred` | Checked immediately by default but can be deferred; deferred constraints must be named (p. 151) |
| Assertion | A predicate the database must always satisfy: `create assertion … check …` (pp. 152–153) |
| `date`, `time`, `timestamp`, `interval` | Date and time types; `x − y` of two dates is an interval (p. 154) |
| `extract (field from d)` | Pulls a field (year, month, …) out of a date or time (p. 154) |
| `cast (e as t)` | Converts expression e to type t (p. 155) |
| `coalesce` | Returns the first non-null argument; all arguments of one type (p. 155) |
| `decode` | Oracle value-mapping function; no type rule; null matches null (pp. 155–156) |
| `default` | Value used when an insert omits the attribute (p. 156) |
| `clob` / `blob` | Character / binary large object (p. 156) |
| Locator | Handle used to fetch a large object in pieces (pp. 156–158) |
| Valid time | Start and end dates for which a value holds (Note 4.2, p. 157) |
| Distinct type | `create type T as <base> final`; strongly typed (p. 158) |
| Structured data type | User-defined type with nested records, arrays, multisets (Section 8.2) (p. 158) |
| Domain | `create domain`; may have constraints and defaults; not strongly typed (p. 159) |
| `generated always / by default as identity` | System-generated numeric key; `always` forbids user values (p. 161) |
| Sequence | Counter object separate from any relation; gives IDs unique across relations (p. 161) |
| `create table … like` / `… as … with data` | Copy a schema / create and populate a table from a query (p. 162) |
| Catalog / schema | Top two levels of the naming hierarchy for SQL objects (p. 163) |
| SQL environment | Per-connection default catalog, schema and user (authorization) identifier (p. 163) |
| Index | Data structure finding tuples with given attribute values without a full scan; physical schema (p. 164) |
| Search key | Attribute list an index is built on (p. 164) |
| `create unique index` | Declares the search key a candidate key (p. 165) |
| Clustered index | The relation is stored sorted on this index's search key (p. 165) |
| Privilege | One kind of authorization: select, insert, update, delete, references, execute, … (pp. 165–170) |
| `all privileges` / `public` | All allowable privileges / all current and future users (pp. 166–167) |
| Role | A named set of privileges, granted to users and to other roles (p. 168) |
| `execute` privilege | Permission to run a function or procedure (p. 169) |
| `sql security invoker` | Function runs with the invoker's privileges, not the definer's (p. 170) |
| `references` privilege | Permission to declare foreign keys (and subquery checks) referencing a relation (p. 170) |
| `with grant option` | The grantee may pass the privilege on (pp. 170–171) |
| Authorization graph | Nodes are users, edges are grants, the root is the DBA (p. 171) |
| Cascading revocation | Revoking a privilege also revokes it from users who lose their path to the root (p. 172) |
| `restrict` | Make `revoke` fail instead of cascading (p. 172) |
| Current role / `set role` | Role associated with a session (null by default) (p. 172) |
| `granted by current_role` | Makes the session's current role the grantor (p. 172) |
| Row-level authorization | Tuple-level access control, e.g. Oracle VPD (p. 173) |
| Virtual Private Database (VPD) | Oracle feature that adds a function-generated predicate to every query on a relation (p. 173) |

## Highlights — must know

### Join types × join conditions (Figure 4.7, p. 136)

Every combination is legal: `{inner | left outer | right outer | full outer} join … {natural | on P | using (…)}`. `inner` is optional, and so is `outer` after left/right/full. Plain `join` is an inner join.

| Form | Join attributes in result | Tuples kept |
|---|---|---|
| `r natural join s` | once, listed first | only matching pairs |
| `r join s using (A)` | `A` once | matching on `A` only |
| `r join s on P` | both copies (`r.A`, `s.A`) | pairs satisfying P |
| `r natural left outer join s` | once | all of r, unmatched padded with nulls |
| `r natural right outer join s` | once | all of s |
| `r natural full outer join s` | once | all of both = left ∪ right |

### `on` vs `where` with an outer join (p. 135)

```sql
-- includes Snow (70557) padded with nulls
select * from student left outer join takes on student.ID = takes.ID;

-- Snow disappears
select * from student left outer join takes on true
where student.ID = takes.ID;
```

Padding happens **inside** the join and only for tuples with no match **under the `on` condition**. A `where` condition runs **after** padding and throws padded rows away. For inner joins the two placements are equivalent.

### The natural-join trap (p. 129)

`student natural join takes natural join course` also equates `student.dept_name = course.dept_name` and silently drops courses taken outside the student's own department. Use `join course using (course_id)`. The summary adds that natural join's meaning can **change when someone adds an attribute** to a schema (p. 174).

### Updatable views (pp. 141–143)

A view is updatable if:

1. `from` has a single relation;
2. `select` has only attribute names, with no expressions, aggregates or `distinct`;
3. every attribute left out of `select` can be null (no `not null`, not part of the primary key);
4. there is no `group by` or `having`.

Even then, a tuple inserted through the view may not satisfy the view's `where` and so not appear in it. `with check option` rejects such inserts and updates. Inserting through a join view (`instructor_info`) cannot work at all, because nulls inserted into both base tables do not join.

### Constraints and nulls

| Construct | How nulls are treated |
|---|---|
| Primary key | Nulls **prohibited** (no `not null` needed) (p. 146) |
| `unique` | Nulls **allowed** unless `not null`; null equals nothing (p. 147) |
| `check (P)` | Satisfied unless P is **false**, so unknown passes (p. 147) |
| Foreign key | If **any** FK column is null, the tuple **automatically satisfies** the constraint (p. 150) |

### Referential actions (p. 150)

| Clause | When the referenced tuple is deleted / its key updated |
|---|---|
| (none) | Reject: the transaction is rolled back |
| `cascade` | Delete the referencing tuples / update their FK values |
| `set null` | Set the referencing FK to null |
| `set default` | Set the referencing FK to the domain default |

A cascade that causes a violation no further cascade can fix **aborts the whole transaction**.

### Deferred checking (p. 151)

- `initially deferred`: checked at transaction end.
- `deferrable`: immediate by default; `set constraints <names> deferred` defers it within a transaction. Only **named** constraints can be listed.
- Typical case: mutually referencing tuples (John ↔ Mary as spouses).

### Assertions and "for all" (p. 153)

```sql
create assertion <name> check <predicate>;
```

"For all X, P(X)" is written `not exists (… where not P …)`. Assertions are expensive to maintain and **not supported by widely used systems**, and neither are subqueries in `check`. Use triggers instead.

### `create type` vs `create domain` (p. 159)

| | `create type` (SQL:1999) | `create domain` (SQL-92) |
|---|---|---|
| Constraints (`not null`, `check`) | **No** | **Yes** |
| Default values | **No** | **Yes** |
| Strongly typed | **Yes**: `Dollars` ≠ `Pounds`, `budget + 20` rejected | **No**: assignable if base types compatible |
| Usable in procedural SQL | Yes (designed for it) | — |

### Views vs `with` vs `create table … as` (pp. 138, 162)

| Construct | Lifetime | Contents |
|---|---|---|
| `with` | One query | Computed for that query |
| `create view` | Until dropped | **Always the current query result** |
| `create table … as` | Until dropped | **Fixed at creation** |
| Materialized view | Until dropped | Stored, kept current by view maintenance (possibly stale) |

### Transactions (pp. 143–145)

- Begins implicitly; ends with `commit [work]` or `rollback [work]`.
- After commit, rollback cannot undo. On failure before commit, the effects are rolled back (on restart after a crash).
- A program ending without either: commit or rollback is implementation dependent.
- Autocommit is on by default in MySQL and PostgreSQL. Oracle does not autocommit DML, but does autocommit DDL.

### Authorization rules

- The creator of a relation gets all privileges on it (p. 166).
- `update` and `insert` can be restricted to listed attributes, and `references` is granted per attribute. No standard privilege applies to individual tuples (p. 167).
- A user's privileges = direct grants + grants to any role reachable through role grants (p. 168).
- A view creator gets **no privilege beyond what they already had** on the base relations (p. 169).
- Authorization is checked on the query **before** view expansion (p. 169).
- **A user holds an authorization iff there is a path from the DBA root to them in the authorization graph** (p. 171).
- `revoke` cascades by default; `restrict` refuses instead; `revoke grant option for …` removes only the right to pass it on (p. 172).
- `granted by current_role` makes a role the grantor, so the grant survives revocation of the person who executed it (pp. 172–173).

## Illustrations

Left outer join, step by step (p. 132):

```
student                     takes
ID     name    ...          ID     course_id ...
00128  Zhang                00128  CS-101
...                         ...
70557  Snow   <-- no match
...

1. inner join            ->  22 tuples (Figure 4.3)
2. for each left tuple t with no match:
     add (t.ID, t.name, t.dept_name, t.tot_cred, null, null, null, null, null)
   -> (70557, Snow, Physics, 0, null, null, null, null, null)
result: 23 tuples (Figure 4.4)
```

Authorization graph for update on `teaches` (Figure 4.11, p. 171):

```
               +--> U1 ---+---> U4
               |          |
     DBA ------+--> U2 ---+---> U5     (U5 has two incoming edges: U1 and U2)
               |
               +--> U3

revoke from U1:  U4 loses (no other path); U5 keeps (path DBA -> U2 -> U5)

devious cycle:   DBA -> U2 -> U3 -> U2
revoke from U2:  no path from DBA to U2 or U3  =>  both lose it
```

Role chain (p. 168):

```
  teaching_assistant  --granted to-->  instructor  --granted to-->  dean  --granted to-->  Satoshi

  Satoshi's privileges = dean's + instructor's + teaching_assistant's + direct grants
```

Naming hierarchy (p. 163):

```
  catalog5
    └── univ_schema           <- default schema for this connection
          ├── course          <- reachable as  course
          ├── instructor           or univ_schema.course
          └── ...                  or catalog5.univ_schema.course
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 4 | Elmasri & Navathe |
|---|---|---|
| Joined tables | §4.1, with the full type × condition grid and the `on`/`where` outer-join example (Snow) | [Ch 7](../course_book/ch07-more-sql.md) §7.1.6 lists NATURAL JOIN, INNER/LEFT/RIGHT/FULL OUTER JOIN, CROSS JOIN, but has no `on`-vs-`where` discussion |
| Views | §4.2, including materialized views, view maintenance strategies, the updatable-view rules, `with check option`, `instead of` triggers | §7.3: view concept, implementation by query modification or materialization, updatability, `WITH CHECK OPTION`, views for authorization |
| Transactions in SQL | §4.3: commit/rollback, autocommit per system, `begin atomic` | Deferred to E&N Ch 20 (transaction concepts) |
| Basic constraints | §4.4: `not null`, `unique`, `check`, FK actions, named constraints | Split between [Ch 5](../course_book/ch05-relational-model-and-constraints.md) (theory: entity and referential integrity) and Ch 6 §6.2 (SQL syntax) |
| Deferred constraints | `initially deferred`, `deferrable`, `set constraints` (p. 151) | Not given as SQL syntax |
| Assertions | §4.4.8, with the explicit note that no widely used system supports them | §7.2.1 `CREATE ASSERTION` with the same NOT EXISTS pattern |
| Triggers | Chapter 5 | §7.2.2 (and active databases, E&N Ch 26) |
| Types and domains | `create type` vs `create domain`, with a per-vendor support table | `CREATE DOMAIN` in Ch 6; UDTs in Ch 12 |
| Identity / sequences, `create table as`, catalogs | Covered (§4.5.6–4.5.8) | Catalog and schema in Ch 6 §6.1; identity columns not emphasised |
| `create index` | §4.6: not standard, but syntax given, plus unique and clustered | Mentioned in §6.5 as vendor-specific; full treatment in Ch 17 |
| GRANT / REVOKE | §4.7: privileges, roles, view authorization, `references`, graph-based cascading revoke, `granted by current_role`, VPD | [Ch 30](../course_book/ch30-database-security.md) §30.2: DAC with the access matrix, views, GRANT OPTION propagation, the worked A1–A4 example, horizontal/vertical propagation limits; MAC, RBAC and label security in §30.3–30.4 |

Silberschatz is the better reference for **outer-join semantics**, **updatable-view conditions**, and the precise **revocation rule** ("authorized iff a path from the root"). Elmasri goes further on the **security model** (MAC, Bell–LaPadula, propagation limits) and on **SQL injection**, which Silberschatz covers in Chapter 5 (JDBC) and Chapter 9.

## Common pitfalls

- **Chained natural joins equate more than you meant.** `student natural join takes natural join course` also equates `dept_name` (p. 129).
- **Moving an outer join's condition from `on` to `where` changes the result.** It filters out the null-padded rows that were the point of the outer join (p. 135).
- **`join … on` keeps both copies of the join attribute; `natural` and `using` keep one** (p. 130).
- **Full outer join is not "left plus right" in terms of row count**, it is the *union* of them, so matched rows appear once (p. 133).
- **A view is not a stored table.** It is recomputed on each use unless it is materialized, and then it may be stale (pp. 139–140).
- **An updatable view can still accept rows it does not show**, unless it has `with check option` (p. 143).
- **`check` passes on unknown.** `check (salary > 29000)` accepts a null salary; add `not null` (p. 147).
- **`unique` does not imply `not null`**, and a primary key does (pp. 146–147).
- **A foreign key with any null column is automatically satisfied** (p. 150).
- **Assertions and subqueries in `check` are standard but unsupported** in widely used systems. Use triggers (p. 153).
- **`create type` and `create domain` are not interchangeable.** Only domains take constraints and defaults; only types are strongly typed (p. 159).
- **Forgetting `commit` in Oracle loses your DML on disconnect.** Conversely, in MySQL and PostgreSQL every statement is already committed unless autocommit is off (pp. 144–145).
- **`create index` is not standard SQL**, even though nearly every system accepts it (p. 164).
- **Revocation cascades by default.** A grant made by a person disappears with them unless it was `granted by current_role` (pp. 172–173).
- **Row-level authorization rewrites queries silently**, so "average of all grades" becomes "average of my grades" (p. 173).

## Self-check

1. What does `join … using (course_id)` avoid that `natural join` does not, in the student–takes–course example?
2. Why does `student left outer join takes on true where student.ID = takes.ID` lose student Snow?
3. State the four conditions under which an SQL view is updatable.
4. What does `with check option` do?
5. Name the three ways a materialized view can be maintained, and the risk of one of them.
6. A `check (salary > 29000)` constraint exists and a tuple with null salary is inserted. What happens, and why?
7. What happens to a foreign key whose value is partly null?
8. Give two differences between `create type` and `create domain`.
9. In Figure 4.11, the DBA revokes update on `teaches` from U1. Who loses it, and why does U5 not?
10. What problem does `granted by current_role` solve?

<details><summary>Answers</summary>

1. `natural join course` also equates `dept_name` from `student` with `dept_name` from `course`, dropping every course taken outside the student's own department. `using (course_id)` equates only `course_id` (p. 129).
2. With `on true` every pair of tuples matches, so the outer join generates no null-padded tuples and is just the Cartesian product. In every Snow row `student.ID` (70557) differs from `takes.ID`, so `where` removes them all (p. 135).
3. The `from` clause has one relation; `select` has only attribute names, with no expressions, aggregates or `distinct`; every attribute not in `select` can be null (no `not null`, not in the primary key); and there is no `group by` or `having` (pp. 141–142).
4. It rejects an insert through the view if the new tuple does not satisfy the view's `where` condition, and likewise rejects updates whose new values fail it (p. 143).
5. Immediately when an underlying relation is updated, lazily when the view is accessed, or periodically. With periodic maintenance the view may be stale, so it should not be used when the application needs up-to-date data (p. 140).
6. The insert succeeds. `null > 29000` is unknown, and a `check` clause is satisfied unless it evaluates to false. A separate `not null` is needed to forbid it (p. 147).
7. If any foreign-key column is null, the tuple automatically satisfies the constraint. Only when all columns are non-null is the usual definition checked (p. 150).
8. Domains can have constraints and default values, and types cannot. Types are strongly typed (a `Dollars` value cannot be assigned to `Pounds`), while domains are not (p. 159).
9. U1 and U4 lose it, because U4's only path from the DBA goes through U1. U5 keeps it because a path DBA → U2 → U5 remains, and a user is authorized if and only if such a path exists (pp. 171–172).
10. Cascading revocation would remove grants a person made in a role (e.g. Satoshi as dean granting `instructor` to Amit) when that person loses the role. With `granted by current_role` the grantor is the role, so revoking Satoshi's privileges does not revoke Amit's (pp. 172–173).

</details>
