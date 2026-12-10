# Chapter 6 — Database Design Using the E-R Model

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Two: Database Design · pp. 241–300
> **IV1351 relevance:** **Supporting.** Project 1 (conceptual and logical model): E-R notation, mapping cardinalities, weak entity sets, specialization, and reduction to relational schemas.
> **Main course book:** Elmasri & Navathe [Ch 3](../course_book/ch03-er-model.md) (ER model), [Ch 4](../course_book/ch04-eer-model.md) (EER: specialization/generalization) and [Ch 9](../course_book/ch09-er-eer-to-relational-mapping.md) (ER/EER-to-relational mapping).

## At a glance

- The chapter covers how to design a schema in the first place. It uses the **entity-relationship (E-R) model** to identify entities and how they relate, then shows how an E-R design becomes a set of **relation schemas** with some constraints. Chapter 7 then judges whether those schemas are good (p. 241).
- **Design phases:** specification of user requirements → **conceptual design** (E-R diagram) with a review against **functional requirements** → **logical design** (map to the relational model) → **physical design** (file organization, indices). Two pitfalls to avoid are **redundancy** and **incompleteness** (pp. 241–244).
- **Basic concepts:** entity sets, relationship sets and attributes. Attributes can be simple or composite, single-valued or multivalued, and stored or derived. An entity set is drawn as a **rectangle split in two**, with the name on top and the attributes listed inside. A relationship set is a **diamond**, and a relationship attribute is an **undivided rectangle** joined by a dashed line (pp. 244–252).
- **Constraints:** mapping cardinalities (one-to-one, one-to-many, many-to-one, many-to-many) are drawn with **arrows (→) toward the "one" side** and plain lines for the "many" side. **Total participation** is a **double line**. **l..h** limits on a line give the minimum and maximum number of relationships for that entity set (pp. 252–256).
- **Keys:** the primary key of a relationship set is built from the participants' primary keys, and the choice depends on the mapping cardinality. A **weak entity set** is identified by its **identifying entity set's** primary key plus its **discriminator**, through an **identifying relationship** (double diamond) (pp. 256–260).
- **Reduction to relational schemas (6.7):** create one schema per entity set and relationship set, then **drop the schema of the identifying relationship** (it is redundant) and **merge many-to-one relationship schemas into the "many" side** (pp. 264–271).
- **Extended E-R (6.8):** specialization, generalization, attribute inheritance, disjoint/overlapping and total/partial constraints, aggregation, and their reduction to schemas. **Design issues (6.9):** common mistakes, entity set vs attribute, entity set vs relationship set, binary vs n-ary (pp. 271–285).
- **Alternative notations (6.10):** Chen-style ovals, crow's foot, IDEF1X and **UML class diagrams**. In UML the l..h constraints sit at **exactly the reverse position** from E-R diagrams. **Other aspects (6.11):** functional requirements, workflow and schema evolution (pp. 285–292).

## Section by section

### Chapter introduction

- So far the schema was taken as given. Now the question is how to design it. The E-R model identifies the entities to represent and how they are related. The design is finally expressed as a relational design with constraints. Chapters 6 and 7 together cover the fundamentals of database design (p. 241).

### 6.1 Overview of the Design Process

- Building a database application involves designing the schema, the programs that access and update the data, and a security scheme. User needs are central. This chapter focuses on the schema (p. 241).

**6.1.1 Design Phases**

- For small applications a designer can choose relations directly. Real applications are too complex, and often no one person understands all the data needs. The designer must talk with users, represent their needs at a high level the users understand, and then translate them into lower levels of design. A **high-level data model** gives a conceptual framework for this (pp. 241–242).
- The phases (pp. 242–243):
  1. **Characterize the data needs** of prospective users, working with domain experts and users. The outcome is a **specification of user requirements**. The chapter uses textual descriptions only.
  2. **Conceptual design.** Choose a data model and translate the requirements into a **conceptual schema**, a detailed overview of the enterprise. The E-R model is typically used. The schema specifies entities, their attributes, relationships and constraints, and usually results in an **E-R diagram**. The designer reviews it to confirm that all requirements are satisfied and not in conflict, removes redundant features, and focuses on data and relationships, not physical storage.
  3. A fully developed conceptual schema also reflects the **functional requirements**: users describe the kinds of operations (transactions) to be performed, such as modifying, searching and deleting data. The designer reviews the schema against them.
  4. **Logical-design phase.** Map the conceptual schema onto the implementation data model of the chosen system, typically the relational model. This usually means mapping the E-R schema into a relation schema.
  5. **Physical-design phase.** Specify physical features such as file organization and index structures (Chapters 13 and 14).
- The **physical schema** can be changed relatively easily after an application is built. Changes to the **logical schema** are harder, since they may affect many queries and updates scattered across application code. So design carefully before building the rest of the application (p. 243).

**6.1.2 Design Alternatives**

- An **entity** is any distinctly identifiable "thing": instructors, students, departments, courses, course offerings. Each offering of a course is a **section**. *teaches* and *takes* are relationships between entities (p. 243).
- Two major pitfalls (pp. 243–244):
  1. **Redundancy.** Storing course id and title with each offering stores the title many times. It is enough to store the course id with each offering and the title once, with the course. A single relation repeating all course information for each section is the relational form of the same problem. The biggest danger is that **copies become inconsistent** when updated without care. Ideally, information appears in exactly one place.
  2. **Incompleteness.** With only course offerings and no course entity, a new course cannot be represented until it is offered. Storing nulls for the section information is unattractive and may be prevented by primary-key constraints.
- Even among good designs there are choices. Is the sale of a product a relationship between customer and product, or an entity related to both? Database design requires "a combination of both science and 'good taste'" (p. 244).

### 6.2 The Entity-Relationship Model

- The E-R model was developed to make database design easier by letting the designer specify an **enterprise schema** that represents the overall logical structure of a database. It uses three basic concepts: **entity sets, relationship sets and attributes**, plus the **E-R diagram** (p. 244).

**6.2.1 Entity Sets**

- An **entity** is a "thing" or "object" in the real world that is distinguishable from all other objects. Some set of its property values must uniquely identify it, e.g. *person_id* 677-89-9011, or *course_id* for courses. Entities may be **concrete** (a person, a book) or **abstract** (a course, a course offering, a flight reservation) (pp. 244–245).
- An **entity set** is a set of entities of the same type that share the same properties, or attributes, e.g. *instructor* and *student* (p. 245).
- The **extension** of an entity set is the actual collection of entities in it. This is like the difference between a relation and a relation instance (p. 245).
- Entity sets **need not be disjoint**: a *person* may be an instructor, a student, both, or neither (p. 245).
- **Attributes** are descriptive properties possessed by each member of an entity set. Each entity has its own value for each attribute. *instructor* has ID, name, dept_name and salary; *course* has course_id, title, dept_name and credits. Example entity: ID 12121, name Wu, dept_name Finance, salary 90000 (p. 245).
- Using a government-issued ID number as identifier is now considered **bad practice** for security and privacy reasons. The enterprise should create its own unique identifiers (p. 245).
- **Diagram:** an entity set is a **rectangle divided into two parts**. The first part (shaded blue in the book) holds the name, and the second lists the attributes. **Primary-key attributes are underlined** (Figure 6.1: *instructor*(ID, name, salary), *student*(ID, name, tot_cred)) (pp. 245–246).

**6.2.2 Relationship Sets**

- A **relationship** is an association among several entities, e.g. *advisor* associating instructor Katz with student Shankar. A **relationship set** is a set of relationships of the same type (p. 246).
- A **relationship instance** represents an association between named real-world entities. Katz (ID 45565) and Shankar (ID 12345) participate in one instance of *advisor* (pp. 246–247). Figure 6.2 shows instructors Crick 76766, Katz 45565, Srinivasan 10101, Kim 98345, Singh 76543, Einstein 22222, and students Tanaka 98988, Shankar 12345, Zhang 00128, Brown 76543, Aoi 76653, Chavez 23121, Peltier 44553 (p. 246).
- **Diagram:** a relationship set is a **diamond** linked by lines to the entity sets (Figure 6.3, binary *advisor*) (p. 247).
- **Formally**, a relationship set is a mathematical relation on n ≥ 2 (possibly nondistinct) entity sets. If E1, E2, …, En are entity sets, R is a subset of {(e1, e2, …, en) | e1 ∈ E1, e2 ∈ E2, …, en ∈ En}, where (e1, …, en) is a relationship instance (p. 247).
- The association between entity sets is **participation**: E1, …, En participate in R (p. 247).
- An entity's function in a relationship is its **role**. Roles are usually implicit, but are necessary in a **recursive relationship set**, where the same entity set participates more than once. *prereq* is modelled by ordered pairs (C1, C2) of courses, where C2 is a prerequisite of C1. Roles are shown by **labelling the lines** between diamond and rectangle: *course_id* and *prereq_id* (Figure 6.4) (pp. 247–248).
- **Descriptive attributes** belong to a relationship, e.g. *grade* on *takes*, or a *for_credit* attribute recording whether the student audits. A relationship attribute is drawn as an **undivided rectangle linked with a dashed line** to the diamond (Figure 6.5) (p. 248).
- Large diagrams may be split across pages. **Relationship sets should be shown in only one location**. Entity sets may be repeated, but their attributes are shown only at the **first occurrence**, to avoid inconsistency (p. 248).
- There may be several relationship sets among the same entity sets, e.g. *takes* and *teaching_assistant* between *student* and *section* (p. 249).
- Because a relationship set is a **set**, a student has at most one *takes* relationship with a given section, so only one grade. To allow several grades, use a **multivalued attribute** *grades* (p. 249).
- The **degree** of a relationship set is the number of participating entity sets. **Binary** = degree 2, **ternary** = degree 3. Most are binary (p. 249).
- **Ternary example:** *proj_guide* relates *instructor*, *student* and *project*. It records that a particular student is guided by a particular instructor on a particular project. A student can have different guides on different projects, which a binary *instructor–student* relationship cannot capture (Figure 6.6) (pp. 249–250).

