# Chapter 2 — Introduction to the Relational Model

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part One: Relational Languages · pp. 37–63
> **IV1351 relevance:** **Core.** Lecture 2 (Relations) and the relational-algebra half of Quiz 1.
> **Main course book:** Elmasri & Navathe [Ch 5](../course_book/ch05-relational-model-and-constraints.md) (relational model, keys, constraints) and [Ch 8](../course_book/ch08-relational-algebra-and-calculus.md) (relational algebra and calculus).

## At a glance

- The relational model is still the primary data model for commercial data processing. It won that position through simplicity compared with the network and hierarchical models, and has kept it for half a century by absorbing new features: object-relational complex types and stored procedures, XML support, semi-structured data tooling. Its independence from any specific low-level data structure let it survive column-stores and other new storage approaches (p. 37).
- A relational database is a collection of uniquely named tables. The formal vocabulary maps one-to-one onto the informal one: *relation* = table, *tuple* = row, *attribute* = column, and *relation instance* = a relation containing a specific set of rows (p. 39).
- Because a relation is a set, tuple order is irrelevant — Figure 2.1 (sorted) and Figure 2.4 (unsorted) are the same relation. Each attribute has a *domain* of permitted values, and all domains are required to be *atomic* (pp. 39–40).
- Schema versus instance is drawn as a programming-language analogy: a relation is like a variable, a relation schema like a type definition, a relation instance like the value of a variable (p. 41).
- Keys form a chain: superkey (uniqueness) → candidate key (minimal superkey) → primary key (the candidate key the designer picks). A key is a property of the whole relation, not of individual tuples, and it is a constraint on the enterprise being modelled (pp. 43–44).
- Foreign-key constraints are a *special case* of referential-integrity constraints, namely the case where the referenced attributes are the primary key of the referenced relation. Real systems support the special case, not the general one (pp. 45–46).
- Query languages are classified as imperative, functional, or declarative. The relational algebra is functional and is the theoretical basis of SQL; the tuple and domain relational calculi are declarative and are deferred to online Chapter 27 (pp. 47–48).
- The relational algebra chapter covers select σ, project Π, Cartesian product ×, join ⋈θ, union ∪, intersection ∩, set difference −, assignment ←, and rename ρ, plus composition of operations and query equivalence (pp. 48–58).

Notation note: the extracted text mangles Greek letters and subscripts. Throughout this summary, subscripts are written with an underscore and braces — `σ_{dept name = "Physics"}(instructor)` is sigma with the predicate as a subscript. The book writes **project with an uppercase pi, Π**, not lowercase π (p. 49), which is a visible difference from Elmasri & Navathe.

## Section by section

### Chapter introduction

- The relational model remains the primary model for commercial data-processing applications; it attained that position because of its simplicity, which eases the programmer's job compared with the network and hierarchical models (p. 37).
- Additions over its half-century: object-relational features such as complex data types and stored procedures, support for XML data, tools for semi-structured data (p. 37).
- Independence from any specific underlying low-level data structure is what allowed it to persist through new storage approaches, including modern column-stores designed for large-scale data mining (p. 37).
- Forward references given here: Chapter 6 and Chapter 7 for schema design theory, Chapter 15 and Chapter 16 for efficient query processing, Chapter 27 for formal relational languages beyond this chapter's basic coverage (p. 37).

### 2.1 Structure of Relational Databases

- A relational database consists of a collection of tables, each assigned a unique name (p. 37).
- The `instructor` table (Figure 2.1) has four column headers: `ID`, `name`, `dept name`, `salary`. Each row records one instructor. The `course` table (Figure 2.2) has `course id`, `title`, `dept name`, `credits`. Each instructor is identified by `ID`, each course by `course id` (pp. 37–38).
- `prereq` (Figure 2.3) has two columns, `course id` and `prereq id`; each row is a pair of course identifiers such that the second course is a prerequisite for the first (p. 39).
- A row in a table represents a relationship among a set of values, so there is a close correspondence between a table and the mathematical concept of a *relation* — the source of the model's name. Mathematically a *tuple* is a sequence (or list) of values; a relationship between n values is an n-tuple, which corresponds to a row (p. 39).
- Hence: **relation** = table, **tuple** = row, **attribute** = column. The relation `instructor` has four attributes (p. 39).
- **Relation instance** means a specific instance of a relation, containing a specific set of rows. The instance of `instructor` in Figure 2.1 has 12 tuples (p. 39).
- The relations used in the chapter represent part of a university, deliberately simplified; criteria for the appropriateness of relational structures come in Chapter 6 and Chapter 7 (p. 39).
- **Tuple order is irrelevant**, since a relation is a set of tuples. Figure 2.1 (sorted) and Figure 2.4 (unsorted) are the same relation because they contain the same set of tuples. For ease of exposition the book generally shows relations sorted by their first attribute (p. 39).
- For each attribute there is a set of permitted values, the **domain** of that attribute. The domain of `salary` is the set of all possible salary values (p. 39).
- **All domains are required to be atomic.** A domain is atomic if its elements are indivisible units. If `instructor` had a `phone number` attribute storing a *set* of phone numbers, that domain would not be atomic, because an element has subparts (p. 40).
- The important issue is not what the domain is, but how domain elements are used. Even a single stored phone number is being treated as non-atomic if the application splits it into country code, area code and local number. Treated as one indivisible unit, the domain is atomic (p. 40).
- The **null value** is a special value signifying that the value is unknown or does not exist — an instructor may have no phone, or an unlisted one. Nulls cause difficulties on access and update and should be eliminated if at all possible; the book assumes nulls are absent initially and covers their effect on operations in Section 3.6 (p. 40).
- The relatively strict structure of relations yields important practical advantages in storage and processing. It suits well-defined, relatively static applications, and suits less well applications where the types and structure of the data change over time. A modern enterprise needs a good balance between the efficiencies of structured data and the situations where a predetermined structure is limiting (p. 40).

### 2.2 Database Schema

- Distinguish the **database schema**, the logical design of the database, from the **database instance**, a snapshot of the data at a given instant in time (p. 41).
- The programming-language analogy (p. 41):
  - a relation corresponds to a **variable**;
  - a **relation schema** corresponds to a **type definition**;
  - a **relation instance** corresponds to the **value of a variable**.
- A relation schema in general consists of a list of attributes and their corresponding domains. Precise domain definitions wait until SQL in Chapter 3 (p. 41).
- The value of a variable may change with time, and so may the contents of a relation instance as the relation is updated. In contrast, the schema of a relation does not generally change (p. 41).
- The same name, e.g. `instructor`, is often used for both the schema and the instance; where required the book says "the `instructor` schema" or "an instance of the `instructor` relation" (p. 41).
- `department (dept name, building, budget)` is the schema of the relation in Figure 2.5 (p. 41).
- `dept name` appears in both the `instructor` and `department` schemas. This is not coincidence: **common attributes in relation schemas are one way of relating tuples of distinct relations.** To find all instructors who work in the Watson building, look in `department` for departments housed in Watson, then for each such department look in `instructor` (pp. 41–42).
- A course may be offered multiple times, across semesters or even within one, so a relation is needed per individual offering, or **section** (pp. 42):
  `section (course id, sec id, semester, year, building, room number, time slot id)` — instance in Figure 2.6.
- The association between instructors and the sections they teach: `teaches (ID, course id, sec id, semester, year)` — instance in Figure 2.7 (p. 42).
- Besides `instructor`, `department`, `course`, `section`, `prereq` and `teaches`, the text uses (pp. 42–43):
  - `student (ID, name, dept name, tot cred)`
  - `advisor (s id, i id)`
  - `takes (ID, course id, sec id, semester, year, grade)`
  - `classroom (building, room number, capacity)`
  - `time slot (time slot id, day, start time, end time)`

### 2.3 Keys

