# Practice Quiz 4 — Transactions, Serializability, Locking, Deadlocks & Isolation

**25 questions · 12.8 points.** New questions written from lecture 6 (Database Transactions),
both textbooks (E&N Ch 20–22, SKS Ch 17–19) and the existing quiz 4 solutions. Not a copy of
any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Schedules are drawn with time going **down** and one column per transaction, as in the lecture.
`R(X)` / `W(X)` = read / write of item X · `S(X)` / `X(X)` = shared / exclusive lock request on X ·
`c` = commit · `a` = abort. Unless stated otherwise, a blocked transaction issues no further
requests until it is unblocked, and nothing is unlocked inside the shown window.

---

## Q1. Match each ACID property with its promise and with the DBMS component that provides it. (0.4 pts)

```
  Promises
    p) Either every command of the transfer is executed or none is, even if the
       system crashes right after write(X).
    q) If the database satisfies its rules (PK/FK, X + Q = 1100) before the
       transaction, it satisfies them after it.
    r) Each transaction gets a single-transaction view: it behaves as if no other
       transaction were running.
    s) Once the transaction has committed, its updates survive a later crash.

  Components (may be used more than once)
    RS) recovery subsystem (log, undo/redo, write-ahead logging)
    CC) concurrency-control subsystem (locks, timestamps, MVCC)
    PI) the transaction programmer + the DBMS integrity-constraint checker

  Atomicity    ─►  promise ____   component ____
  Consistency  ─►  promise ____   component ____
  Isolation    ─►  promise ____   component ____
  Durability   ─►  promise ____   component ____
```

---

## Q2. Mark all statements that are **incorrect**. (0.6 pts)

```
[ ]  Isolation guarantees that if the DBMS crashes after write(X) but before
     write(Q), the half-finished transfer is rolled back.

[ ]  Strong strict 2PL (rigorous 2PL) makes committed updates survive a power
     failure.

[ ]  Forcing the write-ahead log to non-volatile storage before reporting
     "commit done" is a mechanism for Durability.

[ ]  Executing all transactions serially satisfies Isolation.

[ ]  Consistency is enforced entirely by the DBMS, whatever the transaction
     program does, as long as the transaction commits.

[ ]  Atomicity is implemented by the recovery subsystem, using the undo
     information in the log.

[ ]  Concurrency-control mechanisms are only required for the (usually small)
     share of concurrent transactions that conflict.
```

---

## Q3. Transaction state diagram. (0.4 pts)

```
                   all statements                 changes
                   executed        ┌──────────┐   persisted   ┌──────────┐
       ┌──────────┐ ─────────────► │    ②     │ ────────────► │    ③     │
       │    ①     │                └──────────┘               └──────────┘
       └──────────┘                     │ violation / crash
            │ violation / crash         ▼
            └─────────────────────► ┌──────────┐  changes     ┌──────────┐
                                    │    ④     │  rolled back │    ⑤     │ ─► start a new
                                    └──────────┘ ───────────► └──────────┘    transaction
                                                                              or give up
```

```
  a) Name the states:   ① ____________   ② ____________   ③ ____________
                        ④ ____________   ⑤ ____________

  b) T has executed its last statement. While its log records are being forced
     to disk, a deferred constraint check fails. Write the sequence of states T
     passes through:  ______________________________________________

  c) A transaction in state ② is guaranteed to reach state ③.
     ( ) True    ( ) False
```

---

## Q4. Serial vs serializable — compute the result. (0.4 pts)

Initially **X = 2000, Q = 500**. T1 transfers 200 from X to Q. T2 transfers 20 % of X to Q.

```
  ┌──────┬─────────────────┬─────────────────┐
  │ Time │ T1              │ T2              │
  ├──────┼─────────────────┼─────────────────┤
  │  1   │ read(X)         │                 │
  │  2   │ X := X − 200    │                 │
  │  3   │                 │ read(X)         │
  │  4   │                 │ d := 0.2 · X    │
  │  5   │                 │ X := X − d      │
  │  6   │                 │ write(X)        │
  │  7   │                 │ read(Q)         │
  │  8   │ write(X)        │                 │
  │  9   │ read(Q)         │                 │
  │ 10   │ Q := Q + 200    │                 │
  │ 11   │ write(Q)        │                 │
  │ 12   │                 │ Q := Q + d      │
  │ 13   │                 │ write(Q)        │
  │ 14   │ commit          │                 │
  │ 15   │                 │ commit          │
  └──────┴─────────────────┴─────────────────┘
```

```
  a) Final values after this schedule:   X = ______   Q = ______   X + Q = ______

  b) Final values of the serial schedule T1, T2:   X = ______   Q = ______

  c) Final values of the serial schedule T2, T1:   X = ______   Q = ______

  d) Is the schedule above serializable?   ( ) Yes   ( ) No

  e) How many different serial schedules exist for 4 transactions?   ______
```

---

## Q5. Name the anomaly in each schedule. (0.6 pts)

Each label is used exactly once:
**dirty read · non-repeatable read · phantom read · lost update · dirty write · write skew · no anomaly**

```
  S1  (A = 50)                       S2  (B = 200)
  ┌────┬───────────┬───────────┐     ┌────┬───────────┬───────────┐
  │ t  │ T1        │ T2        │     │ t  │ T1        │ T2        │
  ├────┼───────────┼───────────┤     ├────┼───────────┼───────────┤
  │ 1  │ R(A)=50   │           │     │ 1  │ W(B)=0    │           │
  │ 2  │           │ R(A)=50   │     │ 2  │           │ R(B)=0    │
  │ 3  │           │ W(A)=80   │     │ 3  │           │ commit    │
  │ 4  │           │ commit    │     │ 4  │ abort     │           │
  │ 5  │ W(A)=40   │           │     └────┴───────────┴───────────┘
  │ 6  │ commit    │           │
  └────┴───────────┴───────────┘

  S3                                                      S4  (C = 10)
  ┌────┬──────────────────────────┬─────────────────┐     ┌────┬───────────┬───────────┐
  │ t  │ T1                       │ T2              │     │ t  │ T1        │ T2        │
  ├────┼──────────────────────────┼─────────────────┤     ├────┼───────────┼───────────┤
  │ 1  │ SELECT COUNT(*) FROM     │                 │     │ 1  │ R(C)=10   │           │
  │    │ booking WHERE room=7 → 2 │                 │     │ 2  │           │ W(C)=15   │
  │ 2  │                          │ INSERT booking  │     │ 3  │           │ commit    │
  │    │                          │ (room 7)        │     │ 4  │ R(C)=15   │           │
  │ 3  │                          │ commit          │     │ 5  │ commit    │           │
  │ 4  │ same SELECT → 3          │                 │     └────┴───────────┴───────────┘
  │ 5  │ commit                   │                 │
  └────┴──────────────────────────┴─────────────────┘

  S5  (D = 5)                        S6  (snapshot isolation; rule: at least one
  ┌────┬───────────┬───────────┐          doctor on call, A = 1, B = 1)
  │ t  │ T1        │ T2        │     ┌────┬───────────┬───────────┐
  ├────┼───────────┼───────────┤     │ t  │ T1        │ T2        │
  │ 1  │ W(D)=1    │           │     ├────┼───────────┼───────────┤
  │ 2  │           │ W(D)=2    │     │ 1  │ R(A)=1    │           │
  │ 3  │ abort     │           │     │ 2  │ R(B)=1    │           │
  │ 4  │           │ commit    │     │ 3  │           │ R(A)=1    │
  └────┴───────────┴───────────┘     │ 4  │           │ R(B)=1    │
                                     │ 5  │ W(A)=0    │           │
  S7                                 │ 6  │           │ W(B)=0    │
  ┌────┬───────────┬───────────┐     │ 7  │ commit    │           │
  │ t  │ T1        │ T2        │     │ 8  │           │ commit    │
  ├────┼───────────┼───────────┤     └────┴───────────┴───────────┘
  │ 1  │ R(E)      │           │
  │ 2  │           │ R(E)      │
  │ 3  │ W(F)      │           │
  │ 4  │ commit    │           │
  │ 5  │           │ commit    │
  └────┴───────────┴───────────┘

  S1 ____________   S2 ____________   S3 ____________   S4 ____________
  S5 ____________   S6 ____________   S7 ____________
```

---

## Q6. Conflicting operations. (0.3 pts)

