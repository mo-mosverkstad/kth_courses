# Lecture Quiz L2 — The Relational Model & Relational Algebra

**22 questions · 10.6 points.** Built slide by slide from lecture 2 (`2.Relations.pdf`, 50 slides).
Every question cites the slides it tests. Not a copy of any earlier quiz.

Notation: `( )` = pick exactly one · `[ ]` = pick all that apply · `____` = write your answer

All relations below are small enough to evaluate by hand. Algebra results are **sets** (slide 39:
"Relational Algebra operates on sets (no duplicates)").

---

## Reference data

**R1 — the slide 31/32 space schema, new instance** (used by Q11)

```
  Spaceship                               Astronaut
  ┌─────────────┬──────────┬──────────────┐  ┌───────────┬───────┐
  │ Name (PK)   │ Operator │ CreationYear │  │ Name (PK) │ Birth │
  ├─────────────┼──────────┼──────────────┤  ├───────────┼───────┤
  │ Soyuz       │ USSR     │     1967     │  │ Behnken   │ 1970  │
  │ Shenzhou    │ CPC      │     2003     │  │ Hurley    │ 1966  │
  │ Crew Dragon │ SpaceX   │     2020     │  │ Gagarin   │ 1934  │
  │ Vostok      │ USSR     │     1961     │  │ Yang      │ 1965  │
  └─────────────┴──────────┴──────────────┘  └───────────┴───────┘

  Mission
  ┌────────────┬────────────┬─────────────┬─────────────┐
  │ Code (PK)  │ Pilot (FK) │ Ship (FK)   │ Destination │     Pilot → Astronaut.Name, may be NULL
  ├────────────┼────────────┼─────────────┼─────────────┤     Ship  → Spaceship.Name, NOT NULL
  │ Endeavour  │ Behnken    │ Crew Dragon │ ISS         │     no ON DELETE / ON UPDATE clauses
  │ Vostok-1   │ Gagarin    │ Vostok      │ Orbit       │     dom(CreationYear) = SQL.YEAR
  │ Shenzhou-5 │ Yang       │ Shenzhou    │ Orbit       │                     = {1901, …, 2155}
  └────────────┴────────────┴─────────────┴─────────────┘
```

**R2 — the slide 37–40 Employee relation, new instance** (used by Q15, Q16)

```
  Employee(name, gender, salary, dno)
  ┌──────┬────────┬────────┬─────┐
  │ name │ gender │ salary │ dno │
  ├──────┼────────┼────────┼─────┤
  │ Ada  │ female │ 42000  │  5  │
  │ Ben  │ male   │ 28000  │  4  │
  │ Cleo │ female │ 42000  │  5  │
  │ Dan  │ male   │ 38000  │  4  │
  │ Eve  │ female │ 25000  │  1  │
  │ Finn │ male   │ 30000  │  5  │
  │ Gia  │ female │ 51000  │  4  │
  │ Hal  │ male   │ 28000  │  1  │
  └──────┴────────┴────────┴─────┘
```

**R3 — the slide 42–45 Movie / Director relations, new instance** (used by Q18, Q19)

```
  Movie(title, year, Mdirector)            Director(Did, dname, born)
  ┌───────────┬──────┬───────────┐         ┌─────┬───────────┬──────┐
  │ title     │ year │ Mdirector │         │ Did │ dname     │ born │
  ├───────────┼──────┼───────────┤         ├─────┼───────────┼──────┤
  │ Inception │ 2010 │    D1     │         │ D1  │ Nolan     │ 1970 │
  │ Dunkirk   │ 2017 │    D1     │         │ D2  │ Spielberg │ 1946 │
  │ Jaws      │ 1975 │    D2     │         │ D3  │ Hitchcock │ 1899 │
  │ Vertigo   │ 1958 │    D3     │         │ D4  │ Bigelow   │ 1951 │
  │ Alien     │ 1979 │    D5     │         └─────┴───────────┴──────┘
  └───────────┴──────┴───────────┘         (no foreign key declared; D5 has no Director row)
```

---

## Q1. Where the lecture puts the two halves (0.4 pts) · slides 2–4, 7–8, 13

