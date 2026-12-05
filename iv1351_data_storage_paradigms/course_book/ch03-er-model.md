# Chapter 3 — Data Modeling Using the Entity–Relationship (ER) Model

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 2: Conceptual Data Modeling and Database Design · pp. 59–106
> **IV1351 relevance:** Core for conceptual modelling (Project 1 / Seminar 1 conceptual model); cardinality ratios appear in Quiz 1.

## At a glance

- Conceptual design turns the users' data requirements into a **conceptual schema** written in a high-level, DBMS-independent data model. The chapter uses the **entity–relationship (ER) model** and its diagram notation, the **ER diagram** (pp. 59, 62).
- The ER model describes data as **entities** (with **attributes**) and **relationships** among entities. It also captures constraints: **keys**, **value sets**, and the **structural constraints** on relationships, which are cardinality ratio and participation (pp. 63, 76–78).
- **Weak entity types** have no key of their own. They are identified through an **owner** entity type, an **identifying relationship** and a **partial key** (p. 79).
- Design is **iterative refinement**. Attributes that refer to other entity types are turned into relationships, and attributes or entity types may be promoted or demoted (pp. 80, 82–84).
- The COMPANY database is the running example and is used throughout the book. There is also a UNIVERSITY example, plus a comparison with **UML class diagrams** and the alternative **(min, max)** notation (pp. 62–64, 84–88, 92–94).
- **Ternary (n-ary) relationships** carry different information than a set of binary relationships. They need their own constraint notations (pp. 88–92).

## Section by section

### 3.1 Using High-Level Conceptual Data Models for Database Design

- Design phases (Figure 3.1, p. 61):
  1. **Requirements collection and analysis**, which produces data requirements and functional requirements.
  2. **Conceptual design**, which produces the conceptual schema.
  3. **Logical design (data model mapping)**, which produces a schema in the implementation model of a specific DBMS.
  4. **Physical design**, which produces the internal schema.
- Functional requirements are the user-defined operations (transactions), both retrievals and updates. They lead to **functional analysis** and high-level transaction specifications, and then to application program design and transaction implementation (pp. 60–61).
- The conceptual schema is a concise description of entity types, relationships and constraints, with no implementation details. It can be used to talk to nontechnical users and to check that requirements are complete and do not conflict (p. 62).
- High-level user operations can be specified against the conceptual schema to confirm that it meets the functional requirements. If it does not, the schema is modified (p. 62).
- Logical design maps the conceptual schema into an implementation data model, such as the relational (SQL) model. Design tools often automate or semiautomate this step. Physical design specifies storage structures, file organizations, indexes and access paths (p. 62).
- Conceptual design is the first DBMS-independent schema. Logical and physical design are DBMS-specific (Figure 3.1, p. 61).

### 3.2 A Sample Database Application

- **COMPANY** keeps track of employees, departments and projects. The **miniworld** requirements are (p. 63):
  - **Departments:** each has a unique name, a unique number and one employee who manages it, with the manager's start date. A department may have several locations.
  - **Projects:** a department controls projects. Each project has a unique name, a unique number and a single location.
  - **Employees:** for each employee we store name, Social Security number, address, salary, sex and birth date. An employee is assigned to one department but may work on several projects, which are not necessarily controlled by that department. We also store the hours per week the employee works on each project, and the employee's direct supervisor (another employee).
  - **Dependents:** each employee's dependents are tracked for insurance, with first name, sex, birth date and relationship to the employee.
- Figure 3.2 (p. 64) is the resulting ER schema diagram. The chapter builds it up step by step.

### 3.3 Entity Types, Entity Sets, Attributes, and Keys

**3.3.1 Entities and Attributes**

- An **entity** is "a thing or object in the real world with an independent existence". It can be physical (person, car) or conceptual (company, job, course). An entity is described by its **attributes**, and each entity has a value for each attribute (p. 63).
- **Composite vs. simple (atomic):** a composite attribute divides into subparts with independent meanings, e.g. Address → Street_address, City, State, Zip. Composite attributes can form a hierarchy, e.g. Street_address → Number, Street, Apartment_number (Figure 3.4). The value of a composite attribute is the concatenation of its components. Only subdivide if users refer to the components; otherwise use a simple attribute (pp. 65–66).
- **Single-valued vs. multivalued:** a multivalued attribute holds a *set* of values for one entity, e.g. Colors of a car or College_degrees of a person. It may have lower and upper bounds, e.g. one to two colours (p. 66).
- **Stored vs. derived:** Age is derived from the stored Birth_date and today's date. A value can also be derived from related entities, e.g. Number_of_employees of DEPARTMENT by counting employees (p. 66).
- **NULL values** (p. 66):
  - *not applicable*, e.g. Apartment_number for a single-family home;
  - *unknown*, which has two cases: the value exists but is *missing* (Height), or it is *not known whether it exists* (Home_phone).
