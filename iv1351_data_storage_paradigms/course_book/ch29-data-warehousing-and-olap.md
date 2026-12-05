# Chapter 29 — Overview of Data Warehousing and OLAP

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 11: Advanced Database Models, Systems, and Applications · pp. 1101–1120
> **IV1351 relevance:** Context for the OLTP vs OLAP distinction (Quiz 1) and for column-oriented storage (DSM vs NSM in Quiz 3).

## At a glance

- Data warehouses are databases that store and maintain analytical data separately from transaction-oriented databases, for decision support. They keep years of historical data, while transactional databases keep data only until it loses immediate usefulness and is archived (p. 1101).
- Inmon's characterisation: a data warehouse is a subject-oriented, integrated, nonvolatile, time-variant collection of data in support of management's decisions. Warehouses are optimised for data retrieval, not routine transaction processing (p. 1102).
- Traditional databases support OLTP (insertions, updates, deletions on a few tuples); warehouses support OLAP, DSS and data mining over very large volumes of integrated data from multiple sources (pp. 1102–1103).
- Warehouses use the multidimensional model: data cubes of dimensions and measures, stored relationally as fact tables plus dimension tables in star, snowflake or fact constellation schemas (pp. 1105–1110).
- OLAP functionality includes roll-up, drill-down, pivot, slice and dice, sorting, selection and derived attributes; performance comes from bitmap and join indexes, summary tables, ROLAP/MOLAP/HOLAP and parallel processing (pp. 1109–1115).
- Building a warehouse means extraction, reformatting, cleaning, fitting to the model and loading (ETL), followed by incremental refresh and purging; administration and data quality remain long-term difficulties (pp. 1111–1117).

## Section by section

### 29.1 Introduction, Definitions, and Terminology

- Like a database system, a data warehouse is a collection of information plus a supporting system, but it is mainly intended for decision-support applications and is optimised for retrieval rather than routine transaction processing (p. 1102).
- There is no single canonical definition; vendors and consultants have used the term loosely. Warehouses differ from traditional databases in structure, functioning, performance and purpose (p. 1102).
- Inmon: subject-oriented, integrated, nonvolatile, time-variant collection of data in support of management's decisions (p. 1102).
- Warehouses give access for complex analysis, knowledge discovery and decision making through ad hoc and canned queries. Canned queries are a-priori defined queries with parameters that may recur with high frequency (p. 1102).
- OLAP (online analytical processing): analysis of complex data from the data warehouse; OLAP tools let knowledge workers query analytical data in warehouses and data marts (p. 1102).
- Data marts: analytical databases similar to data warehouses but with a defined narrow scope (p. 1102).
- DSS (decision-support systems), also called EIS or MIS (executive or management information systems, not enterprise integration systems): support leading decision makers with higher-level analytical data for complex, important decisions (p. 1102).
- Data mining: knowledge discovery, the ad hoc search of data for unanticipated new knowledge (Chapter 28) (p. 1102).
- OLTP (online transaction processing): what traditional databases support; insertions, updates and deletions plus queries. Traditional relational databases are optimised for queries touching a small part of the database and transactions that insert or update a few tuples per relation, so they cannot be optimised for OLAP, DSS or data mining (pp. 1102–1103).
- Warehouses typically hold very large amounts of data from multiple sources, possibly of different data models, and sometimes files from independent systems and platforms (p. 1103).

### 29.2 Characteristics of Data Warehouses

