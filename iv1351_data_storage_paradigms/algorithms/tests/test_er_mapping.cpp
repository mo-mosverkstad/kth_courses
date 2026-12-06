// Tests for er_mapping.cpp: Elmasri & Navathe, Fundamentals of Database
// Systems, 7th ed. - Chapter 9 ER/EER-to-Relational mapping and Section 12.4.2
// EER-to-ODL mapping. The COMPANY schema is Figure 3.2 / Figure 9.1 and the
// expected relational schema is Figure 9.2 (pp. 290-296).
#include "../er_mapping.cpp"

#include "testing.cpp"

#include <string>
#include <vector>

namespace er = dbbook::er;

// ---------------------------------------------------------------------------
// Build the COMPANY EER schema from Figure 9.1 (p. 290).
// ---------------------------------------------------------------------------
static er::ERSchema buildCompany() {
    er::ERSchema s;

    // EMPLOYEE: composite Name {Fname, Minit, Lname}, Ssn (key), simple Address.
    er::EntityType emp("EMPLOYEE");
    emp.attributes.push_back(er::compositeAttr("Name", {"Fname", "Minit", "Lname"}));
    emp.attributes.push_back(er::simpleAttr("Ssn"));
    emp.attributes.push_back(er::simpleAttr("Bdate"));
    emp.attributes.push_back(er::simpleAttr("Address"));  // kept simple per Fig 9.2
    emp.attributes.push_back(er::simpleAttr("Sex"));
    emp.attributes.push_back(er::simpleAttr("Salary"));
    emp.keys = {{"Ssn"}};
    s.entities.push_back(emp);

    // DEPARTMENT: Dname (unique), Dnumber (pk), multivalued Locations,
    // derived Number_of_employees.
    er::EntityType dept("DEPARTMENT");
    dept.attributes.push_back(er::simpleAttr("Dname"));
    dept.attributes.push_back(er::simpleAttr("Dnumber"));
    dept.attributes.push_back(er::multivaluedAttr("Locations", "DEPT_LOCATIONS", "Dlocation"));
    dept.attributes.push_back(er::derivedAttr("Number_of_employees"));
    dept.keys = {{"Dnumber"}, {"Dname"}};  // Dnumber chosen as PK, Dname unique
    s.entities.push_back(dept);

    // PROJECT: Pname (unique), Pnumber (pk), Plocation.
    er::EntityType proj("PROJECT");
    proj.attributes.push_back(er::simpleAttr("Pname"));
    proj.attributes.push_back(er::simpleAttr("Pnumber"));
    proj.attributes.push_back(er::simpleAttr("Plocation"));
    proj.keys = {{"Pnumber"}, {"Pname"}};
    s.entities.push_back(proj);

    // DEPENDENT: weak entity owned by EMPLOYEE, partial key Dependent_name.
    er::EntityType dep("DEPENDENT");
    dep.weak = true;
    dep.owners = {"EMPLOYEE"};
    dep.ownerFkNames = {"Essn"};  // book renames Ssn -> Essn (p. 292)
    dep.partialKey = {"Dependent_name"};
    dep.attributes.push_back(er::simpleAttr("Dependent_name"));
    dep.attributes.push_back(er::simpleAttr("Sex"));
    dep.attributes.push_back(er::simpleAttr("Bdate"));
    dep.attributes.push_back(er::simpleAttr("Relationship"));
    s.entities.push_back(dep);

    // WORKS_FOR: EMPLOYEE(N) -- DEPARTMENT(1), FK Dno on EMPLOYEE.
    er::RelationshipType worksFor("WORKS_FOR");
    worksFor.participants = {er::Participant("EMPLOYEE", 'N', true, "employees"),
                             er::Participant("DEPARTMENT", '1', true, "department", "Dno")};
    s.relationships.push_back(worksFor);

    // MANAGES: EMPLOYEE(1, partial) -- DEPARTMENT(1, total), Start_date attr.
    er::RelationshipType manages("MANAGES");
    manages.participants = {er::Participant("EMPLOYEE", '1', false, "manager", "Mgr_ssn"),
                            er::Participant("DEPARTMENT", '1', true, "department")};
    er::Attribute startDate("Start_date");
    startDate.renameTo = "Mgr_start_date";  // p. 293
    manages.attributes.push_back(startDate);
    s.relationships.push_back(manages);

    // CONTROLS: DEPARTMENT(1) -- PROJECT(N), FK Dnum on PROJECT.
    er::RelationshipType controls("CONTROLS");
    controls.participants = {er::Participant("DEPARTMENT", '1', false, "department", "Dnum"),
                             er::Participant("PROJECT", 'N', true, "projects")};
    s.relationships.push_back(controls);

    // SUPERVISION: recursive 1:N on EMPLOYEE, FK Super_ssn.
    er::RelationshipType supervision("SUPERVISION");
    supervision.participants = {
        er::Participant("EMPLOYEE", '1', false, "supervisor", "Super_ssn"),
        er::Participant("EMPLOYEE", 'N', false, "supervisee")};
    s.relationships.push_back(supervision);

    // WORKS_ON: EMPLOYEE(M) -- PROJECT(N), Hours attr.
    er::RelationshipType worksOn("WORKS_ON");
    worksOn.participants = {er::Participant("EMPLOYEE", 'M', true, "employee", "Essn"),
                            er::Participant("PROJECT", 'N', true, "project", "Pno")};
    worksOn.attributes.push_back(er::simpleAttr("Hours"));
    s.relationships.push_back(worksOn);

    // DEPENDENTS_OF: identifying relationship for DEPENDENT.
    er::RelationshipType depOf("DEPENDENTS_OF");
    depOf.identifying = true;
    depOf.participants = {er::Participant("EMPLOYEE", '1', false, "employee"),
                          er::Participant("DEPENDENT", 'N', true, "dependents")};
    s.relationships.push_back(depOf);

    return s;
}