- There must be a way to distinguish tuples within a relation, expressed in terms of their attributes: no two tuples in a relation are allowed to have exactly the same value for all attributes. Footnote 1 notes that commercial systems relax the requirement that a relation is a set and allow duplicate tuples, discussed further in Chapter 3 (p. 43).
- A **superkey** is a set of one or more attributes that, taken collectively, allow a tuple in the relation to be identified uniquely. `ID` of `instructor` is a superkey; `name` is not, because several instructors might share a name (p. 43).
- Formal statement: let R denote the set of attributes in the schema of relation r. A subset K of R is a superkey for r if consideration is restricted to instances in which no two distinct tuples have the same values on all attributes in K — that is, if t₁ and t₂ are in r and t₁ ≠ t₂, then t₁.K ≠ t₂.K (p. 43).
- A superkey may contain extraneous attributes: `{ID, name}` is a superkey of `instructor`. **If K is a superkey, so is any superset of K.** Minimal superkeys — those no proper subset of which is a superkey — are called **candidate keys** (p. 44).
- Several distinct sets of attributes may serve as candidate keys. If `name` plus `dept name` suffices to distinguish instructors, then both `{ID}` and `{name, dept name}` are candidate keys. `{ID, name}` is *not* a candidate key, since `ID` alone already is one (p. 44).
- The **primary key** is a candidate key chosen by the database designer as the principal means of identifying tuples. A key — primary, candidate or super — is a property of the **entire relation**, not of individual tuples. Any two tuples are prohibited from having the same value on the key attributes at the same time. The designation of a key represents a constraint in the real-world enterprise being modelled, so primary keys are also called **primary key constraints** (p. 44).
- Convention: primary key attributes are listed **before** the other attributes (`dept name` is first in `department`) and are **underlined** (p. 44).
- `classroom (building, room number, capacity)`: the primary key consists of the two attributes `building` and `room number`. Neither alone identifies a classroom; together they do (p. 44).
- `time slot (time slot id, day, start time, end time)`: each section has an associated `time slot id`, and `time slot` says on which days and at what times that id meets. Time slot id `'A'` may meet 8.00 AM–8.50 AM on Mondays, Wednesdays and Fridays. A time slot can have multiple sessions within a single day at different times, so `time slot id` and `day` together do not uniquely identify a tuple; **the primary key is `(time slot id, day, start time)`** (p. 44).
- Primary keys must be chosen with care. A person's name is insufficient. In the United States the social security number would be a candidate key, but non-U.S. residents usually do not have one, so international enterprises must generate their own unique identifiers, or use some unique combination of other attributes (pp. 44–45).
- The primary key should be chosen so its values are never or very rarely changed. An address field should not be part of the primary key, since it is likely to change; social security numbers are guaranteed never to change. Enterprise-generated identifiers generally do not change, **except if two enterprises merge**, in which case the same identifier may have been issued by both and a reallocation may be required (p. 45).
- Figure 2.8 gives the complete university schema with primary-key attributes underlined (p. 45).
- **Foreign-key constraints.** It would make no sense for an `instructor` tuple to have a `dept name` value that does not correspond to a department in `department`. Formally: for any tuple t_a in `instructor` there must be some tuple t_b in `department` whose primary key value `dept name` equals t_a's `dept name` (p. 45).
- Definition: a **foreign-key constraint** from attribute(s) A of relation r₁ to the primary key B of relation r₂ states that on any database instance, the value of A for each tuple in r₁ must also be the value of B for some tuple in r₂. A is a **foreign key** from r₁ referencing r₂; r₁ is the **referencing relation** and r₂ the **referenced relation** (p. 45).
- Examples: `instructor.dept name` is a foreign key referencing `department` (where `dept name` is the primary key); `section.building` and `section.room number` together form a foreign key referencing `classroom` (pp. 45–46).
- **In a foreign-key constraint the referenced attribute(s) must be the primary key of the referenced relation.** The more general **referential-integrity constraint** relaxes that requirement (p. 46).
- Example of the general case: values of `section.time slot id` must exist in `time slot.time slot id`. But `time slot id` is not the primary key of `time slot` — only part of it — so a foreign-key constraint cannot express this. In general, a referential integrity constraint requires that values appearing in specified attributes of any tuple of the referencing relation also appear in specified attributes of at least one tuple of the referenced relation (p. 46).
- **Foreign-key constraints are a special case of referential integrity constraints**, the case where the referenced attributes form the primary key. Database systems today typically support foreign-key constraints but **do not** support referential integrity constraints where the referenced attribute is not a primary key (p. 46).

### 2.4 Schema Diagrams

- A database schema, along with primary key and foreign-key constraints, can be depicted by a **schema diagram**. Figure 2.9 shows the one for the university organization (p. 46).
- Each relation appears as a **box**, with the relation name at the top in blue and the attributes listed inside the box (p. 46).
- Primary-key attributes are shown **underlined**. Foreign-key constraints appear as **arrows from the foreign-key attributes of the referencing relation to the primary key of the referenced relation** (p. 46).
- A **two-headed arrow** indicates a referential integrity constraint that is *not* a foreign-key constraint. In Figure 2.9 the two-headed arrow runs from `section.time slot id` to `time slot.time slot id` (p. 46).
- Footnote 2: the two-headed arrow notation was introduced by the authors and is not supported by any tool as far as they know; the notations for primary and foreign keys, however, are widely used (p. 46).
- Many database systems provide design tools with a graphical user interface for creating schema diagrams. A different diagrammatic representation, the **entity-relationship diagram**, comes in Chapter 6; despite some similarities in appearance the two notations are quite different and should not be confused (p. 46).

### 2.5 Relational Query Languages

- A **query language** is a language in which a user requests information from the database, usually at a level higher than a standard programming language (p. 47).
- Three categories (p. 47):
  - **Imperative**: the user instructs the system to perform a specific sequence of operations; such languages usually have a notion of **state variables** updated during the computation.
  - **Functional**: the computation is expressed as the evaluation of functions that may operate on data in the database or on the results of other functions; functions are **side-effect free** and do not update program state.
  - **Declarative**: the user describes the desired information without giving a sequence of steps or function calls; the information is typically described using some form of mathematical logic, and it is the database system's job to figure out how to obtain it.
- Footnote 3: the term **procedural language** was used in earlier editions for languages based on procedure invocations, which include functional languages; because the term is also widely used for imperative languages, the authors **no longer use it** (p. 47).
- The "pure" query languages (p. 48):
  - the **relational algebra** (Section 2.6) is a *functional* query language and forms the theoretical basis of SQL;
  - the **tuple relational calculus** and **domain relational calculus** (Chapter 27, available online) are *declarative*.
- These languages are terse and formal, lacking the "syntactic sugar" of commercial languages, but they illustrate the fundamental techniques for extracting data (p. 48).
- Query languages used in practice, such as SQL, include elements of all three approaches. SQL is studied in Chapter 3 through Chapter 5 (p. 48).

### 2.6 The Relational Algebra

- The relational algebra consists of a set of operations that take one or two relations as input and produce a new relation as their result (p. 48).
- **Unary** operations operate on one relation: select, project, rename. **Binary** operations operate on pairs: union, Cartesian product, set difference (p. 48).
- Although the algebra operations form the basis of SQL, database systems do not let users write queries in relational algebra. Implementations exist for students to practise; the book's website db-book.com has pointers under "Laboratory Material" (p. 48).
- Since a relation is a set of tuples, relations cannot contain duplicate tuples. In practice tables *are* permitted to contain duplicates unless a constraint prohibits it, but **in the formal relational algebra duplicates must be eliminated**, as the mathematical definition of a set requires. Chapter 3 discusses extending the algebra to **multisets** — sets that can contain duplicates (p. 48).
- Footnote 4: unlike modern functional languages, relational algebra supports only a small number of predefined functions, which define an algebra on relations (p. 48).

