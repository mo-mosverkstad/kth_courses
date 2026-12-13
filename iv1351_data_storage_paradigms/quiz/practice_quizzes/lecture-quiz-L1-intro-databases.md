# Lecture Quiz L1 — Database Systems (with the L0 course overview)

**22 questions · 11.4 points.** Built slide by slide from lecture 1 (`1.Intro-Databases.pdf`, 32 slides),
plus the topic slides of lecture 0 (`0-intro.pdf`, 27 slides). Every question cites the slides it tests.
Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Slide numbers without a prefix are L1 slides. L0 slides are written "L0 slide n".

---

## Reference data

### R1 — The UNIVERSITY ER diagram on slide 30 (used by Q19, Q20, Q22)

Slide 30 shows this diagram under "Entity-Relationship Diagrams". It is Figure 3.20 of the main
textbook (Elmasri & Navathe), drawn in **(min, max) notation**. Redrawn in ASCII:
`[ BOX ]` = entity type, `< NAME >` = relationship type, `( Attr )` = attribute of a relationship.
The pair written on a line **next to an entity type** belongs to that entity type.

```
  ┌─────────┐ (1,1)                                   (0,1) ┌──────────────────┐
  │ COLLEGE │────────────────────< DEAN >───────────────────│    INSTRUCTOR    │
  └─────────┘                                               └──────────────────┘
       │ (0,N)                                                │(0,1)  │(1,1)  │(0,N)
       │                                                      │       │       │
  < ADMINS >                                                  │       │       │
       │                                                      │       │       │
       │ (1,1)                ( CStartDate )                  │       │       │
  ┌─────────┐ (1,1)                  │                        │       │       │
  │         │────────────────────< CHAIR >────────────────────┘       │       │
  │         │ (0,N)                                                   │       │
  │  DEPT   │───────────────────────< EMPLOYS >───────────────────────┘       │
  │         │ (0,N)                     (0,1) ┌─────────┐                     │
  │         │─────────────< HAS >─────────────│ STUDENT │                     │
  └─────────┘                                 └─────────┘                < TEACHES >
       │ (0,N)                                     │(0,N)                     │
       │                                           │                          │
  < OFFERS >                    ( Grade )──────< TAKES >                      │
       │                                           │                          │
       │ (1,1)                                     │(5,N)                     │
  ┌─────────┐ (0,N)                  (1,1)  ┌───────────────┐ (1,1)           │
  │ COURSE  │────────────< SECS >───────────│    SECTION    │─────────────────┘
  └─────────┘                               └───────────────┘
```

Attribute ovals, as on the slide. Underlined (key) attributes are written `_like_this_`.
`Name(A, B)` is a composite attribute with component ovals A and B.

```
  COLLEGE     _CName_, COffice, CPhone
  INSTRUCTOR  _Id_, IName, Rank, IOffice, IPhone
  DEPT        _DName_, _DCode_, DOffice, DPhone
  STUDENT     _SId_, SName(FName, MName, LName), DOB, Addr, Phone, Major
  COURSE      _CCode_, _CoName_, Credits, Level, CDesc
  SECTION     _SecId_, SecNo, Sem, Year, DaysTime, CRoom(Bldg, RoomNo)
  CHAIR       CStartDate          (attribute of the relationship)
  TAKES       Grade               (attribute of the relationship)
```

### R2 — ER legend for symbols the slide does not show (used by Q21, Q22)

Slide 30's figure has no weak entity and no multivalued attribute. When you need them, use the
legend of the same textbook chapter the figure comes from (Elmasri & Navathe, Figure 3.14):

```
  ╔═════════╗              << NAME >>             ( _ _Partial_ _ )      (( Multi ))
  ║  WEAK   ║  weak        identifying            partial key            multivalued
  ╚═════════╝  entity      relationship           (dashed underline)     attribute (double oval)
```

---

## Q1. The course map: which box is each topic in? (0.4 pts) · L0 slides 5–11

L0 slides 7–11 repeat the same topic list and draw a coloured box around a different group of
topics each time, with a label next to the box. L0 slide 5 groups the course into three circles.

**(a)** For each topic, write the box label(s) whose box contains it. Some topics sit in **two** boxes.

```
  Topic                                        Box label(s) on L0 slides 7–11
  ───────────────────────────────────────────  ──────────────────────────────
  1. The ER Model                              ____________________
  2. Data Normalisation                        ____________________
  3. The Structured Query Language (SQL)       ____________________
  4. Implementing Data Applications            ____________________
  5. Memory Management and Indexes             ____________________
  6. Database Optimisation and Query Planning  ____________________
  7. Distributed Databases and Modern Ecosystem ___________________

  Labels:  Data Modelling · Declarative Programming · Transaction Management ·
           Hardware Management · Query Optimisation
```

**(b)** L0 slide 5's three circles are *Data Modelling*, *Data Science* and *Data Systems*. Which
circle does each label belong to? (The labels on slides 8–11 carry the circle in brackets.)

```
  Declarative Programming  ─►  __________      Hardware Management  ─►  __________
  Transaction Management   ─►  __________      Query Optimisation   ─►  __________
```

---

## Q2. Course structure (0.3 pts) · L0 slides 12–14, 22

Mark all statements that match the slides.

```
[ ]  A. On the "KTH Path of Excellence in Data Systems" slides, IV1351 is the cycle 1 step
        ("Data Management"), ID2203 Distributed Systems Advanced Course is the cycle 2 step
        ("Reliability and Scalability"), and FID3218 is the cycle 3 (PhD) step.

[ ]  B. FID3218 "Advanced Topics in Data Systems" is the master's (cycle 2) course on the path.

[ ]  C. The final exam will contain no advanced SQL query questions and no project-specific
        content.

[ ]  D. The final exam is a take-home written report followed by a seminar.
```

---

## Q3. The bookshop's flat file: count the redundancy (0.6 pts) · slides 2–5

This is slide 3's `books.csv` (Nationality and WebSite added to every row), with a new instance.

```
  books.csv
  ┌────────────────────────┬────────────────────┬─────────────┬───────────┬───────────────┐
  │ Title                  │ Author             │ Nationality │ Publisher │ WebSite       │
  ├────────────────────────┼────────────────────┼─────────────┼───────────┼───────────────┤
  │ Data Mining Handbook   │ Nisbet, Robert     │ US          │ Apress    │ apress.com    │
  │ Text Mining Handbook   │ Nisbet, Robert     │ US          │ Apress    │ apress.com    │
  │ Practical Text Mining  │ Nisbet, Robert     │ US          │ Elsevier  │ elsevier.com  │
  │ New Machiavelli, The   │ Wells, H. G.       │ UK          │ Penguin   │ penguin.co.uk │
  │ Time Machine, The      │ Wells, H. G.       │ UK          │ Penguin   │ penguin.co.uk │
  │ War of the Worlds, The │ Wells, H. G.       │ UK          │ Penguin   │ penguin.co.uk │
  │ Physics & Philosophy   │ Heisenberg, Werner │ GER         │ Penguin   │ penguin.co.uk │
  │ Analysis, Vol I        │ Tao, Terence       │ AU          │ HBA       │ hba.example   │
  │ Analysis, Vol II       │ Tao, Terence       │ AU          │ HBA       │ hba.example   │
  └────────────────────────┴────────────────────┴─────────────┴───────────┴───────────────┘
  (Genre, Height and Copies columns omitted; they do not matter here.)
```

