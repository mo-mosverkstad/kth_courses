# Chapter 5 — The Relational Data Model and Relational Database Constraints

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 3: The Relational Data Model and SQL · pp. 149–176
> **IV1351 relevance:** Core for Lecture 2 (Relations) and Quiz 1 (relational model, keys, integrity constraints).

## At a glance

- The relational model (Ted Codd, IBM Research, 1970) represents a database as a collection of relations. A relation is a mathematical relation that looks like a table of values, and the model rests on set theory and first-order predicate logic (p. 149).
- Formal vocabulary: a row is a tuple, a column header is an attribute, a table is a relation, and the set of allowed values for a column is a domain (p. 151).
- A relation is a set of tuples. So tuples have no order and there are no duplicates, values are atomic (flat model), and NULL stands for missing or inapplicable values (pp. 154–156).
- Constraints come in three categories: inherent (implicit), schema-based (explicit, in the DDL), and application-based (semantic constraints, business rules). The schema-based ones are domain, key, NOT NULL, entity integrity and referential integrity (pp. 157–158).
- Insert, Delete and Update must leave the database in a valid state. Each operation can violate particular constraints, and the DBMS can restrict, cascade, or set null/default (pp. 166–169).
- A transaction groups retrievals and updates into one atomic unit of work that must leave the database consistent (p. 169).

## Section by section

### Chapter introduction (pp. 149–150)

- Codd introduced the model in 1970. It caught on because it is simple and has a mathematical foundation (p. 149).
- The first commercial systems appeared in the early 1980s: IBM's SQL/DS on MVS, and Oracle. Current RDBMSs include DB2, Oracle, Sybase (SAP), SQL Server and Access. MySQL and PostgreSQL are open source (p. 149).
- This chapter and Chapter 8 cover the formal model. Chapters 6–7 cover SQL, the "practical" relational model. The two differ in a few places (p. 150).

### 5.1 Relational Model Concepts

- A database is a collection of relations. Informally, a relation resembles a table of values or a flat file of records, where each record has a simple, linear (flat) structure (p. 150).
- Each row is a set of related data values, a fact that usually corresponds to a real-world entity or relationship. The table name and column names help interpret the values (p. 150).
- All values in a column have the same data type (p. 151).

#### 5.1.1 Domains, Attributes, Tuples, and Relations

- A domain D is a set of atomic values, meaning values that are indivisible as far as the formal model is concerned (p. 151).
- A domain has a name, a data type and a format. Examples include Usa_phone_numbers (ten-digit US numbers), Social_security_numbers (nine digits), Grade_point_averages (real number from 0 to 4) and Employee_ages (integer from 15 to 80). These names are logical definitions of domains (p. 151).
- A domain can also carry interpretation info, such as units for Person_weights (pounds or kilograms) (p. 151).
- A relation schema R(A1, A2, …, An) is a relation name R plus a list of attributes. Each attribute Ai names a role played by a domain D, written dom(Ai) (p. 152).
- The degree (or arity) of a relation is its number of attributes n. STUDENT(Name, Ssn, Home_phone, Address, Office_phone, Age, Gpa) has degree 7 (p. 152).
- Attributes can also be referenced by position. Ssn is the second attribute of STUDENT (p. 152).
- A relation (or relation state) r(R) is a set of n-tuples {t1, …, tm}. Each tuple is an ordered list <v1, …, vn>, and each vi is in dom(Ai) or is NULL (p. 152).
- The schema is the relation intension. A state is the relation extension. The book avoids the term "relation instance" because "instance" also refers to a single tuple (p. 152).
- Set-theoretic definition: r(R) ⊆ dom(A1) × … × dom(An). The Cartesian product contains every possible tuple, and the current state contains only the valid tuples that reflect the real world at that time (p. 153).
- The schema is relatively static. The state changes as the real world changes (p. 153).
- Several attributes can share a domain in different roles. Home_phone and Office_phone both use USA_phone_numbers (p. 153).

#### 5.1.2 Characteristics of Relations

These characteristics make a relation different from a file or a table (p. 153).

