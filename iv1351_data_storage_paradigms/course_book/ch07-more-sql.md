# Chapter 7 — More SQL: Complex Queries, Triggers, Views, and Schema Modification

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 3: The Relational Data Model and SQL · pp. 207–238
> **IV1351 relevance:** Core for Lecture 3 (SQL) and Quiz 1 (NULL three-valued logic, aggregates, GROUP BY/HAVING, views); used in Projects 2–3.

## At a glance

- SQL compares with NULL using three-valued logic (TRUE, FALSE, UNKNOWN). Only tuple combinations whose WHERE condition is TRUE are selected, and NULL is tested with IS NULL / IS NOT NULL, never with = (pp. 208–209).
- Complex retrieval uses nested queries (IN, ANY/SOME/ALL, EXISTS, UNIQUE), correlated subqueries, joined tables and outer joins in FROM, aggregate functions, and grouping with GROUP BY and HAVING (pp. 209–222).
- SQL:99 added the WITH clause (a table local to one query), the CASE expression, and recursive queries with WITH RECURSIVE (pp. 222–223).
- CREATE ASSERTION states general constraints declaratively. CREATE TRIGGER states event-condition-action (ECA) rules (pp. 225–227).
- A view is a virtual table derived from base tables or other views. It is implemented by query modification or view materialization, and only some views are updatable (pp. 228–232).
- DROP (with CASCADE or RESTRICT) and ALTER change the schema while the database is operational (pp. 232–234).

## Section by section

### 7.1 More Complex SQL Retrieval Queries

#### 7.1.1 Comparisons Involving NULL and Three-Valued Logic

- NULL has three interpretations: value unknown, value unavailable or withheld, and attribute not applicable. Examples: unknown birth date, an unlisted home phone, LastCollegeDegree for someone with no degree. SQL does not distinguish among them (p. 208).
- Each NULL is considered different from every other NULL. A comparison involving NULL yields UNKNOWN, so SQL uses three-valued logic (Table 7.1) (p. 208).
- Only tuple combinations that make the WHERE condition TRUE are selected; FALSE and UNKNOWN are not. Outer joins are an exception (p. 209).
- NULL is tested with IS / IS NOT, not = or <>. Tuples with NULL join attributes are not in a join result unless it is an OUTER JOIN (Q18 uses IS NULL) (p. 209).

#### 7.1.2 Nested Queries, Tuples, and Set/Multiset Comparisons

- A nested query is a complete select-from-where block inside an outer query. It can appear in WHERE, FROM, SELECT or other clauses (p. 209).
- IN is TRUE if a value v is an element of a set or multiset V. If the nested query returns a single value (one attribute, one tuple), = may be used instead of IN (pp. 209–210).
- Tuples can be compared by putting values in parentheses: (Pno, Hours) IN (...). = ANY (or = SOME) is equivalent to IN. ANY/SOME and ALL combine with =, >, >=, <, <=, <>. v > ALL V is TRUE if v is greater than every value in V (p. 210).
- Scope rule: an unqualified attribute refers to the relation in the innermost nested query. Outer attributes are reached through an alias. The book advises aliasing all tables (p. 211).

#### 7.1.3 Correlated Nested Queries

- A nested query is correlated with the outer query when its WHERE references an attribute of a relation declared in the outer query. Conceptually it is evaluated once for each tuple (or combination) of the outer query (p. 211).
- A nested query using = or IN can always be rewritten as a single block (Q16A) (p. 212).

#### 7.1.4 The EXISTS and UNIQUE Functions in SQL

- EXISTS(Q) is TRUE if Q's result has at least one tuple; NOT EXISTS(Q) is TRUE if it is empty. Both are typically used with correlated nested queries (p. 212).
- Queries needing universal quantification, like Q3 ("works on all projects controlled by department 5"), can be written with NOT EXISTS plus EXCEPT (Q3A) or with two nested NOT EXISTS (Q3B). EXCEPT is set difference; Oracle uses MINUS (pp. 213–214, footnote 1).
- UNIQUE(Q) is TRUE if Q's result has no duplicate tuples, i.e. it is a set and not a multiset (p. 214).

#### 7.1.5 Explicit Sets and Renaming in SQL

- An explicit set of values in parentheses can be used in WHERE, e.g. Pno IN (1, 2, 3). AS renames result attributes as well as relations; the new names become column headers (Q8A) (pp. 214–215).

#### 7.1.6 Joined Tables in SQL and Outer Joins