**2.6.1 The Select Operation**

- Select chooses the tuples that satisfy a given predicate. Denoted by lowercase Greek sigma **σ**, with the predicate as a subscript and the argument relation in parentheses after the σ (p. 49).
- `σ_{dept name = "Physics"}(instructor)` yields Figure 2.10; `σ_{salary>90000}(instructor)` finds instructors earning more than $90,000 (p. 49).
- Comparisons allowed in the predicate: **=, ≠, <, ≤, >, ≥**. Predicates combine with the connectives **and (∧)**, **or (∨)**, **not (¬)**: `σ_{dept name = "Physics" ∧ salary>90000}(instructor)` (p. 49).
- The predicate may compare **two attributes**: `σ_{dept name = building}(department)` finds all departments whose name is the same as their building name (p. 49).

**2.6.2 The Project Operation**

- Project returns its argument relation with certain attributes left out — a unary operation. Since a relation is a set, **any duplicate rows are eliminated**. Denoted by uppercase Greek **Π**, with the attributes to keep as a subscript (p. 49).
- `Π_{ID, name, salary}(instructor)` gives the relation in Figure 2.11 (p. 49).
- The **basic** version `Π_L(E)` allows only attribute names in list L. A **generalized** version allows expressions involving attributes: `Π_{ID, name, salary/12}(instructor)` gives each instructor's monthly salary (p. 50).

**2.6.3 Composition of Relational Operations**

- The result of a relational operation is itself a relation. So instead of a relation name, an *expression* that evaluates to a relation can be given as an argument: `Π_{name}(σ_{dept name = "Physics"}(instructor))` finds the names of all instructors in the Physics department (p. 50).
- Since results are the same type (relation) as the inputs, operations can be composed into a **relational-algebra expression**, just as arithmetic operations (+, −, ∗, ÷) compose into arithmetic expressions (p. 50).

**2.6.4 The Cartesian-Product Operation**

- Denoted by a cross **×**, it combines information from any two relations; `r₁ × r₂` (p. 50).
- The database version differs slightly from the mathematical Cartesian product of sets: instead of producing pairs (t₁, t₂), the relational algebra **concatenates t₁ and t₂ into a single tuple** (Figure 2.12) (p. 51).
- Since the same attribute name may appear in both schemas, the naming scheme attaches the relation name to the attribute. The schema for `r = instructor × teaches` is (p. 51):
  `(instructor.ID, instructor.name, instructor.dept name, instructor.salary, teaches.ID, teaches.course id, teaches.sec id, teaches.semester, teaches.year)`
- For attributes appearing in only one of the two schemas the relation-name prefix is usually dropped, without ambiguity (p. 52):
  `(instructor.ID, name, dept name, salary, teaches.ID, course id, sec id, semester, year)`
- This convention **requires the argument relations to have distinct names**. That causes problems when the Cartesian product of a relation with itself is wanted, or when the result of an expression is used in a product and needs a name. Section 2.6.8 (rename) solves this (p. 52).
- One tuple of r is built from each possible pair of tuples, one from `instructor` and one from `teaches`. With n₁ tuples in `instructor` and n₂ in `teaches` there are **n₁ ∗ n₂** tuples in r. For some tuples the two ID values `instructor.ID` and `teaches.ID` are different (p. 52).
- General definition: for relations r₁(R₁) and r₂(R₂), `r₁ × r₂` is a relation r(R) whose schema R is the concatenation of R₁ and R₂. Relation r contains all tuples t for which there is a tuple t₁ in r₁ and a tuple t₂ in r₂ such that t and t₁ agree on the attributes in R₁ and t and t₂ agree on the attributes in R₂ (p. 52).

**2.6.5 The Join Operation**

- The Cartesian product of `instructor` and `teaches` brings together information from both relations, but it associates **every** instructor with **every** course, regardless of who taught it (p. 52).
- Since the product associates every `instructor` tuple with every `teaches` tuple, if an instructor taught a course there is some tuple in `instructor × teaches` that contains her name and satisfies `instructor.ID = teaches.ID`. So (p. 52):
  `σ_{instructor.ID = teaches.ID}(instructor × teaches)`
  keeps only the tuples that pertain to instructors and the courses they taught. The result is Figure 2.13 (p. 53).
- Observe that **Gold, Califieri and Singh do not appear** in the result: they teach no course as recorded in `teaches` (p. 53).
- The expression duplicates the instructor's ID; that is easily handled by adding a projection to eliminate the `teaches.ID` column (p. 53).
- The **join** operation combines a selection and a Cartesian product into a single operation. For relations r(R) and s(S), and θ a predicate on attributes in the schema R ∪ S (p. 53):

  **r ⋈_θ s = σ_θ (r × s)**

- So `σ_{instructor.ID = teaches.ID}(instructor × teaches)` can equivalently be written `instructor ⋈_{instructor.ID = teaches.ID} teaches` (p. 53).

**2.6.6 Set Operations**

- `Π_{course id}(σ_{semester = "Fall" ∧ year=2017}(section))` gives the courses taught in Fall 2017; `Π_{course id}(σ_{semester = "Spring" ∧ year=2018}(section))` gives those in Spring 2018 (p. 53).
- **Union ∪** gives all course ids appearing in either or both (p. 54). The result (Figure 2.14) has **eight** tuples, even though three distinct courses were offered in Fall 2017 and six in Spring 2018: `CS-101`, offered in both, is replaced by a single occurrence because relations are sets (p. 54).
- For a union to make sense (p. 54):
  1. the input relations must have the **same number of attributes** — a relation's number of attributes is its **arity**;
  2. when attributes have associated types, the types of the i-th attributes of both inputs must be the same, for each i.
  Such relations are **compatible relations**.
- A union of `instructor` and `section` makes no sense (different arity). Even though `instructor` and `student` both have arity 4, their fourth attributes `salary` and `tot cred` have different types, so their union would not make sense in most situations (p. 54).
- **Intersection ∩** finds tuples in both input relations; `r ∩ s` produces a relation containing those tuples in r as well as in s. Intersection also requires compatible relations. Applied to the two semester queries, the result (Figure 2.15) is the single tuple `CS-101` (pp. 54–55).
- **Set difference −** finds tuples in one relation but not in another; `r − s` produces those tuples in r but not in s. Courses taught in Fall 2017 but not Spring 2018 give Figure 2.16. Set differences must also be taken between compatible relations (p. 55).

**2.6.7 The Assignment Operation**

- The **assignment** operation, denoted **←**, works like assignment in a programming language and lets parts of an expression be assigned to temporary relation variables (p. 55). The Fall 2017 / Spring 2018 intersection query becomes (p. 56):

```text
courses fall 2017   ← Π_{course id}(σ_{semester = "Fall" ∧ year=2017}(section))
courses spring 2018 ← Π_{course id}(σ_{semester = "Spring" ∧ year=2018}(section))
courses fall 2017 ∩ courses spring 2018
```

- The final line displays the query result; the two preceding lines assign to temporary relations. **Evaluating an assignment does not display any relation** — the result of the expression to the right of ← is assigned to the relation variable on the left, which may be used in subsequent expressions (p. 56).
- With assignment, a query can be written as a sequential program: a series of assignments followed by an expression whose value is displayed. For relational-algebra queries **assignment must always be made to a temporary relation variable**; assignments to permanent relations constitute a database modification (p. 56).
- Assignment **does not add any power** to the algebra; it is a convenient way to express complex queries (p. 56).

**2.6.8 The Rename Operation**

