# Chapter 1 — Databases and Database Users

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 1: Introduction to Databases · pp. 3–30
> **IV1351 relevance:** Background for Lecture 1 (Intro to Databases).

## At a glance

- Databases are everywhere: banking, reservations, library catalogs, online shopping, and newer "nontraditional" data such as posts, tweets, images and video handled by big data / NOSQL systems (p. 3).
- The chapter defines the basic vocabulary: database, DBMS, database system, meta-data, query, transaction (pp. 4–6).
- It contrasts the database approach with traditional file processing through four main characteristics: self-describing catalog, program-data insulation and data abstraction, multiple views, and multiuser sharing with transactions (p. 10).
- It names the people involved: actors on the scene (DBA, designers, end users, analysts/programmers) and workers behind the scene (DBMS implementers, tool developers, operators) (pp. 15–17).
- It lists further DBMS capabilities and benefits, sketches the history from hierarchical/network systems to relational, object, XML and NOSQL, and ends with when a DBMS is not worth its overhead (pp. 17–27).

## Section by section

### 1.1 Introduction
- A database is "a collection of related data"; data are "known facts that can be recorded and that have implicit meaning" (p. 4).
- Implicit properties: it represents a miniworld / universe of discourse (UoD), it is logically coherent with inherent meaning, and it is built for a specific purpose with intended users and applications (p. 5).
- Databases vary in size and complexity: an address list, a library catalog (half a million entries), Facebook (over a billion users), Amazon.com (over 60 million active users, over 42 terabytes on hundreds of servers) (p. 5).
- A database may be manual (library card catalog) or computerized; the book deals with computerized ones (pp. 5–6).
- A DBMS is a general-purpose software system that facilitates defining, constructing, manipulating and sharing databases (p. 6).
- The DBMS also protects the database (system protection against crashes, security protection against unauthorized access) and maintains it over a long life cycle (p. 6).
- Database + DBMS software = database system (Figure 1.1, pp. 6–7).

### 1.2 An Example
- The UNIVERSITY database: five files STUDENT, COURSE, SECTION, GRADE_REPORT, PREREQUISITE, each storing records of the same type (pp. 6–8).
- Defining: specify record structure, data elements and data types (e.g. Name is a string, Student_number an integer, Grade one of {A, B, C, D, F, I}); coding schemes such as Class 1–5 for freshman to graduate (pp. 7–9).
- Constructing: store each student, course, etc. as a record; records in different files are related (Smith relates to two GRADE_REPORT records) (p. 9).
- Manipulating: queries and updates, which must be stated precisely in the DBMS query language (p. 9).
- The database is part of an organization's information system; design proceeds from requirements specification and analysis, to conceptual design (ER model, Chapter 3), to logical design (a DBMS data model), to physical design (p. 9).

### 1.3 Characteristics of the Database Approach
- In traditional file processing each user (e.g. grade reporting office, accounting office) defines its own files, causing redundancy, wasted storage and redundant maintenance effort (p. 10).
- In the database approach a single repository is defined once and accessed by many users (p. 10).
- 1.3.1 Self-Describing Nature: the DBMS catalog stores the complete definition (meta-data) of structure and constraints; general-purpose DBMS software reads it to work with any database. NOSQL systems may instead use self-describing data that holds names and values together (pp. 10–11, Figure 1.3).
- 1.3.2 Insulation between Programs and Data, and Data Abstraction: program-data independence, program-operation independence, data abstraction, and data models (pp. 12–13, Figure 1.4).
- 1.3.3 Support of Multiple Views of the Data: a view is a subset of the database or virtual derived data not explicitly stored (p. 13, Figure 1.5).
- 1.3.4 Sharing of Data and Multiuser Transaction Processing: concurrency control, OLTP, transactions, isolation and atomicity (pp. 13–14).

