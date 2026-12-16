# Quiz 4: Anomalies, Deadlocks, Isolation and Lock Management — Variant B (mirrors the teacher's graded quiz 4)

**8 questions · 4.0 pts.** Same shape and scope as the teacher's quiz. Scope: L6 · E&N ch 20, 21.1 · SKS ch 17, 18.1, 18.2.

---

## Question 1
**0.4 pts**

Mark All statements that are correct according to the schedule shown below.

| Time | 1. | 2. | 3. | 4. | 5. | 6. | 7. | 8. | 9. | 10. | 11. | 12. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **T1** | | W(P) | | | commit | | | | | | | |
| **T2** | | | | | | | W(Y) | | commit | | | |
| **T3** | R(Z) | | | | | | | | | | | W(Z) |
| **T4** | | | R(Y) | | | | | | | | R(Y) | |
| **T5** | | | | R(Z) | | W(Z) | | commit | | | | |
| **T6** | | | | | | | | | | R(P) | | |

- [ ] Transaction T5 is part of a lost update anomaly.
- [ ] The schedule contains a Dirty Read anomaly.
- [ ] Transaction T4 is part of a non-repeatable read anomaly.
- [ ] The schedule contains no anomalies.
- [ ] Transaction T6 is part of an anomaly.
- [ ] The schedule is conflict serializable.

---

## Question 2
**0.6 pts**

Mark all statements that are **incorrect** regarding ACID transactions.

- [ ] Two read operations on the same object by two different transactions are conflicting operations.
- [ ] Strong strict two-phase locking (SS2PL) releases all locks only after the transaction has committed or aborted.
- [ ] Conservative 2PL can prevent deadlocks, but it requires that the set of objects the transaction will read and write is known in advance.
- [ ] A schedule whose dependency graph contains a cycle can still be conflict serializable, if the cycle involves only two transactions.
- [ ] The Isolation property of ACID is ensured by writing the updates to a write-ahead log before the transaction commits.
- [ ] The Consistency property of ACID promises that a transaction which starts in a valid database state leaves the database in a valid state.

---

## Question 3
**0.4 pts**

Mark all of the schedules among the list that can cause a deadlock.

Note that:

S(A) - shared lock on resource A (read lock)

X(A) - exclusive lock on resource A (write lock)

[ ] Schedule 1

| Time | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| T1 | X(M) | | | write(M) | | X(K) |
| T2 | | S(K) | read(K) | | S(M) | |

[ ] Schedule 2

| Time | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| T1 | S(K) | | read(K) | | S(M) | |
| T2 | | S(M) | | read(M) | | X(K) |

[ ] Schedule 3

| Time | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| T1 | S(K) | | read(K) | | X(M) | |
| T2 | | X(M) | | write(M) | | X(K) |

[ ] Schedule 4

| Time | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| T1 | | S(P) | | | read(P) |
| T2 | S(P) | | read(P) | X(P) | |

---

## Question 4
**0.4 pts**

An operation in a web shop prints the invoice for an order. It first reads all rows of the order to print one line per item, and then reads the same rows again to compute the total amount. The transaction starts before the first read and commits after the second read. The printed lines and the total must always agree. Other operations may concurrently update the prices stored in the rows of an order, but rows are never inserted into or deleted from an existing order. Choose the weakest isolation level that guarantees that this will always produce the correct result?

( ) READ COMMITTED

( ) SERIALIZABLE

( ) REPEATABLE READ

( ) READ UNCOMMITTED

---

## Question 5
**0.4 pts**

The following code is a method which adds loyalty points to a customer in a web shop. Specify where you would like the transaction to start, commit and/or roll back. There are no bugs in the program. Write line number zero if you think an operation shall not be performed.

```java
 1. public void addLoyaltyPoints(int customerId, int amount) {
 2.     try {
 3.         // The method readPoints reads the customer's current
 4.         // number of loyalty points from the database.
 5.         int points = readPoints(customerId);
 6.
 7.         points = points + amount;
 8.         if (points > MAX_POINTS) {
 9.             points = MAX_POINTS;
10.         }
11.
12.         // The method storePoints writes the specified number
13.         // of points for the customer to the database.
14.         storePoints(customerId, points);
15.         System.out.println("You now have " + points + " points");
16.     } catch (Exception exc) {
17.         exc.printStackTrace();
18.     }
19. }
```

The transaction shall start immediately above line `[ ____ ]`, commit immediately above line `[ ____ ]` and roll back immediately above line `[ ____ ]`.

---