- Ordering of tuples: a relation is a set, so its tuples have no order. A file always has a physical record order, and a displayed table shows some row order, but neither order is part of the relation. Figures 5.1 and 5.2 show the same relation with rows in a different order (p. 154).
- Ordering of values within a tuple: in the main definition, a tuple is an ordered list, so attribute order matters. At a more abstract level, order does not matter as long as each attribute stays paired with its value (p. 154).
- Alternative definition: R = {A1, …, An} is a set of attributes, and each tuple is a mapping from R to D = dom(A1) ∪ … ∪ dom(An), with t[Ai] ∈ dom(Ai). A tuple is then a set of (attribute, value) pairs, so the two tuples in Figure 5.3 are identical. This is called self-describing data (pp. 154–155).
- The book mostly uses the ordered definition because it simplifies notation. The alternative definition is more general (p. 155).
- Values are atomic, so composite and multivalued attributes are not allowed. This is the flat relational model, and the underlying assumption is the first normal form assumption. Multivalued attributes go into separate relations, and composite attributes are represented only by their simple components (p. 155).
- NULL means the value is unknown, exists but is not available, or does not apply to this tuple (value undefined). Visa_status, which applies only to foreign students, is an example of the last kind (p. 155).
- Comparing NULLs is ambiguous. Two customers with NULL addresses do not necessarily have the same address. Avoid NULLs in design where possible (p. 156).
- Interpretation as an assertion: the schema is a declaration (a student has Name, Ssn, …) and each tuple is a fact, an instance of that assertion. Relations can describe entities (STUDENT) or relationships (MAJORS(Student_ssn, Department_code)), and both are represented the same way, which can make a relation harder to understand (p. 156).
- Interpretation as a predicate: each tuple's values satisfy the predicate. Under the closed world assumption, the only true facts are the tuples present in the extension, and every other combination of values makes the predicate false (p. 156).

#### 5.1.3 Relational Model Notation

- R(A1, …, An) is a relation schema of degree n (p. 156).
- Q, R, S are relation names. q, r, s are relation states. t, u, v are tuples (p. 157).
- STUDENT alone means the current state. STUDENT(Name, Ssn, …) means the schema only (p. 157).
- R.A qualifies an attribute with its relation, as in STUDENT.Name. Attribute names must be distinct within one relation but can repeat across relations (p. 157).
- t[Ai], t.Ai and t[i] give the value vi. t[Au, Aw, …, Az] and t.(Au, Aw, …, Az) give a subtuple (p. 157).
- Example: for t = <'Barbara Benson', '533-69-1238', '(817)839-8461', '7384 Fontana Lane', NULL, 19, 3.25>, t[Name] = <'Barbara Benson'> and t[Ssn, Gpa, Age] = <'533-69-1238', 3.25, 19> (p. 157).

### 5.2 Relational Model Constraints and Relational Database Schemas

- A database state is the set of states of all its relations at one point in time. Constraints on that state come from the rules of the miniworld (p. 157).
- The three categories (pp. 157–158):
  1. Inherent model-based (implicit) constraints are built into the data model, for example that a relation cannot contain duplicate tuples.
  2. Schema-based (explicit) constraints are stated directly in the schema through the DDL.
  3. Application-based constraints, also called semantic constraints or business rules, cannot be stated in the schema and must be enforced by application programs or other means. SQL assertions can express some of them.
- The characteristics in 5.1.2 are inherent constraints. This section covers schema-based constraints (p. 158).
- Data dependencies (functional and multivalued) are a separate category, used to test design quality in normalization, covered in Chapters 14–15 (p. 158).
- The schema-based constraints are domain, key, constraints on NULLs, entity integrity and referential integrity (p. 158).

#### 5.2.1 Domain Constraints

- In every tuple, the value of each attribute A must be an atomic value from dom(A) (p. 158).
- Available types include integers (short, integer, long), reals (float, double), characters, Booleans, fixed- and variable-length strings, and date, time and timestamp. Subranges and enumerated types are also possible. SQL types are covered in Section 6.1 (p. 158).

#### 5.2.2 Key Constraints and Constraints on NULL Values

