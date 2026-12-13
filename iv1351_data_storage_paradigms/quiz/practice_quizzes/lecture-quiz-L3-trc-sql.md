# Lecture Quiz L3 — Tuple Relational Calculus and SQL

**22 questions · 11.3 points.** Built slide by slide from lecture 3 (`3.sql.pdf`, 45 slides).
Every question cites the slides it tests. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

TRC is written in the slide's notation: `{ t | P(t) }`, `t[attr]`, `∃b ∈ Book( … )`, `∀u ∈ course( … ⇒ … )`.
SQL is PostgreSQL unless a question says otherwise. Every result was computed with SQLite from Python.

---

## Reference data

The lecture's own schemas: **Book / Author** (slides 18–19, 24–25, 37–41), **Sales** (slides 24–28,
38–41), **Customer** (slides 30–35), **EMPLOYEE** (slide 26). The slides call the Book column
`category` (slide 7) and `genre` (slides 25, 38, 41); here it is `genre`. The slides call the Sales
column `Book` (slide 27) and `BookID` (slides 38–41); here it is `BookID`. Author nationality is
`country` (slide 7 calls it `country`, slide 27 `origin`, slide 37 `Nationality`).

```
  Author                           Book  (Book.Author → Author.ID, the slide's AUTHORFK)
  ┌────┬────────┬─────────┐        ┌──────┬──────────────┬─────────┬──────────┬────────┬───────┬────────┐
  │ ID │ name   │ country │        │ ISBN │ title        │ genre   │ language │ copies │ price │ Author │
  ├────┼────────┼─────────┤        ├──────┼──────────────┼─────────┼──────────┼────────┼───────┼────────┤
  │ A1 │ Astrid │ Swe     │        │ B1   │ Dark Fjord   │ horror  │ Eng      │   12   │  150  │ A1     │
  │ A2 │ Dante  │ Ita     │        │ B2   │ Ghost Pier   │ horror  │ Ita      │    4   │   90  │ A2     │
  │ A3 │ Elsa   │ Ita     │        │ B3   │ Roman Hearts │ romance │ Ita      │    7   │  120  │ A2     │
  │ A4 │ Mark   │ US      │        │ B4   │ Love in Lund │ romance │ Eng      │    3   │   80  │ A5     │
  │ A5 │ Selma  │ Swe     │        │ B5   │ Mars Base    │ scifi   │ Eng      │    9   │  200  │ A4     │
  │ A6 │ Gianni │ Ita     │        │ B6   │ Moon Port    │ scifi   │ Ita      │    5   │  110  │ A3     │
  └────┴────────┴─────────┘        │ B7   │ Venice Kiss  │ romance │ Ita      │   15   │   95  │ A3     │
                                   │ B8   │ Cold Code    │ scifi   │ Eng      │    6   │  NULL │ A5     │
                                   └──────┴──────────────┴─────────┴──────────┴────────┴───────┴────────┘
  Sales
  ┌────────┬────────┬────────────┐   Customer
  │ BookID │ amount │ Date       │   ┌──────┬───────────────┬───────────────┬──────────────┐
  ├────────┼────────┼────────────┤   │ ID   │ Name          │ PersonalNum   │ address      │
  │ B1     │   6    │ 2025-11-03 │   ├──────┼───────────────┼───────────────┼──────────────┤
  │ B1     │   8    │ 2025-11-04 │   │ 1001 │ Ada Lund      │ 19900101-1111 │ Storvägen    │
  │ B1     │   1    │ 2025-11-04 │   │ 1002 │ Bertil Ek     │ 19850505-2222 │ Kungsgatan 4 │
  │ B2     │   2    │ 2025-11-05 │   │ 1003 │ Mia Ek        │ 20010202-3333 │ NULL         │
  │ B5     │   9    │ 2025-11-02 │   │ 1004 │ Karin Carbone │ 19770707-4444 │ Hackervägen  │
  │ B5     │   2    │ 2025-11-04 │   └──────┴───────────────┴───────────────┴──────────────┘
  │ B6     │   3    │ 2025-11-04 │
  │ B4     │   6    │ 2025-11-06 │   HACKED_ACCOUNTS            EMPLOYEE
  └────────┴────────┴────────────┘   ┌──────┬───────────────┐  ┌─────────┬───────┬─────┬───────────┐
                                     │ ID   │ Name          │  │ Fname   │ Lname │ Ssn │ Super_ssn │
                                     ├──────┼───────────────┤  ├─────────┼───────┼─────┼───────────┤
                                     │ 2001 │ lucia carbone │  │ Anna    │ Berg  │ 111 │ NULL      │
                                     │ 2002 │ Sven Berg     │  │ Bo      │ Ek    │ 222 │ 111       │
                                     └──────┴───────────────┘  │ Cecilia │ Falk  │ 333 │ 222       │
                                                               │ David   │ Holm  │ 444 │ 222       │
                                                               │ Eva     │ Lind  │ 555 │ NULL      │
                                                               │ Filip   │ Nord  │ 666 │ 555       │
                                                               │ Gustav  │ Wik   │ 777 │ 333       │
                                                               └─────────┴───────┴─────┴───────────┘
```

Each question starts from this state unless it says otherwise.

---

## Q1. Where SQL and Relational Calculus sit (0.4 pts) · slides 2–4

**(a)** Slide 2 draws a five-layer stack. Number the layers from top (1) to bottom (5).

```
  ___  Relational Model
  ___  Actual Data: Memory, Files, Disks etc.
  ___  Applications
  ___  SQL
  ___  RDBMS - Relational Database Management System
```

**(b)** Mark all statements that match slides 3–4.

```
[ ]  A. Slide 3 labels SQL "Structured Query Language", "Declarative", for "Data Definition
        and Manipulation".
[ ]  B. Relational Calculus is procedural: the user lists the operations in the order the
        DBMS must run them.
[ ]  C. The lecture names two variants of Relational Calculus: Tuple-Relational Calculus (TRC)
        and Domain-Relational Calculus (DRC).
[ ]  D. RC lets the user describe the intended relational outcome; the slide calls this an
        "intensional definition".
[ ]  E. In slide 2's stack the relational model is implemented on top of SQL.
```

---

## Q2. The shape of a TRC query (0.4 pts) · slide 5

The slide's Books/'Paris' example, rewritten for Author:

```
  { t | ∃a ∈ Author ( t[name] = a[name] ∧ a[country] = 'Ita' ) }
```

**(a)** Mark all statements that are correct under slide 5's definitions.

```
[ ]  A. "∃a ∈ Author" is what the slide calls part 1, "variable binding".
[ ]  B. "( t[name] = a[name] ∧ a[country] = 'Ita' )" is what the slide calls part 2,
        "predicate logic".
[ ]  C. t is a bound variable and a is a free variable.
[ ]  D. The result tuples t have the three attributes ID, name, country, because a ranges
        over Author.
[ ]  E. The expression corresponds to  π_name σ_country='Ita' (Author).
```

**(b)** Result on the Reference data:   { ______________________ }

---

## Q3. TRC formal syntax (0.5 pts) · slide 6

Slide 6 gives the grammar (copyright Klas Segeljakt):

```
  e ::= { t | P(t) }
  P ::= a | ¬P | (P) | P ∨ P | P ∧ P | P ⇒ P | ∃s ∈ r(P(s)) | ∀s ∈ r(P(s))
  a ::= s ∈ r              # Tuple variable
      | s[x] θ u[y]        # Tuple–tuple comparison
      | s[x] θ c           # Tuple–constant comparison
  θ ::= < | ≤ | = | ≠ | > | ≥
```

Match each string to the production that generates it **at the top level**. A letter may be used
more than once.

```
  1. b ∈ Book                                              ─►  ____
  2. b[Author] = a[ID]                                     ─►  ____
  3. b[copies] ≥ 10                                        ─►  ____
  4. ¬(b[genre] = 'horror')                                ─►  ____
  5. ∀s ∈ Book( s[genre] = 'scifi' ⇒ b[copies] > s[copies] ) ─► ____
  6. b[price] > a[price] * 2                               ─►  ____
  7. b[title] LIKE 'Moon%'                                 ─►  ____

  A  atom: tuple variable (s ∈ r)        D  formula: negation
  B  atom: tuple–tuple comparison         E  formula: universal quantification
  C  atom: tuple–constant comparison      F  not derivable from this grammar
```

---

## Q4. The slide's "English horror and Italian romance" query (0.6 pts) · slides 7, 27

Slide 7's first example, with `category` written `genre`, exactly as printed (note the `∧`
between the two quantified parts):

