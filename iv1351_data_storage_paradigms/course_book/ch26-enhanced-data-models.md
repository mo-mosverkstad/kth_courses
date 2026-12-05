# Chapter 26 — Enhanced Data Models: Active, Temporal, Spatial, Multimedia, and Deductive Databases

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 11: Advanced Database Models, Systems, and Applications · pp. 961–1020
> **IV1351 relevance:** Outside the core IV1351 syllabus; the active-database (trigger) section extends the triggers of Chapter 7.

## At a glance

- Advanced applications share common needs that can be packaged as optional DBMS modules (Informix "data blades", Oracle "cartridges") instead of being reprogrammed per application (p. 961).
- Active databases specify event-condition-action (ECA) rules; SQL triggers (SQL-99 and later) are the commercial form of such rules (pp. 962–974).
- Temporal databases keep history along valid time, transaction time, or both (bitemporal), via tuple versioning (relational) or attribute versioning (object) (pp. 974–987).
- Spatial databases add spatial data types, operators, query types (range, nearest neighbour, spatial join) and multidimensional indexes such as R-trees (pp. 987–994).
- Multimedia databases need content-based retrieval built on feature extraction from images, video, audio and text (pp. 994–999).
- Deductive databases use Datalog rules (Horn clauses) to infer new facts, including recursive ones, and can be evaluated with relational operations (pp. 999–1012).

## Section by section

### 26.1 Active Database Concepts and Triggers

- Triggers specify certain types of active rules; they exist in Oracle, DB2 and SQL Server and are part of SQL-99. The book uses Oracle syntax because it is close to the standard (p. 963).
- 26.1.1 Generalized Model for Active Databases and Oracle Triggers
  - ECA model: the event (usually an update, possibly a temporal or external event), an optional condition, and an action (SQL statements, a transaction or an external program) (pp. 963–964).
  - Running example: a simplified COMPANY schema where DEPARTMENT.Total_sal is a derived attribute maintained by R1–R4 on insert, salary update, Dno update and delete (Fig. 26.1–26.2, pp. 964–966).
  - Oracle syntax: `CREATE TRIGGER`, `AFTER`/`BEFORE`, `ON <table>`, optional `FOR EACH ROW`, optional `WHEN` condition, PL/SQL action; `NEW` and `OLD` refer to affected tuples (p. 965).
  - Omitting `FOR EACH ROW` gives a statement-level trigger; `NEW`/`OLD` only work in row-level triggers (p. 967).
- 26.1.2 Design and Implementation Issues for Active Databases
  - Rules can be activated, deactivated and dropped by name, grouped into rule sets, and triggered explicitly with `PROCESS RULES` (p. 968).
  - Before, after and instead of triggers; instead of triggers turn view updates into base-relation updates (p. 968).
  - Rule consideration (condition evaluation) is immediate, deferred (end of transaction) or detached (separate transaction); execution has the same three options, and most systems execute immediately (p. 969).
  - Oracle: immediate consideration and execution. STARBURST: deferred consideration, statement-level only (p. 969).
  - Open problems: verifying that a rule set is consistent and guaranteeing termination (Fig. 26.4, pp. 969–970).
- 26.1.3 Examples of Statement-Level Active Rules in STARBURST
  - `CREATE RULE ... ON ... WHEN <events> IF <condition> THEN <actions>`; events are `INSERTED`, `DELETED`, `UPDATED` (p. 970).
  - Transition tables `INSERTED`, `DELETED`, `NEW-UPDATED`, `OLD-UPDATED` are used as a whole, so actions need `EXISTS` and `SUM` (Fig. 26.5, p. 971).
  - Triggered rules form a conflict set evaluated at `COMMIT WORK`; rules can be ordered; transition tables hold the net effect of the transaction (p. 972).
- 26.1.4 Potential Applications for Active Databases
  - Notification (furnace temperature alarm), integrity constraints and business rules (GPA alert, prerequisite check) (p. 973).
  - Maintaining derived data and materialized views, view updates via instead of triggers, replica consistency (p. 973).