**(a)** Slide 4 circles two phrases of the dictionary definition of *data* ("facts and statistics
collected together for reference or analysis"). Match each phrase to the half of the lecture it is
labelled with.

```
  1. "collected together"          ─►  ____________
  2. "reference or analysis"       ─►  ____________

  Labels:   Relational Model     Relational Algebra
```

**(b)** Slides 8 and 13 split everything into an *intensional* and an *extensional* side. Write
I (intensional) or E (extensional) for each item.

```
  3. CREATE TABLE Employee (EmployeeID INT PRIMARY KEY, …);                 ____
  4. SELECT * FROM Employee WHERE Position = 'Software Engineer' …;          ____
  5. INSERT INTO Employee … VALUES (1,'John','Doe','1980-01-15', …);         ____
  6. the five-row table the SELECT returns                                  ____
  7. B = {x | x ∈ ℤ and x > 21}                                             ____
```

---

## Q2. Sets: elements, duplicates, comprehensions (0.4 pts) · slides 5–7, 9

The slide's set A = {{apple, orange}, {pancakes}, 10000} is changed to

```
  A = { {apple, orange}, {apple}, apple, {apple, apple} }
  B = { x | x ∈ ℤ and 3 < x ≤ 9 }
```

```
  (a) |A| = ____                 (b) |B| = ____

  (c) Mark all that are true:
      [ ] apple ∈ A
      [ ] orange ∈ A
      [ ] {orange, apple} ∈ A
      [ ] B is given by an extensional definition
      [ ] {a, a, b} = {a, b, b, b}
```

---

## Q3. Set relationships: inclusion and equality (0.4 pts) · slide 9

```
  X = {2, 4, 6}
  Y = { x | x ∈ ℤ and 1 ≤ x ≤ 7 and x is even }
  Z = { x | x ∈ ℤ and 0 < x < 7 }
  W = {6, 4, 2, 2}
```

Use the slide's definitions: X ⊆ Y ⟺ (x ∈ X then x ∈ Y, ∀x ∈ X), and X = Y ⟺ X ⊆ Y and Y ⊆ X.
Mark all that are true.

```
[ ]  A. X ⊆ Y  and  Y ⊆ X
[ ]  B. X = Y
[ ]  C. Z ⊆ X
[ ]  D. Z is a superset of X
[ ]  E. X = W
[ ]  F. ∅ ⊆ X
[ ]  G. Y ⊆ Z and Z ⊆ Y, so Y = Z
```

---

## Q4. Set operations and their laws (0.5 pts) · slides 10–12

`X = {a, b, c, d}`, `Y = {c, d, e}`.

```
  (a) X ∪ Y = { ________ }      X ∩ Y = { ________ }
      X ∖ Y = { ________ }      Y ∖ X = { ________ }

  (b) |X × Y| = ____      Is X × Y = Y × X ?   ( ) yes   ( ) no

  (c) The slide's ChessSquares, on a smaller board:
      Board = {a, b, c, d, e, f} × {1, 2, 3, 4, 5}
      |Board| = ____      ⟨c4⟩ ∈ Board ?  ____      ⟨4c⟩ ∈ Board ?  ____

  (d) According to slide 12, which operations are commutative AND associative?
      [ ] ∪      [ ] ∩      [ ] ∖      [ ] ×
```

---

## Q5. Relations and relation schemas as defined on the slides (0.4 pts) · slides 14–16

Mark all statements that match the lecture's definitions.

```
[ ]  A. Given sets D1, …, Dn, a relation R is a subset of the cartesian product
        D1 × … × Dn.

[ ]  B. A relation over D1, …, Dn must contain every element of D1 × … × Dn.

[ ]  C. Each t ∈ R is called a tuple, and D1, …, Dn are the attribute domains of t.

[ ]  D. The schema R(A1, …, An) with dom(Ai) = Di is what the slide calls the "ID-card"
        of a relation.

[ ]  E. The order of the schema attributes A1, …, An is irrelevant, because relations
        are sets.

[ ]  F. In practice the relation state is written r(R) = {t1, …, tm}, and for
        t = ⟨v1, …, vn⟩ we have t.A2 = v2 ∈ dom(A2).
```

---

## Q6. The Spaceship relation in practice (0.5 pts) · slides 9, 16–17, 38

The slide's `Spaceship(Name: string, Operator: string, CreationYear: year)`, with this state:

```
  Spaceship
  ┌─────────────┬──────────┬──────────────┐
  │ Name        │ Operator │ CreationYear │
  ├─────────────┼──────────┼──────────────┤
  │ Soyuz       │ USSR     │     1967     │   t1
  │ Shenzhou    │ CPC      │     2003     │   t2
  │ Starliner   │ Boeing   │     2019     │   t3
  │ Crew Dragon │ SpaceX   │     2020     │   t4
  │ Vostok      │ USSR     │     1961     │   t5
  │ Mercury     │ NASA     │     1961     │   t6
  └─────────────┴──────────┴──────────────┘
```

```
  (a) degree (number of attributes) ____        cardinality |r(Spaceship)| ____

  (b) t4.Operator = ________

  (c) The line  Spaceship(Name, Operator, CreationYear)  is the relation  ____________ ;
      the table of tuples is the relation  ____________ .

  (d) The slide's Mini Quiz, with numbers: suppose dom(Name) has 12 values,
      dom(Operator) has 6 values and dom(CreationYear) = SQL.YEAR = {1901, …, 2155}.
      Total number of possible tuples that can exist in r(Spaceship) = ________
```

---

## Q7. Database schema and the three sources of constraints (0.6 pts) · slides 18–22

**(a)** Slide 19 says constraints are imposed by either of three. Match each constraint to its source.

```
  1. Spaceship cannot contain two identical tuples.                          ─►  ____
  2. The tuples of Mission have no implicit order.                           ─►  ____
  3. CreationYear values must come from SQL.YEAR.                            ─►  ____
  4. Mission.Code is the primary key.                                        ─►  ____
  5. "An astronaut may pilot at most three missions per calendar year."      ─►  ____
  6. "A mission's ship must have been created before the mission is flown."  ─►  ____

  Sources:   Data Model (implicit)     Schema (explicit)     Application
```

**(b)** According to slide 22, application constraints are typically declared via:

```
[ ]  application code checks (e.g., in Java)
[ ]  assertions / triggers in certain databases
[ ]  the PRIMARY KEY clause of CREATE TABLE
[ ]  nothing: they are derived automatically from the schema
```

**(c)** True or false?

```
  i.  SQL query results always obey the data-model constraints: no duplicate rows and
      no ordering.                                                     ( ) True ( ) False

  ii. A relational database state DB = {r1, …, rm} is valid when every r ∈ DB satisfies
      all constraints in IC.                                           ( ) True ( ) False
```

---

## Q8. Domain constraints (0.4 pts) · slides 21, 23–24

**(a)** Using slide 24 ("a value is atomic — cannot be composite"), mark every value that is a
**valid** attribute value.

```
[ ]  1961                                   (for CreationYear)
[ ]  'Virgin Galactic'                      (for Operator)
[ ]  2020-05-30                             (for a date attribute LaunchDate)
[ ]  {SpaceX, NASA}                         (for Operator)
[ ]  28000"kmh"                             (for a speed attribute)
[ ]  ⟨Crew Dragon, SpaceX, {Behnken}⟩       (for one attribute Ship)
```

**(b)** A mission has a crew of several astronauts. Following the slide's convention, how is that
modelled?

```
( )  Mission gets an attribute Crew whose value is the set of astronaut names.
( )  Mission gets attributes Crew1, Crew2, Crew3 packed into one string 'Behnken,Hurley'.
( )  The composite information is defined as a separate relation, e.g.
     Crew(MissionCode, AstronautName).
```

---

## Q9. Key constraints and entity integrity (0.5 pts) · slides 25–26

Slide 25's `Person(ssn, name, age, address)`. Only ssn is unique; names, ages and addresses can
repeat.

**(a)** Mark all statements that are correct.

```
[ ]  A. {ssn, name} is a key (superkey) of Person.
[ ]  B. {ssn, name} may be chosen as primary key of Person.
[ ]  C. {name, address} is a superkey of Person.
[ ]  D. In the slide's User(username, email, age, gender), with username as primary key,
        email can be another candidate key.
[ ]  E. A Person tuple with ssn = NULL is allowed as long as name and address are not NULL.
[ ]  F. NULL represents a missing value in any domain.
```

**(b)** Number of superkeys of Person: ____      Number of candidate keys: ____

---

## Q10. Foreign keys (0.2 pts) · slide 27

Exactly one statement is true. Which one?

```
( )  A foreign key from R1 to R2 must never be NULL.
( )  A foreign key from R1 to R2 matches the PK attributes of R2 and is either NULL or
     refers to an existing tuple in R2.
( )  A foreign key may refer to a tuple that has been deleted from R2, as long as it
     existed when the FK value was written.
( )  A foreign key must be the primary key of R1.
```

---

## Q11. Which constraint does each operation violate? (0.6 pts) · slides 28–30

Use **R1**. Each operation is applied **on its own** to the state shown. Write
N (none), D (domain), K (key), E (entity integrity) or R (referential integrity).

```
  a) INSERT INTO Mission VALUES ('Demo-2',    'Hurley',  'Crew Dragon', 'ISS');   ____
  b) INSERT INTO Mission VALUES ('Endeavour', 'Hurley',  'Soyuz',       'ISS');   ____
  c) INSERT INTO Mission VALUES (NULL,        'Hurley',  'Soyuz',       'ISS');   ____
  d) INSERT INTO Mission VALUES ('CFT',       'Wilmore', 'Starliner',   'ISS');   ____
  e) INSERT INTO Spaceship VALUES ('X-15', 'NASA', 'nineteen sixty-two');         ____
  f) UPDATE Mission   SET Pilot = NULL       WHERE Code = 'Endeavour';             ____
  g) UPDATE Spaceship SET Name  = 'Dragon 2' WHERE Name = 'Crew Dragon';           ____
  h) DELETE FROM Spaceship WHERE Name = 'Soyuz';                                   ____
  i) DELETE FROM Astronaut WHERE Name = 'Gagarin';                                 ____
```

Then fill in from slides 29–30:

```
  j) The only constraint a DELETE can violate:                    ______________
  k) The slide's strategy for a violating INSERT:                 ______________
  l) Besides rejecting, an UPDATE that breaks referential
     integrity may ____________ , because "unset FK is better than ____________ ".
```

---

## Q12. Reject, set NULL, cascade: redo slides 31–32 (0.6 pts) · slides 29–32

A third relation is added, as slide 32 hints ("A longer cascade is likely to happen if another
relation has a FK to mission Code"):

```
  Astronaut(Name PK)        Mission(Code PK, Pilot FK→Astronaut, Ship, Dest)     Experiment(ExpID PK, Mission FK→Mission.Code
  ┌──────────┐              ┌──────┬─────────┬─────────────┬──────┐            NOT NULL ON DELETE CASCADE)
  │ Behnken  │              │ DM-2 │ Behnken │ Crew Dragon │ ISS  │            ┌───────┬─────────┐
  │ Hurley   │              │ CFT  │ Wilmore │ Starliner   │ ISS  │            │ E1    │ DM-2    │
  │ Wilmore  │              │ C-1  │ Hurley  │ Crew Dragon │ ISS  │            │ E2    │ DM-2    │
  │ Williams │              │ DM-3 │ Behnken │ Crew Dragon │ Moon │            │ E3    │ CFT     │
  └──────────┘              └──────┴─────────┴─────────────┴──────┘            │ E4    │ DM-3    │
                                                                               │ E5    │ C-1     │
                                                                               └───────┴─────────┘
```

The statement is always `DELETE FROM Astronaut WHERE Name = 'Behnken';`. Give the number of rows
left in each relation after it, for each declaration of `Mission.Pilot`.

```
                                                     Astronaut  Mission  Experiment
  (a) slide 31: Pilot can be NULL,
      ON DELETE SET NULL                               ____      ____       ____
      … and how many missions now have Pilot = NULL?   ____

  (b) slide 32: Pilot NOT NULL, ON DELETE CASCADE      ____      ____       ____
      … which experiments survive?  { ____________ }

  (c) Pilot FK with no ON DELETE clause (reject)       ____      ____       ____

  (d) Pilot declared NOT NULL together with ON DELETE SET NULL. What happens?
      ( ) Behnken is deleted and his two missions get Pilot = NULL.
      ( ) The DELETE fails: setting the FK to NULL would break the NOT NULL
          constraint, so nothing changes.
      ( ) Behnken is deleted and his missions are cascaded instead.
```

---

## Q13. Relational query languages and why relational algebra (0.4 pts) · slides 33, 35

**(a)** Match each language to the slide 33 category.

```
  1. Python / C / C++         ─►  ____
  2. Relational Algebra       ─►  ____
  3. Relational Calculus      ─►  ____
  4. SQL                      ─►  ____

  Categories:  P-imp  = procedural, imperative ("operations modify state variables")
               P-fun  = procedural, functional ("side-effect-free functions")
               Decl   = declarative, model-centric ("~What")
               Mix    = combines several of the categories
```

**(b)** Slide 35 lists what relational algebra is "useful for" and what it is. Mark all that the
slide says.

```
[ ]  Understanding what is happening under the hood in relational databases.
[ ]  Reasoning about query complexity.
[ ]  It is declarative, so the order of operations does not matter.
[ ]  It encodes how databases model and optimise data operations.
[ ]  It specifies how tuples are laid out in disk pages.
```

---

## Q14. Unary and binary operators (0.3 pts) · slides 34, 36

Slide 36 says "Operators ~ ________". Then classify each operator as U (unary, R → R′) or
B (binary, (R1, R2) → R′) as slide 36 lists them.

```
  Select ____   Project ____   Rename ____   Group Aggregation ____
  Cartesian Product ____   Union ____   Difference ____   Division ____   Natural Join ____
```

---

## Q15. Select σ on the Employee relation (0.6 pts) · slides 37–38

Use **R2**.

```
  (a) σ_{salary>30000}(Employee)                       names { ______________ }
      selectivity = ____

  (b) σ_{salary>30000 AND gender=female}(Employee)      names { ______________ }
      selectivity = ____      degree = ____

  (c) "Select is commutative." Compute both sides:
      σ_{gender=female}(σ_{salary>30000}(Employee))     number of tuples ____
      σ_{salary>30000}(σ_{gender=female}(Employee))     number of tuples ____

  (d) Which of these is NOT a valid selection condition on Employee?
      ( ) salary >= 28000 AND NOT gender = male
      ( ) dno = 4 OR dno = 5
      ( ) Employee.salary > Director.born
```

---

## Q16. Project π and rename ρ (0.5 pts) · slides 39–40

Use **R2**.

```
  (a) π_{gender,salary}(Employee) — write the result relation (any order):

        gender │ salary
        ───────┼───────
        ______ │ ______
        …

      number of tuples ____      (Employee has 8)

  (b) |π_{gender}(Employee)| = ____      |π_{dno}(Employee)| = ____

  (c) π_{gender,salary}(σ_{salary>30000}(Employee)) = { ________________________ }

  (d) The slide's  ρ_{name,gender,moneywasted}(π_{name,gender,salary}(Employee))
      degree ____    number of tuples ____    attribute names ( ____ , ____ , ____ )

  (e) Mark every rename form that slide 40 lists:
      [ ] ρ_{A′1,…,A′k}(R)     [ ] ρ_{R′}(R)     [ ] ρ_{R′(A′1,…,A′k)}(R)     [ ] ρ(R → R′, *)
```

---

## Q17. Union, intersection, minus on the slide's films (0.6 pts) · slides 12, 41

The slide's ClassicFilm and BlockBuster, already projected on (title, year):

```
  C = π_{title,year}(ClassicFilm)              B = π_{title,year}(BlockBuster)
    ⟨Casablanca, 1942⟩                           ⟨Batman, 1989⟩
    ⟨Batman, 1989⟩                               ⟨Casablanca, 1942⟩
    ⟨RobotMonster, 1989⟩                         ⟨Jaws, 1975⟩
    ⟨Vertigo, 1958⟩                              ⟨Batman, 2022⟩
    ⟨Metropolis, 1927⟩                           ⟨Inception, 2010⟩
```

```
  (a) |C ∪ B| = ____
  (b) C ∩ B   = { ______________________________ }
  (c) C − B   = { ______________________________ }
  (d) B − C   = { ______________________________ }
  (e) π_{title}(B) − π_{title}(C) = { ______________ }

  (f) Mark all that are correct:
      [ ] C ∪ B = B ∪ C
      [ ] C − B = B − C
      [ ] π_{title,year}(Movie) ∪ π_{title}(Series) is a valid union.
      [ ] If Series used the attribute name "released" instead of "year", a ρ would make
          the union applicable.
```

---

## Q18. Cartesian product, theta join, equijoin, natural join (0.6 pts) · slides 42–44

Use **R3**.

```
  (a) |Movie × Director| = ____        degree(Movie × Director) = ____
      (slide 42 writes the tuple count as nR1 * nR2)

  (b) Movie ⋈_{Mdirector=Did} Director = σ_{________}( ______ × ______ )
      number of tuples ____      degree ____      this kind of join is called a(n) ________

  (c) Movie ⋈_{Mdirector=Did AND year>2000} Director       titles { ______________ }

  (d) Movie ⋈_{year<born} Director                          pairs  { ______________ }

  (e) Movie *_{(<Mdirector>),(<Did>)} Director
      degree ____      number of tuples ____
      Write the tuple for Jaws:  ⟨ ________________________ ⟩
```

---

## Q19. Outer joins (0.5 pts) · slide 45

Use **R3**. All joins on `Mdirector = Did`.

```
  (a) |Movie ⋈ Director| = ____     |Movie ⟕ Director| = ____
      |Movie ⟖ Director| = ____     |Movie ⟗ Director| = ____

  (b) Write the one tuple of Movie ⟕ Director that is not in Movie ⋈ Director:

        ⟨ ______ , ______ , ______ , ______ , ______ , ______ ⟩

  (c) Slide 45 says outer joins allow higher join ____________ beyond the matching tuples,
      and that outer-joined tuples are padded with ________.
```

---

## Q20. Division (0.5 pts) · slides 36, 42

Slide 36 lists "+Division" with the set operators; slide 42 calls × the "core operator used to
compose JOIN, DIVIDE etc."

```
  Flew(pilot, shuttle)                       S(shuttle)
  ⟨Behnken,  Endeavour⟩   ⟨Hurley, Crew Dragon⟩       Atlantis
  ⟨Behnken,  Crew Dragon⟩ ⟨Williams, Atlantis⟩        Endeavour
  ⟨Hurley,   Atlantis⟩    ⟨Williams, Starliner⟩
  ⟨Hurley,   Endeavour⟩   ⟨Wilmore, Atlantis⟩
```

```
  (a) Flew ÷ S = { ______________ }

  (b) Flew ÷ {⟨Atlantis⟩} = { ______________ }

  (c) In words, Flew ÷ S returns:
      ( ) pilots who flew at least one of the shuttles in S
      ( ) pilots who flew every shuttle in S
      ( ) pilots who flew only shuttles in S

  (d) Which operators does the construction use?
      [ ] π      [ ] ×      [ ] −      [ ] ℑ
```

---

## Q21. Grouped aggregation ℑ (0.5 pts) · slide 46

The slide's `Dno ℑ COUNT Ssn, AVERAGE Salary(EMPLOYEE)`, new instance:

```
  EMPLOYEE(Ssn, Salary, Dno)
  (111, 30000, 5)  (222, 40000, 5)  (333, 25000, 4)  (444, 46000, 4)
  (555, 38000, 5)  (666, 25000, 4)  (777, 55000, 1)  (888, 26000, 5)
```

```
  (a) Fill in the result (slide's column names):

        Dno │ Count_ssn │ Average_salary
        ────┼───────────┼───────────────
         5  │   ____    │   ________
         4  │   ____    │   ________
         1  │   ____    │   ________

  (b) ℑ MAX Salary(EMPLOYEE)   (no grouping attributes)
      number of tuples ____      value ________

  (c) Dno ℑ SUM Salary(EMPLOYEE) for Dno = 4:  ________
```

---

## Q22. Query trees: evaluate the slide's tree bottom-up (0.6 pts) · slides 36, 47

The slide 47 tree, with small instances:

```
                π_{Pnumber, Dnum, Lname, Address, Bdate}          ◄── root
                               │
                      (3) ⋈_{Mgr_ssn = Ssn}
                         /            \
          (2) ⋈_{Dnum = Dnumber}     EMPLOYEE
              /            \
  (1) σ_{Plocation='Stafford'}   DEPARTMENT
            │
         PROJECT
```

```
  PROJECT(Pnumber, Plocation, Dnum)   DEPARTMENT(Dnumber, Mgr_ssn)   EMPLOYEE(Ssn, Lname, Address, Bdate)
  ( 1, Bellaire,  5)                  (5, 333445555)                 (333445555, Wong,    638 Voss, Houston,    1955-12-08)
  ( 2, Sugarland, 5)                  (4, 987654321)                 (987654321, Wallace, 291 Berry, Bellaire,  1941-06-20)
  ( 3, Houston,   5)                  (1, 888665555)                 (888665555, Borg,    450 Stone, Houston,   1937-11-10)
  (10, Stafford,  4)                                                 (123456789, Smith,   731 Fondren, Houston, 1965-01-09)
  (20, Houston,   1)
  (30, Stafford,  4)
  (40, Stafford,  1)
```

```
  (a) Tuples produced by node (1) ____   by node (2) ____   by node (3) ____

  (b) Write the result relation (root):

        Pnumber │ Dnum │ Lname │ Address │ Bdate
        ────────┼──────┼───────┼─────────┼──────
        …

  (c) On the slide:  leaf = ________________     root = ________________
      evaluation order: ( ) top-down   ( ) bottom-up

  (d) If node (1) were moved above node (2), node (2) would join all of PROJECT with
      DEPARTMENT. Written as σ(×), that join looks at ____ pairs and outputs ____ tuples.
```

---
---

## Answer sheet

```
  Q1  (a) 1 ____ 2 ____   (b) 3 __ 4 __ 5 __ 6 __ 7 __
  Q2  (a) ____  (b) ____  (c) ______________
  Q3  ______________
  Q4  (a) ∪ ____ ∩ ____ X∖Y ____ Y∖X ____  (b) ____ , ____  (c) ____ ____ ____  (d) ______
  Q5  ______________
  Q6  (a) ____ ____  (b) ____  (c) ____ / ____  (d) ________
  Q7  (a) 1 __ 2 __ 3 __ 4 __ 5 __ 6 __  (b) ______  (c) i ____ ii ____
  Q8  (a) ______________  (b) ____
  Q9  (a) ______________  (b) ____ , ____
  Q10 ____
  Q11 a__ b__ c__ d__ e__ f__ g__ h__ i__   j ______ k ______ l ______ / ______
  Q12 (a) __ __ __ , __  (b) __ __ __ , ______  (c) __ __ __  (d) ____
  Q13 (a) 1 ____ 2 ____ 3 ____ 4 ____  (b) ______________
  Q14 ______ ; S__ P__ R__ G__ ×__ ∪__ −__ ÷__ *__
  Q15 (a) ______ , ____  (b) ______ , ____ , ____  (c) ____ ____  (d) ____
  Q16 (a) ____ tuples  (b) ____ ____  (c) ______  (d) __ __ ______  (e) ______
  Q17 (a) ____ (b) ______ (c) ______ (d) ______ (e) ______ (f) ______
  Q18 (a) ____ ____ (b) ______ , ____ ____ ____ (c) ______ (d) ______ (e) ____ ____ ______
  Q19 (a) ____ ____ ____ ____  (b) ______________  (c) ______ ______
  Q20 (a) ______ (b) ______ (c) ____ (d) ______
  Q21 (a) ______________  (b) ____ ____  (c) ____
  Q22 (a) ____ ____ ____  (b) ______  (c) ______ ______ ______  (d) ____ ____
```

---

## Slide coverage

| Slides | Slide topic | Question(s) |
|---|---|---|
| 1 | title | — |
| 2–3 | "Delving deeper": Applications / SQL / Relational Model / RDBMS; math foundations vs operators | Q1 |
| 4 | Motivation: "collected together" vs "reference or analysis" | Q1 |
| 5 | Sets: elements can be sets, no implicit order | Q2 |
| 6 | Membership, multiple occurrences, extensional definitions | Q2 |
| 7 | Infinite / empty sets, comprehensions, intensional definitions | Q1, Q2 |
| 8 | Specification vs actual data (intensional vs extensional) | Q1 |
| 9 | Cardinality; set relationships (inclusion, equality) | Q2, Q3, Q6 |
| 10 | Union, intersection, difference | Q4 |
| 11 | Cartesian product, ChessSquares | Q4 |
| 12 | Commutativity / associativity of set operations | Q4, Q17 |
| 13 | Why sets matter (intension ~ schema & queries, extension ~ states & results) | Q1 |
| 14 | Relation R ⊆ D1 × … × Dn, tuples, attribute domains | Q5 |
| 15 | Relation schema R(A1,…,An), "ID-card", attribute order important | Q5 |
| 16 | Relations in practice: r(R), t.Ai, Mini Quiz | Q5, Q6 |
| 17 | Spaceship example, intension vs extension | Q6 |
| 18 | Database schema S and state DB, IC | Q7 |
| 19 | Three sources of constraints | Q7 |
| 20 | Implicit (data model) constraints and SQL exceptions | Q7 |
| 21 | Explicit (schema) constraints, DDL | Q7, Q8 |
| 22 | Application constraints and how they are declared | Q7 |
| 23 | Section: overview of schema-based constraints | Q8, Q9, Q10 |
| 24 | Domain constraints, atomic values, composite → separate relation | Q8 |
| 25 | Key / superkey, primary key (Person example) | Q9 |
| 26 | Primary key, candidate keys (User example), entity integrity, NULL | Q9, Q11 |
| 27 | Referential integrity, foreign keys | Q10, Q11 |
| 28 | Enforcing IC during INSERT / DELETE / UPDATE | Q11 |
| 29 | INSERT and UPDATE violations and strategies | Q11, Q12 |
| 30 | DELETE violations: reject, set NULL, cascade | Q11, Q12 |
| 31 | Example: Pilot can be NULL (set NULL on delete) | Q12 |
| 32 | Example: Pilot NOT NULL, ON DELETE CASCADE, longer cascade | Q12 |
| 33 | Relational query languages (procedural / declarative, SQL mixes) | Q13 |
| 34 | Section divider "Relational Algebra" (image of σ, π, ∪, −) | Q14 |
| 35 | Motivation for relational algebra, "useful for" | Q13 |
| 36 | Operators ~ functions, unary vs binary, example query tree | Q14, Q20, Q22 |
| 37 | Select σ: notation, conditions, examples | Q15 |
| 38 | Select: degree, selectivity, "select is commutative" | Q6, Q15 |
| 39 | Project π, duplicates discarded | Q16 |
| 40 | Rename ρ: three notations, conforming names | Q16, Q17 |
| 41 | Union, intersection, minus on films; set laws apply | Q17 |
| 42 | Cartesian product: degree n + m, nR1 · nR2 tuples, core of JOIN / DIVIDE | Q18, Q20, Q22 |
| 43 | Join: theta join, equijoin, ⋈ = σ(×) | Q18 |
| 44 | Natural join *, degree(R1) + degree(R2) − k | Q18 |
| 45 | Outer joins ⟕ ⟖ ⟗, NULL padding | Q19 |
| 46 | Grouped aggregation ℑ, Dno ℑ COUNT Ssn, AVERAGE Salary | Q21 |
| 47 | Query trees: leaf = input, root = result, bottom-up | Q22 |
| 48 | Summary | — |
| 49 | Readings | — |
| 50 | Coming next | — |

---

## Answers and explanations

<details><summary>Open only after finishing</summary>

### Q1 — Where the lecture puts the two halves · slides 2–4, 7–8, 13
**Answer:** (a) 1 Relational Model, 2 Relational Algebra. (b) 3 I, 4 I, 5 E, 6 E, 7 I.

Explanation: slide 4 circles "collected together" in pink under **Relational Model** (how data is
structured) and "reference or analysis" in blue under **Relational Algebra** (how data is queried).
Slide 3 says the same thing in boxes: "Mathematical Foundations: Sets → Relations, Schemas,
Constraints" vs "Relational Algebra: Operators + Semantics for Query Execution".

Slide 8 puts both the `SELECT` ("specification of what data we want") and the `CREATE TABLE` on the
**intensional** side, and the `INSERT … VALUES` and the returned table ("…the data") on the
**extensional** side. Slide 13 repeats it: intensional set definitions ~ "DB Schemas & Queries",
extensional ~ "DB Actual States and Results". A comprehension like B = {x | x ∈ ℤ and x > 21} is
the slide 7 example of an intensional definition ("membership based on a criterion").

### Q2 — Sets: elements, duplicates, comprehensions · slides 5–7, 9
**Answer:** (a) 3. (b) 6. (c) apple ∈ A, {orange, apple} ∈ A, {a, a, b} = {a, b, b, b}.

Explanation:

```
  A = { {apple,orange}, {apple}, apple, {apple,apple} }
                                         └── = {apple}  (slide 6: multiple occurrences
                                                          are not important)
  distinct elements: {apple,orange}, {apple}, apple      ⇒ |A| = 3

  B = {x ∈ ℤ | 3 < x ≤ 9} = {4, 5, 6, 7, 8, 9}           ⇒ |B| = 6
```

- `apple ∈ A`: true, `apple` is listed as an element on its own.
- `orange ∈ A`: false. `orange` is inside the element {apple, orange}; it is not itself an element
  of A. Slide 5: "a set is a collection of elements (which can be sets)".
- `{orange, apple} ∈ A`: true. Sets have no implicit order (slide 5), so {orange, apple} =
  {apple, orange}, which is an element.
- B is written as a comprehension, so it is **intensional**, not extensional (slide 7).
- {a, a, b} = {a, b, b, b} = {a, b} is the slide 6 example.

### Q3 — Set relationships: inclusion and equality · slide 9
**Answer:** A, B, D, E, F.

Explanation: Y = {2, 4, 6} (even integers from 1 to 7), Z = {1, 2, 3, 4, 5, 6}, W = {2, 4, 6}.

- A, B: every element of X is in Y and vice versa, so X ⊆ Y and Y ⊆ X, hence X = Y by the slide's
  definition of equality.
- C: false, 1 ∈ Z but 1 ∉ X.
- D: true. Slide 9: "X is a subset of Y ⟺ Y is a superset of X". X = {2,4,6} ⊆ Z = {1,…,6}, so
  Z is a superset of X. C and D point in opposite directions: Z ⊆ X fails, Z ⊇ X holds.
- E: duplicates do not matter (slide 6), W = {2, 4, 6} = X.
- F: ∅ ⊆ X holds vacuously (no x ∈ ∅ can fail the test).
- G: false, 1 ∈ Z but 1 ∉ Y, so Z ⊄ Y and the equality does not follow.

### Q4 — Set operations and their laws · slides 10–12
**Answer:** (a) X ∪ Y = {a, b, c, d, e}, X ∩ Y = {c, d}, X ∖ Y = {a, b}, Y ∖ X = {e}.
(b) 12, no. (c) 30, yes, no. (d) ∪ and ∩.

Explanation: slide 10 defines X ∖ Y as "X without elements in X ∩ Y": {a,b,c,d} minus {c,d} =
{a,b}; Y ∖ X = {c,d,e} minus {c,d} = {e}. The two differ, which is slide 12's "difference is
non-commutative".

```
  |X × Y| = |X| · |Y| = 4 · 3 = 12      |Y × X| = 3 · 4 = 12

  same SIZE, different SETS:  ⟨a,c⟩ ∈ X × Y   but ⟨a,c⟩ ∉ Y × X  (a ∉ Y)
```

Board = 6 · 5 = 30 squares. ⟨c4⟩ has its first component from {a..f} and its second from {1..5}:
member. ⟨4c⟩ puts them in the wrong order: not a member. Slide 12: union and intersection are
commutative and associative; difference and cartesian product are not.

### Q5 — Relations and relation schemas · slides 14–16
**Answer:** A, C, D, F.

Explanation: A, C are slide 14 almost word for word. D is slide 15 ("R(A1, …, An) ~ The 'ID-card'
of a relation ~", dom(Ai) = Di). F is slide 16's notation for the relation state.

- B: false. R is a **subset** (⊆) of the product; it can hold any selection of its tuples,
  including none.
- E: false. Slide 15: "order of schema attributes is conventional but important". What is
  unordered is the set of **tuples** (slide 20), not the attribute positions inside a tuple
  t = ⟨v1, …, vn⟩.

### Q6 — The Spaceship relation in practice · slides 9, 16–17, 38
**Answer:** (a) degree 3, cardinality 6. (b) SpaceX. (c) intension; extension. (d) 18360.

Explanation: degree = number of attributes (slide 38 defines it for σ) = 3; cardinality = number
of elements of the set (slide 9) = 6 tuples. t4 = ⟨Crew Dragon, SpaceX, 2020⟩, so t4.Operator =
SpaceX. Slide 17: "Schema ~ relation **intension**", "relation state / table ~ relation
**extension**".

Slide 16's Mini Quiz answer is |dom(A1)| · |dom(A2)| · … · |dom(An)|:

```
  |SQL.YEAR| = 2155 − 1901 + 1 = 255
  12 · 6 · 255 = 18360
```

### Q7 — Database schema and the three sources of constraints · slides 18–22
**Answer:** (a) 1 Data Model, 2 Data Model, 3 Schema, 4 Schema, 5 Application, 6 Application.
(b) application code checks; assertions / triggers. (c) i False, ii True.

Explanation: slide 20: implicit constraints "originate from the definition of the relational model
itself", i.e. "no duplicate tuples" and "no implicit ordering" (items 1, 2). Slide 21: explicit
schema constraints are "domain, key, NULL and entity & referential integrity", declared in DDL
(items 3, 4). Slide 22: application constraints "cannot be derived from the schema", like the
slide's "a MSc student cannot register more than 120 credits" (items 5, 6 compare across tuples
or relations and are not expressible as domain/key/FK).

(b) Slide 22 lists "application code checks (e.g., in Java)" and "Assertions / Triggers in certain
databases". A PRIMARY KEY clause is a schema constraint, and "derived from the schema" is the
opposite of the slide's definition.

(c) i is false: slide 20's exceptions are that SQL allows duplicates in query results (bag
semantics) and ordering on demand. ii is slide 18: r satisfies all constraints in IC, ∀r ∈ DB.

### Q8 — Domain constraints · slides 21, 23–24
**Answer:** (a) 1961, 'Virgin Galactic', 2020-05-30. (b) the separate relation Crew(MissionCode,
AstronautName).

Explanation: slide 24: "Domains are strictly defined as sets of atomic values. Examples: string,
long integer, date". A set {SpaceX, NASA}, a value-with-unit like the slide's 50"kmh" and a tuple
containing a set like ⟨3,44,blue,{orange}⟩ are all listed by the slide as **not valid values**.
The slide's convention: "Composite types / objects are defined as separate relations". Packing
names into one string fakes atomicity and still hides a composite value.

### Q9 — Key constraints and entity integrity · slides 25–26
**Answer:** (a) A, D, F. (b) 8 superkeys, 1 candidate key.

Explanation:

- A: slide 25 uses exactly {ssn, name} as its example of a key/superkey.
- B: false. "A Primary Key is a chosen key with a **minimal** set of attributes"; {ssn} is a
  proper subset that is already a key.
- C: false, two people may share name and address.
- D: slide 26: "Other minimal 'Candidate' keys are also possible, e.g. User(username, email, age,
  gender), (email can be candidate key)".