- **Complex attributes** nest composite and multivalued attributes arbitrarily. Notation: ( ) groups components and { } marks multivalued. Example (Figure 3.5, p. 67): `{Address_phone({Phone(Area_code,Phone_number)}, Address(Street_address(Number,Street,Apartment_number),City,State,Zip))}`.

**3.3.2 Entity Types, Entity Sets, Keys, and Value Sets**

- An **entity type** is a collection of entities that have the same attributes, described by a name and attributes. It is the schema, or **intension**. The **entity set** (entity collection) is all entities of that type in the database at one point in time, the **extension**. Both usually go by the same name, e.g. EMPLOYEE (pp. 67–68).
- Diagram: rectangle = entity type; oval = attribute; double oval = multivalued; component ovals are attached to the composite attribute's oval (p. 68).
- **Key attribute:** its values are distinct for every entity, so it is a **uniqueness constraint**. The constraint must hold for *every* entity set of the type at any point in time, not just the current one, and it comes from the miniworld (p. 68).
- A key made of several attributes is modelled as a **composite attribute** designated as the key. It must be **minimal**, with no superfluous attributes. Keys are drawn **underlined** (p. 68).
- An entity type may have **several keys**. CAR has Vehicle_id and Registration, where Registration(Number, State) is a composite key and neither component is a key on its own. Separately underlined attributes are each a key (Figure 3.7, pp. 68–69).
- The ER model here has **no primary key concept**. The primary key is chosen during mapping to a relational schema (Chapter 9). An entity type with no key is a **weak entity type** (p. 69).
- **Value set (domain):** the set of values that may be assigned to a simple attribute, e.g. Age is an integer from 16 to 70. Value sets are not shown in basic ER diagrams, but data types can be given in UML (pp. 69–70).
- Formally, attribute A of entity set E with value set V is a function **A : E → P(V)**, where P(V) is the power set (p. 70).
  - NULL is the empty set.
  - A single-valued attribute always gives a singleton set.
  - For a composite attribute, V = P(P(V1) × … × P(Vn)).

**3.3.3 Initial Conceptual Design of the COMPANY Database** (Figure 3.8, pp. 70–72)

- The initial design has one entity type per requirement item:
  - DEPARTMENT(Name, Number, {Locations}, Manager, Manager_start_date). Name and Number are separate keys; Locations is the only multivalued attribute.
  - PROJECT(Name, Number, Location, Controlling_department). Name and Number are separate keys.
  - EMPLOYEE(Name(Fname, Minit, Lname), Ssn, Sex, Address, Salary, Birth_date, Department, Supervisor). Name is composite and Address is not, presumably after asking the users.
  - DEPENDENT(Employee, Dependent_name, Sex, Birth_date, Relationship).
- Hours per project is first modelled as a multivalued composite attribute **Works_on(Project, Hours)** of EMPLOYEE. The alternative is Workers(Employee, Hours) of PROJECT. It is later refined into an M:N relationship (pp. 71–72).

### 3.4 Relationship Types, Relationship Sets, Roles, and Structural Constraints

- Whenever an attribute of one entity type *refers to* another entity type, a relationship exists. Examples are Manager, Controlling_department, Supervisor and Department. In the ER model these references should be **relationships, not attributes** (p. 72).

**3.4.1 Relationship Types, Sets, and Instances**

- A **relationship type** R among E1, …, En defines a **relationship set** of **relationship instances** ri = (e1, …, en), with each ej in Ej. So R is a mathematical relation, a subset of E1 × E2 × … × En. The entity types (and entities) **participate** in R (p. 72).
- Each instance associates **exactly one entity from each participating type**. In WORKS_FOR, e1, e3 and e6 work for d1 (Figure 3.9, p. 73).
- Diagram: a **diamond** with the relationship name, connected by lines to the participating rectangles (p. 73).

**3.4.2 Relationship Degree, Role Names, and Recursive Relationships**

- **Degree** is the number of participating entity types: **binary** = 2, **ternary** = 3. SUPPLY(SUPPLIER, PART, PROJECT) is ternary. Binary relationships are the most common (pp. 73–74).
- **Relationships as attributes:** a binary relationship can be seen as an attribute in either direction. For WORKS_FOR this is Department of EMPLOYEE, or the multivalued Employees of DEPARTMENT. If both are kept, they must be **inverses** of each other. Foreign keys in relational databases are this kind of reference attribute (p. 74).
- A **role name** states the role an entity plays in each instance, e.g. employee/worker vs. department/employer. It is not needed when all participating types are distinct (p. 75).
- A **recursive (self-referencing) relationship** has the same entity type participating more than once in different roles, so role names become **essential**. Example: SUPERVISION, where EMPLOYEE plays the **supervisor** role (1) and the **supervisee** role (2). Each instance connects two *different* employees (Figure 3.11, p. 75).

**3.4.3 Constraints on Binary Relationship Types**

