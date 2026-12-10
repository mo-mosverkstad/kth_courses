# Chapter 5 — Advanced SQL

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part One: Relational Languages · pp. 183–238
> **IV1351 relevance:** **Supporting.** Section 5.1 (JDBC) is the direct reference for Project 3; functions, procedures and triggers are course background.
> **Main course book:** Elmasri & Navathe [Ch 10](../course_book/ch10-sql-programming-techniques.md) (embedded SQL, JDBC, SQLJ, stored procedures), [Ch 26](../course_book/ch26-enhanced-data-models.md) (active databases and triggers) and [Ch 29](../course_book/ch29-data-warehousing-and-olap.md) (OLAP, cube, roll-up).

## At a glance

- A database programmer needs a general-purpose language for two reasons: some queries cannot be expressed in SQL, and nondeclarative actions (printing reports, talking to the user, driving a GUI) cannot be done from SQL (p. 183).
- There are two ways in. **Dynamic SQL** builds queries as strings at run time and submits them through an API: JDBC for Java, ODBC for C and others, the Python DB API. **Embedded SQL** marks SQL statements in the source and has a **preprocessor** translate them into function calls at compile time (pp. 183–184).
- **JDBC**: open a `Connection`, create a `Statement`, use `executeQuery` or `executeUpdate`, iterate a `ResultSet` with `next()` and `get…` methods, and close everything with try-with-resources. **Prepared statements** with `?` parameters are the only safe way to pass user input. String concatenation invites **SQL injection** (pp. 184–190).
- **Functions and procedures** keep business logic in the database. SQL's procedural part, **PSM**, has variables, `begin … end`, loops, conditionals and exception handlers. Vendors use their own dialects (PL/SQL, Transact-SQL, PL/pgSQL). Routines can also be written in an external language such as Java or C (pp. 198–206).
- **Triggers** are event–condition–action rules (`before`/`after`, `for each row`/`for each statement`, `referencing old/new row`, `when`). The book also says when **not** to use them: cascades, materialized views and replication have built-in support, and triggers can chain or re-fire on restore (pp. 206–213).
- **Recursive queries.** Transitive closure can be written as an iterative function or with `with recursive`. The meaning is the **fixed point**, and the recursive part must be **monotonic**, so no aggregation, `not exists` or `except` over the recursive view (pp. 213–218).
- **Advanced aggregation**: ranking (`rank`, `dense_rank`, `percent_rank`, `cume_dist`, `row_number`, `ntile`) with `partition by` and `nulls first/last`; windows (`rows`/`range`, `preceding`/`following`); `pivot`; and `rollup`, `cube`, `grouping sets` and `grouping()` (pp. 219–231).

## Section by section

### Chapter introduction

- Chapters 3 and 4 covered the basic structure of SQL. This chapter covers access from a general-purpose language; procedural code inside the database, either as SQL extensions or as external-language functions; triggers that fire on insert, delete or update; recursive queries; and advanced aggregation (p. 183).

### 5.1 Accessing SQL from a Programming Language

- SQL is a powerful declarative language, and writing a query in SQL is usually much easier than coding it in a general-purpose language. A programming language is still needed (p. 183):
  1. **Not all queries can be expressed in SQL**, which lacks the full expressive power of C, Java or Python. Such queries embed SQL in a more powerful language.
  2. **Nondeclarative actions**, such as printing a report, interacting with a user or sending results to a GUI, cannot be done from SQL. Applications have several components, and querying or updating is only one of them.