## Question 6
**0.8 pts**

The following table shows the state of the Lock Manager at time: **712**

| | Exclusive Locks | Shared Locks | Time Started |
|---|---|---|---|
| **T1** | B | K | 140 |
| **T2** | | M, K | 37 |
| **T3** | P | | 512 |
| **T4** | | M | 9 |

Options in every dropdown: wait · roll back · acquire the lock · make the lock holder roll back

a) T2 requests X(B). According to the wait-die strategy, the Lock Manager will make T2 `[ Select ]` ____.

b) T3 requests S(K). According to the wound-wait strategy the Lock Manager will make T3 `[ Select ]` ____.

c) T1 requests X(M). According to the wound-wait strategy the Lock Manager will make T1 `[ Select ]` ____.

d) A newly started transaction T5 requests S(P). According to the wait-die strategy, the Lock Manager will make T5 `[ Select ]` ____.

e) T4 requests X(P). According to the wound-wait strategy the Lock Manager will make T3 `[ Select ]` ____.

---

## Question 7
**0.5 pts**

Optimistic concurrency control mechanisms are preferred to pessimistic concurrency control mechanisms such as 2PL if there is high contention and conflicts occur often in our database workloads.

( ) True

( ) False

---

## Question 8
**0.5 pts**

| | | | | | | | | |
|---|---|---|---|---|---|---|---|---|
| **T1** | | S(K) | | | S(M) | | | |
| **T2** | S(K) | | | X(K) | | | | |
| **T3** | | | X(M) | | | | S(M) | |
| **T4** | | | | | | S(P) | | X(P) |
| | Q1 | Q2 | Q3 | Q4 | Q5 | Q6 | Q7 | Q8 |

Based on your knowledge on shared and exclusive locks and the table shown, specify whether each of the following lock requests (Q1-Q8) will be acquired or blocked.

- Q1: `[ Select ]` ____
- Q2: `[ Select ]` ____
- Q3: `[ Select ]` ____
- Q4: `[ Select ]` ____
- Q5: `[ Select ]` ____
- Q6: `[ Select ]` ____
- Q7: `[ Select ]` ____
- Q8: `[ Select ]` ____

---

## Answer sheet

| Q | Pts | Your answer |
|---|---|---|
| 1 | 0.4 | |
| 2 | 0.6 | |
| 3 | 0.4 | |
| 4 | 0.4 | |
| 5 | 0.4 | start ____ · commit ____ · roll back ____ |
| 6 | 0.8 | a ____ · b ____ · c ____ · d ____ · e ____ |
| 7 | 0.5 | |
| 8 | 0.5 | Q1 ____ · Q2 ____ · Q3 ____ · Q4 ____ · Q5 ____ · Q6 ____ · Q7 ____ · Q8 ____ |

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — "T5 is part of a lost update" and "T4 is part of a non-repeatable read"
```
  Z:  R3@1  R5@4  W5@6  c5@8  W3@12     both read Z before either writes,
                                         T3 writes from its stale value ⇒ T5's update LOST
  Y:  R4@3  W2@7  c2@9  R4@11           T4 re-reads Y after T2's committed write
                                         ⇒ NON-REPEATABLE READ
  P:  W1@2  c1@5  R6@10                 T1 committed before T6 read ⇒ NOT a dirty read
```
- Dirty read: wrong. The only write-then-read by another transaction is W1(P)→R6(P), and T1 had already committed at 5.
- No anomalies: wrong.
- T6 is part of an anomaly: wrong. T6 reads P once, from committed data.
- Conflict serializable: wrong. There are two cycles in the dependency graph: T3 ⇄ T5 on Z and T2 ⇄ T4 on Y. A lost update is never conflict serializable (L6 s.46).

L6 s.46, s.67 · E&N 20.1.3 · SKS 17.6, 17.8.

### Question 2 — statements 1, 4 and 5
- 1 two reads conflict: **incorrect**. A conflict needs at least one write (L6 s.32).
- 2 SS2PL releases everything after commit/abort: correct (L6 s.59).
- 3 conservative 2PL needs the read/write set in advance: correct. That is also why the slide calls it unrealistic (L6 s.62).
- 4 a two-transaction cycle is still conflict serializable: **incorrect**. Any cycle ⇒ not conflict serializable (L6 s.42, s.45).
- 5 Isolation by a write-ahead log: **incorrect**. The log gives Durability (L6 s.22); isolation comes from concurrency control.
- 6 Consistency, from a valid state to a valid state: correct (L6 s.20).

