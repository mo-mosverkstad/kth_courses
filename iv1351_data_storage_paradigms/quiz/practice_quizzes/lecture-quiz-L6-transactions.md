# Lecture Quiz L6 — Transactions and Concurrency Control

**21 questions · 11.5 points.** Built slide by slide from lecture 6 (`6. Transactions.pdf`, 69 slides).
Every question cites the slides it tests. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Schedules use the slide's layout: time runs **down**, one column per transaction (`Txn 1`, `Txn 2`, …),
`read(X)` / `write(X)` or `R(X)` / `W(X)`, `R-LOCK(Q)` / `W-LOCK(Q)` / `UNLOCK(Q)`, and `⌛` = blocked.
Graph edges are written `T1 → T2` as on the slides.

---

## Reference data

**The slide's Accounts table, new balances** (used in Q2 and Q6 unless a question says otherwise)

```
  UserID   AccountID   Balance
     5      113333       1800    ◄ X
     9      237765       3222
    13      332588         60    ◄ Q
    22      574888      48733
    …         …           …
```

**The slide's lock compatibility table (slide 54)**

```
                         Attempting to acquire
    When another     ┌───────────┬───────────┐
    transaction has  │  R-LOCK   │  W-LOCK   │
    acquired    ┌────┼───────────┼───────────┤
                │ R  │    ✓      │    ⊖      │
                │ W  │    ⊖      │    ⊖      │
                └────┴───────────┴───────────┘      ⊖ = blocked
```

---

## Q1. The DBMS around the transaction manager. (0.5 pts) · slides 2–6

Mark all statements that match the slides.

```
[ ]  Slide 5 gives three reasons "why DBMSs are so trusted": concurrent
     accessibility / scalability, consistent recovery from failures, and
     isolation guarantees.

[ ]  Slide 5's showcase is EvE Online's Tranquility server: about 65k active
     players served by a single SQL Server with 1.5 TB RAM.

[ ]  On slide 4 the Buffer Manager is the component connected to volatile
     storage (accessed pages) and the Disk Manager the one connected to
     non-volatile storage (persisted pages).

[ ]  On slide 6 the Transaction Manager sits inside the DBMS, directly above the
     Query Execution Engine, between the applications/users and the rest of
     the engine.

[ ]  Slide 5's list of reasons also includes "normalised schemas".

[ ]  On slide 2, transactions belong to the "Data Analytics" circle, next to
     the SQL language.
```

---

## Q2. Scope of data and the anatomy of a transfer. (0.5 pts) · slides 7–14

Use the reference table. T1 transfers **250 sek from X to Q**, with the six operations of slide 8.

```
  a) Under the scope the lecture uses, the object X is ____________________
     and its value is ______.

  b) The slide's disclaimer: "In reality for a DBMS the granularity at which it
     makes sense to track data modifications is at the __________ level."

  c) Fill in the Balance column on NON-VOLATILE storage after each step
     (slides 9–14 animate exactly this):

     step                 X (non-volatile)    Q (non-volatile)
     1. read(X)               ______              ______
     2. X:=X-250              ______              ______
     3. write(X)              ______              ______
     4. read(Q)               ______              ______
     5. Q:=Q+250              ______              ______
     6. write(Q)              ______              ______

  d) Which steps happen ONLY in volatile storage?   ______
```

---

## Q3. "Concurrency is most often trivial". (0.5 pts) · slides 15–16

The slide-15 setup with new amounts. Accounts: 1 = 50 000, 2 = 120 000, 3 = 75 000.
Three cores run at the same time: **T1: −12 500 in Account 1**, **T2: +4 400 in Account 2**,
**T3: −900 in Account 3**.

```
  a) Final balances:  Account 1 ______   Account 2 ______   Account 3 ______

  b) How many of the 3! sequential orders give exactly this result?  ______

  c) Using slide 16's definition, mark each pair as conflicting (C) or
     non-conflicting (N):

     i)    T1: (Read A, Write A)     T2: (Read B, Write B)      ____
     ii)   T1: (Read A, Write B)     T2: (Read B, Write B)      ____
     iii)  T1: (Read C)              T2: (Read C)               ____
     iv)   T1: (Write D)             T2: (Read D)               ____
     v)    T1: (Read A, Write A)     T2: (Read B, Write A)      ____
```

---

## Q4. "It is more challenging than it looks". (0.5 pts) · slides 17, 62

Slide 17's two transactions with a new constant, on a new instance:

```
  Transaction T1                       Transaction T2
  UPDATE Accounts                      UPDATE Accounts
  SET balance = balance + 25           SET balance = balance * 2
  WHERE balance < 100;                 WHERE id = 2;

  AccountID   Balance
      1        50 000
      2            60
      3        75 000
      4            95
```

```
  a) Run T1 then T2:   Account 2 = ______   Account 4 = ______
     Run T2 then T1:   Account 2 = ______   Account 4 = ______

  b) In which of the two orders do T1 and T2 actually conflict on Account 2?
     ( ) both   ( ) only T1 then T2   ( ) only T2 then T1   ( ) neither

  c) Why "the DBMS cannot know before executing the transactions" that they
     touch the same object:
     ( ) T2's id is not a primary key.
     ( ) T1 picks its rows by a predicate on the data, so its write set depends
         on balances that T2 may change.
     ( ) UPDATE statements never take locks.

  d) Slide 62 points back to slide 17 to argue that one deadlock-prevention
     technique is unrealistic. Which?  ____________________
```

---

## Q5. ACID as the slide words it. (0.4 pts) · slide 18

```
  a) Match each property to the slide's one-line quote:

     Atomicity     ─►  ____          A) "single-transaction view"
     Durability    ─►  ____          B) "no inconsistent states"
     Isolation     ─►  ____          C) "all or none"
     Consistency   ─►  ____          D) "all updates are persisted"

  b) Slide 18 calls these "The core 4 properties for Transactions". In which
     order does the slide list them?
     ( ) Atomicity, Consistency, Isolation, Durability
     ( ) Atomicity, Durability, Isolation, Consistency
     ( ) Isolation, Atomicity, Consistency, Durability

  c) The slide credits the idea to ______________ (Turing Award winner) and
     tells application developers: "It's ACID! No need to write __________ code".
```

---

## Q6. Atomicity, consistency, isolation and durability on the X→Q transfer. (0.6 pts) · slides 19–22

New start state **X = 1500, Q = 300**. The transaction transfers **400** from X to Q.

