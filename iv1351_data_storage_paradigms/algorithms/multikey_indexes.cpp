// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 17 "Indexing Structures for Files and Physical Database Design".
//
// Multiple-key access and other index types. Structures implemented here:
//   - Ordered index on multiple attributes: lexicographic composite key
//       (17.4.1, pp. 631-632).                                              -> CompositeIndex
//   - Partitioned hashing: per-attribute sub-addresses concatenated into the
//       bucket address; equality and partial (wildcard) lookup (17.4.2, p. 632). -> PartitionedHashing
//   - Grid file: one linear scale per dimension, grid array cells pointing to
//       buckets; point and range access (17.4.3, pp. 632-633).              -> GridFile
//   - Hash index: secondary hash structure on a search key, entries <K, Pr>
//       (17.5.1, pp. 633-634).                                              -> HashIndex
//   - Bitmap index: one bitmap per distinct value with AND/OR/NOT/COUNT and
//       an existence bitmap for deleted rows (17.5.2, pp. 634-636).         -> BitmapIndex
//   - Function-based index: index key is a function of a field, e.g. UPPER(name)
//       (17.5.3, pp. 637-638).                                              -> FunctionBasedIndex
//   - Logical index: entries <K, Kp> mapping to a primary-key value instead of a
//       physical address (17.6.1, pp. 638-639).                             -> LogicalIndex
//
// Include-only module: no header file, only standard headers, no main().
#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace multikey {

// ---------------------------------------------------------------------------
// 17.4.1 Ordered index on multiple attributes (pp. 631-632).
// Composite key = tuple of attribute values ordered lexicographically, e.g.
// <3, n> precedes <4, m> for all m, n.
// ---------------------------------------------------------------------------
class CompositeIndex {
public:
    using Tuple = std::vector<long long>;
    struct Entry {
        Tuple key;
        std::size_t ptr;
    };

    void insert(Tuple key, std::size_t ptr) {
        entries_.push_back(Entry{std::move(key), ptr});
        sorted_ = false;
    }

    // Establish the lexicographic ordering on the composite key.
    void build() {
        std::sort(entries_.begin(), entries_.end(),
                  [](const Entry& a, const Entry& b) { return a.key < b.key; });
        sorted_ = true;
    }

    std::size_t size() const { return entries_.size(); }
    const std::vector<Entry>& entries() const { return entries_; }

    // Exact match on the full composite key.
    std::vector<std::size_t> search_exact(const Tuple& key) const {
        std::vector<std::size_t> out;
        for (const Entry& e : entries_)
            if (e.key == key) out.push_back(e.ptr);
        return out;
    }

    // Prefix (partial) match, e.g. all tuples with Dno = 4 regardless of Age.
    // This is the query the single composite ordering supports but partitioned
    // hashing cannot do on a trailing attribute.
    std::vector<std::size_t> search_prefix(const Tuple& prefix) const {
        std::vector<std::size_t> out;
        for (const Entry& e : entries_) {
            if (e.key.size() < prefix.size()) continue;
            if (std::equal(prefix.begin(), prefix.end(), e.key.begin())) out.push_back(e.ptr);
        }
        return out;
    }

    bool is_sorted() const { return sorted_; }

private:
    std::vector<Entry> entries_;
    bool sorted_ = false;
};

// ---------------------------------------------------------------------------
// 17.4.2 Partitioned hashing (p. 632).
// Each of the n key components hashes to its own sub-address of a fixed number
// of bits; the bucket address is the concatenation of those bit strings.
// Deterministic choice: sub-address = value mod 2^bits, written big-endian.
// Suitable for equality only; a partial query on some attributes scans every
// bucket whose address matches on the given components (wildcard on the rest).
// ---------------------------------------------------------------------------
class PartitionedHashing {
public:
    explicit PartitionedHashing(std::vector<std::size_t> bits_per_attr)
        : bits_(std::move(bits_per_attr)) {}

    // value mod 2^nbits as an nbits-wide big-endian bit string.
    static std::string to_bits(std::size_t value, std::size_t nbits) {
        std::string s(nbits, '0');
        for (std::size_t i = 0; i < nbits; ++i) {
            std::size_t bit = (value >> i) & 1u;  // bit 0 is least significant
            s[nbits - 1 - i] = bit ? '1' : '0';
        }
        return s;
    }

    // Concatenate the per-attribute sub-addresses into the full bucket address.
    std::string bucket_address(const std::vector<std::size_t>& values) const {
        std::string addr;
        for (std::size_t i = 0; i < values.size(); ++i) addr += to_bits(values[i], bits_[i]);
        return addr;
    }

    void insert(const std::vector<std::size_t>& values, std::size_t ptr) {
        buckets_[bucket_address(values)].push_back(ptr);
    }

    // Equality on the full composite key: one bucket.
    std::vector<std::size_t> search_equality(const std::vector<std::size_t>& values) const {
        auto it = buckets_.find(bucket_address(values));
        return it == buckets_.end() ? std::vector<std::size_t>{} : it->second;
    }

