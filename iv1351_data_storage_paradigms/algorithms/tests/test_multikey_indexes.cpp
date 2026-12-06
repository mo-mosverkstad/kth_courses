#include "../multikey_indexes.cpp"
#include "testing.cpp"

#include <string>
#include <vector>

using dbbook::multikey::BitmapIndex;
using dbbook::multikey::CompositeIndex;
using dbbook::multikey::FunctionBasedIndex;
using dbbook::multikey::GridFile;
using dbbook::multikey::HashIndex;
using dbbook::multikey::LogicalIndex;
using dbbook::multikey::PartitionedHashing;

int main() {
    // -------------------------------------------------------------------
    // 17.4.1 Ordered index on multiple attributes (pp. 631-632).
    // Composite key <Dno, Age>; <3, n> precedes <4, m>; Dno=4 keys ascend.
    // -------------------------------------------------------------------
    CompositeIndex ci;
    ci.insert({4, 20}, 102);
    ci.insert({3, 99}, 200);
    ci.insert({4, 18}, 100);
    ci.insert({4, 19}, 101);
    ci.build();
    CHECK(ci.is_sorted());
    // Lexicographic order: <3,99> first, then <4,18>,<4,19>,<4,20>.
    CHECK_EQ(ci.entries().front().key[0], static_cast<long long>(3));
    CHECK_EQ(ci.entries()[1].key[1], static_cast<long long>(18));
    // Exact match <4,19>.
    std::vector<std::size_t> hit = ci.search_exact({4, 19});
    CHECK_EQ(hit.size(), std::size_t{1});
    CHECK_EQ(hit.front(), std::size_t{101});
    // Prefix match Dno = 4 -> three records.
    std::vector<std::size_t> dno4 = ci.search_prefix({4});
    CHECK_EQ(dno4.size(), std::size_t{3});

    // -------------------------------------------------------------------
    // 17.4.2 Partitioned hashing (p. 632).
    // Dno -> 3 bits, Age -> 5 bits. Dno=4 -> '100', Age=21 -> '10101'
    // (deterministic choice: value mod 2^bits), bucket '100' + '10101'.
    // -------------------------------------------------------------------
    PartitionedHashing ph({3, 5});
    CHECK_EQ(PartitionedHashing::to_bits(4, 3), std::string("100"));
    CHECK_EQ(PartitionedHashing::to_bits(21, 5), std::string("10101"));
    CHECK_EQ(ph.bucket_address({4, 21}), std::string("10010101"));
    ph.insert({4, 21}, 7);
    std::vector<std::size_t> eq = ph.search_equality({4, 21});
    CHECK_EQ(eq.size(), std::size_t{1});
    CHECK_EQ(eq.front(), std::size_t{7});
    // Partial query Age = 21, Dno wildcard: 8 buckets '*** 10101'.
    std::vector<std::string> scan = ph.buckets_to_scan({-1, 21});
    CHECK_EQ(scan.size(), std::size_t{8});
    for (const std::string& a : scan) CHECK_EQ(a.substr(3), std::string("10101"));

    // -------------------------------------------------------------------
    // 17.4.3 Grid file (pp. 632-633).
    // Dno scale thresholds [3,5], Age scale [21,26,31,41,51].
    // Dno=4 -> 1, Age=59 -> 5, so the point maps to cell (1,5).
    // -------------------------------------------------------------------
    GridFile gf({{3, 5}, {21, 26, 31, 41, 51}});
    CHECK_EQ(gf.scale_index(0, 4), std::size_t{1});
    CHECK_EQ(gf.scale_index(1, 59), std::size_t{5});
    std::vector<std::size_t> c = gf.cell({4, 59});
    CHECK_EQ(c[0], std::size_t{1});
    CHECK_EQ(c[1], std::size_t{5});
    gf.insert({4, 59}, 42);
    gf.insert({4, 60}, 43);  // same cell (1,5)
    gf.insert({1, 18}, 99);  // cell (0,0)
    CHECK_EQ(gf.search_point({4, 59}).size(), std::size_t{2});
    // Range query Dno in [3,5], Age > 40: cells covering (1,4)..(2,5) -> the (1,5) bucket.
    std::vector<std::size_t> rng = gf.search_range({4, 45}, {5, 99});
    CHECK_EQ(rng.size(), std::size_t{2});
    CHECK_EQ(rng.front(), std::size_t{42});

    // -------------------------------------------------------------------
    // 17.5.1 Hash index (pp. 633-634).
    // hash = (sum of digits) mod 10. Emp_id 51024 -> bucket 2.
    // -------------------------------------------------------------------
    CHECK_EQ(HashIndex::sum_of_digits_mod(51024, 10), std::size_t{2});
    HashIndex hi(10);
    hi.insert(51024, 500);
    hi.insert(23402, 501);
    hi.insert(12676, 502);
    std::size_t rec = 0, bucket = 0;
    CHECK(hi.search(51024, rec, bucket));
    CHECK_EQ(bucket, std::size_t{2});
    CHECK_EQ(rec, std::size_t{500});
    CHECK(!hi.search(99999, rec, bucket));

    // -------------------------------------------------------------------
    // 17.5.2 Bitmap index (pp. 634-636), Figure 17.16 data (8 rows).
    // -------------------------------------------------------------------
    BitmapIndex bm(8);
    const char* sex[8] = {"M", "F", "M", "F", "F", "M", "M", "F"};
    const char* zip[8] = {"94040", "30022", "19046", "30022",
                          "19046", "19046", "30022", "94040"};
    for (std::size_t i = 0; i < 8; ++i) {
        bm.set(i, std::string("Sex=") + sex[i]);
        bm.set(i, std::string("Zip=") + zip[i]);
    }
    // Sex=F AND Zipcode=30022 -> rows 1 and 3.
    std::vector<bool> f_and = BitmapIndex::bit_and(bm.bitmap("Sex=F"), bm.bitmap("Zip=30022"));
    std::vector<std::size_t> f_rows = BitmapIndex::rows(f_and);
    CHECK_EQ(f_rows.size(), std::size_t{2});
    CHECK_EQ(f_rows[0], std::size_t{1});
    CHECK_EQ(f_rows[1], std::size_t{3});
    // COUNT of females = 4.
    CHECK_EQ(BitmapIndex::count(bm.bitmap("Sex=F")), std::size_t{4});
    // NOT Zipcode=94040 -> rows 1..6.
    std::vector<std::size_t> not94 = BitmapIndex::rows(bm.bit_not(bm.bitmap("Zip=94040")));
    CHECK_EQ(not94.size(), std::size_t{6});
    CHECK_EQ(not94.front(), std::size_t{1});
    CHECK_EQ(not94.back(), std::size_t{6});
    // OR: Zip=19046 OR Zip=94040 -> rows 0,2,4,5,7.
    std::vector<std::size_t> z_or =
        BitmapIndex::rows(BitmapIndex::bit_or(bm.bitmap("Zip=19046"), bm.bitmap("Zip=94040")));
    CHECK_EQ(z_or.size(), std::size_t{5});
    // Deletion via existence bitmap: delete row 1, NOT Zip=94040 excludes it.
    bm.delete_row(1);
    std::vector<std::size_t> after_del = BitmapIndex::rows(bm.bit_not(bm.bitmap("Zip=94040")));
    CHECK_EQ(after_del.size(), std::size_t{5});  // rows 2..6
    CHECK_EQ(after_del.front(), std::size_t{2});

    // -------------------------------------------------------------------
    // 17.5.3 Function-based index (pp. 637-638): UPPER(Lname).
    // -------------------------------------------------------------------
    FunctionBasedIndex fbi(&FunctionBasedIndex::upper);
    CHECK_EQ(fbi.key_of("Smith"), std::string("SMITH"));
    fbi.insert("Smith", 1);
    fbi.insert("smith", 2);  // same uppercase key
    fbi.insert("Jones", 3);
    std::vector<std::size_t> smiths = fbi.search("SMITH");
    CHECK_EQ(smiths.size(), std::size_t{2});
    CHECK_EQ(fbi.search("JONES").size(), std::size_t{1});
    CHECK_EQ(fbi.search("NOBODY").size(), std::size_t{0});

    // -------------------------------------------------------------------
    // 17.6.1 Logical index (pp. 638-639): <K, Kp> maps to a primary-key value.
    // -------------------------------------------------------------------
    LogicalIndex<std::string, long long> li;
    li.insert("Bass", 51024);     // secondary key -> Emp_id (primary organization key)
    li.insert("Clarke", 23402);
    CHECK_EQ(li.size(), std::size_t{2});
    long long pk = 0;
    CHECK(li.lookup("Bass", pk));
    CHECK_EQ(pk, static_cast<long long>(51024));  // a key value, not a physical address
    CHECK(!li.lookup("Nobody", pk));

    return testing::summary("multikey_indexes");
}
