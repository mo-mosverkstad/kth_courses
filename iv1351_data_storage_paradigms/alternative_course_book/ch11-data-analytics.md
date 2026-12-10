# Chapter 11 — Data Analytics

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Four: Big Data Analytics · pp. 519–555
> **IV1351 relevance:** **Supporting.** Data warehousing and OLAP background (star schema, fact and dimension tables, cubes); data mining is outside the syllabus.
> **Main course book:** Elmasri & Navathe [Ch 29](../course_book/ch29-data-warehousing-and-olap.md) (data warehousing and OLAP) and [Ch 28](../course_book/ch28-data-mining.md) (data mining).

## At a glance

- **Data analytics** is the processing of data to infer patterns, correlations or models for prediction; the results drive business decisions (p. 519). **Business intelligence** is a broadly similar term; **decision support** is narrower (reporting and aggregation, no machine learning) (p. 521).
- A **data warehouse** is a repository of information gathered from multiple sources, stored under a unified schema at a single site, and kept for a long time so historical data can be accessed. Getting data in is **ETL** (extract, transform, load), or **ELT** when transformation happens inside the warehouse (pp. 520–524).
- Warehouse schemas are built from **fact tables** (large, one tuple per event, with **dimension attributes** and **measure attributes**) and **dimension tables**. Fact table plus dimension tables plus foreign keys is a **star schema**; multiple levels of dimension tables give a **snowflake schema** (pp. 524–525).
- Warehouses rarely update records, so they need no concurrency-control overhead, and they favour **column-oriented storage** (pp. 525–526). A **data lake** stores data in many formats without an up-front common schema (p. 527).
- **OLAP** lets an analyst interactively view **cross-tabs** (pivot-tables) over a **data cube**, using **pivoting, slicing, dicing, rollup and drill down**, along **hierarchies** on dimensions. With n dimensions there are 2^n groupings (pp. 527–532).
- Cross-tabs are stored relationally using a special value **all** (SQL uses null). SQL offers `pivot`, `group by cube`, `group by rollup`, `grouping sets` and the `grouping()` function. Implementations are **MOLAP**, **ROLAP** or **HOLAP** (pp. 532–538).
- **Data mining** finds useful patterns in large, disk-resident databases. The chapter outlines **classification** (decision trees, Bayesian, SVM, neural networks), **regression**, **association rules** (support and confidence), **clustering** and **text mining** (pp. 540–549).

## Section by section

### Chapter introduction

- Decision-making benefits from using past data to predict the future. Two extremes: online advertisement systems make many low-value decisions (which advertisement to show each user) whose total value is very high; manufacturers and retailers make decisions months ahead on what to make or stock, where errors mean unsold inventory or lost revenue (p. 519).
- **Data analytics** refers broadly to processing data to infer patterns, correlations, or models for prediction. Organizations invest heavily in gathering or purchasing data and building analytics systems (p. 519).

### 11.1 Overview of Analytics

- Large companies have diverse data sources under different schemas. For performance and organizational-control reasons, sources usually do not allow other parts of the company to retrieve data on demand (p. 519).
- So data is gathered into one location, a **data warehouse**, under a unified schema usually designed for efficient analysis, even at the cost of redundant storage. Warehouses today also store data from non-relational sources where schema unification is not possible (pp. 519–520).
- Some sources contain errors that can be detected and corrected using business constraints, and data from different sources may contain duplicates. Collecting, cleaning/deduplicating and loading are the **extract, transform and load (ETL)** tasks (p. 520).
- The most basic analytics is generating **aggregates and reports**. Aggregates are usually shown as charts. **Dashboards** display charts of key organizational parameters such as sales, expenses and product returns (p. 520).
- Systems that answer aggregate queries on large data in almost real time (rather than after tens of minutes or hours) are **online analytical processing (OLAP)** systems (Section 11.3) (p. 520).
- **Statistical analysis** tools include the open-source R language/environment and commercial SAS and SPSS. R has many packages, including machine-learning algorithms, and has been integrated with databases and with Apache Spark. The book does not cover statistics further (p. 520).
- **Prediction** example, loan default (pp. 520–521): the bank examines past customers' default history, finds key features (salary, education level, job history, …), builds a prediction model such as a decision tree, then feeds a new applicant's features into the model to get, for example, an estimated likelihood of default.
- Car example: a company may find that most of its small sports cars are bought by young women with annual incomes above $50,000, and target marketing accordingly (p. 521).
- **Data mining** combines knowledge-discovery techniques from machine learning with efficient implementation techniques for extremely large databases (Section 11.4) (p. 521).
- **Business intelligence (BI)** is used in a broadly similar sense to data analytics. **Decision support** is related but narrower: reporting and aggregation, not machine learning or data mining. Decision-support queries typically use SQL over large amounts of data, unlike OLTP queries that read a small amount of data and perform a few small updates (p. 521).

### 11.2 Data Warehousing

- Data may sit in different locations, operational systems or schemas, e.g. manufacturing-problem data and customer-complaint data in different database systems. Organizations also buy external data such as mailing lists or credit scores from credit bureaus (p. 521). Footnote 1: credit bureaus gather consumer information from multiple sources and compute a creditworthiness score.
- Querying individual sources is cumbersome and inefficient, and sources may keep only current data while decision makers need history (pp. 521–522).
- **Definition.** A **data warehouse** is a repository (or archive) of information gathered from multiple sources, stored under a unified schema, at a single site. Data is stored for a long time, permitting access to historical data. It gives a single consolidated interface, makes decision-support queries easier to write, and keeps the decision-support workload off the OLTP systems (p. 522).

**11.2.1 Components of a Data Warehouse**

- Figure 11.1: data sources 1…n → data loaders → DBMS / data warehouse → query and analysis tools (p. 522). Issues to address:
- **When and how to gather data** (pp. 522–523).
  - **Source-driven architecture**: sources transmit new information continually (as transactions happen) or periodically (e.g. nightly).
  - **Destination-driven architecture**: the warehouse periodically requests new data from the sources.
  - Unless updates are replicated synchronously (expensive), the warehouse is never quite up to date, so queries run on data old enough to be fully replicated. Analysts traditionally accepted yesterday's data; freshness needs now vary, and real-time needs may use stream processing (Section 10.5) instead of the warehouse.
- **What schema to use.** Independent sources have different schemas and possibly different data models. The warehouse performs **schema integration** and converts data before storing it, so warehouse data is not a plain copy but can be thought of as a **materialized view** of the sources (p. 523).
- **Data transformation and cleansing** (p. 523).
  - **Data cleansing** is correcting and preprocessing data, e.g. misspelled names, street/area/city names or wrong postal codes, corrected by consulting a database of street names and postal codes. The approximate matching needed is **fuzzy lookup**.
  - Duplicates in address lists are removed by a **merge–purge** operation (also called **deduplication**). Grouping records of individuals in one house so only one mailing goes to each house is **householding**.
  - Other transformations: changing units of measure, converting to another schema by joining source relations. Graphical tools specify transformations as boxes connected by data-flow edges, with conditional boxes for routing.
- **How to propagate updates.** If warehouse relations equal source relations, propagation is straightforward; otherwise it is the **view-maintenance problem** (Sections 4.2.3 and 16.5) (p. 523).
- **What data to summarize.** Raw transaction data may be too large to keep online; many queries can be answered from aggregated summaries, e.g. total clothing sales by item name and category instead of every sale (p. 523).
- **ETL vs ELT.** Extraction gets data from sources; load loads it into the warehouse. Warehouses with user-defined functions or MapReduce may extract, load, *then* transform: **extract, load, and transform (ELT)**, which permits parallel processing frameworks for the transformation (p. 524).

