# Practice Quiz 1 — Relational Model, Relational Algebra & SQL

**21 questions.** Non-graded quiz 1 and graded quiz 1 combined and interleaved.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

IMDB questions need the local database: `sudo -u postgres psql -d imdb`

---

## Q1. Mark all statements that are correct about the Relational Model.

```
[ ]  A database state DB = {r_1, r_2, ..., r_m} with m ∈ ℕ relations is in a valid
     state if all of its relations satisfy all integrity constraints (IC).

[ ]  A foreign key from R_1 to R_2 can refer to a non existing tuple in R_2.

[ ]  A relation r = {t_1, t_2, ..., t_n} is an ordered set of tuples where
     t_i ≤ t_j for i, j ∈ ℕ and i < j.

[ ]  Given a tuple t = ⟨v_1, v_2, ..., v_n⟩ of a relation r(R) with relational
     schema R(A_1, A_2, ..., A_n) it is possible that v_1 ∈ dom(A_n) and
     v_n ∈ dom(A_1).
```

---

## Q2. With SQL, how do you select all the records from a table named "Person" where the "FirstName" is "Peter" and the "LastName" is "Jackson"?

```
( )  SELECT * FROM Person WHERE FirstName='Peter' AND LastName='Jackson'

( )  SELECT FirstName='Peter' AND LastName='Jackson' FROM Person

( )  SELECT * FROM Person WHERE FirstName='Peter' AND LastName<>'Jackson'
```

---

## Q3. Which of the following is a fundamental operator in Relational Algebra?

*(fundamental operators are used to compose the rest of the operators)*

```
( )  Natural Join      ⋈
( )  Full Outer Join   ⟗
( )  Set Intersection  ∩
( )  Cross Product     ×
```

---

## Q4. Which of the following models serves as the foundation of the relational model?

```
( )  Graphs
( )  Sets
( )  Documents
( )  Networks
```

---

## Q5. One of the following statements is true regarding integrity constraints in a database.

```
( )  A set is a valid value of an attribute domain in a relational schema.

( )  Given a primary key PK = {A, B} of relation schema R then it is possible that
     a tuple t ∈ r(R) contains a NULL value for either A or B but not for both.

( )  If PK = {A, B} is a primary key composed by attributes A and B then {A} and
     {B} cannot be primary keys.

( )  A superkey is a minimal form of a primary key.
```

---

## Q6. A Virtual Table is a logical representation of a table which does not physically exist in the database. What is a Virtual Table more often called?

```
( )  Function
( )  Window
( )  View
( )  Relation
```

---

## Q7. Mark all statements that are correct in relational algebra.

```
[ ]  Given two select operators σ_c1 and σ_c2 with conditions c_1 and c_2 the
     following is true:   σ_c1(σ_c2(R)) = σ_c2(σ_c1(R)) = σ_{c1 AND c2}(R)

[ ]  The project operator π is commutative.

[ ]  Given two relations R_1 and R_2 with m and n tuples respectively we know
     that the cross product R_1 × R_2 will yield exactly m + n tuples.
```

---

## Q8. Match the entities with the appropriate relationship.

Each ratio is used exactly once.

```
  Students, Course            ─►  ____________

  Person, Address             ─►  ____________

  Car, Registration Plate     ─►  ____________

  Available ratios:   N:M     N:1     1:1
```

---

## Q9. Which of the following statements **are incorrect** about NULLs (UNKNOWN values) in SQL given the following logical operators: AND (∧), OR (∨) and NOT (¬)?

```
[ ]  ¬ UNKNOWN = TRUE

[ ]  UNKNOWN ∧ TRUE = UNKNOWN

[ ]  FALSE ∧ UNKNOWN = ¬ TRUE

[ ]  UNKNOWN ∨ TRUE = UNKNOWN
```

---

## Q10. SQL's MAX(column) function, which calculates the maximum value of a column, requires that the column contains no NULL values.

```
( )  True
( )  False
```

---

## Q11. Given an SQL table

```
City(ID: Integer, Name: varchar(32), Regioncode: varchar(32),
     Countrycode: char(3), Population: Integer)
```

which of the following SQL statements encapsulates the following query?

> *"Average Population per region in Sweden among regions with at least 3 cities
> sorted from most populated to least populated"*

```
( )  A)
     SELECT AVG(C.Population), DISTINCT C.Regioncode
     FROM City as C
     GROUP BY C.Regioncode, C.Countrycode
     HAVING COUNT(*) > 2 AND C.Countrycode = 'Swe'
     ORDER BY AVG(C.Population) DESC

( )  B)
     SELECT AVG(C.Population), C.Regioncode
     FROM City as C
     WHERE C.Countrycode = 'SWE'
     GROUP BY C.Regioncode
     HAVING COUNT(*) > 2
     ORDER BY AVG(C.Population) DESC

( )  C)
     SELECT AVG(C.Population), C.Regioncode
     FROM City as C
     GROUP BY C.Regioncode
     HAVING COUNT(*) > 2 AND C.Countrycode = 'Swe'
     ORDER BY AVG(C.Population) DESC

( )  D)
     SELECT AVG(C.Population), C.Regioncode
     FROM City as C WHERE COUNT(*) > 2
     GROUP BY C.Regioncode
     HAVING C.Countrycode = 'Swe'
     ORDER BY AVG(C.Population) DESC
```

