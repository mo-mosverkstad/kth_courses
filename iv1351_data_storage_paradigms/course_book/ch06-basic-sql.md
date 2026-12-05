# Chapter 6 — Basic SQL

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 3: The Relational Data Model and SQL · pp. 177–206
> **IV1351 relevance:** Core for Lecture 3 (SQL), Quiz 1 and the SQL work in Projects 1–3.

## At a glance

- SQL is the standard language for commercial relational DBMSs. It is both a DDL and a DML, and also covers views, security and authorization, integrity constraints, transaction control and embedding in host languages (pp. 177–178).
- SQL is declarative: the user states what the result should be and the DBMS decides how to execute it. It is based more on the tuple relational calculus than on the relational algebra, though it borrows algebra features (pp. 177–178).
- The DDL (`CREATE SCHEMA`, `CREATE TABLE`, `CREATE DOMAIN`) defines tables with data types and constraints: `NOT NULL`, `DEFAULT`, `CHECK`, `PRIMARY KEY`, `UNIQUE`, `FOREIGN KEY` with referential triggered actions (pp. 179–187).
- The basic query is the SELECT-FROM-WHERE block. SQL tables and query results are multisets (bags), not sets, unless a key or `DISTINCT` forces set semantics (pp. 188, 193–194).
- Retrieval extras covered here: aliases/tuple variables, `*`, set and multiset operations, `LIKE`, arithmetic, `BETWEEN`, `ORDER BY` (pp. 191–197).
- Modification uses `INSERT`, `DELETE` and `UPDATE`, each acting on one table at a time; effects can propagate through referential triggered actions (pp. 198–201).

Example database throughout: COMPANY (Figures 5.5/5.6) with EMPLOYEE, DEPARTMENT, DEPT_LOCATIONS, PROJECT, WORKS_ON, DEPENDENT.

## Section by section

### Chapter introduction (pp. 177–179)

- A shared standard made migration between relational DBMSs cheaper and lets one application access several DBMSs with the same sublanguage, provided only standard features are used (p. 177).
- The relational algebra is too low-level for most users because it fixes the order of operations; SQL only specifies the result (pp. 177–178).
- History: originally SEQUEL (Structured English QUEry Language), built at IBM Research for SYSTEM R. ANSI/ISO standards: SQL-86 (SQL1), SQL-92 (SQL2), SQL:1999 (began as SQL3), SQL:2003 and SQL:2006 (XML), SQL:2008 (object features), SQL:2011 (p. 178).
- From SQL:1999 the standard is a core that all compliant vendors implement plus optional extensions (data mining, spatial, temporal, warehousing, OLAP, multimedia). New features take years to reach commercial products (p. 178).

### 6.1 SQL Data Definition and Data Types

- SQL terms table, row, column correspond to relation, tuple, attribute. `CREATE` creates schemas, tables, types, domains, views, assertions and triggers (p. 179).

#### 6.1.1 Schema and Catalog Concepts in SQL

- Schemas arrived in SQL2 to group the tables and constructs of one application (some systems call a schema a "database"). A schema has a name, an authorization identifier (owner) and element descriptors: tables, types, constraints, views, domains, grants (p. 179).
- `CREATE SCHEMA COMPANY AUTHORIZATION 'Jsmith';` Every SQL statement ends with a semicolon. The privilege to create schemas and tables is granted by the DBA (p. 180).
- A catalog is a named collection of schemas and always contains `INFORMATION_SCHEMA`. Referential integrity is only possible between relations in the same catalog, whose schemas can share type and domain definitions (p. 180).

#### 6.1.2 The CREATE TABLE Command in SQL

- `CREATE TABLE` names a relation, declares attributes (name, data type, constraints such as `NOT NULL`) and then key, entity integrity and referential integrity constraints, which may instead be added later with `ALTER TABLE` (p. 180).
- The schema is implicit from the environment or explicit: `CREATE TABLE COMPANY.EMPLOYEE` (p. 180).
- These are base tables, stored as files, unlike virtual relations from `CREATE VIEW`. Attributes are ordered as declared; rows are unordered (pp. 180–182).
- Figure 6.1 has foreign keys that can fail: `Super_ssn` is a circular reference to EMPLOYEE, and `Dno` refers to DEPARTMENT before it exists. Leave them out and add them with `ALTER TABLE` (p. 182).

#### 6.1.3 Attribute Data Types and Domains in SQL

