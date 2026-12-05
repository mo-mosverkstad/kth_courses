# Chapter 13 — XML: Extensible Markup Language

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 5: Object, Object-Relational, and XML · pp. 425–458
> **IV1351 relevance:** Outside the core IV1351 syllabus; useful context for semistructured data and data-storage paradigms.

## At a glance

- XML is the standard for structuring and exchanging data over the Web in text files; like JSON, XML documents are self-describing because they carry tag/attribute names along with the values. Formatting is specified separately, e.g. with XSL or XSLT (p. 425).
- Data comes in three categories: structured (strict schema), semistructured (schema mixed with the data, none required) and unstructured (e.g. HTML pages) (pp. 426–428).
- XML uses a hierarchical (tree) model of elements and attributes; structure can be constrained by a DTD or by XML Schema, which also declares keys and foreign keys (pp. 430–441).
- XML can be stored as text, stored as data elements in a DBMS, kept in a native XML DBMS, or published from existing relational data (p. 442).
- XPath selects nodes with path expressions; XQuery writes general queries as FLWOR expressions (pp. 443–447). Publishing graph-shaped relational/ER data as XML means choosing a root, building a hierarchical view, breaking cycles by replication, and using SQL/XML functions (pp. 447–455).

## Section by section

### 13.1 Structured, Semistructured, and Unstructured Data

- Structured data (relational databases) is represented in a strict format: every record follows the same format, the schema is designed first and the DBMS enforces it (p. 426).
- Semistructured data is collected ad hoc: items share some attributes, others exist only in a few items, new attributes may appear at any time, and there is no predefined schema. Example: a bibliography mixing books, reports and articles with differing and incomplete information (pp. 426–427).
- Because schema information is mixed in with the values, it is called self-describing (as in many NOSQL systems). Unlike the object model of Chapter 12, no predefined schema is required. It can be drawn as a directed graph (Figure 13.1): edge labels are schema names, internal nodes are objects or composite attributes, leaves are atomic values (pp. 427–428).
- Unstructured data has very limited indication of data type, e.g. HTML pages (Figure 13.2). HTML's fixed tags (`<H1>`, `<TABLE>`, `<TR>`, `<TD>`, ...) specify formatting, not meaning, so programs cannot easily interpret the content, one reason XML was developed. Dynamic pages reuse fixed formatting but fill in data from a database (pp. 428–430).

### 13.2 XML Hierarchical (Tree) Data Model

- The basic object is the XML document, built from elements and attributes. "Attribute" is used in the document-markup sense (HTML, SGML), not the database sense (pp. 430–431).
- Complex elements are built from other elements; simple elements contain data values. Tag names describe the meaning of data and can be defined in a separate schema document; HTML tags are fixed (p. 431).
- Internal tree nodes are complex elements, leaves are simple elements, hence "tree" or "hierarchical" model; nesting depth is unlimited. Reserved characters are escaped as `&lt;`, `&gt;`, `&amp;`, `&apos;`, `&quot;` (p. 431).
- Three document types: data-centric, document-centric and hybrid (p. 431). Documents without a predefined schema are schemaless (semistructured); documents conforming to a DTD or XML schema count as structured. `standalone="yes"` marks a standalone, schemaless document (pp. 432–433).
- Holding simple data values in XML attributes is generally not recommended, except for references to other elements, which resemble foreign keys and get around the strict hierarchy (p. 433).

### 13.3 XML Documents, DTD, and XML Schema

#### 13.3.1 Well-Formed and Valid XML Documents and XML DTD

- Well formed: begins with an XML declaration, has a single root, and every element has matching start and end tags inside its parent's tags (p. 433).
- DOM is an API for manipulating the tree representation; the whole document must be parsed first. SAX processes documents on the fly with callbacks at start/end tags, which suits large and streaming documents (event-based processing) (p. 433).
- Valid: well formed and follows a schema in a separate DTD or XML schema file; requested with `standalone="no"` and a `DOCTYPE` reference, or by embedding the DTD in the document (pp. 434–436). DTD limitations: data types are not very general, its special syntax needs specialized processors, and elements must follow the specified order (p. 436).

#### 13.3.2 XML Schema

- Uses XML syntax, so the same processors handle schemas and documents. An XML instance document has tags and data; an XML schema document has only tag names, structure, constraints and descriptions. It borrows keys, references and identifiers from database and object models; Figure 13.5 specifies the COMPANY database as if stored in a native XML system, explained in eight steps (pp. 436–441).

