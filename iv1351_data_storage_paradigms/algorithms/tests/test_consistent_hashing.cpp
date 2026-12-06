#include "../consistent_hashing.cpp"
#include "testing.cpp"

#include <map>
#include <string>
#include <vector>

using dbbook::consistent::ConsistentHashRing;
using dbbook::consistent::HashSharding;
using dbbook::consistent::RangeSharding;
using dbbook::consistent::fnv1a;

namespace {

using Hash = ConsistentHashRing::Hash;

// Figure 24.2(a) (p. 898) on a ring with n = 8 (Hmax = 255). Clockwise order of the node
// positions: A, C, B, C, A, B, C -- two instances each of A and B, three of C (bigger
// capacity). The exact positions are not given by the book; these are chosen so every
// node has at least two ranges.
//   range 1 (node A): (250, 40] and (160, 200]          = 46 + 40 = 86 hash values
//   range 2 (node B): (80, 120] and (200, 230]          = 40 + 30 = 70
//   range 3 (node C): (40, 80], (120, 160], (230, 250]  = 40 + 40 + 20 = 100
ConsistentHashRing figure_24_2a(std::size_t replicas = 1) {
    ConsistentHashRing ring(8, replicas);
    ring.add_node_at("A", {40, 200});
    ring.add_node_at("B", {120, 230});
    ring.add_node_at("C", {80, 160, 250});
    return ring;
}

// Figure 24.2(b) (p. 898): node D placed at two positions, one inside range 2 of B and one
// inside range 3 of C. Range 4 = (80, 100] (taken from B) and (120, 140] (taken from C).
const std::vector<Hash> kD = {100, 140};

bool in_range4(Hash x) { return (x > 80 && x <= 100) || (x > 120 && x <= 140); }

std::vector<std::string> make_keys(std::size_t n) {
    std::vector<std::string> keys;
    for (std::size_t i = 0; i < n; ++i) keys.push_back("user:" + std::to_string(i));
    return keys;
}

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ",") + x;
    return s;
}

void test_fnv1a() {
    // Published FNV-1a 64-bit test vectors.
    CHECK_EQ(fnv1a(""), std::uint64_t{14695981039346656037ULL});
    CHECK_EQ(fnv1a("a"), std::uint64_t{0xaf63dc4c8601ec8cULL});
}

// Section 24.4.2 (p. 898): item stored at the node following h(k) clockwise.
void test_figure_24_2a_placement() {
    ConsistentHashRing ring = figure_24_2a();
    CHECK_EQ(ring.h_max(), Hash{255});
    // Range 1 -> A, range 2 -> B, range 3 -> C (Figure 24.2(a)).
    CHECK_EQ(ring.node_for_hash(0), std::string("A"));      // wraps from C@250 to A@40
    CHECK_EQ(ring.node_for_hash(40), std::string("A"));     // exactly on A's position
    CHECK_EQ(ring.node_for_hash(41), std::string("C"));
    CHECK_EQ(ring.node_for_hash(100), std::string("B"));
    CHECK_EQ(ring.node_for_hash(150), std::string("C"));
    CHECK_EQ(ring.node_for_hash(180), std::string("A"));
    CHECK_EQ(ring.node_for_hash(215), std::string("B"));
    CHECK_EQ(ring.node_for_hash(240), std::string("C"));
    CHECK_EQ(ring.node_for_hash(251), std::string("A"));
    CHECK_EQ(ring.node_for_hash(255), std::string("A"));

    std::map<std::string, std::size_t> owned;
    for (Hash x = 0; x <= 255; ++x) ++owned[ring.node_for_hash(x)];
    CHECK_EQ(owned["A"], std::size_t{86});
    CHECK_EQ(owned["B"], std::size_t{70});
    CHECK_EQ(owned["C"], std::size_t{100});
    // C has three positions and the largest share (higher capacity, p. 899).
    CHECK_NEAR(ring.ownership_fraction("A"), 86.0 / 256, 1e-12);
    CHECK_NEAR(ring.ownership_fraction("B"), 70.0 / 256, 1e-12);
    CHECK_NEAR(ring.ownership_fraction("C"), 100.0 / 256, 1e-12);
    CHECK_EQ(ring.ranges_of("C").size(), std::size_t{3});
    const std::pair<Hash, Hash> arc_a = ring.ranges_of("A").front();
    CHECK_EQ(arc_a.first, Hash{250});  // wrapping arc (250, 40]
    CHECK_EQ(arc_a.second, Hash{40});

    // Keys: placement agrees with h(k).
    for (const auto& k : make_keys(200)) CHECK_EQ(ring.node_for(k), ring.node_for_hash(ring.h(k)));
}

