# Course Book — Chapter Summaries

Summaries of all 30 chapters of Elmasri & Navathe, *Fundamentals of Database Systems*, 7th edition (Pearson, 2016), one file per chapter. Source PDF: `…\Year 2 courses\database\Fundamentals of database systems.pdf`.

Each summary was written from the chapter's own text. Page citations such as "(p. 605)" are the book's printed page numbers. Review questions, exercises and bibliographies are not summarised. Appendices A–C (alternative ER notations, disk parameters, QBE) are not included.

## Layout of every file

| Section | Contents |
|---|---|
| At a glance | what the chapter is about, in a few bullets |
| Section by section | one subsection per numbered section of the chapter |
| Key terms | table of the chapter's terms, as the book defines them |
| Highlights — must know | definitions, formulas, algorithms and the book's worked examples |
| Illustrations | ASCII diagrams of the central ideas |
| IV1351 notes | course conventions that differ from or add to the book (chapters 16, 17, 18, 20, 21 only) |
| Common pitfalls | easily confused ideas |
| Self-check | short questions, answers in a collapsed block |

The **IV1351 notes** sections hold what the lecture slides and graded quizzes confirmed, kept apart from the book's own content. The largest difference is in Chapter 17: the slides call the block pointer the "anchor" and the key the "anchor key", which is what Graded Quiz 5 Q2 turns on.

## Chapters

Relevance: **core** = directly lectured and quizzed · **supporting** = background, projects or partial overlap · **outside** = not in the IV1351 syllabus.

| Ch | File | Part | Pages | Relevance |
|---|---|---|---|---|
| 1 | [Databases and Database Users](ch01-databases-and-database-users.md) | 1 Introduction to Databases | 3–30 | supporting |
| 2 | [Database System Concepts and Architecture](ch02-database-system-concepts-and-architecture.md) | 1 Introduction to Databases | 31–58 | supporting |
| 3 | [Data Modeling Using the ER Model](ch03-er-model.md) | 2 Conceptual Data Modeling | 59–106 | supporting |
| 4 | [The Enhanced ER (EER) Model](ch04-eer-model.md) | 2 Conceptual Data Modeling | 107–148 | supporting |
| 5 | [The Relational Data Model and Constraints](ch05-relational-model-and-constraints.md) | 3 Relational Model and SQL | 149–176 | **core** |
| 6 | [Basic SQL](ch06-basic-sql.md) | 3 Relational Model and SQL | 177–206 | **core** |
| 7 | [More SQL](ch07-more-sql.md) | 3 Relational Model and SQL | 207–238 | **core** |
| 8 | [Relational Algebra and Relational Calculus](ch08-relational-algebra-and-calculus.md) | 3 Relational Model and SQL | 239–288 | **core** |
| 9 | [ER- and EER-to-Relational Mapping](ch09-er-eer-to-relational-mapping.md) | 3 Relational Model and SQL | 289–308 | supporting |
| 10 | [Introduction to SQL Programming Techniques](ch10-sql-programming-techniques.md) | 4 Database Programming | 309–342 | supporting |
| 11 | [Web Database Programming Using PHP](ch11-web-database-programming-php.md) | 4 Database Programming | 343–362 | outside |
| 12 | [Object and Object-Relational Databases](ch12-object-and-object-relational-databases.md) | 5 Object, OR and XML | 363–424 | outside |
| 13 | [XML](ch13-xml.md) | 5 Object, OR and XML | 425–458 | outside |
| 14 | [Functional Dependencies and Normalization](ch14-functional-dependencies-and-normalization.md) | 6 Design Theory | 459–502 | **core** |
| 15 | [Design Algorithms and Further Dependencies](ch15-design-algorithms-and-further-dependencies.md) | 6 Design Theory | 503–540 | **core** |
| 16 | [Disk Storage, File Structures and Hashing](ch16-disk-storage-file-structures-hashing.md) | 7 Files, Hashing, Indexing | 541–600 | **core** |
| 17 | [Indexing and Physical Database Design](ch17-indexing-and-physical-design.md) | 7 Files, Hashing, Indexing | 601–654 | **core** |
| 18 | [Strategies for Query Processing](ch18-query-processing-strategies.md) | 8 Query Processing | 655–690 | **core** |
| 19 | [Query Optimization](ch19-query-optimization.md) | 8 Query Processing | 691–744 | **core** |
| 20 | [Transaction Processing Concepts and Theory](ch20-transaction-processing-concepts.md) | 9 Transactions | 745–780 | **core** |
| 21 | [Concurrency Control Techniques](ch21-concurrency-control-techniques.md) | 9 Transactions | 781–812 | **core** |
| 22 | [Database Recovery Techniques](ch22-recovery-techniques.md) | 9 Transactions | 813–840 | supporting |
| 23 | [Distributed Database Concepts](ch23-distributed-databases.md) | 10 Distributed, NOSQL, Big Data | 841–882 | outside |
| 24 | [NOSQL and Big Data Storage Systems](ch24-nosql-and-big-data-storage.md) | 10 Distributed, NOSQL, Big Data | 883–910 | supporting |
| 25 | [MapReduce and Hadoop](ch25-mapreduce-and-hadoop.md) | 10 Distributed, NOSQL, Big Data | 911–960 | outside |
| 26 | [Enhanced Data Models](ch26-enhanced-data-models.md) | 11 Advanced Models | 961–1020 | outside |
| 27 | [Information Retrieval and Web Search](ch27-information-retrieval-and-web-search.md) | 11 Advanced Models | 1021–1068 | outside |
| 28 | [Data Mining Concepts](ch28-data-mining.md) | 11 Advanced Models | 1069–1100 | outside |
| 29 | [Data Warehousing and OLAP](ch29-data-warehousing-and-olap.md) | 11 Advanced Models | 1101–1120 | supporting |
| 30 | [Database Security](ch30-database-security.md) | 12 Security | 1121–1162 | outside |

## Reading order by lecture

| IV1351 lecture / work | Chapters |
|---|---|
| 1 Intro to Databases | 1, 2 |
| 2 Relations | 5, 8 |
| 3 SQL | 6, 7 |
| 4 Normalization | 14, 15 |
| 5 Storage | 16 |
| 6 Transactions | 20, 21, 22 |
| 7 Indexing (slides' reading list: 16.8, 17) | 16.8, 17 |
| 8 Query Optimisation | 18, 19 |
| Project 1 (conceptual and logical model) | 3, 4, 9 |
| Project 3 (JDBC application) | 10, plus SQL injection in 30 |

Quiz coverage: Quiz 1 → 5–8 · Quiz 2 → 14–15 · Quiz 3 → 16 · Quiz 4 → 20–21 · Quiz 5 → 16.8, 17, 18. Worked quiz solutions are in [`../quiz/`](../quiz/README.md).

## A caveat on figures

The PDF's text extraction flattens figures and multi-column tables, and drops some symbols (⋈, Greek letters, floor/ceiling brackets). Where a summary reproduces a figure, the layout was rebuilt from the figure's labels and the surrounding prose, so it may not match the book's drawing exactly. Formulas, definitions and worked numbers were checked against the text. Where the book itself has a misprint, the summary notes it.