- A joined table specifies a join in FROM, which can be easier to read than mixing join and selection conditions in WHERE. Its attributes are those of the first table followed by those of the second (p. 215).
- NATURAL JOIN creates an implicit EQUIJOIN for each pair of same-named attributes, each pair kept once. AS can rename a relation and its attributes so names match (Q1B) (p. 215).
- The default is the inner join: a tuple appears only if a match exists. LEFT, RIGHT and FULL OUTER JOIN keep unmatched tuples padded with NULLs; OUTER may be omitted (pp. 215–216).
- NATURAL can prefix outer joins. CROSS JOIN is the Cartesian product and should be used with the utmost care. Joins can be nested into a multiway join (Q2A). Some systems, e.g. Oracle, used +=, =+ and +=+ for left, right and full outer join; Q8C writes Q8B as `WHERE E.Super_ssn += S.Ssn` (p. 216).

#### 7.1.7 Aggregate Functions in SQL

- Aggregates summarize many tuples into a single-tuple summary; grouping creates subgroups first (pp. 216–217).
- COUNT, SUM, MAX, MIN, AVG. SUM/AVG need numeric values; MAX/MIN also work on totally ordered nonnumeric domains (dates, strings). They are used in SELECT or HAVING (p. 217).
- NULLs are removed before an aggregate is computed. An empty collection gives NULL, except COUNT, which gives 0. COUNT(*) counts tuples, so it is the exception (p. 218).
- Aggregates can appear in a correlated nested query in WHERE (Q5). SOME and ALL also exist as aggregates over Boolean values (p. 218).

#### 7.1.8 Grouping: The GROUP BY and HAVING Clauses

- GROUP BY partitions the relation into nonoverlapping groups with equal values of the grouping attribute(s); aggregates are applied per group. Grouping attributes should also appear in SELECT (pp. 218–219).
- NULLs in the grouping attribute form a separate group. With a join, grouping is applied after the join in WHERE (Q25) (p. 219).
- HAVING is a condition on group summaries; only qualifying groups are retrieved. WHERE limits tuples, HAVING chooses whole groups (pp. 219–221).
- WHERE executes first, HAVING later. This matters when the count and the group selection need different conditions (Q27 restricts tuples per group with WHERE; Q28 handles both) (p. 221).

#### 7.1.9 Other SQL Constructs: WITH and CASE

- WITH defines a table used only in one query, like a one-off view. Introduced in SQL:99; not available in all DBMSs. CASE yields a value that depends on conditions, anywhere a value is expected, including INSERT and UPDATE. It also helps when inserting tuples into a single table that maps a specialization or union type (pp. 222–223).

#### 7.1.10 Recursive Queries in SQL

- SQL:99 added declarative recursive queries, e.g. all supervisees of a supervisor at all levels via the Super_ssn foreign key. The recursive view starts empty, is loaded by the base query, and successive levels are UNIONed in until a fixed point is reached (p. 223).

#### 7.1.11 Discussion and Summary of SQL Queries

- Up to six clauses; only SELECT and FROM are mandatory. FROM lists all needed relations, but not those of nested queries. Conceptual order: FROM, WHERE, GROUP BY, HAVING, ORDER BY last. Actual order is implementation dependent (p. 224, footnote 4).
- Many equivalent formulations exist. This lets users choose, but can confuse them, and some forms may run faster. Prefer as little nesting and implied ordering as possible (pp. 224–225).

### 7.2 Specifying Constraints as Assertions and Actions as Triggers

- Assertions cover constraints outside the built-in ones (keys, entity integrity, referential integrity). Triggers specify automatic actions on events and conditions, known as active databases (Section 26.1) (p. 225).

- 7.2.1 Assertions: an assertion has a name and a CHECK condition that must hold on every database state. The DBMS enforces it; the name allows disabling, modifying or dropping it (pp. 225–226).
- 7.2.1: technique is to write a query selecting violating tuples and wrap it in NOT EXISTS (p. 226).
- 7.2.1: CHECK on attributes, domains and tuples is only checked on insert or update of that table, so it is cheaper. Use CREATE ASSERTION only when such CHECKs cannot express the constraint (p. 226).
- 7.2.2 Triggers: a trigger is an ECA rule with event(s), an optional condition (WHEN) and an action (SQL statements, a transaction or an external program) (pp. 226–227).
- 7.2.2: BEFORE runs the trigger before the triggering operation, AFTER after it. All relevant events must be covered, possibly with several triggers. Uses: consistency, monitoring updates, updating derived data (p. 227).

### 7.3 Views (Virtual Tables) in SQL

