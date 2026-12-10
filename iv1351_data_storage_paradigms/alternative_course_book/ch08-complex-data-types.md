# Chapter 8 — Complex Data Types

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Three: Application Design and Development · pp. 365–401
> **IV1351 relevance:** **Outside / supporting.** Semi-structured data (JSON, XML) and RDF give background for the NoSQL part of the course; object-relational and spatial data are outside the syllabus.
> **Main course book:** Elmasri & Navathe [Ch 12](../course_book/ch12-object-and-object-relational-databases.md) (object and object-relational), [Ch 13](../course_book/ch13-xml.md) (XML), [Ch 24](../course_book/ch24-nosql-and-big-data-storage.md) (NoSQL, document stores, graph), [Ch 26](../course_book/ch26-enhanced-data-models.md) (spatial), [Ch 27](../course_book/ch27-information-retrieval-and-web-search.md) (text / IR).

## At a glance

- The core relational model requires **atomic** values; multivalued, composite and other complex types are disallowed. Many applications find that restriction causes more problems than it solves, so the chapter covers four widely used non-atomic kinds of data: semi-structured, object-based, textual and spatial (p. 365).
- **Semi-structured data** has complex structure and a schema that changes often. The relational model has been extended with **flexible schemas** (wide column, sparse column), **multivalued types** (sets, multisets, maps, arrays) and **nested types**. JSON and XML are the two main flexible, tree-structured representations, used above all for **data exchange** (pp. 365–368).
- **JSON** has integers, reals, strings, arrays and objects. SQL dialects can store a JSON type, build JSON from rows (`json_build_object`, `json_agg`, `FOR JSON AUTO`) and extract values with path constructs (`v->'ID'`). Syntax depends entirely on the system (pp. 368–370). **XML** marks text up with paired tags; SQL can store an XML type, build XML with `XMLAGG`, and extract parts with **XPath** path expressions. XQuery exists but has seen limited adoption (pp. 370–372).
- **RDF** represents data as **triples** (subject, predicate, object), either (ID, attribute-name, value) or (ID1, relationship-name, ID2), which form a graph called a **knowledge graph**. **SPARQL** queries it with triple patterns whose shared variables act as joins. N-ary relationships need **reification** or **quads** (pp. 372–376).
- **Object orientation** is integrated in three ways: object-relational databases, object-relational mapping (ORM), and object-oriented databases. The book covers the first two: user-defined types, type and table inheritance, reference types with `->` path expressions and `deref`, and ORMs such as Hibernate, Django and SQLAlchemy (pp. 376–382).
- **Textual data**: keyword queries, relevance ranking with **TF–IDF**, `r(d, Q) = Σ TF(d, t) ∗ IDF(t)`, stop words, proximity, **PageRank** `P[j] = δ/N + (1 − δ) ∗ Σ T[i, j] ∗ P[i]` with δ usually 0.15, **precision** and **recall** (often @K), and keyword search over structured data and knowledge graphs (pp. 382–387).
- **Spatial data**: geographic (round-earth latitude/longitude/elevation) vs geometric (Euclidean X, Y, Z). Representations of line segments, polylines, polygons and triangulation; OGC types such as `LINESTRING` and `POLYGON`; design (CAD) databases; raster vs vector geographic data and TIN; region, nearness/nearest-neighbor and spatial-graph queries and the spatial join (pp. 387–394).

## Section by section

### Chapter introduction

- The relational model is used for a large number of domains, but its requirement that values be atomic rules out multivalued, composite and other complex types. The chapter discusses semi-structured data, object-based data, textual data and spatial data (p. 365).

### 8.1 Semi-structured Data

- Relational designs have tables with a fixed number of attributes, each holding an atomic value. Schema changes such as adding an attribute are rare and may require application code changes. This suits many organizational applications (p. 365).
- Other domains store more complex data whose schema changes often, for example fast-evolving web applications. Example: a **user profile** used by several applications, with frequent additions of attributes, and an attribute holding a **set of interests** used to pick articles to show. The set could be stored normalized in a separate relation, but a set data type gives significantly more efficient access (p. 365).
- **Data exchange** is another, perhaps even more important, motivation. A popular architecture is a **web service** that returns data, plus application code (a mobile app or JavaScript in the browser) that displays it and handles interaction. Running on the client gives very responsive interfaces, unlike early web interfaces where servers sent HTML. The key need is to exchange and process complex data efficiently between backend and client; JSON and XML are the widely adopted models for this (pp. 365–366).

**8.1.1 Overview of Semi-structured Data Models**

- The relational model has been extended in several ways for the storage and exchange needs of modern applications (p. 366).
- **8.1.1.1 Flexible Schema.** A **wide column** representation lets each tuple have a different set of attributes, and new attributes can be added as needed. A more restricted form is the **sparse column** representation: a fixed but very large number of attributes, each tuple using only those it needs and leaving the rest null (p. 366).
- **8.1.1.2 Multivalued Data Types.** Many databases store **sets, multisets or arrays** as attribute values. Example set of topics of interest: `{ basketball, La Liga, cooking, anime, Jazz }`. It could be normalized (Section 6.7.2), but that gives no benefit here because lookups are always by user, and normalization would significantly increase storage and query overhead (p. 366).
- A **key-value map** (a **map**) is a set of (key, value) pairs in which each key occurs in at most one element. E-commerce product specifications differ per product and fit a map: `{ (brand, Apple), (ID, MacBook Air), (size, 13), (color, silver) }`. Methods: `put(key, value)` adds a pair, `get(key)` retrieves the value, `delete(key)` deletes the pair (pp. 366–367).
- **Arrays** matter for scientific and monitoring applications: images are two-dimensional arrays of pixels; sensor readings at regular intervals form an array. Storing a stream of readings as an array takes far less space than one tuple per (time, reading): the time attribute is inferred from the offset, per-tuple overhead is avoided, and, most importantly, compression can be applied (p. 367).
- Multivalued attributes were proposed early; the model was called the **non first-normal-form (NFNF)** data model. Oracle and PostgreSQL support set and array types (p. 367).
- An **array database** gives specialized support for arrays: efficient compressed storage and query-language extensions for array operations. Examples: Oracle GeoRaster, the PostGIS extension of PostgreSQL, the SciQL extension of MonetDB, and SciDB (p. 367).
- **8.1.1.3 Nested Data Types.** Attributes may be structured, directly modelling E-R composite attributes (for example `name` with `firstname` and `lastname`), alongside sets, arrays and maps. These form a hierarchy of types, hence **nested data types**. Many databases support them as part of object-oriented support (Section 8.2) (p. 367).
- JSON and XML, like the wide-table approach, give flexibility in which attributes a record has and their types, but they also allow objects to have sub-objects, so **each object corresponds to a tree structure** (pp. 367–368).
- Because they package many pieces of information about a business object into one structure, both are widely accepted for data exchange. JSON is widely used between backends and user-facing parts (mobile and web apps), and for storing complex objects that collect data about one user into one large object, sometimes called a **document**, so data can be retrieved without joins. XML is older and used for configuration and other information, and for data exchange (p. 368).
- **8.1.1.4 Knowledge Representation.** AI has long tried to represent human knowledge, with facts and rules about facts. The web created a need for knowledge bases with potentially billions of facts. **RDF** has far fewer features than earlier representations but is better suited to very large volumes. Like the E-R model, it models objects with attributes and relationships; it can be viewed as a set of triples or as a graph (objects and attribute values as nodes, relationships and attribute names as edges) (p. 368).

**8.1.2 JSON**