- Unlike relations in the database, results of relational-algebra expressions have no name. The **rename** operator, lowercase Greek **ρ** (rho), supplies one. Given an expression E, `ρ_x(E)` returns the result of E under the name x (p. 56).
- A relation r by itself is a (trivial) relational-algebra expression, so rename can also be applied to a relation to get the same relation under a new name. Some queries need the same relation more than once; rename gives unique names to the different occurrences (p. 56).
- A second form: if E has arity n, then `ρ_{x(A₁, A₂, …, Aₙ)}(E)` returns the result of E under the name x with the attributes renamed to A₁, A₂, …, Aₙ. This form can name attributes in results of operations that involve expressions on attributes (p. 56).
- Worked query: "Find the ID and name of those instructors who earn more than the instructor whose ID is 12121." (That is instructor **Wu** in Figure 2.1, salary 90000.) The strategy is to compare each instructor's salary with the salary of instructor 12121; the difficulty is that `instructor` must be referenced twice in one expression. Using `i` for the scan seeking the answer tuples and `w` for the scan obtaining 12121's salary (pp. 56–57):

  `Π_{i.ID, i.name}(σ_{i.salary > w.salary}(ρ_i(instructor) × σ_{w.ID=12121}(ρ_w(instructor))))`

  (The extracted text prints the inner predicate as `w.id=12121`; the attribute is `ID`.)
- Rename is **not strictly required**, since attributes can be named implicitly by a **positional notation** where `$1, $2, …` refer to the first, second, … attribute, usable also on the results of operations. But positional notation is inconvenient for humans, since a position is a number rather than an easy-to-remember name, so the textbook does not use it (p. 57).

**Note 2.1 Other Relational Operations (p. 57)**

Three operations are commonly used but described in detail later, along with equivalent SQL constructs:

- **Aggregation** computes a function over the set of values returned by a query — average, sum, min, max among others — and also allows aggregation after splitting the values into groups, for example computing the average salary in each department. Section 3.7 (Note 3.2 on p. 97).
- The **natural join** replaces the predicate θ in `⋈_θ` with an implicit predicate requiring equality over those attributes that appear in the schemas of **both** the left and right relations. This is notationally convenient but **poses risks for queries that are reused** and thus might be used after a relation's schema is changed. Section 4.1.1.
- When the join of `instructor` and `teaches` was computed, instructors who have not taught any course did not appear. The **outer join** allows such tuples to be retained in the result by inserting nulls for the missing values. Section 4.1.3 (Note 4.1 on p. 136).

**2.6.9 Equivalent Queries**

- There is often more than one way to write a query. For information about courses taught by instructors in the Physics department (p. 58):

```text
σ_{dept name = "Physics"}(instructor ⋈_{instructor.ID = teaches.ID} teaches)
(σ_{dept name = "Physics"}(instructor)) ⋈_{instructor.ID = teaches.ID} teaches
```

- The subtle difference: in the first the selection on `dept name` is applied **after** the join is computed; in the second it is applied to `instructor` and the join is applied subsequently (p. 58).
- The two queries are not identical but are **equivalent**: they give the same result on any database (p. 58).
- Query optimizers typically look at **what result an expression computes** and find an efficient way of computing that result, rather than following the exact sequence of steps specified in the query. The algebraic structure of relational algebra makes it easy to find efficient but equivalent alternative expressions — Chapter 16 (p. 58).

### 2.7 Summary

The chapter's own summary bullets (pp. 58–59):

- The relational data model is based on a collection of tables. The user may query these tables, insert new tuples, delete tuples, and update (modify) tuples; several languages exist for expressing these operations.
- The **schema** of a relation refers to its logical design; an **instance** refers to its contents at a point in time. Database schema and database instance are defined similarly. A relation's schema includes its attributes, and optionally the types of the attributes and constraints such as primary and foreign-key constraints.
- A **superkey** is a set of one or more attributes whose values are guaranteed to identify tuples uniquely. A **candidate key** is a minimal superkey — a set of attributes that forms a superkey but none of whose subsets is a superkey. One candidate key is chosen as the **primary key**.
- A **foreign-key constraint** from attribute(s) A of relation r₁ to the primary key B of relation r₂ states that the value of A for each tuple in r₁ must also be the value of B for some tuple in r₂. r₁ is the referencing relation, r₂ the referenced relation.
- A **schema diagram** is a pictorial depiction of a database schema showing the relations, their attributes, and primary and foreign keys.
- The relational query languages define a set of operations that operate on tables and output tables as their results; these can be combined into expressions that express desired queries.
- The **relational algebra** provides a set of operations that take one or more relations as input and return a relation as output. Practical query languages such as SQL are based on the relational algebra but add a number of useful syntactic features. The algebra defines the basic operations used within relational query languages like SQL.

The chapter's **Review Terms** list (p. 59) names the operations as: select σ, project Π, Cartesian product ×, join ⋈, union ∪, set difference −, set intersection ∩, assignment ←, rename ρ.

## Key terms

| Term | Meaning |
|---|---|
| Relational database | A collection of tables, each assigned a unique name (p. 37) |
| Relation | The formal term for a table (p. 39) |
| Tuple | The formal term for a row; mathematically a sequence (list) of values; an n-tuple has n values (p. 39) |
| Attribute | The formal term for a column of a table (p. 39) |
| Relation instance | A specific instance of a relation, containing a specific set of rows; the `instructor` instance of Figure 2.1 has 12 tuples (p. 39) |
| Domain | The set of permitted values for an attribute (p. 39) |
| Atomic domain | A domain whose elements are considered indivisible units (p. 40) |
| Null value | A special value signifying that the value is unknown or does not exist (p. 40) |
| Database schema | The logical design of the database (p. 41) |
| Database instance | A snapshot of the data in the database at a given instant in time (p. 41) |
| Relation schema | A list of attributes and their corresponding domains; corresponds to a programming-language type definition (p. 41) |
| Superkey | A set of one or more attributes that, taken collectively, identify a tuple uniquely; if K is a superkey so is every superset of K (pp. 43–44) |
| Candidate key | A minimal superkey — a superkey no proper subset of which is a superkey (p. 44) |
| Primary key | A candidate key chosen by the designer as the principal means of identifying tuples; listed first and underlined (p. 44) |
| Primary key constraint | The same designation viewed as a constraint on the real-world enterprise (p. 44) |
| Foreign-key constraint | From attribute(s) A of r₁ to the primary key B of r₂: on any database instance, A's value for each tuple of r₁ must also be B's value for some tuple of r₂ (p. 45) |
| Foreign key | The attribute set A from r₁ referencing r₂ (p. 45) |
| Referencing / referenced relation | r₁ (holds the foreign key) / r₂ (holds the referenced primary key) (p. 45) |
| Referential-integrity constraint | The general form: values in specified attributes of any tuple of the referencing relation must also appear in specified attributes of at least one tuple of the referenced relation; the referenced attributes need not be a primary key (p. 46) |
| Schema diagram | A pictorial depiction of a schema with primary key and foreign-key constraints: boxes per relation, underlined primary keys, arrows for foreign keys, two-headed arrows for other referential integrity constraints (p. 46) |
| Query language | A language in which a user requests information from the database, usually at a higher level than a standard programming language (p. 47) |
| Imperative query language | The user instructs the system to perform a specific sequence of operations; has state variables (p. 47) |
| Functional query language | The computation is the evaluation of side-effect-free functions over database data or other functions' results (p. 47) |
| Declarative query language | The user describes the desired information, typically in some form of mathematical logic, without giving steps; the system works out how (p. 47) |
| Relational algebra | A set of operations taking one or two relations as input and producing a new relation; functional; the theoretical basis of SQL (pp. 48, 47) |
| Relational-algebra expression | A composition of relational-algebra operations, possible because every result is itself a relation (p. 50) |
| Unary / binary operation | Operates on one relation (select, project, rename) / on pairs of relations (union, Cartesian product, set difference) (p. 48) |
| Arity | A relation's number of attributes (p. 54) |
| Compatible relations | Relations of the same arity whose i-th attributes have the same type for each i; required for ∪, ∩, − (p. 54) |
| Multiset | A set that can contain duplicates; the extension of the algebra to multisets is in Chapter 3 (p. 48) |
| Assignment (←) | Assigns the result of an expression to a temporary relation variable; adds no power to the algebra (pp. 55–56) |
| Positional notation | `$1, $2, …` for the first, second, … attribute; an alternative to rename, not used in the textbook (p. 57) |
| Equivalent queries | Two different expressions that give the same result on any database (p. 58) |