### 13.4 Storing and Extracting XML Documents from Databases

- Four approaches: text in files or DBMS text fields; contents as data elements in a DBMS; native XML DBMS; publishing XML from existing relational databases (p. 442). The chapter focuses on the fourth because it shows the difference between the tree model and flat (relational) and graph (ER) models (p. 443).

### 13.5 XML Languages

- Two query language standards: XPath (path expressions) and XQuery (more general, uses XPath) (p. 443).

#### 13.5.1 XPath: Specifying Path Expressions in XML

- Returns a sequence of items (values, elements or attributes) matching a pattern, in document order; names may carry qualifier conditions. `/` = direct child, `//` = descendant at any level, `@` = attribute, `*` = any element; `doc(...)` names the file (pp. 443–444).
- Axes generalize movement: child, descendant-or-self, attribute, plus parent, ancestor, previous sibling and next sibling (pp. 444–445).
- Restriction: the path that specifies the pattern also specifies what is retrieved; XQuery separates the two (p. 445).

#### 13.5.2 XQuery: Specifying Queries in XML

- The typical query is a FLWOR expression over one or more documents (p. 445). XQuery supports universal and existential quantifiers, aggregates, ordering, positional selection and conditional branching, so in some ways it is a full programming language (p. 446).

#### 13.5.3 Other Languages and Protocols Related to XML

- Long-term goal: the Semantic Web. XSL renders documents for browsers; XSLT transforms one structure into another; WSDL describes Web Services; SOAP is a platform- and language-independent messaging and RPC protocol; RDF exchanges and processes metadata (schema) descriptions (p. 447).

### 13.6 Extracting XML Documents from Relational Databases

#### 13.6.1 Creating Hierarchical XML Views over Flat or Graph-Based Data

- A relational schema with referential integrity constraints, like an ER schema, is a graph; XML is a tree. ER is used for illustration, but the issues are the same for relational data (pp. 447–448). Example: extract student, course and grade data using only COURSE, SECTION, STUDENT and relationships S-S and C-S of the UNIVERSITY schema (Figures 13.8, 13.9). At least three hierarchies are possible (pp. 448–452).

#### 13.6.2 Breaking Cycles to Convert Graphs into Trees

- A subset with cycles has multiple relationships among entities; extra duplication is needed. Replicate the entity types in the cycle until the graph is a tree (p. 452).

#### 13.6.3 Other Steps for Extracting XML Documents from Databases

- Write the SQL query, restructure the flat result into a tree, and decide whether a document holds one object or many (p. 453).

### 13.7 XML/SQL: SQL Functions for Creating XML Data

- Recent SQL standard versions add functions that format query results as XML and specify roots, so nested data can be produced from flat relations (p. 453).

### 13.8 Summary

- Recaps data types, the tree model, DTD and XML Schema, storage approaches (native text, compressed, relational and other databases), XPath and XQuery, relational-to-XML mapping and SQL/XML (p. 455).

## Key terms

| Term | Meaning |
|---|---|
| Structured data | Strict, predefined format enforced by the DBMS (p. 426) |
| Semistructured data | Some structure, not identical across items; no predefined schema required (p. 426) |
| Unstructured data | Very limited indication of type, e.g. text or HTML pages (p. 428) |
| Self-describing data | Schema names stored together with the values (p. 427) |
| XML element | Unit delimited by start/end tags; complex (contains elements) or simple (contains a value) (p. 431) |
| XML attribute | Name/value pair in a start tag describing an element; also used for references (pp. 431, 433) |
| Tree (hierarchical) model | Internal nodes are complex elements, leaves are simple elements (p. 431) |
| Data-centric document | Many small structured items, often from a database, usually with a schema (p. 431) |
| Document-centric document | Mostly text (news, books), few or no structured elements (p. 431) |
| Hybrid document | Structured and textual parts; schema optional (p. 431) |
| Well-formed | XML declaration, single root, properly nested matching tags (p. 433) |
| Valid | Well formed and conforms to a DTD or XML schema (p. 434) |
| DOM | Tree-based API; whole document parsed first (p. 433) |
| SAX | Event-based API with callbacks; suits streaming documents (p. 433) |
| DTD | Document Type Definition: special syntax for nesting, multiplicity, attributes (p. 434) |
| ID / IDREF / IDREFS | Identifier, reference to one ID (like a foreign key), list of references (p. 436) |
| XML Schema | XML-syntax language for structure, types and key constraints (p. 436) |
| XML namespace | Named set of commands, e.g. `xmlns:xsd` bound to the W3C XMLSchema file (p. 440) |
| Shredding (contents as data elements) | Mapping leaf-level data of schema-conforming documents into DBMS tables (p. 442) |
| Publishing XML | Creating customized XML documents from relational data via middleware (p. 442) |
| XPath | Path-expression language selecting nodes or attributes (p. 443) |
| `/` and `//` | Direct child versus descendant at any level (p. 443) |
| FLWOR | FOR, LET, WHERE, ORDER BY, RETURN query form of XQuery (p. 445) |
| Hierarchical view | Tree-shaped XML view over graph-shaped data, fixed by choosing a root (p. 449) |
| Breaking cycles | Replicating entity types in a cycle so the graph becomes a tree (p. 452) |
| SQL/XML | SQL functions such as XMLELEMENT and XMLAGG that output XML (p. 454) |

