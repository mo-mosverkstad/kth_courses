# Chapter 4 — The Enhanced Entity–Relationship (EER) Model

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 2: Conceptual Data Modeling and Database Design · pp. 107–148
> **IV1351 relevance:** Supports conceptual modelling in Project 1 (specialization/generalization and inheritance in the conceptual model).

## At a glance

- Basic ER (Chapter 3) suffices for many traditional applications, but newer applications (CAD/CAM, telecommunications, complex software, GIS) need schemas that reflect data properties and constraints more precisely; semantic data modeling concepts were added to ER, giving the enhanced ER (EER) model (p. 107).
- Core additions: subclass/superclass (IS-A) relationships with attribute and relationship inheritance, and the processes of specialization (top-down) and generalization (bottom-up) (pp. 108–113).
- Each specialization can carry two independent constraints: disjoint vs overlapping, and total vs partial; membership can be predicate-defined, attribute-defined, or user-defined (pp. 113–116).
- Subclasses can form hierarchies (single inheritance) or lattices with shared subclasses (multiple inheritance) (pp. 116–119).
- A category (union type) is a subclass of the union of several, possibly different, entity types, in contrast with a shared subclass, which is a subset of the intersection (pp. 120–122).
- The chapter closes with a full UNIVERSITY EER schema, design guidelines, formal set-based definitions, UML notation for generalization, and the general abstraction concepts behind semantic models and ontologies (pp. 122–134).

## Section by section

### 4.1 Subclasses, Superclasses, and Inheritance

- EER includes everything from ER plus subclass/superclass, specialization/generalization, and category (union type); diagrams using these are EER diagrams (p. 108).
- An entity type name denotes both a type and the current entity set. Many entity types have meaningful subgroupings, e.g. EMPLOYEE into SECRETARY, ENGINEER, MANAGER, TECHNICIAN, SALARIED_EMPLOYEE, HOURLY_EMPLOYEE (p. 108).
- Each subgrouping is a subclass (subtype) of EMPLOYEE; EMPLOYEE is the superclass (supertype). The link is a superclass/subclass or class/subclass relationship, often called IS-A ("a SECRETARY is an EMPLOYEE") (p. 109).
- A subclass member is the same real-world entity as a superclass member, in a distinct specific role (e.g. SECRETARY 'Joan Logano' is also EMPLOYEE 'Joan Logano'). An implementation may still store it as a separate record linked by key (see Section 9.2) (p. 109).
- An entity cannot exist only in a subclass; it must also be in the superclass. It can optionally belong to any number of subclasses, and not every superclass entity needs to belong to a subclass (pp. 109–110).
- Type inheritance: a subclass entity inherits all attributes and all relationships of the superclass. A subclass with its specific (local) attributes and relationships plus inherited ones is an entity type in its own right (p. 110).
- The book notes that some OO languages restrict an object to a single type, which is generally too restrictive for conceptual database modeling (p. 110, fn. 4).

### 4.2 Specialization and Generalization

#### 4.2.1 Specialization

- Specialization is the process of defining a set of subclasses of an entity type (the superclass of the specialization), based on a distinguishing characteristic, e.g. {SECRETARY, ENGINEER, TECHNICIAN} by job type (p. 110).
- An entity type can have several specializations on different characteristics, e.g. {SALARIED_EMPLOYEE, HOURLY_EMPLOYEE} by method of pay (p. 110).
- Notation (Fig. 4.1): subclasses attach by lines to a circle, which connects to the superclass; a subset symbol on each subclass line shows direction. Specific (local) attributes, such as Typing_speed of SECRETARY, attach to the subclass rectangle. Subclasses can have specific relationships, e.g. HOURLY_EMPLOYEE in BELONGS_TO with TRADE_UNION (pp. 110–111).
- At instance level (Fig. 4.2), a superclass/subclass link resembles a 1:1 relationship, but in a 1:1 relationship two distinct entities are related, whereas here it is the same entity playing a specialized role (p. 111).
- Two reasons to use subclasses (p. 112):
  - some attributes apply only to some entities of the superclass (Typing_speed, Eng_type);
  - some relationship types are participated in only by subclass members (only HOURLY_EMPLOYEEs belong to a trade union).

#### 4.2.2 Generalization