```
  ┌──────┬──────┬──────┬──────┐
  │ Time │ T1   │ T2   │ T3   │
  ├──────┼──────┼──────┼──────┤
  │  1   │ R(A) │      │      │
  │  2   │      │ R(B) │      │
  │  3   │      │ W(A) │      │
  │  4   │      │      │ R(A) │
  │  5   │ W(B) │      │      │
  │  6   │      │      │ R(B) │
  │  7   │      │      │ W(C) │
  │  8   │      │ R(C) │      │
  └──────┴──────┴──────┴──────┘
```

Mark all pairs that are **conflicting operations**.

```
[ ]  R(A) at 1  and  W(A) at 3
[ ]  R(A) at 1  and  R(A) at 4
[ ]  R(B) at 2  and  W(B) at 5
[ ]  W(A) at 3  and  R(C) at 8
[ ]  W(B) at 5  and  W(C) at 7
[ ]  W(C) at 7  and  R(C) at 8
[ ]  R(B) at 2  and  R(B) at 6

  Total number of conflicting pairs in the whole schedule:  ______
```

---

## Q7. Build the precedence graph — schedule P. (0.6 pts)

```
  ┌──────┬──────┬──────┬──────┐
  │ Time │ T1   │ T2   │ T3   │
  ├──────┼──────┼──────┼──────┤
  │  1   │      │      │ R(A) │
  │  2   │ R(B) │      │      │
  │  3   │      │      │ W(A) │
  │  4   │      │ R(B) │      │
  │  5   │ R(A) │      │      │
  │  6   │      │ W(B) │      │
  │  7   │      │      │ R(C) │
  │  8   │      │ R(A) │      │
  │  9   │ W(C) │      │      │
  │ 10   │      │ W(C) │      │
  └──────┴──────┴──────┴──────┘
```

```
  a) List every edge with its item label(s)  (format  Tx ─item─► Ty):
     ______________________________________________________________

  b) Does the graph contain a cycle?   ( ) Yes   ( ) No

  c) Give every equivalent serial order:  ______________________________
```

---

## Q8. Build the precedence graph — schedule Q. (0.5 pts)

```
  ┌──────┬──────┬──────┬──────┐
  │ Time │ T1   │ T2   │ T3   │
  ├──────┼──────┼──────┼──────┤
  │  1   │ R(X) │      │      │
  │  2   │      │ R(Y) │      │
  │  3   │      │      │ R(Z) │
  │  4   │      │ W(X) │      │
  │  5   │      │      │ W(Y) │
  │  6   │ W(Z) │      │      │
  │  7   │ R(Y) │      │      │
  └──────┴──────┴──────┴──────┘
```

Mark all correct statements.

```
[ ]  No pair of transactions has edges in both directions.

[ ]  Since no two transactions depend on each other mutually, the schedule is
     conflict serializable.

[ ]  The graph contains the cycle T1 → T2 → T3 → T1.

[ ]  R(Y) at 2 and R(Y) at 7 give the edge T2 → T1.

[ ]  T1, T2, T3 is an equivalent serial order.

[ ]  The schedule is not view serializable either.

  Edges:  ______________________________________________________
```

---

## Q9. View serializability and blind writes. (0.4 pts)

```
  ┌──────┬──────┬──────┬──────┐
  │ Time │ T1   │ T2   │ T3   │
  ├──────┼──────┼──────┼──────┤
  │  1   │ R(K) │      │      │
  │  2   │      │ R(P) │      │
  │  3   │ W(P) │      │      │
  │  4   │      │ W(P) │      │
  │  5   │      │      │ W(P) │
  │  6   │      │      │ W(K) │
  │      │  c   │  c   │  c   │
  └──────┴──────┴──────┴──────┘
```

```
  a) Which writes are blind writes?  ____________________________

  b) Is the schedule conflict serializable?   ( ) Yes   ( ) No

  c) Pick the serial schedule it is VIEW equivalent to:
     ( ) T1, T2, T3
     ( ) T2, T1, T3
     ( ) T2, T3, T1
     ( ) T3, T2, T1
     ( ) none — it is not view serializable

  d) Would a DBMS that enforces conflict serializability accept this schedule
     as it stands?   ( ) Yes   ( ) No
```

---

## Q10. Recoverable, cascadeless, strict — and serializable? (0.6 pts)

```
  S1:  w1(X)  r2(X)  c2  c1
  S2:  w1(X)  r2(X)  c1  c2
  S3:  w1(X)  w2(X)  c2  c1
  S4:  w1(X)  c1  r2(X)  w2(X)  c2
  S5:  r1(X)  r2(X)  w1(X)  c1  w2(X)  c2
```

Fill in **Y** or **N**.

```
  ┌──────────┬─────────────┬──────────────────┬────────┬───────────────────────┐
  │ Schedule │ Recoverable │ Cascadeless (ACA)│ Strict │ Conflict serializable │
  ├──────────┼─────────────┼──────────────────┼────────┼───────────────────────┤
  │   S1     │             │                  │        │                       │
  │   S2     │             │                  │        │                       │
  │   S3     │             │                  │        │                       │
  │   S4     │             │                  │        │                       │
  │   S5     │             │                  │        │                       │
  └──────────┴─────────────┴──────────────────┴────────┴───────────────────────┘
```

---

## Q11. Acquired or blocked? (0.5 pts)

Shared/exclusive locking; no lock is released during these requests.

```
  ┌─────┬──────┬──────┬──────┬──────┐
  │ Req │ T1   │ T2   │ T3   │ T4   │
  ├─────┼──────┼──────┼──────┼──────┤
  │ R1  │      │ S(A) │      │      │
  │ R2  │ S(A) │      │      │      │
  │ R3  │      │      │ X(B) │      │
  │ R4  │ S(C) │      │      │      │
  │ R5  │      │ X(A) │      │      │
  │ R6  │ X(C) │      │      │      │
  │ R7  │      │      │      │ S(C) │
  │ R8  │      │      │ S(B) │      │
  │ R9  │ S(D) │      │      │      │
  │ R10 │      │      │ X(D) │      │
  └─────┴──────┴──────┴──────┴──────┘
```

```
  a)  R1 ________   R2 ________   R3 ________   R4 ________   R5 ________
      R6 ________   R7 ________   R8 ________   R9 ________   R10 _______

  b)  Wait-for graph edges after R10:  ________________________________
      Is there a deadlock after R10?   ( ) Yes   ( ) No

  c)  R11: T1 requests X(B). Result: ________
      Is there a deadlock now? If so, which transactions are valid victims?
      ______________________________________________________________
```

---

## Q12. Simulate strict 2PL. (0.6 pts)

The transactions **request** their operations in the order below. Strict 2PL: S lock before a
read, X lock before a write, X locks held until commit. A blocked transaction queues its later
operations; when it is unblocked it immediately executes its queued operations in order.

```
  ┌──────┬──────────┬──────────┬──────────┐
  │ Step │ T1       │ T2       │ T3       │
  ├──────┼──────────┼──────────┼──────────┤
  │  1   │ W(A)     │          │          │
  │  2   │          │ R(B)     │          │
  │  3   │          │          │ W(C)     │
  │  4   │          │ R(A)     │          │
  │  5   │ R(C)     │          │          │
  │  6   │          │          │ W(D)     │
  │  7   │          │          │ commit   │
  │  8   │          │ W(B)     │          │
  │  9   │ commit   │          │          │
  │ 10   │          │ commit   │          │
  └──────┴──────────┴──────────┴──────────┘
```

```
  a) First wait: step ____, transaction ____ waits for lock ____ held by ____

  b) Second wait: step ____, transaction ____ waits for lock ____ held by ____

  c) Does a deadlock occur?   ( ) Yes   ( ) No

  d) Write the order in which the operations are actually executed:
     ______________________________________________________________

  e) When T2 finally executes W(B), it already holds S(B). Is the upgrade
     granted at once?   ( ) Yes   ( ) No

  f) Commit order = equivalent serial order:  ______________________
```

---

## Q13. The 2PL family — lock-count profiles. (0.6 pts)

Number of locks held by one transaction over time. The dotted line `┊` is **commit**.