- The multidimensional data model fits OLAP and decision support. Unlike multidatabases, which give access to disjoint, usually heterogeneous databases, a warehouse is a store of integrated data from multiple sources, processed for storage in a multidimensional model (p. 1103).
- Warehouses support time series, trend analysis and what-if or predictive analysis, all needing more historical data than transactional databases keep (p. 1103).
- Nonvolatile: data is typically not modified; it is read/append/purge only. The warehouse is non-real-time with periodic insertions (p. 1103).
- In transactional systems the transaction is the unit and agent of change; warehouse information is coarse-grained and refreshed by a chosen refresh policy, usually incremental. Insertions go through the ETL (extract, transform, load) process (p. 1103).
- Figure 29.1 architecture: databases and other data inputs feed ETL, which loads data and metadata into the warehouse; OLAP, DSS, EIS and data mining use it; new information (rules, metadata) flows back as input; cleaned data can be returned to sources (backflushing) (pp. 1103–1104).
- Data warehousing can also be described as a collection of decision-support technologies that help the knowledge worker (executive, manager, analyst) make better and faster decisions (p. 1104).
- Characteristics listed with the 1993 definition of OLAP (Codd and Salley), still applicable: multidimensional conceptual view; unlimited dimensions and aggregation levels; unrestricted cross-dimensional operations; dynamic sparse matrix handling; client/server architecture; multiuser support; accessibility; transparency; intuitive data manipulation; inductive and deductive analysis; flexible distributed reporting (p. 1104).
- Warehouses are generally one (sometimes two) orders of magnitude larger than the source databases, in terabytes or petabytes (p. 1104).
- Approaches to the volume problem (p. 1104):
  - Enterprise-wide data warehouses: huge projects requiring massive investment of time and resources.
  - Virtual data warehouses: views of operational databases that are materialised for efficient access.
  - Logical data warehouses: use data federation, distribution and virtualisation techniques.
  - Data marts: target a subset of the organisation, such as a department, and are more tightly focused.
- Operational data store (ODS): intermediate form of database before data is cleansed, aggregated and transformed into a warehouse. Analytical data store (ADS): database built for data analysis; ODSs are typically reconfigured into ADSs through cleansing, aggregation and transformation (p. 1105).

### 29.3 Data Modeling for Data Warehouses

- Multidimensional models populate data in multidimensional matrices called data cubes (hypercubes if more than three dimensions). For suitable data, query performance can be much better than in the relational model. Example dimensions: fiscal periods, products, regions (p. 1105).
- A spreadsheet is a two-dimensional matrix, for example products as rows and regional sales revenues as columns (Figure 29.2). Adding fiscal quarters gives a three-dimensional cube (Figure 29.3), where each cell holds data for a specific product, quarter and region (pp. 1105–1106).
- Data can be queried directly in any combination of dimensions, bypassing complex database queries (p. 1106).
- Pivoting (rotation): rotating the cube to show a different orientation of the axes, for example regions as rows, quarters as columns and products as the third dimension (Figure 29.4). This equals having a regional sales table per product showing quarterly sales region by region (p. 1106).
- Slice: a two-dimensional view of a three- or higher-dimensional cube; the Product vs. Region view of Figure 29.2 is a slice of the cube of Figure 29.3. "Slice and dice" means systematically reducing data into smaller chunks or views to see it from multiple viewpoints (p. 1106).
- Roll-up display: moves up the hierarchy, grouping into larger units along a dimension (summing weekly data by quarter or year); Figure 29.5 rolls individual products up to product categories (pp. 1106–1107).
- Drill-down display: the opposite, a finer-grained view, for example disaggregating country sales by region, then by subregion, and breaking products down by styles (Figure 29.6) (pp. 1107–1108).
- Drill-down is typically limited to the lowest level of aggregated data stored in the warehouse. A lower level such as "total sales for style P123 substyle A color Black in zipcode 30022 of sub-region 1" may have been kept in the ODS. Oracle's "nested table" concept lets drill-down penetrate deeper (p. 1108).
- The multidimensional (dimensional) model has two kinds of table (p. 1108):
  - Dimension table: tuples of attributes of the dimension; represents "master data".
  - Fact table: one tuple per recorded fact, containing measured or observed variables and pointers to dimension tables; an agglomerated view of transaction data.
- Specialised multidimensional database systems exist but are not covered; the book treats the warehouse as a relational database in an RDBMS (p. 1108).
- Star schema: a fact table with a single table for each dimension (Figure 29.7). Snowflake schema: a variation in which the dimension tables are organised into a hierarchy by normalising them (Figure 29.8) (pp. 1108–1109).
- Fact constellation: a set of fact tables that share some dimension tables. Figure 29.9 has fact tables Business results and Business forecast sharing the Product dimension table. Fact constellations limit the possible queries for the warehouse (pp. 1109–1110).
- Bitmap indexing: one bit vector per value in the indexed domain (column); bit j is 1 if row j contains the value. Works very well for low-cardinality domains and improves comparison, aggregation and join performance (pp. 1109–1110).
- Join indexing: in a star schema, relates dimension values to rows of the fact table, maintaining primary key/foreign key relationships; may involve multiple dimensions (p. 1110).
- Summary data, exploiting nonvolatility and predictable analyses: (1) smaller tables with summaries such as quarterly sales or revenue by product line; (2) encoding the level (weekly, quarterly, annual) into existing tables. The maintenance overhead would be excessive in a transaction-oriented database (p. 1110).
- Master data management (MDM): defines standards, processes, policies and governance for an organisation's critical data entities. Dimension tables (customers, regions, product categories) are essentially master data; designers spend much time cleansing and harmonising shared dimensions across source systems (p. 1110).