- Generalization is the reverse abstraction: suppress differences among several entity types, identify common features, and generalize them into one superclass. Example: CAR and TRUCK share Vehicle_id, Price, License_plate_no and are generalized into VEHICLE (Fig. 4.3) (pp. 112–113).
- Generalization is functionally the inverse of specialization; {CAR, TRUCK} can equally be seen as a specialization of VEHICLE. Some methodologies draw arrows to show which process was used; the book does not, because the choice is often subjective (p. 113).
- Superclasses and subclasses are all entity types, so all are drawn as rectangles (p. 113).

### 4.3 Constraints and Characteristics of Specialization and Generalization Hierarchies

#### 4.3.1 Constraints on Specialization and Generalization

- Discussion is phrased for specialization but applies equally to generalization (p. 113).
- A specialization may have a single subclass, like {MANAGER} in Fig. 4.1; then no circle is used (p. 113).
- Predicate-defined (condition-defined) subclass: membership is determined by a condition on superclass attribute values, e.g. SECRETARY with defining predicate (Job_type = 'Secretary'). The predicate is written next to the line from the subclass to the circle (pp. 113–114).
- Attribute-defined specialization: all subclasses have membership conditions on the same superclass attribute, the defining attribute (UML: discriminator). The attribute name is written next to the arc from the circle to the superclass (Fig. 4.4) (p. 114).
- User-defined subclass: no condition; users decide membership entity by entity when adding entities (p. 114).
- Disjointness constraint: an entity can be a member of at most one subclass; shown as d in the circle. An attribute-defined specialization on a single-valued attribute implies disjointness. User-defined subclasses can also be declared disjoint, e.g. {HOURLY_EMPLOYEE, SALARIED_EMPLOYEE} (p. 114).
- Overlapping (the default): the same entity may be in more than one subclass; shown as o in the circle, e.g. PART into {MANUFACTURED_PART, PURCHASED_PART} (Fig. 4.5) (p. 115).
- Completeness (totalness) constraint (p. 115):
  - total: every superclass entity must be in at least one subclass; double line from superclass to circle;
  - partial: an entity may belong to no subclass; single line.
  - This mirrors total/partial participation notation from Chapter 3.
- The two constraints are independent, giving four combinations: disjoint–total, disjoint–partial, overlapping–total, overlapping–partial. The correct one follows from real-world meaning. A superclass found by generalization is usually total, since it is derived from the subclasses (p. 115).
- Insertion/deletion rules implied by the constraints (pp. 115–116):
  - deleting an entity from a superclass deletes it automatically from all its subclasses;
  - inserting into a superclass mandatorily inserts it into every predicate-/attribute-defined subclass whose predicate it satisfies;
  - inserting into the superclass of a total specialization mandatorily inserts it into at least one subclass.

#### 4.3.2 Specialization and Generalization Hierarchies and Lattices

- A subclass can have its own subclasses. In Fig. 4.6, ENGINEER is a subclass of EMPLOYEE and a superclass of ENGINEERING_MANAGER, so every engineering manager must be an engineer (p. 116).
- Specialization hierarchy: every subclass participates as a subclass in only one class/subclass relationship (one parent), giving a tree or strict hierarchy. Specialization lattice: a subclass can be a subclass in more than one class/subclass relationship (p. 116).
- Fig. 4.7 (UNIVERSITY lattice): PERSON is specialized (overlapping) into {EMPLOYEE, ALUMNUS, STUDENT}; EMPLOYEE (disjoint) into {STAFF, FACULTY, STUDENT_ASSISTANT}; STUDENT (disjoint) into {GRADUATE_STUDENT, UNDERGRADUATE_STUDENT}; STUDENT_ASSISTANT (disjoint) into {RESEARCH_ASSISTANT, TEACHING_ASSISTANT}. It would be a hierarchy except that STUDENT_ASSISTANT is also a subclass of STUDENT (pp. 116–118).
- A subclass inherits attributes of its direct superclass and of all predecessor superclasses up to the root; e.g. GRADUATE_STUDENT inherits from STUDENT and PERSON. An entity may exist in several leaf nodes (a GRADUATE_STUDENT may also be a RESEARCH_ASSISTANT) (p. 118).
- A shared subclass has more than one superclass, which gives multiple inheritance. At least one shared subclass means a lattice; without shared subclasses there is a hierarchy and only single inheritance (p. 118).
- Rule for multiple inheritance: an attribute or relationship originating in the same superclass (PERSON) and inherited via different paths (EMPLOYEE, STUDENT) is included only once in the shared subclass (STUDENT_ASSISTANT) (p. 118).
- Some models allow only single inheritance, and some allow an entity to belong to only one leaf class. Then extra leaf subclasses are needed for every combination: for overlapping {E, A, S}, seven subclasses E, A, S, E_A, E_S, A_S, E_A_S, which adds complexity (pp. 118–119).
- The same concepts give generalization hierarchies and generalization lattices (p. 119).