```
  { t | ∃b ∈ Book( t[ISBN] = b[ISBN] ∧ b[genre] = 'horror'  ∧ b[language] = 'Eng' )
      ∧ ∃u ∈ Book( t[ISBN] = u[ISBN] ∧ u[genre] = 'romance' ∧ u[language] = 'Ita' ) }
```

**(a)** Evaluate it literally on the Reference Book table (ISBN is the primary key).

```
  result = { ______________ }
```

**(b)** Replace the middle `∧` by `∨`. Result:   { ______________ }

**(c)** Mark all SQL queries that return exactly the `∨` version from (b).

```
[ ]  A. SELECT ISBN FROM Book WHERE genre = 'horror'  AND language = 'Eng'
        UNION
        SELECT ISBN FROM Book WHERE genre = 'romance' AND language = 'Ita';

[ ]  B. SELECT ISBN FROM Book WHERE genre = 'horror'  AND language = 'Eng'
        INTERSECT
        SELECT ISBN FROM Book WHERE genre = 'romance' AND language = 'Ita';

[ ]  C. SELECT ISBN FROM Book
        WHERE (genre = 'horror' OR genre = 'romance') AND (language = 'Eng' OR language = 'Ita');

[ ]  D. SELECT ISBN FROM Book
        WHERE genre = 'horror' AND language = 'Eng' OR genre = 'romance' AND language = 'Ita';
```

**(d)** The literal `∧` version from (a) corresponds to which slide-27 set operator?

```
( ) UNION        ( ) INTERSECT        ( ) EXCEPT
```

---

## Q5. "Italian authors who have not written any horror book" (0.6 pts) · slides 7, 37, 39

Slide 7's second example, with `authorID` written `ID`/`Author` as in the Reference data:

```
  { t | ∃a ∈ Author( t[name] = a[name] ∧ a[country] = 'Ita'
                     ∧ ∄b ∈ Book( a[ID] = b[Author] ∧ b[genre] = 'horror' ) ) }
```

**(a)** Result on the Reference data:   { ______________ }

**(b)** Mark all SQL queries that return the same result on the Reference data.

```
[ ]  A. SELECT A.name FROM Author AS A
        WHERE A.country = 'Ita'
          AND NOT EXISTS (SELECT * FROM Book AS B
                          WHERE B.Author = A.ID AND B.genre = 'horror');

[ ]  B. SELECT DISTINCT A.name FROM Author AS A, Book AS B
        WHERE B.Author = A.ID AND A.country = 'Ita' AND B.genre <> 'horror';

[ ]  C. SELECT A.name FROM Author AS A
        WHERE A.country = 'Ita'
          AND A.ID NOT IN (SELECT B.Author FROM Book AS B WHERE B.genre = 'horror');

[ ]  D. SELECT A.name FROM Author AS A
        WHERE A.country = 'Ita'
          AND NOT EXISTS (SELECT * FROM Book AS B WHERE B.genre = 'horror');
```

**(c)** Now set `Book.Author = NULL` for B2 (what `ON DELETE SET NULL` would do). Fill in.

```
  TRC result         { ______________ }
  query A returns    { ______________ }
  query C returns    { ______________ }
```

---

## Q6. Universal quantification and implication (0.6 pts) · slide 8

Slide 8 (from Silberschatz 27.1): *"Find all students who have taken all courses offered in the
Biology Department"*.

```
  { t | ∃r ∈ student( r[ID] = t[ID] ) ∧
        ( ∀u ∈ course( u[dept_name] = 'Biology' ⇒
              ∃s ∈ takes( t[ID] = s[ID] ∧ s[course_id] = u[course_id] ) ) ) }
```

```
  student      course                          takes
  ┌────┐       ┌───────────┬────────────┐      ┌────┬───────────┐
  │ ID │       │ course_id │ dept_name  │      │ ID │ course_id │
  ├────┤       ├───────────┼────────────┤      ├────┼───────────┤
  │ 1  │       │ BIO101    │ Biology    │      │ 1  │ BIO101    │
  │ 2  │       │ BIO202    │ Biology    │      │ 1  │ BIO202    │
  │ 3  │       │ CS100     │ Comp. Sci. │      │ 1  │ CS100     │
  │ 4  │       └───────────┴────────────┘      │ 2  │ BIO101    │
  └────┘                                       │ 3  │ BIO101    │
                                               │ 3  │ BIO202    │
                                               │ 4  │ CS100     │
                                               └────┴───────────┘
```

```
  (a) Result:                                              { ________ }

  (b) Free variable(s): ________     Bound variable(s): ________

  (c) Replace the highlighted ⇒ by ∧. Result:              { ________ }

  (d) Back to ⇒. Delete BIO101 and BIO202 from course
      (only CS100 is left). Result:                        { ________ }
```

---

## Q7. Safety and the cost of declarativity (0.4 pts) · slides 9–10

**(a)** Mark all expressions that are **unsafe** (their result is not limited to values in the
database, so it can be infinite).

```
[ ]  E1. { t | t ∈ Book ∧ t[copies] > 10 }
[ ]  E2. { t | t[copies] > 10 }
[ ]  E3. { t | ∃b ∈ Book( t[ISBN] = b[ISBN] ) ∨ t[name] = 'Elsa' }
[ ]  E4. { t | ∃a ∈ Author( t[name] = a[name] ∧ ¬∃b ∈ Book( b[Author] = a[ID] ) ) }
[ ]  E5. { t | ¬∃a ∈ Author( t[name] = a[name] ) }
```

**(b)** Mark all statements that match slides 9–10.

```
[ ]  A. The slide lists three costs of declarativity: somewhat verbose syntax, closer to math
        than natural language, and the restriction to safe expressions.
[ ]  B. The slide states that Relational Algebra and Relational Calculus are equivalent
        expression-wise.
[ ]  C. SQL is built only on Relational Calculus and takes nothing from Relational Algebra.
[ ]  D. Every expression that follows the slide-6 grammar is automatically safe.
[ ]  E. Slide 9 points to an online evaluator (RC-Eval) for trying out relational calculus.
```

---

## Q8. Write the TRC for these SQL queries (0.6 pts) · slides 5–8, 24, 38

Use the slide's notation (`{ t | … }`, `t[attr]`, `∃x ∈ R( … )`, `∀x ∈ R( … ⇒ … )`).

```sql
-- (a)  slide 24's join, restricted to Swedish authors
SELECT Book.title, Author.name
FROM   Book, Author
WHERE  Book.Author = Author.ID AND Author.country = 'Swe';

-- (b)  slide 38: "Books with more copies than all science fiction books"
SELECT ISBN
FROM   Book
WHERE  copies > ALL (SELECT copies FROM Book WHERE genre = 'scifi');
```

```
  (a) TRC: ______________________________________________________________

      Number of result tuples on the Reference data: ____

  (b) TRC: ______________________________________________________________

      Result on the Reference data: { ________ }
```

---

## Q9. Why SQL, its history, its core semantics (0.4 pts) · slides 11–13

**(a)** Mark all statements that the slides make.

```
[ ]  A. SQL comes from SEQUEL and was prototyped in System R at IBM Research.
[ ]  B. SQL is a "Golden Standard" today by ANSI/ISO.
[ ]  C. Like Relational Calculus, SQL focuses on HOW the result is computed, not on WHAT.
[ ]  D. "Agile Choice": switching between DBMSs needs almost no change to SQL.
[ ]  E. SQL is "embeddable" in programming languages such as Java and C++.
[ ]  F. SQL was first prototyped in Oracle DB, and SQL:2016 is marked "least supported".
```

**(b)** Slide 13: match each relational-model term to its SQL counterpart.

```
  1. Relation                                            ─►  ____
  2. Attribute                                           ─►  ____
  3. Tuple                                               ─►  ____
  4. maintains all meta-information (each table schema)  ─►  ____
  5. virtual table                                       ─►  ____

  Choices:  Row    Column    Table    View    Database Catalog
```

---

## Q10. CREATE SCHEMA, types, schema lookups, ALTER (0.5 pts) · slides 14, 16, 33–34

**(a)** Mark all statements that match the slides.

```
[ ]  A. CREATE TABLE creates a base table; base tables are materialised (in files).
[ ]  B. CREATE SCHEMA must be run before the first CREATE TABLE.
[ ]  C. CREATE SCHEMA is optional (default INFORMATION_SCHEMA); its main purpose is to assign
        a user as an owner.
[ ]  D. An attribute name must be unique across the whole database.
[ ]  E. The slide's Boolean type has the values True, False or …Unknown.
[ ]  F. CREATE DOMAIN ISBN11 AS CHAR(11); defines a custom type that columns can use.
```