- **The two approaches** (pp. 183–184):
  1. **Dynamic SQL.** The program connects to a database server through a collection of functions or methods, **builds an SQL query as a character string at run time**, submits it, and retrieves the result into program variables **a tuple at a time**. The standards covered are **JDBC** (Java) and **ODBC** (originally C, later C++, C#, Ruby, Go, PHP, Visual Basic), plus the **Python Database API**. **ADO.NET** (Visual Basic .NET, C#) is similar to JDBC at a high level and is not covered further.
  2. **Embedded SQL.** SQL statements are identified **at compile time by a preprocessor**, which turns them into function calls. At run time those calls use an API with dynamic-SQL facilities that may be database-specific (Section 5.1.4).
- **The mismatch.** SQL works on relations and returns relations. Programming languages work on one variable at a time, and a variable corresponds roughly to one attribute value of one tuple. So there must be a mechanism that returns query results in a form the program can handle (p. 184).
- The examples assume a database **server**. Note 5.1 covers the alternative, an **embedded database** (p. 184).

**5.1.1 JDBC**

- The **JDBC** standard defines an API that Java programs use to connect to database servers. The name was once short for "Java Database Connectivity", but the full form is no longer used (p. 184). Programs import `java.sql.*` (p. 185).

The book's example (Figure 5.1, p. 185):

```java
public static void JDBCexample(String userid, String passwd)
{
    try (
        Connection conn = DriverManager.getConnection(
                "jdbc:oracle:thin:@db.yale.edu:1521:univdb",
                userid, passwd);
        Statement stmt = conn.createStatement();
    ) {
        try {
            stmt.executeUpdate(
                "insert into instructor values('77987','Kim','Physics',98000)");
        }
        catch (SQLException sqle) {
            System.out.println("Could not insert tuple. " + sqle);
        }
        ResultSet rset = stmt.executeQuery(
                "select dept_name, avg (salary) " +
                " from instructor " +
                " group by dept_name");
        while (rset.next()) {
            System.out.println(rset.getString("dept_name") + " " +
                               rset.getFloat(2));
        }
    }
    catch (Exception sqle)
    {
        System.out.println("Exception : " + sqle);
    }
}
```

**5.1.1.1 Connecting to the Database**

- The first step is to open a connection, which selects the database to use. Only then can SQL statements run (p. 185).
- `DriverManager.getConnection()` takes three parameters (p. 186). Footnote 1: several overloads exist, and this is the most common one.
  1. **A URL string**: the machine where the server runs (`db.yale.edu`), the protocol (`jdbc:oracle:thin:`), the port, and the specific database (`univdb`). The prose says the port is 2000, but the URL in Figure 5.1 has 1521, so the text and figure disagree. **JDBC specifies only the API, not the communication protocol.** A driver may support several protocols, and one supported by both driver and database must be chosen. The details are vendor-specific.
  2. **A database user identifier** (string).
  3. **A password** (string). Writing the password into the Java code is a **security risk** if an unauthorized person can read the code.
- Every major vendor supplies a **JDBC driver**, which must be loaded dynamically **before** connecting. If the driver is on the classpath, `getConnection()` finds it. Footnote 2: before version 4 this was done by hand with `Class.forName(...)`. The driver translates product-independent JDBC calls into product-specific ones. The wire protocol is not defined by JDBC. `jdbc:oracle:thin:` names one Oracle protocol, and the MySQL equivalent is `jdbc:mysql:` (p. 186).

**5.1.1.2 Shipping SQL Statements to the Database System**

- A **`Statement`** object is **not the SQL statement itself**. It is an object whose methods ship an SQL statement, given as an argument, for execution (pp. 186–187).
- **`executeQuery()`** is for queries that return a result set. **`executeUpdate()`** is for non-queries (update, insert, delete, create table). It **returns an integer, the number of tuples inserted, updated or deleted, and zero for DDL** (p. 187).

**5.1.1.3 Exceptions and Resource Management**

- Any SQL method may throw an exception, so calls go in `try { … } catch { … }`. It can help to distinguish **`SQLException`** from a general **`Exception`** such as a null-pointer or array-index exception. Figure 5.1 shows both (p. 187).
- Connections, statements and other JDBC objects consume system resources and **must be closed**. Otherwise the database's resource pools may be exhausted, leaving the system inaccessible until a time-out (p. 187).
- Explicit `close()` calls fail if an exception skips them. The **preferred approach is try-with-resources**: resources opened in the parentheses of `try (…)` are **closed automatically** at the end of the block. Closing a statement also closes the objects opened for it, such as its `ResultSet`. Footnote 3: try-with-resources arrived in Java 7. `conn.close()` and `stmt.close()` would also work but are not needed here (p. 187).

**5.1.1.4 Retrieving the Result of a Query**

- `executeQuery()` puts the result into a **`ResultSet`**, which is fetched **one tuple at a time** (pp. 187–188).
- **`next()`** tests whether at least one unfetched tuple remains and, if so, fetches it. It returns a Boolean saying whether it fetched one (p. 188).
- Attributes are read with **`get…`** methods. **`getString()` can retrieve any basic SQL type** by converting it to a Java `String`. More restrictive methods such as `getFloat()` exist too. The argument is either an **attribute name** (`"dept_name"`) or a **1-based position** (`2`) (p. 188).

**5.1.1.5 Prepared Statements**

- In a **prepared statement** some values are replaced by **`?`**, to be supplied later. The database **compiles the query when it is prepared**, and each execution with new values **reuses the compiled form** (p. 188).
- `conn.prepareStatement(...)` returns a `PreparedStatement`. Some drivers send the query for compilation at this point and others do not. **No SQL has run yet.** Before calling `executeQuery()` or `executeUpdate()`, the parameters are set with `setString()`, `setInt()`, and so on. **The first argument is the parameter position, starting at 1**, unlike most Java constructs. The second is the value (p. 188).

```java
PreparedStatement pStmt = conn.prepareStatement(
        "insert into instructor values(?,?,?,?)");
pStmt.setString(1, "88877");
pStmt.setString(2, "Perry");
pStmt.setString(3, "Finance");
pStmt.setInt(4, 125000);
pStmt.executeUpdate();
pStmt.setString(1, "88878");
pStmt.executeUpdate();
```

  (Figure 5.2, p. 189.) **Parameter assignments stay in place until reassigned**, so the second `executeUpdate()` inserts `("88878", "Perry", "Finance", 125000)` (p. 188).
- Prepared statements are more efficient when one query runs many times with different values. The **more significant advantage** is this: they are **the preferred method whenever a user-entered value is used, even if the query runs only once** (p. 188).
- **Syntax breakage.** Building the statement by concatenation,

```java
"insert into instructor values(' " + ID + " ', ' " + name + " ', " +
    " '" + dept_name + " ', " + salary + ")"
```

  produces invalid SQL if the user types a single quote, as in "O'Henry". `setString()` inserts the needed escape characters automatically (p. 189).
- **SQL injection.** Given

```java
"select * from instructor where name = '" + name + "'"
```

  and the input `X' or 'Y' = 'Y`, the query becomes

```sql
select * from instructor where name = 'X' or 'Y' = 'Y'
```

  whose `where` clause is **always true**, so the whole `instructor` relation is returned (pp. 189–190).
- More clever attackers can extract credentials such as passwords, or use injection against `update` statements to change stored values. **Real attacks on financial sites have stolen large amounts of money this way** (p. 190).
- With a prepared statement the input is escaped, giving `… where name = 'X\' or \'Y\' = \'Y'`, which is harmless and **returns the empty relation** (p. 190).
- **The rule, in the book's italics:** *programmers must pass user-input strings to the database only through parameters of prepared statements; creating SQL queries by concatenating strings with user-input values is an extremely serious security risk and should never be done in any program* (p. 190).
- **Multiple statements per call.** Some systems let one JDBC execute run several statements separated by `;`. Some drivers turn this off by default, because an input such as `X'; drop table instructor; --` would then run a `drop table` **with the privileges of the JDBC connection's user ID**. Some databases still allow it, which is one more reason to use prepared statements correctly (p. 190).

**5.1.1.6 Callable Statements**

- **`CallableStatement`** invokes SQL stored procedures and functions (Section 5.2). It plays the same role for routines as `prepareStatement` does for queries (pp. 190–191):

```java
CallableStatement cStmt1 = conn.prepareCall("{? = call some_function(?)}");
CallableStatement cStmt2 = conn.prepareCall("{call some_procedure(?,?)}");
```

- The types of function return values and procedure `out` parameters must be registered with **`registerOutParameter()`**. They are then read with `get…` methods as for result sets (p. 191).

**5.1.1.7 Metadata Features**

- A Java program has no declarations for the data in the database, since those are in the DDL. It can **hard-code schema assumptions** or **discover the schema at run time**. The second is usually preferable, because it makes the program more robust to schema changes (p. 191).
- **`ResultSetMetaData`**, from `rs.getMetaData()`, describes a result. It has the column count, each column's name and its type, so a query can be run without prior knowledge of the result schema (p. 191):

```java
ResultSetMetaData rsmd = rs.getMetaData();
for (int i = 1; i <= rsmd.getColumnCount(); i++) {
    System.out.println(rsmd.getColumnName(i));
    System.out.println(rsmd.getColumnTypeName(i));
}
```

  `getColumnCount()` returns the **arity** of the result. Columns are numbered **from 1**, as is conventional in JDBC (p. 191).
- **`DatabaseMetaData`**, from `conn.getMetaData()`, describes the **database and the database system**. It has a very large number of methods: product name and version, supported features, and information about the database itself (p. 191).

```java
DatabaseMetaData dbmd = conn.getMetaData();
ResultSet rs = dbmd.getColumns(null, "univdb", "department", "%");
    // Arguments: Catalog, Schema-pattern, Table-pattern, Column-pattern
    // Returns: one row per column, with attributes such as COLUMN_NAME, TYPE_NAME
while (rs.next()) {
    System.out.println(rs.getString("COLUMN_NAME"),
                       rs.getString("TYPE_NAME"));
}
```

  (Figure 5.3, p. 192.) The figure's `println` has two arguments and is missing a closing parenthesis as printed, so it is illustrative rather than compilable Java.
- `getColumns()` takes a catalog (`null` means ignore it), then schema, table and column **patterns** using SQL's `%` and `_`. `"%"` matches all names (p. 192).
- `getTables()` lists tables. Its first three parameters are the same, and the fourth restricts table types: `null` returns all tables **including system internal tables**, or it can be limited to user-created tables (p. 192).
- Other methods cover **primary keys** (`getPrimaryKeys()`), **foreign-key references** (`getCrossReference()`), authorizations, and limits such as the maximum number of connections (p. 192).
- Uses include a generic **database browser**, code that displays the rows of any relation regardless of schema, and code that runs any query string and prints the result as a formatted table (pp. 192–193).

**5.1.1.8 Other Features**

- **Updatable result sets** can be created from a query that is a selection and/or projection on one relation. Updating a tuple in the result set updates the corresponding database tuple (pp. 192–193).
- **Transactions.** By default each SQL statement is its own transaction and is committed automatically. **`conn.setAutoCommit(false)`** turns this off, after which transactions must end with **`conn.commit()`** or **`conn.rollback()`**. `conn.setAutoCommit(true)` turns it back on (p. 193).
- **Large objects.** `ResultSet.getBlob()` and `getClob()` return `Blob` and `Clob` objects that hold **locators** (logical pointers), not the whole object. They are read like a file or stream with `getBytes()` and `getSubString()`. To store one, `PreparedStatement.setBlob(int parameterIndex, InputStream inputStream)` links a `blob` column to an input stream, read when the statement executes. `setClob()` takes a character stream (p. 193).
- **Row sets** collect result sets so they can be shipped to other applications. They can be scanned backward and forward and modified (p. 193).

**5.1.2 Database Access from Python**

```python
import psycopg2

def PythonDatabaseExample(userid, passwd)
    try:
        conn = psycopg2.connect( host="db.yale.edu", port=5432,
                    dbname="univdb", user=userid, password=passwd)
        cur = conn.cursor()
        try:
            cur.execute("insert into instructor values(%s, %s, %s, %s)",
                        ("77987","Kim","Physics",98000))
            conn.commit();
        except Exception as sqle:
            print("Could not insert tuple. ", sqle)
            conn.rollback()
        cur.execute( ("select dept_name, avg (salary) "
                      " from instructor group by dept_name"))
        for dept in cur:
            print dept[0], dept[1]
    except Exception as sqle:
        print("Exception : ", sqle)
```

  (Figure 5.4, p. 194.) Reproduced as printed, so it mixes Python 2 and 3 (`print dept[0], dept[1]`) and the `def` line has no trailing colon.
- Parameters are marked **`%s`** and the values are passed as a tuple. This is the **Python equivalent of a prepared statement**. **Updates are not committed automatically**, so `commit()` must be called (p. 193).
- Drivers are usually database-specific: `psycopg2` for PostgreSQL, `MySQLdb` for MySQL, `cx_Oracle` for Oracle. **`pyodbc`** connects to most ODBC-capable databases. Unlike JDBC, the API **differs slightly between drivers**, especially in the parameters of `connect()` (p. 194).

**5.1.3 ODBC**

- The **Open Database Connectivity (ODBC)** standard defines an API to connect, send queries and updates, and get results. GUIs, statistics packages and spreadsheets use the same API against any ODBC-capable server. Each database supplies a library that is **linked with the client program** (p. 194).
- Figure 5.5 (p. 195), C code:
  1. allocate an SQL environment (`SQLAllocEnv`, type `HENV`);
  2. allocate a connection handle (`SQLAllocConnect`, `HDBC`);
  3. `SQLConnect(conn, "db.yale.edu", SQL_NTS, "avi", SQL_NTS, "avipasswd", SQL_NTS)`, where **`SQL_NTS`** means the previous argument is a null-terminated string;
  4. `SQLAllocStmt`, then `SQLExecDirect(stmt, sqlquery, SQL_NTS)`;
  5. **`SQLBindCol`** binds C variables to result attributes;
  6. loop on `SQLFetch(stmt) == SQL_SUCCESS`;
  7. `SQLFreeStmt(stmt, SQL_DROP)`, `SQLDisconnect`, `SQLFreeConnect`, `SQLFreeEnv`.
- `SQLBindCol` arguments (p. 196):
  - the position of the attribute in the result;
  - the type conversion from SQL to C (`SQL_C_CHAR`, `SQL_C_FLOAT`);
  - the address of the variable;
  - for variable-length types, the maximum length and a location for the actual length.
  **A negative returned length means the value is null.** For fixed-length types the maximum length is ignored, and a negative length still means null.
- Good style checks the result of **every** call. The example omits most checks for brevity (p. 196).
- **Prepared statements** exist too: `insert into department values(?,?,?)` is compiled at the database and executed repeatedly with values supplied for the placeholders (p. 196).
- Other functions find all relations in the database and the names and types of result or relation columns (p. 196).
- **Transactions.** Autocommit is the default. `SQLSetConnectOption(conn, SQL_AUTOCOMMIT, 0)` turns it off, and then `SQLTransact(conn, SQL_COMMIT)` or `SQLTransact(conn, SQL_ROLLBACK)` ends the transaction (p. 196).
- **Conformance levels** (pp. 196–197):
  - **core**;
  - **level 1**: catalog information, such as which relations exist and their attribute types;
  - **level 2**: arrays of parameter values, and more detailed catalog information.
- The SQL standard defines a **call level interface (CLI)** similar to ODBC (p. 197).

**5.1.4 Embedded SQL**

- The standard defines embeddings of SQL in C, C++, Cobol, Pascal, Java, PL/I and Fortran. The language that contains the SQL is the **host language**, and the SQL structures allowed in it form **embedded SQL** (p. 197).
- An embedded-SQL program must go through a **special preprocessor before compilation**. The preprocessor replaces embedded SQL requests with host-language declarations and procedure calls, and the result is compiled normally. **This is the main distinction from JDBC and ODBC** (p. 197).

```
EXEC SQL <embedded SQL statement>;
```

- The program must first **connect**. Host variables used inside SQL are **prefixed with a colon (`:`)** to distinguish them from SQL variables (p. 197).
- To iterate over a result, declare a **cursor**, open it, and issue `fetch` commands in a host-language loop to get consecutive rows into host variables. A cursor on a relation, optionally with `where`, can also be used to **update the current row** (p. 197).
- Exact syntax depends on the host language (p. 197).
- **Trade-offs** (pp. 197–198):
  - In JDBC, SQL is interpreted **at run time**, even when prepared. Embedded SQL can catch some SQL errors, including **data-type errors, at preprocessing time**, and its queries are **easier to read** than dynamic-SQL strings.
  - However, the preprocessor generates new host code, which **complicates debugging**, and its markers **may clash with syntax added in later host-language versions**.
  - **As a result most current systems use dynamic SQL.** An exception is Microsoft **LINQ** (Language Integrated Query), which **extends the host language** with queries instead of preprocessing.

**Note 5.1 — Embedded databases** (p. 198)

- JDBC and ODBC assume a running server. Some applications keep a database **entirely within the application**, used only internally and accessible only through it. **Embedded database** packages for this include Java DB, SQLite, HSQLDB and H2 (the H2 name is garbled in the extraction), and there is an embedded MySQL.
- They lack many server features but suit applications that want database abstractions without very large databases or large-scale transaction processing.
- **Do not confuse embedded databases with embedded SQL.** Embedded SQL connects to a database running on a server.

### 5.2 Functions and Procedures

- Developers can write their own functions and procedures, **store them in the database**, and invoke them from SQL. Functions are especially useful with **specialized types**: a map database's line-segment type can have an overlap test, and an image type a similarity comparison (p. 198).
- They let **business logic** live in the database. Examples are rules on how many courses a student can take in a semester, the minimum teaching load of a full-time instructor, or the maximum number of majors (p. 198).
- **Advantages of stored procedures** (pp. 198–199):
  - multiple applications can use them;
  - there is a **single point of change** when the rules change;
  - application code calls the procedures instead of updating relations directly.
- Functions, procedures and methods can be written in **SQL's procedural component** or in an **external language** such as Java, C or C++ (Section 5.2.3) (p. 199).
- The standard syntax shown is **not what most databases implement**. Oracle (PL/SQL), SQL Server (Transact-SQL) and PostgreSQL (PL/pgSQL) all differ, but the concepts carry over (p. 199).

**5.2.1 Declaring and Invoking SQL Functions and Procedures**

```sql
create function dept_count(dept_name varchar(20))
    returns integer
    begin
    declare d_count integer;
        select count(*) into d_count
        from instructor
        where instructor.dept_name = dept_name
    return d_count;
    end
```

  (Figure 5.6, p. 199.) Footnote 4: while developing, write **`create or replace`** so the function is easy to modify.

```sql
select dept_name, budget
from department
where dept_count(dept_name) > 12;
```

- **Performance warning:** many systems have shown **performance problems when complex user-defined functions are invoked on a large number of tuples** within a query (p. 200).
- **Table functions** return tables (Figure 5.7, p. 200):

```sql
create function instructor_of (dept_name varchar(20))
    returns table (
        ID        varchar(5),
        name      varchar(20),
        dept_name varchar(20),
        salary    numeric(8,2))
    return table
        (select ID, name, dept_name, salary
         from instructor
         where instructor.dept_name = instructor_of.dept_name);

select *
from table(instructor_of('Finance'));
```

  The parameter is referenced by **prefixing it with the function name** (`instructor_of.dept_name`). Table functions can be thought of as **parameterized views** (p. 200).
- **Procedures** have `in` and `out` parameters (pp. 200–201):

```sql
create procedure dept_count_proc(in dept_name varchar(20),
                                 out d_count integer)
    begin
        select count(*) into d_count
        from instructor
        where instructor.dept_name = dept_count_proc.dept_name
    end

declare d_count integer;
call dept_count_proc('Physics', d_count);
```

  `in` parameters are expected to have values assigned. `out` parameters are set by the procedure to return results. Procedures are invoked with **`call`** from an SQL procedure or embedded SQL, and from dynamic SQL as in the JDBC syntax of 5.1.1 (p. 201).
- **Overloading** (p. 201):
  - **procedures**: several may share a name if they have **different numbers of arguments**. The name plus the argument count identifies the procedure;
  - **functions**: several may share a name if they differ in the number of arguments, **or**, with the same number, in the **type of at least one argument**.

**5.2.2 Language Constructs for Procedures and Functions**

- These constructs give SQL almost all the power of a general-purpose language. The part of the standard covering them is the **Persistent Storage Module (PSM)** (p. 201).
- Variables are declared with **`declare`** (any SQL type) and assigned with **`set`** (p. 201).
- A **compound statement** is `begin … end`, which may contain several statements and local declarations. **`begin atomic … end`** runs the contained statements **as a single transaction** (p. 201).

```sql
while boolean_expression do
    sequence_of_statements;
end while

repeat
    sequence_of_statements;
until boolean_expression
end repeat
```

- A **`for`** loop iterates over all results of a query, fetching one row at a time into the loop variable (p. 202):

```sql
declare n integer default 0;
for r as
        select budget from department
        where dept_name = 'Music'
do
    set n = n - r.budget
end for
```

  **`leave`** exits the loop. **`iterate`** starts on the next tuple from the top of the loop, skipping the remaining statements (p. 202).

```sql
if boolean_expression
    then statement_or_compound_statement
elseif boolean_expression
    then statement_or_compound_statement
else statement_or_compound_statement
end if
```

- There is also a `case` **statement**, like C's, in addition to the `case` **expression** of Chapter 3 (p. 202).
- **`registerStudent`** (Figure 5.8, pp. 202–203) registers a student in a section only if enrolment is below the classroom capacity. It returns **≥ 0 for success and a negative value for an error**, with the reason in an `out` parameter:

```sql
-- Registers a student after ensuring classroom capacity is not exceeded
-- Returns 0 on success, and -1 if capacity is exceeded.
create function registerStudent(
        in s_id varchar(5),
        in s_courseid varchar(8),
        in s_secid varchar(8),
        in s_semester varchar(6),
        in s_year numeric(4,0),
        out errorMsg varchar(100)
    returns integer
    begin
        declare currEnrol int;
        select count(*) into currEnrol
            from takes
            where course_id = s_courseid and sec_id = s_secid
              and semester = s_semester and year = s_year;
        declare limit int;
        select capacity into limit
            from classroom natural join section
            where course_id = s_courseid and sec_id = s_secid
              and semester = s_semester and year = s_year;
        if (currEnrol < limit)
            begin
                insert into takes values
                    (s_id, s_courseid, s_secid, s_semester, s_year, null);
                return(0);
            end
        -- Otherwise, section capacity limit already reached
        set errorMsg = 'Enrollment limit reached for course ' || s_courseid
            || ' section ' || s_secid;
        return(-1);
    end;
```

  As printed, the parameter list is missing its closing `)` before `returns`.
- **Exception handling** (p. 202):

```sql
declare out_of_classroom_seats condition
declare exit handler for out_of_classroom_seats
begin
    sequence_of_statements
end
```

  The statements can raise the condition with **`signal out_of_classroom_seats`**. An **`exit`** handler leaves the enclosing `begin … end`. A **`continue`** handler resumes at the statement after the one that raised it. Predefined conditions include **`sqlexception`**, **`sqlwarning`** and **`not found`** (p. 202).

**Note 5.2 — Nonstandard syntax for procedures and functions** (p. 204)

- Most databases do not follow the standard strictly. They supported procedures before the syntax was standardized and kept their original syntax. Oracle PL/SQL version of `dept_count`:

```sql
create function dept_count (dname in instructor.dept_name%type) return integer
as
    d_count integer;
begin
    select count(*) into d_count
    from instructor
    where instructor.dept_name = dname;
    return d_count;
end;
```

- PL/SQL can give a parameter **the type of a relation attribute with the `%type` suffix**. It does **not directly support returning a table**, although a table type can be used indirectly. **Nonstandard syntax is an impediment to porting** an application to another database.

**5.2.3 External Language Routines**

- Procedural SQL extensions are not supported in a standard way, and even basic features differ, so programmers learn a new language per product. An increasingly supported alternative is to **define routines in an imperative language and invoke them from SQL queries and triggers** (pp. 203–204).
- Routines in Java, C#, C or C++ **can be more efficient** than SQL ones and can do computations SQL cannot (p. 204). The exact syntax is system-dependent:

```sql
create procedure dept_count_proc(in dept_name varchar(20),
                                 out count integer)
language C
external name '/usr/avi/bin/dept_count_proc'

create function dept_count (dept_name varchar(20))
returns integer
language C
external name '/usr/avi/bin/dept_count'
```

  (p. 205.)
- External routines must handle **nulls** in parameters and return values, report **success or failure**, and handle **exceptions**. Extra parameters do this: an **`sqlstate`** value for status, a parameter for the return value, and **indicator variables** for nullness. Other mechanisms, such as passing pointers, are also possible. If a routine handles none of this, **`parameter style general`** declares that it takes only the shown arguments and handles no nulls or exceptions (p. 205).
- **Where external code runs** (pp. 205–206):

| Option | Speed | Risk |
|---|---|---|
| Loaded into the database-system process | Fast | A bug can **corrupt internal structures** and **bypass access control** |
| Separate process with IPC | **Slow**: tens to hundreds of thousands of instructions per IPC | Safe |
| **Sandbox** inside the query process (safe languages: Java, C#) | Fast, no IPC | The code can touch only its own memory and no files. Not possible for C, which has unrestricted pointers |

- Examples: Oracle and IBM DB2 run Java functions in the database process. SQL Server runs procedures compiled into the **Common Language Runtime (CLR)**, written for example in C# or Visual Basic. PostgreSQL allows Perl, Python and Tcl (p. 206).

### 5.3 Triggers

- A **trigger** is a statement the system executes automatically as a **side effect of a modification** to the database. Defining one means specifying (p. 206):
  - **when** it executes: an **event** that causes the trigger to be checked, and a **condition** that must hold for it to proceed;
  - the **actions** to take.
- Once a trigger is entered, the database takes responsibility for executing it whenever the event occurs and the condition holds (p. 206).

**5.3.1 Need for Triggers**

- Triggers can implement **integrity constraints that SQL's constraint mechanism cannot specify**, alert humans, or start tasks automatically (p. 206).
- Examples (p. 206):
  - on insert into `takes`, add the course's credits to the student's `tot_cred`;
  - in a warehouse, when an item's inventory falls to or below the minimum, create an order.
- **Triggers usually cannot act outside the database.** For inventory, the trigger adds a row to a relation of reorders, and a **separate, permanently running process** scans it and places the orders. Some systems have built-in email sending from SQL and triggers that works this way (p. 206).

**5.3.2 Triggers in SQL**

- The syntax is the standard's, but most databases implement nonstandard versions (Note 5.3), each based on that system's procedure syntax (p. 207).
- **Referential integrity on `section.time_slot_id`** (Figure 5.9, p. 207), which a foreign key cannot express (Section 4.4.8):

```sql
create trigger timeslot_check1 after insert on section
referencing new row as nrow
for each row
when (nrow.time_slot_id not in (
        select time_slot_id
        from time_slot)) /* time_slot_id not present in time_slot */
begin
    rollback
end;

create trigger timeslot_check2 after delete on timeslot
referencing old row as orow
for each row
when (orow.time_slot_id not in (
        select time_slot_id
        from time_slot) /* last tuple for time_slot_id deleted from time_slot */
  and orow.time_slot_id in (
        select time_slot_id
        from section)) /* and time_slot_id still referenced from section */
begin
    rollback
end;
```

- An `insert` can add many tuples. **`for each row`** iterates over each inserted row. **`referencing new row as nrow`** creates a **transition variable** holding the row being inserted (p. 207).
- **`when`** gives the condition, and the body runs only for tuples that satisfy it. `begin atomic … end` can collect several statements. Here the body **rolls back the transaction**, so any violating transaction is undone (p. 208).
- Inserts alone are not enough. Updates of `section`, and deletes and updates of `time_slot`, also need triggers. The second trigger handles **deletes from `time_slot`**: it fires if the deleted `time_slot_id` no longer exists in `time_slot` **and** is still referenced from `section`. The update triggers are left as an exercise (p. 208).
- **Update triggers can name attributes**, so that only updates to those attributes fire them (p. 208):

```sql
after update of takes on grade
```

  (The standard's form is `after update of grade on takes`, but the book prints it this way.)
- **`referencing old row as`** holds the old value of an updated or deleted row. **`referencing new row as`** works for updates as well as inserts (p. 208).
- **Keeping `tot_cred` current** (Figure 5.10, p. 209). The trigger fires only when `grade` changes **from null or 'F' to a passing grade**:

```sql
create trigger credits_earned after update of takes on grade
referencing new row as nrow
referencing old row as orow
for each row
when nrow.grade <> 'F' and nrow.grade is not null
  and (orow.grade = 'F' or orow.grade is null)
begin atomic
    update student
    set tot_cred = tot_cred +
        (select credits
         from course
         where course.course_id = nrow.course_id)
    where student.id = nrow.id;
end;
```

  A more realistic version would also handle a correction from a passing grade to a failing one, and inserts into `takes` that already carry a passing grade (p. 208).
- Another use: on delete of a `student`, delete the student's `takes` entries (p. 208).
- Many systems support other events, such as a user logging on (opening a connection), system shutdown, or changes to system settings (p. 208).
- **`before` triggers** run before the event and can act as **extra constraints** that prevent invalid changes, or **repair** them so they become valid. Examples (pp. 208–209):
  - inserting an instructor whose department does not exist: insert the department first, before the foreign-key violation occurs;
  - a blank grade inserted to mean "no grade": replace it with null.

```sql
create trigger setnull before update of takes
referencing new row as nrow
for each row
when (nrow.grade = ' ')
begin atomic
    set nrow.grade = null;
end;
```

  (Figure 5.11, p. 209.) The text describes an inserted value but the figure fires `before update`, as printed.
- **`for each statement`** runs one action for the whole SQL statement instead of one per row. **`referencing old table as`** and **`referencing new table as`** then name **transition tables** holding all affected rows. **Transition tables cannot be used with `before` triggers**, but can be used with `after` triggers, both statement and row triggers (pp. 209–210).
- Triggers are **enabled by default** when created. They can be disabled with `alter trigger trigger_name disable` (some systems use `disable trigger trigger_name`), enabled again, or removed with `drop trigger trigger_name` (p. 210).
- **Inventory reorder** (Figure 5.12, p. 211) uses `inventory(item, level)`, `minlevel(item, level)`, `reorder(item, amount)` and `orders(item, amount)`:

```sql
create trigger reorder after update of level on inventory
referencing old row as orow, new row as nrow
for each row
when nrow.level <= (select level
                    from minlevel
                    where minlevel.item = orow.item)
 and orow.level > (select level
                   from minlevel
                   where minlevel.item = orow.item)
begin atomic
    insert into orders
        (select item, amount
         from reorder
         where reorder.item = orow.item);
end;
```

  The order is placed **only when the level crosses from above the minimum to at-or-below it**. Checking only the new value would reorder an item that was already reordered (p. 210).
- Triggers were **not standard before SQL:1999**, so every system invented its own syntax. SQL:1999's syntax is similar, but not identical, to IBM DB2's and Oracle's (p. 210).

**5.3.3 When Not to Use Triggers**

- **Implementing `on delete cascade` with a trigger** is more work and makes the set of constraints much harder for users to understand. Use the foreign-key feature (p. 210).
- **Maintaining materialized views.** For example, `section_registration(course_id, sec_id, semester, year, total_students)`, defined by a `count(ID)` grouped over `takes`, would need triggers on insert, delete and update of `takes`. Many systems now **maintain materialized views automatically**, so trigger code is unnecessary (p. 211).
- **Replication.** Triggers used to record changes in **change (delta) relations** for a separate process to copy to a replica. Modern systems have **built-in replication** (Chapter 23) (pp. 211–212).
- **Unintended execution on restore or replication.** When data are loaded from backup, or updates are replayed at a backup site, the triggered action **has already run** and should not run again. The remedies (pp. 212–213):
  - disable triggers explicitly when loading;
  - on a backup replica, keep triggers disabled until it takes over;
  - mark triggers **`not for replication`**;
  - or check a system variable that says the database is a replica, and exit.
- **Run-time errors and chains.** A trigger error at run time **fails the statement that set it off**. One trigger's action can fire another, possibly **infinitely**, as with an insert trigger that inserts into the same relation. Some systems **limit chains (e.g. to 16 or 32)** and treat longer ones as errors. Others flag any trigger that references the relation whose modification fired it (p. 213).
- **Conclusion:** triggers are useful but **best avoided when alternatives exist**. Many uses can be replaced by **stored procedures** (p. 213).

**Note 5.3 — Nonstandard trigger syntax** (p. 212)

| System | Differences from the standard |
|---|---|
| IBM DB2 | Supports the standard syntax |
| Oracle | No `row` in `referencing`; no `atomic` after `begin`; `nrow` inside a nested select needs a colon (`:nrow`); **no subqueries in `when` or `if`** (work-around: compute into a local variable and test it in `if`); **cannot roll back directly**, so it uses `raise_application_error`, which rolls back and returns a message |
| SQL Server | `on` instead of `after`; no `referencing`, and the rows are the tuple variables **`deleted`** and **`inserted`**; no `for each row`; `if` instead of `when`; **no `before`**, but **`instead of`** is supported |
| PostgreSQL | Triggers have no body; they **invoke a procedure for each row**, which sees `new` and `old`; instead of rolling back, they raise an exception with a message |

### 5.4 Recursive Queries

- `prereq` instance used here (Figure 5.13, p. 213). Footnote 6: it differs from the earlier instance on purpose.

| course_id | prereq_id |
|---|---|
| BIO-301 | BIO-101 |
| BIO-399 | BIO-101 |
| CS-190 | CS-101 |
| CS-315 | CS-190 |
| CS-319 | CS-101 |
| CS-319 | CS-315 |
| CS-347 | CS-319 |

- Prerequisites of CS-347, direct or indirect (p. 214):
  - CS-319 is direct;
  - CS-315 and CS-101 are prerequisites of CS-319;
  - CS-190 is a prerequisite of CS-315;
  - CS-101 is a prerequisite of CS-190 but is already in the list.
- The **transitive closure** of `prereq` contains every pair (cid, pre) where pre is a direct or indirect prerequisite of cid. The same idea applies to other hierarchies: organizational units, and parts with subparts, such as a bicycle → wheels and pedals → tires, rims and spokes (p. 214).

**5.4.1 Transitive Closure Using Iteration**

- `findAllPrereqs(cid)` (Figure 5.14, p. 215) finds direct prerequisites, then theirs, and so on, until **an iteration adds nothing**. It uses three temporary tables (p. 214):
  - `c_prereq`: the result set;
  - `new_c_prereq`: the courses found in the previous iteration;
  - `temp`: scratch space.
- **`create temporary table`** tables exist only within the transaction running the query and are dropped when it finishes. **Concurrent invocations each get their own copy**. Sharing one would give wrong results (p. 214).

```sql
create function findAllPrereqs(cid varchar(8))
    -- Finds all courses that are prerequisite (directly or indirectly) for cid
returns table (course_id varchar(8))
    -- The relation prereq(course_id, prereq_id) specifies which course is
    -- directly a prerequisite for another course.
begin
    create temporary table c_prereq (course_id varchar(8));
        -- table c_prereq stores the set of courses to be returned
    create temporary table new_c_prereq (course_id varchar(8));
        -- table new_c_prereq contains courses found in the previous iteration
    create temporary table temp (course_id varchar(8));
        -- table temp is used to store intermediate results
    insert into new_c_prereq
        select prereq_id
        from prereq
        where course_id = cid;
    repeat
        insert into c_prereq
            select course_id
            from new_c_prereq;

        insert into temp
            (select prereq.prereq_id
             from new_c_prereq, prereq
             where new_c_prereq.course_id = prereq.course_id
            )
            except (
             select course_id
             from c_prereq
            );
        delete from new_c_prereq;
        insert into new_c_prereq
            select *
            from temp;
        delete from temp;

    until not exists (select * from new_c_prereq)
    end repeat;
    return table c_prereq;
end
```

- Iterations for CS-347 (Figure 5.15, p. 216; the figure's column is headed "Tuples in c1"):

| Iteration | Tuples in `c_prereq` |
|---|---|
| 1 | (CS-319) |
| 2 | (CS-319), (CS-315), (CS-101) |
| 3 | (CS-319), (CS-315), (CS-101), (CS-190) |
| 4 | (CS-319), (CS-315), (CS-101), (CS-190) |
| 5 | done |

- `c_prereq` could be updated in one statement, but `new_c_prereq` is needed to **detect that nothing new was added** (p. 216).
- The **`except` makes the function work even with cycles** (a → b → c → a). Cycles are unrealistic for prerequisites but real for a `flights(to, from)` relation used to find all cities reachable from a given city. Replace `prereq` by `flights` and rename the attributes, and the function still terminates because it drops cities already seen (p. 216).

**5.4.2 Recursion in SQL**

- Iteration is inconvenient. **Recursive view definitions** are easier. The prerequisites of CS-347 are (1) its direct prerequisites, and (2) prerequisites of courses that are (directly or indirectly) its prerequisites. Case 2 is recursive (p. 216).
- **`with recursive`** defines a view in terms of itself (Figure 5.16, p. 217). Footnote 7: some systems treat `recursive` as optional and others disallow it.

```sql
with recursive rec_prereq(course_id, prereq_id) as (
        select course_id, prereq_id
        from prereq
    union
        select rec_prereq.course_id, prereq.prereq_id
        from rec_prereq, prereq
        where rec_prereq.prereq_id = prereq.course_id
    )
select *
from rec_prereq;
```

- **Any recursive view must be the union of two subqueries**: a **nonrecursive base query** and a **recursive query** that uses the view. Footnote 8: Oracle requires `union all` (p. 217).
- **Meaning** (p. 217):
  1. Start with the view empty.
  2. Compute the base query and add its tuples to the view.
  3. Compute the recursive query on the current view and add its tuples.
  4. Repeat step 3 until no new tuples are added.
  The final instance is the **fixed point**, "fixed" because nothing changes any more. **The view contains exactly the tuples of the fixed-point instance.**
- Here the base query finds all direct prerequisites, and each iteration adds **one more level** until the maximum depth is reached (pp. 217–218).
- For CS-347 alone, add `where rec_prereq.course_id = 'CS-347'`. Computing the whole closure and then selecting would waste work on all other courses. **The system is not required to evaluate it that way** and may use more efficient techniques such as the one in `findAllPrereqs` (p. 218).
- **Monotonicity.** The recursive query must be **monotonic**: if V1 ⊇ V2, its result on V1 must be ⊇ its result on V2. Adding tuples to the view must never remove tuples from the query's result (p. 218).
- Forbidden in a recursive query, because they make it nonmonotonic (p. 218):
  - **aggregation** on the recursive view;
  - **`not exists`** on a subquery that uses the recursive view;
  - **set difference (`except`)** whose **right-hand side** uses the recursive view. With r − v, adding a tuple to v can make the result smaller.
- For monotonic queries the iterative procedure defines the meaning. For nonmonotonic ones the meaning is hard to define, **so SQL requires monotonicity**. Datalog treatment is in Section 27.4.6 (p. 218).
- **`create recursive view`** defines a permanent recursive view. Oracle's legacy **`start with` / `connect by prior`** syntax gives "hierarchical queries". Footnote 9: from Oracle 12c the standard syntax is also accepted, with `recursive` omitted and `union all` required (p. 218).

### 5.5 Advanced Aggregation Features

- Basic aggregation handles most tasks, but some are **hard to implement efficiently** with it. These features address them (p. 219).

**5.5.1 Ranking**

- Examples: class rank by GPA (rank 1 for the highest), or the percentile (bottom, middle or top third). These can be written with basic SQL but are **difficult to express and inefficient to evaluate**, so programmers end up writing part of the logic in a host language (p. 219).
- Assume a view `student_grades(ID, GPA)`. Footnote 10: defining it means converting letter grades to numbers and weighting by credits (Exercise 4.6) (p. 219).

```sql
select ID, rank() over (order by (GPA) desc) as s_rank
from student_grades;
```

- **The output order is not defined**, so add an outer `order by s_rank` to get sorted output (p. 219).
- **Ties.** `rank` gives the same rank to all tuples equal on the `order by` attributes, **and leaves gaps**. If two students share the top GPA, both get 1 and the next gets 3. If three share the next value, they all get 3, and the next gets 6. **`dense_rank`** leaves **no gaps**: 1, 2, 3, … (pp. 219–220).
- **Nulls are treated as the highest values**, so students with no courses would show the best GPAs. Use **`nulls first`** or **`nulls last`** (p. 220):

```sql
select ID, rank () over (order by GPA desc nulls last) as s_rank
from student_grades;
```

- **Equivalent with basic SQL**, where rank = 1 + the number of students with a higher GPA (p. 220):

```sql
select ID, (1 + (select count(*)
                 from student_grades B
                 where B.GPA > A.GPA)) as s_rank
from student_grades A
order by s_rank;
```

  Each rank costs time **linear** in the relation size, so the whole query is **quadratic**. The built-in `rank` can **sort once**, which is much faster. Footnote 11: a student with a null GPA does not count toward other students' ranks here, because of how null comparisons work (p. 220).
- **Partitioning** ranks within groups, given `dept_grades(ID, dept_name, GPA)` (p. 220):

```sql
select ID, dept_name,
       rank () over (partition by dept_name order by GPA desc) as dept_rank
from dept_grades
order by dept_name, dept_rank;
```

  (The book's prose says "within each section"; it means within each department.)
- One `select` may contain **several rank expressions**, for example overall rank and department rank together. **With `group by`, grouping is applied first**, and partitioning and ranking work on the grouped result, so aggregates can be ranked (p. 221).
- **Top n** by nesting (p. 221):

```sql
select *
from (select ID, rank() over (order by (GPA) desc) as s_rank
      from student_grades)
where s_rank <= 5;
```

  This **does not necessarily return 5 students**. With 2 tied for fifth, it returns 6. Bottom n is top n with the order reversed. Nonstandard "top n" syntax returns **exactly n**, breaking ties at the last position arbitrarily, and **does not support partitioning** (p. 221).
- Other ranking functions (p. 221). Footnote 12: with no explicit partition, the whole set is one partition.

| Function | Definition |
|---|---|
| `rank` | 1 + number of tuples strictly before; ties share a rank, **gaps follow** |
| `dense_rank` | Ties share a rank, **no gaps** |
| `percent_rank` | **(r − 1) / (n − 1)** for rank r in a partition of n tuples; **null if n = 1** |
| `cume_dist` | **p / n**, where p = number of tuples with ordering value **preceding or equal** to this tuple's |
| `row_number` | Unique position in sort order; ties get different numbers **nondeterministically** |
| `ntile(n)` | Splits each partition, in order, into **n buckets of equal size** and returns the bucket number, starting at 1 |

- `ntile` (footnote 13): if the count is not divisible by n, bucket sizes differ **by at most 1**, and tuples with equal ordering values may land in different buckets, nondeterministically. It is useful for **percentile histograms** (p. 223):

```sql
select ID, ntile(4) over (order by (GPA desc)) as quartile
from student_grades;
```

**Note 5.4 — Top-n queries** (p. 222)

| System | Syntax |
|---|---|
| MySQL, PostgreSQL | `… order by GPA desc limit 10;` |
| IBM DB2, recent Oracle | `fetch first 10 rows only` |
| SQL Server | `select top 10 ID, GPA …` |
| Oracle (all versions) | Hidden attribute **`rownum`**, assigned **before** `order by`, so it must be used in an outer query |

```sql
select *
from (select ID, GPA
      from student_grades
      order by GPA desc)
where rownum <= 10;
```

  Some systems allow the limit to be exceeded in case of ties.

**5.5.2 Windowing**

- **Window queries** compute an aggregate over **ranges** of tuples, such as a fixed range of time, the **window**. **Windows may overlap**, so a tuple can contribute to several windows. **Partitions do not overlap**: a tuple is in exactly one (p. 223).
- Uses: **trend analysis** that smooths day-to-day fluctuations (snowstorms, floods, hurricanes, earthquakes), and stock-market **moving averages**. One window is easy with basic SQL, but **every** 3-day window is cumbersome (p. 223).
- View `tot_credits(year, num_credits)` has at most one tuple per year. Footnote 14: its definition is an exercise (p. 223).

```sql
select year, avg(num_credits)
       over (order by year rows 3 preceding)
       as avg_total_credits
from tot_credits;
```

- The book's reading (p. 224): for 2019, if 2018 and 2017 are present, the window covers **2017, 2018 and 2019**. The earliest year averages only itself, and the next year averages two years. This works **only because each year appears once**. Otherwise several orderings would be possible.
- Variants (p. 224):

```sql
-- all prior years
select year, avg(num_credits)
       over (order by year rows unbounded preceding)
       as avg_total_credits
from tot_credits;

-- a window around the current tuple
select year, avg(num_credits)
       over (order by year rows between 3 preceding and 2 following)
       as avg_total_credits
from tot_credits;

-- per department
select dept_name, year, avg(num_credits)
       over (partition by dept_name
             order by year rows between 3 preceding and current row)
       as avg_total_credits
from tot_credits_dept;
```

  `following` in place of `preceding` makes the year the **start** of the window instead of its end (p. 224).
- **`rows` vs `range`.** `rows current row` is **exactly one tuple**. **`range current row`** is **all tuples with the same sort-attribute value** as the current one. `range` is not fully implemented everywhere. Footnote 15: PostgreSQL allows `range` only with `unbounded` (p. 226).

**5.5.3 Pivoting**

- `sales(item_name, color, clothes_size, quantity)`, where `item_name` ∈ {skirt, dress, shirt, pants}, `color` ∈ {dark, pastel, white}, and `clothes_size` ∈ {small, medium, large}. The instance is in Figure 5.17 (p. 226).
- A **cross-tabulation** (**cross-tab**, or **pivot-table**) turns values of an attribute into attribute names. Here dark, pastel and white become columns (Figure 5.18). For each (item_name, clothes_size) combination, the column holds the quantity, **summed** if several tuples contribute. Other aggregates are possible (pp. 226–227).
- In general, a cross-tab derived from R makes values of attribute A of R into attribute names. **A is the pivot attribute.** More in Section 11.3 (p. 227).
- SQL Server and Oracle support a **`pivot`** clause (p. 227):

```sql
select *
from sales
pivot (
    sum(quantity)
    for color in ('dark', 'pastel', 'white')
)
```

- `pivot` specifies (p. 227):
  1. the pivot attribute (`color`);
  2. the values that become attribute names;
  3. the aggregate that computes them (`sum` on `quantity`).
  **`color` and `quantity` do not appear in the result**, and all other attributes are kept. The query can be written without `pivot`, but the construct simplifies it.

**5.5.4 Rollup and Cube**

- **`rollup`** and **`cube`** generalize `group by`: **several `group by` queries in one, returned as a single relation** (p. 227).

```sql
select item_name, color, sum(quantity)
from sales
group by rollup(item_name, color);
```

  It is equivalent to (p. 228):

```sql
(select item_name, color, sum(quantity) as quantity
 from sales
 group by item_name, color)
union
(select item_name, null as color, sum(quantity) as quantity
 from sales
 group by item_name)
union
(select null as item_name, null as color, sum(quantity) as quantity
 from sales)
```

- `rollup(item_name, color)` generates **{ (item_name, color), (item_name), () }**, one grouping **for each prefix** of the list, including the empty prefix. `()` is an empty `group by` list. The different groupings have different schemas, so attributes missing from a grouping are filled with **null** (pp. 228–229).
- Footnote 16: SQL's **outer union** unions relations with different schemas by null-padding missing attributes, which would remove the need for `null as …` (p. 229).
- Figure 5.19 (p. 229), the result of `rollup(item_name, color)`:

| item_name | color | quantity |
|---|---|---|
| skirt | dark | 8 |
| skirt | pastel | 35 |
| skirt | white | 10 |
| dress | dark | 20 |
| dress | pastel | 10 |
| dress | white | 5 |
| shirt | dark | 14 |
| shirt | pastel | 7 |
| shirt | white | 28 |
| pants | dark | 20 |
| pants | pastel | 2 |
| pants | white | 5 |
| skirt | null | 53 |
| dress | null | 35 |
| shirt | null | 49 |
| pants | null | 27 |
| null | null | 164 |

- **`cube`** generates **all subsets** of its list (p. 229):

```sql
select item_name, color, clothes_size, sum(quantity)
from sales
group by cube(item_name, color, clothes_size);
```

  This gives { (item_name, color, clothes_size), (item_name, color), (item_name, clothes_size), (color, clothes_size), (item_name), (color), (clothes_size), () }, which is **2³ = 8** groupings.
- **Several rollups and cubes in one `group by` combine as a Cartesian product** of their grouping sets (p. 230):

```sql
select item_name, color, clothes_size, sum(quantity)
from sales
group by rollup(item_name), rollup(color, clothes_size);
```

  `rollup(item_name)` = {(item_name), ()} and `rollup(color, clothes_size)` = {(color, clothes_size), (color), ()}. Their product is **6 groupings**: { (item_name, color, clothes_size), (item_name, color), (item_name), (color, clothes_size), (color), () }.
- Neither gives full control. **`grouping sets`** lists exactly the groupings wanted (p. 230):

```sql
select item_name, color, clothes_size, sum(quantity)
from sales
group by grouping sets ((color, clothes_size), (clothes_size, item_name));
```

- **`grouping()`** returns **1 if its argument is a null generated by `rollup` or `cube`, and 0 otherwise**. It is different from `grouping sets`. It tells generated nulls apart from **real** nulls stored in the database or produced by an outer join (p. 230):

```sql
select (case when grouping(item_name) = 1 then 'all'
             else item_name end) as item_name,
       (case when grouping(color) = 1 then 'all'
             else color end) as color,
       sum(quantity) as quantity
from sales
group by rollup(item_name, color);
```

- **Do not use `coalesce` for this.** `coalesce(item_name, 'all')` would also turn **genuine** null item names and colors into "all" (pp. 230–231).

### 5.6 Summary

The chapter's own recap (p. 231):

- SQL can be invoked from host languages through embedded and dynamic SQL. ODBC and JDBC define APIs for C and Java.
- Functions and procedures can be defined with SQL's procedural extensions, which provide iteration and if-then-else.
- Triggers define actions executed automatically when events occur and conditions hold. Uses include business rules and **audit logging**, and they can act outside the database through external language routines.
- Transitive closure and similar queries can be written by iteration or with recursive SQL, either recursive views or recursive `with`.
- Ranking, windowing, pivot, and rollup/cube simplify some aggregates and allow more efficient evaluation.

## Key terms

| Term | Meaning |
|---|---|
| Dynamic SQL | The program builds SQL strings at run time, submits them through an API, and fetches results a tuple at a time (p. 184) |
| Embedded SQL | SQL statements in a host-language program, translated by a preprocessor before compilation (pp. 184, 197) |
| Host language | The language in which SQL is embedded (p. 197) |
| JDBC | Java API for connecting to database servers; formerly "Java Database Connectivity" (p. 184) |
| JDBC driver | Vendor library that translates JDBC calls into product-specific calls; must be loaded before connecting (p. 186) |
| `Connection` / `DriverManager.getConnection(url, user, password)` | An open connection to a database / the method that opens it (pp. 185–186) |
| `Statement` | Object whose methods ship an SQL string for execution; not the SQL statement itself (pp. 186–187) |
| `executeQuery` / `executeUpdate` | Run a query and return a `ResultSet` / run a non-query and return the affected-tuple count (0 for DDL) (p. 187) |
| `SQLException` | SQL-specific exception, distinguished from a general `Exception` (p. 187) |
| try-with-resources | Java 7 construct that closes resources opened in `try (…)` automatically (p. 187) |
| `ResultSet`, `next()`, `getString()`, `getFloat()` | Query result fetched a tuple at a time; columns read by name or 1-based position (pp. 187–188) |
| Prepared statement | SQL with `?` placeholders, compiled once, parameters set with `setString`, `setInt` (1-based) (p. 188) |
| SQL injection | Attack in which user input concatenated into SQL changes the query's meaning (pp. 189–190) |
| `CallableStatement`, `prepareCall`, `registerOutParameter` | JDBC invocation of stored functions and procedures (pp. 190–191) |
| `ResultSetMetaData` | Column count, names and types of a result (p. 191) |
| `DatabaseMetaData` | Information about the database and DBMS: `getColumns`, `getTables`, `getPrimaryKeys`, `getCrossReference`, … (pp. 191–192) |
| Updatable result set | Result set from a selection/projection on one relation whose updates go back to the relation (pp. 192–193) |
| `setAutoCommit`, `commit`, `rollback` | JDBC transaction control (p. 193) |
| Locator | Logical pointer to a large object, used by `Blob` and `Clob` (p. 193) |
| Row set | Collected result set that can be shipped, scanned both ways and modified (p. 193) |
| Python DB API / `psycopg2` | Python database access; `%s` parameters; explicit `commit()` (pp. 193–194) |
| ODBC | Open Database Connectivity, a C-based API with environment, connection and statement handles (pp. 194–196) |
| `SQLBindCol` / `SQL_NTS` | Bind a C variable to a result column / marks a null-terminated string argument (pp. 195–196) |
| ODBC conformance levels | Core, level 1 (catalog information), level 2 (parameter arrays, more catalog detail) (pp. 196–197) |
| Call level interface (CLI) | The SQL standard's interface similar to ODBC (p. 197) |
| `EXEC SQL` | Marker for embedded SQL statements (p. 197) |
| Cursor | Embedded-SQL construct for iterating over query results and updating the current row (p. 197) |
| LINQ | Microsoft Language Integrated Query, which extends the host language with queries (p. 198) |
| Embedded database | A database living entirely inside an application, such as SQLite or Java DB; not embedded SQL (p. 198) |
| Stored procedure / function | Routine stored in the database that encodes business logic (pp. 198–199) |
| `create or replace` | Redefine a routine during development (p. 199) |
| Table function | Function returning a table, a "parameterized view" (p. 200) |
| `in` / `out` parameters | Inputs / values set by the procedure to return results (p. 201) |
| `call` | Invokes a procedure (p. 201) |
| Persistent Storage Module (PSM) | The part of the standard giving SQL procedural constructs (p. 201) |
| `begin atomic … end` | Compound statement executed as a single transaction (p. 201) |
| `for … as … do … end for`, `leave`, `iterate` | Loop over query results; exit the loop; skip to the next tuple (p. 202) |
| Condition / handler / `signal` | Declared exception, its `exit` or `continue` handler, and how to raise it (p. 202) |
| `%type` | PL/SQL suffix giving a variable the type of a relation attribute (p. 204) |
| External language routine | Function or procedure written in Java, C, … and declared with `language … external name …` (pp. 204–205) |
| `parameter style general` | Declares an external routine that takes only its listed arguments and handles no nulls or exceptions (p. 205) |
| Sandbox | Safe-language code running inside the query process without access to its memory or files (p. 205) |
| Trigger | Statement executed automatically as a side effect of a modification; event, condition and action (p. 206) |
| Transition variable | `referencing new row as nrow` / `old row as orow`: the affected row (pp. 207–208) |
| Transition table | `referencing new table as` / `old table as`: all affected rows; not allowed with `before` triggers (pp. 209–210) |
| `for each row` / `for each statement` | Run the action per affected row / once per triggering statement (pp. 207, 209) |
| `before` / `after` trigger | Runs before the event (can veto or repair it) / after it (pp. 208–209) |
| `instead of` trigger | Replaces the triggering action, as in SQL Server (and for views) (p. 212) |
| Change (delta) relation | Relation recording changes for replication (p. 211) |
| `not for replication` | Trigger option to skip execution at a backup site (p. 213) |
| Transitive closure | All pairs (x, y) where y is reachable from x through the relation (p. 214) |
| Temporary table | `create temporary table`: private to the transaction and dropped at its end (p. 214) |
| `with recursive` | Recursive view: a nonrecursive base query unioned with a recursive query (p. 217) |
| Fixed point | View instance at which the recursive step adds nothing more; defines the view's contents (p. 217) |
| Monotonic query | If V1 ⊇ V2 then Q(V1) ⊇ Q(V2); required of recursive queries (p. 218) |
| Hierarchical query | Oracle's `start with` / `connect by prior` recursion (p. 218) |
| `rank` / `dense_rank` | Rank with gaps after ties / without gaps (pp. 219–220) |
| `nulls first` / `nulls last` | Placement of nulls in an ordering; by default nulls rank as highest (p. 220) |
| `partition by` | Ranking or windowing done separately within each partition (p. 220) |
| `percent_rank` / `cume_dist` / `row_number` / `ntile(n)` | (r−1)/(n−1) / p/n / unique sort position / bucket number (pp. 221, 223) |
| `limit`, `fetch first … rows only`, `top`, `rownum` | Vendor top-n syntax (p. 222) |
| Window | A range of tuples over which an aggregate is computed; windows may overlap (p. 223) |
| `rows n preceding`, `unbounded preceding`, `following`, `current row` | Window frame bounds (pp. 223–224) |
| `rows` vs `range` | Frame counted in tuples vs by sort-attribute value (p. 226) |
| Cross-tab / pivot-table / pivot attribute | Table whose column names are values of the pivot attribute (pp. 226–227) |
| `pivot` | SQL Server and Oracle clause that builds a cross-tab (p. 227) |
| `rollup(A1, …, An)` | Groupings for every prefix of the list, including () (p. 228) |
| `cube(A1, …, An)` | Groupings for every subset of the list (p. 229) |
| `grouping sets` | Explicit list of groupings (p. 230) |
| `grouping(A)` | 1 if A's null was generated by rollup or cube, otherwise 0 (p. 230) |
| Outer union | Union of relations with different schemas, padding missing attributes with nulls (p. 229) |

## Highlights — must know

### The JDBC program skeleton

```java
try (Connection conn = DriverManager.getConnection(url, userid, passwd);
     PreparedStatement ps = conn.prepareStatement(
         "select name, salary from instructor where dept_name = ?")) {
    conn.setAutoCommit(false);          // start explicit transaction control
    ps.setString(1, deptName);          // parameters are 1-based
    try (ResultSet rs = ps.executeQuery()) {
        while (rs.next()) {             // false when no more tuples
            String n = rs.getString("name");   // by name ...
            float  s = rs.getFloat(2);         // ... or by 1-based position
        }
    }
    conn.commit();
} catch (SQLException e) {
    // conn.rollback() where the connection is still in scope
}
```

This composite is assembled from the chapter's pieces (Figures 5.1 and 5.2, pp. 187–193). The rules it encodes are the book's:

| Rule | Source |
|---|---|
| Load the driver before connecting (automatic if on the classpath, since JDBC 4) | p. 186 |
| `executeQuery` returns a `ResultSet`; `executeUpdate` returns the row count (0 for DDL) | p. 187 |
| Close resources with try-with-resources; closing a statement closes its result sets | p. 187 |
| `next()` fetches and returns whether it fetched | p. 188 |
| `get…`/`set…` positions start at **1** | pp. 188, 191 |
| Prepared-statement parameters persist until reassigned | p. 188 |
| **Never concatenate user input into SQL**: use prepared-statement parameters | p. 190 |
| Default autocommit; `setAutoCommit(false)` then `commit()` / `rollback()` | p. 193 |

### SQL injection worked example (pp. 189–190)

| Step | String |
|---|---|
| Program | `"select * from instructor where name = '" + name + "'"` |
| Input | `X' or 'Y' = 'Y` |
| Resulting SQL | `select * from instructor where name = 'X' or 'Y' = 'Y'` → **whole relation** |
| With prepared statement | `… where name = 'X\' or \'Y\' = \'Y'` → **empty relation** |
| Stacked statements | `X'; drop table instructor; --` runs with the connection user's privileges |

### Dynamic vs embedded SQL (pp. 184, 197–198)

| | Dynamic SQL (JDBC, ODBC, Python) | Embedded SQL |
|---|---|---|
| SQL identified | At **run time**, as strings | At **compile time**, by a preprocessor |
| Error detection | At run time, even for prepared statements | Some errors, including type errors, at preprocessing |
| Readability | Queries are string literals | Easier to comprehend |
| Drawbacks | — | Harder debugging; marker syntax may clash with future host-language syntax |
| Usage today | **Most current systems** | Rare; LINQ extends the host language instead |

### Transaction control across APIs

| Interface | Turn autocommit off | Commit | Roll back |
|---|---|---|---|
| SQL (many systems) | `set autocommit off` (Ch 4) | `commit work` | `rollback work` |
| JDBC | `conn.setAutoCommit(false)` | `conn.commit()` | `conn.rollback()` |
| ODBC | `SQLSetConnectOption(conn, SQL_AUTOCOMMIT, 0)` | `SQLTransact(conn, SQL_COMMIT)` | `SQLTransact(conn, SQL_ROLLBACK)` |
| Python DB API | Not automatic: always call `commit()` | `conn.commit()` | `conn.rollback()` |

### Function vs procedure (pp. 199–201)

| | Function | Procedure |
|---|---|---|
| Returns | A value (`returns integer`) or a table (`returns table (…)`) | Nothing; results via `out` parameters |
| Invoked | Inside an expression (`where dept_count(dept_name) > 12`) or `from table(f(…))` | `call p(…)` |
| Overloading | Different argument counts, **or** the same count with at least one different argument type | Different argument counts only |
| JDBC | `prepareCall("{? = call f(?)}")` | `prepareCall("{call p(?,?)}")` |

### Trigger anatomy

```sql
create trigger <name> {before | after} {insert | delete | update [of <attrs>]} on <relation>
referencing {old | new} {row | table} as <name>
for each {row | statement}
when (<condition>)
begin atomic
    <actions>
end;
```

| Choice | Notes |
|---|---|
| `before` | Can reject (`rollback`) or **repair** the change (`set nrow.attr = …`); **no transition tables** |
| `after` | Sees the result; may use transition variables or tables |
| `for each row` | One execution per affected row; `old row` / `new row` |
| `for each statement` | One execution per statement; `old table` / `new table` |
| `when` | Body runs only for rows satisfying it (Oracle: no subqueries here) |

### When not to use triggers (pp. 210–213)

1. `on delete cascade`: use the foreign-key clause.
2. Materialized views: use the system's materialized views.
3. Replication: use built-in replication.
4. They **re-fire** when loading a backup or replaying on a replica, unless disabled, marked `not for replication`, or guarded by a replica flag.
5. A run-time trigger error **fails the statement that fired it**.
6. **Chains** can be infinite. Systems cap them (16 or 32) or forbid self-referencing triggers.
7. Prefer **stored procedures** where possible.

### Recursive query rules (pp. 217–218)

- Form: `with recursive v(…) as (base union recursive) select … from v;`
- Base query is **nonrecursive**; the recursive query refers to `v`. Oracle needs `union all`.
- Semantics: iterate from empty until the **fixed point**.
- The recursive query must be **monotonic**. Forbidden: **aggregation over v**, **`not exists` over v**, **`except` with v on the right**.
- The iterative `findAllPrereqs` handles **cycles** through `except` against the set already found.

### Ranking arithmetic (pp. 219–221)

For GPAs sorted descending `4.0, 4.0, 3.7, 3.7, 3.7, 3.3` (an illustrative instance built from the book's description of ties):

| GPA | `rank` | `dense_rank` | `row_number` | `percent_rank` = (r−1)/(n−1) | `cume_dist` = p/n |
|---|---|---|---|---|---|
| 4.0 | 1 | 1 | 1 or 2 | 0 | 2/6 |
| 4.0 | 1 | 1 | 2 or 1 | 0 | 2/6 |
| 3.7 | 3 | 2 | 3–5 | 0.4 | 5/6 |
| 3.7 | 3 | 2 | 3–5 | 0.4 | 5/6 |
| 3.7 | 3 | 2 | 3–5 | 0.4 | 5/6 |
| 3.3 | 6 | 3 | 6 | 1 | 6/6 |

`rank` 1, 1, 3, 3, 3, 6 is the sequence the book describes on pp. 219–220. With `s_rank <= 5`, top 5 returns **all five** tuples ranked 1 or 3. The book's own example is two students tied for fifth giving six tuples.

### Grouping constructs (pp. 228–230)

| Construct | Groupings produced | Count |
|---|---|---|
| `group by A, B` | (A, B) | 1 |
| `rollup(A, B)` | (A, B), (A), () — prefixes | n + 1 = 3 |
| `rollup(A, B, C)` | (A,B,C), (A,B), (A), () | 4 |
| `cube(A, B, C)` | all subsets | 2ⁿ = 8 |
| `rollup(A), rollup(B, C)` | Cartesian product {(A),()} × {(B,C),(B),()} | 2 × 3 = 6 |
| `grouping sets ((B, C), (C, A))` | exactly those listed | 2 |

Check against Figure 5.19: skirt 8 + 35 + 10 = **53**, dress 20 + 10 + 5 = **35**, shirt 14 + 7 + 28 = **49**, pants 20 + 2 + 5 = **27**; 53 + 35 + 49 + 27 = **164**.

Use `grouping(A) = 1`, not `coalesce`, to relabel generated nulls as `'all'`.

## Illustrations

JDBC object lifecycle (pp. 185–193):

```
 DriverManager.getConnection(url, user, pw)
        |
        v
   Connection conn ---- setAutoCommit / commit / rollback / getMetaData -> DatabaseMetaData
        |
        +-- createStatement() ----------> Statement ---- executeUpdate(sql) -> int
        |                                     |
        |                                     +--------- executeQuery(sql)  -> ResultSet
        |
        +-- prepareStatement("..?..") --> PreparedStatement
        |                                     setString(1, v) / setInt(2, v)
        |                                     executeQuery() / executeUpdate()
        |
        +-- prepareCall("{call p(?)}") -> CallableStatement
                                              registerOutParameter(...)

   ResultSet rs:  while (rs.next()) { rs.getString("col"); rs.getFloat(2); }
                  rs.getMetaData() -> ResultSetMetaData (getColumnCount, getColumnName, getColumnTypeName)

   try-with-resources closes Connection and Statement; closing a Statement closes its ResultSets.
```

Fixed-point evaluation of `rec_prereq` for course CS-347 (Figure 5.13 data):

```
 prereq edges:  CS-347 -> CS-319 -> CS-101
                           |
                           +-> CS-315 -> CS-190 -> CS-101

 iteration 0 (base):   (CS-347, CS-319)               ... plus every other direct edge
 iteration 1:          (CS-347, CS-101), (CS-347, CS-315)
 iteration 2:          (CS-347, CS-190)
 iteration 3:          (CS-347, CS-101)   already present -> nothing new
                       => fixed point reached

 CS-347's prerequisites: CS-319, CS-315, CS-101, CS-190   (matches Figure 5.15)
```

Monotonicity, why `except` breaks it:

```
 Q(v) = r - v

 v = { }          Q(v) = r
 v = { t }        Q(v) = r - {t}     <- adding to v SHRANK the result
                                        so there is no well-defined "keep adding until stable"
```

Windows vs partitions (p. 223):

```
 years:     2015  2016  2017  2018  2019
 window "rows 2 preceding" ending at:
   2017:   [2015  2016  2017]
   2018:         [2016  2017  2018]          windows overlap:
   2019:               [2017  2018  2019]    2017 is in three windows

 partition by dept_name:
   Biology  | Comp. Sci. | Finance           each tuple in exactly one partition
```

The rollup lattice for `rollup(item_name, color)` and `cube(item_name, color)`:

```
             (item_name, color)                       (item_name, color)
                    |                                  /              \
              (item_name)                       (item_name)        (color)
                    |                                  \              /
                   ()                                         ()

         rollup: prefixes only                    cube: all subsets
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 5 | Elmasri & Navathe |
|---|---|---|
| Approaches to programming | Two: **dynamic SQL** (JDBC, ODBC, Python) and **embedded SQL** | Three in [Ch 10](../course_book/ch10-sql-programming-techniques.md) §10.1: embedded SQL, function-call libraries (SQL/CLI, JDBC), and a database programming language (PL/SQL, SQL/PSM) |
| Impedance mismatch | Called a "mismatch in the ways these languages manipulate data" (p. 184) | Named "impedance mismatch", split into type and structure mismatch (§10.1.2) |
| JDBC | Try-with-resources, `Statement` vs `PreparedStatement`, **SQL injection worked in detail**, metadata, `CallableStatement`, autocommit, LOB locators, row sets | §10.3.2 nine-step recipe with `PreparedStatement` and `ResultSet`; injection is deferred to E&N Ch 30 §30.4 |
| ODBC / SQL-CLI | ODBC with handles, `SQLBindCol`, conformance levels; CLI noted as similar | SQL/CLI in C with handle records (§10.3.1) |
| Embedded SQL | Brief: `EXEC SQL`, `:` host variables, cursors, trade-offs; most systems now use dynamic SQL | Detailed: `SQLCODE`/`SQLSTATE`, cursors with `FETCH` orientations, dynamic SQL with `PREPARE`/`EXECUTE` (§10.2.1–10.2.3) |
| SQLJ | Not covered | §10.2.4–10.2.5: `#sql`, named and positional iterators |
| Python | `psycopg2` example | Not covered |
| Stored procedures / PSM | Functions, procedures, **table functions**, overloading, loops, handlers, external routines and sandboxing, PL/SQL differences | §10.4: SQL/PSM syntax with `CALL`, loops and `LEAVE` |
| Triggers | §5.3: standard syntax, `before`/`after`, row and statement, transition tables, **"when not to use triggers"**, vendor differences | §7.2 brief SQL triggers; E&N Ch 26 §26.1 active-database theory (ECA model, Oracle syntax, design and implementation issues, statement- vs row-level) |
| Recursive queries | Iterative function **and** `with recursive`, fixed-point semantics, monotonicity rule | §7.1 recursive `WITH` example; Datalog recursion in E&N Ch 26 §26.5 |
| Ranking and windowing | `rank`, `dense_rank`, `percent_rank`, `cume_dist`, `row_number`, `ntile`, `partition by`, frame clauses | Not covered |
| Pivot, rollup, cube, grouping sets | §5.5.3–5.5.4 as SQL, with the full union equivalence and `grouping()` | E&N [Ch 29](../course_book/ch29-data-warehousing-and-olap.md) treats roll-up, drill-down, pivot and the data cube conceptually for warehouses, not as SQL syntax |

For Project 3, Silberschatz §5.1.1 is the more practical JDBC reference: it shows try-with-resources, the injection attack and its fix, and transaction control in one place. Elmasri §10.3.2 gives a tidy step list and a parallel treatment of SQLJ. Elmasri Ch 26 is better on the **theory** of active rules, and Silberschatz on the **practice** and on when to avoid triggers.

## Common pitfalls

- **Concatenating user input into SQL.** Even a harmless name like "O'Henry" breaks the query, and a crafted one returns or destroys data. Use prepared-statement parameters only (pp. 189–190).
- **Thinking a `Statement` is the SQL statement.** It is the object that ships SQL strings (p. 187).
- **Off-by-one in JDBC.** Parameter and column positions start at **1** (pp. 188, 191).
- **Forgetting that parameter bindings persist.** The second `executeUpdate()` in Figure 5.2 reuses `"Perry"`, `"Finance"`, `125000` (p. 188).
- **Leaking connections.** Explicit `close()` is skipped when an exception is thrown. Use try-with-resources (p. 187).
- **Assuming JDBC transactions span statements by default.** Autocommit is on until `setAutoCommit(false)` (p. 193). Python's DB API is the opposite: nothing is committed until `commit()` (p. 193).
- **Hard-coding a password in source code** is a security risk (p. 186).
- **Confusing embedded SQL with embedded databases.** The first is a way of reaching a server; the second has no server (p. 198).
- **Calling heavy user-defined functions on every tuple** of a large query can be slow (p. 200).
- **Treating `before` and `after` triggers as interchangeable.** Only `before` can repair the incoming row, and only `after` can use transition tables (pp. 208–210).
- **Reorder-style triggers that test only the new value** fire again on every later update below the minimum. Test that the value **crossed** the threshold (p. 210).
- **Writing triggers for things the DBMS already does**: cascades, materialized views, replication (pp. 210–212).
- **Recursive queries with aggregation, `not exists` or `except`** over the recursive view are nonmonotonic and not allowed (p. 218).
- **Expecting `rank() over …` to sort the output.** It does not. Add an outer `order by` (p. 219).
- **Expecting "top 5 by rank" to return 5 rows.** Ties can return more. Vendor `limit` returns exactly n with arbitrary tie-breaking (pp. 221–222).
- **Forgetting that nulls rank highest by default.** Use `nulls last` (p. 220).
- **Using `rows` when you mean `range`**, or the reverse, when sort values repeat (pp. 224, 226).
- **Replacing rollup nulls with `coalesce`**, which also relabels real nulls. Use `grouping()` (pp. 230–231).

## Self-check

1. Give the two reasons the book gives for needing a general-purpose language in addition to SQL.
2. What is the main distinction between embedded SQL and JDBC/ODBC, and why do most systems now use dynamic SQL?
3. What does `executeUpdate()` return for an `insert` and for a `create table`?
4. Show how the input `X' or 'Y' = 'Y` attacks a concatenated query, and what a prepared statement turns it into.
5. How do you run three statements as one transaction in JDBC?
6. What is the difference between `ResultSetMetaData` and `DatabaseMetaData`?
7. What is a table function, and how is it invoked?
8. Why can transition tables not be used with `before` triggers, and what are they used for?
9. Give three situations in which the book says triggers should be avoided.
10. What must every recursive view consist of, and which three constructs make a recursive query nonmonotonic?
11. Four tuples have ordering values 10, 20, 20, 30 (ascending). Give `rank`, `dense_rank`, `percent_rank` and `cume_dist` for the 20s.
12. How many groupings does `group by rollup(a), cube(b, c)` produce?

<details><summary>Answers</summary>

1. Not all queries can be expressed in SQL, which lacks the full expressive power of a general-purpose language. And nondeclarative actions such as printing a report, interacting with a user or sending results to a GUI cannot be done from within SQL (p. 183).
2. Embedded SQL needs a special **preprocessor** before compilation, which turns the SQL into host-language calls. JDBC and ODBC submit SQL strings at run time. Most systems prefer dynamic SQL because the preprocessor's generated code complicates debugging, and its constructs may clash with syntax added in later host-language versions (pp. 197–198).
3. The number of tuples inserted, and **zero** for a DDL statement such as `create table` (p. 187).
4. `"select * from instructor where name = '" + name + "'"` becomes `select * from instructor where name = 'X' or 'Y' = 'Y'`, whose `where` is always true, so the whole relation is returned. With a prepared statement the quotes are escaped: `… name = 'X\' or \'Y\' = \'Y'`, which matches nothing and returns the empty relation (pp. 189–190).
5. Call `conn.setAutoCommit(false)`, execute the three statements, then `conn.commit()`, or `conn.rollback()` on failure (p. 193).
6. `ResultSetMetaData` (from `rs.getMetaData()`) describes one query result: column count, names and types. `DatabaseMetaData` (from `conn.getMetaData()`) describes the database and DBMS: product and version, features, tables, columns, primary keys, foreign keys, limits (pp. 191–192).
7. A function declared `returns table (…)` that returns a relation. It works like a **parameterized view** and is used in `from`, as in `select * from table(instructor_of('Finance'))` (p. 200).
8. The book states the rule without a reason. Transition tables, from `referencing old table as` / `new table as`, hold all rows affected by a statement, so an `after` trigger, especially a `for each statement` one, can process them with a single SQL statement (pp. 209–210).
9. Any three of: implementing `on delete cascade` (use the foreign-key clause); maintaining materialized views (use built-in ones); replication (use built-in replication); and the risk of re-firing when loading backups or replaying on replicas. The book also warns about run-time errors failing the triggering statement and infinite trigger chains (pp. 210–213).
10. The **union** of a nonrecursive **base query** and a **recursive query** that uses the view. Nonmonotonic constructs: aggregation on the recursive view, `not exists` on a subquery using it, and `except` whose right-hand side uses it (pp. 217–218).
11. With n = 4: `rank` = 2 for both, since one tuple precedes them. `dense_rank` = 2. `percent_rank` = (2 − 1)/(4 − 1) = **1/3**. `cume_dist` = p/n with p = 3 tuples preceding or equal, so **3/4** (p. 221).
12. `rollup(a)` = {(a), ()} gives 2 groupings, and `cube(b, c)` = {(b,c), (b), (c), ()} gives 4. Multiple grouping constructs combine as a Cartesian product, so **2 × 4 = 8** (pp. 229–230).

</details>