```
  P)  #locks                           Q)  #locks
        ^                                    ^
        |          ######┊                   |######           ┊
        |      ##########┊                   |#########        ┊
        |  ##############┊                   |###########      ┊
        |################┊                   |#############    ┊
        +----------------+--> t              +-----------------+--> t
                      commit                                commit
     sloped rise; vertical drop           vertical rise; sloped fall that
     exactly AT commit                    reaches 0 BEFORE commit


  R)  #locks                           S)  #locks
        ^                                    ^
        |    ~~~~~~~~~~WRITE~~~~┊            |    #  ##   #        ┊
        |  ~~~~~~~~~~~~~~~~~~~~~┊            |  ### ####  ##  #    ┊
        |   ///READ\\\          ┊            | ##########  ####### ┊
        | ///////////\\\        ┊            |############ ######  ┊
        +-----------------------+--> t       +---------------------+--> t
                             commit                              commit
     two bands: READ locks fall early,     jagged; locks taken and released
     WRITE locks held until commit         at will; all gone before commit


  T)  #locks                           U)  #locks
        ^                                    ^
        |        ####                        |################┊
        |     ##########                     |################┊
        |   ##############                   |################┊
        | ##################  ┊              |################┊
        +---------------------+--> t         +----------------+--> t
                           commit                          commit
     sloped rise; sloped fall              vertical rise; flat; vertical
                                           drop AT commit
```

```
  a) Match each profile (options used once):
     Naive locking · Basic 2PL · Conservative 2PL (non-strict) · Strict 2PL ·
     Strong strict 2PL (rigorous) · Conservative strong strict 2PL

     P ____________________   Q ____________________   R ____________________
     S ____________________   T ____________________   U ____________________

  b) Fill in Y / N:
     ┌─────────┬────────────────────────┬─────────────┬───────────────┐
     │ Profile │ Conflict serializable  │ Cascadeless │ Deadlock-free │
     ├─────────┼────────────────────────┼─────────────┼───────────────┤
     │   P     │                        │             │               │
     │   Q     │                        │             │               │
     │   R     │                        │             │               │
     │   S     │                        │             │               │
     │   T     │                        │             │               │
     │   U     │                        │             │               │
     └─────────┴────────────────────────┴─────────────┴───────────────┘
```

---

## Q14. Wait-for graph — find the deadlocks and the victims. (0.6 pts)

`Ti ──► Tj` means Ti waits for a lock held by Tj.

```
        T6 ──────► T1 ──────► T2 ──────► T7
                   ▲          │
                   │          ▼
                   └───────── T3 ──────► T4
                              ▲          │
                              │          ▼
                              └───────── T5

  Edge list:  T6→T1  T1→T2  T2→T7  T2→T3  T3→T1  T3→T4  T4→T5  T5→T3
```

Mark all correct statements.

```
[ ]  The graph contains exactly two cycles.

[ ]  Aborting T3 alone resolves every deadlock.

[ ]  T5 is a valid victim candidate.

[ ]  Aborting T1 alone resolves every deadlock.

[ ]  T6 is a valid victim candidate.

[ ]  T7 is a valid victim candidate.

[ ]  There is no deadlock, because T7 waits for nobody and will finish.

  Cycles:  ______________________________________________________
```

---

## Q15. Wait-die and wound-wait. (0.8 pts)

Lock manager state. **Smaller timestamp = older.** Each item is answered independently,
starting from this state.

```
  ┌────┬─────────────────┬──────────────┬──────────────┐
  │    │ Exclusive locks │ Shared locks │ Time started │
  ├────┼─────────────────┼──────────────┼──────────────┤
  │ T1 │        B        │      D       │      40      │
  │ T2 │                 │    A, D      │      12      │
  │ T3 │        C        │              │      75      │
  │ T4 │                 │      A       │       5      │
  └────┴─────────────────┴──────────────┴──────────────┘
```

```
  a) T2 requests X(B), WAIT-DIE.    T2 will ______________________

  b) T3 requests S(D), WOUND-WAIT.  T3 will ______________________

  c) T1 requests X(C), WOUND-WAIT.  T3 will ______________________

  d) T3 requests X(B), WAIT-DIE.    T3 will ______________________

  e) T1 requests X(A), WOUND-WAIT.  T1 will ______________________

  f) T1 requests X(A), WAIT-DIE.    T1 will ______________________

  g) T4 requests X(D), WOUND-WAIT.  What happens to T2? ______________

  h) The transaction rolled back in (d) is restarted. Its timestamp is ______

  Age order, oldest first:  ______________________________
```

---

## Q16. Handling deadlocks. (0.5 pts)

Mark all correct statements.

```
[ ]  A timeout can abort a transaction that was only waiting, not deadlocked.

[ ]  With wait-die and wound-wait, an aborted transaction restarts with a new,
     younger timestamp.

[ ]  Plain strict 2PL never deadlocks, because write locks are held until commit.

[ ]  Conservative 2PL prevents deadlocks, but needs the transaction's read/write
     set before it begins.

[ ]  The victim can be chosen on number of locks held, age, commands executed,
     time spent or previous restarts.

[ ]  In a wait-for graph, the edge Ti → Tj means that Tj is waiting for Ti.

[ ]  A deadlock can only be broken by rolling the victim back to its very first
     statement.
```

---

## Q17. Multiple-granularity locking. (0.6 pts)

Hierarchy: `DB → table Orders → page → row`.

```
  a) Compatibility (Y / N): can the requested mode be granted while another
     transaction holds the held mode?

        requested IS  vs held SIX : ____      requested IX  vs held IX  : ____
        requested S   vs held IX  : ____      requested IX  vs held S   : ____
        requested SIX vs held IS  : ____      requested SIX vs held SIX : ____
        requested IS  vs held X   : ____

  b) T1 reads every row of Orders and updates a few of them. Which mode does it
     take on:   DB ____   Orders ____   each updated row ____

  c) While T1 runs, T2 wants to read one Orders row that T1 does not update,
     locking IS(DB), IS(Orders), IS(page), S(row). Is IS(Orders) granted?
     ( ) Yes   ( ) No

  d) T3 wants to update one Orders row (IX on Orders). Granted?   ( ) Yes   ( ) No

  e) T4 wants to read the whole database with one S(DB). Granted?  ( ) Yes   ( ) No
```

---

## Q18. Timestamp ordering and Thomas' write rule. (0.6 pts)

TS(T1) = 10, TS(T2) = 20, TS(T3) = 30. Initially R-TS and W-TS of A and B are 0.

```
  ┌──────┬───────────┬──────────────────────┬──────────────────────┐
  │ Step │ Operation │ Basic TO             │ TO + Thomas' rule    │
  ├──────┼───────────┼──────────────────────┼──────────────────────┤
  │  1   │ R1(A)     │                      │                      │
  │  2   │ R3(B)     │                      │                      │
  │  3   │ W3(A)     │                      │                      │
  │  4   │ W2(A)     │                      │                      │
  │  5   │ W1(B)     │                      │                      │
  │  6   │ R3(A)     │                      │                      │
  │  7   │ R2(A)     │                      │                      │
  └──────┴───────────┴──────────────────────┴──────────────────────┘
```

```
  a) Fill each cell with: executed · ignored · rejected (roll back) ·
     — (transaction already rolled back)

  b) After step 7 of the Thomas run:  W-TS(A) = ____   R-TS(A) = ____   R-TS(B) = ____

  c) Under basic TO, a rolled-back transaction restarts with
     ( ) its old timestamp    ( ) a new timestamp
```

---

## Q19. Optimistic, multiversion and snapshot isolation. (0.5 pts)

Mark all correct statements.

```
[ ]  Optimistic concurrency control detects conflicts in a validation phase at
     the end of the transaction.

[ ]  Optimistic concurrency control is the better choice under high contention,
     because it never blocks.

[ ]  Under MVCC each transaction reads its own snapshot, so readers do not block
     writers.

[ ]  Snapshot isolation prevents dirty reads and non-repeatable reads, and re-running
     the same query inside the transaction returns the same rows; it still allows
     write skew.

[ ]  Snapshot isolation is the strongest isolation option and identical to
     SERIALIZABLE.

[ ]  With first-committer-wins, two concurrent snapshot transactions that update
     the same row cannot both commit.

[ ]  MVCC removes the need to garbage-collect old versions.
```

---

## Q20. The SQL isolation table. (0.4 pts)

```
  a) Write "possible" or "no".

  ┌──────────────────┬────────────┬─────────────┬─────────────────────┬─────────┐
  │ Level            │ Dirty read │ Lost update │ Non-repeatable read │ Phantom │
  ├──────────────────┼────────────┼─────────────┼─────────────────────┼─────────┤
  │ READ UNCOMMITTED │            │             │                     │         │
  │ READ COMMITTED   │            │             │                     │         │
  │ REPEATABLE READ  │            │             │                     │         │
  │ SERIALIZABLE     │            │             │                     │         │
  └──────────────────┴────────────┴─────────────┴─────────────────────┴─────────┘

  b) Dirty writes are allowed under READ UNCOMMITTED.   ( ) True   ( ) False
```

---

