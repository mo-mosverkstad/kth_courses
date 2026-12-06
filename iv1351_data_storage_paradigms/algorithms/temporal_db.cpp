// ============================================================================
// temporal_db.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 26, Section 26.2 "Temporal Database Concepts" (printed pages 974-987).
//
// Implemented algorithms (with printed-page citations):
//   - Time representation at a granularity (day): time points, the special
//     value "now"/"until changed", and time periods [start,end]
//                                          Section 26.2.1 (pp. 975-977)  TimePoint
//   - Period operations BEFORE/AFTER/INCLUDES/INCLUDED_IN/OVERLAPS/
//     MEETS_BEFORE/MEETS_AFTER (DURING = INCLUDED_IN; MEETS)
//                                          Section 26.2.4 (p. 985)  TimeInterval
//   - Valid-time relations with tuple versioning: insert, update (close current
//     version, insert new; proactive/retroactive/simultaneous), delete (close
//     version), current-state view, as-of query
//                                          Section 26.2.2 (pp. 977-979)  ValidTimeRelation
//   - Transaction-time relations (Tst/Tet, uc; never physically deleted;
//     rollback to a past state)
//                                          Section 26.2.2 (pp. 979-980)  TransactionTimeRelation
//   - Bitemporal relations: 3-step update (V2 closes old valid version, V3 is
//     the new current version, V's Tet set to TS(T)); delete; insert
//                                          Section 26.2.2 (pp. 980-982)  BitemporalRelation
//   - Attribute versioning for a single complex object: per-attribute history
//     of <Vst,Vet,value>, lifespan, close-and-append update, value-at
//                                          Section 26.2.3 (pp. 982-984)  AttributeVersionedObject
//   - Temporal querying: as-of a point, during an interval; time-series
//     temporal aggregation over higher-granularity buckets
//                                          Sections 26.2.4-26.2.5 (pp. 984-987)
//
// The book uses day granularity for the EMP_VT / DEPT_VT examples; we encode a
// day as a proleptic Gregorian serial day number so that "the point before
// 2003-06-01 is 2003-05-31" holds exactly (Section 26.2.2, p. 978). TSQL2 is
// only described, not given as algorithms, so its surface syntax is not parsed.
// ============================================================================
#pragma once

#include <algorithm>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace dbbook {
namespace temporal {

// ---- Time point at day granularity (Section 26.2.1, pp. 975-977) ----------
// A time point is a serial day number, or the temporal variable "now" (valid
// time) / "uc = until changed" (transaction time), both represented by nowFlag.
class TimePoint {
  public:
    TimePoint() : serial_(0), now_(false) {}

    static TimePoint fromDays(long long d) { return TimePoint(d, false); }
    static TimePoint now() { return TimePoint(0, true); }

    // Build from a Gregorian calendar date (proleptic), day granularity.
    static TimePoint fromDate(int y, int m, int d) { return TimePoint(daysFromCivil(y, m, d), false); }

    bool isNow() const { return now_; }
    long long serial() const { return serial_; }

    // The immediately preceding point in day granularity (p. 978: Vet is set to
    // one less than the new valid start time). "now" has no predecessor here.
    TimePoint prev() const { return TimePoint(serial_ - 1, false); }
    TimePoint next() const { return TimePoint(serial_ + 1, false); }

    // Ordering treats "now"/"uc" as +infinity (the current, open end).
    bool operator<(const TimePoint& o) const {
        if (now_) return false;
        if (o.now_) return true;
        return serial_ < o.serial_;
    }
    bool operator<=(const TimePoint& o) const { return !(o < *this); }
    bool operator>(const TimePoint& o) const { return o < *this; }
    bool operator>=(const TimePoint& o) const { return !(*this < o); }
    bool operator==(const TimePoint& o) const { return now_ == o.now_ && (now_ || serial_ == o.serial_); }
    bool operator!=(const TimePoint& o) const { return !(*this == o); }

