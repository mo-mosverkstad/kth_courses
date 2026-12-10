# Practice Quiz 1 — Databases, ER Modelling, Relational Model, Relational Algebra, TRC & SQL

**25 questions · 11.2 points.** New questions written from lectures 0–3, both textbooks and the
existing quiz 1 solutions. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

All SQL is PostgreSQL. Every inline table is small enough to evaluate by hand. The two IMDB
items (Q24, Q25) ask you to *write* the query; a model query is given in the answers.

---

## Reference data

Used by Q18 and Q19.

```
  Staff
  ┌────┬──────┬───────┐
  │ id │ name │ bonus │        CREATE TABLE Staff (
  ├────┼──────┼───────┤          id    INT PRIMARY KEY,
  │  1 │ Ann  │  100  │          name  VARCHAR(20),
  │  2 │ Ben  │ NULL  │          bonus INT );
  │  3 │ Cia  │    0  │
  │  4 │ Dan  │  250  │
  │  5 │ Eva  │ NULL  │
  └────┴──────┴───────┘
```

---

## Q1. DBMS vs file systems, data independence, three-schema architecture (0.5 pts)

**(a)** Mark all statements that are correct.

```
[ ]  A. A bookshop keeps books.csv and authors.csv and reads them with its own Python
        scripts. Adding a Nationality column to authors.csv typically forces a change in
        every script that parses that file. With a DBMS the structure is stored in the
        catalog, so programs that never use the new column need no change.

[ ]  B. Adding a B+-tree index on Book(ISBN), or moving the Book table to a faster disk,
        without changing the conceptual schema or any query, is an example of PHYSICAL
        data independence.

[ ]  C. LOGICAL data independence means that the internal (storage) schema can be
        changed without changing the conceptual schema.

[ ]  D. Logical data independence is usually easier to achieve than physical data
        independence.

[ ]  E. In the three-schema (ANSI/SPARC) architecture each of the three levels holds its
        own copy of the data; that is why mappings between the levels are needed.
```

**(b)** Match each item to the level it belongs to. A level may be used more than once.

```
  1. A view that shows sales clerks only the title and price of each book   ─►  __________
  2. Book(ISBN, title, author_id) with FOREIGN KEY author_id → Author        ─►  __________
  3. A hash index on Customer(email), stored on volume /data2                ─►  __________
  4. 120-byte records packed into 8 KB pages                                 ─►  __________

  Levels:   External (view)     Conceptual (logical)     Internal (physical)
```

---

## Q2. Which of these statements belong to the Data Definition Language (DDL)? (0.2 pts)

```
[ ]  CREATE TABLE Book (isbn CHAR(13) PRIMARY KEY, title VARCHAR(80));

[ ]  INSERT INTO Book VALUES ('9780133970777', 'Fundamentals of Database Systems');

[ ]  ALTER TABLE Book ADD COLUMN pages INT;

[ ]  DELETE FROM Book;

[ ]  DROP TABLE Book;

[ ]  UPDATE Book SET title = 'FoDS' WHERE isbn = '9780133970777';
```

---

## Q3. ER model: attribute kinds and weak entities (0.5 pts)

A library's requirements say:

> Each MEMBER has a unique card number, a name made up of a first name and a last name,
> a birth date, an age that is computed from the birth date, and one or more e-mail
> addresses. Every physical COPY of a book is numbered 1, 2, 3, … *within its TITLE*, so
> two different titles both have a copy 1. A copy cannot exist without its title.
> Each TITLE has a unique ISBN.

**(a)** Match each MEMBER attribute to its kind. Each kind is used exactly once.

```
  card_no      ─►  __________
  name         ─►  __________
  birth_date   ─►  __________
  age          ─►  __________
  emails       ─►  __________

  Kinds:   key     composite     simple (stored, single-valued)     derived     multivalued
```

**(b)** Exactly one statement about COPY is true. Which one?

```
( )  COPY is a weak entity type owned by TITLE. Its partial key is copy_no, a copy is
     identified by (ISBN, copy_no), and COPY has total participation in the identifying
     relationship.

( )  COPY is weak because every copy must belong to a title. Total participation in a
     relationship is what makes an entity type weak.

( )  COPY is weak, and its partial key copy_no is unique across the whole library.

( )  TITLE is the weak entity type, because it owns the copies.
```

---

## Q4. Cardinality ratios, participation and (min, max) (0.5 pts)

**(a)** Match each pair to its cardinality ratio (first entity : second entity). Each ratio
is used exactly once.

```
  1. Mother, Child      every child has exactly one biological mother;
                        a mother has one or more children                       ─►  ____

  2. Employee, Department
                        each employee works for exactly one department;
                        a department has many employees                         ─►  ____

  3. Author, Book       an author can write many books;
                        a book can have several authors                         ─►  ____

  4. Person, Passport   zero or one person holds zero or one valid passport,
                        and zero or one valid passport is held by zero or one
                        person                                                  ─►  ____

  Ratios:   1:1     1:N     N:1     N:M
```

**(b)** The diagram uses the (min, max) notation of the main textbook: the pair written next
to an entity type describes how many relationship instances *each entity of that type*
takes part in. Mark all statements that are correct.

```
                (1,1)                              (0,N)
   EMPLOYEE ────────────────◇ WORKS_IN ◇──────────────── DEPARTMENT
```

```
[ ]  A. Every employee works in exactly one department.

[ ]  B. A department may exist with no employees.

[ ]  C. The cardinality ratio DEPARTMENT : EMPLOYEE is 1 : N.

[ ]  D. EMPLOYEE has partial participation in WORKS_IN.

[ ]  E. The (1,1) next to EMPLOYEE means that each department has exactly one employee.
```

---

## Q5. Relations, schemas, tuples, domains and NULL (0.4 pts)

Mark all statements that are correct.

```
[ ]  A. r1 = { ⟨1,'a'⟩, ⟨2,'b'⟩ } and r2 = { ⟨2,'b'⟩, ⟨1,'a'⟩ } are the same relation state.

[ ]  B. For a schema R(A, B, C) with |dom(A)| = 3, |dom(B)| = 4 and |dom(C)| = 2, a
        relation state r(R) can contain at most 24 tuples.

[ ]  C. If dom(Colours) is the set of colour names, then ⟨7, {red, blue}⟩ is a legal
        tuple of Car(id, Colours).

[ ]  D. The degree of a relation is the number of tuples in its current state.

[ ]  E. In Student(name, ssn, visa_status), a NULL visa_status for a domestic student can
        mean "this attribute does not apply to this tuple".
```

---

## Q6. Superkeys, candidate keys, primary keys (0.5 pts)

`Student(pnr, email, name, programme)`. No two students share a pnr. No two students share
an email. Names and programmes repeat. There are no other uniqueness rules.

**(a)** Mark all statements that are correct.

```
[ ]  A. {pnr, name} is a superkey of Student.

[ ]  B. {pnr, name} is a candidate key of Student.

[ ]  C. {email} is a candidate key of Student.

[ ]  D. The designer may declare both {pnr} and {email} as PRIMARY KEY of Student.

[ ]  E. With PRIMARY KEY (pnr) and email declared UNIQUE (but not NOT NULL), inserting a
        student whose email is NULL violates entity integrity.
```

**(b)** Count them.

```
  Number of superkeys of Student:        ______

  Number of candidate keys of Student:   ______
```

---

## Q7. Which constraint does each operation violate? (0.5 pts)

```sql
CREATE TABLE Course (code CHAR(6) PRIMARY KEY, title VARCHAR(40));
CREATE TABLE Exam   (exam_id INT PRIMARY KEY,
                     code    CHAR(6) REFERENCES Course(code),   -- no ON DELETE / ON UPDATE
                     points  INT);
```

```
  Course                          Exam
  ┌────────┬──────────────┐       ┌─────────┬────────┬────────┐
  │ code   │ title        │       │ exam_id │ code   │ points │
  ├────────┼──────────────┤       ├─────────┼────────┼────────┤
  │ IV1351 │ Data Storage │       │    1    │ IV1351 │   60   │
  │ ID1020 │ Algorithms   │       │    2    │ IV1351 │   45   │
  └────────┴──────────────┘       └─────────┴────────┴────────┘
```

Each operation is applied **on its own** to the state shown. Write N (none), D (domain),
K (key), E (entity integrity) or R (referential integrity).