### 29.4 Building a Data Warehouse

- Take a broad view of anticipated use; not every query can be foreseen, but the design should support ad hoc querying (any meaningful combination of attribute values in dimension or fact tables). Choose a schema that reflects anticipated usage; a marketing-intensive consumer-products company needs a different organisation than a fund-raising charity (p. 1111).
- Data acquisition has five steps (pp. 1111–1112): extract from heterogeneous sources; format for consistency; clean; fit into the warehouse data model; load. Details are under Highlights.
- Data cleaning is identified as the largest labour-demanding component of warehouse construction (p. 1111).
- Backflushing: returning cleaned data to the source (p. 1111).
- Incremental updating is usually the only feasible approach given the volume; the refresh policy is a compromise among several questions (p. 1112).
- Load order is critical: master data (Customer, Product) must be loaded before transactions that contain them, and invoice data before the billing data that references it; otherwise integrity or semantic rule violations cause load failures (p. 1112).
- Storage processes: store per the data model; create and maintain data structures; create and maintain access paths; provide for time-variant data; support updating; refresh; purge (p. 1112).
- Full reload is generally impossible later; alternatives are selective (partial) refreshing and separate warehouse versions (double storage). With incremental refresh, data may need periodic purging, for example a warehouse keeping twelve business quarters purging yearly or quarterly (p. 1112).
- Design considerations: usage projections, fit of the data model, characteristics of available sources, design of the meta-data component, modular component design, design for manageability and change, distributed and parallel architecture (p. 1113).
- The meta-data repository is a key component, holding technical meta-data (acquisition, processing, storage structures, data descriptions, operations and maintenance, access support) and business meta-data (business rules and organisational details) (p. 1113).
- Distributed warehouse: all distributed-database issues apply (replication, partitioning, communications, consistency); benefits include load balancing, performance scalability and higher availability; a single replicated meta-data repository at each site. Federated warehouse: a decentralised confederation of autonomous warehouses, each with its own meta-data repository, likely made of smaller components such as data marts (p. 1113).
- New analytic appliances (Netezza of IBM, Greenplum of EMC, Hana of SAP, ParAccel of Tableau Software), Hadoop, graph and key-value stores, and data virtualisation platforms are driving the next generation of warehousing and logical warehouses (pp. 1113–1114).

### 29.5 Typical Functionality of a Data Warehouse

- Warehouses exist for complex, data-intensive, frequent ad hoc queries and must give far greater, more efficient query support than transactional databases (p. 1114).
- The access component supports enhanced spreadsheet functionality, efficient query processing, structured queries, ad hoc queries, data mining and materialised views (p. 1114).
- Enhanced spreadsheet products offer preprogrammed roll-up, drill-down, pivot, slice and dice, sorting, selection and derived attributes (defined under Highlights) (p. 1114).
- Query-processing tools and techniques: query transformation; index intersection and union; special ROLAP (relational OLAP) and MOLAP (multidimensional OLAP) functions; SQL extensions; advanced join methods; intelligent scanning (piggy-backing multiple queries) (p. 1114).
- HOLAP (hybrid OLAP) combines ROLAP and MOLAP: cube technology (MOLAP) for summary information, and "drill through" from the cube into the underlying relational data (ROLAP) for detail (p. 1114).
- Parallel server architectures: symmetric multiprocessor (SMP), cluster, massively parallel processing (MPP), and combinations (p. 1115).
- Tools range from parametric queries to ad hoc queries to data mining; support for structured queries (parametric and ad hoc) forms a managed query environment (p. 1115).
- Data mining uses statistical analysis (lagging, moving averages, regression) and artificial intelligence (genetic algorithms, neural networks) for classification and discovering unexpected knowledge (p. 1115).

### 29.6 Data Warehouse versus Views

- Some regard warehouses as an extension of views; materialised views improve access performance. But views provide only a subset of warehouse functions (p. 1115).
- Similarities: both are read-only extracts from databases and allow orientation by subject (p. 1115).
- Six differences are listed under Highlights (p. 1115).