    // Human-readable YYYY-MM-DD, or "Now" for the open end.
    std::string toString() const {
        if (now_) return "Now";
        int y, m, d;
        civilFromDays(serial_, y, m, d);
        char buf[40];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
        return std::string(buf);
    }

  private:
    long long serial_;
    bool now_;
    TimePoint(long long s, bool n) : serial_(s), now_(n) {}

    // Howard Hinnant's days_from_civil / civil_from_days (public-domain).
    static long long daysFromCivil(int y, unsigned m, unsigned d) {
        y -= m <= 2;
        const long long era = (y >= 0 ? y : y - 399) / 400;
        const unsigned yoe = static_cast<unsigned>(y - era * 400);
        const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + static_cast<long long>(doe) - 719468;
    }
    static void civilFromDays(long long z, int& y, int& m, int& d) {
        z += 719468;
        const long long era = (z >= 0 ? z : z - 146096) / 146097;
        const unsigned doe = static_cast<unsigned>(z - era * 146097);
        const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        const int yr = static_cast<int>(yoe) + static_cast<int>(era) * 400;
        const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        const unsigned mp = (5 * doy + 2) / 153;
        d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
        m = static_cast<int>(mp + (mp < 10 ? 3 : -9));
        y = yr + (m <= 2);
    }
};

// ---- Time period / interval (Section 26.2.1 p. 976, 26.2.4 p. 985) --------
// [start, end] interpreted as the set of points from start to end inclusive.
class TimeInterval {
  public:
    TimeInterval(TimePoint s, TimePoint e) : start_(s), end_(e) {}

    TimePoint start() const { return start_; }
    TimePoint end() const { return end_; }

    // The operations from Section 26.2.4 (p. 985). Each takes the query period
    // [t1, t2] and uses this tuple period [Vst, Vet].
    bool includes(const TimeInterval& q) const {  // [Vst,Vet] INCLUDES [t1,t2]
        return q.start_ >= start_ && q.end_ <= end_;
    }
    bool includedIn(const TimeInterval& q) const {  // INCLUDED_IN (a.k.a. DURING)
        return q.start_ <= start_ && q.end_ >= end_;
    }
    bool during(const TimeInterval& q) const { return includedIn(q); }
    bool overlaps(const TimeInterval& q) const {  // OVERLAPS / INTERSECTS_WITH
        return q.start_ <= end_ && q.end_ >= start_;
    }
    bool before(const TimeInterval& q) const { return q.start_ >= end_; }  // BEFORE: t1 >= Vet
    bool after(const TimeInterval& q) const { return q.end_ <= start_; }   // AFTER:  t2 <= Vst
    bool meetsBefore(const TimeInterval& q) const { return q.start_ == end_.next(); }  // t1 = Vet+1
    bool meetsAfter(const TimeInterval& q) const { return q.end_.next() == start_; }   // t2+1 = Vst

    bool containsPoint(TimePoint p) const { return start_ <= p && p <= end_; }

  private:
    TimePoint start_, end_;
};

// A temporal tuple is a set of named numeric attribute values plus timestamps.
// (Names such as "Smith" are stored under a key, e.g. by Ssn; the derived
// examples only need numeric columns, so values are long long. Noted.)
using Attrs = std::map<std::string, long long>;

// ===========================================================================
// Valid-time relation with tuple versioning (Section 26.2.2, pp. 977-979)
// ===========================================================================
class ValidTimeRelation {
  public:
    struct Version {
        long long key;      // nontemporal key (e.g. Ssn)
        Attrs attrs;        // the other (numeric) attributes
        TimePoint vst, vet; // valid start / end time
    };

    explicit ValidTimeRelation(std::string keyName) : keyName_(std::move(keyName)) {}

    // Insert a new entity: create its first version, current (Vet = now),
    // Vst = effective real-world start time (p. 979).
    void insert(long long key, const Attrs& attrs, TimePoint vst) {
        versions_.push_back(Version{key, attrs, vst, TimePoint::now()});
    }

