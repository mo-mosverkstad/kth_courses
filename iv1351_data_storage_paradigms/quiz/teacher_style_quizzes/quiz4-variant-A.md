# Quiz 4: Transactions and Concurrency Control — Variant A (mirrors the teacher's non-graded quiz 4)

**14 questions · 5.0 pts.** Same shape and scope as the teacher's quiz. Scope: L6 · E&N ch 20, 21.1 · SKS ch 17, 18.1, 18.2.

---

## Question 1
**0.6 pts**

Match the locking schemes depicted in Figure 1 with the underlying concurrency control mechanism.

```
 a) #locks                              b) #locks
   │         █████████┊                   │        ███       ┊
   │      ████████████┊                   │    █  ██████     ┊
   │   ███████████████┊                   │  ████████████    ┊
   │██████████████████┊                   │███████████████   ┊
   └──────────────────┴─► time            └──────────────────┴─► time
                commit                                 commit

 c) #locks                              d) #locks
   │      ▓▓▓▓        ┊                   │███████           ┊
   │    ▓▓░░▓▓▓▓▓▓    ┊                   │██████████        ┊
   │  ░░░░░░░░▓▓▓▓▓▓▓▓┊                   │█████████████     ┊
   │░░░░░░░░░░░░░░▓▓▓▓┊                   │███████████████   ┊
   └──────────────────┴─► time            └──────────────────┴─► time
                commit                                 commit

 e) #locks                              f) #locks
   │      ███         ┊                   │██████████████████┊
   │    ███████       ┊                   │██████████████████┊
   │  ███████████     ┊                   │██████████████████┊
   │███████████████   ┊                   │██████████████████┊
   └──────────────────┴─► time            └──────────────────┴─► time
                commit                                 commit

   █ locks held     ░ READ LOCKS     ▓ WRITE LOCKS     ┊ commit
```

**Figure 1 - Number of locks acquired by a transaction over time during its execution**

Options in every dropdown: Naive Locking · 2PL (non-strict) · Strict 2PL (not strong) · Strong Strict 2PL · Conservative 2PL (non-strict) · Strong Strict 2PL (SS2PL) w/ conservative

- Locking scheme of a) `____`
- Locking scheme of b) `____`
- Locking scheme of c) `____`
- Locking scheme of d) `____`
- Locking scheme of e) `____`
- Locking scheme of f) `____`

---

## Question 2
**0.4 pts**

Based on **Figure 1**, mark all correct statements below.

- [ ] The concurrency control scheme in Fig.a can potentially prevent deadlocks
- [ ] The concurrency control scheme in Fig.f can potentially prevent deadlocks
- [ ] The concurrency control scheme in Fig.b can guarantee conflict serializable schedules
- [ ] The concurrency control scheme in Fig.c can potentially support read committed isolation
- [ ] The concurrency control scheme in Fig.e can potentially avoid cascading aborts
- [ ] The concurrency control scheme in Fig.d can potentially deal with non-repeatable reads

---

## Question 3
**0.3 pts**

Select the appropriate slot to commit each of the three transactions T1, T2 and T3 in order to avoid cascading aborts. A transaction commits in an empty slot of its own column; choose the earliest such slot.

| Slot | T1 | T2 | T3 |
|---|---|---|---|
| 1. | R(Z) | W(Y) | |
| 2. | W(Z) | | |
| 3. | | | R(Y) |
| 4. | | | W(X) |
| 5. | | | |
| 6. | R(X) | | |
| 7. | | | |

- T1 `[ Choose ]` ____
- T2 `[ Choose ]` ____
- T3 `[ Choose ]` ____

---

## Question 4
**0.1 pts**

Consider the schedule given below in Table 1. R(·) and W(·) stand for 'Read' and 'Write', respectively.

| Time | 1. | 2. | 3. | 4. | 5. | 6. | 7. | 8. | 9. |
|---|---|---|---|---|---|---|---|---|---|
| **T1** | R(K) | | | | | R(N) | | | |
| **T2** | | | | | | | W(M) | | W(K) |
| **T3** | | W(M) | R(K) | | | | | R(N) | |
| **T4** | | | | R(M) | W(N) | | | | |

