#include "../data_mining.cpp"
#include "testing.cpp"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace dbbook::mining;

namespace {

// Figure 28.1 (p. 1074): transactions 101, 792, 1130, 1735 (Items_bought).
const std::vector<Itemset> kFig281 = {
    {"milk", "bread", "cookies", "juice"},
    {"milk", "juice"},
    {"milk", "eggs"},
    {"bread", "cookies", "coffee"},
};

const std::string kFig281Frequent =
    "{bread}:2 {bread, cookies}:2 {cookies}:2 {juice}:2 {juice, milk}:2 {milk}:3";

std::string sets_to_string(const std::set<Itemset>& xs) {
    std::string s;
    for (const auto& x : xs) s += (s.empty() ? "" : " ") + to_string(x);
    return s;
}

std::string paths_to_string(const std::vector<FPTree::WeightedPath>& base) {
    std::string s;
    for (const auto& p : base) {
        s += s.empty() ? "(" : " (";
        for (std::size_t i = 0; i < p.first.size(); ++i) s += (i ? ", " : "") + p.first[i];
        s += ": " + std::to_string(p.second) + ")";
    }
    return s;
}

std::string ids_to_string(const std::vector<std::size_t>& v) {
    std::string s;
    for (auto x : v) s += (s.empty() ? "" : ",") + std::to_string(x);
    return s;
}

// Deterministic pseudo-random transactions for cross-checking the itemset miners.
std::vector<Itemset> generated_transactions(std::size_t m, std::uint32_t seed) {
    const std::vector<std::string> items = {"a", "b", "c", "d", "e", "f", "g", "h"};
    std::vector<Itemset> D;
    std::uint32_t x = seed;
    for (std::size_t t = 0; t < m; ++t) {
        Itemset T;
        for (std::size_t i = 0; i < items.size(); ++i) {
            x = x * 1664525u + 1013904223u;
            // Earlier items are more frequent, so there are several levels of large itemsets.
            if ((x >> 24) % 10 < 7 - i / 2) T.insert(items[i]);
        }
        D.push_back(T);
    }
    return D;
}

void test_support_and_confidence() {
    // p. 1074: support {milk, juice} = 50%, {bread, juice} = 25%;
    // confidence milk => juice = 66.7%, bread => juice = 50%.
    CHECK_NEAR(AssociationRules::support(kFig281, {"milk", "juice"}), 0.5, 1e-12);
    CHECK_NEAR(AssociationRules::support(kFig281, {"bread", "juice"}), 0.25, 1e-12);
    CHECK_NEAR(AssociationRules::confidence(kFig281, {"milk"}, {"juice"}), 0.667, 0.001);
    CHECK_NEAR(AssociationRules::confidence(kFig281, {"bread"}, {"juice"}), 0.5, 1e-12);
}

void test_apriori_fig281() {
    // Algorithm 28.1 with mins = 0.5 (pp. 1075-1076).
    Apriori a(kFig281, 0.5);
    a.run();
    const auto& lv = a.levels();
    CHECK_EQ(lv.size(), std::size_t{3});
    // C1 supports: milk 0.75, bread 0.5, juice 0.5, cookies 0.5, eggs 0.25, coffee 0.25.
    CHECK_EQ(to_string(lv[0].C), std::string("{bread}:2 {coffee}:1 {cookies}:2 {eggs}:1 {juice}:2 {milk}:3"));
    CHECK_NEAR(a.support({"milk"}), 0.75, 1e-12);
    CHECK_NEAR(a.support({"eggs"}), 0.25, 1e-12);
    // L1 = {milk}, {bread}, {juice}, {cookies}.
    CHECK_EQ(to_string(lv[0].L), std::string("{bread}:2 {cookies}:2 {juice}:2 {milk}:3"));
    // C2 = the six pairs of L1 with supports 0.25, 0.5, 0.25, 0.25, 0.5, 0.25; {milk, eggs}
    // is not a candidate.
    CHECK_EQ(lv[1].C.size(), std::size_t{6});
    CHECK_EQ(to_string(lv[1].C), std::string("{bread, cookies}:2 {bread, juice}:1 {bread, milk}:1 "
                                             "{cookies, juice}:1 {cookies, milk}:1 {juice, milk}:2"));
    CHECK(!lv[1].C.count({"eggs", "milk"}));
    // L2 = {milk, juice}, {bread, cookies}.
    CHECK_EQ(to_string(a.large_itemsets(2)), std::string("{bread, cookies}:2 {juice, milk}:2"));
    // Third iteration: no candidate 3-itemset survives (e.g. {milk, juice, bread} because
    // {milk, bread} is not in L2), so the algorithm terminates.
    CHECK(lv[2].C.empty());
    CHECK(lv[2].L.empty());
    CHECK(Apriori::apriori_gen(a.large_itemsets(2), 2).empty());
    CHECK_EQ(to_string(a.frequent_itemsets()), kFig281Frequent);

    // apriori_gen joins on k-1 common items and prunes by downward closure.
    ItemsetCounts L2 = {{{"a", "b"}, 1}, {{"a", "c"}, 1}, {{"b", "c"}, 1}, {{"b", "d"}, 1}};
    CHECK_EQ(sets_to_string(Apriori::apriori_gen(L2, 2)), std::string("{a, b, c}"));
}

void test_rule_generation() {
    Apriori a(kFig281, 0.5);
    a.run();
    const auto rules = AssociationRules::generate(a.frequent_itemsets(), a.m(), 0.6);
    CHECK_EQ(rules.size(), std::size_t{4});
    if (rules.size() == 4) {
        CHECK_EQ(AssociationRules::to_string(rules[0]), std::string("{cookies} => {bread}"));
        CHECK_EQ(AssociationRules::to_string(rules[1]), std::string("{bread} => {cookies}"));
        CHECK_EQ(AssociationRules::to_string(rules[2]), std::string("{milk} => {juice}"));
        CHECK_EQ(AssociationRules::to_string(rules[3]), std::string("{juice} => {milk}"));
        CHECK_NEAR(rules[2].confidence, 2.0 / 3.0, 1e-12);  // 66.7% (p. 1074)
        CHECK_NEAR(rules[2].support, 0.5, 1e-12);
        CHECK_NEAR(rules[3].confidence, 1.0, 1e-12);
    }
    // milk => juice (66.7%) drops out at minimum confidence 0.7.
    CHECK_EQ(AssociationRules::generate(a.frequent_itemsets(), a.m(), 0.7).size(), std::size_t{3});
    // The book's test is strict: support(X)/support(Z) > minimum confidence.
    CHECK_EQ(AssociationRules::generate(a.frequent_itemsets(), a.m(), 1.0).size(), std::size_t{0});
}

void test_sampling() {
    // Negative border example (p. 1077): I = {A, B, C, D, E},
    // S = {{A}, {B}, {C}, {D}, {AB}, {AC}, {BC}, {AD}, {CD}, {ABC}} -> {{E}, {BD}, {ACD}}.
    const std::set<Itemset> S = {{"A"}, {"B"}, {"C"}, {"D"}, {"A", "B"}, {"A", "C"},
                                 {"B", "C"}, {"A", "D"}, {"C", "D"}, {"A", "B", "C"}};
    CHECK_EQ(sets_to_string(SamplingAlgorithm::negative_border(S, {"A", "B", "C", "D", "E"})),
             std::string("{A, C, D} {B, D} {E}"));

    // Sample = transactions 101 and 1735 with a lowered minimum support: the negative border
    // is not frequent in the whole database, so one scan suffices.
    SamplingAlgorithm s1(kFig281, 0.5, 0.4);
    s1.run({0, 3});
    CHECK_EQ(s1.sample_frequent().size(), std::size_t{19});
    CHECK_EQ(sets_to_string(s1.first_negative_border()),
             std::string("{coffee, juice} {coffee, milk} {eggs}"));
    CHECK(!s1.missed_in_sample());
    CHECK_EQ(s1.passes(), std::size_t{1});
    CHECK_EQ(to_string(s1.frequent_itemsets()), kFig281Frequent);

    // Sample = transaction 1735 only: {milk} and {juice} of the negative border turn out to be
    // frequent, so further passes are needed; the final result is still complete.
    SamplingAlgorithm s2(kFig281, 0.5, 0.4);
    s2.run({3});
    CHECK_EQ(sets_to_string(s2.first_negative_border()), std::string("{eggs} {juice} {milk}"));
    CHECK(s2.missed_in_sample());
    CHECK_EQ(s2.passes(), std::size_t{3});
    CHECK_EQ(to_string(s2.frequent_itemsets()), kFig281Frequent);
}

void test_partition() {
    // Two partitions {101, 792} and {1130, 1735} of Figure 28.1, mins = 0.5 (p. 1081).
    PartitionAlgorithm p(kFig281, 0.5, 2);
    p.run();
    CHECK_EQ(p.local_frequent_itemsets().size(), std::size_t{2});
    // Partition 1: every subset of {milk, bread, cookies, juice} occurs in half of it.
    CHECK_EQ(p.local_frequent_itemsets()[0].size(), std::size_t{15});
    // Partition 2: subsets of {milk, eggs} and of {bread, cookies, coffee}.
    CHECK_EQ(p.local_frequent_itemsets()[1].size(), std::size_t{10});
    CHECK_EQ(p.global_candidates().size(), std::size_t{21});
    CHECK(p.global_candidates().count({"eggs", "milk"}));  // a false positive removed in pass two
    CHECK(!p.frequent_itemsets().count({"eggs", "milk"}));
    CHECK_EQ(to_string(p.frequent_itemsets()), kFig281Frequent);
}

void test_fp_tree_fig282() {
    // FP-tree for Figure 28.1 with minimum support 2 (pp. 1078-1079, Figure 28.2).
    FPTree t(kFig281, 2);
    CHECK_EQ(t.header_to_string(), std::string("milk:3 bread:2 cookies:2 juice:2"));
    CHECK_EQ(t.to_string(), std::string("NULL\n"
                                        "  milk:3\n"
                                        "    bread:1\n"
                                        "      cookies:1\n"
                                        "        juice:1\n"
                                        "    juice:1\n"
                                        "  bread:1\n"
                                        "    cookies:1\n"));
    CHECK(!t.is_single_path());
    // Node links: milk occurs once, the other items twice.
    CHECK_EQ(ids_to_string(t.node_link_counts("milk")), std::string("3"));
    CHECK_EQ(ids_to_string(t.node_link_counts("bread")), std::string("1,1"));
    CHECK_EQ(ids_to_string(t.node_link_counts("cookies")), std::string("1,1"));
    CHECK_EQ(ids_to_string(t.node_link_counts("juice")), std::string("1,1"));
    CHECK(t.node_link_counts("eggs").empty());

    // Conditional pattern bases (pp. 1079-1080).
    CHECK_EQ(paths_to_string(t.conditional_pattern_base("juice")),
             std::string("(milk, bread, cookies: 1) (milk: 1)"));
    CHECK_EQ(paths_to_string(t.conditional_pattern_base("cookies")),
             std::string("(milk, bread: 1) (bread: 1)"));
    CHECK_EQ(paths_to_string(t.conditional_pattern_base("bread")), std::string("(milk: 1)"));
    CHECK(t.conditional_pattern_base("milk").empty());
    // Conditional FP-trees: juice -> single node milk:2, cookies -> bread:2, bread -> empty.
    const FPTree juice = t.conditional_fp_tree("juice");
    CHECK_EQ(juice.to_string(), std::string("NULL\n  milk:2\n"));
    CHECK(juice.is_single_path());
    CHECK_EQ(t.conditional_fp_tree("cookies").to_string(), std::string("NULL\n  bread:2\n"));
    CHECK(t.conditional_fp_tree("bread").empty());
    CHECK(t.conditional_fp_tree("milk").empty());

    // Algorithm 28.2 result (p. 1080): {milk:3}, {bread:2}, {cookies:2}, {juice:2},
    // {milk, juice:2}, {bread, cookies:2}; the same as Apriori.
    CHECK_EQ(to_string(t.fp_growth()), kFig281Frequent);
    Apriori a(kFig281, 0.5);
    a.run();
    CHECK_EQ(to_string(t.fp_growth()), to_string(a.frequent_itemsets()));

    // A single-path tree generates all combinations with the minimum node support.
    const std::vector<Itemset> chain = {{"x", "y", "z"}, {"x", "y"}, {"x", "y"}, {"x"}};
    FPTree c(chain, 1);
    CHECK(c.is_single_path());
    CHECK_EQ(to_string(c.fp_growth()),
             std::string("{x}:4 {x, y}:3 {x, y, z}:1 {x, z}:1 {y}:3 {y, z}:1 {z}:1"));
}

void test_miners_agree() {
    // FP-growth, partition and sampling must find exactly Apriori's frequent itemsets.
    for (std::uint32_t seed : {1u, 7u, 42u}) {
        const auto D = generated_transactions(40, seed);
        for (double mins : {0.2, 0.3, 0.45}) {
            Apriori a(D, mins);
            a.run();
            const std::string expected = to_string(a.frequent_itemsets());
            CHECK(a.frequent_itemsets().size() > 3);
            CHECK_EQ(to_string(FPTree(D, min_support_count(D.size(), mins)).fp_growth()), expected);
            PartitionAlgorithm p(D, mins, 3);
            CHECK_EQ(to_string(p.run()), expected);
            SamplingAlgorithm s(D, mins, mins * 0.8);
            CHECK_EQ(to_string(s.run({0, 5, 10, 15, 20, 25, 30, 35})), expected);
        }
    }
    CHECK_EQ(min_support_count(4, 0.5), std::size_t{2});
    CHECK_EQ(min_support_count(40, 0.3), std::size_t{12});
    CHECK_EQ(min_support_count(3, 0.5), std::size_t{2});
}

// Figure 28.6 (p. 1087): training data for the loanworthy example.
std::vector<DecisionTree::Record> fig286() {
    auto rec = [](const std::string& rid, const std::string& married, const std::string& salary,
                  const std::string& acct, const std::string& age, const std::string& loan) {
        return DecisionTree::Record{
            rid, {{"Married", married}, {"Salary", salary}, {"Acct_balance", acct}, {"Age", age}}, loan};
    };
    return {
        rec("1", "no", ">=50K", "<5K", ">=25", "yes"),
        rec("2", "yes", ">=50K", ">=5K", ">=25", "yes"),
        rec("3", "yes", "20K...50K", "<5K", "<25", "no"),
        rec("4", "no", "<20K", ">=5K", "<25", "no"),
        rec("5", "no", "<20K", "<5K", ">=25", "no"),
        rec("6", "yes", "20K...50K", ">=5K", ">=25", "yes"),
    };
}

const std::map<std::string, std::vector<std::string>> kDomains = {
    {"Married", {"yes", "no"}},
    {"Salary", {"<20K", "20K...50K", ">=50K"}},
    {"Acct_balance", {"<5K", ">=5K"}},
    {"Age", {"<25", ">=25"}},
};

void test_decision_tree() {
    const auto R = fig286();
    DecisionTree dt(kDomains);
    // I(3,3) = 1 (p. 1087).
    CHECK_NEAR(DecisionTree::I(std::vector<std::size_t>{3, 3}), 1.0, 1e-12);
    CHECK_NEAR(DecisionTree::I(std::vector<std::size_t>{2, 1}), 0.92, 0.005);
    CHECK_NEAR(DecisionTree::I(std::vector<std::size_t>{2, 0}), 0.0, 1e-12);
    dt.build(R, {"Married", "Salary", "Acct_balance", "Age"});
    CHECK_NEAR(dt.I(R), 1.0, 1e-12);
    // E and Gain of the four attributes (p. 1087).
    CHECK_NEAR(dt.E(R, "Married"), 0.92, 0.005);
    CHECK_NEAR(dt.Gain(R, "Married"), 0.08, 0.005);
    CHECK_NEAR(dt.E(R, "Salary"), 0.33, 0.005);
    CHECK_NEAR(dt.Gain(R, "Salary"), 0.67, 0.005);
    CHECK_NEAR(dt.E(R, "Acct_balance"), 0.92, 0.005);
    CHECK_NEAR(dt.Gain(R, "Acct_balance"), 0.08, 0.005);
    CHECK_NEAR(dt.E(R, "Age"), 0.54, 0.005);
    CHECK_NEAR(dt.Gain(R, "Age"), 0.46, 0.005);
    // Branch 20K...50K (RIDs 3 and 6): Gain(Married) = 0, Gain(Acct_balance) = Gain(Age) = 1.
    const std::vector<DecisionTree::Record> mid = {R[2], R[5]};
    CHECK_NEAR(dt.Gain(mid, "Married"), 0.0, 1e-12);
    CHECK_NEAR(dt.Gain(mid, "Acct_balance"), 1.0, 1e-12);
    CHECK_NEAR(dt.Gain(mid, "Age"), 1.0, 1e-12);

    // With the book's attribute order the Acct_balance/Age tie goes to the first listed.
    CHECK_EQ(dt.to_string(), std::string("Salary\n"
                                         "  <20K: no {4,5}\n"
                                         "  20K...50K: Acct_balance\n"
                                         "    <5K: no {3}\n"
                                         "    >=5K: yes {6}\n"
                                         "  >=50K: yes {1,2}\n"));

    // Figure 28.7 (p. 1088): the book chooses Age; listing Age before Acct_balance gives it.
    DecisionTree fig287(kDomains);
    fig287.build(R, {"Married", "Salary", "Age", "Acct_balance"});
    CHECK_EQ(fig287.to_string(), std::string("Salary\n"
                                             "  <20K: no {4,5}\n"
                                             "  20K...50K: Age\n"
                                             "    <25: no {3}\n"
                                             "    >=25: yes {6}\n"
                                             "  >=50K: yes {1,2}\n"));
    // Prediction for new records.
    CHECK_EQ(fig287.predict({{"Salary", "20K...50K"}, {"Age", ">=25"}}), std::string("yes"));
    CHECK_EQ(fig287.predict({{"Salary", "20K...50K"}, {"Age", "<25"}}), std::string("no"));
    CHECK_EQ(fig287.predict({{"Married", "yes"}, {"Salary", "<20K"}}), std::string("no"));
    CHECK_EQ(fig287.predict({{"Salary", ">=50K"}, {"Age", "<25"}}), std::string("yes"));
    // Unknown value: majority class at the root (3 yes, 3 no; tie -> first class "yes").
    CHECK_EQ(fig287.predict({{"Salary", "?"}}), std::string("yes"));
    // The training records are classified correctly.
    for (const auto& r : R) CHECK_EQ(fig287.predict(r.values), r.class_label);

    // Empty Sj: a leaf with the majority class of the records at the node.
    DecisionTree e({{"color", {"red", "green", "blue"}}});
    e.build({{"r1", {{"color", "red"}}, "yes"}, {"r2", {{"color", "red"}}, "yes"}, {"r3", {{"color", "green"}}, "no"}},
            {"color"});
    CHECK_EQ(e.to_string(), std::string("color\n  red: yes {r1,r2}\n  green: no {r3}\n  blue: yes {}\n"));
    CHECK_EQ(e.predict({{"color", "blue"}}), std::string("yes"));

    // Attributes exhausted: a leaf with the majority class.
    const std::vector<DecisionTree::Record> mixed = {
        {"a", {{"A", "x"}}, "yes"}, {"b", {{"A", "x"}}, "no"}, {"c", {{"A", "x"}}, "no"}};
    DecisionTree m1;
    m1.build(mixed, {"A"});
    CHECK_EQ(m1.to_string(), std::string("A\n  x: no {a,b,c}\n"));
    DecisionTree m0;
    m0.build(mixed, {});
    CHECK_EQ(m0.to_string(), std::string("no {a,b,c}\n"));
}

void test_kmeans() {
    // Figure 28.8 (p. 1089): (Age, Years_of_service) for RIDs 1..6; k = 2.
    const std::vector<KMeans::Point> D = {{30, 5}, {50, 25}, {50, 15}, {25, 5}, {30, 10}, {55, 25}};
    // Distances in the first iteration (pp. 1089-1090) to C1 = RID 3 and C2 = RID 6.
    CHECK_NEAR(KMeans::Distance(D[0], D[2]), 22.4, 0.05);
    CHECK_NEAR(KMeans::Distance(D[0], D[5]), 32.0, 0.05);
    CHECK_NEAR(KMeans::Distance(D[1], D[2]), 10.0, 1e-12);
    CHECK_NEAR(KMeans::Distance(D[1], D[5]), 5.0, 1e-12);
    // RID 4: the book prints 25.5 and 36.6; the Euclidean distances are 26.9 and 36.1
    // (RID 4 still joins C1).
    CHECK_NEAR(KMeans::Distance(D[3], D[2]), 26.9, 0.05);
    CHECK_NEAR(KMeans::Distance(D[3], D[5]), 36.1, 0.05);
    CHECK_NEAR(KMeans::Distance(D[4], D[2]), 20.6, 0.05);
    CHECK_NEAR(KMeans::Distance(D[4], D[5]), 29.2, 0.05);

    KMeans km(D, 2);
    km.run({2, 5});  // RID 3 for C1, RID 6 for C2
    const auto& it = km.iterations();
    CHECK_EQ(it.size(), std::size_t{3});
    if (it.size() == 3) {
        // Iteration 1: C1 = {1, 3, 4, 5}, C2 = {2, 6}; means (33.75, 8.75) and (52.5, 25).
        CHECK_EQ(ids_to_string(it[0].assignment), std::string("0,1,0,0,0,1"));
        CHECK_NEAR(it[0].means[0][0], 33.75, 1e-9);
        CHECK_NEAR(it[0].means[0][1], 8.75, 1e-9);
        CHECK_NEAR(it[0].means[1][0], 52.5, 1e-9);
        CHECK_NEAR(it[0].means[1][1], 25.0, 1e-9);
        // Iteration 2: C1 = {1, 4, 5}, C2 = {2, 3, 6}; means (28.3, 6.7) and (51.7, 21.7).
        CHECK_EQ(ids_to_string(it[1].assignment), std::string("0,1,1,0,0,1"));
        CHECK_NEAR(it[1].means[0][0], 28.3, 0.05);
        CHECK_NEAR(it[1].means[0][1], 6.7, 0.05);
        CHECK_NEAR(it[1].means[1][0], 51.7, 0.05);
        CHECK_NEAR(it[1].means[1][1], 21.7, 0.05);
        // Iteration 3: no record changes cluster; the algorithm terminates.
        CHECK_EQ(ids_to_string(it[2].assignment), ids_to_string(it[1].assignment));
    }
    const auto cl = km.clusters();
    CHECK_EQ(cl.size(), std::size_t{2});
    if (cl.size() == 2) {
        CHECK_EQ(ids_to_string(cl[0]), std::string("0,3,4"));  // RIDs 1, 4, 5
        CHECK_EQ(ids_to_string(cl[1]), std::string("1,2,5"));  // RIDs 2, 3, 6
    }
    CHECK_NEAR(km.means()[0][0], 85.0 / 3.0, 1e-9);
    CHECK_NEAR(km.means()[1][1], 65.0 / 3.0, 1e-9);
    // Squared-error criterion of the final clustering: 300/9 + 750/9.
    CHECK_NEAR(km.Error(), 350.0 / 3.0, 1e-9);

    // Random initial records: k distinct indices, reproducible for a seed.
    const auto r1 = KMeans::random_initial_records(6, 2, 123u);
    CHECK_EQ(r1.size(), std::size_t{2});
    if (r1.size() == 2) CHECK(r1[0] != r1[1] && r1[0] < 6 && r1[1] < 6);
    CHECK_EQ(ids_to_string(KMeans::random_initial_records(6, 2, 123u)), ids_to_string(r1));
    KMeans kr(D, 2);
    kr.run(r1);
    CHECK(kr.iterations().size() >= 1);
}

void test_sequential_patterns() {
    // p. 1091: {milk, bread, juice}, {bread, eggs}, {cookies, milk, coffee} from three visits.
    const SequentialPatterns::Sequence T = {
        {"milk", "bread", "juice"}, {"bread", "eggs"}, {"cookies", "milk", "coffee"}};
    CHECK(SequentialPatterns::is_subsequence({{"milk", "bread", "juice"}, {"bread", "eggs"}}, T));
    CHECK(SequentialPatterns::is_subsequence({{"bread", "eggs"}, {"cookies", "milk", "coffee"}}, T));
    CHECK(!SequentialPatterns::is_subsequence({{"bread", "eggs"}, {"milk", "bread", "juice"}}, T));
    const std::vector<SequentialPatterns::Sequence> U = {T, {{"milk"}, {"coffee"}}};
    CHECK_NEAR(SequentialPatterns::support({{"bread"}, {"milk"}}, U), 0.5, 1e-12);
    CHECK_NEAR(SequentialPatterns::support({{"milk"}, {"coffee"}}, U), 1.0, 1e-12);
}

}  // namespace

int main() {
    test_support_and_confidence();
    test_apriori_fig281();
    test_rule_generation();
    test_sampling();
    test_partition();
    test_fp_tree_fig282();
    test_miners_agree();
    test_decision_tree();
    test_kmeans();
    test_sequential_patterns();
    return testing::summary("data_mining");
}