- 7.3.1 Concept: a view is a single table derived from base tables or other views (its defining tables). It need not be stored, which limits updates but not queries. SQL's "view" is narrower than "user view" from Chapters 1–2 (p. 228).
- 7.3.2 Specification: CREATE VIEW gives a name, optional attribute names (needed for functions or arithmetic) and a defining query. Views are queried like tables and also serve for authorization (pp. 228–229).
- 7.3.2: a view must always be up to date. It is realized at query time, and the DBMS, not the user, keeps it current. DROP VIEW removes it (p. 229).
- 7.3.3 Implementation: query modification rewrites view queries onto base tables; view materialization stores the view table and maintains it by incremental update (immediate, lazy or periodic) (pp. 229–230).
- 7.3.3 Update: join views may map an update to several base updates (UV1), and aggregate view updates may be meaningless (UV2). A view update is feasible when only one base update accomplishes it (pp. 230–231).
- 7.3.3: WITH CHECK OPTION lets the system reject view updates that violate the rules. An in-line view is defined in a query's FROM clause (p. 232).
- 7.3.4 Authorization: a view can hide rows (DEPT5EMP) or columns (BASIC_EMP_DATA); users get access to the view but not the base table. GRANT/REVOKE are in Chapter 30 (p. 232).

### 7.4 Schema Change Statements in SQL

- Schema evolution commands add or drop tables, attributes and constraints while the database is operational, without recompiling the schema (pp. 232–233).
- 7.4.1 DROP: removes tables, domains, types, constraints, or a whole schema. CASCADE also drops referencing elements; RESTRICT refuses if anything references the element (for a schema: if it is not empty). DROP TABLE removes records and the catalog definition; DELETE removes only records (p. 233).
- 7.4.2 ALTER: adds or drops columns, changes column defaults, and adds or drops constraints. A new column is NULL in all tuples unless a default is given, so NOT NULL is not allowed then. DROP COLUMN needs CASCADE or RESTRICT. Only named constraints can be dropped (pp. 233–234).

### 7.5 Summary

- Recaps Sections 7.1–7.4. Table 7.2 summarizes SQL syntax in BNF: < > nonterminals, [ ] optional, { } repetition, ( … | … ) alternatives. Index commands are listed but are not standard SQL (pp. 234–236).

## Key terms

| Term | Meaning |
|---|---|
| NULL | Missing value: unknown, withheld, or not applicable; SQL does not distinguish these (p. 208) |
| Three-valued logic | Logic with TRUE, FALSE and UNKNOWN for comparisons involving NULL (p. 208) |
| IS NULL / IS NOT NULL | Operators for testing NULL instead of = or <> (p. 209) |
| Nested query / outer query | A select-from-where block inside another query / the query containing it (p. 209) |
| IN | TRUE if a value or tuple is an element of a set or multiset (p. 209) |
| ANY / SOME, ALL | Comparison of a value against all or some elements of a set; = ANY equals IN (p. 210) |
| Correlated nested query | Nested query referencing an outer-query attribute; evaluated once per outer tuple (p. 211) |
| EXISTS / NOT EXISTS | TRUE if the nested query result is non-empty / empty (p. 212) |
| UNIQUE(Q) | TRUE if Q's result has no duplicate tuples (p. 214) |
| Joined table | Table produced by a join specified in FROM (p. 215) |
| NATURAL JOIN | Implicit equijoin on all same-named attribute pairs (p. 215) |
| Inner join | Default join; includes a tuple only if it has a match (p. 215) |
| Outer join | LEFT/RIGHT/FULL join keeping unmatched tuples, padded with NULLs (p. 216) |
| Aggregate function | COUNT, SUM, MAX, MIN, AVG (p. 217) |
| Grouping attribute | Attribute(s) whose values define GROUP BY groups (p. 219) |
| HAVING | Condition on groups, applied after grouping (p. 219) |
| WITH | Temporary table defined for one query (p. 222) |
| WITH RECURSIVE | Recursive query: base query UNION recursive step until a fixed point (p. 223) |
| Assertion | Named general constraint: CREATE ASSERTION ... CHECK (p. 225) |
| Trigger (ECA rule) | Event-condition-action rule: CREATE TRIGGER (p. 227) |
| View | Virtual table derived from defining tables (p. 228) |
| Query modification | View implemented by rewriting queries onto base tables (p. 229) |
| View materialization | View stored physically and maintained by incremental update (p. 230) |
| WITH CHECK OPTION | View clause making the system reject invalid view updates (p. 232) |
| In-line view | View defined in the FROM clause (p. 232) |
| CASCADE / RESTRICT | Drop dependents too / refuse if anything depends on it (p. 233) |

## Highlights — must know

### Three-valued logic (Table 7.1, p. 208)

| AND | TRUE | FALSE | UNKNOWN |
|---|---|---|---|
| **TRUE** | TRUE | FALSE | UNKNOWN |
| **FALSE** | FALSE | FALSE | FALSE |
| **UNKNOWN** | UNKNOWN | FALSE | UNKNOWN |

| OR | TRUE | FALSE | UNKNOWN |
|---|---|---|---|
| **TRUE** | TRUE | TRUE | TRUE |
| **FALSE** | TRUE | FALSE | UNKNOWN |
| **UNKNOWN** | TRUE | UNKNOWN | UNKNOWN |