#### 4.3.3 Utilizing Specialization and Generalization in Refining Conceptual Schemas

- Top-down conceptual refinement (specialization): start from PERSON, discover employees/alumni/students and create the overlapping specialization, then specialize EMPLOYEE, STUDENT, and STUDENT_ASSISTANT; finally notice STUDENT_ASSISTANT is shared, turning the hierarchy into a lattice (p. 119).
- Bottom-up conceptual synthesis (generalization): start from STAFF, FACULTY, ALUMNUS, GRADUATE_STUDENT, etc.; generalize {GRADUATE_STUDENT, UNDERGRADUATE_STUDENT} into STUDENT, then {RESEARCH_ASSISTANT, TEACHING_ASSISTANT} into STUDENT_ASSISTANT, then {STAFF, FACULTY, STUDENT_ASSISTANT} into EMPLOYEE, then {EMPLOYEE, ALUMNUS, STUDENT} into PERSON (p. 119).
- Both processes can yield an identical final design; only the order of creation differs. In practice a combination is used (p. 119).
- Class hierarchies are common in knowledge-based and expert systems (frame-based representation) and in object-oriented software design (p. 120).

### 4.4 Modeling of UNION Types Using Categories

- A union type or category is a subclass representing a subset of the UNION of entities from distinct entity types (term from the ECR model) (p. 120).
- Example: in motor vehicle registration, an owner can be a PERSON, a BANK (holding a lien), or a COMPANY; category OWNER is a subclass of the union of the three (p. 120).
- Notation (Fig. 4.8): superclasses connect to a circle containing the ∪ symbol; an arc with the subset symbol connects the circle to the category. Fig. 4.8 has two categories: OWNER (PERSON, BANK, COMPANY) and REGISTERED_VEHICLE (CAR, TRUCK), related by M:N OWNS (pp. 120–121).
- A category has two or more superclasses, possibly of distinct entity types; other superclass/subclass relationships always have a single superclass (p. 120).
- Shared subclass vs category: ENGINEERING_MANAGER must be in all three of ENGINEER, MANAGER, SALARIED_EMPLOYEE (subset of the intersection); an OWNER need exist in only one of its superclasses (subset of the union) (p. 120).
- Inheritance is selective in categories: each OWNER inherits the attributes of COMPANY, PERSON, or BANK depending on which superclass it belongs to; a shared subclass inherits all attributes of all its superclasses (p. 121).
- REGISTERED_VEHICLE vs generalized VEHICLE: every car and truck is a VEHICLE, but REGISTERED_VEHICLE holds only some cars and trucks. A partial generalization VEHICLE would not preclude other entity types (motorcycles), while the category admits only cars and trucks (pp. 121–122).
- A category can be total (holds the whole union; double line between category and circle) or partial (a subset of the union; single line) (p. 122).
- Superclasses of a category may have different keys (OWNER) or the same key (REGISTERED_VEHICLE). A total category can alternatively be modeled as a total specialization/generalization; prefer specialization/generalization when the classes represent the same type of entities and share many attributes including the key, otherwise use a category (p. 122).
- Some methodologies lack union types; they must be represented in a roundabout way (Section 9.2) (p. 122).

### 4.5 A Sample UNIVERSITY EER Schema, Design Choices, and Formal Definitions

#### 4.5.1 A Different UNIVERSITY Database Example

- Fig. 4.9 tracks students, majors, transcripts, registration, course offerings, and sponsored research of faculty and graduate students (p. 122). Details are listed under Highlights below.

#### 4.5.2 Design Choices for Specialization/Generalization

- Design is iterative refinement; guidelines (p. 125):
  - Many subclasses make the model accurate but cluttered; represent only necessary subclasses.
  - A subclass with few specific attributes and no specific relationships can be merged into the superclass; its attributes become NULL for non-members, and a type attribute marks membership.
  - Likewise, if all subclasses of a specialization have few attributes and no specific relationships, merge them and use one or more type attributes (see Section 9.2).
  - Avoid union types/categories unless the situation definitely warrants them; prefer specialization/generalization where possible.
  - Choose disjoint/overlapping and total/partial from miniworld rules; with no indication, default to overlapping and partial, since that imposes no restrictions.
