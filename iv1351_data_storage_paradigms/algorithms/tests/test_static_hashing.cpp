#include "../static_hashing.cpp"
#include "testing.cpp"

using dbbook::static_hashing::ExternalHashFile;
using dbbook::static_hashing::InternalHashFile;

static void test_hash_functions() {
    // Algorithm 16.2(a) (p. 574): temp = 1; temp = temp*code mod M.
    // "AB", M = 7: 1*65 mod 7 = 2; 2*66 mod 7 = 132 mod 7 = 6.
    CHECK_EQ(InternalHashFile::mod_hash_string("AB", 7), std::size_t{6});
    CHECK_EQ(InternalHashFile::mod_hash_string("A", 10), std::size_t{5});
    CHECK(InternalHashFile::mod_hash_string("A twenty char name..", 97) < 97u);
    // Folding example (p. 574): (235 + 964) mod 1000 = 199.
    CHECK_EQ(InternalHashFile::fold_hash(235469, 3, 1000), std::uint64_t{199});
    // Digit picking example (p. 574): 3rd, 5th, 8th digits of 301-67-8923 -> 172.
    CHECK_EQ(InternalHashFile::digit_extraction_hash("301-67-8923", {3, 5, 8}), std::uint64_t{172});
}

static void test_open_addressing() {
    // Section 16.8.1 open addressing / Algorithm 16.2(b) (p. 574), h(K) = K mod 7.
    InternalHashFile f(7, InternalHashFile::Method::OpenAddressing);
    CHECK(f.insert(10, "a"));  // 3
    CHECK(f.insert(17, "b"));  // 3 taken -> 4
    CHECK(f.insert(24, "c"));  // 3,4 taken -> 5
    CHECK(f.insert(6, "d"));   // 6
    CHECK(f.insert(13, "e"));  // 6 taken -> wraps to 0
    CHECK_EQ(f.position_of(10), 3LL);
    CHECK_EQ(f.position_of(17), 4LL);
    CHECK_EQ(f.position_of(24), 5LL);
    CHECK_EQ(f.position_of(13), 0LL);
    CHECK_EQ(f.open_addressing(3).value_or(99), std::size_t{1});
    CHECK(!f.insert(17, "dup"));
    // Deletion leaves a marker so 24 is still found past position 4.
    CHECK(f.remove(17));
    CHECK_EQ(f.position_of(17), -1LL);
    CHECK_EQ(f.search(24).value_or(""), std::string("c"));
    CHECK(f.insert(31, "f"));  // 31 mod 7 = 3 -> reuses deleted position 4
    CHECK_EQ(f.position_of(31), 4LL);
    CHECK(f.insert(1, "g"));
    CHECK(f.insert(2, "h"));
    // All positions are full.
    CHECK(!f.open_addressing(0).has_value());
    CHECK(!f.insert(50, "x"));
    CHECK_EQ(f.search(13).value_or(""), std::string("e"));
}

static void test_chaining() {
    // Section 16.8.1 chaining, Figure 16.8(b) (p. 573): M = 5, overflow positions 5..7.
    InternalHashFile f(5, InternalHashFile::Method::Chaining, 3);
    CHECK(f.insert(3, "a"));
    CHECK(f.insert(8, "b"));   // collides with 3 -> overflow position M = 5
    CHECK(f.insert(13, "c"));  // -> overflow position M+1 = 6
    CHECK_EQ(f.position_of(3), 3LL);
    CHECK_EQ(f.position_of(8), 5LL);
    CHECK_EQ(f.position_of(13), 6LL);
    CHECK_EQ(f.overflow_pointer(3), 5LL);
    CHECK_EQ(f.overflow_pointer(5), 6LL);
    CHECK_EQ(f.overflow_pointer(6), -1LL);  // null pointer = -1
    CHECK(f.insert(0, "d"));
    CHECK(f.insert(18, "e"));                // overflow position 7
    CHECK_EQ(f.position_of(18), 7LL);
    CHECK(!f.insert(23, "f"));               // overflow space full
    // Delete the record at the hash address: the first overflow record moves in.
    CHECK(f.remove(3));
    CHECK_EQ(f.position_of(8), 3LL);
    CHECK_EQ(f.overflow_pointer(3), 6LL);
    CHECK(!f.is_occupied(5));
    // Delete from the overflow list: unlink.
    CHECK(f.remove(18));
    CHECK_EQ(f.overflow_pointer(6), -1LL);
    CHECK(f.insert(23, "f"));                // lowest unused overflow position 5
    CHECK_EQ(f.position_of(23), 5LL);
    CHECK_EQ(f.overflow_pointer(6), 5LL);
    CHECK_EQ(f.search(13).value_or(""), std::string("c"));
    CHECK(!f.search(3).has_value());
}

