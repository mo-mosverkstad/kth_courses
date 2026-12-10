# Alternative Course Book — Chapter Summaries

Summaries of all 26 printed chapters of Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th edition (McGraw-Hill, 2020), one file per chapter. Source PDF: `…\Year 2 courses\database\Abraham-Silberschatz-Henry-F.-Korth-S.-Sudarshan-Database-System-Concepts-McGraw-Hill-Education-2019.pdf`.

This is the alternative textbook for IV1351. The main textbook, Elmasri & Navathe, is summarised in [`../course_book/`](../course_book/README.md), and every file here has a section comparing it with the matching Elmasri & Navathe chapters.

Each summary was written from the chapter's own text. Page citations such as "(p. 634)" are the book's printed page numbers. Exercises, Practice Exercises and Further Reading are not summarised. Appendix A (detailed university schema) and the online chapters 27–32 are not included.

## Layout of every file

| Section | Contents |
|---|---|
| At a glance | what the chapter is about, in a few bullets |
| Section by section | one subsection per numbered section of the chapter |
| Key terms | table of the chapter's terms, as the book defines them |
| Highlights — must know | definitions, formulas, algorithms and the book's worked examples |
| Illustrations | ASCII diagrams of the central ideas |
| Compared with Elmasri & Navathe | where the two books agree, differ in terminology, or cover different ground |
| Common pitfalls | easily confused ideas |
| Self-check | short questions, answers in a collapsed block |

## Chapters

Relevance: **core** = directly lectured and quizzed · **supporting** = background, projects or partial overlap · **outside** = not in the IV1351 syllabus.

| Ch | File | Part | Pages | Relevance | Main book |
|---|---|---|---|---|---|
| 1 | [Introduction](ch01-introduction.md) | Overview | 1–33 | supporting | 1, 2 |
| 2 | [Introduction to the Relational Model](ch02-introduction-to-the-relational-model.md) | 1 Relational Languages | 37–63 | **core** | 5, 8 |
| 3 | [Introduction to SQL](ch03-introduction-to-sql.md) | 1 Relational Languages | 65–124 | **core** | 6, 7 |
| 4 | [Intermediate SQL](ch04-intermediate-sql.md) | 1 Relational Languages | 125–180 | **core** | 5, 7, 30 |
| 5 | [Advanced SQL](ch05-advanced-sql.md) | 1 Relational Languages | 183–238 | supporting | 10, 26, 29 |
| 6 | [Database Design Using the E-R Model](ch06-database-design-using-the-er-model.md) | 2 Database Design | 241–300 | supporting | 3, 4, 9 |
| 7 | [Relational Database Design](ch07-relational-database-design.md) | 2 Database Design | 303–360 | **core** | 14, 15 |
| 8 | [Complex Data Types](ch08-complex-data-types.md) | 3 Application Design | 365–401 | outside | 12, 13, 24 |
| 9 | [Application Development](ch09-application-development.md) | 3 Application Design | 403–462 | supporting | 10, 11, 30 |
| 10 | [Big Data](ch10-big-data.md) | 4 Big Data Analytics | 467–516 | supporting | 24, 25 |
| 11 | [Data Analytics](ch11-data-analytics.md) | 4 Big Data Analytics | 519–555 | supporting | 28, 29 |
| 12 | [Physical Storage Systems](ch12-physical-storage-systems.md) | 5 Storage and Indexing | 559–584 | **core** | 16 |
| 13 | [Data Storage Structures](ch13-data-storage-structures.md) | 5 Storage and Indexing | 587–621 | **core** | 16 |
| 14 | [Indexing](ch14-indexing.md) | 5 Storage and Indexing | 623–683 | **core** | 16.8, 17 |
| 15 | [Query Processing](ch15-query-processing.md) | 6 Query Processing | 689–740 | **core** | 18 |
| 16 | [Query Optimization](ch16-query-optimization.md) | 6 Query Processing | 743–794 | **core** | 18, 19 |
| 17 | [Transactions](ch17-transactions.md) | 7 Transaction Management | 799–834 | **core** | 20 |
| 18 | [Concurrency Control](ch18-concurrency-control.md) | 7 Transaction Management | 835–904 | **core** | 21 |
| 19 | [Recovery System](ch19-recovery-system.md) | 7 Transaction Management | 907–956 | supporting | 22 |
| 20 | [Database-System Architectures](ch20-database-system-architectures.md) | 8 Parallel and Distributed | 961–1001 | outside | 2, 23 |
| 21 | [Parallel and Distributed Storage](ch21-parallel-and-distributed-storage.md) | 8 Parallel and Distributed | 1003–1036 | supporting | 23, 24 |
| 22 | [Parallel and Distributed Query Processing](ch22-parallel-and-distributed-query-processing.md) | 8 Parallel and Distributed | 1039–1093 | outside | 23, 25 |
| 23 | [Parallel and Distributed Transaction Processing](ch23-parallel-and-distributed-transaction-processing.md) | 8 Parallel and Distributed | 1097–1168 | supporting | 23, 24 |
| 24 | [Advanced Indexing Techniques](ch24-advanced-indexing-techniques.md) | 9 Advanced Topics | 1175–1205 | supporting | 16.8, 17 |
| 25 | [Advanced Application Development](ch25-advanced-application-development.md) | 9 Advanced Topics | 1209–1248 | supporting | 17, 19 |
| 26 | [Blockchain Databases](ch26-blockchain-databases.md) | 9 Advanced Topics | 1251–1282 | outside | none (see 23, 30) |