- Example: Fig. 4.6 has no local attributes, so all subclasses can be merged into EMPLOYEE with Job_type {'Secretary', 'Engineer', 'Technician'}, Pay_method {'Salaried', 'Hourly'}, and Is_a_manager {'Yes', 'No'} (pp. 125–126).

#### 4.5.3 Formal Definitions for the EER Model Concepts

- A class is a type of entity and a set of entities of that type; covers entity types, subclasses, superclasses, and categories. This differs from the C++ sense of class (type plus operations) (p. 126, fn. 11).
- Formal definitions are collected in the notation block under Highlights (pp. 126–127).
- The Chapter 3 definition of relationship type is extended so that any class, not only an entity type, can participate in a relationship. All classes are rectangles, keeping EER consistent with ER (p. 127).

### 4.6 Example of Other Notation: Representing Specialization and Generalization in UML Class Diagrams

- Fig. 4.10 is a UML class diagram for the EER lattice of Fig. 4.7, with operations listed per class (e.g. hire_emp, change_major, promote) (pp. 127–128).
- Notation: subclasses connect by vertical lines to a horizontal line, which connects through a triangle and another vertical line to the superclass. Blank triangle = disjoint; filled triangle = overlapping (p. 127).
- The root superclass is the base class; the subclasses at leaf nodes are leaf classes (p. 127).
- UML class kinds: abstract classes (attributes and operations but no objects; used for inheritance), concrete classes (can have instantiated objects), template classes (templates for defining other classes). Database design is mainly concerned with concrete classes whose objects are persistently stored (p. 127).

### 4.7 Data Abstraction, Knowledge Representation, and Ontology Concepts

- Knowledge representation (KR) builds an ontology describing the concepts of a domain and their relations, used to draw inferences, make decisions, or answer questions (p. 129).
- Similarities and differences between KR and semantic data models (p. 129):
  - both use abstraction to identify common properties of objects in the miniworld (KR: domain of discourse) and suppress unimportant details;
  - both provide concepts, relationships, constraints, operations, and languages;
  - KR is broader: rules, incomplete and default knowledge, temporal and spatial knowledge;
  - KR includes reasoning mechanisms that deduce new facts, whereas most databases answer direct queries;
  - KR often mixes schema and instances to represent exceptions flexibly, which tends to be inefficient for large amounts of structured data.
- Four abstraction concepts: classification/instantiation, identification, specialization/generalization, aggregation/association (p. 129).

#### 4.7.1 Classification and Instantiation

- Classification assigns similar objects to classes/entity types; instantiation is the inverse (generating and examining distinct objects of a class). Instance-to-class link: IS-AN-INSTANCE-OF or IS-A-MEMBER-OF (p. 130).
- KR schemes allow more varied exception objects and class properties; UML can show class properties and individual objects; EER does not provide class properties explicitly but could be extended (p. 130).
- In EER, entity types, subclasses, categories, and relationship types are the classification concepts (p. 130).
- KR allows meta-classes (a class that is an instance of another class); EER has only two levels, classes and instances, and the only class-to-class relationship is superclass/subclass (p. 130).

#### 4.7.2 Identification

- Identification makes classes and objects uniquely identifiable by identifiers (p. 130).
- Needed at two levels: to distinguish among database objects and classes, and to relate database objects to their real-world counterparts. Example: a PERSON tuple and a STUDENT tuple can represent the same person, which cannot be known without cross-referencing designed in (pp. 130–131).
- In EER: every class (entity type, subclass, category, relationship type) needs a distinct name, attribute names within a class must be distinct, and rules are needed to resolve attribute references in lattices/hierarchies. Entities are identified by key values; weak entities by partial key plus owner; relationship instances by the related entities, depending on cardinality (p. 131).

#### 4.7.3 Specialization and Generalization

- Specialization classifies a class into more specialized subclasses (conceptual refinement); generalization generalizes several classes into a higher-level abstract class (conceptual synthesis). The link is IS-A-SUBCLASS-OF, or simply IS-A (pp. 131–132).

#### 4.7.4 Aggregation and Association