Pick the correct dependency graph where T<sub>x</sub> -> T<sub>y</sub> with Z on the arrow indicates that there is a conflict on Z where T<sub>x</sub> read/wrote on Z before T<sub>y</sub>.

( ) a)
```
        T1 ────────K─────────► T2
        ▲                      ▲  ▲
        │ N                  M │  │ K,M
        │                      │  │
        T4 ────────────────────┘  │
       │  ▲                       │
     N │  │ M                     │
       ▼  │                       │
        T3 ───────────────────────┘
```

( ) b)
```
  ┌────────── T1 ────────K─────────► T2
  │           ▲                      ▲  ▲
  │           │ N                  M │  │ K,M
  │           │                      │  │
K │           T4 ────────────────────┘  │
  │          │  ▲                       │
  │        N │  │ M                     │
  │          ▼  │                       │
  └─────────► T3 ───────────────────────┘
```

( ) c)
```
        T1 ────────K─────────► T2
        ▲                      ▲  ▲
        │ N                  M │  │ K,M
        │                      │  │
        T4 ────────────────────┘  │
          ▲                       │
          │ M                     │
          │                       │
        T3 ───────────────────────┘
```

( ) d)
```
        T1 ────────K─────────► T2
        │                      ▲  ▲
        │ N                  M │  │ K,M
        ▼                      │  │
        T4 ────────────────────┘  │
       │  ▲                       │
     N │  │ M                     │
       ▼  │                       │
        T3 ───────────────────────┘
```

---

## Question 5
**0.2 pts**

Is the schedule from Table 1 (previous question) conflict serializable?

( ) Sant

( ) Falskt

---

## Question 6
**0.6 pts**

Mark all statements below that are **incorrect**.

- [ ] Every conflict serializable schedule is also view serializable.
- [ ] The Atomicity property of ACID can be satisfied using strong strict two-phase locking.
- [ ] The Isolation property of ACID promises that either all or none of the transaction's commands are executed.
- [ ] The Durability property of ACID promises that the updates of a committed transaction survive a later crash.
- [ ] A serial schedule always has an acyclic dependency graph.
- [ ] A schedule which is not conflict serializable can never be equivalent to a serial schedule.

---

## Question 7
**0.6 pts**

Given the wait-for graph depicted in **Figure 2** mark all valid statements below.

```
   T1 ──────► T2 ──────► T7
   ▲          │
   │          ▼
   └───────── T3
              │
              │
              ▼
   T4 ──────► T5
   ▲          │
   │          ▼
   └───────── T6
```

**Figure 2: A Wait-For Graph** (Ti ──► Tj: Ti waits for a lock held by Tj)

- [ ] The wait-for graph reveals exactly one deadlock situation.
- [ ] Rolling back transaction T3 alone resolves every deadlock in the graph.
- [ ] Transaction T7 is a valid victim candidate to resolve a possible deadlock.
- [ ] Transaction T5 is a valid victim candidate to resolve a possible deadlock.
- [ ] The wait-for graph reveals at least two possible deadlocks.
- [ ] Transaction T2 is not a valid victim candidate to resolve a possible deadlock.

---

## Question 8
**0.5 pts**

Which of the following schedules can cause a deadlock?

Note that:

S(A) - shared lock on resource A (read lock)

X(A) - exclusive lock on resource A (write lock)

[ ] Schedule 1

| Time | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| T1 | S(A) | read(A) | | | X(B) | |
| T2 | | | S(A) | read(A) | | X(B) |

[ ] Schedule 2

| Time | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| T1 | S(A) | | read(A) | | X(A) | |
| T2 | | S(A) | | read(A) | | X(A) |

[ ] Schedule 3

| Time | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| T1 | X(B) | write(B) | | S(A) | | |
| T2 | | | S(A) | | S(B) | read(B) |

[ ] Schedule 4

| Time | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| T1 | S(B) | | | X(A) | | |
| T2 | | S(A) | read(A) | | X(B) | write(B) |

[ ] Schedule 5

| Time | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| T1 | X(A) | | write(A) | | S(A) | |
| T2 | | X(B) | | write(B) | | S(B) |