- **Cardinality ratio** is the *maximum* number of relationship instances an entity can participate in. The options are **1:1, 1:N, N:1, M:N** (p. 76).
  - DEPARTMENT:EMPLOYEE in WORKS_FOR is 1:N. A department employs any number of employees, and an employee works for at most one department. N means no maximum, and some notations use *.
  - MANAGES is 1:1 (Figure 3.12). WORKS_ON is M:N (Figure 3.13, p. 77).
  - On the diagram, 1, M and N go on the diamond's edges. This notation can only say "max 1" or "no max" (p. 77).
- **Participation constraint**, also called the **minimum cardinality constraint**, says whether an entity's existence depends on being related through R (pp. 77–78).
  - **Total participation**, also called **existence dependency**: every entity must take part. Every EMPLOYEE must WORK_FOR a department. It is drawn as a **double line**.
  - **Partial participation**: some entities take part, but not necessarily all. Not every EMPLOYEE MANAGES a department. It is drawn as a **single line**.
- Cardinality ratio and participation together are the **structural constraints** of a relationship type (p. 78).

**3.4.4 Attributes of Relationship Types**

- Relationships can have attributes, e.g. Hours of WORKS_ON and Start_date of MANAGES (p. 78).
- **1:1:** a relationship attribute may migrate to *either* participating entity type (p. 78).
- **1:N:** it may migrate *only to the N-side* entity type. For example, Start_date of WORKS_FOR could go on EMPLOYEE (p. 78).
- In both cases the placement is the designer's subjective choice (p. 78).
- **M:N:** an attribute determined by the *combination* of entities **must** be a relationship attribute. Hours of WORKS_ON depends on the employee–project pair (p. 78).

### 3.5 Weak Entity Types

- **Weak entity types** have no key attributes of their own. **Strong (regular)** entity types do (p. 79).
- A weak entity is identified by its relationship to a specific entity of the **identifying (owner) entity type**, combined with some of its own attribute values. The relationship is the **identifying relationship**. Footnotes give the alternative names parent/dominant for the owner and child/subordinate for the weak type (p. 79).
- A weak entity type **always has total participation** (existence dependency) in its identifying relationship. The converse does not hold: DRIVER_LICENSE depends on PERSON but has its own key, License_number, so it is **not** weak (p. 79).
- The **partial key**, also called the **discriminator**, uniquely identifies weak entities that have the *same owner*. For DEPENDENT it is Name, assuming no two dependents of one employee share a first name. In the worst case, the partial key is a composite of all the weak entity's attributes (p. 79).
- Diagram: double rectangle and double diamond; the partial key is underlined with a dashed or dotted line (p. 79).
- A weak entity type can instead be a complex attribute, e.g. multivalued composite Dependents of EMPLOYEE. One criterion is to prefer a weak entity type if it **participates independently in other relationship types** (p. 79).
- Weak entity types can be nested to any number of levels, since an owner may itself be weak. A weak entity type can also have several owners and a higher-degree identifying relationship (p. 79).

### 3.6 Refining the ER Design for the COMPANY Database

- Attributes that represent relationships become relationship types. Constraints come from the requirements. If a constraint is unclear, **ask the users**. The miniworld rules are called **business rules** (p. 80). The six relationship types are listed in the COMPANY table under Highlights below.
- Afterwards, remove the attributes that were refined into relationships: Manager and Manager_start_date (DEPARTMENT), Controlling_department (PROJECT), Department, Supervisor and Works_on (EMPLOYEE), and Employee (DEPENDENT). The goal is **least possible redundancy** in the conceptual schema (p. 80).

### 3.7 ER Diagrams, Naming Conventions, and Design Issues

**3.7.1 Summary of Notation for ER Diagrams**

- ER diagrams show **schemas**, not instances, because schemas change rarely and are smaller (p. 81).
- The notation is summarised in Figure 3.14 (p. 83); see the table under Highlights. Derived attributes use **dotted ovals**, e.g. Number_of_employees (p. 81).
- SUPERVISION is 1:N from supervisor to supervisee. Each supervisee has at most one direct supervisor, and a supervisor supervises zero or more employees (p. 81).

**3.7.2 Proper Naming of Schema Constructs**

- Use **singular** names for entity types (p. 82).
- Conventions (p. 82):
  - entity type and relationship type names in **UPPERCASE**;
  - attribute names with an **initial capital**;
  - role names in **lowercase**.
- Heuristic: in the requirements narrative, **nouns lead to entity types**, **verbs lead to relationship types**, and additional describing nouns lead to attributes (p. 82).
- Name binary relationships so the diagram reads **left to right, top to bottom**. DEPENDENTS_OF reads bottom to top; renaming it HAS_DEPENDENTS would make it read top to bottom (p. 82).

**3.7.3 Design Choices for ER Conceptual Design**