- 26.1.5 Triggers in SQL-99
  - `FOR EACH ROW` or `FOR EACH STATEMENT`; `REFERENCING` names old/new rows (`OLD ROW AS O, NEW ROW AS N`) or tables (`OLD TABLE AS O, NEW TABLE AS N`) (Fig. 26.6, pp. 973–974).

### 26.2 Temporal Database Concepts

- Most applications have temporal aspects (healthcare, insurance, reservations, scientific data), usually implemented in application code rather than by the DBMS (p. 974).
- 26.2.1 Time Representation, Calendars, and Time Dimensions
  - Time is an ordered sequence of points at an application-chosen granularity; the minimal unit is a chronon, and events within one chronon count as simultaneous (p. 975).
  - SQL types: `DATE`, `TIME`, `TIMESTAMP`, `INTERVAL` (relative duration), `PERIOD` (anchored duration) (p. 975).
  - Point events/facts vs duration events/facts; a period [start, end] is a closed interval of all points in between (p. 976).
  - Time dimensions: valid time (real world), transaction time (system clock when stored), bitemporal (both), plus user-defined time (pp. 976–977).
- 26.2.2 Incorporating Time in Relational Databases Using Tuple Versioning
  - Valid time relations add `Vst`/`Vet`; an update closes the current version and creates a new one; `now` marks the current version (pp. 977–978).
  - Updates are proactive, retroactive or simultaneous; deletes close the current version; the key becomes (Ssn, Vst) (p. 979).
  - Transaction time relations add `Tst`/`Tet`, with `uc` (until changed) for current tuples; also called a rollback database (pp. 979–980).
  - Bitemporal relations change only `Tet` physically; an update inserts two new versions and closes the old one (pp. 980–982).
  - Storage options: current table plus history table, a table for corrections, vertical partitioning into temporal normal form (needs the costly temporal intersection join); bitemporal databases are append-only (p. 982).
- 26.2.3 Incorporating Time in Object-Oriented Databases Using Attribute Versioning
  - One complex object holds all changes; each time-varying attribute is a list of <Valid_start_time, Valid_end_time, Value>, so attributes change asynchronously (Fig. 26.10, pp. 983–984).
  - A lifespan attribute gives the object's existence; attribute periods must lie within it; bitemporal versions have five components (p. 984).
- 26.2.4 Temporal Querying Constructs and the TSQL2 Language
  - Pure time conditions and attribute-and-time conditions; period operators such as INCLUDES, OVERLAPS, BEFORE, MEETS_BEFORE (pp. 984–985).
  - Union/intersection of periods yields temporal elements; adjacent or intersecting periods are coalesced (p. 985).
  - `AS_OF T` queries a past database state; TSQL2 extends `CREATE TABLE` with `AS VALID STATE/EVENT <granularity> [AND TRANSACTION]` or `AS TRANSACTION` (p. 986).
- 26.2.5 Time Series Data
  - Values recorded at a predefined sequence of time points, a special kind of valid event data (daily closing stock prices) (p. 986).
  - Queries are temporal aggregations to coarser granularity; specialized time series systems lack SQL power, so DBMSs added extensions (Oracle time cartridge, Informix time series data blade) (p. 987).

### 26.3 Spatial Database Concepts

- 26.3.1 Introduction to Spatial Databases
  - Store objects in multidimensional space and their spatial relationships (maps, GIS, meteorology); B+-trees cannot order multidimensional coordinates (pp. 987–988).
  - Analysis types: measurements, spatial analysis/statistics, flow, location, terrain (DTM/DEM), search (Table 26.1, p. 988).
- 26.3.2 Spatial Data Types and Models
  - Map data (points, lines, polygons), attribute data (descriptive data on features), image data (raster, e.g. satellite images) (pp. 989–990).
  - Field models for continuous data (elevation, temperature) vs object models for networks, parcels, buildings (p. 990).
- 26.3.3 Spatial Operators and Spatial Queries
  - Topological (invariant under rotation, translation, scaling; e.g. inside), projective (e.g. convex hull) and metric (e.g. distance, length) operators; dynamic operators create, destroy, update (pp. 990–991).
  - Query types: range, nearest neighbour (k-NN), spatial join/overlay (p. 991).