### 1.4 Actors on the Scene
- People whose jobs involve day-to-day use of a large database (p. 15).
- 1.4.1 Database Administrators (DBA): authorize access, coordinate and monitor use, acquire software and hardware; accountable for security breaches and poor response time (p. 15).
- 1.4.2 Database Designers: identify the data to store and choose structures; communicate with user groups, build views and integrate them (p. 15).
- 1.4.3 End Users: casual, naive/parametric, sophisticated, standalone (pp. 15–16).
- 1.4.4 System Analysts and Application Programmers (Software Engineers): analysts specify canned transactions; programmers implement, test, debug, document and maintain them (p. 16).

### 1.5 Workers behind the Scene
- People associated with the DBMS software and environment, not with database contents (p. 17).
- DBMS system designers and implementers; tool developers; operators and maintenance personnel (p. 17).

### 1.6 Advantages of Using the DBMS Approach
- Capabilities beyond the four characteristics of 1.3 (p. 17):
- 1.6.1 Controlling Redundancy: normalization vs. controlled redundancy (denormalization) (pp. 17–19, Figure 1.6).
- 1.6.2 Restricting Unauthorized Access: security and authorization subsystem; accounts and passwords; control of retrieval vs. update (p. 19).
- 1.6.3 Providing Persistent Storage for Program Objects: persistent objects; impedance mismatch (pp. 19–20).
- 1.6.4 Storage Structures and Search Techniques for Efficient Query Processing: indexes (tree or hash based), buffering/caching, query processing and optimization (p. 20).
- 1.6.5 Providing Backup and Recovery: restore the state before a failed transaction; disk backup (p. 20).
- 1.6.6 Providing Multiple User Interfaces: apps, query languages, programming interfaces, forms, menus, natural language, GUIs, Web-enabling (pp. 20–21).
- 1.6.7 Representing Complex Relationships among Data (p. 21).
- 1.6.8 Enforcing Integrity Constraints: data types, referential integrity, key/uniqueness, business rules, inherent rules (pp. 21–22).
- 1.6.9 Permitting Inferencing and Actions Using Rules and Triggers: deductive databases, triggers, stored procedures, active databases (p. 22).
- 1.6.10 Additional Implications: enforcing standards, reduced development time, flexibility, up-to-date information, economies of scale (pp. 22–23).

### 1.7 A Brief History of Database Applications
- 1.7.1 Early Applications Using Hierarchical and Network Systems: mixed conceptual relationships with physical storage, so poor data abstraction and program-data independence; only programming language interfaces; mainframes from the mid-1960s; three paradigms: hierarchical, network, inverted file (pp. 23–24).
- 1.7.2 Relational Databases: separate physical storage from conceptual representation, mathematical foundation, high-level query languages; early RDBMSs (late 1970s/early 1980s) were slow until better indexing and query optimization; became dominant (p. 24).
- 1.7.3 Object-Oriented Applications: OODBs from the 1980s (abstract data types, encapsulation, inheritance, object identity); limited by complexity and no early standard; concepts absorbed into ORDBMSs (pp. 24–25).
- 1.7.4 Interchanging Data on the Web Using XML: e-commerce from the 1990s with dynamically extracted data; XML as an interchange standard combining document and database concepts (p. 25).
- 1.7.5 Extending Database Capabilities for New Applications: scientific, images, video, data mining, spatial, time series; basic relational systems needed new structures, types, operations and indexes (pp. 25–26).
- 1.7.6 Emergence of Big Data Storage Systems and NOSQL Databases: social media, e-commerce, search and cloud storage in the 2000s; NOSQL = "Not Only SQL" (p. 26).

### 1.8 When Not to Use a DBMS
- Overhead sources and circumstances that favor custom applications (p. 27); see Highlights.
- Examples: CAD tools, AT&T communication/switching systems, GIS implementations (p. 27).

### 1.9 Summary
- Recaps the definitions (database, DBMS, database system), the characteristics vs. file processing, actors and workers, DBMS capabilities, history including big data, and DBMS overhead (pp. 27–28).

## Key terms