- Design is **iterative refinement**. Typical refinements (pp. 82–84):
  - **Attribute → relationship**, when the attribute references another entity type. Pairs of inverse attributes often become one binary relationship. Afterwards, **remove the attribute** to avoid redundancy.
  - **Attribute → entity type (promotion):** e.g. a Department attribute that appears in STUDENT, INSTRUCTOR and COURSE becomes an entity type DEPARTMENT(Dept_name), related to all three.
  - **Entity type → attribute (demotion):** DEPARTMENT with only Dept_name and related only to STUDENT becomes an attribute of STUDENT.
  - Choosing the relationship degree (Section 3.9). Specialisation and generalisation come in Chapter 4.

**3.7.4 Alternative Notations for ER Diagrams**

- **(min, max)** notation replaces both the cardinality ratio and the single/double lines. Each participation of E in R gets (min, max) with 0 ≤ min ≤ max and max ≥ 1 (p. 84).
- Meaning: each entity e in E participates in **at least min and at most max** instances of R at any time. **min = 0 means partial participation; min > 0 means total participation** (p. 84).
- It is more precise and also works for some higher-degree constraints. It is still not enough for some key constraints on higher-degree relationships (p. 84).
- Figure 3.15 (p. 85) shows COMPANY in (min, max) form with all role names. The book uses Abrial's (1974) placement. UML and other notations put the numbers on the **opposite** sides (footnote 14, p. 84).

### 3.8 Example of Other Notation: UML Class Diagrams

- A **class** corresponds to an entity type, and an **object** to an entity. A class box has three sections: name, attributes and **operations**. ER diagrams have no operations (p. 86).
- Attributes can have a domain written `Attr: Domain`, e.g. `Bdate: Date` or `Sex: {M,F}`. A composite attribute becomes a **structured domain**, e.g. `Name: Name_dom`. A multivalued attribute generally becomes a **separate class** (LOCATION) (p. 86).
- In UML, a relationship type is an **association** and a relationship instance is a **link**. A relationship attribute is a **link attribute**, drawn in a box joined to the association by a dashed line. Association names are optional (p. 87).
- **Multiplicities** use `min..max`, with `*` meaning no maximum. A lone `*` means `0..*` and a lone `1` means `1..1`. They are placed at the **opposite ends** compared with ER (min, max), and so are role names. A recursive relationship is a **reflexive association** (p. 87).
- **Aggregation** (whole–part) has its own symbol, used here for department locations and project location. It has no structural difference from an association, and the choice is subjective. In ER both are just relationships (p. 87).
- Associations are **bidirectional** by default; an arrow marks a **unidirectional** one. Links may also be **ordered**, e.g. by Start_date (p. 87).
- Operations come from the functional requirements; at first, list only their names (p. 87).
- A weak entity becomes a **qualified association/aggregation**. The partial key, Dependent_name, is the **discriminator**, drawn in a box attached to the owner class (p. 88).

### 3.9 Relationship Types of Degree Higher than Two

**3.9.1 Choosing between Binary and Ternary (or Higher-Degree) Relationships**

- A relationship of degree n has **n edges** in the diagram (p. 88).
- SUPPLY(s, j, p) says supplier s supplies part p to project j. Compare three binaries (Figure 3.17(b), p. 89):
  - CAN_SUPPLY(s, p): s *can* supply p;
  - USES(j, p): project j uses p;
  - SUPPLIES(s, j): s supplies *some* part to j.
- Having (s, p), (j, p) and (s, j) does **not** imply (s, j, p) in SUPPLY, because the meaning differs (p. 88).
- The decision rests on semantics. The typical solution is to **include the ternary plus whichever binaries have different meanings that the application needs** (p. 89).
- In tools that allow **only binary relationships**, a ternary is modelled as a **weak entity type** with no partial key and three identifying relationships. Its owners are SUPPLIER, PART and PROJECT together (Figure 3.17(c)). Another option is a regular entity type with a **surrogate key** (Supply_id) plus three N:1 binary relationships (p. 90).
- Example OFFERS(INSTRUCTOR i, SEMESTER s, COURSE c) vs. CAN_TEACH, TAUGHT_DURING and OFFERED_DURING (Figure 3.18, pp. 90–91):
  - (i, s, c) should exist only if (i, s), (s, c) and (i, c) exist, but the reverse does not hold.
  - TAUGHT_DURING and OFFERED_DURING can be inferred from OFFERS, so they are redundant. CAN_TEACH cannot be inferred.
  - If CAN_TEACH were **1:1**, OFFERS *could* be inferred from the three binaries and left out.
- A weak entity can have an **n-ary identifying relationship** with several owners. INTERVIEW is owned by CANDIDATE and COMPANY through the ternary CCI, with partial key Dept_date (Department, Date), and INTERVIEW RESULTS_IN JOB_OFFER (Figure 3.19, p. 91).

**3.9.2 Constraints on Ternary (or Higher-Degree) Relationships**