```
  a) INSERT INTO Exam VALUES (3, 'ID1020', 50);                     ____
  b) INSERT INTO Exam VALUES (NULL, 'ID1020', 50);                  ____
  c) INSERT INTO Exam VALUES (2, 'ID1020', 50);                     ____
  d) INSERT INTO Exam VALUES (4, 'DD1337', 50);                     ____
  e) INSERT INTO Exam VALUES (5, 'IV1351', 'sixty');                ____
  f) DELETE FROM Course WHERE code = 'IV1351';                      ____
  g) DELETE FROM Course WHERE code = 'ID1020';                      ____
  h) UPDATE Course SET code = 'IV1352' WHERE code = 'IV1351';       ____
  i) UPDATE Exam SET code = NULL WHERE exam_id = 2;                 ____

  The only kind of constraint a DELETE can ever violate:            ______________
```

---

## Q8. ON DELETE SET NULL and ON DELETE CASCADE (0.5 pts)

```sql
CREATE TABLE Team   (tid INT PRIMARY KEY, name VARCHAR(20));
CREATE TABLE Player (pid INT PRIMARY KEY, name VARCHAR(20),
                     tid INT REFERENCES Team(tid) ON DELETE SET NULL);
CREATE TABLE Goal   (gid INT PRIMARY KEY,
                     pid INT NOT NULL REFERENCES Player(pid) ON DELETE CASCADE,
                     minute INT);
```

```
  Team             Player                 Goal
  ┌─────┬──────────┐  ┌─────┬──────┬─────┐  ┌─────┬─────┬────────┐
  │ tid │ name     │  │ pid │ name │ tid │  │ gid │ pid │ minute │
  ├─────┼──────────┤  ├─────┼──────┼─────┤  ├─────┼─────┼────────┤
  │  1  │ AIK      │  │ 10  │ Ada  │  1  │  │ 100 │ 10  │   12   │
  │  2  │ Hammarby │  │ 11  │ Bo   │  1  │  │ 101 │ 11  │   40   │
  └─────┴──────────┘  │ 12  │ Cy   │  2  │  │ 102 │ 12  │   77   │
                      └─────┴──────┴─────┘  │ 103 │ 10  │   88   │
                                            └─────┴─────┴────────┘
```

```
  (a) Run   DELETE FROM Team WHERE tid = 1;
        rows left in   Team ____   Player ____   Goal ____
        Ada's tid is now ____

  (b) Then run   DELETE FROM Player WHERE tid IS NULL;
        rows left in   Team ____   Player ____   Goal ____

  (c) Suppose that after (a) someone runs   DELETE FROM Player WHERE tid = NULL;
      instead of (b).
        rows deleted from Player ____          rows left in Goal ____

  (d) Suppose Goal.pid had been declared without any ON DELETE clause. What happens
      to the statement in (b)?
        ( ) It is rejected and nothing is deleted.
        ( ) Players 10 and 11 are deleted; their goals stay with a dangling pid.
        ( ) Players 10 and 11 are deleted; Goal.pid is set to NULL in their goals.
```

---

## Q9. Relational algebra: primitives and laws (0.5 pts)

**(a)** Mark all operators that are **primitive** (fundamental: the rest are built from them).

```
[ ]  Set difference      −
[ ]  Rename              ρ
[ ]  Intersection        ∩
[ ]  Theta join          ⋈_θ
[ ]  Division            ÷
[ ]  Union               ∪
```

**(b)** Mark all statements that are correct.

```
[ ]  A. σ_{price>100}(σ_{stock=0}(Item)) = σ_{stock=0}(σ_{price>100}(Item))
                                       = σ_{price>100 ∧ stock=0}(Item)

[ ]  B. π_{name}(π_{name,price}(Item)) = π_{name,price}(π_{name}(Item))

[ ]  C. If |R| = 7 and |S| = 0, then |R × S| = 7.

[ ]  D. For union-compatible R and S:   R ∪ S = S ∪ R   and   R ∩ S = S ∩ R.

[ ]  E. For union-compatible R and S:   R − S = S − R.

[ ]  F. If R ⊆ S, then R × S = S × R.
```

---

## Q10. Let X and Y be sets such that X ∪ Y = X ∩ Y. Then X × Y = Y × X. (0.2 pts)

```
( )  True
( )  False
```

---

## Q11. Which relational algebra expressions compute the same result as this SQL query? (0.5 pts)

`Customer(cid, name, city)`, `Orders(oid, cid, total)`. `C` and `O` are the renamed copies
`ρ_C(Customer)` and `ρ_O(Orders)`.

```sql
SELECT C.name, O.total
FROM   Customer AS C, Orders AS O
WHERE  C.cid = O.cid AND O.total > 1000 AND C.city = 'Lund';
```

```
[ ]  A. π_{C.name,O.total}( σ_{C.city='Lund'}(C)  ⋈_{C.cid=O.cid}  σ_{O.total>1000}(O) )

[ ]  B. π_{C.name,O.total}( σ_{C.cid=O.cid ∧ O.total>1000 ∧ C.city='Lund'}( C × O ) )

[ ]  C. π_{C.name,O.total}( σ_{C.city='Lund' ∧ C.cid=O.cid}(C)  ×  σ_{O.total>1000}(O) )

[ ]  D. π_{C.name,O.total}( σ_{O.total>1000}( π_{C.name,C.cid}(σ_{C.city='Lund'}(C))
                                                ⋈_{C.cid=O.cid}  O ) )

[ ]  E. π_{C.name,O.total}( π_{C.name}(σ_{C.city='Lund'}(C))  ⋈_{C.cid=O.cid}
                                                σ_{O.total>1000}(O) )
```

---

## Q12. Joins on a small instance (0.5 pts)

No foreign key is declared between the two tables.

```
  Emp                         Dept
  ┌─────┬──────┬──────┐       ┌──────┬───────┐
  │ eid │ name │ dept │       │ dept │ dname │
  ├─────┼──────┼──────┤       ├──────┼───────┤
  │  1  │ Ann  │  10  │       │  10  │ Sales │
  │  2  │ Ben  │  20  │       │  30  │ HR    │
  │  3  │ Cia  │ NULL │       └──────┴───────┘
  │  4  │ Dan  │  10  │
  └─────┴──────┴──────┘
```

`*` is the natural join (on the common attribute `dept`), as in the lecture slides.

```
  |Emp × Dept|                                  = ____
  |Emp ⋈_{Emp.dept = Dept.dept} Dept|           = ____
  |Emp ⋈_{Emp.dept ≠ Dept.dept} Dept|           = ____
  degree of  Emp ⋈_{Emp.dept = Dept.dept} Dept  = ____
  degree of  Emp * Dept                         = ____
  |Emp ⟕_{Emp.dept = Dept.dept} Dept|           = ____
  |Emp ⟖_{Emp.dept = Dept.dept} Dept|           = ____
  |Emp ⟗_{Emp.dept = Dept.dept} Dept|           = ____
```

---

## Q13. Division (0.4 pts)

```
  Takes(student, course)                       Req(course)
  (s1,c1) (s1,c2) (s1,c3) (s2,c1) (s2,c3)      c1
  (s3,c2) (s3,c3) (s3,c1) (s4,c3)              c2
```

Use the textbook construction of R ÷ S with Y = {student}:

```
  T1 ← π_Y(R)        T2 ← π_Y((T1 × S) − R)        T ← T1 − T2
```

```
  (a) T2 = { ______________ }

  (b) Takes ÷ Req = { ______________ }

  (c) Which SQL query returns Takes ÷ Req?

      ( )  SELECT DISTINCT student FROM Takes
           WHERE course IN (SELECT course FROM Req);

      ( )  SELECT DISTINCT T.student FROM Takes AS T
           WHERE NOT EXISTS ( (SELECT course FROM Req)
                              EXCEPT
                              (SELECT U.course FROM Takes AS U
                               WHERE U.student = T.student) );

      ( )  SELECT T.student FROM Takes AS T, Req AS R
           WHERE T.course = R.course;
```

---

## Q14. Reading a Tuple Relational Calculus expression (0.4 pts)

`Author(aid, name, country)`, `Book(isbn, title, aid, genre)`.

```
  { t | ∃a ∈ Author ( t[name] = a[name] ∧ a[country] = 'SE'
                      ∧ ¬∃b ∈ Book ( b[aid] = a[aid] ∧ b[genre] = 'crime' ) ) }
```

**(a)** What does it return?

```
( )  Names of Swedish authors who have written no crime book, including Swedish
     authors who have written no books at all.

( )  Names of Swedish authors who have written at least one book, none of them crime.

( )  Names of Swedish authors who have written at least one book that is not crime.

( )  Names of authors who are not Swedish or who have written no crime book.
```

**(b)** Free tuple variable(s): ________     Bound tuple variable(s): ________

---

## Q15. TRC: quantifiers, safety, writing expressions (0.5 pts)

**(a)** Mark all statements that are correct.