**(a)** Count. "Redundant" = a stored copy beyond the first one for the same author or publisher.

```
  Redundant Nationality cells:                                    ______
  Redundant WebSite cells:                                        ______
  Cells to edit if Penguin changes its website, in this one file: ______
  Cells to edit after slide 4's split into authors.csv /
  books.csv / publishers.csv:                                     ______
```

**(b)** Slide 4 asks *"Are book/author/publisher names unique?"* and slide 5 answers by introducing
IDs. Exactly one statement is true.

```
( )  The IDs make the CSV files smaller, which is the main reason slide 5 introduces them.

( )  Two different authors may share a name, so books.csv cannot safely point to an author by
     name. Slide 5 gives Author and Publisher an ID and Book an ISBN, and books.csv refers
     to the author and publisher through those values.

( )  After slide 5, books.csv no longer has Author and Publisher columns at all.

( )  Slide 5 replaces the Title of a book by its ISBN, because titles are too long to search.
```

---

## Q4. Going digital with read.py (0.5 pts) · slides 6–8

After slide 6 ("No bookstore customers!"), the shop goes online. Buyers *search, buy*, suppliers
*add, update*, and every request runs the slide's `read.py`:

```python
for line in csv:
    row = parse(line)
    if string in row:   # LOAD-UPDATE
```

**(a)** `books.csv` has **400 000** lines and one core parses **2 000 000** lines per second. Each
search scans the whole file once.

```
  Seconds per search:                                     ______
  Searches per second one core can serve:                 ______
  Seconds per search after the file grows to 1 000 000 lines:  ______
```

**(b)** Slide 8 adds files that slide 7 did not have. Mark all files that are **new on slide 8**.

```
[ ]  sales.csv        [ ]  customers.csv      [ ]  authors.csv
[ ]  supplier.csv     [ ]  orders.csv         [ ]  publishers.csv
```

**(c)** Which attribute does `Book` gain between slide 7 and slide 8? ______

---

## Q5. From "what can go wrong?" to the four design principles (0.6 pts) · slides 9, 15

**(a)** Write slide 15's four core design principles **in the slide's order**.

```
  1. ________________________________________
  2. ________________________________________
  3. ________________________________________
  4. ________________________________________
```

**(b)** Match each slide 9 problem to the principle number (1–4) from (a) that addresses it.
A principle may be used more than once.

```
  P1. Author or title is misspelled                                   ─►  ____
  P2. Books with multiple authors                                     ─►  ____
  P3. Format is wrong ("two" vs '2')                                  ─►  ____
  P4. How can we hide customer data from suppliers?                   ─►  ____
  P5. More books → bigger files → slower service (scans)              ─►  ____
  P6. File server down: what happens with active purchases?           ─►  ____
```

---

## Q6. What a database is (0.3 pts) · slides 10–13

**(a)** Slide 12 says databases are *"organised collections of inter-related data that: …"*.
Mark the properties that the slide lists.

```
[ ]  model some aspect of the real world
[ ]  are stored on one server
[ ]  are logically coherent
[ ]  are free of redundancy
[ ]  are queryable
[ ]  are relational
```