static void test_multiple_hashing() {
    // Section 16.8.1 multiple hashing (p. 575): h1 = K mod 7, h2 = (K div 7) mod 7,
    // then open addressing.
    InternalHashFile f(7, InternalHashFile::Method::MultipleHashing);
    CHECK(f.insert(10, "a"));  // h1 = 3
    CHECK(f.insert(17, "b"));  // h1 = 3 taken, h2 = 2
    CHECK(f.insert(24, "c"));  // h1 = 3 taken, h2 = 3 taken -> open addressing -> 4
    CHECK(f.insert(2, "d"));   // h1 = 2 taken, h2 = 0
    CHECK_EQ(f.position_of(10), 3LL);
    CHECK_EQ(f.position_of(17), 2LL);
    CHECK_EQ(f.position_of(24), 4LL);
    CHECK_EQ(f.position_of(2), 0LL);
    CHECK(f.remove(10));
    CHECK_EQ(f.search(24).value_or(""), std::string("c"));
    CHECK_EQ(f.search(17).value_or(""), std::string("b"));
    CHECK(!f.search(10).has_value());

    // A custom second hash function.
    InternalHashFile g(7, InternalHashFile::Method::MultipleHashing, 0,
                       [](std::uint64_t K) { return static_cast<std::size_t>(6 - K % 7); });
    CHECK(g.insert(1, "x"));   // 1
    CHECK(g.insert(8, "y"));   // h1 = 1 taken, h2 = 5
    CHECK_EQ(g.position_of(8), 5LL);
}

static void test_external_figure_16_10() {
    // Figure 16.10 (p. 576): h(K) = K mod 10, 3 records per bucket, overflow records
    // chained with record pointers. Overflow blocks hold 2 records here.
    ExternalHashFile f(10, 3, 2);
    for (std::uint64_t K : {340u, 460u, 321u, 761u, 91u, 22u, 72u, 522u, 399u, 89u, 981u, 182u, 652u})
        CHECK(f.insert(K, "r" + std::to_string(K)));
    CHECK_EQ(f.bucket_to_string(0), std::string("340 460"));
    CHECK_EQ(f.overflow_chain_to_string(0), std::string(""));
    CHECK_EQ(f.bucket_to_string(1), std::string("321 761 91"));
    CHECK_EQ(f.overflow_chain_to_string(1), std::string("981"));
    CHECK_EQ(f.bucket_to_string(2), std::string("22 72 522"));
    CHECK_EQ(f.overflow_chain_to_string(2), std::string("182 652"));
    CHECK_EQ(f.bucket_to_string(9), std::string("399 89"));
    // Figure 16.9 (p. 576): bucket number -> block address; overflow blocks follow at 10, 11.
    CHECK_EQ(f.block_address(2), std::size_t{2});
    CHECK_EQ(f.overflow_block_count(), std::size_t{2});
    CHECK_EQ(f.record_pointer_of(981), std::string("(10,0)"));
    CHECK_EQ(f.record_pointer_of(182), std::string("(10,1)"));
    CHECK_EQ(f.record_pointer_of(652), std::string("(11,0)"));
    CHECK(!f.insert(72, "dup"));

    // Block accesses: one for the bucket, plus overflow blocks visited.
    CHECK_EQ(f.search(340).value_or(""), std::string("r340"));
    CHECK_EQ(f.block_accesses(), std::size_t{1});
    CHECK_EQ(f.search(981).value_or(""), std::string("r981"));
    CHECK_EQ(f.block_accesses(), std::size_t{2});
    CHECK_EQ(f.search(652).value_or(""), std::string("r652"));
    CHECK_EQ(f.block_accesses(), std::size_t{3});
    CHECK(!f.search(12).has_value());  // bucket 2 + both overflow blocks
    CHECK_EQ(f.block_accesses(), std::size_t{3});
    CHECK(!f.search(999).has_value());
    CHECK_EQ(f.block_accesses(), std::size_t{1});

    // Modify a non-hash field in place (p. 577).
    CHECK(f.modify_field(72, "changed"));
    CHECK_EQ(f.search(72).value_or(""), std::string("changed"));

    // Deletion (p. 577): an overflow record moves into the bucket.
    CHECK(f.remove(22));
    CHECK_EQ(f.bucket_to_string(2), std::string("182 72 522"));
    CHECK_EQ(f.overflow_chain_to_string(2), std::string("652"));
    // Deleting an overflow record unlinks it.
    CHECK(f.remove(981));
    CHECK_EQ(f.overflow_chain_to_string(1), std::string(""));
    CHECK(!f.search(981).has_value());
    // Unused overflow locations are reused (most recently freed first).
    CHECK(f.insert(992, "r992"));
    CHECK_EQ(f.overflow_chain_to_string(2), std::string("652 992"));
    CHECK_EQ(f.record_pointer_of(992), std::string("(10,0)"));
    CHECK_EQ(f.overflow_block_count(), std::size_t{2});

    // Modify the hash field: delete + insert, record moves to another bucket (p. 577).
    CHECK(f.modify_hash_field(89, 19));
    CHECK_EQ(f.bucket_to_string(9), std::string("399 19"));
    CHECK_EQ(f.search(19).value_or(""), std::string("r89"));
    CHECK(f.modify_hash_field(19, 33));
    CHECK_EQ(f.bucket_to_string(9), std::string("399"));
    CHECK_EQ(f.bucket_to_string(3), std::string("33"));
    CHECK(!f.remove(19));
}

int main() {
    test_hash_functions();
    test_open_addressing();
    test_chaining();
    test_multiple_hashing();
    test_external_figure_16_10();
    return testing::summary("static_hashing");
}