## Highlights — must know

### The six basic operations, stated exactly

| Operation | Symbol | Arity | Definition / form |
|---|---|---|---|
| Select | **σ** (lowercase sigma) | unary | `σ_{predicate}(r)` — tuples of r satisfying the predicate (p. 49) |
| Project | **Π** (uppercase pi) | unary | `Π_{attribute list}(r)` — r with other attributes left out, duplicates eliminated (p. 49) |
| Rename | **ρ** (lowercase rho) | unary | `ρ_x(E)` or `ρ_{x(A₁,…,Aₙ)}(E)` — result of E under the name x, optionally with renamed attributes (p. 56) |
| Union | **∪** | binary | `r ∪ s` — tuples in r or s or both; compatible relations only (p. 54) |
| Set difference | **−** | binary | `r − s` — tuples in r but not in s; compatible relations only (p. 55) |
| Cartesian product | **×** | binary | `r₁ × r₂` — concatenation of every pair of tuples; schema = concatenation of schemas (pp. 50–52) |

Also introduced in this chapter, on top of those six: **intersection ∩** (p. 54), **join ⋈_θ** (p. 53), and **assignment ←** (p. 55). Assignment is explicitly stated to add no power (p. 56); join is explicitly *defined in terms of* select and product.

### Select predicates (p. 49)

```text
comparison operators:  =   ≠   <   ≤   >   ≥
connectives:           and (∧)    or (∨)    not (¬)

σ_{dept name = "Physics"}(instructor)
σ_{salary>90000}(instructor)
σ_{dept name = "Physics" ∧ salary>90000}(instructor)
σ_{dept name = building}(department)            -- attribute compared with attribute
```

### Join defined from select and Cartesian product (p. 53)

For relations r(R) and s(S), and θ a predicate on attributes in the schema R ∪ S:

```text
r ⋈_θ s  =  σ_θ (r × s)

instructor ⋈_{instructor.ID = teaches.ID} teaches
  ≡  σ_{instructor.ID = teaches.ID}(instructor × teaches)
```

The **only** join form defined in the chapter body is this general (theta) join. Natural join, outer join and aggregation are named in Note 2.1 and deferred to Sections 4.1.1, 4.1.3 and 3.7.

### Cartesian product cardinality and schema (pp. 51–52)

```text
r = instructor × teaches

schema (fully qualified):
 (instructor.ID, instructor.name, instructor.dept name, instructor.salary,
  teaches.ID, teaches.course id, teaches.sec id, teaches.semester, teaches.year)

schema (prefix dropped where unambiguous):
 (instructor.ID, name, dept name, salary,
  teaches.ID, course id, sec id, semester, year)

|r| = n₁ ∗ n₂     with n₁ = |instructor|, n₂ = |teaches|
```

General definition: `r₁(R₁) × r₂(R₂)` is r(R) with R the concatenation of R₁ and R₂, containing all t for which there is t₁ in r₁ and t₂ in r₂ such that t agrees with t₁ on R₁ and with t₂ on R₂ (p. 52).

### Keys — exact formal statement (pp. 43–44)

```text
Let R = set of attributes in the schema of relation r, K ⊆ R.

K is a superkey for r   iff   for all t₁, t₂ ∈ r,  t₁ ≠ t₂  ⇒  t₁.K ≠ t₂.K

If K is a superkey, so is every superset of K.
candidate key = minimal superkey (no proper subset is a superkey)
primary key   = the candidate key chosen by the designer

A key (super, candidate, primary) is a property of the ENTIRE RELATION,
not of individual tuples.
```

- `{ID}` is a candidate key of `instructor`. If `name` + `dept name` suffices, `{name, dept name}` is another. `{ID, name}` is a superkey but **not** a candidate key, since `ID` alone is one (p. 44).
- `classroom`: primary key = `{building, room number}` — neither attribute alone identifies a classroom (p. 44).
- `time slot`: primary key = `{time slot id, day, start time}`. `end time` is excluded, and `{time slot id, day}` does not suffice because a time slot can have several sessions in one day at different times (p. 44).

### Foreign key vs referential integrity — the distinction to get right (pp. 45–46)

```text
foreign-key constraint:            A of r₁  →  PRIMARY KEY B of r₂
referential-integrity constraint:  A of r₁  →  specified attributes of r₂  (need not be the PK)

foreign-key constraints ⊂ referential-integrity constraints

Supported by database systems today:   foreign-key constraints       YES
                                       general referential integrity NO
```

| Example | Which kind | Why |
|---|---|---|
| `instructor.dept name` → `department` | Foreign key | `dept name` is the primary key of `department` |
| `section.(building, room number)` → `classroom` | Foreign key | `(building, room number)` is the primary key of `classroom` |
| `section.time slot id` → `time slot.time slot id` | Referential integrity only | `time slot id` is only *part* of `time slot`'s primary key |

### The university schema (Figure 2.8, p. 45)

Primary keys are underlined in the book; here they are marked `*` because the underlining is lost in the extracted text.

```text
classroom(building*, room number*, capacity)
department(dept name*, building, budget)
course(course id*, title, dept name, credits)
instructor(ID*, name, dept name, salary)
section(course id*, sec id*, semester*, year*, building, room number, time slot id)
teaches(ID*, course id*, sec id*, semester*, year*)
student(ID*, name, dept name, tot cred)
takes(ID*, course id*, sec id*, semester*, year*, grade)
advisor(s ID*, i ID)
time slot(time slot id*, day*, start time*, end time)
prereq(course id*, prereq id*)
```

### Worked example — select (Figure 2.10, p. 49)

`σ_{dept name = "Physics"}(instructor)`

| ID | name | dept name | salary |
|---|---|---|---|
| 22222 | Einstein | Physics | 95000 |
| 33456 | Gold | Physics | 87000 |

### Worked example — project (Figure 2.11, pp. 49–50)

`Π_{ID, name, salary}(instructor)` — all 12 tuples survive, since `ID` is a key:

| ID | name | salary |
|---|---|---|
| 10101 | Srinivasan | 65000 |
| 12121 | Wu | 90000 |
| 15151 | Mozart | 40000 |
| 22222 | Einstein | 95000 |
| 32343 | El Said | 60000 |
| 33456 | Gold | 87000 |
| 45565 | Katz | 75000 |
| 58583 | Califieri | 62000 |
| 76543 | Singh | 80000 |
| 76766 | Crick | 72000 |
| 83821 | Brandt | 92000 |
| 98345 | Kim | 80000 |

Generalized projection: `Π_{ID, name, salary/12}(instructor)` gives monthly salary (p. 50).

### Worked example — join (Figure 2.13, p. 53)

`σ_{instructor.ID = teaches.ID}(instructor × teaches)` ≡ `instructor ⋈_{instructor.ID = teaches.ID} teaches`

