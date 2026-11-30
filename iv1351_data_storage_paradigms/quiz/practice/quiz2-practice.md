# Practice Quiz 2 — Functional Dependencies, Covers & Normal Forms

**15 questions.** Non-graded quiz 2 and graded quiz 2 combined and interleaved.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

Conventions used in the questions:
- `in(a, b)` means *a is an element of b*
- `F+` is the closure of the FD set F
- `F ⊨ G` means *F covers G*

---

## Q1. Given that a functional dependency X → Y between two attributes X and Y is present in relation R(Y, X), we know that every two tuples with the same value of Y will also yield the same value of X.

```
( )  True
( )  False
```

---

## Q2. Given the following extension of a table, select all "possible" functional dependencies.

```
  ┌──────────┬────────────┬─────┬──────────┐
  │    A     │     B      │  D  │    E     │
  ├──────────┼────────────┼─────┼──────────┤
  │   3234   │  64.95685  │  4  │  &%€&    │
  │      3   │  33.43222  │  2  │  &%€&    │
  │    765   │  94.23422  │  5  │  #%%%    │
  │    765   │  24.33322  │  0  │  #%%%    │
  └──────────┴────────────┴─────┴──────────┘
```

```
[ ]  D → {B, E, A}

[ ]  E → A

[ ]  A → E

[ ]  B → {A, D}

[ ]  E → B
```

---

## Q3. One of the following statements is true about functional dependencies and keys.

```
( )  A set of attributes S ⊆ R is a candidate key in a relation R(A_1, ..., A_n)
     if and only if there exists a functional dependency S → {A_1, ..., A_n}.

( )  Given a relation R(A_1, ..., A_n) we can always assume the following
     functional dependency:  R → R   or   {A_1, ..., A_n} → {A_1, ..., A_n}.

( )  If we know that C is a candidate key in R(A_1, ..., A_n) then we also know
     that C ≠ {A_1, ..., A_n} since C is minimal.
```

---

## Q4. Given a set of functional dependencies

```
  F = { {X → Z} , {W → Y} }
```

we can derive that `{X, W} → {Z, Y}`, i.e. `F+ ⊨ {{X, W} → {Z, Y}}`.

```
( )  True
( )  False
```

---

## Q5. Every 1NF relation that has no composite keys (all candidate keys have a single attribute) is also in 2NF.

```
( )  True
( )  False
```

---

## Q6. Given the following set of functional dependencies

```
  F = { A → BC ,  B → D ,  CE → DG ,  D → CG }
```

we can derive that `{A, E}` is a candidate key of `R(A, B, C, D, E, G)`.

```
( )  True
( )  False
```

```
  Show your closures:

    {A,E}+  =  ______________________________________________

    {A}+    =  ______________________________________________

    {E}+    =  ______________________________________________
```

---

## Q7. Given G, the minimal cover of a functional dependency set F and some other functional dependency D, then `(G ∪ D)` might not necessarily cover F. I.e. the following is not guaranteed to be true: `(G ∪ D)+ ⊨ F`.

```
( )  True
( )  False
```

---

## Q8. Identify all correct statements below.

```
[ ]  We have a very simple relation of three attributes R(A, B, C) where A is a
     primary key and there is no other dependency present other than that of the
     primary key. That would mean that the functional dependency set C = {A → BC}
     is the minimal cover of any dependency set defined in R.

[ ]  The closure of a superkey is the entire relation.

[ ]  If G = {AB → C} is a minimal cover of a functional dependency set F then we
     know that there is no such dependency as B → C in F.

[ ]  Given a set F and its minimal cover M we know that all dependencies in M are
     also included in the set F.
```

---

## Q9. Given the following sets of functional dependencies, mark all statements that are correct.

```
  F = { A → {C, D} ,  E → {A, H} }

  G = { A → C ,  {A, C} → D ,  E → {A, D} }

  W = { A → D ,  {A, D} → C ,  E → {A, H} }
```

```
[ ]  W+ ⊨ G

[ ]  G and W are equivalent

[ ]  F and G are equivalent

[ ]  F+ ⊨ G

[ ]  F and W are equivalent
```

```
  Closure table (fill in):

           │    A+    │    E+
  ─────────┼──────────┼──────────
      F    │          │
      G    │          │
      W    │          │
```

---

## Q10. We just designed an MMO game that allows players to join any server of their choice from any location (no limitations) at any time.

Assume we have decomposed our schema into several tables and we need to make sure
those tables are normalised in **2NF**. We end up with one of the schemas for logging
all player sessions initiated in a game server, with primary key
`(USERID, GAME_SERVER)`:

```
  LOGGED_SESSIONS(USERID, GAME_SERVER, Session_Start_TIME,
                  Session_IP, Session_Country, Session_City)
```

How should we decompose this table to bring it to the second normal form?

