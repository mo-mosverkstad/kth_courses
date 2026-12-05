# Chapter 11 — Web Database Programming Using PHP

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 4: Database Programming Techniques · pp. 343–362
> **IV1351 relevance:** Peripheral to IV1351; complements Chapter 10's application-programming view.

## At a glance

- Chapter 10 used Java and C. This chapter shows how a *scripting language* (PHP) accesses databases to build Web interfaces (p. 343).
- *Dynamic Web pages* are pages where part of the content comes from a database or another data source. The content changes with the user's input, for example a flight number and a date (p. 343).
- PHP runs on the Web server (middle tier) and generates HTML for the browser (client tier). The DBMS sits in the bottom tier (p. 344). JavaScript, by contrast, runs on the client.
- Section 11.2 covers basic PHP: variables, strings, arrays, functions and the auto-global arrays `$_SERVER` and `$_POST`.
- Section 11.3 shows database access through the PEAR DB library: connecting, error checking, `query`, placeholders (`?`), `nextID`, `fetchRow` and `getAll` (pp. 353–357).
- Section 11.4 gives a short overview of related Java technologies: servlets, JSP, JavaScript and JSON (p. 358).

## Section by section

### 11.1 A Simple PHP Example

- PHP is an open source, general-purpose scripting language. Its interpreter is written in C, so it runs on nearly every platform. It has libraries for Oracle, MySQL, SQL Server and any ODBC-compliant system (p. 344).
- Program segment P1 (Figure 11.1) prints a name-entry form. When the user submits a name, it prints "Welcome, <name>" (p. 345).
- Only the text between `<?php` and `?>` is processed. Text outside these tags is printed as is, so PHP can be embedded in a larger HTML file. Comments use `//` or `#` for one line and `/* ... */` for several.
- `$_POST` is an auto-global array holding the form values. It is keyed by the `name` attribute of the input field.
- `$_SERVER['PHP_SELF']` is the path of the PHP file being executed. Using it as the form's `action` makes the same file run again after the user submits.
- The same program sends different HTML depending on which conditional path it takes. This is how PHP creates dynamic pages (p. 346).

### 11.2 Overview of Basic Features of PHP

- This is not a full treatment of PHP. It covers only the features needed for the database access in Section 11.3 (pp. 346–347).

### 11.2.1 PHP Variables, Data Types, and Programming Constructs

- Variable names start with `$` and contain letters, digits and `_`. They are case sensitive and cannot start with a digit. Variables are untyped: the type comes from the assigned value and can change. Assignment uses `=` (p. 347).
- Three main forms of strings: single-quoted (literal, `\'` escapes a quote), double-quoted (variables are *interpolated*, that is, replaced by their values), and here documents (text between `<<<DOCNAME` and a line holding only `DOCNAME`, also interpolated, convenient for multi-line text).
- Quotes must be straight (`'` or `"`), not curly quotes produced by a word processor (p. 348).
- `.` concatenates strings (`'abc' . 'efg'`). `strtolower` converts to lowercase, `ucwords` capitalizes each word, and `printf` formats numbers. Use single quotes for literal text, double quotes or here documents for interpolation, and here documents for large multi-line blocks.
- Integer and floating-point types, loops, `if`, and comparison operators (`==`, `!=`, `>`, `>=`, `<`, `<=`) all follow C rules. Numeric zero and the blank string are false. Every other value is true.

### 11.2.2 PHP Arrays

- Arrays hold lists. A 1-D array can hold the choices of a pull-down menu. Query results use 2-D arrays: the first dimension is the rows, the second is the columns (p. 348).
- A *numeric array* uses integer indexes starting at 0. An *associative array* stores `key => value` pairs with unique keys. Elements can themselves be arrays, and arrays have no size limit (p. 349).
- Assigning to an existing key updates its value, and assigning to a new key appends an element at the end. Assigning a non-array value to an array variable discards the array contents.
- Two ways to loop: `foreach ($a as $key => $value)` and a `for` loop bounded by `count($a)`. The example builds an HTML table with alternating row colors using `$i % 2`.
- `sort` sorts by element values, not by keys. In associative arrays each key stays paired with its value after sorting (p. 350).

### 11.2.3 PHP Functions

- Functions structure the code and let it be reused. PHP5's object-oriented features are not covered (p. 350).
- P1′ (Figure 11.4) rewrites P1 using `display_welcome()` and `display_empty_form()`. Neither function takes arguments or returns a value.
- `course_instructor($course, $teaching_assignments)` (Figure 11.5) uses `array_key_exists` and returns one of two strings (pp. 351–352).
- Arguments are passed *by value* (copied), so the function cannot change the caller's array. A function can return any type, using `return`.
- Variables inside a function are local, even if a global variable has the same name. Globals are reached through `$GLOBALS['abc']` (p. 352).