**(b)** Slide 33: write the DBMS (SQLite, PostgreSQL or MySQL) for each command.

```
  1. .tables          ─►  ____________      4. DESCRIBE Book    ─►  ____________
  2. \d Book          ─►  ____________      5. .schema Book     ─►  ____________
  3. SHOW TABLES      ─►  ____________
```

**(c)** Slide 34's line run against the 4-row Reference Customer table:

```sql
ALTER TABLE Customer ADD COLUMN email VARCHAR(32) NOT NULL;
```

```
( )  Accepted; email is NULL in the 4 existing rows.
( )  Accepted; email is the empty string '' in the 4 existing rows.
( )  Rejected: the 4 existing rows would get no value, which violates NOT NULL.
     Adding a DEFAULT (e.g. DEFAULT 'none') makes it succeed.
```

---

## Q11. CREATE TABLE Book with the slide's constraints (0.6 pts) · slides 15, 17–19

**(a)** Fill in the five blanks with the slide's syntax.

```sql
CREATE TABLE Book (
  ISBN     CHAR(13) NOT NULL ________ ,            -- (1) single-attribute primary key
  title    VARCHAR(40) NOT NULL,
  genre    VARCHAR(10),
  language CHAR(3),
  copies   INT NOT NULL ________ ________ ,        -- (2) 1 if omitted   (3) only 1..99
  price    INT,
  Author   CHAR(2),
  CONSTRAINT AUTHORFK
    ________ (Author) ________ Author(ID)          -- (4)  (5)
    ON DELETE SET NULL  ON UPDATE CASCADE );
```

**(b)** With that table holding the Reference rows, each INSERT runs **on its own**. Write
**OK** (and the stored `copies` value) or **REJ** (and the constraint that rejects it).

```sql
a) INSERT INTO Book (ISBN, title, Author)         VALUES ('B9', 'Fresh Snow', 'A1');
b) INSERT INTO Book (ISBN, title, copies, Author) VALUES ('B9', 'Fresh Snow', 0, 'A1');
c) INSERT INTO Book (ISBN, title, copies, Author) VALUES ('B9', 'Fresh Snow', NULL, 'A1');
d) INSERT INTO Book (ISBN, title, copies, Author) VALUES ('B9', 'Fresh Snow', 5, 'A7');
e) INSERT INTO Book (ISBN, title, copies, Author) VALUES ('B9', 'Fresh Snow', 5, NULL);
f) INSERT INTO Book (ISBN, title, copies, Author) VALUES ('B3', 'Fresh Snow', 5, 'A1');
```

```
  a ________   b ________   c ________   d ________   e ________   f ________
```

**(c)** Slide 18. A book is identified by ISBN *together with* Publisher, and `title` must also be
unique (a candidate key). Which pair of clauses does that?

```
( )  PRIMARY KEY(ISBN), PRIMARY KEY(Publisher), title UNIQUE
( )  CONSTRAINT ISBNPUBPK PRIMARY KEY(ISBN, Publisher), and  title … UNIQUE
( )  CONSTRAINT ISBNPUBPK UNIQUE(ISBN, Publisher), and  title … PRIMARY KEY
```

---

## Q12. Referential triggered actions (0.5 pts) · slide 19

Book has the slide's constraint
`CONSTRAINT AUTHORFK FOREIGN KEY (Author) REFERENCES Author(ID) ON DELETE SET NULL ON UPDATE CASCADE`.
Run in order on the Reference data:

```sql
1) DELETE FROM Author WHERE ID = 'A2';
2) UPDATE Author SET ID = 'A9' WHERE ID = 'A5';
```

```
  (a) Rows in Book afterwards:                                   ____
      Books whose Author is NULL (ISBNs):                        { ________ }
      Books whose Author is 'A9' (ISBNs):                        { ________ }

  (b) Same statement 1, but AUTHORFK says ON DELETE CASCADE.
      Rows in Book afterwards:                                   ____

  (c) Same statement 1, but AUTHORFK has no ON DELETE clause at all.
      ( ) The delete is rejected; Author and Book are unchanged.
      ( ) Dante is deleted; B2 and B3 keep the dangling value 'A2'.
      ( ) Dante is deleted; B2 and B3 are set to NULL.
```

**(d)** On slide 19, which is the **referring attribute** and which the **referred
relation(attribute)**?   referring ________   referred ________

---

## Q13. SELECT–FROM–WHERE, DISTINCT vs ALL (0.5 pts) · slides 20–23, 25

```
  (a) SELECT genre FROM Book;                 rows ____
      SELECT DISTINCT genre FROM Book;        rows ____
      SELECT ALL genre FROM Book;             rows ____

  (b) Slide 25's second query on the Reference data:
        SELECT DISTINCT Author.name
        FROM   Book, Author
        WHERE  Book.Author = Author.ID AND Book.genre IN ('scifi', 'romance');
      result { ______________________ }       rows without DISTINCT ____

  (c) Slide 25's first query with new dates:
        SELECT Book.*, Author.Name
        FROM   Book, Author, Sales
        WHERE  Book.Author = Author.ID
          AND  Book.ISBN = Sales.BookID
          AND  Sales.Date NOT BETWEEN '2025-11-03' AND '2025-11-05';
      rows ____     ISBNs { ________ }

  (d) Slide 23: SELECT ISBN, copies*10 FROM Book WHERE language = 'Ita';
      rows ____     value in the second column for B7 ____
```

---

## Q14. FROM: implicit joins and outer joins (0.4 pts) · slide 24

```
  (a) SELECT COUNT(*) FROM Book, Author;                                         ____
  (b) SELECT COUNT(*) FROM Book, Author WHERE Book.Author = Author.ID;           ____
  (c) SELECT COUNT(*) FROM Author LEFT OUTER JOIN Book ON Book.Author = Author.ID;  ____
  (d) SELECT COUNT(*) FROM Book LEFT OUTER JOIN Sales ON Book.ISBN = Sales.BookID;  ____
  (e) Slide 24's pattern:
        SELECT COUNT(*) FROM Book RIGHT OUTER JOIN Sales ON Book.ISBN = Sales.BookID
        WHERE  Sales.amount > 1;                                                 ____
      Would an inner JOIN give a different count here?   ( ) yes   ( ) no
```

---

## Q15. The slide's EMPLOYEE AS E, EMPLOYEE AS S self-join (0.5 pts) · slides 24, 26

```sql
SELECT E.Fname, E.Lname, S.Fname AS SupervisorFirst, S.Lname AS SupervisorLast
FROM   EMPLOYEE AS E, EMPLOYEE AS S
WHERE  E.Super_ssn = S.Ssn;
```

**(a)** Write the result on the Reference EMPLOYEE table (any row order).

```
  Fname    │ Lname │ SupervisorFirst │ SupervisorLast
  ─────────┼───────┼─────────────────┼───────────────
  ________ │ _____ │ _______________ │ ______________
  ...
```

**(b)** Which employees never appear in the `Fname` column?   { ________ }

**(c)** Change only the WHERE to `E.Ssn = S.Super_ssn`. Rows returned ____. The column labelled
`SupervisorFirst` now holds:   ( ) supervisors   ( ) subordinates

**(d)** Replace the FROM/WHERE by
`FROM EMPLOYEE AS E LEFT OUTER JOIN EMPLOYEE AS S ON E.Super_ssn = S.Ssn`. Rows returned ____.

---

## Q16. Set and bag operations: the slide's INTERSECT query (0.5 pts) · slide 27

*"books of Swedish authors that sell bulk copies (>5 items)"*:

```sql
(SELECT DISTINCT B.ISBN FROM Book AS B, Sales AS S
 WHERE B.ISBN = S.BookID AND S.amount > 5)
INTERSECT
(SELECT DISTINCT B.ISBN FROM Book AS B, Author AS A
 WHERE B.Author = A.ID AND A.country = 'Swe');
```

```
  (a) Result:                                              { ________ }

  (b) INTERSECT replaced by UNION:                         rows ____
      INTERSECT replaced by EXCEPT:                        { ________ }
      EXCEPT, with the two operands swapped:               { ________ }

  (c) Remove BOTH DISTINCTs and use the bag operators.
      UNION ALL:                                           rows ____
      INTERSECT ALL:                                       rows ____
      EXCEPT ALL (bulk part first):                        { ________ }  (list duplicates)
```

---