- E: false. Entity integrity: "NULL is not permitted for any of their values" (of the primary
  key); other columns do not compensate.
- F: slide 26 word for word.

Count: a superkey is any attribute set that contains ssn. The other three attributes are free:
2³ = 8. The only minimal one is {ssn}, so 1 candidate key.

### Q10 — Foreign keys · slide 27
**Answer:** the second option.

Explanation: slide 27: FKs are "pointers to tuples in other relations", "matching PK attributes",
and a FK from R1 to R2 can "be NULL or refer to an existing tuple in R2". The first option
contradicts the NULL case (slide 31: "Pilot can be NULL"). The third describes a dangling pointer,
which is exactly what referential integrity forbids. A FK is in R1 but does not have to be R1's
primary key (Mission.Pilot is not Mission's PK).

### Q11 — Which constraint does each operation violate? · slides 28–30
**Answer:** a N, b K, c E, d R, e D, f N, g R, h N, i R. j referential integrity. k reject the
INSERT. l set the FK to NULL; "wrong FK".

Explanation (each run against an SQLite copy of R1 with foreign keys on):

```
  a  new code, Hurley and Crew Dragon exist                     ─► none
  b  Code 'Endeavour' already exists                            ─► key
  c  Code is the PK and is NULL                                 ─► entity integrity
  d  'Wilmore' ∉ Astronaut and 'Starliner' ∉ Spaceship          ─► referential (twice)
  e  'nineteen sixty-two' ∉ SQL.YEAR                            ─► domain
  f  Pilot may be NULL (slide 31)                               ─► none
  g  Endeavour still points at 'Crew Dragon'                    ─► referential
  h  no Mission references Soyuz                                ─► none
  i  Vostok-1 references Gagarin                                ─► referential
```

Slide 29: "INSERT: can violate any constraint. Strategy: reject". "UPDATE: can violate any
constraint. Strategy: reject … or set NULL in case of referential integrity violation (unset FK is
better than wrong FK)". Slide 30: DELETEs "can only violate referential integrity constraints"
(h shows a delete that violates nothing; i shows the one kind it can violate).

### Q12 — Reject, set NULL, cascade · slides 29–32
**Answer:** (a) 3, 4, 5; 2 missions with NULL pilot. (b) 3, 2, 2; {E3, E5}. (c) 4, 4, 5.
(d) the DELETE fails and nothing changes.

Explanation (verified by running all four declarations in SQLite):

```
  (a) SET NULL   Behnken deleted ─► DM-2.Pilot = NULL, DM-3.Pilot = NULL
                 Astronaut 4−1 = 3   Mission 4   Experiment 5     (slide 31)

  (b) CASCADE    Behnken deleted ─► DM-2, DM-3 deleted
                                 ─► E1, E2 (DM-2) and E4 (DM-3) deleted   ◄── the "longer cascade"
                 Astronaut 3   Mission 4−2 = 2   Experiment 5−3 = 2      (slide 32)
                 survivors: E3 (CFT), E5 (C-1)

  (c) no clause  the delete would leave DM-2, DM-3 dangling ─► rejected (slide 30 strategy 1)
                 Astronaut 4   Mission 4   Experiment 5
```

(d) The SET NULL action tries to write NULL into a NOT NULL column, so the whole statement fails.
This is why slide 32 pairs "Pilot – Not Null" with "On delete Cascade": if the FK cannot be unset,
cascade (or reject) are the only options left.

### Q13 — Relational query languages · slides 33, 35
**Answer:** (a) 1 P-imp, 2 P-fun, 3 Decl, 4 Mix. (b) under the hood; query complexity; encodes how
databases model and optimise data operations.

Explanation: slide 33 files Relational Algebra under **procedural / functional** ("side-effect-free
functions on data"), Relational Calculus under **declarative** ("model-centric, restricted to data
model"), and says SQL "combines several of the above categories" (Relational Algebra + Calculus →
QUEL → SEQUEL → SQL). Slide 35: "Relational Algebra is procedural, i.e., order of operations
('how') matters!", so the "declarative" option is wrong. The slide says nothing about disk pages.

### Q14 — Unary and binary operators · slides 34, 36
**Answer:** "Operators ~ Functions". U: Select, Project, Rename, Group Aggregation. B: Cartesian
Product, Union, Difference, Division, Natural Join.

Explanation: slide 36 draws unary operators as one domain mapped to dom(R′) and binary operators
as two input domains combined into dom(R′). It lists Group Aggregation under **unary** (one input
relation, grouped), and Division with the set operators under **binary**. The section divider
(slide 34) shows the symbols σ, π, ∪, − that the following slides define.

### Q15 — Select σ · slides 37–38
**Answer:** (a) {Ada, Cleo, Dan, Gia}, 1/2. (b) {Ada, Cleo, Gia}, 3/8, degree 4. (c) 3 and 3.
(d) `Employee.salary > Director.born`.

Explanation:

```
  salary > 30000 :  Ada 42000 ✓  Ben 28000 ✗  Cleo 42000 ✓  Dan 38000 ✓
                    Eve 25000 ✗  Finn 30000 ✗ (not > 30000)  Gia 51000 ✓  Hal 28000 ✗
                    4 of 8  ⇒ selectivity 4/8 = 0.5

  … AND gender = female :  Ada, Cleo, Gia   ⇒ 3/8 = 0.375
```

Slide 38: degree is "same as input relation" (4 attributes); selectivity is the "fraction of tuples
selected from input relation". "Select is commutative": filtering first on gender (Ada, Cleo, Eve,
Gia) then on salary gives the same 3 tuples as the other order. (d) Slide 37: the condition may use
"comparison operators, attributes of the **selected** relation + boolean operators"; Director is
not the selected relation.