| Term | Meaning |
|---|---|
| Data | Known facts that can be recorded and have implicit meaning (p. 4) |
| Database | A collection of related data (p. 4) |
| Miniworld / universe of discourse (UoD) | The aspect of the real world a database represents; changes to it are reflected in the database (p. 5) |
| DBMS | A computerized, general-purpose software system that enables users to create and maintain a database: defining, constructing, manipulating and sharing it (p. 6) |
| Database system | The database and DBMS software together (p. 6) |
| Meta-data | The database definition or descriptive information, stored in the DBMS catalog or dictionary (p. 6) |
| DBMS catalog | Stores the structure of each file, type and storage format of each data item, and constraints (p. 10) |
| Query | A request that typically causes some data to be retrieved (p. 6) |
| Transaction | An executing program or process that includes one or more database accesses (reads or updates) (p. 14) |
| Program-data independence | File structure is stored in the catalog separately from access programs, so structure changes do not require program changes (p. 12) |
| Program-operation independence | An operation's implementation can change without affecting its interface (signature) (p. 12) |
| Data abstraction | The characteristic that allows program-data and program-operation independence; a conceptual representation hiding storage and implementation details (p. 12) |
| Data model | A type of data abstraction giving a conceptual representation using logical concepts (objects, properties, interrelationships) (p. 12) |
| View | A subset of the database or virtual data derived from database files but not explicitly stored (p. 13) |
| Concurrency control | DBMS software ensuring several users updating the same data do so in a controlled manner (p. 13) |
| OLTP | Online transaction processing applications, e.g. airline seat assignment (p. 14) |
| Isolation | Each transaction appears to execute in isolation from others (p. 14) |
| Atomicity | Either all operations of a transaction execute or none do (p. 14) |
| Canned transactions | Standard, carefully programmed and tested queries and updates used by naive/parametric users (p. 16) |
| Data normalization | Storing each logical data item in only one place (p. 18) |
| Denormalization | Controlled redundancy to improve query performance (p. 18) |
| Persistent object | An object that survives program termination and can later be retrieved by another program (p. 19) |
| Impedance mismatch | Incompatibility between DBMS data structures and programming language data structures (p. 20) |
| Index | Auxiliary file, typically tree- or hash-based, to speed up disk search (p. 20) |
| Referential integrity constraint | A record in one file must be related to records in another (e.g. every section relates to a course) (p. 21) |
| Key / uniqueness constraint | Data item values must be unique, e.g. Course_number (p. 21) |
| Business rules | Integrity constraints in large applications, some checked by update programs or at data entry (p. 21) |
| Inherent rules | Rules that pertain to a specific data model (p. 22) |
| Trigger | A rule activated by updates to a table that performs additional operations (p. 22) |
| Stored procedure | A more involved procedure enforcing rules, part of the database definition (p. 22) |
| NOSQL | "Not Only SQL": systems for big data, used alongside SQL systems (p. 26) |

## Highlights — must know

### DBMS functions (p. 6)

| Function | What it involves |
|---|---|
| Defining | Specifying data types, structures and constraints; stored as meta-data in the catalog |
| Constructing | Storing the data on a storage medium controlled by the DBMS |
| Manipulating | Querying, updating to reflect miniworld changes, generating reports |
| Sharing | Letting multiple users and programs access the database simultaneously |
| Protecting | System protection (crashes) and security protection (unauthorized access) |
| Maintaining | Letting the system evolve as requirements change over a long life cycle |

### Four main characteristics of the database approach (p. 10)
1. Self-describing nature of a database system
2. Insulation between programs and data, and data abstraction
3. Support of multiple views of the data
4. Sharing of data and multiuser transaction processing

### File processing vs. database approach (pp. 10–12)

| Aspect | Traditional file processing | Database approach |
|---|---|---|
| Data definition | Part of each application program (e.g. C++ struct/class) | Stored once in the DBMS catalog |
| Redundancy | Each user group keeps its own files | Single repository, integrated views |
| Structure change (e.g. add Birth_date) | All programs accessing the file must change | Only the catalog description changes |
| Generality | Works with one specific database | DBMS works with any database defined in the catalog |

