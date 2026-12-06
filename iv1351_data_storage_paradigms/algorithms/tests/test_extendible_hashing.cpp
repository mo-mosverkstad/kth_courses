#include "../extendible_hashing.cpp"
#include "testing.cpp"

using dbbook::extendible::BitOrder;
using dbbook::extendible::ExtendibleHashFile;

static std::size_t idx(const std::string& bits) {
    return static_cast<std::size_t>(ExtendibleHashFile::parse_bits(bits));
}

static void test_figure_16_11() {
    // Figure 16.11 (p. 579): d = 3 with buckets 000, 001 (d' = 3), 01, 10 (d' = 2),
    // 110, 111 (d' = 3). Built here with 4-bit hash values, one record per bucket.
    ExtendibleHashFile f(1, 4, BitOrder::MostSignificant);
    for (const char* h : {"0000", "0010", "0100", "1000", "1100", "1110"}) CHECK(f.insert_bits(h));
    CHECK_EQ(f.global_depth(), 3u);
    CHECK_EQ(f.directory_size(), std::size_t{8});
    CHECK_EQ(f.num_buckets(), std::size_t{6});
    CHECK_EQ(f.local_depth_at(idx("000")), 3u);
    CHECK_EQ(f.local_depth_at(idx("001")), 3u);
    CHECK_EQ(f.local_depth_at(idx("010")), 2u);
    CHECK_EQ(f.local_depth_at(idx("100")), 2u);
    CHECK_EQ(f.local_depth_at(idx("110")), 3u);
    CHECK_EQ(f.local_depth_at(idx("111")), 3u);
    CHECK_EQ(f.bucket_id_at_bits("010"), f.bucket_id_at_bits("011"));
    CHECK_EQ(f.bucket_id_at_bits("100"), f.bucket_id_at_bits("101"));
    CHECK(f.bucket_id_at_bits("110") != f.bucket_id_at_bits("111"));
    CHECK(f.search_bits("1000"));
    CHECK(!f.search_bits("1001"));

    // p. 578: overflow in the bucket for 01 splits it into 010 and 011 (d' = 3), d unchanged.
    CHECK(f.insert_bits("0110"));
    CHECK_EQ(f.global_depth(), 3u);
    CHECK_EQ(f.num_buckets(), std::size_t{7});
    CHECK(f.bucket_id_at_bits("010") != f.bucket_id_at_bits("011"));
    CHECK_EQ(f.local_depth_at(idx("010")), 3u);
    CHECK_EQ(f.local_depth_at(idx("011")), 3u);
    CHECK_EQ(f.bucket_at_to_string(idx("011"), true), std::string("{0110}"));

    // p. 578: overflow in bucket 111 (d' = d) doubles the directory to d = 4: 1110 and 1111.
    CHECK(f.insert_bits("1111"));
    CHECK_EQ(f.global_depth(), 4u);
    CHECK_EQ(f.directory_size(), std::size_t{16});
    CHECK_EQ(f.local_depth_at(idx("1110")), 4u);
    CHECK_EQ(f.local_depth_at(idx("1111")), 4u);
    CHECK_EQ(f.bucket_at_to_string(idx("1111"), true), std::string("{1111}"));
    // Other locations are split into two with the same pointer value (p. 579).
    CHECK_EQ(f.bucket_id_at_bits("0000"), f.bucket_id_at_bits("0001"));
    CHECK_EQ(f.local_depth_at(idx("0001")), 3u);
    CHECK_EQ(f.num_buckets(), std::size_t{8});

    // Deletion: merging and halving when d > d' for all buckets (p. 578).
    CHECK(f.remove_bits("1111"));
    CHECK_EQ(f.global_depth(), 3u);
    CHECK_EQ(f.local_depth_at(idx("111")), 3u);
    CHECK(f.remove_bits("0110"));  // 010 and 011 collapse back into 01
    CHECK_EQ(f.local_depth_at(idx("010")), 2u);
    CHECK_EQ(f.bucket_id_at_bits("010"), f.bucket_id_at_bits("011"));
    CHECK_EQ(f.num_buckets(), std::size_t{6});
    CHECK_EQ(f.global_depth(), 3u);
    CHECK(f.remove_bits("0010"));  // 000 and 001 -> 00
    CHECK_EQ(f.local_depth_at(idx("001")), 2u);
    CHECK_EQ(f.global_depth(), 3u);
    CHECK(f.remove_bits("1110"));  // 110 and 111 -> 11; now every d' = 2 < d, halve
    CHECK_EQ(f.global_depth(), 2u);
    CHECK_EQ(f.directory_size(), std::size_t{4});
    CHECK_EQ(f.num_buckets(), std::size_t{4});
    CHECK_EQ(f.bucket_at_to_string(idx("11"), true), std::string("{1100}"));
    CHECK(!f.remove_bits("1110"));
    CHECK_EQ(f.record_count(), std::size_t{4});
}

