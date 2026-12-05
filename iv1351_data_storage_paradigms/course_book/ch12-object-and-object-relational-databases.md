# Chapter 12 — Object and Object-Relational Databases

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 5: Object, Object-Relational, and XML · pp. 363–424
> **IV1351 relevance:** Outside the core IV1351 syllabus; useful context for data-storage paradigms beyond the relational model.

## At a glance

- Object databases (ODBs, originally OODBs) let the designer specify both the structure of complex objects and the operations applied to them; they target applications such as CAD/CAM, GIS, multimedia and telecom, and integrate seamlessly with OO languages like C++ and Java (pp. 363–364).
- Core OO concepts: immutable system-generated object identity (OID), complex types built by nesting type constructors, encapsulation of operations, persistence by naming or reachability, type hierarchies with inheritance, extents, and polymorphism (pp. 378–379).
- SQL absorbed many of these features (SQL:1999, then SQL:2008 SQL/Foundation): UDTs via `CREATE TYPE`, ROW and collection types, `REF` object identifiers, methods, and `UNDER` inheritance for types and tables. The result is the object-relational model (pp. 379–386).
- The ODMG 3.0 standard defines an object model, the Object Definition Language (ODL), the Object Query Language (OQL) and language bindings (C++, Smalltalk, Java) (p. 386).
- ODB and RDB design differ in three main areas: relationships as OID references vs foreign-key value references, built-in inheritance, and operations being specified early as part of the class (pp. 405–406).

## Section by section

### 12.1 Overview of Object Database Concepts

- 12.1.1 Introduction: OO originates in OO programming languages (SIMULA, Smalltalk as a pure OOPL, C++ as a hybrid). An object has state (value) and behavior (operations). Program objects are transient; an ODB makes them persistent and shareable, which requires indexing, concurrency control and recovery (p. 365).
- Instance variables resemble relational attributes but may be encapsulated and of arbitrarily complex type. Complete encapsulation was relaxed because users need attribute names for selection conditions and ad hoc queries (p. 366).
- An operation has a signature (interface: name and arguments) and a method (body: implementation). Operations are invoked by passing a message; encapsulation gives data and operation independence. ODMG represents binary relationships explicitly by pairs of inverse references rather than hiding them in methods (p. 366).
- 12.1.2 Object identity: each independent object gets a unique system-generated OID that is immutable and ideally never reused, independent of attribute values and not based on physical address. Implementations commonly use long integers plus a hash table mapping OID to physical address (p. 367). Objects vs literals: an object has an immutable OID; a literal (value) has no OID, stands for itself, is typically stored inside an object and cannot be referenced from other objects (p. 368).
- 12.1.3 Complex type structures: the three basic constructors are atom, struct (tuple) and collection. Struct and collection are type generators. Atom and struct are the only constructors in the original relational model (pp. 368–369).
- Collections: `set(T)`, `bag(T)`, `list(T)`, `array(T)`, `dictionary(K,T)`; all elements of one collection share a type (p. 369). Figure 12.1 defines EMPLOYEE, DATE and DEPARTMENT types; reference attributes such as `Dept` and `Employees` hold OIDs, and `Employees`/`Dept` are inverse references (p. 370).
- 12.1.4 Encapsulation and persistence: users see only operation interfaces; structure can be split into visible attributes (reachable through the query language) and hidden attributes (only through operations). A class is a type definition plus its operations; typical operations are constructor (`new`), destructor and modifiers, invoked with dot notation, e.g. `d.no_of_emps` (pp. 370–372).
- Persistence mechanisms: naming (a unique persistent name, an entry point) and reachability (an object reachable by a sequence of references from a persistent object). A named persistent set of class C is the extent of C. In the relational model `CREATE TABLE` declares both the type and the persistent set of tuples; in OO, a class declaration gives only the type and operations (p. 373, Figure 12.3 p. 374).
- 12.1.5 Type hierarchies and inheritance: in the simplified model, attributes and operations are together called functions. A subtype inherits all functions of its supertype and adds local ones, e.g. `EMPLOYEE subtype-of PERSON: Salary, Hire_date, Seniority` (p. 375). In the GEOMETRY_OBJECT example, subtypes RECTANGLE, TRIANGLE, CIRCLE may each implement `Area` differently (pp. 375–376). Extent constraint: every object in a subtype's extent must also be in the supertype's extent. Some systems have a ROOT or OBJECT class whose extent contains all objects. Transient collections exist only during program execution (p. 376).
- 12.1.6 Other OO concepts: polymorphism (operator overloading) binds one name to several implementations. Early (static) binding happens at compile time in strongly typed systems; late (dynamic) binding happens at runtime (p. 377).
- Multiple inheritance (e.g. ENGINEERING_MANAGER under MANAGER and ENGINEER) yields a type lattice and possible name ambiguity. Remedies: let the user choose, a system default, or disallow it. A function inherited from a common supertype is inherited only once. Selective inheritance (an EXCEPT clause) is rare in ODBs (pp. 377–378).
- 12.1.7 Summary list: object identity, type constructors, encapsulation, programming-language compatibility, type hierarchies and inheritance, extents, polymorphism and overloading (pp. 378–379).