```
  a) Slide 19: the system crashes right after 3. write(X).
     "NOT OK" state:  X = ______   Q = ______   X + Q = ______
     "OK.." state  :  X = ______   Q = ______   X + Q = ______

  b) Slide 20: the validity condition for this example is  X + Q = ______.
     After a successful commit:  X = ______   Q = ______

  c) Slide 21 asks "Can we let transactions access uncommitted updates?" and
     offers two solutions. Fill in the slide's labels:
     Solution 1: ____________________   verdict: "Slow (What if Tx1 takes 1h)"
     Solution 2: ____________________   verdict: "______________________"

  d) Slide 22 names two durability mechanisms: 1. ____________________ and
     2. ____________________ (copy-on-write).
     With this question's numbers, the two log records of the transfer are
     write(X, ______) and write(Q, ______); before commit, the "actual page"
     under shadow paging still shows X = ______, Q = ______.
```

---

## Q7. The transaction state diagram. (0.4 pts) · slides 23, 60

Answer True (T) or False (F) about the diagram exactly as drawn on slide 23.

```
  a) There is an arrow straight from "active" to "committed".              ____
  b) "partially committed" → "committed" is labelled "changes persisted".   ____
  c) A violation / crash in "partially committed" leads to "failed".        ____
  d) "failed" → "aborted" is labelled "changes rolled-back".               ____
  e) "option 1: start a new transaction" is a dashed arrow from "failed"
     back to "active".                                                      ____
  f) Slide 60 adds that a transaction "cannot RollBack/abort anymore after
     commit", i.e. there is no way from "committed" to "aborted".           ____

  g) How many states does the diagram have?  ____
     How many SOLID arrows?  ____
```

---

## Q8. Re-run the slide's schedules with new amounts. (1.0 pts) · slides 24–28

Start **X = 1200, Q = 400**. **Txn 1: transfer 200 from X to Q. Txn 2: transfer 25 % of X to Q.**
The interleavings are exactly slide 26's Schedule 3 and Schedule 4.

```
        Schedule 3                              Schedule 4
   Txn 1           Txn 2                   Txn 1           Txn 2
  1. read(X)                              1. read(X)
  2. X:=X-200                             2. X:=X-200
  3. write(X)                                             3. read(X)
                  4. read(X)                              4. diff=0.25*X
                  5. diff=0.25*X                          5. X:=X-diff
                  6. X:=X-diff                            6. write(X)
                  7. write(X)                             7. read(Q)
  8. read(Q)                              8. write(X)
  9. Q:=Q+200                             9. read(Q)
 10. write(Q)                            10. Q:=Q+200
 11. commit                              11. write(Q)
                 12. read(Q)             12. commit
                 13. Q:=Q+diff                           13. Q:=Q+diff
                 14. write(Q)                            14. write(Q)
                 15. commit                              15. commit
```

```
  a) Schedule 3: Txn 2 reads X = ______, diff = ______, Txn 2 reads Q = ______
     final X = ______   Q = ______   X + Q = ______

  b) Schedule 4: Txn 2 reads X = ______, diff = ______
     Txn 1's write(X) at step 8 writes ______
     final X = ______   Q = ______   X + Q = ______

  c) Serial Schedule 1 (Txn 1 first):   X = ______   Q = ______
     Serial Schedule 2 (Txn 2 first):   X = ______   Q = ______

  d) Schedule 3 is equivalent to serial schedule ____ ; Schedule 4 is
     ( ) serialisable   ( ) not serialisable

  e) Slide 25: "For n transactions the number of serial schedules is ____".
     For 5 transactions that is ______.
```

---

## Q9. Same sum, still wrong. (0.5 pts) · slides 29, 42–45

Same start and transactions as Q8 (X = 1200, Q = 400, Txn 1 moves 200, Txn 2 moves 25 %).

```
   Txn 1            Txn 2
                   1. read(X)
                   2. diff=0.25*X
                   3. X:=X-diff
                   4. write(X)
  5. read(X)
  6. X:=X-200
  7. write(X)
  8. read(Q)
  9. Q:=Q+200
 10. write(Q)
 11. commit
                  12. read(Q)
                  13. Q:=Q+diff
                  14. write(Q)
                  15. commit
```

Mark all correct statements.

```
[ ]  The final state is X = 700, Q = 900, so X + Q = 1600 is preserved.

[ ]  The final state is identical to serial Schedule 2 (Txn 2 first) from Q8.

[ ]  Because the final state matches a serial schedule, the schedule is
     serialisable in the sense of slide 29.

[ ]  Txn 2 reads Q = 600, whereas in serial Schedule 2 it reads Q = 400.

[ ]  The dependency graph has T2 → T1 (because of X) and T1 → T2 (because of Q).

[ ]  The schedule is conflict serializable.
```

---

## Q10. Testing for serialisability — what the slides claim. (0.5 pts) · slides 25, 29–31, 50

Mark all statements that match the slides.

```
[ ]  For 5 transactions there are 120 serial schedules to compare.

[ ]  Slide 30 calls testing "is there an equivalent serial schedule?" an
     NP-complete problem.

[ ]  DBMSs implement view serializability, because it allows more concurrency.

[ ]  Conflict serializable schedules are also view serializable.

[ ]  Two equivalent schedules may still lead to different database instances.

[ ]  Serial schedules are "always atomic/consistent/isolated" but "not
     performance-friendly".

[ ]  Every serialisable schedule is conflict serializable.
```

---

## Q11. Conflicting operations and conflict-equivalent schedules. (0.5 pts) · slides 32–34

The slide-33 format with new transactions:

```
  Txn1   r(Q) r(X) w(Q)
  Txn2   w(X) r(Q) w(Y)

  Schedule A   r1(Q) r1(X) w2(X) w1(Q) r2(Q) w2(Y)
  Schedule B   r1(Q) w2(X) r1(X) r2(Q) w1(Q) w2(Y)
  Schedule C   r1(Q) r1(X) w2(X) r2(Q) w1(Q) w2(Y)
```

```
  a) List every pair of conflicting operations between Txn1 and Txn2
     (ignore the order):  __________________________________________

  b) Is r1(Q) / r2(Q) a conflicting pair?   ( ) Yes   ( ) No
     Which of slide 32's three conditions does it fail?  ____

  c) Conflict equivalent to (write  Txn1→Txn2,  Txn2→Txn1  or  none):
     Schedule A ____________   Schedule B ____________   Schedule C ____________
```

---

## Q12. Swapping into a serial schedule. (0.5 pts) · slides 35–41

The method of slides 35–40: swap **non-conflicting consecutive operations of different transactions**
until the schedule is serial.

```
   Schedule S                  Schedule S'
   Txn 1     Txn 2             Txn 1     Txn 2
   R(Q)                        R(Q)
   W(Q)                                  R(Q)
             R(Q)              W(Q)
             W(Q)                        W(Q)
             R(X)                        R(X)
   R(Y)                        R(Y)
   W(Y)                        W(Y)
             W(X)                        W(X)
```