### UNIVERSITY database (Figure 1.2, p. 8)

STUDENT: (Smith, 17, 1, CS), (Brown, 8, 2, CS).
COURSE: Intro to Computer Science CS1310 (4, CS); Data Structures CS3320 (4, CS); Discrete Mathematics MATH2410 (3, MATH); Database CS3380 (3, CS).
SECTION: 85 MATH2410 Fall 07 King; 92 CS1310 Fall 07 Anderson; 102 CS3320 Spring 08 Knuth; 112 MATH2410 Fall 08 Chang; 119 CS1310 Fall 08 Anderson; 135 CS3380 Fall 08 Stone.
GRADE_REPORT: (17,112,B), (17,119,C), (8,85,A), (8,92,A), (8,102,B), (8,135,A).
PREREQUISITE: CS3380 needs CS3320 and MATH2410; CS3320 needs CS1310.

Example queries (p. 9): Smith's transcript; students in the fall 2008 'Database' section and their grades; prerequisites of 'Database'.
Example updates (p. 9): change Smith's class to sophomore; create a new 'Database' section; enter grade 'A' for Smith in last semester's 'Database' section.

### Catalog and internal format (Figures 1.3–1.4, pp. 11–13)
- Catalog RELATIONS: STUDENT 4 columns, COURSE 4, SECTION 5, GRADE_REPORT 3, PREREQUISITE 2.
- Catalog COLUMNS: Name Character(30), Student_number Character(4), Class Integer(1), Major Major_type (enumerated), Course_number XXXXNNNN (four letters, four digits).
- Internal STUDENT record: Name starts at 1, length 30; Student_number at 31, length 4; Class at 35, length 1; Major at 36, length 4. Users do not care about these positions; data abstraction hides them.

### Views (Figure 1.5, p. 14)
- TRANSCRIPT: per student, Course_number, Grade, Semester, Year, Section_id (Smith: CS1310 C, MATH2410 B; Brown: four courses).
- COURSE_PREREQUISITES: Database CS3380 -> CS3320, MATH2410; Data Structures CS3320 -> CS1310.

### Categories of end users (pp. 15–16)

| Category | Description | Examples |
|---|---|---|
| Casual | Occasional access, different information each time, sophisticated query interface | Middle- or high-level managers |
| Naive / parametric | Constant querying and updating via canned transactions, often mobile apps | Bank tellers, reservation agents, shipping receiving clerks, social media users |
| Sophisticated | Learn most DBMS facilities to build their own complex applications | Engineers, scientists, business analysts |
| Standalone | Maintain personal databases with ready-made menu/graphics packages | Users of personal financial software |

### Actors vs. workers (pp. 15–17)

| Actors on the scene (use database content) | Workers behind the scene (not interested in content) |
|---|---|
| Database administrators | DBMS system designers and implementers |
| Database designers | Tool developers |
| End users | Operators and maintenance personnel |
| System analysts and application programmers | |

### Problems of uncontrolled redundancy (p. 18)
1. Duplication of effort: one logical update performed multiple times.
2. Wasted storage space.
3. Inconsistency: updates applied to some files only, or independently with errors (birth date 'JAN-19-1988' vs. 'JAN-29-1988').

Controlled redundancy example (Figure 1.6): GRADE_REPORT also stores Student_name and Course_number; the DBMS should check them against STUDENT and SECTION. The inconsistent record in 1.6(b) is (17, Brown, 112, MATH2410, B): student 17 is Smith, not Brown (pp. 18–19).

### Integrity constraints (pp. 21–22)
- Data type constraints (Class is a one-digit integer, Name at most 30 characters); restricting Class to 1–5 would be an additional constraint.
- Referential integrity: every SECTION record must relate to a COURSE record.
- Key/uniqueness: every COURSE has a unique Course_number.
- Constraints cannot catch all errors: a 'C' entered instead of 'A' is valid and goes undetected, but 'Z' is rejected.

### Additional implications (pp. 22–23)
- Enforcing standards; reduced application development time (one-sixth to one-fourth of a file system); flexibility; availability of up-to-date information (via concurrency control and recovery); economies of scale.

