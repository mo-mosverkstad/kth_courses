# Practice Quiz 4 — Concurrency Control, Deadlocks & Isolation

**22 questions.** Non-graded quiz 4 and graded quiz 4 combined and interleaved.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

The original screenshots are the authoritative source for the figures:
`…\quizzes\non-graded-quiz4\*.png` and `…\quizzes\graded-quiz4\*.png`

---

# Figures and reference data

## Figure 1 — Number of locks acquired by a transaction over time

Six profiles. The dotted vertical line marks **commit**.

```
  a)  #locks                           b)  #locks
        ^                                    ^
        |###############┊                    |         ########
        |###############┊                    |      ##############
        |###############┊                    |   ####################
        |###############┊                    |#########################
        +---------------+---> t              +-------------------------+--> t
                     commit                                          commit
     jumps to max instantly; flat;         rises gradually; short plateau;
     drops vertically AT commit            falls gradually; reaches 0 at commit


  c)  #locks                           d)  #locks
        ^                                    ^
        |        #######┊                    |      /\########
        |     ##########┊                    |   ##############    ┊
        |  #############┊                    |  ################   ┊
        |###############┊                    | ##################  ┊
        +---------------+---> t              +--------------------++--> t
                     commit                                      commit
     rises gradually; plateau;             irregular, non-monotonic rise with a
     drops vertically AT commit            notch; plateau; falls gradually and
                                           reaches 0 BEFORE commit


  e)  #locks                           f)  #locks
        ^                                    ^
        |############   ┊                    | ~~~~~ WRITE LOCKS ~~~~┊
        |##############  ┊                   |~~~~~~~~~~~~~~~~~~~~~~~┊
        |################┊                   | ///// READ LOCKS \\\\\┊
        |#################                   |///////          \\\\\┊
        +----------------+--> t              +-----------------------+--> t
                      commit                                      commit
     jumps to max instantly; plateau;      TWO bands. The READ band rises then
     falls gradually; reaches 0 at commit  falls to 0 at commit. The WRITE band
                                           is held all the way to commit.
```

## Table A — commit slots

```
  ┌──────┬───────┬───────┬───────┐
  │ Slot │  T1   │  T2   │  T3   │
  ├──────┼───────┼───────┼───────┤
  │  1.  │ R(X)  │ W(Y)  │ R(Z)  │
  │  2.  │ W(X)  │       │       │
  │  3.  │       │ W(Z)  │       │
  │  4.  │       │ R(X)  │       │
  │  5.  │       │       │       │
  └──────┴───────┴───────┴───────┘
```

## Table B — a four-transaction schedule

`R(·)` and `W(·)` stand for Read and Write.

```
  ┌──────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┐
  │ Time │ 1. │ 2. │ 3. │ 4. │ 5. │ 6. │ 7. │ 8. │ 9. │    │
  ├──────┼────┼────┼────┼────┼────┼────┼────┼────┼────┼────┤
  │  T1  │R(A)│    │    │    │    │    │    │R(B)│    │    │
  │  T2  │    │    │    │    │    │    │R(C)│    │    │W(A)│
  │  T3  │    │W(C)│    │    │    │    │    │    │R(A)│    │
  │  T4  │    │    │    │W(B)│W(C)│    │    │    │    │    │
  └──────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┘
```

## Table C — a six-transaction schedule

```
  ┌──────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬─────┬────┬────┬────┐
  │ Time │ 1. │ 2. │ 3. │ 4. │ 5. │ 6. │ 7. │ 8. │ 9. │ 10. │11. │12. │13. │
  ├──────┼────┼────┼────┼────┼────┼────┼────┼────┼────┼─────┼────┼────┼────┤
  │  T1  │    │R(X)│    │W(X)│    │    │    │    │    │abort│    │    │    │
  │  T2  │R(Q)│    │    │    │    │    │    │    │    │     │W(Q)│    │    │
  │  T3  │    │    │    │    │    │    │R(Y)│    │    │     │    │    │W(Y)│
  │  T4  │    │    │    │    │    │    │    │R(Y)│    │     │    │R(Y)│    │
  │  T5  │    │    │    │    │    │R(X)│    │    │W(X)│     │    │    │    │
  │  T6  │    │    │R(Q)│    │W(Q)│    │    │    │    │     │    │    │    │
  └──────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴─────┴────┴────┴────┘
```