- Two notations exist, and they specify **different** constraints. Use both for a full specification (p. 91).
- **1/M/N on each arc:** if each (project, part) pair has only one supplier, put 1 on SUPPLIER and M, N on PROJECT and PART. Then (j, p) is a **key** of the relationship set. Participations marked 1 need not be part of the key. If all are M/N, the key is all three participants (p. 92).
- **(min, max) on each arc** limits how many instances each entity participates in. For n > 2 it **does not determine the key**; for binary relationships it can (p. 92).

### 3.10 Another Example: A UNIVERSITY Database

- Requirements (pp. 92–93):
  - **COLLEGE**(CName, COffice, CPhone), with a faculty member as dean. A college administers departments.
  - **DEPT**(DName, DCode, DOffice, DPhone), with a chair and the chair's CStartDate. A department offers courses.
  - **COURSE**(CoName, CCode, Level, Credits, CDesc).
  - **INSTRUCTOR**(Id, IName, IOffice, IPhone, Rank). Each instructor works for one primary department.
  - **STUDENT**(SName(FName, MName, LName), Sid, Addr, Phone, Major, DoB). Each student is assigned to one primary department.
  - **SECTION**(SecId, SecNo, Sem, Year, CRoom(Bldg, RoomNo), DaysTime). Each section belongs to one course and one instructor.
  - Students take sections (M:N), and a Grade is recorded when available. **A section must have at least five students.**
- Figure 3.20 (p. 94) uses (min, max) notation. Its relationships are DEAN, CHAIR, ADMINS, EMPLOYS, HAS, OFFERS, TEACHES, SECS and TAKES (with Grade, and SECTION at (5,N)).
- Only SecId is underlined. Miniworld rules make other combinations unique too (p. 93):
  - (SecNo, Sem, Year, CCode);
  - (Sem, Year, CRoom, DaysTime);
  - (Sem, Year, DaysTime, instructor Id), unless combined sections are allowed.

### 3.11 Summary

- The summary recaps (pp. 94–95):
  - attribute kinds: simple/atomic, composite, multivalued, stored/derived, NULLs and complex nesting;
  - schema-level ("intension") concepts: entity types and sets, keys, value sets, relationship types and sets, and roles;
  - two ways to give structural constraints: cardinality ratio plus participation, or (min, max);
  - weak entities, owners, identifying relationships and partial keys;
  - UML, n-ary relationships and the two examples.
- More complex applications, such as engineering design, medical systems and telecommunications, need extra concepts, covered by EER (Chapter 4/8) and Chapter 26 (p. 95).

## Key terms

| Term | Meaning |
|---|---|
| Entity | Real-world thing or object with an independent existence, physical or conceptual (p. 63) |
| Attribute | A property describing an entity (or relationship) (p. 63) |
| Simple (atomic) / composite attribute | Indivisible vs. divisible into component attributes with independent meanings; can be hierarchical (p. 65) |
| Single-valued / multivalued attribute | One value vs. a set of values per entity, possibly with bounds (p. 66) |
| Stored / derived attribute | Stored value vs. value computable from other attributes or related entities, e.g. Age from Birth_date (p. 66) |
| NULL | Special value: not applicable, or unknown (missing, or not known whether it exists) (p. 66) |
| Complex attribute | Arbitrary nesting of composite ( ) and multivalued { } attributes (pp. 66–67) |
| Entity type | Set of entities with the same attributes; the schema (intension) (pp. 67–68) |
| Entity set (collection) | All entities of a type in the database at a point in time; the extension (p. 68) |
| Key attribute | Attribute (possibly composite, minimal) whose values are distinct for every entity; a uniqueness constraint on every possible entity set (p. 68) |
| Value set (domain) | Set of values that can be assigned to a simple attribute; A : E → P(V) (pp. 69–70) |
| Relationship type / set / instance | Schema of associations among n entity types / current set of associations / one tuple (e1, …, en) with exactly one entity per type (p. 72) |
| Degree | Number of participating entity types: binary (2), ternary (3) (p. 73) |
| Role name | The role an entity plays in each relationship instance (p. 75) |
| Recursive (self-referencing) relationship | Same entity type participates more than once in different roles, e.g. SUPERVISION (p. 75) |
| Cardinality ratio | Max number of relationship instances an entity can participate in: 1:1, 1:N, N:1, M:N (p. 76) |
| Participation constraint | Minimum cardinality: total (every entity participates) or partial (p. 77) |
| Existence dependency | Another name for total participation (p. 77) |
| Structural constraints | Cardinality ratio plus participation constraint together (p. 78) |
| Strong (regular) entity type | Entity type that has a key attribute (p. 79) |
| Weak entity type | Entity type with no key of its own; identified via an owner (p. 79) |
| Identifying (owner) entity type | Entity type that identifies the weak entities related to it (p. 79) |
| Identifying relationship | Relationship linking a weak entity type to its owner; total for the weak side (p. 79) |
| Partial key (discriminator) | Attribute(s) identifying weak entities that have the same owner (p. 79) |
| (min, max) notation | Per participation: each entity takes part in at least min and at most max instances; min = 0 is partial, min > 0 is total (p. 84) |
| Business rules | Miniworld rules that determine the constraints (p. 80) |
| Class / object (UML) | Correspond to entity type / entity; a class box also lists operations (p. 86) |
| Association / link / link attribute (UML) | Relationship type / relationship instance / relationship attribute (p. 87) |
| Multiplicity (UML) | min..max constraint, placed at the opposite ends from ER (min, max) (p. 87) |
| Reflexive association / aggregation / qualified association (UML) | Recursive relationship / whole–part relationship / construct that models a weak entity with its discriminator (pp. 87–88) |
| Ternary relationship | Degree-3 relationship, e.g. SUPPLY(SUPPLIER, PROJECT, PART); not generally equivalent to three binaries (p. 88) |