### Q16 — Project π and rename ρ · slides 39–40
**Answer:** (a) {⟨female, 25000⟩, ⟨female, 42000⟩, ⟨female, 51000⟩, ⟨male, 28000⟩, ⟨male, 30000⟩,
⟨male, 38000⟩}, 6 tuples. (b) 2, 3. (c) {⟨female, 42000⟩, ⟨female, 51000⟩, ⟨male, 38000⟩}.
(d) degree 3, 8 tuples, (name, gender, moneywasted). (e) the first three.

Explanation: slide 39: "Relational Algebra operates on sets (no duplicates). Duplicate tuples are
discarded."

```
  8 projected pairs:  (F,42000) (M,28000) (F,42000) (M,38000)
                      (F,25000) (M,30000) (F,51000) (M,28000)
                      └ Ada = Cleo ┘   └ Ben = Hal ┘   two duplicates removed
  8 − 2 = 6 tuples
```

π_gender gives {female, male}; π_dno gives {1, 4, 5}. In (c), σ leaves Ada, Cleo, Dan, Gia;
Ada and Cleo collapse to one ⟨female, 42000⟩. In (d), names are distinct, so no duplicates
appear and all 8 tuples survive; ρ only changes the third attribute name. Slide 40 lists exactly
three rename notations and gives their purpose: "conforming attribute names in UNION, JOIN".