**(b)** Slide 10 ("Let's learn about databases") shows a data-centre aisle. Slide 11 ("Or more
like") shows something else. Exactly one statement is true.

```
( )  Slide 11 shows large schema diagrams of many inter-related tables, business dashboards
     and a game's live market listing: what a database is to the people who design and use
     it, rather than the racks it runs on.

( )  Slide 11 shows that a database is really one large spreadsheet.

( )  Slide 11 shows the same data centre from the outside.

( )  Slides 10 and 11 say databases were invented in the 2000s for cloud data centres.
```

---

## Q7. Databases in the AI era (0.3 pts) · slide 14

Fill in the blanks of slide 14's pipeline from the word bank. One word may be used twice.

```
  Data Records ──► DB  (the slide calls it a "____(1)____")

  TRAINING : DB ── Feature Vectors ──► ____(2)____ ── update ──► Custom Model
  INFERENCE: DB ── Feature Vectors ──► Custom Model ──► ____(3)____
  PROMPT   : DB ── ____(4)____ ──► LLMs ──► ____(5)____

  Word bank:  AI Training · Predictions · Informed Output · feature store ·
              Retrieval Augmented Generation · data lake
```

---

## Q8. Clear specification and data separation (0.4 pts) · slides 16–17

**(a)** Slide 17 draws two "Modify" arrows: one at **Data** labelled *Logical Independence* and one
at the **disks** labelled *Physical Independence*. Classify each change to the bookshop
database as **L** (logical) or **P** (physical).

```
  1. Add a RetailPrice attribute to Book (the change between slides 7 and 8)          ____
  2. Move the Book data from the two old disks to a new SSD array                     ____
  3. Move Genre out of Book into its own Genre relation with an ID                    ____
  4. Store the sales data compressed on disk                                          ____
```

**(b)** Exactly one statement is true.

```
( )  Slide 17's "No change needed" arrow points at the disks: the storage never has to change.

( )  Physical independence means the logical schema (Data) can change without changing the
     disks.

( )  Slide 17's "No change needed" arrow points at the Applications: after a change in Data or
     in storage, applications are left as they are. Slide 16's "Clear Specification" sits
     between Applications and Database and is what makes that possible.

( )  Data separation means every application gets its own private copy of the data.
```

---

## Q9. Isolation & composition (0.4 pts) · slide 18, with slide 9

Slide 18:

```
              ┌──────────────┐
              │ Applications │
              └──────┬───────┘
              ┌──────┴───────┐
              │   Database   │
              └──────┬───────┘
               ┌ ─ ─ ┴ ─ ─ ┐
                   View
               └ ─ ─ ─ ─ ─ ┘
               .'         '.
        ┌ ─ ─ ─ ─ ┐   ┌ ─ ─ ─ ─ ┐
           View          View            ◄── (arrow on the slide)
        └ ─ ─ ─ ─ ┘   └ ─ ─ ─ ─ ┘
             :             :
      ┌──────┴─────────────┴──────┐
      │           Data            │
      └───────────────────────────┘
```

Mark all statements that are correct.

```
[ ]  A. The top View is defined on the two lower Views, not directly on Data. That stacking is
        what "composition" means on this slide.

[ ]  B. An application that reads through a view does not depend on how the underlying Data is
        laid out. That is the "isolation" on this slide.

[ ]  C. Each View on the slide is a second stored copy of Data.

[ ]  D. Slide 9's "How can we hide customer data from suppliers?" can be answered by giving the
        supplier application a view of orders that leaves out the customers' PersonalNum and
        address.

[ ]  E. "Isolation" on slide 18 means the same as the isolation levels of concurrent
        transactions.
```

---

## Q10. "Write app as if it is the only code running in the world" (0.5 pts) · slide 19

Slide 19 shows two of the thousand apps running these programs on items X and Y:

```
  App1 (left box)          App1000 (right box)
  read_item(X);            read_item(X);
  X := X − N;              X := X + M;
  write_item(X);           write_item(X);
  read_item(Y);
  Y := Y + N;
  write_item(Y);
```

Start values: **X = 100, Y = 50, N = 30, M = 20.**

**(a)** The two programs run **one after the other** (either order). Final values:

```
  X = ______      Y = ______
```

**(b)** Without any concurrency control they interleave like this. Final values:

```
  time   App1 (left)          App1000 (right)
   1     read_item(X);
   2     X := X − N;
   3                          read_item(X);
   4                          X := X + M;
   5     write_item(X);
   6     read_item(Y);
   7                          write_item(X);
   8     Y := Y + N;
   9     write_item(Y);

  X = ______      Y = ______      X + Y = ______  (serial X + Y was ______)
```

**(c)** Which statement best matches the slide's promise? Pick one.

```
( )  The DBMS runs only one application at a time, so apps never overlap.

( )  The DBMS lets the 1000 apps run concurrently but guarantees each one behaves as if it ran
     alone, so the programmer does not have to code against interleavings like (b).

( )  Each app must lock X and Y itself before reading them.
```

---

## Q11. The two "in a nutshell" stacks (0.4 pts) · slides 20–21

**(a)** Put slide 20's layers in order from **top** (1) to **bottom** (5).

```
  ____ Data Management
  ____ Applications
  ____ Actual Data: Memory, Files, Disks etc.
  ____ Data Model
  ____ Data "Language"
```

**(b)** Slide 21 is the relational version of slide 20. Match each generic layer to its
relational counterpart.

```
  Data "Language"   ─►  __________          Data Model  ─►  __________
  Data Management   ─►  __________

  Choices:  SQL · Relational Model · RDBMS – Relational Database Management System · CSV
```

---

## Q12. Relations preview: domain, schema, relation (0.5 pts) · slide 22

**(a)** Slide 22 has three rows: *Domain ~*, *Schema ~*, *Relation ~*. Match each item.

```
  1. The set of all possible Website values, plus NULL                       ─►  __________
  2. Book(ISBN, Title, Author, Genre, Height, Publisher, Copies, RetailPrice) ─►  __________
  3. The STUDENT table with its rows                                         ─►  __________
```

**(b)** In the *Schema ~* row, some attributes are boxed in red because they **refer to another
relation**. How many such attributes are there across Sales, Customer, Author, Book, Publisher,
Supplier and Order? ______

**(c)** The slide's STUDENT relation, with a new state:

```
  STUDENT
  ┌───────────┬─────────────┬──────────────┬────────────────┬──────────────┬──────┬──────┐
  │ Name      │ Ssn         │ Home_phone   │ Address        │ Office_phone │ Age  │ Gpa  │
  ├───────────┼─────────────┼──────────────┼────────────────┼──────────────┼──────┼──────┤
  │ Student A │ 111-11-1111 │ NULL         │ 12 Elm Road    │ NULL         │  21  │ 3.10 │
  │ Student B │ 222-22-2222 │ (08)555-0101 │ 4 Oak Lane     │ NULL         │  19  │ 2.95 │
  │ Student C │ 333-33-3333 │ NULL         │ 7 Birch Street │ (08)555-0200 │  24  │ 3.60 │
  │ Student D │ 444-44-4444 │ (08)555-0102 │ 9 Pine Way     │ (08)555-0201 │ NULL │ 3.80 │
  │ Student E │ 555-55-5555 │ (08)555-0103 │ 3 Ash Court    │ NULL         │  20  │ NULL │
  │ Student F │ 666-66-6666 │ (08)555-0104 │ 5 Fir Road     │ NULL         │  22  │ 3.05 │
  └───────────┴─────────────┴──────────────┴────────────────┴──────────────┴──────┴──────┘

  Number of attributes: ______    Number of tuples: ______    Number of NULL cells: ______
```

---

## Q13. Codd's model and SQL (0.4 pts) · slides 23–24

Mark all statements that match the slides.

```
[ ]  A. Slide 23 cites Edgar F. Codd, "A Relational Model of Data for Large Shared Data Banks",
        1970.

[ ]  B. Slide 23's three "rules" of relational databases are Specification, Consistency and
        Data Operations.

[ ]  C. On slide 23, consistency is safeguarded by predicates / constraints.

[ ]  D. SQL specifies HOW the data is to be fetched; the RDBMS only executes that plan.

[ ]  E. SQL is based on bags, so a query result can contain duplicate rows.

[ ]  F. Slide 24 lists Query, Manipulation, Definition and Access Control as what SQL covers.

[ ]  G. SQL started as SEQUEL in the 1990s and was first standardised as SQL:2016.
```

---

## Q14. The RDBMS: the "muscle" that decides the "How" (0.5 pts) · slide 25

Match each bookshop situation to the slide 25 RDBMS function that handles it. Each function is
used exactly once.

```
  1. The DBMS knows that Book has the columns ISBN, Title, …, RetailPrice and their types.   ─► ____
  2. For "books by Tao", the DBMS decides to use an index instead of scanning all books.     ─► ____
  3. The DBMS keeps the most-searched pages of Book in memory and decides which files
     hold which table.                                                                       ─► ____
  4. Two buyers try to buy the last copy of a book at the same moment; only one succeeds.    ─► ____
  5. After a power cut in the middle of a purchase, the DBMS restarts into a consistent
     state.                                                                                  ─► ____
  6. When Copies of a book drops to 0, an Order row for the supplier is inserted
     automatically.                                                                          ─► ____

  Functions:  a. Catalog   b. Query Planning & Optimisation   c. Storage Management
              d. Transaction Management   e. Logging & Failure Recovery
              f. Triggers & Stored Procedures
```

---

## Q15. DBMS technologies (0.3 pts) · slide 26

Mark all statements that match the slide.

```
[ ]  A. Relational sits in the middle, wears the crown and is linked to a "~$30B / year
        Industry".

[ ]  B. PostgreSQL, MySQL, SQLite and DuckDB are in the Open Source row.

[ ]  C. Oracle Database and Microsoft SQL Server are in the Cloud row.

[ ]  D. Google BigQuery, SQL Azure and Snowflake are in the Cloud row.

[ ]  E. Graph, Key-Value, Document and Network are grouped as NoSQL.

[ ]  F. DuckDB is in the Commercial row.
```

---

## Q16. Categorising an RDBMS (0.4 pts) · slide 27

**(a)** Slide 27 splits RDBMSs along two axes, **Workload** and **Scale**. Classify each scenario.

```
  1. Every checkout inserts one Sales row and decrements one book's Copies.      Workload: ______
  2. Every Monday, total amount per Genre over five years of sales.              Workload: ______
  3. The shop moves its DB from an 8-core server to a 64-core server with 4×
     the memory.                                                                 Scale:    ______
  4. The shop spreads its catalogue over 12 VMs, each holding a part.            Scale:    ______

  Choices:  OLTP · OLAP · Centralised (scales up) · Distributed (scales out)
```

**(b)** Two of the four boxes are highlighted with a red frame on the slide. Which two? ______ and ______

---

## Q17. Database users and the designer (0.5 pts) · slides 28–29

**(a)** Match each task to the role slide 28 or 29 attaches it to.

```
  1. A buyer types "Tao" into the shop's search box.                       ─►  ____
  2. Writes the checkout code with prepared statements.                    ─►  ____
  3. Adds a DB trigger that logs every price change.                       ─►  ____
  4. Types  select * from sales …  to look at last month's sales.          ─►  ____
  5. Creates an index because searches by title are slow.                  ─►  ____
  6. Restores the database from last night's snapshot.                     ─►  ____
  7. Updates the schema and migrates the DB to a new server.               ─►  ____
  8. Interviews the shop owner, models the domain and draws the ER diagram.─►  ____

  Roles:  U = Application User ("Naive")   D = App Developer   A = Casual DB User/Analyst
          O = DevOps Specialist            X = Designer/Architect
```

**(b)** Slide 29 ticks four skills for the designer/architect. Mark them.

```
[ ]  software engineering   [ ]  graphic design      [ ]  data modelling
[ ]  computer systems       [ ]  data analysis       [ ]  network cabling
```

---

## Q18. The design process and the ANSI/SPARC picture (0.5 pts) · slide 30

**(a)** Slide 30 has three columns. Write the column for each item:
**C** = Conceptual Model, **R** = Relational DB Model, **D** = Database Design.

```
  Requirements ____   Entity-Relationship Diagrams ____   ANSI/SPARC architecture ____
  Domain Modelling ____   schema diagram ____   Views, Triggers, Stored Procedures, Tables ____
```

**(b)** Fill in the ANSI/SPARC figure on the slide.

```
              End Users
         External View … External View        ◄── ____(1)____ Level
                   │  ____(2)____ Mapping
              Conceptual Schema               ◄── Conceptual Level
                   │  ____(3)____ Mapping
              ____(4)____ Schema              ◄── Internal Level
                   │
              Stored Database
```

**(c)** The "Database Design" column lists word groups next to its layers. Match each group.

```
  users · actions · operations · exposed data   ─►  ________
  schemata · attributes · constraints           ─►  ________
  indexes · volumes · locations · bytes         ─►  ________

  Layers:  Views (Apps / Users side) · Tables · Storage
```

---

## Q19. Reading the (min, max) pairs on slide 30 (0.6 pts) · slide 30

Use **R1**. Fill in the cardinality ratio (in the order the two entity types are listed) and
the entity type(s) with **total** participation ("none" if neither).

```
  Relationship   Entity types           Ratio      Total participation
  ────────────   ────────────────────   ────────   ───────────────────
  DEAN           COLLEGE : INSTRUCTOR   ______     ________________
  ADMINS         COLLEGE : DEPT         ______     ________________
  EMPLOYS        DEPT : INSTRUCTOR      ______     ________________
  HAS            DEPT : STUDENT         ______     ________________
  TEACHES        INSTRUCTOR : SECTION   ______     ________________
  TAKES          STUDENT : SECTION      ______     ________________
```

---

## Q20. What the slide 30 diagram allows (0.6 pts) · slide 30

Use **R1**.

**(a)** Mark all statements that are correct.

```
[ ]  A. A section with 4 enrolled students violates the schema.

[ ]  B. A course with no sections is allowed.

[ ]  C. A department can exist without a chair.

[ ]  D. Every student must be linked to a department through HAS.

[ ]  E. The same instructor may be dean of a college and chair of a department at once.

[ ]  F. Grade could be moved from TAKES to STUDENT without losing information.

[ ]  G. SECTION is a weak entity type, because every section must belong to a course.

[ ]  H. DEPT has two key attributes, DName and DCode.
```

**(b)** A database state satisfies the diagram and has **4 colleges, 9 departments and 12
sections**. Give the minimum possible number of each.

```
  INSTRUCTOR entities:      ______
  STUDENT entities:         ______
  TAKES instances:          ______
  COURSE entities:          ______
```

---

## Q21. Model it: the bookshop of slides 4–9 (1.2 pts) · slides 4–9, 22, 30

Draw an ER diagram **in slide 30's notation** (rectangles, diamonds, ovals, underlined keys,
(min, max) next to each entity type). Requirements:

> - Each AUTHOR has a unique ID, a Name and a Nationality. The shop stores an author only if at
>   least one of the author's books is in the catalogue.
> - Each BOOK has a unique ISBN, a Title, Genre, Height, Copies and RetailPrice. A book is
>   written by one or more authors (slide 9's "books with multiple authors").
> - Each PUBLISHER has a unique ID, a Name and a Website. Every book has exactly one publisher.
>   A publisher may be registered before any of its books arrive.
> - Each CUSTOMER has a unique ID, a unique PersonalNum, a Name and an Address made of Street,
>   Zip and City.
> - Each SALE has a unique ID, a Date and an Amount. A sale is made by exactly one customer and
>   is for exactly one book. A customer may buy the same book again on another day. Customers
>   and books may have no sales.

**(a)** Draw the diagram (entity types with attributes and keys, relationship types, every
(min, max) pair).

**(b)** Why is SALE an entity type and not a relationship BUYS between CUSTOMER and BOOK?
One sentence.

**(c)** Slide 5's `books.csv` has Author and Publisher **columns**. What replaces them in the ER
diagram? One sentence.

---

## Q22. Model it: slide 30's sections, re-specified (1.2 pts) · slide 30

The university of slide 30 drops the global SecId. New requirements:

> - COURSE is as on slide 30 (keys CCode and CoName; Credits, Level, CDesc).
> - Sections are numbered 1, 2, 3 … **within a course**, per semester and year: course
>   IV1351 and course ID2203 can both have section 1 in HT 2025. A SECTION has SecNo, Sem, Year,
>   DaysTime and CRoom(Bldg, RoomNo), and cannot exist without its course.
> - Each section is taught by **one or two** instructors. An instructor teaches any number of
>   sections, including none.
> - INSTRUCTOR has a unique Id, an IName and **one or more** phone numbers.
> - A student takes any number of sections. A section has **at least 10 and at most 40**
>   students. A Grade is recorded per student per section.
> - STUDENT is as on slide 30 (key SId).
> - A course can have any number of prerequisite courses and can be a prerequisite of any
>   number of courses (the PREREQUISITE table of slide 30's schema diagram).

**(a)** Draw the diagram in slide 30's notation, with **R2**'s symbols for what the slide does
not show.

**(b)** Fill in.

```
  Weak entity type: ________        Owner: ________        Identifying relationship: ________
  Partial key: ____________________    Full identifier of a section: ____________________
  Cardinality ratio INSTRUCTOR : SECTION in TEACHES: ______
  (min, max) of SECTION in TAKES: ______        Grade is an attribute of: ______
```

---

## Answer sheet

```
  Q1   a) 1 ____ 2 ____ 3 ____ 4 ____ ____ 5 ____ 6 ____ ____ 7 ____
       b) DeclProg ____ TransMgmt ____ HwMgmt ____ QueryOpt ____
  Q2   ______
  Q3   a) ____ ____ ____ ____          b) ( ) ( ) ( ) ( )
  Q4   a) ____ s   ____ /s   ____ s    b) ______    c) ______
  Q5   a) 1 ______ 2 ______ 3 ______ 4 ______
       b) P1 __ P2 __ P3 __ P4 __ P5 __ P6 __
  Q6   a) ______                       b) ( ) ( ) ( ) ( )
  Q7   (1) ____ (2) ____ (3) ____ (4) ____ (5) ____
  Q8   a) 1 __ 2 __ 3 __ 4 __          b) ( ) ( ) ( ) ( )
  Q9   ______
  Q10  a) X ____ Y ____   b) X ____ Y ____ sum ____ / ____   c) ( ) ( ) ( )
  Q11  a) DM __ App __ Actual __ Model __ Lang __    b) ____ ____ ____
  Q12  a) 1 ____ 2 ____ 3 ____   b) ____   c) ____ ____ ____
  Q13  ______
  Q14  1 __ 2 __ 3 __ 4 __ 5 __ 6 __
  Q15  ______
  Q16  a) 1 ____ 2 ____ 3 ____ 4 ____   b) ____ + ____
  Q17  a) 1 _ 2 _ 3 _ 4 _ 5 _ 6 _ 7 _ 8 _   b) ______
  Q18  a) Req _ ER _ ANSI _ DomMod _ Schema _ D-items _   b) (1)__ (2)__ (3)__ (4)__   c) ___ ___ ___
  Q19  DEAN ____ ____ | ADMINS ____ ____ | EMPLOYS ____ ____ | HAS ____ ____ | TEACHES ____ ____ | TAKES ____ ____
  Q20  a) ______    b) ____ ____ ____ ____
  Q21  (diagram)   b) ______   c) ______
  Q22  (diagram)   b) ______
```

---

## Slide coverage

| Slides | Slide topic | Question(s) |
|---|---|---|
| L0 5 | A course about… data: Data Modelling / Data Science / Data Systems | Q1 |
| L0 6–11 | Course topics and the five labelled boxes | Q1 |
| L0 12–14 | KTH path of excellence (IV1351 → ID2203 → FID3218) | Q2 |
| L0 22 | Final examination and its tips | Q2 |
| L0 1–4, 15–21, 23–27 | Title, staff, lectures, labs, forum, textbooks, quizzes, project, seminars, grading, participation, jargon, final notes | not tested (admin) |
| L1 2 | Manual flat-file editing of books.csv | Q3 |
| L1 3 | Adding Nationality / WebSite: redundancy | Q3 |
| L1 4 | Decouple entities; "Are names unique?" | Q3 |
| L1 5 | Introduce unique IDs | Q3 |
| L1 6 | COVID-19: no bookstore customers (image only) | Q4 |
| L1 7 | Going digital: buyers, suppliers, read.py | Q4 |
| L1 8 | More files, references between them, "what can go wrong?" | Q4, Q12 |
| L1 9 | Problems with flat files | Q5, Q9 |
| L1 10 | Let's learn about databases (data-centre photo) | Q6 |
| L1 11 | Or more like… (schemas, dashboards; image only) | Q6 |
| L1 12 | Definition of a database | Q6 |
| L1 13 | Databases since the 1960s, industries | Q6 |
| L1 14 | Databases in the AI era | Q7 |
| L1 15 | Four core design principles | Q5 |
| L1 16 | Clear specification | Q8 |
| L1 17 | Data separation: logical and physical independence | Q8 |
| L1 18 | Isolation & composition (views) | Q9 |
| L1 19 | Concurrency – transactions | Q10 |
| L1 20 | Databases in a nutshell | Q11 |
| L1 21 | Relational databases in a nutshell | Q11 |
| L1 22 | Relations preview: domain, schema, relation | Q12 |
| L1 23 | The relational model (Codd's three rules) | Q13 |
| L1 24 | SQL | Q13 |
| L1 25 | RDBMS functions | Q14 |
| L1 26 | DBMS technologies | Q15 |
| L1 27 | RDBMS categorisation | Q16 |
| L1 28 | Database users | Q17 |
| L1 29 | The designer/architect | Q17 |
| L1 30 | The design process, ANSI/SPARC, schema diagram, ER diagram | Q18, Q19, Q20, Q21, Q22 |
| L1 1, 31, 32 | Title, weekly study, coming next | not tested |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — The course map · L0 slides 5–11
**Answer:**

```
  (a) 1 The ER Model                         Data Modelling
      2 Data Normalisation                   Data Modelling
      3 SQL                                  Declarative Programming
      4 Implementing Data Applications       Declarative Programming AND Transaction Management
      5 Memory Management and Indexes        Hardware Management
      6 Database Optimisation & Query Plan.  Hardware Management AND Query Optimisation
      7 Distributed Databases & Ecosystem    Query Optimisation
  (b) Declarative Programming → Data Science
      Transaction Management, Hardware Management, Query Optimisation → Data Systems
```

Explanation: slide 7's box covers the first five topics (Overview through Normalisation) and is
labelled "Data Modelling". The boxes overlap. Slide 8's box ("(Data Science) Declarative
Programming") holds SQL and Implementing Data Applications. Slide 9's box ("(Data Systems)
Transaction Management") holds Implementing Data Applications and Isolation Levels and
Transactions, so topic 4 is in two boxes. Slide 10 ("(Data Systems) Hardware Management") holds
Memory Management and Indexes and Optimisation and Query Planning. Slide 11 ("(Data Systems)
Query Optimisation") holds Optimisation and Query Planning and Distributed Databases, so topic 6
is also in two boxes. On L0 slide 5, the "Data Science" circle is labelled "The SQL Language" and
"Data Systems" is "Database Management System Internals", which matches the brackets.

### Q2 — Course structure · L0 slides 12–14, 22
**Answer:** A, C.

Explanation: A is correct. L0 slides 12–14 label IV1351 "Data Management (cycle 1)", the ID2203
"Distributed Systems Advanced Course" card "Reliability and Scalability (cycle 2)" and FID3218
"Pioneer new data systems! (cycle 3 - PhD)". B is wrong because FID3218 is the cycle 3 step.
C quotes L0 slide 22: "No advanced SQL query questions or project-specific content will be in
the final exam." D is wrong. The exam is an "on-campus canvas exam", roughly "one mega quiz".
The written report and seminar belong to the project (L0 slides 20–21).

### Q3 — Flat-file redundancy · slides 2–5
**Answer:** (a) **5, 5, 4, 1**. (b) The second option.

Working:

```
  9 rows · distinct authors = {Nisbet, Wells, Heisenberg, Tao} = 4
         · distinct publishers = {Apress, Elsevier, Penguin, HBA} = 4
  redundant Nationality = 9 − 4 = 5
  redundant WebSite     = 9 − 4 = 5
  Penguin rows          = 4  → 4 cells to edit in one file
  after the split       = 1 cell (Penguin's row in publishers.csv)
```

Explanation: slide 3's caption is "Redundancy: same data, too many locations!". Every extra copy
is one more cell that must change together with the others, or the file contradicts itself.
Slide 4's "Decouple Entities!" stores each publisher once, so a website change is one edit (the
slide notes "Edit: 3 files" because one logical change can now touch several files). In (b),
the "names unique?" question is about **identification**. Two authors can share a name, so
slide 5 adds Author.ID, Publisher.ID and Book.ISBN, and books.csv keeps its Author and Publisher
columns but fills them with those IDs (slide 8 draws arrows from them). File size is not the
point (option 1). The columns stay (option 3). The Title stays next to the ISBN (option 4).

### Q4 — Going digital · slides 6–8
**Answer:** (a) **0.2 s, 5 searches/s, 0.5 s**. (b) sales.csv, customers.csv, supplier.csv,
orders.csv. (c) **RetailPrice**.

Working:

```
  400 000 / 2 000 000   = 0.2 s per search  → 1 / 0.2 = 5 searches per second per core
  1 000 000 / 2 000 000 = 0.5 s per search  (2 per second): time grows linearly with the file
```

Explanation: `read.py` loops over every line for every request, so cost is proportional to file
size. That is slide 9's "More books/authors → Bigger files → Slower Service (scans)". Slide 7
has authors.csv, books.csv and publishers.csv. Slide 8 adds sales.csv, customers.csv,
supplier.csv and orders.csv, and Book gains RetailPrice. authors.csv and publishers.csv were
already on slide 7, so they are wrong.

### Q5 — Problems → principles · slides 9, 15
**Answer:**

```
  (a) 1 Specification of Data, Properties and Relations
      2 Separation between Application and Data (Storage)
      3 Isolation and Composition
      4 Data Sharing and Concurrency/Transactions
  (b) P1 1 · P2 1 · P3 1 · P4 3 · P5 2 · P6 4
```

Explanation: P1–P3 are fixed by declaring the data properly. A declared type rejects "two" for
a number, a book can be related to many authors, and a book refers to an author ID instead of a
re-typed name. That is principle 1, "Specification of Data, Properties and Relations". P4 is
solved with views (slide 18 is "Isolation & Composition"). P5 needs the storage to change
(indexes, better layout) without rewriting the apps, which is principle 2 and slide 17's
physical independence. P6, "what happens with active purchases?", needs transactions, which is
principle 4 and slide 19.

### Q6 — What a database is · slides 10–13
**Answer:** (a) model some aspect of the real world, are logically coherent, are queryable.
(b) The first option.

Explanation: slide 12 lists exactly those three properties of "organised collections of
inter-related data". "Stored on one server", "free of redundancy" and "relational" are not on
the slide. Slide 26 shows that many databases are not relational, and slide 27 shows
distributed ones. Slide 11 (image only) is a collage. It shows a schema diagram with dozens of
linked tables, a schema diagram of a banking database (Accounts, Transactions, Loans, Customers,
Employees, Bank Branches…), a business dashboard ("Investors by Type", "Accounts by Location") and a game market
window (sellers and buyers of an item). It is the counterpoint to slide 10's server racks.
Slide 13 dates databases to "the 1960s", not the 2000s.

### Q7 — AI era · slide 14
**Answer:** (1) feature store, (2) AI Training, (3) Predictions, (4) Retrieval Augmented
Generation, (5) Informed Output.

Explanation: on the slide, Data Records flow into the DB, labelled "feature store". From there,
three branches leave. TRAINING sends feature vectors into AI Training, which updates the Custom
Model. INFERENCE sends feature vectors into the Custom Model, which outputs Predictions. PROMPT
goes through Retrieval Augmented Generation into LLMs, which give Informed Output. "data lake"
is not on the slide.

### Q8 — Specification and separation · slides 16–17
**Answer:** (a) 1 L, 2 P, 3 L, 4 P. (b) The third option.

Explanation: changes 1 and 3 modify the structure of the **Data** box (attributes, relations),
which is where slide 17's "Logical Independence – Modify" arrow points. Changes 2 and 4 touch
only how and where the bytes are stored, which is where the "Physical Independence – Modify"
arrow points at the two disk cylinders. The "No change needed" arrow points at the Applications
(the screen at the top). Option 2 reverses the definition: physical independence lets storage
change without changing the logical schema. Option 4 describes the flat-file world the lecture
is moving away from. Slide 16 places "Clear Specification" between Applications and Database.
The specification is the contract the apps code against, so what sits underneath can change.

### Q9 — Isolation & composition · slide 18
**Answer:** A, B, D.

Explanation: on slide 18, two dashed View boxes sit on Data, and a third View is built from
those two. Views stacked on views is composition (A). Applications above see views, not the raw
data, which is isolation (B). The dashed borders mark views as derived, not stored. The course
treats a view as a virtual table (non-graded quiz 1, Q6), so C is wrong. D is the view answer
to slide 9's question about hiding customer data. E is the trap. Slide 18's "isolation" is
isolation of applications from the data through views. Transaction isolation is slide 19's
topic and lecture 6's.

### Q10 — The only code running · slide 19
**Answer:** (a) X = **90**, Y = **80**. (b) X = **120**, Y = **80**, X + Y = **200** (serial **170**).
(c) The second option.

Working:

```
  serial (either order): X = 100 − 30 + 20 = 90,  Y = 50 + 30 = 80,  X + Y = 170

  interleaved:
   t1  App1   reads X = 100
   t2  App1   local X = 70
   t3  App1000 reads X = 100          (stale: App1 has not written yet)
   t4  App1000 local X = 120
   t5  App1   writes X = 70
   t6  App1   reads Y = 50
   t7  App1000 writes X = 120         (overwrites App1's 70: the −30 is lost)
   t8  App1   local Y = 80
   t9  App1   writes Y = 80
  final X = 120, Y = 80, X + Y = 200 → 30 too much (App1's debit is lost)
```

Explanation: the two programs on the slide are the textbook's transfer (T1) and deposit (T2).
Interleaving them without control loses App1's update. The slide's line "Write app as if it is
the only code running in the world" is the promise that the DBMS makes the concurrent run behave
like a serial one, so the 1000 apps still run at the same time (option 1 is wrong). Locks are
the DBMS's job inside transaction management (slide 25), not something each app writes by hand
(option 3).

### Q11 — Nutshell stacks · slides 20–21
**Answer:** (a) Applications 1, Data "Language" 2, Data Model 3, Data Management 4, Actual Data 5.
(b) Data "Language" → SQL, Data Model → Relational Model, Data Management → RDBMS.

Explanation: slide 20 stacks Applications / Data "Language" / Data Model / Data Management /
Actual Data: Memory, Files, Disks etc. Slide 21 keeps the same shape and swaps in SQL /
Relational Model / RDBMS – Relational Database Management System. The top (Applications) and
the bottom (actual data) are unchanged. CSV is not on either slide's stack.

### Q12 — Domain, schema, relation · slide 22
**Answer:** (a) 1 Domain, 2 Schema, 3 Relation. (b) **6**. (c) **7, 6, 8**.

Working:

```
  (b) red boxes: Sales.Customer, Sales.Book, Book.Author, Book.Publisher,
                 Order.Supplier, Order.Book  → 6

  (c) attributes: Name Ssn Home_phone Address Office_phone Age Gpa → 7
      tuples: Student A … Student F → 6
      NULLs:  A: Home_phone, Office_phone  2
              B: Office_phone              1
              C: Home_phone                1
              D: Age                       1
              E: Office_phone, Gpa         2
              F: Office_phone              1    → 8
```

Explanation: on slide 22, "Domain ~" is the pool of value sets (ID, Name, Personal_Num, Age,
Title, Quantity, Website, Address, Amount, …) with "+ NULL" beside it, so NULL is available as a
value. Blue arrows drop these into the "Schema ~" row (the seven relation headings). "Relation
~" is the STUDENT table with its tuples outlined in red. The six red-boxed schema attributes are
exactly the ones slide 8 draws arrows from: they hold another relation's ID or ISBN.

### Q13 — Codd and SQL · slides 23–24
**Answer:** A, B, C, E, F.

Explanation: A, B and C are slide 23's citation and its "Rules": "I. Specification: 'Logical'
model for data, based on relations. II. Consistency: Rules that safeguard integrity (i.e.,
Predicates / Constraints). III. Data Operations". D is reversed. Slide 24 says SQL "Specifies
WHAT, not HOW", and slide 25 says the RDBMS "Decides on the 'How'". E is slide 24's "Based on
bags (collections with duplicates)". The relational model is built on sets, which is why SQL
needs DISTINCT. F is slide 24's list. G is wrong twice: SQL "originated in early 70s from
SEQUEL", and SQL:2016 is the *current* standard on the slide, not the first.

### Q14 — RDBMS functions · slide 25
**Answer:** 1 a, 2 b, 3 c, 4 d, 5 e, 6 f.

Explanation: slide 25 lists "Catalog: Table/Relation Specification" (1), "(SQL) Query Planning &
Optimisation" (2), "Storage Management (Memory, Indexes, Files)" (3), "Transaction Management"
(4), "Logging & Failure Recovery" (5) and "Triggers & Stored Procedures" (6). Situation 4 is
concurrency between buyers, so it is transaction management. Situation 5 is recovery after a
crash, so it is logging & failure recovery. Situation 6 is a reaction to a data change, so it is
a trigger.

### Q15 — DBMS technologies · slide 26
**Answer:** A, B, D, E.

Explanation: slide 26 crowns "Relational" and labels its branch "~$30B / year Industry" (A).
The Open Source row, framed in red, holds PostgreSQL, MySQL, SQLite and DuckDB (B, and F is
wrong). IBM DB2, SAP HANA, Oracle Database, Vertica and Microsoft SQL Server are in the
**Commercial** row, so C is wrong. Google BigQuery, SQL Azure and Snowflake are in the Cloud row
(D). Graph, Key-Value, Document and Network are drawn as dashed boxes under two "NoSQL" headings
(E). The slide places Network under NoSQL. Historically the network (CODASYL) model came *before*
the relational model (Elmasri ch. 1–2), so read this as "non-relational", not "newer".

### Q16 — RDBMS categorisation · slide 27
**Answer:** (a) 1 OLTP, 2 OLAP, 3 Centralised (scales up), 4 Distributed (scales out).
(b) **OLTP** and **Centralised**.

Explanation: slide 27 describes OLTP as "Transactions: Fast, Small, Many Reads/Writes" and OLAP
as "Analysis: Big, Bulk, Aggregated Reads". Centralised "Scales up to hardware upgrades (cores,
memory etc.)", and Distributed "Scales out to num of machines/VMs/..". A checkout is a small
read/write transaction. A five-year per-genre total is a bulk aggregated read. A bigger server is
scaling up, and 12 VMs is scaling out. The red frames are around the OLTP group and the
Centralised group. That fits the rest of the course (transactions, storage and indexing on one
machine), though the slide does not state the reason.

### Q17 — Users and the designer · slides 28–29
**Answer:** (a) 1 U, 2 D, 3 D, 4 A, 5 O, 6 O, 7 O, 8 X. (b) software engineering, data modelling,
computer systems, data analysis.

Explanation: slide 28 attaches "search book by author" to the Application User ("Naive"),
"prepared statements" and "DB triggers" to the App Developer, "select * from …" to the Casual DB
User/Analyst, and "create index", "restore from snapshot", "update schema" and "migrate DB" to the
DevOps Specialist. Slide 29 gives the Designer/Architect "requirement analysis, domain modelling,
conceptual modelling, relational database design" and ticks the four skills in (b). Two places
where the slide's grouping differs from the textbook (use the slide's): Elmasri ch. 1 treats
schema changes, tuning and backup as database administrator (DBA) work, but slide 28 gives them
to the DevOps Specialist; and the slide puts triggers with the App Developer, not with the
designer.

### Q18 — Design process · slide 30
**Answer:**

```
  (a) Requirements C · ER Diagrams C · ANSI/SPARC R · Domain Modelling C · schema diagram R ·
      Views/Triggers/Stored Procedures/Tables D
  (b) (1) External   (2) External/Conceptual   (3) Conceptual/Internal   (4) Internal
  (c) users/actions/operations/exposed data → Views (Apps / Users side)
      schemata/attributes/constraints       → Tables
      indexes/volumes/locations/bytes       → Storage
```

Explanation: the "Conceptual Model" column holds Requirements, Domain Modelling and
Entity-Relationship Diagrams. "Relational DB Model" holds the ANSI/SPARC architecture and a
schema diagram (STUDENT, COURSE, PREREQUISITE, SECTION, GRADE_REPORT). "Database Design" draws
Apps/Users over View, Triggers and Stored Procedures, over Tables, over Storage. The ANSI/SPARC
figure has the External Level (External Views for End Users), the External/Conceptual Mapping,
the Conceptual Schema, the Conceptual/Internal Mapping, the Internal Schema and the Stored
Database. The three word groups sit beside the view, table and storage layers in that order.

### Q19 — Reading (min, max) · slide 30
**Answer:**

```
  DEAN     COLLEGE : INSTRUCTOR   1:1   COLLEGE
  ADMINS   COLLEGE : DEPT         1:N   DEPT
  EMPLOYS  DEPT : INSTRUCTOR      1:N   INSTRUCTOR
  HAS      DEPT : STUDENT         1:N   none
  TEACHES  INSTRUCTOR : SECTION   1:N   SECTION
  TAKES    STUDENT : SECTION      M:N   SECTION
```

Working (the pair next to E is E's own participation; min > 0 ⇒ total; max gives the ratio):

```
  ADMINS:  COLLEGE (0,N)  DEPT (1,1)
           a dept is in ≤ 1 ADMINS → one college per dept
           a college is in ≤ N     → many depts per college   ⇒ COLLEGE:DEPT = 1:N
           DEPT min 1 → total;  COLLEGE min 0 → partial
  TAKES:   STUDENT (0,N)  SECTION (5,N) → both max N ⇒ M:N; SECTION min 5 → total
```

Explanation: the trap is the direction. In (min, max) notation, the entity whose max is **1**
is on the **N** side of the ratio, because each of its entities links to one partner, and the
partner links to many. Ratio labels are placed the other way round. The slide uses (min, max)
only, so read every pair as "each entity of the type next to me takes part in min…max
instances".

### Q20 — What the diagram allows · slide 30
**Answer:** (a) A, B, E, H. (b) **9, 5, 60, 1**.

Explanation (a): A is correct because SECTION is (5,N) in TAKES. B is correct because COURSE is
(0,N) in SECS. C is wrong because DEPT is (1,1) in CHAIR, so every department has exactly one
chair. D is wrong because STUDENT is (0,1) in HAS. E is correct: nothing links DEAN and CHAIR,
and INSTRUCTOR is (0,1) in each. F is wrong. TAKES is M:N, so a grade belongs to a
(student, section) *pair*, and an M:N relationship attribute cannot move to either side
(Elmasri p. 78). G is wrong. SECTION is a single rectangle with its own key SecId. Total
participation in SECS makes it existence-dependent, not weak. H is correct: both DName and DCode
are underlined.

Working (b):

```
  INSTRUCTOR: CHAIR — each of 9 depts has exactly 1 chair, an instructor chairs ≤ 1 dept
              → ≥ 9 distinct instructors.  DEAN needs 4 distinct ones, who may be among
              the 9 chairs.  EMPLOYS / TEACHES add no lower bound.        min = max(4, 9) = 9
  STUDENT:    each section needs ≥ 5 students, but the same 5 may take all 12 → 5
  TAKES:      12 sections × at least 5 instances each                    = 60
  COURSE:     each section is in exactly 1 course; one course may own all 12 → 1
```

### Q21 — Bookshop model · slides 4–9, 22, 30
**Answer (model):**

```
  ┌────────┐ (1,N)               (1,N) ┌────────┐ (1,1)                     (0,N) ┌───────────┐
  │ AUTHOR │─────────< WRITES >────────│  BOOK  │────────< PUBLISHED_BY >─────────│ PUBLISHER │
  └────────┘                           └────────┘                                 └───────────┘
                                           │ (0,N)
                                        < OF >
                                           │ (1,1)
  ┌──────────┐ (0,N)             (1,1) ┌────────┐
  │ CUSTOMER │──────< MADE_BY >────────│  SALE  │
  └──────────┘                         └────────┘

  AUTHOR     _ID_, Name, Nationality
  BOOK       _ISBN_, Title, Genre, Height, Copies, RetailPrice
  PUBLISHER  _ID_, Name, Website
  CUSTOMER   _ID_, _PersonalNum_, Name, Address(Street, Zip, City)
  SALE       _ID_, Date, Amount
```

(b) A relationship instance is identified by the entities it links, so BUYS could hold only one
instance per (customer, book) pair. A second purchase of the same book on another day needs its
own identity, so SALE must be an entity type with its own key.

(c) They become the relationships WRITES and PUBLISHED_BY. An attribute that refers to another
entity type is removed and turned into a relationship.

Explanation and marking: 0.3 for the entity types with correct keys (PersonalNum is a second key;
Address is composite). 0.5 for the four relationships with all eight (min, max) pairs:

- AUTHOR (1,N) in WRITES: an author is stored only with at least one book.
- BOOK (1,N) in WRITES: one or more authors, so WRITES is M:N. This is slide 9's "multiple
  authors" problem, which a single Author column cannot express.
- BOOK (1,1) and PUBLISHER (0,N) in PUBLISHED_BY.
- SALE (1,1), BOOK (0,N) in OF; SALE (1,1), CUSTOMER (0,N) in MADE_BY.

0.2 each for (b) and (c). Slide 8's Sales file (ID, Date, Customer, Book, amount) is this SALE
entity once its Customer and Book columns become relationships. Slide 22's red boxes mark those
same columns as references.

### Q22 — Weak sections · slide 30
**Answer (model):**

```
          ┌───────────< PREREQ >───────────┐
   course │ (0,N)                    (0,N) │ prerequisite
       ┌──────────┐                        │
       │  COURSE  │────────────────────────┘
       │          │ (0,N)             (1,1) ╔═══════════╗ (1,2)               (0,N) ┌────────────┐
       │          │──────<< SECS >>─────────║  SECTION  ║────────< TEACHES >───────│ INSTRUCTOR │
       └──────────┘                         ╚═══════════╝                          └────────────┘
                                                 │ (10,40)
                                   ( Grade )─< TAKES >
                                                 │ (0,N)
                                            ┌─────────┐
                                            │ STUDENT │
                                            └─────────┘

  COURSE      _CCode_, _CoName_, Credits, Level, CDesc
  SECTION     _ _SecNo_ _, _ _Sem_ _, _ _Year_ _  (partial key),  DaysTime, CRoom(Bldg, RoomNo)
  INSTRUCTOR  _Id_, IName, ((Phone))
  STUDENT     _SId_, SName(FName, MName, LName), …   as on slide 30
```

(b)

```
  Weak entity type: SECTION     Owner: COURSE     Identifying relationship: SECS
  Partial key: {SecNo, Sem, Year}     Full identifier: (CCode, SecNo, Sem, Year)
  INSTRUCTOR : SECTION in TEACHES: M:N
  (min, max) of SECTION in TAKES: (10,40)      Grade is an attribute of: TAKES
```

Explanation and marking: 0.4 for the weak-entity part. Without SecId, no attribute set of
SECTION alone is unique ("both can have section 1 in HT 2025"), so SECTION has no key of its
own. It is identified through COURSE via the identifying relationship SECS (double diamond),
with SECTION (1,1) and partial key {SecNo, Sem, Year} (dashed underline). Elmasri p. 93 notes
that (SecNo, Sem, Year, CCode) is unique in slide 30's figure too. Here it becomes the full
identifier. 0.3 for TEACHES: SECTION (1,2) has max 2 > 1, so the ratio is **M:N**, not 1:N as on
slide 30. 0.3 for TAKES (10,40) with Grade on the relationship (M:N), and ((Phone)) as a
multivalued attribute. 0.2 for PREREQ, a recursive M:N relationship on COURSE with two role
names and (0,N) on both. It is the conceptual source of slide 30's PREREQUISITE(Course_number,
Prerequisite_number) table.

</details>

---

## What this lecture wants you to remember

```
  1. Flat files repeat data ("same data, too many locations") → decouple entities, give them IDs.
  2. A read.py that scans the whole file per request gets slower linearly with the data.
  3. A database = organised, inter-related data that models reality, is coherent, is queryable.
  4. Four principles: specification · app/data separation · isolation & composition · sharing/transactions.
  5. Logical independence: change Data. Physical: change storage. Either way, apps unchanged.
  6. Views isolate apps from data and compose (views on views); they are not copies.
  7. "Write app as if it is the only code running in the world" = the DBMS hides interleavings.
  8. Stack: Applications / SQL / Relational Model / RDBMS / actual data. SQL says WHAT, the RDBMS decides HOW.
  9. Codd 1970: specification, consistency (constraints), data operations. SQL is on bags.
 10. RDBMS axes: OLTP vs OLAP workload; centralised (scale up) vs distributed (scale out).
 11. Roles on slide 28: naive user, app developer, analyst, DevOps (index, snapshot, schema, migrate).
 12. (min,max) next to E = E's own participation; max 1 there = E is on the N side of the ratio.
```
