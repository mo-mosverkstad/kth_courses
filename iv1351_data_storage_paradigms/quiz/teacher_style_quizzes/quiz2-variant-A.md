# Quiz 2 — Functional Dependencies & Normalisation — Variant A (mirrors the teacher's non-graded quiz 2)

**6 questions · 6 pts.** Same shape and scope as the teacher's quiz. Scope: L4 · E&N ch 14, 15.1–15.2 · SKS 7.1–7.5.

Notation: `( )` pick one · `[ ]` pick all that apply. `AB` is short for `{A, B}`, `X+` is the closure of X under F.

---

## Question 1
**1 pts**

Given that a functional dependency X -> Y between two attributes X and Y is present in relation R(Y, X) we know that every two tuples with different values of Y will also have different values of X.

( ) True

( ) False

---

## Question 2
**1 pts**

One of the following statements is true about functional dependencies and keys.

( ) If {A, B} is a candidate key of a relation R(A_1, ..., A_n) then neither A nor B can appear on the right-hand side of any functional dependency that holds in R.

( ) If K is a superkey of a relation R(A_1, ..., A_n) then every set of attributes S with K ⊆ S ⊆ {A_1, ..., A_n} is also a superkey of R.

( ) A relation R(A_1, ..., A_n) always has exactly one candidate key, namely the primary key chosen by the designer.

---

## Question 3
**1 pts**

Given the following set of functional dependencies:

F = {G → D, B → A, {A, E} → C, C → G}

we can derive that {B, D, E} is a candidate key of R(A, B, C, D, E, G).

( ) True

( ) False

---

## Question 4
**1 pts**

Identify all correct statements below

[ ] Given F = {A → B, {A, B} → C}, the set {A → B, B → C} is a minimal cover of F, since B is the attribute we need on the left-hand side of {A, B} → C.

[ ] For any set of attributes X of a relation R and any set of functional dependencies F, we know that X ⊆ X+.

[ ] If M is a minimal cover of a functional dependency set F and also a minimal cover of another set G, then F and G are equivalent.

[ ] A minimal cover of F always contains fewer functional dependencies than F itself.

---

## Question 5
**1 pts**

We run a city bike-sharing service. Every bike has one model and is registered to exactly one home station, and every station lies in exactly one city. Riders can rent any bike from any station at any time, and a rider may rent several bikes at once (e.g. for friends), but a bike can only be out with one rider at a time. Assume we have decomposed our schema into several tables and we need to make sure that those tables are normalised in 2NF.

We end up with one of the schemas for logging all rentals, with a primary key (BIKE_ID, Rental_Start_TIME), looking like this:

RENTALS(<u>BIKE_ID</u>, <u>Rental_Start_TIME</u>, RIDER_ID, Bike_Model, Home_Station, Station_City)

How should we decompose this table to bring it to the second normal form?

( ) No need to decompose this further, it is already in 2NF.

( ) A lossless decomposition that brings this table to 2NF would be RENTALS(<u>BIKE_ID</u>, <u>Rental_Start_TIME</u>, RIDER_ID, Bike_Model, Home_Station) and STATION(<u>Home_Station</u>, Station_City) since there is an obvious functional dependency from station to city, i.e., if we know the station we can also uniquely identify the city.

( ) A lossless decomposition that brings this table to 2NF would be RENTALS(<u>BIKE_ID</u>, <u>Rental_Start_TIME</u>, RIDER_ID) and BIKE(<u>BIKE_ID</u>, Bike_Model, Home_Station, Station_City) since the bike alone determines its model and its home station and therefore the city too.

( ) A lossless decomposition that brings this table to 2NF would be RENTALS(<u>BIKE_ID</u>, <u>Rental_Start_TIME</u>, RIDER_ID) and BIKE(<u>BIKE_ID</u>, <u>Rental_Start_TIME</u>, Bike_Model, Home_Station, Station_City) since the bike and the start time together determine everything else in the table.

---

## Question 6
**1 pts**

Mark everything that is a partial requirement for a table schema to be in the second normal form.

[ ] The schema contains no multi-valued attributes.

[ ] The schema contains no transitive dependencies.

[ ] The schema contains no partial dependencies to any of its candidate keys.

[ ] Every determinant in the schema is a superkey.

---

## Answer sheet

```
  Q1  ( ) True   ( ) False
  Q2  option: ___
  Q3  ( ) True   ( ) False
  Q4  [ ]1  [ ]2  [ ]3  [ ]4
  Q5  option: ___
  Q6  [ ]1  [ ]2  [ ]3  [ ]4
```

---

## Answers

<details><summary>Open after finishing</summary>

### Question 1 — True

Indeed, "different Y ⇒ different X" is just the contrapositive of the definition of X → Y.

```
  X → Y   :  t1[X] = t2[X]  ⇒  t1[Y] = t2[Y]
  contrapositive (same statement):
             t1[Y] ≠ t2[Y]  ⇒  t1[X] ≠ t2[X]
```

The trap is the teacher's own Q1 in reverse: "same Y ⇒ same X" would be Y → X and is false, but
"different Y ⇒ different X" is logically equivalent to X → Y. The header order R(Y, X) means nothing.
Source: L4 s.13 · E&N 14.2.1 · SKS 7.2.2.

### Question 2 — "If K is a superkey … every S with K ⊆ S ⊆ {A_1, …, A_n} is also a superkey"

Indeed, K+ = R and closure only grows with its argument, so S+ ⊇ K+ = R (augmentation, L4 s.18).
This is why the course separates superkeys (any S with S+ = R) from candidate keys (minimal ones).