| instructor.ID | name | dept name | salary | teaches.ID | course id | sec id | semester | year |
|---|---|---|---|---|---|---|---|---|
| 10101 | Srinivasan | Comp. Sci. | 65000 | 10101 | CS-101 | 1 | Fall | 2017 |
| 10101 | Srinivasan | Comp. Sci. | 65000 | 10101 | CS-315 | 1 | Spring | 2018 |
| 10101 | Srinivasan | Comp. Sci. | 65000 | 10101 | CS-347 | 1 | Fall | 2017 |
| 12121 | Wu | Finance | 90000 | 12121 | FIN-201 | 1 | Spring | 2018 |
| 15151 | Mozart | Music | 40000 | 15151 | MU-199 | 1 | Spring | 2018 |
| 22222 | Einstein | Physics | 95000 | 22222 | PHY-101 | 1 | Fall | 2017 |
| 32343 | El Said | History | 60000 | 32343 | HIS-351 | 1 | Spring | 2018 |
| 45565 | Katz | Comp. Sci. | 75000 | 45565 | CS-101 | 1 | Spring | 2018 |
| 45565 | Katz | Comp. Sci. | 75000 | 45565 | CS-319 | 1 | Spring | 2018 |
| 76766 | Crick | Biology | 72000 | 76766 | BIO-101 | 1 | Summer | 2017 |
| 76766 | Crick | Biology | 72000 | 76766 | BIO-301 | 1 | Summer | 2018 |
| 83821 | Brandt | Comp. Sci. | 92000 | 83821 | CS-190 | 1 | Spring | 2017 |
| 83821 | Brandt | Comp. Sci. | 92000 | 83821 | CS-190 | 2 | Spring | 2017 |
| 83821 | Brandt | Comp. Sci. | 92000 | 83821 | CS-319 | 2 | Spring | 2018 |
| 98345 | Kim | Elec. Eng. | 80000 | 98345 | EE-181 | 1 | Spring | 2017 |

15 tuples. **Gold (33456), Califieri (58583) and Singh (76543) are absent** — they teach no course in `teaches` (p. 53). The duplicated ID column is removed by adding a projection.

### Worked example — the three set operations (Figures 2.14–2.16, pp. 53–55)

```text
F ≡ Π_{course id}(σ_{semester = "Fall"   ∧ year=2017}(section))   -- 3 distinct courses
S ≡ Π_{course id}(σ_{semester = "Spring" ∧ year=2018}(section))   -- 6 distinct courses
```

| Expression | Result (course id) | Figure |
|---|---|---|
| `F ∪ S` | CS-101, CS-315, CS-319, CS-347, FIN-201, HIS-351, MU-199, PHY-101 — **8 tuples**, not 9, because CS-101 occurs in both | 2.14 |
| `F ∩ S` | CS-101 | 2.15 |
| `F − S` | CS-347, PHY-101 | 2.16 |

Compatibility is required for all three. `instructor ∪ section` is meaningless (different arity); `instructor ∪ student` is meaningless despite both having arity 4, because the fourth attributes `salary` and `tot cred` have different types (p. 54).

### Worked example — rename and self-reference (pp. 56–57)

"Find the ID and name of those instructors who earn more than the instructor whose ID is 12121" (Wu, salary 90000):

```text
Π_{i.ID, i.name}( σ_{i.salary > w.salary}( ρ_i(instructor) × σ_{w.ID=12121}(ρ_w(instructor)) ) )
```

Two scans of the same relation are needed in one expression; `ρ` gives them distinct names `i` and `w`. The answer is the instructors with salary > 90000: Einstein (95000) and Brandt (92000).

### Worked example — equivalent queries (p. 58)

```text
(1)  σ_{dept name = "Physics"}(instructor ⋈_{instructor.ID = teaches.ID} teaches)
(2)  (σ_{dept name = "Physics"}(instructor)) ⋈_{instructor.ID = teaches.ID} teaches
```

(1) selects after the join; (2) selects before it. Not identical expressions, but **equivalent** — the same result on any database. Optimizers exploit exactly this (Chapter 16).

### Query language taxonomy (p. 47)

| Category | How the user expresses the query | Examples named in the chapter |
|---|---|---|
| Imperative | A specific sequence of operations; state variables updated during the computation | — (SQL has imperative elements) |
| Functional | Evaluation of side-effect-free functions over database data or other functions' results | **Relational algebra** (Section 2.6) |
| Declarative | Describes the desired information, typically in mathematical logic; the system works out how | **Tuple relational calculus**, **domain relational calculus** (Chapter 27, online) |

SQL includes elements of all three (p. 48). The book has dropped the term *procedural language* altogether (footnote 3, p. 47).

## Illustrations

Schema diagram for the university database, rebuilt from Figure 2.9 (p. 47). `-->` is a foreign-key constraint pointing at a primary key; `==>` is the authors' two-headed arrow for a referential integrity constraint that is not a foreign key. Primary keys marked `*`.

```text
   +------------------+          +-----------------+
   |      takes       |          |     student     |
   | ID*              |--------->| ID*             |
   | course id*       |--+       | name            |
   | sec id*          |  |       | dept_name       |---+
   | semester*        |  |       | tot_cred        |   |
   | year*            |  |       +-----------------+   |
   | grade            |  |            ^                |
   +------------------+  |            |                |
                         |            |    +---------+ |
   +------------------+  |            +----| advisor | |
   |     section      |<-+                 | s id*   | |
   | course id*       |------+             | i_id    |-+--+
   | sec id*          |      |             +---------+ |  |
   | semester*        |      v                         |  |
   | year*            |  +----------------+            |  |
   | building         |  |     course     |            |  |
   | room_number      |  | course id*     |            |  |
   | time_slot_id     |  | title          |            |  |
   +------------------+  | dept_name      |---+        |  |
        |      |         | credits        |   |        |  |
        |      |         +----------------+   |        |  |
        |      |             ^      ^         v        v  |
        |      |             |      |   +----------------+|
        |      |             |      |   |   department   ||
        |      |             |      |   | dept name*     ||
        |      |             |      |   | building       ||
        |      |             |      |   | budget         ||
        |      |             |      |   +----------------+|
        |      |             |      |                     |
        |      |      +--------------+                    |
        |      |      |    prereq    |                    |
        |      |      | course id*   |                    |
        |      |      | prereq id*   |                    |
        |      |      +--------------+                    |
        |      |                                          |
        |      |         +-----------------+              |
        |      +-------->|    classroom    |     +----------------+
        |                | building*       |     |   instructor   |
        |                | room_number*    |     | ID*            |<--+
        |                | capacity        |     | name           |   |
        |                +-----------------+     | dept_name      |   |
        |                                        | salary         |   |
        |   +-----------------+                  +----------------+   |
        +==>|    time_slot    |                                       |
            | time slot id*   |      +----------------+               |
            | day*            |      |    teaches     |               |
            | start time*     |      | ID*            |---------------+
            | end_time        |      | course_id*     |
            +-----------------+      | sec_id*        |
                                     | semester*      |
                                     | year*          |
                                     +----------------+
```

The boxes and the direction of every arrow are faithful to Figure 2.9; the physical layout on the printed page differs, and `course.dept_name`, `student.dept_name` and `instructor.dept_name` all point at `department.dept name` while `takes`/`teaches` point at `section`, `student`/`instructor` respectively.

Join and Cartesian product compared on the same two relations (pp. 51–53):

```text
instructor (12 tuples)        teaches (15 tuples)
      |                            |
      +------------ × -------------+          instructor × teaches
                    |                         12 * 15 = 180 tuples
                    |                         (Figure 2.12 shows a portion)
                    v
      σ_{instructor.ID = teaches.ID}          15 tuples (Figure 2.13)
                    |                         Gold, Califieri, Singh dropped
                    |
                    = instructor ⋈_{instructor.ID = teaches.ID} teaches
```

Key hierarchy as the chapter states it (pp. 43–44):

```text
   all attributes of R                         (always a superkey)
            |  superset of a superkey is a superkey
            v
   superkey K ⊆ R          t₁ ≠ t₂  ⇒  t₁.K ≠ t₂.K
            |  drop every extraneous attribute
            v
   candidate key           minimal superkey
            |  designer chooses one
            v
   primary key             listed first, underlined, = primary key constraint
```

Set-operation pipeline for the semester queries (pp. 53–55):