```
[ ]  A. { t | ¬(t ∈ Author) } is unsafe: its result is infinite and contains values that
        do not appear in the database.

[ ]  B. ∀x (P(x))  ≡  ¬∃x (¬P(x))

[ ]  C. ¬∃x (P(x))  ≡  ∃x (¬P(x))

[ ]  D. In { t | ∃s ∈ Student ( t[name] = s[name] ∧ s[year] = 2 ) } both t and s are free.

[ ]  E. Relational algebra and safe tuple relational calculus can express the same queries.

[ ]  F. TRC is procedural: the order in which the predicates are written fixes the order
        of evaluation.
```

**(b)** `Book(isbn, title)`, `Review(isbn, reviewer, stars)`. Write TRC expressions for:

```
  (i)  titles of books that have at least one 5-star review

       ________________________________________________________________________

  (ii) reviewers who gave 5 stars to EVERY book

       ________________________________________________________________________
```

---

## Q16. Aliases, self-joins and DISTINCT (0.4 pts)

```
  Employee
  ┌─────┬──────┬──────┐
  │ eid │ name │ boss │      boss references Employee(eid)
  ├─────┼──────┼──────┤
  │  1  │ Ivy  │ NULL │
  │  2  │ Jon  │   1  │
  │  3  │ Kai  │   1  │
  │  4  │ Liv  │   2  │
  │  5  │ Mo   │   2  │
  │  6  │ Ned  │   4  │
  └─────┴──────┴──────┘
```

```sql
-- Query 1
SELECT E.name AS emp, B.name AS boss
FROM   Employee AS E, Employee AS B
WHERE  E.boss = B.eid;

-- Query 2
SELECT DISTINCT B.name
FROM   Employee AS E, Employee AS B
WHERE  E.boss = B.eid;

-- Query 3
SELECT E.name
FROM   Employee AS E, Employee AS B, Employee AS G
WHERE  E.boss = B.eid AND B.boss = G.eid AND G.name = 'Ivy';
```

```
  (a) Number of rows returned by Query 1:  ____     Is Ivy listed under emp?  ____

  (b) Rows returned by Query 2:  ____     Rows if DISTINCT is removed:  ____

  (c) Result of Query 3:  { ______________ }
```

---

## Q17. Set and bag operations (0.5 pts)

```
  R(x):   1, 1, 1, 2, 3, NULL            S(x):   1, 2, 2, 4, NULL
```

Each operation is written in full SQL, e.g. `SELECT x FROM R UNION SELECT x FROM S;`.
Give the **number of rows** returned.

```
  R UNION S            ____          R UNION ALL S        ____
  R INTERSECT S        ____          R INTERSECT ALL S    ____
  R EXCEPT S           ____          R EXCEPT ALL S       ____

  SELECT DISTINCT x FROM R;          ____
  SELECT COUNT(DISTINCT x) FROM R;   ____      (value returned)
```

---

## Q18. NULL and three-valued logic (0.4 pts)

Use the `Staff` table from Reference data. Give the value returned by
`SELECT COUNT(*) FROM Staff WHERE <condition>;`

```
  a) bonus > 50                          ____
  b) NOT (bonus > 50)                    ____
  c) bonus > 50 OR bonus <= 50           ____
  d) bonus = NULL                        ____
  e) bonus IS NULL                       ____
  f) bonus > 50 OR name = 'Ben'          ____
```

---

## Q19. Aggregates and NULL (0.4 pts)

Use the `Staff` table from Reference data.

```
  (a) SELECT COUNT(*), COUNT(bonus), SUM(bonus), AVG(bonus), MIN(bonus), MAX(bonus)
      FROM Staff;

        COUNT(*) ____  COUNT(bonus) ____  SUM ____  AVG ______  MIN ____  MAX ____
                                                    (2 decimals)

  (b) SELECT AVG(COALESCE(bonus, 0)) FROM Staff;                          ______

  (c) SELECT COUNT(*), SUM(bonus) FROM Staff WHERE id > 10;     ______ , ______

  (d) "MIN(bonus) returns NULL here, because the bonus column contains NULLs."

        ( ) True      ( ) False
```

---

## Q20. GROUP BY, HAVING, BETWEEN and clause order (0.5 pts)

```
  Rental
  ┌─────┬──────────┬────────────┬──────┐
  │ rid │ customer │ film       │ days │
  ├─────┼──────────┼────────────┼──────┤
  │  1  │ kim      │ Alien      │   3  │
  │  2  │ kim      │ Brazil     │   5  │
  │  3  │ lea      │ Alien      │   2  │
  │  4  │ lea      │ Alien      │   7  │
  │  5  │ max      │ Casablanca │   4  │
  │  6  │ max      │ Brazil     │   1  │
  │  7  │ max      │ Alien      │   6  │
  │  8  │ noa      │ Brazil     │   5  │
  │  9  │ noa      │ Casablanca │ NULL │
  └─────┴──────────┴────────────┴──────┘
```

```sql
SELECT   customer, COUNT(*) AS n, SUM(days) AS total
FROM     Rental
WHERE    days BETWEEN 2 AND 6
GROUP BY customer
HAVING   COUNT(*) >= 2
ORDER BY total DESC;
```

```
  (a) Write the result table (all rows, in order):

        customer │ n │ total
        ─────────┼───┼──────
        ________ │ _ │ ____
        ________ │ _ │ ____
        ________ │ _ │ ____

  (b) The analyst actually wanted rentals of "at least 2 but fewer than 6 days".
      Which WHERE condition says that?

        ( )  days BETWEEN 2 AND 6
        ( )  days >= 2 AND days < 6
        ( )  days > 2 AND days <= 6
        ( )  days > 2 AND days < 6

  (c) With the condition from (b), how many rows does the query return?   ____

  (d) Number the clauses in their LOGICAL evaluation order (1 = first):

        SELECT ___   FROM ___   WHERE ___   GROUP BY ___   HAVING ___   ORDER BY ___
```

---

## Q21. Nested queries: IN, ANY, ALL, EXISTS, NOT EXISTS (0.5 pts)

```
  Product                          OrderLine
  ┌─────┬──────┬───────┐           ┌─────┬──────┐
  │ pid │ name │ price │           │ oid │ pid  │
  ├─────┼──────┼───────┤           ├─────┼──────┤
  │  1  │ pen  │   10  │           │ 100 │   1  │
  │  2  │ cup  │   25  │           │ 100 │   2  │
  │  3  │ mug  │   40  │           │ 101 │   2  │
  │  4  │ lamp │   80  │           │ 102 │   4  │
  └─────┴──────┴───────┘           │ 103 │ NULL │
                                   └─────┴──────┘
```

Write the set of names returned (write ∅ if empty).

```
  a) SELECT name FROM Product
     WHERE price > ALL (SELECT price FROM Product WHERE price < 50);       { ________ }

  b) SELECT name FROM Product
     WHERE price > ANY (SELECT price FROM Product WHERE price < 50);       { ________ }

  c) SELECT name FROM Product AS P
     WHERE NOT EXISTS (SELECT * FROM OrderLine AS L WHERE L.pid = P.pid);  { ________ }

  d) SELECT name FROM Product
     WHERE pid NOT IN (SELECT pid FROM OrderLine);                         { ________ }

  e) SELECT name FROM Product
     WHERE pid IN (SELECT pid FROM OrderLine);                             { ________ }
```

---

## Q22. Inner join vs outer join, and what COUNT counts (0.5 pts)

```
  Film                         Award
  ┌─────┬────────────┐         ┌─────┬──────┐
  │ fid │ title      │         │ fid │ year │
  ├─────┼────────────┤         ├─────┼──────┤
  │  1  │ Alien      │         │  1  │ 1980 │
  │  2  │ Brazil     │         │  3  │ 1944 │
  │  3  │ Casablanca │         │  3  │ 1943 │
  │  4  │ Dune       │         └─────┴──────┘
  └─────┴────────────┘
```

```sql
-- A
SELECT f.title, COUNT(*) AS n
FROM   Film f JOIN Award a ON a.fid = f.fid
GROUP BY f.title;

-- B
SELECT f.title, COUNT(a.year) AS n
FROM   Film f LEFT JOIN Award a ON a.fid = f.fid
GROUP BY f.title;

-- C
SELECT f.title, COUNT(*) AS n
FROM   Film f LEFT JOIN Award a ON a.fid = f.fid
GROUP BY f.title;

-- D
SELECT f.title, COUNT(a.year) AS n
FROM   Film f LEFT JOIN Award a ON a.fid = f.fid
WHERE  a.year > 1950
GROUP BY f.title;
```

