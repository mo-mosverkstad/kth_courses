# IV1351 Data Storage Paradigms — Quiz Notes

Concept notes and worked solutions for all eight quizzes, one file per quiz.

Source material lives outside this repo at
`…\database\quizzes\` (text transcripts, Canvas screenshots and the
`non-graded-quiz4\Try.01.png` answer key).

---

## Index

| Quiz | File | Topic | Result |
|---|---|---|---|
| Non-graded 1 | [non-graded-quiz1.md](non-graded-quiz1.md) | SQL, sets, relational basics | **7 / 11** |
| Graded 1 | [graded-quiz1.md](graded-quiz1.md) | relational model, algebra, SQL | **10 / 10** (4.0 pts) |
| Non-graded 2 | [non-graded-quiz2.md](non-graded-quiz2.md) | functional dependencies, normalization | **6 / 6** |
| Graded 2 | [graded-quiz2.md](graded-quiz2.md) | FDs, covers, normal forms | **6 / 9** |
| Non-graded 3 | [non-graded-quiz3.md](non-graded-quiz3.md) | storage media, RAID, buffers, pages | **4 / 4** |
| Graded 3 | [graded-quiz3.md](graded-quiz3.md) | buffer replacement, RAID, storage models | **7 / 7** |
| Non-graded 4 | [non-graded-quiz4.md](non-graded-quiz4.md) | concurrency control, deadlocks, isolation | **12 / 14** |
| Graded 4 | [graded-quiz4.md](graded-quiz4.md) | anomalies, deadlocks, isolation, locking | **8 / 8** |

---

## Course arc

The four quiz pairs track the course from logical design down to the storage engine:

```
  QUIZ 1   LOGICAL DESIGN
           relational model · keys · integrity constraints
           relational algebra · SQL · three-valued logic
                        │
                        ▼
  QUIZ 2   SCHEMA QUALITY
           functional dependencies · closures · minimal covers
           1NF / 2NF / 3NF / BCNF · lossless decomposition
                        │
                        ▼
  QUIZ 3   PHYSICAL STORAGE
           memory hierarchy · disk cost model · RAID
           buffer replacement · slotted pages · NSM vs DSM
                        │
                        ▼
  QUIZ 4   CONCURRENCY
           ACID · anomalies · serializability · 2PL family
           deadlocks · isolation levels · transaction boundaries
```

---

## All wrong answers in one place

Seven mistakes across the eight quizzes. They cluster into three failure modes.

### Failure mode A — answering the topic instead of the question

| Quiz | Q | Mistake | Correct |
|---|---|---|---|
| NG1 | 3 | used `BETWEEN 50 AND 100`, which includes 100 | **1440**, not 1449 |
| NG1 | 7 | assumed `MAX` needs a NULL-free column | **False** — aggregates ignore NULL |
| NG1 | 11 | fired "× is not commutative" without using the premise `A = B` | **True** |

```
  Each is a correct GENERALITY that does not survive the exact wording.
  FIX: underline the operative words (bounds, premises, quantifiers)
       and substitute them in before answering.
```

### Failure mode B — assuming the wrong amount of protection

| Quiz | Q | Mistake | Correct |
|---|---|---|---|
| NG1 | 4 | an INNER JOIN on `akas` silently deleted 294 of 582 rows | **Smith & Wesson 1.7** |
| NG4 | 12 | assumed a lone read is atomic under autocommit | the scenarios **can** interfere |
| NG4 | 14 | assumed the summing query reads row-by-row over time | only **"sum too low"** |

```
  NG4 Q12 and Q14 fail in OPPOSITE directions from the same root:
      Q12 granted a guarantee the question explicitly withdrew
          ("no transaction at all, NOT EVEN during the database call")
      Q14 denied a guarantee the question explicitly gave
          ("atomic execution of SQL statements" ⇒ the sum is ONE instant)

  FIX: treat the stated guarantee as EXACT in both directions,
       and count the statements.
```

### Failure mode C — the course's definition is stricter than the textbook

| Quiz | Q | Mistake | Correct |
|---|---|---|---|
| G2 | 3 | single-attribute keys ⇒ 2NF (textbook result) | **False** ⚠️ |
| G2 | 6 | treated all-prime attributes as exempting 2NF/3NF | **cannot be in 2NF / 3NF / is in 1NF** |
| G2 | 9 | marked all three statements | **two of three** ⚠️ |

```
  ⚠️  G2 Q3 and Q9 are flagged in their files as needing confirmation
      against the lecture notes. The mainstream formulations differ from
      this quiz's key, and the reconstructions offered are best-effort.

  G2 Q6 is settled: this course judges primeness PER CANDIDATE KEY,
  so M → L with M ⊊ {K,M} and L ∉ {K,M} is a PARTIAL dependency.
  Elmasri would call L prime (it is in {K,L}) and exempt it.
  Use the per-key reading on this course.