| NOT | |
|---|---|
| **TRUE** | FALSE |
| **FALSE** | TRUE |
| **UNKNOWN** | UNKNOWN |

The book's examples: FALSE AND UNKNOWN is FALSE; FALSE OR UNKNOWN is UNKNOWN. Only TRUE selects a tuple (p. 209).

### IS NULL, IN, ANY/ALL (pp. 209–210)

```sql
-- Q18: names of all employees who do not have supervisors
SELECT Fname, Lname FROM EMPLOYEE WHERE Super_ssn IS NULL;

-- Q4A: project numbers of projects involving an employee named 'Smith',
-- as manager of the controlling department or as a worker
SELECT DISTINCT Pnumber
FROM   PROJECT
WHERE  Pnumber IN ( SELECT Pnumber
                    FROM   PROJECT, DEPARTMENT, EMPLOYEE
                    WHERE  Dnum = Dnumber AND Mgr_ssn = Ssn AND Lname = 'Smith' )
   OR  Pnumber IN ( SELECT Pno
                    FROM   WORKS_ON, EMPLOYEE
                    WHERE  Essn = Ssn AND Lname = 'Smith' );

-- Essns of employees working the same (project, hours) combination
-- as John Smith (Ssn '123456789') on some project
SELECT DISTINCT Essn FROM WORKS_ON
WHERE  (Pno, Hours) IN ( SELECT Pno, Hours FROM WORKS_ON WHERE Essn = '123456789' );

-- Employees whose salary is greater than the salary of all employees
-- in department 5 (could also use MAX)
SELECT Lname, Fname FROM EMPLOYEE
WHERE  Salary > ALL ( SELECT Salary FROM EMPLOYEE WHERE Dno = 5 );
```

### Correlated nested queries and EXISTS (pp. 211–213)

```sql
-- Q16: employees with a dependent of the same first name and same sex
SELECT E.Fname, E.Lname
FROM   EMPLOYEE AS E
WHERE  E.Ssn IN ( SELECT D.Essn
                  FROM   DEPENDENT AS D
                  WHERE  E.Fname = D.Dependent_name AND E.Sex = D.Sex );

-- Q16A: the same as a single block
SELECT E.Fname, E.Lname
FROM   EMPLOYEE AS E, DEPENDENT AS D
WHERE  E.Ssn = D.Essn AND E.Sex = D.Sex AND E.Fname = D.Dependent_name;

-- Q16B: the same with EXISTS
SELECT E.Fname, E.Lname
FROM   EMPLOYEE AS E
WHERE  EXISTS ( SELECT * FROM DEPENDENT AS D
                WHERE  E.Ssn = D.Essn AND E.Sex = D.Sex
                  AND  E.Fname = D.Dependent_name );

-- Q6: names of employees who have no dependents
SELECT Fname, Lname FROM EMPLOYEE
WHERE  NOT EXISTS ( SELECT * FROM DEPENDENT WHERE Ssn = Essn );

-- Q7: names of managers who have at least one dependent
SELECT Fname, Lname
FROM   EMPLOYEE
WHERE  EXISTS ( SELECT * FROM DEPENDENT  WHERE Ssn = Essn )
  AND  EXISTS ( SELECT * FROM DEPARTMENT WHERE Ssn = Mgr_ssn );
```

### The "division" pattern with NOT EXISTS (pp. 213–214)

```sql
-- Q3A: each employee who works on ALL projects controlled by department 5
-- (dept-5 projects EXCEPT the employee's projects must be empty)
SELECT Fname, Lname
FROM   EMPLOYEE
WHERE  NOT EXISTS ( ( SELECT Pnumber FROM PROJECT WHERE Dnum = 5 )
                    EXCEPT
                    ( SELECT Pno FROM WORKS_ON WHERE Ssn = Essn ) );

-- Q3B: there is no dept-5 project the employee does not work on
SELECT Lname, Fname
FROM   EMPLOYEE
WHERE  NOT EXISTS ( SELECT *
                    FROM   WORKS_ON B
                    WHERE  ( B.Pno IN ( SELECT Pnumber FROM PROJECT WHERE Dnum = 5 )
                    AND    NOT EXISTS ( SELECT *
                                        FROM   WORKS_ON C
                                        WHERE  C.Essn = Ssn AND C.Pno = B.Pno ) ) );
```

In Q3A the first subquery is uncorrelated and the second is correlated. Q3B matches the tuple relational calculus form of Section 8.6.7 (pp. 213–214).

### Explicit sets, renaming, joined tables (pp. 214–216)

