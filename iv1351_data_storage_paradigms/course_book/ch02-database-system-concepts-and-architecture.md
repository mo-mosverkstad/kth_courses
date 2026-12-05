# Chapter 2 — Database System Concepts and Architecture

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 1: Introduction to Databases · pp. 31–58
> **IV1351 relevance:** Background for Lecture 1 (Intro to Databases); the three-schema architecture and data independence recur throughout the course.

## At a glance

- DBMS architecture evolved from monolithic, tightly integrated systems to modular client/server designs, and now to distributed and cloud systems managing big data (p. 31).
- A data model is the means of data abstraction: it describes the structure (data types, relationships, constraints) of a database, plus basic operations (p. 32).
- The schema (description, rarely changes) must be kept distinct from the database state (actual data, changes on every update) (pp. 34–35).
- The three-schema (ANSI/SPARC) architecture separates external views, the conceptual schema and the internal schema; mappings between levels give logical and physical data independence (pp. 36–38).
- A DBMS offers languages (DDL, SDL, VDL, DML) and interfaces for different user categories, and is built from component modules such as compilers, an optimizer, a runtime processor and a stored data manager (pp. 38–45).
- DBMSs run in centralized, two-tier or three-/n-tier architectures, and can be classified by data model, number of users, number of sites, cost, access paths and purpose (pp. 46–53).

## Section by section

### 2.1 Data Models, Schemas, and Instances

- Data abstraction: suppressing details of data organization and storage and highlighting essential features, so users see data at their preferred level of detail (p. 32).
- A data model may also specify dynamic behavior through user-defined operations, e.g. `COMPUTE_GPA` on a `STUDENT` object; in the relational model this is done with stored procedures (p. 32).
- 2.1.1 Categories of Data Models (pp. 33–34):
  - High-level / conceptual models: entities, attributes, relationships (e.g. the ER model of Chapter 3).
  - Representational / implementation models: relational, plus legacy network and hierarchical models; also called record-based. The object data model is a higher-level implementation model close to conceptual ones (ODMG standard).
  - Low-level / physical models: record formats, record orderings, access paths (indexing, hashing).
  - Self-describing models: data description stored together with the values (XML, key-value stores, NOSQL).
- 2.1.2 Schemas, Instances, and Database State (pp. 34–35):
  - Schema = description of the database, fixed at design time; shown as a schema diagram (Figure 2.1). Each object in it (e.g. `STUDENT`) is a schema construct.
  - Schema diagrams omit data types, relationships between files and many constraints.
  - Database state (snapshot) = data at a given moment; empty state, then initial state on loading, then a new state after each update.
  - Schema = intension; state = extension. Schema changes over time are schema evolution.

### 2.2 Three-Schema Architecture and Data Independence

- Goal: separate user applications from the physical database, supporting the catalog, program-data independence and multiple user views (p. 36).
- 2.2.1 The Three-Schema Architecture (pp. 36–37): internal, conceptual and external (view) levels, connected by mappings. Most DBMSs do not separate the levels completely.
- The three schemas are only descriptions; actual data exists only at the physical level. Requests are transformed external → conceptual → internal, and results reformatted back (p. 37).
- 2.2.2 Data Independence (pp. 37–38): capacity to change the schema at one level without changing the schema at the next higher level; two types, logical and physical.

### 2.3 Database Languages and Interfaces

- 2.3.1 DBMS Languages (pp. 38–40): DDL, SDL, VDL and DML; in current DBMSs these are integrated in one language (SQL), with storage definition kept separate for DBA tuning.
- DMLs are high-level (nonprocedural, set-at-a-time, declarative) or low-level (procedural, record-at-a-time). Embedded DML lives in a host language as a data sublanguage; standalone high-level DML is a query language (p. 40).
- 2.3.2 DBMS Interfaces (pp. 40–42): menu-based (for Web clients or browsing), mobile apps, forms-based, GUIs, natural language interfaces, keyword-based search, speech input/output, interfaces for parametric users, and interfaces for the DBA.

