#include "../ordered_indexes.cpp"
#include "testing.cpp"

#include <string>
#include <vector>

using dbbook::ordered_index::ClusteringIndex;
using dbbook::ordered_index::IndexSizing;
using dbbook::ordered_index::MultilevelIndex;
using dbbook::ordered_index::PrimaryIndex;
using dbbook::ordered_index::SecondaryIndex;

int main() {
    // -------------------------------------------------------------------
    // Example 1 (p. 605): primary index sizing.
    // r = 300,000, R = 100 B, B = 4096 B.
    // -------------------------------------------------------------------
    const std::size_t B = 4096;
    std::size_t bfr = IndexSizing::blocking_factor(B, 100);
    CHECK_EQ(bfr, std::size_t{40});
    std::size_t b = IndexSizing::num_blocks(300000, bfr);
    CHECK_EQ(b, std::size_t{7500});
    CHECK_EQ(IndexSizing::binary_search_cost(b), std::size_t{13});  // ceil(log2 7500)

    // V = 9 B, P = 6 B -> Ri = 15, bfri = 273, bi = 28, cost = ceil(log2 28)+1 = 6.
    std::size_t Ri = IndexSizing::entry_size(9, 6);
    CHECK_EQ(Ri, std::size_t{15});
    std::size_t bfri = IndexSizing::index_blocking_factor(B, Ri);
    CHECK_EQ(bfri, std::size_t{273});
    std::size_t bi = IndexSizing::num_index_blocks(b, bfri);  // one entry per data block
    CHECK_EQ(bi, std::size_t{28});
    CHECK_EQ(IndexSizing::index_search_cost(bi), std::size_t{6});

    // -------------------------------------------------------------------
    // Course convention: Lecture 7 slide "anchor key 9B and anchor 6B".
    // Same numbers as Example 1: bfri = 273, 28 index blocks.
    // (In the slide labels, the "anchor key" is the 9B key and the "anchor"
    //  is the 6B pointer.)
    // -------------------------------------------------------------------
    CHECK_EQ(IndexSizing::index_blocking_factor(B, IndexSizing::entry_size(9, 6)),
             std::size_t{273});
    CHECK_EQ(IndexSizing::num_index_blocks(7500, 273), std::size_t{28});

    // -------------------------------------------------------------------
    // Example 2 (p. 606): clustering index on Zipcode.
    // 1000 distinct values, entry 11 B -> bfri = 372, bi = 3, cost = ceil(log2 3) = 2.
    // -------------------------------------------------------------------
    std::size_t cbfri = IndexSizing::index_blocking_factor(B, 11);
    CHECK_EQ(cbfri, std::size_t{372});
    std::size_t cbi = IndexSizing::num_index_blocks(1000, cbfri);
    CHECK_EQ(cbi, std::size_t{3});
    CHECK_EQ(IndexSizing::binary_search_cost(cbi), std::size_t{2});

    // -------------------------------------------------------------------
    // Example 3 (p. 609-611): dense secondary index on a key field.
    // 300,000 entries, 1099 blocks, 12 block accesses.
    // -------------------------------------------------------------------
    std::size_t sbi = IndexSizing::num_index_blocks(300000, 273);
    CHECK_EQ(sbi, std::size_t{1099});
    CHECK_EQ(IndexSizing::index_search_cost(sbi), std::size_t{12});  // ceil(log2 1099)+1

    // -------------------------------------------------------------------
    // Example 4 (p. 614): multilevel index with fo = 273.
    // b1 = 1099, b2 = 5, b3 = 1 -> t = 3, cost = 4.
    // -------------------------------------------------------------------
    std::size_t fo = IndexSizing::fan_out(273);
    CHECK_EQ(fo, std::size_t{273});
    CHECK_EQ(IndexSizing::num_levels(300000, fo), std::size_t{3});
    std::vector<std::size_t> levels = IndexSizing::blocks_per_level(300000, fo);
    CHECK_EQ(levels.size(), std::size_t{3});
    CHECK_EQ(levels[0], std::size_t{1099});
    CHECK_EQ(levels[1], std::size_t{5});
    CHECK_EQ(levels[2], std::size_t{1});
    CHECK_EQ(IndexSizing::multilevel_search_cost(300000, fo), std::size_t{4});

    // -------------------------------------------------------------------
    // Course convention: Graded Quiz 5 Q2 (slotted pages).
    // 2,574,883 records of 59 B on 16000 B pages, 11 B header, 3 B slot.
    // -> 257 records/page, 10019 data blocks exactly.
    // Index entry 11 B ISBN + 9 B anchor pointer = 20 B, + 3 B slot = 23 B
    // -> 695 entries/page, 15 index blocks.
    // -------------------------------------------------------------------
    std::size_t rpp = IndexSizing::records_per_slotted_page(16000, 11, 59, 3);
    CHECK_EQ(rpp, std::size_t{257});
    std::size_t qblocks = IndexSizing::num_blocks(2574883, rpp);
    CHECK_EQ(qblocks, std::size_t{10019});
    std::size_t qentry = IndexSizing::entry_size(11, 9);  // ISBN key + pointer
    CHECK_EQ(qentry, std::size_t{20});
    std::size_t qepp = IndexSizing::records_per_slotted_page(16000, 11, qentry, 3);
    CHECK_EQ(qepp, std::size_t{695});
    CHECK_EQ(IndexSizing::num_index_blocks(qblocks, qepp), std::size_t{15});

    // -------------------------------------------------------------------
    // Course convention: non-graded Quiz 5 Q3.
    // Sorted file of 1024 blocks, index 4x smaller (256 blocks):
    // binary search on the file = 10 accesses, on the index = 8.
    // -------------------------------------------------------------------
    CHECK_EQ(IndexSizing::binary_search_cost(1024), std::size_t{10});
    CHECK_EQ(IndexSizing::binary_search_cost(256), std::size_t{8});

    // -------------------------------------------------------------------
    // Real primary index search on a small built index (17.1.1).
    // Four ordered data blocks; anchors 10, 40, 70, 100.
    // -------------------------------------------------------------------
    PrimaryIndex<long long> pidx;
    pidx.build({{10, 20, 30}, {40, 50, 60}, {70, 80, 90}, {100, 110, 120}});
    CHECK_EQ(pidx.entry_count(), std::size_t{4});  // one entry per block (sparse)
    std::size_t acc = 0;
    CHECK_EQ(pidx.search_block(55, acc), std::size_t{1});   // 40 <= 55 < 70 -> block 1
    CHECK_EQ(pidx.search_block(10, acc), std::size_t{0});   // anchor of block 0
    CHECK_EQ(pidx.search_block(125, acc), std::size_t{3});  // past last anchor -> last block
    CHECK(pidx.contains(80, acc));
    CHECK(!pidx.contains(85, acc));

    // Insertion: a key smaller than the block anchor becomes the new anchor.
    pidx.insert(5);
    CHECK_EQ(pidx.entries()[0].anchor, static_cast<long long>(5));
    CHECK(pidx.contains(5, acc));
    pidx.insert(45);  // goes to overflow, anchor unchanged
    CHECK_EQ(pidx.entries()[1].anchor, static_cast<long long>(40));
    CHECK(pidx.contains(45, acc));
    // Deletion marker.
    pidx.remove(50);
    CHECK(pidx.is_deleted(50));
    CHECK(!pidx.contains(50, acc));

    // -------------------------------------------------------------------
    // Clustering index on a nonkey ordering field (17.1.2).
    // Data clustered by department number across three blocks.
    // -------------------------------------------------------------------
    ClusteringIndex<long long> cidx;
    cidx.build({{1, 1, 2}, {2, 3, 3}, {3, 4, 4}});
    CHECK_EQ(cidx.entry_count(), std::size_t{4});  // distinct values 1,2,3,4
    bool found = false;
    std::size_t cacc = 0;
    CHECK_EQ(cidx.search_first_block(3, found, cacc), std::size_t{1});  // value 3 first in block 1
    CHECK(found);
    cidx.search_first_block(9, found, cacc);
    CHECK(!found);

    // Reserved block-cluster variant (Figure 17.3): one cluster of blocks per value.
    ClusteringIndex<long long> cres;
    cres.build_reserved({{1, 5}, {2, 3}, {3, 10}}, /*records_per_block=*/4);
    // value 1: ceil(5/4)=2 blocks starting at 0; value 2: 1 block at 2; value 3: ceil(10/4)=3 at 3.
    CHECK_EQ(cres.reserved_blocks(0), std::size_t{2});
    CHECK_EQ(cres.reserved_blocks(1), std::size_t{1});
    CHECK_EQ(cres.reserved_blocks(2), std::size_t{3});
    CHECK_EQ(cres.entries()[2].first_block, std::size_t{3});

    // -------------------------------------------------------------------
    // Secondary index, dense on a key field (17.1.3).
    // Unordered data file; index ordered by key, one entry per record.
    // -------------------------------------------------------------------
    SecondaryIndex<long long> skey;
    skey.build_dense({{50, 0}, {10, 1}, {30, 2}, {20, 3}, {40, 4}});
    CHECK_EQ(skey.entry_count(), std::size_t{5});  // dense: one entry per record
    bool sfound = false;
    std::size_t sacc = 0;
    CHECK_EQ(skey.search_dense(30, sfound, sacc), std::size_t{2});
    CHECK(sfound);
    skey.search_dense(99, sfound, sacc);
    CHECK(!sfound);

    // Secondary index, option 3 on a nonkey field: value -> pool of record pointers.
    SecondaryIndex<long long> snonkey;
    snonkey.build_option3({{4, 100}, {4, 101}, {2, 200}, {6, 300}, {4, 102}, {6, 301}});
    CHECK_EQ(snonkey.value_count(), std::size_t{3});  // distinct values 2,4,6
    std::size_t oacc = 0;
    std::vector<std::size_t> pool = snonkey.search_option3(4, oacc);
    CHECK_EQ(pool.size(), std::size_t{3});  // records 100,101,102
    // Range retrieval unions the pools for values in [2,4].
    std::vector<std::size_t> rng = snonkey.range_option3(2, 4);
    CHECK_EQ(rng.size(), std::size_t{4});  // 100,101,102 (value 4) + 200 (value 2)
    CHECK_EQ(rng.front(), std::size_t{100});
    CHECK_EQ(rng.back(), std::size_t{200});

    // -------------------------------------------------------------------
    // Multilevel index and Algorithm 17.1 (17.2).
    // Base level: 7 entries over 7 data blocks (anchors 2,8,15,24,35,39,44),
    // fan-out 3. Blocks per level: 3, 1 -> t = 2.
    // -------------------------------------------------------------------
    MultilevelIndex<long long> mi;
    mi.build({{2, 0}, {8, 1}, {15, 2}, {24, 3}, {35, 4}, {39, 5}, {44, 6}}, /*fan_out=*/3);
    CHECK_EQ(mi.num_levels(), std::size_t{2});
    std::vector<std::size_t> mlevels = mi.blocks_per_level();
    CHECK_EQ(mlevels[0], std::size_t{3});  // base level: ceil(7/3) = 3 blocks
    CHECK_EQ(mlevels.back(), std::size_t{1});
    std::size_t macc = 0;
    CHECK_EQ(mi.search(37, macc), std::size_t{4});  // 35 <= 37 < 39 -> data block 4
    CHECK_EQ(macc, std::size_t{3});                 // t + 1 = 2 + 1
    CHECK_EQ(mi.search(2, macc), std::size_t{0});
    CHECK_EQ(mi.search(50, macc), std::size_t{6});  // past last anchor -> last data block

    return testing::summary("ordered_indexes");
}