- Aggregation builds composite objects from components. Three EER-related cases: aggregating attribute values into an object; representing an aggregation relationship as an ordinary relationship; combining objects related by a relationship instance into a higher-level aggregate object (not explicitly supported by EER). Links: IS-A-PART-OF and inverse IS-A-COMPONENT-OF. UML provides all three (p. 131).
- Association links objects from several independent classes; represented by relationship types in EER and associations in UML; called IS-ASSOCIATED-WITH (p. 132).
- Worked example, Fig. 4.11 (COMPANY, JOB_APPLICANT, INTERVIEW, JOB_OFFER), where some interviews result in job offers (pp. 132–133):
  - (b) making JOB_OFFER part of a ternary relationship is incorrect, because it requires every interview to have an offer;
  - (c) a relationship RESULTS_IN involving the INTERVIEW relationship is not allowed, since ER forbids relationships among relationships;
  - (d) an aggregate (composite or molecular) object of COMPANY, JOB_APPLICANT, INTERVIEW related to JOB_OFFER is allowed by some models and tools, but not by the book's EER;
  - (e) the correct ER representation makes INTERVIEW a weak entity type (identifying relationship CJI) related to JOB_OFFER via RESULTS_IN.
- Structural difference: deleting an association instance leaves participants intact; deleting an aggregate (CAR made of ENGINE, CHASSIS, TIRES) deletes all its components (p. 132).

#### 4.7.5 Ontologies and the Semantic Web

- The Semantic Web aims at general KR models for meaningful information exchange and search among machines; ontology is considered the most promising basis (p. 134).
- Ontology: "a specification of a conceptualization" (Gruber 1995). Conceptualization = concepts and relationships representing the reality of interest to a community; specification = the language and vocabulary used. The same conceptualization in two languages gives two ontologies (p. 134).
- Possible forms: thesaurus (relationships between words), taxonomy (specialization-like structures), detailed database schema, logical theory (p. 134).
- Difference from a database schema: a schema describes a small subset of a miniworld to store and manage data; an ontology tries to describe a domain (medical terms, e-commerce, sports) as completely as possible (p. 134).

### 4.8 Summary

- EER extends ER with subclasses/superclasses and attribute/relationship inheritance, created for specific attributes or specific relationships; specialization and generalization define hierarchies and lattices; the main constraints are total/partial and disjoint/overlapping; categories are subsets of a union of classes; UML notation and the abstraction concepts of Section 4.7 relate to all of these (p. 135).

## Key terms

| Term | Meaning |
|---|---|
| EER model | ER model enhanced with subclass/superclass, specialization/generalization, categories, and inheritance (pp. 107–108) |
| Subclass (subtype) | Class whose entities are always a subset of another class, its superclass: S ⊆ C (pp. 109, 126) |
| Superclass (supertype) | The class whose subset a subclass is (p. 109) |
| Class/subclass (IS-A) relationship | Link between a superclass and one subclass, written C/S; "a SECRETARY is an EMPLOYEE" (pp. 109, 126) |
| Type inheritance | A subclass entity inherits all attributes and relationships of its superclass(es) (p. 110) |
| Specific (local) attribute | Attribute that applies only to members of one subclass, e.g. Typing_speed (p. 110) |
| Specialization | Process of defining a set of subclasses of an entity type by a distinguishing characteristic; also the set Z = {S1, …, Sn} itself (pp. 110, 126) |
| Generalization | Reverse process: generalizing several entity types into a common superclass, e.g. CAR, TRUCK into VEHICLE (pp. 112–113) |
| Generalized entity type | The superclass G of a specialization (p. 126) |
| Predicate-defined (condition-defined) subclass | Membership given by a condition on superclass attributes: S = C[p] (pp. 113, 126) |
| Defining predicate | The membership condition, e.g. Job_type = 'Secretary' (p. 113) |
| Attribute-defined specialization | All subclass predicates use the same superclass attribute, the defining attribute (UML: discriminator) (p. 114) |
| User-defined subclass | No membership condition; users assign each entity explicitly (p. 114) |
| Disjointness constraint (d) | Subclasses are disjoint: an entity is in at most one subclass, Si ∩ Sj = ∅ (pp. 114, 126) |
| Overlapping (o) | Subclasses may share entities; the default (p. 115) |
| Completeness (totalness) constraint | Total: every superclass entity in at least one subclass (double line, ∪Si = G); partial: not required (single line) (pp. 115, 126) |
| Specialization hierarchy | Every subclass has exactly one parent; tree; single inheritance (p. 116) |
| Specialization lattice | A subclass may have more than one superclass (p. 116) |
| Shared subclass | Subclass with more than one superclass; subset of the intersection of its superclasses (pp. 118, 120) |
| Multiple inheritance | A shared subclass inherits from several superclasses; attributes from a common ancestor are included once (p. 118) |
| Leaf node | Class with no subclasses of its own (p. 118) |
| Top-down conceptual refinement | Designing by successive specialization (p. 119) |
| Bottom-up conceptual synthesis | Designing by successive generalization (p. 119) |
| Category (union type) | Subclass of the union of two or more superclasses, possibly of different entity types: T ⊆ D1 ∪ … ∪ Dn (pp. 120, 126) |
| Total / partial category | Total holds the whole union (double line); partial holds a subset (single line) (p. 122) |
| Class (EER sense) | Any construct denoting a set of entities: entity type, subclass, superclass, category (p. 126) |
| Base class / leaf class (UML) | Root superclass / subclasses at the leaves (p. 127) |
| Abstract / concrete class (UML) | Abstract has no objects and exists for inheritance; concrete can have instances (p. 127) |
| Classification / instantiation | Assigning objects to classes / generating objects of a class (IS-AN-INSTANCE-OF) (p. 130) |
| Identification | Making classes and objects uniquely identifiable (p. 130) |
| Aggregation / association | Composite objects from components (IS-A-PART-OF) / linking independent classes (IS-ASSOCIATED-WITH) (pp. 131–132) |
| Ontology | A specification of a conceptualization (p. 134) |