### Q17 — Union, intersection, minus · slides 12, 41
**Answer:** (a) 8. (b) {⟨Batman, 1989⟩, ⟨Casablanca, 1942⟩}. (c) {⟨Metropolis, 1927⟩,
⟨RobotMonster, 1989⟩, ⟨Vertigo, 1958⟩}. (d) {⟨Batman, 2022⟩, ⟨Inception, 2010⟩, ⟨Jaws, 1975⟩}.
(e) {Inception, Jaws}. (f) C ∪ B = B ∪ C; the ρ statement.

Explanation:

```
  |C ∪ B| = |C| + |B| − |C ∩ B| = 5 + 5 − 2 = 8

  (e)  π_title(B) = {Batman, Casablanca, Jaws, Inception}
       π_title(C) = {Casablanca, Batman, RobotMonster, Vertigo, Metropolis}
       difference = {Jaws, Inception}
       ⟨Batman, 2022⟩ was in B − C, but its TITLE also occurs in C, so it disappears.
```

Slide 41: union is "applicable when the schemata of R1 and R2 match (rename to match)", and
intersection / minus have the "same matching requirement". (title, year) vs (title) do not match.
A ρ on "released" → "year" makes them match. "Commutativity + Associativity properties from Set
Theory also apply here" means ∪ and ∩ commute; minus does not, as (c) ≠ (d) shows.