## Figure 2 — A Wait-For Graph

```
                 T6 ──────────► T7
                  ▲              │
                  │              ├────────────► T3
                  │              │              │
                  │              └────────────► T4   (one of these two
                  │                             │     edges originates
                  │                             │     at T3 — read the
                 T5 ◄──────── T2 ◄──────── T3 ──┘     figure carefully)
                                │           │
                                ▼           ▼
                               T1 ◄─────────┘

  Edge list as drawn in the original figure:
      T6 → T7      T7 → T3      T3 → T4      T3 → T1
      T3 → T2      T4 → T1      T2 → T1      T2 → T5      T5 → T6
```

## Table D and Figure 3 — lock requests and two candidate wait-for graphs

```
  ┌────┬────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┐
  │ T1 │    │ S(B) │      │      │      │      │      │      │ S(A) │
  │ T2 │    │      │      │ X(A) │      │      │ S(B) │ S(C) │      │
  │ T3 │S(B)│      │      │      │ X(D) │      │      │      │      │
  │ T4 │    │      │ X(D) │      │      │ X(C) │      │      │      │
  └────┴────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┘
     t=  1     2      3      4      5      6      7      8      9
```

In the wait-for graphs, *T1 → T2 because of A* means T1 is waiting for T2 to release
the lock on resource A.

```
  i)                                  ii)
                                           ┌────────────────────┐
     T1 ────A────► T2                      │                    │
                    │                      ▼                    │
                    C                 T1 ──A──► T2 ─────────────┘
                    │                            │   ▲
                    ▼                            B   │ B
     T4 ◄────D──── T3                            ▼   │
                                      T4 ──D──► T3 ──┘

     edges:                                edges:
       T1 ─A─► T2                            T1 ─A─► T2
       T2 ─C─► T4                            T2 ─C─► T4
       T3 ─D─► T4                            T4 ─D─► T3
                                             T2 ─B─► T3
                                             T3 ─B─► T2
```

## Table E — Lock Manager state at time **459**

```
  ┌────┬─────────────────┬──────────────┬──────────────┐
  │    │ Exclusive Locks │ Shared Locks │ Time Started │
  ├────┼─────────────────┼──────────────┼──────────────┤
  │ T1 │        Q        │     X, A     │      3       │
  │ T2 │                 │     B, A     │     299      │
  │ T3 │                 │      A       │      23      │
  │ T4 │        P        │      X       │     335      │
  └────┴─────────────────┴──────────────┴──────────────┘
```

## Table F — a lock request sequence

```
  ┌────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┐
  │ T1 │      │      │      │ S(B) │      │ X(C) │      │      │
  │ T2 │      │      │      │      │ S(A) │      │      │      │
  │ T3 │ S(A) │      │ X(A) │      │      │      │      │ S(A) │
  │ T4 │      │ S(B) │      │      │      │      │ X(C) │      │
  └────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┘
       Q1     Q2     Q3     Q4     Q5     Q6     Q7     Q8
```

---
---

# Questions

## Q1. Match the locking schemes depicted in Figure 1 with the underlying concurrency control mechanism.

Each option is used exactly once.

```
  Locking scheme of a)  ─►  ______________________________

  Locking scheme of b)  ─►  ______________________________

  Locking scheme of c)  ─►  ______________________________

  Locking scheme of d)  ─►  ______________________________

  Locking scheme of e)  ─►  ______________________________

  Locking scheme of f)  ─►  ______________________________

  Available options:
      Strong Strict 2PL (SS2PL) with conservative locking
      2PL (non-strict)
      Strong Strict 2PL
      Naive Locking
      Conservative 2PL (non-strict)
      Strict 2PL (not strong)
```

---

## Q2. Mark all statements that are **incorrect** regarding ACID transactions.