### 12.2 Object Database Extensions to SQL

- Object features entered SQL with SQL3/SQL:99 as SQL/Object and were merged into SQL/Foundation in SQL:2008 (p. 379). Added features: row type (tuple constructor), array type (set, list and bag added in SQL:2008), reference types for object identity, UDTs with operations, user-defined routines (UDRs), and inheritance via `UNDER` (pp. 379–380).
- 12.2.1 UDTs and complex objects: `CREATE TYPE ... AS (...)` separates type declaration from table creation. A UDT can type an attribute or a table. `ROW` builds a structured attribute without a separate type. Collection constructors are ARRAY, MULTISET, LIST, SET. Arrays use `PHONES[1]`, `CARDINALITY(PHONES)`; dot notation reaches components such as `ADDR.CITY` (pp. 380–383).
- 12.2.2 Reference types: `REF IS SYSTEM GENERATED` assigns a unique OID to each new object. The general form is `REF IS <OID_ATTRIBUTE> <VALUE_GENERATION_METHOD>` with `SYSTEM GENERATED` or `DERIVED` (the user-supplied primary key) (p. 383).
- 12.2.3 Tables from UDTs: only `INSTANTIABLE` UDTs can be the basis of tables. The noninstantiable UDTs of Figure 12.4(a) serve only as attribute types (pp. 383–384).
- 12.2.4 Encapsulation: UDTs declare methods, e.g. `INSTANCE METHOD AGE() RETURNS INTEGER`. Built-in functions are a constructor `TYPE_T()`, an observer per attribute (`A(X)` or `X.A`) and mutators; these can be restricted via EXECUTE privilege. Methods are internal (SQL/PSM) or external (host language, `DECLARE EXTERNAL ... LANGUAGE ...`). Visibility levels: PUBLIC, PRIVATE, PROTECTED. Virtual attributes are computed by functions (pp. 384–385).
- 12.2.5 Inheritance and overloading: `UNDER` for types; `NOT FINAL` is required to allow subtypes. Rules: all attributes inherited; order in UNDER determines hierarchy; a subtype instance can be used wherever a supertype instance can; a subtype may redefine a function with the same signature; best match chosen by argument types; parameter types are considered at runtime for dynamic linking (p. 385).
- Table inheritance (supertable/subtable, also `UNDER`) corresponds to extent inheritance: inserting into MANAGER also inserts into EMPLOYEE and PERSON, and INSERT/DELETE/UPDATE propagate (p. 385).
- 12.2.6 Relationships via reference: a `REF` attribute with `SCOPE` (the target table) is like a foreign key but uses the system-generated OID. Dereferencing uses `->`, as in C (p. 386).

### 12.3 The ODMG Object Model and the Object Definition Language ODL