```
  a) The first swap on S (the one slide 37 would make):
     swap __________ of Txn __ with __________ of Txn __

  b) Minimum number of adjacent swaps to turn S into Txn 1 ; Txn 2:  ______

  c) Can S be swapped into Txn 2 ; Txn 1?   ( ) Yes   ( ) No
     Number of conflicting pairs that would have to change order:  ______

  d) Is S' conflict serializable?   ( ) Yes   ( ) No
     The conflicting pair that blocks S' from becoming Txn 1 ; Txn 2:  ____________
```

---

## Q13. Dependency graphs, the theorem and the lost update. (0.6 pts) · slides 42–47

```
  a) Complete the theorem on slide 42:
     "Given a schedule S and its dependency graph G_S,
      S is conflict serializable iff ____________________________."

  b) An edge Ti → Tj means: there exist two conflicting operations a ∈ Ti and
     b ∈ Tj, and a is scheduled ________ b.

  c) Slide 46's lost update, with Q = 500:

        Txn 1          Txn 2
       read(Q)
                      read(Q)
                      Q:=Q+30
                      write(Q)
                      commit
       Q:=Q+70
       write(Q)
       commit

     Final Q = ______  (a serial schedule gives ______). Whose update is lost? ______
     Edges of G_S:  ______________________

  d) Slide 47 topologically sorts an acyclic graph. Here the graph has the
     edges  T1 → T2,  T1 → T3,  T3 → T4  (and nothing else).
     How many valid serial orders?  ____   List them:  ____________________
```

---

## Q14. Blind writes and view serializability. (0.5 pts) · slides 48–50

```
   Txn 1      Txn 2      Txn 3
  read(Q)
             write(Q)
  write(Q)
                        write(Q)
  commit     commit     commit
```

```
  a) Which writes are blind writes?   ____________________

  b) Edges of the dependency graph:   ______________________________
     Conflict serializable?   ( ) Yes   ( ) No

  c) The serial schedule with the same final state that slide 49 would draw:
     ( ) Txn 1, Txn 2, Txn 3   ( ) Txn 2, Txn 1, Txn 3
     ( ) Txn 3, Txn 2, Txn 1   ( ) none exists

  d) Slide 50: "In practice DBMSs only support ____________ serializability
     due to the high complexity of ____________ serializability."
```

---

## Q15. The lock manager answers requests. (0.6 pts) · slides 51–54

The transaction manager sends these requests, in order, in slide 54's notation. Nothing is unlocked
during the window, and a blocked transaction sends no further requests.

```
   #   request
   1   R-LOCK(Tx3, Q)
   2   W-LOCK(Tx1, X)
   3   R-LOCK(Tx1, Q)
   4   R-LOCK(Tx2, Y)
   5   W-LOCK(Tx2, Q)
   6   R-LOCK(Tx3, X)
   7   W-LOCK(Tx1, Z)
```

```
  a) granted / blocked:   1 ____  2 ____  3 ____  4 ____  5 ____  6 ____  7 ____

  b) Request 5 waits for which transaction(s)?  ____________

  c) Is there a deadlock after request 7?   ( ) Yes   ( ) No

  d) Slide 51: locking belongs to the ____________ concurrency-control family,
     which "______ conflict anomalies"; the other family "deals with conflicts
     as they happen".
```

---

## Q16. Naive locking is not enough. (0.5 pts) · slides 52–57

Slide 55's schedule with values. Q = 80. Txn 1 adds 20 to the value it read; Txn 2 writes 500.

```
   Txn 1             Txn 2
  R-LOCK(Q)
  R(Q)
  UNLOCK(Q)
  W-LOCK(Q)  ⌛     W-LOCK(Q)
                    W(Q)          (writes 500)
                    UNLOCK(Q)
  W(Q)                            (writes value read + 20)
  UNLOCK(Q)         R-LOCK(Q)  ⌛
                    R(Q)
```

```
  a) Txn 1 reads Q = ______ and writes Q = ______.
     Txn 2 then reads Q = ______. Final Q = ______.

  b) The dependency graph is:  ( ) T1 → T2 only   ( ) T2 → T1 only   ( ) T1 ⇄ T2

  c) Which transactions break 2PL's "core invariant: never acquire a lock
     after a lock has been released"?   ( ) Txn 1   ( ) Txn 2   ( ) both   ( ) neither

  d) On slide 57's 2PL example, Txn 1 takes W-LOCK(Q) for both R(Q) and W(Q)
     and releases it only at the end. The resulting graph is  ______
     and the slide calls this a "______________________ Guarantee".
```

---

## Q17. Cascading aborts, strict and strong strict 2PL. (0.7 pts) · slides 58–60

Basic 2PL, exclusive locks only (as on slide 58). `⌛ → n` = blocked until step n.

```
  step  Txn 1        Txn 2            Txn 3            Txn 4         Txn 5
   1    W-LOCK(Q)
   2    W-LOCK(X)
   3    R(Q)
   4                 W-LOCK(Y)
   5                 W-LOCK(Q) ⌛→7
   6    W(Q)
   7    UNLOCK(Q)
   8                 W(Y)
   9                                  W-LOCK(Y) ⌛→10
  10                 UNLOCK(Y)
  11                 R(Q)
  12                                  W-LOCK(P)
  13                                  R(Y)
  14                                  W(P)
  15                                  UNLOCK(P)
  16                                                   W-LOCK(P)
  17                                                   R(P)
  18                                                                 W-LOCK(X) ⌛
  19    abort
```

```
  a) Every transaction above respects basic 2PL.   ( ) True   ( ) False

  b) Which transactions must also abort because Txn 1 aborts?  ______________
     Does Txn 5 have to abort?   ( ) Yes   ( ) No

  c) The same transactions run under Strong-Strict 2PL (all locks released only
     after commit/abort). How many transactions abort in total when Txn 1
     aborts?  ______

  d) Mark all statements that match slides 59–60.
     [ ]  SS2PL is also called Rigorous 2PL.
     [ ]  SS2PL "enforces conflict serializable schedules with no cascading
          aborts".
     [ ]  Strict 2PL is a weaker variant that considers only write locks.
     [ ]  SS2PL improves performance compared with basic 2PL.
     [ ]  SS2PL is used nowadays as the default 2PL protocol.
```

---

## Q18. 2PL deadlocks, wait-die and wound-wait. (0.7 pts) · slides 61–63

Slide 61's pattern with objects P and K:

```
  step   Txn 1          Txn 2
   1     W-LOCK(P)
   2                    R-LOCK(K)
   3     W-LOCK(K)
   4                    R-LOCK(P)
```