### When not to use a DBMS (p. 27)
Overhead comes from: high initial investment in hardware, software and training; generality of defining and processing data; overhead for security, concurrency control, recovery and integrity.
Custom applications may be preferable for: simple, well-defined applications not expected to change; stringent real-time requirements; embedded systems with limited storage; no multiple-user access.

## Illustrations

Simplified database system environment (Figure 1.1, p. 7):

```
          Users / Programmers
                  |
                  v
     Application Programs / Queries
                  |
   +--------------v----------------------------+
   |  DBMS Software                            |
   |   +-----------------------------------+   |   Database
   |   | Software to Process Queries/Progs |   |   System
   |   +-----------------------------------+   |
   |   +-----------------------------------+   |
   |   | Software to Access Stored Data    |   |
   |   +-----------------------------------+   |
   +--------------+-------------+--------------+
                  |             |
                  v             v
   Stored Database Definition   Stored Database
        (Meta-Data)
```

UNIVERSITY example relationships (Figure 1.2, p. 8):

```
STUDENT(Name, Student_number, Class, Major)
    |  Student_number
    v
GRADE_REPORT(Student_number, Section_identifier, Grade)
    |  Section_identifier
    v
SECTION(Section_identifier, Course_number, Semester, Year, Instructor)
    |  Course_number
    v
COURSE(Course_name, Course_number, Credit_hours, Department)
    ^  Course_number, Prerequisite_number
    |
PREREQUISITE(Course_number, Prerequisite_number)
```

## Common pitfalls

- A database is not just any collection of data: a random assortment is not a database; it must be logically coherent, represent a miniworld, and serve a purpose (p. 5).
- DBMS and database system are different: the DBMS is the software; the database system is the database plus the DBMS (p. 6).
- Redundancy is not always bad: normalization stores each item once, but controlled redundancy (denormalization) is used for performance, provided the DBMS keeps it consistent (p. 18).
- A view need not be stored: it may contain virtual, derived data (p. 13).
- Integrity constraints do not guarantee correct data: a wrong but valid value (a 'C' instead of an 'A') passes all checks (p. 21).
- Workers behind the scene (DBMS implementers, tool developers, operators) are not database users; they typically do not use the database contents (p. 17).

## Self-check

1. What are the three implicit properties of a database?
2. Name the four processes a DBMS facilitates and say what "defining" involves.
3. List the four main characteristics of the database approach.
4. What is program-data independence, and how does adding Birth_date to STUDENT illustrate it?
5. Which two transaction properties are named in this chapter, and what do they guarantee?
6. Distinguish naive/parametric end users from sophisticated end users.
7. Give the three problems caused by uncontrolled redundancy.
8. Name two circumstances in which a DBMS may not be appropriate.

<details><summary>Answers</summary>

1. It represents a miniworld (UoD); it is a logically coherent collection with inherent meaning; it is designed, built and populated for a specific purpose with intended users (p. 5).
2. Defining, constructing, manipulating, sharing. Defining means specifying the data types, structures and constraints, stored as meta-data in the catalog (p. 6).
3. Self-describing nature; insulation between programs and data plus data abstraction; multiple views; sharing of data and multiuser transaction processing (p. 10).
4. File structure is stored in the catalog separately from programs, so structure changes do not require program changes. In file processing, adding Birth_date breaks the program; in a DBMS only the catalog description of STUDENT changes (p. 12).
5. Isolation: each transaction appears to run alone despite concurrency. Atomicity: all of a transaction's operations execute or none do (p. 14).
6. Naive/parametric users repeatedly use canned transactions and learn little of the DBMS; sophisticated users (engineers, scientists, analysts) learn most DBMS facilities to build their own complex applications (p. 16).
7. Duplication of effort, wasted storage space, and inconsistent data (p. 18).
8. Any two of: simple, well-defined applications not expected to change; stringent real-time requirements; embedded systems with limited storage; no multiple-user access (p. 27).

</details>