## Highlights — must know

**Definitions to know exactly**

- **Entity type vs. entity set:** the type is the intension (name and attributes), and the set is the extension (current entities). They usually share a name (p. 68).
- **Key:** a uniqueness constraint that must hold for *every* entity set of the type. A composite key must be minimal. There can be several keys, and the ER model has no primary key (pp. 68–69).
- **Relationship set** ⊆ E1 × E2 × … × En. Each instance has exactly one entity from each participating type (p. 72).
- **Cardinality ratio** = the **maximum** number of instances an entity participates in. **Participation** = the **minimum**: total (≥ 1) or partial (≥ 0) (pp. 76–77).

**ER notation (Figure 3.14, p. 83)**

| Concept | Symbol |
|---|---|
| Entity type | Rectangle |
| Weak entity type | Double rectangle |
| Relationship type | Diamond |
| Identifying relationship | Double diamond |
| Attribute | Oval |
| Key attribute | Oval with the name underlined |
| Partial key | Oval with the name underlined dashed/dotted |
| Multivalued attribute | Double oval |
| Composite attribute | Oval with component ovals attached |
| Derived attribute | Dotted (dashed) oval |
| Total participation of E2 in R | Double line between R and E2 |
| Partial participation | Single line |
| Cardinality ratio 1:N for E1:E2 in R | "1" on the E1 edge, "N" on the E2 edge |
| Structural constraint (min, max) of E in R | (min, max) written on the line between E and R |

**Structural constraints, and which side the numbers go on**

- **Cardinality ratio:** WORKS_FOR has N on the EMPLOYEE edge and 1 on the DEPARTMENT edge. Read it as "one department, many employees". The "1" next to DEPARTMENT says how many departments one employee can relate to (p. 81, Figure 3.2).
- **(min, max):** the pair on E's edge describes **E's own** participation. WORKS_FOR has **(1,1) on EMPLOYEE**, meaning each employee works for exactly one department. It has **(4,N) on DEPARTMENT**, meaning each department has at least 4 employees (pp. 84–85, Figure 3.15).
- So (min, max) **reads in the opposite direction** from the 1/N labels. The maximum of 1 sits on the EMPLOYEE side in (min, max) but on the DEPARTMENT side in the cardinality-ratio label. UML multiplicities are placed like the cardinality labels: WORKS_FOR has 4..* at EMPLOYEE and 1..1 at DEPARTMENT (footnote 14, p. 84; p. 87).
- min = 0 means partial participation (single line), and min ≥ 1 means total participation (double line). Only (min, max) can state specific bounds such as 4 or 5 (pp. 77–78, 84).

**Weak entities**

- A weak entity type has no key and gets its identity from owner + identifying relationship + partial key. It always has total participation in the identifying relationship. Total participation alone does **not** make an entity type weak (DRIVER_LICENSE) (p. 79).

**Relationship attributes**

- **1:1:** put the attribute on either entity type. **1:N:** only on the N-side. **M:N:** it must stay on the relationship (p. 78).

**Binary vs. ternary**

- A ternary relationship generally **cannot** be replaced by three binaries. The binaries' instances (s, p), (j, p), (s, j) do not imply (s, j, p) (p. 88).
- Replacement is possible only under extra constraints. In the OFFERS example, it works if CAN_TEACH is 1:1 (p. 91).
- With binary-only tools, use a weak entity type with three identifying relationships, or an entity type with a surrogate key and three N:1 relationships (p. 90).
- For n-ary relationships, the 1/M/N labels determine the key of the relationship set, but (min, max) does not. Use both for full specification (pp. 91–92).

**Naming and design choices**

- Use singular names. Entity and relationship type names are UPPERCASE, attribute names are Capitalized, and role names are lowercase. Nouns become entity types and verbs become relationship types. Diagrams should read left to right and top to bottom (p. 82).
- Refine attributes that reference other entity types into relationships and **remove the attribute**. Promote an attribute shared by many entity types to an entity type; demote a one-attribute entity type used only once to an attribute (pp. 82–84).