---

## Q12. Which of the following two statements are true?

```
( )  The WHERE and HAVING clauses are both used to filter out columns of a table
     which satisfy a predicate.

( )  The WHERE and HAVING clauses are both used to filter out rows of a table
     which satisfy a predicate.
```

---

## Q13. In the IMDB database: which SELECT statement should you use if you want to display unique combinations of the region and language values from the `akas` table?

```
( )  SELECT region, language FROM akas;
( )  SELECT DISTINCT region, language FROM akas;
( )  SELECT region, DISTINCT language FROM akas;
( )  SELECT region, language DISTINCT FROM akas;
```

---

## Q14. Zero or one instances of entity A can be associated with zero or one instances of entity B, and zero or one instance of entity B can be associated with zero or one instance of entity A. What is the relationship between A and B?

```
( )  1:1
( )  M:N
( )  1:N
```

---

## Q15. In the IMDB database: how many shows in the table `episodes` have at least 50 but less than 100 episodes?

```
  Answer:  ______________

  Your query:

  ______________________________________________________________________

  ______________________________________________________________________

  ______________________________________________________________________
```

---

## Q16. In the IMDB database, what is the `title_id` of the lowest rated movie (which has rating 1 out of 10) with the most votes?

```
( )  tt1852818
( )  tt0545937
( )  tt0862894
( )  tt3587840
( )  tt1443794
```

---

## Q17. In the IMDB database: what is the worst-rated original title with the genre 'Action,Comedy' and what is its rating?

```
  Original title:  ______________________________

  Rating:          ______________

  Your query:

  ______________________________________________________________________

  ______________________________________________________________________

  ______________________________________________________________________
```

---

## Q18. In the IMDB database: what is the average rating of titles that have received at least 500000 votes?

```
( )  7.2243
( )  8.6784
( )  6.2969
( )  8.1743
( )  7.5681
```

---

## Q19. OLTP (Online Transactional Processing) workloads involve SQL queries with high selectivity such as AVG and SUM on full tables.

```
( )  True
( )  False
```

---

## Q20. Consider two sets A and B where A = B as in subset(A, B) and subset(B, A). Then this implies that A × B = B × A given the cartesian product operation ×.

```
( )  True
( )  False
```

---

## Q21. Which of the following relational algebra operations can express the following SQL query?

```sql
SELECT M.title, D.name
FROM Movie as M, Director as D
WHERE M.directorID = D.ID and M.genre = 'scifi';
```

```
[ ]  π_{Mtitle,Dname}( σ_{Mgenre='scifi'}( Director × σ_{MdirectorID=DID}(Movie) ) )

[ ]  π_{Mtitle,Dname}( σ_{Mgenre='scifi'}(Movie)  ∩  Director )

[ ]  π_{Mtitle,Dname}( σ_{MdirectorID=DID}( σ_{Mgenre='scifi'}(Movie) × Director ) )

[ ]  π_{Mtitle,Dname}( σ_{Mgenre='scifi'}(Movie)  ⋈_{MdirectorID=DID}  Director )

[ ]  σ_{Mtitle,Dname}( π_{Mgenre='scifi'}(Movie)  ⋈_{MdirectorID=DID}  Director )
```

---
---

## Answer sheet

```
  Q1  ____________________   Q12 ____________________
  Q2  ____________________   Q13 ____________________
  Q3  ____________________   Q14 ____________________
  Q4  ____________________   Q15 ____________________
  Q5  ____________________   Q16 ____________________
  Q6  ____________________   Q17 ____________________
  Q7  ____________________   Q18 ____________________
  Q8  ____________________   Q19 ____________________
  Q9  ____________________   Q20 ____________________
  Q10 ____________________   Q21 ____________________
  Q11 ____________________
```

---

## Where to check your answers

Look these up only after finishing.

| Practice Q | Source |
|---|---|
| Q1 | graded 1 · Q1 |
| Q2 | non-graded 1 · Q1 |
| Q3 | graded 1 · Q4 |
| Q4 | non-graded 1 · Q9 |
| Q5 | graded 1 · Q2 |
| Q6 | non-graded 1 · Q6 |
| Q7 | graded 1 · Q3 |
| Q8 | non-graded 1 · Q2 |
| Q9 | graded 1 · Q7 |
| Q10 | non-graded 1 · Q7 ⚠️ |
| Q11 | graded 1 · Q8 |
| Q12 | non-graded 1 · Q8 |
| Q13 | non-graded 1 · Q5 |
| Q14 | graded 1 · Q9 |
| Q15 | non-graded 1 · Q3 ⚠️ |
| Q16 | graded 1 · Q5 |
| Q17 | non-graded 1 · Q4 ⚠️ |
| Q18 | graded 1 · Q6 |
| Q19 | non-graded 1 · Q10 |
| Q20 | non-graded 1 · Q11 ⚠️ |
| Q21 | graded 1 · Q10 |

⚠️ The four that went wrong on the original sitting:
- **Q10** — SQL aggregates and NULL
- **Q15** — inclusive vs exclusive bounds
- **Q17** — an INNER JOIN is also a filter
- **Q20** — substitute the premise before firing a general rule

Solutions: [`../non-graded-quiz1.md`](../non-graded-quiz1.md) and
[`../graded-quiz1.md`](../graded-quiz1.md)