```text
                       section
                          |
        +-----------------+------------------+
        |                                    |
 σ_{semester="Fall" ∧ year=2017}   σ_{semester="Spring" ∧ year=2018}
        |                                    |
 Π_{course id}                        Π_{course id}
        |                                    |
        F = {CS-101, CS-347, PHY-101}        S = {CS-101, CS-315, CS-319,
        |                                         FIN-201, HIS-351, MU-199}
        +----------------+-------------------+
                         |
        F ∪ S  ->  8 tuples     F ∩ S  ->  {CS-101}     F − S  ->  {CS-347, PHY-101}
```

## Compared with Elmasri & Navathe

The main course book splits this material across two chapters: [Ch 5](../course_book/ch05-relational-model-and-constraints.md) (model, keys, constraints, update operations) and [Ch 8](../course_book/ch08-relational-algebra-and-calculus.md) (algebra and calculus). Silberschatz Chapter 2 is the compact equivalent of both, and pushes a lot further down the book.

### Where they agree

| Point | Silberschatz Ch 2 | Elmasri & Navathe |
|---|---|---|
| Relation / tuple / attribute / domain vocabulary | p. 39 | §5.1.1, p. 151–152 |
| Tuples are unordered because a relation is a set | p. 39 (Fig. 2.1 vs 2.4) | §5.1.2, p. 154 (Fig. 5.1 vs 5.2) |
| No duplicate tuples in the formal model, but real systems allow them | p. 43 footnote 1, p. 48 | §5.1.2, p. 153; §8.1.2, p. 244 |
| Values must be atomic | p. 40 | §5.1.2, p. 155 |
| NULL means unknown / nonexistent and should be avoided | p. 40 | §5.1.2, pp. 155–156 |
| Superkey → minimal superkey → primary key, underlined | pp. 43–44 | §5.2.2, pp. 158–160 |
| A key is a property of the schema/relation, not of the data at hand | p. 44 | §5.2.2, p. 159 ("time-invariant") |
| Schema is static, instance/state changes over time | p. 41 | §5.1.1, p. 153 |
| The complete/basic operation set is {σ, project, ∪, ρ, −, ×} | p. 48 (unary: select, project, rename; binary: union, Cartesian product, set difference) | §8.3.3, p. 255 (stated explicitly as a *complete set*) |
| Join is definable as σ over × | p. 53 (`r ⋈_θ s = σ_θ(r × s)`) | §8.3.3, p. 255 |
| ∪, ∩, − need matching arity and types | p. 54 ("compatible relations") | §8.2.1, p. 247 ("union compatibility" / "type compatibility") |
| Intersection is a convenience, not extra power | p. 48, p. 54 | §8.3.3, p. 255 |
| Projection eliminates duplicates | p. 49 | §8.1.2, p. 244 |
| Assignment `←` for named intermediate results | §2.6.7, pp. 55–56 | §8.1.3, p. 245 |
| Equivalent expressions and the optimizer's freedom | §2.6.9, p. 58 | §8.3.5, pp. 257–259 (query trees); §8.5, p. 268 footnote 12 |

### Where terminology differs

| Concept | Silberschatz | Elmasri & Navathe |
|---|---|---|
| A relation's current contents | **relation instance** (p. 39); "database instance" for the whole database (p. 41) | **relation state** r(R) (§5.1.1, p. 152). E&N *deliberately avoids* the word "instance" because it also refers to a single tuple; it uses **intension** (schema) and **extension** (state) |
| Project symbol | **Π**, uppercase pi (p. 49) | **π**, lowercase pi (§8.1.2) |
| Minimal superkey | **candidate key** (p. 44) | **key**; *candidate key* is the name used when a relation has several keys (§5.2.2, p. 159) |
| Candidate keys not chosen as primary | not named | **unique keys** (§5.2.2, p. 160) |
| Degree of a relation | **arity** (p. 54) | **degree** or **arity** (§5.1.1, p. 152) |
| ∪/∩/− operand requirement | **compatible relations** (p. 54) | **union compatibility** / **type compatibility** (§8.2.1, p. 247) |
| Algebra's position in the language taxonomy | **functional**; the term *procedural* is explicitly retired (p. 47 footnote 3) | **procedural**, with the calculus as **nonprocedural** (§8.6, p. 268) |
| The schema picture | **schema diagram** (§2.4, p. 46), boxes + arrows, and explicitly distinguished from the ER diagram of Chapter 6 | **schema diagram** too (Figure 5.7, §5.2.4, p. 164), drawn as directed arcs from each FK to the referenced relation |
| Duplicate-allowing collections | **multiset** (p. 48, deferred to Ch 3) | **multiset (bag)** (§8.1.2, p. 244) |

### Where the two books diverge in substance

- **Foreign key vs referential integrity are inverted in emphasis.** Silberschatz defines the *foreign-key constraint* first and then presents the *referential-integrity constraint* as the strictly more general notion that relaxes the primary-key requirement, with `section.time slot id → time slot.time slot id` as the example that is the general kind and not a foreign key, and notes that systems do not support the general case (p. 46). Elmasri (§5.2.4, p. 163) treats *referential integrity* as the umbrella concept and the *foreign key* as the mechanism that realises it, and does not discuss the non-primary-key case.
- **NULL in foreign keys.** Elmasri's foreign-key definition explicitly permits `t₁[FK]` to be NULL (§5.2.4, p. 163), and gives the example of an employee with no department yet. Silberschatz's Chapter 2 definition has no NULL clause at all, because the chapter assumes nulls are absent initially (p. 40).
- **Constraint taxonomy and entity integrity are absent here.** Elmasri §5.2 classifies constraints as inherent (implicit), schema-based (explicit) and application-based (semantic constraints / business rules), and names **entity integrity** (no primary key value may be NULL) plus domain constraints, NOT NULL, and state vs transition constraints. Silberschatz Chapter 2 names only primary-key, foreign-key and referential-integrity constraints and offers no classification.
- **Update operations are absent here.** Elmasri §5.3 works through which constraints Insert, Delete and Update can violate, and the restrict / cascade / set-null / set-default options, plus the transaction concept. None of that is in Silberschatz Chapter 2; it arrives with SQL in Chapter 3 and with transactions much later.
- **No relational calculus.** Elmasri devotes §8.6–§8.7 to tuple and domain relational calculus, quantifiers, safe expressions, query graphs and relational completeness. Silberschatz merely names the two calculi as the declarative "pure" languages and sends the reader to **online Chapter 27** (p. 48). For IV1351 this is the biggest gap: if the quiz asks for a calculus expression, Elmasri Ch 8 is the only one of the two that answers it.
- **Join variants are split across chapters.** Elmasri §8.3.1–8.3.2 gives theta join, equijoin and natural join (`*`) in one place, and §8.4.4 gives all three outer joins. Silberschatz Chapter 2 gives **only** the general `r ⋈_θ s`; natural join is mentioned in Note 2.1 and deferred to **Section 4.1.1**, outer join to **Section 4.1.3**, and the note adds a warning Elmasri does not make — that the natural join's implicit predicate is a risk for reused queries if a relation's schema changes (p. 57).
- **Division is not in the chapter body.** Elmasri treats `÷` as a first-class operation (§8.3.4) with a worked COMPANY example and a derivation from π, × and −. Silberschatz introduces it only in a practice exercise, so it is not part of this chapter's content.
- **Extended algebra is deferred.** Elmasri §8.4 puts generalized projection, aggregate functions with grouping (ℑ), recursive closure, outer joins and outer union in the *same* chapter as the basic algebra. Silberschatz keeps Chapter 2 to the basics: generalized projection appears only as the one-line `Π_{ID, name, salary/12}` remark (p. 50); aggregation goes to **Section 3.7**; the multiset version of the algebra goes to **Chapter 3**; and the algebra-as-execution-machinery material — operator implementation and the equivalence rules an optimizer applies — goes to **Chapter 15 and Chapter 16** (pp. 37, 58). So Silberschatz's treatment of "the relational algebra" is spread over Chapters 2, 3, 4, 15 and 16, where Elmasri concentrates it in Chapter 8.
- **Query-language taxonomy is Silberschatz-only.** The imperative/functional/declarative classification of §2.5 has no counterpart in Elmasri, which only contrasts procedural algebra with nonprocedural calculus.
- **Running example.** Silberschatz uses the **university** database (`instructor`, `student`, `course`, `section`, `takes`, `teaches`, `department`, `classroom`, `time slot`, `advisor`, `prereq`). Elmasri uses **COMPANY** (`EMPLOYEE`, `DEPARTMENT`, `DEPT_LOCATIONS`, `PROJECT`, `WORKS_ON`, `DEPENDENT`) in both Ch 5 and Ch 8. Exam answers should stay inside whichever schema the question names.
- **Relation-as-variable analogy.** Silberschatz's programming-language mapping (relation ≈ variable, relation schema ≈ type definition, relation instance ≈ value of a variable, p. 41) has no equivalent in Elmasri, which instead gives the set-theoretic definition `r(R) ⊆ dom(A₁) × … × dom(Aₙ)` and the maximum tuple count as a product of domain cardinalities (§5.1.1, p. 153). Silberschatz gives no such set-theoretic definition of a relation state.
- **Query trees.** Elmasri §8.3.5 introduces the query tree notation with its implied execution order. Silberschatz Chapter 2 does not draw query plans; it only says the optimizer looks at *what* an expression computes rather than the stated sequence of steps (p. 58).

