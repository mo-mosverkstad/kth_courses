# Quiz 1: Relational Model, Relational Algebra & SQL — Variant B (mirrors the teacher's graded quiz 1)

**10 questions · 4.0 pts.** Same shape and scope as the teacher's quiz. Scope: L0–L3 · E&N ch 1, 2, 5, 6, 7, 8.1–8.5 · SKS ch 1, 2, 3, 4 (not 4.3, 4.6, 4.7).

Note that R is always the intensional definition (schema), while r is the extensional definition (state).
IMDB questions use the course `imdb` database (PostgreSQL): `titles(title_id, type, primary_title, original_title, is_adult, premiered, ended, runtime_minutes, genres)`, `ratings(title_id, rating, votes)`, `episodes(…)`, `akas(…)`, `crew(title_id, person_id, category, job)`, `people(person_id, name, born, died)`.

---

## Question 1
**0.5 pts**

Mark all statements that are correct about the Relational Model.

[ ] An INSERT operation can only violate the entity integrity constraint.

[ ] A relation state r(R) of a relational schema R(A_1, A_2, …, A_n) is a subset of the cartesian product dom(A_1) × dom(A_2) × … × dom(A_n).

[ ] R(A_1, A_2, …, A_n) denotes the extension (the current state) of a relation, while r(R) denotes its intension.

[ ] A DELETE operation can only violate referential integrity constraints.

---

## Question 2
**0.2 pts**

One of the following statements is true regarding integrity constraints in a database.

( ) A relation schema can have several primary keys as long as each of them is minimal.

( ) Every superkey of a relation schema is also a candidate key.

( ) If {A} is a candidate key of relation schema R(A, B, C) then {A, B} is a superkey of R.

( ) Given a primary key PK = {A} of relation schema R then a tuple t ∈ r(R) may contain a NULL value for A as long as no other tuple in r(R) has a NULL value for A.

---

## Question 3
**0.5 pts**

Mark all statements that are correct in relational algebra.

[ ] Given two relations R and S with the same schema, R ∩ S = R − (R − S).

[ ] The set difference operator − is commutative.

[ ] Given a relation R(A, B, C) the following is true: π_A(π_{A,B}(R)) = π_A(R)

[ ] Given two relations R(A, B) and S(C, D) and a condition c on attribute C, the following is true: σ_c(R × S) = σ_c(R) × S

---

## Question 4
**0.2 pts**

Which of the following is a fundamental operator in Relational Algebra? (fundamental operators are used to compose the rest of the operators).

( ) Division

( ) Theta Join

( ) Set Difference

( ) Left Outer Join

---

## Question 5
**0.5 pts**

In the IMDB database, what is the **title_id** of the **longest** movie (largest runtime_minutes, type 'movie') among the movies that have received **at least 10000 votes**?

( ) tt0074006

( ) tt5275892

( ) tt8273150

( ) tt0346336

( ) tt0074084

---

## Question 6
**0.5 pts**

In the IMDB database: What is the average runtime_minutes of movies (type 'movie') that premiered in 2019?

( ) 52.6188

( ) 90.2573

( ) 90.0148

( ) 39.9731

( ) 87.1426

---

## Question 7
**0.2 pts**

**Which** of the following statements **are incorrect** about NULLs (UNKNOWN values) in SQL given the following logical operators : AND (∧), OR (∨) and NOT (¬).

[ ] UNKNOWN ∧ FALSE = UNKNOWN

[ ] UNKNOWN ∨ FALSE = UNKNOWN

[ ] ¬(UNKNOWN ∨ TRUE) = FALSE

[ ] (¬UNKNOWN) ∧ TRUE = TRUE

---

## Question 8
**0.5 pts**

Given the IMDB tables **titles** and **ratings** (PostgreSQL), which of the following SQL statements encapsulates the following query?

"Average rating per genres value of movies (type 'movie') premiered in 2019, among genres values with at least 100 rated movies, sorted from highest to lowest average rating".

( )
```sql
SELECT AVG(r.rating), DISTINCT t.genres
FROM titles AS t JOIN ratings AS r ON t.title_id = r.title_id
GROUP BY t.genres, t.type, t.premiered
HAVING COUNT(*) >= 100 AND t.type = 'movie' AND t.premiered = 2019
ORDER BY AVG(r.rating) DESC;
```

( )
```sql
SELECT AVG(r.rating), t.genres
FROM titles AS t JOIN ratings AS r ON t.title_id = r.title_id
WHERE t.type = 'movie' AND t.premiered = 2019
GROUP BY t.genres
HAVING COUNT(*) >= 100
ORDER BY AVG(r.rating) DESC;
```

( )
```sql
SELECT AVG(r.rating), t.genres
FROM titles AS t JOIN ratings AS r ON t.title_id = r.title_id
GROUP BY t.genres
HAVING COUNT(*) >= 100 AND t.type = 'movie' AND t.premiered = 2019
ORDER BY AVG(r.rating) DESC;
```

( )
```sql
SELECT AVG(r.rating), t.genres
FROM titles AS t JOIN ratings AS r ON t.title_id = r.title_id
WHERE COUNT(*) >= 100
GROUP BY t.genres
HAVING t.type = 'movie' AND t.premiered = 2019
ORDER BY AVG(r.rating) DESC;
```