### Q18 — Cartesian product and joins · slides 42–44
**Answer:** (a) 20, 6. (b) σ_{Mdirector=Did}(Movie × Director), 4 tuples, degree 6, equijoin.
(c) {Inception, Dunkirk}. (d) {⟨Vertigo, Nolan⟩}. (e) degree 5, 4 tuples,
⟨Jaws, 1975, D2, Spielberg, 1946⟩.

Explanation:

```
  |Movie × Director| = 5 · 4 = 20         degree = n + m = 3 + 3 = 6
```

⚠️ Slide 42 labels the tuple count nR1 * nR2 as "arity". In the textbooks "arity" means the number
of attributes (the degree). Use the slide's formula; just do not confuse the two numbers.

Slide 43: "Movie ⋈_{Mdirector=Did} Director = σ_{Mdirector=Did}(Movie × Director)", and a
condition that "is just matching attributes (=)" is an **EquiJoin**; any other condition is a
**Theta Join**. Matching pairs: Inception–D1, Dunkirk–D1, Jaws–D2, Vertigo–D3; Alien (D5) has no
director, Bigelow (D4) has no movie. 4 tuples, degree still 6.

(c) adds year > 2000: Inception (2010), Dunkirk (2017). (d) checks all 20 pairs for year < born;
only Vertigo (1958) < Nolan (1970). Hitchcock was born 1899, so Vertigo–Hitchcock fails.