### 6.3 Complex Attributes

- Each attribute has a **domain** (value set) of permitted values, e.g. *semester* ∈ {Fall, Winter, Spring, Summer} (p. 249).
- Attribute types (pp. 250–251):
  - **Simple vs composite.** Composite attributes can be divided into subparts: *name* into first_name, middle_initial and last_name; *address* into street, city, state and postal_code. They are useful when users sometimes refer to the whole attribute and sometimes to a part. They can form a **hierarchy**: *street* divides into street_number, street_name and apartment_number (Figure 6.7).
  - **Single-valued vs multivalued.** A *phone_number* attribute may hold zero, one or several values per instructor. *dependent_name* is another example.
  - **Derived.** The value can be derived from other related attributes or entities. *students_advised* counts the related student entities. *age* is derived from *date_of_birth* (the **base attribute** or **stored attribute**) and the current date. The value of a derived attribute **is not stored** but computed when required.
- **Notation** (Figure 6.8, p. 252): components of a composite attribute are listed **indented below** it inside the entity rectangle. A multivalued attribute is written **{phone_number}**, and a derived attribute **age ( )** (p. 251).
- **Null** means the entity has no value for the attribute. It may mean **not applicable** (no middle name), or **unknown**. Unknown may be **missing** (the value exists but we do not have it) or **not known** (we do not know whether it exists). A null *name* is assumed missing, since every instructor has a name. A null *apartment_number* could mean any of the three (pp. 251–252).

### 6.4 Mapping Cardinalities

- **Mapping cardinalities** (cardinality ratios) express the number of entities to which another entity can be associated via a relationship set. They are most useful for binary relationship sets (p. 252).
- For a binary R between A and B (pp. 252–253, Figures 6.9 and 6.10):
  - **One-to-one:** an entity in A is associated with at most one entity in B, and an entity in B with at most one in A.
  - **One-to-many:** an entity in A is associated with any number (zero or more) of entities in B; an entity in B with at most one in A.
  - **Many-to-one:** an entity in A is associated with at most one entity in B; an entity in B with any number (zero or more) in A.
  - **Many-to-many:** any number in both directions.
- The right cardinality depends on the real world. If students can be advised jointly, *advisor* is many-to-many. If a student may have only one advisor and an instructor several students, it is one-to-many **from instructor to student** (p. 253).
- **Diagram notation:** a **directed line (→)** or an **undirected line (—)** between the relationship set and the entity set (Figure 6.11, pp. 254–255):
  - **One-to-one:** directed lines to **both** entity sets. An instructor advises at most one student, and a student has at most one advisor.
  - **One-to-many:** a directed line to the **"one" side**. Arrow to *instructor*, plain line to *student*: an instructor may advise many students, a student has at most one advisor.
  - **Many-to-one:** a directed line to the "one" side. Plain line to *instructor*, arrow to *student*: an instructor advises at most one student, a student may have many advisors.
  - **Many-to-many:** undirected lines to both.
- **Participation.** E's participation in R is **total** if every entity in E must participate in at least one relationship in R, and **partial** otherwise. If every student must have an advisor, *student* is total in *advisor*. *instructor* is partial, since an instructor need not advise anyone. Total participation is drawn with a **double line** (Figure 6.12) (p. 255).
- **Cardinality limits l..h.** A line may carry a minimum and maximum cardinality **l..h**, where l is the minimum and h the maximum. Minimum 1 means total participation of that entity set. Maximum 1 means the entity participates in at most one relationship. Maximum ∗ means no limit (pp. 255–256).
- **Figure 6.13:** the line between *advisor* and *student* has **1..1**: each student must have exactly one advisor. The line between *advisor* and *instructor* has **0..∗**: an instructor can have zero or more students. So *advisor* is one-to-many from instructor to student, with total participation of student (p. 256).
- **Warning from the book:** it is easy to read the 0..∗ on the left edge as meaning many-to-one from instructor to student. **That is exactly the reverse of the correct interpretation** (p. 256).
- If both edges have maximum 1, the relationship is one-to-one. 1..∗ on the instructor edge would mean each instructor must advise at least one student. Figure 6.13 is equivalent to a double line from *student* to *advisor* plus an arrow from *advisor* to *instructor* (p. 256).
- **Nonbinary relationship sets:** some many-to-one constraints can be shown, e.g. an arrow to *instructor* on *proj_guide* means a student has at most one guide on a project. **At most one arrow** is permitted out of a nonbinary relationship set, because two or more arrows have two interpretations (Section 6.5.2) (p. 256).

### 6.5 Primary Key

- There must be a way to say how entities within an entity set, and relationships within a relationship set, are distinguished (p. 256).

**6.5.1 Entity Sets**

- Entities are conceptually distinct, but the database must express the differences through attribute values. **No two entities in an entity set may have exactly the same value for all attributes.** Superkey, candidate key and primary key from Section 2.3 apply to entity sets just as to relation schemas (p. 257).

**6.5.2 Relationship Sets**

- Let R involve E1, …, En, and let primary-key(Ei) be the primary-key attributes of Ei (assume for now the names are unique) (p. 257):
  - If R has **no attributes**, primary-key(E1) ∪ primary-key(E2) ∪ ⋯ ∪ primary-key(En) describes an individual relationship.
  - If R has attributes a1, …, am, then primary-key(E1) ∪ ⋯ ∪ primary-key(En) ∪ {a1, …, am} does.
- Clashing names are renamed by combining the entity-set name with the attribute name. If an entity set participates more than once, the **role name** is used instead (p. 257).
- In both cases primary-key(E1) ∪ ⋯ ∪ primary-key(En) is a **superkey** of the relationship set, since each instance is uniquely identified by its participating entities (p. 257).
- **Choice of primary key for a binary relationship set** (p. 258):
  - **Many-to-many:** the union of the primary keys is a minimal superkey and is the primary key. Many-to-many *advisor* has primary key = primary key of instructor ∪ primary key of student.
  - **One-to-many / many-to-one:** the primary key of the **"many" side**. If each student has at most one advisor (many-to-one from student to instructor), the key is the student's primary key. If an instructor can advise only one student, it is the instructor's primary key.
  - **One-to-one:** the primary key of **either** entity set.
- **Nonbinary:** with no cardinality constraints, the superkey above is the only candidate key and becomes the primary key. With constraints it is more complicated (p. 258).
- **Why only one arrow.** Suppose R relates E1, E2, E3, E4 with arrows to E3 and E4. There are two interpretations (p. 258):
  1. A combination from E1, E2 is associated with at most one combination from E3, E4. The primary key is primary-key(E1) ∪ primary-key(E2).
  2. A combination from E1, E2, E3 is associated with at most one E4, and a combination from E1, E2, E4 with at most one E3. Then the keys of E1, E2, E3 form a candidate key, as do the keys of E1, E2, E4.
  Both are used in practice, so the book permits only one arrow, in which case the two interpretations coincide.
- To model a multiple-arrow situation, replace the nonbinary relationship set with an entity set and relate it to the participants with separate relationship sets. A simpler approach is **functional dependencies** (Section 7.4) (p. 259).
- With one arrow, the primary key of R is the union of the primary keys of the participating Ei that **do not have an incoming arrow** from R (p. 259).

**6.5.3 Weak Entity Sets**

- *section* is identified by course id, semester, year and section id. A relationship *sec_course* between *section* and *course* would be **redundant** with the *course_id* attribute of *section*. Dropping *sec_course* makes the relationship implicit in an attribute, which is undesirable. The alternative is to drop *course_id* from *section* and keep sec_id, year and semester. Then section has too few attributes to identify an entity, and *sec_course* supplies the missing course_id (p. 259).
- **Definition.** A **weak entity set** is one whose existence is dependent on another entity set, called its **identifying entity set**. Instead of a primary key of its own, it uses the primary key of the identifying entity plus extra attributes called **discriminator attributes**. An entity set that is not weak is a **strong entity set** (p. 259).
- Every weak entity must be associated with an identifying entity: the weak entity set is **existence dependent** on it, and the identifying entity set **owns** it. The relationship between them is the **identifying relationship** (p. 259).
- The identifying relationship is **many-to-one from the weak entity set** to the identifying entity set, and the weak entity set's participation is **total**. It **should have no descriptive attributes**, since those can go on the weak entity set (pp. 259–260).
- For *section*: identifying entity set *course*, identifying relationship *sec_course*, discriminator {sec_id, year, semester}, primary key **{course_id, sec_id, year, semester}** (p. 260).
- Even if *sec_id* were made globally unique, so that *section* had its own key, a section is still **conceptually dependent on a course**, which a weak entity set makes explicit (p. 260).
- Footnote 2: the relation schema finally created for *section* does contain *course_id*, even though the entity set does not (p. 259).
- **Diagram:** weak entity set = **double rectangle**, discriminator **underlined with a dashed line**, identifying relationship = **double diamond**. Figure 6.14 adds a **double line** from *section* to *sec_course* (total) and an **arrow** from *sec_course* to *course* (each section has one course) (p. 260).
- A weak entity set can take part in other relationships too, e.g. *section* with *time_slot*. It can itself be the **owner** of another weak entity set. It can have **more than one identifying entity set**, in which case its primary key is the union of their primary keys plus its discriminator (pp. 260–261).