- Because a relation is a set, all its tuples are distinct (p. 158).
- A superkey SK is a set of attributes such that for any two distinct tuples t1 and t2 in any state r of R, t1[SK] ≠ t2[SK]. It specifies a uniqueness constraint. Every relation has a default superkey: the set of all its attributes (pp. 158–159).
- A key K is a superkey with no redundancy. Removing any attribute from K leaves a set K′ that is no longer a superkey. A key therefore has (1) uniqueness and (2) minimality (p. 159).
- A key is always a superkey, but a superkey is not necessarily a key. In STUDENT, {Ssn} is a key, while {Ssn, Name, Age} is a superkey but not a key (p. 159).
- A superkey with a single attribute is always a key. A multi-attribute key needs all of its attributes together to be unique (p. 159).
- A key is a property of the schema. It is determined by what the attributes mean, and it is time-invariant, so it must still hold after new tuples are inserted. Name is not a key because two students could share a name (p. 159).
- When a schema has more than one key, each is a candidate key. CAR has two: License_number and Engine_serial_number (pp. 159–160).
- The primary key is the candidate key chosen to identify tuples, and it is underlined in schemas. The choice is somewhat arbitrary, but a single attribute or a small number of attributes is better. The other candidate keys are unique keys and are not underlined (p. 160).
- A NOT NULL constraint specifies whether an attribute may be NULL, for example that Name of STUDENT must never be NULL (p. 160).

#### 5.2.3 Relational Databases and Relational Database Schemas

- A relational database schema S = {R1, …, Rm} together with a set of integrity constraints IC (p. 160).
- A relational database state DB = {r1, …, rm}, where each ri is a state of Ri and all states together satisfy IC. A state that satisfies IC is valid; one that does not is not valid (pp. 160–161).
- The running example is COMPANY = {EMPLOYEE, DEPARTMENT, DEPT_LOCATIONS, PROJECT, WORKS_ON, DEPENDENT}, with the schema in Figure 5.5 and a state in Figure 5.6 (p. 160).
- "Relational database" implicitly means both the schema and the current state (p. 160).
- One real-world concept can appear under different names: the department number is Dnumber in DEPARTMENT and DEPT_LOCATIONS, Dno in EMPLOYEE, and Dnum in PROJECT. Conversely, different concepts can share a name in different relations (p. 161).
- Early versions of the model assumed one concept always has one name. That fails when a concept plays two roles in the same relation, as with Ssn and Super_ssn in EMPLOYEE (p. 161).
- Every RDBMS needs a DDL to define schemas, and most current systems use SQL (Sections 6.1–6.2) (p. 161).

#### 5.2.4 Entity Integrity, Referential Integrity, and Foreign Keys

- Entity integrity: no primary key value can be NULL, because the primary key identifies tuples. Tuples with NULL keys might be impossible to tell apart or to reference (p. 163).
- Key and entity integrity constraints apply to individual relations. Referential integrity applies between two relations and keeps their tuples consistent: a tuple that refers to another relation must refer to an existing tuple (p. 163).
- Foreign key: a set of attributes FK in R1 is a foreign key referencing R2 if (p. 163):
  1. the FK attributes have the same domain(s) as the primary key PK of R2, and
  2. each FK value in a tuple t1 of r1(R1) either occurs as a PK value of some tuple t2 in r2(R2), giving t1[FK] = t2[PK] (t1 references t2), or is NULL.
- R1 is the referencing relation and R2 is the referenced relation (p. 163).
- Referential integrity constraints usually come from relationships between entities. EMPLOYEE.Dno references DEPARTMENT.Dnumber. It may be NULL if the employee has no department yet. John Smith references the Research department (pp. 163–164).
- A foreign key can reference its own relation. EMPLOYEE.Super_ssn references EMPLOYEE, so John Smith's tuple references Franklin Wong, his supervisor (p. 164).
- In a schema diagram, these constraints are drawn as directed arcs from each FK to the referenced relation, optionally pointing at its PK (Figure 5.7) (p. 164).
- Constraints should be declared in the schema so the DBMS can enforce them. SQL CREATE TABLE supports primary key, unique key, NOT NULL, entity integrity and referential integrity (pp. 164–165).

#### 5.2.5 Other Types of Constraints