---

## Question 9
**0.4 pts**

Each instance of entity A can be associated with zero or more instances of entity B, and each instance of entity B must be associated with exactly one instance of entity A. What is the relationship between A and B?

( ) 1:1

( ) M:N

( ) 1:N

---

## Question 10
**0.5 pts**

Given Band(ID, name, country) and Concert(ID, bandID, venue, year), which of the following relational algebra operations can express the following SQL query:

```sql
SELECT B.name, C.venue
FROM Band as B, Concert as C
WHERE C.bandID = B.ID and (C.year = 2023 or C.year = 2024)
```

[ ] π_{Bname,Cvenue}(σ_{Cyear=2023 ∨ Cyear=2024}(Band × σ_{CbandID=BID}(Concert)))

[ ] π_{Bname,Cvenue}(Band ⋈_{CbandID=BID} (σ_{Cyear=2023}(Concert) ∩ σ_{Cyear=2024}(Concert)))

[ ] π_{Bname,Cvenue}(σ_{CbandID=BID}(Band × σ_{Cyear=2023 ∨ Cyear=2024}(Concert)))

[ ] π_{Bname,Cvenue}(Band ⋈_{CbandID=BID} (σ_{Cyear=2023}(Concert) ∪ σ_{Cyear=2024}(Concert)))

[ ] σ_{Bname,Cvenue}(Band ⋈_{CbandID=BID} π_{Cyear=2023 ∨ Cyear=2024}(Concert))

---

## Answer sheet

| Q | Pts | Answer | Q | Pts | Answer |
|---|---|---|---|---|---|
| 1 | 0.5 | | 6 | 0.5 | |
| 2 | 0.2 | | 7 | 0.2 | |
| 3 | 0.5 | | 8 | 0.5 | |
| 4 | 0.2 | | 9 | 0.4 | |
| 5 | 0.5 | | 10 | 0.5 | |

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — the cartesian-product statement **and** the DELETE statement
Indeed "we define a relation R as a subset of the cartesian product D_1 × … × D_n" (L2 s.14), and DELETE "can only violate referential integrity constraints" (L2 s.30).
- INSERT "can violate any constraint" (L2 s.29): domain (a value outside dom(A)), key (a duplicate key), entity integrity (NULL key) and referential integrity (an FK to a missing tuple).
- The roles are swapped. R(A_1, …, A_n) is the schema, the *intension*. r(R) is the state, the *extension* (L2 s.8, s.17).

Source: L2 s.14–17, s.29–30; E&N 5.1.1, 5.3.1–5.3.2; SKS 2.1–2.2.

### Question 2 — If {A} is a candidate key of R(A, B, C) then {A, B} is a superkey of R
Indeed any superset of a key still has unique values in every tuple, so it is a superkey. It is just no longer minimal.
- A relation has exactly one designated primary key. The other minimal keys are candidate keys (L2 s.26).
- It is backwards. A candidate key is a *minimal* superkey, and {A, B} above is a superkey that is not a candidate key.
- Entity integrity allows no NULL at all in a primary key, not even one (L2 s.26).

Source: L2 s.25–26; E&N 5.2.2, 5.2.4; SKS 2.3.

### Question 3 — the intersection statement **and** the projection cascade
- R − S keeps the tuples of R that are not in S, so R − (R − S) leaves the tuples of R that *are* in S, which is R ∩ S. This is why ∩ is not fundamental (E&N 8.3.3).
- π_A(π_{A,B}(R)) = π_A(R) is correct because {A} ⊆ {A, B}. The outer list must be a subset of the inner one. This does not make π commutative.
- − is not commutative: {a, b, c} − {b, c, d} = {a}, but {b, c, d} − {a, b, c} = {d} (L2 s.10, s.12).
- c uses attribute C, which belongs to S, so σ_c(R) is not even well-formed. A selection may only be pushed below × onto the side that holds all its attributes. Here σ_c(R × S) = R × σ_c(S).

Source: L2 s.10–12, s.37–42; E&N 8.1.1–8.1.2, 8.2.1, 8.3.3; SKS 2.6.

### Question 4 — **Set Difference**
Indeed the fundamental operators are σ, π, ∪, −, × and ρ.
- Division is built from π, × and − (E&N 8.3.4).
- Theta join = σ_condition(R × S) (L2 s.43).
- Left outer join = the inner join plus the dangling tuples of R padded with NULL (L2 s.45).

Source: L2 s.36, s.42–45; E&N 8.3.3; SKS 2.6.

### Question 5 — **tt5275892**
*O.J.: Made in America*, 467 minutes, 15278 votes. The runner-up (tt0346336, *The Best of Youth*) has 366, so there is no tie.

```sql
SELECT t.title_id, t.primary_title, t.runtime_minutes, r.votes
FROM titles AS t
JOIN ratings AS r ON t.title_id = r.title_id
WHERE t.type = 'movie'
  AND r.votes >= 10000
ORDER BY t.runtime_minutes DESC NULLS LAST
LIMIT 1;
```