- **JavaScript Object Notation (JSON)** is a textual representation of complex data types, widely used to transmit data between applications and to store complex data. It supports the primitive types integer, real and string, plus **arrays** and **objects** (collections of (attribute name, value) pairs) (p. 368).
- Objects need not follow a fixed schema, so they are basically key-value maps with attribute names as keys. An array can be thought of as a map from integer offsets to values; the square-bracket syntax is just a convenient way to create such maps (p. 368). Figure 8.1 shows instructor 22222, Albert Einstein (p. 369); see Highlights.
- JSON is today the primary representation for communication between applications and web services (Section 9.5.2). Parameters are passed as simple values or, when complex, as JSON, and results come back as JSON. Example: an email interface calls web services to authenticate the user, fetch email headers, fetch an email body, send email, and so on (pp. 368–369).
- Libraries convert easily between JSON and the object representations of JavaScript, Java, Python, PHP and other languages, which has played a significant role in JSON's spread (p. 369).
- Drawbacks: JSON is **verbose**, taking more space than a relational representation, and **parsing** text to retrieve fields can be very CPU intensive. Compressed representations that also allow retrieval without parsing are popular for storage, e.g. **BSON** (Binary JSON) (p. 369).
- **SQL extensions for JSON** (pp. 369–370):
  - JSON data can be stored as a **JSON data type**.
  - SQL can **generate JSON** from relational data: per row (PostgreSQL `json_build_object()`), or from a collection of rows by aggregation (PostgreSQL `json_agg`; Oracle `json_objectagg` and an aggregate the book prints as `json_arraytagg`, which creates a JSON array with objects in a specified order; SQL Server `FOR JSON AUTO`, which formats a query result as a JSON array with one element per row).
  - SQL can **extract** data with path constructs: PostgreSQL `v->'ID'`; Oracle uses `.` instead of `->`; SQL Server uses `JSON_VALUE(value, path)`.
- The exact syntax and semantics depend entirely on the database system (p. 370).

**8.1.3 XML**

- XML adds **tags** in angle brackets to mark up a textual representation. Tags come in pairs, `<tag>` and `</tag>`, delimiting the text they refer to, e.g. `<title>Database System Concepts</title>`. Relation and attribute names can serve as tags to represent relational data (the `course` CS-101 example) (p. 370).
- Unlike a relational schema, new tags are easy to introduce, and with suitable names the data are **"self-documenting"**. Tags also create **hierarchical structures**, which the relational model cannot, important for business objects exchanged between organizations such as bills and purchase orders (p. 371).
- Figure 8.2 is a purchase order (p. 371); the nested representation puts all of it in a single document. XML gives a standard way to tag data, but the two organizations must agree on which tags appear and what they mean (pp. 371–372).
- **XQuery** was developed to query XML (details in Chapter 30). Unlike SQL, its adoption has been relatively limited (p. 372).
- **SQL extensions for XML** (p. 372): XML can be stored as an **XML data type**; SQL can generate XML from rows and from collections of rows with the **`XMLAGG`** aggregate, useful for packaging related data into one document to send to another application; SQL can extract data from an XML value, e.g. with the **XPath** language, which supports "path expressions" that extract desired parts of a document. More in Chapter 30.

**8.1.4 RDF and Knowledge Graphs**

- The **Resource Description Framework (RDF)** is a data representation standard based on the entity-relationship model (p. 372).
- **8.1.4.1 Triple Representation.** Data is a set of triples of two forms: (ID, attribute-name, value) and (ID1, relationship-name, ID2). IDs identify entities, which RDF calls **resources**. RDF supports **only binary relationships**, not general n-ary ones. The parts of a triple are **subject**, **predicate** and **object** (p. 372).
- Figure 8.3 gives triples for part of the University database (p. 373); see Highlights. Attribute values are quoted, identifiers are not, and predicates are unquoted. Type information comes from **`instance-of`**; 10101 is an instructor and 00128 a student. The Comp. Sci. department's identifier is `comp_sci`. Because `section` has a composite key, a new identifier `sec1` is created. Departments are relationships `inst_dept`, `stud_dept`, `course_dept`; the classroom is a relationship to object `packard-101`; the course of a section is `sec_course` (pp. 373–374).
- Type-subtype relationships can be represented as **subtype** edges between type objects. Unlike E-R and relational schemas, RDF makes it easy to add new attributes to an object and new types of relationships (p. 374).
- **8.1.4.2 Graph Representation of RDF.** Entities and attribute values are nodes; attribute names and relationships are labelled edges. Figure 8.4 draws objects as ovals and values as rectangles and omits `instance-of` edges (p. 374).
- A representation using the RDF graph model (or variants and extensions) is a **knowledge graph**. One use is storing facts harvested from Wikipedia, Wikidata and other web sources, such as "Washington, D.C. is the capital of U.S.A.", an edge labelled `capital-of`. "Which city is the capital of the U.S.A.?" is answered by finding a `capital-of` edge to U.S.A., optionally checking an `instance-of` edge to type City (pp. 374–375).
- **8.1.4.3 SPARQL.** A query language for RDF based on **triple patterns**: triples that may contain variables such as `?cid`. Shared variables across patterns enforce join conditions. Unlike SQL, the **predicate can be a variable**. SPARQL also has aggregation, optional joins (similar to outer joins) and subqueries (pp. 375–376).
- **8.1.4.4 Representing N-ary Relationships.** Edges model only binary relationships. Knowledge graphs have been extended, e.g. with **temporal information**: if the U.S. capital changed to New York in 2050, there would be two facts, one for the period ending in 2050 and one for after (p. 376).
- As in Section 6.9.4, an n-ary relationship is represented by an **artificial entity** for each tuple linked to every participant. Example: e1 records that Barack Obama was president of the U.S.A. from 2008 to 2016, with `person` and `country` edges and `president-from` / `president-till` attribute edges to 2008 and 2016. If years were entities, those edges would be relationships (p. 376).
- This resembles E-R **aggregation** (Section 6.8.5) and is called **reification** in RDF; the extra information, such as validity period, acts as **qualifiers** of the edge. Other models add a fourth attribute, the **context**, giving **quads**; the relationship stays binary but a context entity can carry attributes such as valid time (p. 376).
- Knowledge bases with RDF/knowledge-graph representations include **Wikidata, DBPedia, Freebase and Yago**, plus many domain-specific ones. The **linked open data** project aims to make such graphs open and to link them, so queries can draw inferences across several graphs (p. 376).

### 8.2 Object Orientation

- The **object-relational data model** extends the relational model with a richer type system, including complex types and object orientation. SQL has been extended to match, trying to preserve the relational foundations, especially **declarative access**, while increasing modelling power (pp. 376–377).
- Applications in Java, Python or C++ must translate data between the language's types and the relational model on every fetch and store. Extending the database's type system alone does not solve this, and writing access in a different language (SQL) adds work, so direct language access to data is desirable (p. 377).
- **Three approaches** (p. 377):
  1. an **object-relational database system**, adding OO features to a relational system;
  2. automatic conversion between the language's native objects and relational storage, specified by an **object-relational mapping**;
  3. an **object-oriented database system**, natively supporting an OO type system with direct access from the language.
- The book covers only the first two. Object-oriented databases offer better language integration but have not seen much success because (1) declarative querying is very important for efficient access and imperative languages do not support it, and (2) direct pointer access increased the risk of database corruption from pointer errors (p. 377).

**8.2.1 Object-Relational Database Systems**

