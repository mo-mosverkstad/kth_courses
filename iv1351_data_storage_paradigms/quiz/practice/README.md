# Practice Quizzes — Blank

Four blank quizzes for re-doing. Each one merges the **non-graded** and **graded**
versions of that quiz number and interleaves the questions so they are not grouped by
source.

| Quiz | File | Questions | Topic |
|---|---|---|---|
| 1 | [quiz1-practice.md](quiz1-practice.md) | **21** (11 NG + 10 G) | relational model · relational algebra · SQL |
| 2 | [quiz2-practice.md](quiz2-practice.md) | **15** (6 NG + 9 G) | functional dependencies · covers · normal forms |
| 3 | [quiz3-practice.md](quiz3-practice.md) | **11** (4 NG + 7 G) | storage media · RAID · buffers · page layout |
| 4 | [quiz4-practice.md](quiz4-practice.md) | **22** (14 NG + 8 G) | concurrency control · deadlocks · isolation |

**69 questions total.**

---

## How each file is laid out

```
  1.  Reference data        tables and figures shared by several questions
                            (quizzes 3 and 4 only)
  2.  Questions             numbered, with blank [ ] and ( ) boxes
  3.  Answer sheet          a compact grid to fill in
  4.  Source mapping        which original quiz each question came from,
                            so you can find the explanation afterwards
```

Notation throughout:

```
  ( )  pick exactly ONE option
  [ ]  pick ALL that apply
  ____ write a value, a line number, or a query
```

---

## Suggested use

```
  1. Work a quiz with the solution files CLOSED.
  2. Fill in the answer sheet at the bottom.
  3. For quizzes 1 and 3, actually run the IMDB queries and the arithmetic
     rather than recalling the numbers — those are the questions that
     punished guessing last time.
  4. Only then open the source mapping and the solution files.
```

Quizzes 1 and 3 have questions that need the database:

```bash
sudo -u postgres psql -d imdb
```

---

## The seven questions that went wrong last time

Flagged with ⚠️ in each file's source-mapping table. Worth attempting cold before
reading anything:

| Practice location | What it tests |
|---|---|
| quiz 1 · Q15 | `BETWEEN` is inclusive on both ends |
| quiz 1 · Q17 | an INNER JOIN is also a filter |
| quiz 1 · Q10 | SQL aggregates ignore NULL |
| quiz 1 · Q20 | substitute the premise before firing a rule |
| quiz 2 · Q5, Q11, Q15 | per-key vs global primeness in 2NF |
| quiz 3 · Q4 | read the "since …" clause, not just the claim |
| quiz 4 · Q16, Q20, Q22 | how much isolation the question actually grants |

---

## Figures

Quiz 4 reproduces its figures in ASCII: the six lock-count profiles (Figure 1), the
wait-for graph (Figure 2), the two candidate wait-for graphs (Figure 3), and all the
schedule and lock tables. The ASCII versions are faithful, but the original screenshots
remain the authoritative reference:

```
  …\database\quizzes\non-graded-quiz4\*.png
  …\database\quizzes\graded-quiz4\*.png
  …\database\quizzes\01.*.png        (graded quiz 1)
  …\database\quizzes\02.*.png        (graded quiz 2)
```

Solutions live one directory up: [`../README.md`](../README.md)
