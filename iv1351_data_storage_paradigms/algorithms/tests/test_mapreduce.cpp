#include "../mapreduce.cpp"
#include "testing.cpp"

#include <map>
#include <set>
#include <string>
#include <vector>

using namespace dbbook::mapreduce;

namespace {

using WC = BookExamples::WordCountJob;
using Tuple = JoinStrategies::Tuple;
using Relation = JoinStrategies::Relation;

// Small fixed text in the spirit of the word count example (pp. 918-919).
const std::vector<WC::Input> kDocs = {
    {"d1", "the quick brown fox jumps over the lazy dog"},
    {"d2", "the dog barks and the fox runs"},
    {"d3", "a quick brown dog"},
};
const std::string kExpectedCounts =
    "a=1,and=1,barks=1,brown=2,dog=3,fox=2,jumps=1,lazy=1,over=1,quick=2,runs=1,the=4";

template <class Pairs>
std::string render(const Pairs& rows) {
    std::ostringstream os;
    bool first = true;
    for (const auto& kv : rows) {
        os << (first ? "" : ",") << kv.first << "=" << kv.second;
        first = false;
    }
    return os.str();
}

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : " ") + x;
    return s;
}

// Section 25.2.2 (pp. 918-919): word count, with and without combiner, R = 1..5 reducers.
void test_word_count() {
    for (std::size_t M = 1; M <= 3; ++M) {
        for (std::size_t R = 1; R <= 5; ++R) {
            for (int comb = 0; comb < 2; ++comb) {
                WC job = BookExamples::word_count(R, comb == 1);
                auto res = job.run(WC::make_input_splits(kDocs, M));
                CHECK_EQ(res.output_files.size(), R);
                CHECK_EQ(render(WC::merge_output_files(res.output_files)), kExpectedCounts);
                CHECK_EQ(res.counters.map_tasks, M);
                CHECK_EQ(res.counters.map_input_records, std::size_t{3});
                CHECK_EQ(res.counters.map_output_records, std::size_t{20});
                CHECK_EQ(res.counters.reduce_input_groups, std::size_t{12});
                CHECK_EQ(res.counters.reduce_output_records, std::size_t{12});
                // Each output file holds exactly its partition hash(key) mod R, sorted (p. 929).
                bool ok = true;
                for (std::size_t r = 0; r < R; ++r)
                    for (std::size_t j = 0; j < res.output_files[r].size(); ++j) {
                        const auto& kv = res.output_files[r][j];
                        if (WC::default_partition(kv.first, R) != r) ok = false;
                        if (j > 0 && !(res.output_files[r][j - 1].first < kv.first)) ok = false;
                    }
                CHECK(ok);
            }
        }
    }
    // Combiner (p. 929) reduces the rows shuffled: 20 rows -> distinct words per mapper.
    auto no_comb = BookExamples::word_count(2, false).run(WC::make_input_splits(kDocs, 3));
    auto comb3 = BookExamples::word_count(2, true).run(WC::make_input_splits(kDocs, 3));
    auto comb1 = BookExamples::word_count(2, true).run(WC::make_input_splits(kDocs, 1));
    CHECK_EQ(no_comb.counters.shuffled_records, std::size_t{20});
    CHECK_EQ(comb3.counters.combine_input_records, std::size_t{20});
    CHECK_EQ(comb3.counters.combine_output_records, std::size_t{18});  // 8 + 6 + 4
    CHECK_EQ(comb3.counters.shuffled_records, std::size_t{18});
    CHECK_EQ(comb1.counters.shuffled_records, std::size_t{12});

    // A pluggable Partitioner (p. 929): words by first letter, a..m -> 0, n..z -> 1.
    WC custom = BookExamples::word_count(2, false);
    custom.set_partitioner([](const std::string& k, std::size_t) -> std::size_t { return k[0] <= 'm' ? 0 : 1; });
    auto cres = custom.run(WC::make_input_splits(kDocs, 2));
    CHECK_EQ(render(cres.output_files[0]), std::string("a=1,and=1,barks=1,brown=2,dog=3,fox=2,jumps=1,lazy=1"));
    CHECK_EQ(render(cres.output_files[1]), std::string("over=1,quick=2,runs=1,the=4"));
    WC bad = BookExamples::word_count(2, false);
    bad.set_partitioner([](const std::string&, std::size_t R) { return R; });
    bool threw = false;
    try { bad.run(WC::make_input_splits(kDocs, 1)); } catch (const std::out_of_range&) { threw = true; }
    CHECK(threw);
}