```
  (a) Which query lists EVERY film with its number of awards (0 for films with none)?
        ( ) A     ( ) B     ( ) C     ( ) D

  (b) Rows returned by A ____        Rows returned by D ____

  (c) Value of n for Brazil in query C ____
```

---

## Q23. INSERT, UPDATE, DELETE and views (0.4 pts)

Mark all statements that are correct.

```
[ ]  A. DELETE FROM Customer; removes every row but keeps the table definition.
        DROP TABLE Customer; removes the table itself.

[ ]  B. In  UPDATE Product SET price = price * 1.1 WHERE price < 20;  the price on the
        right-hand side of = is the value before the update.

[ ]  C. Customer(id, name, address) has no NOT NULL or DEFAULT on address.
        INSERT INTO Customer (id, name) VALUES (7, 'Sam');  is rejected because no
        value is given for address.

[ ]  D. A view created with CREATE VIEW stores a copy of its rows when it is created, so
        later changes to the base tables are not visible through the view.

[ ]  E. A materialized view stores its result and must be refreshed or maintained when
        its base tables change.

[ ]  F. A view defined with GROUP BY and SUM(...) is in general updatable.
```

---

## Q24. IMDB: write the query (outer join, inclusive range) (0.5 pts)

IMDB schema (PostgreSQL):

```
  titles(title_id PK, type, primary_title, original_title, is_adult, premiered, ended,
         runtime_minutes, genres)
  ratings(title_id PK, rating, votes)
  episodes(episode_title_id, show_title_id, season_number, episode_number)
  akas(title_id, title, region, language, types, attributes, is_original_title)
  crew(title_id, person_id, category, job)
  people(person_id PK, name, born, died)
```

> List `primary_title`, `premiered` and `rating` of every title of type `'movie'` that
> premiered from 2010 to 2015, **both years included**. Movies that have no row in
> `ratings` must still appear, with a NULL rating. Highest rating first.

```
  ______________________________________________________________________

  ______________________________________________________________________

  ______________________________________________________________________

  ______________________________________________________________________
```

---

## Q25. IMDB: write the queries (GROUP BY / HAVING, NOT EXISTS) (0.5 pts)

Same schema as Q24.

```
  (a) For each person, count the DISTINCT titles they directed (crew.category =
      'director') that have rating >= 8.0 and at least 10 000 votes. Show the person's
      name and the count, only for people with at least 3 such titles, largest count
      first.

      ____________________________________________________________________

      ____________________________________________________________________

      ____________________________________________________________________

  (b) List title_id and primary_title of every title of type 'tvSeries' that has no
      episodes at all in the episodes table.

      ____________________________________________________________________

      ____________________________________________________________________
```

---
---

## Answer sheet

```
  Q1  (a) ______________  (b) 1 ____ 2 ____ 3 ____ 4 ____
  Q2  ____________________
  Q3  (a) card_no ____ name ____ birth_date ____ age ____ emails ____   (b) ____
  Q4  (a) 1 ____ 2 ____ 3 ____ 4 ____   (b) ____________
  Q5  ____________________
  Q6  (a) ____________   (b) superkeys ____  candidate keys ____
  Q7  a__ b__ c__ d__ e__ f__ g__ h__ i__    DELETE can only violate ____________
  Q8  (a) __ __ __ tid=____  (b) __ __ __  (c) __ , __  (d) ____
  Q9  (a) ____________   (b) ____________
  Q10 ____________________
  Q11 ____________________
  Q12 × ____ ⋈= ____ ⋈≠ ____ deg⋈ ____ deg* ____ ⟕ ____ ⟖ ____ ⟗ ____
  Q13 (a) ________  (b) ________  (c) ____
  Q14 (a) ____  (b) free ____ bound ____
  Q15 (a) ____________  (b) see your expressions
  Q16 (a) ____ , ____  (b) ____ , ____  (c) ____________
  Q17 ∪ ____ ∪ALL ____ ∩ ____ ∩ALL ____ − ____ −ALL ____ DISTINCT ____ COUNT ____
  Q18 a__ b__ c__ d__ e__ f__
  Q19 (a) __ __ ___ ______ __ ___  (b) ____  (c) __ , ____  (d) ____
  Q20 (a) ______________  (b) ____  (c) ____  (d) ______________
  Q21 a ______ b ______ c ______ d ______ e ______
  Q22 (a) ____  (b) A ____ D ____  (c) ____
  Q23 ____________________
  Q24 see your query
  Q25 see your queries
```

---

## Coverage

E&N = Elmasri & Navathe, *Fundamentals of Database Systems* 7th ed. (main book).
SKS = Silberschatz, Korth & Sudarshan, *Database System Concepts* 7th ed. (alternative book).
Lecture slide numbers refer to the text extractions of lectures 1–3.

| Q | Concept | Lecture | E&N § | SKS § | Note |
|---|---|---|---|---|---|
| 1 | DBMS vs flat files, logical/physical data independence, ANSI/SPARC levels | L1 s.2–9, 17, 30 | 1.3, 2.2 | 1.2, 1.3.3–1.3.4 | |
| 2 | DDL vs DML | L1 s.24 · L3 s.14–19, 29–31 | 2.3.1, 6.1, 6.4 | 1.4.1–1.4.4 | DELETE FROM vs DROP TABLE |
| 3 | ER attributes (key, composite, multivalued, derived); weak entity, partial key | L1 s.30 | 3.3.1–3.3.2, 3.5 | 6.3, 6.5.3 | |
| 4 | Cardinality ratio, participation, (min, max) | L1 s.30 | 3.4.3, 3.7.4 | 6.4 | variant of G1 Q9 / NG1 Q2 ("zero or" = optional) |
| 5 | Relation, schema, tuple, domain, degree, NULL | L2 s.5–17, 20, 24 | 5.1.1–5.1.2 | 2.1 | |
| 6 | Superkey, candidate key, primary key, UNIQUE + NULL | L2 s.25–26 · L3 s.18 | 5.2.2 | 2.3, 4.4.3 | |
| 7 | Domain, key, entity, referential integrity vs INSERT/DELETE/UPDATE | L2 s.21–30 | 5.2.1–5.2.4, 5.3.1–5.3.3 | 2.3, 4.4.5 | |
| 8 | ON DELETE SET NULL / CASCADE, `= NULL` in DELETE | L2 s.30–32 · L3 s.19 | 6.2.2 | 4.4.5 | |
| 9 | RA primitives vs derived; σ cascade/commute, π not commutative, \|R×S\| | L2 s.12, 36–43 | 8.1–8.3.3 | 2.6.1–2.6.6 | |
| 10 | Substitute the premise before firing a rule | L2 s.9–12 | 8.2.2 | 2.6.4 | ⚠️ variant of NG1 Q11 |
| 11 | SQL → RA, selection/projection pushdown | L2 s.42–43, 47 | 8.3.5, 8.5 | 2.6.9 | variant of G1 Q10 |
| 12 | Cross product, theta, equi, natural, outer joins; degree | L2 s.42–45 | 8.2.2, 8.3.1–8.3.2, 8.4.4 | 2.6.4–2.6.5, 4.1.1–4.1.3 | inline table |
| 13 | Division, and its SQL NOT EXISTS/EXCEPT form | L2 s.36 | 8.3.4, 7.1.4 | 3.8.3 | inline table |
| 14 | Reading TRC; free vs bound variables | L3 s.4–8 | 8.6.1–8.6.4 | 27.1 (online ch.) | |
| 15 | ∃/∀ transformations, safe expressions, writing TRC | L3 s.5–10 | 8.6.3, 8.6.6–8.6.8 | 27.1 (online ch.) | |
| 16 | Aliases, self-join, DISTINCT vs ALL | L3 s.20–26 | 6.3.2, 6.3.4 | 3.3, 3.4.1 | inline table |
| 17 | UNION/INTERSECT/EXCEPT and their ALL forms; NULL in set ops | L3 s.27 | 6.3.4 | 3.5, 3.6 | inline table |
| 18 | NULL and three-valued logic in WHERE | L3 s.35–36 | 7.1.1 | 3.6 | inline table |
| 19 | Aggregates ignore NULL; COUNT(*) vs COUNT(col); empty input | L3 s.40–41 | 7.1.7 | 3.7.1, 3.7.4 | ⚠️ variant of NG1 Q7 |
| 20 | GROUP BY/HAVING, clause order, BETWEEN | L3 s.25, 40–41 | 6.3.5, 7.1.8, 7.1.11 | 3.4.5, 3.7.2–3.7.3 | ⚠️ variant of NG1 Q3 |
| 21 | Nested queries: IN, ANY, ALL, EXISTS, NOT EXISTS, NOT IN + NULL | L3 s.37–39 | 7.1.2–7.1.4 | 3.8.1–3.8.3 | inline table |
| 22 | Inner join filters; outer join; COUNT(*) vs COUNT(col); ON vs WHERE | L2 s.45 · L3 s.24 | 7.1.6, 7.1.7, 8.4.4 | 4.1.2–4.1.3 | ⚠️ variant of NG1 Q4 |
| 23 | INSERT/UPDATE/DELETE semantics; views vs materialized views | L3 s.29–32, 42–43 | 6.4, 7.3 | 3.9, 4.2 | |
| 24 | IMDB: LEFT JOIN + inclusive range | L3 s.24–25 | 7.1.6, 6.3.5 | 4.1.3, 3.4.5 | ⚠️ INNER JOIN filters + BETWEEN, write-the-query |
| 25 | IMDB: GROUP BY/HAVING with COUNT(DISTINCT); NOT EXISTS | L3 s.37–41 | 7.1.4, 7.1.8 | 3.7, 3.8.3 | write-the-query |