## Q17. Nested queries: IN, ANY, ALL (0.5 pts) · slides 37–38

**(a)** Slide 37's query, as printed (with `Nationality` written `country`):

```sql
SELECT Title FROM Book WHERE
Book.Author = Author.ID
and Author.ID IN (SELECT ID FROM Author WHERE country IN ('Swe', 'US', 'UK'));
```

It fails ("no such column: Author.ID"). Mark all repairs that are valid and return the titles of
books whose author is Swedish, American or British, once each.

```
[ ]  V1. SELECT Title FROM Book
         WHERE Book.Author IN (SELECT ID FROM Author WHERE country IN ('Swe','US','UK'));

[ ]  V2. SELECT Title FROM Book, Author
         WHERE Book.Author = Author.ID
           AND Author.ID IN (SELECT ID FROM Author WHERE country IN ('Swe','US','UK'));

[ ]  V3. SELECT Title FROM Book, Author
         WHERE Author.ID IN (SELECT ID FROM Author WHERE country IN ('Swe','US','UK'));

[ ]  V4. SELECT Title FROM Book
         WHERE Book.Author = ANY (SELECT ID FROM Author WHERE country IN ('Swe','US','UK'));
```

Number of titles the correct repairs return: ____

**(b)** Slide 38's pattern with other inner queries. Write the result.

```
  SELECT ISBN FROM Book WHERE copies > ALL (SELECT copies FROM Book WHERE genre = 'horror');
                                                             { ________ }
  SELECT ISBN FROM Book WHERE copies > ANY (SELECT copies FROM Book WHERE genre = 'horror');
                                                             rows ____
  SELECT ISBN FROM Book WHERE copies > ALL (SELECT copies FROM Book WHERE genre = 'poetry');
                                                             rows ____
```

---

## Q18. Correlated queries, the "preferred version", NOT EXISTS (0.6 pts) · slides 38–39

Slide 38's right-hand pair, with `Day(S.PurchaseDate) = CAST('2020-11-4' AS DAY)` written as
`S.Date = '2025-11-04'`:

```sql
-- correlated IN                                  -- "Preferred version (for the SQL optimiser)"
SELECT B.ISBN FROM Book AS B                       SELECT B.ISBN
WHERE B.ISBN IN                                    FROM Book AS B, Sales AS S
  (SELECT S.BookID FROM Sales AS S                 WHERE B.ISBN = S.BookID
   WHERE B.ISBN = S.BookID                           AND S.Date = '2025-11-04';
     AND S.Date = '2025-11-04');
```

```
  (a) Rows returned by the IN version: ____      by the join version: ____
      The smallest change that makes the join version return the same rows: ______________
```

**(b)** Slide 39, *"Books that have not sold at all"*:

```sql
SELECT * FROM Book
WHERE NOT EXISTS (SELECT * FROM Sales AS S WHERE ISBN = S.BookID);
```

ISBNs returned: { ________ }

**(c)** Mark all TRC expressions that return the same ISBNs as (b).

```
[ ]  A. { t | ∃b ∈ Book( t[ISBN] = b[ISBN] ∧ ¬∃s ∈ Sales( s[BookID] = b[ISBN] ) ) }
[ ]  B. { t | ∃b ∈ Book( ∃s ∈ Sales( t[ISBN] = b[ISBN] ∧ s[BookID] ≠ b[ISBN] ) ) }
[ ]  C. { t | ¬∃s ∈ Sales( t[ISBN] = s[BookID] ) }
[ ]  D. { t | ∃b ∈ Book( t[ISBN] = b[ISBN] ∧ ∀s ∈ Sales( s[BookID] ≠ b[ISBN] ) ) }
```

---

## Q19. Aggregation, GROUP BY, HAVING, ORDER BY (0.8 pts) · slides 28, 40–41

Slide 41's queries on the Reference data (the slide's `Books` is our `Book`).

```
  (a) SELECT AVG(price) FROM Book;                                 ________ (2 decimals)

  (b) SELECT Min(price) FROM Book WHERE genre = 'scifi';           ____

  (c) SELECT Max(price), genre FROM Book GROUP BY genre;
        Max(price) │ genre
        ───────────┼────────
        ____       │ ______
        ____       │ ______
        ____       │ ______
```

**(d)** Slide 41's "Most popular genres … in descending order", with the threshold lowered to 1:

```sql
SELECT COUNT(*), genre
FROM   Book AS B, Sales AS S
WHERE  B.ISBN = S.BookID          -- #1
GROUP BY genre
HAVING COUNT(*) > 1               -- #2
ORDER BY COUNT(*) DESC;           -- #3
```

```
  Result (in order):     COUNT(*) │ genre
                         ─────────┼───────
                         ____     │ ______
                         ____     │ ______

  Which genre is removed, and by which numbered clause?   ________ by #__
```

**(e)** Slide 28: `SELECT B.Title, S.Amount, S.DATE FROM Book AS B, Sales AS S
WHERE S.BookID = B.ISBN ORDER BY S.DATE DESC;`

```
  first row: ( ______________ , ____ , __________ )
  last row:  ( ______________ , ____ , __________ )
```

**(f)** Slide 41 warns "all other attributes are undefined…". What about
`SELECT title, Min(price) FROM Book WHERE genre = 'scifi';`?

```
( )  It always returns the title of the cheapest scifi book, because MIN picks one row.
( )  title is not determined by the aggregate; standard SQL (PostgreSQL) rejects the query.
     To get the title, compare with a nested query or use GROUP BY title.
( )  It returns one row per scifi book, each with the minimum price.
```

---

## Q20. INSERT, DELETE, UPDATE on Customer (0.6 pts) · slides 29–32

PostgreSQL, where `LIKE` is **case-sensitive**. Run in order on the Reference Customer and
HACKED_ACCOUNTS tables:

```sql
1) INSERT INTO CUSTOMER (ID, Name) VALUES ('1337', 'Paris Carbone');
2) INSERT INTO CUSTOMER (ID, Name) SELECT U.ID, U.Name FROM HACKED_ACCOUNTS AS U;
3) UPDATE Customer SET address = 'Little Italy 13' WHERE name LIKE '%carbone';
4) DELETE FROM Customer WHERE address LIKE '%vägen';
```

```
  (a) PersonalNum of Paris Carbone after 1):        ________
      Rows in Customer after 2):                    ____
      Rows changed by 3):                           ____
      Rows deleted by 4):                           ____
      Rows in Customer after 4):                    ____
      Rows with a NULL address after 4):            ____

  (b) Same four statements in a DBMS whose LIKE ignores case (MySQL's default collation,
      SQLite's default). Rows changed by 3): ____   deleted by 4): ____   left after 4): ____
```