### 2.4 The Database System Environment

- 2.4.1 DBMS Component Modules (pp. 42–45): Figure 2.3 splits into users/interfaces (top) and internal storage and transaction-processing modules (bottom). See Highlights.
- 2.4.2 Database System Utilities (p. 45): loading, backup (full and incremental), database storage reorganization, performance monitoring; also sorting, compression, access monitoring and network interfacing.
- 2.4.3 Tools, Application Environments, and Communications Facilities (pp. 45–46): CASE tools for design; expanded data dictionary / data repository / information repository (stores design decisions, usage standards, application descriptions, user info; accessed mainly by users rather than the DBMS); application development environments (PowerBuilder, JBuilder); communications software; an integrated DBMS plus data communications system is a DB/DC system.

### 2.5 Centralized and Client/Server Architectures for DBMSs

- 2.5.1 Centralized DBMSs Architecture (pp. 46–47): mainframe does all processing (DBMS, applications, user interface); terminals only display (Figure 2.4).
- 2.5.2 Basic Client/Server Architectures (pp. 47–49): specialized servers (file, print, Web, e-mail, DBMS) accessed by many clients over a network. A client provides user interface and local processing; a server is hardware plus software providing services (Figures 2.5, 2.6).
- 2.5.3 Two-Tier Client/Server Architectures for DBMSs (p. 49): user interface and application programs on the client; query and transaction processing on the server (query server, transaction server, SQL server). Connection via ODBC API or JDBC for Java. Advantages: simplicity and seamless compatibility with existing systems.
- 2.5.4 Three-Tier and n-Tier Architectures for Web Applications (pp. 49–51): adds an application server / Web server in the middle; n-tier splits the business logic layer further. ERP and CRM vendors use a middleware layer. Encryption and compression help secure and speed up server-to-client transfer.

### 2.6 Classification of Database Management Systems

- Criteria: data model, number of users, number of sites (centralized vs distributed), cost, types of access paths, general vs special purpose (pp. 51–52).
- Brief elaboration on each data model: relational, object, object-relational, big data (key-value, document, graph, column-based), XML, and legacy network and hierarchical (pp. 52–53).

### 2.7 Summary

- Recaps the three model categories, schema vs state, the three schema levels and data independence, DDL/SDL/VDL/DML, interfaces, modules and utilities, two-/three-tier architectures and DBMS classification (pp. 54–55).

## Key terms