## Q21. Pick the weakest sufficient isolation level. (0.4 pts)

```
  a) A dashboard shows how many orders are open right now. It may be slightly
     out of date, but must never count an order whose creating transaction later
     rolls back.
     ( ) READ UNCOMMITTED  ( ) READ COMMITTED  ( ) REPEATABLE READ  ( ) SERIALIZABLE

  b) "Reserve one unit": SELECT stock FROM item WHERE id = ?; if the value read
     is > 0, UPDATE item SET stock = <value read − 1> WHERE id = ?.
     ( ) READ UNCOMMITTED  ( ) READ COMMITTED  ( ) REPEATABLE READ  ( ) SERIALIZABLE

  c) Rule: a room may have at most 3 bookings per date. SELECT COUNT(*) FROM
     booking WHERE room = ? AND date = ?; if the count is < 3, INSERT a booking.
     ( ) READ UNCOMMITTED  ( ) READ COMMITTED  ( ) REPEATABLE READ  ( ) SERIALIZABLE

  d) A monitoring job roughly estimates how many rows are being inserted per
     minute. Counting rows of transactions that later roll back is acceptable.
     ( ) READ UNCOMMITTED  ( ) READ COMMITTED  ( ) REPEATABLE READ  ( ) SERIALIZABLE
```

---

## Q22. Transaction boundaries in JDBC code. (0.4 pts)

`conn` is an open `java.sql.Connection`. There are no bugs apart from the missing calls.

```java
 1. public void sellTicket(int concertId) {
 2.     System.out.print("Buy one ticket? (y/n) ");
 3.     if (!console.readLine().equals("y")) return;
 4.     try {
 5.         conn.setAutoCommit(false);
 6.         conn.setTransactionIsolation(Connection.______________________);
 7.         PreparedStatement sel = conn.prepareStatement(
 8.             "SELECT tickets_left FROM concert WHERE id = ?");
 9.         sel.setInt(1, concertId);
10.         ResultSet rs = sel.executeQuery();
11.         rs.next();
12.         int left = rs.getInt(1);
13.         if (left == 0) throw new SoldOutException();
14.         PreparedStatement upd = conn.prepareStatement(
15.             "UPDATE concert SET tickets_left = ? WHERE id = ?");
16.         upd.setInt(1, left - 1);
17.         upd.setInt(2, concertId);
18.         upd.executeUpdate();
19.         System.out.println("Ticket sold.");
20.     } catch (Exception e) {
21.         System.out.println("Could not sell ticket.");
22.     }
23. }
```

```
  a) conn.commit() goes immediately above line ______

  b) conn.rollback() goes immediately above line ______

  c) Weakest isolation constant for line 6:  Connection.____________________

  d) Line 5 is deleted (autocommit stays on). Which is true?
     ( ) Nothing changes; line 6 still protects the read-then-update.
     ( ) Each statement is now its own transaction, so another call can run
         between the SELECT and the UPDATE and a sale can be lost, whatever
         level line 6 sets.
     ( ) The method now fails at line 18 because autocommit forbids UPDATE.
```

---

## Q23. ⚠️ A read with no transaction at all. (0.4 pts)

An online shop. The two scenarios may run in any order or at the same time, on any product.

```
  SCENARIO A  (product page)
    • The customer opens a product page.
    • The program retrieves name, price and stock level of the product from the
      database in ONE database call.
    • The program displays them.
    There is no transaction at all in scenario A, not even during the database call.

  SCENARIO B  (admin)
    • The admin edits price and stock level and clicks Save.
    • A transaction is started.
    • The new price is written; then the new stock level is written.
    • The transaction is committed.
    • The program reports "saved".
```

Mark all correct statements.

```
[ ]  The product page may show a combination of price and stock level that never
     existed together in any committed state.

[ ]  There is no risk: scenario B uses a transaction, so its locks protect every
     reader.

[ ]  There is no risk: scenario A makes only one database call, and a single
     call is always atomic.

[ ]  Scenario A alone, with no concurrent scenario B, will always show wrong data.

[ ]  Scenario B alone will always produce a wrong result.

[ ]  If scenario A's database call ran inside a SERIALIZABLE transaction, the
     mixture could not be shown.
```

---

## Q24. ⚠️ Atomic SQL statements — count them. (0.5 pts)

A holder has a source account (1000) and a target account (0). Two operations run at the same
time:

```
  TRANSFER (two SQL statements, in this order)
    1. UPDATE account SET balance = balance + 300 WHERE id = target;   -- deposit
    2. UPDATE account SET balance = balance - 300 WHERE id = source;   -- withdrawal

  AUDIT
    sums the balance of all the holder's accounts
```

The bank system uses transactions to guarantee atomic execution of SQL statements; two SQL
statements can not access the same data at the same time. **Nothing more is guaranteed.**

```
  a) The audit is ONE statement:  SELECT SUM(balance) FROM account WHERE holder = ?
     Mark all problems that can occur.
     [ ]  The sum might be too high.
     [ ]  The sum might be too low.
     [ ]  The holder might lose money, because the audit can interfere with the
          deposit.
     Totals the audit can report:  ______________________

  b) The audit is changed to TWO statements: first SELECT the target balance,
     then SELECT the source balance, and add them in Java.
     Mark all problems that can occur now.
     [ ]  The sum might be too high.
     [ ]  The sum might be too low.
     Totals the audit can report:  ______________________
```

---

## Q25. Log-based recovery. (0.6 pts)

Immediate update with **steal / no-force** (UNDO/REDO). Initially A = 100, B = 50, C = 20, D = 10.
Records are `<T, item, old, new>`. The system crashes after LSN 9.

```
  LSN  record
   1   <T1 start>
   2   <T1, A, 100, 80>
   3   <T2 start>
   4   <T2, B, 50, 70>
   5   <T1, C, 20, 40>
   6   <T1 commit>
   7   <T3 start>
   8   <T3, A, 80, 60>
   9   <T2, D, 10, 0>
  ─── crash ───
```

```
  a) Redo: ____________     Undo: ____________

  b) Values after recovery:  A = ____   B = ____   C = ____   D = ____

  c) The undo records are processed in the LSN order:  ____________

  d) Mark all correct statements.
     [ ]  WAL: before a modified data page is written to disk, the log records
          describing that change must be on stable storage.
     [ ]  T reaches its commit point when its commit record has been
          force-written to the log, even if its data pages are still only in
          the buffer.
     [ ]  The steal policy (uncommitted pages may be written to disk) is why
          UNDO is needed.
     [ ]  With a force policy, committed transactions still need REDO after a
          crash.
     [ ]  Typical DBMSs use no-steal / force, because it needs neither UNDO
          nor REDO.
     [ ]  Shadow paging (copy-on-write) needs neither UNDO nor REDO.
```

---

## Answer sheet

```
  Q1  A ___ ___  C ___ ___  I ___ ___  D ___ ___
  Q2  ____________________          Q14 ____________________
  Q3  ____________________          Q15 a___ b___ c___ d___
  Q4  ____________________              e___ f___ g___ h___
  Q5  ____________________          Q16 ____________________
  Q6  ____________________          Q17 ____________________
  Q7  ____________________          Q18 ____________________
  Q8  ____________________          Q19 ____________________
  Q9  ____________________          Q20 ____________________
  Q10 ____________________          Q21 a___ b___ c___ d___
  Q11 ____________________          Q22 a___ b___ c___ d___
  Q12 ____________________          Q23 ____________________
  Q13 ____________________          Q24 a___________ b___________
                                    Q25 ____________________
```

---

## Coverage