```
[ ]  Serial schedules subsume all schedules which are possible under two-phase
     locking.

[ ]  Phantom reads cannot be eliminated using basic cell-level locks.

[ ]  If a schedule is view serializable then it is also conflict serializable.

[ ]  Strict two-phase locking (S2PL) eliminates cascading aborts.

[ ]  Durability in ACID properties promises the execution of all transaction
     commands as one atomic unit.

[ ]  Concurrency Control mechanisms help ensuring Isolation in ACID transactions.
```

---

## Q3. Based on **Figure 1**, mark all correct statements below.

```
[ ]  The concurrency control scheme in Fig.f can potentially deal with deadlocks

[ ]  The concurrency control scheme in Fig.b can potentially deal with
     non-repeatable reads

[ ]  The concurrency control scheme in Fig.d can potentially support read
     uncommitted isolation

[ ]  The concurrency control scheme in Fig.e can potentially prevent deadlocks

[ ]  The concurrency control scheme in Fig.a can deal with repeatable reads

[ ]  The concurrency control scheme in Fig.f can potentially support read
     committed isolation
```

---

## Q4. Mark all statements that are correct according to the schedule shown in **Table C**.

```
[ ]  Transaction T6 is part of a lost update anomaly.

[ ]  The schedule contains no anomalies.

[ ]  The schedule contains a Dirty Read anomaly.

[ ]  The schedule contains a Lost Update anomaly.

[ ]  Transaction T4 is part of an anomaly.

[ ]  The schedule is not conflict serializable but it is view serializable.
```

---

## Q5. Mark all statements below that are **incorrect**.

```
[ ]  The Durability property of ACID can be satisfied using rigorous two-phase
     locking.

[ ]  Conflict Serializable schedules subsume all serial schedules.

[ ]  The Isolation property of ACID can be satisfied using a serial execution of
     transactions.

[ ]  The Atomicity property of ACID provides the transaction with the view of a
     dedicated (non-concurrent) access to state.

[ ]  There exist view serializable schedules which are not conflict serializable.

[ ]  Conflict Serializability forbids blind writes.
```

---

## Q6. Using **Table A**, select the appropriate slot to commit each of the three transactions T1, T2 and T3 in order to avoid cascading aborts.

```
  T1  ─►  slot ______

  T2  ─►  slot ______

  T3  ─►  slot ______

  Which reads-from dependency forces one of these?

  ______________________________________________________________
```

---

## Q7. A deposit operation in a bank system is done by first reading the balance from the database, then calculating the new balance, and finally storing the updated balance to the database. The transaction starts before reading the old balance, and commits after writing the updated balance.

Choose the **weakest** isolation level that guarantees that this will always produce
the correct result.

```
( )  REPEATABLE READ
( )  SERIALIZABLE
( )  READ UNCOMMITTED
( )  READ COMMITTED
```

---

## Q8. Consider the schedule in **Table B**. Pick the correct dependency graph, where `Tx → Ty` with Z on the arrow indicates that there is a conflict on Z where Tx read/wrote on Z before Ty.

```
( )  A)   T1 ─A─► T3        T3 ─A─► T2        T1 ─A─► T2
          T3 ─C─► T2        T4 ─C─► T2        T3 ─C─► T4

( )  B)   T1 ─A─► T3        T3 ─A─► T2        T1 ─A─► T2
          T3 ─C─► T2        T4 ─C─► T2        T3 ─C─► T4
          T4 ─B─► T1

( )  C)   T3 ─A─► T2        T1 ─A─► T2
          T3 ─C─► T2        T4 ─C─► T2        T3 ─C─► T4
          T4 ─B─► T1

( )  D)   T1 ─A─► T3        T1 ─A─► T2
          T3 ─C─► T2        T4 ─C─► T2        T3 ─C─► T4
          T4 ─B─► T1
```

```
  Derive the edges yourself first:

    item A :  _______________________________________________

    item B :  _______________________________________________

    item C :  _______________________________________________
```

---

## Q9. Is the schedule from **Table B** conflict serializable?

```
( )  Yes / Sant
( )  No / Falskt

  If yes, give an equivalent serial order:  ______________________________
```

---

## Q10. Based on your knowledge of shared and exclusive locks and **Table F**, specify whether each of the following lock requests (Q1–Q8) will be **acquired** or **blocked**.

