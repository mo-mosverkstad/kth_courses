# Chapter 10 — Introduction to SQL Programming Techniques

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 4: Database Programming Techniques · pp. 309–342
> **IV1351 relevance:** Background for Project 3 (Java/JDBC application with transactions) and the transaction-boundary questions in Quiz 4.

## At a glance

- Most real database access happens through application programs written in a general-purpose host language (Java, C/C++/C#, etc.), with SQL acting as the data sublanguage (p. 309).
- There are three main approaches: embedded SQL (incl. SQLJ), a library of functions or classes (SQL/CLI, ODBC, JDBC), and a dedicated database programming language (PL/SQL, SQL/PSM) (pp. 311–312).
- The first two approaches suffer from impedance mismatch: differing data types and the set-of-tuples vs. one-value-at-a-time gap, bridged by cursors/iterators/result sets (p. 312).
- A program always follows the same pattern: open a connection, interact (queries, updates), close the connection (p. 313).
- JDBC uses a driver per DBMS, a `Connection`, `Statement`/`PreparedStatement` with `?` parameters, and a `ResultSet` iterated with `next()` (pp. 331–335).
- Stored procedures (SQL/PSM: persistent stored modules) run inside the DBMS at the server and add IF/WHILE/REPEAT/FOR-cursor constructs to SQL (pp. 335–339).

## Section by section

### 10.1 Overview of Database Programming Techniques and Issues

- Interactive interfaces (e.g. Oracle's SQLPLUS, or running a command file with `@<filename>`) are fine for schema creation and ad hoc queries (p. 311).
- In practice most interactions run through carefully designed and tested application programs, used as canned transactions by end users, including Web interfaces such as e-commerce (p. 311).

### 10.1.1 Approaches to Database Programming

- Embedding database commands in a general-purpose language: statements are marked with a prefix such as `EXEC SQL`; a precompiler/preprocessor extracts them and replaces them with calls to DBMS-generated code (p. 311).
- Using a library of database functions or classes: an API with functions to connect, prepare, execute, loop over results; SQL text is passed as parameters. In OOPLs a class library is used, e.g. JDBC with connection, query and result objects (pp. 311–312).
- Designing a brand-new language: a database programming language built to be compatible with the data model, adding loops and conditionals, e.g. Oracle PL/SQL and SQL/PSM (p. 312).
- The first two are more common since applications are already written in general-purpose languages; the third suits database-intensive applications. Impedance mismatch affects the first two but not the third (p. 312).

### 10.1.2 Impedance Mismatch

- Definition: the problems caused by differences between the database model and the programming language model (p. 312).
- Problem 1: data types differ, so each host language needs a binding mapping SQL attribute types to language types (p. 312).
- Problem 2: query results are sets/multisets of tuples, so a binding maps the result table to program structures, and a cursor or iterator loops over tuples, copying values into program variables (p. 312).
- Less of a problem with a dedicated language (PL/SQL, SQL/PSM) or when Java accesses a Java-compatible object database (p. 313).

### 10.1.3 Typical Sequence of Interaction in Database Programming

- The program often runs on a different machine than the database server (client/server, two- or three-tier) (p. 313).
- Sequence: (1) open a connection (server URL, account name, password); (2) interact by submitting queries, updates and other commands; (3) close the connection (p. 313).
- A program can access several databases; some approaches allow only one active connection at a time, others several simultaneously (p. 313).

### 10.2 Embedded SQL, Dynamic SQL, and SQLJ

- C is used for embedded SQL examples (10.2.1–10.2.3), Java for SQLJ (10.2.4–10.2.5) (p. 314).
- Most SQL statements (definitions, queries, updates, views) can be embedded in a host program (p. 314).

### 10.2.1 Retrieving Single Tuples with Embedded SQL

- SQL statements are prefixed by `EXEC SQL` and terminated by `END-EXEC` or `;` (p. 314).
- Shared variables are declared between `EXEC SQL BEGIN DECLARE SECTION` and `EXEC SQL END DECLARE SECTION`, and prefixed by `:` inside SQL, so they may share names with attributes (pp. 314–315).
- Type bindings: INTEGER, SMALLINT, REAL, DOUBLE map to C `long`, `short`, `float`, `double`; `CHAR[i]`/`VARCHAR[i]` map to `char[i+1]`/`varchar[i+1]` (one extra for the `\0` terminator) (p. 315).
- Connection commands: `CONNECT TO <server name> AS <connection name> AUTHORIZATION <user account name and password>;`, `SET CONNECTION <connection name>;`, `DISCONNECT <connection name>;`. Several connections may exist, only one active (pp. 315–316).
- SQLCODE: 0 = success, > 0 (specifically 100) = no more data, < 0 = error. In Oracle it is `SQLCA.SQLCODE` (requires `EXEC SQL include SQLCA;`) (p. 316).
- SQLSTATE: five-character string; `'00000'` = no error, `'02000'` = no more data. SQLSTATE codes are largely standardized while SQLCODE values are vendor-defined, so SQLSTATE is preferable (p. 316).
- Segment E1: a single-row `SELECT ... INTO :vars`. `INTO` works only if the result is a single record; multiple records cause an error (p. 317).

### 10.2.2 Processing Query Results Using Cursors

- A cursor is a variable referring to a single tuple of a query result that retrieves a collection of tuples; it is basically an iterator (pp. 317–318).
- `DECLARE` associates the cursor with a query; `OPEN` executes it and positions before the first row; each `FETCH ... INTO` moves to the next row and copies values; `CLOSE` ends processing (pp. 317–318).
- End of result: `FETCH` past the last tuple sets SQLCODE > 0 (or SQLSTATE `'02000'`). Many cursors can be open at once (p. 318).
- Updating through a cursor: declare `FOR UPDATE OF <attributes>` (or just `FOR UPDATE` for deletes), then use `WHERE CURRENT OF <cursor>` in the UPDATE/DELETE (p. 319).
- Options: `INSENSITIVE`, `SCROLL`, `WITH HOLD`, `ORDER BY`, `FOR READ ONLY` (default) or `FOR UPDATE [OF ...]`. INSENSITIVE and WITH HOLD concern transaction characteristics (Chapter 20) (pp. 319–320).
- With `SCROLL`, fetch orientation can be NEXT (default), PRIOR, FIRST, LAST, ABSOLUTE i, RELATIVE i (p. 319).

### 10.2.3 Specifying Queries at Runtime Using Dynamic SQL

- Dynamic SQL lets a program execute SQL constructed at runtime, e.g. typed by a user or generated by a Web/mobile interface (p. 320).
- Segment E3: `PREPARE sqlcommand FROM :sqlupdatestring` then `EXECUTE sqlcommand`. No compile-time syntax check is possible (p. 320).
- PREPARE and EXECUTE are separated so a command executed many times is prepared once; `EXECUTE IMMEDIATE` combines them for one-off commands (pp. 320–321).
- Dynamic updates are simple; dynamic retrieval is harder because number and types of result attributes are unknown when writing the program (p. 321).

### 10.2.4 SQLJ: Embedding SQL Commands in Java

- SQLJ is a standard for embedding SQL in Java, developed after JDBC; an SQLJ translator converts SQL into Java executed through JDBC, so a JDBC driver is needed (p. 321).
- Connect with `oracle.getConnection(url, user, password, autoCommit)` returning a `DefaultContext`, then set it as the default context (pp. 321–322).
- Auto-commit roughly means each command is applied to the database after it executes; the alternative is to execute several related commands and commit them together (Chapter 20) (p. 322, footnote 11).
- Errors are signalled by `SQLException`, handled with try/catch, playing the role of SQLCODE/SQLSTATE (p. 322).
- SQL statements are prefixed by `#sql` instead of `EXEC SQL`; `INTO` and `:` host variables work as in embedded SQL (p. 323).

### 10.2.5 Processing Query Results in SQLJ Using Iterators

- An iterator is an object associated with a collection of records in a query result (p. 323).
- Named iterator: lists attribute names and types; names must match the query result attributes. Loop with `while (e.next())`, read `e.ssn` etc., no INTO needed; `e.close()` at the end (pp. 323–325).
- Positional iterator: lists only types, in SELECT order. Use `#sql { FETCH :e INTO ... }` and control the loop with `!e.endFetch()` (p. 325).

### 10.3 Database Programming with Function Calls and Class Libraries: SQL/CLI and JDBC

- Embedded SQL is a static approach; function calls are more dynamic (p. 326).
- No preprocessor is needed, but syntax checks happen at runtime and accessing results may need more complex programming (p. 326).
- SQL/CLI is the standardized version of ODBC. JDBC is a trademark, not an acronym (p. 326).
- Main advantage: easier to access multiple databases, even under different DBMS packages, from one program (p. 326).

### 10.3.1 Database Programming with SQL/CLI Using C as the Host Language

- Library packages from the DBMS vendor must be installed (p. 326).
- Four runtime record types, each accessed through a handle: environment, connection, statement, description (p. 327).
- `SQLAllocHandle(<handle_type>, <handle_1>, <handle_2>)` creates a record: type (`SQL_HANDLE_ENV`, `_DBC`, `_STMT`, `_DESC`), container handle, and the new handle (p. 328).
- Ten steps: include `sqlcli.h`; declare handles and `SQLRETURN` variables (0 = success); allocate environment (container `SQL_NULL_HANDLE`); allocate connection and `SQLConnect`; allocate statement; `SQLPrepare` with `?` parameters (`SQL_NTS` = NULL-terminated string); `SQLBindParameter` per parameter; `SQLExecute`; `SQLBindCol` per result column (bound columns); `SQLFetch` per tuple (pp. 328–330).
- Unbound columns alternative: `SQLGetCol`/`SQLGetData` after `SQLFetch`, useful when the number of columns varies (pp. 329–330, footnotes 15–16).
- CLI2 loops with `while (!ret2)` and repeated `SQLFetch` for a multi-tuple result (p. 330).

### 10.3.2 JDBC: SQL Class Library for Java Programming

- A JDBC driver implements the JDBC classes and function calls for a particular vendor's RDBMS; any RDBMS with a driver is accessible (p. 331).
- One Java program can connect to several data sources, possibly needing drivers from different vendors; the driver manager class tracks drivers (`getDriver`, `registerDriver`, `deregisterDriver`) (p. 331).
- Load a driver with `Class.forName(...)` or on the command line with `-Djdbc.drivers=...` (pp. 331–332).
- Nine programming steps (see Highlights): import `java.sql.*`, load driver, create variables, get `Connection`, create `PreparedStatement`, mark parameters with `?`, bind with `setString`/etc., execute, process `ResultSet` (pp. 332–335).
- Connection properties are mainly transactional (discussed in Chapter 21) (p. 333).
- `Statement` has subclasses `PreparedStatement` and `CallableStatement` (p. 333).
- JDBC does not distinguish single-tuple and multi-tuple results; a single tuple is just a special case (p. 335).

### 10.4 Database Stored Procedures and SQL/PSM

- Stored procedures are program modules stored by the DBMS at the database server; SQL/PSM is the standard's extension of SQL with programming constructs for writing them (p. 335).

### 10.4.1 Database Stored Procedures and Functions

- They execute at the database server rather than the client or middle tier; the SQL standard calls them persistent stored modules (pp. 335–336).
- Useful when several applications need the same program (less duplication, more modularity), to reduce data transfer and communication cost, and to extend views with complex derived data or check constraints beyond assertions and triggers (p. 336).
- Can be written in a general-purpose language (`LANGUAGE ... EXTERNAL NAME ...`) or as plain SQL commands (p. 336).
- Parameters have an SQL type and a mode: IN, OUT or INOUT (p. 337).
- Invoked with `CALL <name>(<argument list>);` from an interactive interface, embedded SQL or SQLJ; from JDBC via a `CallableStatement` (p. 337).

### 10.4.2 SQL/PSM: Extending SQL for Specifying Persistent Stored Modules

- Includes CREATE FUNCTION/PROCEDURE plus branching and looping constructs for procedure bodies (p. 337).
- `IF ... THEN ... ELSEIF ... ELSE ... END IF;` example: `Dept_size` function (p. 338).
- Loops: `WHILE ... DO ... END WHILE;`, `REPEAT ... UNTIL ... END REPEAT;`, and a cursor-based `FOR ... AS ... CURSOR FOR ... DO ... END FOR;`. Loops can be named and exited with `LEAVE <loop name>` (pp. 338–339).

### 10.5 Comparing the Three Approaches

- Embedded SQL: compile-time checks and readability, but inflexible and requires recompilation for any query change (pp. 338–339).
- Function/class library: runtime flexibility, but more complex programming and runtime-only checking (p. 339).
- Database programming language: no impedance mismatch, but a new language to learn and often vendor-specific (p. 339).

### 10.6 Summary

- Recaps embedded SQL with a precompiler, cursors (embedded SQL) and iterators (SQLJ), function-call libraries (SQL/CLI, JDBC with `ResultSet`, `next()`, get/set functions), stored procedures and SQL/PSM, and the comparison (pp. 339–340).
- The chapter is deliberately a comparative overview; each approach in depth would need its own textbook (p. 340).

## Key terms

| Term | Meaning |
|---|---|
| Host language | The general-purpose programming language in which database statements are included (p. 309). |
| Data sublanguage | The database language (SQL) used inside the host program (p. 309). |
| Application program / canned transaction | A designed and tested program through which end users access the database (p. 311). |
| Impedance mismatch | Problems caused by differences between the database model and the programming language model (p. 312). |
| Binding | Mapping of attribute types and query result structures to host language types and structures (p. 312). |
| Embedded SQL | SQL statements embedded in host code, identified by a prefix such as `EXEC SQL` (p. 311). |
| Precompiler (preprocessor) | Tool that extracts embedded SQL statements and replaces them with calls to DBMS-generated code (p. 311). |
| Shared variables | Host variables declared in a DECLARE SECTION and usable in SQL with a `:` prefix (p. 314). |
| SQLCODE | Integer communication variable: 0 success, 100 no more data, < 0 error; vendor-defined codes (p. 316). |
| SQLSTATE | Five-character communication variable; `'00000'` no error, `'02000'` no more data; mostly standardized (p. 316). |
| SQLCA | SQL communication area record (e.g. in Oracle) holding SQLCODE (p. 316). |
| Cursor | Variable referring to one tuple of a multi-tuple query result; used to loop one record at a time (p. 317). |
| FETCH | Moves the cursor to the next (or specified) row and copies its values into host variables (p. 317). |
| WHERE CURRENT OF | Condition in UPDATE/DELETE targeting the cursor's current tuple (p. 319). |
| SCROLL cursor | Cursor allowing fetch orientations NEXT, PRIOR, FIRST, LAST, ABSOLUTE i, RELATIVE i (p. 319). |
| Dynamic SQL | SQL statements constructed and prepared at runtime (PREPARE/EXECUTE, EXECUTE IMMEDIATE) (p. 320). |
| SQLJ | Standard for embedding SQL in Java with `#sql`; translated into JDBC calls (p. 321). |
| Iterator (named / positional) | SQLJ object over a query result; named lists attribute names and types, positional only types (p. 323). |
| Function call / API approach | Accessing the database via a library of functions or classes, passing SQL as parameters (pp. 311–312, 326). |
| SQL/CLI | SQL Call Level Interface, the SQL standard's function library; standardized ODBC (p. 326). |
| ODBC | Open Database Connectivity, a widely used function library similar to SQL/CLI (p. 326). |
| Handle | C pointer to an SQL/CLI environment, connection, statement or description record (p. 328). |
| JDBC | Java class library for SQL database access; a trademark, not an acronym (pp. 326, 331). |
| JDBC driver | Vendor implementation of the JDBC classes and calls for a particular RDBMS (p. 331). |
| Driver manager | JDBC class that keeps track of installed drivers (p. 331). |
| Connection | JDBC object for one data source, created by `DriverManager.getConnection` (p. 333). |
| Statement | Basic JDBC statement class; query string passed at execution time (pp. 333, 335). |
| PreparedStatement | Statement subclass prepared once with `?` parameters, bound via `setXxx` (p. 333). |
| CallableStatement | Statement subclass used to call stored procedures from JDBC (pp. 333, 337). |
| ResultSet | JDBC object holding a query result, iterated by `next()`, read via `getXxx` (p. 334). |
| Stored procedure / persistent stored module | Procedure or function stored and executed by the DBMS at the server (p. 336). |
| SQL/PSM | Part of the SQL standard for persistent stored modules and their procedural constructs (p. 337). |
| Database programming language approach | A language designed to be compatible with the data model, e.g. PL/SQL (p. 312). |

## Highlights — must know

### The three approaches and their trade-offs

| Approach | Examples | Advantages | Disadvantages |
|---|---|---|---|
| Embedded SQL (static) | `EXEC SQL` in C, SQLJ `#sql` in Java | Queries in source code are checked for syntax and validated against the schema at compile time; readable; choosing result variables is simple | No flexibility to change queries at runtime; every query change requires recompilation; impedance mismatch |
| Library of functions/classes (dynamic) | SQL/CLI, ODBC, JDBC | Queries can be generated at runtime; no preprocessor; easy to access multiple databases/DBMSs | More complex programming; no compile-time checking, all checks at runtime; result columns may be unknown in advance; impedance mismatch |
| Database programming language | Oracle PL/SQL, SQL/PSM | No impedance mismatch (same data types as the database) | New language to learn; some are vendor-specific |

(pp. 312, 326, 338–339)

### Impedance mismatch

- Two sides: type mismatch (needs a per-language type binding) and structure mismatch (set of tuples vs. variables, needs a cursor/iterator to loop tuple-at-a-time) (p. 312).

### Typical sequence of interaction

- Connect (URL, account, password) → interact (queries, updates) → disconnect (p. 313).
- Embedded SQL forms: `CONNECT TO ... AS ... AUTHORIZATION ...`, `SET CONNECTION`, `DISCONNECT` (pp. 315–316).

### Embedded SQL with cursors

Program segment E2 (p. 318): give a raise to every employee of a department.

```c
//Program Segment E2:
prompt("Enter the Department Name: ", dname) ;
EXEC SQL
  SELECT Dnumber INTO :dnumber
  FROM DEPARTMENT WHERE Dname = :dname ;
EXEC SQL DECLARE EMP CURSOR FOR
  SELECT Ssn, Fname, Minit, Lname, Salary
  FROM EMPLOYEE WHERE Dno = :dnumber
  FOR UPDATE OF Salary ;
EXEC SQL OPEN EMP ;
EXEC SQL FETCH FROM EMP INTO :ssn, :fname, :minit, :lname, :salary ;
while (SQLCODE == 0) {
  printf("Employee name is:", Fname, Minit, Lname) ;
  prompt("Enter the raise amount: ", raise) ;
  EXEC SQL
    UPDATE EMPLOYEE
    SET Salary = Salary + :raise
    WHERE CURRENT OF EMP ;
  EXEC SQL FETCH FROM EMP INTO :ssn, :fname, :minit, :lname, :salary ;
}
EXEC SQL CLOSE EMP ;
```

- The query runs at `OPEN`, not at `DECLARE` (p. 318).
- General cursor declaration and scrollable fetch (p. 319):

```sql
DECLARE <cursor name> [ INSENSITIVE ] [ SCROLL ] CURSOR
  [ WITH HOLD ] FOR <query specification>
  [ ORDER BY <ordering specification> ]
  [ FOR READ ONLY | FOR UPDATE [ OF <attribute list> ] ] ;

FETCH [ [ <fetch orientation> ] FROM ] <cursor name> INTO <fetch target list> ;
-- <fetch orientation>: NEXT | PRIOR | FIRST | LAST | ABSOLUTE i | RELATIVE i
```

### Dynamic SQL

Program segment E3 (p. 320):

```c
EXEC SQL BEGIN DECLARE SECTION ;
varchar sqlupdatestring [256] ;
EXEC SQL END DECLARE SECTION ;
...
prompt("Enter the Update Command: ", sqlupdatestring) ;
EXEC SQL PREPARE sqlcommand FROM :sqlupdatestring ;
EXEC SQL EXECUTE sqlcommand ;
/* one-off alternative: EXEC SQL EXECUTE IMMEDIATE :sqlupdatestring ; */
```

### JDBC programming steps

Steps (pp. 332–335): (1) import `java.sql.*`; (2) load the driver; (3) create variables; (4) create the `Connection` with `DriverManager.getConnection`; (5) create a `PreparedStatement`; (6) mark parameters with `?`; (7) bind parameters with `setString`, `setInteger`, `setDouble`, ... (clear first with `clearParameters()`); (8) execute: `executeQuery` returns a `ResultSet`, `executeUpdate` returns the number of affected tuples, `execute` is generic; (9) iterate the `ResultSet` with `next()` and read columns with `getString`, `getDouble`, ... by position or by name.

Program JDBC1 (p. 332). The book's segments are illustrative; `readentry` and `system.out.printline` are printed as in the book.

```java
//Program JDBC1:
import java.io.* ;
import java.sql.* ;
...
class getEmpInfo {
  public static void main (String args []) throws SQLException, IOException {
    try { Class.forName("oracle.jdbc.driver.OracleDriver") ;
    } catch (ClassNotFoundException x) {
      System.out.println ("Driver could not be loaded") ;
    }
    String dbacct, passwrd, ssn, lname ;
    Double salary ;
    dbacct = readentry("Enter database account:") ;
    passwrd = readentry("Enter password:") ;
    Connection conn = DriverManager.getConnection
        ("jdbc:oracle:oci8:" + dbacct + "/" + passwrd) ;
    String stmt1 = "select Lname, Salary from EMPLOYEE where Ssn = ?" ;
    PreparedStatement p = conn.prepareStatement(stmt1) ;
    ssn = readentry("Enter a Social Security Number: ") ;
    p.clearParameters() ;
    p.setString(1, ssn) ;
    ResultSet r = p.executeQuery() ;
    while (r.next()) {
      lname = r.getString(1) ;
      salary = r.getDouble(2) ;
      system.out.printline(lname + salary) ;
    }
  }
}
```

- URL form: `jdbc:oracle:<driverType>:<dbaccount>/<password>`, or `getConnection(url, dbaccount, password)` (p. 333).
- Use `PreparedStatement` when a query is executed multiple times: it is prepared, checked and compiled only once (p. 333).

Program segment JDBC2 (p. 334): a plain `Statement`, query string passed at execution, preferred for one-off queries as it is simpler to program (p. 335).

```java
//Program Segment JDBC2 (core part):
dno = readentry("Enter a Department Number: ") ;
String q = "select Lname, Salary from EMPLOYEE where Dno = " + dno.tostring() ;
Statement s = conn.createStatement() ;
ResultSet r = s.executeQuery(q) ;
while (r.next()) {
  lname = r.getString(1) ;
  salary = r.getDouble(2) ;
  system.out.printline(lname + salary) ;
}
```

### Stored procedures and SQL/PSM

General forms (pp. 336–337):

```sql
CREATE PROCEDURE <procedure name> (<parameters>)
  <local declarations>
  <procedure body> ;

CREATE FUNCTION <function name> (<parameters>)
  RETURNS <return type>
  <local declarations>
  <function body> ;

CREATE PROCEDURE <procedure name> (<parameters>)
  LANGUAGE <programming language name>
  EXTERNAL NAME <file path name> ;

CALL <procedure or function name> (<argument list>) ;
```

Function PSM1 (p. 338):

```sql
CREATE FUNCTION Dept_size(IN deptno INTEGER)
RETURNS VARCHAR [7]
DECLARE No_of_emps INTEGER ;
SELECT COUNT(*) INTO No_of_emps
FROM EMPLOYEE WHERE Dno = deptno ;
IF No_of_emps > 100 THEN RETURN "HUGE"
  ELSEIF No_of_emps > 25 THEN RETURN "LARGE"
  ELSEIF No_of_emps > 10 THEN RETURN "MEDIUM"
  ELSE RETURN "SMALL"
END IF ;
```

Loop constructs (pp. 338–339):

```sql
WHILE <condition> DO <statement list> END WHILE ;
REPEAT <statement list> UNTIL <condition> END REPEAT ;
FOR <loop name> AS <cursor name> CURSOR FOR <query> DO
  <statement list>
END FOR ;
-- LEAVE <loop name> breaks out of a named loop
```

### Transaction-related hooks in the chapter

- SQLJ `getConnection(..., autoCommit)`: with auto-commit each command is applied after it executes; otherwise several related commands are committed together (p. 322).
- JDBC connection properties are mainly transactional; cursor options INSENSITIVE and WITH HOLD are transaction characteristics. Details are deferred to Chapters 20–21 (pp. 320, 333).

## Illustrations

Client program and DBMS interaction sequence (p. 313):

```
  Application program (client / middle tier)            Database server (DBMS)
  -----------------------------------------            ----------------------
  1. open connection  (URL, account, password) ----->  authenticate, create session
                                               <-----  connection handle / object
  2. interact:
       prepare / send query or update         ----->  parse, check, execute
       bind parameters (?), execute
                                               <-----  status (SQLCODE/SQLSTATE,
                                                        exception, row count)
       loop: fetch next tuple                 ----->
                                               <-----  one tuple -> program variables
       ... more queries / updates ...
  3. close connection (DISCONNECT / close)    ----->  release session
```

How a cursor walks over a query result (pp. 317–319):

```
  DECLARE EMP CURSOR FOR SELECT ... ;   -- query only associated, not run
  OPEN EMP ;                            -- query executed, cursor before row 1

        result of query
        +-------------------------+
   ->   |   (before first row)    |   <- position after OPEN
        +-------------------------+
        | row 1                   |   <- FETCH #1  (SQLCODE = 0)
        | row 2                   |   <- FETCH #2  (SQLCODE = 0)
        | ...                     |      UPDATE ... WHERE CURRENT OF EMP
        | row n                   |   <- FETCH #n  (SQLCODE = 0)
        +-------------------------+
        (past last row)               <- FETCH #n+1 (SQLCODE = 100 / SQLSTATE '02000')
  CLOSE EMP ;

  With SCROLL: FETCH PRIOR | FIRST | LAST | ABSOLUTE i | RELATIVE i
  JDBC equivalent: r starts before first row; r.next() advances; loop ends when it fails
```

## Common pitfalls

- Using `SELECT ... INTO` for a query that can return more than one row: it only works for single-record results, otherwise an error is generated; use a cursor/iterator (p. 317).
- Forgetting `FOR UPDATE OF <attributes>` (or `FOR UPDATE` for deletes) on a cursor whose current row will be modified via `WHERE CURRENT OF` (p. 319).
- Relying on vendor-specific SQLCODE values instead of the standardized SQLSTATE, making error handling DBMS-dependent (p. 316).
- Expecting compile-time error detection with dynamic SQL or function-call APIs: syntax and validation errors only appear at runtime, so the program must check for them (pp. 320, 326, 339).
- Using the wrong `setXxx`/`getXxx` for the parameter or column type, or miscounting `?` positions (they are numbered 1, 2, ..., n by order of appearance) (pp. 333, 335).
- Re-creating a plain `Statement` for a query run many times instead of a `PreparedStatement` that is prepared and compiled once (p. 333).

## Self-check

1. Name the three approaches to database programming and one disadvantage of each.
2. What are the two aspects of impedance mismatch, and which approach avoids it?
3. What do SQLCODE = 100 and SQLSTATE `'02000'` mean, and why prefer SQLSTATE?
4. At which cursor command is the query actually executed, and where is the cursor positioned afterwards?
5. What must be added to a cursor declaration and to the UPDATE statement to update the current row?
6. Why separate PREPARE and EXECUTE in dynamic SQL?
7. In JDBC, what is the difference between `executeQuery` and `executeUpdate`, and when should `PreparedStatement` be used?
8. What are the three SQL/PSM parameter modes, and how is a stored procedure invoked from JDBC?

<details><summary>Answers</summary>

1. Embedded SQL: queries cannot change at runtime and need recompilation. Function/class library: more complex programming and no compile-time checking. Database programming language: a new, possibly vendor-specific language to learn (p. 339).
2. Different data types between language and database, and set-of-tuples results vs. individual program variables (needs a cursor/iterator). The database programming language approach avoids it (pp. 312–313).
3. No more data (records) in the query result. SQLSTATE codes are largely standardized across vendors, SQLCODE values are vendor-defined (p. 316).
4. At `OPEN`; the cursor is positioned before the first row (pp. 317–318).
5. `FOR UPDATE OF <attribute list>` in the declaration and `WHERE CURRENT OF <cursor name>` in the UPDATE (p. 319).
6. A command executed several times only needs to be prepared (checked and compiled) once; errors can also be caught after PREPARE. `EXECUTE IMMEDIATE` combines both for one-off use (pp. 320–321).
7. `executeQuery` is for retrievals and returns a `ResultSet`; `executeUpdate` is for insert/delete/update and returns the number of affected tuples. Use `PreparedStatement` when a query is executed multiple times (pp. 333–334).
8. IN, OUT, INOUT. Use the SQL `CALL` statement assigned to a `CallableStatement` object (p. 337).

</details>