| Q | Concept | Lecture 6 (slide) | E&N § | SKS § | Note |
|---|---|---|---|---|---|
| 1 | ACID + which component provides each | ACID, Atomicity…Durability (18–22) | 20.3 | 17.1, 17.4 | |
| 2 | ACID property swaps, locking ≠ durability | 18–22, 16 | 20.3, 22.1 | 17.1, 17.4 | graded-4 Q2 / NG-4 Q6 traps, new wording |
| 3 | transaction state diagram | Transaction state diagram (23) | 20.2.1 | 17.4 | lecture uses "aborted", E&N "terminated" |
| 4 | serial vs serializable, computing a schedule, n! | Schedules, serial/concurrent (24–29) | 20.5.1 | 17.5, 17.6 | |
| 5 | dirty read, NRR, phantom, lost update, dirty write, write skew | Common anomalies (67), lost update (46) | 20.1.3, 20.6, 21.4.2 | 17.8, 17.10, 18.8 | dirty write / write skew are textbook only |
| 6 | conflicting operations | Conflicting operations (32–34) | 20.4.1 | 17.6 | |
| 7 | precedence graph, acyclic, serial order | Dependency graphs (42–47) | 20.5.2 | 17.6 | 3 transactions; R/R traps |
| 8 | precedence graph with a 3-cycle | 42–45 | 20.5.2, 20.5.4 | 17.6 | no 2-cycle yet cyclic |
| 9 | view serializability, blind writes | Blind writes, view serializability (48–50) | 20.5.4 | 17.6, 18.5.3 | |
| 10 | recoverable, cascadeless, strict vs serializable | 2PL + cascading aborts (58) | 20.4.2 | 17.7 | strict ≠ serializable |
| 11 | S/X compatibility, upgrades, self-request, WFG | Exclusive and shared locks (54) | 21.1.1, 21.1.3 | 18.1.1, 18.2.2 | graded-4 Q8 style, new numbers |
| 12 | lock simulation under strict 2PL | 2PL, SS2PL (56–60) | 21.1.2 | 18.1.3 | |
| 13 | 2PL family, lock-count profiles, guarantees | 2PL (56), SS2PL (59–60), deadlocks (61–62) | 21.1.2, 21.1.3 | 18.1.3, 18.2.1 | course "SS2PL" = E&N "rigorous" |
| 14 | wait-for graph, cycles, victim | Detecting/breaking deadlocks (64–65) | 21.1.3 | 18.2.2 | ⚠️ NG-4 Q9: mark every true option |
| 15 | wait-die, wound-wait, compatible request, restart TS | Preventing deadlocks (63) | 21.1.3 | 18.2.1 | graded-4 Q6 traps, multi-holder cases |
| 16 | timeouts, conservative 2PL, victim criteria | 61–65 | 21.1.3 | 18.2.1, 18.2.2 | |
| 17 | intention locks IS/IX/SIX + matrix | What is a lock — hierarchies (52) | 21.5 (pp. 801–804) | 18.3 | not detailed in the slides |
| 18 | timestamp ordering, Thomas' write rule | Timestamps (63, 66) | 21.2 | 18.5 | TO restart = new TS |
| 19 | optimistic vs pessimistic, MVCC, snapshot isolation | Other CC mechanisms (51, 66) | 21.3, 21.4 | 18.6–18.8 | |
| 20 | SQL isolation levels table | Anomalies in weaker isolation levels (67) | 20.6 (Table 20.1) | 17.8 | course table adds lost update |
| 21 | weakest sufficient level | 67 | 20.6 | 17.8 | graded-4 Q4 / NG-4 Q13 recipe |
| 22 | JDBC autocommit / commit / rollback, read-then-update | ACID, Isolation (18, 21) | 20.6 | 17.8 | graded-4 Q5 style |
| 23 | read outside any transaction | Isolation (21) | 20.3, 20.6 | 17.5, 17.8 | ⚠️ NG-4 Q12 "not even during the database call" |
| 24 | atomic statements: one instant vs a window | Atomicity (19), 17 | 20.1.3 (incorrect summary), 20.6 | 17.10 | ⚠️ NG-4 Q14, order reversed |
| 25 | WAL, undo/redo, commit point, steal/no-force | Durability — WAL, shadow paging (22) | 20.2.2–20.2.3, 22.1, 22.3 | 19.3, 19.4, 19.5 | |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — ACID matching
**Answer:** Atomicity → p, RS · Consistency → q, PI · Isolation → r, CC · Durability → s, RS.

```
  ATOMICITY   = all or none, about FAILURE        recovery: undo the partial work
  CONSISTENCY = valid → valid                     programmer + constraint checks
  ISOLATION   = as if alone, about CONCURRENCY    concurrency control
  DURABILITY  = survives a CRASH after commit     recovery: WAL forced at commit, redo
```

Both books split it the same way (E&N §20.3, SKS §17.1). Consistency is not "automatic": the DBMS
checks declared constraints, but an invariant such as X + Q = 1100 holds only if the transaction
program is written correctly.

### Q2 — incorrect ACID statements
**Answer:** mark 1, 2 and 5.

```
  1 ✗  rolling back a half-done transfer after a crash is ATOMICITY, not isolation.
  2 ✗  no lock protocol survives a power cut. SS2PL gives isolation (+ cascadelessness);
       durability comes from the log on non-volatile storage.
  5 ✗  consistency is the programmer's job plus the constraint checker. A transaction
       that takes 100 from X and puts 50 into Q commits happily and breaks X + Q = 1100.

  3 ✓  slide 22: "pre-committing state or updates (write ahead log) on non-volatile
       storage before saying done".
  4 ✓  slide 21, "Solution 1: serial execution" — slow, but isolated.
  6 ✓  undo information in the log restores before-images of a failed transaction.
  7 ✓  slide 16: "Concurrency Control mechanisms are only required for the small
       percentage of concurrent transactions that conflict".
```

### Q3 — state diagram
**Answer:** a) ① active ② partially committed ③ committed ④ failed ⑤ aborted ·
b) active → partially committed → failed → aborted · c) False.

```
  b)  executing statements            → ACTIVE
      last statement done             → PARTIALLY COMMITTED
      deferred check fails            → FAILED
      changes rolled back             → ABORTED   (then restart as a NEW txn, or give up)

  c)  Partially committed only means "all statements executed". The changes are not
      yet persisted; a crash or a failed check still sends it to FAILED.
```

The lecture and SKS name the last failure state **aborted**. E&N (Figure 20.4) instead draws a
separate **terminated** state reached from both committed and failed.

### Q4 — computing a schedule
**Answer:** a) X = 1800, Q = 900, X + Q = 2700 · b) 1440 / 1060 · c) 1400 / 1100 · d) No · e) 24.

```
  a) t1 T1 reads X = 2000, local X = 1800
     t3 T2 reads X = 2000, d = 0.2·2000 = 400, local X = 1600
     t6 T2 writes X = 1600
     t7 T2 reads Q = 500
     t8 T1 writes X = 1800            ◄── overwrites T2's write: T2's −400 is LOST
     t9–11 T1: Q = 500 + 200 = 700
     t12–13 T2: Q = 500 + 400 = 900   ◄── overwrites T1's write: T1's +200 is LOST
     X + Q = 1800 + 900 = 2700        (should be 2500: 200 created from nothing)

  b) T1 first: X = 1800, Q = 700; d = 0.2·1800 = 360 → X = 1440, Q = 1060   sum 2500
  c) T2 first: d = 400 → X = 1600, Q = 900; T1 → X = 1400, Q = 1100       sum 2500
  d) (1800, 900) matches neither serial result ⇒ not serializable.
  e) 4! = 24.
```

The two serial orders give **different** final states. Both are correct, because each
transaction preserves the invariant on its own. Serializable means "equivalent to some serial
order", not "equal to a particular one".

### Q5 — anomalies
**Answer:** S1 lost update · S2 dirty read · S3 phantom read · S4 non-repeatable read ·
S5 dirty write · S6 write skew · S7 no anomaly.

```
  S1  R1(A) R2(A) W2(A) W1(A)   both read BEFORE either writes; T1 writes from its
                                stale 50 ⇒ T2's +30 vanishes (40 instead of 70)
  S2  W1(B) R2(B) … a1          T2 read a value that never existed (and committed on it)
  S3  same predicate, new ROW   a phantom — the existing rows did not change
  S4  same ROW, new VALUE       R1(C)=10 … committed W2(C) … R1(C)=15
  S5  W1(D) W2(D) a1            T2 overwrote UNCOMMITTED data. Undoing T1 restores the
                                before-image 5 and wipes out T2's 2
  S6  disjoint write sets       each checks "the other is on call" on its own snapshot;
                                both commit ⇒ nobody on call. Snapshot isolation does not
                                detect it because no item is written by both
  S7  R/R on E, only T1 writes F   no conflict at all
```

Why S1 is not a non-repeatable read: T1 never re-reads A. Why S5 is not a lost update: the
problem appears because T1 aborts while T2's write is on top of its uncommitted write. Dirty
writes and write skew are not on the slides; they come from SKS §17.8 (no SQL level allows dirty
writes) and §18.8 (write skew under snapshot isolation).

### Q6 — conflicting operations
**Answer:** pairs 1, 3 and 6 (R1(A)–W2(A), R2(B)–W1(B), W3(C)–R2(C)). Total = 5.