| Term | Meaning |
|---|---|
| Data abstraction | Suppression of details of data organization and storage, highlighting essential features (p. 32) |
| Data model | Collection of concepts to describe the structure of a database: data types, relationships, constraints; usually plus basic operations (p. 32) |
| Conceptual (high-level) data model | Concepts close to how users perceive data: entities, attributes, relationships (p. 33) |
| Representational (implementation) data model | Understandable to end users but close to storage organization; record-based, e.g. relational (p. 33) |
| Physical (low-level) data model | Describes how data is stored as files: record formats, orderings, access paths (p. 33) |
| Access path | Search structure making record search efficient, e.g. an index or hashing (p. 34) |
| Self-describing data model | Stores the description of the data together with the data values (XML, NOSQL) (p. 34) |
| Database schema | Description of the database, specified during design, not expected to change often (p. 34) |
| Schema construct | Each object in a schema, e.g. STUDENT or COURSE (p. 35) |
| Database state / snapshot | Data in the database at a particular moment; the current set of instances (p. 35) |
| Valid state | A state satisfying the structure and constraints specified in the schema (p. 35) |
| Meta-data | Descriptions of schema constructs and constraints stored in the DBMS catalog (p. 35) |
| Intension / extension | The schema / a database state of that schema (p. 35) |
| Schema evolution | Changing the schema, e.g. adding Date_of_birth to STUDENT (p. 35) |
| Mapping | Process of transforming requests and results between schema levels (p. 37) |
| Data independence | Capacity to change the schema at one level without changing the schema at the next higher level (p. 37) |
| DDL | Data definition language; defines conceptual (and often external) schemas; processed by the DDL compiler (p. 39) |
| SDL | Storage definition language; specifies the internal schema (p. 39) |
| VDL | View definition language; specifies user views and their mappings to the conceptual schema (p. 39) |
| DML | Data manipulation language for retrieval, insertion, deletion and modification (p. 39) |
| Host language / data sublanguage | General-purpose language hosting embedded DML / the embedded DML itself (p. 40) |
| Query language | High-level DML used in a standalone interactive manner (p. 40) |
| Canned transaction | Compiled, linked program executed repeatedly by parametric users who supply parameters (p. 44) |
| Query optimizer | Rearranges/reorders operations, removes redundancies, chooses efficient search algorithms using catalog statistics (p. 44) |
| Data dictionary / repository | Stores catalog information plus design decisions, usage standards, program and user info; accessed mainly by users (pp. 45–46) |
| DB/DC system | Integrated DBMS and data communications system (p. 46) |
| ODBC / JDBC | Standard API letting client programs call a DBMS / the Java counterpart (p. 49) |
| Application server | Middle tier running application programs and business rules between client and database server (p. 50) |
| Federated DBMS | Middleware over loosely coupled, autonomous preexisting databases under heterogeneous DBMSs; also multidatabase system (p. 52) |
| OLTP | Online transaction processing; supports many concurrent transactions without excessive delay (p. 52) |

## Highlights — must know

Schema vs state (pp. 34–35). The schema is the description, given to the DBMS when the database is defined; at that point the state is the empty state. Loading gives the initial state; each insert, delete or modification produces a new state. The DBMS is partly responsible for ensuring every state is valid. The book uses "instance" for individual records, preferring "state" or "snapshot" for the whole database.

| Aspect | Schema (intension) | State (extension) |
|---|---|---|
| What | Description of structure and constraints | Actual data at a moment |
| Changes | Rarely (schema evolution) | On every update |
| Stored in | DBMS catalog as meta-data | Stored database |

Book example, Figure 2.1 (p. 34): the UNIVERSITY schema diagram with record types `STUDENT(Name, Student_number, Class, Major)`, `COURSE(Course_name, Course_number, Credit_hours, Department)`, `PREREQUISITE(Course_number, Prerequisite_number)`, `SECTION(Section_identifier, Course_number, Semester, Year, Instructor)`, `GRADE_REPORT(Student_number, Section_identifier, Grade)`. It shows no data types and no relationships between files; a constraint like "CS majors must take CS1310 before the end of their sophomore year" is hard to draw (p. 35).

Data model categories (pp. 33–34):

| Category | Concepts | Audience / examples |
|---|---|---|
| Conceptual (high-level) | Entities, attributes, relationships | End users; ER model |
| Representational (implementation) | Record structures | Commercial DBMSs; relational, network, hierarchical; object model |
| Physical (low-level) | Record formats, orderings, access paths | Computer specialists |
| Self-describing | Description stored with data | XML, key-value, NOSQL |

Three-schema architecture (pp. 36–37), also called ANSI/SPARC (Tsichritzis & Klug, 1978):

- Internal level: internal schema, uses a physical data model; complete details of storage and access paths.
- Conceptual level: conceptual schema for the whole database for a community of users; hides storage details, describes entities, data types, relationships, user operations and constraints. Usually expressed in a representational model.
- External (view) level: several external schemas / user views, each showing the part one user group is interested in and hiding the rest.
- Mappings can be time-consuming, so some small-database DBMSs skip external views, but conceptual/internal mapping is always needed.

Logical vs physical data independence (pp. 37–38):