static void test_quiz5_q1_lsb() {
    // Non-graded Quiz 5 Q1: least-significant bits, bucket capacity 2, hash = the integer.
    ExtendibleHashFile f(2, 8, BitOrder::LeastSignificant);
    CHECK_EQ(f.global_depth(), 0u);
    CHECK_EQ(f.num_buckets(), std::size_t{1});
    for (std::uint64_t K : {4u, 5u, 16u, 9u, 19u}) CHECK(f.insert(K));
    CHECK_EQ(f.global_depth(), 2u);
    CHECK_EQ(f.directory_size(), std::size_t{4});
    CHECK_EQ(f.num_buckets(), std::size_t{3});
    CHECK_EQ(f.local_depth_of(19), 2u);
    CHECK_EQ(f.bucket_at_to_string(idx("00")), std::string("{4,16}"));
    CHECK_EQ(f.bucket_at_to_string(idx("10")), std::string("{4,16}"));
    CHECK_EQ(f.bucket_id_at_bits("00"), f.bucket_id_at_bits("10"));
    CHECK_EQ(f.local_depth_at(idx("00")), 1u);
    CHECK_EQ(f.bucket_at_to_string(idx("01")), std::string("{5,9}"));
    CHECK_EQ(f.local_depth_at(idx("01")), 2u);
    CHECK_EQ(f.bucket_at_to_string(idx("11")), std::string("{19}"));
    CHECK_EQ(f.local_depth_at(idx("11")), 2u);
    CHECK(f.search(9));
    CHECK(!f.insert(9));

    // Deletions in LSB order: 19 out -> {5,9} absorbs 11, directory halves to d = 1.
    CHECK(f.remove(19));
    CHECK_EQ(f.global_depth(), 1u);
    CHECK_EQ(f.bucket_at_to_string(1), std::string("{5,9}"));
    CHECK(f.remove(5));
    CHECK(f.remove(16));  // {4} + {9} fit in one bucket -> d' = 0, d = 0
    CHECK_EQ(f.global_depth(), 0u);
    CHECK_EQ(f.num_buckets(), std::size_t{1});
    CHECK_EQ(f.bucket_at_to_string(0), std::string("{4,9}"));
}

static void test_quiz5_q4_msb() {
    // Graded Quiz 5 Q4: leading bits, bucket capacity 3, 5-bit hash values.
    ExtendibleHashFile f(3, 5, BitOrder::MostSignificant);
    for (const char* h : {"00101", "00110", "00111", "01000", "01001", "01101",
                          "10001", "10010", "11010", "11011", "11111"})
        CHECK(f.insert_bits(h));
    // Initial state of the question: d = 2, four buckets of local depth 2.
    CHECK_EQ(f.global_depth(), 2u);
    CHECK_EQ(f.num_buckets(), std::size_t{4});
    CHECK_EQ(f.bucket_at_to_string(idx("00"), true), std::string("{00101,00110,00111}"));
    CHECK_EQ(f.bucket_at_to_string(idx("01"), true), std::string("{01000,01001,01101}"));
    CHECK_EQ(f.bucket_at_to_string(idx("10"), true), std::string("{10001,10010}"));
    CHECK_EQ(f.bucket_at_to_string(idx("11"), true), std::string("{11010,11011,11111}"));
    for (const char* e : {"00", "01", "10", "11"}) CHECK_EQ(f.local_depth_at(idx(e)), 2u);

    // Insert A, h(A) = 10111: fits in bucket 10.
    CHECK(f.insert_bits("10111"));
    CHECK_EQ(f.global_depth(), 2u);
    CHECK_EQ(f.local_depth_of_bits("10111"), 2u);
    CHECK_EQ(f.bucket_of_to_string(ExtendibleHashFile::parse_bits("10111"), true),
             std::string("{10001,10010,10111}"));

    // Insert B, h(B) = 00011: bucket 00 is full with d' = d, so the directory doubles.
    CHECK(f.insert_bits("00011"));
    CHECK_EQ(f.global_depth(), 3u);
    CHECK_EQ(f.directory_size(), std::size_t{8});
    CHECK_EQ(f.local_depth_of_bits("00011"), 3u);
    CHECK_EQ(f.bucket_at_to_string(idx("000"), true), std::string("{00011}"));
    CHECK_EQ(f.bucket_at_to_string(idx("001"), true), std::string("{00101,00110,00111}"));
    CHECK_EQ(f.local_depth_at(idx("001")), 3u);
    CHECK_EQ(f.local_depth_at(idx("010")), 2u);
    CHECK_EQ(f.num_buckets(), std::size_t{5});
}

static void test_custom_hash() {
    // A hash function supplied by the caller: h(K) = K mod 7 on 3 bits (MSB).
    ExtendibleHashFile f(1, 3, BitOrder::MostSignificant, [](std::uint64_t K) { return K % 7; });
    CHECK(f.insert(14));  // h = 000
    CHECK(f.insert(4));   // h = 100
    CHECK_EQ(f.global_depth(), 1u);
    CHECK_EQ(f.hash_value(11), std::uint64_t{4});
    CHECK(f.search(14));
    CHECK(!f.search(7));  // same hash value 000, different key
}

int main() {
    test_figure_16_11();
    test_quiz5_q1_lsb();
    test_quiz5_q4_msb();
    test_custom_hash();
    return testing::summary("extendible_hashing");
}