### 11.2.4 PHP Server Variables and Forms

- `$_SERVER` entries listed by the book (pp. 352–353): `SERVER_NAME` (the server's site name or URL), `REMOTE_ADDRESS` (the client's IP address), `REMOTE_HOST` (the client's host name), `PATH_INFO` (the URL part after a trailing `/`), `QUERY_STRING` (the parameters after `?`) and `DOCUMENT_ROOT` (the root directory of client-accessible files).
- `$_POST` holds the values the user submitted through `<INPUT>` and similar tags. Its keys are the inputs' `name` attributes (p. 353).

### 11.3 Overview of PHP Database Programming

- PHP is a further technique besides those in Chapter 10 (embedded SQL, JDBC, SQL/CLI/ODBC, SQLJ). It suits Web interfaces for searching and updating databases (p. 353).
- *PEAR* (PHP Extension and Application Repository) is a collection of PHP libraries. Its *PEAR DB* library provides database access to Oracle, MySQL, SQLite, SQL Server and other systems.

### 11.3.1 Connecting to a Database

- Load the library with `require 'DB.php';`, then call its functions as `DB::<function_name>` (p. 353).
- Connection string format: `<DBMS software>://<user account>:<password>@<database server>` (p. 354).
- DBMS identifiers: `mysql` (and `mysqli` from version 4.1.2), `oci8` (Oracle 7/8/9), `sqlite`, `mssql`, `msql` (Mini SQL), `ifx` (Informix), `sybase`, and `odbc`. The list is not exhaustive.
- The connection is stored in a variable (`$d`) used for every later operation on that database. `DB::isError($d)` checks whether an operation succeeded, `die(...)` stops the program, and `$d->getMessage()` returns the error message (p. 355).
- `$d->query(sql)` sends most SQL statements, including DDL such as `CREATE TABLE`. The result goes into a query variable (`$q`).
- `$d->setErrorHandling(PEAR_ERROR_DIE)` replaces checking after every call. Any later error on `$d` stops the program and prints the default message.

### 11.3.2 Collecting Data from Forms and Inserting Records

- Web forms collect data, for example for buying a plane ticket, and store it as a database record. In the example, `emp_name`, `emp_job` and `emp_dno` come from `$_POST` and are inserted into `EMPLOYEE` (pp. 355–356).
- `$d->nextID('EMPLOYEE')` produces a sequence of unique values used as the record identifier `Emp_id`. This is similar to the system-generated OIDs in Chapter 12.
- Interpolating form values straight into the SQL string "may allow malicious strings to be entered that can alter the INSERT command." The safer form uses *placeholders* (`?`). `query` takes the SQL text plus an array whose values replace the placeholders in order.

### 11.3.3 Retrieval Queries from Database Tables

- Figure 11.7 shows three styles (pp. 356–357): a simple query looped with `while ($r = $q->fetchRow())`, where `fetchRow` returns the next row and controls the loop; a *dynamic query* with two `?` placeholders filled from form input; and `$d->getAll(sql)`, which loads the whole result into one variable for a `foreach` loop.
- The row variable `$r` is indexed by column position (`$r[0]`, `$r[1]`, ...). It plays the role of the cursors and iterators in Chapters 10 and 12 (p. 357).

### 11.4 Brief Overview of Java Technologies for Database Web Programming

- PHP is a conduit between the user and the database: it collects form input, formulates and submits queries, and builds HTML from the results. Java has components on both the server and the client, plus standards for exchanging data objects (p. 358).
- **Java Servlets:** Java objects on the Web server that manage client interaction. They keep session information and query results until the client session ends.
- **Java Server Pages (JSP):** server-side scripting that produces dynamic pages, similar to PHP, but can be combined with Java code.
- **JavaScript:** a scripting language developed separately from Java. It can run on the client or on the server.
- **JSON (JavaScript Object Notation):** a text-based format for data objects using attribute-value pairs. It is an alternative to XML and is the data model of some NOSQL systems such as MongoDB (Chapter 24). JDBC and SQLJ were covered in Chapter 10.

### 11.5 Summary

- The chapter showed how to turn database data into Web page elements with PHP: language basics, arrays and strings, and PEAR DB commands for creating tables, inserting records and retrieving them. PHP runs on the server, while some other scripting languages run on the client. Related Java technologies were introduced briefly (p. 358).

## Key terms

| Term | Meaning |
|---|---|
| Static Web page | A page of fixed HTML text and objects |
| Dynamic Web page | A page whose content is partly extracted from databases or other sources, and so varies by interaction (p. 343) |
| PHP | "PHP Hypertext Processor" (originally Personal Home Page). An open source, server-side scripting language |
| Auto-global variable | A predefined array available everywhere, for example `$_POST`, `$_SERVER`, `$GLOBALS` |
| `$_POST` | Form input values, keyed by the input's `name` attribute |
| `$_SERVER` | Information about the server and client, for example `PHP_SELF`, `SERVER_NAME` |
| Interpolation | Replacing `$var` with its value inside double-quoted strings or here documents |
| Here document | A multi-line string delimited by `<<<NAME` ... `NAME` |
| Numeric array | An array indexed by integers 0, 1, 2, ... |
| Associative array | An array of unique `key => value` pairs |
| PEAR / PEAR DB | The PHP Extension and Application Repository, and its database access library |
| Connection string | `<DBMS>://<user>:<password>@<server>` passed to `DB::connect` |
| Placeholder | A `?` in an SQL string, filled from an array argument. Guards against malicious input |
| `nextID` | Generates unique sequence values for a table, used as record identifiers |
| `fetchRow` / `getAll` | Fetch the next result row / fetch all rows into one array |
| Servlet | A Java object on the Web server that manages a client session and its query results |
| JSP | Java Server Pages, server-side scripting combined with Java code |
| JSON | A text-based attribute-value format for exchanging data objects. An alternative to XML |

## Highlights — must know

**Static vs dynamic pages.** Basic HTML produces static pages. Interactive applications need dynamic pages. In the airline example, the user enters a flight number and date, the program queries the airline database, and the result is returned as HTML (p. 343).

**Three-tier placement.** The browser is the client tier. The Web server running PHP is the middle tier. The DBMS is the bottom-tier database server (p. 344).

**The basic PHP example (Figure 11.1, P1, p. 345).** On the first visit `$_POST['user_name']` is empty, so the form is printed. After submission the same file runs again and prints the greeting.

```php
<?php
// Printing a welcome message if the user submitted their name
// through the HTML form
if ($_POST['user_name']) {
    print("Welcome, ");
    print($_POST['user_name']);
}
else {
    // Printing the form to enter the user name since no name has
    // been entered yet
    print <<<_HTML_
<FORM method="post" action="$_SERVER['PHP_SELF']">
Enter your name: <input type="text" name="user_name">
<BR/>
<INPUT type="submit" value="SUBMIT NAME">
</FORM>
_HTML_;
}
?>
```

**Arrays (Figure 11.3, p. 349).**

```php
$teaching = array('Database' => 'Smith', 'OS' => 'Carrick',
                  'Graphics' => 'Kam');
$teaching['Graphics'] = 'Benson'; $teaching['Data Mining'] = 'Li';
sort($teaching);
foreach ($teaching as $key => $value) {
    print " $key : $value\n";
}
$courses = array('Database', 'OS', 'Graphics', 'Data Mining');
$alt_row_color = array('blue', 'yellow');
for ($i = 0, $num = count($courses); $i < $num; $i++) {
    print '<TR bgcolor="' . $alt_row_color[$i % 2] . '">';
    print "<TD>Course $i is</TD><TD>$courses[$i]</TD></TR>\n";
}
```

**Function with arguments and return value (Figure 11.5, p. 351).**

```php
function course_instructor($course, $teaching_assignments) {
    if (array_key_exists($course, $teaching_assignments)) {
        $instructor = $teaching_assignments[$course];
        RETURN "$instructor is teaching $course";
    }
    else {
        RETURN "there is no $course course";
    }
}
$x = course_instructor('Database', $teaching);              // Smith is teaching Database
$x = course_instructor('Computer Architecture', $teaching); // there is no Computer Architecture course
```

**Connect, create, insert (Figure 11.6, p. 354).** Lines 10–12 interpolate form values into the SQL text, which is unsafe. Lines 13–15 use placeholders instead.

```php
require 'DB.php';
$d = DB::connect('oci8://acct1:pass12@www.host.com/db1');
if (DB::isError($d)) { die("cannot connect - " . $d->getMessage()); }

$q = $d->query("CREATE TABLE EMPLOYEE
                  (Emp_id INT, Name VARCHAR(15), Job VARCHAR(10), Dno INT);");
if (DB::isError($q)) { die("table creation not successful - " . $q->getMessage()); }

$d->setErrorHandling(PEAR_ERROR_DIE);

// Unsafe: form values interpolated into the SQL text
$eid = $d->nextID('EMPLOYEE');
$q = $d->query("INSERT INTO EMPLOYEE VALUES
                ($eid, $_POST['emp_name'], $_POST['emp_job'], $_POST['emp_dno'])");

// Safer: placeholders filled from an array, in order
$eid = $d->nextID('EMPLOYEE');
$q = $d->query('INSERT INTO EMPLOYEE VALUES (?, ?, ?, ?)',
               array($eid, $_POST['emp_name'], $_POST['emp_job'], $_POST['emp_dno']));
```

**Retrieval (Figure 11.7, p. 357).**

```php
$q = $d->query('SELECT Name, Dno FROM EMPLOYEE');
while ($r = $q->fetchRow()) {
    print "employee $r[0] works for department $r[1] \n";
}

// Dynamic query: selection conditions come from user input
$q = $d->query('SELECT Name FROM EMPLOYEE WHERE Job = ? AND Dno = ?',
               array($_POST['emp_job'], $_POST['emp_dno']));
print "employees in dept $_POST['emp_dno'] whose job is $_POST['emp_job']: \n";
while ($r = $q->fetchRow()) {
    print "employee $r[0] \n";
}

// Whole result in one variable
$allresult = $d->getAll('SELECT Name, Job, Dno FROM EMPLOYEE');
foreach ($allresult as $r) {
    print "employee $r[0] has job $r[1] and works for department $r[2] \n";
}
```

**Other technologies (p. 358).** The book's overview covers only servlets (server-side session state), JSP (PHP-like scripting combined with Java), JavaScript (client or server) and JSON (text-based attribute-value data exchange). JDBC and SQLJ belong to Chapter 10. The chapter does not discuss Java EE or AJAX.

## Illustrations

Three-tier flow of a PHP request (pp. 344–346):

```
 CLIENT TIER              MIDDLE TIER (Web server)            BOTTOM TIER
+-------------+  HTTP    +---------------------------+  SQL   +-------------+
| Web browser | -------> | PHP interpreter           | -----> | DBMS server |
|  (HTML form)|  POST    |  greeting.php             |        | (Oracle,    |
|             |  values  |  $_POST, $_SERVER         |        |  MySQL, ...)|
|             |          |  PEAR DB: DB::connect,    | <----- |             |
|             | <------- |   query, fetchRow, getAll |  rows  |             |
| displays    |  dynamic |  builds HTML from results |        |             |
| the page    |  HTML    +---------------------------+        +-------------+
+-------------+
```

## Common pitfalls

- Building SQL by interpolating `$_POST` values into the query string. Malicious input can alter the command, so use `?` placeholders with an array argument (p. 356).
- Expecting interpolation in single-quoted strings. Only double-quoted strings and here documents interpolate. Also, a here document's closing name must stand alone on its own line (pp. 346–347).
- Expecting a function to modify an array argument. Arguments are passed by value. Likewise, a global variable is not visible inside a function unless accessed through `$GLOBALS` (p. 352).
- Assuming `sort` sorts by key. It sorts by value. Assigning a scalar to an array variable discards the array (pp. 349–350).
- Skipping error checks after database calls. Check with `DB::isError` after each call, or set `setErrorHandling(PEAR_ERROR_DIE)` once (p. 355).

## Self-check

1. What makes a Web page "dynamic" in the book's sense?
2. In which tier does PHP run, and how does that differ from JavaScript?
3. Why does P1 use `$_SERVER['PHP_SELF']` as the form's `action`?
4. Name the three main ways to write strings in PHP, and say which ones interpolate variables.
5. What is the difference between a numeric and an associative array, and what does `sort` sort on?
6. Give the format of the PEAR DB connection string and the identifier the book uses for Oracle.
7. Why are placeholders preferred over interpolating form values into an INSERT?
8. How do `fetchRow` and `getAll` differ when processing a query result?

<details><summary>Answers</summary>

1. Part of its content is extracted from databases or other data sources, so it differs with each interaction, for example a different flight or date (p. 343).
2. On the middle-tier Web server, where it generates HTML. JavaScript is downloaded with the page and runs on the client (p. 344).
3. So that the same PHP file is processed again once the user submits the form. On that second run `$_POST['user_name']` is set, and the greeting is printed (p. 346).
4. Single-quoted strings (no interpolation), double-quoted strings, and here documents. The last two interpolate (p. 347).
5. A numeric array uses integer indexes from 0. An associative array uses unique keys (`key => value`). `sort` sorts by element value, not by key (pp. 349–350).
6. `<DBMS software>://<user account>:<password>@<database server>`. Oracle is `oci8`, as in `oci8://acct1:pass12@www.host.com/db1` (p. 354).
7. Interpolated values can contain malicious strings that alter the SQL command. With `?` placeholders, the values are supplied separately in an array and substituted in order (p. 356).
8. `fetchRow` returns the next row of the query result on each call, typically in a `while` loop. `getAll` loads all rows into one variable, which is then looped over with `foreach` (p. 357).

</details>