```
  a) With no priority scheme: wait-for edges after step 4: __________________
     Deadlock?   ( ) Yes   ( ) No

  b) Timestamps: Txn 1 = 4, Txn 2 = 9 (older = higher priority, slide 63).
     WAIT-DIE    step 3: Txn 1 ____________   step 4: Txn 2 ____________
     WOUND-WAIT  step 3: Txn 1 ____________   step 4: ____________________

  c) Timestamps: Txn 1 = 12, Txn 2 = 7.
     WAIT-DIE    step 3: Txn 1 ____________   step 4: Txn 2 ____________
     WOUND-WAIT  step 3: Txn 1 ____________   step 4: Txn 2 ____________

  d) In all four runs of (b) and (c), the transaction that is aborted is
     always the ( ) older   ( ) younger   one.

  e) Slide 62: conservative 2PL is "unrealistic since typically we do not know
     the exact ______________ of objects apriori".
```

---

## Q19. Detecting and breaking deadlocks. (0.5 pts) · slides 64–65

Wait-for graph (`Tx → Ty` = Tx waits for a lock held by Ty) and the locks each transaction holds:

```
                 Tx6
                  │
                  ▼
   Tx1 ────────► Tx4 ────────► Tx5
    │  ▲
    │   ╲
    ▼    ╲
   Tx2 ──► Tx3                   held:  Tx1 W(A), W(F)    Tx4 R(B), W(D)
                                        Tx2 R(B)          Tx5 W(E)
   edges: Tx1→Tx2  Tx1→Tx4              Tx3 W(C), R(G)    Tx6 (none)
          Tx2→Tx3  Tx3→Tx1
          Tx4→Tx5  Tx6→Tx4
```

```
  a) The cycle(s):  __________________________

  b) Valid victims:  ____________________

  c) With the slide's criterion "number of locks held" (fewest locks loses),
     the victim is ______. (Tx6 holds even fewer — why is it not chosen?)
     ______________________________________

  d) Slide 65: roll-backs can be done either ________ (restart from the
     conflicting query) or ________ (from the first query).
```

---

## Q20. Other concurrency-control mechanisms. (0.4 pts) · slides 51, 66

Mark all statements that match the slides.

```
[ ]  Concurrency-control mechanisms are protocols used by the transaction
     manager to enforce isolation for transactions.

[ ]  Optimistic concurrency control (aka optimistic locking) is more performant
     than 2PL when there is low expected contention.

[ ]  In optimistic CC, conflicts are detected in a validation phase at the
     start of the transaction.

[ ]  Under MVCC each transaction sees its own "snapshot" of the database.

[ ]  The slide's trade-off for MVCC: "no locking vs excessive version control
     and garbage collection".

[ ]  MVCC's snapshot isolation is the strongest option of isolation.
```

---

## Q21. Common anomalies in weaker isolation levels. (0.6 pts) · slides 46, 67

Name each schedule: **dirty read · non-repeatable read · lost update · phantom read · no anomaly**
(each used once).

```
  (i)  Txn 1        Txn 2          (ii) Txn 1                 Txn 2
       R(K)                             R(Accounts WHERE
                    R(K)                  Balance < 100)
                    W(K)                                      W(Insert into Accounts,
                    commit                                      Balance 40)
       W(K)                                                   commit
       commit                           R(Accounts WHERE
                                          Balance < 100)

  (iii) Txn 1       Txn 2          (iv) Txn 1       Txn 2
        R(K)                            R(K)
                    R(K)                W(K)
                    commit                          R(K)
        R(K)                                        W(K)
        commit                                      commit
                                        abort

  (v)  Txn 1        Txn 2
       R(K)
                    R(K)
                    W(K)
                    commit
       R(K)
       commit
```

```
  a)  (i) ____________  (ii) ____________  (iii) ____________
      (iv) ____________  (v) ____________

  b) Slide 67: "All anomalies are addressed using ________". Which anomaly
     "require[s] more sophisticated locks (predicate/index locks)"?  __________
```

---

## Answer sheet

```
  Q1  ______________________      Q12 a ________ b ___ c ___ d ______
  Q2  a ______ b ____ c ______    Q13 a ________ b ___ c ______ d ___
  Q3  a ____________ b __ c _____ Q14 a ___ b ______ c ___ d ______
  Q4  a ______ b ___ c ___ d ___  Q15 a ______________ b ___ c ___ d ___
  Q5  a ________ b ___ c ______   Q16 a ______ b ___ c ___ d ______
  Q6  a ________ b ____ c ___ d _ Q17 a ___ b ______ c ___ d ______
  Q7  a–f ___________ g ___       Q18 a ___ b ________ c ________ d ___ e ___
  Q8  a ______ b ______ c ______  Q19 a ______ b ______ c ______ d ______
      d ______ e ______           Q20 ______________________
  Q9  ______________________      Q21 a ____________________ b ________
  Q10 ______________________
  Q11 a ______ b ___ c ______
```

---

## Slide coverage

| Slides | Slide topic | Question(s) |
|---|---|---|
| 1 | title | — (skipped) |
| 2 | "Let's talk about systems" (three circles) | Q1 |
| 3 | DBMS architecture layers | Q1 |
| 4 | Buffer / Disk manager, volatile vs non-volatile | Q1, Q2 |
| 5 | "The concurrent power of databases", why DBMSs are trusted | Q1 |
| 6 | Transaction Manager in the architecture | Q1 |
| 7 | Scope of data (cell vs row vs page) | Q2 |
| 8–14 | Anatomy of a transaction (transfer X → Q, step by step) | Q2 |
| 15 | Concurrency is most often trivial (cores, T1/T2/T3) | Q3 |
| 16 | The issue: conflicting vs non-conflicting | Q3 |
| 17 | More challenging than it looks (Account 2) | Q4 |
| 18 | ACID, core 4 properties, Jim Gray | Q5 |
| 19 | Atomicity (crash after write(X)) | Q6 |
| 20 | Consistency (X + Q invariant) | Q6 |
| 21 | Isolation (serial vs concurrent with guarantees) | Q6 |
| 22 | Durability (write-ahead log, shadow paging) | Q6 |
| 23 | Transaction state diagram | Q7 |
| 24 | Schedules, Transfer 100 / 20 % of X | Q8 |
| 25 | Serial schedules, n! | Q8, Q10 |
| 26–28 | Concurrent schedules 3 and 4 with values | Q8 |
| 29 | Observations: equivalence, serialisable | Q9, Q10 |
| 30 | Testing for serialisability, k!, NP-complete | Q10 |
| 31 | Serializability in practice (conflict vs view) | Q10 |
| 32 | Conflicting operations — definition | Q11 |
| 33 | Conflicting operations — example | Q11 |
| 34 | Conflict equivalent schedules | Q11 |
| 35 | Conflict serializability by swapping | Q12 |
| 36–40 | Swap example to a serial schedule | Q12 |
| 41 | "Is the schedule conflict serializable? Nope!" | Q12 |
| 42 | Dependency graphs, the theorem | Q13 |
| 43–45 | Dependency graph example with a cycle | Q9, Q13 |
| 46 | Lost update anomaly | Q13, Q21 |
| 47 | Serializability order, topological sorting | Q13 |
| 48–49 | Blind writes and the equivalent serial schedule | Q14 |
| 50 | View serializability | Q10, Q14 |
| 51 | Concurrency-control mechanisms (pessimistic / optimistic) | Q15, Q20 |
| 52 | What is a lock | Q15, Q16 |
| 53 | Lock intuition | Q16 |
| 54 | Exclusive and shared locks, lock manager table | Q15 |
| 55 | Locks and conflicts (naive locking) | Q16 |
| 56 | Two-phase locking, core invariant | Q16, Q17 |
| 57 | 2PL example | Q16 |
| 58 | 2PL + cascading aborts | Q17 |
| 59–60 | Strong strict 2PL | Q7, Q17 |
| 61 | 2PL + deadlocks | Q18 |
| 62 | Preventing deadlocks: conservative 2PL | Q4, Q18 |
| 63 | Preventing deadlocks: wait-die, wound-wait | Q18 |
| 64 | Detecting deadlocks: wait-for graph | Q19 |
| 65 | Breaking deadlocks: victims, partial / complete rollback | Q19 |
| 66 | Optimistic CC and MVCC | Q20 |
| 67 | Common anomalies in weaker isolation levels | Q21 |
| 68–69 | summary, readings | — (skipped) |