- **8.2.1.1 User-Defined Types.** SQL object extensions allow **structured user-defined types**, references to them, and tables of tuples of such types: `create type Person (...) ref from(ID); create table people of Person;` (p. 378). Footnote 1: structured types differ from the simpler "distinct" types of Section 4.5.5.
- Array and table types are widely supported but syntax varies: PostgreSQL `integer[]` (size not prespecified), Oracle `varray(10) of integer`, and SQL Server table-valued types (`create type interest as table (...)`) (p. 378).
- Types may have **methods**; only a few systems, such as Oracle, support this, and the book omits the details (p. 378).
- **8.2.1.2 Type Inheritance.** `create type Student under Person (degree varchar(20));` and `create type Teacher under Person (salary integer);`. Both inherit ID, name and address. Student and Teacher are **subtypes** of Person, which is their **supertype**. Methods are inherited too, and a subtype can redefine a method (p. 379).
- **8.2.1.3 Table Inheritance.** A table can be declared a **subtable** of another, corresponding to E-R specialization/generalization. PostgreSQL uses `inherits people`; SQL:1999 (and Oracle) requires table types first and uses `create table students of Student under people;` (p. 379).
- Every tuple in `students` or `teachers` is **implicitly present in `people`**. A query on `people` finds tuples of the subtables but can access only attributes present in `people`. `only people` finds tuples in `people` but not in its subtables (p. 380).
- **8.2.1.4 Reference Types in SQL.** Oracle and some others support reference types. By default SQL assigns system-defined tuple identifiers, but `ref from(ID)` uses an existing primary key as the reference. `head ref(Person) scope people` declares a reference; the **`scope`** clause completes the foreign-key definition from `departments.head` to `people` (pp. 380–381).
- With `ref from(ID)`, inserting `('CS', '12345')` works because ID is the reference. With system-generated references, `ref(r)` retrieves the identifier for a table name or alias `r`. Since most systems do not allow subqueries in `insert … values`, the book inserts with `null` and then sets `head` with an `update` (p. 381).
- SQL:1999 dereferences with **`->`**: `head->name` is a **path expression**. References **hide joins**; without them, `head` would be a foreign key and an explicit join of `departments` and `people` would be needed. **`deref(head).name`** returns the referenced tuple and accesses its attribute (p. 381).

**8.2.2 Object-Relational Mapping**

- **ORM** systems let a programmer define a mapping between tuples in relations and objects in the programming language (p. 381).
- Objects are retrieved by a selection condition on their attributes; data are fetched and objects built per the mapping. The program updates, creates or deletes objects and issues **save**; the mapping then updates, inserts or deletes tuples (p. 382).
- Goal: give programmers an object model while keeping a robust relational database underneath. Operating on **cached** objects can give significant performance gains. ORMs provide **query languages on the object model**, translated into SQL (p. 382).
- Fringe benefit: the same high-level code runs on many databases because the ORM hides minor SQL differences, which eases **migration** (p. 382).
- Drawback: significant inefficiency for **bulk updates** and for **complex queries written in the imperative language**. The database can be updated directly, or complex queries written in SQL, where such problems appear (p. 382).
- Benefits exceed drawbacks for many applications. **Hibernate** (Java) and **Django** and **SQLAlchemy** (Python) are widely used; Section 9.6.2 has more (p. 382).

### 8.3 Textual Data

- Textual data is unstructured text. **Information retrieval** generally means querying unstructured text, organized as **documents**. In a database a text-valued attribute is a document; on the web, each page is (p. 382).

**8.3.1 Keyword Queries**

- Desired documents are described by keywords, e.g. "database system", or "stock" and "scandal". Typically all words in a document are its keywords. A **keyword query** retrieves documents whose keyword set contains **all** the query keywords (p. 383).
- The simplest system returns all documents containing all keywords. More sophisticated systems **estimate relevance** using keyword occurrences and hyperlink information and return documents in that order (p. 383).
- Keyword retrieval also works for video and audio with descriptive keywords or **tags** (title, director, actors, genre) (p. 383).
- **Web search engines** are at core IR systems: they crawl and store pages and answer keyword queries. They now try to satisfy the information need behind a query: "cricket" may show recent match scores; "New York" may show a map and images (p. 383).

**8.3.2 Relevance Ranking**

- Most web keyword queries match hundreds of thousands of documents, which are not equally relevant. Systems estimate relevance and return only highly ranked documents. It is not an exact science, but some approaches are well accepted (p. 383).
- **8.3.2.1 Ranking Using TF-IDF.** A **term** is a keyword in a document or a query. Raw occurrence counts are a poor indicator: they depend on document length, and 10 occurrences need not mean 10 times as relevant. TF(d, t) uses a log of the length-normalized count; see Highlights (p. 384).
- Refinements: a term in the title, author list or abstract makes the document more relevant; a late first occurrence makes it less relevant. In IR the relevance of a document to a term is called **term frequency (TF)** whatever the formula (p. 384).
- For multiple keywords, measures are combined, simply by adding. But terms differ: for "database" (frequent) and "Silberschatz" (rare), a document with only "Silberschatz" should rank above one with only "database". **Inverse document frequency (IDF)** weights fix this (p. 384). User-specified query weights w(t) can multiply TF (p. 385).
- **Stop words**: about 100 of the most common words ("and", "or", "a") with extremely low IDF are ignored at indexing and dropped from queries (p. 385).
- **Proximity**: documents where the terms occur close together rank higher; r(d, Q) can be modified for this (p. 385).
- Systems return documents in descending relevance, usually only the first few, letting users request more (p. 385).
- **8.3.2.2 Ranking Using Hyperlinks.** Hyperlinks give a query-independent importance; documents linked from many others are more important. Google's **PageRank** measures a page's popularity from the popularity of pages that link to it; it gave results so much better that Google quickly became the most widely used engine (p. 385).
- Pages pointed to by many pages, or by pages with high PageRank, are more likely to be visited and get higher PageRank. The definition is circular and expressed as linear equations over a **jump probability matrix** T, solved iteratively (pp. 385–386); see Highlights.
- PageRank is **static**, independent of the query, and combined with TF–IDF scores. Other popularity signals: how often a site is visited, the fraction of times users click a returned page, and keywords in **anchor text** of links to a page, which get a higher term frequency (p. 386).

**8.3.3 Measuring Retrieval Effectiveness**

- **Precision**: the percentage of retrieved documents that are actually relevant. **Recall**: the percentage of relevant documents that were retrieved. Users stop after some number of answers (say 10 or 20), so both are measured **"@K"**, e.g. precision@10, recall@20 (p. 386).

**8.3.4 Keyword Querying on Structured Data and Knowledge Graphs**

- Users who do not know the schema or SQL struggle with structured data, so keyword queries have been extended to structured and semi-structured data (p. 386).
- One approach models data as a **graph**: tuples are nodes; foreign-key and other connections are edges. A keyword query finds tuples containing the keywords and **connecting paths** between them. "Zhang Katz" may find student Zhang and instructor Katz linked via `advisor`, or Zhang taking a course taught by Katz (pp. 386–387).
- Answers are not fully defined and must be ranked, based on lengths of connecting paths, directions and weights of edges, and popularity ranks of tuples from foreign-key links (p. 387).
- Knowledge graphs help with text too: entity identifiers annotate mentions in documents. "Stonebraker developed PostgreSQL" is linked to the entity "Michael Stonebraker"; the graph records that he won the Turing award; so "turing award postgresql" can be answered from document plus graph. Footnote 2: the graph may already record that he developed PostgreSQL, but much information exists only in documents. Web search engines use large knowledge graphs in addition to crawled documents (p. 387).

### 8.4 Spatial Data

- Spatial support lets a database efficiently store, index and query data by spatial location (p. 387). Two especially important types:
  - **Geographic data**: road maps, land-usage maps, topographic elevation maps, political boundary maps, land-ownership maps. **Geographic information systems** are special-purpose databases for it. It uses a **round-earth** coordinate system: latitude, longitude, elevation (p. 387).
  - **Geometric data**: how objects such as buildings, cars or aircraft are constructed, in 2-D or 3-D **Euclidean** space with X, Y, Z coordinates (p. 388).
- Supported by Oracle Spatial and Graph, PostGIS, SQL Server and IBM DB2 Spatial Extender. Indexing and query processing are in Chapters 14 and 15. Syntax varies, but the **Open Geospatial Consortium (OGC)** standard is increasingly supported (p. 388).