| | Logical | Physical |
|---|---|---|
| Change made to | Conceptual schema | Internal schema |
| Unaffected | External schemas and application programs | Conceptual schema (hence external too) |
| Example | Changing GRADE_REPORT (Fig. 1.2 → Fig. 1.6(a)) without affecting the view of Fig. 1.5(a) | Adding an access path on SECTION by Semester and Year; "list all sections offered in fall 2008" stays the same, just runs faster |
| Difficulty | Harder: structural and constraint changes must not affect programs | Common in most databases and file environments |

Data independence works because only the mapping between two levels changes; the catalog must hold mapping information (p. 38).

DBMS languages (pp. 39–40):

| Language | Purpose | Note |
|---|---|---|
| DDL | Conceptual (and often external) schema | DDL compiler stores schema in catalog |
| SDL | Internal schema | Not a separate language in most RDBMSs; DBA uses storage parameters; removed from SQL |
| VDL | External views and mappings | SQL fills this role via view definitions |
| DML | Retrieve, insert, delete, modify | High-level or low-level |

| High-level DML | Low-level DML |
|---|---|
| Nonprocedural, declarative (what, not how) | Procedural |
| Set-at-a-time / set-oriented, e.g. SQL | Record-at-a-time, needs loops |
| Standalone (query language) or embedded | Must be embedded in a host language |

SQL combines DDL, VDL and DML plus constraint specification and schema evolution (p. 39).

DBMS component modules, Figure 2.3 (pp. 42–44):

- DDL compiler: processes DDL from DBA staff, stores meta-data in the catalog (file names and sizes, data item names and types, storage details, mappings, constraints).
- Query compiler: parses and validates interactive queries from casual users into internal form.
- Query optimizer: reorders operations, eliminates redundancy, consults catalog statistics, generates executable code.
- Precompiler: extracts DML from host-language programs (Java, C, C++); DML compiler compiles it to object code; host language compiler handles the rest; linked result is a canned transaction (e.g. a bank payment with account number, payee and amount as parameters).
- Runtime database processor: executes privileged commands, executable query plans and canned transactions; works with the catalog and stored data manager; manages buffers.
- Stored data manager: controls access to data and catalog on disk, using OS services for low-level I/O.
- Concurrency control and backup/recovery subsystems: integrated with the runtime processor for transaction management.

Two-tier vs three-tier (pp. 49–50):

| | Two-tier | Three-tier |
|---|---|---|
| Client | User interface and application programs | GUI / Web browser (presentation layer) |
| Middle | None | Application or Web server: application programs, business rules, credential checks (business logic layer) |
| Server | Query/transaction (SQL) server | Database server with DBMS (database services layer) |
| Access | ODBC / JDBC | Middle tier sends queries, passes results, may build dynamic Web pages |

Classification criteria (pp. 51–52):

| Criterion | Classes |
|---|---|
| Data model | Relational (SQL systems), object, object-relational, NOSQL / key-value, XML (native XML), hierarchical, network |
| Number of users | Single-user (mostly PCs) vs multiuser |
| Number of sites | Centralized vs distributed (homogeneous, heterogeneous, federated) |
| Cost | Open source (MySQL, PostgreSQL), personal versions, site licenses, per-seat licenses |
| Access paths | E.g. DBMSs based on inverted file structures |
| Purpose | General vs special purpose (e.g. airline reservations, OLTP) |

Data models in brief (pp. 52–53): relational = collection of tables; object = objects with properties and methods, organized in class hierarchies; big data = key-value, document (JSON), graph (nodes and directed edges), column-based (columns clustered on disk pages, multiple versions); XML = hierarchical trees of tagged elements; network (CODASYL DBTG) = record types and 1:N set types, record-at-a-time DML embedded in COBOL (1971 DBTG Report); hierarchical = trees, IMS with DL/1, dominant 1965–1985.

## Illustrations