**(c)** `INSERT INTO CUSTOMER VALUES ('1500', 'Tor Ek');` (slide 30's short-hand form):

```
( )  Accepted; PersonalNum and address are NULL.
( )  Rejected: the short-hand form needs a value for every column, in column order.
```

**(d)** Slide 31: match each statement to its effect.

```
  1. DELETE FROM Customer;      ─►  ____     A. removes the table from the DB
  2. TRUNCATE Customer;         ─►  ____     B. faster emptying (if no FK constraints)
  3. DROP TABLE Customer;       ─►  ____     C. deletes all entries; the table stays
```

---

## Q21. NULLs and three-valued logic (0.4 pts) · slides 35–36

**(a)** Fill in from slide 36's Table 7.1.

```
  UNKNOWN AND FALSE = ________      FALSE OR UNKNOWN = ________
  UNKNOWN AND TRUE  = ________      NOT UNKNOWN      = ________
  UNKNOWN OR TRUE   = ________
```

**(b)** Value of `SELECT COUNT(*) FROM Customer WHERE <condition>;` on the 4-row Reference
Customer table.

```
  address = NULL                                   ____
  address IS NULL                                  ____
  NOT (address LIKE '%vägen')                      ____
  address LIKE '%vägen' OR ID = '1003'             ____
```

---

## Q22. Snapshot tables, views, materialized views (0.4 pts) · slides 42–43

Create all three from the slides on the Reference data:

```sql
SELECT Min(price) AS BEST_DEAL, genre INTO BookDeals FROM Book GROUP BY genre;       -- state table
CREATE VIEW BestDeals AS SELECT Min(price) AS BEST_DEAL, Genre FROM Book GROUP BY genre;
CREATE MATERIALIZED VIEW BestDealsM AS
       SELECT Min(price) AS BEST_DEAL, Genre FROM Book GROUP BY genre;
```

Then a new deal arrives:
`INSERT INTO Book VALUES ('B9', 'Red Dwarf', 'scifi', 'Eng', 2, 70, 'A4');`

```
  (a) scifi BEST_DEAL before the INSERT (any of the three):  ____

  (b) scifi BEST_DEAL after the INSERT, as the slides describe each object:
        BookDeals (state table)      ____
        BestDeals (view)             ____
        BestDealsM (materialized)    ____
```

---

## Answer sheet

```
  Q1  (a) RelModel __ Data __ Apps __ SQL __ RDBMS __   (b) ________
  Q2  (a) ________   (b) { ______________ }
  Q3  1 __ 2 __ 3 __ 4 __ 5 __ 6 __ 7 __
  Q4  (a) { ____ }  (b) { ________ }  (c) ________  (d) ________
  Q5  (a) { ________ }  (b) ________  (c) TRC { ____ } A { ____ } C { ____ }
  Q6  (a) { ____ }  (b) free ____ bound ____  (c) { ____ }  (d) { ____ }
  Q7  (a) ________  (b) ________
  Q8  (a) TRC … , ____ tuples   (b) TRC … , { ____ }
  Q9  (a) ________  (b) 1 ____ 2 ____ 3 ____ 4 ____ 5 ____
  Q10 (a) ________  (b) 1 ____ 2 ____ 3 ____ 4 ____ 5 ____  (c) ____
  Q11 (a) (1) ____ (2) ____ (3) ____ (4) ____ (5) ____
      (b) a ____ b ____ c ____ d ____ e ____ f ____   (c) ____
  Q12 (a) ____ , { ____ } , { ____ }  (b) ____  (c) ____  (d) ____ / ____
  Q13 (a) __ __ __  (b) { ________ } , __  (c) __ , { ____ }  (d) __ , ____
  Q14 (a) ____ (b) ____ (c) ____ (d) ____ (e) ____ , ____
  Q15 (a) table  (b) { ____ }  (c) ____ , ____  (d) ____
  Q16 (a) { ____ }  (b) __ , { __ } , { __ }  (c) __ , __ , { ____ }
  Q17 (a) ________ , ____ titles   (b) { ____ } , ____ , ____
  Q18 (a) __ , __ , ________  (b) { ________ }  (c) ________
  Q19 (a) ______ (b) ____ (c) table (d) table, ____ by #__ (e) first/last (f) ____
  Q20 (a) ____ __ __ __ __ __  (b) __ __ __  (c) ____  (d) 1 __ 2 __ 3 __
  Q21 (a) ____ ____ ____ ____ ____  (b) __ __ __ __
  Q22 (a) ____  (b) ____ ____ ____
```

---

## Slide coverage

| Slides | Slide topic | Question(s) |
|---|---|---|
| 1 | title | — |
| 2–3 | the Applications / SQL / Relational Model / RDBMS / Data stack; SQL = declarative, DDL + DML | Q1 |
| 4 | Relational Calculus: declarative, TRC and DRC, intensional definition | Q1 |
| 5 | `{t \| P(t)}`, part 1 variable binding, part 2 predicate logic, bound vs free, `~ π σ` | Q2, Q8 |
| 6 | TRC formal syntax (formulas, atoms, θ) | Q3 |
| 7 | examples: English horror ∧ Italian romance; Italian authors with ∄ horror | Q4, Q5 |
| 8 | ∀u ∈ course(… ⇒ ∃s ∈ takes …), "all courses in Biology" | Q6 |
| 9 | RC-Eval tool | Q7 |
| 10 | TRC limitations, safe expressions, RA ≡ RC, SQL combines both | Q7 |
| 11 | why SQL: WHAT not HOW, natural, embeddable | Q9 |
| 12 | role of SQL: SEQUEL, System R, ANSI/ISO, SQL:86 … SQL:2016, portability | Q9 |
| 13 | core semantics: tables/columns/rows, views, catalog | Q9 |
| 14 | CREATE TABLE (base tables materialised), CREATE SCHEMA | Q10 |
| 15 | `CREATE TABLE Book (ISBN CHAR(13) NOT NULL, …);` anatomy | Q11 |
| 16 | attribute types, CREATE DOMAIN, CREATE TYPE | Q10 |
| 17 | DEFAULT, CHECK range, complex CHECK, AUTO_INCREMENT | Q11 |
| 18 | PRIMARY KEY, UNIQUE, composite `CONSTRAINT ISBNPUBPK` | Q11 |
| 19 | FOREIGN KEY … REFERENCES, ON DELETE SET NULL, ON UPDATE CASCADE, alternatives | Q11, Q12 |
| 20–22 | SELECT [DISTINCT\|ALL] targets FROM relations WHERE conditions | Q13 |
| 23 | SELECT *, projections, expressions (`copies*10`) | Q13 |
| 24 | FROM declares variables; Book, Author join; right/left outer join | Q14, Q8, Q15 |
| 25 | WHERE chaining, NOT BETWEEN, IN | Q13 |
| 26 | aliasing, EMPLOYEE AS E, EMPLOYEE AS S self-join, attribute aliases | Q15 |
| 27 | UNION / INTERSECT / EXCEPT, DISTINCT makes sets, bag ALL operators | Q16, Q4 |
| 28 | ORDER BY … DESC | Q19 |
| 29–32 | INSERT (short-hand, explicit, bulk), DELETE / TRUNCATE / DROP, UPDATE | Q20 |
| 33 | INFORMATION_SCHEMA, CLI lookups per DBMS | Q10 |
| 34 | ALTER TABLE | Q10 |
| 35–36 | NULLs, three-valued logic table, IS NULL | Q21 |
| 37 | nested IN query, ALL / ANY / SOME / IN (= ANY) / EXISTS | Q17, Q5 |
| 38 | `> ALL`, correlated query vs "preferred" join version | Q17, Q18, Q8 |
| 39 | NOT EXISTS: books that have not sold | Q18, Q5 |
| 40–41 | aggregate functions, full vs grouped, GROUP BY / HAVING / ORDER BY #1–#3 | Q19 |
| 42 | state (snapshot) tables vs views | Q22 |
| 43 | materialized views | Q22 |
| 44 | summary | — |
| 45 | readings | — |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — The stack and RC preface · slides 2–4

**Answer:** (a) Applications 1, SQL 2, Relational Model 3, RDBMS 4, Actual Data 5. (b) **A, C, D**.

Explanation: slide 2 stacks "Applications" over "SQL" over "Relational Model" over "RDBMS" over
"Actual Data: Memory, Files, Disks etc.". SQL is the interface applications use. The relational
model is what SQL talks about, and the RDBMS implements it on real storage. So E is backwards.
Slide 3 annotates SQL as "Structured Query Language", "Declarative", "Data Definition and
Manipulation" (A). Slide 4: "Relational Calculus (RC) is a non-procedural/declarative language"
(B is false), with variants TRC and DRC (C), and RC "let[s] user describe the intended relational
outcome (intensional definition)" (D).

### Q2 — Parts, free and bound · slide 5

**Answer:** (a) **A, B, E**. (b) { Dante, Elsa, Gianni }.

Explanation: the slide boxes `∃b ∈ Books` as "part 1, variable binding" and the parenthesised
condition as "part 2, predicate logic". The same split applies here (A, B). "Bound variable if it
is quantified by a ∃ or ∀ (e.g., b above)", "Free variable – otherwise (e.g., t above)". So `a` is
bound and `t` is free, and C swaps them. P(t) is the "predicate function used to constrain t (and
define its schema)". Only `t[name]` is constrained, so t has the single attribute `name`, and D is
false. The slide writes the Books example as `~ π_isbn σ_author='Paris'(Books)`, and here that
becomes `π_name σ_country='Ita'(Author)` (E). Authors with country 'Ita' are A2 Dante, A3 Elsa and
A6 Gianni. Gianni has written no books, but that does not matter here.

### Q3 — Grammar productions · slide 6

**Answer:** 1 A · 2 B · 3 C · 4 D · 5 E · 6 F · 7 F.

Explanation: `s ∈ r` is the atom the slide calls "Tuple variable" (1). `s[x] θ u[y]` is the
"Tuple–tuple comparison" (2). `s[x] θ c` with c = 10 is the "Tuple–constant comparison" (3).
`¬(…)` is "Negation" applied to "(P) Disambiguation" (4). `∀s ∈ r(P(s))` is "Universal
quantification", and the ⇒ sits inside it (5). The grammar has no arithmetic: the right side of θ
must be `u[y]` or a constant, never `a[price] * 2` (6). θ is only `< ≤ = ≠ > ≥`, so `LIKE` is not
derivable (7). The slide's `∄` (slide 7) is not in the grammar either. It stands for `¬∃`.