- Semantic integrity constraints are not part of the DDL. Examples: an employee's salary must not exceed the supervisor's salary, and an employee may work at most 56 hours per week across all projects (p. 165).
- They are enforced in application programs or with a constraint specification language. In SQL, CREATE ASSERTION and CREATE TRIGGER can express some of them. Checking in application code is more common because constraint languages can be hard to use (p. 165).
- State (static) constraints define what a valid state must satisfy. Transition (dynamic) constraints govern changes between states, such as "the salary of an employee can only increase", and are usually enforced by applications or by active rules and triggers (p. 165).

### 5.3 Update Operations, Transactions, and Dealing with Constraint Violations

- Operations are either retrievals or updates. Retrievals are expressed in relational algebra, which builds a new result relation, or relational calculus, which is declarative. Both are covered in Chapter 8 (pp. 165–166).
- There are three update operations: Insert (add new tuples), Delete (remove tuples), and Update or Modify (change attribute values in existing tuples). None of them may violate the integrity constraints (p. 166).
- The section uses Figure 5.6 and considers domain, key, entity integrity and the referential integrity constraints of Figure 5.7 (p. 166).

#### 5.3.1 The Insert Operation

- Insert can violate all four constraint types (p. 166):
  - Domain: a value is not in the attribute's domain or has the wrong type.
  - Key: the new tuple's key value already exists in r(R).
  - Entity integrity: any part of the new tuple's primary key is NULL.
  - Referential integrity: a foreign key value refers to a tuple that does not exist.
- Worked examples on EMPLOYEE (pp. 166–167):
  - Cecilia Kolonsky with Ssn = NULL is rejected for entity integrity.
  - Alicia Zelaya with Ssn = '999887777' is rejected for the key constraint because that Ssn already exists.
  - Cecilia with Ssn '677678989' and Dno = 7 is rejected for referential integrity because there is no department 7.
  - Cecilia with Ssn '677678989', Super_ssn = NULL and Dno = 4 is acceptable.
- By default the DBMS rejects the insert, ideally with a reason. It could instead try to correct the problem, for example by asking for a valid Ssn, changing Dno to a valid value or NULL, or inserting department 7 first. That last fix can cascade back if department 7's Mgr_ssn does not exist in EMPLOYEE (p. 167).

#### 5.3.2 The Delete Operation

- Delete can violate only referential integrity, when other tuples reference the deleted tuple through foreign keys. The tuples to delete are selected by a condition (p. 167).
- Examples (p. 167):
  - Deleting WORKS_ON with Essn = '999887777' and Pno = 10 is acceptable and removes exactly one tuple.
  - Deleting EMPLOYEE with Ssn = '999887777' is not acceptable, because WORKS_ON tuples reference it.
  - Deleting EMPLOYEE with Ssn = '333445555' causes even worse violations, because EMPLOYEE, DEPARTMENT, WORKS_ON and DEPENDENT all reference it.
- Options when a delete causes a violation (pp. 167–168):
  - Restrict: reject the deletion.
  - Cascade: also delete the referencing tuples, for example the WORKS_ON tuples with Essn = '999887777'.
  - Set null or set default: change the referencing values to NULL or to some other valid default tuple. This is impossible to NULL if the FK is part of a primary key, because entity integrity would be violated.
- The options can be combined. For '333445555', cascade to WORKS_ON and DEPENDENT, and change Super_ssn in EMPLOYEE and Mgr_ssn in DEPARTMENT to valid values or NULL. Cascading into other EMPLOYEE or DEPARTMENT tuples may not make sense (p. 168).
- The designer chooses the option in the DDL when declaring the referential integrity constraint (Chapter 6) (p. 168).

#### 5.3.3 The Update Operation

- Update changes one or more attribute values in the tuples selected by a condition (p. 168).
- Examples (pp. 168–169):
  - Setting the salary of Ssn '999887777' to 28000 is acceptable.
  - Setting its Dno to 1 is acceptable.
  - Setting its Dno to 7 is unacceptable, because it violates referential integrity.
  - Setting its Ssn to '987654321' is unacceptable. It violates the primary key constraint because that value already exists, and it violates referential integrity because other relations reference the old Ssn.
- If the attribute is neither in a primary key nor a foreign key, only the type and domain need checking (p. 169).
- Changing a primary key is like a delete followed by an insert, so the issues of both apply (p. 169).
- Changing a foreign key requires the new value to reference an existing tuple or be NULL (p. 169).
- The same restrict, cascade and set null/default options exist. The DDL lets you choose separate options for violations caused by Delete and by Update (Section 6.2) (p. 169).