- ODMG (Object Data Management Group) produced ODMG-93/1.0, 2.0 and 3.0. Parts: object model, ODL, OQL, OOPL bindings (p. 386). 12.3.1 Overview: objects have an Object_id and a changeable state; literals have a value but no Object_id and do not change (p. 387).
- Five aspects of an object: identifier, name (optional unique entry point, e.g. extents), lifetime (persistent or transient, independent of class), structure (atomic or collection), creation (via `new` of an `ObjectFactory`) (pp. 387–388). In ODMG, an atomic object is any user-defined non-collection object; all built-in basic values are literals. This differs from the atom constructor of 12.1.3 (p. 388).
- Literal kinds: atomic (long, short, unsigned, float, double, boolean, char, string, enum), structured (Date, Interval, Time, Timestamp, user `struct`), collection (`set<T>`, `bag<T>`, `list<T>`, `array<T>`, `dictionary<K,V>`) (pp. 388, 392).
- Three notation concepts: interface (behavior only, noninstantiable), class (state and behavior, instantiable), literal (state only). All objects inherit `Object` operations `same_as`, `copy`, `delete`, written `O.same_as(P)` or `O->same_as(P)` (p. 392).
- 12.3.2 Inheritance: behavior-only (interface, ISA) inheritance with `:`, where the supertype must be an interface; EXTENDS inheritance of state and behavior strictly between classes. Multiple inheritance is allowed with `:` but not with `extends` (p. 393).
- 12.3.3 Built-in interfaces: Collection offers `cardinality()`, `is_empty()`, `insert_element()`, `remove_element()`, `contains_element()`, `create_iterator()`. Iterator offers `reset()`, `next_position()`, `get_element()`, `at_end()`. Exceptions such as `ElementNotFound` and `NoMoreElements` report errors (pp. 393–394).
- Set adds `create_union/intersection/difference` and subset tests; bag allows duplicates; list adds positional insert/remove/retrieve, `concat` and `append`; array adds `replace_element_at`, `remove_element_at` (sets NULL) and `resize`; dictionary adds `bind`, `unbind`, `lookup`, `contains_key` (pp. 394–395). Collection interfaces are not directly instantiable; they generate user collection types such as `set<STUDENT>`. Elements of a collection must share one type (p. 395).
- 12.3.4 Atomic (user-defined) objects: declared with `class`; properties are attributes (values or Object_ids, possibly computed) and relationships (binary only, a pair of inverse references declared with `relationship ... inverse`). Inverses let the system maintain referential integrity. A one-direction link is modeled as an attribute. Operation signatures can name exceptions and can be overloaded across types (pp. 395–398).
- 12.3.5 Extents, keys, factory objects: `extent` names the set of all persistent objects of a class; subclass extents are automatically kept subsets of superclass extents. `key` declares unique properties, composite keys in parentheses, e.g. `(State, License_number)`. Factory objects (`ObjectFactory.new()`, `DateFactory`, etc.) act as constructors. `Database` objects support `open`, `close`, `bind`, `unbind`, `lookup` (pp. 398–400).
- 12.3.6 ODL: a language-independent specification language (compatible with CORBA IDL), not a programming language. The UNIVERSITY schema (Figures 12.9–12.10) maps entity types to classes with `extends`; categories and multiple inheritance have no direct mapping (pp. 400–401). GRADE becomes a class because the STUDENT–SECTION M:N relationship has the attribute Grade; DEGREE represents a composite multivalued attribute (pp. 404–405).
- Figure 12.11: interface `GeometryObject` inherited via `:` by RECTANGLE, TRIANGLE, CIRCLE. Only operations are inherited, so `Reference_point` must be repeated in each class (pp. 404–405).

### 12.4 Object Database Conceptual Design

- 12.4.1 Differences between ODB and RDB design: relationships (OID references, single or collection, one or both directions, inverses vs foreign-key value references with M:N as a separate table), inheritance (built-in vs several mapping options), and operations (specified early in ODB, may be delayed in RDB) (pp. 405–406). Relationship attributes are awkward in ODBs, since storing them in both directions causes redundancy; a separate class (the relational approach) is often preferable, including for n-ary relationships (p. 406).
- Philosophical difference: the relational model does not mandate predefined behaviors and supports ad hoc queries, which conflict with strict encapsulation. In practice, object-based methods are often used in conceptual design and then mapped to relational schemas, triggers and stored procedures (p. 406).
- 12.4.2 EER-to-ODL mapping (pp. 407–408):
  1. A class per entity type or subclass. Multivalued attributes become set, bag or list; composite attributes become struct. Declare an extent and keys.
  2. Add relationship properties or reference attributes per binary relationship: single-valued for 1:1/N:1 directions, collections for 1:N/M:N; inverses if both directions. A struct `<reference, relationship attributes>` loses the inverse constraint.
  3. Add operations from the requirements; constructors and destructors check constraints.
  4. Subclasses use `extends`.
  5. Weak entities map like regular ones, or as `set<struct<...>>`/`list<struct<...>>` of the owner.
  6. Categories map via a class with 1:1 relationships to each superclass.
  7. n-ary relationships (n > 2), and optionally M:N with attributes, become a separate class.

