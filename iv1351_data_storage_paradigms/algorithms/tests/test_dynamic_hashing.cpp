#include "../dynamic_hashing.cpp"
#include "testing.cpp"

using dbbook::dynamic_hash::DynamicHashFile;

static void test_figure_16_12() {
    // Figure 16.12 (p. 581): leaves 000, 001, 110, 111 at depth 3 and 01, 10 at depth 2.
    // Built with 3-bit hash values and one record per bucket.
    DynamicHashFile f(1, 3);
    CHECK_EQ(f.leaf_labels(), std::string("-"));  // a single leaf, no bits used yet
    CHECK(f.insert_bits("000"));
    CHECK(f.insert_bits("001"));
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 1"));
    CHECK(f.insert_bits("010"));
    CHECK(f.insert_bits("100"));
    CHECK(f.insert_bits("110"));  // leaf 1 overflows -> 10, 11
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 10 11"));
    CHECK(f.insert_bits("111"));  // leaf 11 overflows -> 110, 111
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 10 110 111"));
    CHECK_EQ(f.num_buckets(), std::size_t{6});
    CHECK_EQ(f.num_internal_nodes(), std::size_t{5});
    CHECK_EQ(f.max_depth(), 3u);  // implicit "global depth" 3
    CHECK_EQ(f.leaf_depth_of_bits("010"), 2u);
    CHECK_EQ(f.leaf_depth_of_bits("011"), 2u);
    CHECK_EQ(f.leaf_depth_of_bits("101"), 2u);
    CHECK_EQ(f.leaf_depth_of_bits("110"), 3u);
    CHECK_EQ(f.directory_nodes_visited(DynamicHashFile::parse_bits("111")), std::size_t{4});
    CHECK(f.search_bits("110"));
    CHECK(!f.search_bits("011"));
    CHECK(!f.insert_bits("110"));
    CHECK_EQ(f.record_count(), std::size_t{6});

    // Splitting "01" into "010" and "011", then collapsing them back into "01" (p. 580).
    CHECK(f.insert_bits("011"));
    CHECK_EQ(f.leaf_labels(), std::string("000 001 010 011 10 110 111"));
    CHECK_EQ(f.leaf_depth_of_bits("011"), 3u);
    CHECK(f.remove_bits("011"));
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 10 110 111"));
    CHECK(f.insert_bits("101"));
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 100 101 110 111"));
    CHECK(f.remove_bits("101"));
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 10 110 111"));

    // Merging cascades upward while sibling leaves fit in one bucket.
    CHECK(f.remove_bits("111"));
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 10 11"));
    CHECK(f.remove_bits("100"));
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 1"));
    CHECK_EQ(f.bucket_of_to_string(DynamicHashFile::parse_bits("100")), std::string("{6}"));
    CHECK(!f.remove_bits("100"));
    CHECK(f.remove_bits("001"));
    CHECK_EQ(f.leaf_labels(), std::string("00 01 1"));
    CHECK(f.remove_bits("010"));
    CHECK_EQ(f.leaf_labels(), std::string("0 1"));
    CHECK(f.remove_bits("110"));
    CHECK_EQ(f.leaf_labels(), std::string("-"));
    CHECK_EQ(f.num_buckets(), std::size_t{1});
    CHECK(f.search_bits("000"));
}

static void test_capacity_two() {
    // Bucket capacity 2, 4-bit hash values (h(K) = K mod 16).
    DynamicHashFile f(2, 4);
    for (std::uint64_t K : {1u, 9u, 3u}) CHECK(f.insert(K));  // 0001 1001 0011
    CHECK_EQ(f.leaf_labels(), std::string("0 1"));
    CHECK_EQ(f.bucket_of_to_string(1), std::string("{1,3}"));
    CHECK(f.insert(2));  // 0010: leaf 0 full -> 00 still full -> splits into 000 {1}, 001 {2,3}
    CHECK_EQ(f.leaf_labels(), std::string("000 001 01 1"));
    CHECK_EQ(f.bucket_of_to_string(2), std::string("{2,3}"));
    CHECK_EQ(f.bucket_of_to_string(1), std::string("{1}"));
    CHECK_EQ(f.leaf_depth_of(9), 1u);

    // At depth k no bit is left: identical hash values stay in one bucket over capacity.
    DynamicHashFile g(1, 2);
    CHECK(g.insert(1));
    CHECK(g.insert(5));  // 5 mod 4 = 1 = 01
    CHECK_EQ(g.leaf_depth_of(5), 2u);
    CHECK_EQ(g.bucket_of_to_string(5), std::string("{1,5}"));
    CHECK(g.search(1));
    CHECK(g.search(5));
}

int main() {
    test_figure_16_12();
    test_capacity_two();
    return testing::summary("dynamic_hashing");
}