#### 5.3.4 The Transaction Concept

- A transaction is an executing program that includes database operations such as reads, inserts, deletes and updates. When it ends, the database must be in a valid (consistent) state (p. 169).
- Its retrievals and updates together form an atomic unit of work. Example: a bank withdrawal reads the account, checks the balance and updates the record (p. 169).
- OLTP systems run hundreds of transactions per second. Concurrency and recovery are covered in Chapters 20–22 (p. 169).

### 5.4 Summary

- Covers domains, attributes, tuples, the relation schema, and the relation state as a set of tuples that conforms to the schema (p. 169).
- Relations differ from tables and files in that tuples are unordered and in how attribute/value ordering is handled (with an alternative unordered definition). NULLs should be avoided (p. 169).
- Constraints are classified as inherent, schema-based, or semantic. The schema-based ones are domain, key (superkey, key, primary key), NOT NULL, entity integrity and referential integrity (pp. 169–170).
- Insert, Delete and Update can each violate certain constraints, and the resulting state must be valid. A transaction groups operations into one atomic action (p. 170).

## Key terms

| Term | Meaning |
|---|---|
| Domain | A set of atomic values, with a name, data type and format (p. 151) |
| Atomic value | A value that is indivisible as far as the formal relational model is concerned (p. 151) |
| Attribute | The name of a role played by a domain D in a relation schema; dom(Ai) is its domain (p. 152) |
| Tuple | An ordered list of n values <v1, …, vn>, each in dom(Ai) or NULL; a row (p. 152) |
| Relation schema R(A1, …, An) | A relation name R plus a list of attributes; also called a relation scheme (p. 152) |
| Degree / arity | The number of attributes n in a relation schema (p. 152) |
| Relation state r(R) | A set of n-tuples {t1, …, tm} that conforms to R, a subset of dom(A1) × … × dom(An) (pp. 152–153) |
| Cardinality of a domain | The number of values in domain D, written \|D\| (p. 153) |
| Intension vs extension | The schema R (intension) vs a relation state r(R) (extension) (p. 152) |
| Self-describing data | Tuples stored as (attribute, value) pairs, so every value carries its own description (p. 155) |
| Flat relational model / first normal form assumption | All values are atomic, so there are no composite or multivalued attributes (p. 155) |
| NULL | A special value meaning unknown, exists but not available, or does not apply (undefined) (p. 155) |
| Closed world assumption | The only true facts are those present in the relation extension(s) (p. 156) |
| Inherent / implicit constraints | Constraints built into the data model, for example no duplicate tuples (pp. 157–158) |
| Schema-based / explicit constraints | Constraints expressed in the schema through the DDL (p. 157) |
| Application-based / semantic constraints (business rules) | Constraints that cannot be stated in the schema and are enforced by applications or other means (p. 158) |
| Domain constraint | Each attribute value must be an atomic value from dom(A) (p. 158) |
| Superkey | A set of attributes SK with t1[SK] ≠ t2[SK] for any two distinct tuples in any valid state (pp. 158–159) |
| Key | A minimal superkey: removing any attribute destroys uniqueness (p. 159) |
| Candidate key | Any one of several keys of a relation schema (p. 159) |
| Primary key | The candidate key chosen to identify tuples; underlined in schemas (p. 160) |
| Unique key | A candidate key that was not chosen as the primary key (p. 160) |
| NOT NULL constraint | The attribute may not take the value NULL (p. 160) |
| Relational database schema | S = {R1, …, Rm} plus a set of integrity constraints IC (p. 160) |
| Valid / not valid state | A database state that does or does not satisfy every constraint in IC (pp. 160–161) |
| Entity integrity | No primary key value can be NULL (p. 163) |
| Referential integrity | A tuple that refers to another relation must refer to an existing tuple there (p. 163) |
| Foreign key | Attributes FK in R1 with the same domain as PK of R2, whose values match some t2[PK] or are NULL (p. 163) |
| Referencing / referenced relation | R1 (holds the FK) / R2 (holds the PK being referenced) (p. 163) |
| Semantic integrity constraint | A general constraint not expressible in the DDL, such as the salary limit relative to the supervisor (p. 165) |
| State vs transition constraint | Static rules on valid states vs dynamic rules on state changes, such as "salary can only increase" (p. 165) |
| Transaction | An executing program whose operations form an atomic unit and leave the database consistent (p. 169) |