- 26.3.4 Spatial Data Indexing
  - Either specialized structures (grid files, R-trees, spatial join indexes) or space filling curves that map 2-D to 1-D for B+-trees (p. 991).
  - Fixed grid, R-tree over minimum bounding rectangles, quadtrees, and spatial join indexes modelled as a bipartite graph (pp. 992–993).
- 26.3.5 Spatial Data Mining
  - Spatial classification (location prediction), spatial association over spatial predicates and colocation rules, spatial clustering (DBSCAN, DENCLUE) (pp. 993–994).
- 26.3.6 Applications of Spatial Data
  - Geography, urban planning, climate, genomics and bioinformatics; spatial outlier detection (one new house among old ones) (p. 994).

### 26.4 Multimedia Database Concepts

- Content-based retrieval locates sources containing objects or activities; contents come from automatic analysis or manual cataloguing (p. 995).
- Images: m by n pixel grids, compressed (GIF, JPEG, MPEG via DFT, DCT, wavelets), segmented by a homogeneity predicate; similarity via a distance function or the more general transformation approach (pp. 995–996).
- Video: segments of contiguous frames indexed with frame segment trees. Text: keywords minus stopwords, SVD, TV-trees (p. 996).
- 26.4.1 Automatic Analysis of Images
  - Low-level features: color (histograms; HSV preferred to RGB), texture (texels; contrast, regularity, coarseness, directionality), shape (segmentation or edge detection; Fourier descriptors, moment invariants) (pp. 996–997).
- 26.4.2 Object Recognition in Images
  - Identify objects despite changes in viewpoint, size or rotation, using transformation-invariant interest points (p. 998).
  - SIFT keypoints (invariant to scale and rotation) matched by Euclidean distance; RIFT is a rotation-invariant generalization (p. 998).
- 26.4.3 Semantic Tagging of Images
  - Automatic tag generation from content; ontologies (OWL), taxonomies and concept hierarchies reconcile vocabularies (pp. 998–999).
- 26.4.4 Analysis of Audio Data Sources
  - Speech, music, other audio; must be digitized; hardest medium to index. Speech uses text-based indexing via speech recognition; music uses content-based indexing on intensity, pitch, timbre, rhythm (p. 999).

### 26.5 Introduction to Deductive Databases

- 26.5.1 Overview of Deductive Databases
  - Declarative rules plus an inference engine; related to domain relational calculus and Prolog; Datalog is the database variant (pp. 999–1000).
  - Facts are tuples without attribute names (meaning by position); rules resemble views but may be recursive (p. 1000).
  - Prolog: backward chaining, top-down, order-sensitive. Datalog: bottom-up techniques for large data (p. 1000).
- 26.5.2 Prolog/Datalog Notation
  - Constants start lowercase, variables uppercase; rule `head :- body`; commas mean AND; several rules with the same head mean OR (pp. 1000–1002).
  - Basic Datalog does not allow arithmetic functions as arguments, unlike Prolog (p. 1002).
- 26.5.3 Datalog Notation
  - Atomic formulas p(a1, ..., an) with arity n; built-in comparison predicates; positive and negative (`not`) literals (pp. 1002–1003).
- 26.5.4 Clausal Form and Horn Clauses
  - Clausal form: all variables universally quantified; clauses are disjunctions of literals joined by AND (p. 1003).
  - Horn clause: at most one positive literal; maps to a rule `Q :- P1, ..., Pn` or a headless constraint (p. 1004).
  - A Datalog query is a program (finite set of rules) plus a literal; Datalog answers set-at-a-time, Prolog one answer at a time (pp. 1004–1005).
- 26.5.5 Interpretations of Rules
  - Proof-theoretic: facts are ground axioms, rules deductive axioms, answers via theorem proving (Fig. 26.12, p. 1005).
  - Model-theoretic: an interpretation is a model if rules are never violated; the minimal model gives the meaning (Fig. 26.13, pp. 1005–1007).
  - With negation the two diverge and many minimal models are possible; Prolog defines meaning computationally (p. 1007).
- 26.5.6 Datalog Programs and Their Safety
  - Fact-defined predicates (base relations) vs rule-defined predicates (views) (p. 1007).
  - Safe means a finite set of facts; undecidable in general; a rule is safe if all its variables are limited (pp. 1007–1010).