**11.2.2 Multidimensional Data and Warehouse Schemas**

- Warehouse relations are classified as **fact tables** and **dimension tables** (p. 524).
- **Fact tables** record information about individual events such as sales and are usually very large; e.g. one tuple per item sold in a retail store.
- Fact-table attributes are **measure attributes** (quantitative, can be aggregated, e.g. number of items sold and price) or **dimension attributes** (the dimensions on which measures and their summaries are grouped and viewed, e.g. item identifier, date, store, customer) (p. 524).
- Data modelled with dimension and measure attributes is **multidimensional data** (p. 524).
- To minimize storage, dimension attributes are short identifiers that are foreign keys into **dimension tables**. Running example (p. 524): fact table `sales(item_id, store_id, customer_id, date, number, price)`; `store_id` → `store` (city, state, country); `item_id` → `item_info` (name, category, color, size); `customer_id` → `customer` (name, address); `date` → `date_info` (month, quarter, year).
- **Star schema**: a fact table, multiple dimension tables, and foreign keys from the fact table to the dimension tables (Figure 11.2) (p. 524).
- **Snowflake schema**: multiple levels of dimension tables, e.g. `item_info.manufacturer_id` → a manufacturer table. Complex designs may also have more than one fact table (p. 524).

**11.2.3 Database Support for Data Warehouses**