## Highlights — must know

### Formal definitions (pp. 152–153, 157)

```
Relation schema:   R(A1, A2, ..., An)          degree (arity) = n
Domain of Ai:      dom(Ai)
Relation state:    r(R) = {t1, t2, ..., tm}     each ti is an n-tuple
Tuple:             t = <v1, v2, ..., vn>        vi ∈ dom(Ai) or vi = NULL
As a set:          r(R) ⊆ dom(A1) × dom(A2) × ... × dom(An)
Max # tuples:      |dom(A1)| × |dom(A2)| × ... × |dom(An)|
Component value:   t[Ai]  =  t.Ai  =  t[i]      (= vi)
Subtuple:          t[Au, Aw, ..., Az]  =  t.(Au, Aw, ..., Az)
Qualified name:    R.A        e.g. STUDENT.Name
```

Alternative (unordered) definition (p. 154):

```
R = {A1, A2, ..., An}                       a SET of attributes
D = dom(A1) ∪ dom(A2) ∪ ... ∪ dom(An)
each tuple t : R -> D   with t[Ai] ∈ dom(Ai)
t = < (Name, Dick Davidson), (Ssn, 422-11-2320), ... >   set of (attribute, value) pairs
```

### Characteristics of relations (pp. 154–156)

| Characteristic | Rule |
|---|---|
| Ordering of tuples | None. A relation is a set, and any display or file order is outside the definition |
| Ordering of values in a tuple | Significant in the main (ordered-list) definition. Not significant in the set-of-pairs definition, as long as each attribute stays paired with its value |
| Values | Atomic only: the flat model, under the first normal form assumption. Multivalued attributes go into separate relations, and composite attributes are split into their simple components |
| NULL | Means unknown, exists but not available, or not applicable. NULL = NULL comparisons are ambiguous. Avoid NULLs where possible |
| Duplicates | Not allowed. All tuples are distinct (an inherent constraint) |
| Interpretation | The schema is an assertion or predicate, and each tuple is a fact. The closed world assumption applies |

### Key hierarchy (pp. 158–160)

```
all attributes of R  (default superkey)
        ⊇
superkey  SK  : uniqueness            t1[SK] ≠ t2[SK]
        ⊇
key  K        : uniqueness + minimality (no attribute can be removed)
   = candidate key (if several keys exist)
        ├── primary key  (one chosen, underlined, must not be NULL)
        └── unique keys  (the remaining candidate keys)
```

- Every key is a superkey, but not every superkey is a key. In STUDENT, {Ssn} is a key and {Ssn, Name, Age} is only a superkey (p. 159).
- A key is time-invariant and follows from what the attributes mean, not from the current data (p. 159).

### Three main constraint categories (pp. 157–158)

| Category | Also called | Where expressed | Examples |
|---|---|---|---|
| Inherent model-based | Implicit | Built into the model | No duplicate tuples, atomic values |
| Schema-based | Explicit | DDL (CREATE TABLE) | Domain, key, NOT NULL, entity integrity, referential integrity |
| Application-based | Semantic constraints, business rules | Application programs, or SQL assertions and triggers | Salary ≤ supervisor's salary; at most 56 hours per week |

### Entity and referential integrity, exact rules (p. 163)

- Entity integrity: no primary key value can be NULL. With a composite primary key, no part of it may be NULL (see the Insert rule on p. 166).
- Referential integrity: FK in R1 references R2 if
  1. dom(FK) = dom(PK of R2), and
  2. for every t1 in r1(R1), either t1[FK] = t2[PK] for some t2 in r2(R2), or t1[FK] is NULL.
- An FK may reference its own relation, as EMPLOYEE.Super_ssn references EMPLOYEE.Ssn (p. 164).

### COMPANY schema (pp. 160–164)

Primary keys are marked with `*`. The book underlines them, and the underlining is lost in the extracted text.

