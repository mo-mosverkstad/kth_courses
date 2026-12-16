# Teacher-Style Quizzes

New quizzes built to look like the teacher's own Canvas quizzes, plus one mock exam in the old-exam
format shown in the exam lab (`materials\Exam-Lab-HT25.pdf`). Each quiz file mirrors one of the
teacher's ten quizzes. It has the same number of questions, the same point split, the same question
types and the same templates, but new content.

| Quiz | Variant A (mirrors non-graded) | Variant B (mirrors graded) |
|---|---|---|
| 1 Relational model, algebra, SQL | [quiz1-variant-A.md](quiz1-variant-A.md) · 11 q · 11 pts | [quiz1-variant-B.md](quiz1-variant-B.md) · 10 q · 4.0 pts |
| 2 Normalisation | [quiz2-variant-A.md](quiz2-variant-A.md) · 6 q · 6 pts | [quiz2-variant-B.md](quiz2-variant-B.md) · 9 q · 3.5 pts |
| 3 Storage | [quiz3-variant-A.md](quiz3-variant-A.md) · 4 q · 4 pts | [quiz3-variant-B.md](quiz3-variant-B.md) · 7 q · 4.0 pts |
| 4 Transactions | [quiz4-variant-A.md](quiz4-variant-A.md) · 14 q · 5.0 pts | [quiz4-variant-B.md](quiz4-variant-B.md) · 8 q · 4.0 pts |
| 5 Indexing & query optimisation | [quiz5-variant-A.md](quiz5-variant-A.md) · 4 q · 4 pts | [quiz5-variant-B.md](quiz5-variant-B.md) · 6 q · 4.0 pts |

**[mock-exam.md](mock-exam.md)** has 20 questions worth 50 points, with a suggested time of 3 hours.
It covers all seven modules in course order. Every question is in the exam's "Mark all correct
statements … [2p]" format with options (a)–(f).

---

## Scope

The quizzes stay inside the teacher's reading list and lectures 0–8:

| Module | Lectures | Elmasri & Navathe | Silberschatz |
|---|---|---|---|
| Intro | L0, L1 | 1, 2 | 1 |
| Relational model | L2 | 5, 8 up to 8.5 | 2 |
| SQL | L3 | 6, 7 (TRC 8.6–8.7 optional) | 3, 4 except 4.3, 4.6, 4.7 |
| Normalisation | L4 | 14, 15.1–15.2 | 7.1–7.5 |
| Storage | L5 | 16 | 12, 13 |
| Transactions | L6 | 20, 21.1 | 17, 18.1, 18.2 |
| Indexing | L7 | 17, 16.8 | 14.1–14.8 |
| Query optimisation | L8 | 18, 19.1 | 15, 16.1–16.2 |

Some topics appear in the earlier practice quizzes but are left out here because they fall outside
that list:

- recovery algorithms;
- timestamp ordering, optimistic concurrency control, multiversion concurrency control and intention locks;
- 3NF synthesis, the BCNF decomposition algorithms, the chase, and MVDs/4NF;
- cost-based size estimation;
- JDBC.

---

## IMDB questions

Quiz 1 and the mock exam ask real IMDB questions, as the teacher does. The answers were computed on
a local SQLite copy of `materials\imdb_dump.sql`. That copy reproduces all four of the teacher's known
IMDB answers exactly:

- the rating-1 title with the most votes is `tt1852818`;
- titles with at least 500 000 votes average 8.1743, over 70 titles;
- 1440 shows have 50–99 episodes;
- the worst-rated 'Action,Comedy' title is *Smith & Wesson*, rated 1.7.

The model queries are written in PostgreSQL syntax. The distractors are the real results of the
usual near-miss queries: an exclusive bound instead of an inclusive one, a missing type filter, or
NULLs counted as 0. To check an answer yourself:

```bash
sudo -u postgres psql -d imdb
```

---

## How the answers were checked

Every number was computed by script before it was written down. This covers:

- closures, keys and covers;
- page capacities, RAID and buffer victims;
- schedules, conflict graphs, lock tables and deadlocks;
- extendible-hashing states, sort runs and join costs;
- all IMDB results.

A second, independent pass recomputed a sample, and everything matched:

- quiz 5 A and B: every number, both hash traces, the sort and the joins;
- quiz 3 A and B: the slotted-page capacities;
- quiz 1 and the mock exam: all the IMDB results.

The same simulator also reproduces the teacher's own non-graded quiz 5 hash answer.

## Things to know

**Estimated point values.** Some point values were not visible in the teacher's material, so they
were filled in by analogy. Each file says which ones:

- quiz 3: everything except the slotted-page question;
- quiz 2: variant A Q1, Q2 and Q6, and variant B Q1;
- quiz 4: variant A Q3.

**Graded quiz 4 total.** The graded quiz 4 screenshots add up to 4.0 pts, but `graded-quiz4.md`
says 3.6. Variant B uses the screenshot values.

**Answers that depend on the course's 2NF rule.** A few quiz 2 answers rely on the course judging
2NF per candidate key, and they would flip under the textbook definition. The explanation says so
each time.

**Extendible hashing.** Every hashing question states whether it uses the most significant bits
(as the slides and graded quiz 5 do) or the least significant bits (as non-graded quiz 5 and the
exam do).