```
  A:  R1@1, W2@3, R3@4      R1–W2 ✓   W2–R3 ✓   R1–R3 ✗ (read/read)        → 2
  B:  R2@2, W1@5, R3@6      R2–W1 ✓   W1–R3 ✓   R2–R3 ✗ (read/read)        → 2
  C:  W3@7, R2@8            W3–R2 ✓                                        → 1
                                                                     total 5
  W2(A)–R2(C): same transaction       W1(B)–W3(C): different items
```

All three conditions must hold: different transactions, same item, at least one write.

### Q7 — schedule P
**Answer:** a) T3 ─A,C─► T1 · T1 ─B,C─► T2 · T3 ─A,C─► T2 · b) No · c) T3, T1, T2 (only one).

```
  item A:  R3@1  W3@3  R1@5  R2@8
           W3@3 → R1@5   ⇒ T3 ─A─► T1
           W3@3 → R2@8   ⇒ T3 ─A─► T2
           R1@5 / R2@8   read/read, NO edge
  item B:  R1@2  R2@4  W2@6
           R1@2 → W2@6   ⇒ T1 ─B─► T2
           R1@2 / R2@4   read/read, NO edge
  item C:  R3@7  W1@9  W2@10
           R3@7 → W1@9   ⇒ T3 ─C─► T1
           R3@7 → W2@10  ⇒ T3 ─C─► T2
           W1@9 → W2@10  ⇒ T1 ─C─► T2

            T3 ──A,C──► T1 ──B,C──► T2
             └──────────A,C─────────┘▲

  Peel off in-degree 0: T3, then T1, then T2.
```

T3 has in-degree 0, so it must come first. Here the start order happens to give the same
answer, but that is a coincidence. The method is the topological sort, not "who started first".

### Q8 — schedule Q
**Answer:** mark 1, 3 and 6. Edges: T1 ─X─► T2, T2 ─Y─► T3, T3 ─Z,Y─► T1.

```
  X:  R1@1 → W2@4    ⇒ T1 → T2
  Y:  R2@2 → W3@5    ⇒ T2 → T3
      W3@5 → R1@7    ⇒ T3 → T1
      R2@2 / R1@7    read/read, NO edge          (statement 4 ✗)
  Z:  R3@3 → W1@6    ⇒ T3 → T1

        T1 ───X───► T2
         ▲           │
        Z,Y          Y
         │           ▼
         └───────── T3          cycle of length 3
```

Statement 1 is true: no 2-cycle. Statement 2 is the trap: a cycle need not be mutual. Any cycle
means not conflict serializable, so there is no serial order (statement 5 ✗). View check
(statement 6 ✓): T1 must read the initial X ⇒ T1 before T2; T2 reads the initial Y ⇒ T2 before T3;
T1 reads T3's Y ⇒ T3 before T1. That is the same cycle, so no serial order has the same
reads-from relation.

### Q9 — view serializability
**Answer:** a) W1(P), W3(P), W3(K) · b) No · c) T2, T1, T3 · d) No.

```
  a) blind = a write of an item the SAME transaction never read.
     T1 reads K, writes P   ⇒ W1(P) blind
     T2 reads P, writes P   ⇒ not blind
     T3 reads nothing       ⇒ W3(P), W3(K) blind

  b) R2(P)@2 → W1(P)@3  ⇒ T2 → T1
     W1(P)@3 → W2(P)@4  ⇒ T1 → T2      ⇒ cycle T1 ⇄ T2

  c) view conditions
     T1 reads INITIAL K   ⇒ T1 before T3 (T3 writes K)
     T2 reads INITIAL P   ⇒ T2 before T1 and T3 (both write P)
     final P and K by T3  ⇒ T3 last
     ⇒ T2, T1, T3, and it is the only order. The writes W1(P) and W2(P) are overwritten
       by T3's final blind write, so their relative order does not matter.

  d) slide 50: "In practice DBMSs only support conflict serializability".
```

### Q10 — recoverability classes
**Answer:**

```
  ┌────┬──────┬─────┬────────┬────┐
  │    │ Rec  │ ACA │ Strict │ CS │
  ├────┼──────┼─────┼────────┼────┤
  │ S1 │  N   │  N  │   N    │ Y  │
  │ S2 │  Y   │  N  │   N    │ Y  │
  │ S3 │  Y   │  Y  │   N    │ Y  │
  │ S4 │  Y   │  Y  │   Y    │ Y  │
  │ S5 │  Y   │  Y  │   Y    │ N  │
  └────┴──────┴─────┴────────┴────┘
```

```
  RECOVERABLE  reader commits AFTER the writer it read from commits
  CASCADELESS  reader READS only after the writer commits
  STRICT       nobody reads OR writes X until X's last writer commits/aborts

  S1  T2 reads T1's X and commits first — if T1 aborts, committed T2 cannot be undone
  S2  commit order fine, but r2(X) reads uncommitted data ⇒ an abort of T1 cascades
  S3  no reads at all ⇒ ACA, but w2(X) overwrites uncommitted w1(X) ⇒ not strict
  S4  T2 touches X only after c1 ⇒ strict
  S5  both reads read the INITIAL X, w2(X) comes after c1 ⇒ strict…
      …yet r1 r2 w1 w2 is the LOST UPDATE: T1 → T2 and T2 → T1 ⇒ not CS
```

Strict ⊂ cascadeless ⊂ recoverable (E&N §20.4.2). Recoverability and serializability are separate
questions: S1 is serializable but not recoverable, S5 is strict but not serializable. SKS
§17.7 defines only recoverable and cascadeless; "strict" is E&N's.

### Q11 — acquired or blocked
**Answer:** a) R1 acq · R2 acq · R3 acq · R4 acq · R5 **blocked** · R6 acq · R7 **blocked** ·
R8 acq · R9 acq · R10 **blocked** · b) T2→T1, T4→T1, T3→T1; No · c) blocked; yes, T1 ⇄ T3;
victims T1 or T3.

```
  R1  T2 S(A)   free                         acquired    A: S{T2}
  R2  T1 S(A)   S/S compatible               acquired    A: S{T1,T2}
  R3  T3 X(B)   free                         acquired    B: X{T3}
  R4  T1 S(C)   free                         acquired    C: S{T1}
  R5  T2 X(A)   upgrade, but T1 also holds S BLOCKED     T2 → T1
  R6  T1 X(C)   upgrade, T1 SOLE holder      acquired    C: X{T1}
  R7  T4 S(C)   X held by T1                 BLOCKED     T4 → T1
  R8  T3 S(B)   T3 already holds X(B)        acquired    (own, stronger lock)
  R9  T1 S(D)   free                         acquired    D: S{T1}
  R10 T3 X(D)   S held by T1                 BLOCKED     T3 → T1

  after R10:  T2 → T1   T4 → T1   T3 → T1     T1 waits for nobody ⇒ no cycle

  R11 T1 X(B)   X held by T3                 BLOCKED     T1 → T3
              ⇒ T1 ⇄ T3 is a cycle ⇒ DEADLOCK
```

R5 and R6 are both upgrades. The difference is whether anyone else shares the S lock. Victims
must be on the cycle: T1 or T3. Aborting T2 or T4 frees nothing that T1 or T3 waits for.

### Q12 — strict 2PL simulation
**Answer:** a) step 4, T2 waits for A (X held by T1) · b) step 5, T1 waits for C (X held by T3) ·
c) No · d) W1(A) R2(B) W3(C) W3(D) c3 R1(C) c1 R2(A) W2(B) c2 · e) Yes · f) T3, T1, T2.

```
  step 1  T1 W(A)   X(A) → T1
  step 2  T2 R(B)   S(B) → T2
  step 3  T3 W(C)   X(C) → T3
  step 4  T2 R(A)   A is X-locked by T1 until T1 commits     T2 WAITS   T2 → T1
  step 5  T1 R(C)   C is X-locked by T3 until T3 commits     T1 WAITS   T1 → T3
  step 6  T3 W(D)   X(D) → T3
  step 7  T3 commit releases C, D  ⇒ T1 resumes: R(C)
  step 8  T2 W(B)   T2 still waiting ⇒ queued
  step 9  T1 commit releases A  ⇒ T2 resumes: R(A), then queued W(B)
          (S(B) → X(B): T2 is the sole holder ⇒ granted)
  step 10 T2 commit

  WFG at worst:  T2 → T1 → T3      a chain ending at T3, which is never blocked ⇒ no deadlock
```

Conflict graph of the executed schedule: W3(C) before R1(C) gives T3 → T1, and W1(A) before R2(A)
gives T1 → T2. The serial order T3, T1, T2 equals the commit order, as it always does when write
locks are held until commit. In this schedule it does not matter when strict 2PL releases S
locks, because no one asks for an item another transaction only read.