```
EMPLOYEE(Fname, Minit, Lname, Ssn*, Bdate, Address, Sex, Salary, Super_ssn, Dno)
DEPARTMENT(Dname, Dnumber*, Mgr_ssn, Mgr_start_date)
DEPT_LOCATIONS(Dnumber*, Dlocation*)
PROJECT(Pname, Pnumber*, Plocation, Dnum)
WORKS_ON(Essn*, Pno*, Hours)
DEPENDENT(Essn*, Dependent_name*, Sex, Bdate, Relationship)
```

- The department number is called Dnumber in DEPARTMENT and DEPT_LOCATIONS, Dno in EMPLOYEE, and Dnum in PROJECT (p. 161).
- Ssn and Super_ssn are the same concept in two roles within one relation, so they need distinct names (p. 161).

### Update operations vs constraint violations (pp. 166–169)

| Constraint | Insert | Delete | Update |
|---|---|---|---|
| Domain | Yes: value not in domain or wrong type | No | Yes: the new value must have the correct type and domain |
| Key | Yes: key value already exists | No | Yes, if a key is changed to a value that already exists (PK update = delete + insert) |
| Entity integrity | Yes: any part of the PK is NULL | No | Yes, if a PK attribute is changed (PK update = delete + insert) |
| Referential integrity | Yes: FK refers to a tuple that does not exist | Yes, and this is the only constraint Delete can violate: the deleted tuple is still referenced | Yes: a new FK value has no match, or a changed PK is still referenced |

Options for handling violations:

| Option | Meaning | Typical use |
|---|---|---|
| Reject (restrict) | Refuse the operation and ideally give a reason | Default for Insert. The "restrict" option for Delete and Update |
| Correct the cause | Ask for a valid value, or insert the missing referenced tuple first (this may cascade further) | Possible for Insert but rarely used there |
| Cascade | Propagate the deletion (or change) to the referencing tuples | Delete and Update, for example WORKS_ON and DEPENDENT rows of a deleted employee |
| Set null | Set the referencing FK values to NULL | Not allowed if the FK is part of a PK, because of entity integrity |
| Set default | Point the referencing FK to another valid default tuple | Delete and Update |

The options can be combined, and the DDL lets you choose them separately for Delete and Update (pp. 168–169).

## Illustrations

A relation drawn as a table (after Figure 5.1, p. 153):

```
 Relation name                         Attributes (schema: STUDENT(Name, Ssn, ..., Gpa))
      |        +----------------+-------------+---------------+----------------------+---------------+-----+------+
      v        | Name           | Ssn         | Home_phone    | Address              | Office_phone  | Age | Gpa  |
   STUDENT     +================+=============+===============+======================+===============+=====+======+
             / | Benjamin Bayer | 305-61-2435 | (817)373-1616 | 2918 Bluebonnet Lane | NULL          | 19  | 3.21 |
            |  | Chung-cha Kim  | 381-62-1245 | (817)375-4409 | 125 Kirby Road       | NULL          | 18  | 2.89 |
   Tuples --+  | Dick Davidson  | 422-11-2320 | NULL          | 3452 Elgin Road      | (817)749-1253 | 25  | 3.53 |
            |  | Rohan Panchal  | 489-22-1100 | (817)376-9821 | 265 Lark Lane        | (817)749-6492 | 28  | 3.93 |
             \ | Barbara Benson | 533-69-1238 | (817)839-8461 | 7384 Fontana Lane    | NULL          | 19  | 3.25 |
               +----------------+-------------+---------------+----------------------+---------------+-----+------+
   degree = 7 (attributes)          the relation state holds 5 tuples (row order has no meaning)
```

COMPANY schema with referential integrity arcs (after Figure 5.7, p. 164). `*` marks the primary key, and each arrow runs from a foreign key to the primary key it references:

```
 EMPLOYEE(Fname, Minit, Lname, Ssn*, Bdate, Address, Sex, Salary, Super_ssn, Dno)
                                ^                                    |       |
                                +-------- Super_ssn (self) ----------+       |
                                ^                                            |
 DEPARTMENT(Dname, Dnumber*, Mgr_ssn, Mgr_start_date)                        |
                      ^         |                                            |
                      |         +--> EMPLOYEE.Ssn                            |
                      +<-------------------------------------- Dno ----------+
                      +<-- DEPT_LOCATIONS(Dnumber*, Dlocation*)  .Dnumber
                      +<-- PROJECT(Pname, Pnumber*, Plocation, Dnum)  .Dnum
                                            ^
 WORKS_ON(Essn*, Pno*, Hours)               |
            |      +------------------------+   Pno  --> PROJECT.Pnumber
            +---------------------------------> Essn --> EMPLOYEE.Ssn

 DEPENDENT(Essn*, Dependent_name*, Sex, Bdate, Relationship)
            +---------------------------------> Essn --> EMPLOYEE.Ssn
```

