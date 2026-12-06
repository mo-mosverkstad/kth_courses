#include "../linear_hashing.cpp"
#include "testing.cpp"

using dbbook::linear::LinearHashFile;

static void test_walkthrough_split_on_overflow() {
    // Walk-through of the description on pp. 580-582 with M = 2, bfr = 2:
    // h_0(K) = K mod 2, h_1(K) = K mod 4, h_2(K) = K mod 8.
    LinearHashFile f(2, 2);
    CHECK_EQ(f.h(0, 5), std::size_t{1});
    CHECK_EQ(f.h(1, 5), std::size_t{1});
    CHECK_EQ(f.h(2, 13), std::size_t{5});
    CHECK_EQ(f.split_pointer(), std::size_t{0});
    CHECK_EQ(f.num_buckets(), std::size_t{2});

    CHECK(f.insert(0));
    CHECK(f.insert(2));
    // 4 hashes to the full bucket 0 -> overflow -> bucket 0 is split into 0 and M = 2
    // using h_1 (p. 580).
    CHECK(f.insert(4));
    CHECK_EQ(f.num_buckets(), std::size_t{3});
    CHECK_EQ(f.split_pointer(), std::size_t{1});
    CHECK_EQ(f.bucket_to_string(0), std::string("{0,4}"));
    CHECK_EQ(f.bucket_to_string(2), std::string("{2}"));
    CHECK_EQ(f.overflow_count(0), std::size_t{0});
    // Algorithm 16.3 (p. 582): h_0(2) = 0 < n = 1, so h_1(2) = 2 is used.
    CHECK_EQ(f.search_address(2), std::size_t{2});
    CHECK(f.search(2));

    CHECK(f.insert(1));
    CHECK(f.insert(3));
    CHECK_EQ(f.search_address(3), std::size_t{1});  // h_0(3) = 1 >= n
    // 5 overflows bucket 1 -> split bucket 1 into 1 and 3; n reaches M, so n <- 0 and
    // h_1 applies to all buckets (p. 582).
    CHECK(f.insert(5));
    CHECK_EQ(f.split_pointer(), std::size_t{0});
    CHECK_EQ(f.level(), 1u);
    CHECK_EQ(f.num_buckets(), std::size_t{4});
    CHECK_EQ(f.bucket_to_string(1), std::string("{1,5}"));
    CHECK_EQ(f.bucket_to_string(3), std::string("{3}"));
    CHECK_EQ(f.search_address(5), std::size_t{1});  // n = 0: m = h_1(5)

    // Next round uses h_2(K) = K mod 4M = K mod 8.
    CHECK(f.insert(8));  // bucket 0 {0,4} full -> split bucket 0 into 0 and 4
    CHECK_EQ(f.num_buckets(), std::size_t{5});
    CHECK_EQ(f.split_pointer(), std::size_t{1});
    CHECK_EQ(f.bucket_to_string(0), std::string("{0,8}"));
    CHECK_EQ(f.bucket_to_string(4), std::string("{4}"));
    CHECK_EQ(f.search_address(4), std::size_t{4});  // h_1(4) = 0 < 1 -> h_2(4) = 4
    CHECK_EQ(f.search_address(8), std::size_t{0});

    // An overflow in a bucket other than n: the record stays in overflow (delayed split).
    CHECK(f.insert(6));   // bucket 2 {2,6}
    CHECK(f.insert(10));  // bucket 2 full -> overflow; bucket n = 1 is split instead
    CHECK_EQ(f.overflow_count(2), std::size_t{1});
    CHECK_EQ(f.overflow_to_string(2), std::string("{10}"));
    CHECK_EQ(f.bucket_to_string(1), std::string("{1}"));
    CHECK_EQ(f.bucket_to_string(5), std::string("{5}"));
    CHECK_EQ(f.split_pointer(), std::size_t{2});
    CHECK(f.search(10));
    CHECK_EQ(f.block_accesses(), std::size_t{2});  // bucket + its overflow block
    CHECK(f.search(6));
    CHECK_EQ(f.block_accesses(), std::size_t{1});
    // 14 overflows bucket 2 again; now n = 2, so bucket 2 is split and its overflow
    // records are redistributed into regular buckets using h_2 (p. 581).
    CHECK(f.insert(14));
    CHECK_EQ(f.split_pointer(), std::size_t{3});
    CHECK_EQ(f.overflow_count(2), std::size_t{0});
    CHECK_EQ(f.bucket_to_string(2), std::string("{2,10}"));
    CHECK_EQ(f.bucket_to_string(6), std::string("{6,14}"));
    CHECK_EQ(f.num_buckets(), std::size_t{7});
    CHECK(!f.search(99));
    CHECK_EQ(f.block_accesses(), std::size_t{1});
    CHECK(!f.insert(14));
    CHECK_EQ(f.record_count(), std::size_t{10});
    for (std::uint64_t K : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 8u, 10u, 14u}) CHECK(f.search(K));

    // Deletion moves an overflow record into the bucket.
    LinearHashFile g(1, 1);  // h_0 = K mod 1: every key in bucket 0 until the first split
    CHECK(g.insert(3));
    CHECK(g.insert(5));      // overflow -> split bucket 0 using K mod 2 -> both odd: bucket 1
    CHECK_EQ(g.bucket_to_string(1), std::string("{3}"));
    CHECK_EQ(g.overflow_to_string(1), std::string("{5}"));
    CHECK(g.remove(3));
    CHECK_EQ(g.bucket_to_string(1), std::string("{5}"));
    CHECK_EQ(g.overflow_count(1), std::size_t{0});
    CHECK(!g.remove(3));
}

