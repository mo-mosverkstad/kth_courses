# Practice Quizzes — New Questions

Five new quizzes, one per course quiz topic. They were written from the lecture slides
(`materials\0-intro.pdf` to `8. Query Optimisation.pdf`), both textbooks (Elmasri & Navathe and
Silberschatz, Korth & Sudarshan) and the existing quiz solutions in [`../default_quizzes/`](../default_quizzes/).
None of the questions is copied from an earlier quiz. The same concepts are re-tested with new
schemas, new numbers and new distractors.

| Quiz | File | Questions | Points | Lectures |
|---|---|---|---|---|
| 1 | [Databases, ER, relational model, algebra, TRC & SQL](practice-quiz1-relational-model-algebra-sql.md) | 25 | 11.2 | 0–3 |
| 2 | [Functional dependencies & normalisation](practice-quiz2-functional-dependencies-normalisation.md) | 25 | 25.5 | 4 |
| 3 | [Storage: media, disks, RAID, buffers, page layout](practice-quiz3-storage.md) | 25 | 21 | 5 |
| 4 | [Transactions, serializability, locking, deadlocks, isolation](practice-quiz4-transactions-concurrency.md) | 25 | 12.8 | 6 |
| 5 | [Indexing & query processing / optimisation](practice-quiz5-indexing-query-optimisation.md) | 25 | 21 | 7–8 |

**125 questions total.** Point values follow each quiz's own weighting, so the totals differ between quizzes.

---

## Lecture quizzes — tied to the slides

Eight more quizzes, one per lecture deck, built slide by slide from `materials\*.pdf`. Every
question names the slides it tests, uses the lecturer's own examples, wording and notation, and
redoes the slides' worked examples with new numbers. Each file ends with a slide-coverage table, so
every content slide of the deck maps to at least one question.

| Lecture | File | Questions | Points | Deck |
|---|---|---|---|---|
| L0 + L1 | [Database Systems (with the course overview)](lecture-quiz-L1-intro-databases.md) | 22 | 11.4 | `0-intro.pdf`, `1.Intro-Databases.pdf` |
| L2 | [The Relational Model & Relational Algebra](lecture-quiz-L2-relations.md) | 22 | 10.6 | `2.Relations.pdf` |
| L3 | [Tuple Relational Calculus and SQL](lecture-quiz-L3-trc-sql.md) | 22 | 11.3 | `3.sql.pdf` |
| L4 | [Functional Dependencies and Normalisation](lecture-quiz-L4-normalisation.md) | 21 | 19.75 | `4.Normalization.pdf` |
| L5 | [Database Storage](lecture-quiz-L5-storage.md) | 22 | 19 | `5. Storage.pdf` |
| L6 | [Transactions and Concurrency Control](lecture-quiz-L6-transactions.md) | 21 | 11.5 | `6. Transactions.pdf` |
| L7 | [Database Indices](lecture-quiz-L7-indexing.md) | 20 | 16.5 | `7. Indexing.pdf` |
| L8 | [Query Execution and Optimisation](lecture-quiz-L8-query-optimisation.md) | 22 | 20.5 | `8. Query Optimisation.pdf` + the two supplementary decks |

**172 questions.** The L8 quiz also uses `cost_model_approaches_query_optimisation.pptx` (cited as
CM n) and `equijoin_execution_strategies.pptx` (cited as EJ n).

Things the lecture quizzes point out about the slides themselves:

- **Slide slips.** Where a slide contradicts itself, the explanation says which reading to follow:
  - L5 slide 16: "MTBF increases", but its own formula divides by the number of disks.
  - L6 slide 28: the Balance box shows Q = 380, but its own working gives 300.
  - L7 slide 38: d' = d + 1, but the animation uses d' + 1.
  - L3 slide 37: the query leaves Author out of FROM.
- **Topics a deck does not cover.** The quiz says so instead of inventing material:
  - L4 stops at 3NF, so there are no BCNF questions.
  - L6 has no isolation-level table or JDBC slides.
  - L7 has no B+-tree deletion animation or multilevel-index slides.
  - L8 has no EXPLAIN.
- **Slide conventions.** The quizzes use the slides' own rules wherever they differ from the
  textbooks, and the explanations name the difference:
  - extendible hashing indexes on the most significant bits;
  - the B+-tree has N = 3;
  - L5's Clock hand stays on the newly loaded frame;
  - L4 calls the single-RHS form a "canonical" cover;
  - L4 checks 2NF per candidate key.