### 12.5 The Object Query Language OQL

- OQL is SQL-like, embeds into C++, Smalltalk and Java, returns objects matching the host type system, and adds object identity, complex objects, operations, inheritance, polymorphism and relationships (p. 408).
- 12.5.1 Simple queries: `select ... from ... where`. Each query needs an entry point (a named persistent object, usually an extent) and an iterator variable: `D in DEPARTMENTS`, `DEPARTMENTS D` or `DEPARTMENTS AS D`. Results are `bag` by default and `set` with `distinct` (pp. 409–410).
- 12.5.2 Results and path expressions: a persistent name alone is a query (`DEPARTMENTS;`). Path expressions chain attributes and relationships with dots. `CS_DEPARTMENT.Has_faculty.Rank` is disallowed because the result type (set or bag) is ambiguous, so an iterator is required. `struct` builds complex results; nested queries are allowed. `order by` returns a list. OQL is orthogonal: attributes, relationships and methods are interchangeable in paths (pp. 410–412).
- 12.5.3 Other features: views as named queries with `define` (can take parameters; can represent rarely used inverses); `element` extracts the single member of a singleton collection or raises an exception; aggregates (min, max, count, sum, avg); membership `in`; quantifiers `for all` and `exists`; ordered-collection operators `first`, `last`, slices `[0:2]` (index from 0); `group by` exposing each group's `partition`, with `having` (pp. 412–416).

### 12.6 Overview of the C++ Language Binding in the ODMG Standard

- The binding maps ODL to C++ through a class library; an OML (object manipulation language) based on C++ syntax manipulates objects; physical pragmas give control over clustering, indexes and memory management (p. 417).
- Library classes use the `d_` prefix. `D_Ref<T>` refers to persistent or transient objects of T. `D_Object<T>` and `D_Collection<T>` are abstract. Collection templates: `D_Set`, `D_List`, `D_Bag`, `D_Varray`, `D_Dictionary`, plus `d_Iterator`. Basic and structured types include `d_Short`, `d_Long`, `d_Float`, `d_String`, `d_Date`, `d_Timestamp` (p. 417). Relationships use `rel_` in type names, e.g. `d_Rel_Ref<DEPARTMENT, Has_majors> Majors_in;` and `d_Rel_Set<STUDENT, Majors_in> Has_majors;` (p. 418).
- `new` is overloaded for persistent or transient creation, `delete_object()` deletes, and `D_Extent<PERSON> ALL_PERSONS(DB1);` creates an extent. Key constraints and persistence by reachability are not supported; persistence is declared at creation (p. 418).

### 12.7 Summary

- Recaps OO concepts, their incorporation into SQL (object-relational systems), the ODMG model with ODL, OQL and the C++ binding, and the three ODB/RDB design differences: references, operations, inheritance. OQL follows orthogonality: an operation can be applied to the result of another if the types fit (pp. 418–419).
- Industry: Sun endorsed the ODMG API in 1997; O2 Technologies delivered the first ODMG-compliant DBMS; vendors such as Object Design, GemStone, POET and Versant endorsed the standard (p. 419).

## Key terms