**COMPANY schema (pp. 63–64, 80–81, 85)**

| Entity type | Attributes (key **bold**) |
|---|---|
| EMPLOYEE | Name(Fname, Minit, Lname), **Ssn**, Bdate, Sex, Address, Salary |
| DEPARTMENT | **Name**, **Number**, {Locations}, Number_of_employees (derived) |
| PROJECT | **Name**, **Number**, Location |
| DEPENDENT (weak) | Name (partial key), Sex, Birth_date, Relationship |

| Relationship | Entity types | Ratio | Participation | (min, max) in Fig. 3.15 | Attribute |
|---|---|---|---|---|---|
| MANAGES | EMPLOYEE – DEPARTMENT | 1:1 | EMPLOYEE partial, DEPARTMENT total | EMPLOYEE (0,1) manager; DEPARTMENT (1,1) | Start_date |
| WORKS_FOR | DEPARTMENT – EMPLOYEE | 1:N | both total | EMPLOYEE (1,1); DEPARTMENT (4,N) | – |
| CONTROLS | DEPARTMENT – PROJECT | 1:N | DEPARTMENT partial, PROJECT total | DEPARTMENT (0,N); PROJECT (1,1) | – |
| SUPERVISION | EMPLOYEE (supervisor) – EMPLOYEE (supervisee) | 1:N | both partial | supervisor (0,N); supervisee (0,1) | – |
| WORKS_ON | EMPLOYEE – PROJECT | M:N | both total | EMPLOYEE (1,N); PROJECT (1,N) | Hours |
| DEPENDENTS_OF (identifying) | EMPLOYEE – DEPENDENT | 1:N | EMPLOYEE partial, DEPENDENT total | EMPLOYEE (0,N); DEPENDENT (1,1) | – |

## Illustrations

ER notation legend (after Figure 3.14, p. 83):

```text
 +--------+        +========+         /\          //\\
 | ENTITY |        ||WEAK  ||        /R \        //IR\\     (identifying
 +--------+        +========+        \  /        \\  //      relationship)
                                      \/          \\//

  ( Attr )   ( _Key_ )   ( _ _Partial_ _ )   (( Multi ))   ( . Derived . )
  attribute  key (solid   partial key        multivalued   derived
             underline)   (dashed underline) (double oval) (dotted oval)

      ( Address )               E1 ---1---<R>---N--- E2   ratio 1:N for E1:E2
     /    |     \               R ============= E2        total participation of E2
 (City) (State) (Zip)           R ------------- E2        partial participation
  composite attribute           R --(min,max)-- E         (min,max) of E in R
```

Simplified COMPANY ER schema (after Figure 3.2, p. 64). `===` marks total participation and `---` marks partial participation:

```text
                            (Start_date)
                                 |
 +------------+ ---1---------<MANAGES>=========1=== +--------------+
 |  EMPLOYEE  |                                     |  DEPARTMENT  |
 |  _Ssn_     | ===N=======<WORKS_FOR>=========1=== |  _Name_      |
 |  Name(F,M,L)|                                    |  _Number_    |
 +------------+                                     | ((Locations))|
   |  |  |  ||                                      +--------------+
   |  |  |  ||                                            | 1
   |  |  |  ||                                       <CONTROLS>
   |  |  |  ||                                            || N
   |  |  |  ||                                      +--------------+
   |  |  |  ++===M=====<WORKS_ON>===============N== |   PROJECT    |
   |  |  |                 |                        | _Name_ _Number_|
   |  |  |              (Hours)                     +--------------+
   |  |  |
   |  |  +--- supervisor 1 ---<SUPERVISION>
   |  +------ supervisee N -------+          (recursive: EMPLOYEE in two roles)
   |
   +---1---<<DEPENDENTS_OF>>===N=== +===============+
                                    ||  DEPENDENT  ||   weak entity type,
                                    || _ _Name_ _  ||   partial key Name
                                    +===============+
```

Cardinality ratio vs. (min, max) for the same relationship, WORKS_FOR (pp. 73, 76–77, 85):

```text
Instance level (Figure 3.9):        e1 --r1-- d1      every employee -> exactly 1 dept
                                    e3 --r3-- d1      every dept     -> many employees
                                    e6 --r6-- d1
                                    e2 --r2-- d2
                                    e4 --r4-- d2

Cardinality ratio + participation:
   EMPLOYEE ===N===<WORKS_FOR>===1=== DEPARTMENT
            ^ "N" sits next to EMPLOYEE: a department relates to N employees
                                ^ "1" sits next to DEPARTMENT: an employee relates to 1 department

(min, max) (Abrial placement, Figure 3.15):
   EMPLOYEE ---(1,1)---<WORKS_FOR>---(4,N)--- DEPARTMENT
            ^ each EMPLOYEE is in 1..1 instances    ^ each DEPARTMENT is in 4..N instances

UML multiplicities (Figure 3.16) use the cardinality-ratio placement:
   EMPLOYEE 4..* ------ WORKS_FOR ------ 1..1 DEPARTMENT
```