Lecture 0 (course overview) has no testable content beyond the exam format; it is not
mapped to a question.

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — DBMS vs files, data independence, three levels

**Answer:** (a) **A, B**. (b) 1 **External**, 2 **Conceptual**, 3 **Internal**, 4 **Internal**.

```
  A ✓  This is the lecture's books.csv motivation (L1 s.2–9) and E&N's
       program-data independence: in file processing the record layout lives
       inside each program; in a DBMS it lives once, in the catalog.

  B ✓  Index or file placement = INTERNAL schema. Conceptual schema and queries
       untouched ⇒ physical data independence. (E&N's example: an access path on
       SECTION by Semester and Year.)

  C ✗  Mislabelled. Changing the internal schema without touching the conceptual
       one is PHYSICAL independence. LOGICAL independence = change the conceptual
       schema without changing the external schemas / applications.

  D ✗  Backwards. Logical independence is the harder one: structural and
       constraint changes must not break the views that programs depend on.

  E ✗  The three schemas are only DESCRIPTIONS. Data exists only at the physical
       level; the mappings translate requests and results between descriptions.
```

```
  EXTERNAL     views, users, exposed data               ─► item 1
     │  external/conceptual mapping      (logical independence lives here)
  CONCEPTUAL   tables, attributes, keys, constraints     ─► item 2
     │  conceptual/internal mapping      (physical independence lives here)
  INTERNAL     indexes, volumes, pages, bytes            ─► items 3, 4
```

### Q2 — DDL vs DML

**Answer:** **CREATE TABLE, ALTER TABLE, DROP TABLE.**

```
  DDL  defines or changes the SCHEMA:   CREATE, ALTER, DROP
  DML  reads or changes the DATA:       SELECT, INSERT, UPDATE, DELETE

  ✗ DELETE FROM Book;   empties the table but the definition stays.
                        It is DML even though it removes "everything".
  ✗ INSERT / UPDATE     change rows, not the schema.
```

### Q3 — ER attributes and weak entities

**Answer:** (a) card_no **key**, name **composite**, birth_date **simple**, age **derived**,
emails **multivalued**. (b) **The first statement.**

```
  ( _card_no_ )        key            underlined oval
  (   name    )        composite      oval with (first) (last) attached
  ( birth_date )       simple         plain oval, stored, single-valued
  ( . age . )          derived        dashed oval: computed from birth_date
  (( emails ))         multivalued    double oval: one OR MORE values

  In the relational model a multivalued attribute becomes its own relation,
  e.g. MemberEmail(card_no, email), because domains must be atomic (see Q5 C).
```

```
  +===========+                              +--------+
  ||  COPY   ||====N====<<HAS_COPY>>----1----| TITLE  |
  +===========+                              +--------+
       |                                          |
  ( _ _copy_no_ _ )                          ( _ISBN_ )
  partial key, dashed underline              key, solid underline

  double rectangle = weak entity     double diamond = identifying relationship
  double line      = total participation of COPY

  ✓ weak: copy_no alone repeats across titles, so COPY has no key of its own.
     Identifier = owner key + partial key = (ISBN, copy_no).
     A weak entity always has TOTAL participation in its identifying relationship.

  ✗ "total participation makes it weak": the converse does NOT hold. E&N's
     DRIVER_LICENSE depends on PERSON (total) but has License_number as its own
     key, so it is strong. Weak = no key of its own.

  ✗ "copy_no unique across the library": then it would be a key and COPY would
     not be weak. A partial key is unique only among entities with the SAME owner.

  ✗ "TITLE is weak": TITLE has its own key (ISBN). The owner is the strong side.
```

E&N's ER model has no primary-key concept (it is chosen during mapping); SKS calls the
partial key a *discriminator* and gives the weak entity set the primary key
"identifying set's key ∪ discriminator". Same idea, different words.

### Q4 — Cardinality, participation, (min, max)

**Answer:** (a) 1 **1:N**, 2 **N:1**, 3 **N:M**, 4 **1:1**. (b) **A, B, C.**

```
  Procedure: fix one entity on each side and ask "how many at MOST on the other side?"

  Mother  → Child:  one mother, many children      (1 : N)
  Employee→ Dept:   many employees, one dept       (N : 1)   order of the pair matters
  Author  ↔ Book:   many both ways                 (N : M)
  Person  ↔ Passport: max 1 both ways             (1 : 1)

  Item 4 is the "zero or one" trap again: "zero" only says participation is
  OPTIONAL (partial). The ratio is set by the MAXIMUM on each side ⇒ 1:1.
```

```
  (min,max) next to E = E's OWN participation (E&N Fig. 3.15, SKS l..h the same way)

        (1,1)                               (0,N)
  EMPLOYEE ─────── WORKS_IN ─────────────── DEPARTMENT
  each employee in exactly 1 instance       each department in 0..N instances

  A ✓  (1,1) on EMPLOYEE: min 1 max 1 ⇒ exactly one department.
  B ✓  min 0 on DEPARTMENT ⇒ partial participation, may have no employees.
  C ✓  Dept max N, employee max 1 ⇒ DEPARTMENT:EMPLOYEE = 1:N.
  D ✗  min = 1 ⇒ TOTAL participation (drawn as a double line in Chen notation).
  E ✗  Reading direction reversed. The pair next to EMPLOYEE is about each
       EMPLOYEE, not about each department. This is the exact misreading SKS
       warns about (p. 256).
```

Note the placement differs between notations: in 1/N labels and in UML multiplicities the
number next to an entity type limits how many of *that* type relate to one entity on the
other side, so UML would write `1..1` next to DEPARTMENT and `0..*` next to EMPLOYEE. Always
check which convention a diagram uses.

### Q5 — Relations, tuples, domains, NULL

**Answer:** **A, B, E.**

```
  A ✓  A relation is a SET: no tuple order. Same tuples ⇒ same state.

  B ✓  r(R) ⊆ dom(A) × dom(B) × dom(C)  ⇒  at most |dom(A)|·|dom(B)|·|dom(C)|
       = 3 · 4 · 2 = 24 tuples                        (lecture 2, slide 16 mini quiz)

  C ✗  Domains hold ATOMIC values. A set is not a value; a multivalued attribute
       goes into a separate relation (lecture 2 slide 24, first normal form).

  D ✗  Degree (arity) = number of ATTRIBUTES. Number of tuples = cardinality.

  E ✓  NULL can mean unknown, exists-but-unavailable, or not applicable. E&N uses
       exactly Visa_status as its "does not apply" example.
```

### Q6 — Keys

**Answer:** (a) **A, C.** (b) **12** superkeys, **2** candidate keys.

```
  A ✓  {pnr} is unique ⇒ any superset of it is unique ⇒ superkey.
  B ✗  Not MINIMAL: drop name and {pnr} is still unique.
  C ✓  {email} is unique and has no proper non-empty subset ⇒ minimal.
  D ✗  A relation has exactly ONE primary key. The other candidate key is
       declared UNIQUE (an alternate / unique key).
  E ✗  Entity integrity is about the PRIMARY key only. A UNIQUE column may hold
       NULL unless declared NOT NULL (SKS 4.4.3). It is a design smell, not an
       entity-integrity violation.
```

```
  Superkeys = attribute sets that contain pnr OR email.
  4 attributes. Supersets of {pnr}:        2^3 = 8
                Supersets of {email}:      2^3 = 8
                Supersets of {pnr,email}:  2^2 = 4   (counted twice)
  8 + 8 − 4 = 12 superkeys.     Candidate keys = minimal ones: {pnr}, {email} = 2.
```

### Q7 — Constraint violations