---

## How each file is laid out

```
  1.  Reference data          tables and figures shared by several questions
  2.  Questions               ( ) one option · [ ] all that apply · ____ write the answer
  3.  Answer sheet            a compact grid to fill in
  4.  Coverage                question → concept → lecture slide → E&N § → SKS §
  5.  Answers and explanations   collapsed; every option explained, working shown
  6.  Rules this quiz exercises  the one-line rules to remember
```

---

## Suggested use

```
  1. Work a quiz with the answers collapsed.
  2. Do the arithmetic on paper the way the exam wants it: floor/ceil at each step.
  3. Fill in the answer sheet, then open "Answers and explanations".
  4. For anything you missed, follow the Coverage row to the lecture slide and to
     ../../course_book/ or ../../alternative_course_book/.
```

Quiz 1 has two items (Q24, Q25) that ask you to **write** an IMDB query. A model query is given
in the answers. Run it if you like:

```bash
sudo -u postgres psql -d imdb
```

Every other numeric answer can be worked out by hand from the question.

---

## The old traps, re-tested

Questions marked ⚠️ are new variants of the mistakes listed in [`../README.md`](../README.md)
and of the two quiz-5 answers that were first wrong.

| Quiz · Q | Trap |
|---|---|
| 1 · Q10 | substitute the premise (A = B) before firing a general rule |
| 1 · Q19 | aggregates ignore NULL; `COUNT(*)` does not |
| 1 · Q20 | `BETWEEN` is inclusive at both ends |
| 1 · Q22 | an INNER JOIN also filters rows |
| 2 · Q14–Q16 | 2NF with single-attribute keys; per-key primeness; the three-statement 2NF/3NF item |
| 3 · Q7, Q11c, Q12 | read the "since …" clause, not just the claim |
| 4 · Q23 | "no transaction at all, not even during the database call" means exactly that |
| 4 · Q24 | "atomic execution of SQL statements": one statement sees one instant |
| 5 · Q3 | a primary index has one entry per DATA BLOCK, not per record |
| 5 · Q5 | blocks saved = log2(file) − log2(index), not a linear difference |
| 5 · Q20 | block nested-loop uses ⌈b_outer/(M−2)⌉ · b_inner, not b_outer · b_inner |

---

## Course conventions the answers assume

These come from the graded quiz answer keys and the slides. Where a textbook differs, the
explanation in the quiz says so.

```
  2NF          primeness judged PER CANDIDATE KEY (graded quiz 2, Q6)
  sizes        decimal KB: 16 KB = 16000 B; char(n) = n bytes
  slotted page per-item cost = item + slot; items/page = ⌊(page − header) / cost⌋
  index entry  search key + pointer ("block anchor"), stored in the same page format
  ext. hashing always check whether the question uses the LEAST or MOST significant bits
  ext. sort    ⌈b/M⌉ runs, then (M − 1)-way merges; cost 2b · (1 + passes)
  BNL join     b_outer + ⌈b_outer/(M − 2)⌉ · b_inner
  hash join    3 · (b_R + b_S)
```

---

## How the answers were checked

Each quiz author computed every number before writing it down. Quiz 1's tables and queries
were evaluated with SQLite. Quiz 2's closures, keys, covers and decompositions were checked by
script. Quiz 3's disk and RAID arithmetic and the buffer-replacement traces were simulated in
Python. Quiz 4's schedule values and conflict graphs were checked by script. Quiz 5's index
sizes, sorts, joins and extendible-hashing states were checked by script, and the procedures
were confirmed against the real quiz-5 results.

A second, independent pass then recomputed a sample of answers in all five quizzes. All of them
matched. That sample covered:

- quiz 2: closures, candidate keys and the minimal cover;
- quiz 3: disk timing, RAID, the slotted pages and the LRU/FIFO/MRU/Clock traces;
- quiz 4: schedule values and precedence graphs;
- quiz 5: every size, sort and join number, plus both extendible-hashing problems traced by hand.

**Known limits:**

- **IMDB queries:** the IMDB model queries in quiz 1 were not run against the database.
- **Textbook-only topics:** some quiz items go beyond the slides, and their coverage rows say
  so. Examples are BCNF and the chase in quiz 2, PAX in quiz 3, intention locks and timestamp
  ordering in quiz 4, and linear hashing in quiz 5.
- **Section numbers:** the E&N and SKS section numbers in the coverage tables come from the
  chapter summaries in this repo.