**8.4.1 Representation of Geometric Information**

- Figure 8.5 shows normalized representations; there are several other ways (p. 388).
- A **line segment** is its two endpoints (in a map, latitude and longitude). A **polyline** (**linestring**) is a connected sequence of segments, stored as the list of endpoints in order. Arbitrary curves are approximated by polylines, which suits roads whose width is small relative to the map. Some systems also have **circular arcs** (p. 388).
- A **polygon** is the ordered list of its vertices, which specifies the boundary. Alternatively it is divided into triangles, **triangulation**; any polygon can be triangulated, and each triangle carries the polygon's identifier. Circles and ellipses have their own types or are approximated by polygons (p. 388). Footnote 3: some references say *closed polygon* for polygon and *open polygon* for polyline.
- List-based representations are non-first-normal-form and convenient for query processing. For fixed-size 1NF tuples, give the polyline an identifier and store each segment as a tuple carrying it; triangulation likewise gives a 1NF representation of polygons (pp. 388–389).
- In 3-D, points get a z component; planar figures change little. Tetrahedrons and cuboids are represented like triangles and rectangles. Arbitrary **polyhedra** are divided into tetrahedrons, or listed by faces, each a polygon, with an indication of which side is inside (p. 389).
- SQL Server and PostGIS have **geometry** and **geography** types with subtypes point, linestring, curve, polygon and collections multipoint, multilinestring, multicurve, multipolygon. OGC textual forms are converted with `ST_GeometryFromText()` and `ST_GeographyFromText()`; `ST_Union()` and `ST_Intersection()` return objects of the same type (p. 390).
- Road segments interconnect into a **spatial network** (**spatial graph**): vertices with spatial locations, edges with information such as distance, number of lanes and average speed at different times of day (p. 390).

**8.4.2 Design Databases**

- **CAD** systems traditionally kept data in memory while editing and wrote it to a file at the end. Drawbacks: the cost (programming complexity and time) of transforming between forms, and reading a whole file even when only part is needed. Large designs (a large-scale integrated circuit, an entire airplane) may not fit in memory. OO databases were largely motivated by CAD; they represent components as objects and connections as the design's structure (p. 390).
- Objects are mostly geometric. Complex 2-D objects come from simple ones by **union, intersection and difference**; complex 3-D objects likewise from spheres, cylinders and cuboids (Figure 8.6). 3-D surfaces may use **wireframe models** made of line segments, triangles and rectangles (p. 390).
- Nonspatial information (such as material) uses standard modelling; the book covers only spatial aspects (pp. 390–391).
- Retrieving the part of a design in a region of interest uses **spatial-index structures** (Section 14.10.1), which are multidimensional rather than the one-dimensional ordering of B+-trees (p. 391).
- **Spatial-integrity constraints** such as "two pipes should not be in the same location" prevent interference errors that, in manual design, are found only at prototype time and are expensive to fix. Checking them also needs efficient multidimensional indices (p. 391).

**8.4.3 Geographic Data**

- Geographic data differs from design data. Maps and satellite images are typical; maps carry location information (boundaries, rivers, roads) and detail such as elevation, soil type, land usage and annual rainfall (p. 391).
- **8.4.3.1 Applications of Geographic Data.** Online map and navigation services; distribution networks of utilities (telephone, electric power, water); land usage for ecologists and planners; land records. Utility databases matter because work by one utility can damage another's buried cables and pipes; geographic databases plus GPS help avoid this (pp. 391–392).
- **8.4.3.2 Representation of Geographic Data.** Two types (p. 392):
  - **Raster data**: bitmaps or pixel maps in two or more dimensions, e.g. a satellite image, plus its location (e.g. latitude and longitude of its corners) and resolution (total pixels or, more commonly, area per pixel). Often stored as fixed-size **tiles**, with a separate tile set per **zoom level**. Can be 3-D (temperature at different altitudes) and have a time dimension.
  - **Vector data**: built from points, line segments, polylines, triangles and other polygons in 2-D, and cylinders, spheres, cuboids and other polyhedrons in 3-D. Points are latitude/longitude, plus elevation where relevant. Roads are polylines; lakes, states and countries are complex polygons; rivers are complex curves or polygons depending on whether width matters.
- Region information such as annual rainfall can be an array (raster), possibly compressed, or a **quadtree** (Section 24.4.1). Or it can be vector polygons, each a region of equal value. Vector is more compact in some applications and more accurate for roads, where pixels lose precision, but unsuitable for intrinsically raster data such as satellite images (pp. 392–393).
- **Topographical** information (elevation) can be raster, vector polygons of approximately equal elevation, or a **triangulated irregular network (TIN)**: triangles with latitude, longitude and elevation at each corner, compact and useful for 3-D views (p. 393).
- GIS systems hold both raster and vector data and merge them: a map is several **layers** displayed bottom to top, e.g. roads over a satellite image in a **hybrid display**. Vector data may be converted to raster before sending to a browser, so it displays even with JavaScript disabled, and to stop users extracting the vector data. Google Maps and Bing Maps offer **APIs** for application-specific overlays, e.g. restaurants of a given cuisine (p. 393).

**8.4.4 Spatial Queries**

- **Region queries**: objects partially or fully inside a region, e.g. all retail shops within a town's boundaries. PostGIS predicates `ST_Contains()`, `ST_Overlaps()`, `ST_Disjoint()`, `ST_Touches()`; SQL Server has equivalents with slightly different names. With `shop(location point)` and a polygon, `ST_Contains()` retrieves the shops in it (pp. 393–394).
- **Nearness queries**: objects near a location, e.g. restaurants within a given distance. The **nearest-neighbor query** asks for the object nearest a point, e.g. the nearest gasoline station, with no distance limit needed. `ST_Distance()` gives the minimum distance between objects; nearest neighbors are objects with minimum distance (p. 394).
- **Spatial graph queries**: e.g. the shortest path between two locations by road or train network; ubiquitous in navigation (p. 394).
- **Spatial join**: intersecting regions of two spatial relations (e.g. rainfall and population density) with location as the join attribute; the result is pairs of intersecting objects or their intersection regions. `ST_Contains()` or `ST_Overlaps()` serve as join predicates (p. 394).
- Queries often mix spatial and nonspatial conditions: the nearest restaurant with vegetarian selections charging less than $10 for a meal (p. 394).

### 8.5 Summary

- Many domains need more complex data than fixed-attribute tables. SQL extensions add collection-valued attributes, inheritance and tuple references while preserving declarative access (p. 394).
- Semi-structured data has complex data whose schema changes often; the web-service architecture drives it; the relational model has been extended with per-tuple attribute sets, non-atomic values and structured attributes (p. 395).
- JSON is a textual representation for transmitting and storing complex data. XML gives flexibility in a record's attributes and their types. RDF is based on the E-R model and has a natural graph interpretation; SPARQL queries it with triple patterns (p. 395).
- Object orientation brings inheritance with subtypes and subtables, and tuple references. Object-relational systems give relational users a migration path to OO features (p. 395).
- **ORM** systems give an object view of relational data. Objects are **transient**, with **no notion of persistent object identity**; they are created on demand from relational data, and updates to objects update the relational data. ORMs are widely adopted, unlike persistent programming languages (p. 395).
- IR systems use a simpler data model than databases but more powerful querying within it. Queries cannot be stated precisely, so answers are ordered by relevance using term frequency, inverse document frequency and popularity ranking (p. 396).
- Spatial data: geometric and geographic types with points, linestrings and polygons; region, nearest-neighbor and spatial graph queries are common (p. 396).

## Key terms