```

---

## Concept cross-reference

Where to find each topic:

| Topic | File |
|---|---|
| domains, tuples, relation properties | graded-quiz1 §1 |
| superkeys, candidate keys, integrity constraints | graded-quiz1 §2–3 |
| relational algebra primitives and laws | graded-quiz1 §4 |
| selection pushdown, SQL → algebra | graded-quiz1 §5 |
| `WHERE` vs `HAVING`, clause order | graded-quiz1 §6 · non-graded-quiz1 §1 |
| three-valued logic, NULL and aggregates | graded-quiz1 §7 · non-graded-quiz1 §4 |
| cardinality ratios | non-graded-quiz1 §6 |
| OLTP vs OLAP | non-graded-quiz1 §8 |
| FD definition and direction | non-graded-quiz2 §1 |
| Armstrong's axioms, attribute closure | non-graded-quiz2 §2–3 |
| minimal cover, equivalence | non-graded-quiz2 §4 · graded-quiz2 §3 |
| prime attributes, the two readings of 2NF | graded-quiz2 §4 |
| 1NF–BCNF and defect diagnosis | non-graded-quiz2 §6–7 · graded-quiz2 §5 |
| lossless decomposition, Heath's theorem | graded-quiz2 §6 |
| memory hierarchy, volatility | non-graded-quiz3 §1 |
| disk geometry and cost model | non-graded-quiz3 §2 · graded-quiz3 §3 |
| blocks, pages, sectors | non-graded-quiz3 §3 |
| RAID levels and reliability arithmetic | non-graded-quiz3 §4 · graded-quiz3 §4 |
| buffer pool, pin-count, dirty bit | non-graded-quiz3 §5 · graded-quiz3 §1 |
| replacement policies | graded-quiz3 §2 |
| slotted page capacity | non-graded-quiz3 §6 · graded-quiz3 §5 |
| NSM vs DSM | graded-quiz3 §6 |
| ACID and the property swaps | non-graded-quiz4 §1 · graded-quiz4 §1 |
| the four anomalies | graded-quiz4 §2 |
| conflict graphs, serializability classes | non-graded-quiz4 §2–3 · graded-quiz4 §3 |
| recoverability, cascading aborts | non-graded-quiz4 §4 |
| lock compatibility, upgrades | non-graded-quiz4 §5 · graded-quiz4 §4 |
| the 2PL family and lock-count signatures | non-graded-quiz4 §6 |
| deadlocks, wait-for graphs, victim selection | non-graded-quiz4 §7 · graded-quiz4 §5 |
| wait-die and wound-wait | graded-quiz4 §6 |
| isolation levels and anomaly tables | non-graded-quiz4 §8 · graded-quiz4 §7 |
| transaction boundaries in application code | non-graded-quiz4 §9 · graded-quiz4 §8 |
| pessimistic vs optimistic CC | graded-quiz4 §9 |

---

## The twenty rules that cover most questions

```
  RELATIONAL MODEL
   1. A relation is a SET ⇒ tuples unordered, no duplicates.
   2. Domain membership ≠ attribute placement; domains may overlap.
   3. Candidate key = MINIMAL superkey; one primary key per relation.
   4. Entity integrity: no part of a PK may be NULL.

  ALGEBRA AND SQL
   5. Primitives are σ π ∪ − × ρ. Joins and ∩ are DERIVED.
   6. σ cascades and commutes; π does NOT; |R × S| = |R| · |S|.
   7. Push σ below × only if its attributes come from ONE side.
   8. WHERE = per-row, HAVING = per-group. Both filter ROWS.
   9. BETWEEN is INCLUSIVE at both ends.
  10. Aggregates IGNORE NULL; COUNT(*) ≠ COUNT(col).

  NORMALIZATION
  11. An attribute on no RHS belongs to EVERY candidate key.
  12. Coverage is MONOTONE; equivalence means SAME CLOSURE.
  13. A partial dependency needs a COMPOSITE candidate key.
  14. On THIS course, check each candidate key separately (per-key primeness).

  STORAGE
  15. ACCESS = SEEK + ROTATION + TRANSFER; SEEK dominates.
  16. Striping = performance; mirroring/parity = reliability. MTBF(array)=MTBF/n.
  17. Only pin-count = 0 pages are evictable; the dirty bit sets the COST.
  18. Slotted page per-record cost = tuple_size + slot_size, then FLOOR.

  CONCURRENCY
  19. Deadlock ⟺ CYCLE in the wait-for graph; a victim must be ON the cycle.
  20. Only CONSERVATIVE 2PL prevents deadlock; "strong" = read locks to commit.
```

---

## Using these notes

Each file is self-contained and follows the same shape:

```
  Part I    CONCEPTS      everything the quiz assumes, with diagrams
  Part II   QUESTIONS     one section per question, every option explained
  Part III  MISTAKES      why the wrong answer was wrong, where applicable
  Part IV   CHEAT SHEET   final answers, rules, and mechanical procedures
```

The Part IV procedures are the most reusable part: conflict-graph construction, lock
simulation, candidate-key enumeration, normal-form checking, buffer eviction and
records-per-page all reduce to short checklists that work under exam pressure.