- Numeric: `INTEGER`/`INT`, `SMALLINT`, `FLOAT`/`REAL`, `DOUBLE PRECISION`, and `DECIMAL(i, j)` (also `DEC`, `NUMERIC`) with precision i = total digits and scale j = digits after the point; default scale 0 (p. 182).
- Character string: `CHAR(n)` (fixed, right-padded with blanks that are usually ignored when comparing) or `VARCHAR(n)` (varying, n = maximum). Literals are in single quotes and case sensitive; keywords are not. Strings compare lexicographically; `'abc' || 'XYZ'` gives `'abcXYZ'`. `CLOB(20M)` holds large text (pp. 182–183).
- Bit string: `BIT(n)`, `BIT VARYING(n)` (default n = 1), literals like `B'10101'`; `BLOB(30G)` holds large binary values such as images (p. 183).
- Boolean: TRUE, FALSE and, because of NULL, UNKNOWN (three-valued logic, Chapter 7) (p. 183).
- `DATE` is YYYY-MM-DD, `TIME` is HH:MM:SS; only valid values are allowed and `<` means earlier. Literals: `DATE '2014-09-27'`, `TIME '09:12:47'`. `TIME(i)` adds i fractional-second digits; `WITH TIME ZONE` adds an offset from +13:00 to –12:59 (p. 183).
- `TIMESTAMP '2014-09-27 09:12:47.648302'` combines date and time with at least six fractional digits. `INTERVAL` (YEAR/MONTH or DAY/TIME) increments or decrements those values. Date/time values can be cast to strings (pp. 183–184).
- `CREATE DOMAIN SSN_TYPE AS CHAR(9);` gives a reusable, readable type that is easy to change; it may have a `DEFAULT` and is missing in some implementations. `CREATE TYPE` (UDTs) is in Chapter 12 (pp. 184–185).

### 6.2 Specifying Constraints in SQL

- Constraints given at table creation: keys, referential integrity, domain and NULL restrictions, and tuple constraints via `CHECK`. General assertions come in Chapter 7 (p. 184).

#### 6.2.1 Specifying Attribute Constraints and Attribute Defaults

- `NOT NULL` forbids NULL and is implicit for primary key attributes (p. 184).
- `DEFAULT <value>` is used when an insert gives no value; without it the "default default" is NULL (for attributes without `NOT NULL`) (pp. 184–185).
- `CHECK` after an attribute or in `CREATE DOMAIN` restricts values, e.g. department numbers 1 to 20 (p. 185).

#### 6.2.2 Specifying Key and Referential Integrity Constraints

- `PRIMARY KEY` lists the primary key attributes, or follows a single attribute inline: `Dnumber INT PRIMARY KEY,`. `UNIQUE` gives alternate (candidate) keys: `Dname VARCHAR(15) UNIQUE,` (p. 186).
- `FOREIGN KEY ... REFERENCES` specifies referential integrity, which inserts, deletes and key updates can violate (p. 186).
- The default response is to reject the operation (RESTRICT). A referential triggered action can instead specify `SET NULL`, `CASCADE` or `SET DEFAULT`, qualified by `ON DELETE` or `ON UPDATE` (p. 186).
- `SET NULL`/`SET DEFAULT` act the same for delete and update. `ON DELETE CASCADE` deletes referencing tuples; `ON UPDATE CASCADE` copies the new key value into them (pp. 186–187).
- The designer chooses. CASCADE generally suits relationship relations (WORKS_ON), multivalued-attribute relations (DEPT_LOCATIONS) and weak entity types (DEPENDENT) (p. 187).

#### 6.2.3 Giving Names to Constraints

- `CONSTRAINT <name>` is optional; names are unique within a schema and let a constraint be dropped or replaced later. Constraints can also be deferred to the end of a transaction (Chapter 20) (p. 187).

#### 6.2.4 Specifying Constraints on Tuples Using CHECK

- A `CHECK` at the end of `CREATE TABLE` is a row-based constraint, checked whenever a row is inserted or modified, e.g. `CHECK (Dept_create_date <= Mgr_start_date);`. More general constraints use `CREATE ASSERTION` (Chapter 7) (p. 187).

### 6.3 Basic Retrieval Queries in SQL

- One retrieval statement, `SELECT`, which is not the algebra's SELECT (σ) (p. 187).
- Unlike the formal model, an SQL table may contain identical tuples: it is a multiset (bag). It is a set only when a key is declared or `DISTINCT` is used (p. 188).

#### 6.3.1 The SELECT-FROM-WHERE Structure of Basic SQL Queries

- Basic form (mapping, select-from-where block): `SELECT <attribute list> FROM <table list> WHERE <condition>;`. SELECT and FROM are required, WHERE is optional (p. 188).
- Comparison operators `=, <, <=, >, >=, <>` match the algebra's =, <, ≤, >, ≥, ≠ (p. 188).
- The SELECT list holds the projection attributes, WHERE the selection condition. An implicit tuple variable loops over the tuples and keeps those where the condition is TRUE (p. 189).
- In Q1, `Dname = 'Research'` is a selection condition and `Dnumber = Dno` a join condition. Selection + join + projection only = select-project-join query (p. 189).