The deck has no SQL isolation-level table and no application-code / JDBC slides. Those topics
are tested in graded quiz 4 (Q4, Q5), non-graded quiz 4 (Q11–Q14) and practice quiz 4 (Q20–Q24).

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — the DBMS around the transaction manager · slides 2–6
**Answer:** statements 1, 2, 3, 4.

```
  1 ✓  slide 5: "Concurrent Accessibility / scalability", "Consistent recovery
       from failures", "Isolation Guarantees".
  2 ✓  "~65k active players … using a single SQL Server (1.5TB RAM)".
  3 ✓  slide 4: Buffer Manager ─► Volatile ("Accessed Pages"),
       Disk Manager ─► Non-Volatile/Storage ("Persisted Pages").
  4 ✓  slide 6: Applications/Users ─► [Transaction Manager ⇅ Query Execution
       Engine ─► Buffer Manager ─► Disk Manager].
  5 ✗  normalisation is lecture 4 and is not on slide 5's list.
  6 ✗  slide 2 highlights "Data Systems: Database Management System Internals";
       SQL belongs to "Data Analytics".
```

### Q2 — scope and anatomy · slides 7–14
**Answer:** a) the Balance **cell** of account 113333, value **1800** · b) **page** ·
c) 1800/60 · 1800/60 · 1550/60 · 1550/60 · 1550/60 · 1550/310 · d) steps **2 and 5**.

```
  step          volatile                non-volatile
  1 read(X)     X = 1800                X = 1800, Q = 60
  2 X:=X-250    X = 1550                X = 1800, Q = 60   (nothing written yet)
  3 write(X)                            X = 1550, Q = 60
  4 read(Q)     Q = 60                  X = 1550, Q = 60
  5 Q:=Q+250    Q = 310                 X = 1550, Q = 60
  6 write(Q)                            X = 1550, Q = 310
```

Slide 7: "The scope at which people model/explain transactions is at a relational table **cell**
level", so X is one Balance cell, not the row. Slide 7's row-scope sentence ("Then Q.Balance = 1000
and X.Balance=100") swaps the two values relative to its own table, where X marks the 1000 row.
Go by the table. The steps between the reads and writes are pure computation, so they change only
the volatile copy. Steps 3 to 5 are exactly the window that slide 19's crash exploits.

### Q3 — concurrency is most often trivial · slides 15–16
**Answer:** a) **37 500 · 124 400 · 74 100** · b) **6** · c) i N · ii C · iii N · iv C · v C.

```
  50 000 − 12 500 = 37 500     120 000 + 4 400 = 124 400     75 000 − 900 = 74 100
  Each transaction touches a different account, so all 3! = 6 orders give the same
  result. Slide 15: "Concurrent Execution Above is Equivalent to the following
  Sequential Execution".

  Slide 16's test: same data AND at least one write.
    i)   A vs B, no overlap                         N  (slide's left example)
    ii)  both touch B, both write it                C  (slide's right example)
    iii) both touch C, only reads                   N
    iv)  same D, T1 writes                          C
    v)   both touch A, both write it                C
```

Slide 16: "Concurrency Control mechanisms are only required for the small percentage of concurrent
transactions that conflict".

### Q4 — more challenging than it looks · slides 17, 62
**Answer:** a) T1;T2: **170, 120** · T2;T1: **120, 120** · b) **only T1 then T2** · c) the
predicate option · d) **conservative 2PL**.

```
  T1 then T2:  acc 2: 60 < 100 ⇒ 85, then ×2 = 170       acc 4: 95 ⇒ 120
  T2 then T1:  acc 2: 60 ×2 = 120, 120 < 100 false ⇒ 120   acc 4: 95 ⇒ 120
```

In T2-first order T1's WHERE clause no longer selects Account 2, so the two transactions touch
different rows. Whether they conflict depends on data values, which is the slide's point: "T1 and
T2 may access the same object (Account 2) but the DBMS cannot know before executing the
transactions". Slide 62 reuses this ("see again example in slide 17"). Conservative 2PL needs the
read/write set before the transaction starts, and "SQL queries operate on predicate logic".

### Q5 — ACID wording · slide 18
**Answer:** a) Atomicity C · Durability D · Isolation A · Consistency B · b) **Atomicity,
Durability, Isolation, Consistency** · c) **Jim Gray**, "No need to write **concurrent** code".

Slide 18 lists the properties as A, D, I, C. Only the acronym has the order A, C, I, D. The quotes
are word for word: "all or none", "all updates are persisted", "single-transaction view", "no
inconsistent states".

### Q6 — ACID on the transfer · slides 19–22
**Answer:** a) NOT OK **1100 / 300 / 1400** · OK **1500 / 300 / 1800** · b) **1800**; after commit
**1100 / 700** · c) **Serial Execution**, **Concurrent Execution with Isolation Guarantees**,
"**Used in practice**" · d) **write-ahead log**, **shadow paging**; write(X, **1100**),
write(Q, **700**); actual page **X = 1500, Q = 300**.