```
  Q1: ______________        Q5: ______________

  Q2: ______________        Q6: ______________

  Q3: ______________        Q7: ______________

  Q4: ______________        Q8: ______________
```

---

## Q11. Given the wait-for graph depicted in **Figure 2**, mark all valid statements below.

```
[ ]  The wait-for graph reveals no deadlock situation.

[ ]  Transaction T5 is a valid victim candidate to resolve a possible deadlock.

[ ]  The wait-for graph reveals at least two possible deadlocks.

[ ]  Transaction T1 can be selected as a victim to resolve a possible deadlock.

[ ]  Transaction T7 is not a valid victim candidate to resolve a possible deadlock.

[ ]  Transaction T4 can be selected as a victim to resolve a possible deadlock.
```

```
  List every cycle you find:  ______________________________________

  Which nodes have out-degree 0?  ______________________________
```

---

## Q12. Mark all of the schedules among the list that can cause a deadlock.

`S(A)` = shared lock on resource A (read lock) · `X(A)` = exclusive lock on resource A (write lock)

```
[ ]  A)
     ┌────┬──────┬──────┬─────────┬──────┬──────────┬──────┬──────────┬──────┐
     │ T1 │ S(Q) │      │         │      │          │ X(D) │ write(D) │      │
     │ T2 │      │ X(D) │ read(D) │ X(C) │ write(C) │      │          │ S(Q) │
     └────┴──────┴──────┴─────────┴──────┴──────────┴──────┴──────────┴──────┘

[ ]  B)
     ┌────┬──────┬──────┬─────────┬──────────┬──────┬──────┬──────────┬──────────┐
     │ T1 │ X(Q) │      │         │ write(Q) │      │ X(Y) │ write(Y) │          │
     │ T2 │      │ S(Y) │ read(Y) │          │ X(Q) │      │          │ write(Q) │
     └────┴──────┴──────┴─────────┴──────────┴──────┴──────┴──────────┴──────────┘

[ ]  C)
     ┌────┬──────┬──────┬─────────┬─────────┬──────┐
     │ T1 │ S(Q) │      │         │ read(Q) │      │
     │ T2 │      │ S(Q) │ read(Q) │         │ X(Q) │
     └────┴──────┴──────┴─────────┴─────────┴──────┘

[ ]  D)
     ┌────┬──────┬──────┬─────────┬──────┬──────────┬──────┬──────┐
     │ T1 │      │ S(D) │ read(D) │      │          │      │ S(Q) │
     │ T2 │ S(Q) │      │         │ X(C) │ write(C) │ X(D) │      │
     └────┴──────┴──────┴─────────┴──────┴──────────┴──────┴──────┘
```

---

## Q13. Mark all the correct statements below.

```
[ ]  SS2PL always ensures repeatable reads.

[ ]  SS2PL holds write locks until the end of the transaction and releases read
     locks as necessary during the shrinking phase.

[ ]  SS2PL avoids cascading rollbacks.

[ ]  SS2PL solves the problem of phantom reads.

[ ]  Deadlocks can never occur in SS2PL.
```

---

## Q14. Which of the following schedules can cause a deadlock?

```
[ ]  A)
     ┌────┬──────┬──────┬─────────┬──────┬─────────┬──────┐
     │ T1 │ S(A) │      │         │ X(B) │ read(B) │      │
     │ T2 │      │ X(B) │ read(B) │      │         │ S(A) │
     └────┴──────┴──────┴─────────┴──────┴─────────┴──────┘

[ ]  B)
     ┌────┬──────┬──────┬─────────┬──────┬──────┬─────────┐
     │ T1 │ S(B) │      │         │ S(A) │      │         │
     │ T2 │      │ X(A) │ read(A) │      │ X(B) │ read(B) │
     └────┴──────┴──────┴─────────┴──────┴──────┴─────────┘

[ ]  C)
     ┌────┬──────┬─────────┬──────┬─────────┬──────┬──────┐
     │ T1 │ S(A) │ read(A) │      │         │ S(B) │      │
     │ T2 │      │         │ S(B) │ read(B) │      │ S(A) │
     └────┴──────┴─────────┴──────┴─────────┴──────┴──────┘

[ ]  D)
     ┌────┬──────┬──────┬─────────┬─────────┬──────┬──────┐
     │ T1 │ S(A) │      │         │ read(A) │      │      │
     │ T2 │      │ S(B) │ read(B) │         │ X(A) │ X(B) │
     └────┴──────┴──────┴─────────┴─────────┴──────┴──────┘

[ ]  E)
     ┌────┬──────┬──────┬─────────┬─────────┬──────┬──────┐
     │ T1 │ X(A) │      │         │ read(A) │ S(B) │      │
     │ T2 │      │ X(B) │ read(B) │         │      │ S(A) │
     └────┴──────┴──────┴─────────┴─────────┴──────┴──────┘
```