Three-schema architecture with mappings (after Figure 2.2, p. 36):

```
                 End users / user groups
                  |          ...         |
   EXTERNAL   +----------+          +----------+
   LEVEL      | External |   ...    | External |
              |  View 1  |          |  View n  |
              +----------+          +----------+
                    \   external/conceptual   /    <- change here = LOGICAL
                     \       mapping         /        data independence
   CONCEPTUAL       +-----------------------+
   LEVEL            |   Conceptual Schema   |
                    +-----------------------+
                               |   conceptual/internal   <- change here = PHYSICAL
                               |   mapping                  data independence
   INTERNAL         +-----------------------+
   LEVEL            |    Internal Schema    |
                    +-----------------------+
                               |
                      [ Stored Database ]   (only place real data lives)
```

Two-tier vs three-tier (after Figures 2.5 and 2.7, pp. 48–50):

```
 TWO-TIER                         THREE-TIER
 +---------------------+          +---------------------+  Presentation layer
 | Client: UI + app    |          | Client: GUI, browser|
 | programs            |          +----------+----------+
 +----------+----------+                     |
            | ODBC / JDBC                    v
            v                     +---------------------+  Business logic layer
 +---------------------+          | Application server /|
 | DBMS server (query/ |          | Web server: app     |
 | transaction / SQL)  |          | programs, rules     |
 +---------------------+          +----------+----------+
                                             v
                                  +---------------------+  Database services layer
                                  | Database server     |
                                  | (DBMS)              |
                                  +---------------------+
```

## Common pitfalls

- Calling the whole database contents an "instance": the book prefers database state or snapshot, reserving instance for individual records (p. 35, note 8).
- Thinking the three schemas hold data: they are only descriptions; data is stored only at the physical level (p. 37).
- Mixing up which change gives which independence: logical = change conceptual schema, external schemas untouched; physical = change internal schema, conceptual schema untouched. Logical is the harder one (p. 38).
- Assuming DDL, SDL, VDL and DML are separate products today: SQL integrates DDL, VDL and DML; storage definition is DBA commands, not part of SQL (p. 39).
- Confusing the DBMS catalog with a data dictionary/repository: the repository holds wider information and is accessed mainly by users, not the DBMS software (p. 46).
- Equating centralized with single-user: a centralized DBMS can support many users; centralized refers to a single computer site (p. 51).

## Self-check

1. What three things make up the "structure of a database" in the definition of a data model?
2. What is the difference between the intension and the extension of a database?
3. Name the three levels of the three-schema architecture and what each describes.
4. Adding an index on SECTION by Semester and Year without changing queries illustrates which kind of data independence?
5. Why are high-level DMLs called set-at-a-time and declarative?
6. What does the precompiler do in Figure 2.3, and what is the end product?
7. What does the middle tier add in a three-tier architecture?
8. What distinguishes a federated DBMS from a homogeneous DDBMS?

<details><summary>Answers</summary>

1. Data types, relationships and constraints that apply to the data (p. 32).
2. Intension is the schema (description); extension is a database state (data at a moment) (p. 35).
3. Internal (physical storage structure and access paths), conceptual (structure of the whole database for a community of users), external/view (part of the database relevant to one user group) (pp. 36–37).
4. Physical data independence: the internal schema changes, the conceptual schema and queries do not (p. 38).
5. One statement can specify and retrieve many records; they state which data to retrieve rather than how (p. 40).
6. It extracts DML commands from a host-language program and sends them to the DML compiler; the rest goes to the host language compiler; linked together they form a canned transaction (p. 44).
7. An application/Web server that runs application programs and business rules, can check client credentials, forwards queries to the database server and passes (partially) processed results to clients (p. 50).
8. A homogeneous DDBMS uses the same DBMS software at all sites; a federated DBMS uses middleware over autonomous, preexisting databases under heterogeneous DBMSs that are loosely coupled (p. 52).

</details>