#### 6.3.2 Ambiguous Attribute Names, Aliasing, Renaming, and Tuple Variables

- Same-named attributes in different tables must be qualified in multitable queries (`EMPLOYEE.Name`); full qualification is also allowed for clarity (p. 191).
- Referencing one relation twice needs aliases (tuple variables): `EMPLOYEE AS E, EMPLOYEE AS S`, with `AS` optional. Attributes can be renamed too: `EMPLOYEE AS E(Fn, Mi, Ln, Ssn, Bd, Addr, Sex, Sal, Sssn, Dno)` (pp. 191–192).
- Q8 is a one-level recursive query; general recursion came with SQL:1999. Aliases for every table are recommended for readability (p. 192).

#### 6.3.3 Unspecified WHERE Clause and Use of the Asterisk

- No WHERE: all tuples qualify; with several FROM tables the result is the CROSS PRODUCT. Omitting any selection or join condition gives incorrect and very large results (pp. 192–193).
- `*` means all attributes and can be qualified: `EMPLOYEE.*` (p. 193).

#### 6.3.4 Tables as Sets in SQL

- No automatic duplicate elimination because it is expensive (e.g. sort then remove), users may want duplicates, and aggregates usually should keep them (p. 193).
- `SELECT DISTINCT` removes duplicates; `SELECT ALL` (the default) keeps them (p. 194).
- `UNION`, `EXCEPT` (some systems: `MINUS`) and `INTERSECT` return sets and require type-compatible operands: same attributes in the same order. `UNION ALL`, `EXCEPT ALL`, `INTERSECT ALL` return multisets (pp. 194–195).

#### 6.3.5 Substring Pattern Matching and Arithmetic Operators

- `LIKE`: `%` = zero or more characters, `_` = exactly one. Literal `%`/`_` need `ESCAPE`, e.g. `'AB\_CD\%EF' ESCAPE '\'` = `'AB_CD%EF'`; an apostrophe in a string is written as two (pp. 195–196).
- Substring comparison implies values are not atomic, unlike the formal model (p. 196).
- `+, -, *, /` on numeric values; `AS` renames a result column; `||` for strings; dates/times plus or minus an interval, and their difference is an interval. `BETWEEN` is a convenience comparison (p. 196).

#### 6.3.6 Ordering of Query Results

- `ORDER BY` sorts by one or more result attributes; `ASC` is the default, `DESC` per attribute for descending (p. 197).

#### 6.3.7 Discussion and Summary of Basic SQL Retrieval Queries

- Up to four clauses in the order SELECT, FROM, [WHERE], [ORDER BY]; only the first two are mandatory. GROUP BY, HAVING, nested queries, aggregates and join types follow in Chapter 7 (pp. 197–198).

### 6.4 INSERT, DELETE, and UPDATE Statements in SQL

#### 6.4.1 The INSERT Command

- Simplest form: one tuple with values in `CREATE TABLE` order (U1). Second form names the attributes (U1A); the rest get DEFAULT or NULL, so all `NOT NULL` attributes without a default must be given. Several tuples can be inserted at once (p. 198).
- A fully implemented DBMS enforces DDL constraints: U2 (nonexistent department) and U2A (missing primary key) are rejected (p. 199).
- `INSERT INTO ... SELECT ...` loads a query result (U3A/U3B); such a table can go out of date, which a view avoids. Bulk loaders and programs are alternatives (p. 199).
- `CREATE TABLE ... LIKE ... WITH DATA` copies a table's structure and loads selected rows (pp. 199–200).

#### 6.4.2 The DELETE Command

- Deletes the WHERE-selected tuples (zero, one or many) from one table; deletion may propagate through referential triggered actions. No WHERE deletes all tuples but the empty table remains; `DROP TABLE` removes it (p. 200).

#### 6.4.3 The UPDATE Command

- `SET` gives new values for WHERE-selected tuples of one relation; a primary key update may propagate through triggered actions (pp. 200–201).
- In `SET Salary = Salary * 1.1` the right side is the old value, the left side the new. `NULL` or `DEFAULT` may be assigned. Several relations need several UPDATEs (p. 201).

### 6.5 Additional Features of SQL

- Covered elsewhere: complex queries, views, triggers, assertions and schema changes (Ch. 7); embedded/dynamic SQL, SQL/CLI, ODBC, SQL/PSM, JDBC, SQLJ (Ch. 10); transaction control and `GRANT`/`REVOKE` (Ch. 20); triggers (Sec. 26.1); object-relational UDTs (Ch. 12); XML and OLAP (pp. 201–202).
- Physical design commands such as `CREATE INDEX` are vendor-specific and need special privilege; indexes left the standard because they are not at the conceptual level (pp. 201–202).