// Fault tolerance (p. 928): re-execution gives the same output as a nonfaulting run.
void test_word_count_fault_tolerance() {
    const auto splits = WC::make_input_splits(kDocs, 3);

    WC j1 = BookExamples::word_count(3, true);
    j1.inject_map_task_failure(1).inject_reduce_task_failure(0, 2);
    auto r1 = j1.run(splits);
    CHECK_EQ(render(WC::merge_output_files(r1.output_files)), kExpectedCounts);
    CHECK_EQ(r1.counters.failed_task_attempts, std::size_t{3});
    CHECK_EQ(r1.counters.map_attempts, std::size_t{4});
    CHECK_EQ(r1.counters.reduce_attempts, std::size_t{5});
    CHECK_EQ(r1.counters.map_output_records, std::size_t{20});  // failed attempts not counted

    // TaskTracker failure: map tasks completed on tracker 1 (task 1 of 3) are re-run.
    WC j2 = BookExamples::word_count(2, false);
    j2.set_num_task_trackers(3).inject_task_tracker_failure(1);
    auto r2 = j2.run(splits);
    CHECK_EQ(render(WC::merge_output_files(r2.output_files)), kExpectedCounts);
    CHECK_EQ(r2.counters.rescheduled_map_tasks, std::size_t{1});
    CHECK_EQ(r2.counters.map_attempts, std::size_t{4});

    // Duplicate completions (speculative copies): all but the first are ignored.
    WC j3 = BookExamples::word_count(2, true);
    j3.set_speculative_execution(true);
    auto r3 = j3.run(splits);
    CHECK_EQ(render(WC::merge_output_files(r3.output_files)), kExpectedCounts);
    CHECK_EQ(r3.counters.duplicate_completions_ignored, std::size_t{5});  // 3 maps + 2 reduces

    // Same output files (not only the same merged result) as the nonfaulting run.
    auto clean = BookExamples::word_count(3, true).run(splits);
    bool same = true;
    for (std::size_t r = 0; r < 3; ++r) same = same && render(clean.output_files[r]) == render(r1.output_files[r]);
    CHECK(same);

    // A task that keeps failing makes the job fail.
    WC j4 = BookExamples::word_count(1, false);
    j4.inject_map_task_failure(0, 10);
    bool threw = false;
    try { j4.run(splits); } catch (const std::runtime_error&) { threw = true; }
    CHECK(threw);
}

// Inverted index, reverse Web-link graph, distributed grep (p. 920).
void test_other_book_examples() {
    auto ii = BookExamples::inverted_index(2).run(BookExamples::InvertedIndexJob::make_input_splits(kDocs, 2));
    std::map<std::string, std::string> idx;
    for (const auto& kv : BookExamples::InvertedIndexJob::merge_output_files(ii.output_files)) idx[kv.first] = join(kv.second);
    CHECK_EQ(idx.size(), std::size_t{12});
    CHECK_EQ(idx["dog"], std::string("d1 d2 d3"));
    CHECK_EQ(idx["the"], std::string("d1 d2"));  // twice in each document, listed once
    CHECK_EQ(idx["a"], std::string("d3"));

    const std::vector<BookExamples::ReverseLinkJob::Input> pages = {{"p1", "p2 p3"}, {"p2", "p3"}, {"p3", "p1 p2"}};
    auto rl = BookExamples::reverse_web_link_graph(3).run(BookExamples::ReverseLinkJob::make_input_splits(pages, 3));
    std::map<std::string, std::string> rev;
    for (const auto& kv : BookExamples::ReverseLinkJob::merge_output_files(rl.output_files)) rev[kv.first] = join(kv.second);
    CHECK_EQ(rev["p1"], std::string("p3"));
    CHECK_EQ(rev["p2"], std::string("p1 p3"));
    CHECK_EQ(rev["p3"], std::string("p1 p2"));

    const std::vector<BookExamples::GrepJob::Input> lines = {
        {1, "the quick brown fox"}, {2, "lazy dog"}, {3, "fox runs"}, {4, "no match"}, {5, "firefox"}};
    auto g = BookExamples::distributed_grep("fox").run(BookExamples::GrepJob::make_input_splits(lines, 2));
    CHECK_EQ(g.output_files.size(), std::size_t{2});  // map-only: one file per mapper
    CHECK_EQ(render(g.output_files[0]), std::string("1=the quick brown fox,3=fox runs"));
    CHECK_EQ(render(g.output_files[1]), std::string("5=firefox"));
    CHECK_EQ(g.counters.shuffled_records, std::size_t{0});
    CHECK_EQ(g.counters.reduce_attempts, std::size_t{0});
}