### Q13 — 2PL profiles
**Answer:** a) P strong strict 2PL · Q conservative 2PL (non-strict) · R strict 2PL · S naive ·
T basic 2PL · U conservative strong strict 2PL.

```
  b)          Serializable  Cascadeless  Deadlock-free
     P SS2PL       Y             Y            N
     Q Cons 2PL    Y             N            Y
     R Strict      Y             Y            N
     S Naive       N             N            N
     T Basic       Y             N            N
     U Cons SS2PL  Y             Y            Y
```

```
  LEFT edge   vertical = conservative (all locks at once)  ⇒ the ONLY deadlock-free shape
  RIGHT edge  vertical AT commit = strong strict (every lock kept)
              write band to commit, read band early = strict (not strong)
              sloped = non-strict ⇒ a write lock may go before commit ⇒ cascading aborts
  jagged      lock / unlock / lock again = not two-phase ⇒ not even serializable
```

The course calls rigorous 2PL **Strong Strict 2PL (SS2PL)**. Strict 2PL holds only write locks to
commit (slide 59, E&N §21.1.2). No 2PL variant stops phantoms; that needs predicate or index-range
locks.

### Q14 — wait-for graph
**Answer:** mark 1, 2 and 3. Cycles: T1 → T2 → T3 → T1 and T3 → T4 → T5 → T3.

```
  cycle 1:  T1 → T2 → T3 → T1
  cycle 2:  T3 → T4 → T5 → T3          T3 is on BOTH

  abort T3 ⇒ both cycles broken                         ✓
  abort T1 ⇒ cycle 2 (T3, T4, T5) remains                ✗
  T5 lies on cycle 2 ⇒ valid victim (breaks cycle 2)    ✓
  T6: in-degree 0, it only waits ⇒ not on any cycle     ✗
  T7: out-degree 0 (a sink)       ⇒ not on any cycle    ✗
  "T7 will finish" only helps T2 if T2's ONLY wait were T7. T2 also waits for T3.
```

A victim must lie on a cycle. Two deadlocks that share a node can be resolved with one abort.
As in NG-4 Q9, several options are true; mark all of them.

### Q15 — wait-die / wound-wait
**Answer:** a) wait · b) acquire the lock · c) be rolled back (wounded) · d) die (roll itself back)
· e) wait · f) die · g) T2 is rolled back (wounded) · h) 75. Age order: T4 (5), T2 (12), T1 (40),
T3 (75).

```
  a) X(B) held by T1 (40). T2 (12) is OLDER   wait-die: older WAITS
  b) D held in S by T1, T2. S/S is compatible ⇒ NO conflict ⇒ granted, no timestamp test
  c) X(C) held by T3 (75). T1 (40) is OLDER   wound-wait: older WOUNDS the holder ⇒ T3 aborted
  d) X(B) held by T1 (40). T3 (75) is YOUNGER wait-die: younger DIES
  e) A held in S by T2 (12) and T4 (5). T1 (40) is younger than BOTH
                                             wound-wait: younger WAITS
  f) same request, wait-die: younger than both holders ⇒ T1 DIES
  g) D held in S by T1 (40) and T2 (12). T4 (5) is older than BOTH
                                             wound-wait: wounds BOTH ⇒ T1 and T2 rolled back
  h) a restarted transaction keeps its ORIGINAL timestamp, so it ages and cannot starve
```

In both schemes the older transaction gets its way and the younger one is the one aborted. Watch
(c) and (g): the question asks about the holder, not the requester.

### Q16 — deadlock handling
**Answer:** mark 1, 4 and 5.

```
  1 ✓  a timeout only sees "waited too long"; a slow but live lock holder triggers it too.
  2 ✗  wait-die / wound-wait keep the ORIGINAL timestamp (avoids starvation).
       It is timestamp ORDERING (Q18) that restarts with a new timestamp.
  3 ✗  strict 2PL acquires incrementally ⇒ hold-and-wait ⇒ cycles are possible.
  4 ✓  slide 62; the slide adds that this is unrealistic for predicate-based SQL.
  5 ✓  slide 65 lists exactly these criteria.
  6 ✗  reversed: Ti → Tj means Ti waits for Tj.
  7 ✗  slide 65: roll-backs can be partial (restart from the conflicting query) or complete.
```

### Q17 — multiple granularity
**Answer:** a) IS/SIX Y · IX/IX Y · S/IX N · IX/S N · SIX/IS Y · SIX/SIX N · IS/X N ·
b) IX(DB), SIX(Orders), X(row) (and IX on the page above it) · c) Yes · d) No · e) No.

```
            IS   IX   S    SIX  X
      IS    Y    Y    Y    Y    N
      IX    Y    Y    N    N    N
      S     Y    N    Y    N    N
      SIX   Y    N    N    N    N
      X     N    N    N    N    N

  b) read ALL of Orders (S) + update SOME rows (IX)  ⇒  SIX on Orders
     parent of a SIX node must be IX or SIX           ⇒  IX on DB
     updated row ⇒ X, its page ⇒ IX
  c) IS vs SIX ⇒ compatible; T2's S on a row T1 did not X-lock is also fine
  d) IX vs SIX ⇒ conflict: T1's implicit S on the whole table forbids other writers
  e) S(DB) vs T1's IX(DB) ⇒ conflict
```

Intention locks are only mentioned on slide 52 ("hierarchies of database objects"). The matrix
and rules are the same in E&N Figure 21.8 and SKS Figure 18.16.

### Q18 — timestamp ordering
**Answer:**

```
  ┌──────┬───────┬──────────────────────────┬──────────────────────────┐
  │ Step │ Op    │ Basic TO                 │ TO + Thomas              │
  ├──────┼───────┼──────────────────────────┼──────────────────────────┤
  │  1   │ R1(A) │ executed  R-TS(A)=10     │ executed  R-TS(A)=10     │
  │  2   │ R3(B) │ executed  R-TS(B)=30     │ executed  R-TS(B)=30     │
  │  3   │ W3(A) │ executed  W-TS(A)=30     │ executed  W-TS(A)=30     │
  │  4   │ W2(A) │ rejected (20 < W-TS 30)  │ IGNORED (obsolete write) │
  │  5   │ W1(B) │ rejected (10 < R-TS 30)  │ rejected (10 < R-TS 30)  │
  │  6   │ R3(A) │ executed  R-TS(A)=30     │ executed  R-TS(A)=30     │
  │  7   │ R2(A) │ — (T2 rolled back at 4)  │ rejected (20 < W-TS 30)  │
  └──────┴───────┴──────────────────────────┴──────────────────────────┘
  b) W-TS(A) = 30, R-TS(A) = max(10, 30) = 30, R-TS(B) = 30
  c) a new timestamp
```

```
  READ  by T:  reject if W-TS(X) > TS(T)                 (a younger txn already wrote X)
  WRITE by T:  reject if R-TS(X) > TS(T)                 (a younger txn already read X)
               reject if W-TS(X) > TS(T)  — basic TO
               IGNORE  if W-TS(X) > TS(T)  — Thomas' rule (the write would be overwritten
                                             anyway in timestamp order)
```

Step 4 is the only place the two differ. Step 5 shows Thomas' rule still rejects a write that
a younger transaction has already read. Schedules accepted with Thomas' rule are view
serializable but not necessarily conflict serializable (SKS §18.5.3, E&N §21.2).

### Q19 — OCC, MVCC, snapshot isolation
**Answer:** mark 1, 3, 4 and 6.

```
  1 ✓  slide 66: "Conflicts are detected in a validation phase at the end".
  2 ✗  high contention ⇒ many validations fail ⇒ whole transactions are thrown away;
       pessimistic (2PL) wins. Optimistic wins under LOW contention.
  3 ✓  readers use an old committed version; no read locks.
  4 ✓  every read comes from the start snapshot, so a re-run query sees the same rows
       (E&N §20.6: no phantoms); write skew (Q5 S6) slips through. SKS §18.8 also lists
       a "phantom" anomaly under SI — two inserts based on the same predicate read —
       which is a form of write skew, not a re-read seeing new rows.
  5 ✗  slide 66: "a strong (but not the strongest) option of isolation".
  6 ✓  first-committer-wins (SKS §18.8) aborts the second updater ⇒ no lost update.
  7 ✗  slide 66: MVCC trades locking for "excessive version control and garbage collection".
```

### Q20 — isolation table
**Answer:**