---

## Question 9
**0.4 pts**

Given the lock requests in the table below and the following wait-for graphs, mark all the **correct** answers.

In the wait-for graphs, *T1 -> T2 because of A* means that T1 is waiting for T2 to release the lock on resource A.

| Time | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|
| T1 | | | S(C) | | X(D) | | | | S(A) |
| T2 | S(C) | | | | | S(B) | | | |
| T3 | | | | X(B) | | | S(D) | | |
| T4 | | X(A) | | | | | | X(C) | |

```
i)
        ┌─────────A─────────┐
        ▼                   │
        T4 ───────C──────► T1 ───┐
                            ▲    │
                            │    │
                            │ D  │ C
                            │    │
        T2 ───────B──────► T3    │
        ▲                        │
        │                        │
        └────────────────────────┘

ii)
        ┌─────────A─────────┐
        ▼                   │
        T4 ───────C──────► T1
        │                   ▲
      C │                   │
        │                   │ D
        ▼                   │
        T2 ───────B──────► T3
```

- [ ] There is at least one deadlock in the given lock request.
- [ ] The wait-for graph that corresponds to the given lock request is ii).
- [ ] The wait-for graph that corresponds to the given lock request is i).
- [ ] There is no deadlock in the given request lock.

---

## Question 10
**0.5 pts**

Mark all the **correct** statements below.

- [ ] Basic 2PL guarantees conflict serializable schedules.
- [ ] Basic 2PL avoids cascading rollbacks.
- [ ] Under basic 2PL a transaction may acquire a shared lock after it has released another lock, as long as it holds no exclusive locks.
- [ ] Deadlocks can occur under basic 2PL.
- [ ] Basic 2PL solves the problem of phantom reads.

---

## Question 11
**0.2 pts**

The following text describes steps taken when lending books in a library system. Your task is to specify when the transaction for this operation shall be started and when it shall be committed. You do not have to consider rollback, it's assumed that all operations are successful. The bullets named *point X* are not included in the operation, they are points where you may start or commit the transaction.

- **point 1**
- The librarian enters a library card number and the titles of the books to borrow.
- **point 2**
- The program checks that the card number has the correct format. This check does not access the database.
- **point 3**
- The program reads the number of available copies of each title from the database.
- **point 4**
- The program decreases the number of available copies in its programmatic representation of the titles.
- **point 5**
- The program saves the new numbers of available copies and the new loans in the database.
- **point 6**
- The user interface prints a receipt for the loan.
- **point 7**

The transaction shall be started at point `[ ____ ]` and committed at point `[ ____ ]`.

---

## Question 12
**0.2 pts**

Consider the following two scenarios, which both concern the web site of a football club. There is no transaction at all in scenario one, not even during the database calls. In scenario two, a transaction is started and stopped as specified. The scenarios might be performed in any order, or at the same time. Both scenarios may be performed on any team.

Scenario 1:

- The coach is viewing the line-up of a team and moves several players to new positions.
- The coach clicks 'Save', telling the program to store the new line-up.
- The new positions of the players are written to the database.
- The program tells the coach that the line-up is saved.

Scenario 2:

- A player asks to see the line-up of a team.
- A transaction is started.
- The program reads the positions of all players in the team from the database.
- The transaction is successfully committed.
- The program displays the line-up to the player.

Is transaction handling correct? That is, is there a risk of an unexpected, erroneous, result because of a race condition?

- [ ] There is a possibility that the two scenarios might interfere, producing an erroneous result.
- [ ] Everything is correct since scenario two uses a transaction, there is no risk of an erroneous result.
- [ ] Scenario one alone will always produce an erroneous result.
- [ ] Scenario two alone will always produce an erroneous result.

---

## Question 13
**0.2 pts**

Consider an operation which books a seat on a flight. The operation counts the booking rows that exist for the flight, and if the count is smaller than the number of seats on the plane it inserts a new booking row for the flight. Many customers book seats on the same flight at the same time. The flight must never be overbooked, not even by one seat.

Which transaction isolation should be chosen for the operation booking the seat?

( ) READ COMMITTED

( ) REPEATABLE READ

