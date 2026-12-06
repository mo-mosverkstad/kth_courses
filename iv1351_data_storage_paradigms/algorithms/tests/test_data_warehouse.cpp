#include "../data_warehouse.cpp"
#include "testing.cpp"

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace dbbook::dw;

namespace {

// Example cube of Figures 29.2-29.5 (pp. 1105-1107): product sales by sales region and
// fiscal quarter. The book gives no numbers, so this is a small fixed dataset:
//   products P123, P124, P125 (category 1XX) and P226, P227 (category 2XX) -- the book's
//   figures use P123..P127 and categories 1XX..4XX; two categories are enough here;
//   regions Reg 1, Reg 2 (Country A) and Reg 3 (Country B); quarters Qtr 1..Qtr 4 of 2016.
//   Sales_revenue(product i, region j, quarter k) = 10*i + j*k, with no sales of P227 in
//   Reg 3 (a sparse cube) and one extra sale of 5 for (P123, Reg 1, Qtr 1).
const std::vector<std::string> kProducts = {"P123", "P124", "P125", "P226", "P227"};
const std::vector<std::string> kRegions = {"Reg 1", "Reg 2", "Reg 3"};
const std::vector<std::string> kQuarters = {"Qtr 1", "Qtr 2", "Qtr 3", "Qtr 4"};
const std::map<std::string, std::string> kCategory = {
    {"P123", "1XX"}, {"P124", "1XX"}, {"P125", "1XX"}, {"P226", "2XX"}, {"P227", "2XX"}};
const std::map<std::string, std::string> kCountry = {
    {"Reg 1", "Country A"}, {"Reg 2", "Country A"}, {"Reg 3", "Country B"}};

std::vector<Fact> sales_facts() {
    std::vector<Fact> out;
    for (int i = 1; i <= 5; ++i)
        for (int j = 1; j <= 3; ++j)
            for (int k = 1; k <= 4; ++k) {
                if (i == 5 && j == 3) continue;
                out.push_back(Fact{{kProducts[i - 1], kRegions[j - 1], kQuarters[k - 1]},
                                   {10.0 * i + 1.0 * j * k}});
            }
    out.push_back(Fact{{"P123", "Reg 1", "Qtr 1"}, {5.0}});
    return out;
}

FactTable sales_table(const std::vector<Fact>& facts) {
    FactTable t("Business results", {"Product", "Region", "Quarter"}, {"Sales_revenue"});
    for (const auto& f : facts) t.add_fact(f);
    return t;
}

std::vector<Dimension> sales_dimensions() {
    Dimension product("Product", {"product", "category"});
    for (const auto& kv : kCategory) product.add_member({kv.first, kv.second});
    Dimension region("Region", {"region", "country"});
    for (const auto& kv : kCountry) region.add_member({kv.first, kv.second});
    Dimension quarter("Quarter", {"quarter", "year"});
    for (const auto& q : kQuarters) quarter.add_member({q, "2016"});
    return {product, region, quarter};
}

DataCube sales_cube() { return DataCube(sales_dimensions(), sales_table(sales_facts()), "Sales_revenue"); }

// Direct computation: SUM of Sales_revenue over the facts satisfying `pred`.
double scan_sum(const std::function<bool(const Fact&)>& pred) {
    double s = 0.0;
    for (const auto& f : sales_facts())
        if (pred(f)) s += f.measures[0];
    return s;
}

bool throws(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

double total(const DataCube& c) {
    double s = 0.0;
    for (const auto& kv : c.values()) s += kv.second;
    return s;
}

// Dimension hierarchies (Section 29.3, pp. 1106-1108).
void test_hierarchy() {
    const auto dims = sales_dimensions();
    const Dimension& product = dims[0];
    CHECK_EQ(product.roll_up_value("P124", 0, 1), std::string("1XX"));
    CHECK_EQ(product.roll_up_value("P124", 0, 2), std::string(kAll));
    CHECK_EQ(product.level_index("category"), std::size_t{1});
    CHECK_EQ(product.level_index("ALL"), std::size_t{2});
    CHECK(product.drill_down_values("2XX", 1) == (std::vector<std::string>{"P226", "P227"}));
    CHECK_EQ(product.drill_down_values("1XX", 1).size(), std::size_t{3});
    CHECK(product.members(1) == (std::vector<std::string>{"1XX", "2XX"}));
    CHECK_EQ(dims[1].roll_up_value("Reg 3", 0, 1), std::string("Country B"));
    Dimension bad = product;
    CHECK(throws([&] { bad.add_member({"P123", "2XX"}); }));  // one parent per member
    CHECK(throws([&] { product.drill_down_values("P123", 0); }));
}

// Data cube built from the fact table (Section 29.3, p. 1105, Figure 29.3).
void test_cube_cells() {
    const DataCube cube = sales_cube();
    CHECK(cube.axes() == (std::vector<std::string>{"Product", "Region", "Quarter"}));
    CHECK_EQ(cube.cell_count(), std::size_t{56});  // 5*3*4 cells minus 4 empty ones
    const Coord c = {"P123", "Reg 1", "Qtr 1"};    // 11 + 5
    CHECK_NEAR(cube.value(c), 16.0, 1e-9);
    CHECK_NEAR(cube.value(c, AggFn::COUNT), 2.0, 1e-9);
    CHECK_NEAR(cube.value(c, AggFn::AVG), 8.0, 1e-9);
    CHECK_NEAR(cube.value(c, AggFn::MIN), 5.0, 1e-9);
    CHECK_NEAR(cube.value(c, AggFn::MAX), 11.0, 1e-9);
    CHECK(!cube.has_cell({"P227", "Reg 3", "Qtr 1"}));  // sparse cell
    CHECK_NEAR(cube.value({"P227", "Reg 3", "Qtr 1"}), 0.0, 1e-9);
    CHECK_NEAR(total(cube), 1875.0, 1e-9);
}

// Roll-up (pp. 1106-1107, Figure 29.5) and drill-down (pp. 1107-1108, Figure 29.6).
void test_roll_up_and_drill_down() {
    const DataCube cube = sales_cube();
    const DataCube by_category = cube.roll_up("Product");  // products -> product categories
    CHECK_EQ(by_category.level_of("Product"), std::string("category"));
    CHECK_EQ(by_category.cell_count(), std::size_t{24});
    CHECK_NEAR(by_category.value({"1XX", "Reg 1", "Qtr 1"}), 68.0, 1e-9);
    const DataCube by_year = by_category.roll_up("Quarter");  // quarter -> year
    CHECK_NEAR(by_year.value({"1XX", "Reg 1", "2016"}), 275.0, 1e-9);
    const DataCube by_country = by_year.roll_up("Region");  // region -> country
    CHECK_NEAR(by_country.value({"1XX", "Country A", "2016"}), 575.0, 1e-9);
    CHECK_NEAR(by_country.value({"2XX", "Country B", "2016"}), 190.0, 1e-9);
    CHECK_EQ(by_country.cell_count(), std::size_t{4});
    // Every rolled-up cell equals the direct computation on the facts.
    bool all_match = true;
    for (const auto& kv : by_country.values()) {
        const Coord g = kv.first;
        const double direct = scan_sum([&](const Fact& f) {
            return kCategory.at(f.keys[0]) == g[0] && kCountry.at(f.keys[1]) == g[1];
        });
        all_match = all_match && direct == kv.second;
    }
    CHECK(all_match);
    const DataCube grand = by_country.roll_up("Product").roll_up("Region").roll_up("Quarter");
    CHECK_NEAR(grand.value({"ALL", "ALL", "ALL"}), 1875.0, 1e-9);
    CHECK(throws([&] { grand.roll_up("Product"); }));  // already at ALL
    CHECK_NEAR(cube.roll_up("Region", "ALL").value({"P124", "ALL", "Qtr 2"}), 3 * 20.0 + 2 * (1 + 2 + 3), 1e-9);

    // Drill-down back to the detail stored in the warehouse.
    const DataCube back = by_country.drill_down("Region").drill_down("Quarter").drill_down("Product");
    CHECK(back.values() == cube.values());
    CHECK(back.values(AggFn::COUNT) == cube.values(AggFn::COUNT));
    CHECK(grand.drill_down("Product", "product").drill_down("Region", "region").values().size() == 14u);
    CHECK(throws([&] { cube.drill_down("Product"); }));  // limited to the lowest level
}

// Pivot / rotation (p. 1106, Figure 29.4; p. 1114).
void test_pivot() {
    const DataCube cube = sales_cube();
    const CrossTab t = cube.slice("Quarter", "Qtr 2").view2d("Product", "Region");  // Figure 29.2
    CHECK_EQ(t.rows().size(), std::size_t{5});
    CHECK_EQ(t.columns().size(), std::size_t{3});
    CHECK_NEAR(t.at("P124", "Reg 3"), 26.0, 1e-9);
    const CrossTab p = t.pivot();
    CHECK_EQ(p.row_dimension(), std::string("Region"));
    CHECK_EQ(p.column_dimension(), std::string("Product"));
    CHECK(p.rows() == t.columns());
    CHECK(p.columns() == t.rows());
    bool transposed = true;
    for (const auto& r : t.rows())
        for (const auto& c : t.columns())
            transposed = transposed && t.at(r, c) == p.at(c, r) && t.has(r, c) == p.has(c, r);
    CHECK(transposed);
    CHECK(!p.has("Reg 3", "P227"));
    const CrossTab back = p.pivot();
    CHECK(back.rows() == t.rows());
    // A 2-D view over the full cube aggregates the remaining axis (quarters).
    CHECK_NEAR(cube.view2d("Region", "Product").at("Reg 1", "P123"), 4 * 10.0 + 10 + 5, 1e-9);

    // Figure 29.4: regions as rows, fiscal quarters as columns, products as third axis.
    const DataCube rotated = cube.pivot({"Region", "Quarter", "Product"});
    CHECK(rotated.axes() == (std::vector<std::string>{"Region", "Quarter", "Product"}));
    CHECK_NEAR(rotated.value({"Reg 1", "Qtr 1", "P123"}), 16.0, 1e-9);
    bool same = rotated.cell_count() == cube.cell_count();
    for (const auto& kv : cube.values())
        same = same && rotated.value({kv.first[1], kv.first[2], kv.first[0]}) == kv.second;
    CHECK(same);
    CHECK(throws([&] { cube.pivot({"Region", "Region", "Product"}); }));
}

// Slice (p. 1106) and dice (pp. 1106, 1114).
void test_slice_and_dice() {
    const DataCube cube = sales_cube();
    const DataCube s = cube.slice("Quarter", "Qtr 2");  // Product x Region slice
    CHECK(s.axes() == (std::vector<std::string>{"Product", "Region"}));
    CHECK_EQ(s.cell_count(), std::size_t{14});
    CHECK_NEAR(s.value({"P124", "Reg 3"}), 26.0, 1e-9);
    CHECK_NEAR(total(s), 454.0, 1e-9);
    CHECK_NEAR(total(s), scan_sum([](const Fact& f) { return f.keys[2] == "Qtr 2"; }), 1e-9);
    // Slicing at a rolled-up level, then drilling down inside the slice.
    const DataCube b = cube.roll_up("Region").slice("Region", "Country B");
    CHECK_NEAR(b.value({"P226", "Qtr 1"}), 43.0, 1e-9);
    CHECK(!b.has_cell({"P227", "Qtr 1"}));
    CHECK(cube.roll_up("Product").slice("Quarter", "Qtr 2").drill_down("Product").values() == s.values());
    CHECK(throws([&] { s.slice("Quarter", "Qtr 1"); }));  // no longer an axis

    // Dice: sub-cube of products P123..P125, regions Reg 1..Reg 2, quarters Qtr 1..Qtr 2.
    const DataCube d = cube.dice({{"Product", {"P123", "P125"}},
                                  {"Region", {"Reg 1", "Reg 2"}},
                                  {"Quarter", {"Qtr 1", "Qtr 2"}}});
    CHECK_EQ(d.axes().size(), std::size_t{3});
    CHECK_EQ(d.cell_count(), std::size_t{12});
    CHECK_NEAR(total(d), 272.0, 1e-9);
    CHECK_NEAR(d.roll_up("Product", "ALL").roll_up("Region", "ALL").roll_up("Quarter", "ALL").value({"ALL", "ALL", "ALL"}),
               272.0, 1e-9);
    // Dice on a rolled-up dimension.
    const DataCube dc = cube.roll_up("Product").dice({{"Product", {"2XX", "2XX"}}});
    CHECK_NEAR(total(dc), scan_sum([](const Fact& f) { return kCategory.at(f.keys[0]) == "2XX"; }), 1e-9);
}

// Selection, sorting and derived attributes (Section 29.5, p. 1114).
void test_selection_sorting_derived() {
    const DataCube cube = sales_cube();
    const auto big = cube.selection_by_measure(50.0, 1e9);
    CHECK_EQ(big.size(), std::size_t{9});
    std::size_t direct = 0;
    for (const auto& kv : cube.values()) direct += kv.second >= 50.0 ? 1u : 0u;
    CHECK_EQ(big.size(), direct);
    CHECK_EQ(cube.selection("Region", {"Reg 1", "Reg 3"}).cell_count(), std::size_t{36});
    CHECK_NEAR(total(cube.roll_up("Product").selection("Product", {"1XX"})),
               scan_sum([](const Fact& f) { return kCategory.at(f.keys[0]) == "1XX"; }), 1e-9);

    const auto desc = cube.sorting();
    CHECK_EQ(to_string(desc.front().first), std::string("(P227, Reg 2, Qtr 4)"));
    CHECK_NEAR(desc.front().second, 58.0, 1e-9);
    bool ordered = true;
    for (std::size_t i = 1; i < desc.size(); ++i) ordered = ordered && desc[i - 1].second >= desc[i].second;
    CHECK(ordered);
    const auto asc = cube.sorting(AggFn::SUM, false);
    CHECK_EQ(to_string(asc.front().first), std::string("(P123, Reg 1, Qtr 2)"));  // 12, ties by coordinate

    const auto avg = cube.derived_attribute([](const Coord&, const AggState& a) { return a.sum / a.count; });
    CHECK(avg == cube.values(AggFn::AVG));
    const double grand = total(cube);
    const auto share = cube.roll_up("Product").derived_attribute(
        [grand](const Coord&, const AggState& a) { return a.sum / grand; });
    double s = 0.0;
    for (const auto& kv : share) s += kv.second;
    CHECK_NEAR(s, 1.0, 1e-12);
}

// CUBE / ROLLUP: all group-by combinations (pp. 1104, 1114).
void test_cube_operator() {
    const DataCube cube = sales_cube();
    const auto all = cube.cube_operator();
    CHECK_EQ(all.size(), std::size_t{8});  // 2^3
    CHECK_EQ(all.at({}).size(), std::size_t{1});
    CHECK_NEAR(all.at({}).at({"ALL", "ALL", "ALL"}).sum, 1875.0, 1e-9);
    CHECK_EQ(all.at({"Product"}).size(), std::size_t{5});
    CHECK_EQ(all.at({"Product", "Region"}).size(), std::size_t{14});
    CHECK_EQ(all.at({"Region", "Quarter"}).size(), std::size_t{12});
    CHECK_NEAR(all.at({"Region"}).at({"ALL", "Reg 3", "ALL"}).sum,
               scan_sum([](const Fact& f) { return f.keys[1] == "Reg 3"; }), 1e-9);
    bool totals = true;
    for (const auto& g : all) {
        double s = 0.0;
        for (const auto& kv : g.second) s += kv.second.sum;
        totals = totals && s == 1875.0;
    }
    CHECK(totals);
    CHECK_EQ(cube.roll_up("Product").cube_operator().at({"Product"}).size(), std::size_t{2});
    CHECK_EQ(cube.slice("Quarter", "Qtr 1").cube_operator().size(), std::size_t{4});  // 2^2
    const auto ru = cube.rollup_operator();
    CHECK_EQ(ru.size(), std::size_t{4});  // d + 1
    CHECK(ru.count({"Product", "Region", "Quarter"}) && ru.count({"Product", "Region"}) &&
          ru.count({"Product"}) && ru.count({}));
}

// Refresh: incremental update equals a full rebuild (Section 29.4, p. 1112).
void test_refresh() {
    const auto facts = sales_facts();
    const std::vector<Fact> first(facts.begin(), facts.begin() + 30), rest(facts.begin() + 30, facts.end());
    const DataCube full = sales_cube();
    DataCube inc(sales_dimensions(), sales_table(first), "Sales_revenue");
    CHECK_EQ(inc.refresh(rest), rest.size());
    bool same = true;
    for (AggFn fn : {AggFn::SUM, AggFn::COUNT, AggFn::AVG, AggFn::MIN, AggFn::MAX})
        same = same && inc.values(fn) == full.values(fn);
    CHECK(same);
    DataCube rolled = DataCube(sales_dimensions(), sales_table(first), "Sales_revenue").roll_up("Region");
    rolled.refresh(rest);
    CHECK(rolled.values() == full.roll_up("Region").values());
    DataCube sliced = DataCube(sales_dimensions(), sales_table(first), "Sales_revenue").slice("Quarter", "Qtr 2");
    std::size_t q2 = 0;
    for (const auto& f : rest) q2 += f.keys[2] == "Qtr 2" ? 1u : 0u;
    CHECK_EQ(sliced.refresh(rest), q2);
    CHECK(sliced.values() == full.slice("Quarter", "Qtr 2").values());
    CHECK(throws([&] { inc.refresh({Fact{{"P999", "Reg 1", "Qtr 1"}, {1.0}}}); }));

    // Purging data (p. 1112): drop the oldest quarter, rebuild.
    FactTable t = sales_table(facts);
    const auto removed = t.purge("Quarter", [](const std::string& q) { return q == "Qtr 1"; });
    CHECK_EQ(removed.size(), std::size_t{15});
    CHECK_EQ(t.size(), std::size_t{42});
    CHECK_NEAR(total(DataCube(sales_dimensions(), t, "Sales_revenue")), 1443.0, 1e-9);
}

// Star schema (Figure 29.7) with a second fact table forming a fact constellation
// (Figure 29.9). Product has Prod_line_no and Prod_line_name so that it can be normalized
// into the snowflake of Figure 29.8; Region has a Country attribute (the book lists
// Subregion) to match the cube's region -> country hierarchy.
struct ProductRow {
    std::string name, descr, style, line_no, line_name;
};
const std::map<std::string, ProductRow> kProductRows = {
    {"P123", {"Widget", "Small widget", "A", "L1", "Line 1XX"}},
    {"P124", {"Widget", "Small widget", "B", "L1", "Line 1XX"}},
    {"P125", {"Gadget", "Kitchen gadget", "A", "L1", "Line 1XX"}},
    {"P226", {"Gizmo", "Gizmo device", "C", "L2", "Line 2XX"}},
    {"P227", {"Gizmo", "Gizmo device", "D", "L2", "Line 2XX"}},
};

StarSchema star_schema() {
    StarSchema s;
    DimensionTable product("Product", "Prod_no",
                           {"Prod_name", "Prod_descr", "Prod_style", "Prod_line_no", "Prod_line_name"});
    for (const auto& kv : kProductRows)
        product.add_row(kv.first, {kv.second.name, kv.second.descr, kv.second.style, kv.second.line_no,
                                   kv.second.line_name});
    DimensionTable quarter("Fiscal quarter", "Qtr", {"Year", "Beg_date", "End_date"});
    quarter.add_row("Qtr 1", {"2016", "2016-01-01", "2016-03-31"});
    quarter.add_row("Qtr 2", {"2016", "2016-04-01", "2016-06-30"});
    quarter.add_row("Qtr 3", {"2016", "2016-07-01", "2016-09-30"});
    quarter.add_row("Qtr 4", {"2016", "2016-10-01", "2016-12-31"});
    DimensionTable region("Region", "Region", {"Country"});
    for (const auto& kv : kCountry) region.add_row(kv.first, {kv.second});
    s.add_dimension_table(product);
    s.add_dimension_table(quarter);
    s.add_dimension_table(region);
    s.add_fact_table(sales_table(sales_facts()),
                     {{"Product", "Product"}, {"Quarter", "Fiscal quarter"}, {"Region", "Region"}});
    FactTable forecast("Business forecast", {"Product", "Future_qtr", "Region"}, {"Projected_revenue"});
    forecast.add_fact({"P123", "2017 Qtr 1", "Reg 1"}, {100.0});
    forecast.add_fact({"P124", "2017 Qtr 1", "Reg 2"}, {50.0});
    forecast.add_fact({"P226", "2017 Qtr 1", "Reg 3"}, {70.0});
    s.add_fact_table(forecast, {{"Product", "Product"}});
    return s;
}

std::map<Coord, double> sums(const std::map<Coord, AggState>& m) {
    std::map<Coord, double> out;
    for (const auto& kv : m) out[kv.first] = kv.second.sum;
    return out;
}

// Star join vs direct computation; snowflake gives the same answers (pp. 1108-1110).
void test_star_and_snowflake() {
    const StarSchema star = star_schema();
    CHECK(star.referential_integrity("Business results"));
    CHECK(!star.is_snowflake());
    const std::vector<AttributeRef> group = {{"Product", "Prod_line_name"}, {"Region", "Country"}};
    const std::vector<Predicate> where = {{"Fiscal quarter", "Year", {"2016"}},
                                          {"Product", "Prod_descr", {"Small widget", "Gizmo device"}}};
    const auto answer = sums(star.star_join("Business results", group, where, "Sales_revenue"));

    // Direct computation on the denormalized data (fact tuples with the dimension attributes
    // written out from the test's own tables).
    std::map<Coord, double> direct;
    for (const auto& f : sales_facts()) {
        const ProductRow& p = kProductRows.at(f.keys[0]);
        if (p.descr != "Small widget" && p.descr != "Gizmo device") continue;
        direct[{p.line_name, kCountry.at(f.keys[1])}] += f.measures[0];
    }
    CHECK(answer == direct);
    CHECK_EQ(answer.size(), std::size_t{4});
    CHECK_NEAR(answer.at({"Line 1XX", "Country B"}), 180.0, 1e-9);  // P123 + P124 in Reg 3
    const auto no_filter = sums(star.star_join("Business results", group, {}, "Sales_revenue"));
    CHECK_NEAR(no_filter.at({"Line 1XX", "Country B"}), 330.0, 1e-9);
    CHECK_NEAR(no_filter.at({"Line 2XX", "Country B"}), 190.0, 1e-9);

    // denormalize() produces the same flattened tuples.
    const FactTable flat = star.denormalize("Business results", group);
    CHECK_EQ(flat.size(), std::size_t{57});
    std::map<Coord, double> flat_sums;
    for (const auto& f : flat.facts()) flat_sums[f.keys] += f.measures[0];
    CHECK(flat_sums == no_filter);

    // Snowflake schema (Figure 29.8): Product -> Pname, Product -> Pline,
    // Fiscal quarter -> FQ dates.
    const StarSchema snow = star.normalize("Product", "Prod_name", {"Prod_descr"}, "Pname")
                                .normalize("Product", "Prod_line_no", {"Prod_line_name"}, "Pline")
                                .normalize("Fiscal quarter", "Beg_date", {"End_date"}, "FQ dates");
    CHECK(snow.is_snowflake());
    CHECK_EQ(snow.dimension_table_count(), std::size_t{6});
    CHECK(snow.dimension_table("Product").attributes() ==
          (std::vector<std::string>{"Prod_name", "Prod_style", "Prod_line_no"}));
    CHECK_EQ(snow.dimension_table("Pname").size(), std::size_t{3});
    CHECK_EQ(snow.dimension_table("Pline").size(), std::size_t{2});
    CHECK_EQ(snow.resolve("Product", "P226", "Prod_line_name"), std::string("Line 2XX"));
    CHECK_EQ(snow.resolve("Fiscal quarter", "Qtr 3", "End_date"), std::string("2016-09-30"));
    CHECK(sums(snow.star_join("Business results", group, where, "Sales_revenue")) == answer);
    const std::vector<AttributeRef> by_end = {{"Fiscal quarter", "End_date"}, {"Product", "Prod_descr"}};
    CHECK(sums(snow.star_join("Business results", by_end, {}, "Sales_revenue")) ==
          sums(star.star_join("Business results", by_end, {}, "Sales_revenue")));
    // Normalizing on a non-determinant fails (Prod_style A has two descriptions).
    CHECK(throws([&] { star.normalize("Product", "Prod_style", {"Prod_descr"}, "X"); }));

    // Fact constellation (Figure 29.9): two fact tables share the Product dimension table.
    CHECK(star.shared_dimension_tables("Business results", "Business forecast") ==
          (std::vector<std::string>{"Product"}));
    const auto fc = sums(star.star_join("Business forecast", {{"Product", "Prod_line_name"}}, {}, "Projected_revenue"));
    CHECK_NEAR(fc.at({"Line 1XX"}), 150.0, 1e-9);
    CHECK_NEAR(fc.at({"Line 2XX"}), 70.0, 1e-9);
}

// Bitmap indexing (p. 1110).
void test_bitmap_index() {
    // The book's inventory of 100,000 cars with four car sizes: four bit vectors of
    // 100,000 bits (12.5 Kbytes) each, 50K in total.
    const std::vector<std::string> sizes = {"economy", "compact", "mid-size", "full-size"};
    std::vector<std::string> cars;
    for (std::size_t j = 0; j < 100000; ++j) cars.push_back(sizes[j % 4]);
    const BitmapIndex car_size(cars);
    CHECK_EQ(car_size.cardinality(), std::size_t{4});
    CHECK_EQ(car_size.size_in_bits(), std::size_t{400000});
    CHECK_EQ(car_size.equals("compact").size_in_bytes(), std::size_t{12500});
    CHECK_EQ(car_size.size_in_bytes(), std::size_t{50000});
    CHECK_EQ(BitmapIndex::count(car_size.equals("economy")), std::size_t{25000});
    CHECK_EQ(car_size.equals("compact").test(1), true);
    CHECK_EQ(car_size.equals("compact").test(2), false);

    // Multi-attribute predicates on the fact table by AND / OR, versus a scan.
    const FactTable t = sales_table(sales_facts());
    const BitmapIndex region = BitmapIndex::on_fact_column(t, "Region");
    const BitmapIndex quarter = BitmapIndex::on_fact_column(t, "Quarter");
    const BitVector q = region.any_of({"Reg 1", "Reg 3"}) & quarter.equals("Qtr 2");
    std::vector<std::size_t> scan_and, scan_or;
    for (std::size_t j = 0; j < t.size(); ++j) {
        const auto& k = t.facts()[j].keys;
        if ((k[1] == "Reg 1" || k[1] == "Reg 3") && k[2] == "Qtr 2") scan_and.push_back(j);
        if (k[1] == "Reg 2" || k[2] == "Qtr 4") scan_or.push_back(j);
    }
    CHECK_EQ(BitmapIndex::count(q), scan_and.size());
    CHECK(q.positions() == scan_and);
    const BitVector o = region.equals("Reg 2") | quarter.equals("Qtr 4");
    CHECK_EQ(o.count(), scan_or.size());
    CHECK(o.positions() == scan_or);
    CHECK_EQ((~region.equals("Reg 1")).count(), t.size() - region.equals("Reg 1").count());
    CHECK_EQ(region.equals("Reg 9").count(), std::size_t{0});
    CHECK_EQ(region.cardinality(), std::size_t{3});

    // Bitmap (join) index on dimension attributes of the star schema, COUNT by AND.
    const StarSchema star = star_schema();
    const BitmapIndex line = BitmapIndex::on_dimension_attribute(star, "Business results", {"Product", "Prod_line_name"});
    const BitmapIndex country = BitmapIndex::on_dimension_attribute(star, "Business results", {"Region", "Country"});
    const auto counts = star.star_join("Business results", {{"Product", "Prod_line_name"}, {"Region", "Country"}}, {},
                                       "Sales_revenue");
    bool match = true;
    for (const auto& kv : counts)
        match = match && (line.equals(kv.first[0]) & country.equals(kv.first[1])).count() == kv.second.count;
    CHECK(match);
    CHECK_EQ((line.equals("Line 2XX") & country.equals("Country B")).count(), std::size_t{4});
}

// Join indexes (p. 1110).
void test_join_index() {
    const StarSchema star = star_schema();
    const FactTable& t = star.fact_table("Business results");
    const JoinIndex by_region(star, "Business results", {{"Region", "Region"}});
    CHECK_EQ(by_region.entries(), std::size_t{3});
    const auto tids = by_region.lookup({"Reg 1"});
    CHECK_EQ(tids.size(), std::size_t{21});
    bool all_reg1 = true;
    for (std::size_t tid : tids) all_reg1 = all_reg1 && t.facts()[tid].keys[1] == "Reg 1";
    CHECK(all_reg1);
    CHECK(by_region.lookup({"Reg 9"}).empty());

    // A join index over two dimensions answers the grouped query without the join.
    const JoinIndex two(star, "Business results", {{"Region", "Country"}, {"Product", "Prod_line_name"}});
    CHECK_EQ(two.entries(), std::size_t{4});
    CHECK_NEAR(two.aggregate(t, {"Country B", "Line 1XX"}, "Sales_revenue").sum, 330.0, 1e-9);
    const auto joined = star.star_join("Business results", {{"Region", "Country"}, {"Product", "Prod_line_name"}}, {},
                                       "Sales_revenue");
    bool same = true;
    for (const auto& kv : joined) same = same && two.aggregate(t, kv.first, "Sales_revenue").sum == kv.second.sum;
    CHECK(same);
}

// Building the warehouse: extract, format, clean, backflush, transform, load, refresh
// (Section 29.4, pp. 1111-1112).
void test_etl() {
    EtlPipeline etl({"Product", "Region", "Quarter"}, "Sales_revenue");
    SourceFormat us;
    us.rename = {{"prod", "Product"}, {"region", "Region"}, {"sold_on", "Date"},
                 {"amount_cents", "Sales_revenue"}, {"city", "City"}, {"state", "State"}};
    us.date_field = "Date";
    us.date_format = "MM/DD/YYYY";
    us.measure_scale = 0.01;
    SourceFormat eu;
    eu.date_field = "Date";
    eu.date_format = "DD.MM.YYYY";
    etl.define_source_format("us", us);
    etl.define_source_format("eu", eu);
    etl.add_synonym("Region", "Region 1", "Reg 1");
    etl.add_synonym("Region", "R-3", "Reg 3");
    etl.add_domain("Region", {"Reg 1", "Reg 2", "Reg 3"});
    etl.add_consistency_rule("City", "State", {{"San Francisco", "CA"}});
    etl.add_derived_field("Quarter", {"Date"}, [](const std::map<std::string, std::string>& f) {
        return EtlPipeline::quarter_of(f.at("Date"));
    });

    // Step 1: extract from two heterogeneous sources.
    etl.extract("us", {
        {{"prod", "P123"}, {"region", " Region 1 "}, {"sold_on", "02/15/2016"}, {"amount_cents", "1250"},
         {"city", "San Francisco"}, {"state", "CA"}},
        {{"prod", "P124"}, {"region", "Reg 2"}, {"sold_on", "05/01/2016"}, {"amount_cents", "800"},
         {"city", "San Francisco"}, {"state", "CT"}},  // incorrect combination
        {{"prod", "P125"}, {"region", "Reg 2"}, {"sold_on", "13/01/2016"}, {"amount_cents", "100"}},  // bad date
    });
    etl.extract("eu", {
        {{"Product", "P226"}, {"Region", "R-3"}, {"Date", "30.09.2016"}, {"Sales_revenue", "40"}},
        {{"Product", "P227"}, {"Region", "Reg 9"}, {"Date", "01.10.2016"}, {"Sales_revenue", "7"}},  // domain
        {{"Product", "P124"}, {"Region", "Reg 1"}, {"Date", "15.11.2016"}, {"Sales_revenue", "-3"}},  // invalid
        {{"Product", "P128"}, {"Region", "Reg 2"}, {"Date", "15.12.2016"}, {"Sales_revenue", "9"}},  // new master data
    });
    CHECK_EQ(etl.staged().size(), std::size_t{7});
    etl.format();  // step 2
    etl.clean();   // step 3
    CHECK_EQ(etl.staged().size(), std::size_t{3});
    CHECK_EQ(etl.rejected().size(), std::size_t{4});
    bool combo = false;
    for (const auto& r : etl.rejected()) combo = combo || r.reason.find("incorrect combination") == 0;
    CHECK(combo);
    const auto us_clean = etl.backflush("us");  // cleaned data returned to the source
    CHECK_EQ(us_clean.size(), std::size_t{1});
    CHECK_EQ(us_clean[0].fields.at("Region"), std::string("Reg 1"));
    CHECK_EQ(us_clean[0].fields.at("Date"), std::string("2016-02-15"));
    CHECK_EQ(us_clean[0].fields.at("Sales_revenue"), std::string("12.5"));

    const auto facts = etl.transform();  // step 4
    CHECK_EQ(facts.size(), std::size_t{3});
    CHECK_EQ(to_string(facts[0].keys), std::string("(P123, Reg 1, Qtr 1)"));
    CHECK_NEAR(facts[0].measures[0], 12.5, 1e-12);
    CHECK_EQ(to_string(facts[1].keys), std::string("(P226, Reg 3, Qtr 3)"));

    // Step 5: load; P128's master data is not loaded yet, so its sale is rejected.
    FactTable target = sales_table(sales_facts());
    auto dims = sales_dimensions();
    const auto loaded = etl.load(facts, target, dims);
    CHECK_EQ(loaded.size(), std::size_t{2});
    CHECK_EQ(target.size(), std::size_t{59});
    CHECK_EQ(etl.rejected().size(), std::size_t{5});

    // Refresh: incremental update of the cube equals a full rebuild.
    DataCube cube = sales_cube();
    cube.refresh(loaded);
    CHECK(cube.values() == DataCube(dims, target, "Sales_revenue").values());
    CHECK_NEAR(cube.value({"P123", "Reg 1", "Qtr 1"}), 28.5, 1e-9);

    // Master data first, then the transaction loads.
    dims[0].add_member({"P128", "1XX"});
    CHECK_EQ(etl.load({facts[2]}, target, dims).size(), std::size_t{1});
    CHECK_EQ(target.size(), std::size_t{60});

    // Different fiscal calendars: Feb 15 is in fiscal Qtr 2 of a year starting in October.
    CHECK_EQ(EtlPipeline::quarter_of("2016-02-15", 10), std::string("Qtr 2"));
    CHECK_EQ(EtlPipeline::normalize_date("2016-2-15", "YYYY-MM-DD"), std::string(""));
    CHECK_EQ(EtlPipeline::normalize_date("31.12.2016", "DD.MM.YYYY"), std::string("2016-12-31"));
}

// Materialized views kept up to date incrementally vs recomputed (Section 29.6, p. 1115).
void test_materialized_view() {
    const auto dims = sales_dimensions();
    const auto facts = sales_facts();
    const std::vector<Fact> first(facts.begin(), facts.begin() + 30), rest(facts.begin() + 30, facts.end());
    FactTable t = sales_table(first);
    MaterializedView mv("sales by category and country", {{dims[0], "category"}, {dims[1], "country"}},
                        "Sales_revenue", AggFn::SUM);
    mv.materialize(t);
    for (const auto& f : rest) t.add_fact(f);
    mv.on_insert(t, rest);
    CHECK(mv.values() == mv.values_of(mv.compute(t)));  // incremental == recomputed
    CHECK_NEAR(mv.query({"1XX", "Country A"}), 575.0, 1e-9);
    CHECK_EQ(mv.recomputations(), std::size_t{1});
    CHECK_EQ(mv.incremental_updates(), std::size_t{1});

    // Purge: SUM views are maintained exactly on deletion.
    FactTable full = sales_table(facts);
    MaterializedView sum_view("sum", {{dims[2], "quarter"}}, "Sales_revenue", AggFn::SUM);
    sum_view.materialize(full);
    const auto removed = full.purge("Quarter", [](const std::string& q) { return q == "Qtr 1"; });
    CHECK(sum_view.on_delete(full, removed));
    CHECK(sum_view.values() == sum_view.values_of(sum_view.compute(full)));
    CHECK_EQ(sum_view.values().size(), std::size_t{3});

    // A MAX view that loses its maximum must be recomputed.
    FactTable full2 = sales_table(facts);
    MaterializedView max_view("max", {{dims[0], "category"}}, "Sales_revenue", AggFn::MAX);
    max_view.materialize(full2);
    CHECK_NEAR(max_view.query({"2XX"}), 58.0, 1e-9);
    const auto removed4 = full2.purge("Quarter", [](const std::string& q) { return q == "Qtr 4"; });
    CHECK(!max_view.on_delete(full2, removed4));
    CHECK(max_view.stale());
    max_view.materialize(full2);
    CHECK(!max_view.stale());
    CHECK_NEAR(max_view.query({"2XX"}), 56.0, 1e-9);
    CHECK(max_view.values() == max_view.values_of(max_view.compute(full2)));
    CHECK_EQ(max_view.recomputations(), std::size_t{2});
}

}  // namespace

int main() {
    test_hierarchy();
    test_cube_cells();
    test_roll_up_and_drill_down();
    test_pivot();
    test_slice_and_dice();
    test_selection_sorting_derived();
    test_cube_operator();
    test_refresh();
    test_star_and_snowflake();
    test_bitmap_index();
    test_join_index();
    test_etl();
    test_materialized_view();
    return testing::summary("data_warehouse");
}