### 6.6 Removing Redundant Attributes in Entity Sets

- First choose entity sets, then attributes, then relationship sets. Relationship sets may make some attributes **redundant**, and these must be removed (p. 261).
- *instructor*(ID, name, dept_name, salary) and *department*(dept_name, building, budget) related by *inst_dept*: dept_name is the primary key of *department*, so it is **redundant in instructor** and is removed. When schemas are generated, dept_name **is added back** to the *instructor* relation, but only if each instructor has at most one department. Otherwise a separate *inst_dept* relation records it. Modelling it as a relationship makes the connection explicit and avoids a premature "one department per instructor" assumption. *student* likewise loses dept_name because of *stud_dept* (p. 261).
- *section* with time_slot_id and *time_slot*(time_slot_id, {(day, start_time, end_time)}) related by *sec_time_slot*: time_slot_id is removed from *section*. With *classroom*(building, room_number, capacity) and *sec_class*, {building, room_number} is redundant in *section* (p. 262).
- Footnote 3: the relation for *time_slot* has a primary key that includes day and start_time, but they are not part of the entity set's key. Footnote 4: the composite could be named, e.g. *meeting* (p. 262).
- **Final university entity sets** (primary keys underlined in the book) (p. 262): classroom(building, room_number, capacity); department(dept_name, building, budget); course(course_id, title, credits); instructor(ID, name, salary); section(course_id, sec_id, semester, year); student(ID, name, tot_cred); time_slot(time_slot_id, {(day, start_time, end_time)}). (The printed list still shows course_id in section, while Figure 6.15 has section as a weak entity set without it.)
- **Relationship sets** (pp. 262–263): inst_dept, stud_dept, teaches, takes (with *grade*), course_dept, sec_course, sec_class, sec_time_slot, advisor, prereq.
- None of the entity sets has an attribute made redundant by a relationship set. The design captures all information in Figure 2.9 except constraints, with several attributes replaced by relationships (p. 263).
- **Constraints in Figure 6.15** (p. 263): double line *instructor*–*inst_dept* plus an arrow to *department* (exactly one department per instructor); the same for *course*–*course_dept* and *student*–*stud_dept*; *takes* has *grade*; each student has **at most one advisor**; *section* is weak with discriminator sec_id, semester, year, identified through *sec_course* by *course*. (The extracted text repeats the *course_dept*/*stud_dept* paragraph twice.)

### 6.7 Reducing E-R Diagrams to Relational Schemas

- Both models are abstract logical representations, so an E-R design converts to a relational design. **For each entity set and each relationship set there is a unique relation schema** with the same name (p. 264).

**6.7.1 Representation of Strong Entity Sets**

- A strong entity set E with simple attributes a1, …, an becomes schema E with n attributes. Each tuple is one entity. **The entity set's primary key is the schema's primary key** (p. 265).
- *student*(ID, name, tot_cred). Figure 6.16 lists classroom, department, course, instructor and student. instructor, student and course **lack dept_name** compared with earlier chapters, which is revisited in 6.7.6 (p. 265).

**6.7.2 Representation of Strong Entity Sets with Complex Attributes**

- **Composite:** create one attribute per component and **no attribute for the composite itself**. name → first_name, middle_initial, last_name; address → street (→ street_number, street_name, apt_number), city, state, postal_code (pp. 265–266).
- **Derived attributes are not explicitly represented** in the relational model. They can be stored procedures, functions or methods in other data models (p. 266).
- Figure 6.8's instructor without the multivalued attribute (p. 266):
  instructor(ID, first_name, middle_initial, last_name, street_number, street_name, apt_number, city, state, postal_code, date_of_birth).
- **Multivalued attribute M:** create a schema R with an attribute A for M plus the primary-key attributes of the entity set or relationship set that M belongs to. *instructor_phone*(ID, phone_number). Instructor 22222 with phones 555-1234 and 555-4321 gives tuples (22222, 555-1234) and (22222, 555-4321). The **primary key is all attributes** of the new schema. Add a **foreign key** from the entity's key attributes (ID) to the entity relation (*instructor*) (p. 266).
- **Special case:** an entity set with only a primary key B and one multivalued attribute M would give a one-attribute schema (B). It can be **dropped**, keeping only the schema (B, A). *time_slot* becomes **time_slot(time_slot_id, day, start_time, end_time)**. end_time is left out of the primary key, because two meetings cannot start at the same time on the same day but end at different times (pp. 266–267).
- The drop simplifies the schema but has a **foreign-key drawback** (6.7.4) (p. 267).

**6.7.3 Representation of Weak Entity Sets**

- Weak entity set A with attributes a1, …, am depends on strong B with primary key b1, …, bn. Schema A has attributes {a1, …, am} ∪ {b1, …, bn} (p. 267).
- The **primary key** is B's primary key plus A's discriminator. Add a **foreign key** b1, …, bn → B so that every weak entity has a corresponding strong entity (p. 267).
- **section(course_id, sec_id, semester, year)**, with course_id → course (pp. 267–268).
- Footnote 5: optionally **on delete cascade**, so that deleting a course deletes its sections. Without it, all sections must be deleted before the course (p. 268).

**6.7.4 Representation of Relationship Sets**

- Let a1, …, am be the union of the participants' primary keys and b1, …, bn the descriptive attributes. Schema R has {a1, …, am} ∪ {b1, …, bn}. The primary key is chosen as in 6.5 (p. 268).
- **advisor:** both keys are named ID, so they are renamed **i_ID** and **s_ID**. Since advisor is many-to-one from student to instructor, the primary key is **s_ID** (p. 268).
- **Foreign keys:** for each Ei in R, a foreign key from the attributes derived from Ei's key to Ei's relation. advisor gets i_ID → instructor and s_ID → student (p. 268).
- *prereq* uses the **role indicators** as attribute names, since both roles refer to *course* (p. 268).
- Figure 6.17 (p. 269): teaches, takes, prereq, advisor, sec_course, sec_time_slot, sec_class, inst_dept, stud_dept, course_dept (listed in Illustrations). As with advisor, sec_course, sec_time_slot, sec_class, inst_dept, stud_dept and course_dept have the key of only one entity set, since they are many-to-one (pp. 268–269).
- Each relation has **two foreign keys**, one to each participant's relation: teaches → instructor, section; takes → student, section. (The book prints "sec course has foreign keys referencing section and classroom". Since sec_course relates section and course, classroom appears to be a slip for course) (p. 269).
- **The time_slot drawback:** the relation named *time_slot* now comes from the multivalued attribute. It may have zero or several tuples per time_slot_id, so **sec_time_slot.time_slot_id cannot reference it** (p. 269).
- The schemas sec_course, sec_time_slot, sec_class, inst_dept, stud_dept and course_dept did not appear in earlier chapters, because they can be eliminated or combined (p. 269).

**6.7.5 Redundancy of Schemas**

- The relationship set linking a weak entity set to its strong entity set is many-to-one with no descriptive attributes, and the weak entity set's primary key includes the strong one's. *sec_course* has (course_id, sec_id, semester, year), and every such combination is also in *section* and vice versa. **The identifying relationship's schema is redundant and is not needed** (pp. 269–270).

**6.7.6 Combination of Schemas**

- For a **many-to-one** AB from A to B, the algorithm gives schemas A, B and AB. If **A's participation is total**, combine A and AB into one schema with the union of their attributes. **The primary key is that of the entity set into whose schema AB was merged** (p. 270).
- Applied to Figure 6.15 (pp. 270–271):
  - inst_dept into instructor → **{ID, name, dept_name, salary}**
  - stud_dept into student → **{ID, name, dept_name, tot_cred}**
  - course_dept into course → **{course_id, title, dept_name, credits}**
  - sec_class into section → {course_id, sec_id, semester, year, building, room_number}
  - sec_time_slot into that → **{course_id, sec_id, semester, year, building, room_number, time_slot_id}**
- **One-to-one:** the relationship schema can be combined with either entity set's schema (p. 271).
- **Partial participation:** combining is still possible using **nulls**. If inst_dept were partial, instructors with no department would have null dept_name (p. 271).
- **Foreign keys after merging:** drop the one referencing the entity set merged into, and move the others to the combined schema. inst_dept's dept_name → department now sits on instructor (p. 271).

### 6.8 Extended E-R Features

- Extensions: **specialization, generalization, higher- and lower-level entity sets, attribute inheritance and aggregation**. The examples use *person*(ID, name, street, city) (p. 271).

**6.8.1 Specialization**

- An entity set may include subgroupings that differ, e.g. with attributes not shared by all. *person* may be an **employee** (extra *salary*) or a **student** (extra *tot_cred*). Designating subgroupings within an entity set is **specialization**. A person may be an employee, a student, both, or neither (pp. 271–272).
- Specialization can be repeated: *student* into **graduate** (+office_number) and **undergraduate** (+residential_college); *employee* into **instructor** (+rank) and **secretary** (+hours_per_week). Secretaries may participate in *secretary_for* with *employee* (p. 272).
- An entity set can be specialized by **more than one distinguishing feature**, e.g. by job and also into **temporary_employee** and **permanent_employee**. An entity may then belong to several specializations, e.g. a temporary employee who is a secretary (p. 272).
- **Diagram:** a **hollow arrowhead** pointing from the specialized entity to the other entity. This is the **ISA** ("is a") relationship. It is also called a **superclass-subclass** relationship (p. 272).
- **Overlapping specialization** (an entity may belong to several specialized sets): **two separate arrows**, as for student and employee under person. **Disjoint specialization** (at most one): **a single arrow**, as for instructor and secretary under employee. Higher- and lower-level entity sets are drawn as ordinary rectangles (p. 272, Figure 6.18).

**6.8.2 Generalization**

- Specialization is **top-down** refinement. Design can also go **bottom-up**, synthesizing several entity sets into a higher-level one based on common features (p. 273).
- The designer might first find instructor(instructor_id, instructor_name, instructor_salary, rank) and secretary(secretary_id, secretary_name, secretary_salary, hours_per_week). The identifier, name and salary are conceptually the same. **Generalization** is a containment relationship between a **higher-level entity set** and one or more **lower-level entity sets**. The shared attributes must get a common name and move to the higher level (p. 273).
- Higher- and lower-level entity sets are also called **superclass** and **subclass**. *person* is the superclass of *employee* and *student* (p. 274).
- Generalization is in practice **a simple inversion of specialization**. Both are used together, and **the diagram does not distinguish them** (p. 274).
- Specialization starts from one entity set and emphasizes differences. If subclasses had exactly the same attributes and relationships as the superclass, there would be no need to specialize. Generalization starts from several entity sets with common attributes and relationship sets, emphasizes similarities, hides differences, and gives **economy of representation** (p. 274).

**6.8.3 Attribute Inheritance**

- The attributes of higher-level entity sets are **inherited** by lower-level ones. *student* = ID, name, street, city + tot_cred; *employee* = ID, name, street, city + salary. Inheritance goes through **all tiers**: instructor and secretary inherit from person and also inherit salary from employee (p. 274).
- **Participation inheritance:** a subclass also inherits participation in its superclass's relationship sets, through all tiers. If *person* participates in *person_dept*, so do student, employee, instructor and secretary (p. 274).
- Either way the outcome is a higher-level entity set with what applies to all, and lower-level entity sets with distinctive features (p. 275).
- In Figure 6.18 each entity set is lower-level in only one ISA relationship: **single inheritance**. If an entity set is lower-level in more than one ISA relationship, it has **multiple inheritance** and the structure is a **lattice** (p. 275).

**6.8.4 Constraints on Specializations**

- **Disjoint vs overlapping** (see 6.8.1) (p. 275).
- **Completeness constraint**: must a higher-level entity belong to at least one lower-level entity set? (p. 275)
  - **Total:** each higher-level entity must belong to a lower-level entity set.
  - **Partial:** some higher-level entities may belong to none.
- **Partial is the default.** Total is shown by writing the keyword **"total"** and drawing a **dashed line** from it to the hollow arrowhead (or to the set of hollow arrowheads for an overlapping specialization) (p. 275).
- *person* → student/employee is total if the university need not represent anyone who is neither (p. 275).
- The two constraints are independent: **partial-overlapping, partial-disjoint, total-overlapping, total-disjoint** (p. 275).
- **Insert/delete consequences:** with a total constraint, an entity inserted into the higher-level set must also be inserted into at least one lower-level set. An entity deleted from the higher-level set must be deleted from all lower-level sets it belongs to (p. 276).

**6.8.5 Aggregation**

- The E-R model **cannot express relationships among relationships** (p. 276).
- Each instructor guiding a student on a project files a monthly evaluation report, modelled as entity *evaluation* (key evaluation_id). One option is a **quaternary** relationship *eval_for* among instructor, student, project and evaluation. A binary student–evaluation link would lose the (project, instructor) combination (Figure 6.19) (p. 276).
- *proj_guide* and *eval_for* should not be merged, because some (instructor, student, project) combinations have no evaluation. But there is redundancy: every combination in *eval_for* must also be in *proj_guide* (pp. 276–277).
- If evaluation were a value, it could be a multivalued composite attribute of *proj_guide*. That fails if an evaluation relates to other entities, e.g. a secretary who processes it for scholarship payments (p. 277).
- **Aggregation** is an abstraction through which **relationships are treated as higher-level entities**. *proj_guide* (with instructor, student, project) becomes a higher-level entity set *proj_guide*, and a **binary** *eval_for* links it to *evaluation* (Figure 6.20, drawn as a box around the relationship and its entity sets) (p. 277).

**6.8.6 Reduction to Relation Schemas**

**6.8.6.1 Representation of Generalization** (pp. 278–279). The example uses only the first tier (employee, student), with ID the primary key of person.

1. **Schema for the higher level plus one per lower level.** Each lower-level schema has its own attributes plus the higher level's primary key:
   person(ID, name, street, city); employee(ID, salary); student(ID, tot_cred).
   The higher-level primary key is the primary key of all of them. Each lower-level relation gets a **foreign key** ID → person.
2. **Only if the generalization is disjoint and complete:** no higher-level schema. Each lower-level schema has its own attributes plus **all** higher-level attributes:
   employee(ID, name, street, city, salary); student(ID, name, street, city, tot_cred). Both have primary key ID.

- **Drawback of method 2:** a relationship set R involving *person* has **no single relation for its foreign key** to reference. A *person* schema with at least the primary key would be needed (pp. 278–279).
- Method 2 on an **overlapping** generalization stores values twice, e.g. street and city for someone who is both employee and student (p. 279).
- Method 2 on a **disjoint but not complete** generalization needs an extra person(ID, name, street, city) for people who are neither, and the foreign-key problem remains. Adding all employees and students to *person* stores name, street and city redundantly. Removing them from student and employee gives **exactly the first method** (p. 279).

**6.8.6.2 Representation of Aggregation** (p. 279)

- The schema for *eval_for* has the primary-key attributes of *evaluation* and of the relationship set *proj_guide*, plus any descriptive attributes of *eval_for*. The relationship and entity sets inside the aggregation are transformed with the usual rules.
- Primary-key and foreign-key rules apply with the aggregation treated as any entity set. **The primary key of the aggregation is the primary key of its defining relationship set.** **No separate relation** is needed for the aggregation; the relation for the defining relationship is used.

### 6.9 Entity-Relationship Design Issues

- Entity set and relationship set are not precise notions, so there are many ways to model the same thing (p. 279).
- This edition has **no separate subsection on placement of relationship attributes**. The related guidance is spread over 6.2.2 (descriptive attributes), 6.5.3 (identifying relationships should have no descriptive attributes) and 6.9.1 (primary-key attributes do not belong on a relationship, and single-valued relationship attributes cannot hold repeating data).

**6.9.1 Common Mistakes in E-R Diagrams** (pp. 280–281)

1. **Using another entity set's primary key as an attribute instead of a relationship.** dept_name as an attribute of *student* (Figure 6.21a) is wrong, even though it appears in the *student* relation schema. Use *stud_dept*. Having both duplicates information.
2. **Putting the participants' primary-key attributes on the relationship set.** student ID and instructor ID should not be attributes of *advisor*; they are implicit. Footnote 6: they do appear in the schema created from *advisor*, but not in the relationship set itself.
3. **A single-valued relationship attribute where a multivalued one is needed.** Adding *assignment* and *marks* to *takes* (the book's figure names the relationship *stud_section*, Figure 6.21b) allows only one assignment per student-section pair, since instances are identified by the participants.
   - Fix 1 (Figure 6.22, panel labelled (c)): make *assignment* a **weak entity set** identified by *section* (via *sec_assign*) and add a relationship *marks_in* between assignment and student, with attribute *marks*.
   - Fix 2 (panel (d)): a **multivalued composite attribute** {assignment_marks} on *takes*, with components assignment and marks.
   - **The weak entity is preferable**, since it can record maximum marks or deadlines. (The text refers to "Figure 6.21c, shown in Figure 6.22a", but the figure panels are labelled (c) and (d).)
- When a diagram is split over pages, show an entity set's attributes only at its first occurrence (p. 281).

**6.9.2 Use of Entity Sets versus Attributes** (pp. 281–282)

- *instructor* with attribute *phone_number* (Figure 6.23a), or an entity set *phone*(phone_number, location) with relationship *inst_phone* (Figure 6.23b). location could be office, home, or "mobile".
- A plain attribute implies **exactly one** phone per instructor. An entity allows zero or several, but a multivalued attribute could too. **The main difference** is that an entity can hold extra information: location, type (mobile, IP phone, plain old phone), or who shares the phone. An entity is more general.
- *name* should stay an attribute; it is hard to argue it is an entity in its own right.
- There are no simple answers. It depends on the real-world enterprise and the semantics of the attribute.

**6.9.3 Use of Entity Sets versus Relationship Sets** (pp. 282–283)

- *takes* could be replaced by an entity set **registration** (a course-registration record) with two relationship sets: **section_reg** (registration–section; the text prints "registration and course") and **student_reg** (registration–student). Each registration relates to exactly one student and one section, so registration has **total participation** (double lines) (Figure 6.24).
- Both are accurate. *takes* is more compact and probably preferable. If the registrar associates other information with a registration record, make it an entity.
- Guideline: **use a relationship set to describe an action that occurs between entities**. This also helps decide whether some attributes should be relationships.

**6.9.4 Binary versus n-ary Relationship Sets** (pp. 283–285)

- Some apparent n-ary relationships are better as several binary ones. A ternary *parent* (child, mother, father) needs a **null** if the father is unknown. Binary *mother* and *father* do not, so they are preferable here.
- **It is always possible to replace an n-ary (n > 2) relationship set by binary ones.** For ternary R on A, B, C: create an entity set E and relationship sets **RA, RB, RC**, each **many-to-one from E** to A, B and C respectively. E has **total participation** in each. R's attributes go to E, and E gets a special **identifying attribute**. For each (ai, bi, ci) in R, create ei and insert (ei, ai) in RA, (ei, bi) in RB, (ei, ci) in RC (Figure 6.25). This generalizes to n-ary.
- So conceptually only binary relationship sets are needed, but this is not always desirable (p. 285):
  - An identifying attribute must be created, which with the extra relationship sets adds complexity and storage.
  - An n-ary relationship set shows more clearly that several entities take part in one relationship.
  - Constraints may not translate. "R is many-to-one from A, B to C" (each A, B pair has at most one C) **cannot be expressed** with cardinality constraints on RA, RB, RC.
- *proj_guide* cannot be split into instructor–project and instructor–student binaries. That would record that Katz works on projects A and B with Shankar and Zhang, but not that Katz works on A with Shankar and on B with Zhang, and **not** on A with Zhang or B with Shankar. Splitting via a new entity set is possible but not natural (p. 285).

### 6.10 Alternative Notations for Modeling Data

- A diagram eases communication between data-modelling experts and domain experts. **E-R diagrams and UML class diagrams** are the most widely used. **There is no universal standard for E-R notation**. Figure 6.26 summarizes the book's own symbols (p. 285).

**6.10.1 Alternative E-R Notations** (pp. 285–288, Figure 6.27)

- **Attributes as ovals** connected to the entity box, with primary-key attributes underlined. Relationship attributes are ovals connected to the diamond.
- **Labels on edges:** ∗ and 1 on the edges out of the relationship show many-to-many (∗, ∗), one-to-one (1, 1) and many-to-one (∗ on E1, 1 on E2). One-to-many is symmetric and not shown.
- **Crow's-foot notation:** relationship sets are **lines between entity sets, without diamonds**, so **only binary** relationships can be modelled. Crow's feet on both ends mean many-to-many. Crow's feet on just the **E1 side** mean **many-to-one from E1 to E2**. **Total participation** is a **vertical bar**, and **partial** a **circle**. If E1's participation is total, **the bar is placed on the opposite side, adjacent to E2**. Partial participation's circle also goes on the opposite side.
- **Generalization with triangles** instead of hollow arrowheads.
- Up to the 5th edition this book used **ovals** for attributes and triangles for generalization. Ovals for attributes and diamonds for relationships are close to **Chen's** original E-R diagrams, now called **Chen's notation** (p. 288).
- **IDEF1X** (U.S. NIST, 1993) uses crow's foot, with vertical bars for total participation and hollow circles for partial, plus other notation (p. 288).
- The current notation was updated to be **closer to UML class diagrams**. It is more compact for attributes and closer to many E-R tools (p. 288).
- **E-R entity vs relation schema:** attributes in the relational schema that come from relationships, such as dept_name of instructor, are **not shown in the entity set**. Some tools offer both an **entity view** and a **relational view** (p. 288).

**6.10.2 The Unified Modeling Language UML** (pp. 288–291)

- **UML** is an Object Management Group (OMG) standard for specifying software components. It has **class diagrams** (similar to E-R), **use case diagrams** (user–system interaction), **activity diagrams** (flow of tasks between components) and **implementation diagrams** (software and hardware components and their interconnections).
- UML models **objects**, which have attributes and also **methods**. UML **does not support composite or multivalued attributes**. **Derived attributes are equivalent to methods with no parameters.** Prefixes **+** (public), **−** (private) and **#** (protected) are allowed.
- Relationship sets are **associations** in UML. A binary relationship is a **line** with the name next to it. Role names go on the line next to the entity set. Alternatively, the name and relationship attributes go in a **box connected by a dotted line**, which can then be treated like an aggregation and take part in other relationships.
- **Since UML 1.3**, nonbinary relationships use the **diamond**. Before that they had to be converted to binary ones (6.9.4). Diamonds are allowed for binary ones too, but most designers use lines.
- **Cardinality constraints** use **l..h** as in E-R, but **the positioning is exactly the reverse** of E-R diagrams. In UML, 0..∗ on the E2 side and 0..1 on the E1 side means each E2 entity participates in at most one relationship and each E1 in many: **many-to-one from E2 to E1** (p. 289).
- A single **1** means **1..1** and **∗** means **0..∗**. Generalization notation is basically the same as the book's, including disjoint and overlapping (p. 290).
- **Composition** (line with a small **shaded diamond**): E2 is existence dependent on E1, roughly a weak entity set. UML **aggregation** (small **hollow diamond**) is a variant where E2 is contained in E1 but may exist independently. UML also has notations for interfaces and other OO features (pp. 290–291).

### 6.11 Other Aspects of Database Design

- Schema design is not the only part of database design (p. 291).

**6.11.1 Functional Requirements**

- Enterprises have rules on the functionality to support: updating transactions and queries. Designers must also plan the interfaces. **Authorization** matters: not all users may view all data or run all transactions. It can be enforced at database level or at the level of functions and interfaces (p. 291).

**6.11.2 Data Flow, Workflow**

- Database applications are often part of larger enterprise applications. Example: a **travel-expense report** goes from the employee to the manager, possibly higher managers, and then accounting for payment (p. 291).
- A **workflow** is the combination of data and tasks in such processes. The database may store data about the workflow itself (tasks and routing). Workflows define queries and updates to consider in design, so the business processes must be understood as well as the data (pp. 291–292).

**6.11.3 Schema Evolution**

- Design is not one-time. Changes may be needed at the conceptual, logical or physical level. A good design **anticipates future needs** so the schema needs minimal changes (p. 292).
- Separate **fundamental constraints** (an instructor ID identifies a unique instructor) from those **likely to change** (one department per instructor, which joint appointments would break). Joint appointments can be added as an extra relationship without changing *instructor*, as long as each instructor has one *primary* department. Allowing several primary affiliations would need a larger change (p. 292).
- Design is **human-oriented** in two senses: end users are people, and designers must interact with domain experts (p. 292).

### 6.12 Summary

The chapter's own recap (pp. 292–294):

- Database design mainly means designing the schema. The E-R model is widely used and graphical, and represents the overall logical structure of the database as an enterprise schema.
- An entity is a distinguishable real-world object described by attributes. A relationship associates several entities. Relationship and entity sets are collections of the same type.
- Superkey, candidate key and primary key apply to entity and relationship sets. A relationship set's primary key needs care, since it is made of attributes of related entity sets.
- Mapping cardinalities give the number of entities another entity can be associated with.
- An entity set without enough attributes for a primary key is **weak**; one with a primary key is **strong**.
- The designer chooses among entities, relationships and attributes, and weak entity sets, generalization, specialization or aggregation, weighing a simple compact model against a more precise but complex one.
- An E-R design maps to relation schemas, one per entity set and per relationship set.
- Specialization takes a **subset** of a higher-level set to form a lower-level set. Generalization takes the **union** of two or more disjoint lower-level sets. Attributes are inherited downwards.
- Aggregation treats relationship sets with their entity sets as higher-level entity sets.
- Avoid common mistakes, and choose carefully among entity sets, relationship sets and attributes.
- UML class diagrams are widely used for modelling classes and for general data modelling.

## Key terms

| Term | Meaning |
|---|---|
| Specification of user requirements | Outcome of the initial phase: a characterization of users' data needs (p. 242) |
| Conceptual schema / conceptual design | High-level, detailed overview of the enterprise in the chosen data model, typically an E-R diagram (p. 242) |
| Functional requirements | The kinds of operations (transactions) users will perform on the data (p. 242) |
| Logical design | Mapping the conceptual schema onto the implementation data model, typically relational (p. 242) |
| Physical design | Specifying file organization and index structures (pp. 242–243) |
| Redundancy / incompleteness | The two design pitfalls: repeated information that can become inconsistent / aspects that cannot be modelled (pp. 243–244) |
| Entity | A "thing" or "object" in the real world distinguishable from all other objects (p. 244) |
| Entity set | A set of entities of the same type that share the same properties, or attributes (p. 245) |
| Extension (of an entity set) | The actual collection of entities in the entity set (p. 245) |
| Attribute | Descriptive property possessed by each member of an entity set (p. 245) |
| Relationship | An association among several entities (p. 246) |
| Relationship set | A set of relationships of the same type; formally a subset of {(e1, …, en) \| ei ∈ Ei}, n ≥ 2 (pp. 246–247) |
| Relationship instance | One association (e1, …, en) between real-world entities (pp. 246–247) |
| Participation | The association between the entity sets and the relationship set (p. 247) |
| Role | The function an entity plays in a relationship; needed in recursive relationship sets (p. 247) |
| Recursive relationship set | One in which the same entity set participates more than once, in different roles (p. 247) |
| Descriptive attribute | An attribute of a relationship set, e.g. *grade* on *takes* (p. 248) |
| Degree | Number of entity sets participating in a relationship set; binary = 2, ternary = 3 (p. 249) |
| Domain (value set) | The set of permitted values of an attribute (p. 249) |
| Simple / composite attribute | Not divided / divided into subparts (other attributes), possibly hierarchically (p. 250) |
| Single-valued / multivalued attribute | One value / a set of values per entity, written {phone_number} (pp. 251–252) |
| Derived attribute | Value derived from other attributes or entities, not stored; written age ( ) (pp. 251–252) |
| Base (stored) attribute | The attribute from which a derived one is computed, e.g. date_of_birth (p. 251) |
| Null (not applicable / missing / not known) | No value; value does not exist / exists but unknown / unknown whether it exists (p. 251) |
| Mapping cardinality (cardinality ratio) | Number of entities to which another entity can be associated via a relationship set (p. 252) |
| Total / partial participation | Every entity in E participates in at least one relationship in R / not necessarily (p. 255) |
| l..h | Minimum and maximum cardinality on a line; ∗ = no limit (pp. 255–256) |
| Weak entity set | Entity set whose existence depends on an identifying entity set; identified by that set's primary key plus discriminator (p. 259) |
| Strong entity set | An entity set that is not weak (p. 259) |
| Identifying entity set (owner) | The entity set a weak entity set depends on and is owned by (p. 259) |
| Identifying relationship | Relationship between weak and identifying entity set; many-to-one, total on the weak side, no descriptive attributes (pp. 259–260) |
| Discriminator | Attributes that, with the identifying entity set's key, identify a weak entity; dashed underline (pp. 259–260) |
| Existence dependent | A weak entity set must be associated with an identifying entity (p. 259) |
| Specialization | Designating subgroupings within an entity set (top-down) (p. 272) |
| ISA relationship | The specialization link ("is a"), drawn with a hollow arrowhead (p. 272) |
| Overlapping / disjoint specialization | An entity may belong to several / at most one lower-level entity set (p. 272) |
| Generalization | Containment relationship between a higher-level and lower-level entity sets, found bottom-up (p. 273) |
| Superclass / subclass | Higher-level / lower-level entity set (p. 274) |
| Attribute inheritance | Lower-level entity sets inherit the higher-level attributes, through all tiers (p. 274) |
| Participation inheritance | Lower-level entity sets inherit the superclass's relationship participation (p. 274) |
| Single / multiple inheritance, lattice | Lower-level in one / more than one ISA relationship; the latter forms a lattice (p. 275) |
| Completeness constraint | Total or partial specialization/generalization; partial is the default (p. 275) |
| Aggregation | Abstraction through which relationships are treated as higher-level entities (p. 277) |
| Chen's notation | Ovals for attributes and diamonds for relationships, close to Chen's original E-R diagrams (p. 288) |
| Crow's-foot notation | Binary-only notation with relationship lines, crow's feet for "many", bar for total, circle for partial (p. 287) |
| IDEF1X | NIST 1993 standard using crow's foot notation (p. 288) |
| UML | Unified Modeling Language, an OMG standard; class, use case, activity and implementation diagrams (p. 288) |
| Association (UML) | UML's term for a relationship set (p. 289) |
| Composition / aggregation (UML) | Shaded diamond: existence dependent (≈ weak entity) / hollow diamond: contained but may exist independently (pp. 290–291) |
| Workflow | The combination of data and tasks involved in processes (p. 291) |
| Schema evolution | Changing the schema as organizational needs evolve (p. 292) |

## Highlights — must know

### Diagram symbols (Figure 6.26, pp. 285–286)

| Construct | Symbol in this book |
|---|---|
| Entity set | Rectangle split in two: name on top (shaded), attribute list below |
| Primary-key attribute | Underlined in the attribute list |
| Composite attribute | Components indented under it |
| Multivalued attribute | `{A3}` |
| Derived attribute | `A4 ()` |
| Relationship set | Diamond |
| Relationship attribute | Undivided rectangle, dashed line to the diamond |
| Role | Label on the line between diamond and rectangle |
| Weak entity set | Double rectangle; discriminator underlined with a dashed line |
| Identifying relationship | Double diamond |
| Total participation | Double line between E and R |
| "One" side | Arrow (→) from R to E |
| "Many" side | Plain line |
| Cardinality limits | `l..h` written on the line between R and E |
| ISA | Hollow arrowhead pointing to the higher-level entity set |
| Disjoint | One shared hollow arrowhead |
| Overlapping | Separate hollow arrowheads |
| Total specialization | Keyword "total" with a dashed line to the arrowhead(s) |
| Aggregation | Box around the relationship set and its entity sets |

### Arrows and l..h on *advisor* (pp. 254–256)

| Diagram | Meaning |
|---|---|
| arrow to instructor, arrow to student | One-to-one |
| arrow to instructor, line to student | One-to-many from instructor to student: a student has at most one advisor |
| line to instructor, arrow to student | Many-to-one from instructor to student: an instructor advises at most one student |
| lines to both | Many-to-many |
| double line student—advisor | Every student has at least one advisor |
| `instructor —0..*— advisor —1..1— student` | Each student exactly one advisor; instructor zero or more students. Same as double line at student + arrow to instructor |

How to read it: **the arrow points at the "one" side**. An **l..h label on E's line describes how many relationships each E entity is in**. The 1..1 next to *student* means each student is in exactly one *advisor* relationship. Reading 0..∗ on the instructor edge as "many-to-one from instructor" is **exactly backwards** (p. 256).

### Primary key of a relationship set (pp. 257–259)

| Case | Primary key |
|---|---|
| Superkey in all cases | primary-key(E1) ∪ ⋯ ∪ primary-key(En) (plus attributes a1…am if they are needed to describe a relationship) |
| Many-to-many | Union of both primary keys |
| One-to-many / many-to-one | Primary key of the "many" side |
| One-to-one | Primary key of either side |
| n-ary, no arrows | Union of all primary keys |
| n-ary, one arrow | Union of the primary keys of the Ei **without** an incoming arrow |
| n-ary, ≥ 2 arrows | Not allowed (ambiguous). Use an entity set or functional dependencies |

### Weak entity sets (pp. 259–261)

- Identified by **primary key of the identifying entity set + discriminator**. *section*: {course_id, sec_id, year, semester}, discriminator {sec_id, year, semester}.
- The identifying relationship is **many-to-one toward the owner**, **total** on the weak side, with **no descriptive attributes**.
- It may have several identifying entity sets (key = union of their keys + discriminator), may own other weak entity sets, and may take part in other relationships.
- It can be used even when a global key would exist, to show existence dependence.

### Reduction rules (Section 6.7)

| E-R construct | Relation schema | Primary key | Foreign keys |
|---|---|---|---|
| Strong entity set, simple attributes | E(a1, …, an) | Entity set's PK | — |
| Composite attribute | One attribute per leaf component; none for the composite | — | — |
| Multivalued attribute M of E | New R(PK(E), A) | **All attributes** | PK(E) attributes → E |
| E = only PK B + multivalued M | Drop E's one-attribute schema, keep (B, A) | — | Others can no longer reference B |
| Derived attribute | Not represented | — | — |
| Weak entity set A, owner B | A(a1…am, b1…bn) | PK(B) + discriminator | b1…bn → B (optionally on delete cascade) |
| Relationship set R | R(PK(E1) ∪ … ∪ PK(En), descriptive attributes) | As in 6.5 | One per participant |
| Identifying relationship | **Redundant, dropped** | — | — |
| Many-to-one A→B, A total | Merge R into A | PK(A) | R's FK to B moves to A; FK to A dropped |
| Many-to-one, A partial | Merge possible using nulls | PK(A) | As above |
| One-to-one | Merge into either side | That side's PK | As above |

### Generalization to schemas (pp. 278–279)

| | Method 1 | Method 2 |
|---|---|---|
| Schemas | person(ID, name, street, city), employee(ID, salary), student(ID, tot_cred) | employee(ID, name, street, city, salary), student(ID, name, street, city, tot_cred) |
| Precondition | None | Disjoint **and** complete |
| Foreign keys | Lower-level ID → person | No single relation for a relationship on *person* to reference |
| Problems | — | Overlapping: duplicates street, city. Not complete: needs extra person schema and FK problem remains |

### Aggregation to schemas (p. 279)

eval_for = PK(evaluation) ∪ PK(proj_guide) ∪ descriptive attributes of eval_for. The aggregation's primary key is the defining relationship set's primary key. There is no separate relation for the aggregation.

### Design guidelines from 6.9

- Do not use another entity set's primary key as an attribute. Use a relationship.
- Do not put the participants' primary keys on a relationship set.
- Repeating data on a relationship needs a weak entity set (preferred) or a multivalued composite attribute.
- An entity set instead of an attribute pays off when extra information is kept about the thing.
- A relationship set describes an **action** between entities.
- Any n-ary relationship can be replaced by an entity set E with n many-to-one relationships (total for E) and an identifying attribute. The cost is extra complexity and lost constraints such as "A, B → at most one C".

### The university E-R design (Figure 6.15, pp. 262–264)

| Entity set | Attributes (PK first) | Notes |
|---|---|---|
| department | dept_name, building, budget | strong |
| instructor | ID, name, salary | strong |
| student | ID, name, tot_cred | strong |
| course | course_id, title, credits | strong |
| section | sec_id, semester, year (discriminator) | **weak**, owner course |
| time_slot | time_slot_id, {day, start_time, end_time} | multivalued composite attribute |
| classroom | building, room_number, capacity | strong |

| Relationship set | Relates | Constraints stated in the text |
|---|---|---|
| inst_dept | instructor – department | instructor total, arrow to department |
| stud_dept | student – department | student total, arrow to department |
| course_dept | course – department | course total, arrow to department |
| advisor | student – instructor | each student at most one advisor (arrow to instructor) |
| teaches | instructor – section | many-to-many |
| takes | student – section | many-to-many, attribute grade |
| sec_course | section – course | identifying (double diamond), section total, arrow to course |
| sec_class | section – classroom | many-to-one |
| sec_time_slot | section – time_slot | many-to-one |
| prereq | course – course | roles course_id, prereq_id |

## Illustrations

Notation used below: `_x_` marks an underlined primary-key attribute, `.x.` a dashed-underlined discriminator, `-->` an arrow toward the "one" side, `===` a double line (total participation).

Entity set as a split rectangle (Figure 6.1, p. 246):

```
+--------------+      +--------------+
|  instructor  |      |   student    |    <- name part (shaded in the book)
+--------------+      +--------------+
| _ID_         |      | _ID_         |    <- attribute part, PK underlined
| name         |      | name         |
| salary       |      | tot_cred     |
+--------------+      +--------------+
```

Composite, multivalued and derived attributes (Figure 6.8, p. 252):

```
+-------------------+
|    instructor     |
+-------------------+
| _ID_              |
| name              |
|    first_name     |
|    middle_initial |
|    last_name      |
| address           |
|    street         |
|       street_number
|       street_name |
|       apt_number  |
|    city           |
|    state          |
|    zip            |
| { phone_number }  |   <- multivalued
| date_of_birth     |
| age ( )           |   <- derived
+-------------------+
```

Relationship attribute and roles (Figures 6.4 and 6.5, p. 248):

```
                   +-------+
                   | grade |          (undivided rectangle)
                   +-------+
                       :              (dashed line)
 [student] ---------<takes>--------- [section]


 [course] ---course_id----<prereq>
     |                       |
     +-------prereq_id-------+        (role labels on the lines)
```

Mapping cardinalities on *advisor* (Figure 6.11, p. 254):

```
(a) one-to-one     [instructor] <---- <advisor> ----> [student]
(b) one-to-many    [instructor] <---- <advisor> ----- [student]
(c) many-to-one    [instructor] ----- <advisor> ----> [student]
(d) many-to-many   [instructor] ----- <advisor> ----- [student]
```

Total participation and l..h (Figures 6.12 and 6.13, pp. 255–256):

```
Figure 6.12:   [instructor] ----- <advisor> ===== [student]
               (the double line means every student must have an advisor;
                any arrowheads in the printed figure are not shown here)

Figure 6.13:   [instructor] --0..*-- <advisor> --1..1-- [student]
               each student: exactly 1 advisor;  each instructor: 0 or more students
               equivalent:  [instructor] <---- <advisor> ===== [student]
```

Ternary relationship with one arrow (Figure 6.6 and p. 256):

```
                    [project]
                        |
 [instructor] <---- <proj_guide> ---- [student]

 arrow to instructor: a student has at most one guide on a given project
 at most ONE arrow out of a nonbinary relationship set
```

Weak entity set (Figure 6.14, p. 260):

```
+------------+                     ++============++
|   course   |       //\\          ||  section   ||
+------------+ <--- << sec_course >> ======= ||============||
| _course_id_|       \\//          || .sec_id.   ||
| title      |                     || .semester. ||
| credits    |   double diamond    || .year.     ||
+------------+                     ++============++
                                    double rectangle; discriminator dashed-underlined
 PK of section = {course_id, sec_id, year, semester}
```

University E-R diagram (Figure 6.15, p. 264). The layout follows the figure; the arrows and double lines are only those stated in the text.

```
 [course]==<course_dept>----->[department]<-----<stud_dept>==[student]
    |                          dept_name             |        ID, name, tot_cred
    | course_id, title,        building              |
    | credits                  budget             <advisor>------->[instructor]
    |                             ^                  |   (student side plain)
    |                             |                  |
    |                        <inst_dept>==[instructor]  ID, name, salary
    |                                         |
  <prereq>  roles course_id / prereq_id    <teaches>       <takes>---grade
                                              |               |
 [course] <---<<sec_course>>=====[[section]]--+---------------+
                                  sec_id, semester, year
                                     |                \
                                <sec_class>       <sec_time_slot>
                                     |                  |
                                     v                  v
                               [classroom]          [time_slot]
                               building             time_slot_id
                               room_number          { day, start_time, end_time }
                               capacity
```

(The book draws *course* once; it is repeated here only to keep the ASCII readable. *advisor* has an arrow to *instructor*: each student at most one advisor.)

Schemas derived from the university E-R diagram before and after the clean-up (Figures 6.16 and 6.17, 6.7.5–6.7.6, pp. 265–271):

```
-- from entity sets (Figure 6.16) + weak entity set + multivalued attribute
classroom   (building, room_number, capacity)          PK (building, room_number)
department  (dept_name, building, budget)              PK dept_name
course      (course_id, title, credits)                PK course_id
instructor  (ID, name, salary)                         PK ID
student     (ID, name, tot_cred)                       PK ID
section     (course_id, sec_id, semester, year)        PK all four; course_id -> course
time_slot   (time_slot_id, day, start_time, end_time)  PK (time_slot_id, day, start_time)

-- from relationship sets (Figure 6.17)
teaches       (ID, course_id, sec_id, semester, year)
takes         (ID, course_id, sec_id, semester, year, grade)
prereq        (course_id, prereq_id)
advisor       (s_ID, i_ID)                             PK s_ID
sec_course    (course_id, sec_id, semester, year)      -> redundant, dropped (6.7.5)
sec_time_slot (course_id, sec_id, semester, year, time_slot_id)
sec_class     (course_id, sec_id, semester, year, building, room_number)
inst_dept     (ID, dept_name)
stud_dept     (ID, dept_name)
course_dept   (course_id, dept_name)

-- after combining many-to-one schemas into the "many" side (6.7.6)
instructor (ID, name, dept_name, salary)
student    (ID, name, dept_name, tot_cred)
course     (course_id, title, dept_name, credits)
section    (course_id, sec_id, semester, year, building, room_number, time_slot_id)
```

Specialization and generalization (Figure 6.18, p. 273):

```
                     +-----------+
                     |  person   |
                     +-----------+
                     | _ID_      |
                     | name      |
                     | street    |
                     | city      |
                     +-----------+
                        ^     ^          two separate hollow arrowheads
                        |     |          = OVERLAPPING
              +---------+     +----------+
              |                          |
       +------------+             +-------------+
       |  employee  |             |   student   |
       +------------+             +-------------+
       | salary     |             | tot_credits |
       +------------+             +-------------+
              ^                   one shared hollow arrowhead
              |                   = DISJOINT
        +-----+------+
        |            |
 +------------+ +----------------+
 | instructor | |   secretary    |
 +------------+ +----------------+
 | rank       | | hours_per_week |
 +------------+ +----------------+

 total:  write "total" and draw a dashed line to the arrowhead(s)
```

Aggregation (Figures 6.19 and 6.20, pp. 276–277):

```
 without aggregation (redundant)        with aggregation
                                     +-----------------------------------+
        [project]                    |            [project]              |
            |                        |                |                  |
 [instructor]-<proj_guide>-[student] | [instructor]-<proj_guide>-[student]|
     \      |      /                 +-----------------------------------+
      \     |     /                                   |
       <eval_for>  (quaternary)                   <eval_for>   (binary)
            |                                         |
      [evaluation]                              [evaluation]
```

Ternary relationship replaced by an entity set (Figure 6.25, p. 284):

```
(a)        [A]                      (b)            [A]
            |                                       ^
  [B] ----- R ----- [C]                            RA
                                                    ||
                               [B] <--- RB ===== [E] ===== RC ---> [C]

  E: new entity set with an identifying attribute and R's attributes
  RA, RB, RC: many-to-one from E, total participation of E
  each (ai, bi, ci) in R  ->  ei in E, (ei,ai) in RA, (ei,bi) in RB, (ei,ci) in RC
```

Alternative notations, reconstructed from the prose of p. 287 (Figure 6.27):

```
Chen style:      (A1)   (A2.1) (A2.2)           ovals, PK underlined
                    \       \  /
                     \      (A2)    ((A3))      multivalued
                      \      |     /
                       +-----E----+--(A4)       derived

Labels:          E1 --*-- R --*-- E2            many-to-many
                 E1 --1-- R --1-- E2            one-to-one
                 E1 --*-- R --1-- E2            many-to-one (E1 to E2)

Crow's foot:     E1 >-----------< E2            many-to-many (no diamond, binary only)
                 E1 >------------ E2            many-to-one from E1 to E2
                 E1 o-----------| E2            E1 total (bar next to E2),
                                                E2 partial (circle next to E1)
```

UML vs E-R cardinality position (Figure 6.28, pp. 289–290):

```
E-R:   [E1] --0..*-- <R> --0..1-- [E2]
UML:   [E1] --0..1--  R  --0..*-- [E2]

Both mean: each E2 is in at most one relationship, each E1 in many
           -> many-to-one from E2 to E1
UML: 1 = 1..1, * = 0..*; shaded diamond = composition (weak entity), hollow diamond = aggregation
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 6 | Elmasri & Navathe |
|---|---|---|
| Basic vocabulary | **Entity set** (with its **extension**), **relationship set**. No separate "type" term (pp. 245–246) | [Ch 3](../course_book/ch03-er-model.md) §3.3–3.4: **entity type** (intension) vs **entity set** (extension); **relationship type** vs relationship set |
| Design phases | Requirements → conceptual design (+ functional requirements) → logical design → physical design (§6.1.1) | §3.1, Figure 3.1: requirements collection and analysis → conceptual design → logical design (data model mapping) → physical design, plus functional analysis |
| Attribute notation | Listed **inside** a split rectangle; composite indented, `{multivalued}`, `derived ()`; ovals only as an "alternative" (Chen's notation) | §3.3, Figure 3.14: **ovals**, double oval for multivalued, dashed oval for derived, component ovals for composite (Chen style) |
| Keys | **Primary key** on entity sets in the E-R model; superkey/candidate/primary key apply directly (§6.5.1) | §3.3: ER model has **keys** but **no primary key concept**; the primary key is chosen during mapping (Ch 9) |
| Cardinality ratio | Arrow (→) on the line toward the "one" side, plain line for "many" (§6.4) | §3.4.3: labels **1, N, M** on the diamond's edges; the "1" sits next to the "one" side (e.g. 1 at DEPARTMENT in WORKS_FOR) |
| Participation | Double line = total (§6.4) | Double line = total (§3.4.3), also called existence dependency |
| Min/max limits | **l..h** on the line between R and E: "a line may have an associated minimum and maximum cardinality"; 1..1 on the *student* line means each student has exactly one advisor (pp. 255–256) | §3.7.4: **(min, max)** for each participation of E in R, written on E's line: each entity in E participates in at least min and at most max instances. (1,1) on EMPLOYEE in WORKS_FOR |
| Placement of min/max | Same as Elmasri: the label on E's line describes E's participation. The book warns that 0..∗ on the instructor edge is easily misread as many-to-one from instructor, "exactly the reverse" (p. 256) | Same as Silberschatz (Abrial placement). It reads in the **opposite direction from the 1/N labels** (footnote 14, p. 84) |
| UML multiplicities | Positioning is "exactly the reverse" of E-R diagrams (p. 289) | §3.8: placed at the **opposite ends** compared with ER (min, max) (p. 87) |
| Weak entity | **Discriminator** attributes; identifying entity set; identifying relationship. Defined by **existence dependence**. A section can still be weak even with a global key (pp. 259–260) | §3.5: **partial key** (also called discriminator); **owner** entity type; identifying relationship. Defined by having **no key**; total participation alone does not make a type weak (DRIVER_LICENSE) |
| Weak entity notation | Double rectangle, double diamond, dashed underline | Same: double rectangle, double diamond, dashed/dotted underline |
| Relationship attributes | Undivided rectangle with dashed line; no separate "placement" subsection in this edition | §3.4.3: 1:1 → either side; 1:N → only the N-side; M:N → must stay on the relationship |
| n-ary relationships | Only one arrow allowed out of an n-ary relationship; replacement by entity set + n binary relationships; constraint "A, B → one C" is lost (§6.5.2, §6.9.4) | §3.9: ternary not generally equal to three binaries; 1/M/N labels give the key, (min, max) does not. Use a weak entity or surrogate key with binary-only tools |
| Specialization notation | **Hollow arrowhead** to the superclass; one arrow = disjoint, separate arrows = overlapping; keyword "total" with dashed line (§6.8) | [Ch 4](../course_book/ch04-eer-model.md) §4.3: circle with **d** or **o**, double line from superclass for total, subset symbol on subclass lines |
| Defaults | Partial is the default (p. 275) | Overlapping and partial if no rule is given (§4.5.2) |
| Membership conditions | Not covered | §4.3.1: predicate-, attribute- and user-defined subclasses |
| Union types | Not covered | §4.4: **categories (union types)** |
| Aggregation | E-R construct: a relationship treated as a higher-level entity set, with mapping rule (§6.8.5, §6.8.6.2) | §4.7.4: an abstraction concept; combining objects of a relationship instance into an aggregate is **not explicitly supported** by EER |
| Mapping approach | Create a schema for **every** relationship set, then **drop** identifying-relationship schemas and **merge** many-to-one ones into the "many" side (§6.7.4–6.7.6) | [Ch 9](../course_book/ch09-er-eer-to-relational-mapping.md) §9.1.1 Steps 1–7: FK approach directly (1:1 three approaches, 1:N FK on N-side, M:N relationship relation) |
| Multivalued attribute | New schema; PK = all attributes; FK to the entity. Special case drops the entity's one-attribute schema (time_slot) | Step 6: new relation, PK {A, K} |
| Generalization mapping | Two methods: superclass + subclasses (= Elmasri 8A), or subclasses only when disjoint and complete (= 8B) | Step 8: options **8A–8D**, including single-table options 8C (type attribute) and 8D (Boolean flags) |
| Other notations | Chen, ∗/1 labels, crow's foot, IDEF1X, UML class diagrams and UML composition | §3.7.4 (min, max), §3.8 and §4.6 UML class diagrams; crow's foot is not the focus |

In short, Silberschatz is more compact on mapping and gives the "create everything, then drop and merge" view, which explains *why* the foreign key ends up on the "many" side. Elmasri is more detailed on EER (membership conditions, categories, four mapping options) and on ternary constraints. For Project 1, the key notation point is that the arrow, the "1" label and the (min, max)/l..h label do **not** all sit on the same side. The arrow and the "1" point at the "one" side. The (min, max) or l..h label on E's line describes E's own participation.

## Common pitfalls

- **Reading l..h backwards.** 0..∗ on the instructor line and 1..1 on the student line mean one-to-many from instructor to student, not many-to-one (p. 256).
- **Arrow direction.** The arrow points at the **"one"** side. One-to-many from instructor to student has the arrow to *instructor* (p. 255).
- **UML multiplicities are reversed** compared with E-R l..h (p. 289).
- **Two arrows out of an n-ary relationship are not allowed** in this notation, because they are ambiguous (p. 258).
- **dept_name does not belong in the instructor entity set**, even though it ends up in the instructor relation after merging (pp. 261, 270, 280).
- **Primary keys of participants are not relationship attributes.** They appear in the relationship's schema, not in the relationship set (p. 280).
- **Discriminator is not a key.** It only identifies a weak entity together with the owner's primary key (p. 259).
- **The identifying relationship has no descriptive attributes**, and its schema is redundant (pp. 260, 270).
- **Merging requires many-to-one.** Merge the relationship schema into the "many" side. Total participation avoids nulls, but partial is allowed with nulls (pp. 270–271).
- **Derived attributes are not stored** and do not become columns (pp. 251, 266).
- **Multivalued attribute PK** = all attributes of the new schema. For *time_slot*, the book leaves end_time out because of a known real-world constraint (pp. 266–267).
- **Dropping the time_slot entity schema** means *sec_time_slot.time_slot_id* (or section.time_slot_id) cannot be a foreign key (p. 269).
- **Method 2 for generalization** needs disjoint **and** complete; otherwise redundancy or missing entities, and relationships on the superclass cannot get a foreign key (pp. 278–279).
- **Disjoint vs overlapping is drawn by the number of arrowheads**, not by a letter in a circle as in Elmasri (p. 272).
- **Specialization ≠ only one per entity set.** An entity set can have several coexisting specializations, e.g. job type and temporary/permanent (p. 272).
- **Replacing a ternary by binaries** loses information (Katz/Shankar/Zhang) unless done with a new entity set, and even then some constraints cannot be expressed (p. 285).

## Self-check

1. Name the design phases in order and say what each produces.
2. Draw the four mapping cardinalities for *advisor* with arrows and lines.
3. On *advisor*, the instructor line carries 0..∗ and the student line 1..1. What does this mean, and how else could it be drawn?
4. What is the primary key of *advisor* if it is many-to-many, many-to-one from student to instructor, or one-to-one?
5. Why does the book permit at most one arrow out of a nonbinary relationship set?
6. Define weak entity set, identifying entity set, identifying relationship and discriminator. What is the primary key of *section*?
7. Which schemas are created for the multivalued attribute *phone_number* of *instructor*, and what are its primary and foreign keys?
8. Why is the *sec_course* schema dropped, and when can a relationship schema be merged into an entity schema?
9. Give the two methods for reducing the *person*/*employee*/*student* generalization and the conditions and drawbacks of the second.
10. Why is aggregation needed for *eval_for*, and what is the primary key of the aggregation when mapping?

<details><summary>Answers</summary>

1. Specification of user requirements (from users and domain experts); conceptual design, producing the conceptual schema and usually an E-R diagram, reviewed against functional requirements; logical design, mapping to the implementation model (relational schema); physical design, choosing file organization and indices (pp. 242–243).
2. One-to-one: arrows to both. One-to-many from instructor to student: arrow to instructor, line to student. Many-to-one: line to instructor, arrow to student. Many-to-many: lines to both (Figure 6.11, pp. 254–255).
3. Each student has exactly one advisor, and an instructor has zero or more students. So it is one-to-many from instructor to student with total participation of student. Equivalent drawing: a double line from student to advisor and an arrow from advisor to instructor (p. 256).
4. Many-to-many: union of both primary keys. Many-to-one from student to instructor: the student's primary key (s_ID in the schema). One-to-one: either primary key (p. 258; p. 268).
5. With arrows to E3 and E4 on R(E1, E2, E3, E4), it could mean (E1, E2) determines at most one (E3, E4), giving key PK(E1) ∪ PK(E2). Or it could mean (E1, E2, E3) → one E4 and (E1, E2, E4) → one E3, giving two candidate keys. With one arrow the readings coincide (p. 258).
6. A weak entity set's existence depends on an identifying entity set (its owner). The identifying relationship links them, is many-to-one toward the owner, is total for the weak set, and has no descriptive attributes. The discriminator, with the owner's primary key, identifies a weak entity. section's PK is {course_id, sec_id, year, semester} (pp. 259–260).
7. instructor_phone(ID, phone_number). Its primary key is both attributes, and ID references instructor. Instructor 22222 gives (22222, 555-1234) and (22222, 555-4321) (p. 266).
8. sec_course holds exactly the (course_id, sec_id, semester, year) combinations already in section, so it is redundant (pp. 269–270). A many-to-one AB from A to B is merged into A, with A's primary key, ideally when A's participation is total. With partial participation, nulls are used. One-to-one may merge into either side (pp. 270–271).
9. Method 1: person(ID, name, street, city), employee(ID, salary), student(ID, tot_cred), with ID → person. Method 2 (disjoint and complete only): employee(ID, name, street, city, salary), student(ID, name, street, city, tot_cred). Drawbacks: no single relation for foreign keys from relationships on person; overlapping duplicates street and city; not complete needs an extra person schema (pp. 278–279).
10. E-R cannot express relationships among relationships. A quaternary eval_for duplicates every combination in proj_guide, and the two cannot be merged because some combinations have no evaluation. Aggregation treats proj_guide as an entity set linked to evaluation by a binary eval_for. The aggregation's primary key is the primary key of proj_guide, and no separate relation is created (pp. 276–279).

</details>