```sql
-- Q17: Ssns of employees who work on project 1, 2 or 3
SELECT DISTINCT Essn FROM WORKS_ON WHERE Pno IN (1, 2, 3);

-- Q8A: last name of each employee and of his or her supervisor (renamed)
SELECT E.Lname AS Employee_name, S.Lname AS Supervisor_name
FROM   EMPLOYEE AS E, EMPLOYEE AS S WHERE E.Super_ssn = S.Ssn;

-- Q1A: name and address of employees in the 'Research' department
SELECT Fname, Lname, Address
FROM   (EMPLOYEE JOIN DEPARTMENT ON Dno = Dnumber) WHERE Dname = 'Research';

-- Q1B: same with NATURAL JOIN; implied condition EMPLOYEE.Dno = DEPT.Dno
SELECT Fname, Lname, Address
FROM   (EMPLOYEE NATURAL JOIN (DEPARTMENT AS DEPT (Dname, Dno, Mssn, Msdate)))
WHERE  Dname = 'Research';

-- Q8B: as Q8A but including employees with no supervisor
SELECT E.Lname AS Employee_name, S.Lname AS Supervisor_name
FROM   (EMPLOYEE AS E LEFT OUTER JOIN EMPLOYEE AS S ON E.Super_ssn = S.Ssn);

-- Q2A (multiway join; Query 2 of Section 6.3.1): for each 'Stafford' project,
-- project number, controlling dept number, manager's last name, address, birth date
SELECT Pnumber, Dnum, Lname, Address, Bdate
FROM   ((PROJECT JOIN DEPARTMENT ON Dnum = Dnumber) JOIN EMPLOYEE ON Mgr_ssn = Ssn)
WHERE  Plocation = 'Stafford';
```

| Join type | Keeps |
|---|---|
| INNER JOIN (= JOIN) | Only pairs matching the join condition |
| LEFT OUTER JOIN | Every left tuple; right attributes NULL if no match |
| RIGHT OUTER JOIN | Every right tuple; left attributes NULL if no match |
| FULL OUTER JOIN | Every tuple of both tables, padded with NULLs |
| NATURAL [LEFT/RIGHT/FULL OUTER] JOIN | Implicit equijoin on same-named attributes |
| CROSS JOIN | Cartesian product |

### Aggregate functions and NULLs (pp. 217–218)

```sql
-- Q19A: sum, max, min and average salary of all employees
SELECT SUM (Salary) AS Total_Sal, MAX (Salary) AS Highest_Sal,
       MIN (Salary) AS Lowest_Sal, AVG (Salary) AS Average_Sal
FROM   EMPLOYEE;

-- Q21 / Q22: number of employees in the company / in 'Research'
SELECT COUNT (*) FROM EMPLOYEE;
SELECT COUNT (*) FROM EMPLOYEE, DEPARTMENT
WHERE  DNO = DNUMBER AND DNAME = 'Research';

-- Q23: number of distinct salary values
SELECT COUNT (DISTINCT Salary) FROM EMPLOYEE;

-- Q5: employees who have two or more dependents
SELECT Lname, Fname FROM EMPLOYEE
WHERE  ( SELECT COUNT (*) FROM DEPENDENT WHERE Ssn = Essn ) >= 2;
```

| Expression | Computes | NULL handling (p. 218) |
|---|---|---|
| COUNT(*) | Number of rows | Rows counted regardless of NULLs |
| COUNT(Salary) | Number of values, duplicates kept | NULLs not counted |
| COUNT(DISTINCT Salary) | Number of distinct values | NULLs not counted |
| SUM/AVG/MAX/MIN(Salary) | Over the values | NULLs removed first; empty or all-NULL collection gives NULL |
| COUNT of empty collection | 0 | |

### GROUP BY, the NULL group, and HAVING (pp. 218–222)

```sql
-- Q24: per department, the number of employees and their average salary
SELECT Dno, COUNT (*), AVG (Salary) FROM EMPLOYEE GROUP BY Dno;

-- Q25: per project, number, name and number of employees working on it
SELECT Pnumber, Pname, COUNT (*) FROM PROJECT, WORKS_ON
WHERE  Pnumber = Pno GROUP BY Pnumber, Pname;

-- Q26: as Q25, only for projects on which more than two employees work
SELECT   Pnumber, Pname, COUNT (*)
FROM     PROJECT, WORKS_ON
WHERE    Pnumber = Pno
GROUP BY Pnumber, Pname
HAVING   COUNT (*) > 2;
```

- Figure 7.1(a) result of Q24: Dno 5 → 4 employees, avg 33250; Dno 4 → 3, 31000; Dno 1 → 1, 55000. Tuples with NULL Dno would form their own group (pp. 219–220).
- Figure 7.1(b): Q26 keeps ProductY, Computerization, Reorganization and Newbenefits (3 employees each) and drops ProductX and ProductZ (2 each) (p. 220).