## Highlights — must know

### The three data categories

| Category | Schema | Example |
|---|---|---|
| Structured | Strict, predefined, enforced by DBMS | COMPANY relational tables |
| Semistructured | Mixed in with the data; optional | Bibliographic references, schemaless XML |
| Unstructured | Very limited type information | Text documents, HTML pages |

### The XML tree model (Figure 13.3, p. 432)

```xml
<?xml version="1.0" standalone="yes"?>
<Projects>
  <Project>
    <Name>ProductX</Name><Number>1</Number><Location>Bellaire</Location><Dept_no>5</Dept_no>
    <Worker><Ssn>123456789</Ssn><Last_name>Smith</Last_name><Hours>32.5</Hours></Worker>
    <Worker><Ssn>453453453</Ssn><First_name>Joyce</First_name><Hours>20.0</Hours></Worker>
  </Project>
  <Project>
    <Name>ProductY</Name><Number>2</Number><Location>Sugarland</Location><Dept_no>5</Dept_no>
    <Worker><Ssn>123456789</Ssn><Hours>7.5</Hours></Worker> <Worker><Ssn>453453453</Ssn><Hours>20.0</Hours></Worker>
    <Worker><Ssn>333445555</Ssn><Hours>10.0</Hours></Worker>
  </Project>
  ...
</Projects>
```

Complex elements: `Projects`, `Project`, `Worker`; the rest are simple (p. 431). Workers carry different subelements.

### DTD (Figure 13.4, pp. 434–436)

| DTD notation | Meaning | XML Schema equivalent |
|---|---|---|
| `e*` | 0 or more: optional multivalued | `minOccurs="0" maxOccurs="unbounded"` |
| `e+` | 1 or more: required multivalued | `minOccurs="1" maxOccurs="unbounded"` |
| `e?` | 0 or 1: optional single-valued | `minOccurs="0"` |
| `e` | exactly once: required single-valued | default |
| `(#PCDATA)`, `(e1 \| e2)` | leaf element (parsed character data); either e1 or e2 | `type="xsd:string"` etc.; — |
| `!ATTLIST` | attributes of an element (`ID`, `IDREF`, `IDREFS`) | `xsd:key` / `xsd:keyref` |

(a) DTD `Projects`:

```xml
<!DOCTYPE Projects [
  <!ELEMENT Projects (Project+)>
  <!ELEMENT Project (Name, Number, Location, Dept_no?, Workers)>
  <!ATTLIST Project ProjId ID #REQUIRED>
  <!ELEMENT Name (#PCDATA)>      <!ELEMENT Number (#PCDATA)>
  <!ELEMENT Location (#PCDATA)>  <!ELEMENT Dept_no (#PCDATA)>
  <!ELEMENT Workers (Worker*)>
  <!ELEMENT Worker (Ssn, Last_name?, First_name?, Hours)>
  <!ELEMENT Ssn (#PCDATA)>       <!ELEMENT Last_name (#PCDATA)>
  <!ELEMENT First_name (#PCDATA)> <!ELEMENT Hours (#PCDATA)>
]>
```

(b) DTD `Company`, illustrating IDREF/IDREFS. The text says `Employee` carries `EmpId` and `DeptId IDREF`; the printed figure labels that ATTLIST `Project`, so it is shown here as `Employee`:

```xml
<!DOCTYPE Company [
  <!ELEMENT Company ((Employee|Department|Project)*)>
  <!ELEMENT Department (DName, Location+)>
  <!ATTLIST Department DeptId ID #REQUIRED>
  <!ELEMENT Employee (EName, Job, Salary)>
  <!ATTLIST Employee
      EmpId ID #REQUIRED
      DeptId IDREF #REQUIRED>
  <!ELEMENT Project (PName, Location)>
  <!ATTLIST Project
      ProjId ID #REQUIRED
      Workers IDREFS #IMPLIED>
  <!ELEMENT DName (#PCDATA)>  <!ELEMENT EName (#PCDATA)>     <!ELEMENT PName (#PCDATA)>
  <!ELEMENT Job (#PCDATA)>    <!ELEMENT Location (#PCDATA)>  <!ELEMENT Salary (#PCDATA)>
]>
```

`DeptId IDREF` works like a foreign key, `Workers IDREFS` like a list of foreign keys, and `#IMPLIED` means optional (p. 436). To validate Figure 13.3 against `proj.dtd`, its first line becomes `<?xml version="1.0" standalone="no"?>` followed by `<!DOCTYPE Projects SYSTEM "proj.dtd">` (p. 435).

### XML Schema (Figure 13.5, pp. 437–439, abridged)

```xml
<?xml version="1.0" encoding="UTF-8" ?>
<xsd:schema xmlns:xsd="http://www.w3.org/2001/XMLSchema">
  <xsd:annotation><xsd:documentation xml:lang="en">Company Schema (Element Approach) ...</xsd:documentation></xsd:annotation>
  <xsd:element name="company">
    <xsd:complexType>
      <xsd:sequence>
        <xsd:element name="department" type="Department" minOccurs="0" maxOccurs="unbounded" />
        <xsd:element name="employee" type="Employee" minOccurs="0" maxOccurs="unbounded" />
        <xsd:element name="project" type="Project" minOccurs="0" maxOccurs="unbounded" />
      </xsd:sequence>
    </xsd:complexType>
    <xsd:unique name="departmentNameUnique">
      <xsd:selector xpath="department" /> <xsd:field xpath="departmentName" />
    </xsd:unique>
    <xsd:key name="employeeSSNKey">
      <xsd:selector xpath="employee" /> <xsd:field xpath="employeeSSN" />
    </xsd:key>
    <xsd:keyref name="departmentManagerSSNKeyRef" refer="employeeSSNKey">
      <xsd:selector xpath="department" /> <xsd:field xpath="departmentManagerSSN" />
    </xsd:keyref>
    <!-- book also has dependentNameUnique (inside employee), projectNameUnique,
         projectNumberKey, departmentNumberKey and five more keyrefs (six in total) -->
  </xsd:element>
  <xsd:complexType name="Department">
    <xsd:sequence>
      <xsd:element name="departmentName" type="xsd:string" />
      <!-- departmentNumber, departmentManagerSSN (xsd:string), departmentManagerStartDate (xsd:date) -->
      <xsd:element name="departmentLocation" type="xsd:string" minOccurs="0" maxOccurs="unbounded" />
    </xsd:sequence>
  </xsd:complexType>
  <!-- also complex types Employee, Project, Dependent, Address, Name, Worker, WorksOn -->
</xsd:schema>
```

| Step | Feature (pp. 440–441) |
|---|---|
| 1–2. Namespaces, annotations | `xmlns:xsd` binds the W3C XMLSchema file and `xsd:` prefixes all schema tags; `xsd:annotation`, `xsd:documentation`, `xml:lang="en"` |
| 3–4. Elements, types, first-level elements | Root `company` as `xsd:complexType` with `xsd:sequence` of `department`, `employee`, `project`; empty elements end in `/>` |
| 5. Occurrences | `type`, `minOccurs`, `maxOccurs` (default exactly one) |
| 6. Keys | `xsd:unique`, `xsd:key`, `xsd:keyref refer=...`, each with `xsd:selector` and `xsd:field` |
| 7. Complex types | Nullable attribute: `minOccurs="0"`; multivalued: `maxOccurs="unbounded"`; needed when keys are declared |
| 8. Composite attributes | Complex types `Address`, `Name`, `Worker`, `WorksOn` |

| | DTD | XML Schema |
|---|---|---|
| Syntax | Special syntax, specialized processors | XML syntax, same processors |
| Data types | Not very general | `xsd:string`, `xsd:date`, `xsd:unsignedInt`, `xsd:float`, ... |
| Ordering | Specified order forced; unordered elements not permitted | Developed to overcome these DTD drawbacks (p. 436) |
| Keys | ID / IDREF / IDREFS | `unique`, `key`, `keyref` (more general, more complex) |