    // Update: close the current version at (validTime - 1) and insert a new
    // current version starting at validTime (p. 978). Works for proactive,
    // retroactive and simultaneous updates alike -- the caller supplies the
    // effective valid time.
    void update(long long key, const Attrs& changed, TimePoint validTime) {
        Version* cur = currentVersion(key);
        if (cur == nullptr) throw std::invalid_argument("no current version to update");
        Attrs merged = cur->attrs;
        for (const auto& kv : changed) merged[kv.first] = kv.second;
        TimePoint newVst = validTime;
        cur->vet = newVst.prev();  // close current version at one point before
        versions_.push_back(Version{key, merged, newVst, TimePoint::now()});
    }

    // Delete: close the current version at the given effective time (p. 979).
    void remove(long long key, TimePoint effective) {
        Version* cur = currentVersion(key);
        if (cur == nullptr) throw std::invalid_argument("no current version to delete");
        cur->vet = effective;
    }

    // Current-state view: the versions whose Vet is now (p. 978).
    std::vector<Version> currentState() const {
        std::vector<Version> out;
        for (const Version& v : versions_)
            if (v.vet.isNow()) out.push_back(v);
        return out;
    }

    // "As of" a time point T: the version of each entity valid at T, i.e. the
    // version whose [Vst,Vet] contains T (Section 26.2.4, p. 986).
    std::vector<Version> asOf(TimePoint t) const {
        std::vector<Version> out;
        for (const Version& v : versions_)
            if (TimeInterval(v.vst, v.vet).containsPoint(t)) out.push_back(v);
        return out;
    }

    // All versions overlapping a query period (pure time condition, p. 985).
    std::vector<Version> during(const TimeInterval& q) const {
        std::vector<Version> out;
        for (const Version& v : versions_)
            if (TimeInterval(v.vst, v.vet).overlaps(q)) out.push_back(v);
        return out;
    }

    // Versions of one entity, in insertion order.
    std::vector<Version> versionsOf(long long key) const {
        std::vector<Version> out;
        for (const Version& v : versions_)
            if (v.key == key) out.push_back(v);
        return out;
    }

    const std::vector<Version>& all() const { return versions_; }
    std::size_t size() const { return versions_.size(); }

  private:
    std::string keyName_;
    std::vector<Version> versions_;

    Version* currentVersion(long long key) {
        for (Version& v : versions_)
            if (v.key == key && v.vet.isNow()) return &v;
        return nullptr;
    }
};

// ===========================================================================
// Transaction-time relation (Section 26.2.2, pp. 979-980)
// Tuples are never physically deleted; a logical change sets Tet from uc to the
// transaction timestamp and (for insert/update) adds a new tuple with uc.
// ===========================================================================
class TransactionTimeRelation {
  public:
    struct Version {
        long long key;
        Attrs attrs;
        TimePoint tst, tet;  // transaction start / end; tet = uc (now) if current
    };

    // Insert a new tuple recorded at transaction time ts (uc end).
    void insert(long long key, const Attrs& attrs, TimePoint ts) {
        versions_.push_back(Version{key, attrs, ts, TimePoint::now()});
    }

    // Update: close the current tuple (set Tet = ts) and add a new current one.
    void update(long long key, const Attrs& changed, TimePoint ts) {
        Version* cur = currentVersion(key);
        if (cur == nullptr) throw std::invalid_argument("no current tuple to update");
        Attrs merged = cur->attrs;
        for (const auto& kv : changed) merged[kv.first] = kv.second;
        cur->tet = ts;
        versions_.push_back(Version{key, merged, ts, TimePoint::now()});
    }

    // Logical delete: close the current tuple; nothing is physically removed.
    void remove(long long key, TimePoint ts) {
        Version* cur = currentVersion(key);
        if (cur == nullptr) throw std::invalid_argument("no current tuple to delete");
        cur->tet = ts;
    }