**Answer:** a **N**, b **E**, c **K**, d **R**, e **D**, f **R**, g **N**, h **R**, i **N**.
A DELETE can only violate **referential integrity**.

```
  a  N   new key 3, ID1020 exists                         → accepted
  b  E   NULL in the primary key exam_id                  → entity integrity
  c  K   exam_id 2 already exists                         → key constraint
  d  R   no Course row 'DD1337'                           → referential integrity
  e  D   'sixty' is not in dom(INT)                       → domain (type) constraint
  f  R   Exam 1 and 2 still reference IV1351; no ON DELETE ⇒ RESTRICT/NO ACTION
  g  N   nothing references ID1020                        → deleted fine
  h  R   changing a referenced PK = delete old + insert new; Exams still point
         at 'IV1351' and there is no ON UPDATE CASCADE
  i  N   a foreign key may be NULL ("FK is NULL OR refers to an existing tuple")

  INSERT can violate everything.  UPDATE can violate everything.
  DELETE can only break references INTO the deleted row.         (L2 s.29–30)
```

### Q8 — SET NULL and CASCADE

**Answer:** (a) Team **1**, Player **3**, Goal **4**, Ada's tid **NULL**.
(b) Team **1**, Player **1**, Goal **1**. (c) **0** rows deleted, Goal **4**. (d) **Rejected**.

```
  (a) DELETE team 1 → Player.tid ON DELETE SET NULL
        Player: (10,Ada,NULL) (11,Bo,NULL) (12,Cy,2)     players are NOT deleted
        Goal:   untouched, 4 rows                         nothing referenced a team

  (b) DELETE players with tid IS NULL → 10 and 11 go
        Goal.pid ON DELETE CASCADE → goals 100, 103 (pid 10) and 101 (pid 11) go
        left: Team {2}, Player {12}, Goal {102}   ⇒ 1, 1, 1

  (c) tid = NULL is UNKNOWN for every row, so WHERE selects nothing.
        0 rows deleted, no cascade, Goal still 4.   Use IS NULL.

  (d) Without an action the default is RESTRICT / NO ACTION: deleting players that
      goals still reference is refused, and the whole statement fails.
      SET NULL would not have been possible either: Goal.pid is NOT NULL.
```

This is the lecture's Mission/Astronaut example (L2 s.31–32): a nullable FK can use SET NULL,
a NOT NULL FK needs CASCADE (or rejection), and cascades chain through further FKs.

### Q9 — Primitives and laws

**Answer:** (a) **−, ρ, ∪.** (b) **A, D.**

```
  PRIMITIVE  σ  π  ∪  −  ×  ρ           (E&N 8.3.3 "complete set")
  DERIVED    ∩ = R − (R − S)
             ⋈_θ = σ_θ(R × S)
             ÷ = built from π, ×, −
             outer joins = join ∪ padded dangling tuples
```

```
  A ✓  σ cascades and commutes: both orders equal the conjunction.

  B ✗  Right side is ill-formed: π_{name} has already dropped price, so
       π_{name,price} cannot be applied. π_{L1}(π_{L2}(R)) = π_{L1}(R) only if L1 ⊆ L2.

  C ✗  |R × S| = |R| · |S| = 7 · 0 = 0. Not a sum.

  D ✓  ∪ and ∩ are commutative (and associative), straight from set theory.

  E ✗  − is not commutative: {1,2} − {2} = {1}, {2} − {1,2} = ∅.

  F ✗  R ⊆ S gives only ONE direction of inclusion, not R = S.
       R = {1}, S = {1,2}:  R × S = {(1,1),(1,2)},  S × R = {(1,1),(2,1)}   differ.
       Contrast with Q10, where the premise does force equality.
```

### Q10 — Substitute the premise ⚠️

**Answer:** **True.**

```
  Premise:  X ∪ Y = X ∩ Y.

      X ⊆ X ∪ Y = X ∩ Y ⊆ Y      ⇒  X ⊆ Y
      Y ⊆ X ∪ Y = X ∩ Y ⊆ X      ⇒  Y ⊆ X
                                  ⇒  X = Y

  Substitute Y := X before applying any rule:
      X × Y = X × X
      Y × X = X × X               ⇒  equal  ⇒  TRUE

  The memorised rule "× is not commutative" is a statement about GENERAL X, Y.
  The premise removes the generality. Same trap as NG1 Q11 (A = B ⇒ A × B = B × A),
  with the equality hidden one step deeper.
```

### Q11 — SQL to relational algebra

**Answer:** **A, B, D.**

```
  A ✓  Both single-table filters pushed to their own side, join condition at the join.

  B ✓  The literal translation: FROM = ×, WHERE = σ, SELECT = π.

  C ✗  σ_{C.cid=O.cid} is applied to C alone, but O.cid is not an attribute of C.
       A predicate can be pushed below × only if ALL its attributes come from ONE side;
       a join condition never qualifies.

  D ✓  Projection pushdown done right: π keeps C.cid (needed by the join) and
       C.name (needed in the output). σ on O.total after the join is fine.

  E ✗  π_{C.name} throws away C.cid before the join that needs it ⇒ ill-formed.
```

The SQL query returns a bag and the algebra returns a set; like graded quiz 1 Q10, the course
treats these as equivalent for this kind of question (C.cid is a key here, so D's inner π
removes no duplicates anyway).

### Q12 — Joins on a small instance

**Answer:** × **8**, ⋈= **2**, ⋈≠ **4**, degree ⋈ **5**, degree * **4**, ⟕ **4**, ⟖ **3**, ⟗ **5**.

```
  × : 4 · 2 = 8 combinations                           |R × S| = |R|·|S|

  ⋈ Emp.dept = Dept.dept
        Ann 10 Sales
        Dan 10 Sales                                   → 2
        Ben (20) has no partner, Cia (NULL) never matches: NULL = x is UNKNOWN

  ⋈ Emp.dept ≠ Dept.dept   (theta join)
        Ann 10 – HR 30
        Ben 20 – Sales 10,  Ben 20 – HR 30
        Dan 10 – HR 30                                 → 4
        Cia: NULL ≠ x is UNKNOWN too, so Cia appears in NEITHER theta join

  degree: equijoin keeps both dept columns 3 + 2 = 5
          natural join keeps one copy      3 + 2 − 1 = 4     (L2 s.44)

  ⟕ keeps all 4 Emp rows: Ann/Sales, Dan/Sales, Ben/NULL, Cia/NULL        → 4
  ⟖ keeps all 2 Dept rows: Sales twice (Ann, Dan) + HR padded with NULL  → 3
  ⟗ = inner 2 + left-only 2 (Ben, Cia) + right-only 1 (HR)               → 5
```

Notation: the lecture and E&N write the natural join as `*`; SKS writes it as `⋈` with no
subscript.

### Q13 — Division

**Answer:** (a) T2 = **{s2, s4}**. (b) Takes ÷ Req = **{s1, s3}**. (c) **The NOT EXISTS … EXCEPT query.**

```
  T1 = π_student(Takes) = {s1, s2, s3, s4}
  T1 × Req = every student paired with c1 and c2      (8 pairs)
  (T1 × Req) − Takes = pairs that SHOULD exist but don't:
        (s2,c2)   (s4,c1)   (s4,c2)
  T2 = {s2, s4}           students missing at least one required course
  T  = T1 − T2 = {s1, s3}

  check: s1 has c1,c2 ✓   s2 lacks c2 ✗   s3 has c1,c2 ✓   s4 lacks both ✗
```

```
  ✗ IN (SELECT course FROM Req)      "SOME required course" → {s1, s2, s3}
  ✓ NOT EXISTS (Req EXCEPT mine)     "no required course is missing" = ALL
  ✗ join with Req                    again "some", and with duplicates (s1 twice, s3 twice)
```

Division answers "for ALL" questions. SQL has no ÷; E&N 7.1.4 and SKS 3.8.3 use exactly this
NOT EXISTS / EXCEPT pattern.

### Q14 — Reading TRC

**Answer:** (a) **The first option.** (b) free **t**; bound **a, b**.

```
  ∃a ∈ Author ( ... a[country] = 'SE' ...)          a Swedish author exists ...
      t[name] = a[name]                              ... and t carries that name
      ¬∃b ∈ Book ( b[aid] = a[aid] ∧ crime )         ... and NO crime book by a exists

  An author with zero books satisfies ¬∃b trivially ⇒ included.
      ✗ option 2 adds "at least one book", which the formula never requires
      ✗ option 3 asks for an existing non-crime book: ∃, not ¬∃
      ✗ option 4 negates the country test and turns the outer ∧ into ∨

  t appears left of the bar and is not quantified ⇒ FREE.
  a and b are introduced by ∃ ⇒ BOUND.
```