### 6.6 Summary

- SQL is implemented in Oracle, DB2, SQL Server, Sybase, INGRES, MySQL and PostgreSQL. The chapter covered table definition, data types, constraints, simple retrieval and updates (p. 202).

## Key terms

| Term | Meaning |
|---|---|
| SQL schema | Named group of tables, types, constraints, views, domains and grants with an owner; `CREATE SCHEMA` (p. 179) |
| Catalog | Named collection of schemas; always contains `INFORMATION_SCHEMA` (p. 180) |
| CREATE TABLE | Defines a new base relation: attributes, data types and constraints (p. 180) |
| Base table | Relation created by `CREATE TABLE` and stored as a file, unlike a view (pp. 180–182) |
| Data types | Numeric, character string, bit string, Boolean, DATE, TIME, TIMESTAMP, INTERVAL, CLOB/BLOB (pp. 182–184) |
| Domain | Named data type from `CREATE DOMAIN`, optionally with DEFAULT and CHECK (pp. 184–185) |
| NOT NULL | Attribute may not be NULL; implicit for primary key attributes (p. 184) |
| DEFAULT | Value used when an insert gives none; otherwise NULL (pp. 184–185) |
| CHECK | Restricts attribute/domain values, or as a row-based constraint checks each inserted or modified row (pp. 185, 187) |
| PRIMARY KEY | Attributes forming the primary key (p. 186) |
| UNIQUE | Alternate (candidate) key (p. 186) |
| FOREIGN KEY | Referential integrity constraint via `REFERENCES` (p. 186) |
| RESTRICT | Default response to a referential violation: reject the operation (p. 186) |
| Referential triggered action | `ON DELETE` / `ON UPDATE` with `SET NULL`, `CASCADE` or `SET DEFAULT` (p. 186) |
| CONSTRAINT name | Optional unique name so a constraint can be dropped or replaced (p. 187) |
| Select-from-where block | Basic query form `SELECT ... FROM ... WHERE ...` (p. 188) |
| Join condition | WHERE condition combining tuples of two relations, e.g. `Dnumber = Dno` (p. 189) |
| Select-project-join query | Query with only selection and join conditions plus projection attributes (p. 189) |
| Alias / tuple variable | Alternative relation name in FROM, needed when a relation appears twice (pp. 191–192) |
| Multiset (bag) | Collection allowing duplicates; what SQL tables and results generally are (p. 188) |
| DISTINCT / ALL | `SELECT DISTINCT` eliminates duplicate rows; `SELECT ALL` (default) keeps them (p. 194) |
| UNION / EXCEPT / INTERSECT | Set operations on type-compatible relations; duplicates removed (p. 194) |
| UNION ALL / EXCEPT ALL / INTERSECT ALL | Multiset versions; duplicates kept (p. 195) |
| Type-compatible | Same attributes in the same order, required for set operations (p. 194) |
| LIKE | Pattern match with `%` (any number of characters) and `_` (one character) (p. 195) |
| BETWEEN | `x BETWEEN a AND b` ≡ `x >= a AND x <= b` (p. 197) |
| ORDER BY | Sorts result rows, `ASC` (default) or `DESC` per attribute (p. 197) |
| INSERT | Adds tuples, by value lists or from a query (pp. 198–199) |
| DELETE | Removes WHERE-selected tuples from one table (p. 200) |
| UPDATE | Changes attribute values via SET for WHERE-selected tuples of one table (pp. 200–201) |

## Highlights — must know

### The SELECT clauses

| Clause | Required | Role | Relational algebra analogue |
|---|---|---|---|
| `SELECT <attribute list>` | Yes | Attributes (or expressions, `*`) to retrieve; `DISTINCT` removes duplicates | Projection attributes (π), but no duplicate elimination |
| `FROM <table list>` | Yes | All relations needed, with optional aliases | Cross product (×) of the listed relations |
| `WHERE <condition>` | No | Selection and join conditions | Selection condition (σ) / join condition |
| `ORDER BY <attribute list>` | No | Display order, `ASC` default, `DESC` optional | None (relations are unordered) |

Source: pp. 188–189, 197. GROUP BY and HAVING belong to Chapter 7.

### Basic select-project-join queries (pp. 189–191)