```
( )  A)  No need to decompose this further, it is already in 2NF.

( )  B)  A lossless decomposition that brings this table to 2NF would be
         LOGGED_PLAYERS(USERID, GAME_SERVER, Session_Start_TIME, Session_IP,
                        Session_Country)
         and SESSION_INFO(Session_Start_TIME, Session_IP, Session_City)
         and SESSION_LOCATION(Session_City, Session_Country)
         since if we know the date and IP we can derive the country and therefore
         the city too, but our tables also need to comply with 2NF.

( )  C)  A lossless decomposition that brings this table to 2NF would be
         LOGGED_PLAYERS(USERID, GAME_SERVER, Session_Start_TIME, Session_IP,
                        Session_Country)
         and SESSION_LOCATION(Session_City, Session_Country)
         since there is an obvious functional dependency from city to country,
         i.e. if we know the city we can also uniquely identify the country.

( )  D)  A lossless decomposition that brings this table to 2NF would be
         LOGGED_PLAYERS(USERID, GAME_SERVER, Session_Start_TIME, Session_IP,
                        Session_Country)
         and SESSION_INFO(Session_Start_TIME, Session_IP, Session_City,
                          Session_Country)
         since if we know the date and IP we can derive the country and therefore
         the city too.
```

---

## Q11. Given a Relational Schema R(K, L, M) with no multi-valued attributes, having candidate keys C1 = {K, L} and C2 = {K, M} and functional dependencies `{ {K,L} → M , M → L }`, mark all statements that are correct.

```
[ ]  R cannot be in 2NF.

[ ]  R is in 2NF.

[ ]  we can derive functional dependency M → {K, L}.

[ ]  R cannot be in 3NF.

[ ]  R is in 1NF.
```

---

## Q12. Mark everything that is a partial requirement for a table schema to be in the third normal form.

```
[ ]  The schema contains no multi-valued attributes.

[ ]  The schema contains no transitive dependencies.

[ ]  The table contains no multiple overlapping candidate keys.

[ ]  The schema contains no partial dependencies to a candidate key.
```

---

## Q13. A relation `STUDENT(ID, NAME, CITY_CODE, CITY_NAME)` has ID as the only candidate key and the following FDs: `ID → NAME`, `ID → CITY_CODE`, `CITY_CODE → CITY_NAME`. Mark all statements that are correct.

```
[ ]  A decomposition to schemata STUDENT(ID, NAME, CITY_CODE) and
     CITY_INFO(ID, CITY_CODE, CITY_NAME)  is in 3NF.
                 ▲▲▲▲▲▲▲▲▲▲▲▲▲ primary key

[ ]  A decomposition to schemata STUDENT(ID, NAME, CITY_CODE) and
     CITY_INFO(CITY_CODE, CITY_NAME)  is in 2NF.
                 ▲▲▲▲▲▲▲▲▲ primary key

[ ]  STUDENT is not in 2NF.

[ ]  STUDENT is in 1NF.

[ ]  STUDENT is in 3NF.
```

---

## Q14. One of the following statements is correct.

```
( )  1NF can only be resolved through decomposition to multiple relations.

( )  In 2NF functional dependence on key parts is only a problem in relation
     schemas with composite keys.

( )  The lower the normal form the less level of anomalies and redundancy it
     imposes. (i.e., 2NF can cause less anomalies and redundancy than 3NF).

( )  Violations of 1NF can be detected through a given set of functional
     dependencies.
```

---

## Q15. Mark all statements that are correct.

```
[ ]  If we know that X → Y in a relation R(X, Y, ...) then for any two tuples
     t_1, t_2 within any instance of R, the following expression is true
     (π is a projection from relational algebra):

         If  π_X t_1 = π_X t_2   then   π_Y t_1 = π_Y t_2

[ ]  Normalizing a relation schema S beyond 1NF means replacing relations in S
     by lossless decompositions.

[ ]  Based on Heath's theorem a relation R(X, Y, Z) that satisfies a functional
     dependency X → Y can always be no-loss decomposed into its projections
     R1 = π_{X,Y}(R) and R2 = π_{X,Z}(R).
```

---
---

## Answer sheet

```
  Q1  ____________________   Q9  ____________________
  Q2  ____________________   Q10 ____________________
  Q3  ____________________   Q11 ____________________
  Q4  ____________________   Q12 ____________________
  Q5  ____________________   Q13 ____________________
  Q6  ____________________   Q14 ____________________
  Q7  ____________________   Q15 ____________________
  Q8  ____________________
```

---

## Where to check your answers

Look these up only after finishing.

| Practice Q | Source |
|---|---|
| Q1 | non-graded 2 · Q1 |
| Q2 | graded 2 · Q1 |
| Q3 | non-graded 2 · Q2 |
| Q4 | graded 2 · Q2 |
| Q5 | graded 2 · Q3 ⚠️ |
| Q6 | non-graded 2 · Q3 |
| Q7 | graded 2 · Q4 |
| Q8 | non-graded 2 · Q4 |
| Q9 | graded 2 · Q5 |
| Q10 | non-graded 2 · Q5 |
| Q11 | graded 2 · Q6 ⚠️ |
| Q12 | non-graded 2 · Q6 |
| Q13 | graded 2 · Q7 |
| Q14 | graded 2 · Q8 |
| Q15 | graded 2 · Q9 ⚠️ |

⚠️ = these three were answered wrongly last time. Q5 and Q11 both hinge on whether
primeness is judged globally or per candidate key; Q15 is flagged as needing
confirmation against the lecture notes.

Solutions: [`../non-graded-quiz2.md`](../non-graded-quiz2.md) and
[`../graded-quiz2.md`](../graded-quiz2.md)