"Main book" lists the Elmasri & Navathe chapters each summary is compared against. Chapter 8 also touches E&N 26 (spatial) and 27 (text retrieval).

## Reading order by lecture

| IV1351 lecture / work | This book | Main book |
|---|---|---|
| 1 Intro to Databases | 1 | 1, 2 |
| 2 Relations | 2 | 5, 8 |
| 3 SQL | 3, 4 | 6, 7 |
| 4 Normalization | 7 | 14, 15 |
| 5 Storage | 12, 13 | 16 |
| 6 Transactions | 17, 18, 19 | 20, 21, 22 |
| 7 Indexing | 14 (+ 24 for Bloom filters, LSM trees, extendable hashing) | 16.8, 17 |
| 8 Query Optimisation | 15, 16 | 18, 19 |
| Project 1 (conceptual and logical model) | 6 | 3, 4, 9 |
| Project 2 (SQL) | 3, 4, 5.4–5.5 | 6, 7 |
| Project 3 (JDBC application) | 5.1, 9, 25.1 | 10, plus SQL injection in 30 |
| NoSQL / big data | 10, 21, 23.6 | 24, 25 |

Quiz coverage in this book: Quiz 1 → 2–4 · Quiz 2 → 7 · Quiz 3 → 12–13 · Quiz 4 → 17–18 · Quiz 5 → 14–15. Worked quiz solutions are in [`../quiz/`](../quiz/README.md).

## Where the two books differ most

- **Organisation.** Silberschatz puts SQL before design (Chapters 3–5, then 6–7). Elmasri teaches the ER model first (Chapters 3–4) and SQL after the relational model (6–7). Silberschatz splits storage into physical media (12) and file structures (13). Elmasri covers both in Chapter 16 but splits indexing into Chapter 17.
- **Notation.** Silberschatz writes projection as uppercase Π, uses lowercase SQL keywords, and draws E-R entity sets as split rectangles with **l..h** limits on the lines. Elmasri draws attributes as ovals and uses **(min, max)** pairs. The two books place the limits on opposite sides of the relationship; Chapter 6 shows exactly how each one reads.
- **Cost model.** Silberschatz counts both block transfers and seeks, b·t_T + S·t_S (Chapter 15). Elmasri counts block accesses only.
- **B+-tree order.** Silberschatz uses a single n (at most n pointers and n − 1 keys per node). Elmasri uses p and p_leaf. Both definitions are given side by side in Chapter 14.
- **Normalization.** Silberschatz calls the reduced set of FDs a *canonical cover*, and Elmasri calls it a *minimal cover* (Chapter 7).
- **Only in Silberschatz.** Window and ranking functions (5.5), `lateral` and `unique` subqueries (3.8), flash/SSD and column stores (12–13), LSM trees and Bloom filters (14.8, 24), snapshot isolation in depth (18.8), Paxos and Raft (23.8), and blockchain (26).
- **Only in Elmasri.** SQLJ, the relational calculus (Silberschatz moves it to an online chapter), mandatory access control and Bell–LaPadula, and the course slides' "anchor" terminology for index entries (E&N Ch 17 IV1351 notes).

## A caveat on figures and formulas

The PDF's text extraction flattens figures and tables, and drops or garbles some symbols (⋈, σ, Π, Greek letters, ⌈ ⌉, ⌊ ⌋, fraction bars, subscripts, and underscores in names like `dept_name`). Where a summary reproduces a figure, the layout was rebuilt from the figure's labels and the surrounding prose, so it may not match the book's drawing exactly. Formulas, definitions and worked numbers were checked against the text.

Each chapter file marks the places where its content is not a direct copy of the book:

- **Book misprints** are noted where they occur. Examples are the equivalence rules 14a/16b in Chapter 16, "SATA-3 = 6 gigabytes per second" in Chapter 12, and errors in several code figures in Chapters 5, 9 and 25. They are either corrected with a note or kept as printed with a note.
- **Formulas whose fraction bars were lost** were rebuilt and labelled. Examples are Amdahl's law in Chapter 20 and the selectivity formulas in Chapter 16.
- **Figures that could not be recovered**, such as the k-d tree in Chapter 14 and the quadtree in Chapter 24, are described in prose instead of drawn.
- **Illustrative numbers that are not the book's**, such as sample GPAs for the ranking functions in Chapter 5 and elevator-algorithm track numbers in Chapter 12, are labelled as illustrative.