Where the order of filtering matters. Goal: for each department with more than five employees, count its employees earning more than $40,000 (pp. 221–222).

```sql
-- INCORRECT: selects only departments with more than five employees
-- who EACH earn more than $40,000, because WHERE runs before HAVING
SELECT Dno, COUNT (*) FROM EMPLOYEE WHERE Salary > 40000
GROUP BY Dno HAVING COUNT (*) > 5;

-- Q28 (correct): group condition moved into a nested query
SELECT   Dno, COUNT (*)
FROM     EMPLOYEE
WHERE    Salary > 40000 AND Dno IN ( SELECT   Dno
                                     FROM     EMPLOYEE
                                     GROUP BY Dno
                                     HAVING   COUNT (*) > 5 )
GROUP BY Dno;
```

### WITH, CASE and recursive WITH (pp. 222–223)

```sql
-- Q28': Q28 using a temporary table BIGDEPTS, discarded after the query
WITH BIGDEPTS (Dno) AS
     ( SELECT Dno FROM EMPLOYEE GROUP BY Dno HAVING COUNT (*) > 5 )
SELECT   Dno, COUNT (*)
FROM     EMPLOYEE
WHERE    Salary > 40000 AND Dno IN BIGDEPTS
GROUP BY Dno;

-- U6': raise of $2,000 in dept 5, $1,500 in dept 4, $3,000 in dept 1
UPDATE EMPLOYEE
SET    Salary = CASE WHEN Dno = 5 THEN Salary + 2000
                     WHEN Dno = 4 THEN Salary + 1500
                     WHEN Dno = 1 THEN Salary + 3000
                     ELSE Salary + 0
                END;

-- Q29: all supervisees of each supervisor, at all levels
WITH RECURSIVE SUP_EMP (SupSsn, EmpSsn) AS
     ( SELECT SupervisorSsn, Ssn
       FROM   EMPLOYEE
       UNION
       SELECT E.Ssn, S.SupSsn
       FROM   EMPLOYEE AS E, SUP_EMP AS S
       WHERE  E.SupervisorSsn = S.EmpSsn )
SELECT * FROM SUP_EMP;
```

- The book's U6′ listing omits the closing END of CASE, added here. Q29 is reproduced as printed; the COMPANY schema names the column Super_ssn.

### Assertions (pp. 225–226)

```sql
-- An employee's salary must not exceed the salary of the manager
-- of the department the employee works for
CREATE ASSERTION SALARY_CONSTRAINT
CHECK ( NOT EXISTS ( SELECT *
                     FROM   EMPLOYEE E, EMPLOYEE M, DEPARTMENT D
                     WHERE  E.Salary > M.Salary
                       AND  E.Dno = D.Dnumber
                       AND  D.Mgr_ssn = M.Ssn ) );
```

The inner query selects violating tuples; the assertion is violated if that result is non-empty (p. 226).

### Triggers (pp. 226–227)

```sql
-- R5 (Oracle syntax): inform the supervisor when an employee's salary
-- becomes greater than the direct supervisor's salary
CREATE TRIGGER SALARY_VIOLATION
BEFORE INSERT OR UPDATE OF SALARY, SUPERVISOR_SSN
    ON EMPLOYEE
FOR EACH ROW
WHEN ( NEW.SALARY > ( SELECT SALARY FROM EMPLOYEE
                      WHERE SSN = NEW.SUPERVISOR_SSN ) )
    INFORM_SUPERVISOR(NEW.Supervisor_ssn, NEW.Ssn);
```

| ECA part | In R5 | Rule (p. 227) |
|---|---|---|
| Event | INSERT, or UPDATE OF SALARY, SUPERVISOR_SSN | BEFORE: run before the operation; AFTER: run after it completes |
| Condition | WHEN NEW.SALARY > supervisor's salary | Optional; if absent, the action runs whenever the event occurs |
| Action | Stored procedure INFORM_SUPERVISOR | SQL statements, a transaction, or an external program |

R5 is declared FOR EACH ROW and refers to the new tuple through NEW. The prose calls the procedure SALARY_VIOLATION while the listing calls INFORM_SUPERVISOR; the listing is reproduced as printed (p. 227).

### Views (pp. 228–232)