```
  crash after write(X):  X = 1500 − 400 = 1100 already written, Q still 300
                         sum 1400 ⇒ "lost" 400 sek                 NOT OK
  all-or-none rolls back to X = 1500, Q = 300, sum 1800              OK
  commit: X = 1100, Q = 700, sum 1800 ⇒ invariant X + Q = 1800 holds
```

Slide 19: "In both cases the sum of the two accounts is" the same. Slide 22: "Database Systems
ensure durability by pre-committing state or updates (write ahead log) on non-volatile storage
-before saying 'done', in a recoverable manner." With shadow paging the uncommitted copy holds
1100/700 while the actual page keeps the old 1500/300 until commit.

### Q7 — transaction state diagram · slides 23, 60
**Answer:** a F · b T · c T · d T · e F · f T · g **5** states, **5** solid arrows.

```
                 all statements           changes
                 executed    ┌─────────┐  persisted  ┌───────────┐
       ┌────────┐ ─────────► │partially│ ──────────► │ committed │
       │ active │            │committed│             └───────────┘
       └────────┘            └─────────┘
        │   ▲                     │ violation/crash
        │   ┊ violation/crash     ▼
        │   ┊ ─────────────► ┌────────┐ changes      ┌─────────┐
        │   ┊                │ failed │ rolled-back  │ aborted │ ┄┄► ✗ option 2: give up
        │   ┊                └────────┘ ───────────► └─────────┘
        │   └┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┄┘
        │         option 1: start a new transaction (dashed, from ABORTED)
```

Solid arrows: active→partially committed, active→failed, partially committed→committed, partially
committed→failed, failed→aborted. (e) is false because the dashed "option 1" arrow starts at
**aborted**, not failed. Option 1 starts a *new* transaction; the old one does not come back to
life. (a) is false: every transaction passes through "partially committed", where a violation or
crash can still send it to failed.

### Q8 — schedules 1–4 with new amounts · slides 24–28
**Answer:** a) **1000, 250, 600**; final **750 / 850 / 1600** · b) **1200, 300**; writes **1000**;
final **1000 / 700 / 1700** · c) S1 **750 / 850**, S2 **700 / 900** · d) Schedule 3 ≡ **Schedule 1**;
Schedule 4 **not serialisable** · e) **n!**, **120**.

```
  SCHEDULE 3                               SCHEDULE 4
  1  T1 read X = 1200                      1  T1 read X = 1200
  3  T1 write X = 1000                     3  T2 read X = 1200   diff = 0.25·1200 = 300
  4  T2 read X = 1000  diff = 250          6  T2 write X = 900
  7  T2 write X = 750                      7  T2 read Q = 400
  8  T1 read Q = 400                       8  T1 write X = 1000  ◄ overwrites T2's 900
 10  T1 write Q = 600                      9  T1 read Q = 400
 12  T2 read Q = 600                      11  T1 write Q = 600
 14  T2 write Q = 850                     14  T2 write Q = 400 + 300 = 700  ◄ overwrites 600
     X + Q = 750 + 850 = 1600 ✓               X + Q = 1000 + 700 = 1700 ✗ (+100 created)

  SERIAL 1 (T1 first): 1000/600, diff = 250 ⇒ 750/850
  SERIAL 2 (T2 first): diff = 300 ⇒ 900/700, then T1 ⇒ 700/900
```

Schedule 3 reads the same values as Schedule 1, so it is equivalent to it. This matches slide 27's
"X+Q = 720+380 = 1100" on both sides. Schedule 4 matches neither serial result: "no equivalent
serial schedule, consistency is violated". Slide 28's Balance box shows Q = 380, but its own red
annotations (write(Q) = 300, "X+Q = 900+300 = 1200") are the correct values for the slide's
amounts. The 380 is left over from slide 27.

### Q9 — same sum, still wrong · slides 29, 42–45
**Answer:** statements 1, 2, 4, 5.

```
  1 T2 read X = 1200, diff = 300      8 T1 read Q = 400
  4 T2 write X = 900                 10 T1 write Q = 600
  5 T1 read X = 900                  12 T2 read Q = 600
  7 T1 write X = 700                 14 T2 write Q = 600 + 300 = 900
  final 700 / 900  (= serial Schedule 2), X + Q = 1600

  edges:  X: w2(X)@4 before r1(X)@5, w1(X)@7   ⇒  T2 → T1
          Q: r1(Q)@8, w1(Q)@10 before r2(Q)@12  ⇒  T1 → T2      ⇒ CYCLE
```

Statement 3 is the trap. Slide 29 defines equivalence through the reads: "respective read and
therefore, write operations have the same values". Here Txn 2 reads Q = 600, but in serial
Schedule 2 it reads 400, and in Schedule 1 Txn 2 reads X = 1000, not 1200. So no serial schedule
is equivalent. The final state matches only because both transactions add to Q, and addition
commutes. The cycle confirms the schedule is not conflict serializable (slide 45: "the two
transactions co-depend").

### Q10 — testing for serialisability · slides 25, 29–31, 50
**Answer:** statements 1, 2, 4, 6.

```
  1 ✓  5! = 120                       (slide 30: "k transactions -> k! serial schedules")
  2 ✓  "NP-complete problem"
  3 ✗  slide 31: view serializability "allows more concurrency but no DBMS supports it"
  4 ✓  slide 50: "Conflict serializable schedules are also view serializable"
  5 ✗  slide 29: "Two equivalent schedules lead to the same database instance"
  6 ✓  slide 25's bullets
  7 ✗  blind-write schedules are serialisable (view) but not conflict serializable
         serial ⊂ conflict serializable ⊂ view serializable ⊂ all
```

### Q11 — conflicting operations · slides 32–34
**Answer:** a) **r1(X)/w2(X)** and **w1(Q)/r2(Q)** · b) **No**, fails condition **3** (at least one
write) · c) A **Txn1→Txn2** · B **Txn2→Txn1** · C **none**.

```
  Txn1 r(Q) r(X) w(Q)        Txn2 w(X) r(Q) w(Y)
  X: r1(X) vs w2(X)  ✓ conflict
  Q: r1(Q) vs r2(Q)  ✗ both reads
     w1(Q) vs r2(Q)  ✓ conflict
  Y: only Txn2       ✗

                 r1(X)/w2(X)      w1(Q)/r2(Q)       ⇒
  A              r1 first         w1 first          T1→T2 both ⇒ ≡ Txn1;Txn2
  B              w2 first         r2 first          T2→T1 both ⇒ ≡ Txn2;Txn1
  C              r1 first         r2 first          mixed      ⇒ cycle, none
```