(e) Slide 44: the matching attributes "appear only once in resulting relation R′"; degree =
degree(R1) + degree(R2) − k = 3 + 3 − 1 = 5. Same 4 matches, with Did dropped.

### Q19 — Outer joins · slide 45
**Answer:** (a) 4, 5, 5, 6. (b) ⟨Alien, 1979, D5, NULL, NULL, NULL⟩. (c) selectivity; NULL.

Explanation:

```
  inner ⋈ : 4 matches
  ⟕ : 4 + Alien (no director)                      = 5
  ⟖ : 4 + Bigelow (no movie)                       = 5
  ⟗ : 4 + Alien + Bigelow                          = 6
```

Slide 45: inner joins keep "only tuples that satisfy a conditional match for both relations";
"Outer Joins allow higher join selectivity beyond the matching tuples"; "Outer Joined tuples are
padded with NULL (i.e., attributes of R2 in outer joined tuples of R1 for ⟕)". So the three
Director attributes of the Alien tuple are NULL.

### Q20 — Division · slides 36, 42
**Answer:** (a) {Hurley}. (b) {Hurley, Williams, Wilmore}. (c) pilots who flew every shuttle in S.
(d) π, ×, −.

Explanation: the deck only names division (slide 36) and says it is composed from × (slide 42).
The construction below is the textbook one (E&N §8.3.4), which uses exactly those operators:

```
  T1 = π_pilot(Flew)            = {Behnken, Hurley, Williams, Wilmore}
  T1 × S                         = 4 · 2 = 8 pairs
  (T1 × S) − Flew                = {⟨Behnken, Atlantis⟩, ⟨Williams, Endeavour⟩,
                                    ⟨Wilmore, Endeavour⟩}         ◄── the missing pairs
  T2 = π_pilot(that)             = {Behnken, Williams, Wilmore}
  Flew ÷ S = T1 − T2             = {Hurley}
```

With S = {Atlantis} only Behnken is missing a pair, so the result is {Hurley, Williams, Wilmore}.
"Flew at least one shuttle in S" would give all four pilots, which is why (c)'s first option is a
trap. ℑ is not needed.

### Q21 — Grouped aggregation ℑ · slide 46
**Answer:** (a) 5 → 4, 33500; 4 → 3, 32000; 1 → 1, 55000. (b) 1 tuple, 55000. (c) 96000.

Explanation:

```
  Dno 5: 30000 + 40000 + 38000 + 26000 = 134000,  count 4,  134000 / 4 = 33500
  Dno 4: 25000 + 46000 + 25000         =  96000,  count 3,   96000 / 3 = 32000
  Dno 1: 55000                         =  55000,  count 1,   55000
```

The notation is `<grouping attributes> ℑ <function list>` (slide 46); the result has one tuple per
group, with the grouping attribute plus one column per function (Dno, Count_ssn, Average_salary).
With no grouping attribute the whole relation is one group, so MAX gives a single tuple ⟨55000⟩.
The slide's own table (33250, 31000, 55000) uses a different instance.

### Q22 — Query trees · slides 36, 47
**Answer:** (a) 3, 3, 3. (b) ⟨10, 4, Wallace, 291 Berry, Bellaire, 1941-06-20⟩, ⟨30, 4, Wallace,
291 Berry, Bellaire, 1941-06-20⟩, ⟨40, 1, Borg, 450 Stone, Houston, 1937-11-10⟩. (c) leaf = input
relation, root = query result, bottom-up. (d) 21 pairs, 7 tuples.

Explanation (traced by script):

```
  (1) σ Plocation='Stafford'   PROJECT 7 → {10, 30, 40}                         3 tuples
  (2) ⋈ Dnum=Dnumber           10→Dept 4, 30→Dept 4, 40→Dept 1                  3 tuples
  (3) ⋈ Mgr_ssn=Ssn            Dept 4 → 987654321 Wallace, Dept 1 → 888665555 Borg
                                                                                3 tuples
  root π                        keeps Pnumber, Dnum, Lname, Address, Bdate     3 tuples
```

Slide 47: "Bottom Up Evaluation / Traversal", "Leaf = Input Relation", "Root = Query Result", and
"A Query Tree encapsulates the order of operations". (d) Without the selection first, node (2)
would be σ_{Dnum=Dnumber}(PROJECT × DEPARTMENT): 7 · 3 = 21 pairs, of which 7 match (every
project has a department), instead of 3 · 3 = 9 pairs giving 3. That gap is why the order matters
(revisited in lecture 8).

</details>

---

## What this lecture wants you to remember

```
  1.  A relation is a SUBSET of D1 × … × Dn; its tuples are unordered and unique.
  2.  Schema = intension (the "ID-card"); state/table = extension. Attribute ORDER matters.
  3.  Max possible tuples = |dom(A1)| · … · |dom(An)|; degree = #attributes, cardinality = #tuples.
  4.  Constraints come from 3 places: data model (implicit), schema (DDL), application (code/triggers).
  5.  Domains are ATOMIC; composite things become separate relations.
  6.  Primary key = chosen MINIMAL key; no part of it may be NULL (entity integrity).
  7.  A FK is NULL or points at an EXISTING tuple. DELETE can only break referential integrity.
  8.  INSERT violation → reject. UPDATE → reject or set NULL. DELETE → reject, set NULL, or cascade.
  9.  RA is procedural/functional: order matters. σ keeps degree and commutes; π drops duplicates.
 10.  |R1 × R2| = nR1 · nR2 (slide's "arity"), degree n + m; ⋈_c = σ_c(×); natural join degree − k.
 11.  ∪ ∩ − need matching schemata (ρ to match); ∪ and ∩ commute, − does not.
 12.  Query tree: leaves = input relations, root = result, evaluated bottom-up.
```