```sql
-- Q0: Retrieve the birth date and address of the employee(s) whose name is 'John B. Smith'.
SELECT Bdate, Address
FROM   EMPLOYEE
WHERE  Fname = 'John' AND Minit = 'B' AND Lname = 'Smith';

-- Q1: Retrieve the name and address of all employees who work for the 'Research' department.
--     Dname = 'Research' is a selection condition, Dnumber = Dno a join condition.
SELECT Fname, Lname, Address
FROM   EMPLOYEE, DEPARTMENT
WHERE  Dname = 'Research' AND Dnumber = Dno;

-- Q2: For every project located in 'Stafford', list the project number, the controlling
--     department number, and the department manager's last name, address, and birth date.
SELECT Pnumber, Dnum, Lname, Address, Bdate
FROM   PROJECT, DEPARTMENT, EMPLOYEE
WHERE  Dnum = Dnumber AND Mgr_ssn = Ssn AND Plocation = 'Stafford';
```

Each Q2 result tuple combines one project, its controlling department and that department's manager (p. 191).

### Ambiguous names and aliases (pp. 191–192)

```sql
-- Q1A: if EMPLOYEE's Dno/Lname were named Dnumber/Name and DEPARTMENT's Dname were Name
SELECT Fname, EMPLOYEE.Name, Address
FROM   EMPLOYEE, DEPARTMENT
WHERE  DEPARTMENT.Name = 'Research' AND DEPARTMENT.Dnumber = EMPLOYEE.Dnumber;

-- Q8: For each employee, retrieve the employee's first and last name and the first and
--     last name of his or her immediate supervisor. E = supervisee role, S = supervisor role.
SELECT E.Fname, E.Lname, S.Fname, S.Lname
FROM   EMPLOYEE AS E, EMPLOYEE AS S
WHERE  E.Super_ssn = S.Ssn;

-- Q1B: recommended style, an alias for every table
SELECT E.Fname, E.Lname, E.Address
FROM   EMPLOYEE AS E, DEPARTMENT AS D
WHERE  D.Dname = 'Research' AND D.Dnumber = E.Dno;
```

### No WHERE and the asterisk (pp. 192–193)

```sql
SELECT Ssn FROM EMPLOYEE;                     -- Q9: all EMPLOYEE Ssns
SELECT Ssn, Dname FROM EMPLOYEE, DEPARTMENT;  -- Q10: all Ssn/Dname combinations
SELECT * FROM EMPLOYEE WHERE Dno = 5;         -- Q1C: all attributes, department 5
SELECT * FROM EMPLOYEE, DEPARTMENT            -- Q1D: Research employees + their department
WHERE  Dname = 'Research' AND Dno = Dnumber;
SELECT * FROM EMPLOYEE, DEPARTMENT;           -- Q10A: the actual CROSS PRODUCT
```

Q10 is a CROSS PRODUCT followed by a PROJECT in algebra terms (p. 193).

### Multisets, DISTINCT and set operations (pp. 193–195)

```sql
-- Q11 / Q11A: Retrieve the salary of every employee, and all distinct salary values.
SELECT ALL Salary FROM EMPLOYEE;        -- ALL is the default; duplicates kept
SELECT DISTINCT Salary FROM EMPLOYEE;   -- each value once

-- Q4A: Make a list of all project numbers for projects that involve an employee whose
--      last name is 'Smith', either as a worker or as a manager of the controlling department.
( SELECT DISTINCT Pnumber
  FROM   PROJECT, DEPARTMENT, EMPLOYEE
  WHERE  Dnum = Dnumber AND Mgr_ssn = Ssn AND Lname = 'Smith' )   -- Smith as manager
UNION
( SELECT DISTINCT Pnumber
  FROM   PROJECT, WORKS_ON, EMPLOYEE
  WHERE  Pnumber = Pno AND Essn = Ssn AND Lname = 'Smith' );      -- Smith as worker
```

### LIKE, arithmetic and BETWEEN (pp. 195–197)

```sql
-- Q12: Retrieve all employees whose address is in Houston, Texas.
SELECT Fname, Lname FROM EMPLOYEE
WHERE  Address LIKE '%Houston,TX%';

-- Q12A: Find all employees who were born during the 1970s ('7' is the 3rd of 10 characters).
SELECT Fname, Lname FROM EMPLOYEE
WHERE  Bdate LIKE '__7_______';

-- Q13: Show the resulting salaries if every employee working on the 'ProductX'
--      project is given a 10% raise.
SELECT E.Fname, E.Lname, 1.1 * E.Salary AS Increased_sal
FROM   EMPLOYEE AS E, WORKS_ON AS W, PROJECT AS P
WHERE  E.Ssn = W.Essn AND W.Pno = P.Pnumber AND P.Pname = 'ProductX';

-- Q14: Retrieve all employees in department 5 whose salary is between $30,000 and $40,000.
SELECT * FROM EMPLOYEE
WHERE  (Salary BETWEEN 30000 AND 40000) AND Dno = 5;
-- same as ((Salary >= 30000) AND (Salary <= 40000)) AND Dno = 5
```