```
  ✗ "neither A nor B can be on a RHS"   the rule only goes one way: an attribute on NO right-hand
                                         side is in every key. The converse is false. The teacher's
                                         R(K, L, M) with keys {K,L}, {K,M} and M → L has key
                                         attribute L on the right-hand side of M → L.
  ✗ "exactly one candidate key"          a relation may have several candidate keys; the PRIMARY
                                         key is the one the designer picks among them (L4 s.15).
```

Source: L4 s.15, s.22 · E&N 14.3.3 (keys), 15.1.1 · SKS 7.2.2, 7.3.2.

### Question 3 — False

{B, D, E} is a superkey but not minimal: {B, E}+ = R already. You only see it if you iterate the
closure until nothing changes.

```
  {B,E}+ := {B, E}
  pass 1   G → D     G missing, skip
           B → A     ─► {A, B, E}
           AE → C    ─► {A, B, C, E}
           C → G     ─► {A, B, C, E, G}
  pass 2   G → D     ─► {A, B, C, D, E, G} = R
  pass 3   nothing new  ─► fixpoint

  {B,E}+ = R  ⇒  {B, E} is a superkey  ⇒  {B, D, E} ⊋ {B, E} is NOT minimal
```

The trap: stopping after one pass gives {B,E}+ = {A,B,C,E,G}, misses D, and makes {B, D, E} look like
the key. Shortcut: B and E appear on no right-hand side, so they are in every key; {B,E}+ = R makes
{B, E} the unique candidate key. ({B}+ = {A,B}, {E}+ = {E}, so {B, E} itself is minimal.)
Source: L4 s.20–22 · E&N 15.1.1 (Alg. 15.1) · SKS 7.4.2.

### Question 4 — statements 2 and 3

```
  ✗ {A → B, B → C} as minimal cover   wrong attribute dropped. In AB → C the extraneous attribute
                                       is the one whose removal keeps the closure:
                                         remove B:  A+ = {A, B, C}  ∋ C   ⇒ B is extraneous ⇒ A → C
                                         remove A:  B+ = {B}        ∌ C   ⇒ A is NOT extraneous
                                       Minimal cover = {A → B, A → C}.  B → C ∉ F+ (B+ = {B}),
                                       so {A → B, B → C} is not even equivalent to F.
  ✓ X ⊆ X+                            the closure algorithm starts with X+ := X (reflexivity).
                                       Writing X+ without X itself is a common slip.
  ✓ common minimal cover ⇒ F ≡ G      F+ = M+ = G+.  Equivalence means same closure (L4 s.23).
  ✗ "always fewer FDs"                F = {A → BC} has one FD, its minimal cover {A → B, A → C}
                                       has two: splitting right-hand sides can add FDs.
```

Teacher-style feedback: "If B were kept instead of A, the cover would derive B → C, which F does not."
Source: L4 s.20, s.23–25 · E&N 15.1.2–15.1.3 · SKS 7.4.3 (extraneous attributes).

### Question 5 — RENTALS(BIKE_ID, Rental_Start_TIME, RIDER_ID) + BIKE(BIKE_ID, Bike_Model, Home_Station, Station_City)

Indeed, the bike alone determines its model and home station (and through the station, the city).
BIKE_ID is a proper subset of the key, so these are partial dependencies and RENTALS is not in 2NF.

```
  FDs from the text
     {BIKE_ID, Rental_Start_TIME} → RIDER_ID          one rider per bike at a time
     BIKE_ID → Bike_Model, Home_Station              one model, one home station
     Home_Station → Station_City                      one city per station
  Only candidate key: {BIKE_ID, Rental_Start_TIME}   ({RIDER_ID, Start} is not a key:
                                                       a rider may rent several bikes at once)

  BIKE_ID ⊊ key, BIKE_ID+ = {BIKE_ID, Bike_Model, Home_Station, Station_City}  ⇒ PARTIAL ⇒ 2NF ✗
```

```
  ✓ option 3   lossless by Heath on BIKE_ID → {Model, Home_Station, City}.
               RENTALS' (BIKE_ID, Start → RIDER_ID): 2NF.  BIKE: single-attribute key: 2NF.
               (BIKE is not yet 3NF: BIKE_ID → Home_Station → Station_City. Not asked.)
  ✗ option 1   "already 2NF": ignores BIKE_ID → Bike_Model, Home_Station.
  ✗ option 2   the right decomposition for the WRONG normal form. Home_Station → Station_City is
               transitive (a 3NF defect); RENTALS still keeps the partial BIKE_ID → Bike_Model.
  ✗ option 4   drags Rental_Start_TIME along. BIKE's key becomes {BIKE_ID, Start} and BIKE_ID →
               Bike_Model is still partial. Lossless, but not 2NF.
```

Source: L4 s.35 (2NF, Heath decomposition) · exam lab EMP_PROJ example · E&N 14.3.5 · SKS 7.2.3.

### Question 6 — statements 1 and 3

The normal forms nest: 2NF = 1NF + no partial dependencies. So 1NF's conditions count as partial
requirements for 2NF; 3NF and BCNF conditions do not.

```
  ✓ no multi-valued attributes          1NF (atomic values), required by 2NF
  ✗ no transitive dependencies          that is the 3NF condition. A 2NF table may have them
                                         (the BIKE table in Q5 is 2NF with one)
  ✓ no partial dependencies to any key  the 2NF condition. On this course: checked for EACH
                                         candidate key separately
  ✗ every determinant is a superkey     the BCNF condition, stronger than 2NF
```

Source: L4 s.28, s.32–35 · E&N 14.3.4–14.3.5, 14.5 · SKS 7.3.1.

</details>