---

## Q15. Using the Lock Manager state in **Table E**, answer each of the following.

```
  a) T4 requests X(Q). According to the WAIT-DIE strategy, the Lock Manager will
     make T4  ______________________________

  b) T1 requests S(B). According to the WOUND-WAIT strategy, the Lock Manager
     will make T1  ______________________________

  c) T1 requests X(P). According to the WOUND-WAIT strategy, the Lock Manager
     will make T1  ______________________________

  d) A newly started transaction T5 requests X(Q). According to the WOUND-WAIT
     strategy, the Lock Manager will make T5  ______________________________

  e) T3 requests X(P). According to the WOUND-WAIT strategy, the Lock Manager
     will make T4  ______________________________

  Age order (oldest first):  ______________________________________
```

---

## Q16. Given the lock requests in **Table D** and the wait-for graphs in **Figure 3**, mark all the correct answers.

```
[ ]  There is at least one deadlock in the given lock request.

[ ]  The wait-for graph that corresponds to the given lock request is ii).

[ ]  The wait-for graph that corresponds to the given lock request is i).

[ ]  There is no deadlock in the given request lock.
```

```
  Simulate the requests:

    t=1  T3 S(B)  ─► ______________      t=6  T4 X(C)  ─► ______________
    t=2  T1 S(B)  ─► ______________      t=7  T2 S(B)  ─► ______________
    t=3  T4 X(D)  ─► ______________      t=8  T2 S(C)  ─► ______________
    t=4  T2 X(A)  ─► ______________      t=9  T1 S(A)  ─► ______________
    t=5  T3 X(D)  ─► ______________
```

---

## Q17. Pessimistic concurrency control mechanisms such as 2PL are preferred to optimistic concurrency control mechanisms if there is high contention and conflicts occur often in our database workloads.

```
( )  True
( )  False
```

---

## Q18. The following code is a method which changes the state (booked or not) of a seat in a flight reservation system. Specify where you would like the transaction to start, commit and/or roll back. There are no bugs in the program. Write line number zero if you think an operation shall not be performed.

```java
 1. public void changeSeatState(int seatNo) {
 2.     try {
 3.         // The method getSeatState reads the seat state from
 4.         // the database and returns true if the seat is booked,
 5.         // and false if it is not.
 6.         boolean seatIsBooked = getSeatState(seatNo);
 7.
 8.         if (seatIsBooked) {
 9.             seatIsBooked = false;
10.         } else {
11.             seatIsBooked = true;
12.         }
13.
14.         // The method updateSeatState writes the specified state
15.         // for the specified seat to the database.
16.         updateSeatState(seatNo, seatIsBooked);
17.     } catch (Exception exc) {
18.         exc.printStackTrace();
19.     }
20. }
```

```
  The transaction shall start immediately above line  ______

  commit immediately above line  ______

  and roll back immediately above line  ______
```

---

## Q19. The following text describes steps taken when updating a hotel booking. Your task is to specify when the transaction for this operation shall be started and when it shall be committed. You do not have to consider rollback; it's assumed that all operations are successful. The bullets named *point X* are not included in the operation, they are points where you may start or commit the transaction.