## Common pitfalls

- **Candidate key ≠ any minimal-looking superkey.** `{ID, name}` looks small but is not a candidate key, because `ID` alone is already a superkey (p. 44). Minimality is tested against *every* proper subset.
- **A key is not derived from the current data.** No two instructors in Figure 2.1 share a name, but that does not make `name` a superkey. Keys express a constraint on the enterprise, and are a property of the whole relation (p. 44).
- **Not every referential integrity constraint is a foreign key.** `section.time slot id → time slot.time slot id` is referential integrity only, because `time slot id` is just *part* of `time slot`'s primary key. It is drawn with a two-headed arrow and cannot be declared as a foreign key in any current system (p. 46).
- **Atomicity depends on use, not on the stored type.** A single stored phone number is being treated as non-atomic if the application splits it into country code, area code and local number (p. 40).
- **The relational Cartesian product is not the mathematical one.** It concatenates t₁ and t₂ into one tuple instead of producing a pair (t₁, t₂) (p. 51).
- **Union does not add cardinalities.** Three Fall 2017 courses plus six Spring 2018 courses give **eight** tuples, not nine, because CS-101 occurs in both and a relation is a set (p. 54).
- **Compatibility is about arity *and* types.** `instructor` and `student` both have arity 4, but `salary` and `tot cred` have different types, so their union is meaningless (p. 54).
- **Join loses tuples.** `instructor ⋈_{instructor.ID = teaches.ID} teaches` silently drops Gold, Califieri and Singh. That is what outer join (Section 4.1.3) is for (pp. 53, 57).
- **Join duplicates the join attribute.** `σ_{instructor.ID = teaches.ID}(instructor × teaches)` keeps both `instructor.ID` and `teaches.ID`; a projection is needed to remove one (p. 53). The chapter's `⋈_θ` does *not* drop it — that is the natural join, which is not defined here.
- **Project uses Π, select uses σ, rename uses ρ.** In this book project is the *uppercase* pi; Elmasri uses lowercase π. Mixing them up on an exam written against one book or the other costs marks.
- **Assignment must target a temporary.** Assigning to a permanent relation is a database modification, not a query (p. 56).
- **Schema diagram ≠ ER diagram.** They look somewhat similar but are quite different notations and should not be confused (p. 46).
- **"Equivalent" does not mean "identical".** The two Physics queries of §2.6.9 are different expressions with the same result on every database (p. 58).

## Self-check

1. Give the three parts of the programming-language analogy the chapter uses for relation, relation schema and relation instance.
2. Why are the relations in Figure 2.1 and Figure 2.4 the same relation?
3. State formally when a subset K of R is a superkey of r, and say how a candidate key differs.
4. Why is `{time slot id, day}` not the primary key of `time slot`, and why is `end time` not part of it?
5. Give the precise definition of a foreign-key constraint, and explain why `section.time slot id → time slot.time slot id` is not one.
6. How does the relational Cartesian product differ from the mathematical Cartesian product of sets?
7. Write `instructor ⋈_{instructor.ID = teaches.ID} teaches` using only select and Cartesian product, and name the instructors missing from the result.
8. The Fall 2017 query returns three course ids and the Spring 2018 query returns six. Why does their union have eight tuples?
9. What two conditions make two relations compatible, and why is `instructor ∪ student` still meaningless?
10. Why is the rename operation needed in the "earns more than instructor 12121" query, and what is the alternative the book rejects?
11. Classify the relational algebra and the two relational calculi in the chapter's query-language taxonomy.
12. Name three operations the chapter mentions but does not define, and say where each is defined.

<details><summary>Answers</summary>

1. A relation corresponds to a variable, a relation schema to a type definition, and a relation instance to the value of a variable (p. 41).
2. A relation is a set of tuples, so the order in which tuples appear is irrelevant; both figures contain the same set of 12 tuples (p. 39).
3. Let R be the set of attributes in the schema of r and K ⊆ R. K is a superkey if for all t₁, t₂ in r with t₁ ≠ t₂, t₁.K ≠ t₂.K. A candidate key is a *minimal* superkey: no proper subset of it is a superkey. If K is a superkey, so is every superset of K (pp. 43–44).
4. A time slot can have multiple sessions within a single day at different times, so `time slot id` and `day` together do not uniquely identify a tuple; `start time` must be added. The primary key is `(time slot id, day, start time)`, and `end time` is not needed for uniqueness (p. 44).
5. A foreign-key constraint from attribute(s) A of r₁ to the primary key B of r₂ states that on any database instance, the value of A for each tuple in r₁ must also be the value of B for some tuple in r₂. `time slot id` is only part of the primary key of `time slot`, not the whole primary key, so the constraint is a referential-integrity constraint of the general kind, not a foreign key — and current database systems do not support it (pp. 45–46).
6. Instead of producing pairs (t₁, t₂) of tuples, the relational algebra concatenates t₁ and t₂ into a single tuple (p. 51).
7. `σ_{instructor.ID = teaches.ID}(instructor × teaches)`. Gold (33456), Califieri (58583) and Singh (76543) are absent, because they teach no course as recorded in `teaches` (p. 53).
8. CS-101 is offered in both semesters. A relation is a set, so duplicate values are replaced by a single occurrence: 3 + 6 − 1 = 8 (p. 54).
9. Same arity (same number of attributes), and for each i the i-th attributes of both relations have the same type. `instructor` and `student` both have arity 4, but their fourth attributes `salary` and `tot cred` are of different types (p. 54).
10. The query must reference `instructor` twice in one expression — once to get each instructor's salary and once to get instructor 12121's salary — and results of expressions have no name, so `ρ_i` and `ρ_w` give the two scans distinct names. The alternative is positional notation `$1, $2, …`, which the book rejects as inconvenient for humans because a position is a number rather than an easy-to-remember attribute name (pp. 56–57).
11. The relational algebra is a **functional** query language and is the theoretical basis of SQL; the tuple relational calculus and the domain relational calculus are **declarative** (Chapter 27, online). SQL in practice mixes imperative, functional and declarative elements (pp. 47–48).
12. Any three of: aggregation (with grouping) — Section 3.7, Note 3.2 on p. 97; natural join — Section 4.1.1; outer join — Section 4.1.3, Note 4.1 on p. 136; multiset relational algebra — Chapter 3; the relational calculi — Chapter 27 (online); equivalence rules used for optimization — Chapter 16 (pp. 48, 57, 58).

</details>