// Figure 24.2(b) (p. 899): adding D moves only the hash values in range 4, from B and C.
void test_figure_24_2b_add_node_hash_values() {
    ConsistentHashRing before = figure_24_2a();
    ConsistentHashRing after = figure_24_2a();
    after.add_node_at("D", kD);
    std::size_t moved = 0, from_b = 0, from_c = 0, outside_range4 = 0;
    for (Hash x = 0; x <= 255; ++x) {
        std::string o = before.node_for_hash(x), n = after.node_for_hash(x);
        if (o == n) continue;
        ++moved;
        if (o == "B") ++from_b;
        if (o == "C") ++from_c;
        if (n != "D" || !in_range4(x)) ++outside_range4;
    }
    CHECK_EQ(moved, std::size_t{40});
    CHECK_EQ(from_b, std::size_t{20});   // range 2 reduced
    CHECK_EQ(from_c, std::size_t{20});   // range 3 reduced
    CHECK_EQ(outside_range4, std::size_t{0});
    CHECK_NEAR(after.ownership_fraction("A"), 86.0 / 256, 1e-12);  // A untouched
    CHECK_NEAR(after.ownership_fraction("D"), 40.0 / 256, 1e-12);
}

// Stored keys: consistent hashing moves only range-4 keys; h(K) mod N moves most keys.
void test_add_node_moves_only_one_range_vs_mod_n() {
    const std::vector<std::string> keys = make_keys(2000);
    ConsistentHashRing ring = figure_24_2a();
    for (const auto& k : keys) ring.put(k, "v" + k);
    std::map<std::string, std::string> owner_before;
    for (const auto& k : keys) owner_before[k] = ring.node_for(k);

    std::size_t expected = 0;
    for (const auto& k : keys)
        if (in_range4(ring.h(k))) ++expected;

    ConsistentHashRing::MigrationStats st = ring.add_node_at("D", kD);
    CHECK_EQ(st.keys_reassigned, expected);
    CHECK_EQ(st.replicas_copied, expected);
    CHECK_EQ(st.replicas_dropped, expected);
    CHECK_EQ(st.moved_from.count("A"), std::size_t{0});
    CHECK_EQ(st.moved_from["B"] + st.moved_from["C"], expected);
    CHECK_EQ(st.moved_to["D"], expected);
    CHECK_EQ(ring.item_count_on("D"), expected);
    std::size_t wrong = 0;
    for (const auto& k : keys) {
        bool moved = owner_before[k] != ring.node_for(k);
        if (moved != in_range4(ring.h(k))) ++wrong;
        if (ring.get(k).value_or("") != "v" + k) ++wrong;
    }
    CHECK_EQ(wrong, std::size_t{0});

    // Naive scheme: shard = h(K) mod N, N = 3 -> 4.
    HashSharding hs(3);
    std::map<std::string, std::size_t> shard_before;
    for (const auto& k : keys) shard_before[k] = hs.shard_for(k);
    hs.add_shard();
    CHECK_EQ(hs.shards(), std::size_t{4});
    std::size_t mod_moved = 0;
    for (const auto& k : keys)
        if (shard_before[k] != hs.shard_for(k)) ++mod_moved;
    CHECK(expected > 0);
    CHECK(expected < mod_moved);
    CHECK(mod_moved > keys.size() * 6 / 10);   // about 3/4 of the keys move
    CHECK(expected < keys.size() * 3 / 10);    // about 40/256 of the keys move
}

