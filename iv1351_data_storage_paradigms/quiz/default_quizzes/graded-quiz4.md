# Graded Quiz 4 — Anomalies, Deadlocks, Isolation & Lock Management

8 questions, 3.6 points.

| Q | Pts | Topic | Answer |
|---|---|---|---|
| 1 | 0.4 | anomalies in a 6-transaction schedule | lost update (T6) · dirty read · lost update |
| 2 | 0.6 | incorrect ACID statements | 3 of 6 |
| 3 | 0.4 | which schedules can deadlock | schedule 2 only |
| 4 | 0.4 | weakest isolation for a deposit | REPEATABLE READ |
| 5 | 0.4 | transaction boundaries in code | start 6 · commit 17 · rollback 18 |
| 6 | 0.8 | wait-die and wound-wait | die · acquire · wound T4 · wait · T4 rolls back |
| 7 | 0.5 | pessimistic vs optimistic CC | True |
| 8 | 0.5 | acquired or blocked | Q5 and Q7 blocked, rest acquired |

Every table was verified by zooming the screenshots before answering, because three of
the eight questions turn on **exact column positions** in a schedule grid.

---

## Table of Contents

- [Part I — Concepts You Need](#part-i--concepts-you-need)
  - [1. ACID](#1-acid)
  - [2. The Four Anomalies](#2-the-four-anomalies)
  - [3. Serializability](#3-serializability)
  - [4. Lock Compatibility](#4-lock-compatibility)
  - [5. Deadlocks](#5-deadlocks)
  - [6. Deadlock Prevention by Timestamp](#6-deadlock-prevention-by-timestamp)
  - [7. Isolation Levels](#7-isolation-levels)
  - [8. Transaction Boundaries in Code](#8-transaction-boundaries-in-code)
  - [9. Pessimistic vs Optimistic CC](#9-pessimistic-vs-optimistic-cc)
- [Part II — Question by Question](#part-ii--question-by-question)
- [Part III — Cheat Sheet](#part-iii--cheat-sheet)

---

# Part I — Concepts You Need

## 1. ACID

| Property | What it actually promises | Implemented by |
|---|---|---|
| **A**tomicity | all-or-nothing on FAILURE | undo log, rollback |
| **C**onsistency | valid state → valid state | constraint checking |
| **I**solation | behaves as if alone (CONCURRENCY) | locking / MVCC / serial execution |
| **D**urability | survives a CRASH | write-ahead log on stable storage |

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  THE TWO SWAPS THAT GET EXAMINED                                        │
  │                                                                          │
  │  ATOMICITY  ⇔ ISOLATION                                                  │
  │     "one atomic unit"              = Atomicity                           │
  │     "dedicated non-concurrent view" = Isolation                          │
  │                                                                          │
  │  LOCKING  ⇔ DURABILITY                                                   │
  │     No arrangement of locks survives a power cut. 2PL/SS2PL/rigorous     │
  │     2PL deliver ISOLATION (and recoverability), never DURABILITY.        │
  └──────────────────────────────────────────────────────────────────────────┘
```

## 2. The Four Anomalies

```
  LOST UPDATE                            DIRTY READ
  ───────────────────────────────        ──────────────────────────────
  T1: R(X) ──────── W(X)                 T1: W(X) ──────────── ABORT
  T2:      R(X) ─── ─── W(X)             T2:       R(X) ...
           ▲              ▲                        ▲
    both read BEFORE either writes         read UNCOMMITTED data
    ⇒ the first write is LOST              ⇒ read a value that never existed

  PATTERN: R1(X) R2(X) W1(X) W2(X)        PATTERN: W1(X) R2(X) abort1
```

```
  NON-REPEATABLE READ                    PHANTOM READ
  ───────────────────────────────        ──────────────────────────────
  T1: R(X)=5 ────────── R(X)=9           T1: SELECT..WHERE p  (3 rows)
  T2:      W(X)=9 commit                 T2:   INSERT row matching p
                                         T1: SELECT..WHERE p  (4 rows)
  same ROW, different value               same QUERY, different ROW SET
```

### Distinguishing lost update from dirty read

```
  Look at the ORDER of the two reads relative to the first write.

      R1(X) R2(X) W1(X) W2(X)     both reads first  ⇒ LOST UPDATE
      R1(X) W1(X) R2(X) W2(X)     write before the second read
                                   ⇒ T2 read uncommitted data
                                   ⇒ DIRTY READ (if T1 later aborts)
```

## 3. Serializability

```
  CONFLICT: two operations on the SAME item, from DIFFERENT transactions,
            at least one of them a WRITE.

            R/R  ─► NEVER conflicts
            R/W, W/R, W/W ─► conflict
```

### Conflict graph test

```
  1. one node per transaction
  2. for each conflicting pair, draw Tx → Ty where Tx's operation comes FIRST
  3. ACYCLIC ⇒ conflict serializable; any topological order is equivalent
     CYCLIC  ⇒ not conflict serializable
```

### The hierarchy

```
  serial ⊂ conflict serializable ⊂ view serializable ⊂ all schedules
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  A LOST UPDATE IS NEITHER conflict NOR view serializable.               │
  │                                                                          │
  │    R2(Q) R6(Q) W6(Q) W2(Q)                                               │
  │    conflict graph: T2→T6 (R@1 before W) and T6→T2 (R@3 before W) ⇒ CYCLE │
  │    view: both must read the INITIAL Q and T2 must do the final write.    │
  │          serial T2,T6 ⇒ T6 reads T2's value ✗                            │
  │          serial T6,T2 ⇒ T2 reads T6's value ✗ and T6 writes last ✗       │
  │    ⇒ no serial schedule reproduces the view                              │
  └──────────────────────────────────────────────────────────────────────────┘
```

## 4. Lock Compatibility

```
  S(x) = shared / read lock        X(x) = exclusive / write lock

              requested
              ┌───────┬───────┐
              │   S   │   X   │
      ┌───────┼───────┼───────┤
    h │   S   │  YES  │  no   │
    e ├───────┼───────┼───────┤
    l │   X   │  no   │  no   │
    d └───────┴───────┴───────┘

  ONLY S/S is compatible. Memorise this one table.
```

```
  SPECIAL CASES
  ─────────────────────────────────────────────────────────────────────
  UPGRADE   T holds S(x) and requests X(x)
              sole holder  ⇒ GRANTED immediately
              others hold S ⇒ must WAIT for them to release
  SELF      T holds X(x) and requests S(x)
              GRANTED — X is stronger, and a transaction never
              blocks against its own lock
```

## 5. Deadlocks

```
  WAIT-FOR GRAPH: Ti → Tj means "Ti is blocked waiting for a lock held by Tj"

  DEADLOCK ⟺ the WFG contains a CYCLE
  number of deadlocks = number of distinct cycles
```

```
  ONE-WAY WAIT IS NOT A DEADLOCK

     T1 ──► T2        T2 is not waiting for anything
                      ⇒ T2 finishes, releases, T1 proceeds

  MUTUAL WAIT IS

     T1 ⇄ T2          neither can advance    ✗ DEADLOCK
```

### Victim selection

```
  The victim must lie ON the cycle.
  A node with OUT-DEGREE 0 is a sink — it waits for nobody, so it can
  never be on a cycle, so it is never a valid victim.
```

## 6. Deadlock Prevention by Timestamp

Each transaction carries a start timestamp. **Smaller = older.**

```
  ┌─────────────────────────────────────────────────────────────────────────┐
  │  WAIT-DIE        requester OLDER   ─► WAIT                              │
  │                  requester YOUNGER ─► DIE (roll itself back)            │
  │                                                                         │
  │  WOUND-WAIT      requester OLDER   ─► WOUND the holder (holder dies)    │
  │                  requester YOUNGER ─► WAIT                              │
  └─────────────────────────────────────────────────────────────────────────┘

  MNEMONIC: in BOTH schemes the OLD transaction gets its way.
      wait-die   : old waits patiently, young gives up
      wound-wait : old kills the holder, young waits
```

```
  WHY THEY PREVENT DEADLOCK
      every edge in the wait-for graph points consistently in one
      timestamp direction, so a cycle is impossible.

  IMPORTANT: these rules only fire when the request CONFLICTS.
      a compatible request (S on an S-held item) is simply GRANTED,
      and no timestamp comparison happens at all.
```

## 7. Isolation Levels

| Level | Dirty read | Lost update | Non-repeatable read | Phantom |
|---|---|---|---|---|
| READ UNCOMMITTED | possible | possible | possible | possible |
| READ COMMITTED | **no** | possible | possible | possible |
| REPEATABLE READ | no | **no** | **no** | possible |
| SERIALIZABLE | no | no | no | **no** |

```
  LOCK-BASED EXPLANATION

    READ COMMITTED : write locks to commit, READ locks released AT ONCE
                     ⇒ no dirty reads, but a value can change under you
                     ⇒ LOST UPDATE still possible

    REPEATABLE READ: read locks held to COMMIT
                     ⇒ nobody can write what you read
                     ⇒ LOST UPDATE prevented

    SERIALIZABLE   : + predicate/range locks  ⇒ phantoms prevented
```

```
  PICKING A LEVEL
  ──────────────────────────────────────────────────────────────────
  1. list what must NOT happen
  2. find the WEAKEST row in the table that forbids all of it
  3. anything stronger costs concurrency for nothing
```

## 8. Transaction Boundaries in Code

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  RULE: the transaction contains ALL the database calls of the            │
  │        operation, and NOTHING MORE.                                      │
  └──────────────────────────────────────────────────────────────────────────┘

  OUTSIDE            user input, UI rendering, pure computation that
                     happens before the first DB call or after the last
  INSIDE             every DB read and write of the operation, plus
                     whatever sits between them
```

```
  WHY BOTH THE READ AND THE WRITE MUST BE INSIDE

    a read-modify-write split across two transactions loses updates:

      A: read bal=100 ─────────────► write 150 commit
      B:      read bal=100 ──────────────────► write 200 commit
                                               ⇒ A's change gone

  WHY USER INTERACTION MUST BE OUTSIDE

      BEGIN ─► [human stares at a form for 4 minutes] ─► ... ─► COMMIT
               └──── locks held the whole time, everyone blocks ────┘
```

```
  ROLLBACK goes in the EXCEPTION HANDLER, before anything else in it.
```

## 9. Pessimistic vs Optimistic CC

```
  PESSIMISTIC (2PL)              OPTIMISTIC (validation-based)
  ─────────────────────────      ────────────────────────────────────
  block BEFORE doing work        run freely, VALIDATE at commit
  conflicts cost a WAIT          conflicts cost a RESTART
  wasted work: none              wasted work: the whole transaction

  HIGH contention  ─► PESSIMISTIC wins
      many validations would fail; restarts re-contend and thrash
  LOW contention   ─► OPTIMISTIC wins
      validation nearly always passes, and you paid no locking overhead
```

---

# Part II — Question by Question

---

## Q1 — Anomalies in the schedule (0.4 pts)

**Mark these three:**
- ✅ Transaction T6 is part of a lost update anomaly
- ✅ The schedule contains a Dirty Read anomaly
- ✅ The schedule contains a Lost Update anomaly

### The schedule

```
  Time │ 1    2     3     4     5     6     7     8     9    10     11    12    13
  ─────┼──────────────────────────────────────────────────────────────────────────
   T1  │     R(X)       W(X)                          abort
   T2  │R(Q)                                                W(Q)
   T3  │                            R(Y)                                    W(Y)
   T4  │                                  R(Y)                         R(Y)
   T5  │                      R(X)              W(X)
   T6  │           R(Q)       W(Q)
```

Linear order:

```
  t1  T2:R(Q)   t2  T1:R(X)   t3  T6:R(Q)   t4  T1:W(X)   t5  T6:W(Q)
  t6  T5:R(X)   t7  T3:R(Y)   t8  T4:R(Y)   t9  T5:W(X)   t10 T1:abort
  t11 T2:W(Q)   t12 T4:R(Y)   t13 T3:W(Y)
```

### Lost update on Q — T2 and T6

```
  t1   T2: R(Q)   ◄── reads initial Q
  t3   T6: R(Q)   ◄── reads initial Q      BOTH reads happen first
  t5   T6: W(Q)   ◄── T6's update
  t11  T2: W(Q)   ◄── T2 writes from its STALE t1 value

                   ⇒ T6's update is overwritten and LOST
```

This is the textbook pattern `R2(Q) R6(Q) W6(Q) W2(Q)`, so both
*"T6 is part of a lost update"* and *"the schedule contains a lost update"* are true.

### Dirty read on X — T1 and T5

```
  t4   T1: W(X)   ◄── uncommitted
  t6   T5: R(X)   ◄── reads T1's UNCOMMITTED value
  t10  T1: abort  ◄── that value never existed

                   ⇒ DIRTY READ
```

### Why the other three are left unmarked

```
  ✗ "The schedule contains no anomalies"
        contradicted by the two above.

  ✗ "Transaction T4 is part of an anomaly"
        T4 reads Y at t8 and again at t12.
        The ONLY write to Y anywhere is T3:W(Y) at t13 — AFTER both reads.

            t8 ──── R(Y) ──── t12 ──── R(Y) ──── t13 ──── W(Y)
                     └──── no write in between ────┘

        ⇒ both reads return the same value ⇒ no non-repeatable read.
        T4 also writes nothing (cannot be in a lost update) and touches
        only Y (unaffected by T1's abort on X).      NOT in any anomaly.

  ✗ "Not conflict serializable but it IS view serializable"
        First half right, second half wrong.

        Q edges:  T2 → T6   (R@t1 before W@t5)
                  T6 → T2   (R@t3 before W@t11, and W@t5 before W@t11)
                  ⇒ CYCLE ⇒ not conflict serializable ✓

        View: both must read the INITIAL Q, and T2 must do the final write.
              serial T2,T6 ⇒ T6 reads T2's value        ✗
              serial T6,T2 ⇒ T2 reads T6's value, T6 last ✗
              ⇒ NOT view serializable either
```

## Q2 — Incorrect ACID statements (0.6 pts)

**Mark statements 1, 3 and 5.**

| # | Statement | |
|---|---|---|
| 1 | Serial schedules subsume all schedules possible under 2PL | ❌ **mark** |
| 2 | Phantom reads cannot be eliminated using basic cell-level locks | ✓ leave |
| 3 | If a schedule is view serializable then it is also conflict serializable | ❌ **mark** |
| 4 | Strict 2PL eliminates cascading aborts | ✓ leave |
| 5 | Durability promises all transaction commands execute as one atomic unit | ❌ **mark** |
| 6 | Concurrency control helps ensure Isolation | ✓ leave |

```
  STATEMENT 1 — inclusion REVERSED

      serial ⊂ 2PL-producible ⊆ conflict serializable

      2PL permits plenty of INTERLEAVED schedules, so the 2PL set is
      strictly LARGER than the serial set. "Serial subsumes 2PL" claims
      serial ⊇ 2PL, which is backwards.

  STATEMENT 3 — inclusion REVERSED again

      conflict serializable ⇒ view serializable          ✓ true direction
      view serializable     ⇒ conflict serializable      ✗ false
      the converse fails exactly for BLIND-WRITE schedules

  STATEMENT 5 — describes ATOMICITY

      "all commands as one atomic unit" = Atomicity
      Durability = "once committed, survives a crash"
```

```
  AND THE THREE THAT ARE TRUE

  #2  cell/record locks cannot lock a row that does not exist YET,
      so phantoms need predicate or index-range locking.
  #4  strict 2PL holds WRITE locks to commit ⇒ nobody reads uncommitted
      data ⇒ an abort never cascades.
  #6  concurrency control is precisely the mechanism that delivers Isolation.
```

## Q3 — Which schedules can deadlock (0.4 pts)

**Mark only the second schedule.**

```
  SCHEDULE 2  ─ DEADLOCK ✓
       │ 1     2     3        4        5     6     7        8
   T1  │X(Q)                write(Q)       X(Y) write(Y)
   T2  │     S(Y) read(Y)              X(Q)              write(Q)

   t1  T1: X(Q)  granted          Q: X{T1}
   t2  T2: S(Y)  granted          Y: S{T2}
   t5  T2: X(Q)  Q held X by T1  ─► BLOCK   T2 ──► T1
   t6  T1: X(Y)  Y held S by T2  ─► BLOCK   T1 ──► T2

   WFG:  T1 ⇄ T2     ✗ CYCLE
```

The other three produce only a **one-way wait**:

```
  SCHEDULE 1  ─ no deadlock
       │ 1     2     3        4     5         6     7        8
   T1  │S(Q)                                X(D) write(D)
   T2  │     X(D) read(D)   X(C) write(C)                  S(Q)

   t6: T1 wants X(D), T2 holds X(D)  ─► BLOCK   T1 ──► T2
   t8: T2 wants S(Q), T1 holds S(Q)  ─► S/S COMPATIBLE ⇒ GRANTED ✓
   ⇒ T2 finishes, releases D, T1 proceeds.  WFG: T1 ──► T2 only.

  SCHEDULE 3  ─ no deadlock
       │ 1     2     3        4         5
   T1  │S(Q)              read(Q)
   T2  │     S(Q) read(Q)            X(Q)

   t1,t2: both hold S(Q)  (S/S compatible)
   t5:    T2 requests X(Q) — an UPGRADE — and must wait for T1's S lock
                                         ─► T2 ──► T1
   T1 requests NOTHING after read(Q) ⇒ commits, releases ⇒ T2 upgrades.
   ⇒ one request short of the classic CONVERSION deadlock, which needs
     BOTH holders to upgrade.

  SCHEDULE 4  ─ no deadlock
       │ 1     2     3        4     5         6     7
   T1  │     S(D) read(D)                        S(Q)
   T2  │S(Q)              X(C) write(C)  X(D)

   t6: T2 wants X(D), T1 holds S(D)  ─► BLOCK   T2 ──► T1
   t7: T1 wants S(Q), T2 holds S(Q)  ─► S/S COMPATIBLE ⇒ GRANTED ✓
   ⇒ WFG: T2 ──► T1 only.
```

```
  ┌──────────────────────────────────────────────────────────────────────────┐
  │  THE PATTERN: check the compatibility of the LAST request.               │
  │  Three times it is S/S and the chain unwinds; only in schedule 2 is it   │
  │  X-vs-S in both directions, closing the cycle.                           │
  └──────────────────────────────────────────────────────────────────────────┘
```

## Q4 — Weakest isolation for a deposit (0.4 pts)

**REPEATABLE READ.**

```
  A deposit is  read balance ─► compute ─► write balance
  i.e. a READ-MODIFY-WRITE, vulnerable to LOST UPDATE.

  UNDER READ COMMITTED the read lock is released immediately:

      T1: read 100 ──────────────► write 150 commit
      T2:      read 100 ───────────────────► write 200 commit
                                             ⇒ T1's 50 vanished  ✗

  UNDER REPEATABLE READ the read lock is held to commit:

      T1: S(bal) read 100 ... wants X(bal)  ─► blocked by T2's S
      T2: S(bal) read 100 ... wants X(bal)  ─► blocked by T1's S
      ⇒ surfaces as a BLOCK or a deadlock/serialization failure,
        never as a silently lost deposit                        ✓
```

```
  SERIALIZABLE also works, but only adds PHANTOM protection — and a
  single-row balance update has no phantom exposure. So it is not the
  WEAKEST sufficient level, which is what the question asks for.

  READ UNCOMMITTED is worse than READ COMMITTED on every axis.
```

## Q5 — Transaction placement in the seat code (0.4 pts)

**Start immediately above line 6 · commit immediately above line 17 · roll back immediately above line 18.**

```java
 1. public void changeSeatState(int seatNo) {
 2.     try {
 3.         // The method getSeatState reads the seat state from
 4.         // the database and returns true if the seat is booked,
 5.         // and false if it is not.
 6.         ◄══ BEGIN TRANSACTION ══ just before the first DB call
            boolean seatIsBooked = getSeatState(seatNo);     // READ
 7.
 8.         if (seatIsBooked) {
 9.             seatIsBooked = false;                        // in-memory
10.         } else {
11.             seatIsBooked = true;
12.         }
13.
14.         // The method updateSeatState writes the specified state
15.         // for the specified seat to the database.
16.         updateSeatState(seatNo, seatIsBooked);           // WRITE
17.     ◄══ COMMIT ══ immediately after the write, last stmt in the try
        } catch (Exception exc) {
18.     ◄══ ROLLBACK ══ first thing in the catch block
            exc.printStackTrace();
19.     }
20. }
```

```
  WHY line 6 for the start
      the read (line 6) and the write (line 16) are a read-modify-write
      and must be ONE transaction, or two users toggling the same seat
      both read the old state and one toggle is lost.
      Line 6 is the tightest placement that still precedes the read, and
      it is inside the try block (line 2) so a failure is caught.

  WHY line 17 for the commit
      line 17 is "} catch", so "immediately above" it puts the commit
      right after line 16 as the final statement of the try.

  WHY line 18 for the rollback
      line 18 is the catch body, so the rollback runs before the stack
      trace is printed.

  None of the three is zero — all three operations are needed here.
```

## Q6 — Wait-die and wound-wait (0.8 pts)

### Lock manager state at time 459

```
       │ Exclusive │ Shared │ Time Started
  ─────┼───────────┼────────┼──────────────
   T1  │     Q     │  X, A  │      3        ◄── OLDEST
   T2  │     —     │  B, A  │    299
   T3  │     —     │   A    │     23
   T4  │     P     │   X    │    335        ◄── YOUNGEST

  AGE ORDER (smaller = older):  T1 (3) < T3 (23) < T2 (299) < T4 (335) < T5 (new)
```

| | Request | Holder | Comparison | **Answer** |
|---|---|---|---|---|
| **a** | T4 wants X(Q), **wait-die** | T1 holds X on Q | T4 younger | **die** — roll T4 back |
| **b** | T1 wants S(B), wound-wait | T2 holds **S** on B | no conflict | **acquire the lock / proceed** |
| **c** | T1 wants X(P), wound-wait | T4 holds X on P | T1 older | **wound T4** — T4 rolls back, T1 proceeds |
| **d** | T5 (new) wants X(Q), wound-wait | T1 holds X on Q | T5 younger | **wait** |
| **e** | T3 wants X(P), wound-wait — *what happens to T4?* | T4 holds X on P | T3 older | **T4 rolls back** (wounded) |

```
  (a) WAIT-DIE, requester YOUNGER ⇒ DIE
      T4 (335) vs T1 (3): T4 is much younger, so it rolls itself back
      and retries later with the same timestamp.

  (b) ◄── THE ODD ONE OUT. B is held in SHARED mode by T2, and T1 is
      also requesting SHARED. S/S is COMPATIBLE, so there is NO CONFLICT
      and the deadlock-prevention rule never fires. T1 simply gets the lock.
      Do not compare timestamps here.

  (c) WOUND-WAIT, requester OLDER ⇒ WOUND the holder
      T1 (3) vs T4 (335): T1 is older, so T4 is rolled back and T1
      acquires P.

  (d) WOUND-WAIT, requester YOUNGER ⇒ WAIT
      T5 is brand new, hence youngest; it queues behind T1.

  (e) Note the question asks about T4, the HOLDER, not the requester.
      T3 (23) is older than T4 (335), so T3 wounds T4 ⇒ T4 is the one
      that rolls back.
```

```
  If your dropdown wording differs, map it as:
      die     = "roll back / abort itself"
      wound   = "roll back the holder"
      proceed = "get / acquire the lock"
```

## Q7 — Pessimistic vs optimistic under contention (0.5 pts)

**True.**

```
  OPTIMISTIC CC lets transactions run and VALIDATES at commit.

      HIGH contention ⇒ many validations FAIL
                      ⇒ all that work is thrown away
                      ⇒ retries re-contend and thrash

  PESSIMISTIC CC (2PL) blocks a transaction BEFORE it does doomed work.

      HIGH contention ⇒ waits, but no wasted work

  ⇒ pessimistic is preferred when conflicts are frequent.          ✓ True

  The reverse holds in the LOW-contention regime: validation almost
  always passes, and optimistic CC has paid zero locking overhead.
```

## Q8 — Acquired or blocked (0.5 pts)

```
       │ Q1    Q2    Q3    Q4    Q5    Q6    Q7    Q8
  ─────┼────────────────────────────────────────────────
   T1  │                   S(B)        X(C)
   T2  │                         S(A)
   T3  │S(A)       X(A)                            S(A)
   T4  │     S(B)                            X(C)
```

| Request | | State before | **Result** |
|---|---|---|---|
| **Q1** | T3: S(A) | A free | **acquired** |
| **Q2** | T4: S(B) | B free | **acquired** |
| **Q3** | T3: X(A) | A: S{T3} — T3 is the SOLE holder | **acquired** (upgrade) |
| **Q4** | T1: S(B) | B: S{T4} — S/S compatible | **acquired** |
| **Q5** | T2: S(A) | A: X{T3} — X/S conflict | **blocked** |
| **Q6** | T1: X(C) | C free | **acquired** |
| **Q7** | T4: X(C) | C: X{T1} — X/X conflict | **blocked** |
| **Q8** | T3: S(A) | A: X{T3} — T3's OWN lock | **acquired** |

```
  Q3 IS AN UPGRADE, NOT A CONFLICT
      T3 holds S(A) and is the only holder, so converting to X(A) is
      granted immediately. There is nobody to conflict with — T2's
      S(A) request does not arrive until Q5.

  Q8 IS A SELF-REQUEST
      T3 already holds X(A) from Q3, which is STRICTLY STRONGER than
      the shared lock it is now asking for. A transaction never blocks
      against its own lock, so this is granted even though T2 has been
      waiting on A since Q5.

  RESULTING WAIT-FOR GRAPH
      T2 ──► T3   (A)
      T4 ──► T1   (C)
      two independent one-way waits, no cycle, no deadlock.
```

---

# Part III — Cheat Sheet

### Final answers

| Q | Answer |
|---|---|
| 1 | T6 lost update · Dirty Read · Lost Update |
| 2 | statements **1, 3, 5** (serial⊇2PL · VS⇒CS · Durability=Atomicity) |
| 3 | **schedule 2** only |
| 4 | **REPEATABLE READ** |
| 5 | start **6** · commit **17** · rollback **18** |
| 6 | a **die** · b **acquire** · c **wound T4** · d **wait** · e **T4 rolls back** |
| 7 | **True** |
| 8 | **Q5 and Q7 blocked**, Q1–Q4, Q6, Q8 acquired |

### Rules worth memorising

```
  1.  Atomicity = failure. Isolation = concurrency. Durability = crash.
  2.  Locking gives ISOLATION, never DURABILITY.
  3.  R/R never conflicts. Only S/S locks are compatible.
  4.  LOST UPDATE pattern: R1 R2 W1 W2 (both reads BEFORE either write).
  5.  DIRTY READ pattern:  W1 R2 abort1.
  6.  A lost update is neither conflict NOR view serializable.
  7.  conflict serializable ⇒ view serializable, NOT the converse.
  8.  serial ⊂ 2PL-producible ⊆ conflict serializable.
  9.  Deadlock ⟺ CYCLE in the wait-for graph. One-way wait is fine.
 10.  A victim must be ON the cycle; out-degree 0 ⇒ never a victim.
 11.  Both wait-die and wound-wait let the OLDER transaction get its way.
 12.  Prevention rules fire only on a CONFLICT; compatible requests
      are granted with no timestamp comparison.
 13.  LOST UPDATE is prevented starting at REPEATABLE READ, not READ COMMITTED.
 14.  Pick the WEAKEST isolation level that forbids what must not happen.
 15.  A transaction = all DB calls, nothing more. Rollback in the catch.
 16.  Lock UPGRADE by the sole holder ⇒ granted. SELF request on a
      stronger lock ⇒ granted.
 17.  HIGH contention ⇒ pessimistic. LOW contention ⇒ optimistic.
```

### Procedure — simulate lock requests

```
  1. Walk the timeline one request at a time.
  2. Track, per item, the mode held and the holder set.
  3. On each request consult the compatibility matrix:
         compatible   ─► grant, extend the holder set
         same holder  ─► grant (upgrade or self-request)
         otherwise    ─► BLOCK, add edge requester ──► holder
  4. A blocked transaction issues no further requests.
  5. Deadlock ⟺ the resulting wait-for graph has a cycle.
```

### Procedure — classify an anomaly

```
  find the two operations on the SAME item from DIFFERENT transactions

      both READ, no write between   ─► no anomaly
      read AFTER an uncommitted write, writer later aborts
                                    ─► DIRTY READ
      two reads then two writes     ─► LOST UPDATE
      re-read of the same row sees a committed change
                                    ─► NON-REPEATABLE READ
      re-run of the same QUERY sees a new row
                                    ─► PHANTOM
```

### Procedure — wait-die vs wound-wait

```
  1. Does the request CONFLICT with the current holder?
        NO  ─► grant. Stop. No timestamp comparison.
  2. Compare timestamps (smaller = older).
  3. WAIT-DIE    older requester ─► wait      younger requester ─► die
     WOUND-WAIT  older requester ─► wound     younger requester ─► wait
  4. Read the question carefully: it may ask what happens to the HOLDER.
```