E&N 20.3, 20.5, 21.1.2 · SKS 17.1, 17.6, 18.1.

### Question 3 — schedules 1 and 3
```
  S1  t5 T2 S(M): M is X by T1 ⇒ T2 → T1 · t6 T1 X(K): K is S by T2 ⇒ T1 → T2   DEADLOCK
  S2  t5 T1 S(M): S/S compatible ⇒ granted · t6 T2 X(K) waits ⇒ T2 → T1 only   no deadlock
  S3  t5 T1 X(M): M is X by T2 ⇒ T1 → T2 · t6 T2 X(K): K is S by T1 ⇒ T2 → T1   DEADLOCK
  S4  t4 T2 upgrades S(P)→X(P) but T1 also holds S(P) ⇒ T2 → T1.
      T1 asks for nothing more, finishes and releases ⇒ T2 proceeds             no deadlock
```
Check the compatibility of the last request. In S2 it is S/S and the chain unwinds. S4 is one upgrade, not two, so it is not a conversion deadlock. L6 s.54, s.61 · E&N 21.1.1, 21.1.3 · SKS 18.1.1, 18.2.

### Question 4 — REPEATABLE READ
The danger is that a concurrent update changes a price between the first and the second read, so the lines and the total disagree. That is a **non-repeatable read**.
- READ COMMITTED: allows non-repeatable reads.
- REPEATABLE READ: prevents them. The read locks are held to commit, so no one can update the rows in between.
- Phantoms are impossible here, because no rows are inserted into or deleted from an existing order. So SERIALIZABLE only adds a protection that is not needed. It is not the weakest level.
- READ UNCOMMITTED: weaker than READ COMMITTED in every column.

Exam lab isolation table · L6 s.67 · E&N 20.6 · SKS 17.8.

### Question 5 — start 5 · commit 15 · roll back 17
The transaction contains all database calls, and nothing more.
- Start immediately above line 5, the read. Read-modify-write must be one transaction, or two concurrent calls both read the old points and one addition is lost.
- Commit immediately above line 15, right after the write on line 14. The println is user interaction and touches no data. Committing above line 16 would include it.
- Roll back immediately above line 17, the first statement of the catch block, before the stack trace.

None is zero: there is a read, a write and a possible exception. L6 s.19, s.46 · E&N 20.2 · SKS 17.1.

### Question 6 — a wait · b acquire the lock · c wait · d roll back · e roll back
Age order (smaller time started = older = higher priority): T4 (9) < T2 (37) < T1 (140) < T3 (512) < T5 (new).
- a) T2 wants X(B), held X by T1. T2 is older, so under wait-die it **waits**.
- b) T3 wants S(K), held S by T1 and T2. S/S is compatible, so there is no conflict: **acquire the lock**. No timestamp comparison happens.
- c) T1 wants X(M), held S by T2 and T4. Both holders are older than T1, so under wound-wait the younger requester **waits**.
- d) T5 wants S(P), held X by T3. T5 is younger, so under wait-die it dies: **roll back**.
- e) T4 wants X(P), held X by T3. T4 is older, so it wounds the holder. The question asks about T3, the holder, and T3 must **roll back**.

L6 s.63 · E&N 21.1.3 · SKS 18.2.1.

### Question 7 — False
Optimistic CC is "more performant than 2PL when there is **low** expected contention" (L6 s.66). With frequent conflicts, many validations fail and the whole transaction's work is thrown away and restarted. Pessimistic 2PL blocks before doing the work, so it is the one preferred under high contention (graded quiz 4 Q7 states the true version). L6 s.51, s.66.

### Question 8 — Q4 and Q5 blocked, Q1–Q3 and Q6–Q8 acquired
| Request | State before | Result |
|---|---|---|
| Q1 T2 S(K) | K free | acquired |
| Q2 T1 S(K) | K: S{T2} — S/S | acquired |
| Q3 T3 X(M) | M free | acquired |
| Q4 T2 X(K) | K: S{T2, T1} — upgrade, but T1 also holds S | **blocked** |
| Q5 T1 S(M) | M: X{T3} | **blocked** |
| Q6 T4 S(P) | P free | acquired |
| Q7 T3 S(M) | M: X{T3} — its own, stronger lock | acquired |
| Q8 T4 X(P) | P: S{T4} — sole holder upgrades | acquired |

Wait-for graph: T2 → T1 (K), T1 → T3 (M). There is no cycle. L6 s.54 · E&N 21.1.1 · SKS 18.1.1.

</details>