- 26.5.7 Use of Relational Operations
  - Select, project, union, intersection, difference, Cartesian product and join as rules (Fig. 26.16); Datalog's extra power is recursion; set semantics remove duplicates in Datalog but not in Prolog (p. 1010).
- 26.5.8 Evaluation of Nonrecursive Datalog Queries
  - Bottom-up evaluation from base relations, translated into relational algebra and optimized (pp. 1010–1011).
  - Predicate dependency graph: no cycle means nonrecursive; compute dependencies in partial order and union the rules with the same head (pp. 1011–1012).

### 26.6 Summary

- Recaps the five areas; deductive systems such as LDL or VALIDITY did not become widely commercially available (pp. 1012–1014).

## Key terms

| Term | Meaning |
|---|---|
| ECA rule | Active rule made of an event, an optional condition and an action (p. 963) |
| Row-level trigger | Fires once per affected tuple (`FOR EACH ROW`); may use NEW/OLD (p. 967) |
| Statement-level trigger | Fires once per triggering statement; uses transition tables as a whole (p. 967) |
| Immediate consideration | Condition evaluated in the same transaction right away (before, after or instead of the event) (p. 969) |
| Deferred consideration | Condition evaluated at the end of the triggering transaction (p. 969) |
| Detached consideration | Condition evaluated in a separate transaction spawned by the triggering one (p. 969) |
| Rule activation/deactivation | Commands to enable, disable or drop rules by name; a deactivated rule is not triggered (p. 968) |
| Rule set | Named group of rules activated, deactivated or dropped together (p. 968) |
| Termination / consistency | Rules must not trigger each other forever, nor contradict each other (p. 969) |
| Valid time | Time when a fact is true in the real world (p. 976) |
| Transaction time | System time when information is stored in the database (p. 976) |
| Bitemporal database | Uses both valid and transaction time (p. 976) |
| Time granularity / chronon | Minimal time unit chosen for the application; events within it are simultaneous (p. 975) |
| Tuple versioning | New tuple version per change, with Vst/Vet and/or Tst/Tet (p. 977) |
| Attribute versioning | Each time-varying attribute holds its own list of timestamped values (p. 983) |
| now / uc | End values of the current valid-time and transaction-time versions (pp. 978, 980) |
| Proactive / retroactive update | Applied before / after it becomes effective in the real world (p. 979) |
| Temporal element / coalescing | Set of disjoint, non-adjacent periods; merging adjacent or overlapping periods (p. 985) |
| Temporal querying | Selections with pure time or attribute-and-time conditions, `AS_OF`, TSQL2 (pp. 984–986) |
| Time series | Values recorded at predefined time points; queried by temporal aggregation (p. 986) |
| Spatial data types | Points, lines, polygons (map data), plus attribute and raster image data (p. 989) |
| Spatial operators | Topological, projective and metric (static); create, destroy, update (dynamic). Direction is measured by metric operators (p. 990) |
| Range / nearest neighbour / spatial join query | Objects within an area; the closest object(s); pairs satisfying a spatial condition (p. 991) |
| R-tree / MBR | Height-balanced B+-tree extension indexing minimum bounding rectangles (p. 992) |
| Quadtree | Recursively divides space into equally sized areas (p. 992) |
| Spatial data mining | Spatial classification, association/colocation and clustering (p. 993) |
| Multimedia data | Images, video, audio and documents (p. 994) |
| Content-based retrieval | Retrieval by objects or activities a source contains (p. 995) |
| Feature extraction | Computing color, texture, shape or SIFT keypoint features for similarity (pp. 996–998) |
| Datalog | Prolog variant for databases with set-at-a-time, bottom-up oriented evaluation (p. 1000) |
| Facts / rules / queries | Ground predicates; `head :- body` derivations; predicates with variables or constants to answer (pp. 1000–1002) |
| Horn clause | Clause with at most one positive literal; the form of every Datalog rule (p. 1004) |
| Bottom-up / top-down evaluation | Start from base facts (Datalog) vs backward chaining from goals (Prolog) (p. 1000) |
| Safe rule | All variables are limited, so the rule yields a finite set of facts (p. 1010) |
| Negation in rules | `NOT` literals break the match between proof- and model-theoretic meaning and allow several minimal models; the chapter does not use the term "stratified negation" (p. 1007) |

