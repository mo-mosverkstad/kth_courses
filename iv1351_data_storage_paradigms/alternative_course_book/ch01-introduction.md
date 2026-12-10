# Chapter 1 — Introduction

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Overview (the book's un-numbered opening chapter, before Part One) · pp. 1–33
> **IV1351 relevance:** Background for Lecture 1 (Intro to Databases); introduces the university running example used by the whole book.
> **Main course book:** Elmasri & Navathe [Ch 1](../course_book/ch01-databases-and-database-users.md) and [Ch 2](../course_book/ch02-database-system-concepts-and-architecture.md)

## At a glance

- A DBMS is "a collection of interrelated data and a set of programs to access those data"; the data collection is the database, and the primary goal is storage and retrieval that is both convenient and efficient (p. 1).
- Database systems manage data that are highly valuable, relatively large, and accessed by multiple users and applications, often at the same time (p. 2). Abstraction makes that manageable — the book's analogy is driving a car without knowing how the motor was built (p. 2).
- Databases are used in two modes: online transaction processing (many users, small retrievals and updates) and data analytics (processing data to infer rules that drive business decisions) (pp. 4–5).
- The case for a DBMS is made negatively, from seven disadvantages of file-processing systems, two of them with worked numeric lost-update examples (pp. 6–7).
- Data abstraction has **three** levels — physical, logical, view — with a schema at each; only **physical** data independence is defined (pp. 9–13).
- Database languages are DDL and DML, integrated in SQL; declarative DMLs say what, not how, which pushes the search for an efficient access plan onto the system (pp. 13–16).
- The database engine splits into three components: storage manager, query processor, transaction manager (pp. 18–21). Transactions get atomicity, consistency and durability — isolation is not named here.
- Applications sit on top in a two-tier or three-tier architecture; modern applications are three-tier, with business logic in the application server (p. 23).
- History runs from Hollerith punched cards and magnetic tape through disks (late 1960s), Codd's 1970 paper, System R and Ingres, the web in the 1990s, XML/JSON/column-stores/NoSQL in the 2000s, and cloud plus consistency-restoring NoSQL in the 2010s (pp. 25–28).

## Section by section

### 1.1 Database-System Applications

- Database systems arose in the 1960s for commercial data. What every database application shares is that the central aspect is the data themselves, not a program performing a calculation; the data managed are highly valuable, relatively large, and accessed by multiple users and applications, often at the same time (pp. 1–2).
- Structured vs weakly structured data: the university keeps identical fields for every course and student, with registration a collection of (course identifier, student identifier) pairs; a social-networking site has posts of text, images, videos and links with limited common structure. Modern systems exploit commonality for efficiency but also allow highly variable formats (p. 2).
- **Abstraction** is the key to managing complexity — the car-driving analogy — and is what lets an enterprise combine data of various types into a unified repository (p. 2).
- Application areas listed: enterprise information, manufacturing, banking and finance, universities, airlines (the first to use databases in a geographically distributed manner), telecommunication, web services, document databases, navigation systems (pp. 2–3). Interaction moved from back-office printed reports and paper forms, to end-user query interfaces, to direct public contact: tellers → ATMs → web and mobile applications (p. 4).
- **Two modes of use**: *online transaction processing* (many users, small retrievals and updates — the primary mode for the vast majority of users) and *data analytics* (inferring rules and predictive models from data to drive business decisions, e.g. loan approval or advertisement selection). **Data mining** combines knowledge-discovery techniques from AI researchers and statistical analysts with efficient implementation for extremely large databases (pp. 4–5).

### 1.2 Purpose of Database Systems

- Setting: a university keeping instructors, students, departments and course offerings in operating-system files, with programs for adding records, registering students and grading. The system grows by accretion, acquiring more files and more application programs as time goes by (p. 5).
- The seven **disadvantages of a file-processing system** are the chapter's core argument, tabulated with the book's examples in Highlights: data redundancy and inconsistency; difficulty in accessing data; data isolation; integrity problems; atomicity problems; concurrent-access anomalies; security problems (pp. 6–7).
- These difficulties prompted both the initial development of database systems and the migration of file-based applications in the 1960s and 1970s. The running example is announced here: most of the book uses a university organization as a typical data-processing application (p. 8).

### 1.3 View of Data

**1.3.1 Data Models** (pp. 8–9) — the data model is "a collection of conceptual tools for describing data, data relationships, data semantics, and consistency constraints." Four categories: **relational** (tables, also called relations, representing both data and the relationships among them; record-based, with fixed-format records whose fields are the columns; the most widely used); **entity-relationship** (entities, each a thing or object distinguishable from other objects, and relationships; used in design); **semi-structured** (items of the same type may have *different* attribute sets; JSON, XML); **object-based** (the relational model plus encapsulation, methods and object identity, with objects now integrated into relational databases rather than needing a separate model).

**1.3.2 Relational Data Model** (pp. 9–10) — each row is one piece of information. Figure 1.1 gives *instructor* and *department* (in Highlights): Einstein, ID 22222, is in Physics on $95,000; Biology is in the Watson building with a budget of $90,000.

**1.3.3 Data Abstraction** (pp. 9–12) — three levels: **physical** (how data are actually stored, in complex low-level structures, in detail; a record is a block of consecutive bytes, and indexes live here), **logical** (what data are stored and what relationships exist, in a small number of relatively simple structures — the requirement that an instructor's dept name appear in the department table is an example of such an interrelationship; programmers and DBAs work here), **view** (only part of the database, for users who need only a part, and also a security mechanism, so registrar clerks see student information but not instructor salaries). Figure 1.2 stacks view 1 … view n over the logical over the physical level. Data models hide low-level details from application developers too: the system converts the model's abstract operations into low-level ones. The programming-language analogy is the *instructor* record type declaration (p. 11, in Highlights).

**1.3.4 Instances and Schemas** (pp. 12–13) — an **instance** is the collection of information stored at a particular moment; the **schema** is the overall design, corresponding to a program's variable declarations while an instance corresponds to their values. Schemas partition into **physical schema**, **logical schema** and view-level **subschemas**. The logical schema matters most because programmers build on it; the physical schema beneath it can usually be changed without affecting them, which is **physical data independence**. Bad schemas duplicate information (a department budget stored on every instructor record), and newer applications need flexible logical schemas where different records in one relation may have different attributes.

### 1.4 Database Languages

A **DDL** specifies the schema and a **DML** expresses queries and updates; in practice they are parts of one language such as SQL (p. 13).

**1.4.1 Data-Definition Language** (pp. 13–14) — storage structure and access methods go in a special DDL, the **data storage and definition language**, usually hidden from users. Constraints are checked on every update, but arbitrary predicates may be costly to test, so systems implement only constraints testable with minimal overhead: **domain constraints** (a domain of possible values per attribute, the most elementary form), **referential integrity** (the *dept name* of a *course* must appear in some *department* record; a violation is normally rejected), and **authorization** (read, insert, update, delete, in any combination). DDL output goes into the **data dictionary**, holding **metadata** — data about data — which only the database system itself may update, and which it consults before reading or modifying actual data.

**1.4.2 The SQL Data-Definition Language** (pp. 14–15) — SQL's DDL defines tables with data types and integrity constraints (`create table department` in Highlights), can declare *dept name* a primary key, and can require the *dept name* of any *instructor* to appear in some *department* record.

**1.4.3 Data-Manipulation Language** (p. 15) — access types are retrieval, insertion, deletion, modification. **Procedural DMLs** need what data are required *and how* to get them; **declarative** (**nonprocedural**) DMLs need only *what*, which is easier to use but obliges the system to figure out an efficient means of accessing the data. A **query** requests retrieval of information, and the retrieval portion of a DML is a **query language**; using the two terms synonymously is technically incorrect but common practice. The **query processor** translates DML queries into physical-level actions.

**1.4.4 The SQL Data-Manipulation Language** (p. 16) — SQL is nonprocedural, and a query takes several tables as input (possibly only one) and always returns a single table. Both example queries and their exact results against Figure 1.1 are in Highlights.

**1.4.5 Database Access from Application Programs** (pp. 16–17) — SQL is not as powerful as a universal Turing machine and supports neither user input, display output nor network communication, so such work needs a **host language** (C/C++, Java, Python) with embedded SQL. **Application programs** interact with the database this way — course registration, class rosters, GPA calculation, payroll checks. DML reaches the database through an **application-program interface**: **ODBC** for C and other languages, **JDBC** for Java.

### 1.5 Database Design

- Database design mainly involves the design of the database schema; the broader application environment needs more, and application design is deferred to Chapter 9 (p. 17).
- The five phases are in Highlights. The chapter stresses that a high-level data model gives the designer a conceptual framework, that the designer must interact extensively with domain experts and users, and that the conceptual schema is reviewed for unmet or conflicting requirements and redundant features, focusing on data and relationships rather than storage (pp. 17–18).
- In relational terms the "what" — which attributes to capture — is basically a business decision and is not pursued, while the "how" — grouping them into tables — is mainly a computer-science problem, tackled with the E-R model (Chapter 6) or with **normalization**, algorithms taking the set of all attributes as input and generating a set of tables (Chapter 7).

### 1.6 Database Engine

- The system is partitioned into modules for each responsibility: the **storage manager**, the **query processor** components, and the **transaction management** component (p. 18).
- Rationales (pp. 18–19). Storage manager: databases run from hundreds of gigabytes to multiple petabytes, main memory cannot hold that and loses its contents in a crash, and disk movement is slow relative to the CPU, so the system must structure data to minimize movement between disk and main memory; SSDs are faster but more costly. Query processor: users work at the view level because the system translates nonprocedural, logical-level queries and updates into an efficient sequence of physical-level operations. Transaction manager: developers treat a sequence of accesses as one unit that happens entirely or not at all. Modern engines also pay a lot of attention to parallel data storage and parallel query processing.

**1.6.1 Storage Manager** (pp. 19–20) — it provides the interface between the low-level stored data and the programs and queries submitted, interacting with the file manager and translating DML into low-level file-system commands. Components: **authorization and integrity manager**, **transaction manager**, **file manager**, and **buffer manager** — critical, since it lets the database handle data much larger than main memory. Physical structures: **data files**, **data dictionary**, and **indices**, which like a textbook index provide pointers to the data items holding a particular value.

**1.6.2 The Query Processor** (p. 20) — **DDL interpreter** (records definitions in the data dictionary), **DML compiler** (translates DML into an *evaluation plan*; since a query usually has several alternative plans all giving the same result, it also performs **query optimization**, picking the lowest cost one), and **query evaluation engine** (executes the low-level instructions).

**1.6.3 Transaction Management** (pp. 20–21) — the funds transfer of Section 1.2 motivates **atomicity**, **consistency** and **durability** (see Highlights). A transaction is a collection of operations performing a single logical function, and is a unit of both atomicity and consistency; temporary inconsistency is necessary since the debit or credit must come first. Defining consistency-preserving transactions is the programmer's job — two separate programs, one debiting and one crediting, are not transactions. Atomicity and durability belong to the **recovery manager**, which performs **failure recovery**; the **concurrency-control manager** controls interaction among concurrent transactions; together they are the **transaction manager**. Originally financial, the concept now covers real-time telecommunication and long-duration activities such as product design or administrative workflows.

### 1.7 Database and Application Architecture

- Figure 1.3 (p. 22) gives the architecture on a centralized server machine, rebuilt in Illustrations. It applies to **shared-memory server architectures** — multiple CPUs exploiting parallel processing, all accessing a common shared memory. **Parallel databases** scale onto a cluster of machines, and **distributed databases** spread storage and query processing across geographically separated machines (pp. 21–22).
- **Application architecture** (p. 23, Figure 1.4): **two-tier**, where the application resides at the client and invokes database functionality at the server through query language statements; and **three-tier**, where the client is merely a front end containing no direct database calls (web browsers, mobile applications) and talks to an **application server** holding the **business logic** — what actions to carry out under what conditions — rather than distributing it across clients. Three-tier applications are said to provide better security as well as better performance.

### 1.8 Database Users and Administrators

**1.8.1 Database Users and User Interfaces** (p. 24) — the chapter announces four types of database-system users, differentiated by how they expect to interact, but bullets only three (the fourth, database administrators, is §1.8.2). **Naïve users** work through predefined web or mobile interfaces, typically a **forms interface**, and may view reports; the worked example is a student registering for a class, where the web application verifies her identity, serves a form, checks whether there is room in the class by retrieving information from the database, and if so adds her to the class roster. **Application programmers** write application programs, choosing from many tools for user interfaces. **Sophisticated users** interact without writing programs, using a query language or data analysis software — analysts exploring data fall in this category.

**1.8.2 Database Administrator** (pp. 24–25) — central control over both the data and the programs that access it rests with the **DBA**. Functions: schema definition; storage structure and access-method definition; schema and physical-organization modification; granting of authorization for data access, kept in a special system structure the system consults on every access attempt; and routine maintenance — periodic backups onto remote servers against disasters such as flooding, ensuring and upgrading free disk space, and monitoring jobs so performance is not degraded by very expensive tasks submitted by some users.

### 1.9 History of Database Systems

Tabulated in Highlights. The points the chapter itself stresses:

- Automation of data processing predates computers: **punched cards**, invented by Herman Hollerith, recorded U.S. census data at the very beginning of the twentieth century (p. 25).
- **1950s–early 1960s**: magnetic tape, with the salary-raise worked example (Highlights). Sequential-only access plus data far exceeding main memory forced programs to process data in a particular sorted order by reading and merging tapes and card decks (pp. 25–26).
- **Late 1960s–early 1970s**: hard disks gave direct access in tens of milliseconds, freeing data "from the tyranny of sequentiality" and bringing the **network and hierarchical data models**. Codd's landmark 1970 paper defined the relational model and nonprocedural ways of querying it; he later won the ACM Turing Award (p. 26).
- **Late 1970s–1980s**: the relational model was academically interesting but initially unused because it could not match network and hierarchical performance. **System R** at IBM Research led to **SQL/DS**, **Ingres** at UC Berkeley became a commercial product, and the first **Oracle** version appeared. By the early 1980s relational systems were competitive in performance and replaced the older models, which forced programmers into low-level details and procedural queries; since attaining dominance in the 1980s "the relational model has reigned supreme among data models" (p. 26).
- **1990s**: SQL was designed primarily for decision support (query-intensive) while the 1980s mainstay was transaction processing (update-intensive); decision support re-emerged, and vendors shipped parallel and object-relational products. The major event of the decade was the explosive growth of the World Wide Web, demanding very high transaction rates, very high reliability, 24 × 7 availability and web interfaces to data (p. 27).
- **2000s**: XML then JSON for semi-structured data, increasingly stored in relational systems; spatial data in navigation systems; open-source PostgreSQL and MySQL; "auto-admin" automatic reconfiguration; graph databases for social-network connection data that did not fit a tabular row-and-column format; column-stores and map-reduce for analytics. **NoSQL** systems arose for rapid development; the name came from their lack of SQL support "though the name is now often viewed as meaning 'not only SQL.'" Dropping the relational query language gave flexibility with new data types, and dropping strict consistency gave flexibility with distributed stores via **eventual consistency** — copies may be inconsistent as long as they eventually converge in the absence of further updates (pp. 27–28).
- **2010s**: NoSQL's limitations were acceptable to applications such as social networks in return for scalability and availability, but by the early 2010s they had made life significantly more complicated for programmers and administrators, so those systems added stricter consistency and higher levels of abstraction. Enterprises increasingly outsource storage to **cloud** services, or whole applications as **software as a service**, which saves cost but creates new issues in responsibility for security breaches and in data ownership, particularly where a government requests access. The chapter closes on the unresolved tradeoff between an individual's right of privacy and society's need to know (p. 28).

### 1.10 Summary

The chapter's own summary (pp. 29–30), condensed:

- A DBMS is interrelated data plus programs to access it; the data describe one particular enterprise, and the goal is an environment both convenient and efficient for retrieving and storing information. Database systems are ubiquitous.
- Managing data means defining storage structures and manipulation mechanisms, keeping information safe against crashes and unauthorized access, and avoiding anomalous results when data are shared.
- A major purpose is an abstract view of the data, structured by a data model. The relational model is the most widely deployed; others are object-oriented, object-relational and semi-structured.
- Nonprocedural DMLs are widely used today; a DDL specifies the schema and other properties of the data. Database design mainly involves schema design, with the E-R model widely used for its graphical representation of data, relationships and constraints.
- The storage manager interfaces low-level stored data with the programs and queries submitted; the query processor compiles and executes DDL and DML statements; transaction management keeps the database consistent despite failures and concurrent execution.
- Architecture is greatly influenced by the underlying computer system — centralized or parallel, with distributed databases spanning geographically separated machines. Applications are two-tier or three-tier.
- There are four types of database-system users, with different interfaces designed for each. Data-analysis techniques automatically discover rules and patterns, and data mining combines AI and statistical knowledge-discovery with efficient implementation for extremely large databases.

## Key terms

| Term | Meaning |
|---|---|
| Database-management system (DBMS) | A collection of interrelated data and a set of programs to access those data (p. 1) |
| Online transaction processing | Many users each retrieving relatively small amounts of data and performing small updates (p. 4) |
| Data analytics | Processing data to draw conclusions and infer rules or decision procedures that drive business decisions (p. 4) |
| Data model | Conceptual tools for describing data, data relationships, data semantics and consistency constraints (p. 8) |
| Relational model | Tables (relations) representing both data and the relationships among them; record-based (p. 8) |
| Semi-structured data model | Permits items of the same type to have different sets of attributes; JSON, XML (p. 8) |
| Object-based data model | The relational model extended with encapsulation, methods and object identity (p. 9) |
| Physical level | Lowest abstraction level: how data are actually stored, in complex low-level structures (p. 9) |
| Logical level | What data are stored and what relationships exist, in a small number of relatively simple structures (p. 9) |
| View level | Highest level: only part of the database; many views per database; also a security mechanism (pp. 10, 12) |
| Instance | The collection of information stored in the database at a particular moment (p. 12) |
| Physical / logical schema | The design at the physical / logical level; the logical schema matters most to applications (pp. 12–13) |
| Physical data independence | Applications do not depend on the physical schema and need not be rewritten if it changes (p. 13) |
| DDL | Data-definition language: specifies the schema and additional properties of the data (p. 13) |
| Data storage and definition language | A special DDL for storage structure and access methods; usually hidden from users (p. 13) |
| Domain constraint | A domain of possible values associated with an attribute; the most elementary integrity constraint (pp. 13–14) |
| Referential integrity | A value in one relation must also appear in a certain set of attributes of another relation (p. 14) |
| Authorization | Differentiation of users by permitted access: read, insert, update, delete (p. 14) |
| Data dictionary | Holds DDL output and metadata; accessible and updatable only by the database system itself (p. 14) |
| DML | Data-manipulation language: retrieval, insertion, deletion, modification (p. 15) |
| Procedural DML | Requires the user to specify what data are needed and how to get them (p. 15) |
| Declarative / nonprocedural DML | Requires only what data are needed, not how to get them (p. 15) |
| Host language | A general-purpose language (C/C++, Java, Python) in which SQL queries are embedded (p. 16) |
| ODBC / JDBC | Standard APIs for sending DML/DDL from C and other languages / from Java (p. 17) |
| Normalization | Algorithms taking the set of all attributes as input and generating a set of tables (p. 17) |
| Storage manager | Interface between low-level stored data and the application programs and queries submitted (p. 19) |
| Buffer manager | Fetches data from disk into memory and decides what to cache; lets the database exceed memory size (p. 19) |
| DML compiler | Translates DML into an evaluation plan of low-level instructions; also performs query optimization (p. 20) |
| Query optimization | Picking the lowest cost evaluation plan from among the alternatives (p. 20) |
| Transaction | Operations performing a single logical function; a unit of both atomicity and consistency (p. 20) |
| Atomicity | The all-or-none requirement: the operation happens in its entirety or not at all (p. 20) |
| Consistency | The correctness requirement, e.g. the sum of the balances of A and B is preserved (p. 20) |
| Durability | The persistence requirement that new values survive the possibility of system failure (p. 20) |
| Recovery manager | The component responsible for ensuring atomicity and durability (p. 21) |
| Concurrency-control manager | Controls the interaction among concurrent transactions to ensure consistency (p. 21) |
| Transaction manager | The concurrency-control manager plus the recovery manager (p. 21) |
| Parallel / distributed database | Runs on a cluster of machines / spans geographically separated machines (p. 22) |
| Two-tier architecture | The application sits at the client and invokes database functionality at the server (p. 23) |
| Three-tier architecture | The client is a front end with no direct database calls; it talks to an application server (p. 23) |
| Naïve user / forms interface | Unsophisticated user on a predefined web or mobile interface / interface filling in form fields (p. 24) |
| Database administrator (DBA) | A person with central control over the data and the programs that access it (p. 24) |
| Eventual consistency | Distributed copies may be inconsistent as long as they eventually converge absent further updates (p. 28) |
| Software as a service | The vendor both stores the data and runs and maintains the application software (p. 28) |

## Highlights — must know

### The definition to state exactly (p. 1)

> "A database-management system (DBMS) is a collection of interrelated data and a set of programs to access those data. The collection of data, usually referred to as the database, contains information relevant to an enterprise. The primary goal of a DBMS is to provide a way to store and retrieve database information that is both convenient and efficient."

### The seven disadvantages of file-processing systems (pp. 6–7)

| # | Problem | The book's example |
|---|---|---|
| 1 | Data redundancy and inconsistency | Files built by different programmers over a long period have different structures, in several languages, with duplicated information. A student with a double major in music and mathematics has address and telephone number in both the Music and the Mathematics student file. Redundancy raises storage and access cost and can cause inconsistency: a changed address is reflected in Music department records but not elsewhere. |
| 2 | Difficulty in accessing data | A clerk needs the names of all students in a particular postal-code area; no program exists because the designers did not anticipate the request. The clerk can extract from the list-all-students report manually or ask a programmer — both unsatisfactory. Days later the list must be trimmed to students with at least 60 credit hours, and the same two options recur. |
| 3 | Data isolation | Data scattered across files, possibly in different formats, so writing new programs to retrieve the appropriate data is difficult. |
| 4 | Integrity problems | Values must satisfy consistency constraints, e.g. a department account balance may never fall below zero. Developers add enforcement code to various programs, so new constraints are difficult to add — worse when a constraint involves several data items from different files. |
| 5 | Atomicity problems | A program transfers $500 from A to B. A failure mid-execution may remove $500 from A without crediting B. Either both occur or neither; the transfer must be atomic. Hard to ensure in a file-processing system. |
| 6 | Concurrent-access anomalies | Two numeric examples, below. |
| 7 | Security problems | Not every user should access all data: payroll personnel need only the financial part, not academic records. Because programs are added ad hoc, enforcing such constraints is difficult. |

### Worked example: lost update, bank version (p. 7)

Account A holds $10,000. Two clerks debit it by $500 and $100 at almost exactly the same time. Each program reads the old balance, reduces it, writes it back.

```
            balance = 10000
clerk 1                         clerk 2
read  10000
                                read  10000
10000 - 500 = 9500
                                10000 - 100 = 9900
write 9500
                                write 9900      <- last writer wins
```

Depending on which writes last, the balance ends as **$9500 or $9900, rather than the correct value of $9400**. Supervision is needed but "difficult to provide because data may be accessed by many different application programs that have not been coordinated previously."

### Worked example: lost update, course registration version (p. 7)

The registration program reads the current count, verifies it is not already at the limit, adds one, stores it back. Two students register concurrently with the count at **39** and the limit at **40**:

```
            count = 39,  limit = 40
student 1                       student 2
read  39  (39 < 40, ok)
                                read  39  (39 < 40, ok)
write 40
                                write 40
                                                 count = 40, not 41
```

Both read 39 and both write 40, "leading to an incorrect increase of only 1, even though two students successfully registered for the course and the count should be 41." Both students also get registered, "leading to a violation of the limit of 40 students."

### The three levels of data abstraction (pp. 9–10, 12)

| Level | Describes | Who works there |
|---|---|---|
| Physical | How the data are actually stored; complex low-level data structures in detail | Hidden from most; DBAs may know some details |
| Logical | What data are stored and what relationships exist, via a small number of relatively simple structures | Programmers using a programming language; DBAs |
| View | Only part of the database; many views per database; also a security mechanism | End users via application programs |

Schemas line up with levels: physical schema, logical schema, view-level schemas (subschemas). **The logical schema is by far the most important** in its effect on application programs; the physical schema is hidden beneath it and can usually be changed easily without affecting them (pp. 12–13).

**Physical data independence** (p. 13), state exactly: "Application programs are said to exhibit physical data independence if they do not depend on the physical schema and thus need not be rewritten if the physical schema changes."

Schema/instance analogy (p. 12): schema ↔ variable declarations with their type definitions; instance ↔ the values of those variables at a given instant.

### The record-type declaration (p. 11)

```pascal
type instructor = record
                    ID : char (5);
                    name : char (20);
                    dept name : char (20);
                    salary : numeric (8,2);
                  end;
```

`char(20)` is a string of 20 characters; `numeric(8,2)` a number with 8 digits, two to the right of the decimal point. Companion types: *department*(dept name, building, budget), *course*(course id, title, dept name, credits), *student*(ID, name, dept name, tot cred).

### Figure 1.1 — the sample relational database (p. 10)

*instructor*, all twelve rows as printed:

| ID | name | dept name | salary |
|---|---|---|---|
| 22222 | Einstein | Physics | 95000 |
| 12121 | Wu | Finance | 90000 |
| 32343 | El Said | History | 60000 |
| 45565 | Katz | Comp. Sci. | 75000 |
| 98345 | Kim | Elec. Eng. | 80000 |
| 76766 | Crick | Biology | 72000 |
| 10101 | Srinivasan | Comp. Sci. | 65000 |
| 58583 | Califieri | History | 62000 |
| 83821 | Brandt | Comp. Sci. | 92000 |
| 15151 | Mozart | Music | 40000 |
| 33456 | Gold | Physics | 87000 |
| 76543 | Singh | Finance | 80000 |

*department*, all seven rows:

| dept name | building | budget |
|---|---|---|
| Comp. Sci. | Taylor | 100000 |
| Biology | Watson | 90000 |
| Elec. Eng. | Taylor | 85000 |
| Music | Packard | 80000 |
| Finance | Painter | 120000 |
| History | Painter | 50000 |
| Physics | Watson | 70000 |

### SQL DDL — creating the department table (p. 14)

```sql
create table department
   (dept name      char (20),
    building       char (15),
    budget         numeric (12,2));
```

### SQL DML — the two example queries and their exact answers (p. 16)

Query 1 — names of all instructors in the History department:

```sql
select instructor.name
from instructor
where instructor.dept name = 'History';
```

Result against Figure 1.1: a single column labeled *name* with **two rows — El Said and Califieri**.

Query 2 — instructor ID and department name of all instructors in a department with a budget over $95,000:

```sql
select instructor.ID, department.dept name
from instructor, department
where instructor.dept name = department.dept name and
      department.budget > 95000;
```

Two departments qualify — Computer Science ($100,000) and Finance ($120,000) — with five instructors between them. Result: two columns (ID, dept name) and **five rows**: (12121, Finance), (45565, Computer Science), (10101, Computer Science), (83821, Computer Science), (76543, Finance). The prose writes "Computer Science"; Figure 1.1 stores "Comp. Sci.".

### The five database-design phases (pp. 17–18)

1. Characterize the data needs of prospective users → **specification of user requirements**.
2. **Conceptual design**: choose a data model, translate requirements into a conceptual schema, review for completeness, conflicts and redundancy. Two routes for the relational "how": the E-R model (Chapter 6) or normalization algorithms (Chapter 7).
3. **Specification of functional requirements**: the operations/transactions to be performed — modifying or updating, searching for and retrieving specific data, deleting data; review the schema against them.
4. **Logical-design phase**: map the conceptual schema onto the implementation data model of the chosen system.
5. **Physical-design phase**: specify physical features — the form of file organization and the internal storage structures (Chapter 13).

### The database engine, three components (pp. 18–21)

| Component | Sub-components | Responsibility |
|---|---|---|
| Storage manager | Authorization and integrity manager; transaction manager; file manager; buffer manager | Interface between low-level stored data and the programs/queries submitted; translates DML into low-level file-system commands; stores, retrieves, updates data |
| Query processor | DDL interpreter; DML compiler (with query optimization); query evaluation engine | Translates nonprocedural, logical-level queries and updates into an efficient sequence of physical-level operations |
| Transaction manager | Concurrency-control manager; recovery manager | Makes a sequence of accesses behave as one all-or-nothing unit; keeps the database consistent despite failures and concurrency |

Physical data structures implemented by the storage manager: **data files**, **data dictionary**, **indices** (p. 19). Note the book's own overlap: the transaction manager appears both as one of the three top-level components (p. 18) and as a component of the storage manager (p. 19).

### Storage size units as the book gives them (p. 18)

| Unit | Approximate | Precise |
|---|---|---|
| Gigabyte | 1 billion bytes, 1000 megabytes | 1024 megabytes |
| Terabyte | 1 trillion bytes, 1 million megabytes | 1024 gigabytes |
| Petabyte | — | 1024 terabytes |

Corporate databases commonly range from hundreds of gigabytes to terabytes; the largest enterprises reach the multi-petabyte range.

### The three transaction properties named in this chapter (p. 20)

| Property | Statement | Funds-transfer meaning |
|---|---|---|
| Atomicity | The all-or-none requirement | Both the debit of A and the credit of B occur, or neither does |
| Consistency | The correctness requirement | The sum of the balances of A and B is preserved |
| Durability | The persistence requirement | The new balances persist despite the possibility of system failure |

Division of responsibility (pp. 20–21):

- **Programmer**: define transactions so each preserves consistency. A program that only debits A is *not* a transaction — by itself it does not take the database from one consistent state to another.
- **Database system / recovery manager**: atomicity and durability, via failure recovery.
- **Concurrency-control manager**: consistency under concurrent updates.
- transaction manager = concurrency-control manager + recovery manager.

### Two-tier vs three-tier (p. 23, Figure 1.4)

| | Two-tier | Three-tier |
|---|---|---|
| Generation | Earlier-generation applications | Modern applications |
| Client | Holds the application; invokes database functionality at the server through query language statements | Merely a front end; "does not contain any direct database calls"; web browsers and mobile applications |
| Middle | None | Application server, holding the business logic |
| Back end | Database system | Database system |
| Claimed benefit | — | "Better security as well as better performance than two-tier applications" |

### Database users and the DBA (pp. 24–25)

| Category | How they interact |
|---|---|
| Naïve users | Predefined web or mobile interfaces, typically a forms interface; may view reports |
| Application programmers | Write application programs; choose from many tools to build user interfaces |
| Sophisticated users | No programs: a query language or tools such as data analysis software |
| Database administrators | Central control: schema definition, storage/access-method definition, schema and physical-organization modification, granting authorization, routine maintenance |

### History, condensed (pp. 25–28)

| Period | What happened |
|---|---|
| Early 1900s | Hollerith punched cards record U.S. census data; mechanical tabulation |
| 1950s–early 1960s | Magnetic tape; payroll automated; sequential-only access forces sorted processing and tape merging |
| Late 1960s–early 1970s | Hard disks give direct access in tens of milliseconds; network and hierarchical models; Codd's 1970 relational paper (later Turing Award) |
| Late 1970s–1980s | System R at IBM Research → SQL/DS; Ingres at Berkeley; first Oracle release; DB2, Oracle, Ingres, DEC Rdb; relational competitive by the early 1980s, then dominant; research on parallel/distributed and object-oriented databases |
| 1990s | Decision support re-emerges; parallel and object-relational products; explosive growth of the Web; very high transaction rates, 24 × 7 availability, web interfaces |
| 2000s | XML then JSON; spatial data; PostgreSQL and MySQL; "auto-admin"; graph databases; analytics and column-stores; map-reduce; NoSQL with eventual consistency |
| 2010s | NoSQL adds stricter consistency and higher abstraction; cloud storage and software as a service; privacy regulation and high-profile security breaches |

## Illustrations

The three levels of data abstraction (Figure 1.2, p. 11):

```
                           view level
   +----------+        +----------+              +----------+
   |  view 1  |        |  view 2  |     ...      |  view n  |
   +----------+        +----------+              +----------+
         \                  |                        /
          +----------------v----------------------+
          |             logical level             |
          +-------------------+-------------------+
                              |
          +-------------------v-------------------+
          |            physical level             |
          +---------------------------------------+
```

System structure (Figure 1.3, p. 22) — the whole engine with its users on top:

```
  naive users      application     sophisticated      database
 (tellers,         programmers     users              administrators
  agents,                          (analysts)
  web users)
     |                 |                 |                  |
    use              write              use                use
     v                 v                 v                  v
 application       application        query            administration
 interfaces        programs           tools            tools
                       |                 |                  |
                       v                 v                  v
                  compiler and      DML queries      DDL interpreter
                     linker
                       |                 |                  |
     application       |                 v                  |
     program           +--------> DML compiler <------------+
     object code                  and organizer
         |                              |
         +--------->  query evaluation  <                     } QUERY
                          engine                              } PROCESSOR
                              |
   +--------------+-----------+------------------+----------+
   |              |                     |                   |
 buffer         file           authorization and      transaction    } STORAGE
 manager        manager        integrity manager      manager        } MANAGER
   +--------------+-----------+------------------+----------+
                              |
                        disk storage
             +----------+-----+---------------+
             |          |           |         |
          indices   data        statistical  data
                    dictionary   data
```

Two-tier and three-tier architectures (Figure 1.4, p. 23):

```
 (a) TWO-TIER                       (b) THREE-TIER

        user                               user
          |                                  |
   +-------------+                    +-----------------+
   | application |  client            | application     |  client
   +------+------+                    | client          |
          |                           +--------+--------+
       network                                 |
          |                                 network
   +------v---------+                          |
   | database       |  server         +--------v--------+
   | system         |                 | application     |  server
   +----------------+                 | server          |
                                      +--------+--------+
                                               |
                                      +--------v--------+
                                      | database        |
                                      | system          |
                                      +-----------------+
```

The funds transfer of Sections 1.2 and 1.6.3 as a consistency argument (pp. 7, 20–21):

```
  transfer $500 from A to B
  --------------------------------------------------
  consistent state:        A = a,        B = b
       debit A             A = a - 500,  B = b        <- temporarily
                                                         inconsistent
       credit B            A = a - 500,  B = b + 500
  consistent state again:  sum A + B preserved
  --------------------------------------------------
  failure between the two steps, no recovery
      => $500 removed from A, never credited to B
      => atomicity violated
```

## Compared with Elmasri & Navathe

Silberschatz compresses into one chapter what Elmasri & Navathe spread over [Ch 1](../course_book/ch01-databases-and-database-users.md) (databases and users) and [Ch 2](../course_book/ch02-database-system-concepts-and-architecture.md) (concepts and architecture).

| Topic | Silberschatz Ch 1 | Elmasri & Navathe |
|---|---|---|
| Levels of abstraction | **Three levels**: physical, logical, view (§1.3.3, pp. 9–10); schemas: physical, logical, subschemas (p. 12) | **Three-schema (ANSI/SPARC) architecture**: internal, conceptual, external/view, joined by explicit *mappings* (Ch 2 §2.2.1, pp. 36–37) |
| Data independence | Only **physical data independence** is named and defined (pp. 9, 13) | Both **logical** and **physical**, defined as "capacity to change the schema at one level without changing the schema at the next higher level," with a comparison table (Ch 2 §2.2.2, pp. 37–38). Ch 1 adds *program-data independence* and *program-operation independence* (p. 12) |
| Mappings | Not discussed; the levels are simply stacked | Central: external/conceptual and conceptual/internal mappings, with mapping information held in the catalog (Ch 2, pp. 37–38) |
| State vs instance | The data at a particular moment is an **instance** (p. 12) | Prefers **state** or **snapshot** for the whole contents, reserving *instance* for individual records; adds *valid state*, *intension/extension*, *schema evolution* (Ch 2 §2.1.2, pp. 34–35) |
| Engine decomposition | **Database engine** = storage manager + query processor + transaction manager, each with named sub-components (§1.6, pp. 18–21) | No "engine" section; the same functions appear as **DBMS component modules** in Figure 2.3: DDL compiler, query compiler, query optimizer, precompiler, runtime database processor, stored data manager, plus concurrency control and backup/recovery subsystems (Ch 2 §2.4.1, pp. 42–45) |
| Where the optimizer sits | Inside the **DML compiler**, which produces evaluation plans and picks the lowest-cost one (p. 20) | A separate **query optimizer** module between query compiler and runtime processor, consulting catalog statistics (Ch 2, p. 44) |
| Buffer management | Named explicitly as the **buffer manager**, "a critical part of the database system" (p. 19) | Folded into the **stored data manager** and the runtime database processor, which manages buffers (Ch 2, p. 44) |
| Transactions | Atomicity, **consistency**, durability (§1.6.3, p. 20); concurrency-control manager + recovery manager = transaction manager (p. 21) | Ch 1 names only **isolation** and **atomicity** (p. 14); concurrency control and backup/recovery are subsystems in Ch 2 (p. 44) |
| Languages | DDL (including a *data storage and definition language*) and DML, integrated in SQL; procedural vs declarative DML (§1.4, pp. 13–16) | Four languages — **DDL, SDL, VDL, DML** — then notes SQL integrates DDL, VDL and DML and that SDL was removed from SQL (Ch 2 §2.3.1, pp. 38–40). High-level/low-level DML maps onto declarative/procedural |
| Catalog | **Data dictionary** of metadata, updatable only by the system itself (p. 14) | **DBMS catalog** of meta-data (Ch 1, pp. 10–11), plus a wider **data dictionary / repository** accessed mainly by users rather than by the DBMS (Ch 2 §2.4.3, pp. 45–46) |
| Case for a DBMS | Built negatively from **seven file-processing disadvantages** (pp. 6–7), with two numeric lost-update examples | Built positively from **four characteristics of the database approach** (Ch 1 §1.3, p. 10) plus **ten advantages** (Ch 1 §1.6, pp. 17–23), balanced by *when not to use a DBMS* (Ch 1 §1.8, p. 27) |
| User categories | **Four types**: naïve users, application programmers, sophisticated users, plus the DBA (§1.8, pp. 24–25) | **Actors on the scene** (DBA, designers, end users, analysts/programmers) and **workers behind the scene** (implementers, tool developers, operators); end users split into casual, naive/parametric, sophisticated, standalone (Ch 1 §§1.4–1.5, pp. 15–17) |
| Application tiers | Two-tier vs three-tier, business logic in the application server (§1.7, p. 23) | Centralized, two-tier, three-tier and **n-tier**, with presentation/business-logic/database-services layers and middleware named (Ch 2 §2.5, pp. 46–51) |
| Running example | **University** relations instructor, department, course, student with concrete tuples (Einstein/Physics/95000), used through the whole book (pp. 8–12) | **UNIVERSITY** as five files: STUDENT, COURSE, SECTION, GRADE_REPORT, PREREQUISITE (Ch 1 §1.2, pp. 6–9) |
| History | Decade-by-decade technology history: tape, disk, Codd, System R, web, XML/JSON, NoSQL, cloud (§1.9, pp. 25–28) | Application-driven history: hierarchical/network, relational, object-oriented, XML, extended capabilities, big data/NOSQL (Ch 1 §1.7, pp. 23–26) |
| Unique to each | Silberschatz: the data analytics / data mining mode of use (pp. 4–5), SQL's lack of Turing-completeness (p. 16), storage size units (p. 18), eventual consistency and software as a service (p. 28) | Elmasri: *when not to use a DBMS*, controlled redundancy/denormalization, impedance mismatch, triggers and active databases, and the DBMS classification criteria of Ch 2 §2.6 |

Terminology to map when switching books: Silberschatz's *logical level/logical schema* ≈ Elmasri's *conceptual level/conceptual schema*; *physical level* ≈ *internal level*; *view level* ≈ *external level*. Silberschatz's *data dictionary* ≈ Elmasri's *DBMS catalog*, not Elmasri's broader data repository.

## Common pitfalls

- Silberschatz's **three levels are not Elmasri's three-schema architecture**, even though both have three. Silberschatz stacks physical/logical/view with no mappings and defines only physical data independence; Elmasri's internal/conceptual/external levels are joined by mappings and give both logical and physical independence (p. 9 here vs Elmasri Ch 2, pp. 36–38).
- **Instance** here means the whole collection of data at a moment (p. 12). Elmasri calls that the database *state* and uses *instance* for a single record (Elmasri Ch 2, p. 35).
- The **transaction manager appears twice** in §1.6: as one of the three top-level engine components (p. 18) and as a component of the storage manager (p. 19). That is the book's own wording.
- Atomicity, consistency and durability are named here; **isolation is not**. The concurrency-control manager handles concurrent updates, but the word *isolation* does not appear in the chapter (pp. 20–21).
- **Consistency is the programmer's job, not the system's.** The system guarantees atomicity and durability (recovery manager) and controls concurrency; the programmer must define transactions that move the database from one consistent state to another (pp. 20–21).
- A program performing only half a logical unit of work **is not a transaction**, even if it runs correctly: debiting A alone leaves the database inconsistent (p. 21).
- **Query optimization is part of the DML compiler**, not a separate engine component in this book's decomposition (p. 20).
- The chapter says there are **four types of database-system users** but bullets only three (naïve, application programmers, sophisticated); the fourth group, database administrators, is §1.8.2 and appears separately in Figure 1.3 (pp. 22–24).
- **NoSQL no longer means "no SQL"**: the name came from the lack of SQL support but "is now often viewed as meaning 'not only SQL'" (p. 28).
- **Eventual consistency is a weaker guarantee, not a broken one**: copies may be inconsistent as long as they would eventually converge in the absence of further updates (p. 28).
- **SQL is not a general-purpose language.** It is not as powerful as a universal Turing machine and does not support user input, display output or network communication — those need a host language (p. 16).
- **Database design means schema design** in this book's scope; broader application design is deferred to Chapter 9 (p. 17).

## Self-check

1. Give the chapter's three properties of the data that database systems are built to manage.
2. Name the two modes in which databases are used, and say what each involves.
3. List the seven disadvantages of keeping organizational information in a file-processing system.
4. Account A holds $10,000 and two clerks concurrently debit $500 and $100. What values can the balance end up with, and what is the correct value?
5. Name the three levels of data abstraction and say which one database administrators use to decide what information to keep.
6. Define physical data independence in the book's own terms.
7. What is the difference between a procedural and a declarative DML, and what cost does the declarative choice impose on the system?
8. Which three integrity-constraint facilities does §1.4.1 say the DDL provides, and why are arbitrary predicates not supported?
9. Name the three components of the database engine and the sub-components of each.
10. Who is responsible for atomicity and durability, who for consistency, and who for handling concurrent updates?
11. Why is a program that only debits account A not a transaction?
12. What does the client contain in a three-tier architecture, and where does the business logic live?

<details><summary>Answers</summary>

1. They are highly valuable, relatively large, and accessed by multiple users and applications, often at the same time (p. 2).
2. Online transaction processing — many users, each retrieving relatively small amounts of data and performing small updates; and data analytics — processing data to draw conclusions and infer rules or decision procedures that drive business decisions, via predictive models built from attributes ("features") (pp. 4–5).
3. Data redundancy and inconsistency; difficulty in accessing data; data isolation; integrity problems; atomicity problems; concurrent-access anomalies; security problems (pp. 6–7).
4. Both programs read $10,000 and write back $9500 and $9900; depending on which writes last the balance is $9500 or $9900, rather than the correct $9400 (p. 7).
5. Physical, logical, view. Database administrators, who must decide what information to keep in the database, use the **logical** level (pp. 9–10).
6. "Application programs are said to exhibit physical data independence if they do not depend on the physical schema and thus need not be rewritten if the physical schema changes" (p. 13).
7. A procedural DML requires the user to specify what data are needed *and how* to get them; a declarative (nonprocedural) DML requires only *what*. Declarative DMLs are usually easier to learn and use, but since the user does not specify how, the database system has to figure out an efficient means of accessing the data (p. 15).
8. Domain constraints, referential integrity, and authorization. A constraint can in general be an arbitrary predicate pertaining to the database, but arbitrary predicates may be costly to test, so systems implement only constraints testable with minimal overhead (pp. 13–14).
9. Storage manager (authorization and integrity manager, transaction manager, file manager, buffer manager); query processor (DDL interpreter, DML compiler with query optimization, query evaluation engine); transaction manager (concurrency-control manager, recovery manager) (pp. 18–21).
10. The database system itself, specifically the recovery manager, ensures atomicity and durability; it is the programmer's responsibility to define transactions that preserve consistency; the concurrency-control manager controls the interaction among concurrent transactions (pp. 20–21).
11. Because each program by itself does not transform the database from a consistent state to a new consistent state — only the debit-plus-credit pair does. Run one after the other they preserve consistency, but individually "those programs are not transactions" (p. 21).
12. The client acts "merely as a front end and does not contain any direct database calls" — typically a web browser or mobile application. The business logic, which says what actions to carry out under what conditions, is embedded in the application server (p. 23).

</details>