( ) READ UNCOMMITTED

( ) SERIALIZABLE

---

## Question 14
**0.2 pts**

Two operations in a university system are executed at the same time for the same course. The first operation moves a student from one lab group of the course to another lab group of the same course: it first deletes the student's row from the old group, and then inserts a row for the student in the new group. The second operation counts, with one SELECT COUNT(*) statement, the number of students registered in all lab groups of that course. The system uses transactions to guarantee atomic execution of SQL statements, two SQL statements can not access the same data at the same time. Nothing more is however guaranteed by the transaction handling. Which of the following problems can occur?

- [ ] The number of students registered in the course's lab groups might be too high.
- [ ] The student might end up in no lab group at all, because the counting operation might prevent the insert from being executed.
- [ ] The number of students registered in the course's lab groups might be too low.

---

## Answer sheet

| Q | Pts | Your answer |
|---|---|---|
| 1 | 0.6 | a ____ · b ____ · c ____ · d ____ · e ____ · f ____ |
| 2 | 0.4 | |
| 3 | 0.3 | T1 ____ · T2 ____ · T3 ____ |
| 4 | 0.1 | |
| 5 | 0.2 | |
| 6 | 0.6 | |
| 7 | 0.6 | |
| 8 | 0.5 | |
| 9 | 0.4 | |
| 10 | 0.5 | |
| 11 | 0.2 | start ____ · commit ____ |
| 12 | 0.2 | |
| 13 | 0.2 | |
| 14 | 0.2 | |

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — a Strong Strict 2PL · b Naive Locking · c Strict 2PL (not strong) · d Conservative 2PL (non-strict) · e 2PL (non-strict) · f Strong Strict 2PL (SS2PL) w/ conservative
Read the two edges separately: the left edge tells how locks are acquired, the right edge how they are released.

```
        LEFT EDGE (acquire)          RIGHT EDGE (release)
   a)   sloped  = incremental        vertical AT commit   = strong strict
   b)   jagged (rises, dips, rises)  falls before commit  = naive, not two-phase
   c)   two bands: read locks fall early, write locks held to commit = strict (not strong)
   d)   vertical = conservative      sloped, before commit = non-strict
   e)   sloped  = incremental        sloped, before commit = non-strict (basic 2PL)
   f)   vertical = conservative      vertical AT commit   = conservative SS2PL
```
b) is not 2PL: after the dip it acquires new locks after releasing one, which breaks the core invariant (L6 s.55–56). L6 s.56–62 · E&N 21.1.2 · SKS 18.1.3.

### Question 2 — statements 2, 4 and 6
- Fig.a (SS2PL) prevents deadlocks: **wrong**. It acquires locks incrementally, so hold-and-wait and a cycle are possible. Only the conservative variants prevent deadlock (L6 s.61–62).
- Fig.f (conservative SS2PL) prevents deadlocks: **correct**. Every lock is taken up front, before the transaction starts.
- Fig.b (naive) guarantees conflict serializability: **wrong**. "Naive locking is not enough" (L6 s.55).
- Fig.c (strict 2PL) supports read committed: **correct**. Write locks to commit ⇒ no dirty reads; read locks released early ⇒ non-repeatable reads still possible. That is READ COMMITTED.
- Fig.e (basic 2PL) avoids cascading aborts: **wrong**. Write locks are released before commit, so others can read uncommitted data (L6 s.58).
- Fig.d (conservative 2PL) deals with non-repeatable reads: **correct**. It is two-phase, so a read lock is never given up and re-acquired; same reasoning as the teacher's key for basic 2PL.

E&N 21.1.2 · SKS 18.1.3.

### Question 3 — T1 → 7 · T2 → 2 · T3 → 5
Avoiding cascading aborts means that a transaction reads only data written by committed transactions. So every writer must commit before anyone reads what it wrote.