static void test_load_factor_policy() {
    // Splits controlled by the load factor l = r / (bfr * N): split above 0.9, combine
    // below 0.7 (p. 582). M = 2, bfr = 2.
    LinearHashFile f(2, 2, LinearHashFile::SplitPolicy::LoadFactor, 0.9, 0.7);
    for (std::uint64_t K = 0; K < 8; ++K) CHECK(f.insert(K));
    CHECK_EQ(f.num_buckets(), std::size_t{5});
    CHECK_EQ(f.level(), 1u);
    CHECK_EQ(f.split_pointer(), std::size_t{1});
    CHECK_NEAR(f.load_factor(), 0.8, 1e-12);
    CHECK_EQ(f.bucket_to_string(0), std::string("{0}"));
    CHECK_EQ(f.bucket_to_string(1), std::string("{1,5}"));
    CHECK_EQ(f.bucket_to_string(2), std::string("{2,6}"));
    CHECK_EQ(f.bucket_to_string(3), std::string("{3,7}"));
    CHECK_EQ(f.bucket_to_string(4), std::string("{4}"));
    CHECK_EQ(f.num_buckets(), (std::size_t{1} << f.level()) * 2 + f.split_pointer());

    CHECK(f.remove(7));  // l = 0.7, not below the threshold
    CHECK_EQ(f.num_buckets(), std::size_t{5});
    CHECK(f.remove(6));  // l = 0.6 -> combine bucket 4 into bucket 0
    CHECK_EQ(f.num_buckets(), std::size_t{4});
    CHECK_EQ(f.split_pointer(), std::size_t{0});
    CHECK_EQ(f.level(), 1u);
    CHECK_EQ(f.bucket_to_string(0), std::string("{0,4}"));
    CHECK(f.remove(5));  // l = 0.625 -> n = 0, so j <- 0, n <- M - 1; bucket 3 into 1
    CHECK_EQ(f.num_buckets(), std::size_t{3});
    CHECK_EQ(f.level(), 0u);
    CHECK_EQ(f.split_pointer(), std::size_t{1});
    CHECK_EQ(f.bucket_to_string(1), std::string("{1,3}"));
    for (std::uint64_t K : {0u, 1u, 2u, 3u, 4u}) CHECK(f.search(K));
    for (std::uint64_t K : {5u, 6u, 7u}) CHECK(!f.search(K));
    CHECK(f.remove(4));  // l = 4/6 -> bucket 2 back into bucket 0
    CHECK_EQ(f.num_buckets(), std::size_t{2});
    CHECK_EQ(f.bucket_to_string(0), std::string("{0,2}"));
    CHECK(f.remove(3));
    CHECK(f.remove(2));
    CHECK_EQ(f.num_buckets(), std::size_t{2});  // never below M
    CHECK(f.search(0));
    CHECK(f.search(1));
}

int main() {
    test_walkthrough_split_on_overflow();
    test_load_factor_policy();
    return testing::summary("linear_hashing");
}