- OLTP databases support many small queries, possibly with updates; warehouses process far fewer queries, each accessing much more data (p. 525).
- In a warehouse new records are inserted and old ones may be deleted to make space, but records are **typically never updated** once added. So warehouses need **no concurrency-control overhead**, which otherwise costs time and storage (multiple versions kept to avoid conflicts between small update transactions and long read-only ones) (p. 525).
- **Row-oriented storage**: all attributes of a tuple stored together, tuples stored sequentially. **Column-oriented storage**: each attribute in a separate file, values of successive tuples at successive positions. With fixed-size types, attribute A of the i-th tuple is at offset (i − 1) × (size of A's values) in A's file (pp. 525–526).
- Two major benefits of column storage (p. 526):
  1. Queries touching few attributes of a wide relation do not fetch the rest from disk; in row storage irrelevant attributes are fetched and may even be prefetched into processor cache, wasting cache space and memory bandwidth.
  2. Storing values of the same type together makes compression more effective, reducing disk cost and retrieval time.
- Drawback: storing or fetching a single tuple needs multiple I/O operations. Hence column stores are not widely used for OLTP but are widely used for warehousing, where queries scan and aggregate many tuples (Section 13.6) (p. 526).
- Pure warehouse systems: Teradata, Sybase IQ, Amazon Redshift. Traditional databases adding columnar storage: Oracle, SAP HANA, Microsoft SQL Server, IBM DB2 (p. 526).
- In the 2010s Big Data systems that query data in files became part of warehouse infrastructure, motivated by log files (Section 10.3). Apache Hadoop with Hive runs SQL on Hadoop; Cloudera and Hortonworks optimize Hive; Apache Spark supports SQL on files. Compressed columnar file formats **ORC** and **Parquet** are used for log records (Section 13.6) (p. 526).

**11.2.4 Data Lakes**

- A **data lake** is a repository where data can be stored in multiple formats, including structured records and unstructured files, without creating a common schema and transforming data to it (p. 527).
- Unlike warehouses, data lakes need no up-front preprocessing but need more effort when creating queries, and querying tools must be flexible. Apache Hadoop and Apache Spark are popular because they query both structured and unstructured data (p. 527).

### 11.3 Online Analytical Processing

- Analysis looks for patterns when data is grouped in "interesting" ways: summing credit hours per department shows which departments have high teaching load; retail sales may be grouped by product, date or month, color or size, or customer profile (p. 527).

**11.3.1 Aggregation on Multidimensional Data**

- Running example (p. 527): `sales(item_name, color, clothes_size, quantity)` with item_name ∈ {skirt, dress, shirt, pants}, color ∈ {dark, pastel, white}, clothes_size ∈ {small, medium, large}, and quantity the total number of items for a given {item_name, color, clothes_size}. Instance in Figure 11.3 (36 tuples, reproduced under Highlights) (p. 528).
- `quantity` is a measure attribute; `item_name`, `color`, `clothes_size` are dimension attributes. A realistic version would add time and location dimensions and a monetary measure (p. 527).
- Figure 11.4 is a **cross-tabulation** (**cross-tab**), also called a **pivot-table**: totals for each (item_name, color) with clothes_size = all, i.e. summed over all sizes (pp. 527–529).
- **Cross-tab definition** (p. 529): a table derived from a relation R where values of attribute A form the column headers and values of attribute B form the row header (in Figure 11.4, A = color, B = item_name). Cell (aᵢ, bⱼ): if at most one tuple has that value, the cell value comes from that tuple; if several can, it is an aggregate over them. Cell (skirt, pastel) = 35, from three tuples with 11, 9 and 15.
- Most cross-tabs have an extra total row and total column (p. 529).
- **Data cube**: the n-dimensional generalization of a two-dimensional cross-tab. Figure 11.5 has dimensions item_name, color, clothes_size and measure quantity. A dimension value may be **all**, giving a summary over that dimension. All cells hold values even if not visible (p. 529).
- Size: 3 colors × 4 items × 3 sizes = 36 cells; with summary values, 4 × 5 × 4 = **80**. For a table with n dimensions, aggregation can be done with grouping on each of the **2^n** subsets of the dimensions (the extraction prints "2n"; the superscript was lost) (pp. 529–530). Footnote 2: grouping on all n dimensions is useful only if the table may have duplicates.
- An **OLAP system** lets an analyst look at different cross-tabs on the same data by interactively selecting the attributes. Each cross-tab is a two-dimensional view on the cube (p. 530).
- **Pivoting**: changing the dimensions used in a cross-tab (p. 530).
- **Slicing**: viewing a cross-tab on item_name and color for a fixed value of clothes_size (e.g. large) instead of the sum over all sizes. Sometimes called **dicing**, particularly when values for multiple dimensions are fixed. Dimension attributes not in the cross-tab are shown above it, with value all or the fixed slice value (p. 530).
- **Rollup**: moving from finer to coarser granularity by aggregation. Figure 11.4 is the cube rolled up on clothes_size. **Drill down**: the opposite, finer from coarser. Finer data cannot be derived from coarser data; it must come from the original data or finer summaries (pp. 530–531).
- **Hierarchies**: the levels of detail of an attribute. Figure 11.6a, time: datetime → hour of day; datetime → date → day of week; date → month → quarter → year. Figure 11.6b, location: city → state → country → region. Clothes: item_name → category, with skirts and dresses under womenswear and pants and shirts under menswear (p. 531).
- An analyst may view menswear/womenswear totals, **drill down** the hierarchy to items, or **drill up** to coarser aggregates. Both levels can share one cross-tab (Figure 11.7) (p. 532).

**11.3.2 Relational Representation of Cross-Tabs**

- A cross-tab's number of columns depends on the data, which is undesirable for storage but desirable for display. A cross-tab without summaries maps easily to fixed columns; with summaries, introduce the special value **all** for subtotals (Figure 11.8). **The SQL standard uses null in place of all**; the book keeps all to avoid confusion with regular nulls (p. 532).
- (skirt, all, all, 53) and (dress, all, all, 35) come from a `group by item_name`; tuples with all for item_name come from `group by color, clothes_size`; the (all, all, all) tuple from a `group by` with no attributes (which can simply be omitted in SQL). **all** can be thought of as the set of all values for an attribute (p. 532).
- Hierarchies as relations: `itemcategory(item_name, category)` joined with `sales` and aggregated gives a cross-tab with hierarchy. A city hierarchy can be one relation `city_hierarchy(ID, city, state, country, region)` or several relations each mapping one level to the next. Cities get unique IDs to separate, e.g., Springfield in Missouri from Springfield in Illinois (p. 533).

**11.3.3 OLAP in SQL**

- The need for interactive answers first led to specialized OLAP systems (Note 11.1). Many databases now implement OLAP with SQL constructs (p. 533).
- **pivot** (Section 5.5.3; supported by e.g. Microsoft SQL Server and Oracle) creates cross-tabs; the query is under Highlights and its result is Figure 11.9. The `for` clause lists the color values that become attribute names; `color` itself disappears, other attributes are retained, and the new attributes take values from `quantity`, combined by the aggregate when several tuples hit one cell (p. 534).
- `pivot` alone computes no subtotals. To get Figure 11.4's subtotals, first build Figure 11.8 with `cube`, then pivot it; then `all` must be listed in the `for` clause and `order by` adjusted to put all last (p. 534).
- A cube cannot be produced by one basic `group by` query; it would need many queries combined with `union`. **cube** and **rollup** (Section 5.5.4) run multiple group-bys in one query and return one relation like Figure 11.8 (pp. 534–536).
- `group by cube(item_name, color, clothes_size)` produces all eight groupings. Result schema `(item_name, color, clothes_size, sum(quantity))`; attributes absent from a grouping get **null**. The cube with 3 colors, 4 items, 3 sizes has **80 tuples** (p. 536).
- Figure 11.8 is a `group by cube` on item_name and color with an extra select column showing all for clothes_size. The **grouping** function returns 1 if its argument is a null generated by cube or rollup and 0 otherwise, distinguishing them from stored nulls or outer-join nulls; combined with `case` it replaces OLAP nulls with 'all' (pp. 536–537).
- **rollup** generates fewer groupings. `rollup(item_name, color, clothes_size)` gives four: {(item_name, color, clothes_size), (item_name, color), (item_name), ()}. Order matters: the last attribute appears in one grouping, the penultimate in two, …, the first in all but the empty grouping (p. 537).
- Rollup matches hierarchies: for (Region, Country, State, City) one groups by Region, then drills down to (Region, Country), (Region, Country, State), (Region, Country, State, City) (p. 537).
- Multiple rollups and cubes in one `group by` combine by **Cartesian product**: `rollup(item_name), rollup(color, clothes_size)` gives 2 × 3 = 6 groupings (pp. 537–538).
- Neither cube nor rollup gives full control; **grouping sets** lists exactly the groupings wanted, e.g. only {(color, clothes_size), (clothes_size, item_name)} (p. 538).
- Specialized multidimensional query languages: **MDX** and **DAX** from Microsoft (p. 538).

**Note 11.1 — OLAP Implementation** (p. 535)

- **MOLAP** (multidimensional OLAP): the earliest systems, storing cubes in in-memory multidimensional arrays. **ROLAP** (relational OLAP): OLAP integrated into relational systems with data in a relational database. **HOLAP** (hybrid OLAP): some summaries in memory, base data and other summaries in a relational database.
- Many OLAP systems are client-server: the server holds the relational database and any MOLAP cubes; clients get views by talking to the server.
- Naïve cube computation runs one grouping at a time, needing many scans. Optimization: compute (item_name, color) from the (item_name, color, clothes_size) aggregate instead of the base relation; further, compute multiple groupings in a single scan.
- Early systems precomputed whole cubes, answering queries in seconds over millions of tuples / gigabytes. But there are 2^n groupings, more with hierarchies, so the full cube is often larger than the original relation and frequently infeasible to store.
- Better: precompute some groupings and compute others on demand from precomputed ones, e.g. (item_name, color) from (item_name, color, clothes_size).

**11.3.4 Reporting and Visualization Tools**

- **Report generators** produce human-readable summary reports, integrating database queries with formatted text and charts (bar, pie), e.g. total sales in each of the past 2 months per region (p. 538).
- Developers define report formats; variables hold parameters such as month and year; tables and charts are defined by queries using those parameters. A stored report structure can be run at any time. Facilities include table/column headers, subtotals per group, splitting long tables over pages, and per-page subtotals (p. 538).
- Figure 11.10 is a formatted quarterly sales report (reproduced under Highlights). Vendors: SAP Crystal Reports, Microsoft SQL Server Reporting Services; Microsoft Office can embed query results; Crystal Reports or Excel charts can be regenerated by re-running queries (pp. 538–539).
- **Data visualization** (graphical representation beyond basic charts) helps users examine large volumes and spot patterns visually. A single graphical screen can encode as much as many text screens (p. 539).
- Examples (p. 539): encode patient locations in red on a map to see where a disease clusters, then test hypotheses against the database; encode values as color in as little as one pixel, e.g. a two-dimensional pixel matrix of items where color intensity is the percentage of transactions buying both, so strongly associated pairs show as bright pixels.
- Web-based visualization and dashboard tools: Tableau, FusionCharts, plotly, Datawrapper, Google Charts; based on HTML and JavaScript, so they run in many browsers and on mobile devices (p. 540).
- **Interaction** is key: drill down from a yearly total to monthly figures, or add selection conditions to view subsets (p. 540).

### 11.4 Data Mining

- **Data mining** refers loosely to analyzing large databases to find useful patterns. Like machine learning or statistics it discovers rules and patterns, but it deals with large volumes of data stored primarily on disk; today many machine-learning algorithms also handle very large data, blurring the distinction. Data mining is part of **knowledge discovery in databases (KDD)** (p. 540).
- Knowledge may be **rules**, e.g. "Young women with annual incomes greater than $50,000 are the most likely people to buy small sports cars", which are not universally true and have degrees of support and confidence; or **equations** relating variables; or more generally a **model** learned from past instances. **Features** (attributes) of instances are the model's inputs; its output is a **prediction** (p. 540).
- There is a manual component: preprocessing data into an acceptable form, post-processing patterns to find novel useful ones, and choosing which pattern types to look for. Data mining is really **semiautomatic**; the book focuses on the automatic part (p. 540).

**11.4.1 Types of Data-Mining Tasks**

- **Prediction** is the most widely used: credit-card risk from age, income, debts and repayment history, with rules derived from past and current holders' attributes and behaviour (e.g. default). Others: customers likely to switch to a competitor, people likely to respond to promotional ("junk") mail, likely fraudulent calling-card usage (p. 541).
- **Associations**: books bought together, camera accessories. Associations may hint at causation: an unexpected association between a new medicine and cardiac problems led to its withdrawal (p. 541).
- Associations are **descriptive patterns**; **clusters** are another, e.g. a cluster of typhoid cases around a contaminated well over a century ago (p. 541).

**11.4.2 Classification**

- **Classification problem** (p. 541): items belong to one of several classes; given past instances (**training instances**) with their classes, predict the class of a new item from its other attributes (its class is unknown).
- Example (pp. 541–542): a credit-card company labels sample customers excellent, good, average or bad by payment history (the training set), then learns rules or models that classify a new applicant from attributes other than payment history, which new customers do not have.

*11.4.2.1 Decision-Tree Classifiers* (p. 542)

- Each **leaf** has a class; each **internal node** has a predicate (or function). Figure 11.11 uses two attributes: education level (highest degree) and income.
- To classify, start at the root and follow the edge whose predicate the instance satisfies until a leaf. A person with a masters degree and income 40K follows "masters", then "25K to 75K", reaching a leaf labelled **good**.
- Techniques for building trees are omitted (see Further Reading).

*11.4.2.2 Bayesian Classifiers* (pp. 543–544)

- They find the distribution of attribute values per class in the training data and, for a new instance d, estimate p(cⱼ|d) for every class cⱼ; the class with maximum probability is predicted.
- They use **Bayes' theorem**, p(d) can be ignored, and p(cⱼ) is the fraction of training instances in cⱼ. Worked income example (76,000 → class good) under Highlights.
- With many attributes, exact p(d|cⱼ) needs the distribution over all value combinations; most combinations would have no training instance, giving wrong decisions. **Naive Bayesian classifiers** assume independent attribute distributions and multiply per-attribute probabilities.
- Each p(dᵢ|cⱼ) comes from a per-class distribution of attribute i, usually approximated by a **histogram** (equal intervals, fraction of class-cⱼ instances in each); p(dᵢ|cⱼ) is the fraction in the interval containing dᵢ.

*11.4.2.3 Support Vector Machine Classifiers* (pp. 544–545)

- SVMs give very accurate classification across many applications and are best understood geometrically.
- Two-dimensional case (Figure 11.12): training points of class A (X marks) and class B (O marks). Many lines may separate them; the SVM picks the line whose distance from the nearest training point in either class is maximum, the **maximum margin line** (bold in the figure; other separating lines dashed). New points are classified by which side they fall on.
- Generalizes to more dimensions with a dividing **plane**. **Kernel functions** transform the input first, letting SVMs find nonlinear separating curves. With noise, where no separator exists, the line or curve that most accurately divides the points is chosen.
- SVMs are basically **binary**. For N classes, build N classifiers, classifier i deciding "class i or not" and also outputting a relatedness value; choose the class with the highest value.

*11.4.2.4 Neural Network Classifiers* (pp. 545–546)

- Several layers of "neurons", each connected to neurons of the preceding layer. The input goes to the first layer; each neuron computes a weighted combination of the previous layer's activations and produces an output. The output layer typically has one neuron per class; the neuron with maximum activation gives the predicted class.
- The **weights** are learned: start from defaults, apply each training input, and if the prediction is wrong use **backpropagation** to tweak weights toward the correct output; repeat.
- Neural networks succeed on tasks once considered very hard: vision (e.g. cat vs dog, which is basically classification; locating and labelling objects in images), speech recognition, natural-language translation.
- **Deep neural networks** have a large number of layers; **deep learning** is the set of techniques that create and train them on very large numbers of training instances.

**11.4.3 Regression** (p. 546)

- **Regression** predicts a value rather than a class: given X₁, X₂, …, Xₙ predict Y. E.g. education level and income as numbers predicting likelihood of default (percentage chance or amount).
- **Linear regression** infers coefficients a₀, a₁, …, aₙ for a linear polynomial (formula under Highlights). Fitting a general curve (polynomial or other formula) is **curve fitting**. The fit may be approximate due to noise or non-polynomial relationships, so regression seeks the best possible fit; the statistical techniques are not covered.

**11.4.4 Association Rules** (pp. 546–547)

- Examples: someone who buys bread is quite likely also to buy milk; someone who bought *Database System Concepts* is quite likely also to buy *Operating System Concepts*.
- Uses: suggest associated books; put bread near milk so shoppers finish faster, or at opposite ends of a row with other associated items between; do not discount both associated items, since the customer will probably buy the other anyway.
- Rule form `bread ⇒ milk`: customers who buy bread also tend to buy milk with high probability.
- A rule has an associated **population** (a set of instances). Grocery store: all purchases, each purchase an instance (single purchases, ignoring repeat visits). Bookstore: all customers, each customer an instance (when a purchase was made is not significant).
- **Support** and **confidence** are defined in the context of the population; definitions and the book's numbers are under Highlights. Confidence of bread ⇒ milk may differ greatly from milk ⇒ bread, although both have the same support.

**11.4.5 Clustering** (pp. 548–549)

- **Clustering** finds clusters of points in data, formalized via distance metrics in several ways: group points into k sets (for a given k) minimizing the average distance of points from the **centroid** of their cluster; or minimizing the average distance between every pair of points in each cluster. The intuition is grouping similar points together (p. 548). Footnote 3 defines the centroid (formula under Highlights).
- **Hierarchical clustering**, from biology (which clusters related items rather than predicting classes): leopards and humans under mammalia, crocodiles and snakes under reptilia, both under chordata; mammalia has subclusters carnivora and primates (p. 548).
- Statistics has studied clustering extensively; database research contributed scalable algorithms for datasets that may not fit in memory (p. 548).
- Movie-recommendation application, based on (1) the person's past preferences, (2) other people with similar past preferences, (3) those people's preferences for new movies. Cluster people by movie preferences; improve it by first clustering movies by similarity so people who saw similar (not identical) movies cluster together; alternate people/movie clustering until equilibrium. For a new user find the most similar user cluster and predict movies in movie clusters popular with it. This is **collaborative filtering**, where users collaborate in filtering information to find information of interest (pp. 548–549).

**11.4.6 Text Mining** (p. 549)

- **Text mining** applies data-mining techniques to textual documents.
- **Sentiment analysis**: score many product reviews as positive, negative or neutral. Words like excellent, good, awesome, beautiful correlate with positive sentiment; awful, average, worthless, poor quality with negative.
- **Information extraction** creates structured information from unstructured text or semi-structured data such as tables in documents. Key subtask **entity recognition**: identifying entity mentions and **disambiguating** them, e.g. Michael Jordan the basketball player vs the machine-learning professor, decided from context (sports article vs machine-learning paper). Then attributes and relationships of entities can be learned.
- Uses: analysing support conversations and social-media reviews to judge satisfaction and decide when to intervene; inferring which aspect (pricing, quality, hygiene, staff behaviour) a review is positive or negative about; extracting the service location for corrective action.
- Extracted web information can form a **knowledge graph** (Section 8.1.4), used by web search engines for more meaningful answers.

### 11.5 Summary

- Analytics systems analyze data from transaction-processing systems and other sources for business decisions; decision-support systems include OLAP and data-mining systems (p. 550).
- Warehouses gather and archive operational data for decision support and analysis of historical data, e.g. predicting trends. Data cleansing is often a major task. Warehouse schemas are multidimensional: one or a few very large fact tables and several much smaller dimension tables (p. 550).
- OLAP tools work on multidimensional data (dimension and measure attributes); the data cube is the data summarized in different ways, and precomputing it speeds up summary queries; cross-tabs show two dimensions at a time with summaries; drill down, rollup, slicing and dicing are typical operations (p. 550).
- SQL provides cube, rollup and pivot (p. 550).
- Data mining is semiautomatic analysis of large databases to find useful patterns: prediction, associations between purchases, clustering of people and movies (p. 550).
- Classification predicts test instances' classes from training instances: decision trees, Bayesian classifiers, SVMs, neural networks and deep learning (p. 550).
- Association rules identify items that co-occur frequently; **correlations look for deviations from expected levels of association**. Other types include clustering and text mining (p. 551).

## Key terms

| Term | Meaning |
|---|---|
| Data analytics | Processing of data to infer patterns, correlations, or models for prediction, used to drive business decisions (p. 519) |
| Business intelligence (BI) | Used in a broadly similar sense to data analytics (p. 521) |
| Decision support | Related but narrower: reporting and aggregation, not machine learning/data mining; typically SQL over large data (p. 521) |
| Data warehouse | Repository (archive) of information from multiple sources, under a unified schema, at a single site, stored for a long time (p. 522) |
| ETL | Extract, transform, load: getting data from sources, cleaning/deduplicating/transforming, loading into the warehouse (pp. 520, 524) |
| ELT | Extract, load, then transform inside the warehouse (UDFs or MapReduce), allowing parallel transformation (p. 524) |
| Source-driven architecture | Sources transmit new information continually or periodically to the warehouse (p. 522) |
| Destination-driven architecture | The warehouse periodically requests new data from the sources (p. 522) |
| Data cleansing | Correcting and preprocessing data (p. 523) |
| Fuzzy lookup | Approximate matching of data used during cleansing, e.g. against a street/postal-code database (p. 523) |
| Merge–purge (deduplication) | Eliminating duplicates in data from multiple sources (p. 523) |
| Householding | Grouping records of individuals in one house so only one mailing is sent per house (p. 523) |
| Fact table | Records information about individual events such as sales; usually very large (p. 524) |
| Measure attribute | Quantitative fact-table attribute that can be aggregated, e.g. number, price, quantity (pp. 524, 527) |
| Dimension attribute | Attribute on which measures and their summaries are grouped and viewed; usually a short foreign key (p. 524) |
| Dimension table | Table referenced by a fact table's dimension attribute, e.g. store, item_info, customer, date_info (p. 524) |
| Multidimensional data | Data that can be modelled with dimension and measure attributes (p. 524) |
| Star schema | A fact table, multiple dimension tables, and foreign keys from the fact table to the dimension tables (p. 524) |
| Snowflake schema | Schema with multiple levels of dimension tables (p. 524) |
| Row-oriented storage | All attributes of a tuple stored together, tuples sequentially in a file (p. 525) |
| Column-oriented storage | Each attribute stored in a separate file, successive tuples' values at successive positions (p. 525) |
| Data lake | Repository storing data in multiple formats, structured and unstructured, without a common up-front schema (p. 527) |
| OLAP | Online analytical processing: aggregate queries on large data answered in almost real time; interactive cross-tabs on the same data (pp. 520, 530) |
| Cross-tab / pivot-table | Table derived from R with values of A as column headers and values of B as row headers, cells derived or aggregated (pp. 528–529) |
| Data cube | n-dimensional generalization of a cross-tab (p. 529) |
| all | Special value representing a summary over all values of a dimension; SQL uses null instead (pp. 529, 532) |
| Pivoting | Changing the dimensions used in a cross-tab (p. 530) |
| Slicing | Viewing a cross-tab for a fixed value of another dimension (p. 530) |
| Dicing | Slicing, particularly when values for multiple dimensions are fixed (p. 530) |
| Rollup | Moving from finer- to coarser-granularity data by aggregation (p. 530) |
| Drill down | Moving from coarser- to finer-granularity data (p. 531) |
| Hierarchy | Levels of detail of an attribute, e.g. date → month → quarter → year (p. 531) |
| MOLAP / ROLAP / HOLAP | OLAP with in-memory multidimensional arrays / with data in a relational DB / hybrid (p. 535) |
| `grouping()` | Returns 1 if its argument is a null generated by cube or rollup, 0 otherwise (pp. 536–537) |
| Grouping sets | `group by` construct listing exactly the groupings to compute (p. 538) |
| MDX, DAX | Microsoft query languages for multidimensional OLAP schemas (p. 538) |
| Report generator | Tool producing human-readable summary reports from a database (p. 538) |
| Data visualization | Graphical representation of data beyond basic chart types (p. 539) |
| Data mining | Analyzing large databases to find useful patterns; semiautomatic; part of KDD (p. 540) |
| KDD | Knowledge discovery in databases (p. 540) |
| Training instances | Past instances with known classes used to learn a classifier (p. 541) |
| Classification | Predicting the class of a new item from training instances (p. 541) |
| Decision-tree classifier | Tree with a class at each leaf and a predicate/function at each internal node (p. 542) |
| Bayesian classifier | Predicts the class cⱼ maximizing p(cⱼ\|d) via Bayes' theorem (p. 543) |
| Naive Bayesian classifier | Bayesian classifier assuming independent attribute distributions (p. 543) |
| Support Vector Machine (SVM) | Classifier choosing the separator with maximum distance to the nearest training point (p. 544) |
| Maximum margin line | The separating line whose distance from the nearest point of either class is maximum (p. 544) |
| Kernel functions | Functions transforming input points so SVMs can find nonlinear separators (p. 545) |
| Backpropagation | Algorithm tweaking neural-network weights toward the correct prediction (p. 545) |
| Deep learning | Techniques that create deep (many-layer) neural networks and train them on very many instances (p. 546) |
| Regression | Predicting a value rather than a class (p. 546) |
| Linear regression / curve fitting | Finding a linear polynomial / a general curve that fits the data (p. 546) |
| Association rule | Rule such as bread ⇒ milk over a population of instances (p. 547) |
| Support | Fraction of the population satisfying both antecedent and consequent (p. 547) |
| Confidence | How often the consequent is true when the antecedent is true (p. 547) |
| Clustering | Finding clusters of points, e.g. k sets minimizing average distance to centroid (p. 548) |
| Centroid | Point whose coordinate in each dimension is the average of the set's coordinates in that dimension (p. 548) |
| Hierarchical clustering | Clusters with subclusters at several levels, e.g. chordata → mammalia → primates (p. 548) |
| Collaborative filtering | Users collaborate in filtering information to find information of interest (p. 549) |
| Text mining | Data-mining techniques applied to textual documents (p. 549) |
| Sentiment analysis | Determining whether text such as reviews is positive, negative or neutral (p. 549) |
| Information extraction / entity recognition | Creating structured information from text / identifying and disambiguating entity mentions (p. 549) |
| Knowledge graph | Graph representation of information extracted from the web (p. 549) |

## Highlights — must know

### Warehouse definition and the five build issues

- **A data warehouse is a repository (or archive) of information gathered from multiple sources, stored under a unified schema, at a single site** (p. 522).
- Five issues (pp. 522–523): when and how to gather data (source- vs destination-driven); what schema to use (integration, so the warehouse is effectively a materialized view of the sources); data transformation and cleansing (fuzzy lookup, merge–purge, householding); how to propagate updates (view maintenance); what data to summarize.

### Fact vs dimension, star vs snowflake

| | Fact table | Dimension table |
|---|---|---|
| Content | Individual events (e.g. each sale) | Descriptive details for one dimension |
| Size | Usually very large | Much smaller |
| Attributes | Dimension attributes (foreign keys) + measure attributes | Attributes like city, state, category, month |
| Example | `sales(item_id, store_id, customer_id, date, number, price)` | `store(store_id, city, state, country)` |

- **Star schema**: one fact table, dimension tables, foreign keys fact → dimension. **Snowflake schema**: dimension tables reference further dimension tables, e.g. `item_info.manufacturer_id` (p. 524).

### Why warehouses differ from OLTP databases (p. 525–526)

- Few large queries rather than many small ones with updates.
- Records are inserted and deleted but typically never updated → **no concurrency-control overhead** (time and multiversion storage).
- **Column stores**: attribute A of tuple i at offset (i − 1) × size(A). Pros: read only needed columns; better compression. Con: a single tuple needs multiple I/Os.

### The sales relation (Figure 11.3, p. 528)

| item_name | color | small | medium | large |
|---|---|---|---|---|
| dress | dark | 2 | 6 | 12 |
| dress | pastel | 4 | 3 | 3 |
| dress | white | 2 | 3 | 0 |
| pants | dark | 14 | 6 | 0 |
| pants | pastel | 1 | 0 | 1 |
| pants | white | 3 | 0 | 2 |
| shirt | dark | 2 | 6 | 6 |
| shirt | pastel | 4 | 1 | 2 |
| shirt | white | 17 | 1 | 10 |
| skirt | dark | 2 | 5 | 1 |
| skirt | pastel | 11 | 9 | 15 |
| skirt | white | 2 | 5 | 3 |

(The book lists 36 tuples `(item_name, color, clothes_size, quantity)`; here sizes are laid out as columns for compactness. Figure 11.9 shows the same data pivoted on color instead.)

### Cross-tab by item_name and color (Figure 11.4, p. 529), clothes_size: all

| item_name | dark | pastel | white | total |
|---|---|---|---|---|
| skirt | 8 | 35 | 10 | 53 |
| dress | 20 | 10 | 5 | 35 |
| shirt | 14 | 7 | 28 | 49 |
| pants | 20 | 2 | 5 | 27 |
| total | 62 | 54 | 48 | 164 |

- Cell (skirt, pastel) = 11 + 9 + 15 = 35 (p. 529).
- Cube size: 3 × 4 × 3 = 36 base cells; with all, 4 × 5 × 4 = 80. n dimensions → 2^n groupings (pp. 529–530).

### OLAP operations

| Operation | What it does (book's wording) |
|---|---|
| Pivoting | Changing the dimensions used in a cross-tab (p. 530) |
| Slicing | Cross-tab for a fixed value of a dimension, e.g. clothes_size = large (p. 530) |
| Dicing | Slicing with values for multiple dimensions fixed (p. 530) |
| Rollup | Finer → coarser granularity by aggregation; Figure 11.4 = cube rolled up on clothes_size (p. 530) |
| Drill down | Coarser → finer; needs original or finer summary data (p. 531) |
| Drill up | Moving up a hierarchy to coarser aggregates (p. 532) |

### SQL: pivot (p. 534)

```sql
select *
from sales
pivot (
    sum(quantity)
    for color in ('dark','pastel','white')
)
order by item_name;
```

Result (Figure 11.9): columns `item_name, clothes_size, dark, pastel, white`, e.g. (dress, small, 2, 4, 2), (skirt, large, 1, 15, 3). No subtotals.

### SQL: cube, rollup, grouping sets (pp. 536–538)

```sql
-- all 8 groupings; 80 result tuples
select item_name, color, clothes_size, sum(quantity)
from sales
group by cube(item_name, color, clothes_size);

-- Figure 11.8 with 'all' instead of null
select case when grouping(item_name) = 1 then 'all'
            else item_name end as item_name,
       case when grouping(color) = 1 then 'all'
            else color end as color,
       'all' as clothes_size, sum(quantity) as quantity
from sales
group by cube(item_name, color);

-- 4 groupings
select item_name, color, clothes_size, sum(quantity)
from sales
group by rollup(item_name, color, clothes_size);

-- 2 x 3 = 6 groupings
select item_name, color, clothes_size, sum(quantity)
from sales
group by rollup(item_name), rollup(color, clothes_size);

-- exactly the listed groupings
select item_name, color, clothes_size, sum(quantity)
from sales
group by grouping sets ((color, clothes_size), (clothes_size, item_name));
```

| Construct | Groupings produced |
|---|---|
| `cube(item_name, color, clothes_size)` | (item_name, color, clothes_size), (item_name, color), (item_name, clothes_size), (color, clothes_size), (item_name), (color), (clothes_size), () |
| `rollup(item_name, color, clothes_size)` | (item_name, color, clothes_size), (item_name, color), (item_name), () |
| `rollup(item_name), rollup(color, clothes_size)` | (item_name, color, clothes_size), (item_name, color), (item_name), (color, clothes_size), (color), () |
| `grouping sets ((color, clothes_size), (clothes_size, item_name))` | exactly those two |

- Missing attributes in a grouping are **null**; `grouping(x)` = 1 marks such OLAP-generated nulls (pp. 536–537).

### MOLAP, ROLAP, HOLAP and cube precomputation (Note 11.1, p. 535)

| | Storage |
|---|---|
| MOLAP | Data cubes in in-memory multidimensional arrays |
| ROLAP | Data in a relational database |
| HOLAP | Some summaries in memory; base data and other summaries relational |

- Compute coarser aggregates from finer aggregates, not from the base relation; compute several groupings in one scan.
- Full cube: 2^n groupings (more with hierarchies), often larger than the base relation. Precompute a subset; compute the rest from it.

### Bayes' theorem and naive Bayes (p. 543)

```text
              p(d | cj) · p(cj)
p(cj | d) = ---------------------
                    p(d)

naive Bayes:  p(d | cj) = p(d1 | cj) * p(d2 | cj) * ... * p(dn | cj)
```

- p(d|cⱼ): probability of generating d given class cⱼ; p(cⱼ): fraction of training instances in cⱼ; p(d): same for all classes, ignored.
- **Worked example**: classify income 76,000, bucket (75,000, 80,000).

| Class | p(d\|c) | p(c) | p(d\|c)·p(c) |
|---|---|---|---|
| excellent | 0.1 | 0.1 | 0.01 |
| good | 0.05 | 0.3 | 0.015 |

  Predicted class: **good**.

### Linear regression (p. 546)

```text
Y = a0 + a1 * X1 + a2 * X2 + ... + an * Xn
```

### Support and confidence (p. 547)

- **Support**: what fraction of the population satisfies both the antecedent and the consequent of the rule.
  - If only 0.001 percent of purchases include milk and screwdrivers, support for `milk ⇒ screwdrivers` is low (maybe a single purchase; perhaps not statistically significant). Businesses usually ignore low-support rules.
  - If 50 percent of purchases involve milk and bread, support for rules involving bread and milk (and no other item) is relatively high. The minimum desirable support depends on the application.
- **Confidence**: how often the consequent is true when the antecedent is true.
  - `bread ⇒ milk` has confidence 80 percent if 80 percent of purchases that include bread also include milk. Low-confidence rules are not meaningful; business rules usually have confidence well below 100 percent, physics rules may be high.
  - Confidence of `bread ⇒ milk` can differ greatly from `milk ⇒ bread`; both have the same support.
- The book states these in words. Written as fractions over the population (consistent with the definitions, not printed in the book): support(A ⇒ B) = |instances containing A and B| / |population|, confidence(A ⇒ B) = |instances containing A and B| / |instances containing A|.

### Centroid (Footnote 3, p. 548)

```text
centroid of {(x1,y1), (x2,y2), ..., (xn,yn)} = ( (Σ_{i=1..n} xi) / n , (Σ_{i=1..n} yi) / n )
```

### Classifier comparison

| Classifier | Idea | Multi-class |
|---|---|---|
| Decision tree | Predicates at internal nodes, class at leaves; walk root → leaf (p. 542) | Native |
| Bayesian | Max p(cⱼ\|d) via Bayes; naive version assumes independence; histograms per class (p. 543) | Native |
| SVM | Maximum margin line/plane; kernels for nonlinear (pp. 544–545) | N one-vs-rest classifiers, pick highest relatedness |
| Neural network | Layers of weighted combinations; backpropagation; output neuron per class (p. 545) | Native |

### Formatted report (Figure 11.10, p. 539)

Acme Supply Company, Inc., Quarterly Sales Report, Period: Jan. 1 to March 31, 2009.

| Region | Category | Sales | Subtotal |
|---|---|---|---|
| North | Computer Hardware | 1,000,000 | |
| | Computer Software | 500,000 | |
| | All categories | | 1,500,000 |
| South | Computer Hardware | 200,000 | |
| | Computer Software | 400,000 | |
| | All categories | | 600,000 |
| | | Total Sales | 2,100,000 |

## Illustrations

Data-warehouse architecture (Figure 11.1, p. 522):

```text
 data source 1 ─┐
 data source 2 ─┼──> data loaders ──> [ DBMS : data warehouse ] ──> query and analysis tools
      ...       │
 data source n ─┘
```

Star schema (Figure 11.2, p. 525):

```text
  item_info                                         store
 ┌──────────┐                                    ┌──────────┐
 │ item_id  │◄──────┐                     ┌─────►│ store_id │
 │ itemname │       │      sales          │      │ city     │
 │ color    │       │   ┌─────────────┐   │      │ state    │
 │ size     │       └───┤ item_id     │   │      │ country  │
 │ category │           │ store_id    ├───┘      └──────────┘
 └──────────┘           │ customer_id ├───┐        customer
  date_info         ┌───┤ date        │   │      ┌─────────────┐
 ┌──────────┐       │   │ number      │   └─────►│ customer_id │
 │ date     │◄──────┘   │ price       │          │ name        │
 │ month    │           └─────────────┘          │ street      │
 │ quarter  │                                    │ city        │
 │ year     │                                    │ state       │
 └──────────┘                                    │ zipcode     │
                                                 │ country     │
                                                 └─────────────┘
```

Snowflake variant (p. 524): `item_info.manufacturer_id ──► manufacturer(...)`, a second level of dimension table.

Row vs column storage (p. 525):

```text
row-oriented (one file)           column-oriented (one file per attribute)
t1: a1 b1 c1                      A-file: a1 a2 a3 ...   value of A for tuple i at
t2: a2 b2 c2                      B-file: b1 b2 b3 ...   offset (i-1) * size(A)
t3: a3 b3 c3                      C-file: c1 c2 c3 ...
```

Data cube (Figure 11.5, p. 530). The front face is the color × item_name cross-tab with clothes_size = all; the depth axis is clothes_size with values small, medium, large, all. The extraction keeps the front face; the numbers on the top and side faces are too scrambled to place, so only the front is drawn:

```text
                    ┌──────┬──────┬──────┬──────┬──────┐  ╱ clothes_size:
                   ╱      ╱      ╱      ╱      ╱      ╱│ small, medium,
                  ┌──────┬──────┬──────┬──────┬──────┐ │ large, all
  color   dark    │   8  │  20  │  14  │  20  │  62  │ │
          pastel  │  35  │  10  │   7  │   2  │  54  │ │
          white   │  10  │   5  │  28  │   5  │  48  │ │
          all     │  53  │  35  │  49  │  27  │ 164  │╱
                  └──────┴──────┴──────┴──────┴──────┘
                   skirt  dress  shirt  pants   all
                               item_name
```

Hierarchies on dimensions (Figure 11.6, p. 531):

```text
 (a) time hierarchy                    (b) location hierarchy

            year                               region
             │                                   │
          quarter                             country
             │                                   │
 day of week month                             state
        ╲    │                                   │
 hour of day date                               city
        ╲    │
        date time
```

Cross-tab with hierarchy on item_name (Figure 11.7, p. 532), clothes_size: all. The extracted figure repeats the dark value in the pastel column and puts shirt's values (14, 28, 49) on the pants row and pants' values (20, 5, 27) on the shirt row. The rows below are rebuilt from Figure 11.4 so they agree with the rest of the chapter. The subtotal and total rows match the extraction except for pastel:

```text
category     item_name   dark  pastel  white  total
womenswear   skirt          8      35     10     53
             dress         20      10      5     35
             subtotal      28      45     15     88
menswear     pants         20       2      5     27
             shirt         14       7     28     49
             subtotal      34       9     33     76
total                      62      54     48    164
```

Relational representation with all (Figure 11.8, p. 533):

```text
item_name  color   clothes_size  quantity
skirt      dark    all                  8
skirt      pastel  all                 35
skirt      white   all                 10
skirt      all     all                 53
dress      dark    all                 20
dress      pastel  all                 10
dress      white   all                  5
dress      all     all                 35
shirt      dark    all                 14
shirt      pastel  all                  7
shirt      white   all                 28
shirt      all     all                 49
pants      dark    all                 20
pants      pastel  all                  2
pants      white   all                  5
pants      all     all                 27
all        dark    all                 62
all        pastel  all                 54
all        white   all                 48
all        all     all                164
```

Rollup lattice for `rollup(item_name, color, clothes_size)` vs cube (p. 537):

```text
cube:    (i,c,s)
        ╱   │   ╲
   (i,c)  (i,s)  (c,s)          rollup keeps only the leftmost chain:
     │  ╲ ╱   ╲ ╱  │            (i,c,s) → (i,c) → (i) → ()
    (i)   (c)    (s)
       ╲   │   ╱
          ( )
```

Decision tree (Figure 11.11, p. 542). The root tests degree, and each degree branch then tests income. The edge labels survive in the extraction, but the leaf classes cannot all be matched to edges. The "none" branch (bad, average, good) and the path masters → 25K to 75K → good (stated in the text) are certain; the other leaves are marked "?":

```text
                               degree
        ┌───────────────┬─────────┴─────────┬────────────────┐
      none          bachelors            masters          doctorate
        │               │                   │                 │
      income          income              income            income
   ┌────┼─────┐      ┌──┴──┐       ┌────────┼───────┐      ┌──┴───┐
 <50K 50-100K >100K <50K >=50K   <25K  25K-75K  >75K    <25K  >=25K
  bad average good   ?     ?       ?     good      ?       ?      ?
```

(The leaf labels remaining in the extraction for the bachelors, masters and doctorate branches are bad, average, good and excellent.)

SVM (Figure 11.12, p. 544), described: X marks (class A) and O marks (class B) in a plane, several dashed separating lines, and the bold **maximum margin line**, the one farthest from the nearest point of either class.

Neural network shape (p. 545):

```text
input layer      hidden layer(s)         output layer (one neuron per class)
  x1 ──┐        ┌─ n ─┐                 ┌─ class 1
  x2 ──┼──w──►  ├─ n ─┼──w──► ...  ──►  ├─ class 2     predicted = max activation
  x3 ──┘        └─ n ─┘                 └─ class k
          weights learned by backpropagation
```

## Compared with Elmasri & Navathe

| Topic | This book (Ch 11) | Elmasri & Navathe |
|---|---|---|
| Warehouse definition | Repository from multiple sources, unified schema, single site, long-term storage (11.2) | Inmon: subject-oriented, integrated, nonvolatile, time-variant collection (29.1) |
| Getting data in | ETL and ELT; source- vs destination-driven; fuzzy lookup, merge–purge, householding (11.2.1) | Five acquisition steps (extract, format, clean, fit, load), backflushing, load order, refresh and purge policies (29.4) |
| Schemas | Fact/dimension tables, measure vs dimension attributes, star, snowflake (11.2.2) | Same, plus fact constellation (shared dimension tables) and master data management (29.3) |
| Physical support | No concurrency control needed; column stores, ORC/Parquet, Hive/Spark, data lakes (11.2.3–11.2.4) | Bitmap and join indexes, summary tables, parallel SMP/cluster/MPP (29.3, 29.5) |
| OLAP operations | Pivoting, slicing, dicing, rollup, drill down/up over hierarchies; 2^n groupings (11.3.1) | Roll-up, drill-down, pivot (rotation), slice and dice, sorting, selection, derived attributes (29.3, 29.5) |
| OLAP in SQL | `pivot`, `cube`, `rollup`, `grouping sets`, `grouping()`, the all/null representation, MDX/DAX (11.3.2–11.3.3) | Mentions "SQL extensions" among query techniques but gives no SQL syntax (29.5) |
| ROLAP/MOLAP/HOLAP | Note 11.1, with cube precomputation strategy | 29.5; HOLAP as cube summaries plus drill-through to relational detail |
| Other warehouse topics | Reporting and visualization tools | Data marts, ODS/ADS, virtual/logical/federated warehouses, warehouse vs views (29.6), implementation difficulties (29.7) |
| Data mining scope | One section (11.4), mostly conceptual | A whole chapter (Ch 28) with algorithms |
| Association rules | Support and confidence in words, bread ⇒ milk, milk ⇒ screwdrivers (11.4.4) | Market-basket model, Apriori, sampling, FP-tree/FP-growth, partition algorithm with worked examples (28.2) |
| Classification | Decision trees (no construction algorithm), Bayesian/naive Bayes, SVM, neural networks/deep learning (11.4.2) | Decision-tree induction with information gain, worked example (28.3); neural networks briefly (28.5) |
| Clustering | Centroid and pairwise definitions, hierarchical clustering, collaborative filtering (11.4.5) | k-means algorithm with worked iterations, BIRCH (28.4) |
| Other mining | Regression, text mining (sentiment, information extraction, knowledge graphs) (11.4.3, 11.4.6) | Sequential patterns, time series, regression, genetic algorithms; applications; commercial tools (28.5–28.7) |
| Process | KDD named; mining described as semiautomatic (11.4) | Six-phase KDD process with a retailer example (28.1.2) |

- Terminology: E&N call pivoting "rotation" and speak of "roll-up display" / "drill-down display". This book writes "rollup" and "drill down" and adds "drill up". Both treat dicing as slicing with more than one dimension fixed or narrowed.
- For IV1351 the overlap that matters is fact vs dimension tables, star vs snowflake, OLAP operations and OLTP vs OLAP workloads. This book adds the SQL syntax (`cube`, `rollup`, `grouping sets`) and the column-store argument, which E&N treat as DSM vs NSM elsewhere.

## Common pitfalls

- **Measure vs dimension attribute.** Measures are aggregated (quantity, price); dimensions are grouped by (item, store, date). In the star schema, dimension attributes in the fact table are foreign keys (p. 524).
- **Star vs snowflake.** Snowflake is not "more fact tables"; it is **multiple levels of dimension tables**. Multiple fact tables are a separate complication the book mentions (p. 524).
- **Slicing vs dicing.** The book treats them as the same operation; "dicing" is used particularly when several dimensions are fixed (p. 530).
- **Rollup vs drill down direction.** Rollup goes to coarser data by aggregation; drill down goes finer and cannot be computed from coarser summaries (pp. 530–531).
- **Counting groupings.** `cube` on n attributes gives 2^n groupings (8 for 3); `rollup` on n attributes gives n + 1 (4 for 3), and attribute order matters for rollup but not cube. Two rollups combine by Cartesian product (2 × 3 = 6) (pp. 536–538).
- **Cube cells vs tuples.** 36 base cells, but 80 cells/tuples once all values are included (4 × 5 × 4) (pp. 529–530, 536).
- **all vs null.** The book uses all for readability; the SQL standard and actual `cube`/`rollup` output use null. Use `grouping()` to tell an OLAP null from a stored or outer-join null (pp. 532, 536–537).
- **`pivot` does not compute subtotals.** Cube first, then pivot, listing 'all' in the `for` clause (p. 534).
- **Warehouse ≠ copy of sources.** After schema integration it is effectively a materialized view, and update propagation is a view-maintenance problem (p. 523).
- **Column stores are not "always better".** Single-tuple access needs multiple I/Os, so they are not widely used for OLTP (p. 526).
- **Support vs confidence.** Support counts antecedent *and* consequent over the whole population; confidence is conditional on the antecedent, so it depends on rule direction while support does not (p. 547).
- **Naive Bayes ignores p(d)** because it is the same for every class, not because it is unimportant (p. 543).
- **Data lake vs warehouse.** A lake skips up-front schema work but makes querying harder; a warehouse does the opposite (p. 527).

## Self-check

1. What is a data warehouse, and why not just query the operational sources directly?
2. Contrast source-driven and destination-driven architectures, and say what ELT changes compared with ETL.
3. In the `sales(item_id, store_id, customer_id, date, number, price)` fact table, which attributes are measures and which are dimensions? What turns the star schema into a snowflake schema?
4. Give two reasons warehouses use column-oriented storage, one drawback, and why a warehouse needs no concurrency control.
5. For the `sales(item_name, color, clothes_size, quantity)` relation, how many cells does the data cube have with and without the all values, and how many groupings exist in general for n dimensions?
6. Define pivoting, slicing, dicing, rollup and drill down. Which one turns the cube into Figure 11.4?
7. List the groupings produced by `group by rollup(item_name), rollup(color, clothes_size)`, and say how you would get only {(color, clothes_size), (clothes_size, item_name)}.
8. What does `grouping(color)` return, and why is it needed?
9. Distinguish MOLAP, ROLAP and HOLAP, and say why entire cubes are often not precomputed.
10. Using the book's numbers, classify a person with income 76,000 with a Bayesian classifier. Then define support and confidence, and explain why `bread ⇒ milk` and `milk ⇒ bread` can differ in confidence but not support.

<details><summary>Answers</summary>

1. A repository (archive) of information gathered from multiple sources, stored under a unified schema at a single site, kept long-term for historical access. Querying individual sources is cumbersome and inefficient, sources may keep only current data, and the warehouse keeps the decision-support workload off OLTP systems (pp. 521–522).
2. Source-driven: sources send new data continually or periodically (e.g. nightly). Destination-driven: the warehouse periodically requests new data (p. 522). ELT extracts and loads first, then transforms inside the warehouse using UDFs or MapReduce, enabling parallel transformation (p. 524).
3. Measures: `number`, `price`. Dimensions: `item_id`, `store_id`, `customer_id`, `date`, which are foreign keys into dimension tables. A snowflake has multiple levels of dimension tables, e.g. `item_info.manufacturer_id` referencing a manufacturer table (p. 524).
4. Only the needed attributes are read (no wasted I/O, cache space or memory bandwidth), and same-type values compress better. Drawback: storing or fetching one tuple needs multiple I/Os. Records are typically never updated once added, so there are no conflicting concurrent writes to control (pp. 525–526).
5. 3 × 4 × 3 = 36 without all; 4 × 5 × 4 = 80 with all. 2^n groupings for n dimensions (pp. 529–530).
6. Pivoting: change the cross-tab's dimensions. Slicing: fix a value of another dimension (e.g. size large). Dicing: slicing with several dimensions fixed. Rollup: finer to coarser by aggregation. Drill down: coarser to finer. Figure 11.4 is the cube rolled up on clothes_size (pp. 530–531).
7. (item_name, color, clothes_size), (item_name, color), (item_name), (color, clothes_size), (color), (): the Cartesian product of {(item_name), ()} and {(color, clothes_size), (color), ()}. Use `group by grouping sets ((color, clothes_size), (clothes_size, item_name))` (pp. 537–538).
8. 1 if `color` is a null generated by cube or rollup, 0 otherwise. It distinguishes OLAP-generated nulls from nulls stored in the database or produced by an outer join, so `case` can replace only the former with 'all' (pp. 536–537).
9. MOLAP stores cubes in in-memory multidimensional arrays; ROLAP keeps data in a relational database; HOLAP keeps some summaries in memory and the base data and other summaries relationally. With 2^n groupings (more with hierarchies) the full cube is often larger than the base relation, so only some groupings are precomputed and the rest are computed from them (p. 535).
10. Excellent: 0.1 × 0.1 = 0.01; good: 0.05 × 0.3 = 0.015, so the person is classified **good** (p. 543). Support is the fraction of the population satisfying both antecedent and consequent; confidence is how often the consequent holds when the antecedent holds (e.g. 80 percent of bread purchases include milk). Both rules involve the same set {bread, milk}, so support is equal, but confidence conditions on different antecedents (p. 547).

</details>
