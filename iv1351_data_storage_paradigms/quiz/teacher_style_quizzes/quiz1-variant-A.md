# Quiz 1: Relational Model, Relational Algebra & SQL — Variant A (mirrors the teacher's non-graded quiz 1)

**11 questions · 11 pts (1 pt each).** Same shape and scope as the teacher's quiz. Scope: L0–L3 · E&N ch 1, 2, 5, 6, 7, 8.1–8.5 · SKS ch 1, 2, 3, 4 (not 4.3, 4.6, 4.7).

IMDB questions use the course `imdb` database (PostgreSQL). Tables:
`titles(title_id, type, primary_title, original_title, is_adult, premiered, ended, runtime_minutes, genres)`,
`ratings(title_id, rating, votes)`, `episodes(episode_title_id, show_title_id, season_number, episode_number)`,
`akas(title_id, title, region, language, types, attributes, is_original_title)`,
`crew(title_id, person_id, category, job)`, `people(person_id, name, born, died)`.

---

## Question 1
**1 pts**

Filtering Tables

With SQL, how do you select all the records from a table named "Song" where the "Title" starts with "Love"?

( ) SELECT * FROM Song WHERE Title = 'Love%'

( ) SELECT * FROM Song WHERE Title LIKE 'Love%'

( ) SELECT Title LIKE 'Love%' FROM Song

( ) SELECT * FROM Song WHERE Title LIKE '%Love'

---

## Question 2
**1 pts**

Match the entities with the appropriate relationship.

```
Employee, Project      (an employee works on projects)          [ Choose ] ____
Employee, Department   (an employee works for a department)     [ Choose ] ____
Department, Manager    (an employee manages a department)       [ Choose ] ____

Options: 1:1 · N:1 · N:M
```

---

## Question 3
**1 pts**

In the IMDB database: How many shows in the table "episodes" have episodes in at least 5 and at most 10 different seasons (different values of season_number)?

[ ____ ]

---

## Question 4
**1 pts**

In the IMDB database: Which person is credited as director (crew.category = 'director') on the largest number of titles of type 'movie', and on how many such titles?

Name: [ ____ ]

Number of movies: [ ____ ]

---

## Question 5
**1 pts**

In the IMDB database: Which SELECT statement should you use if you want to display the number of different category values that appear in the crew table?

( ) SELECT DISTINCT COUNT(category) FROM crew;

( ) SELECT COUNT(category) DISTINCT FROM crew;

( ) SELECT COUNT(DISTINCT category) FROM crew;

( ) SELECT COUNT(category) FROM crew;

---

## Question 6
**1 pts**

A table that is defined by a query, is physically stored in the database, and is recomputed and stored again whenever its underlying base tables are modified. What is such a table called?

( ) View

( ) Base table

( ) Snapshot (state) table

( ) Materialized view

---

## Question 7
**1 pts**

SQL's AVG(column) function, which calculates the average value of a column, treats NULL values as 0 when it computes the average.

( ) True

( ) False

---

## Question 8
**1 pts**

Which of the following two statements are true?

( ) The HAVING clause is evaluated before GROUP BY, which is why it cannot contain aggregate functions such as COUNT(*).

( ) The WHERE clause is evaluated before GROUP BY, which is why it cannot contain aggregate functions such as COUNT(*).

---

## Question 9
**1 pts**

Given a relation R with attribute domains D_1, D_2, …, D_n, which of the following is the definition of R in the relational model?

( ) R ⊆ D_1 ∪ D_2 ∪ … ∪ D_n

( ) R = D_1 × D_2 × … × D_n

( ) R ⊆ D_1 × D_2 × … × D_n

( ) R ⊆ D_1 ∩ D_2 ∩ … ∩ D_n

---

## Question 10
**1 pts**

OLAP (Online Analytical Processing) workloads consist of many small and fast transactions that each read or update a few rows, such as booking a seat on a flight.

( ) True

( ) False

