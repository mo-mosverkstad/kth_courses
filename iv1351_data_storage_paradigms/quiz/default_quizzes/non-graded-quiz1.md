# Non-Graded Quiz 1 — SQL, Sets & The Relational Basics

11 questions. **Score: 7 / 11.** Wrong: Q3, Q4, Q7, Q11.

| Question | Topic | Status |
|---|---|---|
| Q3 | `BETWEEN` is inclusive on both ends | ❌ answered 1449, correct is **1440** |
| Q4 | an INNER JOIN is also a filter | ❌ answered *Dobol trobol* 1.9, correct is **Smith & Wesson 1.7** |
| Q7 | SQL aggregates ignore NULL | ❌ answered True, correct is **False** |
| Q11 | read the premise before firing a rule | ❌ answered False, correct is **True** |

IMDB questions were verified by running the queries against the local PostgreSQL `imdb`
database.

---

## Table of Contents

- [Part I — Concepts You Need](#part-i--concepts-you-need)
- [Part II — Question by Question](#part-ii--question-by-question)
- [Part III — The Four Mistakes In Depth](#part-iii--the-four-mistakes-in-depth)
- [Part IV — Cheat Sheet](#part-iv--cheat-sheet)

---

# Part I — Concepts You Need

## 1. SQL `SELECT` anatomy

```
  SELECT   <projection list>      which COLUMNS come out
  FROM     <tables>               where rows come from
  WHERE    <row predicate>        filter INDIVIDUAL rows
  GROUP BY <columns>              bucket rows
  HAVING   <group predicate>      filter BUCKETS
  ORDER BY <columns>              sort the result
```

**Logical evaluation order** (not the written order):

```
  FROM ─► WHERE ─► GROUP BY ─► HAVING ─► SELECT ─► ORDER BY
          ▲                    ▲
          no aggregates yet    aggregates available
```

Both `WHERE` and `HAVING` filter **rows** — `HAVING` filters the rows of the *grouped*
result. Neither ever removes columns.

```
  SELECT * FROM Person WHERE FirstName='Peter' AND LastName='Jackson'
         ▲                   └──────── row predicate, returns matching rows ───┘
         └── all columns

  SELECT FirstName='Peter' AND LastName='Jackson' FROM Person
         └── this is a projection of a BOOLEAN EXPRESSION.
             It returns one true/false column per row and filters NOTHING.
```

## 2. Comparison bounds — the exact words

```
  ENGLISH              SQL                 ENDPOINT
  ──────────────────────────────────────────────────────────
  at least n           >= n                included
  more than n          >  n                excluded
  at most n            <= n                included
  less than n          <  n                excluded
  between a and b      >= a AND <= b        BOTH included
```

```
  x BETWEEN a AND b   ≡   x >= a AND x <= b

               a                                      b
   BETWEEN  ───[######################################]───
   "≥a, <b" ───[######################################)───
                                                      └── BETWEEN keeps this, you may not want it
```

## 3. `DISTINCT`

`DISTINCT` is not a per-column modifier. One `DISTINCT` immediately after `SELECT`
governs the entire select list and dedupes whole result rows.

```
  ✓ SELECT DISTINCT region, language FROM akas;    unique (region, language) PAIRS
  ✗ SELECT region, DISTINCT language FROM akas;    syntax error
  ✗ SELECT region, language DISTINCT FROM akas;    syntax error
```

## 4. NULL and aggregate functions

SQL aggregates are **defined** to skip NULLs. There is no "column must be NULL-free"
precondition anywhere.

```
  col = [ 3, NULL, 7, NULL, 5 ]

  COUNT(*)    = 5     rows, NULLs included
  COUNT(col)  = 3     NON-NULL values only
  MAX(col)    = 7     NULLs skipped
  MIN(col)    = 3     NULLs skipped
  SUM(col)    = 15    NULLs skipped
  AVG(col)    = 5     = 15/3, NOT 15/5

  MAX returns NULL only when EVERY value is NULL.
```

The very existence of two different `COUNT` forms is the proof that aggregates treat
NULL as "not there" rather than as an error.

## 5. Views

A **view** is a *virtual table*: a named query whose rows are derived on demand and have
no independent physical storage.

```
  CREATE VIEW cheap_titles AS
    SELECT title_id, rating FROM ratings WHERE rating < 2;

  ─ logical representation only, no stored rows
  ─ NOT a function (no parameters, not invoked)
  ─ NOT a window (that is a frame over rows inside one query)
  ─ "relation" is the general term for ANY table, virtual or not
```

## 6. Cardinality ratios

The ratio records the **maximum** participation on each side.

```
  1. Fix one A. How many B can it relate to?   ─► 1 or N
  2. Fix one B. How many A can it relate to?   ─► 1 or N
  3. Combine:  (1,1)=1:1  (1,N)=1:N  (N,1)=N:1  (N,N)=N:M
```

```
  Students ── Course        N:M   a student takes many courses;
                                  a course holds many students
  Person ── Address        N:1   one person has one address;
                                  many people share an address
  Car ── Registration Plate 1:1   exactly one each way
```

## 7. Sets as the foundation of the relational model

Codd built the model on **set theory**:

```
  r(R) ⊆ dom(A_1) × dom(A_2) × ... × dom(A_n)
         └──────── a Cartesian product of domains ────────┘

  ⇒ a relation is a SET of tuples: unordered, no duplicates
  ⇒ relational algebra is set algebra plus σ (select) and π (project)
```

### Cartesian product: order matters, except when it doesn't

```
  A × B = { (a,b) : a ∈ A, b ∈ B }    ordered pairs, a FIRST
  B × A = { (b,a) : b ∈ B, a ∈ A }    ordered pairs, b FIRST

  In GENERAL  A × B ≠ B × A.

  BUT if A = B, substitute:
      A × B = A × A
      B × A = A × A       ⇒ EQUAL
```

Set equality by mutual inclusion: `subset(A,B) ∧ subset(B,A)` is precisely the
definition of `A = B`. It is a long way of writing "the same set".

## 8. OLTP vs OLAP

```
  ┌──────────────────────────┬──────────────────────────────────────┐
  │ OLTP (transactional)     │ OLAP (analytical)                    │
  ├──────────────────────────┼──────────────────────────────────────┤
  │ short point reads/writes │ long full-table scans                │
  │ HIGH selectivity         │ LOW selectivity (touches everything) │
  │ WHERE id = ?             │ AVG(...), SUM(...) over all rows     │
  │ many tiny transactions   │ few huge read-only queries           │
  └──────────────────────────┴──────────────────────────────────────┘
```

"Selectivity" means *how small a fraction of the table survives the filter*. An
aggregate over a full table keeps everything, so it is **low** selectivity — and
analytical, not transactional.

## 9. The IMDB schema used here

```
  titles  (title_id PK, type, primary_title, original_title,
           is_adult, premiered, ended, runtime_minutes, genres)
  ratings (title_id PK, rating, votes)
  akas    (title_id, title, region, language, types,
           attributes, is_original_title)
  episodes(episode_title_id, show_title_id, season_number, episode_number)
  people, crew
```

Two gotchas that cost points below:

```
  titles.original_title     a COLUMN on every title       ◄── reliable
  akas.is_original_title    a flag on ALTERNATE titles    ◄── sparse/incomplete
                            only 153307 of 1436745 akas rows have the value 1
```

---

# Part II — Question by Question

---

## Q1 — SQL filtering ✅

> Select all records from `Person` where `FirstName` is 'Peter' **and** `LastName` is 'Jackson'.

```sql
SELECT * FROM Person WHERE FirstName='Peter' AND LastName='Jackson'
```

The distractors:

```
  ✗ SELECT FirstName='Peter' AND LastName='Jackson' FROM Person
       projects a boolean column; returns ALL rows, filters none

  ✗ SELECT * FROM Person WHERE FirstName='Peter' AND LastName<>'Jackson'
       <> inverts the second predicate: every Peter who is NOT a Jackson
```

## Q2 — Cardinality matching ✅

```
  Students, Course             ─►  N:M
  Person, Address              ─►  N:1
  Car, Registration Plate      ─►  1:1
```

Each of the three ratios is used exactly once, which is a useful consistency check on
matching questions like this one.

## Q3 — Shows with 50–99 episodes ❌ **answered 1449, correct is 1440**

> How many shows in `episodes` have **at least 50 but less than 100** episodes?

```sql
-- MY ANSWER  (1449)
SELECT COUNT(*) FROM (
    SELECT COUNT(episodes.episode_title_id)
    FROM episodes
    GROUP BY episodes.show_title_id
    HAVING COUNT(episodes.episode_title_id) BETWEEN 50 AND 100   -- ✗ inclusive!
) AS subquery;

-- CORRECT  (1440)
SELECT COUNT(*) FROM (
    SELECT show_title_id
    FROM episodes
    GROUP BY show_title_id
    HAVING COUNT(episode_title_id) >= 50
       AND COUNT(episode_title_id) <  100
) AS subquery;
```

### What went wrong

```
  BETWEEN 50 AND 100   ≡   count >= 50 AND count <= 100
  the question wants    ≡   count >= 50 AND count <  100
                                                  ▲
                                   100 must be EXCLUDED

             50                                 99  100
  wanted  ───[###############################]  )
  mine    ───[###################################]
                                               └── 9 shows live exactly here
```

### Verified against the database

```
  BETWEEN 50 AND 100  (inclusive)   ─►  1449
  >= 50 AND < 100     (correct)     ─►  1440
  = 100  exactly                    ─►     9     ✓ 1449 − 1440 = 9
```

The arithmetic closes perfectly, which is how you know the diagnosis is right rather
than guessed.

## Q4 — Worst-rated 'Action,Comedy' original title ❌ **answered *Dobol trobol* 1.9, correct is *Smith & Wesson* 1.7**

```sql
-- MY ANSWER: joined akas to find "original" titles
SELECT MIN(ratings.rating)
FROM titles
INNER JOIN ratings ON titles.title_id = ratings.title_id
INNER JOIN akas    ON titles.title_id = akas.title_id       -- ✗ this join filters!
WHERE titles.genres = 'Action,Comedy'
  AND akas.is_original_title = 1;
-- ⇒ 1.9  (tt0402136, Dobol trobol)

-- CORRECT: "original title" is the titles.original_title COLUMN
SELECT titles.original_title, ratings.rating
FROM titles
INNER JOIN ratings ON titles.title_id = ratings.title_id
WHERE titles.genres = 'Action,Comedy'
  AND ratings.rating = (
      SELECT MIN(r.rating)
      FROM titles t
      INNER JOIN ratings r ON t.title_id = r.title_id
      WHERE t.genres = 'Action,Comedy'
  );
-- ⇒ Smith & Wesson, 1.7   (tt0495897, 32 votes, unique — no tie)
```

### What went wrong

```
  ┌──────────────────────────────────────────────────────────────────────┐
  │  AN INNER JOIN IS ALSO A FILTER.                                      │
  │  Every row without a match on the other side silently disappears.     │
  └──────────────────────────────────────────────────────────────────────┘

  Measured in the database:

     rated 'Action,Comedy' titles ................................ 582
     ... that have ANY akas row with is_original_title = 1 ....... 288
     ... silently DROPPED by my join ............................. 294   (over half)

  tt0495897  "Smith & Wesson"   rating 1.7
      its ONLY akas row:  region='PH', is_original_title = 0
      ⇒ excluded by my WHERE clause
      ⇒ the true minimum vanished and 1.9 looked like the answer
```

The `akas.is_original_title` flag is a property of *alternate-title records* and is
largely unpopulated in this dump. The authoritative field is `titles.original_title`,
which exists for every title.

```
  SANITY CHECK that would have caught this in 10 seconds:

    SELECT COUNT(*) FROM titles t JOIN ratings r USING (title_id)
    WHERE t.genres = 'Action,Comedy';                     -- 582
    -- then add the akas join and run it again             -- 288
    -- a 50% drop on a MIN query is a red flag
```

## Q5 — Unique region/language combinations ✅

```sql
SELECT DISTINCT region, language FROM akas;
```

One `DISTINCT`, directly after `SELECT`, deduping the whole `(region, language)` row.

## Q6 — Virtual table ✅

**View.** A logical table with no physical rows of its own.

## Q7 — `MAX` and NULLs ❌ **answered True, correct is False**

> `MAX(column)` requires that the column contains no NULL values.

**False.** Aggregates skip NULLs by definition.

```
  col = [ 3, NULL, 7, NULL, 5 ]

  MAX(col) = 7           no error, no warning, NULLs simply not considered
  MAX over all-NULL      = NULL   ◄── the only degenerate case

  Contrast:
     COUNT(*)   = 5      counts ROWS
     COUNT(col) = 3      counts NON-NULL VALUES
     └── these two functions would be identical if NULLs were disallowed,
         which is itself the proof that aggregates tolerate them
```

### What went wrong

I invented a precondition the language does not impose. NULL handling in SQL *is* fussy
— `NULL = NULL` is UNKNOWN, `IN` with NULL misbehaves — and that general unease got
applied to a place where the rule is actually simple and permissive.

## Q8 — WHERE and HAVING ✅

Both are used to filter out **rows** that satisfy a predicate. The alternative said
"columns", which no filtering clause ever does.

## Q9 — Foundation of the relational model ✅

**Sets.** Not graphs (that is the network/graph model), not documents (NoSQL document
stores), not networks (the pre-relational CODASYL model).

## Q10 — OLTP workloads ✅

**False.** `AVG` and `SUM` on full tables are low-selectivity, analytical (OLAP)
operations. OLTP is short, highly selective point access.

## Q11 — Cartesian product with A = B ❌ **answered False, correct is True**

> Consider sets A and B where A = B (as in `subset(A,B)` and `subset(B,A)`).
> Does this imply `A × B = B × A`?

**True.**

```
  THE GENERAL FACT (what I pattern-matched on):
      A = {1,2}, B = {x,y}
      A × B = {(1,x),(1,y),(2,x),(2,y)}
      B × A = {(x,1),(y,1),(x,2),(y,2)}
      different sets of ordered pairs  ⇒ × is NOT commutative   ✓ true in general

  THE QUESTION'S PREMISE:
      subset(A,B) ∧ subset(B,A)  ⇔  A = B        (definition of set equality)

      so B is literally the same set as A. Substitute:

          A × B  =  A × A
          B × A  =  A × A
          ─────────────────
          A × B  =  B × A                        ⇒ TRUE
```

### What went wrong

```
  ┌──────────────────────────────────────────────────────────────────────┐
  │  I answered the TOPIC ("is the Cartesian product commutative?")      │
  │  instead of the QUESTION ("given A = B, does A×B = B×A?").            │
  │                                                                       │
  │  The premise is not decoration — it is the entire question. The        │
  │  examiner wrote "subset(A,B) and subset(B,A)" precisely to see         │
  │  whether you recognise it as A = B.                                   │
  └──────────────────────────────────────────────────────────────────────┘

  FIX: before evaluating, rewrite the claim with the premise substituted in.
       "A × B = B × A"  becomes  "A × A = A × A"  — trivially true.
```

---

# Part III — The Four Mistakes In Depth

```
  ┌─────────────────────────────────────────────────────────────────────────┐
  │ Q3   INCLUSIVE vs EXCLUSIVE BOUNDS                                       │
  │      Reached for BETWEEN because the prose said "between-ish".           │
  │      BETWEEN includes both endpoints; "less than 100" excludes 100.      │
  │      Cost: 9 shows.                                                      │
  ├─────────────────────────────────────────────────────────────────────────┤
  │ Q4   AN INNER JOIN IS A FILTER                                           │
  │      Added akas to read a flag, and deleted 294 of 582 candidate rows    │
  │      in the process. Deleting rows moves a MIN.                          │
  │      Cost: the actual worst-rated title.                                 │
  ├─────────────────────────────────────────────────────────────────────────┤
  │ Q7   AGGREGATES IGNORE NULL                                              │
  │      Invented a precondition SQL does not have. MAX/MIN/SUM/AVG and      │
  │      COUNT(col) all skip NULLs silently.                                 │
  ├─────────────────────────────────────────────────────────────────────────┤
  │ Q11  READ THE PREMISE                                                    │
  │      Fired the memorised "× is not commutative" without noticing that    │
  │      the question had already set A = B.                                 │
  └─────────────────────────────────────────────────────────────────────────┘
```

### The shared failure mode

Three of the four (Q3, Q7, Q11) are the *same* error in different costumes:
**answering the topic instead of the question.**

```
  "BETWEEN sounds like between"           ─► true-ish, wrong here
  "NULL and aggregates are fussy"         ─► true-ish, wrong here
  "Cartesian products aren't commutative" ─► true-ish, wrong here
```

Each is a correct generality that does not survive contact with the specific wording.
Q4 is different in kind: a *data* assumption (`is_original_title` means what it sounds
like) that one `COUNT(*)` would have falsified.

### Checklist

1. **Underline every bound word** — *at least / more than / less than / at most* — and
   write the operator beside it before composing SQL.
2. **Count rows before and after each join.** A drop must be justified, especially under
   `MIN`, `MAX` or `COUNT`.
3. **For NULL questions, write the 5-element example array** instead of recalling a rule.
4. **For "given X, does Y follow", substitute X into Y first,** then evaluate.
5. **Verify column semantics against the data,** not against the column name.

---

# Part IV — Cheat Sheet

### Final answers

| Q | Answer |
|---|---|
| 1 | `SELECT * FROM Person WHERE FirstName='Peter' AND LastName='Jackson'` |
| 2 | Students–Course **N:M** · Person–Address **N:1** · Car–Plate **1:1** |
| **3** | **1440** — `BETWEEN 50 AND 100` wrongly includes the 9 shows with exactly 100 |
| **4** | **Smith & Wesson, rating 1.7** — use `titles.original_title`, not the akas join |
| 5 | `SELECT DISTINCT region, language FROM akas;` |
| 6 | **View** |
| **7** | **False** — aggregates ignore NULLs |
| 8 | both `WHERE` and `HAVING` filter **rows** |
| 9 | **Sets** |
| 10 | **False** — AVG/SUM on full tables is OLAP, and low selectivity |
| **11** | **True** — A = B collapses both products to A × A |

### Rules worth memorising

```
  1.  BETWEEN a AND b is INCLUSIVE at BOTH ends.
  2.  "less than n" is  < n ;  "at most n" is  <= n . Never interchange.
  3.  Aggregates IGNORE NULL. COUNT(*) ≠ COUNT(col).
  4.  MAX/MIN/SUM/AVG return NULL only if EVERY value is NULL.
  5.  DISTINCT follows SELECT immediately and governs the WHOLE select list.
  6.  WHERE = per-row predicate. HAVING = per-group predicate. Both filter ROWS.
  7.  A view is a virtual table — a stored query, not stored rows.
  8.  The relational model rests on SET theory.
  9.  A × B ≠ B × A in general, but A = B makes them equal.
 10.  subset(A,B) ∧ subset(B,A)  IS  A = B.
 11.  OLTP = short + high selectivity. OLAP = full scans + AVG/SUM.
 12.  An INNER JOIN is also a FILTER; it deletes unmatched rows.
 13.  In IMDB use titles.original_title; akas.is_original_title is incomplete.
```

### IMDB queries used

```sql
-- Q3: shows with 50..99 episodes
SELECT COUNT(*) FROM (
  SELECT show_title_id FROM episodes GROUP BY show_title_id
  HAVING COUNT(episode_title_id) >= 50 AND COUNT(episode_title_id) < 100) s;   -- 1440

-- Q4: worst-rated Action,Comedy
SELECT t.original_title, r.rating
FROM titles t JOIN ratings r ON t.title_id = r.title_id
WHERE t.genres = 'Action,Comedy'
ORDER BY r.rating ASC LIMIT 1;                        -- Smith & Wesson, 1.7

-- Q5: unique region/language pairs
SELECT DISTINCT region, language FROM akas;
```

Connect with `sudo -u postgres psql -d imdb`.