## Highlights — must know

### Disjointness × completeness: the four combinations

Disjointness and completeness are independent (p. 115).

| | Total (double line) | Partial (single line) |
|---|---|---|
| Disjoint (d) | Every superclass entity is in exactly one subclass | Every superclass entity is in at most one subclass |
| Overlapping (o) | Every superclass entity is in one or more subclasses | Every superclass entity is in zero, one, or more subclasses |

- Book examples: {HOURLY_EMPLOYEE, SALARIED_EMPLOYEE} disjoint, and total if every employee must be one of them; {SECRETARY, ENGINEER, TECHNICIAN} disjoint and partial if some employees are none of these; PART into {MANUFACTURED_PART, PURCHASED_PART} overlapping; PERSON into {EMPLOYEE, ALUMNUS, STUDENT} overlapping (pp. 114–118).
- Attribute-defined on a single-valued attribute implies disjoint (p. 114).
- A superclass identified by generalization is usually total (p. 115).
- With no stated rule, default to overlapping and partial (p. 125).

### Specialization vs generalization

| | Specialization | Generalization |
|---|---|---|
| Direction | Top-down conceptual refinement | Bottom-up conceptual synthesis |
| Start | One entity type (PERSON) | Several entity types (CAR, TRUCK) |
| Step | Define more specific subclasses | Find common features, create superclass |
| Result | Hierarchy or lattice | Same hierarchy or lattice can result |

The final schema may be identical; only the order of creation differs, and practice mixes both (p. 119). The book does not use arrows to distinguish them, since the choice is often subjective (p. 113).

### Insertion and deletion rules (pp. 115–116)

- Delete from superclass: the entity is automatically deleted from all subclasses it belongs to.
- Insert into superclass: the entity is mandatorily inserted into every predicate-/attribute-defined subclass whose predicate it satisfies.
- Insert into the superclass of a total specialization: the entity must be inserted into at least one subclass.
- Also: an entity cannot be in a subclass without being in the superclass (p. 109).

### Categories vs shared subclasses (p. 120–122)

| Aspect | Shared subclass (e.g. ENGINEERING_MANAGER) | Category / union type (e.g. OWNER) |
|---|---|---|
| Set definition | Subset of the intersection of its superclasses | Subset of the union of its superclasses |
| Membership | Must be a member of all superclasses | Member of only one superclass (any one) |
| Superclass types | Each IS-A link has a single superclass; the shared subclass sits in several such links | Two or more superclasses that may be distinct entity types (PERSON, BANK, COMPANY), with different keys (OWNER) or the same key (REGISTERED_VEHICLE) |
| Inheritance | Inherits all attributes of all superclasses | Selective: inherits only from the superclass it belongs to |
| Notation | Ordinary subclass lines from several specializations | Circle with ∪; superclasses into circle, subset arc to category |
| Total/partial | Constraints apply to each specialization | Double line (total) or single line (partial) between category and circle |

- Category vs generalization: VEHICLE (generalization) contains every car and truck, and if partial may contain other kinds; REGISTERED_VEHICLE (category) contains only cars and trucks, and only some of them (pp. 121–122).
- A total category may be remodeled as a total generalization; prefer generalization when the classes are the same kind of entity sharing many attributes and the key (p. 122).

### EER notation summary