## Highlights — must know

### Active databases: the ECA model in Oracle

Total_sal maintenance (Fig. 26.2, p. 966). R1 and R2 have conditions; R3 has none because both the old and the new department must be adjusted.

```sql
-- R1
CREATE TRIGGER Total_sal1
AFTER INSERT ON EMPLOYEE
FOR EACH ROW
WHEN ( NEW.Dno IS NOT NULL )
  UPDATE DEPARTMENT
  SET Total_sal = Total_sal + NEW.Salary
  WHERE Dno = NEW.Dno;

-- R2
CREATE TRIGGER Total_sal2
AFTER UPDATE OF Salary ON EMPLOYEE
FOR EACH ROW
WHEN ( NEW.Dno IS NOT NULL )
  UPDATE DEPARTMENT
  SET Total_sal = Total_sal + NEW.Salary - OLD.Salary
  WHERE Dno = NEW.Dno;

-- R3
CREATE TRIGGER Total_sal3
AFTER UPDATE OF Dno ON EMPLOYEE
FOR EACH ROW
BEGIN
  UPDATE DEPARTMENT SET Total_sal = Total_sal + NEW.Salary WHERE Dno = NEW.Dno;
  UPDATE DEPARTMENT SET Total_sal = Total_sal - OLD.Salary WHERE Dno = OLD.Dno;
END;

-- R5: call an external procedure
CREATE TRIGGER Inform_supervisor1
BEFORE INSERT OR UPDATE OF Salary, Supervisor_ssn ON EMPLOYEE
FOR EACH ROW
WHEN ( NEW.Salary > ( SELECT Salary FROM EMPLOYEE
                      WHERE Ssn = NEW.Supervisor_ssn ) )
  inform_supervisor(NEW.Supervisor_ssn, NEW.Ssn);
```

R4 (`AFTER DELETE`, `WHEN (OLD.Dno IS NOT NULL)`) subtracts `OLD.Salary`. R3 works even if Dno is NULL, because no department matches (p. 967). `UPDATE EMPLOYEE SET Salary = 1.1 * Salary WHERE Dno = 5;` fires a row-level R2 once per row, a statement-level rule once (p. 967). Termination problem (Fig. 26.4, p. 970):

```sql
CREATE TRIGGER T1 AFTER INSERT ON TABLE1 FOR EACH ROW
  UPDATE TABLE2 SET Attribute1 = ... ;
CREATE TRIGGER T2 AFTER UPDATE OF Attribute1 ON TABLE2 FOR EACH ROW
  INSERT INTO TABLE1 VALUES ( ... );   -- the two rules trigger each other forever
```

### Design and implementation options

| Dimension | Options | Oracle | STARBURST |
|---|---|---|---|
| Timing vs event | before, after, instead of | before or after | deferred to transaction end |
| Consideration | immediate, deferred, detached | immediate | deferred (COMMIT WORK or PROCESS RULES) |
| Execution | immediate, deferred, detached | immediate | ordered conflict set |
| Granularity | row-level, statement-level | both | statement-level only |
| Event / condition clause | | `AFTER INSERT ...` / `WHEN` | `WHEN INSERTED` / `IF` |

### Statement-level rules (STARBURST, Fig. 26.5, p. 971)

```sql
CREATE RULE Total_sal1 ON EMPLOYEE
WHEN INSERTED
IF   EXISTS ( SELECT * FROM INSERTED WHERE Dno IS NOT NULL )
THEN UPDATE DEPARTMENT AS D
     SET D.Total_sal = D.Total_sal +
         ( SELECT SUM (I.Salary) FROM INSERTED AS I WHERE D.Dno = I.Dno )
     WHERE D.Dno IN ( SELECT Dno FROM INSERTED );
```

`SUM` is needed because several inserted employees may share a department (p. 972).

### SQL:99 triggers (Fig. 26.6, p. 974)