```
  reads-from          writer must commit    writer's last op   ⇒ slot
  T3 R(Y)@3 ← T2 W(Y)@1   before slot 3       slot 1             2 (forced)
  T1 R(X)@6 ← T3 W(X)@4   before slot 6       slot 4             5 (forced)
  T1: nobody reads Z after T1 W(Z)@2; last op slot 6           ⇒ 7
```
T1's empty slots 3–5 are traps: T1 still has R(X) at slot 6. T1 R(Z)@1 → T1 W(Z)@2 is the same transaction and creates no constraint. Checked by script: these are the only valid slots. L6 s.58 · E&N 20.4.2 · SKS 17.7.2.

### Question 4 — a)
Indeed the only conflicts are the R/W, W/R and W/W pairs per item:

```
  K:  R1@1  R3@3  W2@9      R1/R3 is read-read ⇒ NO edge
                            T1 ─K─► T2 ,  T3 ─K─► T2
  M:  W3@2  R4@4  W2@7      T3 ─M─► T4 ,  T3 ─M─► T2 ,  T4 ─M─► T2
  N:  W4@5  R1@6  R3@8      T4 ─N─► T1 ,  T4 ─N─► T3
```
- b) adds T1 ─K─► T3 from the read-read pair. Two reads never conflict (L6 s.32).
- c) drops T4 ─N─► T3 (W4(N)@5 before R3(N)@8), which hides the cycle.
- d) reverses the N edge between T4 and T1: T4 wrote N at 5 before T1 read it at 6.

L6 s.42–45 · E&N 20.5.2 · SKS 17.6.

### Question 5 — Falskt
The graph has the cycle T3 ─M─► T4 ─N─► T3: T3 writes M before T4 reads it, and T4 writes N before T3 reads it. A cyclic dependency graph ⇒ not conflict serializable, and no topological order exists. T3 and T4 co-depend, like L6 s.45. Option c) in Q4 is exactly the graph you get if you miss this edge. E&N 20.5.2 · SKS 17.6.

### Question 6 — statements 2, 3 and 6
- 1 Every conflict serializable schedule is view serializable: correct, leave it (L6 s.50).
- 2 Atomicity via SS2PL: **incorrect**. Locking gives Isolation. All-or-nothing on failure needs rollback from the log (L6 s.19).
- 3 Isolation = all or none: **incorrect**. That is Atomicity. Isolation is the "single-transaction view" (L6 s.18, s.21).
- 4 Durability = committed updates survive a crash: correct (L6 s.22).
- 5 A serial schedule has an acyclic graph: correct. Every edge points from an earlier transaction to a later one.
- 6 Not conflict serializable ⇒ never equivalent to a serial schedule: **incorrect**. Blind writes give schedules that are view serializable but not conflict serializable (L6 s.48–49).

E&N 20.3, 20.5.4 · SKS 17.1, 17.6.

### Question 7 — statements 4 and 5
There are two cycles: T1 → T2 → T3 → T1 and T4 → T5 → T6 → T4. T7 has out-degree 0. It is a sink, waits for nobody, and is never on a cycle.

- exactly one deadlock: wrong, there are two.
- rolling back T3 resolves every deadlock: wrong. T3 is only on the first cycle; T4 → T5 → T6 → T4 remains (checked by removing T3).
- T7 a valid victim: wrong (sink).
- **T5 a valid victim: correct.** It is on the second cycle.
- **at least two deadlocks: correct.**
- T2 not a valid victim: wrong. T2 is on the first cycle, so it is valid.

L6 s.64–65 · E&N 21.1.3 · SKS 18.2.2.

### Question 8 — schedules 2 and 4
```
  S1  t5 T1 X(B) granted (B free) · t6 T2 X(B) waits ⇒ T2 → T1 only            no deadlock
  S2  both hold S(A) · t5 T1 X(A) waits for T2 · t6 T2 X(A) waits for T1      T1 ⇄ T2  DEADLOCK
  S3  t4 T1 S(A): S/S compatible ⇒ granted · t5 T2 S(B) waits for T1's X(B)   no deadlock
  S4  t4 T1 X(A) waits for T2's S(A) · t5 T2 X(B) waits for T1's S(B)         T1 ⇄ T2  DEADLOCK
  S5  t5/t6 each asks S on an item it already holds X on ⇒ granted            no waits at all
```
Schedule 2 is the conversion deadlock: both holders upgrade S → X on the same item. One upgrade alone is only a one-way wait (graded quiz 4 Q3). L6 s.54, s.61 · E&N 21.1.1, 21.1.3 · SKS 18.1.1, 18.2.