```
Rectangle                       class (entity type, superclass, subclass, category)
Circle with d                   disjoint specialization
Circle with o                   overlapping specialization
Circle with U (union)           category
Subset symbol on a line         direction of the superclass/subclass relationship
Double line superclass--circle  total specialization
Single line superclass--circle  partial specialization
Double line category--circle    total category (single line = partial)
Predicate beside subclass line  predicate-defined subclass, e.g. 'Secretary'
Attribute beside circle-to-     attribute-defined specialization
  superclass arc                  (defining attribute, e.g. Job_type)
No circle                       specialization with a single subclass ({MANAGER})
Attribute attached to subclass  specific (local) attribute
```

Formal definitions (pp. 126–127):

```
Subclass:        S ⊆ C                        (C/S is an IS-A relationship)
Specialization:  Z = {S1, ..., Sn}, each G/Si a superclass/subclass relationship
Total:           S1 ∪ S2 ∪ ... ∪ Sn = G      (always; otherwise partial)
Disjoint:        Si ∩ Sj = ∅  for i ≠ j       (otherwise overlapping)
Predicate-def.:  S = C[p]
Attribute-def.:  Si defined by (A = ci); disjoint if A single-valued and ci ≠ cj
Category:        T ⊆ (D1 ∪ D2 ∪ ... ∪ Dn),  n > 1
                 T = (D1[p1] ∪ ... ∪ Dn[pn])  if a predicate is given on every Di
```

### UNIVERSITY EER schema, Fig. 4.9 (pp. 122–124)