Slide 34: conflict equivalent iff the schedules have the same operations and "their conflicting
operations match and have the same order". Each schedule keeps every transaction's own order,
so only the order of the two conflicting pairs matters.

### Q12 — swapping · slides 35–41
**Answer:** a) swap **R(X)** of Txn **2** with **R(Y)** of Txn **1** · b) **6** · c) **No**, **3** ·
d) **No**; **R(Q) of Txn 2 / W(Q) of Txn 1** (and towards Txn 2 ; Txn 1, R(Q) of Txn 1 /
W(Q) of Txn 2 blocks it the other way).

```
  S:  R1(Q) W1(Q) R2(Q) W2(Q) R2(X) R1(Y) W1(Y) W2(X)
  Txn 1's R(Y), W(Y) must move above R2(Q), W2(Q), R2(X):  2 × 3 = 6 swaps,
  each between different objects ⇒ all legal.
  First adjacent (Txn2, Txn1) pair: R2(X) R1(Y).
  Result: R1(Q) W1(Q) R1(Y) W1(Y) R2(Q) W2(Q) R2(X) W2(X)   (slide 40: "Serial Schedule!")

  Towards Txn2;Txn1 the pairs W1(Q)/R2(Q), W1(Q)/W2(Q), R1(Q)/W2(Q) would have to
  flip. All three conflict ⇒ impossible.

  S':  R1(Q) R2(Q) W1(Q) W2(Q) …
       R2(Q) before W1(Q)  ⇒ T2 → T1
       R1(Q) before W2(Q)  ⇒ T1 → T2      ⇒ cycle, "Nope!" (slide 41)
```

### Q13 — dependency graphs · slides 42–47
**Answer:** a) "G_S contains **no cycle**" · b) **before** · c) **570** (serial **600**),
**Txn 2's** +30 is lost; edges **T1 → T2** and **T2 → T1** · d) **3**: T1 T2 T3 T4 · T1 T3 T2 T4 ·
T1 T3 T4 T2.

```
  c)  T1 reads 500, T2 reads 500, T2 writes 530, T1 writes 500 + 70 = 570
      serial: 500 + 30 + 70 = 600   ⇒ 30 missing = Txn 2's update
      r1(Q) before w2(Q) ⇒ T1 → T2 ;  r2(Q)/w2(Q) before w1(Q) ⇒ T2 → T1  ⇒ cycle
      slide 46: "Txn2 writes on Q but the update is lost"

  d)  T1 must come first; T4 after T3; T2 is free after T1.
      T1 ─► {T2, T3 ─► T4}  ⇒  T2 can go in 3 places
```

Slide 47's own graph also has T2 → T4, which leaves only 2 orders. Without that edge there are 3.

### Q14 — blind writes · slides 48–50
**Answer:** a) **Txn 2's and Txn 3's** write(Q) · b) **T1 → T2, T2 → T1, T1 → T3, T2 → T3**; **No** ·
c) **Txn 1, Txn 2, Txn 3** · d) **conflict**, **view**.

```
  r1(Q) w2(Q) w1(Q) w3(Q)
  r1 < w2 ⇒ T1→T2    w2 < w1 ⇒ T2→T1    r1,w1 < w3 ⇒ T1→T3    w2 < w3 ⇒ T2→T3
  T1 ⇄ T2 ⇒ not conflict serializable

  view check: Txn 1 reads the initial Q; Txn 3 writes the final Q.
  serial Txn1, Txn2, Txn3: Txn1 reads initial ✓, Txn3 last ✓  ⇒ same state
```

Txn 1's write is not blind, because Txn 1 reads Q first. Txn 2 and Txn 3 write Q without reading
it (slide 48: "These are called blind writes"). As on slide 49, a serial schedule with an
equivalent state exists, so the schedule is view serializable but not conflict serializable.

### Q15 — the lock manager · slides 51–54
**Answer:** a) 1 granted · 2 granted · 3 granted · 4 granted · 5 **blocked** · 6 **blocked** ·
7 granted · b) **Tx1 and Tx3** · c) **No** · d) **pessimistic**, "**Prevent** conflict anomalies".

```
  1 R(Tx3,Q)  Q free                         granted   Q: R{Tx3}
  2 W(Tx1,X)  X free                         granted   X: W{Tx1}
  3 R(Tx1,Q)  Q: R{Tx3}, R/R ✓               granted   Q: R{Tx3,Tx1}
  4 R(Tx2,Y)  Y free                         granted
  5 W(Tx2,Q)  Q: R{Tx3,Tx1}, R/W ⊖           BLOCKED   Tx2 → Tx1, Tx2 → Tx3
  6 R(Tx3,X)  X: W{Tx1}, W/R ⊖               BLOCKED   Tx3 → Tx1
  7 W(Tx1,Z)  Z free                         granted

  Tx1 waits for nobody (sink) ⇒ no cycle ⇒ no deadlock.
```

A single write request on a shared object waits for every reader, so request 5 produces two edges.

### Q16 — naive locking · slides 52–57
**Answer:** a) reads **80**, writes **100**; Txn 2 reads **100**; final **100** · b) **T1 ⇄ T2** ·
c) **both** · d) **T1 → T2**, "**Conflict Serializability** Guarantee".

```
  T1 R(Q) = 80 ; T2 W(Q) = 500 ; T1 W(Q) = 80 + 20 = 100 ; T2 R(Q) = 100
  serial T1,T2: T2 reads 500, final 500      serial T2,T1: T2 reads 500, final 520
  ⇒ (reads 100, final 100) matches neither.

  r1(Q) before w2(Q) ⇒ T1→T2 ;  w2(Q) before w1(Q) ⇒ T2→T1   (slide 55's "conflict" cycle)

  2PL check:
    Txn 1: UNLOCK(Q) … then W-LOCK(Q)   ⇒ acquires after releasing ✗
    Txn 2: UNLOCK(Q) … then R-LOCK(Q)   ⇒ acquires after releasing ✗
```

Slide 55: "Naive locking is not enough. We need a protocol that guarantees conflict-serializability."
Slide 56's invariant: "never acquire a lock after a lock has been released." Slide 57 fixes this by
taking W-LOCK(Q) once for both operations, which leaves a single edge T1 → T2.

### Q17 — cascading aborts and SS2PL · slides 58–60
**Answer:** a) **True** · b) **Txn 2, Txn 3, Txn 4**; Txn 5 **No** · c) **1** · d) statements
**1, 2, 3, 5**.