The printed Q12A is inconsistent (heading says 1950s, prose shows a '5' pattern, code uses '7'); the version above follows the prose's "1970s" and the code (p. 196).

### ORDER BY (p. 197)

```sql
-- Q15: Retrieve a list of employees and the projects they are working on, ordered by
--      department and, within each department, alphabetically by last name, then first name.
SELECT   D.Dname, E.Lname, E.Fname, P.Pname
FROM     DEPARTMENT AS D, EMPLOYEE AS E, WORKS_ON AS W, PROJECT AS P
WHERE    D.Dnumber = E.Dno AND E.Ssn = W.Essn AND W.Pno = P.Pnumber
ORDER BY D.Dname, E.Lname, E.Fname;
-- descending department names: ORDER BY D.Dname DESC, E.Lname ASC, E.Fname ASC
```

### DDL: the COMPANY schema (Figure 6.1, p. 181)

```sql
CREATE TABLE EMPLOYEE
( Fname VARCHAR(15) NOT NULL,  Minit CHAR,  Lname VARCHAR(15) NOT NULL,
  Ssn CHAR(9) NOT NULL,  Bdate DATE,  Address VARCHAR(30),  Sex CHAR,
  Salary DECIMAL(10,2),  Super_ssn CHAR(9),  Dno INT NOT NULL,
  PRIMARY KEY (Ssn),
  FOREIGN KEY (Super_ssn) REFERENCES EMPLOYEE(Ssn),
  FOREIGN KEY (Dno) REFERENCES DEPARTMENT(Dnumber) );

CREATE TABLE DEPARTMENT
( Dname VARCHAR(15) NOT NULL,  Dnumber INT NOT NULL,
  Mgr_ssn CHAR(9) NOT NULL,  Mgr_start_date DATE,
  PRIMARY KEY (Dnumber),
  UNIQUE (Dname),
  FOREIGN KEY (Mgr_ssn) REFERENCES EMPLOYEE(Ssn) );

CREATE TABLE DEPT_LOCATIONS
( Dnumber INT NOT NULL,  Dlocation VARCHAR(15) NOT NULL,
  PRIMARY KEY (Dnumber, Dlocation),
  FOREIGN KEY (Dnumber) REFERENCES DEPARTMENT(Dnumber) );

CREATE TABLE PROJECT
( Pname VARCHAR(15) NOT NULL,  Pnumber INT NOT NULL,
  Plocation VARCHAR(15),  Dnum INT NOT NULL,
  PRIMARY KEY (Pnumber),
  UNIQUE (Pname),
  FOREIGN KEY (Dnum) REFERENCES DEPARTMENT(Dnumber) );

CREATE TABLE WORKS_ON
( Essn CHAR(9) NOT NULL,  Pno INT NOT NULL,  Hours DECIMAL(3,1) NOT NULL,
  PRIMARY KEY (Essn, Pno),
  FOREIGN KEY (Essn) REFERENCES EMPLOYEE(Ssn),
  FOREIGN KEY (Pno) REFERENCES PROJECT(Pnumber) );

CREATE TABLE DEPENDENT
( Essn CHAR(9) NOT NULL,  Dependent_name VARCHAR(15) NOT NULL,
  Sex CHAR,  Bdate DATE,  Relationship VARCHAR(8),
  PRIMARY KEY (Essn, Dependent_name),
  FOREIGN KEY (Essn) REFERENCES EMPLOYEE(Ssn) );
```

Run as-is, the two EMPLOYEE foreign keys fail (circular `Super_ssn`; `Dno` references a table not yet created); add them later with `ALTER TABLE` (p. 182).

### Defaults, CHECK, named constraints and triggered actions (Figure 6.2, pp. 185–187)