| Term | Meaning |
|---|---|
| OID (object identifier) | Unique, system-generated, immutable identifier of an object, never reused and independent of attribute values and physical address (p. 367) |
| Object identity | Direct correspondence between a real-world object and its database object, kept via the OID (p. 367) |
| Literal vs object | A literal is a value with no OID that stands for itself; an object has an OID and a changeable state (pp. 368, 387) |
| Atom constructor | Basic built-in single-valued types: integer, string, float, enum, Boolean (p. 368) |
| Struct (tuple) constructor | Type generator for compound types `<a1:i1, ..., an:in>` (pp. 368–369) |
| Collection constructors | `set` (distinct, unordered), `bag`/multiset (duplicates allowed), `list` (ordered), `array` (ordered, typically bounded), `dictionary(K,V)` (key-value pairs) (p. 369) |
| Encapsulation | Only the operation interfaces are visible; implementation and hidden structure are concealed (p. 371) |
| Signature vs method | Signature is the operation's name and arguments; method is its implementation (p. 366) |
| Visible vs hidden attributes | Visible ones are accessible through the query language; hidden ones only through predefined operations (p. 371) |
| Persistence by naming | Giving an object a unique persistent name as a database entry point (p. 373) |
| Persistence by reachability | An object is persistent if reachable by references from a persistent object (p. 373) |
| Extent | Named persistent object holding the collection of all persistent objects of a class; subtype extents are subsets of supertype extents (pp. 373, 376) |
| Type hierarchy and inheritance | Subtypes inherit all functions of a supertype and add local ones (p. 375) |
| Polymorphism / operator overloading | One operation name bound to different implementations depending on object type (p. 377) |
| Early vs late binding | Choosing the method at compile time (static) vs at runtime (dynamic) (p. 377) |
| Multiple inheritance | A subtype with several supertypes, forming a type lattice; may cause name ambiguity (pp. 377–378) |
| Selective inheritance | Subtype inherits only some functions, listing the rest in an EXCEPT clause (p. 378) |
| UDT (user-defined type) | SQL type created with `CREATE TYPE`, possibly with methods, usable for attributes or tables (p. 380) |
| REF / reference type | SQL type for object identifiers (`REF IS ... SYSTEM GENERATED`) and for reference attributes with `SCOPE` (pp. 383, 386) |
| Typed table | Table created `OF` an instantiable UDT; can inherit with `UNDER` (pp. 383–385) |
| NOT FINAL / INSTANTIABLE | UDT may have subtypes / UDT may be the basis for tables (pp. 383, 385) |
| ODMG object model | Standard data model of ODMG 3.0 on which ODL and OQL are based (p. 387) |
| Interface (ODMG) | Specifies behavior only; noninstantiable; inherited via `:` (p. 392) |
| EXTENDS inheritance | ODMG class-to-class inheritance of state and behavior; single inheritance only (p. 393) |
| ODL | Object Definition Language; language-independent schema specification of classes and interfaces (p. 400) |
| OQL | Object Query Language; SQL-like queries with path expressions, collections and methods (p. 408) |
| C++ language binding | Maps ODL to a C++ class library (`d_` prefix, `D_Ref<T>`) with an OML and physical pragmas (p. 417) |

## Highlights — must know

### OO model vs relational model

| Aspect | Relational model | Object model |
|---|---|---|
| Identity | Primary key value; changing it changes identity (p. 367) | Immutable system-generated OID |
| Structure | Atom and tuple only; complex objects scattered over relations (p. 368) | Nested atom, struct and collection constructors |
| Behavior | Generic operations (select, insert, delete, modify) on any relation (p. 371) | Operations defined per class; encapsulation |
| Persistence | Everything is persistent; table = type + persistent set (p. 373) | Class gives type only; persistence via naming or reachability; extents |
| Relationships | Value references via foreign keys; M:N needs a separate relation (p. 406) | OID references, single or collection, with optional inverses |
| Inheritance | No built-in construct; several mapping options (p. 406) | Built-in (`:` and `extends` in ODMG) |
| Queries | Ad hoc queries supported without predefined operations (p. 406) | Strict encapsulation conflicts with ad hoc queries |

### SQL object-relational extensions (Figure 12.4, pp. 380–386)

In Figure 12.4(a), `STREET_ADDR_TYPE` is a UDT used as the type of `STREET_ADDR` inside `USA_ADDR_TYPE`. Since it has no operations, `ROW` can replace it (p. 380):

```sql
CREATE TYPE USA_ADDR_TYPE AS (
    STREET_ADDR ROW ( NUMBER      VARCHAR (5),
                      STREET_NAME VARCHAR (25),
                      APT_NO      VARCHAR (5),
                      SUITE_NO    VARCHAR (5) ),
    CITY        VARCHAR (25),
    ZIP         VARCHAR (10)
);
```