Ternary vs. three binaries (Figure 3.17, p. 89):

```text
 (a) one ternary                        (b) three binaries (NOT equivalent)
 SUPPLIER ---<SUPPLY>--- PROJECT        SUPPLIER -M-<SUPPLIES>-N- PROJECT
                |   (Quantity)              |M                       |M
              PART                      <CAN_SUPPLY>              <USES>
                                            |N                       |N
                                           PART --------------------PART

 (c) binary-only tools: SUPPLY as a weak entity with three identifying relationships
 SUPPLIER -1-<<SS>>=N= [[SUPPLY]] =N=<<SPJ>>-1- PROJECT
                          ||
                        <<SP>>
                          |1
                         PART
```

## Common pitfalls

- **Mixing up which side the numbers go on.** In 1:N labels and UML multiplicities, the number next to an entity type limits how many of *that* type are related to one entity on the other side. In the book's (min, max) notation, the pair next to E describes E's *own* participation. WORKS_FOR shows "1" beside DEPARTMENT but (1,1) beside EMPLOYEE (pp. 84, 87).
- **Keeping both the reference attribute and the relationship.** Once Department, Supervisor, Manager and similar attributes are refined into relationships, they must be removed from the entity types. Otherwise the schema is redundant (pp. 80, 84).
- **Putting an M:N relationship attribute on an entity.** Hours depends on the employee–project *pair*, so it must stay on WORKS_ON. Migration is allowed only for 1:1 (either side) and 1:N (N-side only) (p. 78).
- **Treating every existence-dependent entity type as weak.** Weak means *no key of its own*. DRIVER_LICENSE is existence dependent on PERSON but has License_number, so it is strong (p. 79).
- **Assuming three binaries equal a ternary.** (s, p), (j, p) and (s, j) do not imply (s, j, p). Replace a ternary only when extra constraints make it inferable, as with a 1:1 CAN_TEACH (pp. 88–91).
- **Expecting a primary key in the ER model.** The ER model only marks keys, possibly several. Choosing a primary key belongs to relational mapping (p. 69).

## Self-check

1. What is the difference between an entity type and an entity set?
2. Give the two meanings of NULL and the two sub-cases of the unknown one.
3. In WORKS_FOR, each employee works for exactly one department and each department has at least four employees. Write this in cardinality ratio/participation notation and in (min, max) notation.
4. When can an attribute of a relationship type be moved to one of the participating entity types?
5. What three things identify a DEPENDENT entity, and how is each drawn?
6. Why are role names essential in SUPERVISION but optional in WORKS_FOR?
7. Why can't SUPPLY be replaced by CAN_SUPPLY, USES and SUPPLIES? How do binary-only tools represent it?
8. For a ternary relationship, which constraint notation determines the key of the relationship set?

<details><summary>Answers</summary>

1. The entity type is the schema (intension): a name plus attributes shared by its entities. The entity set is the extension: all entities of that type in the database at a given time (pp. 67–68).
2. NULL can mean *not applicable* or *unknown*. Unknown splits into: the value exists but is missing, or it is not known whether a value exists (p. 66).
3. Cardinality notation: DEPARTMENT:EMPLOYEE is 1:N, with "N" on the EMPLOYEE edge and "1" on the DEPARTMENT edge, and double lines for total participation on both sides. The minimum of 4 cannot be expressed this way. (min, max) notation: (1,1) on the EMPLOYEE side and (4,N) on the DEPARTMENT side (pp. 76–78, 84–85).
4. For 1:1, to either entity type. For 1:N, only to the N-side entity type. Never for an attribute of an M:N relationship that depends on the combination of entities (p. 78).
5. The owner EMPLOYEE (double rectangle on DEPENDENT), the identifying relationship DEPENDENTS_OF (double diamond, with total participation of DEPENDENT), and the partial key Name (dashed/dotted underline) (p. 79).
6. In SUPERVISION, EMPLOYEE participates twice (recursive), so supervisor and supervisee must be told apart. In WORKS_FOR the participating types are distinct, so the type names can serve as roles (p. 75).
7. The meanings differ. "s can supply p", "j uses p" and "s supplies some part to j" do not imply "s supplies p to j" (p. 88). Binary-only tools model SUPPLY as a weak entity type with no partial key and three identifying relationships, or as an entity type with a surrogate key Supply_id and three N:1 relationships (p. 90).
8. The 1/M/N labels on each arc. Participations marked 1 are left out of the key, and if all are M/N the key is all participants. (min, max) does not determine the key for n > 2 (p. 92).

</details>