### Approaches to storing XML documents (p. 442)

| Approach | Suits | Notes |
|---|---|---|
| 1. Text in a file system or DBMS text fields | Schemaless, document-centric | DBMS needs a document-processing module |
| 2. Contents as data elements in a DBMS | Collections following one DTD/schema | Mapping algorithms (DBMS module or middleware) design tables and re-create documents; generic table `XDOC(CId, PId, Etag, Val)` if all elements have IDs |
| 3. Native XML DBMS | All XML documents | Tree model, specialized indexing/querying, compression; e.g. Tamino (Software AG), eXcelon, Oracle |
| 4. Publishing from relational databases | Data-centric | Middleware converts relational data to XML |

### XPath (Figure 13.6, p. 444)

```text
1. /company
2. /company/department
3. //employee [employeeSalary gt 70000]/employeeName
4. /company/employee [employeeSalary gt 70000]/employeeName
5. /company/project/projectWorker [hours ge 20.0]
```

- (1) The whole document, also written `doc(www.company.com/info.XML)/company`; (2) all department elements with their subtrees, in document order; (3) employeeName children of employee nodes at any level with employeeSalary > 70000; (4) is the same with the full path; (5) projectWorker nodes under /company/project with hours of 20.0 or more. `/company/*` returns all children of the root (p. 444).

### XQuery FLWOR (pp. 445–447)

```text
FOR      <variable bindings to individual nodes (elements)>
LET      <variable bindings to collections of nodes (elements)>
WHERE    <qualifier conditions>
ORDER BY <ordering specifications>
RETURN   <query result specification>
```

FOR and LET appear zero or more times, WHERE and ORDER BY at most once, RETURN exactly once (p. 445). Book example: names and hours of employees working more than 20 hours per week on project 5, ascending by hours.

```text
LET $d := doc(www.company.com/info.xml)
FOR $x IN $d/company/project[projectNumber = 5]/projectWorker,
    $y IN $d/company/employee
WHERE $x/hours gt 20.0 AND $y.ssn = $x.ssn
ORDER BY $x/hours
RETURN <res> $y/employeeName/firstName, $y/employeeName/lastName, $x/hours </res>
```

Variables start with `$`; LET binds `$d` to the document; FOR makes `$x` range over project-5 workers and `$y` over employees; WHERE holds a selection plus a join on ssn (pp. 445–446). Figure 13.7 shows the same salary query two ways (qualifier in the path versus WHERE); its third query is the join above without LET (p. 447):

```text
1. FOR $x IN doc(www.company.com/info.xml)//employee [employeeSalary gt 70000]/employeeName
   RETURN <res> $x/firstName, $x/lastName </res>
2. FOR $x IN doc(www.company.com/info.xml)/company/employee
   WHERE $x/employeeSalary gt 70000
   RETURN <res> $x/employeeName/firstName, $x/employeeName/lastName </res>
```

### Extracting XML from relational databases (pp. 447–453)

Hierarchical views over the subset COURSE–SECTION–STUDENT (Figure 13.9):

| Root | Hierarchy | Grade migrates to | Consequence |
|---|---|---|---|
| COURSE (Figs. 13.10, 13.11) | course → section → student | STUDENT | A student taking several sections is replicated under each, with that section's grade |
| STUDENT (Figs. 13.12, 13.13) | student → section, merged with its course (N:1) | SECTION | Course/section info replicated under each student |
| SECTION (Fig. 13.14) | section, merged with course → student | STUDENT | Another structure; many views are possible |

In Figure 13.11 (p. 450) the schema nests `course` (cname, cnumber) → `section` (secnumber, year, quarter) → `student` (ssn, sname, class, grade), each with `minOccurs="0" maxOccurs="unbounded"`. Figure 13.13 (p. 451) nests `student` (ssn, sname, class) → `section` (secnumber, year, quarter, cnumber, cname, grade).

Breaking cycles (p. 452): using all of Figure 13.8 with STUDENT as root gives a lattice. Replicate INSTRUCTOR (INSTRUCTOR teaches sections, INSTRUCTOR1 works in a department), then COURSE (COURSE1 is the course of a section, COURSE is offered by a department). Further merging may follow before writing the XML schema. Steps after choosing the hierarchy (p. 453): (1) write the SQL query for the needed data; (2) restructure the flat result into the XML tree; (3) select one object (e.g. one student) or several/all objects per document.