Where the other options come from:

| Option | What it is | Mistake that gives it |
|---|---|---|
| tt0074006 | *I, Claudius*, 669 min | forgot `type = 'movie'` (it is a tvMiniSeries) |
| tt8273150 | *Logistics*, 51420 min | forgot the votes filter (it has only 25 votes) |
| tt0346336 | *The Best of Youth*, 366 min | 2nd place |
| tt0074084 | *1900*, 317 min | 3rd place |

`> 10000` gives the same answer. In PostgreSQL, `ORDER BY … DESC` puts NULLs **first** by default. That does not matter here, because no movie with ≥ 10000 votes has a NULL runtime. Without the filters, though, NULL rows would come out on top. `MAX(runtime_minutes)` or `NULLS LAST` avoids this. Source: L3 s.28 (ORDER BY), s.40; E&N 6.3, 7.1.7; SKS 3.4.4, 3.7.

### Question 6 — **90.0148**
AVG ignores NULL: 2627 of the 4494 movies from 2019 have a runtime, and their average is 90.0148.

```sql
SELECT ROUND(AVG(runtime_minutes), 4)
FROM titles
WHERE type = 'movie' AND premiered = 2019;
-- 90.0148
```

| Option | Mistake that gives it |
|---|---|
| 52.6188 | `SUM(runtime_minutes) * 1.0 / COUNT(*)`, which treats the 1867 NULL runtimes as 0 |
| 90.2573 | `premiered >= 2019` instead of `= 2019` |
| 39.9731 | forgot `type = 'movie'` (all title types, mostly short TV episodes) |
| 87.1426 | `type IN ('movie', 'tvMovie')` |

Source: L3 s.35–36, s.40; E&N 7.1.7; SKS 3.7.4.

### Question 7 — mark **UNKNOWN ∧ FALSE = UNKNOWN** and **(¬UNKNOWN) ∧ TRUE = TRUE**
- UNKNOWN ∧ FALSE = FALSE. FALSE absorbs in AND, so the statement is incorrect.
- UNKNOWN ∨ FALSE = UNKNOWN is correct. Only TRUE absorbs in OR.
- ¬(UNKNOWN ∨ TRUE) = ¬TRUE = FALSE is correct.
- (¬UNKNOWN) ∧ TRUE = UNKNOWN ∧ TRUE = UNKNOWN. NOT never turns UNKNOWN into TRUE, so the statement is incorrect.

Source: L3 s.35–36 (NULLs, Boolean "True, False or …Unknown" s.16); E&N 7.1.1 (Table 7.1); SKS 3.6.

### Question 8 — the option with `WHERE t.type = 'movie' AND t.premiered = 2019` and `HAVING COUNT(*) >= 100`
Type and year describe one row, so they go in WHERE. "At least 100 rated movies" describes a group, so it goes in HAVING. On the database the correct statement returns 3 rows: Documentary 7.3208 (183 movies), Drama 6.7794 (243), Comedy 5.9432 (125).
- DISTINCT in the middle of the select list is a syntax error. DISTINCT must follow SELECT directly. Grouping by type and premiered would otherwise make the HAVING legal.
- t.type and t.premiered in HAVING are neither grouped nor aggregated, so PostgreSQL rejects them ("must appear in the GROUP BY clause or be used in an aggregate function").
- COUNT(*) in WHERE: aggregates do not exist before GROUP BY has run.

Source: L3 s.40–41; E&N 7.1.8; SKS 3.7.3.

### Question 9 — **1:N**
The ratio is the maximum on each side. One A relates to many B, and one B relates to at most one A, so it is 1:N. "Zero or more" and "must … exactly one" describe participation (partial on A's side, total on B's side). They do not change the ratio. Source: E&N 3.4.2; L1 s.30.

### Question 10 — the cross-product-then-select form **and** the union form
- π(σ_{CbandID=BID}(Band × σ_{year…}(Concert))) is correct. The year condition mentions only Concert, so it may be pushed down. The join condition is applied *after* the product.
- π(Band ⋈ (σ_{2023}(Concert) ∪ σ_{2024}(Concert))) is correct. A condition `p OR q` on one relation equals σ_p ∪ σ_q (exam lab p-07, option b).
- The ∩ form is wrong. No concert has year 2023 *and* 2024, so the intersection is empty and the result is ∅.
- The first option is wrong because σ_{CbandID=BID}(Concert) mentions B.ID, which is not an attribute of Concert. A join condition cannot be pushed below the × that brings both relations together (same trap as the teacher's Q10).
- The last option is wrong because σ and π are swapped: σ gets an attribute list, and π gets a condition.

Checked on a small instance (Ghost: 2023 Avicii Arena, 2024 Ullevi · Robyn: 2022 Gröna Lund · Sabaton: 2024 Avicii Arena). The SQL, the × form and the ∪ form all return {(Ghost, Avicii Arena), (Ghost, Ullevi), (Sabaton, Avicii Arena)}, and the ∩ form returns ∅. Source: L2 s.37–43; exam lab p-07; E&N 8.1–8.3, 8.5; SKS 2.6.

</details>