### Question 9 — "at least one deadlock" and "the graph is ii)"
```
  t1 T2 S(C) granted          t6 T2 S(B)  B: X{T3}     ⇒ T2 ─B─► T3
  t2 T4 X(A) granted          t7 T3 S(D)  D: X{T1}     ⇒ T3 ─D─► T1
  t3 T1 S(C) S/S ⇒ granted    t8 T4 X(C)  C: S{T2,T1}  ⇒ T4 ─C─► T2 and T4 ─C─► T1
  t4 T3 X(B) granted          t9 T1 S(A)  A: X{T4}     ⇒ T1 ─A─► T4
  t5 T1 X(D) granted
```
Cycles: T1 ⇄ T4 (A, C) and T1 → T4 → T2 → T3 → T1. Graph ii) has exactly these five edges.
Graph i) draws T1 ─C─► T2, but T1's S(C) at t3 was compatible with T2's S(C). It also misses T4 ─C─► T2: an X request waits for every holder of the S lock. L6 s.54, s.64 · SKS 18.2.2.

### Question 10 — statements 1 and 4
- 1 conflict serializable: correct (L6 s.57).
- 2 avoids cascading rollbacks: wrong. Basic 2PL can release a write lock before commit (L6 s.58). That is what strict/SS2PL fix.
- 3 acquire after release: wrong. "Never acquire a lock after a lock has been released", whatever the mode (L6 s.56).
- 4 deadlocks can occur: correct (L6 s.61).
- 5 solves phantoms: wrong. Phantoms need predicate/index locks (L6 s.67).

E&N 21.1.2–21.1.3 · SKS 18.1.3.

### Question 11 — started at point 3, committed at point 6
Yes, the transaction must include all database calls, but nothing more. The format check at point 2→3 does not touch the database, so starting at 2 only lengthens the transaction. The in-memory decrement sits between the read and the write, so it must be inside. Otherwise two loans read the same count and one decrement is lost. Printing the receipt is user interface and stays outside. L6 s.8–14 · E&N 20.1–20.2 · SKS 17.1.

### Question 12 — "There is a possibility that the two scenarios might interfere"
No: scenario one has no transaction, and therefore does not care about locks. Its writes can take place while scenario two is reading. Scenario two's read locks only stop writers that ask for locks. So the player can see some players at their new positions and others at their old ones, a line-up that never existed.
Taking the stated guarantee exactly: "no transaction at all, not even during the database calls" withdraws all isolation from the writer. It does not matter that the reader is the side with the transaction. Neither scenario fails "always": alone, each one is fine. L6 s.21, s.52 · E&N 20.1.3 · SKS 17.5.

### Question 13 — SERIALIZABLE
The check counts rows that match a predicate (bookings for this flight), and then inserts a new row matching that predicate. Two concurrent bookings can both count 179 of 180 seats and both insert, so the flight ends up with 181. The danger is a new row appearing in a range someone else has read: a **phantom**.
REPEATABLE READ only protects rows that already exist, so phantoms remain possible (exam lab isolation table). Only SERIALIZABLE, with predicate/index locks, prevents them. READ COMMITTED and READ UNCOMMITTED are weaker still. L6 s.67 · E&N 20.6 · SKS 17.8, 17.10.

### Question 14 — only "might be too low"
Yes, the counting statement might run after the delete but before the insert. It is one SQL statement, so it sees one instant, and the only possible instants are:

```
  before DELETE           : 30  ✓
  between DELETE, INSERT  : 29  too low
  after INSERT            : 30  ✓
```
- "Too high" is wrong. It would need the insert to be visible while the delete is not, which is impossible because the delete comes first.
- "No lab group" is wrong. The counting operation only reads, so it cannot stop or destroy the insert.

A crash between the two statements is an atomicity question, not a concurrency question, and it is not asked here. Same template as the teacher's bank transfer (non-graded quiz 4 Q14). E&N 20.1.3 (incorrect summary problem) · SKS 17.5.

</details>