Same shape as the lecture's "Italian authors who have not written any horror book" (L3 s.7).

### Q15 — Quantifiers, safety, writing TRC

**Answer:** (a) **A, B, E.** (b) model answers below.

```
  A ✓  ¬(t ∈ Author) holds for infinitely many tuples, almost all built from values
       that are nowhere in the database ⇒ unsafe (E&N 8.6.8, L3 s.10).
  B ✓  "true for all" = "there is no counterexample".
  C ✗  ¬∃x P(x) ≡ ∀x ¬P(x). "Not one x has P" is much stronger than "some x lacks P".
  D ✗  s is bound by ∃; only t is free.
  E ✓  L3 s.10: algebra and calculus are equivalent expression-wise (for safe
       expressions). SQL mixes both.
  F ✗  TRC is DECLARATIVE: it says what the result is, not how. Relational algebra
       is the procedural one.
```

```
  (i)  { t | ∃b ∈ Book ( t[title] = b[title]
                          ∧ ∃r ∈ Review ( r[isbn] = b[isbn] ∧ r[stars] = 5 ) ) }

  (ii) { t | ∃r ∈ Review ( t[reviewer] = r[reviewer]
                ∧ ∀b ∈ Book ( ∃s ∈ Review ( s[reviewer] = r[reviewer]
                                            ∧ s[isbn] = b[isbn]
                                            ∧ s[stars] = 5 ) ) ) }

       equivalently, with  ∀b P(b) ≡ ¬∃b ¬P(b):
       ... ∧ ¬∃b ∈ Book ( ¬∃s ∈ Review ( s[reviewer] = r[reviewer]
                                         ∧ s[isbn] = b[isbn] ∧ s[stars] = 5 ) )
```

Points to check in your own answer: t is the only free variable; every quantified variable
ranges over a relation (`∈ Book`, `∈ Review`), which keeps the expression safe; (ii) needs ∀
(or ¬∃¬∃), a plain ∃ gives "5 stars to SOME book".

### Q16 — Aliases, self-joins, DISTINCT

**Answer:** (a) **5** rows; Ivy is **not** listed as emp. (b) **3** rows; **5** without DISTINCT.
(c) **{Liv, Mo}**.

```
  Query 1:  emp │ boss
            ────┼─────
            Jon │ Ivy
            Kai │ Ivy
            Liv │ Jon
            Mo  │ Jon
            Ned │ Liv            Ivy's boss is NULL; NULL = eid is never TRUE,
                                 so Ivy has no row as emp (inner join filters)

  Query 2:  bosses: Ivy, Ivy, Jon, Jon, Liv  → DISTINCT {Ivy, Jon, Liv} = 3
            SELECT ALL (the default) keeps all 5

  Query 3:  E ─boss→ B ─boss→ G = Ivy  (two levels below Ivy)
            Liv → Jon → Ivy  ✓     Mo → Jon → Ivy  ✓
            Ned → Liv → Jon  ✗     Jon, Kai → Ivy → NULL ✗
```

The aliases are mandatory: one relation plays two (or three) roles, and `E.boss = B.eid` is
only expressible if each role has its own tuple variable (L3 s.26, E&N Q8).

### Q17 — Set and bag operations

**Answer:** UNION **5**, UNION ALL **11**, INTERSECT **3**, INTERSECT ALL **3**, EXCEPT **1**,
EXCEPT ALL **3**, DISTINCT **4**, COUNT(DISTINCT x) **3**.

```
  copies     1   2   3   4   NULL
  R          3   1   1   0    1
  S          1   2   0   1    1

  UNION          set of values      {1,2,3,4,NULL}                     → 5
  UNION ALL      R + S copies       6 + 5                              → 11
  INTERSECT      in both            {1,2,NULL}                         → 3
  INTERSECT ALL  min copies         1:1  2:1  NULL:1                   → 3
  EXCEPT         in R not S         {3}                                → 1
  EXCEPT ALL     R − S if > 0       1: 3−1=2   2: 1−2→0   3: 1   NULL: 0 → 3 (1,1,3)

  SELECT DISTINCT x FROM R  → 1, 2, 3, NULL                            → 4 rows
  COUNT(DISTINCT x)         → NULL is not counted                      → 3
```

The NULL rows behave as one value: DISTINCT and the set operations treat two NULLs as
"identical" (SKS 3.6), unlike a WHERE comparison where `NULL = NULL` is UNKNOWN. Plain
UNION/INTERSECT/EXCEPT remove duplicates; the ALL forms keep them.

### Q18 — NULL and three-valued logic

**Answer:** a **2**, b **1**, c **3**, d **0**, e **2**, f **3**.

```
  bonus:          Ann 100   Ben NULL   Cia 0   Dan 250   Eva NULL

  a) bonus > 50              T          U         F        T         U      → 2
  b) NOT(bonus > 50)         F          U         T        F         U      → 1
  c) > 50 OR <= 50           T          U         T        T         U      → 3
  d) bonus = NULL            U          U         U        U         U      → 0
  e) bonus IS NULL           F          T         F        F         T      → 2
  f) > 50 OR name='Ben'      T       U OR T=T     F        T      U OR F=U  → 3

  Only TRUE selects a row. NOT U = U, so a) + b) ≠ 5: the NULL rows fall out of BOTH.
  c) looks like a tautology but is not one under three-valued logic.
  f) U OR T = T is what lets Ben in.
```

### Q19 — Aggregates and NULL ⚠️

**Answer:** (a) **5, 3, 350, 116.67, 0, 250**. (b) **70**. (c) **0, NULL**. (d) **False.**

```
  values seen by the aggregates: 100, 0, 250         (the two NULLs are skipped)

  COUNT(*)      = 5        rows
  COUNT(bonus)  = 3        non-NULL values
  SUM(bonus)    = 100 + 0 + 250 = 350
  AVG(bonus)    = 350 / 3 = 116.67       NOT 350 / 5
  MIN(bonus)    = 0        0 is a value, NULL is not
  MAX(bonus)    = 250

  (b) COALESCE turns NULL into 0 first: (100+0+0+250+0) / 5 = 350 / 5 = 70
  (c) no rows: COUNT(*) = 0, SUM over an empty input = NULL (not 0)
  (d) False. Aggregates ignore NULL; MIN/MAX/SUM/AVG return NULL only when there is
      no non-NULL value at all.
```

Same rule as non-graded quiz 1 Q7 (`MAX` does not need a NULL-free column), now with numbers
that show how far apart `COUNT(*)` and `COUNT(col)`, and `AVG(col)` and `AVG(COALESCE(col,0))`,
can be.

### Q20 — GROUP BY, HAVING, BETWEEN ⚠️

**Answer:** (a) (max, 2, 10), (kim, 2, 8). (b) **days >= 2 AND days < 6**. (c) **1** row.
(d) FROM 1, WHERE 2, GROUP BY 3, HAVING 4, SELECT 5, ORDER BY 6.

```
  WHERE days BETWEEN 2 AND 6     ≡  days >= 2 AND days <= 6   (BOTH ends included)

  rid  cust  days   kept?
   1   kim    3     ✓
   2   kim    5     ✓
   3   lea    2     ✓  ◄ boundary, included
   4   lea    7     ✗
   5   max    4     ✓
   6   max    1     ✗
   7   max    6     ✓  ◄ boundary, included
   8   noa    5     ✓
   9   noa  NULL    ✗  (NULL BETWEEN 2 AND 6 is UNKNOWN)

  GROUP BY:  kim (2, 8)   lea (1, 2)   max (2, 10)   noa (1, 5)
  HAVING COUNT(*) >= 2:   kim, max
  ORDER BY total DESC:    max 10, kim 8

        customer │ n │ total
        max      │ 2 │  10
        kim      │ 2 │   8
```

```
  (b) "at least 2"  → >= 2      "fewer than 6" → < 6
      ✗ BETWEEN 2 AND 6   includes 6 (the NG1 Q3 trap: 1449 instead of 1440)
      ✗ > 2 AND <= 6      both bounds flipped
      ✗ > 2 AND < 6       drops 2

  (c) with >= 2 AND < 6, row 7 (max, 6) is out:
        kim (2, 8)  lea (1, 2)  max (1, 4)  noa (1, 5)  → only kim has n >= 2 → 1 row
      One boundary value changes the answer from 2 rows to 1.

  (d) FROM ─► WHERE ─► GROUP BY ─► HAVING ─► SELECT ─► ORDER BY
      WHERE filters ROWS before grouping; HAVING filters GROUPS after it.
      Both remove rows; neither removes columns.
```