```
  • point 1
  • The user enters and submits changes to the booking.
  • point 2
  • The program retrieves the booking from the database.
  • point 3
  • The specified changes are applied to the programmatic representation
    of the booking.
  • point 4
  • The program saves the new state of the booking in the database.
  • point 5
  • The user interface confirms that the booking has been updated.
  • point 6
```

```
  The transaction shall be started at point  ______

  and committed at point  ______
```

---

## Q20. Consider the following two scenarios, which both concern an online text editor. There is **no transaction at all in scenario one, not even during the database call**. In scenario two, a transaction is started and stopped as specified. The scenarios might be performed in any order, or at the same time. Both scenarios may be performed on any text document.

```
  SCENARIO 1
    • The user specifies the name of a text document.
    • The program retrieves the content of that document from the database.
    • The program displays the content to the user.

  SCENARIO 2
    • The user is viewing a document and making changes to it.
    • The user clicks 'Save', telling the program to store the changes.
    • A transaction is started.
    • The changes are written to the database.
    • The transaction is successfully committed.
    • The program tells the user that the changes are saved.
```

Is transaction handling correct? That is, is there a risk of an unexpected, erroneous
result because of a race condition?

```
[ ]  There is a possibility that the two scenarios might interfere, producing an
     erroneous result.

[ ]  Everything is correct, there is no risk of an erroneous result.

[ ]  Scenario one alone will always produce an erroneous result.

[ ]  Scenario two alone will always produce an erroneous result.
```

---

## Q21. Consider an operation which generates a report of events that have happened during a specified period. What type of events and what type of report isn't important. Creating the report requires reading a huge number of values from a database. The report must of course only include events that actually happened, but it is not required that exactly all events are included. It is OK if a small subset of events are missed.

Which transaction isolation should be chosen for the operation creating the report?

```
( )  READ COMMITTED
( )  SERIALIZABLE
( )  READ UNCOMMITTED
( )  REPEATABLE READ
```

---

## Q22. Two operations in a bank application are executed at the same time for the same account holder. The first operation transfers an amount from one of the holder's accounts to another account owned by the same holder. The second operation sums the total amount of money in all accounts owned by that holder.

The bank system uses transactions to guarantee atomic execution of SQL statements;
two SQL statements can not access the same data at the same time. **Nothing more is
however guaranteed** by the transaction handling. Which of the following problems can
occur?

```
[ ]  The sum of the balance in all the holder's account might be too high.

[ ]  The holder might lose money because the transfer operation might not deposit
     what was withdrawn.

[ ]  The sum of the balance in all the holder's account might be too low.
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
  Q11 ____________________   Q22 ____________________
```

---

## Where to check your answers

Look these up only after finishing.

| Practice Q | Source |
|---|---|
| Q1 | non-graded 4 · Q1 |
| Q2 | graded 4 · Q2 |
| Q3 | non-graded 4 · Q2 |
| Q4 | graded 4 · Q1 |
| Q5 | non-graded 4 · Q6 |
| Q6 | non-graded 4 · Q3 |
| Q7 | graded 4 · Q4 |
| Q8 | non-graded 4 · Q4 |
| Q9 | non-graded 4 · Q5 |
| Q10 | graded 4 · Q8 |
| Q11 | non-graded 4 · Q7 |
| Q12 | graded 4 · Q3 |
| Q13 | non-graded 4 · Q10 |
| Q14 | non-graded 4 · Q8 |
| Q15 | graded 4 · Q6 |
| Q16 | non-graded 4 · Q9 ⚠️ |
| Q17 | graded 4 · Q7 |
| Q18 | graded 4 · Q5 |
| Q19 | non-graded 4 · Q11 |
| Q20 | non-graded 4 · Q12 ⚠️ |
| Q21 | non-graded 4 · Q13 |
| Q22 | non-graded 4 · Q14 ⚠️ |

⚠️ The three that went wrong or lost marks last time:
- **Q16** — two of the four options are correct, not one.
- **Q20** — "no transaction at all, *not even during the database call*" is the
  operative phrase.
- **Q22** — count the SQL statements, and note that the withdrawal always precedes
  the deposit.

Solutions: [`../non-graded-quiz4.md`](../non-graded-quiz4.md) and
[`../graded-quiz4.md`](../graded-quiz4.md)