### 29.7 Difficulties of Implementing Data Warehouses

- Operational issues: construction, administration and quality control (p. 1116).
- Project management is challenging; an enterprise-wide warehouse may take years, so data marts may be an attractive alternative for organisations with urgent OLAP, DSS or data mining needs (p. 1116).
- Administration is intensive and proportional to size and complexity. A warehouse is no more static than its sources; schema and acquisition component must be updated as sources evolve (p. 1116).
- Data quality and consistency, especially of dimension data (which affects MDM), remain major concerns despite cleaning. Melding heterogeneous sources is hard because of differences in naming, domain definitions and identification numbers (p. 1116).
- Usage projections should be estimated conservatively and revised continually; storage and access paths tuned throughout the warehouse's life; sources should be addable and removable without major redesign. Fitting source data to the model is "as much art as science"; continual technology change motivates fully modular design (p. 1116).
- Warehouse administration needs broader skills than database administration: a team of technical experts with overlapping expertise and thorough knowledge of business rules, regulations, constraints and policies; much of the job is working with stakeholders. The management team's skills must evolve with the warehouse (p. 1117).

### 29.8 Summary

- Data warehousing is a process requiring a variety of preceding activities; data mining is an activity drawing knowledge from an existing warehouse or other sources. The chapter covered definitions (OLAP, DSS vs OLTP), architecture, characteristics and types, the multidimensional model, building, functionality, warehouses vs views, and implementation difficulties (p. 1117).

## Key terms

| Term | Meaning |
|---|---|
| Data warehouse | Subject-oriented, integrated, nonvolatile, time-variant collection of data in support of management's decisions (Inmon) (p. 1102) |
| OLAP | Online analytical processing: analysis of complex data from the data warehouse (p. 1102) |
| OLTP | Online transaction processing: insertions, updates, deletions and queries in traditional databases (p. 1102) |
| DSS (EIS/MIS) | Decision-support systems; give leading decision makers higher-level analytical data (p. 1102) |
| Data mart | Analytical database like a warehouse but with a narrow scope, targeted to a subset of the organisation such as a department (pp. 1102, 1104) |
| Enterprise-wide warehouse | Huge warehouse project requiring massive investment of time and resources (p. 1104) |
| Virtual warehouse | Views of operational databases materialised for efficient access (p. 1104) |
| Multidimensional model | Model that populates data in multidimensional matrices (data cubes); stored as fact and dimension tables (pp. 1105, 1108) |
| Data cube / hypercube | Multidimensional matrix of data; hypercube if more than three dimensions (p. 1105) |
| Dimension | Axis of the cube, such as fiscal period, product or region (p. 1105) |
| Measure | Measured or observed variable recorded in a fact, such as sales revenue (p. 1108) |
| Fact table | One tuple per recorded fact: measures plus pointers to dimension tables (p. 1108) |
| Dimension table | Tuples of attributes of a dimension; essentially master data (pp. 1108, 1110) |
| Star schema | Fact table with a single table for each dimension (p. 1108) |
| Snowflake schema | Star schema whose dimension tables are normalised into a hierarchy (pp. 1108–1109) |
| Fact constellation | Set of fact tables sharing some dimension tables (p. 1109) |
| Roll-up (drill-up) | Summarise with increasing generalisation, moving up a hierarchy (pp. 1106, 1114) |
| Drill-down | Reveal increasing levels of detail; complement of roll-up (pp. 1107, 1114) |
| Pivot / rotation | Rotate the cube to a different orientation of axes; cross tabulation (pp. 1106, 1114) |
| Slice; slice and dice | Slice: 2-D view of a 3-D or higher cube; slice and dice: projection operations on the dimensions (pp. 1106, 1114) |
| Sorting / selection | Sort data by ordinal value / filter data by value or range (p. 1114) |
| Derived attributes | Attributes computed by operations on stored and derived values (p. 1114) |
| ROLAP / MOLAP / HOLAP | Relational OLAP / multidimensional OLAP / hybrid that uses cubes for summaries and drills through to relational data for detail (p. 1114) |
| Bitmap index | One bit vector per domain value, bit j set if row j has that value; suits low cardinality (pp. 1109–1110) |
| Join index | Relates dimension values to fact-table rows (tuple IDs), maintaining PK/FK relationships (p. 1110) |
| ETL (extraction, cleaning, transformation, loading) | Preprocessing for warehouse insertions: extract from sources, reformat, clean (the most labour-intensive part, done before loading), fit to the model, load (pp. 1103–1104, 1111) |
| Backflushing | Returning cleaned data to the source databases (p. 1111) |
| Refresh policy | Compromise deciding how and when the warehouse is updated, usually incrementally (pp. 1103, 1112) |
| Meta-data repository | Key component holding technical and business meta-data (p. 1113) |
| Data warehouse vs view | Both are read-only, subject-oriented extracts, but a view is a predefined query on one database while a warehouse is persistent, multidimensional, indexed and integrated via ETL (p. 1115) |