A UDT with an ARRAY attribute, a system-generated OID and a method (p. 381):

```sql
CREATE TYPE PERSON_TYPE AS (
    NAME        VARCHAR (35),
    SEX         CHAR,
    BIRTH_DATE  DATE,
    PHONES      USA_PHONE_TYPE ARRAY [4],
    ADDR        USA_ADDR_TYPE
INSTANTIABLE
NOT FINAL
REF IS SYSTEM GENERATED
INSTANCE METHOD AGE() RETURNS INTEGER;
CREATE INSTANCE METHOD AGE() RETURNS INTEGER FOR PERSON_TYPE
    BEGIN RETURN /* CODE TO CALCULATE A PERSON'S AGE FROM TODAY'S DATE AND SELF.BIRTH_DATE */ END;
);
```

Type inheritance with `UNDER` (pp. 381–382):

```sql
CREATE TYPE STUDENT_TYPE UNDER PERSON_TYPE AS (
    MAJOR_CODE  CHAR (4),
    STUDENT_ID  CHAR (12),
    DEGREE      VARCHAR (5),
    TRANSCRIPT  GRADE_TYPE ARRAY [100]
INSTANTIABLE
NOT FINAL
INSTANCE METHOD GPA() RETURNS FLOAT;
/* CREATE INSTANCE METHOD GPA() ... computes GPA from SELF.TRANSCRIPT */
);
CREATE TYPE EMPLOYEE_TYPE UNDER PERSON_TYPE AS (
    JOB_CODE CHAR (4), SALARY FLOAT, SSN CHAR (11)
INSTANTIABLE NOT FINAL );
CREATE TYPE MANAGER_TYPE UNDER EMPLOYEE_TYPE AS (
    DEPT_MANAGED CHAR (20)
INSTANTIABLE );
```

Typed tables and table inheritance (p. 382):

```sql
CREATE TABLE PERSON OF PERSON_TYPE
    REF IS PERSON_ID SYSTEM GENERATED;
CREATE TABLE EMPLOYEE OF EMPLOYEE_TYPE UNDER PERSON;
CREATE TABLE MANAGER  OF MANAGER_TYPE  UNDER EMPLOYEE;
CREATE TABLE STUDENT  OF STUDENT_TYPE  UNDER PERSON;
```

Relationships via `REF ... SCOPE` and dereferencing with `->` (pp. 382, 386):

```sql
CREATE TYPE COMPANY_TYPE AS (COMP_NAME VARCHAR (20), LOCATION VARCHAR (20));
CREATE TYPE EMPLOYMENT_TYPE AS (
    Employee  REF (EMPLOYEE_TYPE) SCOPE (EMPLOYEE),
    Company   REF (COMPANY_TYPE)  SCOPE (COMPANY) );
CREATE TABLE COMPANY OF COMPANY_TYPE (
    REF IS COMP_ID SYSTEM GENERATED,
    PRIMARY KEY (COMP_NAME) );
CREATE TABLE EMPLOYMENT OF EMPLOYMENT_TYPE;

SELECT E.Employee->NAME
FROM   EMPLOYMENT AS E
WHERE  E.Company->COMP_NAME = 'ABCXYZ';
```

| SQL feature | OO concept it realises |
|---|---|
| `ROW`, nested UDT | Struct/tuple constructor |
| `ARRAY`, `MULTISET`, `LIST`, `SET` | Collection constructors |
| `REF IS ... SYSTEM GENERATED` | Object identity (OID) |
| Methods, PUBLIC/PRIVATE/PROTECTED | Encapsulation |
| `CREATE TYPE ... UNDER` | Type inheritance |
| `CREATE TABLE ... UNDER` | Extent inheritance (subset constraint) |
| `REF(T) SCOPE (table)`, `->` | Inter-object references |

### ODMG standard components and ODL

ODMG 3.0 consists of the object model (objects, literals, interfaces, classes, collections; p. 387), ODL for language-independent schemas (p. 400), OQL for queries (p. 408), and bindings to C++, Smalltalk and Java (pp. 386, 417).

| ODMG inheritance | Notation | Between | Inherits | Multiple? |
|---|---|---|---|---|
| Interface (behavior, ISA) | `:` | interface → interface or class | operations only | yes |
| EXTENDS | `extends` | class → class | state and behavior | no |