```sql
-- T1: row-level version of R2
CREATE TRIGGER Total_sal1
AFTER UPDATE OF Salary ON EMPLOYEE
REFERENCING OLD ROW AS O, NEW ROW AS N
FOR EACH ROW
WHEN ( N.Dno IS NOT NULL )
  UPDATE DEPARTMENT
  SET Total_sal = Total_sal + N.Salary - O.Salary
  WHERE Dno = N.Dno;

-- T2: statement-level version of R2S
CREATE TRIGGER Total_sal2
AFTER UPDATE OF Salary ON EMPLOYEE
REFERENCING OLD TABLE AS O, NEW TABLE AS N
FOR EACH STATEMENT
WHEN EXISTS ( SELECT * FROM N WHERE N.Dno IS NOT NULL ) OR
     EXISTS ( SELECT * FROM O WHERE O.Dno IS NOT NULL )
  UPDATE DEPARTMENT AS D
  SET D.Total_sal = D.Total_sal
      + ( SELECT SUM (N.Salary) FROM N WHERE D.Dno = N.Dno )
      - ( SELECT SUM (O.Salary) FROM O WHERE D.Dno = O.Dno )
  WHERE Dno IN ( ( SELECT Dno FROM N ) UNION ( SELECT Dno FROM O ) );
```

### Temporal databases

| Relation type | Added attributes | Current marker | Records | Typical use |
|---|---|---|---|---|
| Valid time (EMP_VT) | Vst, Vet (DATE) | Vet = now | real-world history | HR, insurance |
| Transaction time (EMP_TT) | Tst, Tet (TIMESTAMP) | Tet = uc | actual past DB states (rollback) | stock trading, banking |
| Bitemporal (EMP_BT) | Vst, Vet, Tst, Tet | Vet = now, Tet = uc | history plus corrections (append-only) | full audit |

EMP_VT (Fig. 26.8, p. 978): Smith's raise to 30000 effective 2003-06-01 closes version 1 at 2003-05-31 and inserts version 2 with Vet = now. Brown has no current version (left 2002-08-10, logically deleted). Key (Ssn, Vst); versions of one entity must have non-intersecting periods (p. 979).

Bitemporal update with new value and valid time VT by transaction T (pp. 980–981):

1. Copy current V to V2 with Vet = VT−, Tst = TS(T), Tet = uc (the closed old version).
2. Copy V to V3 with Vst = VT, Vet = now, the new value, Tst = TS(T), Tet = uc (new current version).
3. Set V.Tet = TS(T).

Smith's update ran 2003-06-04 for 2003-06-01 (retroactive); Wong's ran 2001-01-07 for 2001-02-01 (proactive) (p. 981).

Period operators for tuple period [T.Vst, T.Vet] and query period [T1, T2] (p. 985):

| Operator | Equivalent condition |
|---|---|
| INCLUDES | T1 >= T.Vst AND T2 <= T.Vet |
| INCLUDED_IN | T1 <= T.Vst AND T2 >= T.Vet |
| OVERLAPS | T1 <= T.Vet AND T2 >= T.Vst |
| BEFORE / AFTER | T1 >= T.Vet / T2 <= T.Vst |
| MEETS_BEFORE / MEETS_AFTER | T1 = T.Vet + 1 / T2 + 1 = T.Vst |

Department 5 at any time in 2002 (p. 986): `[T.Vst, T.Vet] OVERLAPS [2002-01-01, 2002-12-31] AND (T.Dno = 5)`.

### Spatial databases

| Query type | Book example (p. 991) |
|---|---|
| Range | Hospitals in Metropolitan Atlanta; ambulances within five miles of an accident |
| Nearest neighbour | Police car closest to a crime; 5 closest ambulances (k-NN) |
| Spatial join / overlay | Townships on a highway between two cities; homes within two miles of a lake |

R-tree properties (p. 992), M = maximum entries per node: leaf entries are (I, object-identifier) with I the MBR; non-root nodes hold M/2 to M entries, and a non-leaf entry (I, child-pointer) has I covering all rectangles in the child; all leaves are at the same level; the root has at least two pointers unless it is a leaf; MBR sides are parallel to the axes. Quadtrees recursively split space into equal areas. Fixed grids suit uniform data (satellite imagery) but are rigid, with sparse, large directories (p. 992).

### Multimedia databases