## Highlights — must know

### Definition and characteristics

- Inmon's four properties (p. 1102): subject-oriented, integrated, nonvolatile, time-variant; purpose: support management's decisions.
- Integrated: data from multiple, often heterogeneous sources, processed into a multidimensional model, unlike a multidatabase that only gives access to disjoint databases (p. 1103).
- Nonvolatile: read/append/purge only, non-real-time with periodic insertions (p. 1103).
- Time-variant/historical: years of data for time series, trend, what-if and predictive analyses (pp. 1101, 1103).
- Size: one to two orders of magnitude larger than the sources (p. 1104).

### OLTP database vs data warehouse

Compiled from the chapter's prose (pp. 1101–1104, 1110); the book does not give this as one table.

| Aspect | Transactional (OLTP) database | Data warehouse |
|---|---|---|
| Purpose | Routine transaction processing plus queries | Decision support: OLAP, DSS, data mining |
| Optimised for | Queries touching a small part of the database; inserts/updates of a few tuples | Data retrieval, extraction, processing and presentation for analysis |
| History kept | Limited period, then archived | Years of historical data |
| Volatility | Transactions are the unit and agent of change | Nonvolatile; read/append/purge; coarse-grained periodic, usually incremental refresh |
| Sources | Single database | Multiple, heterogeneous sources, including files, integrated via ETL |
| Data model | Relational, object-oriented, network or hierarchical | Multidimensional (cubes; star/snowflake schemas) |
| Size | Baseline | One or two orders of magnitude larger |
| Users | Users of operational systems | Knowledge workers and decision makers, middle management upward |
| Precomputed summaries | Overhead would be excessive | Feasible thanks to nonvolatility and predictable analyses |

### Data modelling with the book's example

- Example cube: product sales by Product (P123...P127), Region (Reg 1-3) and Fiscal quarter (Qtr 1-4) (Figures 29.2-29.4, pp. 1105–1107).
- Star schema of Figure 29.7 (p. 1109):
  - Fact table Business results (Product, Quarter, Region, Sales_revenue).
  - Dimension tables Product (Prod_no, Prod_name, Prod_descr, Prod_style, Prod_line), Fiscal quarter (Qtr, Year, Beg_date, End_date), Region (Region, Subregion).
- Snowflake schema of Figure 29.8 (p. 1109): Product is normalised into Product (Prod_no, Prod_name, Style, Prod_line_no), Pname (Prod_name, Prod_descr) and Pline (Prod_line_no, Prod_line_name). Fiscal quarter becomes Fiscal quarter (Qtr, Year, Beg_date) plus FQ dates (Beg_date, End_date).
- Fact constellation of Figure 29.9 (p. 1110): Business results (Product, Quarter, Region, Revenue) and Business forecast (Product, Future_qtr, Region, Projected_revenue) share the Product dimension table.

### OLAP operations (p. 1114, with pp. 1106–1108)

- Roll-up (drill-up): data summarised with increasing generalisation, for example weekly to quarterly to annually.
- Drill-down: increasing levels of detail revealed; the complement of roll-up; limited to the lowest aggregation level stored.
- Pivot: cross tabulation (rotation) of the cube's axes.
- Slice and dice: projection operations on the dimensions; a slice is a 2-D view of the cube.
- Sorting: data sorted by ordinal value.
- Selection: data filtered by value or range.
- Derived (computed) attributes: computed by operations on stored and derived values.

### Indexing in warehouses (pp. 1109–1110)

