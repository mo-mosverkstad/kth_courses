// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 29: Overview of Data Warehousing and OLAP
//
// Implemented algorithms:
//   - Multidimensional model: data cube (hypercube) over named dimensions, each with a
//     dimension hierarchy (e.g. product -> product category, region -> country,
//     quarter -> year), built from a fact table; cells hold an aggregate of a measure
//     (SUM, also COUNT / AVG / MIN / MAX) (Section 29.3, pp. 1105-1108, Figures 29.2-29.3)
//                                 -> Dimension::add_member / roll_up_value /
//                                    drill_down_values, FactTable::add_fact,
//                                    AggState::add / merge / value, DataCube::DataCube /
//                                    cells / value / values
//   - Pivoting (rotation) of the cube axes and of a 2-D cross tabulation
//     (Section 29.3, p. 1106, Figure 29.4; Section 29.5, p. 1114)
//                                 -> DataCube::pivot, DataCube::view2d, CrossTab::pivot
//   - Slice: 2-D view of a 3-D cube obtained by fixing a dimension value (p. 1106)
//                                 -> DataCube::slice
//   - Slice and dice: sub-cube by ranges on several dimensions (pp. 1106, 1114)
//                                 -> DataCube::dice
//   - Roll-up display (drill-up): move up a hierarchy, grouping into larger units
//     (pp. 1106-1107, Figure 29.5; p. 1114)  -> DataCube::roll_up
//   - Drill-down display: finer-grained view, limited to the lowest level stored in the
//     warehouse (pp. 1107-1108, Figure 29.6; p. 1114)  -> DataCube::drill_down
//   - Selection (filter by value or range), sorting (by ordinal value), derived (computed)
//     attributes (Section 29.5, p. 1114)
//                                 -> DataCube::selection / selection_by_measure /
//                                    sorting / derived_attribute
//   - CUBE / ROLLUP style computation of all group-by combinations ("unlimited dimensions
//     and aggregation levels", p. 1104; "SQL extensions", p. 1114)
//                                 -> DataCube::cube_operator / rollup_operator
//   - Dimension tables and fact tables; star schema, snowflake schema (normalized
//     dimension tables), fact constellation (Section 29.3, pp. 1108-1110, Figures 29.7-29.9)
//                                 -> DimensionTable, StarSchema::add_fact_table /
//                                    add_reference / resolve / normalize /
//                                    shared_dimension_tables / referential_integrity
//   - Star join: resolve a query by semijoining the fact table with the dimension tables
//     that satisfy the predicates, then grouping (p. 1110, star query of Section 19.8)
//                                 -> StarSchema::star_join / denormalize
//   - Bitmap indexing: one bit vector per value of a low-cardinality domain, bitwise
//     AND / OR for multi-attribute predicates and COUNT (p. 1110, car-size example)
//                                 -> BitVector, BitmapIndex::equals / any_of / count /
//                                    on_fact_column / on_dimension_attribute
//   - Join indexes: dimension values -> tuple IDs of the fact table, possibly over
//     multiple dimensions (p. 1110)  -> JoinIndex::JoinIndex / lookup / aggregate
//   - Building a warehouse: the acquisition steps extract, format for consistency,
//     clean (domain checks, incorrect combinations), backflushing, fit into the data
//     model, load (master data before transactions), incremental refresh and purging
//     (Section 29.4, pp. 1111-1112, Figure 29.1)
//                                 -> EtlPipeline::extract / format / clean / backflush /
//                                    transform / load, DataCube::refresh,
//                                    FactTable::purge
//   - Data warehouse versus views: materialized (persistent) aggregate views maintained
//     incrementally vs a view recomputed on demand (Section 29.6, p. 1115; summary tables,
//     p. 1110)                    -> MaterializedView::materialize / on_insert / on_delete /
//                                    compute
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iterator>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace dw {

// The value used for a dimension that has been rolled up to the very top ("all") level,
// and for the non-grouped dimensions of a CUBE / ROLLUP group-by.
inline constexpr const char* kAll = "ALL";

// A cell coordinate: one member value per dimension (axis) of the cube.
using Coord = std::vector<std::string>;

inline std::string to_string(const Coord& c) {
    std::string s = "(";
    for (std::size_t i = 0; i < c.size(); ++i) s += (i ? ", " : "") + c[i];
    return s + ")";
}

// ---------------------------------------------------------------------------------------
// Aggregates of a measure (Section 29.3, p. 1105; Section 29.5, p. 1114).
// ---------------------------------------------------------------------------------------
enum class AggFn { SUM, COUNT, AVG, MIN, MAX };

// Running state of all five aggregates. SUM, COUNT, MIN and MAX are distributive (two
// states merge), AVG is algebraic (SUM / COUNT), so a cube can be refreshed incrementally.
struct AggState {
    double sum = 0.0;
    std::size_t count = 0;
    double min = std::numeric_limits<double>::infinity();
    double max = -std::numeric_limits<double>::infinity();

    void add(double v) {
        sum += v;
        ++count;
        min = std::min(min, v);
        max = std::max(max, v);
    }
    void merge(const AggState& o) {
        sum += o.sum;
        count += o.count;
        min = std::min(min, o.min);
        max = std::max(max, o.max);
    }
    // Removing a value keeps SUM / COUNT / AVG exact. Returns false when MIN or MAX may no
    // longer be correct (the removed value was an extremum), so the group must be recomputed.
    bool remove(double v) {
        sum -= v;
        if (count > 0) --count;
        if (count == 0) {
            sum = 0.0;
            min = std::numeric_limits<double>::infinity();
            max = -std::numeric_limits<double>::infinity();
            return true;
        }
        return !(v <= min || v >= max);
    }
    // Empty (sparse) cells report 0 for every aggregate (simplest deterministic choice).
    double value(AggFn fn) const {
        switch (fn) {
            case AggFn::SUM: return sum;
            case AggFn::COUNT: return static_cast<double>(count);
            case AggFn::AVG: return count ? sum / static_cast<double>(count) : 0.0;
            case AggFn::MIN: return count ? min : 0.0;
            case AggFn::MAX: return count ? max : 0.0;
        }
        return 0.0;
    }
};

// ---------------------------------------------------------------------------------------
// Dimension with a dimension hierarchy (Section 29.3, pp. 1106-1108).
// Levels are listed from the finest (lowest, stored in the fact table) to the coarsest;
// an implicit top level "ALL" sits above the coarsest level (index level_count()).
// ---------------------------------------------------------------------------------------
class Dimension {
public:
    Dimension(std::string name, std::vector<std::string> levels)
        : name_(std::move(name)), levels_(std::move(levels)) {
        if (levels_.empty()) throw std::invalid_argument("a dimension needs at least one level");
        parent_.resize(levels_.size() - 1);
        members_.resize(levels_.size());
    }

    const std::string& name() const { return name_; }
    const std::vector<std::string>& levels() const { return levels_; }
    std::size_t level_count() const { return levels_.size(); }

    std::size_t level_index(const std::string& level) const {
        if (level == kAll) return level_count();
        for (std::size_t i = 0; i < levels_.size(); ++i)
            if (levels_[i] == level) return i;
        throw std::invalid_argument("dimension " + name_ + " has no level " + level);
    }
    std::string level_name(std::size_t i) const { return i >= level_count() ? kAll : levels_[i]; }

    // Adds one member with its full path up the hierarchy, finest value first, e.g.
    // {"P123", "1XX"} for product -> product category. A member has exactly one parent.
    void add_member(const std::vector<std::string>& path) {
        if (path.size() != levels_.size())
            throw std::invalid_argument("member path must name a value for every level");
        for (std::size_t i = 0; i + 1 < path.size(); ++i) {
            auto it = parent_[i].find(path[i]);
            if (it != parent_[i].end() && it->second != path[i + 1])
                throw std::invalid_argument("member " + path[i] + " already has another parent");
        }
        for (std::size_t i = 0; i < path.size(); ++i) {
            members_[i].insert(path[i]);
            if (i + 1 < path.size()) parent_[i][path[i]] = path[i + 1];
        }
    }

    bool has_member(std::size_t level, const std::string& value) const {
        if (level >= level_count()) return value == kAll;
        return members_[level].count(value) > 0;
    }

    // Roll-up of one member: maps a value at level `from` to its ancestor at level `to`.
    std::string roll_up_value(const std::string& value, std::size_t from, std::size_t to) const {
        if (to < from) throw std::invalid_argument("roll-up must move up the hierarchy");
        if (to >= level_count()) return kAll;
        std::string cur = value;
        for (std::size_t l = from; l < to; ++l) {
            auto it = parent_[l].find(cur);
            if (it == parent_[l].end())
                throw std::out_of_range("no parent for " + cur + " in dimension " + name_);
            cur = it->second;
        }
        return cur;
    }

    // Drill-down of one member: its children one level below (sorted).
    std::vector<std::string> drill_down_values(const std::string& value, std::size_t level) const {
        if (level == 0) throw std::out_of_range("cannot drill below the lowest stored level");
        if (level >= level_count()) return members(level_count() - 1);
        std::vector<std::string> out;
        for (const auto& kv : parent_[level - 1])
            if (kv.second == value) out.push_back(kv.first);
        return out;
    }

    std::vector<std::string> members(std::size_t level) const {
        if (level >= level_count()) return {kAll};
        return {members_[level].begin(), members_[level].end()};
    }

private:
    std::string name_;
    std::vector<std::string> levels_;
    std::vector<std::map<std::string, std::string>> parent_;  // parent_[l]: value@l -> value@l+1
    std::vector<std::set<std::string>> members_;
};

// The book speaks of "dimension hierarchies"; a Dimension carries its hierarchy.
using Hierarchy = Dimension;

// ---------------------------------------------------------------------------------------
// Fact table: one tuple per recorded fact, with the measured variables and pointers
// (dimension values / foreign keys) identifying it (Section 29.3, p. 1108).
// ---------------------------------------------------------------------------------------
struct Fact {
    Coord keys;                     // one value per dimension column
    std::vector<double> measures;   // one value per measure column
};

class FactTable {
public:
    FactTable(std::string name, std::vector<std::string> dimension_columns,
              std::vector<std::string> measure_columns)
        : name_(std::move(name)), dims_(std::move(dimension_columns)),
          measures_(std::move(measure_columns)) {}

    const std::string& name() const { return name_; }
    const std::vector<std::string>& dimension_columns() const { return dims_; }
    const std::vector<std::string>& measure_columns() const { return measures_; }
    const std::vector<Fact>& facts() const { return facts_; }
    std::size_t size() const { return facts_.size(); }

    void add_fact(Coord keys, std::vector<double> measures) {
        if (keys.size() != dims_.size() || measures.size() != measures_.size())
            throw std::invalid_argument("fact does not match the fact table columns");
        facts_.push_back(Fact{std::move(keys), std::move(measures)});
    }
    void add_fact(const Fact& f) { add_fact(f.keys, f.measures); }

    std::size_t column_index(const std::string& column) const {
        for (std::size_t i = 0; i < dims_.size(); ++i)
            if (dims_[i] == column) return i;
        throw std::invalid_argument("fact table " + name_ + " has no column " + column);
    }
    std::size_t measure_index(const std::string& measure) const {
        for (std::size_t i = 0; i < measures_.size(); ++i)
            if (measures_[i] == measure) return i;
        throw std::invalid_argument("fact table " + name_ + " has no measure " + measure);
    }
    std::vector<std::string> column(const std::string& c) const {
        const std::size_t i = column_index(c);
        std::vector<std::string> out;
        for (const auto& f : facts_) out.push_back(f.keys[i]);
        return out;
    }

    // Purging data (Section 29.4, p. 1112): removes the facts whose `column` value satisfies
    // `pred` (e.g. quarters older than the retention window). Returns the removed facts.
    std::vector<Fact> purge(const std::string& column,
                            const std::function<bool(const std::string&)>& pred) {
        const std::size_t i = column_index(column);
        std::vector<Fact> kept, removed;
        for (auto& f : facts_) (pred(f.keys[i]) ? removed : kept).push_back(f);
        facts_ = std::move(kept);
        return removed;
    }

private:
    std::string name_;
    std::vector<std::string> dims_;
    std::vector<std::string> measures_;
    std::vector<Fact> facts_;
};

// ---------------------------------------------------------------------------------------
// Cross tabulation: a 2-D view (spreadsheet) such as Figure 29.2 (p. 1105), products as
// rows and regions as columns. Pivot / rotation swaps the two axes (p. 1106, p. 1114).
// ---------------------------------------------------------------------------------------
class CrossTab {
public:
    CrossTab(std::string row_dimension, std::string column_dimension)
        : row_dim_(std::move(row_dimension)), col_dim_(std::move(column_dimension)) {}

    void set(const std::string& r, const std::string& c, double v) {
        cells_[{r, c}] = v;
        rows_.insert(r);
        cols_.insert(c);
    }
    const std::string& row_dimension() const { return row_dim_; }
    const std::string& column_dimension() const { return col_dim_; }
    std::vector<std::string> rows() const { return {rows_.begin(), rows_.end()}; }
    std::vector<std::string> columns() const { return {cols_.begin(), cols_.end()}; }
    bool has(const std::string& r, const std::string& c) const { return cells_.count({r, c}) > 0; }
    double at(const std::string& r, const std::string& c) const {
        auto it = cells_.find({r, c});
        return it == cells_.end() ? 0.0 : it->second;  // empty cell of a sparse matrix
    }

    // Pivot (rotation): rows become columns and columns become rows.
    CrossTab pivot() const {
        CrossTab t(col_dim_, row_dim_);
        for (const auto& kv : cells_) t.set(kv.first.second, kv.first.first, kv.second);
        return t;
    }

private:
    std::string row_dim_, col_dim_;
    std::set<std::string> rows_, cols_;
    std::map<std::pair<std::string, std::string>, double> cells_;
};

// ---------------------------------------------------------------------------------------
// Data cube (Section 29.3, pp. 1105-1108). The cube keeps the facts aggregated at the
// lowest stored level of every dimension ("base cells"); the current view is described by
// the level of each dimension and the order of the visible axes. OLAP operations return a
// new cube, so a drill-down can always go back to the detail kept in the warehouse.
// ---------------------------------------------------------------------------------------
class DataCube {
public:
    // Builds the cube from a fact table: every dimension name must be a fact column, and
    // every fact value must be a member of the lowest level of its dimension.
    DataCube(std::vector<Dimension> dimensions, const FactTable& facts, const std::string& measure)
        : dims_(std::move(dimensions)), level_(dims_.size(), 0) {
        for (const auto& d : dims_) col_.push_back(facts.column_index(d.name()));
        measure_col_ = facts.measure_index(measure);
        for (std::size_t i = 0; i < dims_.size(); ++i) axes_.push_back(i);
        refresh(facts.facts());
    }

    // Refresh (Section 29.4, p. 1112): incremental update with newly loaded facts. Because
    // the aggregates are distributive / algebraic this equals a full rebuild. Facts that a
    // previous slice / dice excluded stay excluded. Returns the number of facts added.
    std::size_t refresh(const std::vector<Fact>& new_facts) {
        std::size_t added = 0;
        for (const auto& f : new_facts) {
            Coord base;
            for (std::size_t i = 0; i < dims_.size(); ++i) {
                const std::string& v = f.keys.at(col_[i]);
                if (!dims_[i].has_member(0, v))
                    throw std::invalid_argument("fact value " + v + " is not a member of " +
                                                dims_[i].name());
                base.push_back(v);
            }
            if (!passes_filters(base)) continue;
            base_[base].add(f.measures.at(measure_col_));
            ++added;
        }
        return added;
    }

    // Names of the visible axes, in display order.
    std::vector<std::string> axes() const {
        std::vector<std::string> out;
        for (std::size_t a : axes_) out.push_back(dims_[a].name());
        return out;
    }
    std::string level_of(const std::string& dim) const {
        const std::size_t d = index_of(dim);
        return dims_[d].level_name(level_[d]);
    }

    // The cells of the current view: base cells mapped up to the current levels.
    std::map<Coord, AggState> cells() const {
        std::map<Coord, AggState> out;
        for (const auto& kv : base_) out[view_coord(kv.first)].merge(kv.second);
        return out;
    }
    std::size_t cell_count() const { return cells().size(); }
    std::map<Coord, double> values(AggFn fn = AggFn::SUM) const {
        std::map<Coord, double> out;
        for (const auto& kv : cells()) out[kv.first] = kv.second.value(fn);
        return out;
    }
    bool has_cell(const Coord& c) const { return cells().count(c) > 0; }
    double value(const Coord& c, AggFn fn = AggFn::SUM) const {
        const auto all = cells();
        auto it = all.find(c);
        return it == all.end() ? 0.0 : it->second.value(fn);
    }

    // Roll-up (pp. 1106-1107, Figure 29.5): move one level up the hierarchy of `dim`.
    DataCube roll_up(const std::string& dim) const {
        const std::size_t d = visible_index(dim);
        if (level_[d] >= dims_[d].level_count())
            throw std::out_of_range(dim + " is already rolled up to ALL");
        DataCube c = *this;
        ++c.level_[d];
        return c;
    }
    // Roll-up directly to a named level (or "ALL").
    DataCube roll_up(const std::string& dim, const std::string& level) const {
        const std::size_t d = visible_index(dim);
        const std::size_t l = dims_[d].level_index(level);
        if (l < level_[d]) throw std::invalid_argument("roll-up must move up the hierarchy");
        DataCube c = *this;
        c.level_[d] = l;
        return c;
    }

    // Drill-down (pp. 1107-1108, Figure 29.6): one level down; limited to the lowest level
    // of aggregated data stored in the warehouse (level 0).
    DataCube drill_down(const std::string& dim) const {
        const std::size_t d = visible_index(dim);
        if (level_[d] == 0) throw std::out_of_range("drill-down is limited to the lowest stored level");
        DataCube c = *this;
        --c.level_[d];
        return c;
    }
    DataCube drill_down(const std::string& dim, const std::string& level) const {
        const std::size_t d = visible_index(dim);
        const std::size_t l = dims_[d].level_index(level);
        if (l > level_[d]) throw std::invalid_argument("drill-down must move down the hierarchy");
        DataCube c = *this;
        c.level_[d] = l;
        return c;
    }

    // Pivoting / rotation (p. 1106, Figure 29.4): show the axes in a different orientation.
    // `order` must be a permutation of axes().
    DataCube pivot(const std::vector<std::string>& order) const {
        if (order.size() != axes_.size()) throw std::invalid_argument("pivot needs every axis once");
        std::vector<std::size_t> na;
        for (const auto& n : order) {
            const std::size_t d = visible_index(n);
            if (std::find(na.begin(), na.end(), d) != na.end())
                throw std::invalid_argument("pivot names an axis twice");
            na.push_back(d);
        }
        DataCube c = *this;
        c.axes_ = na;
        return c;
    }

    // Slice (p. 1106): fix `dim` to `value` (at its current level); the dimension leaves the
    // view, e.g. a Product x Region slice of the 3-D cube for one fiscal quarter.
    DataCube slice(const std::string& dim, const std::string& value) const {
        const std::size_t d = visible_index(dim);
        const std::size_t l = level_[d];
        const Dimension hier = dims_[d];
        DataCube c = *this;
        c.add_filter([d, l, hier, value](const Coord& base) {
            return hier.roll_up_value(base[d], 0, l) == value;
        });
        c.axes_.erase(std::find(c.axes_.begin(), c.axes_.end(), d));
        return c;
    }

    // Dice (pp. 1106, 1114): sub-cube given inclusive ranges [lo, hi] on several dimensions,
    // compared by ordinal (lexicographic) value at each dimension's current level.
    DataCube dice(const std::map<std::string, std::pair<std::string, std::string>>& ranges) const {
        DataCube c = *this;
        for (const auto& r : ranges) {
            const std::size_t d = visible_index(r.first);
            const std::size_t l = level_[d];
            const Dimension hier = dims_[d];
            const std::string lo = r.second.first, hi = r.second.second;
            c.add_filter([d, l, hier, lo, hi](const Coord& base) {
                const std::string v = hier.roll_up_value(base[d], 0, l);
                return lo <= v && v <= hi;
            });
        }
        return c;
    }

    // Selection (p. 1114) by value: keep the cells whose `dim` value is in `values`.
    DataCube selection(const std::string& dim, const std::set<std::string>& values) const {
        const std::size_t d = visible_index(dim);
        const std::size_t l = level_[d];
        const Dimension hier = dims_[d];
        DataCube c = *this;
        c.add_filter([d, l, hier, values](const Coord& base) {
            return values.count(hier.roll_up_value(base[d], 0, l)) > 0;
        });
        return c;
    }
    // Selection (p. 1114) by range of the aggregated measure: cells with lo <= value <= hi.
    std::map<Coord, double> selection_by_measure(double lo, double hi, AggFn fn = AggFn::SUM) const {
        std::map<Coord, double> out;
        for (const auto& kv : cells()) {
            const double v = kv.second.value(fn);
            if (lo <= v && v <= hi) out[kv.first] = v;
        }
        return out;
    }

    // Sorting (p. 1114): cells ordered by their aggregated value; ties by coordinate.
    std::vector<std::pair<Coord, double>> sorting(AggFn fn = AggFn::SUM, bool descending = true) const {
        std::vector<std::pair<Coord, double>> out;
        for (const auto& kv : cells()) out.emplace_back(kv.first, kv.second.value(fn));
        std::stable_sort(out.begin(), out.end(), [descending](const auto& a, const auto& b) {
            return descending ? a.second > b.second : a.second < b.second;
        });
        return out;
    }

    // Derived (computed) attributes (p. 1114): a new value per cell computed from the
    // stored aggregates (e.g. AVG = SUM / COUNT, or a cell's share of the total).
    std::map<Coord, double> derived_attribute(
        const std::function<double(const Coord&, const AggState&)>& f) const {
        std::map<Coord, double> out;
        for (const auto& kv : cells()) out[kv.first] = f(kv.first, kv.second);
        return out;
    }

    // A 2-D view (spreadsheet, Figure 29.2) with `row_dim` as rows and `col_dim` as
    // columns; the other visible axes are aggregated away (as if rolled up to ALL).
    CrossTab view2d(const std::string& row_dim, const std::string& col_dim, AggFn fn = AggFn::SUM) const {
        const std::size_t r = visible_index(row_dim), c = visible_index(col_dim);
        std::map<std::pair<std::string, std::string>, AggState> acc;
        for (const auto& kv : base_) {
            const std::string rv = dims_[r].roll_up_value(kv.first[r], 0, level_[r]);
            const std::string cv = dims_[c].roll_up_value(kv.first[c], 0, level_[c]);
            acc[{rv, cv}].merge(kv.second);
        }
        CrossTab t(row_dim, col_dim);
        for (const auto& kv : acc) t.set(kv.first.first, kv.first.second, kv.second.value(fn));
        return t;
    }

    // CUBE operator: all 2^d group-bys over the d visible axes (at their current levels).
    // Keyed by the names of the grouped axes; non-grouped coordinates hold "ALL".
    std::map<std::vector<std::string>, std::map<Coord, AggState>> cube_operator() const {
        std::map<std::vector<std::string>, std::map<Coord, AggState>> out;
        const std::size_t d = axes_.size();
        for (std::uint64_t mask = 0; mask < (std::uint64_t{1} << d); ++mask) {
            std::vector<bool> grouped(d);
            for (std::size_t i = 0; i < d; ++i) grouped[i] = (mask >> i) & 1u;
            out[grouped_names(grouped)] = group_by(grouped);
        }
        return out;
    }
    // ROLLUP operator: the d + 1 hierarchical group-bys (a1..ad), (a1..ad-1), ..., ().
    std::map<std::vector<std::string>, std::map<Coord, AggState>> rollup_operator() const {
        std::map<std::vector<std::string>, std::map<Coord, AggState>> out;
        const std::size_t d = axes_.size();
        for (std::size_t k = 0; k <= d; ++k) {
            std::vector<bool> grouped(d, false);
            for (std::size_t i = 0; i < k; ++i) grouped[i] = true;
            out[grouped_names(grouped)] = group_by(grouped);
        }
        return out;
    }

private:
    std::vector<Dimension> dims_;
    std::vector<std::size_t> col_;    // fact column of each dimension
    std::size_t measure_col_ = 0;
    std::vector<std::size_t> level_;  // current hierarchy level of each dimension
    std::vector<std::size_t> axes_;   // visible dimensions, in display order
    std::map<Coord, AggState> base_;  // aggregated at the lowest level, all dimensions
    std::vector<std::function<bool(const Coord&)>> filters_;  // slice / dice / selection

    std::size_t index_of(const std::string& dim) const {
        for (std::size_t i = 0; i < dims_.size(); ++i)
            if (dims_[i].name() == dim) return i;
        throw std::invalid_argument("cube has no dimension " + dim);
    }
    std::size_t visible_index(const std::string& dim) const {
        const std::size_t d = index_of(dim);
        if (std::find(axes_.begin(), axes_.end(), d) == axes_.end())
            throw std::invalid_argument(dim + " is not an axis of the current view");
        return d;
    }
    Coord view_coord(const Coord& base) const {
        Coord c;
        for (std::size_t a : axes_) c.push_back(dims_[a].roll_up_value(base[a], 0, level_[a]));
        return c;
    }
    bool passes_filters(const Coord& base) const {
        for (const auto& f : filters_)
            if (!f(base)) return false;
        return true;
    }
    void add_filter(std::function<bool(const Coord&)> f) {
        for (auto it = base_.begin(); it != base_.end();) it = f(it->first) ? std::next(it) : base_.erase(it);
        filters_.push_back(std::move(f));
    }
    std::vector<std::string> grouped_names(const std::vector<bool>& grouped) const {
        std::vector<std::string> names;
        for (std::size_t i = 0; i < axes_.size(); ++i)
            if (grouped[i]) names.push_back(dims_[axes_[i]].name());
        return names;
    }
    std::map<Coord, AggState> group_by(const std::vector<bool>& grouped) const {
        std::map<Coord, AggState> out;
        for (const auto& kv : cells()) {
            Coord c = kv.first;
            for (std::size_t i = 0; i < c.size(); ++i)
                if (!grouped[i]) c[i] = kAll;
            out[c].merge(kv.second);
        }
        return out;
    }
};

// ---------------------------------------------------------------------------------------
// Dimension table: tuples of attributes of a dimension, identified by a key (p. 1108).
// ---------------------------------------------------------------------------------------
class DimensionTable {
public:
    DimensionTable(std::string name, std::string key, std::vector<std::string> attributes)
        : name_(std::move(name)), key_(std::move(key)), attrs_(std::move(attributes)) {}

    const std::string& name() const { return name_; }
    const std::string& key() const { return key_; }
    const std::vector<std::string>& attributes() const { return attrs_; }
    std::size_t size() const { return rows_.size(); }

    void add_row(const std::string& key_value, const std::vector<std::string>& values) {
        if (values.size() != attrs_.size())
            throw std::invalid_argument("row does not match the attributes of " + name_);
        if (!rows_.emplace(key_value, values).second)
            throw std::invalid_argument("duplicate key " + key_value + " in " + name_);
    }
    bool has_key(const std::string& k) const { return rows_.count(k) > 0; }
    bool has_attribute(const std::string& a) const {
        return a == key_ || std::find(attrs_.begin(), attrs_.end(), a) != attrs_.end();
    }
    std::string get(const std::string& key_value, const std::string& attr) const {
        auto it = rows_.find(key_value);
        if (it == rows_.end()) throw std::out_of_range("no key " + key_value + " in " + name_);
        if (attr == key_) return key_value;
        for (std::size_t i = 0; i < attrs_.size(); ++i)
            if (attrs_[i] == attr) return it->second[i];
        throw std::invalid_argument(name_ + " has no attribute " + attr);
    }
    std::vector<std::string> keys() const {
        std::vector<std::string> out;
        for (const auto& kv : rows_) out.push_back(kv.first);
        return out;
    }

private:
    std::string name_, key_;
    std::vector<std::string> attrs_;
    std::map<std::string, std::vector<std::string>> rows_;
};

// An attribute of the dimension table referenced by a fact table, e.g. Product.Prod_line.
// In a snowflake schema the attribute may live in a normalized table reached from it.
struct AttributeRef {
    std::string table;
    std::string attribute;
};
// Predicate "table.attribute IN values" of a star query.
struct Predicate {
    std::string table;
    std::string attribute;
    std::set<std::string> values;
};

// ---------------------------------------------------------------------------------------
// Star schema (Figure 29.7), snowflake schema (Figure 29.8) and fact constellation
// (Figure 29.9), stored relationally (Section 29.3, pp. 1108-1110).
// ---------------------------------------------------------------------------------------
class StarSchema {
public:
    void add_dimension_table(DimensionTable t) {
        const std::string n = t.name();
        if (!dims_.emplace(n, std::move(t)).second)
            throw std::invalid_argument("duplicate dimension table " + n);
    }
    // A fact table with its foreign keys: fact column -> referenced dimension table. Several
    // fact tables sharing dimension tables form a fact constellation (Figure 29.9).
    void add_fact_table(FactTable f, std::map<std::string, std::string> foreign_keys) {
        for (const auto& fk : foreign_keys) {
            f.column_index(fk.first);
            dimension_table(fk.second);
        }
        const std::string n = f.name();
        if (!facts_.emplace(n, FactEntry{std::move(f), std::move(foreign_keys)}).second)
            throw std::invalid_argument("duplicate fact table " + n);
    }
    // Snowflake link: attribute `fk_attribute` of `from_table` references `to_table`.
    void add_reference(const std::string& from_table, const std::string& fk_attribute,
                       const std::string& to_table) {
        if (!dimension_table(from_table).has_attribute(fk_attribute))
            throw std::invalid_argument(from_table + " has no attribute " + fk_attribute);
        dimension_table(to_table);
        refs_.push_back(Reference{from_table, fk_attribute, to_table});
    }

    const DimensionTable& dimension_table(const std::string& n) const {
        auto it = dims_.find(n);
        if (it == dims_.end()) throw std::invalid_argument("no dimension table " + n);
        return it->second;
    }
    const FactTable& fact_table(const std::string& n) const { return entry(n).table; }
    std::size_t dimension_table_count() const { return dims_.size(); }
    // A snowflake schema has dimension tables organized into a hierarchy by normalization.
    bool is_snowflake() const { return !refs_.empty(); }

    // Attribute value of the row with `key` of `table`, following snowflake references
    // when the attribute was normalized into another table.
    std::string resolve(const std::string& table, const std::string& key, const std::string& attr) const {
        const DimensionTable& t = dimension_table(table);
        if (t.has_attribute(attr)) return t.get(key, attr);
        for (const auto& r : refs_)
            if (r.from == table && reaches(r.to, attr, 0))
                return resolve(r.to, t.get(key, r.fk), attr);
        throw std::invalid_argument("attribute " + attr + " is not reachable from " + table);
    }

    // The fact column holding the foreign key to `table`.
    std::string fk_column(const std::string& fact, const std::string& table) const {
        for (const auto& fk : entry(fact).fk)
            if (fk.second == table) return fk.first;
        throw std::invalid_argument("fact table " + fact + " does not reference " + table);
    }

    // Every foreign key of the fact table refers to an existing dimension row.
    bool referential_integrity(const std::string& fact) const {
        const FactEntry& e = entry(fact);
        for (const auto& fk : e.fk) {
            const std::size_t c = e.table.column_index(fk.first);
            const DimensionTable& t = dimension_table(fk.second);
            for (const auto& f : e.table.facts())
                if (!t.has_key(f.keys[c])) return false;
        }
        return true;
    }

    // Star join: (1) evaluate each predicate on its dimension table to obtain the set of
    // qualifying keys, (2) semijoin the fact table with those key sets, (3) join the
    // surviving fact tuples with the dimension tables for the group-by attributes and
    // aggregate the measure (the star query and its transformation of Section 19.8, p. 1110).
    std::map<Coord, AggState> star_join(const std::string& fact, const std::vector<AttributeRef>& group_by,
                                        const std::vector<Predicate>& where,
                                        const std::string& measure) const {
        const FactEntry& e = entry(fact);
        const std::size_t m = e.table.measure_index(measure);
        std::vector<std::pair<std::size_t, std::set<std::string>>> semijoins;
        for (const auto& p : where) {
            std::set<std::string> keys;
            for (const auto& k : dimension_table(p.table).keys())
                if (p.values.count(resolve(p.table, k, p.attribute))) keys.insert(k);
            semijoins.emplace_back(e.table.column_index(fk_column(fact, p.table)), std::move(keys));
        }
        std::vector<std::size_t> gcols;
        for (const auto& g : group_by) gcols.push_back(e.table.column_index(fk_column(fact, g.table)));
        std::map<Coord, AggState> out;
        for (const auto& f : e.table.facts()) {
            bool ok = true;
            for (const auto& sj : semijoins)
                if (!sj.second.count(f.keys[sj.first])) { ok = false; break; }
            if (!ok) continue;
            Coord c;
            for (std::size_t i = 0; i < group_by.size(); ++i)
                c.push_back(resolve(group_by[i].table, f.keys[gcols[i]], group_by[i].attribute));
            out[c].add(f.measures[m]);
        }
        return out;
    }

    // Denormalized (flattened) fact table: the fact tuples joined with the requested
    // dimension attributes; columns are named "table.attribute".
    FactTable denormalize(const std::string& fact, const std::vector<AttributeRef>& attrs) const {
        const FactEntry& e = entry(fact);
        std::vector<std::string> cols;
        std::vector<std::size_t> fkcols;
        for (const auto& a : attrs) {
            cols.push_back(a.table + "." + a.attribute);
            fkcols.push_back(e.table.column_index(fk_column(fact, a.table)));
        }
        FactTable out(fact + "_denormalized", cols, e.table.measure_columns());
        for (const auto& f : e.table.facts()) {
            Coord c;
            for (std::size_t i = 0; i < attrs.size(); ++i)
                c.push_back(resolve(attrs[i].table, f.keys[fkcols[i]], attrs[i].attribute));
            out.add_fact(c, f.measures);
        }
        return out;
    }

    // Snowflake normalization (Figure 29.8): move the attributes `dependents`, which are
    // functionally determined by `determinant`, from `table` into a new table keyed by
    // `determinant`; `table` keeps `determinant` as a foreign key. Throws if the
    // functional dependency determinant -> dependents does not hold in the data.
    StarSchema normalize(const std::string& table, const std::string& determinant,
                         const std::vector<std::string>& dependents, const std::string& new_table) const {
        const DimensionTable& t = dimension_table(table);
        if (determinant == t.key() || !t.has_attribute(determinant))
            throw std::invalid_argument("determinant must be a non-key attribute of " + table);
        std::vector<std::string> remaining;
        for (const auto& a : t.attributes())
            if (std::find(dependents.begin(), dependents.end(), a) == dependents.end()) remaining.push_back(a);
        for (const auto& d : dependents)
            if (d == determinant || d == t.key() || !t.has_attribute(d))
                throw std::invalid_argument("bad dependent attribute " + d);
        DimensionTable reduced(table, t.key(), remaining);
        std::map<std::string, std::vector<std::string>> split;
        for (const auto& k : t.keys()) {
            std::vector<std::string> dv, rv;
            for (const auto& d : dependents) dv.push_back(t.get(k, d));
            for (const auto& a : remaining) rv.push_back(t.get(k, a));
            auto ins = split.emplace(t.get(k, determinant), dv);
            if (!ins.second && ins.first->second != dv)
                throw std::invalid_argument("functional dependency " + determinant + " -> dependents fails");
            reduced.add_row(k, rv);
        }
        DimensionTable created(new_table, determinant, dependents);
        for (const auto& kv : split) created.add_row(kv.first, kv.second);

        StarSchema s = *this;
        s.dims_.erase(table);
        s.dims_.emplace(table, std::move(reduced));
        s.add_dimension_table(std::move(created));
        for (auto& r : s.refs_)  // references that left with the moved attributes
            if (r.from == table && std::find(dependents.begin(), dependents.end(), r.fk) != dependents.end())
                r.from = new_table;
        s.add_reference(table, determinant, new_table);
        return s;
    }

    // Fact constellation (Figure 29.9): the dimension tables shared by two fact tables.
    std::vector<std::string> shared_dimension_tables(const std::string& a, const std::string& b) const {
        std::set<std::string> ta, tb;
        for (const auto& fk : entry(a).fk) ta.insert(fk.second);
        for (const auto& fk : entry(b).fk) tb.insert(fk.second);
        std::vector<std::string> out;
        std::set_intersection(ta.begin(), ta.end(), tb.begin(), tb.end(), std::back_inserter(out));
        return out;
    }

private:
    struct FactEntry {
        FactTable table;
        std::map<std::string, std::string> fk;
    };
    struct Reference {
        std::string from, fk, to;
    };
    std::map<std::string, DimensionTable> dims_;
    std::map<std::string, FactEntry> facts_;
    std::vector<Reference> refs_;

    const FactEntry& entry(const std::string& n) const {
        auto it = facts_.find(n);
        if (it == facts_.end()) throw std::invalid_argument("no fact table " + n);
        return it->second;
    }
    bool reaches(const std::string& table, const std::string& attr, std::size_t depth) const {
        if (depth > dims_.size()) return false;  // guards against cyclic references
        if (dimension_table(table).has_attribute(attr)) return true;
        for (const auto& r : refs_)
            if (r.from == table && reaches(r.to, attr, depth + 1)) return true;
        return false;
    }
};

// ---------------------------------------------------------------------------------------
// Bit vector for bitmap indexing (p. 1110): bit j is 1 if row j has the indexed value.
// ---------------------------------------------------------------------------------------
class BitVector {
public:
    explicit BitVector(std::size_t n = 0) : n_(n), words_((n + 63) / 64, 0) {}

    std::size_t size() const { return n_; }
    std::size_t size_in_bytes() const { return (n_ + 7) / 8; }
    void set(std::size_t i) { words_.at(i / 64) |= std::uint64_t{1} << (i % 64); }
    bool test(std::size_t i) const { return (words_.at(i / 64) >> (i % 64)) & 1u; }

    BitVector operator&(const BitVector& o) const { return combine(o, [](std::uint64_t a, std::uint64_t b) { return a & b; }); }
    BitVector operator|(const BitVector& o) const { return combine(o, [](std::uint64_t a, std::uint64_t b) { return a | b; }); }
    BitVector operator~() const {
        BitVector r(n_);
        for (std::size_t w = 0; w < words_.size(); ++w) r.words_[w] = ~words_[w];
        r.clear_tail();
        return r;
    }
    // COUNT of the qualifying rows: number of 1 bits.
    std::size_t count() const {
        std::size_t c = 0;
        for (std::uint64_t w : words_)
            for (; w; w &= w - 1) ++c;
        return c;
    }
    std::vector<std::size_t> positions() const {
        std::vector<std::size_t> out;
        for (std::size_t i = 0; i < n_; ++i)
            if (test(i)) out.push_back(i);
        return out;
    }

private:
    std::size_t n_;
    std::vector<std::uint64_t> words_;

    template <class Op>
    BitVector combine(const BitVector& o, Op op) const {
        if (o.n_ != n_) throw std::invalid_argument("bit vectors of different length");
        BitVector r(n_);
        for (std::size_t w = 0; w < words_.size(); ++w) r.words_[w] = op(words_[w], o.words_[w]);
        return r;
    }
    void clear_tail() {
        if (n_ % 64 && !words_.empty()) words_.back() &= (std::uint64_t{1} << (n_ % 64)) - 1;
    }
};

// Bitmap index (p. 1110): one bit vector per value of a low-cardinality domain. Predicates
// on several attributes are answered by AND / OR of bit vectors (index intersection and
// union, p. 1114); COUNT is the number of 1 bits.
class BitmapIndex {
public:
    explicit BitmapIndex(const std::vector<std::string>& column) : n_(column.size()) {
        for (std::size_t j = 0; j < column.size(); ++j) {
            auto it = bitmaps_.find(column[j]);
            if (it == bitmaps_.end()) it = bitmaps_.emplace(column[j], BitVector(n_)).first;
            it->second.set(j);
        }
    }
    // Bitmap index on a fact table column (rows = fact tuples).
    static BitmapIndex on_fact_column(const FactTable& f, const std::string& column) {
        return BitmapIndex(f.column(column));
    }
    // Bitmap join index on a dimension attribute: bit j is set if fact tuple j joins with a
    // dimension row having the value.
    static BitmapIndex on_dimension_attribute(const StarSchema& s, const std::string& fact,
                                              const AttributeRef& a) {
        const FactTable& f = s.fact_table(fact);
        const std::size_t c = f.column_index(s.fk_column(fact, a.table));
        std::vector<std::string> col;
        for (const auto& t : f.facts()) col.push_back(s.resolve(a.table, t.keys[c], a.attribute));
        return BitmapIndex(col);
    }

    std::size_t rows() const { return n_; }
    std::size_t cardinality() const { return bitmaps_.size(); }
    std::vector<std::string> values() const {
        std::vector<std::string> out;
        for (const auto& kv : bitmaps_) out.push_back(kv.first);
        return out;
    }
    // Total index size: one n-bit vector per distinct value.
    std::size_t size_in_bits() const { return n_ * bitmaps_.size(); }
    std::size_t size_in_bytes() const {
        std::size_t b = 0;
        for (const auto& kv : bitmaps_) b += kv.second.size_in_bytes();
        return b;
    }

    // Bit vector for attribute = value (all zeros if the value does not occur).
    BitVector equals(const std::string& value) const {
        auto it = bitmaps_.find(value);
        return it == bitmaps_.end() ? BitVector(n_) : it->second;
    }
    // Bit vector for attribute IN values: OR of the bit vectors.
    BitVector any_of(const std::set<std::string>& values) const {
        BitVector r(n_);
        for (const auto& v : values) r = r | equals(v);
        return r;
    }
    static std::size_t count(const BitVector& b) { return b.count(); }

private:
    std::size_t n_;
    std::map<std::string, BitVector> bitmaps_;
};

// ---------------------------------------------------------------------------------------
// Join index (p. 1110): relates values of one or more dimensions of a star schema to the
// tuple IDs (row positions) of the fact table tuples containing them.
// ---------------------------------------------------------------------------------------
class JoinIndex {
public:
    JoinIndex(const StarSchema& s, const std::string& fact, std::vector<AttributeRef> dims)
        : fact_(fact), dims_(std::move(dims)) {
        const FactTable& f = s.fact_table(fact);
        std::vector<std::size_t> cols;
        for (const auto& d : dims_) cols.push_back(f.column_index(s.fk_column(fact, d.table)));
        for (std::size_t tid = 0; tid < f.size(); ++tid) {
            Coord c;
            for (std::size_t i = 0; i < dims_.size(); ++i)
                c.push_back(s.resolve(dims_[i].table, f.facts()[tid].keys[cols[i]], dims_[i].attribute));
            index_[c].push_back(tid);
        }
    }
    // Tuple IDs of the fact tuples with the given dimension values (empty if none).
    std::vector<std::size_t> lookup(const Coord& values) const {
        auto it = index_.find(values);
        return it == index_.end() ? std::vector<std::size_t>{} : it->second;
    }
    std::size_t entries() const { return index_.size(); }
    // Aggregates a measure over the indexed tuples without joining the dimension tables.
    AggState aggregate(const FactTable& f, const Coord& values, const std::string& measure) const {
        const std::size_t m = f.measure_index(measure);
        AggState a;
        for (std::size_t tid : lookup(values)) a.add(f.facts().at(tid).measures[m]);
        return a;
    }

private:
    std::string fact_;
    std::vector<AttributeRef> dims_;
    std::map<Coord, std::vector<std::size_t>> index_;
};

// ---------------------------------------------------------------------------------------
// Building a data warehouse: acquisition of data (Section 29.4, pp. 1111-1112).
// ---------------------------------------------------------------------------------------
struct SourceRecord {
    std::string source;
    std::map<std::string, std::string> fields;
};
struct RejectedRecord {
    SourceRecord record;
    std::string reason;
};
// How one source represents its data, used to format it consistently (step 2).
struct SourceFormat {
    std::map<std::string, std::string> rename;  // source field name -> warehouse name
    std::string date_field;                     // warehouse name of the date field ("" if none)
    std::string date_format = "YYYY-MM-DD";     // fixed-width pattern with YYYY, MM, DD
    double measure_scale = 1.0;                 // e.g. 0.01 when a source reports cents
};

class EtlPipeline {
public:
    EtlPipeline(std::vector<std::string> dimension_columns, std::string measure_column)
        : dims_(std::move(dimension_columns)), measure_(std::move(measure_column)) {}

    // Step 1: extract from multiple, heterogeneous sources.
    void extract(const std::string& source, const std::vector<std::map<std::string, std::string>>& rows) {
        for (const auto& r : rows) staged_.push_back(SourceRecord{source, r});
    }

    void define_source_format(const std::string& source, SourceFormat f) { formats_[source] = std::move(f); }
    // Reconciles different names for the same domain value, e.g. "Region 1" -> "Reg 1".
    void add_synonym(const std::string& field, const std::string& source_value, const std::string& value) {
        synonyms_[field][source_value] = value;
    }
    // Domain checking: the field must take one of `domain`.
    void add_domain(const std::string& field, std::set<std::string> domain) { domains_[field] = std::move(domain); }
    // Consistency rule: for each listed determinant value the dependent field must have the
    // given value (City = 'San Francisco' requires State = 'CA', not 'CT').
    void add_consistency_rule(const std::string& determinant, const std::string& dependent,
                              std::map<std::string, std::string> rule) {
        rules_.push_back(Rule{determinant, dependent, std::move(rule)});
    }
    // A warehouse field computed from other fields during transformation (step 4).
    void add_derived_field(const std::string& name, std::vector<std::string> inputs,
                           std::function<std::string(const std::map<std::string, std::string>&)> f) {
        derived_.push_back(Derived{name, std::move(inputs), std::move(f)});
    }

    // Step 2: format for consistency: rename fields, trim values, map synonyms, convert
    // dates to ISO YYYY-MM-DD and scale the measure to the warehouse unit. Values that
    // cannot be converted become "" and are rejected by clean().
    void format() {
        for (auto& r : staged_) {
            const auto fit = formats_.find(r.source);
            const SourceFormat sf = fit == formats_.end() ? SourceFormat{} : fit->second;
            std::map<std::string, std::string> out;
            for (const auto& kv : r.fields) {
                auto rn = sf.rename.find(kv.first);
                const std::string name = rn == sf.rename.end() ? kv.first : rn->second;
                std::string v = trim(kv.second);
                auto syn = synonyms_.find(name);
                if (syn != synonyms_.end()) {
                    auto s = syn->second.find(v);
                    if (s != syn->second.end()) v = s->second;
                }
                out[name] = v;
            }
            if (!sf.date_field.empty() && out.count(sf.date_field))
                out[sf.date_field] = normalize_date(out[sf.date_field], sf.date_format);
            if (out.count(measure_)) {
                double x = 0.0;
                out[measure_] = parse_number(out[measure_], x) ? format_number(x * sf.measure_scale) : "";
            }
            r.fields = std::move(out);
        }
    }

    // Step 3: clean to ensure validity: required fields present, measure numeric and
    // non-negative, domain checks and incorrect combinations. Rejected records are kept
    // with the reason.
    void clean() {
        std::vector<SourceRecord> ok;
        for (auto& r : staged_) {
            const std::string why = validate(r);
            if (why.empty()) ok.push_back(r);
            else rejected_.push_back(RejectedRecord{r, why});
        }
        staged_ = std::move(ok);
    }

    // Backflushing (Figure 29.1, p. 1111): the cleaned data returned to its source.
    std::vector<SourceRecord> backflush(const std::string& source) const {
        std::vector<SourceRecord> out;
        for (const auto& r : staged_)
            if (r.source == source) out.push_back(r);
        return out;
    }

    // Step 4: fit into the data model of the warehouse: derived fields are computed and each
    // record becomes a fact (dimension values in column order, one measure).
    std::vector<Fact> transform() const {
        std::vector<Fact> out;
        for (const auto& r : staged_) {
            std::map<std::string, std::string> f = r.fields;
            for (const auto& d : derived_) f[d.name] = d.fn(f);
            Fact fact;
            for (const auto& c : dims_) fact.keys.push_back(f.at(c));
            double x = 0.0;
            parse_number(f.at(measure_), x);
            fact.measures.push_back(x);
            out.push_back(std::move(fact));
        }
        return out;
    }

    // Step 5: load. Master data must be loaded before the transactions that contain it
    // (p. 1112): a fact whose value is not a member of the lowest level of the matching
    // dimension in `master_data` is rejected. Returns the facts loaded (for refresh).
    std::vector<Fact> load(const std::vector<Fact>& facts, FactTable& target,
                           const std::vector<Dimension>& master_data) {
        if (target.dimension_columns() != dims_ || target.measure_columns() != std::vector<std::string>{measure_})
            throw std::invalid_argument("target fact table does not match the warehouse model");
        std::vector<Fact> loaded;
        for (const auto& f : facts) {
            std::string why;
            for (const auto& d : master_data)
                for (std::size_t i = 0; i < dims_.size(); ++i)
                    if (dims_[i] == d.name() && !d.has_member(0, f.keys[i]))
                        why = "master data for " + d.name() + " = " + f.keys[i] + " not loaded";
            if (!why.empty()) {
                SourceRecord sr{"load", {}};
                for (std::size_t i = 0; i < dims_.size(); ++i) sr.fields[dims_[i]] = f.keys[i];
                rejected_.push_back(RejectedRecord{sr, why});
                continue;
            }
            target.add_fact(f);
            loaded.push_back(f);
        }
        return loaded;
    }

    const std::vector<SourceRecord>& staged() const { return staged_; }
    const std::vector<RejectedRecord>& rejected() const { return rejected_; }

    // Converts a fixed-width date in `pattern` (positions of YYYY, MM, DD) to YYYY-MM-DD;
    // returns "" if it does not match or the month / day are out of range.
    static std::string normalize_date(const std::string& raw, const std::string& pattern) {
        const auto y = pattern.find("YYYY"), m = pattern.find("MM"), d = pattern.find("DD");
        if (raw.size() != pattern.size() || y == std::string::npos || m == std::string::npos ||
            d == std::string::npos)
            return "";
        for (std::size_t i = 0; i < raw.size(); ++i) {
            const bool digit_slot = (i >= y && i < y + 4) || (i >= m && i < m + 2) || (i >= d && i < d + 2);
            const bool is_digit = raw[i] >= '0' && raw[i] <= '9';
            if (digit_slot != is_digit || (!digit_slot && raw[i] != pattern[i])) return "";
        }
        const int mm = std::stoi(raw.substr(m, 2)), dd = std::stoi(raw.substr(d, 2));
        if (mm < 1 || mm > 12 || dd < 1 || dd > 31) return "";
        return raw.substr(y, 4) + "-" + raw.substr(m, 2) + "-" + raw.substr(d, 2);
    }
    // Quarter of an ISO date in a fiscal calendar whose year starts in `fiscal_start_month`
    // (subsidiaries with different fiscal calendars, p. 1111). Returns "Qtr 1".."Qtr 4".
    static std::string quarter_of(const std::string& iso_date, int fiscal_start_month = 1) {
        const int month = std::stoi(iso_date.substr(5, 2));
        const int q = ((month - fiscal_start_month + 12) % 12) / 3 + 1;
        return "Qtr " + std::to_string(q);
    }

private:
    struct Rule {
        std::string determinant, dependent;
        std::map<std::string, std::string> expected;
    };
    struct Derived {
        std::string name;
        std::vector<std::string> inputs;
        std::function<std::string(const std::map<std::string, std::string>&)> fn;
    };
    std::vector<std::string> dims_;
    std::string measure_;
    std::vector<SourceRecord> staged_;
    std::vector<RejectedRecord> rejected_;
    std::map<std::string, SourceFormat> formats_;
    std::map<std::string, std::map<std::string, std::string>> synonyms_;
    std::map<std::string, std::set<std::string>> domains_;
    std::vector<Rule> rules_;
    std::vector<Derived> derived_;

    std::string validate(const SourceRecord& r) const {
        std::set<std::string> required(dims_.begin(), dims_.end());
        required.insert(measure_);
        for (const auto& d : derived_) {
            required.erase(d.name);
            required.insert(d.inputs.begin(), d.inputs.end());
        }
        for (const auto& f : required) {
            auto it = r.fields.find(f);
            if (it == r.fields.end() || it->second.empty()) return "missing or invalid " + f;
        }
        double x = 0.0;
        if (!parse_number(r.fields.at(measure_), x) || x < 0) return "invalid measure " + measure_;
        for (const auto& dom : domains_) {
            auto it = r.fields.find(dom.first);
            if (it != r.fields.end() && !dom.second.count(it->second))
                return "domain violation " + dom.first + " = " + it->second;
        }
        for (const auto& rule : rules_) {
            auto a = r.fields.find(rule.determinant), b = r.fields.find(rule.dependent);
            if (a == r.fields.end() || b == r.fields.end()) continue;
            auto e = rule.expected.find(a->second);
            if (e != rule.expected.end() && e->second != b->second)
                return "incorrect combination " + rule.determinant + " = " + a->second + ", " +
                       rule.dependent + " = " + b->second;
        }
        return "";
    }
    static std::string trim(const std::string& s) {
        const auto b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return "";
        const auto e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }
    static bool parse_number(const std::string& s, double& out) {
        if (s.empty()) return false;
        std::istringstream is(s);
        is >> out;
        return !is.fail() && is.eof();
    }
    static std::string format_number(double x) {
        std::ostringstream os;
        os << std::setprecision(15) << x;
        return os.str();
    }
};

// ---------------------------------------------------------------------------------------
// Materialized aggregate view (Section 29.6, p. 1115; summary tables, p. 1110): a
// persistent group-by of a measure, maintained incrementally as facts are inserted or
// purged, versus a (virtual) view recomputed on demand by its predefined query.
// ---------------------------------------------------------------------------------------
struct GroupingLevel {
    Dimension dimension;  // its name is the fact column
    std::string level;    // group at this hierarchy level (or "ALL")
};

class MaterializedView {
public:
    MaterializedView(std::string name, std::vector<GroupingLevel> group_by, std::string measure, AggFn fn)
        : name_(std::move(name)), group_by_(std::move(group_by)), measure_(std::move(measure)), fn_(fn) {}

    const std::string& name() const { return name_; }

    // The view's defining query evaluated over the fact table (what a non-materialized
    // view does every time it is used).
    std::map<Coord, AggState> compute(const FactTable& f) const {
        bind(f);
        std::map<Coord, AggState> out;
        for (const auto& fact : f.facts()) out[group_of(fact)].add(fact.measures[measure_col_]);
        return out;
    }
    // Full (re)materialization into persistent storage.
    void materialize(const FactTable& f) {
        rows_ = compute(f);
        stale_ = false;
        ++recomputations_;
    }
    // Incremental maintenance on insertion (always possible for SUM/COUNT/AVG/MIN/MAX).
    void on_insert(const FactTable& f, const std::vector<Fact>& added) {
        bind(f);
        for (const auto& fact : added) rows_[group_of(fact)].add(fact.measures[measure_col_]);
        ++incremental_updates_;
    }
    // Incremental maintenance on purge. SUM / COUNT / AVG stay exact; if a MIN or MAX view
    // loses an extremum it is marked stale and must be rematerialized. Returns !stale().
    bool on_delete(const FactTable& f, const std::vector<Fact>& removed) {
        bind(f);
        for (const auto& fact : removed) {
            const Coord g = group_of(fact);
            auto it = rows_.find(g);
            if (it == rows_.end()) continue;
            const bool exact = it->second.remove(fact.measures[measure_col_]);
            if (!exact && (fn_ == AggFn::MIN || fn_ == AggFn::MAX)) stale_ = true;
            if (it->second.count == 0) rows_.erase(it);
        }
        ++incremental_updates_;
        return !stale_;
    }

    double query(const Coord& group) const {
        auto it = rows_.find(group);
        return it == rows_.end() ? 0.0 : it->second.value(fn_);
    }
    std::map<Coord, double> values() const {
        std::map<Coord, double> out;
        for (const auto& kv : rows_) out[kv.first] = kv.second.value(fn_);
        return out;
    }
    std::map<Coord, double> values_of(const std::map<Coord, AggState>& rows) const {
        std::map<Coord, double> out;
        for (const auto& kv : rows) out[kv.first] = kv.second.value(fn_);
        return out;
    }
    bool stale() const { return stale_; }
    std::size_t recomputations() const { return recomputations_; }
    std::size_t incremental_updates() const { return incremental_updates_; }

private:
    std::string name_;
    std::vector<GroupingLevel> group_by_;
    std::string measure_;
    AggFn fn_;
    std::map<Coord, AggState> rows_;
    bool stale_ = false;
    std::size_t recomputations_ = 0, incremental_updates_ = 0;
    mutable std::vector<std::size_t> cols_, levels_;
    mutable std::size_t measure_col_ = 0;

    void bind(const FactTable& f) const {
        cols_.clear();
        levels_.clear();
        for (const auto& g : group_by_) {
            cols_.push_back(f.column_index(g.dimension.name()));
            levels_.push_back(g.dimension.level_index(g.level));
        }
        measure_col_ = f.measure_index(measure_);
    }
    Coord group_of(const Fact& fact) const {
        Coord c;
        for (std::size_t i = 0; i < group_by_.size(); ++i)
            c.push_back(group_by_[i].dimension.roll_up_value(fact.keys[cols_[i]], 0, levels_[i]));
        return c;
    }
};

}  // namespace dw
}  // namespace dbbook