| Term | Meaning |
|---|---|
| Wide column representation | Each tuple may have a different set of attributes; new attributes added as needed (p. 366) |
| Sparse column representation | Fixed but very large set of attributes; each tuple uses only those it needs, the rest null (p. 366) |
| Key-value map (map) | Set of (key, value) pairs in which each key occurs at most once; `put`, `get`, `delete` (pp. 366–367) |
| NFNF data model | Non first-normal-form model: attributes may hold multivalued values (p. 367) |
| Array database | Database with specialized array support: compressed storage and array query extensions (p. 367) |
| Nested data types | Hierarchy of structured and multivalued types (sets, arrays, maps) (p. 367) |
| Document | One large JSON object collecting data about, e.g., one user, retrievable without joins (p. 368) |
| JSON | Textual representation of complex data: integer, real, string, arrays and objects (p. 368) |
| BSON | Binary JSON, a compressed format for storing JSON (p. 369) |
| XML | Textual representation that marks up information with paired tags `<tag>`…`</tag>` (p. 370) |
| XQuery | Language for querying XML; limited adoption (p. 372) |
| XPath | Language of path expressions to extract parts of an XML document (p. 372) |
| RDF | Resource Description Framework: data as triples, based on the E-R model (p. 372) |
| Resource | RDF's name for an entity (p. 372) |
| Subject / predicate / object | The first, second and third attributes of an RDF triple (p. 372) |
| `instance-of` | RDF relationship giving an entity's type (p. 373) |
| Knowledge graph | Information represented in the RDF graph model or its variants (p. 374) |
| SPARQL | Query language for RDF based on triple patterns (p. 375) |
| Triple pattern | An RDF triple that may contain variables such as `?cid` (p. 375) |
| Reification | Treating a relationship as an entity (like E-R aggregation) to attach extra information (p. 376) |
| Qualifiers | Extra information, such as validity period, attached to an edge via reification (p. 376) |
| Quads | Triples plus a fourth attribute, the context (p. 376) |
| Linked open data | Project to open knowledge graphs and link them (p. 376) |
| Object-relational data model | Relational model extended with a richer type system: complex types and object orientation (p. 376) |
| Object-relational mapping (ORM) | Mapping between relation tuples and programming-language objects, converted automatically (pp. 377, 381) |
| Object-oriented database system | Database natively supporting an OO type system with direct access from the language (p. 377) |
| Structured user-defined type | Type created with `create type`, usable for tables (`create table … of`) (p. 378) |
| Subtype / supertype | `create type Student under Person`: Student is a subtype, Person its supertype (p. 379) |
| Subtable | Table declared under another; its tuples are implicitly in the parent table (pp. 379–380) |
| `only` | `only people` gives tuples in `people` but not in its subtables (p. 380) |
| Reference type | `ref(Person)`, a reference to a tuple of a type; `scope` names the referenced table (p. 380) |
| Path expression | Expression such as `head->name` that dereferences a reference (p. 381) |
| `deref` | Returns the tuple pointed to by a reference (p. 381) |
| Information retrieval | Querying of unstructured textual data (p. 382) |
| Keyword query | Retrieves documents whose keyword set contains all the query keywords (p. 383) |
| Term | A keyword occurring in a document or given in a query (p. 384) |
| Term frequency (TF) | Relevance of a document to a term, whatever the exact formula (p. 384) |
| Inverse document frequency (IDF) | Term weight, 1/n(t), where n(t) is the number of documents containing t (p. 384) |
| TF–IDF approach | Relevance measured using TF and IDF (p. 385) |
| Stop words | About 100 most common words, ignored in indexing and queries (p. 385) |
| PageRank | Popularity of a page based on the popularity of pages linking to it (p. 385) |
| Jump probability matrix T | T[i, j] = probability a random walker following a link out of page i goes to page j (p. 385) |
| Precision | Percentage of retrieved documents that are relevant (p. 386) |
| Recall | Percentage of relevant documents that are retrieved (p. 386) |
| Precision@K / recall@K | Measured over the first K answers viewed (p. 386) |
| Geographic data | Maps etc. on a round-earth coordinate system: latitude, longitude, elevation (p. 387) |
| Geometric data | How objects are constructed, in 2-D or 3-D Euclidean space (X, Y, Z) (p. 388) |
| OGC | Open Geospatial Consortium; standard for spatial representations (p. 388) |
| Polyline (linestring) | Connected sequence of line segments, stored as the ordered endpoint list (p. 388) |
| Triangulation | Dividing a polygon into triangles, each carrying the polygon's identifier (p. 388) |
| Spatial network (spatial graph) | Graph with spatially located vertices and edges carrying info such as distance and lanes (p. 390) |
| Wireframe model | Surface modelled as simpler objects: line segments, triangles, rectangles (p. 390) |
| Spatial-integrity constraint | E.g. "two pipes should not be in the same location" (p. 391) |
| Raster data | Bitmaps or pixel maps in two or more dimensions, often in tiles per zoom level (p. 392) |
| Vector data | Data built from basic geometric objects: points, lines, polygons, polyhedrons (p. 392) |
| TIN | Triangulated irregular network: surface triangles with latitude, longitude and elevation per corner (p. 393) |
| Region query | Objects partially or fully inside a region (p. 393) |
| Nearness / nearest-neighbor query | Objects near a location / the object nearest a point (p. 394) |
| Spatial graph query | Query over a spatial graph, e.g. shortest path (p. 394) |
| Spatial join | Join of two spatial relations giving intersecting pairs or their intersection regions (p. 394) |

## Highlights — must know

### Four kinds of complex data

| Kind | What it is | Main tools in the chapter |
|---|---|---|
| Semi-structured | Complex data, schema changes often | Wide/sparse columns, sets/maps/arrays, JSON, XML, RDF + SPARQL (§8.1) |
| Object-based | Richer type system, OO features | User-defined types, type/table inheritance, references, ORM (§8.2) |
| Textual | Unstructured documents | Keyword queries, TF–IDF, PageRank, precision/recall (§8.3) |
| Spatial | Data located in space | Geometric/geographic types, raster/vector, spatial queries (§8.4) |

### JSON (Figure 8.1, p. 369)

```json
{
    "ID": "22222",
    "name": {
        "firstname": "Albert",
        "lastname": "Einstein"
    },
    "deptname": "Physics",
    "children": [
        {"firstname": "Hans", "lastname": "Einstein" },
        {"firstname": "Eduard", "lastname": "Einstein" }
    ]
}
```

The printed figure lacks the closing quote on the `firstname` and `lastname` keys inside `name` (`"firstname: "Albert"`); it is fixed above so that the JSON is valid. The example shows a nested object (`name`) and an array of objects (`children`).

SQL support (pp. 369–370), PostgreSQL unless noted:

```sql
-- build one JSON object per row
json_build_object('ID', 12345, 'name', 'Einstein')
-- returns {"ID": 12345, "name": "Einstein"}

-- aggregate a collection of JSON objects into one JSON value
json_agg(...)

-- extract the "ID" attribute of a JSON value v
v->'ID'
```

The printed example reads `json build object('ID', 12345, 'name' 'Einstein')` and shows the result as `{"ID": 12345, "name", "Einstein"}`. The missing comma in the call and the comma in place of the colon in the result look like typesetting slips and are corrected above. Oracle: `json_objectagg`, an array aggregate printed as `json arraytagg`, and `.` instead of `->`. SQL Server: `FOR JSON AUTO` and `JSON_VALUE(value, path)`.

### XML

The relational tuple as XML (p. 370; tag names printed with spaces, read as underscores):

```xml
<course>
    <course_id> CS-101 </course_id>
    <title> Intro. to Computer Science </title>
    <dept_name> Comp. Sci. </dept_name>
    <credits> 4 </credits>
</course>
```

Figure 8.2, purchase order P-101 (p. 371), abridged structure:

| Element | Content |
|---|---|
| identifier | P-101 |
| purchaser | name Cray Z. Coyote; address Route 66, Mesa Flats, Arizona 86047, USA |
| supplier | name Acme Supplies; address 1 Broadway, New York, NY, USA |
| item RS1 | Atom powered rocket sled, quantity 2, price 199.95 |
| item SG2 | Superb glue, quantity 1, unit-of-measure liter, price 29.95 |
| total_cost | 429.85 (= 2 × 199.95 + 29.95) |
| payment_terms | Cash-on-delivery |
| shipping_mode | 1-second-delivery |

Note that only item SG2 has a `unit-of-measure`: XML lets records differ in their elements.

SQL/XML (p. 372): XML data type; construction of XML from rows and from collections with `XMLAGG`; extraction with XPath path expressions. Details of XPath and XQuery are deferred to Chapter 30.

### RDF triples (Figure 8.3, p. 373)

Predicate names printed with spaces are underscores (`tot_cred`, `comp_sci`, `dept_name`, `sec_course`, `sec_id`, `time_slot_id`, `inst_dept`, `stud_dept`, `course_dept`), as Figure 8.4 shows.

```text
10101     instance-of   instructor .
10101     name          "Srinivasan" .
10101     salary        "6500" .
00128     instance-of   student .
00128     name          "Zhang" .
00128     tot_cred      "102" .
comp_sci  instance-of   department .
comp_sci  dept_name     "Comp. Sci." .
biology   instance-of   department .
CS-101    instance-of   course .
CS-101    title         "Intro. to Computer Science" .
CS-101    course_dept   comp_sci .
sec1      instance-of   section .
sec1      sec_course    CS-101 .
sec1      sec_id        "1" .
sec1      semester      "Fall" .
sec1      year          "2017" .
sec1      classroom     packard-101 .
sec1      time_slot_id  "H" .
10101     inst_dept     comp_sci .
00128     stud_dept     comp_sci .
00128     takes         sec1 .
10101     teaches       sec1 .
```

Two triple forms: (ID, attribute-name, value) and (ID1, relationship-name, ID2). Quoted = attribute value; unquoted = identifier or predicate.

### SPARQL (p. 375)

```sparql
select ?name
where {
    ?cid title "Intro. to Computer Science" .
    ?sid course ?cid .
    ?id takes ?sid .
    ?id name ?name .
}
```

- Pattern 1 matches (CS-101, title, "Intro. to Computer Science"); pattern 2 matches the section-to-course triple. The book writes that predicate as `course` in the query and the matching triple as (sec1, course, CS-101), while Figure 8.3 names it `sec_course`. Run against Figure 8.3 literally, the predicate would have to be `sec_course`.
- Shared variables (`?cid`, `?sid`, `?id`) enforce joins. The result is the names of all students who took a section of the course titled "Intro. to Computer Science"; on Figure 8.3 that is Zhang.
- Unlike SQL, a predicate can be a variable. SPARQL also has aggregation, optional joins (similar to outer joins) and subqueries.

### Representing an n-ary fact in RDF (p. 376)

| Technique | How |
|---|---|
| Artificial entity / reification | Create e1 for "Obama was president of U.S.A. 2008–2016": e1 `person` Obama, e1 `country` U.S.A., e1 `president-from` 2008, e1 `president-till` 2016 |
| Quads | Add a fourth attribute, the context; attributes such as valid time hang off the context entity |

### Object-relational SQL (pp. 378–381)

```sql
-- user-defined type and typed table
create type Person
    (ID varchar(20) primary key,
     name varchar(20),
     address varchar(20))
    ref from(ID);
create table people of Person;

insert into people (ID, name, address) values
    ('12345', 'Srinivasan', '23 Coyote Run');

-- SQL Server table-valued type
create type interest as table (
    topic varchar(20),
    degree_of_interest int
);
create table users (
    ID varchar(20),
    name varchar(20),
    interests interest
);

-- type inheritance
create type Student under Person (degree varchar(20));
create type Teacher under Person (salary integer);

-- table inheritance, PostgreSQL
create table students (degree varchar(20)) inherits people;
create table teachers (salary integer) inherits people;

-- table inheritance, SQL:1999 / Oracle
create table people of Person;
create table students of Student under people;
create table teachers of Teacher under people;

insert into student values ('00128', 'Zhang', '235 Coyote Run', 'Ph.D.');
```

The book declares the table as `students` but writes the insert into `student`; the insert supplies the inherited attributes (ID, name, address) and the local one (degree).

```sql
-- reference types
create type Department (
    dept_name varchar(20),
    head ref(Person) scope people);
create table departments of Department;

insert into departments values ('CS', '12345');   -- works because of ref from(ID)

-- with system-generated references
insert into departments values ('CS', null);
update departments
    set head = (select ref(p)
                from people as p
                where ID = '12345')
    where dept_name = 'CS';

-- dereferencing
select head->name, head->address
from departments;

select deref(head).name
from departments;
```

| Feature | Point to remember |
|---|---|
| `ref from(ID)` | Use the primary key as the reference instead of a system-generated identifier |
| `scope people` | Completes the foreign key from `departments.head` to `people` |
| `ref(p)` | Retrieves the system-generated reference of a tuple |
| `->` | Dereference in SQL:1999; `head->name` is a path expression and hides a join |
| `only people` | Tuples of `people` excluding those of its subtables |

### Three ways to integrate OO and databases (p. 377)

| Approach | Status in the book |
|---|---|
| Object-relational database system | Covered (§8.2.1) |
| Object-relational mapping | Covered (§8.2.2); widely adopted (Hibernate, Django, SQLAlchemy) |
| Object-oriented database system | Not covered further; little success because imperative languages lack declarative querying and pointer access risks corruption |

ORM: **+** object model over a robust relational database, caching gains, object query languages translated to SQL, easy migration between databases. **−** inefficient bulk updates and complex queries written imperatively; fall back to direct SQL. Objects are transient with no persistent object identity (pp. 382, 395).

### TF–IDF formulas (pp. 384–385)

Term frequency of term t in document d:

```text
TF(d, t) = log( 1 + n(d, t) / n(d) )
```

- n(d) = number of term occurrences in document d; n(d, t) = number of occurrences of t in d.
- It accounts for document length, and relevance grows with occurrences but not proportionally.

Inverse document frequency:

```text
IDF(t) = 1 / n(t)
```

- n(t) = number of documents (among those indexed) that contain t. The extraction lost the numerator of the fraction; it is reconstructed as 1 from the surrounding definition.

Relevance of document d to the set of query terms Q:

```text
r(d, Q) = Σ_{t ∈ Q}  TF(d, t) ∗ IDF(t)
```

- With user weights w(t), TF is multiplied by w(t) in the formula.
- Further refinements: title/author/abstract occurrences, position of first occurrence, stop words removed, proximity of terms.

### PageRank (pp. 385–386)

```text
T[i, j] = 1 / N_i          (N_i = number of links out of page i)

P[j] = δ/N + (1 − δ) ∗ Σ_{i=1}^{N} ( T[i, j] ∗ P[i] )
```

- δ is a constant between 0 and 1, **usually 0.15**; N is the number of pages.
- Solve iteratively: start with every P[i] = 1/N; each step computes new P values from the previous iteration; stop when the maximum change in any P[i] falls below a cutoff.
- PageRank is static (query-independent) and is combined with TF–IDF. Other signals: visit frequency, click-through fraction, anchor-text keywords.

### Precision and recall (p. 386)

| Metric | Definition |
|---|---|
| Precision | What percentage of retrieved documents are actually relevant |
| Recall | What percentage of relevant documents were retrieved |
| @K | Measured over the first K answers viewed, e.g. precision@10, recall@20 |

### Geometric representations (Figure 8.5, p. 389)