- Bitmap index example: 100,000 cars indexed on car size with four values (economy, compact, mid-size, full-size) gives four bit vectors of 100,000 bits (12.5 Kbytes) each, 50K in total.
- Bitmap indexes give I/O and storage advantages in low-cardinality domains and dramatic gains in comparison, aggregation and join performance (star query execution with bitmaps is in Section 19.8).
- Join index example: a sales fact table with dimensions city and fiscal quarter; a join index on city keeps, for each city, the tuple IDs of fact tuples with that city.

### Building a warehouse (pp. 1111–1113)

- Acquisition steps:
  1. Extract from multiple heterogeneous sources (databases, financial market or environmental data feeds).
  2. Format for consistency: reconcile names, meanings and domains (subsidiaries with different fiscal calendars; credit cards reporting transactions differently).
  3. Clean to ensure validity, before loading. Domain checks are easy to code; other problems are harder (City = 'San Francisco' with State = 'CT'). Cleaned data may be backflushed to sources.
  4. Fit into the warehouse data model, possibly converting relational, object-oriented or legacy (network/hierarchical) data to multidimensional.
  5. Load: needs monitoring and recovery from incomplete or incorrect loads; incremental updating is usually the only feasible approach.
- Refresh policy questions: how up-to-date must data be; can the warehouse go offline and for how long; data interdependencies; storage availability; distribution requirements (replication, partitioning); loading time (cleaning, formatting, copying, transmitting, index rebuilding).
- Storage processes and design considerations are listed in 29.4 above; the meta-data repository (technical plus business) and the distributed vs federated choice are key design decisions.

### Data warehouses vs views (p. 1115)

| Data warehouse | View |
|---|---|
| Persistent storage | Materialised on demand |
| Multidimensional, with levels of aggregation | Relational |
| Can be indexed to optimise performance | Cannot be indexed independently of the underlying databases |
| Provides specific support of functionality | Cannot |
| Large amounts of integrated, often temporal data, more than one database holds | An extract of one database |
| Data from multiple sources via complex ETL (cleaning, pruning, summarisation) | Extract through a predefined query |

### Difficulties of implementation (pp. 1116–1117)

- Construction (project management, years of lead time), administration (sources and schemas evolve), quality control (consistency of dimension data across heterogeneous sources).
- Continual tuning, conservative and revised usage projections, modular design, and a broadly skilled management team.

## Illustrations

Three-dimensional data cube (after Figure 29.3, p. 1106). Each cell holds sales for one product, region and quarter.

```text
                 Fiscal_quarter
                /
           Qtr 4 +-------+-------+-------+
          Qtr 3 /       /       /       /|
         Qtr 2 /       /       /       / |
        Qtr 1 +-------+-------+-------+  |
              | cell  |       |       |  +
       P123   |       |       |       | /|
              +-------+-------+-------+/ |
       P124   |       |       |       |  +
  Product     +-------+-------+-------+ /|
       P125   |       |       |       |/ |
              +-------+-------+-------+  +
       P126   |       |       |       | /
              +-------+-------+-------+/
                Reg 1   Reg 2   Reg 3   -> Region

  Slice: fix Qtr = 1 -> 2-D Product x Region view (Figure 29.2)
  Pivot: rotate so Region = rows, Qtr = columns, Product = depth (Figure 29.4)
```

Star schema (Figure 29.7, p. 1109): fact table in the centre, one table per dimension.

```text
   +----------------+                         +----------------+
   | PRODUCT (dim)  |                         | FISCAL QUARTER |
   | Prod_no  (PK)  |                         | (dim)          |
   | Prod_name      |     +---------------+   | Qtr      (PK)  |
   | Prod_descr     |<----| BUSINESS      |-->| Year           |
   | Prod_style     |     | RESULTS (fact)|   | Beg_date       |
   | Prod_line      |     | Product  (FK) |   | End_date       |
   +----------------+     | Quarter  (FK) |   +----------------+
                          | Region   (FK) |
                          | Sales_revenue |  <- measure
                          +-------+-------+
                                  |
                                  v
                          +----------------+
                          | REGION (dim)   |
                          | Region   (PK)  |
                          | Subregion      |
                          +----------------+
```

Snowflaked variant (Figure 29.8, p. 1109): dimension tables normalised into hierarchies.