### Q4 — ∧ versus ∨ in slide 7's first example · slides 7, 27

**Answer:** (a) { } (empty). (b) { B1, B3, B7 }. (c) **A, D**. (d) **INTERSECT**.

Explanation: read literally, the formula needs one ISBN value that equals both `b[ISBN]` (a
horror/Eng book) and `u[ISBN]` (a romance/Ita book). ISBN is the key, so b and u would be the same
tuple, which cannot be both horror and romance. The result is empty on any instance (checked:
SQLite returns 0 rows for B). The English sentence "all ISBN of English horror books **and**
Italian romance books" means "both lists together", which is a union. So the formula must join the
two parts with ∨.

```
  horror ∧ Eng   → B1                romance ∧ Ita → B3, B7
  ∨ version      → { B1, B3, B7 }    ∧ version     → { B1 } ∩ { B3, B7 } = ∅
```

A is the union of the two lists. D gives the same rows because AND binds tighter than OR, so it
reads `(horror AND Eng) OR (romance AND Ita)`. C also mixes in horror/Ita (B2) and romance/Eng
(B4), giving 5 rows. B is the INTERSECT form of the literal ∧ reading and returns ∅. Slide 27 lists
exactly these three operators: UNION, INTERSECT, EXCEPT.

### Q5 — ∄ ≙ NOT EXISTS · slides 7, 37, 39

**Answer:** (a) { Elsa, Gianni }. (b) **A, C**. (c) TRC { Dante, Elsa, Gianni }, A { Dante, Elsa,
Gianni }, C { } (empty).

Explanation: the Italian authors are A2 Dante, A3 Elsa and A6 Gianni. Dante wrote B2, a horror
book, so he is out. Elsa wrote only scifi and romance. Gianni wrote nothing, so `∄b` is trivially
true for him.

- A is the direct translation: `∄b ∈ Book(…)` becomes `NOT EXISTS (SELECT * … WHERE B.Author = A.ID
  AND …)`, with the correlation `a[ID] = b[Author]` inside the subquery, the same pattern as slide 39.
- C works here because the subquery `{A1, A2}` contains no NULL.
- B is the classic wrong translation. It needs a book (so Gianni is lost) and accepts any one
  non-horror book (so Dante passes with B3). It returns { Dante, Elsa }.
- D drops the correlation. Horror books exist, so `NOT EXISTS` is false for everyone, and the
  result is ∅.

(c) Once B2.Author is NULL, Dante has no horror book. TRC and A both return all three Italians.
C's subquery becomes `{A1, NULL}`, and `'A2' NOT IN (A1, NULL)` is `A2≠A1 AND A2≠NULL` = TRUE AND
UNKNOWN = UNKNOWN (slide 36). The same happens for every author, so C returns nothing. NOT EXISTS
is the safe translation of ∄. Slide 37 lists the membership operators "and their negations (NOT)".

### Q6 — ∀ … ⇒ · slide 8

**Answer:** (a) { 1, 3 }. (b) free: t · bound: r, u, s. (c) { } (empty). (d) { 1, 2, 3, 4 }.

Explanation: the Biology courses are BIO101 and BIO202.

```
  student 1: BIO101 ✓ BIO202 ✓  → in       student 3: BIO101 ✓ BIO202 ✓ → in
  student 2: BIO101 ✓ BIO202 ✗  → out      student 4: neither            → out
```

For the non-Biology course CS100, the left side of ⇒ is false, so the implication is true. CS100
never disqualifies anyone. That is why the slide highlights `∀u` and `⇒`. With ∧ instead of ⇒,
every course u would have to be a Biology course, and CS100 is not, so the ∀ fails for everyone
(∅). With no Biology courses, every implication has a false left side. The ∀ is then vacuously
true, and all four students qualify. Only t is free. r, u and s are each introduced by ∃ or ∀
(slide 5's definition). The same result comes from SQL with a double NOT EXISTS (checked in SQLite:
{1, 3}).

### Q7 — Safety and limitations · slides 9–10

**Answer:** (a) **E2, E3, E5**. (b) **A, B, E**.

Explanation: an expression is safe when every value in the result comes from the database. E1
binds t to Book. E4 copies `name` from an Author tuple. Both are safe. E2 constrains only
`t[copies]`, so every tuple with copies > 10 and arbitrary other values qualifies, which is an
infinite set. E3's second disjunct lets any tuple with name 'Elsa' in, whatever its other values.
E5 accepts every name *not* in Author, which is again infinite. Slide 10 lists "the cost of
declarativity" as verbose syntax, "closer to math – not natural language" and "restrictions to safe
expressions (i.e., non-infinite relations)" (A). It states "Relational Algebra + Relational
Calculus are equivalent expression-wise" (B). The textbooks say more precisely: RA ≡ *safe* TRC.
The slide says "SQL combines elements from both", so C is false. D is false because E2 is
grammatical but unsafe. Slide 9 is "Try out relational calculus" with the RC-Eval link (E).

### Q8 — SQL → TRC · slides 5–8, 24, 38

**Answer (model):**

```
  (a) { t | ∃b ∈ Book( ∃a ∈ Author( t[title] = b[title] ∧ t[name] = a[name]
                                    ∧ b[Author] = a[ID] ∧ a[country] = 'Swe' ) ) }
      3 tuples: (Dark Fjord, Astrid), (Love in Lund, Selma), (Cold Code, Selma)

  (b) { t | ∃b ∈ Book( t[ISBN] = b[ISBN]
                       ∧ ∀s ∈ Book( s[genre] = 'scifi' ⇒ b[copies] > s[copies] ) ) }
      result { B1, B7 }
```