```sql
-- V1: employee names with project names and hours (inherits attribute names)
CREATE VIEW WORKS_ON1
AS SELECT Fname, Lname, Pname, Hours
   FROM   EMPLOYEE, PROJECT, WORKS_ON
   WHERE  Ssn = Essn AND Pno = Pnumber;

-- V2: per department, name, number of employees and total salary
CREATE VIEW DEPT_INFO (Dept_name, No_of_emps, Total_sal)
AS SELECT Dname, COUNT (*), SUM (Salary)
   FROM   DEPARTMENT, EMPLOYEE
   WHERE  Dnumber = Dno
   GROUP BY Dname;

-- QV1: employees who work on 'ProductX', and its query-modification rewrite
SELECT Fname, Lname FROM WORKS_ON1 WHERE Pname = 'ProductX';
SELECT Fname, Lname FROM EMPLOYEE, PROJECT, WORKS_ON
WHERE  Ssn = Essn AND Pno = Pnumber AND Pname = 'ProductX';

DROP VIEW WORKS_ON1;   -- V1A

-- Authorization views: only department 5 rows / only some columns
CREATE VIEW DEPT5EMP AS SELECT * FROM EMPLOYEE WHERE Dno = 5;
CREATE VIEW BASIC_EMP_DATA AS SELECT Fname, Lname, Address FROM EMPLOYEE;
```

View update problems (pp. 230–231):

```sql
-- UV1: ambiguous join-view update (John Smith from 'ProductX' to 'ProductY')
UPDATE WORKS_ON1 SET Pname = 'ProductY'
WHERE  Lname = 'Smith' AND Fname = 'John' AND Pname = 'ProductX';
-- (a) likely intent: relate John Smith to the 'ProductY' project
UPDATE WORKS_ON
SET    Pno = ( SELECT Pnumber FROM PROJECT WHERE Pname = 'ProductY' )
WHERE  Essn IN ( SELECT Ssn FROM EMPLOYEE WHERE Lname = 'Smith' AND Fname = 'John' )
  AND  Pno = ( SELECT Pnumber FROM PROJECT WHERE Pname = 'ProductX' );
-- (b) same view effect, but renames the project for every view tuple
UPDATE PROJECT SET Pname = 'ProductY' WHERE Pname = 'ProductX';

-- UV2: meaningless (Total_sal is defined as a sum of salaries)
UPDATE DEPT_INFO SET Total_sal = 100000 WHERE Dname = 'Research';
```

| Implementation | How | Trade-off (pp. 229–230) |
|---|---|---|
| Query modification | Rewrite the view query onto the base tables | Inefficient for complex views queried often |
| View materialization | Store the view table; incremental update | Must be kept current: immediate, lazy, or periodic (may be stale) |

Updatability rules (pp. 231–232):

- A single-table view is updatable if its attributes include the base relation's primary key and all NOT NULL attributes without defaults.
- Views defined on multiple tables using joins are generally not updatable; views using grouping and aggregate functions are not updatable.
- Add WITH CHECK OPTION to a view that is to be updated. The full SQL rules are more complex.

### Schema change statements (pp. 233–234)

```sql
DROP SCHEMA COMPANY CASCADE;          -- schema and all its elements
DROP TABLE DEPENDENT CASCADE;         -- table plus referencing constraints/views
ALTER TABLE COMPANY.EMPLOYEE ADD COLUMN Job VARCHAR(12);   -- NULL unless DEFAULT
ALTER TABLE COMPANY.EMPLOYEE DROP COLUMN Address CASCADE;
ALTER TABLE COMPANY.DEPARTMENT ALTER COLUMN Mgr_ssn DROP DEFAULT;
ALTER TABLE COMPANY.DEPARTMENT ALTER COLUMN Mgr_ssn SET DEFAULT '333445555';
ALTER TABLE COMPANY.EMPLOYEE DROP CONSTRAINT EMPSUPERFK CASCADE;
```

| Option | DROP SCHEMA | DROP TABLE / DROP COLUMN |
|---|---|---|
| CASCADE | Drops all tables, domains and other elements too | Also drops referencing constraints, views, other elements |
| RESTRICT | Only if the schema has no elements | Only if nothing references it |

A replacement constraint is added with ADD CONSTRAINT (named or unnamed). Use DELETE, not DROP TABLE, to keep the definition (pp. 233–234).

### Summary of query clauses and order of evaluation (pp. 223–224)

```sql
SELECT <attribute and function list>
FROM <table list>
[ WHERE <condition> ]
[ GROUP BY <grouping attribute(s)> ]
[ HAVING <group condition> ]
[ ORDER BY <attribute list> ];
```

| Clause | Required | Specifies | Conceptual step |
|---|---|---|---|
| FROM | Yes | All relations needed, incl. joined tables (not nested-query ones) | 1 |
| WHERE | No | Conditions for selecting tuples, incl. join conditions | 2 |
| GROUP BY | No | Grouping attributes | 3 |
| HAVING | No | Condition on groups rather than individual tuples | 3 (with GROUP BY) |
| SELECT | Yes | Attributes or functions to retrieve | Result values |
| ORDER BY | No | Display order of the result | Last |

The actual evaluation order is implementation dependent; this is a conceptual aid (p. 224, footnote 4). Table 7.2 (p. 235) gives the full BNF summary of CREATE/DROP/ALTER TABLE, SELECT, INSERT, DELETE, UPDATE, CREATE/DROP INDEX and CREATE/DROP VIEW.