    // Partial query: values[i] >= 0 is a fixed component, values[i] < 0 is a wildcard.
    // Returns every bucket address that must be scanned (the book's "*** 10101" set).
    std::vector<std::string> buckets_to_scan(const std::vector<long long>& values) const {
        std::vector<std::string> addresses{std::string()};
        for (std::size_t i = 0; i < values.size(); ++i) {
            std::vector<std::string> next;
            if (values[i] >= 0) {
                std::string part = to_bits(static_cast<std::size_t>(values[i]), bits_[i]);
                for (const std::string& a : addresses) next.push_back(a + part);
            } else {
                // Wildcard: enumerate all 2^bits_[i] sub-addresses.
                std::size_t combos = std::size_t{1} << bits_[i];
                for (const std::string& a : addresses)
                    for (std::size_t v = 0; v < combos; ++v) next.push_back(a + to_bits(v, bits_[i]));
            }
            addresses.swap(next);
        }
        std::sort(addresses.begin(), addresses.end());
        return addresses;
    }

private:
    std::vector<std::size_t> bits_;
    std::map<std::string, std::vector<std::size_t>> buckets_;
};

// ---------------------------------------------------------------------------
// 17.4.3 Grid files (pp. 632-633).
// One linear scale per search attribute. A scale is a sorted list of thresholds;
// a value maps to the number of thresholds it meets or exceeds. The grid array
// maps a cell (one coordinate per dimension) to a bucket of record pointers.
// Strong point: range queries map to a set of cells.
// ---------------------------------------------------------------------------
class GridFile {
public:
    using Point = std::vector<double>;
    using Cell = std::vector<std::size_t>;

    explicit GridFile(std::vector<std::vector<double>> scales) : scales_(std::move(scales)) {}

    // Position of `value` on the linear scale for `dim`: count of thresholds <= value.
    std::size_t scale_index(std::size_t dim, double value) const {
        const std::vector<double>& s = scales_[dim];
        return static_cast<std::size_t>(std::upper_bound(s.begin(), s.end(), value) - s.begin());
    }

    // Map a point to its grid cell.
    Cell cell(const Point& point) const {
        Cell c(point.size());
        for (std::size_t d = 0; d < point.size(); ++d) c[d] = scale_index(d, point[d]);
        return c;
    }

    void insert(const Point& point, std::size_t ptr) { grid_[cell(point)].push_back(ptr); }

    // Point access: the bucket for the point's cell.
    std::vector<std::size_t> search_point(const Point& point) const {
        auto it = grid_.find(cell(point));
        return it == grid_.end() ? std::vector<std::size_t>{} : it->second;
    }

    // Range access: union of the buckets for every cell in the hyper-rectangle
    // [lo, hi] mapped through the scales.
    std::vector<std::size_t> search_range(const Point& lo, const Point& hi) const {
        Cell lo_cell = cell(lo), hi_cell = cell(hi);
        std::vector<std::size_t> out;
        for (const auto& kv : grid_) {
            bool inside = true;
            for (std::size_t d = 0; d < kv.first.size(); ++d)
                if (kv.first[d] < lo_cell[d] || kv.first[d] > hi_cell[d]) {
                    inside = false;
                    break;
                }
            if (inside) out.insert(out.end(), kv.second.begin(), kv.second.end());
        }
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
        return out;
    }

private:
    std::vector<std::vector<double>> scales_;      // thresholds per dimension
    std::map<Cell, std::vector<std::size_t>> grid_;  // grid array -> bucket
};

// ---------------------------------------------------------------------------
// 17.5.1 Hash index (pp. 633-634).
// Secondary structure hashing on a search key other than the file's organizing
// key; entries <K, Pr>. Book example: hash = (sum of digits of Emp_id) mod 10.
// ---------------------------------------------------------------------------
class HashIndex {
public:
    struct Entry {
        long long key;
        std::size_t rec_ptr;
    };

    explicit HashIndex(std::size_t num_buckets = 10) : num_buckets_(num_buckets) {}

    // Sum-of-digits modulo m, the hash used in Figure 17.15.
    static std::size_t sum_of_digits_mod(long long key, std::size_t m) {
        long long v = key < 0 ? -key : key;
        std::size_t sum = 0;
        if (v == 0) sum = 0;
        while (v > 0) {
            sum += static_cast<std::size_t>(v % 10);
            v /= 10;
        }
        return sum % m;
    }

    std::size_t hash(long long key) const { return sum_of_digits_mod(key, num_buckets_); }

    void insert(long long key, std::size_t rec_ptr) {
        buckets_[hash(key)].push_back(Entry{key, rec_ptr});
    }

    // Hash search on K: returns the record pointer and the bucket it was found in.
    bool search(long long key, std::size_t& rec_ptr, std::size_t& bucket) const {
        bucket = hash(key);
        auto it = buckets_.find(bucket);
        if (it == buckets_.end()) return false;
        for (const Entry& e : it->second)
            if (e.key == key) {
                rec_ptr = e.rec_ptr;
                return true;
            }
        return false;
    }

private:
    std::size_t num_buckets_;
    std::map<std::size_t, std::vector<Entry>> buckets_;
};