ODL class with extent, key, attributes, inverse relationship and operation (Figure 12.7, p. 397):

```text
class EMPLOYEE
(   extent ALL_EMPLOYEES  key Ssn )
{
    attribute    string  Name;
    attribute    string  Ssn;
    attribute    date    Birth_date;
    attribute    enum Gender{M, F} Sex;
    attribute    short   Age;
    relationship DEPARTMENT Works_for inverse DEPARTMENT::Has_emps;
    void         reassign_emp(in string New_dname) raises(dname_not_valid);
};
class DEPARTMENT
(   extent ALL_DEPARTMENTS  key Dname, Dnumber )
{
    attribute    string  Dname;
    attribute    short   Dnumber;
    attribute    struct Dept_mgr {EMPLOYEE Manager, date Start_date} Mgr;
    attribute    set<string> Locations;
    attribute    struct Projs {string Proj_name, time Weekly_hours} Projs;
    relationship set<EMPLOYEE> Has_emps inverse EMPLOYEE::Works_for;
    void         add_emp(in string New_ename) raises(ename_not_valid);
    void         change_manager(in string New_mgr_name; in date Start_date);
};
```

Class inheritance in Figure 12.10 reads `class STUDENT extends PERSON ( extent STUDENTS ) { ... }` (p. 402). Interface inheritance with `:` (Figure 12.11, p. 404):

```text
interface GeometryObject
{
    attribute enum Shape{RECTANGLE, TRIANGLE, CIRCLE, ...} Shape;
    attribute struct Point {short x, short y} Reference_point;
    float perimeter();
    float area();
    void  translate(in short x_translation; in short y_translation);
    void  rotate(in float angle_of_rotation);
};
class CIRCLE : GeometryObject
(   extent CIRCLES )
{   attribute struct Point {short x, short y} Reference_point;
    attribute short Radius; };
```

### OQL examples (UNIVERSITY schema, pp. 409–416)

```sql
-- Q0: entry point DEPARTMENTS, iterator D; result bag<string>
select D.Dname
from   D in DEPARTMENTS
where  D.College = 'Engineering';
-- Q2, Q2A, Q2B: path expressions returning FACULTY, string, set<FACULTY>
CS_DEPARTMENT.Chair;   CS_DEPARTMENT.Chair.Rank;   CS_DEPARTMENT.Has_faculty;
-- Q3B: iterate over a collection (Has_faculty.Rank is not allowed)
select distinct F.Rank
from   F in CS_DEPARTMENT.Has_faculty;
-- Q5B: attributes, relationships and methods used orthogonally; result is a list
select struct (last_name: S.name.Lname, first_name: S.name.Fname, gpa: S.gpa)
from   S in STUDENTS
where  S.Majors_in.Dname = 'Computer Science' and S.Class = 'senior'
order by gpa desc, last_name asc, first_name asc;
-- V1: view as a parameterised named query
define Has_minors(Dept_name) as
    select S from S in STUDENTS where S.Minors_in.Dname = Dept_name;
-- Q12: universal quantifier (Majors_in inherited by GRAD_STUDENT)
for all G in (select S from S in GRAD_STUDENTS
              where S.Majors_in.Dname = 'Computer Science')
    : G.Advisor in CS_DEPARTMENT.Has_faculty;
-- Q15: top three by GPA (index from 0)
(select struct (last_name: S.name.Lname, first_name: S.name.Fname, gpa: S.Gpa)
 from   S in CS_DEPARTMENT.Has_majors
 order by gpa desc) [0:2];
-- Q17: grouping with partition and having
select dept_name, avg_gpa: avg (select P.gpa from P in partition)
from   S in STUDENTS
group by dept_name: S.Majors_in.Dname
having count (partition) > 100;
```

| OQL construct | Result type |
|---|---|
| `select ... from ...` | bag |
| `select distinct ...` | set |
| `... order by ...` | list |
| `count(...)` | integer |
| `in`, `for all`, `exists` | Boolean |
| `group by` | `set<struct(F1: T1, ..., partition: bag)>` |

### Conceptual design: ODB vs RDB (pp. 405–408)