    // Rollback database state at past time T: tuples whose [Tst,Tet] include T
    // (Section 26.2.2, p. 980).
    std::vector<Version> rollback(TimePoint t) const {
        std::vector<Version> out;
        for (const Version& v : versions_)
            if (TimeInterval(v.tst, v.tet).containsPoint(t)) out.push_back(v);
        return out;
    }

    const std::vector<Version>& all() const { return versions_; }
    std::size_t size() const { return versions_.size(); }

  private:
    std::vector<Version> versions_;
    Version* currentVersion(long long key) {
        for (Version& v : versions_)
            if (v.key == key && v.tet.isNow()) return &v;
        return nullptr;
    }
};

// ===========================================================================
// Bitemporal relation (Section 26.2.2, pp. 980-982)
// Update applies the three physical changes of p. 980: V2 closes the previous
// valid version at VT-, V3 is the new current version, and V.Tet is set to
// TS(T). No attributes are physically changed except Tet of the old current.
// ===========================================================================
class BitemporalRelation {
  public:
    struct Version {
        long long key;
        Attrs attrs;
        TimePoint vst, vet;  // valid time
        TimePoint tst, tet;  // transaction time (tet = uc when current)
    };

    // Insert: first version, Vet = now, Tet = uc (p. 982, tuple V11).
    void insert(long long key, const Attrs& attrs, TimePoint vst, TimePoint ts) {
        versions_.push_back(Version{key, attrs, vst, TimePoint::now(), ts, TimePoint::now()});
    }

    // Update with new values effective at valid time vt, transaction stamp ts.
    void update(long long key, const Attrs& changed, TimePoint vt, TimePoint ts) {
        Version* cur = currentVersion(key);  // uc in Tet and now in Vet
        if (cur == nullptr) throw std::invalid_argument("no current version to update");
        const Version base = *cur;

        // (1) V2: copy of current closed at valid time VT-, Tst=TS(T), Tet=uc.
        Version v2 = base;
        v2.vet = vt.prev();
        v2.tst = ts;
        v2.tet = TimePoint::now();

        // (2) V3: new current version with the updated values.
        Version v3 = base;
        for (const auto& kv : changed) v3.attrs[kv.first] = kv.second;
        v3.vst = vt;
        v3.vet = TimePoint::now();
        v3.tst = ts;
        v3.tet = TimePoint::now();

        // (3) V.Tet := TS(T): the old current is no longer correct.
        cur->tet = ts;

        versions_.push_back(v2);
        versions_.push_back(v3);
    }

    // Logical delete effective at valid time vt (p. 982, V9/V10): close the
    // current version's Tet, and add a final version with Vet = vt.
    void remove(long long key, TimePoint vt, TimePoint ts) {
        Version* cur = currentVersion(key);
        if (cur == nullptr) throw std::invalid_argument("no current version to delete");
        Version vfinal = *cur;
        vfinal.vet = vt;
        vfinal.tst = ts;
        vfinal.tet = TimePoint::now();
        cur->tet = ts;
        versions_.push_back(vfinal);
    }

    // Currently-correct tuples (Tet = uc), i.e. the valid-time snapshot (p. 980).
    std::vector<Version> currentlyCorrect() const {
        std::vector<Version> out;
        for (const Version& v : versions_)
            if (v.tet.isNow()) out.push_back(v);
        return out;
    }

    // As-of query: valid-time version at vt among currently-correct tuples
    // (AS_OF clause, p. 986).
    std::vector<Version> asOfValid(TimePoint vt) const {
        std::vector<Version> out;
        for (const Version& v : versions_)
            if (v.tet.isNow() && TimeInterval(v.vst, v.vet).containsPoint(vt)) out.push_back(v);
        return out;
    }

    const std::vector<Version>& all() const { return versions_; }
    std::size_t size() const { return versions_.size(); }