Summary of the arcs:

```
EMPLOYEE.Super_ssn      -> EMPLOYEE.Ssn
EMPLOYEE.Dno            -> DEPARTMENT.Dnumber
DEPARTMENT.Mgr_ssn      -> EMPLOYEE.Ssn
DEPT_LOCATIONS.Dnumber  -> DEPARTMENT.Dnumber
PROJECT.Dnum            -> DEPARTMENT.Dnumber
WORKS_ON.Essn           -> EMPLOYEE.Ssn
WORKS_ON.Pno            -> PROJECT.Pnumber
DEPENDENT.Essn          -> EMPLOYEE.Ssn
```

## Common pitfalls

- Mixing up the two kinds of ordering. Tuples in a relation are never ordered, because a relation is a set. Values within a tuple are ordered under the main definition and unordered only under the alternative set-of-(attribute, value)-pairs definition (p. 154).
- Treating any unique attribute set as a key. A superkey only needs uniqueness, while a key also needs minimality. {Ssn, Name, Age} is a superkey of STUDENT but not a key (p. 159).
- Deciding keys from the current data. Keys come from what the attributes mean and must hold in every valid state. Name is not a key even if all current names happen to be distinct (p. 159).
- Thinking Delete can violate every constraint. Delete can violate only referential integrity. Insert can violate all four. Update can violate domain constraints, and key, entity and referential integrity when PK or FK attributes change (pp. 166–169).
- Forgetting that a foreign key may be NULL, or that set null is not allowed when the FK is part of the primary key (as with WORKS_ON.Essn), because that would violate entity integrity (pp. 163, 168).
- Assuming that two NULLs are equal. Two NULL addresses do not mean the same address (p. 156).

## Self-check

1. Write the set-theoretic definition of a relation state r(R), and state the maximum number of tuples it can contain.
2. Name the two properties a key must satisfy, and say which one a superkey lacks.
3. STUDENT has key {Ssn}. Is {Ssn, Gpa} a key, a superkey, both, or neither?
4. State the two conditions for FK in R1 to be a foreign key referencing R2.
5. Which constraint types can a Delete violate? Which can an Insert violate?
6. Why does inserting an EMPLOYEE with Dno = 7 into the Figure 5.6 state fail, and how could the DBMS correct it?
7. Give one example each of a semantic (state) constraint and a transition constraint from the chapter.
8. What are the three possible meanings of NULL?

<details><summary>Answers</summary>

1. r(R) ⊆ dom(A1) × dom(A2) × … × dom(An). It can contain at most |dom(A1)| × … × |dom(An)| tuples, assuming finite domains (p. 153).
2. Uniqueness and minimality. A superkey is unique but need not be minimal (p. 159).
3. A superkey only. It contains the key {Ssn}, so it is unique, but Gpa can be removed and the set is still a superkey (p. 159).
4. (1) The FK attributes have the same domain(s) as the PK of R2. (2) Every FK value either equals the PK value of some existing tuple in r2(R2) or is NULL (p. 163).
5. Delete: only referential integrity. Insert: domain, key, entity integrity and referential integrity (pp. 166–167).
6. No DEPARTMENT tuple has Dnumber = 7, so referential integrity is violated. The DBMS could ask the user to change Dno to a valid value or NULL, or to insert department 7 first. That insert could itself fail if its Mgr_ssn does not exist in EMPLOYEE (pp. 166–167).
7. Semantic state constraint: an employee's salary must not exceed the supervisor's salary, or at most 56 hours per week across all projects. Transition constraint: an employee's salary can only increase (p. 165).
8. The value is unknown, it exists but is not available, or the attribute does not apply to this tuple (value undefined) (p. 155).

</details>