| Object | Representation |
|---|---|
| Line segment | `{(x1,y1), (x2,y2)}` |
| Triangle | `{(x1,y1), (x2,y2), (x3,y3)}` |
| Polygon (vertex list) | `{(x1,y1), (x2,y2), (x3,y3), (x4,y4), (x5,y5)}` |
| Polygon (triangulated) | `{(x1,y1), (x2,y2), (x3,y3), ID1}`, `{(x1,y1), (x3,y3), (x4,y4), ID1}`, `{(x1,y1), (x4,y4), (x5,y5), ID1}` |

OGC textual forms (p. 390):

```sql
LINESTRING(1 1, 2 3, 4 4)          -- line through (1,1), (2,3), (4,4)
POLYGON((1 1, 2 3, 4 4, 1 1))      -- triangle on those points (closed: last = first)
ST_GeometryFromText(...)           -- text -> geometry
ST_GeographyFromText(...)          -- text -> geography
ST_Union(...), ST_Intersection(...)
```

### Raster vs vector (pp. 392–393)

| | Raster | Vector |
|---|---|---|
| Built from | Bitmaps / pixel maps, in tiles per zoom level | Points, segments, polylines, polygons, polyhedrons |
| Typical data | Satellite images, rainfall arrays, temperature by altitude/time | Roads (polylines), lakes, states, countries (polygons) |
| Strengths | Natural for intrinsically raster data | More compact in some applications; more accurate for roads |
| Weakness | Pixels lose location precision | Unsuitable for satellite images |

Topography: raster, equal-elevation polygons, or TIN.

### Spatial queries (pp. 393–394)

| Query type | Example | PostGIS functions |
|---|---|---|
| Region | Retail shops within a town's boundaries | `ST_Contains()`, `ST_Overlaps()`, `ST_Disjoint()`, `ST_Touches()` |
| Nearness | Restaurants within a given distance of a point | `ST_Distance()` |
| Nearest neighbor | Nearest gasoline station (no distance limit needed) | Minimum `ST_Distance()` |
| Spatial graph | Shortest path via road or train network | — |
| Spatial join | Rainfall regions × population-density regions | `ST_Contains()` / `ST_Overlaps()` as join predicate |

## Illustrations

### Web-service architecture motivating JSON (pp. 365–366, 368–369)

```text
+--------------------------+    JSON parameters     +------------------+
| Client: mobile app or    | ---------------------> | Web service at   |
| JavaScript in browser    |                        | backend server   |
| (displays data, handles  | <--------------------- | (stores/fetches, |
|  interaction)            |    JSON results        |  computes)       |
+--------------------------+                        +--------+---------+
                                                             |
                                                        database
```

### JSON as a tree (Figure 8.1)

```text
            (object)
   ┌──────┬────┴──────┬────────────┐
  ID     name      deptname      children
"22222"   │       "Physics"     [array]
     ┌────┴─────┐            ┌──────┴──────┐
 firstname  lastname       [0]            [1]
 "Albert"  "Einstein"   firstname:"Hans"  firstname:"Eduard"
                        lastname:"Einstein" lastname:"Einstein"
```

### RDF graph (rebuilt from the Figure 8.3 triples, as in Figure 8.4, p. 374)

Ovals in the book are shown as `(…)`, value rectangles as `[…]`; `instance-of` edges omitted as in the figure.

```text
 [Srinivasan]   [6500]          [Comp. Sci.]          [Zhang]   [102]
      ^            ^                  ^                   ^         ^
      | name       | salary           | dept_name         | name    | tot_cred
      +------(10101)----inst_dept--->(comp_sci)<--stud_dept--(00128)-+
                |                       ^                      |
                | teaches               | course_dept          | takes
                |                       |                      |
                |                   (CS-101)                   |
                |                    ^    |                    |
                |         sec_course |    | title              |
                v                    |    v                    v
              (sec1) ----------------+  [Intro. to Computer Science]
               |      |        |        |
     classroom |  semester|  year|  sec_id|
               v      v        v        v
       (packard-101) [Fall]  [2017]    [1]
```