  private:
    std::vector<Version> versions_;
    Version* currentVersion(long long key) {
        for (Version& v : versions_)
            if (v.key == key && v.tet.isNow() && v.vet.isNow()) return &v;
        return nullptr;
    }
};

// ===========================================================================
// Attribute versioning for a single complex object (Section 26.2.3, pp. 982-984)
// Each time-varying attribute keeps a list of <Vst,Vet,value> ordered by Vst;
// an update closes the current attribute version and appends a new one, so
// attributes may change asynchronously. A lifespan bounds the whole object.
// ===========================================================================
class AttributeVersionedObject {
  public:
    struct AttrVersion {
        TimePoint vst, vet;
        long long value;
    };

    // Open the object's lifespan at start (p. 984).
    explicit AttributeVersionedObject(TimePoint lifespanStart)
        : lifespanStart_(lifespanStart), lifespanEnd_(TimePoint::now()) {}

    // Set the initial value of a time-varying attribute (current = now end).
    void setInitial(const std::string& attr, long long value, TimePoint vst) {
        history_[attr].push_back(AttrVersion{vst, TimePoint::now(), value});
    }

    // Update one attribute: close its current version at validTime-1 and append
    // a new current version (p. 984). Only this attribute changes.
    void update(const std::string& attr, long long value, TimePoint validTime) {
        auto& hist = history_[attr];
        if (hist.empty()) { setInitial(attr, value, validTime); return; }
        AttrVersion& cur = hist.back();
        if (!cur.vet.isNow()) throw std::invalid_argument("current attribute version already closed");
        cur.vet = validTime.prev();
        hist.push_back(AttrVersion{validTime, TimePoint::now(), value});
    }

    // Logical deletion of the object closes its lifespan (p. 984).
    void close(TimePoint end) { lifespanEnd_ = end; }

    // Value of an attribute at a time point (the version whose period contains
    // it); throws if undefined at that time.
    long long valueAt(const std::string& attr, TimePoint t) const {
        auto it = history_.find(attr);
        if (it == history_.end()) throw std::invalid_argument("no such attribute");
        for (const AttrVersion& v : it->second)
            if (TimeInterval(v.vst, v.vet).containsPoint(t)) return v.value;
        throw std::invalid_argument("attribute undefined at time");
    }

    const std::vector<AttrVersion>& historyOf(const std::string& attr) const {
        return history_.at(attr);
    }
    TimePoint lifespanStart() const { return lifespanStart_; }
    TimePoint lifespanEnd() const { return lifespanEnd_; }

  private:
    TimePoint lifespanStart_, lifespanEnd_;
    std::map<std::string, std::vector<AttrVersion>> history_;
};

// ===========================================================================
// Time-series temporal aggregation (Section 26.2.5, pp. 986-987)
// A time series is point/event data at fixed calendar points; typical queries
// aggregate over a higher granularity (e.g. weekly max from daily values).
// ===========================================================================
class TimeSeries {
  public:
    void add(TimePoint t, double value) { points_.push_back({t, value}); }

    // Aggregate values whose day serial / bucketSize is equal into buckets;
    // returns, per bucket key, the chosen aggregate. bucketSize in days.
    enum class Agg { Sum, Max, Min, Avg };

    std::map<long long, double> aggregate(long long bucketSize, Agg agg) const {
        std::map<long long, std::vector<double>> buckets;
        for (const auto& p : points_)
            buckets[p.first.serial() / bucketSize].push_back(p.second);
        std::map<long long, double> out;
        for (const auto& kv : buckets) {
            const std::vector<double>& vs = kv.second;
            double r = vs.front();
            if (agg == Agg::Sum || agg == Agg::Avg) {
                double s = 0;
                for (double v : vs) s += v;
                r = (agg == Agg::Avg) ? s / static_cast<double>(vs.size()) : s;
            } else if (agg == Agg::Max) {
                for (double v : vs) r = std::max(r, v);
            } else {  // Min
                for (double v : vs) r = std::min(r, v);
            }
            out[kv.first] = r;
        }
        return out;
    }

  private:
    std::vector<std::pair<TimePoint, double>> points_;
};

}  // namespace temporal
}  // namespace dbbook