```text
 +-------------+                                      +---------------+
 | PNAME       |                                      | FQ DATES      |
 | Prod_name   |<--+                              +-->| Beg_date      |
 | Prod_descr  |   |                              |   | End_date      |
 +-------------+   |                              |   +---------------+
              +----+---------+               +----+----------+
              | PRODUCT      |               | FISCAL QUARTER|
              | Prod_no      |               | Qtr           |
              | Prod_name    |               | Year          |
              | Style        |               | Beg_date      |
              | Prod_line_no |               +-------^-------+
              +--+------^----+                       |
                 |      |    +--------------------+  |
 +-------------+ |      +----| BUSINESS RESULTS   |--+
 | PLINE       | |           | Product            |
 | Prod_line_no|<+           | Quarter            |
 | Prod_line_  |             | Region             |
 |   name      |             | Revenue            |
 +-------------+             +---------+----------+
                                       |
                                       v
                              +-----------------+
                              | REGION          |
                              | Region          |
                              | Subregion       |
                              +-----------------+
```

Roll-up vs drill-down on hierarchies (Figures 29.5 and 29.6, pp. 1107–1108).

```text
  Product hierarchy                Region hierarchy

   Product category (1XX...)        Country
          ^      |                     ^     |
  roll-up |      | drill-down  roll-up |     | drill-down
          |      v                     |     v
   Product (P123, P124...)          Region (Region 1, Region 2)
          ^      |                     ^     |
          |      v                     |     v
   Style (A, B, C, D)               Subregion (Sub_reg 1..4)
          :                            :
   (lower levels, e.g. substyle, color, zipcode, may exist
    only in the ODS; drill-down stops at the lowest level
    stored in the warehouse)

  Time: week --roll-up--> quarter --roll-up--> year
        week <-drill-down- quarter <-drill-down- year
```

## Common pitfalls

- Treating "nonvolatile" as "never changes": warehouse data is read/append/purge, refreshed periodically (usually incrementally) and purged, and its schema must evolve with the sources (pp. 1103, 1112, 1116).
- Equating a warehouse with a (materialised) view: views are relational, built by one predefined query on one database and cannot be indexed independently; warehouses are persistent, multidimensional, integrated from many sources via ETL and indexable (p. 1115).
- Assuming drill-down can reach any detail: it stops at the lowest aggregation level stored in the warehouse; finer data may only be in the ODS (p. 1108).
- Mixing up star and snowflake: star has one table per dimension; snowflake normalises dimension tables into a hierarchy. A fact constellation is about several fact tables sharing dimensions, and it limits possible queries (pp. 1108–1109).
- Using bitmap indexes as a general solution: the book recommends them for low-cardinality domains (p. 1109).
- Expecting this chapter to cover column-oriented storage: it does not discuss DSM/NSM; its link to Quiz 3 is only the analytical, read-mostly workload it describes.

## Self-check

1. Give Inmon's four defining properties of a data warehouse.
2. Why can a traditional relational OLTP database not simply be optimised for OLAP?
3. What is the difference between a star schema and a snowflake schema?
4. Name the seven preprogrammed OLAP functions listed in Section 29.5.
5. How large is a bitmap index on car size for 100,000 cars with four sizes?
6. What does a join index on city in a sales fact table store?
7. List the five steps of data acquisition, and name the most labour-intensive one.
8. Give three ways a data warehouse differs from a view.

<details><summary>Answers</summary>

1. Subject-oriented, integrated, nonvolatile, time-variant, in support of management's decisions (p. 1102).
2. OLTP databases are optimised for queries touching a small part of the database and transactions updating a few tuples per relation, so they cannot be optimised for OLAP, DSS or data mining (pp. 1102–1103).
3. A star schema has a fact table with a single table per dimension; a snowflake schema normalises those dimension tables into a hierarchy (pp. 1108–1109).
4. Roll-up (drill-up), drill-down, pivot, slice and dice, sorting, selection, derived (computed) attributes (p. 1114).
5. Four bit vectors of 100,000 bits (12.5 Kbytes) each, about 50K in total (p. 1110).
6. For each city, the tuple IDs of the fact-table tuples containing that city (p. 1110).
7. Extract, format for consistency, clean, fit into the warehouse data model, load; cleaning is the largest labour-demanding component (p. 1111).
8. Any three of: persistent storage rather than materialised on demand; multidimensional with aggregation levels; indexable independently; specific functionality support; integrated, temporal data from more than one database; loaded via complex ETL rather than a predefined query (p. 1115).

</details>