// Map COMPANY with the default (foreign-key) options to reproduce Figure 9.2.
static er::RelationalSchema mapCompany() {
    er::ERSchema s = buildCompany();
    er::ERToRelationalMapper m(s);
    m.step1_regularEntityTypes();
    m.step2_weakEntityTypes();
    m.step3_binary1to1("MANAGES", er::ERToRelationalMapper::OneToOneApproach::ForeignKey);
    m.step4_binary1toN("WORKS_FOR");
    m.step4_binary1toN("CONTROLS");
    m.step4_binary1toN("SUPERVISION");
    m.step5_binaryMtoN("WORKS_ON");
    m.step6_multivaluedAttributes();
    return m.schema();
}

static std::string vecToStr(const std::vector<std::string>& v) { return er::join(v, ","); }

int main() {
    // ===================================================================
    // Steps 1-6: the COMPANY relational schema (Figure 9.2, pp. 291-296).
    // ===================================================================
    {
        er::RelationalSchema r = mapCompany();

        // Step 1: three entity relations, composite Name flattened, PK/unique.
        const er::Relation* emp = r.find("EMPLOYEE");
        CHECK(emp != nullptr);
        CHECK(emp->hasAttribute("Fname"));
        CHECK(emp->hasAttribute("Minit"));
        CHECK(emp->hasAttribute("Lname"));
        CHECK(!emp->hasAttribute("Name"));  // composite is flattened, not kept
        CHECK_EQ(emp->pkString(), std::string("Ssn"));

        const er::Relation* dept = r.find("DEPARTMENT");
        CHECK(dept != nullptr);
        CHECK_EQ(dept->pkString(), std::string("Dnumber"));
        CHECK_EQ(dept->uniqueKeys.size(), std::size_t{1});          // Dname unique
        CHECK_EQ(vecToStr(dept->uniqueKeys.front()), std::string("Dname"));
        CHECK(!dept->hasAttribute("Number_of_employees"));  // derived -> skipped
        CHECK(!dept->hasAttribute("Locations"));            // multivalued -> Step 6

        const er::Relation* proj = r.find("PROJECT");
        CHECK(proj != nullptr);
        CHECK_EQ(proj->pkString(), std::string("Pnumber"));

        // Step 2: weak entity DEPENDENT with Essn FK and composite PK.
        const er::Relation* dep = r.find("DEPENDENT");
        CHECK(dep != nullptr);
        CHECK(dep->hasAttribute("Essn"));
        CHECK(dep->hasAttribute("Dependent_name"));
        CHECK_EQ(dep->pkString(), std::string("Essn, Dependent_name"));
        CHECK(dep->foreignKeyTo("EMPLOYEE") != nullptr);

        // Step 3 (foreign-key approach): MANAGES -> Mgr_ssn, Mgr_start_date
        // placed on DEPARTMENT (the total participant).
        CHECK(dept->hasAttribute("Mgr_ssn"));
        CHECK(dept->hasAttribute("Mgr_start_date"));
        CHECK(dept->foreignKeyTo("EMPLOYEE") != nullptr);

        // Step 4: FK on the N-side. WORKS_FOR -> Dno, SUPERVISION -> Super_ssn
        // on EMPLOYEE; CONTROLS -> Dnum on PROJECT.
        CHECK(emp->hasAttribute("Dno"));
        CHECK(emp->hasAttribute("Super_ssn"));
        CHECK(proj->hasAttribute("Dnum"));

        // Step 5: M:N WORKS_ON relation with PK = {Essn, Pno} and Hours.
        const er::Relation* wo = r.find("WORKS_ON");
        CHECK(wo != nullptr);
        CHECK_EQ(vecToStr(wo->attributes), std::string("Essn,Pno,Hours"));
        CHECK_EQ(wo->pkString(), std::string("Essn, Pno"));

        // Step 6: DEPT_LOCATIONS(Dnumber, Dlocation), PK = both.
        const er::Relation* dl = r.find("DEPT_LOCATIONS");
        CHECK(dl != nullptr);
        CHECK_EQ(vecToStr(dl->attributes), std::string("Dnumber,Dlocation"));
        CHECK_EQ(dl->pkString(), std::string("Dnumber, Dlocation"));
        CHECK(dl->foreignKeyTo("DEPARTMENT") != nullptr);
    }

    // ===================================================================
    // Step 3: all three 1:1 approaches on MANAGES (pp. 293-294).
    // ===================================================================
    {
        using OneToOne = er::ERToRelationalMapper::OneToOneApproach;

        // Approach 1: foreign key -> FK on DEPARTMENT.
        {
            er::ERSchema s = buildCompany();
            er::ERToRelationalMapper m(s);
            m.step1_regularEntityTypes();
            CHECK(m.step3_binary1to1("MANAGES", OneToOne::ForeignKey));
            CHECK(m.schema().find("DEPARTMENT")->hasAttribute("Mgr_ssn"));
            CHECK(m.schema().find("MANAGES") == nullptr);  // no extra relation
        }
        // Approach 2: merged relation -> rejected because EMPLOYEE's
        // participation in MANAGES is partial (validity check, p. 293).
        {
            er::ERSchema s = buildCompany();
            er::ERToRelationalMapper m(s);
            m.step1_regularEntityTypes();
            CHECK(!m.step3_binary1to1("MANAGES", OneToOne::Merged));
        }
        // Approach 3: cross-reference -> a separate MANAGES relation with both
        // FKs; one FK is the PK, the other a unique key (p. 294).
        {
            er::ERSchema s = buildCompany();
            er::ERToRelationalMapper m(s);
            m.step1_regularEntityTypes();
            CHECK(m.step3_binary1to1("MANAGES", OneToOne::CrossReference));
            const er::Relation* mg = m.schema().find("MANAGES");
            CHECK(mg != nullptr);
            CHECK(mg->hasAttribute("Mgr_ssn"));          // FK to EMPLOYEE
            CHECK(mg->hasAttribute("Dnumber"));          // FK to DEPARTMENT
            CHECK_EQ(mg->foreignKeys.size(), std::size_t{2});
            CHECK_EQ(mg->uniqueKeys.size(), std::size_t{1});  // the other FK
        }
    }

    // ===================================================================
    // Step 7: n-ary SUPPLY(SUPPLIER, PROJECT, PART) from Figure 3.17 (p. 296).
    // ===================================================================
    {
        er::ERSchema s;
        er::EntityType supplier("SUPPLIER");
        supplier.attributes.push_back(er::simpleAttr("Sname"));
        supplier.keys = {{"Sname"}};
        er::EntityType project("PROJECT");
        project.attributes.push_back(er::simpleAttr("Proj_name"));
        project.keys = {{"Proj_name"}};
        er::EntityType part("PART");
        part.attributes.push_back(er::simpleAttr("Part_no"));
        part.keys = {{"Part_no"}};
        s.entities = {supplier, project, part};

        er::RelationshipType supply("SUPPLY");
        supply.participants = {er::Participant("SUPPLIER", 'N'),
                               er::Participant("PROJECT", 'N'),
                               er::Participant("PART", 'N')};
        supply.attributes.push_back(er::simpleAttr("Quantity"));
        s.relationships.push_back(supply);

        er::ERToRelationalMapper m(s);
        m.step1_regularEntityTypes();
        m.step7_naryRelationship("SUPPLY");
        const er::Relation* sup = m.schema().find("SUPPLY");
        CHECK(sup != nullptr);
        CHECK_EQ(sup->pkString(), std::string("Sname, Proj_name, Part_no"));
        CHECK(sup->hasAttribute("Quantity"));
        CHECK_EQ(sup->foreignKeys.size(), std::size_t{3});
    }

    // ===================================================================
    // Step 8: specialization options (pp. 298-301).
    // ===================================================================
    // Helper EMPLOYEE/{SECRETARY, TECHNICIAN, ENGINEER} specialization (Fig 4.4).
    auto buildEmpSpec = []() {
        er::ERSchema s;
        er::EntityType emp("EMPLOYEE");
        emp.attributes.push_back(er::simpleAttr("Fname"));
        emp.attributes.push_back(er::simpleAttr("Ssn"));
        emp.attributes.push_back(er::simpleAttr("Minit"));
        emp.attributes.push_back(er::simpleAttr("Lname"));
        emp.attributes.push_back(er::simpleAttr("Birth_date"));
        emp.attributes.push_back(er::simpleAttr("Address"));
        emp.keys = {{"Ssn"}};
        s.entities.push_back(emp);
        er::Specialization sp("EMP_SPEC");
        sp.superclass = "EMPLOYEE";
        sp.disjoint = true;
        sp.total = false;  // partial: an employee may be none of the three
        sp.definingAttribute = "Job_type";  // attribute-defined
        er::Subclass sec("SECRETARY");
        sec.attributes.push_back(er::simpleAttr("Typing_speed"));
        er::Subclass tec("TECHNICIAN");
        tec.attributes.push_back(er::simpleAttr("Tgrade"));
        er::Subclass eng("ENGINEER");
        eng.attributes.push_back(er::simpleAttr("Eng_type"));
        sp.subclasses = {sec, tec, eng};
        s.specializations.push_back(sp);
        return s;
    };

    // Option 8A: superclass + one relation per subclass (Figure 9.5(a)).
    {
        er::ERSchema s = buildEmpSpec();
        er::ERToRelationalMapper m(s);
        m.step1_regularEntityTypes();
        using SpecOption = er::ERToRelationalMapper::SpecOption;
        CHECK(m.step8_specialization(s.specializations.front(), SpecOption::Option8A));
        CHECK(m.schema().find("EMPLOYEE") != nullptr);
        const er::Relation* sec = m.schema().find("SECRETARY");
        CHECK(sec != nullptr);
        CHECK(sec->hasAttribute("Ssn"));
        CHECK(sec->hasAttribute("Typing_speed"));
        CHECK_EQ(sec->pkString(), std::string("Ssn"));
        CHECK(sec->foreignKeyTo("EMPLOYEE") != nullptr);
        CHECK(m.schema().find("ENGINEER")->hasAttribute("Eng_type"));
    }

    // Option 8C: single relation with one type attribute (Figure 9.5(c)).
    {
        er::ERSchema s = buildEmpSpec();
        er::ERToRelationalMapper m(s);
        m.step1_regularEntityTypes();
        using SpecOption = er::ERToRelationalMapper::SpecOption;
        CHECK(m.step8_specialization(s.specializations.front(), SpecOption::Option8C));
        const er::Relation* emp = m.schema().find("EMPLOYEE");
        CHECK(emp != nullptr);
        CHECK(emp->hasAttribute("Typing_speed"));
        CHECK(emp->hasAttribute("Tgrade"));
        CHECK(emp->hasAttribute("Eng_type"));
        CHECK(m.schema().find("SECRETARY") == nullptr);  // single relation only
    }

    // Option 8B: subclass relations only; requires total (Figure 9.5(b)).
    // CAR / TRUCK under VEHICLE.
    auto buildVehicleSpec = [](bool total) {
        er::ERSchema s;
        er::EntityType veh("VEHICLE");
        veh.attributes.push_back(er::simpleAttr("Vehicle_id"));
        veh.attributes.push_back(er::simpleAttr("License_plate_no"));
        veh.attributes.push_back(er::simpleAttr("Price"));
        veh.keys = {{"Vehicle_id"}};
        s.entities.push_back(veh);
        er::Specialization sp("VEH_SPEC");
        sp.superclass = "VEHICLE";
        sp.disjoint = true;
        sp.total = total;
        er::Subclass car("CAR");
        car.attributes.push_back(er::simpleAttr("Max_speed"));
        car.attributes.push_back(er::simpleAttr("No_of_passengers"));
        er::Subclass truck("TRUCK");
        truck.attributes.push_back(er::simpleAttr("No_of_axles"));
        truck.attributes.push_back(er::simpleAttr("Tonnage"));
        sp.subclasses = {car, truck};
        s.specializations.push_back(sp);
        return s;
    };
    {
        using SpecOption = er::ERToRelationalMapper::SpecOption;
        er::ERSchema s = buildVehicleSpec(/*total=*/true);
        er::ERToRelationalMapper m(s);
        m.step1_regularEntityTypes();
        CHECK(m.step8_specialization(s.specializations.front(), SpecOption::Option8B));
        const er::Relation* car = m.schema().find("CAR");
        CHECK(car != nullptr);
        CHECK(car->hasAttribute("Vehicle_id"));
        CHECK(car->hasAttribute("License_plate_no"));  // inherited superclass attr
        CHECK(car->hasAttribute("Max_speed"));
        CHECK_EQ(car->pkString(), std::string("Vehicle_id"));
        CHECK(m.schema().find("VEHICLE") == nullptr);  // superclass done away with

        // 8B rejected when the specialization is not total (validity check).
        er::ERSchema s2 = buildVehicleSpec(/*total=*/false);
        er::ERToRelationalMapper m2(s2);
        m2.step1_regularEntityTypes();
        CHECK(!m2.step8_specialization(s2.specializations.front(), SpecOption::Option8B));
    }

    // Option 8D: single relation, multiple Boolean type attributes; overlapping
    // (Figure 9.5(d)). PART / {MANUFACTURED_PART, PURCHASED_PART}.
    {
        using SpecOption = er::ERToRelationalMapper::SpecOption;
        er::ERSchema s;
        er::EntityType part("PART");
        part.attributes.push_back(er::simpleAttr("Part_no"));
        part.attributes.push_back(er::simpleAttr("Description"));
        part.keys = {{"Part_no"}};
        s.entities.push_back(part);
        er::Specialization sp("PART_SPEC");
        sp.superclass = "PART";
        sp.disjoint = false;  // overlapping
        sp.total = true;
        er::Subclass man("MANUFACTURED_PART");
        man.flagName = "Mflag";
        man.attributes.push_back(er::simpleAttr("Drawing_no"));
        man.attributes.push_back(er::simpleAttr("Manufacture_date"));
        man.attributes.push_back(er::simpleAttr("Batch_no"));
        er::Subclass pur("PURCHASED_PART");
        pur.flagName = "Pflag";
        pur.attributes.push_back(er::simpleAttr("Supplier_name"));
        pur.attributes.push_back(er::simpleAttr("List_price"));
        sp.subclasses = {man, pur};
        s.specializations.push_back(sp);

        er::ERToRelationalMapper m(s);
        m.step1_regularEntityTypes();
        CHECK(m.step8_specialization(s.specializations.front(), SpecOption::Option8D));
        const er::Relation* p = m.schema().find("PART");
        CHECK(p != nullptr);
        CHECK(p->hasAttribute("Mflag"));
        CHECK(p->hasAttribute("Pflag"));
        CHECK(p->hasAttribute("Drawing_no"));
        CHECK(p->hasAttribute("Supplier_name"));
        CHECK(m.schema().find("MANUFACTURED_PART") == nullptr);

        // 8C rejected for overlapping subclasses (validity check, p. 299).
        er::ERToRelationalMapper m2(s);
        m2.step1_regularEntityTypes();
        CHECK(!m2.step8_specialization(s.specializations.front(), SpecOption::Option8C));
    }

    // ===================================================================
    // Step 9: OWNER category over PERSON, BANK, COMPANY (pp. 302-303).
    // Different keys -> surrogate key Owner_id.
    // ===================================================================
    {
        er::ERSchema s;
        er::EntityType person("PERSON");
        person.attributes.push_back(er::simpleAttr("Ssn"));
        person.attributes.push_back(er::simpleAttr("Driver_license_no"));
        person.keys = {{"Ssn"}};
        er::EntityType bank("BANK");
        bank.attributes.push_back(er::simpleAttr("Bname"));
        bank.keys = {{"Bname"}};
        er::EntityType company("COMPANY");
        company.attributes.push_back(er::simpleAttr("Cname"));
        company.keys = {{"Cname"}};
        s.entities = {person, bank, company};

        er::Category owner("OWNER");
        owner.superclasses = {"PERSON", "BANK", "COMPANY"};
        owner.surrogateKeyName = "Owner_id";
        s.categories.push_back(owner);

        er::ERToRelationalMapper m(s);
        m.step1_regularEntityTypes();
        m.step9_category(s.categories.front());

        const er::Relation* own = m.schema().find("OWNER");
        CHECK(own != nullptr);
        CHECK_EQ(own->pkString(), std::string("Owner_id"));   // surrogate key
        CHECK(m.schema().find("PERSON")->hasAttribute("Owner_id"));
        CHECK(m.schema().find("BANK")->hasAttribute("Owner_id"));
        CHECK(m.schema().find("PERSON")->foreignKeyTo("OWNER") != nullptr);
    }

    // Category whose superclasses share a key -> no surrogate (p. 303).
    {
        er::ERSchema s;
        er::EntityType car("CAR");
        car.attributes.push_back(er::simpleAttr("Vehicle_id"));
        car.keys = {{"Vehicle_id"}};
        er::EntityType truck("TRUCK");
        truck.attributes.push_back(er::simpleAttr("Vehicle_id"));
        truck.keys = {{"Vehicle_id"}};
        s.entities = {car, truck};
        er::Category rv("REGISTERED_VEHICLE");
        rv.superclasses = {"CAR", "TRUCK"};
        s.categories.push_back(rv);

        er::ERToRelationalMapper m(s);
        m.step1_regularEntityTypes();
        m.step9_category(s.categories.front());
        const er::Relation* rvRel = m.schema().find("REGISTERED_VEHICLE");
        CHECK(rvRel != nullptr);
        CHECK_EQ(rvRel->pkString(), std::string("Vehicle_id"));  // shared key, no surrogate
    }

    // ===================================================================
    // Table 9.1 correspondence (p. 297).
    // ===================================================================
    {
        std::string t = er::ERToRelationalMapper::table_9_1();
        CHECK(t.find("Entity type") != std::string::npos);
        CHECK(t.find("Relationship relation and two foreign keys") != std::string::npos);
        CHECK(t.find("Set of simple component attributes") != std::string::npos);
    }

    // ===================================================================
    // Section 12.4.2: EER-to-ODL mapping on a small part of COMPANY (p. 407).
    // ===================================================================
    {
        er::ERSchema s = buildCompany();
        er::EERToODLMapper odlMapper(s);
        std::string odl = odlMapper.odl();

        // Step 1: an ODL class per entity type, with extent and key.
        CHECK(odl.find("class EMPLOYEE") != std::string::npos);
        CHECK(odl.find("extent EMPLOYEES") != std::string::npos);
        CHECK(odl.find("key Ssn") != std::string::npos);
        // Composite attribute -> struct; multivalued -> set<> constructor.
        CHECK(odl.find("attribute struct { string Fname;") != std::string::npos);
        CHECK(odl.find("attribute set<string> Locations;") != std::string::npos);
        // Step 2: relationship property with inverse; 1:N direction -> set<>.
        CHECK(odl.find("relationship DEPARTMENT department inverse DEPARTMENT::employees;") !=
              std::string::npos);
        CHECK(odl.find("relationship set<EMPLOYEE> employees inverse EMPLOYEE::department;") !=
              std::string::npos);
        // Step 3: operations placeholder emitted.
        CHECK(odl.find("void init();") != std::string::npos);
    }

    return testing::summary("er_mapping");
}