### Q21 — Nested queries

**Answer:** a **{lamp}**, b **{cup, mug, lamp}**, c **{mug}**, d **∅**, e **{pen, cup, lamp}**.

```
  subquery  SELECT price ... WHERE price < 50  →  {10, 25, 40}

  a) > ALL {10,25,40}  ⇔ > 40            → lamp (80)
  b) > ANY {10,25,40}  ⇔ > 10            → cup 25, mug 40, lamp 80   (pen: 10 > 10 is false)

  c) NOT EXISTS a matching OrderLine:
        pen ✓ordered  cup ✓  mug — none  lamp ✓     → {mug}

  d) pid NOT IN {1, 2, 2, 4, NULL}
        for mug: 3 <> 1 AND 3 <> 2 AND 3 <> 4 AND 3 <> NULL
                 T      AND T      AND T      AND U        = U    → not selected
        for every product the NULL makes the result UNKNOWN or FALSE  → ∅

  e) IN is "= ANY": pen, cup, lamp. cup appears ONCE, although it is ordered twice:
     IN tests membership, it does not multiply rows (a join would give cup twice).
```

d) is the reason E&N and SKS write "no matching row" queries with NOT EXISTS (lecture 3
slide 39): NOT EXISTS returned the expected {mug}; NOT IN returned nothing because one
OrderLine has a NULL pid.

### Q22 — Inner vs outer join, and COUNT ⚠️

**Answer:** (a) **B**. (b) A **2** rows, D **1** row. (c) **1**.

```
  Film ⟕ Award on fid:
     Alien       1980
     Brazil      NULL     ◄ padded
     Casablanca  1944
     Casablanca  1943
     Dune        NULL     ◄ padded

  A  INNER JOIN drops Brazil and Dune         → Alien 1, Casablanca 2        (2 rows)
  B  LEFT JOIN + COUNT(a.year)                → Alien 1, Brazil 0,
                                                Casablanca 2, Dune 0          ✓ (4 rows)
  C  LEFT JOIN + COUNT(*)                     → Brazil 1, Dune 1  ✗
     COUNT(*) counts the padded row; COUNT(a.year) skips its NULL
  D  WHERE a.year > 1950 runs AFTER padding:
     NULL > 1950 is UNKNOWN, 1944/1943 are FALSE  → only Alien survives      (1 row)
     The WHERE has turned the outer join back into a filter.
```

```
  Fix for "awards after 1950, but keep every film": put the condition in ON.
     ... LEFT JOIN Award a ON a.fid = f.fid AND a.year > 1950 ...
     → Alien 1, Brazil 0, Casablanca 0, Dune 0
```

This is the non-graded quiz 1 Q4 lesson in miniature: an INNER JOIN, or a WHERE on the
outer-joined side, silently deletes rows, and deleting rows moves every COUNT, MIN and MAX.

### Q23 — DML and views

**Answer:** **A, B, E.**

```
  A ✓  DELETE = DML, rows only.  DROP TABLE = DDL, the table is gone (L3 s.31).
  B ✓  The right side is evaluated on the old row: price 15 becomes 16.5.
  C ✗  Unlisted columns get their DEFAULT, or NULL if there is none. It fails
       only for NOT NULL columns without a default.
  D ✗  That describes a snapshot table (SELECT ... INTO, or CREATE TABLE AS).
       A view is a stored QUERY, recomputed when used, so it is always current
       (L3 s.42).
  E ✓  CREATE MATERIALIZED VIEW stores the rows; they must be refreshed or
       maintained (in PostgreSQL: REFRESH MATERIALIZED VIEW) (L3 s.43).
  F ✗  Aggregate views are not updatable: there is no single base row behind a
       SUM. Join views are generally not updatable either (E&N 7.3.3, SKS 4.2.4).
```

### Q24 — IMDB: outer join + inclusive range ⚠️

**Model answer** (not run against the database):

```sql
SELECT   t.primary_title, t.premiered, r.rating
FROM     titles AS t
LEFT JOIN ratings AS r ON r.title_id = t.title_id
WHERE    t.type = 'movie'
  AND    t.premiered BETWEEN 2010 AND 2015
ORDER BY r.rating DESC NULLS LAST;
```

```
  ✓ LEFT JOIN, so unrated movies stay (with rating NULL).
      An INNER JOIN would silently drop every movie without a ratings row
      (NG1 Q4: an inner join is also a filter).

  ✓ BETWEEN is CORRECT here, because the wording says "both years included".
      premiered >= 2010 AND premiered < 2015 would lose 2015.

  ✓ Filters on t only. A condition on r in WHERE (e.g. r.votes > 100) would remove
      the NULL-padded rows again; put such a condition in the ON clause instead.

  ~ NULLS LAST is optional: PostgreSQL sorts NULL first under DESC by default.
```

Assumes `premiered` is stored as an integer year (not checked against the local dump); if it
were a date the range would be `'2010-01-01'` to `'2015-12-31'`.

### Q25 — IMDB: GROUP BY / HAVING and NOT EXISTS

**Model answers** (not run against the database):

```sql
-- (a)
SELECT   p.name, COUNT(DISTINCT c.title_id) AS n
FROM     people  AS p
JOIN     crew    AS c ON c.person_id = p.person_id
JOIN     ratings AS r ON r.title_id  = c.title_id
WHERE    c.category = 'director'
  AND    r.rating >= 8.0
  AND    r.votes  >= 10000
GROUP BY p.person_id, p.name
HAVING   COUNT(DISTINCT c.title_id) >= 3
ORDER BY n DESC;
```

```
  WHERE  row conditions (category, rating, votes)   — evaluated per joined row
  HAVING group condition (count >= 3)               — evaluated per person
  GROUP BY p.person_id, not just p.name: two different people can share a name.
  COUNT(DISTINCT c.title_id): the question says DISTINCT titles, and a person can
      have more than one crew row for the same title.
  ">= 8.0", ">= 10000", ">= 3": all "at least", all inclusive.
  The inner joins are intended here: titles without ratings cannot satisfy
  rating >= 8.0 anyway.
```

```sql
-- (b)
SELECT t.title_id, t.primary_title
FROM   titles AS t
WHERE  t.type = 'tvSeries'
  AND  NOT EXISTS (SELECT 1
                   FROM   episodes AS e
                   WHERE  e.show_title_id = t.title_id);

-- equivalent anti-join
SELECT t.title_id, t.primary_title
FROM   titles AS t
LEFT JOIN episodes AS e ON e.show_title_id = t.title_id
WHERE  t.type = 'tvSeries' AND e.show_title_id IS NULL;
```

`t.title_id NOT IN (SELECT show_title_id FROM episodes)` returns nothing at all if a single
`show_title_id` is NULL (Q21 d); NOT EXISTS has no such problem. The type value
`'tvSeries'` is the standard IMDB code and was not checked against the local dump.

</details>

---

## Rules this quiz exercises

```
   1. Data independence: PHYSICAL = change storage, conceptual schema untouched;
      LOGICAL = change conceptual schema, views untouched (the harder one).
   2. Weak entity = NO key of its own. Owner key + partial key identifies it.
      Total participation alone does not make an entity weak.
   3. Cardinality ratio = MAXIMUM per side; "zero or" only means optional.
      (min,max) next to E describes E's OWN participation; UML puts it opposite.
   4. Relation = SET of tuples with ATOMIC values; degree = #attributes; max size = Π|dom|.
   5. Candidate key = MINIMAL superkey; exactly ONE primary key; entity integrity
      is about the PK only.
   6. INSERT and UPDATE can violate every constraint; DELETE only referential integrity.
   7. Primitives σ π ∪ − × ρ. σ cascades and commutes; π does not; |R×S| = |R|·|S|.
   8. Push a σ below × only if all its attributes come from ONE side.
   9. Substitute the premise first: X ∪ Y = X ∩ Y ⇒ X = Y ⇒ X × Y = Y × X.
  10. Division = "for ALL" = NOT EXISTS (required EXCEPT mine). IN or a join = "some".
  11. TRC: free variables left of the bar; ∀x P ≡ ¬∃x ¬P; ¬(t ∈ R) alone is unsafe.
  12. WHERE keeps only TRUE. NOT UNKNOWN = UNKNOWN. Test NULL with IS NULL.
  13. Aggregates IGNORE NULL; COUNT(*) counts rows; empty input → COUNT 0, others NULL.
  14. BETWEEN is INCLUSIVE at both ends. "fewer than n" is < n.
  15. An INNER JOIN filters; so does a WHERE on the outer side of a LEFT JOIN.
      NOT IN against a column with a NULL returns nothing; use NOT EXISTS.
```