```
  2PL per transaction: no one acquires after its first UNLOCK.
    Txn 1: locks 1–2, unlock 7            Txn 2: locks 4–5(7), unlock 10
    Txn 3: locks 9(10), 12, unlock 15     Txn 4, Txn 5: never unlock      ✓ all 2PL

  reads-from chain:
    11  Txn 2 R(Q)  reads Q written by Txn 1 (step 6)     ⇒ Txn 2 aborts
    13  Txn 3 R(Y)  reads Y written by Txn 2 (step 8)     ⇒ Txn 3 aborts
    17  Txn 4 R(P)  reads P written by Txn 3 (step 14)    ⇒ Txn 4 aborts
    Txn 5 only waited for X; it read nothing dirty          ⇒ survives
```

Under SS2PL, Txn 1 keeps Q until its abort at step 19, so Txn 2 is still blocked at step 5 and
never writes Y. Txn 3 then blocks on Y (Txn 2 holds it). Txn 4 takes P, which is still free, and
reads the original value. Nobody has read uncommitted data, so only Txn 1 aborts. Statement 4 is
false: slide 59 says SS2PL "makes 2PL stricter and limits performance". Slide 60 adds that commit
is the point after which a transaction "Cannot RollBack/abort anymore".

### Q18 — deadlocks, wait-die, wound-wait · slides 61–63
**Answer:** a) **Txn 1 → Txn 2** (K) and **Txn 2 → Txn 1** (P); **Yes** ·
b) wait-die: Txn 1 **waits**, Txn 2 **aborts (dies)** · wound-wait: Txn 1 **wounds Txn 2** (Txn 2
aborts, Txn 1 takes K), step 4 **never issued** · c) wait-die: Txn 1 **aborts (dies)**, Txn 2
**granted** · wound-wait: Txn 1 **waits**, Txn 2 **wounds Txn 1** · d) **younger** ·
e) "**read/write set**".

```
  (b) TS 4 < 9 ⇒ Txn 1 older
      WAIT-DIE  : 3  Txn 1 (older) requests K held by Txn 2 ⇒ WAIT
                  4  Txn 2 (younger) requests P held by Txn 1 ⇒ DIE ⇒ Txn 1 gets K
      WOUND-WAIT: 3  Txn 1 (older) ⇒ Txn 2 aborts, Txn 1 steals K
                  4  Txn 2 is already aborted
  (c) TS 7 < 12 ⇒ Txn 2 older
      WAIT-DIE  : 3  Txn 1 (younger) ⇒ DIE, releases P
                  4  Txn 2 R-LOCK(P), P is free ⇒ granted
      WOUND-WAIT: 3  Txn 1 (younger) ⇒ WAIT
                  4  Txn 2 (older) requests P held by Txn 1 ⇒ Txn 1 aborts
```

Slide 63: "Wait-Die: High priority requesters wait, lower priority requesters abort.
Wound-Wait: High priority requesters make holder abort and steal the lock, Lower priority
requesters wait." Older timestamp = higher priority, so the younger transaction always loses.
Slide 61's annotation says Txn 1 waits "for Y lock" although the request is W-LOCK(X); the
object is X.

### Q19 — detecting and breaking deadlocks · slides 64–65
**Answer:** a) **Tx1 → Tx2 → Tx3 → Tx1** · b) **Tx1, Tx2, Tx3** · c) **Tx2** (1 lock); Tx6 is **not
on the cycle**, so aborting it breaks nothing · d) **partially**, **completely**.

```
  Tx5 waits for nobody ⇒ sink; Tx4 → Tx5 and Tx6 → Tx4 lead into it ⇒ not on a cycle.
  Only cycle: Tx1 → Tx2 → Tx3 → Tx1.
  locks held on the cycle: Tx1 = 2, Tx2 = 1, Tx3 = 2 ⇒ fewest = Tx2
```

Slide 65: "A deadlock is broken by breaking the…cycle", by "selecting a victim transaction and
aborting/rolling it back", chosen by "number of locks held, age, commands executed, time spent,
previous restarts". A victim has to be on the cycle.

### Q20 — other CC mechanisms · slides 51, 66
**Answer:** statements 1, 2, 4, 5.

```
  1 ✓  slide 51, word for word
  2 ✓  slide 66: "More performant than 2PL when there is low expected contention"
  3 ✗  "Conflicts are detected in a validation phase at the END of the transaction"
  4 ✓  "Each transaction sees its own 'snapshot' of the database"
  5 ✓  "no locking vs excessive version control and garbage collection"
  6 ✗  "snapshot isolation, a strong (but not the strongest) option of isolation"
```

### Q21 — common anomalies · slides 46, 67
**Answer:** a) (i) **lost update** · (ii) **phantom read** · (iii) **no anomaly** · (iv) **dirty
read** · (v) **non-repeatable read** · b) **SS2PL**; **phantom reads**.

```
  (i)   R1 R2 W2 c2 W1      both read before either writes ⇒ Txn 2's write lost
  (ii)  same predicate read twice, an INSERT in between      ⇒ new row appears
  (iii) Txn 2 only reads K ⇒ R/R never conflicts            ⇒ nothing
  (iv)  Txn 2 reads Txn 1's uncommitted W(K), Txn 1 aborts  ⇒ dirty read
  (v)   Txn 1 reads K twice, Txn 2 commits a write between   ⇒ different value
```

Slide 67: "All anomalies are addressed using SS2PL. Phantom Reads require more sophisticated locks
(predicate/index locks)". Cell locks cannot lock a row that does not exist yet.

</details>

---

## What this lecture wants you to remember

```
  1.  Transactions are explained at CELL scope; a real DBMS tracks changes per PAGE.
  2.  Slide 18's quotes: A "all or none", D "all updates are persisted",
      I "single-transaction view", C "no inconsistent states".
  3.  A crash between write(X) and write(Q) is an ATOMICITY problem; WAL / shadow
      paging give DURABILITY.
  4.  active → partially committed → committed; failures go to failed → aborted,
      then start a NEW transaction or give up. No way back after commit.
  5.  n transactions ⇒ n! serial schedules; a preserved sum does NOT prove
      serialisability — compare the values each read sees.
  6.  Conflict = different transactions, same object, at least one write.
  7.  S is conflict serializable iff G_S contains no cycle; topological sort
      gives the serial orders.
  8.  Blind writes: view serializable but not conflict serializable; DBMSs
      only implement conflict serializability.
  9.  2PL: never acquire after a release. Basic 2PL still allows cascading
      aborts; SS2PL (rigorous) holds all locks to commit/abort and is the default.
 10.  2PL can deadlock. Prevent: conservative 2PL (needs the read/write set) or
      wait-die / wound-wait (the younger one aborts). Detect: cycle in the
      wait-for graph, victim ON the cycle.
 11.  OCC validates at the END, wins at low contention; MVCC gives snapshot
      isolation — strong, but not the strongest.
 12.  SS2PL addresses dirty reads, non-repeatable reads and lost updates;
      phantoms need predicate/index locks.
```
