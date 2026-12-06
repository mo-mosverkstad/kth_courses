// Tests for functional_dependencies.cpp. Every case reproduces a worked example
// from Elmasri & Navathe, 7th ed. (Chapters 14 and 15) with the book's numbers
// and cites the printed page.
#include "../functional_dependencies.cpp"

#include "testing.cpp"

using namespace dbbook::fd;

// Short attribute-set / FD builders to keep the examples readable.
static AttrSet S(std::initializer_list<std::string> xs) { return AttrSet(xs); }
static FD fd(std::initializer_list<std::string> l, std::initializer_list<std::string> r) {
    return FD{AttrSet(l), AttrSet(r)};
}

int main() {
    // =====================================================================
    // Algorithm 15.1 closure (p. 508) on EMP_PROJ, Figure 14.3(b) (p. 473):
    //   Ssn -> Ename; Pnumber -> {Pname, Plocation}; {Ssn,Pnumber} -> Hours.
    // =====================================================================
    {
        FDSet F{fd({"Ssn"}, {"Ename"}),
                fd({"Pnumber"}, {"Pname", "Plocation"}),
                fd({"Ssn", "Pnumber"}, {"Hours"})};

        CHECK_EQ(attrSetToString(F.closure(S({"Ssn"}))),
                 std::string("{Ename, Ssn}"));
        CHECK_EQ(attrSetToString(F.closure(S({"Pnumber"}))),
                 std::string("{Plocation, Pname, Pnumber}"));
        CHECK_EQ(attrSetToString(F.closure(S({"Ssn", "Pnumber"}))),
                 std::string("{Ename, Hours, Plocation, Pname, Pnumber, Ssn}"));

        // Membership test F |= X -> Y (Section 15.1.1).
        CHECK(F.implies(S({"Ssn", "Pnumber"}), S({"Hours", "Ename"})));
        CHECK(!F.implies(S({"Ssn"}), S({"Hours"})));

        // Edge cases: empty closure and trivial FDs (IR1, p. 506).
        CHECK_EQ(attrSetToString(F.closure(S({}))), std::string("{}"));
        CHECK(F.implies(S({"Ssn", "Ename"}), S({"Ename"})));  // trivial X -> Y, Y subset of X
        CHECK(fd({"Ssn", "Ename"}, {"Ename"}).isTrivial());
        CHECK(!fd({"Ssn"}, {"Ename"}).isTrivial());
    }

    // =====================================================================
    // CLASS closure example after Algorithm 15.1 (p. 509). FD1 is printed as
    // "Sectionid ->" but the text treats the LHS as Classid; we use Classid.
    // =====================================================================
    {
        FDSet F{fd({"Classid"}, {"Course#", "Instr_name", "Credit_hrs", "Text",
                                 "Publisher", "Classroom", "Capacity"}),
                fd({"Course#"}, {"Credit_hrs"}),
                fd({"Course#", "Instr_name"}, {"Text", "Classroom"}),
                fd({"Text"}, {"Publisher"}),
                fd({"Classroom"}, {"Capacity"})};

        CHECK_EQ(attrSetToString(F.closure(S({"Course#"}))),
                 std::string("{Course#, Credit_hrs}"));
        CHECK_EQ(attrSetToString(F.closure(S({"Course#", "Instr_name"}))),
                 std::string("{Capacity, Classroom, Course#, Credit_hrs, "
                             "Instr_name, Publisher, Text}"));
        // {Course#, Instr_name}+ does not include Classid -> not a candidate key.
        CHECK(F.closure(S({"Course#", "Instr_name"})).count("Classid") == 0u);
    }

    // =====================================================================
    // Equivalence of FD sets (Section 15.1.2, p. 509):
    //   F = {A->C, AC->D, E->AD, E->H}  and  G = {A->CD, E->AH}  are equivalent.
    // =====================================================================
    {
        FDSet F{fd({"A"}, {"C"}), fd({"A", "C"}, {"D"}),
                fd({"E"}, {"A", "D"}), fd({"E"}, {"H"})};
        FDSet G{fd({"A"}, {"C", "D"}), fd({"E"}, {"A", "H"})};
        CHECK(F.covers(G));
        CHECK(G.covers(F));
        CHECK(F.equivalent(G));
    }

    // =====================================================================
    // Algorithm 15.2 minimal cover, Example 1 (p. 511):
    //   E = {B->A, D->A, AB->D}  =>  minimal cover {B->D, D->A}.
    // =====================================================================
    {
        FDSet E{fd({"B"}, {"A"}), fd({"D"}, {"A"}), fd({"A", "B"}, {"D"})};
        FDSet m = E.minimalCover();
        CHECK_EQ(m.toString(), std::string("{{B} -> {D}; {D} -> {A}}"));
        CHECK(m.equivalent(E));
    }

    // Algorithm 15.2 minimal cover, Example 2 (p. 512):
    //   G = {A->BCDE, CD->E}  =>  {A->B, A->C, A->D, CD->E}.
    {
        FDSet G{fd({"A"}, {"B", "C", "D", "E"}), fd({"C", "D"}, {"E"})};
        FDSet m = G.minimalCover();
        CHECK_EQ(m.toString(),
                 std::string("{{A} -> {B}; {A} -> {C}; {A} -> {D}; {C, D} -> {E}}"));
        CHECK(m.equivalent(G));
        // Edge case: minimal cover of an empty set is empty.
        CHECK(FDSet{}.minimalCover().empty());
    }

    // =====================================================================
    // Algorithm 15.2(a) finding one key, and all candidate keys, for EMP_PROJ.
    // The only key is {Ssn, Pnumber} (p. 512 method; key from Figure 14.3).
    // =====================================================================
    {
        AttrSet R = S({"Ssn", "Ename", "Pnumber", "Pname", "Plocation", "Hours"});
        FDSet F{fd({"Ssn"}, {"Ename"}),
                fd({"Pnumber"}, {"Pname", "Plocation"}),
                fd({"Ssn", "Pnumber"}, {"Hours"})};
        CHECK_EQ(attrSetToString(F.findKey(R)), std::string("{Pnumber, Ssn}"));

        std::set<AttrSet> keys = F.allCandidateKeys(R);
        CHECK_EQ(keys.size(), std::size_t{1});
        CHECK(keys.count(S({"Ssn", "Pnumber"})) == 1u);
    }

    // =====================================================================
    // 2NF general test (p. 484) on EMP_PROJ: not in 2NF because the nonprime
    // attributes are partially dependent on the key {Ssn, Pnumber}.
    // =====================================================================
    {
        AttrSet R = S({"Ssn", "Ename", "Pnumber", "Pname", "Plocation", "Hours"});
        FDSet F{fd({"Ssn"}, {"Ename"}),
                fd({"Pnumber"}, {"Pname", "Plocation"}),
                fd({"Ssn", "Pnumber"}, {"Hours"})};
        RelationSchema emp_proj(R, F);
        CHECK(!emp_proj.is2NF());
        CHECK(!emp_proj.is3NF());
        // Ssn -> Ename is a partial dependency and must appear as a violation.
        std::vector<FD> v = emp_proj.violations2NF();
        bool hasSsnEname = false;
        for (const auto& f : v) {
            if (f == fd({"Ssn"}, {"Ename"})) hasSsnEname = true;
        }
        CHECK(hasSsnEname);
    }

    // =====================================================================
    // LOTS1A (Ch. 15 abbreviated form, p. 520): U(P,C,L,A) with
    //   P->LCA, LC->AP, A->C.  Candidate keys {P} and {L,C}; it is in 3NF
    //   (A->C has prime RHS) but not in BCNF (A is not a superkey), p. 488.
    // =====================================================================
    {
        AttrSet R = S({"P", "C", "L", "A"});
        FDSet F{fd({"P"}, {"L", "C", "A"}),
                fd({"L", "C"}, {"A", "P"}),
                fd({"A"}, {"C"})};
        RelationSchema lots1a(R, F);

        // The book names the candidate keys {P} and {L,C} (p. 520) but does not
        // claim that list is exhaustive. Given A->C, {L,A} is ALSO a key: A->C
        // yields C, then {L,C}->AP yields the rest. So there are three keys.
        // We assert the mathematically correct result.
        std::set<AttrSet> keys = lots1a.candidateKeys();
        CHECK_EQ(keys.size(), std::size_t{3});
        CHECK(keys.count(S({"P"})) == 1u);
        CHECK(keys.count(S({"L", "C"})) == 1u);
        CHECK(keys.count(S({"L", "A"})) == 1u);

        CHECK(lots1a.is3NF());
        CHECK(!lots1a.isBCNF());
        std::vector<FD> bviol = lots1a.violationsBCNF();
        CHECK_EQ(bviol.size(), std::size_t{1});
        CHECK(bviol.front() == fd({"A"}, {"C"}));
    }

    // =====================================================================
    // TEACH (Figure 14.14, p. 489): R(Student,Course,Instructor) with
    //   {Student,Course}->Instructor and Instructor->Course.
    // In 3NF but not BCNF; candidate keys {Student,Course} and {Student,Instructor}.
    // =====================================================================
    {
        AttrSet R = S({"Student", "Course", "Instructor"});
        FDSet F{fd({"Student", "Course"}, {"Instructor"}),
                fd({"Instructor"}, {"Course"})};
        RelationSchema teach(R, F);

        std::set<AttrSet> keys = teach.candidateKeys();
        CHECK_EQ(keys.size(), std::size_t{2});
        CHECK(keys.count(S({"Student", "Course"})) == 1u);
        CHECK(keys.count(S({"Student", "Instructor"})) == 1u);

        CHECK(teach.is3NF());
        CHECK(!teach.isBCNF());

        // Property NJB (p. 490): the decomposition that keeps Instructor->Course
        // together is nonadditive; the other split in the book is not.
        CHECK(Decomposition::njbBinary(S({"Instructor", "Course"}),
                                       S({"Instructor", "Student"}), F));
        CHECK(!Decomposition::njbBinary(S({"Student", "Instructor"}),
                                        S({"Student", "Course"}), F));

        // Algorithm 15.5 (p. 522): BCNF decomposition of TEACH yields
        // {Instructor,Course} and {Instructor,Student}.
        Design design(R, F);
        std::vector<AttrSet> bcnf = design.decomposeBCNF();
        CHECK_EQ(designToString(bcnf),
                 std::string("{Course, Instructor} | {Instructor, Student}"));
    }

    // =====================================================================
    // Algorithm 15.3 matrix test on EMP_PROJ (Figure 15.1, pp. 516-518).
    //   R = {Ssn, Ename, Pnumber, Pname, Plocation, Hours}
    //   F = {Ssn->Ename; Pnumber->{Pname,Plocation}; {Ssn,Pnumber}->Hours}
    // =====================================================================
    {
        AttrSet R = S({"Ssn", "Ename", "Pnumber", "Pname", "Plocation", "Hours"});
        FDSet F{fd({"Ssn"}, {"Ename"}),
                fd({"Pnumber"}, {"Pname", "Plocation"}),
                fd({"Ssn", "Pnumber"}, {"Hours"})};

        // Figure 15.1(a): EMP_LOCS + EMP_PROJ1 FAILS the test.
        Decomposition fail(
            R,
            {S({"Ename", "Plocation"}),
             S({"Ssn", "Pnumber", "Hours", "Pname", "Plocation"})},
            F);
        CHECK(!fail.nonadditiveJoin());

        // Figure 15.1(c): EMP + PROJECT + WORKS_ON PASSES the test, and the
        // WORKS_ON row becomes all "a" symbols.
        Decomposition pass(
            R,
            {S({"Ssn", "Ename"}),
             S({"Pnumber", "Pname", "Plocation"}),
             S({"Ssn", "Pnumber", "Hours"})},
            F);
        CHECK(pass.nonadditiveJoin());
        CHECK(pass.rowAllA(2));  // WORKS_ON row
    }

    // =====================================================================
    // Algorithm 15.4 synthesis into 3NF, Example 1 (p. 519):
    //   U(Emp_ssn, Pno, Esal, Ephone, Dno, Pname, Plocation)
    //   FD1: Emp_ssn -> {Esal, Ephone, Dno}
    //   FD2: Pno -> {Pname, Plocation}
    //   FD3: {Emp_ssn, Pno} -> {Esal, Ephone, Dno, Pname, Plocation}
    //   => R1(Emp_ssn,Esal,Ephone,Dno), R2(Pno,Pname,Plocation), R3(Emp_ssn,Pno)
    // =====================================================================
    {
        AttrSet R = S({"Emp_ssn", "Pno", "Esal", "Ephone", "Dno", "Pname",
                       "Plocation"});
        FDSet F{fd({"Emp_ssn"}, {"Esal", "Ephone", "Dno"}),
                fd({"Pno"}, {"Pname", "Plocation"}),
                fd({"Emp_ssn", "Pno"},
                   {"Esal", "Ephone", "Dno", "Pname", "Plocation"})};
        Design design(R, F);
        std::vector<AttrSet> d = design.synthesize3NF();
        CHECK_EQ(designToString(d),
                 std::string("{Dno, Emp_ssn, Ephone, Esal} | "
                             "{Emp_ssn, Pno} | "
                             "{Plocation, Pname, Pno}"));

        // The synthesized design must be dependency-preserving and nonadditive.
        Decomposition dec(R, d, F);
        CHECK(dec.attributePreservation());
        CHECK(dec.dependencyPreserving());
        CHECK(dec.nonadditiveJoin());
    }

    // Algorithm 15.4, Example 2 on LOTS1A, U(P,C,L,A) with P->LCA, LC->AP, A->C.
    // Our deterministic (sorted) minimal cover reproduces the book's "Design Y"
    // (p. 521): S1(P,A,L), S2(L,C,P), S3(A,C).
    {
        AttrSet R = S({"P", "C", "L", "A"});
        FDSet F{fd({"P"}, {"L", "C", "A"}),
                fd({"L", "C"}, {"A", "P"}),
                fd({"A"}, {"C"})};
        Design design(R, F);
        std::vector<AttrSet> d = design.synthesize3NF();
        CHECK_EQ(designToString(d),
                 std::string("{A, C} | {A, L, P} | {C, L, P}"));

        Decomposition dec(R, d, F);
        CHECK(dec.dependencyPreserving());
        CHECK(dec.nonadditiveJoin());
    }

    // =====================================================================
    // MVD / 4NF: EMP(Ename, Pname, Dname) with the MVD Ename ->> Pname (and its
    // complement Ename ->> Dname), Figure 14.15 (pp. 491-494). EMP is all-key,
    // in BCNF, but not in 4NF. Algorithm 15.7 (p. 530) splits it into
    // EMP_PROJECTS(Ename,Pname) and EMP_DEPENDENTS(Ename,Dname).
    // =====================================================================
    {
        AttrSet R = S({"Ename", "Pname", "Dname"});
        FDSet noFds;  // EMP has no FDs (all-key relation)
        std::vector<MVD> mvds{MVD{S({"Ename"}), S({"Pname"})},
                              MVD{S({"Ename"}), S({"Dname"})}};
        FourNFDesign emp(R, noFds, mvds);

        CHECK(!emp.is4NF(R));
        CHECK_EQ(emp.violations4NF(R).size(), std::size_t{2});

        std::vector<AttrSet> d = emp.decompose();
        CHECK_EQ(designToString(d),
                 std::string("{Dname, Ename} | {Ename, Pname}"));

        // Each resulting relation is in 4NF (its MVD is now trivial).
        for (const auto& rel : d) CHECK(emp.is4NF(rel));

        // Trivial-MVD edge cases (p. 493).
        MVD trivialSubset{S({"Ename", "Pname"}), S({"Pname"})};
        CHECK(trivialSubset.isTrivial(R));
        MVD trivialWhole{S({"Ename"}), S({"Pname", "Dname"})};
        CHECK(trivialWhole.isTrivial(R));  // X U Y = R
    }

    // =====================================================================
    // projectOnto / dependency-preservation edge check: a lossy binary split
    // of EMP_PROJ that drops the key loses a dependency (Section 15.2.2).
    // =====================================================================
    {
        AttrSet R = S({"Ssn", "Ename", "Pnumber", "Pname", "Plocation", "Hours"});
        FDSet F{fd({"Ssn"}, {"Ename"}),
                fd({"Pnumber"}, {"Pname", "Plocation"}),
                fd({"Ssn", "Pnumber"}, {"Hours"})};
        // EMP_LOCS + EMP_PROJ1 does not preserve {Ssn,Pnumber}->Hours cleanly
        // and is not nonadditive.
        Decomposition dec(
            R,
            {S({"Ename", "Plocation"}),
             S({"Ssn", "Pnumber", "Hours", "Pname", "Plocation"})},
            F);
        CHECK(dec.attributePreservation());
        CHECK(!dec.nonadditiveJoin());

        // Projection of F onto EMP={Ssn,Ename} keeps exactly Ssn->Ename.
        FDSet proj = F.projectOnto(S({"Ssn", "Ename"}));
        CHECK_EQ(proj.toString(), std::string("{{Ssn} -> {Ename}}"));
    }

    return testing::summary("functional_dependencies");
}