---

## Question 11
**1 pts**

Consider two sets A and B where B = ∅ (the empty set). Then this implies that A×B = B×A given the cartesian product operation ×.

( ) True

( ) False

---

## Answer sheet

| Q | Answer | Q | Answer |
|---|---|---|---|
| 1 | | 7 | |
| 2 | __ / __ / __ | 8 | |
| 3 | | 9 | |
| 4 | __________ , ____ | 10 | |
| 5 | | 11 | |
| 6 | | | |

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — `SELECT * FROM Song WHERE Title LIKE 'Love%'`
Indeed a pattern match needs LIKE, and `%` after the prefix means "any characters follow".
- `Title = 'Love%'` compares with the literal string *Love%*; `%` is only a wildcard inside LIKE.
- `SELECT Title LIKE 'Love%' FROM Song` projects a true/false column for every row and filters nothing (same trap as the teacher's `SELECT FirstName='Peter' …`).
- `LIKE '%Love'` matches titles that *end* with Love.

Source: L3 s.31–32 (`LIKE '%vägen'`); E&N 6.3.5; SKS 3.4.5.

### Question 2 — Employee–Project **N:M** · Employee–Department **N:1** · Department–Manager **1:1**
Fix one entity and ask how many of the other it can relate to, then reverse.
- An employee works on many projects, and a project has many employees: N:M.
- An employee works for one department, and a department has many employees: N:1.
- A department has one manager, and an employee manages at most one department: 1:1.

Each ratio is used once, as in the teacher's version. Source: E&N 3.4.2 (the COMPANY example: WORKS_ON, WORKS_FOR, MANAGES); L1 s.30 (conceptual model).

### Question 3 — **1588**
"At least 5 and at most 10" includes both ends, so this time `BETWEEN 5 AND 10` is exactly right. "Different seasons" means `COUNT(DISTINCT season_number)`.

```sql
SELECT COUNT(*)
FROM (
    SELECT show_title_id
    FROM episodes
    GROUP BY show_title_id
    HAVING COUNT(DISTINCT season_number) BETWEEN 5 AND 10
) AS subquery;
-- 1588
```

The near misses, all run on the database:

| Query variant | Result | Why it is wrong |
|---|---|---|
| `>= 5 AND < 10` | 1513 | drops the shows with exactly 10 seasons ("at most 10" includes 10) |
| `> 5 AND <= 10` | 1013 | drops the shows with exactly 5 seasons |
| `MAX(season_number) BETWEEN 5 AND 10` | 1990 | the highest season number is not the number of seasons: 532 shows have a top season of 5–10 but episodes in fewer than 5 seasons |
| `COUNT(season_number) BETWEEN 5 AND 10` | 8556 | counts episodes with a season number, not different seasons |

Episodes with a NULL season_number are ignored by `COUNT(DISTINCT …)`, as every aggregate ignores NULL. Source: L3 s.25 (BETWEEN), s.40–41 (GROUP BY / HAVING); E&N 7.1.7–7.1.8; SKS 3.7.

### Question 4 — **Satoru Kobayashi, 129**
Join crew to people (for the name) and to titles (for the type), filter both conditions in WHERE, group by person.

```sql
SELECT p.name, COUNT(*) AS movies
FROM crew AS c
JOIN people AS p ON p.person_id = c.person_id
JOIN titles AS t ON t.title_id = c.title_id
WHERE c.category = 'director'
  AND t.type = 'movie'
GROUP BY p.person_id, p.name
ORDER BY COUNT(*) DESC
LIMIT 1;
-- Satoru Kobayashi | 129      (runner-up: Minoru Inao, 105 — no tie)
```

- Leaving out `t.type = 'movie'` gives Henrique Martins with 4792 credits: almost all are TV episodes.
- Leaving out `c.category = 'director'` gives Ilaiyaraaja with 291 movie credits: he is a composer, not a director.
- `COUNT(DISTINCT c.title_id)` also gives 129, so there are no duplicate credits; grouping by name only also gives 129.

Source: L3 s.24–25 (joins in FROM/WHERE), s.40–41; E&N 7.1.7–7.1.8; SKS 3.7.

### Question 5 — `SELECT COUNT(DISTINCT category) FROM crew;`
Indeed DISTINCT inside the aggregate removes duplicate values before they are counted. It returns 12.
- `SELECT DISTINCT COUNT(category) …` counts first and then removes duplicate result rows: it returns one row, 9990049.
- `SELECT COUNT(category) DISTINCT …` is a syntax error. DISTINCT goes right after SELECT or inside the aggregate.
- `SELECT COUNT(category) …` counts every non-NULL value: 9990049.

Source: L3 s.20 (`SELECT [DISTINCT|ALL]`); E&N 7.1.7 (`COUNT(DISTINCT Salary)`); SKS 3.7.1.

### Question 6 — **Materialized view**
Indeed a materialized view is "recomputed and stored when any book arrives or gets modified" (L3 s.43).
- A view is a virtual table. It is not stored and is recomputed every time it is used (L3 s.42).
- A snapshot table (`SELECT … INTO BookDeals`) is stored, but it is static and does not update when new rows arrive (L3 s.42).
- A base table is created with CREATE TABLE and is not defined by a query (L3 s.14).

Source: L3 s.42–43; E&N 7.3.3 (view materialization); SKS 4.2.3.

### Question 7 — **False**
Aggregates ignore NULL. AVG is the sum of the non-NULL values divided by the number of non-NULL values.

```
col = [ 4, NULL, 8 ]
AVG(col)              = 12 / 2 = 6      (NULL skipped)
AVG(COALESCE(col, 0)) = 12 / 3 = 4      (what "NULL as 0" would give)
```

In the IMDB database, the average runtime_minutes of 2019 movies is 90.0148 with AVG, but 52.6188 if the NULL runtimes were counted as 0. Source: L3 s.35–36, s.40; E&N 7.1.7; SKS 3.7.4.

### Question 8 — WHERE is evaluated before GROUP BY, so it cannot contain aggregates
The order is FROM → WHERE → GROUP BY → HAVING → SELECT → ORDER BY. When WHERE runs there are no groups yet, so COUNT(*) does not exist. HAVING runs *after* GROUP BY, which is why it is the clause that may use aggregates. The first statement swaps the two clauses. Source: L3 s.40–41 (#1 WHERE, #2 HAVING); E&N 7.1.8; SKS 3.7.3.

### Question 9 — **R ⊆ D_1 × D_2 × … × D_n**
Indeed "we define a relation R as a subset of the cartesian product D_1 × … × D_n" (L2 s.14).
- `R = D_1 × … × D_n` would make every possible tuple part of the relation. That product is only the upper bound, |dom(A_1)| · … · |dom(A_n)| tuples (L2 s.16).
- A union or intersection of domains is a set of single values, not of tuples.

Source: L2 s.14–16; E&N 5.1.1; SKS 2.1.

### Question 10 — **False**
That describes OLTP: "Transactions: Fast, Small, Many Reads/Writes". OLAP is "Analysis: Big, Bulk, Aggregated Reads", e.g. AVG and SUM over whole tables (L1 s.27). Booking a flight seat is a small read-and-update transaction (flight reservation systems, L1 s.13). Source: L1 s.27; SKS 1.1.

### Question 11 — **True**
Substitute the premise before using the rule. With B = ∅: A × ∅ = ∅ and ∅ × A = ∅, so both sides are the same empty set.
"× is not commutative" (L2 s.12) is true in general, but there is nothing left to put in order when one side is empty. The exam lab makes the same point: (A × B) × C = A × (B × C) holds "if either A, B or C is empty" (marked correct). Source: L2 s.11–12; exam lab p-05/p-06; E&N 8.2.2; SKS 2.6.4.

</details>
