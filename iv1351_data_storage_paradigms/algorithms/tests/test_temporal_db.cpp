// Tests for temporal_db.cpp. Reproduces the EMP_VT valid-time example of
// Figure 26.8 (Elmasri & Navathe, 7th ed., p. 978) and the bitemporal update
// of Figure 26.9 (p. 981), citing printed pages.
#include "../temporal_db.cpp"

#include "testing.cpp"

using namespace dbbook::temporal;

// Ssn constants used by the book's examples.
static const long long SMITH = 123456789;
static const long long WONG = 333445555;
static const long long BROWN = 222447777;
static const long long NARAYAN = 666884444;

int main() {
    // ---- TimePoint granularity: predecessor in day granularity (p. 978) ---
    CHECK_EQ(TimePoint::fromDate(2003, 6, 1).prev().toString(), std::string("2003-05-31"));
    CHECK_EQ(TimePoint::fromDate(2001, 2, 1).prev().toString(), std::string("2001-01-31"));
    CHECK(TimePoint::now().isNow());
    CHECK(TimePoint::fromDate(2002, 1, 1) < TimePoint::now());

    // ---- Period operations (Section 26.2.4, p. 985) -----------------------
    TimeInterval v(TimePoint::fromDate(2002, 6, 15), TimePoint::fromDate(2003, 5, 31));
    TimeInterval yr2002(TimePoint::fromDate(2002, 1, 1), TimePoint::fromDate(2002, 12, 31));
    CHECK(v.overlaps(yr2002));                                   // valid during 2002
    TimeInterval early(TimePoint::fromDate(2000, 1, 1), TimePoint::fromDate(2000, 2, 1));
    CHECK(v.after(early));                                       // v is after early
    CHECK(early.before(v));
    TimeInterval jan(TimePoint::fromDate(2002, 1, 1), TimePoint::fromDate(2002, 6, 14));
    CHECK(jan.meetsBefore(v));                                   // jan ends the day before v starts
    TimeInterval small(TimePoint::fromDate(2002, 7, 1), TimePoint::fromDate(2002, 8, 1));
    CHECK(v.includes(small));                                    // v INCLUDES small
    CHECK(small.includedIn(v));                                  // small DURING v

    // ---- Valid-time relation: Smith salary update (Figure 26.8, p. 978) ---
    ValidTimeRelation emp("Ssn");
    emp.insert(SMITH, {{"Salary", 25000}, {"Dno", 5}, {"Supervisor_ssn", 333445555}},
               TimePoint::fromDate(2002, 6, 15));
    // "update the salary of Smith effective on June 1, 2003, to $30000"
    emp.update(SMITH, {{"Salary", 30000}}, TimePoint::fromDate(2003, 6, 1));

    auto smith = emp.versionsOf(SMITH);
    CHECK_EQ(smith.size(), std::size_t{2});
    // Version 1 closed at 2003-05-31 with the old salary.
    CHECK_EQ(smith[0].attrs.at("Salary"), 25000LL);
    CHECK_EQ(smith[0].vst.toString(), std::string("2002-06-15"));
    CHECK_EQ(smith[0].vet.toString(), std::string("2003-05-31"));
    // Version 2 is the new current version.
    CHECK_EQ(smith[1].attrs.at("Salary"), 30000LL);
    CHECK_EQ(smith[1].vst.toString(), std::string("2003-06-01"));
    CHECK(smith[1].vet.isNow());

    // ---- Wong: salary+dept then salary+supervisor (Figure 26.8) ----------
    emp.insert(WONG, {{"Salary", 25000}, {"Dno", 4}, {"Supervisor_ssn", 999887777}},
               TimePoint::fromDate(1999, 8, 20));
    emp.update(WONG, {{"Salary", 30000}, {"Dno", 5}}, TimePoint::fromDate(2001, 2, 1));
    emp.update(WONG, {{"Salary", 40000}, {"Supervisor_ssn", 888665555}},
               TimePoint::fromDate(2002, 4, 1));
    auto wong = emp.versionsOf(WONG);
    CHECK_EQ(wong.size(), std::size_t{3});
    CHECK_EQ(wong[0].vst.toString(), std::string("1999-08-20"));
    CHECK_EQ(wong[0].vet.toString(), std::string("2001-01-31"));
    CHECK_EQ(wong[1].vst.toString(), std::string("2001-02-01"));
    CHECK_EQ(wong[1].vet.toString(), std::string("2002-03-31"));
    CHECK_EQ(wong[2].vst.toString(), std::string("2002-04-01"));
    CHECK(wong[2].vet.isNow());
    CHECK_EQ(wong[2].attrs.at("Salary"), 40000LL);
    CHECK_EQ(wong[2].attrs.at("Dno"), 5LL);  // Dno carried over from version 2

    // ---- Brown: logical delete closes current version (p. 979) -----------
    emp.insert(BROWN, {{"Salary", 28000}, {"Dno", 4}, {"Supervisor_ssn", 999887777}},
               TimePoint::fromDate(2001, 5, 1));
    emp.remove(BROWN, TimePoint::fromDate(2002, 8, 10));
    auto brown = emp.versionsOf(BROWN);
    CHECK_EQ(brown.size(), std::size_t{1});
    CHECK_EQ(brown[0].vet.toString(), std::string("2002-08-10"));
    // No current version for Brown in the current-state view.
    bool brownCurrent = false;
    for (const auto& ver : emp.currentState())
        if (ver.key == BROWN) brownCurrent = true;
    CHECK(!brownCurrent);

    // ---- Narayan: insert only; first version is current (p. 979) ---------
    emp.insert(NARAYAN, {{"Salary", 38000}, {"Dno", 5}, {"Supervisor_ssn", 333445555}},
               TimePoint::fromDate(2003, 8, 1));

    // Current state: Smith(v2), Wong(v3), Narayan -> 3 employees currently valid.
    CHECK_EQ(emp.currentState().size(), std::size_t{3});

    // ---- "As of" queries (Section 26.2.4, p. 986) ------------------------
    // As of 2002-12-31: Smith v1 (25000) and Wong v3 (40000). Brown ended
    // 2002-08-10 and Narayan starts 2003, so neither is valid. 2 versions.
    auto asOf2002 = emp.asOf(TimePoint::fromDate(2002, 12, 31));
    CHECK_EQ(asOf2002.size(), std::size_t{2});
    long long smithSalary2002 = -1, wongSalary2002 = -1;
    for (const auto& ver : asOf2002) {
        if (ver.key == SMITH) smithSalary2002 = ver.attrs.at("Salary");
        if (ver.key == WONG) wongSalary2002 = ver.attrs.at("Salary");
    }
    CHECK_EQ(smithSalary2002, 25000LL);
    CHECK_EQ(wongSalary2002, 40000LL);
    // As of 2003-07-01: Smith v2 (30000), Wong v3 (40000). Brown gone, Narayan
    // not yet. 2 versions.
    CHECK_EQ(emp.asOf(TimePoint::fromDate(2003, 7, 1)).size(), std::size_t{2});

    // ---- Transaction-time relation: never physically deleted (p. 980) ----
    TransactionTimeRelation tt;
    tt.insert(SMITH, {{"Salary", 25000}}, TimePoint::fromDate(2002, 6, 8));
    tt.update(SMITH, {{"Salary", 30000}}, TimePoint::fromDate(2003, 6, 4));
    tt.remove(SMITH, TimePoint::fromDate(2004, 1, 20));
    // Two physical tuples remain even after the logical delete: the insert's
    // tuple (closed by the update) and the update's tuple (closed by delete).
    // Nothing is ever physically removed (p. 980).
    CHECK_EQ(tt.size(), std::size_t{2});
    // Rollback to 2002-12-31 sees the original 25000 tuple as current then.
    auto roll = tt.rollback(TimePoint::fromDate(2002, 12, 31));
    CHECK_EQ(roll.size(), std::size_t{1});
    CHECK_EQ(roll[0].attrs.at("Salary"), 25000LL);

    // ---- Bitemporal relation: 3-step update (Figure 26.9, p. 981) --------
    BitemporalRelation bt;
    bt.insert(SMITH, {{"Salary", 25000}, {"Dno", 5}}, TimePoint::fromDate(2002, 6, 15),
              TimePoint::fromDate(2002, 6, 8));
    CHECK_EQ(bt.size(), std::size_t{1});
    // Transaction 2003-06-04 sets salary 30000 effective 2003-06-01.
    bt.update(SMITH, {{"Salary", 30000}}, TimePoint::fromDate(2003, 6, 1),
              TimePoint::fromDate(2003, 6, 4));
    // One update produces two new tuples (V2, V3) -> 3 total; original kept.
    CHECK_EQ(bt.size(), std::size_t{3});
    // Currently-correct tuples (Tet = uc): V2 (closed valid) and V3 (current).
    CHECK_EQ(bt.currentlyCorrect().size(), std::size_t{2});
    // As-of valid 2002-12-31 among correct tuples: salary still 25000 (V2).
    auto asv = bt.asOfValid(TimePoint::fromDate(2002, 12, 31));
    CHECK_EQ(asv.size(), std::size_t{1});
    CHECK_EQ(asv[0].attrs.at("Salary"), 25000LL);
    // As-of valid 2003-07-01: salary 30000 (V3).
    auto asv2 = bt.asOfValid(TimePoint::fromDate(2003, 7, 1));
    CHECK_EQ(asv2.size(), std::size_t{1});
    CHECK_EQ(asv2[0].attrs.at("Salary"), 30000LL);
    // Bitemporal delete adds tuples, never removes.
    bt.remove(SMITH, TimePoint::fromDate(2004, 1, 19), TimePoint::fromDate(2004, 1, 20));
    CHECK_EQ(bt.size(), std::size_t{4});

    // ---- Attribute versioning (Section 26.2.3, p. 984) -------------------
    AttributeVersionedObject smithObj(TimePoint::fromDate(2002, 6, 15));
    smithObj.setInitial("Salary", 25000, TimePoint::fromDate(2002, 6, 15));
    smithObj.setInitial("Dno", 5, TimePoint::fromDate(2002, 6, 15));
    // Salary changes asynchronously; Dno history untouched.
    smithObj.update("Salary", 30000, TimePoint::fromDate(2003, 6, 1));
    CHECK_EQ(smithObj.historyOf("Salary").size(), std::size_t{2});
    CHECK_EQ(smithObj.historyOf("Dno").size(), std::size_t{1});
    CHECK_EQ(smithObj.valueAt("Salary", TimePoint::fromDate(2002, 12, 31)), 25000LL);
    CHECK_EQ(smithObj.valueAt("Salary", TimePoint::fromDate(2003, 7, 1)), 30000LL);
    CHECK_EQ(smithObj.valueAt("Dno", TimePoint::fromDate(2003, 7, 1)), 5LL);

    // ---- Time-series temporal aggregation (Section 26.2.5, p. 987) -------
    TimeSeries ts;
    // Seven daily closing prices; aggregate into a 7-day (weekly) bucket.
    ts.add(TimePoint::fromDate(2010, 2, 1), 10.0);
    ts.add(TimePoint::fromDate(2010, 2, 2), 12.0);
    ts.add(TimePoint::fromDate(2010, 2, 3), 9.0);
    ts.add(TimePoint::fromDate(2010, 2, 4), 15.0);
    ts.add(TimePoint::fromDate(2010, 2, 5), 11.0);
    auto weeklyMax = ts.aggregate(7, TimeSeries::Agg::Max);
    double maxVal = -1;
    for (const auto& kv : weeklyMax) maxVal = std::max(maxVal, kv.second);
    CHECK_NEAR(maxVal, 15.0, 1e-9);

    return testing::summary("temporal_db");
}