// Replicas on successive distinct nodes clockwise (p. 899).
void test_replication() {
    ConsistentHashRing ring = figure_24_2a(3);
    CHECK_EQ(join(ring.successors_for_hash(0, 3)), std::string("A,C,B"));
    CHECK_EQ(join(ring.successors_for_hash(245, 3)), std::string("C,A,B"));  // skips C@80
    CHECK_EQ(join(ring.successors_for_hash(100, 2)), std::string("B,C"));
    CHECK_EQ(ring.successors_for_hash(0, 10).size(), std::size_t{3});         // only 3 nodes

    ConsistentHashRing r2 = figure_24_2a(2);
    const std::vector<std::string> keys = make_keys(500);
    for (const auto& k : keys) r2.put(k, k);
    std::size_t total = r2.item_count_on("A") + r2.item_count_on("B") + r2.item_count_on("C");
    CHECK_EQ(total, std::size_t{1000});
    std::size_t bad = 0;
    for (const auto& k : keys) {
        std::vector<std::string> pl = r2.preference_list(k);
        if (pl.size() != 2 || pl[0] == pl[1] || pl[0] != r2.node_for(k)) ++bad;
        if (r2.nodes_holding(k).size() != 2) ++bad;
    }
    CHECK_EQ(bad, std::size_t{0});

    // s.get / s.delete (p. 897).
    CHECK_EQ(r2.get("user:7").value_or(""), std::string("user:7"));
    CHECK(r2.delete_item("user:7"));
    CHECK(!r2.get("user:7").has_value());
    CHECK(!r2.delete_item("user:7"));
}

// Node failure: the following nodes take over (p. 899); replicas prevent data loss.
void test_node_failure() {
    ConsistentHashRing ring = figure_24_2a();
    ring.remove_node("B");
    CHECK_EQ(ring.node_for_hash(100), std::string("C"));  // B@120 gone, next is C@160
    CHECK_EQ(ring.node_for_hash(210), std::string("C"));  // B@230 gone, next is C@250
    CHECK_EQ(ring.node_for_hash(0), std::string("A"));

    const std::vector<std::string> keys = make_keys(600);
    ConsistentHashRing r1 = figure_24_2a(1);
    ConsistentHashRing r2 = figure_24_2a(2);
    for (const auto& k : keys) { r1.put(k, k); r2.put(k, k); }
    std::size_t on_b = r1.item_count_on("B");

    ConsistentHashRing::MigrationStats s1 = r1.fail_node("B");
    CHECK_EQ(s1.keys_lost, on_b);  // a single copy: B's items are lost

    ConsistentHashRing::MigrationStats s2 = r2.fail_node("B");
    CHECK_EQ(s2.keys_lost, std::size_t{0});
    std::size_t bad = 0;
    for (const auto& k : keys) {
        if (r2.get(k).value_or("") != k) ++bad;
        if (r2.nodes_holding(k).size() != 2) ++bad;
    }
    CHECK_EQ(bad, std::size_t{0});
    CHECK_EQ(r2.item_count_on("B"), std::size_t{0});

    // Graceful removal keeps everything even with one copy.
    ConsistentHashRing r3 = figure_24_2a(1);
    for (const auto& k : keys) r3.put(k, k);
    ConsistentHashRing::MigrationStats s3 = r3.remove_node("C");
    CHECK_EQ(s3.keys_lost, std::size_t{0});
    CHECK_EQ(r3.item_count_on("A") + r3.item_count_on("B"), keys.size());
}