| Medium | Representation / indexing | Retrieval basis |
|---|---|---|
| Image | Pixel grid, compression, segmentation | Distance function or transformation approach; color, texture, shape, SIFT |
| Video | Segments of contiguous frames; frame segment trees | Objects and activities per segment |
| Audio | Digitized signal | Speech: text-based indexing; music: content-based (intensity, pitch, timbre, rhythm) |
| Text | Keywords minus stopwords; SVD; TV-trees | Keyword relevance |

### Deductive databases

Figure 26.11 (p. 1001):

```prolog
SUPERVISE(franklin, john).   SUPERVISE(franklin, ramesh).  SUPERVISE(franklin, joyce).
SUPERVISE(jennifer, alicia). SUPERVISE(jennifer, ahmad).
SUPERVISE(james, franklin).  SUPERVISE(james, jennifer).

SUPERIOR(X, Y)    :- SUPERVISE(X, Y).
SUPERIOR(X, Y)    :- SUPERVISE(X, Z), SUPERIOR(Z, Y).   % recursive
SUBORDINATE(X, Y) :- SUPERIOR(Y, X).

SUPERIOR(james, Y)?       % all subordinates of james at any level
SUPERIOR(james, joyce)?   % true
```

Proof of SUPERIOR(james, ahmad) (Fig. 26.12, p. 1005): rule 1 on SUPERVISE(jennifer, ahmad) gives SUPERIOR(jennifer, ahmad); rule 2 on SUPERVISE(james, jennifer) and that fact gives SUPERIOR(james, ahmad).

| Interpretation | Meaning of rules |
|---|---|
| Proof-theoretic | Facts and rules are axioms; derive facts by theorem proving |
| Model-theoretic | The minimal model: no true fact can be made false while still satisfying the rules |
| Computational | Defined by the inference engine (e.g. Prolog) |

Safety (pp. 1007–1010): `BIG_SALARY(Y) :- Y > 60000` is unsafe; `BIG_SALARY(Y) :- EMPLOYEE(X), Salary(X, Y), Y > 60000` is safe. Putting `Y > 60000` first is theoretically safe but loops forever in top-down, depth-first Prolog. `HAS_SOMETHING(X, Y) :- EMPLOYEE(X)` is unsafe since Y appears only in the head.

Relational operations as rules (Fig. 26.16, p. 1009):

```prolog
SELECT_ONE_B_LESS_5(X, Y, Z) :- REL_ONE(X, Y, Z), Y < 5.
PROJECT_THREE_ON_G_H(W, X)   :- REL_THREE(W, X, Y, Z).
UNION_ONE_TWO(X, Y, Z)       :- REL_ONE(X, Y, Z).
UNION_ONE_TWO(X, Y, Z)       :- REL_TWO(X, Y, Z).
INTERSECT_ONE_TWO(X, Y, Z)   :- REL_ONE(X, Y, Z), REL_TWO(X, Y, Z).
DIFFERENCE_TWO_ONE(X, Y, Z)  :- REL_TWO(X, Y, Z), NOT(REL_ONE(X, Y, Z)).
NATURAL_JOIN_ONE_THREE_C_EQ_G(U, V, W, X, Y, Z) :-
                                REL_ONE(U, V, W), REL_THREE(W, X, Y, Z).
```

Nonrecursive evaluation (pp. 1011–1012): `DEPARTMENT(X, research)?` is π$1(σ$2="research"(DEPARTMENT)). For UNDER_40K_SUPERVISOR, first compute SUPERVISOR and OVER_40K_EMP from base predicates, following the partial order of the dependency graph.

## Illustrations

ECA trigger flow (immediate consideration and execution, as in Oracle):

```
  triggering event (INSERT / UPDATE OF col / DELETE on table)
            |
   rule active? -- no (deactivated) --> nothing happens
            | yes
   BEFORE / AFTER / INSTEAD OF the event,
   once per row (FOR EACH ROW) or once per statement
            |
   condition (WHEN) true? -- no --> skip action
            | yes (or no condition)
   action: SQL statements / PL/SQL block / external procedure
            |
   the action is itself an event --> may trigger more rules (termination risk)
```

Valid-time relation EMP_VT with version tuples (after Fig. 26.8, p. 978):