// Pig Latin / SQL GROUP BY example (p. 932).
void test_group_by_average_pagerank() {
    using J = BookExamples::PageRankJob;
    const std::vector<J::Input> urls = {
        {"u1", {"news", 0.5}},   {"u2", {"news", 0.3}}, {"u3", {"news", 0.1}},
        {"u4", {"sports", 0.9}}, {"u5", {"sports", 0.25}}, {"u6", {"tech", 0.8}},
    };
    for (int comb = 0; comb < 2; ++comb) {
        auto res = BookExamples::group_by_average_pagerank(0.2, 1, 2, comb == 1).run(J::make_input_splits(urls, 3));
        auto out = J::merge_output_files(res.output_files);
        CHECK_EQ(out.size(), std::size_t{2});  // tech has COUNT(*) = 1, not > 1
        CHECK_EQ(out[0].first, std::string("news"));
        CHECK_NEAR(out[0].second, 0.4, 1e-12);   // u3 filtered by WHERE pagerank > 0.2
        CHECK_EQ(out[1].first, std::string("sports"));
        CHECK_NEAR(out[1].second, 0.575, 1e-12);
    }
}

// ---- joins (Section 25.4.2, pp. 930-931) ------------------------------------------------

Relation make_R(std::size_t n, std::size_t mod) {  // R(A, B)
    Relation r{"R", {}};
    for (std::size_t i = 0; i < n; ++i) r.rows.push_back({"a" + std::to_string(i), std::to_string(i % mod)});
    return r;
}
Relation make_S(std::size_t n, std::size_t mod) {  // S(B, C)
    Relation s{"S", {}};
    for (std::size_t j = 0; j < n; ++j) s.rows.push_back({std::to_string(j % mod), "c" + std::to_string(j)});
    return s;
}

void test_sort_merge_join() {
    const Relation R = make_R(30, 7), S = make_S(12, 9);
    const std::string expect = JoinStrategies::canonical(JoinStrategies::nested_loop_join(R, 1, S, 0));
    CHECK(!expect.empty());
    for (std::size_t red = 1; red <= 4; ++red)
        CHECK_EQ(JoinStrategies::canonical(JoinStrategies::sort_merge_join(R, 1, S, 0, red, 2)), expect);
    // R the smaller table (gets tag 0).
    const Relation R2 = make_R(5, 4);
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::sort_merge_join(R2, 1, S, 0, 3, 2)),
             JoinStrategies::canonical(JoinStrategies::nested_loop_join(R2, 1, S, 0)));
    // String join keys.
    Relation P{"P", {{"x", "red"}, {"y", "blue"}, {"z", "red"}}};
    Relation Q{"Q", {{"red", "1"}, {"green", "2"}, {"red", "3"}}};
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::sort_merge_join(P, 1, Q, 0, 2, 1)),
             std::string("x|red|red|1\nx|red|red|3\nz|red|red|1\nz|red|red|3\n"));
    // The cost is dominated by the shuffle: every row of both tables is shuffled.
    JobCounters c;
    JoinStrategies::sort_merge_join(R, 1, S, 0, 3, 2, &c);
    CHECK_EQ(c.shuffled_records, std::size_t{42});
}