// Pseudorandom positions; more positions for higher capacity (pp. 897-899).
void test_pseudorandom_positions_and_capacity() {
    ConsistentHashRing ring(32, 1);
    ring.add_node("A", 100);
    ring.add_node("B", 100);
    ring.add_node("C", 300);  // three times the capacity
    CHECK_EQ(ring.positions_of("C").size(), std::size_t{300});
    CHECK_NEAR(ring.ownership_fraction("A") + ring.ownership_fraction("B") + ring.ownership_fraction("C"),
               1.0, 1e-9);
    std::map<std::string, std::size_t> cnt;
    for (const auto& k : make_keys(10000)) ++cnt[ring.node_for(k)];
    CHECK(cnt["C"] > cnt["A"]);
    CHECK(cnt["C"] > cnt["B"]);
    CHECK(cnt["A"] > 1000 && cnt["A"] < 3500);  // ideal 2000
    CHECK(cnt["C"] > 4000 && cnt["C"] < 7000);  // ideal 6000

    // Deterministic placement.
    ConsistentHashRing again(32, 1);
    again.add_node("A", 100);
    const Hash first_again = again.positions_of("A").front();
    const Hash first_ring = ring.positions_of("A").front();
    CHECK_EQ(first_again, first_ring);
}

// Section 24.1.2 (p. 886) and Section 24.3.3 (p. 895): hash and range sharding, query router.
void test_sharding() {
    HashSharding hs(4);
    bool ok = true;
    for (const auto& k : make_keys(100)) ok = ok && hs.shard_for(k) < 4;
    CHECK(ok);
    CHECK_EQ(hs.route_range_query().size(), std::size_t{4});  // must go to every shard

    // MongoDB example (p. 895): 1..10,000,000 into ten ranges of 1,000,000.
    auto rs = RangeSharding<long long>::make_equal_ranges(1, 10000000, 10);
    CHECK_EQ(rs.shards(), std::size_t{10});
    CHECK_EQ(rs.range(0).k_min, 1LL);
    CHECK_EQ(rs.range(0).k_max, 1000000LL);
    CHECK_EQ(rs.range(1).k_min, 1000001LL);
    CHECK_EQ(rs.range(9).k_min, 9000001LL);
    CHECK_EQ(rs.range(9).k_max, 10000000LL);
    CHECK_EQ(rs.shard_for(1), std::size_t{0});
    CHECK_EQ(rs.shard_for(1000000), std::size_t{0});
    CHECK_EQ(rs.shard_for(1000001), std::size_t{1});
    CHECK_EQ(rs.shard_for(10000000), std::size_t{9});
    // Range query 200..400 goes to a single node (p. 895).
    CHECK_EQ(rs.route_range_query(200, 400).size(), std::size_t{1});
    CHECK_EQ(rs.route_range_query(999999, 2000001).size(), std::size_t{3});
    bool threw = false;
    try { rs.shard_for(0); } catch (const std::out_of_range&) { threw = true; }
    CHECK(threw);

    // Hbase regions over lexicographically ordered row keys (p. 903).
    RangeSharding<std::string> regions;
    regions.add_range("n", "zzzz", "rs3");
    regions.add_range("a", "fzzz", "rs1");
    regions.add_range("g", "mzzz", "rs2");
    CHECK_EQ(regions.range(regions.shard_for("carol")).node, std::string("rs1"));
    CHECK_EQ(regions.range(regions.shard_for("henry")).node, std::string("rs2"));
    CHECK_EQ(regions.range(regions.shard_for("nina")).node, std::string("rs3"));
    CHECK_EQ(regions.route_range_query("f", "h").size(), std::size_t{2});
    threw = false;
    try { regions.add_range("m", "o", "bad"); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

}  // namespace

int main() {
    test_fnv1a();
    test_figure_24_2a_placement();
    test_figure_24_2b_add_node_hash_values();
    test_add_node_moves_only_one_range_vs_mod_n();
    test_replication();
    test_node_failure();
    test_pseudorandom_positions_and_capacity();
    test_sharding();
    return testing::summary("consistent_hashing");
}