// ---------------------------------------------------------------------------
// 17.5.2 Bitmap index (pp. 634-636).
// One bit vector per distinct value of a column; bit i is 1 if row i has that
// value. AND/OR intersect/union bitmaps; NOT complements within the existence
// bitmap so deleted rows never qualify. Deletion clears the existence bit
// instead of renumbering rows.
// ---------------------------------------------------------------------------
class BitmapIndex {
public:
    explicit BitmapIndex(std::size_t num_rows)
        : num_rows_(num_rows), existence_(num_rows, false) {}

    // Record that row `row` has `value`; also marks the row as existing.
    void set(std::size_t row, const std::string& value) {
        auto& bm = bitmaps_[value];
        if (bm.size() < num_rows_) bm.resize(num_rows_, false);
        bm[row] = true;
        existence_[row] = true;
    }

    std::size_t num_rows() const { return num_rows_; }

    // Bitmap for a value (all zeros if the value was never seen).
    std::vector<bool> bitmap(const std::string& value) const {
        auto it = bitmaps_.find(value);
        if (it == bitmaps_.end()) return std::vector<bool>(num_rows_, false);
        return it->second;
    }

    static std::vector<bool> bit_and(const std::vector<bool>& a, const std::vector<bool>& b) {
        std::vector<bool> r(a.size(), false);
        for (std::size_t i = 0; i < a.size(); ++i) r[i] = a[i] && b[i];
        return r;
    }
    static std::vector<bool> bit_or(const std::vector<bool>& a, const std::vector<bool>& b) {
        std::vector<bool> r(a.size(), false);
        for (std::size_t i = 0; i < a.size(); ++i) r[i] = a[i] || b[i];
        return r;
    }
    // Complement, restricted to rows that still exist (p. 636 existence bitmap).
    std::vector<bool> bit_not(const std::vector<bool>& a) const {
        std::vector<bool> r(a.size(), false);
        for (std::size_t i = 0; i < a.size(); ++i) r[i] = (!a[i]) && existence_[i];
        return r;
    }

    // Row ids set in a bitmap.
    static std::vector<std::size_t> rows(const std::vector<bool>& bm) {
        std::vector<std::size_t> out;
        for (std::size_t i = 0; i < bm.size(); ++i)
            if (bm[i]) out.push_back(i);
        return out;
    }
    // COUNT: number of 1 bits.
    static std::size_t count(const std::vector<bool>& bm) {
        std::size_t n = 0;
        for (bool b : bm)
            if (b) ++n;
        return n;
    }

    // Deletion: clear the existence bit; do not renumber rows.
    void delete_row(std::size_t row) { existence_[row] = false; }
    const std::vector<bool>& existence() const { return existence_; }

private:
    std::size_t num_rows_;
    std::map<std::string, std::vector<bool>> bitmaps_;
    std::vector<bool> existence_;
};

// ---------------------------------------------------------------------------
// 17.5.3 Function-based index (pp. 637-638).
// The index key is the result of a function over a field, e.g. UPPER(Lname).
// Queries that apply the same function use the index instead of a full scan.
// ---------------------------------------------------------------------------
class FunctionBasedIndex {
public:
    using Fn = std::function<std::string(const std::string&)>;

    explicit FunctionBasedIndex(Fn fn) : fn_(std::move(fn)) {}

    // Convenience function for CREATE INDEX upper_ix ON Employee (UPPER(Lname)).
    static std::string upper(const std::string& s) {
        std::string out(s);
        for (char& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return out;
    }

    // Index the computed key fn(raw) -> record pointer.
    void insert(const std::string& raw, std::size_t rec_ptr) {
        entries_.insert({fn_(raw), rec_ptr});
    }

    // Query by the computed key value (e.g. WHERE UPPER(Lname) = 'SMITH').
    std::vector<std::size_t> search(const std::string& computed_key) const {
        std::vector<std::size_t> out;
        auto range = entries_.equal_range(computed_key);
        for (auto it = range.first; it != range.second; ++it) out.push_back(it->second);
        return out;
    }

    // The key the index would store for a raw field value.
    std::string key_of(const std::string& raw) const { return fn_(raw); }

private:
    Fn fn_;
    std::multimap<std::string, std::size_t> entries_;
};

// ---------------------------------------------------------------------------
// 17.6.1 Logical index (pp. 638-639).
// Entries <K, Kp>: a secondary key K maps to the value Kp of the primary
// organization field, not to a physical address, so the entry survives record
// moves. Lookup returns the primary-key value to resolve via the primary index.
// ---------------------------------------------------------------------------
template <class K = std::string, class Kp = long long>
class LogicalIndex {
public:
    void insert(const K& secondary_key, const Kp& primary_key_value) {
        entries_[secondary_key] = primary_key_value;
    }

    // Returns the primary-key value (not a physical address) for a secondary key.
    bool lookup(const K& secondary_key, Kp& primary_key_value) const {
        auto it = entries_.find(secondary_key);
        if (it == entries_.end()) return false;
        primary_key_value = it->second;
        return true;
    }

    std::size_t size() const { return entries_.size(); }

private:
    std::map<K, Kp> entries_;
};

}  // namespace multikey
}  // namespace dbbook