```sql
CREATE TABLE EMPLOYEE
( ...,
  Dno INT NOT NULL DEFAULT 1,
  CONSTRAINT EMPPK      PRIMARY KEY (Ssn),
  CONSTRAINT EMPSUPERFK FOREIGN KEY (Super_ssn) REFERENCES EMPLOYEE(Ssn)
                        ON DELETE SET NULL     ON UPDATE CASCADE,
  CONSTRAINT EMPDEPTFK  FOREIGN KEY (Dno) REFERENCES DEPARTMENT(Dnumber)
                        ON DELETE SET DEFAULT  ON UPDATE CASCADE );

CREATE TABLE DEPARTMENT
( ...,
  Mgr_ssn CHAR(9) NOT NULL DEFAULT '888665555',
  ...,
  CONSTRAINT DEPTPK    PRIMARY KEY (Dnumber),
  CONSTRAINT DEPTSK    UNIQUE (Dname),
  CONSTRAINT DEPTMGRFK FOREIGN KEY (Mgr_ssn) REFERENCES EMPLOYEE(Ssn)
                       ON DELETE SET DEFAULT  ON UPDATE CASCADE );

CREATE TABLE DEPT_LOCATIONS
( ...,
  PRIMARY KEY (Dnumber, Dlocation),
  FOREIGN KEY (Dnumber) REFERENCES DEPARTMENT(Dnumber)
    ON DELETE CASCADE ON UPDATE CASCADE );

-- Attribute CHECK and domain CHECK (p. 185)
Dnumber INT NOT NULL CHECK (Dnumber > 0 AND Dnumber < 21);
CREATE DOMAIN D_NUM AS INTEGER CHECK (D_NUM > 0 AND D_NUM < 21);

-- Row-based CHECK at the end of CREATE TABLE DEPARTMENT (p. 187)
CHECK (Dept_create_date <= Mgr_start_date);
```

| Action | ON DELETE of referenced tuple | ON UPDATE of referenced key |
|---|---|---|
| (none) = RESTRICT | Operation rejected | Operation rejected |
| SET NULL | Referencing FK set to NULL | Referencing FK set to NULL |
| SET DEFAULT | Referencing FK set to its default | Referencing FK set to its default |
| CASCADE | Referencing tuples deleted | Referencing FK changed to the new key value |

Reading Figure 6.2: deleting a supervisor sets `Super_ssn` to NULL for the supervisees; correcting a supervisor's Ssn cascades to their `Super_ssn` values (p. 186).

### INSERT, DELETE, UPDATE (pp. 198–201)

```sql
-- U1: values in CREATE TABLE order
INSERT INTO EMPLOYEE
VALUES ('Richard', 'K', 'Marini', '653298653', '1962-12-30',
        '98 Oak Forest, Katy, TX', 'M', 37000, '653298653', 4);

-- U1A: named attributes; the others get DEFAULT or NULL
INSERT INTO EMPLOYEE (Fname, Lname, Dno, Ssn)
VALUES ('Richard', 'Marini', 4, '653298653');

-- U2: rejected if referential integrity is checked (no department 2)
INSERT INTO EMPLOYEE (Fname, Lname, Ssn, Dno) VALUES ('Robert', 'Hatcher', '980760540', 2);
-- U2A: rejected if NOT NULL is checked (Ssn, the primary key, is missing)
INSERT INTO EMPLOYEE (Fname, Lname, Dno) VALUES ('Robert', 'Hatcher', 5);

-- U3A + U3B: create a table and load it with a query result
CREATE TABLE WORKS_ON_INFO
( Emp_name VARCHAR(15),  Proj_name VARCHAR(15),  Hours_per_week DECIMAL(3,1) );
INSERT INTO WORKS_ON_INFO (Emp_name, Proj_name, Hours_per_week)
SELECT E.Lname, P.Pname, W.Hours
FROM   PROJECT P, WORKS_ON W, EMPLOYEE E
WHERE  P.Pnumber = W.Pno AND W.Essn = E.Ssn;

-- Same structure as EMPLOYEE, loaded with department 5's rows
CREATE TABLE D5EMPS LIKE EMPLOYEE
( SELECT E.* FROM EMPLOYEE AS E WHERE E.Dno = 5 ) WITH DATA;

-- U4A..U4D delete 0, 1, 4 and all tuples respectively (Figure 5.6 state)
DELETE FROM EMPLOYEE WHERE Lname = 'Brown';
DELETE FROM EMPLOYEE WHERE Ssn = '123456789';
DELETE FROM EMPLOYEE WHERE Dno = 5;
DELETE FROM EMPLOYEE;

-- U5: change location and controlling department of project 10
UPDATE PROJECT SET Plocation = 'Bellaire', Dnum = 5 WHERE Pnumber = 10;

-- U6: 10% raise for the Research department (Dno = 5); right-hand Salary = old value
UPDATE EMPLOYEE SET Salary = Salary * 1.1 WHERE Dno = 5;
```

- WORKS_ON_INFO is a snapshot: later changes to PROJECT, WORKS_ON or EMPLOYEE do not reach it (p. 199).
- `DELETE` and `UPDATE` explicitly touch one table; other tables change only through triggered actions (pp. 200–201).

## Illustrations

How Q1 is evaluated conceptually: FROM forms the cross product, WHERE filters, SELECT projects.