| Design issue | ODB | RDB |
|---|---|---|
| Binary relationship | Reference attributes or relationship properties, inverses enforce integrity | Foreign keys (single-valued) |
| M:N relationship | Collection references both ways, or a separate class if it has attributes | Separate relation |
| Inheritance | `:` and `extends` | Choose among mapping options |
| Operations | Required early, part of class | Can wait until implementation |
| Multivalued attribute | `set`, `bag` or `list` | Not permitted in the basic relational model |

## Illustrations

Objects referencing each other through OIDs, with inverse references and an extent (based on Figures 12.1, 12.3 and 12.7):

```text
 persistent name ALL_DEPARTMENTS  (extent, type set<DEPARTMENT>)
        value = { OID_d1, OID_d2, ... }
                    |
                    v
 +-- DEPARTMENT (OID_d1) -------+          +-- EMPLOYEE (OID_e7) ------+
 | Dname     = "Research"       |          | Name      = ...           |
 | Dnumber   = 5                | Has_emps | Ssn       = ...           |
 | Locations = {"Houston", ...} |--------->|                           |
 | Has_emps  = {OID_e7, ...}    |<---------| Works_for = OID_d1        |
 +------------------------------+ Works_for+---------------------------+
                                  (inverse)
 OID_e7 is persistent by reachability: ALL_DEPARTMENTS -> OID_d1 -> OID_e7.
 Literals ("Research", 5) are stored inside objects and have no OID.
```

Built-in ODMG interface hierarchy (Figure 12.6, p. 395):

```text
                              Object
      +-----------+-----------+--+--------+-----------+-----------+
   Iterator   Collection     Date       Time      Interval    Timestamp
                  |
      +------+----+---+-------+----------+
     set    list     bag    array    dictionary
```

## Common pitfalls

- Confusing "atomic": in 12.1.3 the atom constructor means built-in basic values, but in ODMG an atomic object is any user-defined non-collection object and basic values are literals (p. 388).
- Assuming ODMG interface inheritance (`:`) passes on attributes. It inherits operations only, so properties such as `Reference_point` must be repeated in each class (p. 405).
- Using multiple inheritance with `extends`. A class can extend at most one class, though it can inherit from many interfaces (pp. 393, 405).
- Writing a path through a collection such as `CS_DEPARTMENT.Has_faculty.Rank`. OQL rejects it because the result type is ambiguous; use an iterator variable (p. 411).
- Treating SQL `REF ... SCOPE` as a normal foreign key. It holds the system-generated OID, not the primary key value, and is dereferenced with `->` rather than `.` (p. 386).

## Self-check

1. Why should an OID not be based on attribute values or on the physical address?
2. What are the two ways of making an object persistent, and what is an extent?
3. In SQL, what do `REF IS PERSON_ID SYSTEM GENERATED` and `DERIVED` mean?
4. What happens when a row is inserted into the MANAGER table of Figure 12.4(d)?
5. How does ODMG interface inheritance differ from EXTENDS inheritance?
6. What are the result types of `select`, `select distinct` and a query with `order by` in OQL?
7. Name the three main differences between ODB and RDB conceptual design.

<details><summary>Answers</summary>

1. The OID must be immutable. Attribute values can change or be corrected, and physical addresses change after reorganization (p. 367).
2. Naming (a unique persistent name as an entry point) and reachability (reachable through references from a persistent object). An extent is a named persistent collection holding all persistent objects of a class (pp. 373, 376).
3. `SYSTEM GENERATED` makes the system create a unique identifier stored in the attribute PERSON_ID for each new row; `DERIVED` uses the user-supplied primary key instead (p. 383).
4. The row is also inserted into its supertables EMPLOYEE and PERSON; values for all inherited attributes must be provided, and updates and deletes propagate (p. 385).
5. Interface inheritance (`:`) inherits behavior only, needs an interface as supertype and allows multiple inheritance. EXTENDS inherits state and behavior between classes and allows only single inheritance (p. 393).
6. bag, set and list respectively (pp. 409, 412).
7. How relationships are represented (OID references vs foreign keys), how inheritance is handled (built in vs mapping options), and when operations are specified (early in ODB, may be delayed in RDB) (pp. 405–406, 419).

</details>