Explanation: (a) each FROM variable becomes an ∃-bound tuple variable (slide 24: FROM "declares
variables used in query"). The SELECT list becomes the attributes of t, as on slide 5 (`t[isbn] =
b[isbn]`), and the WHERE becomes the predicate. Writing `∃b ∈ Book ∃a ∈ Author(…)` without the
inner parentheses is accepted too. Swedish authors are A1 and A5, with books B1 (A1) and B4, B8
(A5), so 3 tuples. (b) `> ALL (subquery)` means "greater than every s that the subquery selects".
That is slide 8's `∀ … ⇒` pattern. A `∧` instead of `⇒` would demand that every book is scifi. The
scifi copies are 9, 5 and 6, so we need copies > 9: B1 (12) and B7 (15). The scifi books themselves
fail, because no book has more copies than itself.

### Q9 — Why SQL, history, core semantics · slides 11–13

**Answer:** (a) **A, B, D, E**. (b) 1 Table · 2 Column · 3 Row · 4 Database Catalog · 5 View.

Explanation: slide 12 says "SQL comes from SEQUEL – Prototyped in System R (IBM Research)" (A),
"A Golden Standard today by ANSI/ISO" (B), and "Agile Choice – Almost no change when switching
between DBMSs" (D). Slide 11 says "SQL also focuses on WHAT, not on HOW" (so C is false) and
"'Embeddable' in Programming Languages (e.g. Java, C++)" (E). F is false on both counts. System R
was IBM's prototype, not Oracle's. The slide's timeline starts at "SQL:86 …. | least supported",
so SQL:86 is the "least supported" end, not SQL:2016. Slide 13: "Relations are Tables, Attributes
are Columns, Tuples are Rows", "Views (virtual tables)", "Database Catalog: maintains all
meta-information (each table schema)".

### Q10 — DDL, lookups, ALTER · slides 14, 16, 33–34

**Answer:** (a) **A, C, E, F**. (b) 1 SQLite · 2 PostgreSQL · 3 MySQL · 4 MySQL · 5 SQLite.
(c) **Rejected**; a DEFAULT makes it succeed.

Explanation: slide 14 says "CREATE TABLE: creates a base table … base tables are materialised (in
files)" (A). It calls CREATE SCHEMA "optional (default INFORMATION_SCHEMA). Main purpose is to
assign a user as an owner" (C), so B is false. Slide 15 says "Attribute Name: Unique for each
Table", and only the *relation* name is "Unique for each database", so D is false. Slide 16 says
"Boolean: True, False or …Unknown" (E) and shows `CREATE DOMAIN ISBN11 as CHAR(11)` (F). Slide 33's
CLI column pairs SQLite `.tables` / `.schema Book`, Postgres `\d` / `\d Book`, and MySQL
`SHOW TABLES` / `DESCRIBE Book`. (c) The existing rows have no email, and NOT NULL forbids NULL. So
the ALTER is refused. SQLite says "Cannot add a NOT NULL column with default value NULL", and
PostgreSQL also refuses because the column would contain nulls. With `NOT NULL DEFAULT 'none'` it
runs (checked in SQLite).

### Q11 — Book DDL and constraint checks · slides 15, 17–19

**Answer:** (a) (1) `PRIMARY KEY` · (2) `DEFAULT 1` · (3) `CHECK(copies>0 AND copies<100)` ·
(4) `FOREIGN KEY` · (5) `REFERENCES`.
(b) a **OK, copies = 1** · b **REJ, CHECK** · c **REJ, NOT NULL** · d **REJ, FOREIGN KEY** (no
author A7) · e **OK, copies = 5** · f **REJ, PRIMARY KEY** (B3 exists).
(c) **CONSTRAINT ISBNPUBPK PRIMARY KEY(ISBN, Publisher), and title … UNIQUE.**

Explanation: these are the slide's own lines: `(ISBN CHAR(13) PRIMARY KEY,…)` (slide 18),
`copies INT NOT NULL DEFAULT 1` and `CHECK(copies>0 AND copies<100)` (slide 17), and
`FOREIGN KEY (Author) REFERENCES Author(ID)` (slide 19). The results were checked by running each
INSERT in SQLite with foreign keys on.

- a: copies is omitted, so the DEFAULT gives 1.
- b: 0 fails `copies > 0`.
- c: an *explicit* NULL is not "omitted". DEFAULT does not apply, and NOT NULL rejects it.
- d: A7 is not in Author.
- e: a NULL foreign key is allowed. It refers to nothing, and Author is nullable.
- f: duplicate primary key.

(c) Slide 18 uses `CONSTRAINT ISBNPUBPK PRIMARY KEY(ISBN, Publisher)` "for composite PKs" and
`UNIQUE` "for Candidate Keys". A table has one primary key, so two PRIMARY KEY clauses are illegal.

### Q12 — SET NULL and CASCADE · slide 19

**Answer:** (a) 8 rows; NULL: { B2, B3 }; 'A9': { B4, B8 }. (b) **6**. (c) **Rejected**.
(d) referring `Book.Author`, referred `Author(ID)`.

Explanation: the slide calls these "Referential Triggered Actions (when referred entry is deleted
or updated)". Deleting Dante (A2) triggers SET NULL on his books B2 and B3. No Book row disappears,
so 8 remain. Renaming Selma's key A5 → A9 triggers ON UPDATE CASCADE, so B4 and B8 now say A9. With
ON DELETE CASCADE, B2 and B3 are deleted with Dante, leaving 8 − 2 = 6. With no action, the default
(NO ACTION / RESTRICT) refuses to delete a referenced row. SQLite reports "FOREIGN KEY constraint
failed", and both tables stay unchanged. The slide's alternatives are SET NULL, CASCADE and
SET DEFAULT. The slide's diagram labels `FOREIGN KEY (Author)` "Referring Attribute" and
`Author(ID)` "Referred Relation(Attribute)".

### Q13 — SELECT basics · slides 20–23, 25

**Answer:** (a) 8, 3, 8. (b) { Dante, Elsa, Mark, Selma }; 6 without DISTINCT. (c) 2 rows,
{ B5, B4 }. (d) 4 rows; 150.

Explanation: slide 20 says "DISTINCT: no duplicate records (set semantics)" and "ALL: default –
might output duplicates". So the plain and ALL forms both return all 8 genre values, and DISTINCT
leaves horror, romance, scifi. (b) The scifi/romance books are B3 Dante, B4 Selma, B5 Mark, B6 Elsa,
B7 Elsa and B8 Selma: 6 rows, 4 distinct names. (c) BETWEEN is inclusive, so NOT BETWEEN
'2025-11-03' AND '2025-11-05' keeps only dates outside [03, 05]: the B5 sale on 11-02 and the B4
sale on 11-06. The sales on 11-03 and 11-05 are *excluded*. (d) The Italian-language books are B2,
B3, B6 and B7. Slide 23 shows that SELECT can evaluate expressions: B7 has 15 × 10 = 150.

### Q14 — FROM and joins · slide 24

**Answer:** (a) 48. (b) 8. (c) 9. (d) 11. (e) 7; **no**.

Explanation: (a) with no WHERE, `FROM Book, Author` is the Cartesian product: 8 · 6 = 48.
(b) Every book has exactly one existing author, so the equi-join keeps 8 rows. Gianni has no book
and vanishes. (c) The left outer join keeps Gianni with NULL book columns: 8 + 1 = 9. (d) The
sold books B1, B2, B4, B5 and B6 give one row per sale: 3 + 1 + 1 + 2 + 1 = 8. The unsold B3, B7
and B8 add one NULL-padded row each: 8 + 3 = 11. (e) The right outer join preserves Sales, but
every Sales row has a matching book, so it adds nothing. The amounts are 6, 8, 1, 2, 9, 2, 3, 6.
Seven are > 1, the same as with an inner join.

### Q15 — Self-join with aliases · slides 24, 26

**Answer:**

```
  Fname    │ Lname │ SupervisorFirst │ SupervisorLast
  ─────────┼───────┼─────────────────┼───────────────
  Bo       │ Ek    │ Anna            │ Berg
  Cecilia  │ Falk  │ Bo              │ Ek
  David    │ Holm  │ Bo              │ Ek
  Filip    │ Nord  │ Eva             │ Lind
  Gustav   │ Wik   │ Cecilia         │ Falk
```

(b) { Anna, Eva }. (c) 5 rows; **subordinates**. (d) 7.

Explanation: "AS: Binds relation to an alias, e.g., self-join". E and S are two variables over
the *same* table (slide 24: FROM "declares variables"). `E.Super_ssn = S.Ssn` pairs each employee
with their supervisor. Anna and Eva have `Super_ssn = NULL`. `NULL = …` is UNKNOWN, so they never
appear as E. With `E.Ssn = S.Super_ssn` the roles flip: E is now the supervisor and S the
subordinate. The 5 pairs are the same, but the attribute alias `SupervisorFirst` (slide 26's
"Same for selected attributes") now labels the subordinate, e.g. (Anna, Bo). An alias names a
column. It does not check what the column means. The left outer join keeps Anna and Eva with NULL
supervisor columns: 5 + 2 = 7.

### Q16 — INTERSECT, UNION, EXCEPT and the ALL forms · slide 27

**Answer:** (a) { B1, B4 }. (b) 4; { B5 }; { B8 }. (c) 7; 2; { B1, B5 }.

Explanation:

```
  bulk (amount > 5) sales:  B1(6) B1(8) B5(9) B4(6)   → DISTINCT {B1, B4, B5}
  Swedish authors' books:   B1(A1) B4(A5) B8(A5)      → DISTINCT {B1, B4, B8}

  ∩ = {B1, B4}    ∪ = {B1, B4, B5, B8} (4)    bulk − Swe = {B5}    Swe − bulk = {B8}
```

Slide 27: "notice that we use 'DISTINCT' to make sets". Without DISTINCT the bulk side is the bag
{B1, B1, B4, B5}, because B1 had two sales above 5. The bag operators:

- UNION ALL: 4 + 3 = 7 rows.
- INTERSECT ALL: min count per value. B1 min(2, 1) = 1, B4 min(1, 1) = 1, so 2 rows.
- EXCEPT ALL: count difference. B1 2 − 1 = 1, B5 1 − 0 = 1, B4 1 − 1 = 0, so { B1, B5 }.

SQLite has no INTERSECT ALL or EXCEPT ALL, so those two were computed from the bag counts in
Python. PostgreSQL supports both. Plain EXCEPT returns only B5, but EXCEPT ALL keeps one B1, which
shows how bag and set semantics differ.

### Q17 — IN, = ANY, > ALL · slides 37–38

**Answer:** (a) **V1, V2, V4**; 4 titles. (b) { B7 }; 6; 8.

Explanation: the slide-37 query uses `Author.ID` but lists only Book in FROM, so Author is not
declared. SQLite refuses it with "no such column: Author.ID". V1 drops the redundant join and
tests `Book.Author IN (…)`. V2 adds Author to FROM. V4 uses `= ANY`, and the slide says IN is "Same
as writing '=ANY(..)'". All three return Dark Fjord, Love in Lund, Mars Base and Cold Code (A1, A5,
A4). V3 adds Author but no join condition, so it is a product: 8 books × 3 qualifying authors = 24
rows, with every title repeated (checked). (b) The horror copies are {12, 4}. `> ALL` means
> 12, which only B7 (15) satisfies. `> ANY` means > 4, which B1 (12), B3 (7), B5 (9), B6 (5),
B7 (15) and B8 (6) satisfy: 6 rows. With no poetry books the subquery is empty. "ALL … evaluates
TRUE if all tuples of inner query are selected" is vacuously true, so all 8 books return. SQLite
lacks ALL/ANY, so these were computed with the equivalent `> MAX`, `> MIN` and `NOT EXISTS`
rewrites.

### Q18 — Correlated IN vs join, NOT EXISTS · slides 38–39

**Answer:** (a) 3 and 4; add `DISTINCT` (`SELECT DISTINCT B.ISBN …`). (b) { B3, B7, B8 }.
(c) **A, D**.

Explanation: the sales on 2025-11-04 are B1 (twice), B5 and B6. IN asks "is this book in the set?",
so each book appears once: {B1, B5, B6}. The join produces one row per matching *sale*, so B1
appears twice: 4 rows. The slide's "preferred version (for the SQL optimiser)" is equivalent only
under set semantics. DISTINCT restores that. (b) The sold books are B1, B2, B4, B5 and B6, so the
unsold ones are B3, B7 and B8. (c) A is the direct reading of `NOT EXISTS`. D is the same thing
written with ∀, since `¬∃s(P) ≡ ∀s(¬P)`. B asks for a sale of *some other* book, which exists for
every book, so it returns all 8. C is unsafe (Q7): t is not bound to Book, so any ISBN value not
in Sales qualifies, including values that are not in the database at all. All three were checked
in Python: A and D give {B3, B7, B8}, B gives all 8.

### Q19 — Aggregation and ordering · slides 28, 40–41

**Answer:** (a) **120.71**. (b) **110**. (c) 150 horror · 120 romance · 200 scifi.
(d) (4, horror), (3, scifi); romance removed by **#2** (HAVING). (e) first (Love in Lund, 6,
2025-11-06), last (Mars Base, 9, 2025-11-02). (f) **The second option.**

Explanation: aggregates ignore NULL. B8's price is NULL, so AVG = 845 / 7 = 120.714… and not
845 / 8 = 105.625. MIN over the scifi prices {200, 110, NULL} is 110. GROUP BY genre gives one row
per genre (the slide's arrow from `GROUP BY genre` to the selected `genre`). (d) The steps follow
the slide's #1, #2, #3:

```
  #1 WHERE joins the 8 sales to their books:
       horror  B1, B1, B1, B2   → 4
       scifi   B5, B5, B6       → 3
       romance B4               → 1
  #2 HAVING COUNT(*) > 1 drops romance (a group filter, not a row filter)
  #3 ORDER BY COUNT(*) DESC → horror 4, scifi 3
```

COUNT(*) counts sale *rows*, not copies sold. SUM(amount) would give horror 17, scifi 14,
romance 6. (e) DESC puts the latest date (11-06) first and the oldest (11-02) last. The four
11-04 rows can come in any order among themselves, so the question asks only for the ends.
(f) Slide 41 says "all other attributes are undefined…". With no GROUP BY the whole table is one
group, so `title` has no single value. PostgreSQL raises "must appear in the GROUP BY clause or be
used in an aggregate function". SQLite happens to accept it, but that is not portable.

### Q20 — DML sequence · slides 29–32

**Answer:** (a) NULL; 7; 1; 2; 5; 3. (b) 3; 1; 6. (c) **Rejected**. (d) 1 C · 2 B · 3 A.

Explanation: slide 30's "explicit values" form `INSERT INTO CUSTOMER (ID,Name) VALUES (…)` leaves
the unnamed columns NULL. So Paris Carbone has PersonalNum = NULL and address = NULL.
The "bulk-insert" `INSERT … SELECT` adds both hacked accounts: 4 + 1 + 2 = 7. With case-sensitive
LIKE, `'%carbone'` (lower-case c) matches only 'lucia carbone'. 'Paris Carbone' and 'Karin Carbone'
have a capital C, so 1 row is updated. Slide 32's own example `WHERE name like '%carbone'` misses
'Paris Carbone' on PostgreSQL. `LIKE '%vägen'` needs the address to *end* in "vägen". It matches
Storvägen (Ada) and Hackervägen (Karin), but not Kungsgatan 4, and not the NULL addresses, where
LIKE is UNKNOWN. So 2 rows are deleted and 7 − 2 = 5 remain. Mia, Paris and Sven are left with
NULL addresses (3).

(b) Case-insensitive: 3 updated (Karin, Paris, lucia). Karin's address is now Little Italy 13, so
step 4 deletes only Ada, and 6 rows remain. Both runs were checked in SQLite, with
`PRAGMA case_sensitive_like` ON and OFF.

(c) The "short-hand" form supplies values for all four columns in order. SQLite reports "table
CUSTOMER has 4 columns but 2 values were supplied". (d) These are slide 31's labels: "delete all
entries", "faster emptying (if no FK constraints)", "removes the table from the DB".

### Q21 — Three-valued logic · slides 35–36

**Answer:** (a) UNKNOWN AND FALSE = FALSE · UNKNOWN AND TRUE = UNKNOWN · UNKNOWN OR TRUE = TRUE ·
FALSE OR UNKNOWN = UNKNOWN · NOT UNKNOWN = UNKNOWN. (b) 0, 1, 1, 3.

Explanation: the values come from Table 7.1 on slide 36. FALSE dominates AND, and TRUE dominates
OR. Otherwise UNKNOWN stays UNKNOWN, and NOT UNKNOWN = UNKNOWN. The slide asks "Can we treat NULLs
as values?" and answers with `WHERE Address IS NULL`. `address = NULL` is UNKNOWN for every row,
so it returns 0. `IS NULL` finds Mia (1). `NOT (address LIKE '%vägen')` is TRUE only for
Kungsgatan 4 (Bertil). It is FALSE for Ada and Karin, and UNKNOWN for Mia, so the count is 1. The
OR is TRUE for Ada and Karin through LIKE, and for Mia through UNKNOWN OR TRUE = TRUE, so 3. All
counts were checked in SQLite.

### Q22 — Snapshot vs view vs materialized view · slides 42–43

**Answer:** (a) **110**. (b) BookDeals 110 · BestDeals 70 · BestDealsM 70.

Explanation: the scifi prices are {200, 110, NULL}, and MIN ignores the NULL, giving 110. Slide 42
calls the `SELECT … INTO` table a "State (~Snapshot) Table" with "Static prices – wont update if
new deals arrive", so it still says 110. A view is "Recomputed (lazily) every time is needed", so
it sees B9 and returns 70. Slide 43 says a materialized view is "Recomputed and Stored when any
book arrives or gets modified", so per the slide it also shows 70. In PostgreSQL a materialized
view is only recomputed by `REFRESH MATERIALIZED VIEW` and would still say 110 until then. The
slide's description is the one tested here. Checked in SQLite with `CREATE TABLE … AS` for the
snapshot and `CREATE VIEW` for the view. SQLite has no materialized views.

</details>

---

## What this lecture wants you to remember

```
  1. TRC = { t | P(t) }: part 1 binds variables (∃/∀ x ∈ R), part 2 is predicate logic.
  2. Bound = introduced by ∃ or ∀; free = the result variable t. P(t) defines t's schema.
  3. "For all X in group G" is ∀u ∈ R( u in G ⇒ … ), never ∧. An empty G makes ∀ true.
  4. ∄ / ¬∃ translates to NOT EXISTS with the correlation inside. NOT IN breaks on a NULL.
  5. Safe = every result value comes from the DB; bind t to a relation (t ∈ R or t[x] = b[x]).
  6. RA ≡ (safe) RC in expressive power; SQL mixes both and adds bags, NULLs, aggregates.
  7. SEQUEL → System R (IBM Research) → ANSI/ISO standard; "almost no change" across DBMSs.
  8. DEFAULT fills OMITTED columns only; an explicit NULL still hits NOT NULL.
  9. ON DELETE SET NULL / ON UPDATE CASCADE act on the REFERRING rows when the referred row changes.
 10. DISTINCT = set semantics; ALL is the default; a join can duplicate what IN would not.
 11. WHERE #1 filters rows, HAVING #2 filters groups, ORDER BY #3 sorts; COUNT(*) counts rows.
 12. State table = frozen copy; view = recomputed lazily; materialized view = stored + refreshed.
```