- PERSON (Name composite of Fname, Minit, Lname; Ssn; Address composite of No, Street, Apt_no, City, State, Zip; Sex; Bdate) is specialized, disjoint, into FACULTY and STUDENT.
- FACULTY: Rank, Foffice, Fphone, Salary; M:N BELONGS to DEPARTMENT (a faculty member can belong to several); CHAIRS relates a department to its chairperson.
- STUDENT: Class (freshman = 1, …, MS = 5, PhD = 6); MAJOR and MINOR to DEPARTMENT; REGISTERED in CURRENT_SECTION; TRANSCRIPT with SECTION carrying Grade.
- GRAD_STUDENT: predicate-defined subclass of STUDENT (Class = 5 OR Class = 6); composite multivalued Degrees (College, Degree, Year); ADVISOR and COMMITTEE relationships with FACULTY.
- DEPARTMENT (Dname, Dphone, Office) belongs to COLLEGE (Cname, Coffice, Dean) via CD; COURSE (C#, Cname, Cdesc) has several SECTIONs (Sec#, Year, Qtr; Sec# uniquely identifies a section; the book assumes quarters, not semesters).
- CURRENT_SECTION: predicate-defined subclass of SECTION (Qtr = Current_qtr and Year = Current_year).
- Each section is related via TEACH to the instructor who taught or is teaching it, if that instructor is in the database.
- INSTRUCTOR_RESEARCHER: category, subset of the union of FACULTY and GRAD_STUDENT (all faculty plus graduate students supported by teaching or research).
- GRANT (Title, No, Agency, St_date): PI relates it to one principal investigator; SUPPORT relates it to the researchers it supports, with attributes Start, End, Time.

### UML correspondence (p. 127)

| EER | UML class diagram |
|---|---|
| Superclass/subclass | Generalization line with triangle pointing to superclass |
| d (disjoint) | Blank (hollow) triangle |
| o (overlapping) | Filled triangle |
| Defining attribute | Discriminator |
| Root superclass | Base class |
| Leaf subclasses | Leaf classes |
| Attributes only | Attributes plus operations (e.g. hire_emp, promote) |

## Illustrations

Specialization with a disjoint circle and total line, plus an attribute-defined partial specialization (Figs. 4.1, 4.4):

```
(a) User-defined, disjoint, total (if every employee must be hourly or salaried)

                         EMPLOYEE
                            ||        <- double line = total
                           (d)        <- d = disjoint
                          /   \
                         ⊂     ⊂
                        /       \
           HOURLY_EMPLOYEE     SALARIED_EMPLOYEE
                |
           BELONGS_TO  (specific relationship of the subclass)
                |
           TRADE_UNION

(b) Attribute-defined on Job_type, disjoint, partial (some employees are none)

                         EMPLOYEE
                            |         <- single line = partial
                            |  Job_type   <- defining attribute on this arc
                           (d)
               ____________/ | \____________
   'Secretary' |   'Engineer'|              | 'Technician'   <- defining predicates
               ⊂             ⊂              ⊂
           SECRETARY      ENGINEER      TECHNICIAN
          Typing_speed    Eng_type        Tgrade
```

Overlapping specialization (Fig. 4.5):

```
                 PART (Part_no, Description)
                          |
                         (o)   <- overlapping: a part can be both
                        /   \
                       ⊂     ⊂
        MANUFACTURED_PART   PURCHASED_PART
        Manufacture_date    Supplier_name
        Batch_no            List_price
        Drawing_no
```

Lattice with a shared subclass (Fig. 4.6):

```
                           EMPLOYEE
              ______________/  |  \_______________
             |                 |                  |
            (d)                |                 (d)
         /   |    \            |               /      \
  SECRETARY TECHNICIAN ENGINEER  MANAGER  HOURLY_EMP  SALARIED_EMP
                          \         |                    /
                           \        |                   /
                            ⊂       ⊂                  ⊂
                             \      |                 /
                              ENGINEERING_MANAGER
              (shared subclass: member of ENGINEER AND MANAGER
               AND SALARIED_EMPLOYEE -> subset of the intersection)
```

Category / union type (Fig. 4.8):

```
     PERSON            BANK             COMPANY
  (Ssn, Name, ...)  (Bname, ...)     (Cname, ...)
          \            |              /
           \           |             /
            +-------- (U) ----------+
                       |
                       ⊂
                       |
                     OWNER   <- member of exactly one of the three;
                       |        inherits only that superclass's attributes
                     OWNS (M:N; Purchase_date, Lien_or_regular)
                       |
               REGISTERED_VEHICLE
                       |
                       ⊂
                       |
            +-------- (U) ----------+
           /                         \
         CAR                        TRUCK
     (Vehicle_id, ...)          (Vehicle_id, ...)
```

## Common pitfalls

- Confusing a category with a shared subclass: a shared subclass entity is in all its superclasses (intersection, full inheritance); a category entity is in one of them (union, selective inheritance) (pp. 120–121).
- Mixing up the two constraints: d/o (in the circle) is about how many subclasses an entity may join; total/partial (double or single line) is about whether it must join any. They are independent, so "total" does not imply "disjoint" (p. 115).
- Treating a superclass/subclass link like a 1:1 relationship between two entities; it is the same entity in a specialized role (p. 111).
- Assuming every superclass entity must be in some subclass; that holds only for total specializations (pp. 110, 115).
- Modeling a category where a generalization fits better (same kind of entity, shared key and attributes), or adding subclasses that have no local attributes or relationships, which clutters the schema (pp. 122, 125).
- Inheriting a common ancestor's attributes twice in a shared subclass; they are included only once (p. 118).

## Self-check

1. What two reasons does the book give for introducing a subclass?
2. Which specialization constraint is implied by an attribute-defined specialization on a single-valued attribute?
3. State the three insertion/deletion rules given in Section 4.3.1.
4. What turns a specialization hierarchy into a lattice? Which subclass does this in Fig. 4.7?
5. If a model allows an entity to be a member of only one leaf class, how many subclasses of PERSON are needed for the overlapping specialization {EMPLOYEE, ALUMNUS, STUDENT}?
6. How does OWNER (Fig. 4.8) differ from ENGINEERING_MANAGER (Fig. 4.6) in set terms and in inheritance?
7. With no requirement stating the constraints, what default does the book recommend for a specialization?
8. In a UML class diagram, how are disjoint and overlapping generalizations distinguished?

<details><summary>Answers</summary>

1. Some attributes apply only to some superclass entities, and some relationship types are participated in only by members of the subclass (p. 112).
2. Disjointness (p. 114).
3. Deleting from the superclass deletes from all subclasses; inserting into the superclass inserts into every predicate-defined subclass whose predicate is satisfied; inserting into the superclass of a total specialization requires insertion into at least one subclass (pp. 115–116).
4. At least one shared subclass (a subclass with more than one superclass). In Fig. 4.7 it is STUDENT_ASSISTANT, a subclass of both EMPLOYEE and STUDENT (pp. 116–118).
5. Seven: E, A, S, E_A, E_S, A_S, E_A_S (p. 119).
6. OWNER is a subset of the union of PERSON, BANK, COMPANY; each owner is in one superclass and inherits only its attributes. ENGINEERING_MANAGER is a subset of the intersection of ENGINEER, MANAGER, SALARIED_EMPLOYEE and inherits all of their attributes (pp. 120–121).
7. Overlapping and partial, because it places no restrictions on membership (p. 125).
8. A blank triangle means disjoint; a filled triangle means overlapping (p. 127).

</details>