### SQL/XML functions (pp. 454–455)

| Function | Purpose |
|---|---|
| XMLELEMENT | Tag name for a complex element or a single column |
| XMLFOREST | Several elements from listed columns; unrenamed columns use the column name |
| XMLAGG | Groups several elements as subelements of a parent |
| XMLROOT | Formats the result as a document with a single root |
| XMLATTRIBUTES | Creates attributes on result elements |

```sql
-- X1  result: <lastname>Smith</lastname>
SELECT XMLELEMENT (NAME "lastname", E.LName)
FROM EMPLOYEE E WHERE E.Ssn = '123456789';
-- X2  result: <employee><ln>Smith</ln><fn>John</fn><sal>30000</sal></employee>
SELECT XMLELEMENT (NAME "employee",
         XMLFOREST (E.Lname AS "ln", E.Fname AS "fn", E.Salary AS "sal"))
FROM EMPLOYEE AS E WHERE E.Ssn = '123456789';
-- X3  department 4 employees under root dept4emps
SELECT XMLROOT (
         XMLELEMENT (NAME "dept4emps",
           XMLAGG (XMLELEMENT (NAME "emp", XMLFOREST (Lname, Fname, Salary))
                   ORDER BY Lname)))
FROM   EMPLOYEE
WHERE  Dno = 4;
```

Result of X3, well formed because XMLROOT gives a single root (p. 455):

```xml
<dept4emps>
  <emp><Lname>Jabbar</Lname><Fname>Ahmad</Fname><Salary>25000</Salary></emp>
  <emp><Lname>Wallace</Lname><Fname>Jennifer</Fname><Salary>43000</Salary></emp>
  <emp><Lname>Zelaya</Lname><Fname>Alicia</Fname><Salary>25000</Salary></emp>
</dept4emps>
```

## Illustrations

Figure 13.3 as a tree (cf. Figure 13.1); bracketed nodes are complex elements, the rest are simple elements and values:

```text
                         [Projects]
                     /               \
              [Project]              [Project]  ...
     /     /      |      \       \          \
  Name  Number Location Dept_no [Worker]     [Worker]
   |      |       |        |    /   |   \     /   |    \
ProductX  1   Bellaire     5  Ssn Last_ Hours Ssn First_ Hours
                               |  name   |     |   name    |
                       123456789 Smith 32.5 453453453 Joyce 20.0
```

## Common pitfalls

- Confusing XML attributes with database attributes; in XML they describe elements, as in HTML (pp. 430–431).
- Assuming well formed means valid; validity also requires conformance to a DTD or XML schema (p. 434).
- Mixing up `/` (direct child) and `//` (descendant at any level), or expecting XPath to separate conditions from results; that is what XQuery's FLWOR adds (p. 445).
- Forgetting that hierarchical views replicate data, e.g. a student repeated under every section taken (p. 450).
- Leaving `standalone="yes"` when the document should be checked against a DTD; use `"no"` plus a DOCTYPE (pp. 433, 435).

## Self-check

1. Why is semistructured data called self-describing, and how does it differ from the object model?
2. What makes an XML document well formed, and what more is needed for validity?
3. What do `*`, `+` and `?` mean in a DTD, and how are they expressed in XML Schema?
4. Which XML Schema tags correspond to unique, primary key and foreign key constraints?
5. What does `//employee [employeeSalary gt 70000]/employeeName` return?
6. Which FLWOR clauses are optional and which is mandatory?
7. How are cycles removed when converting an ER/relational subset into an XML tree?

<details><summary>Answers</summary>

1. Schema names are stored with the data values; unlike the object model, schema information is intermixed with the data and no predefined schema is required (pp. 427–428).
2. An XML declaration, a single root and properly nested matching start/end tags; validity also requires following a DTD or XML schema (pp. 433–434).
3. Zero or more, one or more, zero or one; XML Schema uses `minOccurs`/`maxOccurs`, default exactly one (pp. 434, 441).
4. `xsd:unique`, `xsd:key`, `xsd:keyref` (p. 441).
5. employeeName children of employee elements at any level whose employeeSalary exceeds 70000 (p. 444).
6. FOR and LET: zero or more; WHERE and ORDER BY: optional, at most once; RETURN: exactly once (p. 445).
7. Replicate the entity types in the cycle (INSTRUCTOR/INSTRUCTOR1, COURSE/COURSE1) so each copy represents one relationship, then optionally merge (p. 452).

</details>