(`teaches` and `takes` both point to `sec1`; the `time_slot_id "H"` triple is not drawn in the book's figure.)

### Reification of an n-ary fact (p. 376)

```text
           person            country
 (Obama) <-------- (e1) --------> (U.S.A.)
                  /    \
   president-from/      \president-till
                v        v
             [2008]    [2016]
```

### Subtables and `only` (pp. 379–380)

```text
                people (ID, name, address)
               /                         \
   students (+ degree)          teachers (+ salary)

select ... from people        -> people + students + teachers tuples,
                                 only ID, name, address accessible
select ... from only people   -> tuples inserted directly into people
```

### References vs foreign key join (p. 381)

```text
departments                    people
+-----------+------+          +-------+------------+---------------+
| dept_name | head |---ref--->| ID    | name       | address       |
| CS        | ●    |          | 12345 | Srinivasan | 23 Coyote Run |
+-----------+------+          +-------+------------+---------------+

head->name   = 'Srinivasan'     (no explicit join written)
```

### PageRank iteration (pp. 385–386)

```text
P[i] := 1/N for all i
repeat
    for each page j:
        P_new[j] := δ/N + (1 − δ) * Σ_i T[i, j] * P[i]
    change := max_i |P_new[i] − P[i]|
    P := P_new
until change < cutoff
```

### Keyword search over a database graph (pp. 386–387)

```text
 student("Zhang") ----advisor---- instructor("Katz")
        |                               |
      takes                          teaches
        |                               |
        +---------- section ------------+
Query "Zhang Katz": both paths are answers, ranked by path length,
edge directions/weights and tuple popularity.
```

### Polygon triangulation (Figure 8.5, p. 389)

```text
      2 •───────• 3          triangles, each tagged ID1:
       /  \    / \             (1,2,3)  {(x1,y1),(x2,y2),(x3,y3),ID1}
      /    \  /   \            (1,3,4)  {(x1,y1),(x3,y3),(x4,y4),ID1}
   1 •──────\/─────• 4         (1,4,5)  {(x1,y1),(x4,y4),(x5,y5),ID1}
      \            /
       \_____•____/            all diagonals start at vertex 1
             5
```

The vertex layout is schematic; the figure's point is that the five-vertex polygon splits into three triangles that all share vertex 1 and carry the polygon identifier.

Figure 8.6 (p. 391) shows two complex 3-D objects built from cylinders: (a) a difference of cylinders and (b) a union of cylinders. It is not redrawn here.

### Map layers (p. 393)

```text
top     ┌──────────────────────────┐  application overlay (restaurants)
        ├──────────────────────────┤  vector: roads, buildings, landmarks
bottom  └──────────────────────────┘  raster: satellite image tiles (zoom level z)
        displayed bottom-to-top -> hybrid display
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz et al. Ch 8 | Elmasri & Navathe |
|---|---|---|
| Object-relational SQL | §8.2.1: `create type`, `under`, table inheritance (PostgreSQL `inherits` and SQL:1999 `under`), `ref`/`scope`, `->`, `deref`, `only`. About six pages | Ch 12, §12.2 covers the same SQL:1999/2008 features (UDTs, ROW and collection types, `REF`, methods, `UNDER`) in more depth |
| Object databases | Mentioned as approach 3 and dismissed (no declarative querying, pointer corruption risk) | Ch 12 treats ODBs fully: OIDs, encapsulation, persistence, ODMG object model, ODL, OQL, C++ binding (§§12.1, 12.3–12.6) |
| ORM | §8.2.2: Hibernate, Django, SQLAlchemy, pros and cons | Not a focus of Ch 12; E&N speaks of impedance mismatch (Ch 1, §1.6.3) |
| XML | §8.1.3: tags, purchase-order example, SQL/XML (`XMLAGG`, XPath) in two pages; details pushed to Ch 30 | Ch 13 is a whole chapter: tree model, DTD, XML Schema, storage approaches, XPath, XQuery FLWOR, publishing relational data as XML, SQL/XML functions |
| JSON / documents | §8.1.2: JSON, BSON, SQL JSON functions inside relational systems | Ch 24, §24.3: JSON and BSON as the data model of document stores (MongoDB), plus key-value and wide-column stores, CAP theorem |
| Flexible schema | Wide column and sparse column as relational extensions (§8.1.1.1) | Column-based / wide column NoSQL systems (BigTable, Hbase) in §24.5 |
| Graph data | RDF triples, knowledge graphs, SPARQL, reification, quads (§8.1.4) | Graph databases in §24.6 are Neo4j with Cypher (property graph). RDF and SPARQL are not covered there |
| Text / IR | §8.3: one TF formula `log(1 + n(d,t)/n(d))`, IDF `1/n(t)`, sum of TF∗IDF, precision/recall @K | Ch 27: Boolean, vector space (cosine) and probabilistic (BM25) models, IDF as `log(N/ni)`, preprocessing, inverted index, average precision, F-score, HITS |
| PageRank | `P[j] = δ/N + (1 − δ) Σ T[i,j] P[i]`, δ = **jump** probability, usually 0.15 | §27.7 uses a damping factor d (usually **0.85**) applied to the link term, with C(T) outgoing links. Same idea: Silberschatz's 1 − δ = 0.85 plays the role of E&N's d |
| Spatial | §8.4: geographic vs geometric, polylines, triangulation, OGC types, CAD design databases, raster/vector, TIN, region/nearness/spatial-graph queries, spatial join | Ch 26, §26.3: spatial types and operators, range/nearest-neighbour/spatial-join queries, map/attribute/image data, field vs object models, R-tree indexing |
| Not in this chapter | — | Active, temporal, multimedia and deductive databases (rest of Ch 26) |

Terminology: Silberschatz says **semi-structured**; E&N Ch 13 says **semistructured** and sets it beside structured and unstructured data. Silberschatz's **region query** corresponds to E&N's **range query**. Silberschatz uses **spatial graph queries** as a third type, where E&N lists spatial join/overlay instead.

## Common pitfalls

- **Wide column vs sparse column.** Wide column lets each tuple have its own attribute set. Sparse column has a fixed but very large set and leaves unused ones null (p. 366).
- **"Normalize the set" is not always better.** For the interests set, lookups are always by user, so normalization adds storage and query overhead without benefit (p. 366).
- **JSON arrays are maps.** The book views an array as a map from integer offsets to values (p. 368).
- **JSON in SQL is not standardized in practice.** `->`, `.` and `JSON_VALUE` do the same job in PostgreSQL, Oracle and SQL Server; syntax and semantics depend entirely on the system (p. 370).
- **XQuery vs XPath.** XQuery is the full query language with limited adoption. XPath gives the path expressions SQL uses to extract parts of XML (p. 372).
- **RDF is binary only.** N-ary facts need an artificial entity (reification) or quads; time-varying facts are stored as separate facts per period (p. 376).
- **Quoted vs unquoted in RDF.** `"6500"` is an attribute value; `comp_sci` and `sec1` are identifiers (resources) (p. 373).
- **SPARQL predicates can be variables**, unlike column names in SQL (p. 375).
- **Subtable queries see only parent attributes.** Querying `people` returns student and teacher tuples but not `degree` or `salary`; use `only people` to exclude subtable tuples (p. 380).
- **`scope` is part of the reference definition.** Without it, the target table of `ref(Person)` is not fixed; `scope people` completes the foreign key (p. 380).
- **ORM objects have no persistent identity.** They are transient and rebuilt from relational data on demand (p. 395). That is the difference from an object-oriented database.
- **IDF is a weight, not a count.** A term occurring in many documents gets a *low* IDF (1/n(t)), so rare terms like "Silberschatz" dominate (p. 384).
- **δ in PageRank is the random-jump share (0.15).** The link-following share is 1 − δ = 0.85. E&N's d = 0.85 is the opposite convention (p. 386).
- **PageRank is query-independent.** It ranks pages statically and is combined with TF–IDF per query (p. 386).
- **Precision vs recall.** Precision: of what was retrieved, how much is relevant. Recall: of what is relevant, how much was retrieved (p. 386).
- **Geographic vs geometric.** Geographic uses round-earth latitude/longitude/elevation; geometric uses Euclidean X, Y, Z (pp. 387–388).
- **Nearest neighbor needs no distance bound.** A nearness query specifies a distance; a nearest-neighbor query does not (p. 394).

## Self-check

1. What is the difference between a wide column and a sparse column representation?
2. Name three ways SQL has been extended to support JSON, with one PostgreSQL function or operator for each.
3. Write the two forms of RDF triples and name the three parts of a triple. How does RDF give an entity its type?
4. How would you represent "Barack Obama was president of the U.S.A. from 2008 to 2016" in RDF, and what is the technique called? What is the alternative using a fourth attribute?
5. What do shared variables do in a SPARQL query, and what can a SPARQL triple pattern have as a variable that SQL cannot?
6. Give the three approaches to integrating object orientation with databases. Why did object-oriented databases see little success?
7. With `students` declared as a subtable of `people`, what does `select * from people` return, and how do you get only tuples inserted directly into `people`?
8. Write the TF, IDF and r(d, Q) formulas and explain why IDF is needed.
9. Write the PageRank equation, state the usual value of δ, and describe how the equations are solved.
10. Define precision and recall. Name the three spatial query types in the chapter summary and give an example of each.

<details><summary>Answers</summary>

1. Wide column: each tuple may have a different set of attributes, and new attributes can be added as needed. Sparse column: a fixed but very large number of attributes, with each tuple using only those it needs and the rest null (p. 366).
2. Storage as a JSON data type; generating JSON from relational data, per row with `json_build_object()` or from many rows with the `json_agg` aggregate; extracting values with path constructs such as `v->'ID'` (pp. 369–370).
3. (ID, attribute-name, value) and (ID1, relationship-name, ID2). The parts are subject, predicate and object. Type comes from an `instance-of` relationship to an object representing the type, e.g. `10101 instance-of instructor` (pp. 372–374).
4. Create an artificial entity e1 linked to Obama by a `person` edge, to U.S.A. by a `country` edge, and to the values 2008 and 2016 by `president-from` and `president-till` attribute edges. This is reification, similar to E-R aggregation. The alternative is quads: a fourth attribute, the context, whose entity can carry attributes such as the valid time period (p. 376).
5. Shared variables enforce join conditions between the triples matching each pattern. The predicate can be a variable, matching any relationship or attribute name (p. 375).
6. Object-relational database systems; object-relational mapping; object-oriented database systems. OODBs lacked declarative querying, which imperative languages do not support, and direct pointer access increased the risk of database corruption (p. 377).
7. It returns tuples inserted directly into `people` and also those inserted into `students` (and `teachers`), but only the attributes present in `people`. Use `only people` (p. 380).
8. TF(d, t) = log(1 + n(d, t)/n(d)); IDF(t) = 1/n(t); r(d, Q) = Σ_{t∈Q} TF(d, t) ∗ IDF(t). IDF is needed because terms are not equal: a document containing the rare "Silberschatz" but not the frequent "database" should rank above one containing only "database" (pp. 384–385).
9. P[j] = δ/N + (1 − δ) ∗ Σ_{i=1}^{N} (T[i, j] ∗ P[i]), with T[i, j] = 1/N_i. δ is usually 0.15. Start with each P[i] = 1/N, recompute from the previous iteration's values, and stop when the maximum change in any P[i] falls below a cutoff (pp. 385–386).
10. Precision is the percentage of retrieved documents that are relevant; recall is the percentage of relevant documents that were retrieved, often measured @K (p. 386). Region queries (retail shops within a town), nearest-neighbor queries (the nearest gasoline station), spatial graph queries (the shortest path via the road network) (pp. 393–394, 396).

</details>