```
EMPLOYEE (8 rows)  x  DEPARTMENT (3 rows: Research 5, Administration 4, Headquarters 1)
          |
FROM EMPLOYEE, DEPARTMENT        -> 8 x 3 = 24 combined rows (= Q10A)
          |
WHERE Dname = 'Research'         -> selection condition
  AND Dnumber = Dno              -> join condition; 4 rows survive
          |
SELECT Fname, Lname, Address     -> projection
          |
  John     Smith    731 Fondren, Houston, TX
  Franklin Wong     638 Voss, Houston, TX
  Ramesh   Narayan  975 Fire Oak, Humble, TX
  Joyce    English  5631 Rice, Houston, TX
```

Multiset vs set results (Figure 6.4, Q11 vs Q11A, p. 194):

```
SELECT ALL Salary   ->  30000 40000 25000 43000 38000 25000 25000 55000   (8 rows)
SELECT DISTINCT     ->  30000 40000 25000 43000 38000 55000               (6 rows, a set)
```

Multiset operations on R(A) and S(A) (Figure 6.5, p. 195):

```
R      S       R UNION ALL S    R EXCEPT ALL S    R INTERSECT ALL S
a1     a1      a1 a1            a2                a1
a2     a2      a2 a2 a2         a3                a2
a2     a4      a3 a4 a5
a3     a5
```

R has two a2s and S one, so EXCEPT ALL leaves one a2 and INTERSECT ALL keeps one.

Self-join in Q8: one relation, two roles.

```
EMPLOYEE AS E (supervisee)              EMPLOYEE AS S (supervisor)
  Fname  Lname  Super_ssn   ---E.Super_ssn = S.Ssn--->   Ssn        Fname     Lname
  John   Smith  333445555                                333445555  Franklin  Wong
```

## Common pitfalls

- Forgetting a join condition in WHERE gives a cross product: incorrect and very large results (Q10, p. 193).
- Duplicates are not eliminated by default; `SELECT` means `SELECT ALL`. Use `DISTINCT` for a set (p. 194).
- `UNION`, `EXCEPT`, `INTERSECT` eliminate duplicates while the `ALL` variants do not; operands must have the same attributes in the same order (pp. 194–195).
- `BETWEEN a AND b` includes both a and b (p. 197).
- In `LIKE`, `%` matches zero or more characters and `_` exactly one; literal `%`/`_` need `ESCAPE`, and an apostrophe in a string is written twice (pp. 195–196).
- String literals are case sensitive, keywords are not (p. 182, footnote 3).
- Circular or forward foreign keys in `CREATE TABLE` (EMPLOYEE's `Super_ssn` and `Dno`) cause errors; add them afterwards with `ALTER TABLE` (p. 182).
- `DELETE FROM T;` without WHERE empties the table but keeps its definition; `DROP TABLE` removes it (p. 200).

## Self-check

1. What is the default action when an operation would violate a foreign key constraint, and which alternatives can be specified?
2. Why does SQL not eliminate duplicates from query results automatically?
3. What does `SELECT Ssn, Dname FROM EMPLOYEE, DEPARTMENT;` return?
4. When must a query use aliases (tuple variables)? Give the book's example.
5. Which strings does `LIKE '_a%'` match?
6. Is `Salary BETWEEN 30000 AND 40000` true for a salary of 40000?
7. What does `ON DELETE CASCADE` do, and for which kinds of relations does the book recommend CASCADE?
8. In `UPDATE EMPLOYEE SET Salary = Salary * 1.1 WHERE Dno = 5;`, which Salary is which?

<details><summary>Answers</summary>

1. RESTRICT: the operation is rejected. Alternatives are `SET NULL`, `CASCADE` or `SET DEFAULT`, each qualified with `ON DELETE` or `ON UPDATE` (p. 186).
2. Duplicate elimination is expensive (e.g. sorting), users may want duplicates, and aggregate functions usually should not drop them (p. 193).
3. Every combination of an employee Ssn and a department name, whether or not the employee works there: a cross product followed by a projection (Q10, pp. 192–193).
4. When the same relation is referenced more than once, e.g. Q8 joins `EMPLOYEE AS E` with `EMPLOYEE AS S` on `E.Super_ssn = S.Ssn`. Aliases for every table are also recommended for readability (pp. 191–192).
5. Any string whose second character is 'a', followed by zero or more characters (`_` = one character, `%` = any number) (p. 195).
6. Yes. BETWEEN is equivalent to `Salary >= 30000 AND Salary <= 40000` (p. 197).
7. Deleting a referenced tuple also deletes all referencing tuples. Recommended for relationship relations (WORKS_ON), multivalued-attribute relations (DEPT_LOCATIONS) and weak entity types (DEPENDENT) (p. 187).
8. The right-hand Salary is the old value; the left-hand Salary receives the new value (p. 201).

</details>