```
  ┌──────────────────┬────────────┬─────────────┬─────────────────────┬──────────┐
  │                  │ Dirty read │ Lost update │ Non-repeatable read │ Phantom  │
  ├──────────────────┼────────────┼─────────────┼─────────────────────┼──────────┤
  │ READ UNCOMMITTED │ possible   │ possible    │ possible            │ possible │
  │ READ COMMITTED   │ no         │ possible    │ possible            │ possible │
  │ REPEATABLE READ  │ no         │ no          │ no                  │ possible │
  │ SERIALIZABLE     │ no         │ no          │ no                  │ no       │
  └──────────────────┴────────────┴─────────────┴─────────────────────┴──────────┘
  b) False.
```

Lock-based view: READ COMMITTED keeps write locks to commit but drops read locks at once, so
the value read can be overwritten before the transaction writes back (lost update).
REPEATABLE READ keeps read locks to commit. SERIALIZABLE adds predicate/range locks. E&N Table 20.1
has no lost-update column; the course's graded quiz 4 adds it. SKS §17.8: all four levels forbid
dirty writes.

### Q21 — weakest sufficient level
**Answer:** a) READ COMMITTED · b) REPEATABLE READ · c) SERIALIZABLE · d) READ UNCOMMITTED.

```
  a) must not see rolled-back data ⇒ no dirty reads; staleness OK        ⇒ READ COMMITTED
  b) read-modify-write of one row ⇒ LOST UPDATE must be impossible        ⇒ REPEATABLE READ
  c) the danger is a NEW row: two callers both count 2, both insert ⇒ 4
     ⇒ phantom must be impossible                                         ⇒ SERIALIZABLE
  d) uncommitted rows are explicitly acceptable                           ⇒ READ UNCOMMITTED
```

Rule: list what must not happen, then take the weakest row of the Q20 table that forbids all of
it. A stronger level only costs concurrency.

### Q22 — JDBC boundaries
**Answer:** a) 19 · b) 21 · c) TRANSACTION_REPEATABLE_READ · d) the second option.

```
   2–3   user prompt                     OUTSIDE (already before the try — correct)
   5     setAutoCommit(false)            the next statement starts the transaction
  10     SELECT  (read)                  ┐
  13     maybe throw                     │ one transaction: read-modify-write
  18     UPDATE  (write)                 ┘
  ◄══ conn.commit()   immediately above 19 — after the last DB call, before UI output
  20     catch
  ◄══ conn.rollback() immediately above 21 — first thing in the handler (also runs on
                                            SoldOutException, releasing the read lock)
```

c) The value read at line 12 is written back at line 16, the classic lost-update pattern, so the
weakest sufficient level is REPEATABLE READ. Under it, two concurrent buyers can deadlock on the
S → X upgrade. One is then aborted, lands in the catch and is told "Could not sell". Nothing is
silently lost. A single statement `UPDATE concert SET tickets_left = tickets_left - 1 WHERE id = ?
AND tickets_left > 0` avoids the read-then-write altogether.

d) With autocommit on, the SELECT and the UPDATE are two separate transactions. No isolation
level can protect a gap between two transactions. The third option is invented.

### Q23 — ⚠️ no transaction at all
**Answer:** mark 1 and 6.

```
  "no transaction at all, NOT EVEN during the database call"
      ⇒ scenario A takes NO locks ⇒ it does not take part in the locking protocol
      ⇒ B's write locks cannot hold it back

  B:  BEGIN ── write price (new) ──────────── write stock (new) ── COMMIT
  A:                              read price, stock
                                  NEW price, OLD stock  ⇒ a pair that never existed
```

```
  2 ✗  locks only stop transactions that ASK for locks.
  3 ✗  the exact trap from NG-4 Q12: the question withdrew even per-call protection.
       Do not grant a guarantee the text explicitly denies.
  4 ✗  alone, with nobody writing, the read is correct. "Always" is too strong.
  5 ✗  B is correctly written: DB calls inside, UI outside.
  6 ✓  inside a SERIALIZABLE transaction the read must be equivalent to running before or
       after B, never in the middle.
```

### Q24 — ⚠️ atomic SQL statements
**Answer:** a) only "too high"; totals 1000 or 1300 · b) both "too high" and "too low"; totals 700,
1000 or 1300.

```
  a) ONE statement ⇒ ONE instant. Only three instants exist:

     ┌──────────────────┬───────────────────────┬──────────────────┐
     │ before deposit   │ after deposit,        │ after withdrawal │
     │                  │ before withdrawal     │                  │
     ├──────────────────┼───────────────────────┼──────────────────┤
     │ S=1000  T=0      │ S=1000  T=300         │ S=700   T=300    │
     │ sum 1000 ✓       │ sum 1300  TOO HIGH ✗  │ sum 1000 ✓       │
     └──────────────────┴───────────────────────┴──────────────────┘

     Too low would need the withdrawal visible without the deposit. The deposit always
     comes FIRST, so no such instant exists. The audit only reads, so it cannot destroy
     the transfer's writes ⇒ no lost money.

  b) TWO statements ⇒ a window between them.
     read T BEFORE the deposit (0), read S AFTER the withdrawal (700)   ⇒ 700   TOO LOW
     read T AFTER the deposit (300), read S BEFORE the withdrawal (1000) ⇒ 1300  TOO HIGH
```

This is NG-4 Q14 with the order reversed: there, the withdrawal came first, so only "too low" was
reachable. Take the stated guarantee as exact in both directions, count the statements, then check
which state lies between the transfer's two writes.

### Q25 — log-based recovery
**Answer:** a) redo T1; undo T2 and T3 · b) A = 80, B = 50, C = 40, D = 10 · c) 9, 8, 4 ·
d) mark 1, 2, 3 and 6.

```
  committed (commit record in log): T1             ⇒ REDO   LSN 2 (A=80), 5 (C=40), forward
  no commit record:                 T2, T3         ⇒ UNDO   LSN 9 (D←10), 8 (A←80), 4 (B←50),
                                                            backward

  A: T1 wrote 80 (committed), T3 wrote 60 (uncommitted) ⇒ undo T3 ⇒ 80
  B: T2's 70 undone ⇒ 50     C: T1's 40 redone ⇒ 40     D: T2's 0 undone ⇒ 10
```

```
  d) 1 ✓  WAL rule: log before data page (makes UNDO possible).
     2 ✓  commit point = commit record force-written; pages may follow later (no-force).
     3 ✓  steal ⇒ uncommitted data can be on disk ⇒ UNDO needed.
     4 ✗  force writes every page at commit ⇒ REDO never needed.
     5 ✗  typical systems use STEAL / NO-FORCE (UNDO/REDO): small buffers, fewer writes.
     6 ✓  shadow paging keeps the old pages and swaps the directory (slide 22) ⇒
          NO-UNDO / NO-REDO.
```

E&N's RIU_M undoes first and then redoes. SKS §19.4 (and ARIES) repeats history forward and then
undoes. With strict schedules, as here, both give the same final values.

</details>

---

## Rules this quiz exercises

```
  1.  Atomicity = failure, Isolation = concurrency, Durability = crash.
      Locks give isolation, never durability; WAL gives durability.
  2.  Conflict = different txns, same item, at least one write. R/R never conflicts.
  3.  Conflict serializable ⟺ precedence graph acyclic; a cycle need not be mutual.
  4.  Serial order = topological sort, not "who started first".
  5.  CS ⇒ VS, not the converse; the gap is blind writes. DBMSs enforce CS only.
  6.  strict ⊂ cascadeless ⊂ recoverable — and none of them implies serializable.
  7.  Only S/S is compatible. Sole holder upgrades; own stronger lock is granted.
  8.  Conservative = deadlock-free. Strict/SS2PL = cascadeless. Naive = not even serializable.
  9.  Deadlock ⟺ WFG cycle. A victim must be on a cycle; a shared node breaks several.
 10.  Wait-die / wound-wait: the older one gets its way; compatible requests skip the test;
      a restarted txn keeps its timestamp (TO gives it a new one).
 11.  Thomas' rule ignores obsolete writes; reads are rejected only on W-TS.
 12.  Lost update is stopped from REPEATABLE READ; phantoms only at SERIALIZABLE.
      Pick the weakest level that forbids what must not happen.
 13.  A transaction = all DB calls, nothing more; commit after the last call,
      rollback first in the catch; autocommit splits a read-then-update.
 14.  No transaction ⇒ no locks ⇒ no isolation, even for a single call.
      One atomic statement = one instant; several statements = a window.
 15.  Steal ⇒ UNDO, no-force ⇒ REDO; commit point = commit record on stable storage.
```