void test_map_side_hash_join() {
    const Relation R = make_R(30, 7), S = make_S(12, 9);
    const std::string expect = JoinStrategies::canonical(JoinStrategies::nested_loop_join(R, 1, S, 0));
    JobCounters c;
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::map_side_hash_join(R, 1, S, 0, 12, 4, &c)), expect);
    CHECK_EQ(c.map_input_records, std::size_t{30});  // only the large table is read by mappers
    CHECK_EQ(c.shuffled_records, std::size_t{0});
    const Relation R2 = make_R(5, 4);
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::map_side_hash_join(R2, 1, S, 0, 5)),
             JoinStrategies::canonical(JoinStrategies::nested_loop_join(R2, 1, S, 0)));
    bool threw = false;
    try { JoinStrategies::map_side_hash_join(R, 1, S, 0, 11); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);  // small table does not fit in memory
}

void test_partition_join() {
    // Book example (p. 931): A in 2 partitions, B in 4: 1 -> {1, 3}, 2 -> {2, 4} (1-based).
    auto pairs = JoinStrategies::partition_join_pairs(2, 4);
    CHECK_EQ(pairs.size(), std::size_t{2});
    CHECK_EQ(pairs[0].size(), std::size_t{2});
    CHECK_EQ(pairs[0][0], std::size_t{0});
    CHECK_EQ(pairs[0][1], std::size_t{2});
    CHECK_EQ(pairs[1][0], std::size_t{1});
    CHECK_EQ(pairs[1][1], std::size_t{3});
    auto rev = JoinStrategies::partition_join_pairs(4, 2);
    CHECK_EQ(rev[3].size(), std::size_t{1});
    CHECK_EQ(rev[3][0], std::size_t{1});

    const Relation R = make_R(30, 7), S = make_S(12, 9);
    const std::string expect = JoinStrategies::canonical(JoinStrategies::nested_loop_join(R, 1, S, 0));
    // File i holds rows with (value B) mod p = i (p. 930).
    auto R2 = JoinStrategies::partition_relation(R, 1, 2);
    auto R4 = JoinStrategies::partition_relation(R, 1, 4);
    auto S2 = JoinStrategies::partition_relation(S, 0, 2);
    auto S4 = JoinStrategies::partition_relation(S, 0, 4);
    auto S3 = JoinStrategies::partition_relation(S, 0, 3);
    auto R3 = JoinStrategies::partition_relation(R, 1, 3);
    bool ok = true;
    for (const auto& t : R4[3].rows) ok = ok && std::stoul(t[1]) % 4 == 3;
    CHECK(ok);
    CHECK(JoinStrategies::is_partitioned_on(R4, 1));
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::partition_join(R2, 1, S4, 0)), expect);
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::partition_join(R4, 1, S2, 0)), expect);
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::partition_join(R3, 1, S3, 0)), expect);
    JobCounters c;
    JoinStrategies::partition_join(R2, 1, S4, 0, &c);
    CHECK_EQ(c.map_tasks, std::size_t{4});  // one mapper per file of the finer side, no shuffle
    CHECK_EQ(c.shuffled_records, std::size_t{0});

    bool threw = false;
    try { JoinStrategies::partition_join(R2, 1, S3, 0); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);  // 2 and 3: neither is a multiple of the other
    auto broken = R2;
    broken[0].rows.push_back({"bad", "1"});  // 1 mod 2 = 1, wrong file
    threw = false;
    try { JoinStrategies::partition_join(broken, 1, S4, 0); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

void test_bucket_join() {
    const Relation R = make_R(30, 7), S = make_S(12, 9);
    const std::string expect = JoinStrategies::canonical(JoinStrategies::nested_loop_join(R, 1, S, 0));
    auto S4 = JoinStrategies::partition_relation(S, 0, 4);
    std::size_t biggest = 0;
    for (const auto& b : S4) biggest = std::max(biggest, b.rows.size());
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::bucket_join(R, 1, S4, 0, biggest, 3)), expect);
    // String keys bucketed by FNV-1a.
    Relation P{"P", {{"x", "red"}, {"y", "blue"}, {"z", "red"}, {"w", "green"}}};
    Relation Q{"Q", {{"red", "1"}, {"green", "2"}, {"red", "3"}, {"pink", "4"}}};
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::bucket_join(P, 1, JoinStrategies::partition_relation(Q, 0, 3), 0, 4)),
             JoinStrategies::canonical(JoinStrategies::nested_loop_join(P, 1, Q, 0)));
    bool threw = false;
    try { JoinStrategies::bucket_join(R, 1, S4, 0, biggest - 1); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
    threw = false;
    std::vector<Relation> unpartitioned = {S};
    unpartitioned.push_back(Relation{"S_1", {}});
    try { JoinStrategies::bucket_join(R, 1, unpartitioned, 0, 100); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

void test_n_way_map_side_join() {
    // R(A, B, C, D) fact table, S(B, E) and T(C, F) dimension tables (p. 931).
    Relation R{"R", {}};
    for (int i = 0; i < 20; ++i)
        R.rows.push_back({"a" + std::to_string(i), std::to_string(i % 5), std::to_string(i % 3), "d" + std::to_string(i)});
    Relation S{"S", {{"0", "e0"}, {"1", "e1"}, {"2", "e2"}, {"3", "e3"}}};  // no B = 4
    Relation T{"T", {{"0", "f0"}, {"1", "f1"}, {"2", "f2"}, {"2", "f2bis"}}};
    std::vector<JoinStrategies::DimensionSpec> dims = {{S, 1, 0}, {T, 2, 0}};
    const auto naive = JoinStrategies::nested_loop_multiway_join(R, dims);
    CHECK(!naive.empty());
    JobCounters c;
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::n_way_map_side_join(R, dims, 8, 3, &c)),
             JoinStrategies::canonical(naive));
    CHECK_EQ(c.map_tasks, std::size_t{3});  // one MR job, map-only
    CHECK_EQ(c.shuffled_records, std::size_t{0});
    bool threw = false;
    try { JoinStrategies::n_way_map_side_join(R, dims, 7); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

void test_simple_n_way_join() {
    // R(A, B) large, S(B, C) and T(B, D) small, all joined on B (p. 931).
    const Relation R = make_R(40, 6);
    Relation S{"S", {{"0", "c0"}, {"1", "c1"}, {"1", "c1b"}, {"2", "c2"}, {"5", "c5"}}};
    Relation T{"T", {{"1", "d1"}, {"2", "d2"}, {"2", "d2b"}, {"3", "d3"}, {"5", "d5"}}};
    std::vector<JoinStrategies::JoinInput> small = {{S, 0}, {T, 0}};
    std::vector<JoinStrategies::DimensionSpec> spec = {{S, 1, 0}, {T, 1, 0}};
    const std::string expect = JoinStrategies::canonical(JoinStrategies::nested_loop_multiway_join(R, spec));
    CHECK(!expect.empty());
    for (std::size_t red = 1; red <= 3; ++red)
        CHECK_EQ(JoinStrategies::canonical(JoinStrategies::simple_n_way_join(R, 1, small, 3, red, 2)), expect);
    // Two-way case equals the sort-merge join.
    std::vector<JoinStrategies::JoinInput> only_s = {{S, 0}};
    CHECK_EQ(JoinStrategies::canonical(JoinStrategies::simple_n_way_join(R, 1, only_s, 2)),
             JoinStrategies::canonical(JoinStrategies::nested_loop_join(R, 1, S, 0)));
    // Key 2 has 1 S row + 2 T rows = 3 cached rows: memory of 2 rows is not enough.
    bool threw = false;
    try { JoinStrategies::simple_n_way_join(R, 1, small, 2); } catch (const std::length_error&) { threw = true; }
    CHECK(threw);
}

// ---- HDFS (Section 25.3, pp. 921-925) ---------------------------------------------------

constexpr std::uint64_t MB = 1024ULL * 1024;

HdfsCluster make_cluster() {
    HdfsCluster h(64 * MB, 3);
    h.add_data_node("n1", "r1");
    h.add_data_node("n2", "r1");
    h.add_data_node("n3", "r1");
    h.add_data_node("n4", "r2");
    h.add_data_node("n5", "r2");
    h.add_data_node("n6", "r2");
    h.add_data_node("n7", "r3");
    h.add_data_node("n8", "r3");
    return h;
}

// 1st replica on the writer's node, 2nd on another rack, 3rd on the 2nd's rack.
bool satisfies_policy(const HdfsCluster& h, const std::vector<std::string>& reps, const std::string& writer) {
    if (reps.size() != 3) return false;
    std::set<std::string> distinct(reps.begin(), reps.end());
    if (distinct.size() != 3) return false;
    if (h.distance(writer, writer) == 0 && reps[0] != writer) return false;
    return h.rack_of(reps[1]) != h.rack_of(reps[0]) && h.rack_of(reps[2]) == h.rack_of(reps[1]);
}

void test_hdfs_blocks() {
    auto b = HdfsCluster::split_into_blocks(200 * MB, 64 * MB);
    CHECK_EQ(b.size(), std::size_t{4});
    CHECK_EQ(b[3], 8 * MB);
    CHECK_EQ(HdfsCluster::block_count(200 * MB, 64 * MB), std::uint64_t{4});
    CHECK_EQ(HdfsCluster::block_count(128 * MB, 64 * MB), std::uint64_t{2});
    CHECK_EQ(HdfsCluster::block_count(1, 64 * MB), std::uint64_t{1});
    CHECK_EQ(HdfsCluster::block_count(0, 64 * MB), std::uint64_t{0});
    CHECK_EQ(HdfsCluster::split_into_blocks(0, 64 * MB).size(), std::size_t{0});
    CHECK_EQ(HdfsCluster::split_into_blocks(1000, 128).size(), std::size_t{8});
    // p. 925: 100 million files and 200 million blocks need more than 60 GB of RAM.
    CHECK_EQ(HdfsCluster::name_node_memory_bytes(100000000ULL, 200000000ULL), std::uint64_t{60000000000ULL});
}

void test_hdfs_placement_and_reads() {
    HdfsCluster h = make_cluster();
    CHECK_EQ(h.distance("n1", "n1"), 0);
    CHECK_EQ(h.distance("n1", "n2"), 2);
    CHECK_EQ(h.distance("n1", "n4"), 4);

    h.create("/data/f", 200 * MB, "n1");
    CHECK_EQ(h.file_blocks("/data/f").size(), std::size_t{4});
    CHECK_EQ(h.file_size("/data/f"), 200 * MB);
    bool ok = true;
    for (auto id : h.file_blocks("/data/f")) ok = ok && satisfies_policy(h, h.replica_locations(id), "n1");
    CHECK(ok);

    // More files from different writers, including a client outside the cluster.
    h.create("/data/g", 300 * MB, "n5");
    h.create("/data/k", 130 * MB, "client-x");
    ok = true;
    for (auto id : h.file_blocks("/data/g")) ok = ok && satisfies_policy(h, h.replica_locations(id), "n5");
    for (auto id : h.file_blocks("/data/k")) ok = ok && satisfies_policy(h, h.replica_locations(id), "client-x");
    CHECK(ok);

    // Reads: block offsets, hosts in ascending distance from the client (p. 924).
    auto locs = h.get_block_locations("/data/f", "n5");
    CHECK_EQ(locs.size(), std::size_t{4});
    CHECK_EQ(locs[2].offset, 128 * MB);
    CHECK_EQ(locs[3].length, 8 * MB);
    ok = true;
    for (const auto& l : locs)
        for (std::size_t i = 1; i < l.hosts.size(); ++i)
            ok = ok && h.distance("n5", l.hosts[i - 1]) <= h.distance("n5", l.hosts[i]);
    CHECK(ok);
    auto local = h.get_block_locations("/data/f", "n1");
    CHECK_EQ(local[0].hosts[0], std::string("n1"));  // a local read first

    // NameNode restart: block locations rebuilt from block reports (p. 923).
    std::vector<std::vector<std::string>> before;
    for (auto id : h.file_blocks("/data/g")) before.push_back(h.replica_locations(id));
    h.restart_name_node();
    ok = true;
    std::size_t i = 0;
    for (auto id : h.file_blocks("/data/g")) {
        auto now = h.replica_locations(id);
        auto was = before[i++];
        std::sort(now.begin(), now.end());
        std::sort(was.begin(), was.end());
        ok = ok && now == was;
    }
    CHECK(ok);

    // Single rack and replication larger than the cluster.
    HdfsCluster small(64 * MB, 3);
    small.add_data_node("x1", "r");
    small.add_data_node("x2", "r");
    small.add_data_node("x3", "r");
    CHECK_EQ(small.choose_targets("x2", 3).size(), std::size_t{3});
    const std::string first_target = small.choose_targets("x2", 3)[0];
    CHECK_EQ(first_target, std::string("x2"));
    CHECK_EQ(small.choose_targets("x2", 5).size(), std::size_t{3});
}

void test_hdfs_replica_management() {
    HdfsCluster h = make_cluster();
    h.create("/a", 640 * MB, "n1");  // 10 blocks
    h.create("/b", 320 * MB, "n6");  // 5 blocks
    std::vector<std::uint64_t> all = h.file_blocks("/a");
    for (auto id : h.file_blocks("/b")) all.push_back(id);

    const std::size_t on_n4 = h.blocks_on("n4");
    CHECK(on_n4 > 0);
    h.fail_data_node("n4");
    CHECK_EQ(h.replication_queue().size(), on_n4);
    CHECK_EQ(h.process_replication_queue(), on_n4);
    CHECK_EQ(h.replication_queue().size(), std::size_t{0});
    bool ok = true;
    for (auto id : all) {
        auto reps = h.replica_locations(id);
        std::set<std::string> racks;
        for (const auto& r : reps) racks.insert(h.rack_of(r));
        ok = ok && reps.size() == 3 && racks.size() >= 2 &&
             std::find(reps.begin(), reps.end(), "n4") == reps.end();
    }
    CHECK(ok);

    // n4 returns: its stale copies make blocks over-replicated; extra replicas are removed.
    CHECK_EQ(h.recover_data_node("n4"), on_n4);
    ok = true;
    for (auto id : all) ok = ok && h.live_replicas(id) == 3;
    CHECK(ok);

    // Append-only files (p. 924): fill the last block, then add blocks.
    HdfsCluster g = make_cluster();
    g.create("/log", 100 * MB, "n2");
    CHECK_EQ(g.file_blocks("/log").size(), std::size_t{2});
    g.append("/log", 50 * MB);
    auto blocks = g.file_blocks("/log");
    CHECK_EQ(blocks.size(), std::size_t{3});
    CHECK_EQ(g.block_length(blocks[0]), 64 * MB);
    CHECK_EQ(g.block_length(blocks[1]), 64 * MB);
    CHECK_EQ(g.block_length(blocks[2]), 22 * MB);
    CHECK_EQ(g.file_size("/log"), 150 * MB);
    g.restart_name_node();  // appended block reported with its new generation stamp
    CHECK_EQ(g.live_replicas(blocks[1]), std::size_t{3});
}

}  // namespace

int main() {
    test_word_count();
    test_word_count_fault_tolerance();
    test_other_book_examples();
    test_group_by_average_pagerank();
    test_sort_merge_join();
    test_map_side_hash_join();
    test_partition_join();
    test_bucket_join();
    test_n_way_map_side_join();
    test_simple_n_way_join();
    test_hdfs_blocks();
    test_hdfs_placement_and_reads();
    test_hdfs_replica_management();
    return testing::summary("mapreduce");
}