## Illustrations

Inner vs outer joins, EMPLOYEE JOIN DEPARTMENT ON Dno = Dnumber (small illustrative data):

```text
EMPLOYEE          DEPARTMENT
Lname  Dno        Dnumber  Dname
Smith  5          5        Research
Borg   1          1        Headquarters
Lee    NULL       4        Administration

INNER JOIN                       LEFT OUTER JOIN
Smith  5     Research            Smith  5     Research
Borg   1     Headquarters        Borg   1     Headquarters
(Lee dropped: NULL never         Lee    NULL  NULL
 matches; dept 4 unmatched)

RIGHT OUTER JOIN                 FULL OUTER JOIN
Smith  5     Research            Smith  5     Research
Borg   1     Headquarters        Borg   1     Headquarters
NULL   4     Administration      Lee    NULL  NULL
                                 NULL   4     Administration
```

Logical order of SELECT clause evaluation (p. 224):

```text
FROM      identify tables, materialize joined tables
  |
WHERE     keep tuple combinations whose condition is TRUE (drop FALSE/UNKNOWN)
  |
GROUP BY  partition into groups (NULLs form their own group)
  |
HAVING    keep groups whose group condition is TRUE
  |
SELECT    output attributes / aggregates per tuple or group
  |
ORDER BY  sort the result for display
```

## Common pitfalls

- `attr = NULL` never evaluates to TRUE; it gives UNKNOWN, which is not selected. Use IS NULL / IS NOT NULL (pp. 208–209).
- Inner joins silently drop tuples with NULL join attributes, e.g. employees without a supervisor in Q8A. Use an outer join when every tuple must appear (pp. 215–216).
- NOT IN with NULLs: comparisons with NULL give UNKNOWN and NOT UNKNOWN is still UNKNOWN (Table 7.1(c)), so a NULL among the compared values can stop the condition from being TRUE. This follows from the chapter's rules; the book writes "no matching tuple" queries with NOT EXISTS (Q6) (pp. 208–212).
- COUNT(*) counts rows; COUNT(col) skips NULLs; COUNT(DISTINCT col) also removes duplicates. Other aggregates on an all-NULL column return NULL, not 0 (p. 218).
- Aggregates belong in SELECT or HAVING. To compare a per-tuple aggregate in WHERE, use a nested query as in Q5 (pp. 217–218).
- HAVING applies to groups after WHERE has filtered tuples. Putting Salary > 40000 in WHERE changes what HAVING COUNT(*) counts (p. 221).
- An unqualified attribute in a nested query binds to the innermost relation that has it; alias every table (p. 211).
- Join views and aggregate views are generally not updatable (UV1, UV2) (pp. 230–232).

## Self-check

1. What are UNKNOWN AND FALSE, UNKNOWN OR TRUE, and NOT UNKNOWN?
2. Why does Query 18 use `Super_ssn IS NULL` rather than `= NULL`?
3. What makes a nested query correlated, and how is it conceptually evaluated?
4. How does Q3A express "works on all projects controlled by department 5"?
5. How do COUNT(*), COUNT(col) and AVG(col) treat NULLs, and what does SUM return if all values are NULL?
6. Why is `WHERE Salary > 40000 ... HAVING COUNT(*) > 5` wrong for "departments with more than five employees", and how does Q28 fix it?
7. Name the two view implementation strategies and the three materialized-view update strategies.
8. What is the difference between DROP TABLE DEPENDENT CASCADE and RESTRICT?

<details><summary>Answers</summary>

1. FALSE, TRUE, UNKNOWN (Table 7.1, p. 208).
2. Each NULL is distinct from every other NULL, so = NULL gives UNKNOWN and never selects a tuple; SQL provides IS / IS NOT (p. 209).
3. Its WHERE references an attribute of an outer-query relation; it is conceptually evaluated once per outer tuple (p. 211).
4. Department-5 project numbers EXCEPT the employee's projects must be empty, tested with NOT EXISTS (p. 213).
5. COUNT(*) counts all rows; COUNT(col) and AVG(col) discard NULLs first. SUM over all NULLs returns NULL; COUNT of an empty collection returns 0 (p. 218).
6. WHERE runs before HAVING, so only employees earning over $40,000 are counted when testing "more than five". Q28 tests the department size in a nested GROUP BY ... HAVING subquery used with Dno IN, and keeps Salary > 40000 in the outer WHERE (pp. 221–222).
7. Query modification and view materialization; immediate, lazy and periodic update (pp. 229–230).
8. CASCADE also drops all constraints, views and other elements referencing the table; RESTRICT drops it only if nothing references it (p. 233).

</details>