```
 Name    Ssn        Salary Dno  Vst         Vet
 Smith   123456789  25000  5    2002-06-15  2003-05-31   <- closed (history) version
 Smith   123456789  30000  5    2003-06-01  now          <- current version
 Wong    333445555  25000  4    1999-08-20  2001-01-31
 Wong    333445555  30000  5    2001-02-01  2002-03-31
 Wong    333445555  40000  5    2002-04-01  now
 Brown   222447777  28000  4    2001-05-01  2002-08-10   <- logically deleted
 Narayan 666884444  38000  5    2003-08-01  now          <- inserted, never updated

 Smith: [2002-06-15 ... 2003-05-31][2003-06-01 ... now)   key = (Ssn, Vst)
```

R-tree minimum bounding rectangles (2-D):

```
 +------------------- R1 -------------------+ +------- R2 ---------+
 |  +--- a ---+      +---- b ----+          | |  +-- d --+         |
 |  |  obj    |      |    obj    |          | |  | obj   | +- e -+ |
 |  +---------+      +-----------+          | |  +-------+ | obj | |
 |          +-- c --+                       | |            +-----+ |
 |          |  obj  |                       | +--------------------+
 |          +-------+                       |
 +------------------------------------------+

          root:  [ (R1, ptr) | (R2, ptr) ]        R1 = MBR of a, b, c
                  /                 \             R2 = MBR of d, e
   leaf: [(a,id)(b,id)(c,id)]   [(d,id)(e,id)]    all leaves at same level
```

## Common pitfalls

- Using `NEW`/`OLD` in a statement-level trigger; they only exist for row-level triggers, while statement-level rules use transition tables and aggregates such as `SUM` (pp. 967, 972).
- Confusing `WHEN`: it is the condition in Oracle and SQL-99 but the event clause in STARBURST (p. 970).
- Writing rules whose actions trigger each other without checking termination (Fig. 26.4, p. 970).
- Mixing up valid time (user supplies when the fact holds in reality) and transaction time (system timestamp); a valid-time relation alone cannot reproduce past database states (p. 979).
- Keeping the nontemporal key (Ssn) as the key of a versioned relation; it must be combined with Vst (or Vet) (p. 979).
- Treating "safe in theory" as "safe in Prolog": literal order matters for top-down evaluation, so put restricting predicates first (p. 1009).

## Self-check

1. What are the three components of an ECA rule, and which one is optional?
2. How often does a row-level vs a statement-level `AFTER UPDATE OF Salary` trigger fire for `UPDATE EMPLOYEE SET Salary = 1.1 * Salary WHERE Dno = 5`?
3. Distinguish immediate, deferred and detached consideration. Which does STARBURST use?
4. What is the difference between `now` and `uc`?
5. Smith's raise is entered on 2003-06-04 but effective 2003-06-01. What kind of update is it, and which tuples does a bitemporal update create?
6. Name the three typical spatial query types and the shape an R-tree uses to approximate objects.
7. What restriction makes a clause a Horn clause, and how does it appear in Datalog?
8. Why is `HAS_SOMETHING(X, Y) :- EMPLOYEE(X)` unsafe?

<details><summary>Answers</summary>

1. Event, condition, action; the condition is optional (without it the action runs whenever the event occurs) (pp. 963–964).
2. Row-level: once per updated employee in department 5; statement-level: once (p. 967).
3. Immediate: in the same transaction right away; deferred: at the end of the triggering transaction; detached: in a separate spawned transaction. STARBURST uses deferred (p. 969).
4. `now` is the valid end time of the current version in valid-time relations; `uc` (until changed) is the transaction end time of currently correct tuples (pp. 978, 980).
5. Retroactive. V2 (copy closed at Vet = 2003-05-31) and V3 (new salary from 2003-06-01 to now), both with Tst = TS(T) and Tet = uc; the old V1 gets Tet = TS(T) (p. 981).
6. Range, nearest neighbour, spatial join/overlay; the minimum bounding rectangle (pp. 991–992).
7. At most one positive literal; written as `Q :- P1, ..., Pn.` (or headless `P1, ..., Pn.` as a constraint) (p. 1004).
8. Y appears only in the head, so it is not limited and can take infinitely many values (pp. 1009–1010).

</details>
