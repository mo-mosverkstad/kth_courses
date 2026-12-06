#include "../btree.cpp"
#include "testing.cpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <random>
#include <string>
#include <vector>

using dbbook::btree::BTree;

// Example 5 and the B-tree order (Section 17.3.1, pp. 621-622, 624).
static void testOrderAndExample5() {
    // Node of order p: p tree pointers, p - 1 data pointers, p - 1 search values (p. 621).
    // With B = 512, P = 6, Pr = 7, V = 9: 6p + 16(p - 1) <= 512, i.e. 22p <= 528, so the
    // plain inequality gives p = 24. The 7th edition only states p = 23 (Example 5, p. 621;
    // "the value of 23 for the B-tree", p. 624) and leaves the computation to the reader.
    // p = 23 results once node bookkeeping is reserved in the block, which the book says to
    // do (p. 621: "the number of entries q in the node and a pointer to the parent node").
    // Reserving one parent pointer (6 bytes): 22p <= 522 gives p = 23.
    CHECK_EQ(dbbook::btree::orderFromBlockSize(512, 6, 7, 9), std::size_t{24});
    CHECK_EQ(dbbook::btree::orderFromBlockSize(512, 6, 7, 9, 6), std::size_t{23});

    // Example 5 (pp. 621-622): p = 23, 69% full -> about 16 pointers and 15 values per node.
    CHECK_EQ(dbbook::btree::averageTreePointers(23, 0.69), std::size_t{16});
    const auto rows = dbbook::btree::capacityByLevel(23, 0.69, 3);
    CHECK_EQ(rows.size(), std::size_t{4});
    // Root: 1 node, 15 key entries, 16 pointers
    CHECK_EQ(rows[0].nodes, std::size_t{1});
    CHECK_EQ(rows[0].keyEntries, std::size_t{15});
    CHECK_EQ(rows[0].treePointers, std::size_t{16});
    // Level 1: 16 nodes, 240 key entries, 256 pointers
    CHECK_EQ(rows[1].nodes, std::size_t{16});
    CHECK_EQ(rows[1].keyEntries, std::size_t{240});
    CHECK_EQ(rows[1].treePointers, std::size_t{256});
    // Level 2: 256 nodes, 3,840 key entries, 4,096 pointers
    CHECK_EQ(rows[2].nodes, std::size_t{256});
    CHECK_EQ(rows[2].keyEntries, std::size_t{3840});
    CHECK_EQ(rows[2].treePointers, std::size_t{4096});
    // Level 3: 4,096 nodes, 61,440 key entries (no pointer column in the book)
    CHECK_EQ(rows[3].nodes, std::size_t{4096});
    CHECK_EQ(rows[3].keyEntries, std::size_t{61440});
    CHECK_EQ(rows[3].treePointers, std::size_t{0});
    // "a two-level B-tree ... holds 3,840 + 240 + 15 = 4,095 entries on the average;
    //  a three-level B-tree holds 65,535 entries on the average" (p. 622).
    CHECK_EQ(dbbook::btree::averageEntries(23, 0.69, 2), std::size_t{4095});
    CHECK_EQ(dbbook::btree::averageEntries(23, 0.69, 3), std::size_t{65535});
}

// Figure 17.10(b) (p. 621): B-tree of order p = 3, values inserted 8, 5, 1, 7, 3, 12, 9, 6.
// The book draws only the final tree; the intermediate trees follow the insertion rule of
// p. 620 (a full node splits, the middle value moves up, the root split adds a level).
static void testFigure17_10() {
    BTree<int, int> t(3);
    CHECK(t.empty());
    CHECK_EQ(t.toString(), std::string("[]"));
    const int seq[] = {8, 5, 1, 7, 3, 12, 9, 6};
    const char* expected[] = {
        "[8]",
        "[5 8]",
        "[5] | [1] [8]",                    // root full with p - 1 = 2 values: splits, 5 stays in root
        "[5] | [1] [7 8]",
        "[5] | [1 3] [7 8]",
        "[5 8] | [1 3] [7] [12]",           // [7 8 12] splits, middle 8 moves to the parent
        "[5 8] | [1 3] [7] [9 12]",
        "[5 8] | [1 3] [6 7] [9 12]",       // Figure 17.10(b)
    };
    for (std::size_t s = 0; s < 8; ++s) {
        CHECK(t.insert(seq[s], 100 + seq[s]));  // data pointer Pr = 100 + K
        CHECK_EQ(t.toString(), std::string(expected[s]));
        CHECK(t.checkInvariants());
    }
    CHECK_EQ(t.size(), std::size_t{8});
    CHECK_EQ(t.height(), std::size_t{2});
    CHECK(!t.insert(7, 0));  // key field: duplicate rejected
    CHECK_EQ(t.size(), std::size_t{8});

    // Search (condition 3, p. 620): values in internal nodes are found without reaching a leaf.
    auto r = t.search(5);
    CHECK(r.found);
    CHECK_EQ(r.dataPointer, 105);
    CHECK_EQ(r.blockAccesses, std::size_t{1});
    r = t.search(6);
    CHECK(r.found);
    CHECK_EQ(r.dataPointer, 106);
    CHECK_EQ(r.blockAccesses, std::size_t{2});
    r = t.search(4);
    CHECK(!r.found);
    // Course convention: the cost of a point lookup on disk equals the tree height
    // (for a B-tree this is the worst case: unsuccessful searches and values in leaves).
    CHECK_EQ(r.blockAccesses, t.height());
}

// Deletion (p. 621). The book gives no B-tree deletion example; these steps follow the
// rule implemented in BTree::remove (predecessor replacement, redistribute left then right,
// else merge) starting from Figure 17.10(b).
static void testDeletion() {
    BTree<int, int> t(3);
    for (int k : {8, 5, 1, 7, 3, 12, 9, 6}) t.insert(k, 100 + k);
    CHECK(!t.remove(4));
    CHECK(t.remove(5));  // internal value: replaced by its predecessor 3
    CHECK_EQ(t.toString(), std::string("[3 8] | [1] [6 7] [9 12]"));
    CHECK(t.remove(1));  // leaf underflow, no left sibling: redistribute with the right one
    CHECK_EQ(t.toString(), std::string("[6 8] | [3] [7] [9 12]"));
    CHECK(t.remove(7));  // left sibling has no spare value: redistribute with the right one
    CHECK_EQ(t.toString(), std::string("[6 9] | [3] [8] [12]"));
    CHECK(t.remove(12));  // no spare value in the left sibling, no right sibling: merge
    CHECK_EQ(t.toString(), std::string("[6] | [3] [8 9]"));
    CHECK(t.remove(3));
    CHECK_EQ(t.toString(), std::string("[8] | [6] [9]"));
    CHECK(t.remove(6));  // merge empties the root: the tree loses a level
    CHECK_EQ(t.toString(), std::string("[8 9]"));
    CHECK_EQ(t.height(), std::size_t{1});
    CHECK(t.checkInvariants());
    CHECK(t.search(9).found);
    CHECK_EQ(t.search(9).dataPointer, 109);
    CHECK(t.remove(8));
    CHECK(t.remove(9));
    CHECK_EQ(t.toString(), std::string("[]"));
    CHECK(t.empty());
    CHECK(t.checkInvariants());
}

// Randomized: insert and delete many keys for several orders p and check the B-tree
// definition after every operation, plus search results against a reference map.
static void testRandomized() {
    std::mt19937 rng(17);
    bool invariantsOk = true, searchOk = true, orderOk = true, costOk = true;
    for (std::size_t p = 3; p <= 8; ++p) {
        BTree<int, int> t(p);
        std::map<int, int> ref;
        std::vector<int> keys(400);
        for (int i = 0; i < 400; ++i) keys[static_cast<std::size_t>(i)] = i * 3;
        std::shuffle(keys.begin(), keys.end(), rng);
        for (int k : keys) {
            const int v = static_cast<int>(rng() % 100000);
            if (t.insert(k, v) != ref.emplace(k, v).second) searchOk = false;
            if (!t.checkInvariants()) invariantsOk = false;
        }
        // Delete two thirds in random order, with some absent keys mixed in.
        std::shuffle(keys.begin(), keys.end(), rng);
        for (std::size_t i = 0; i < keys.size(); ++i) {
            if (i % 3 == 2) continue;
            if (!t.remove(keys[i])) searchOk = false;
            ref.erase(keys[i]);
            if (t.remove(keys[i] + 1)) searchOk = false;  // never inserted
            if (!t.checkInvariants()) invariantsOk = false;
        }
        if (t.size() != ref.size()) searchOk = false;
        for (int k = -1; k <= 1200; ++k) {
            const auto r = t.search(k);
            const auto it = ref.find(k);
            if (r.found != (it != ref.end())) searchOk = false;
            if (r.found && r.dataPointer != it->second) searchOk = false;
            if (r.blockAccesses > t.height()) costOk = false;
            if (!r.found && r.blockAccesses != t.height()) costOk = false;  // course convention
        }
        std::vector<int> expected;
        for (const auto& e : ref) expected.push_back(e.first);
        if (t.keysInOrder() != expected) orderOk = false;
        // Delete the rest: back to a single empty root.
        for (const auto& e : ref) t.remove(e.first);
        if (!t.empty() || t.height() != 1 || !t.checkInvariants()) invariantsOk = false;
    }
    CHECK(invariantsOk);
    CHECK(searchOk);
    CHECK(orderOk);
    CHECK(costOk);
}

int main() {
    testOrderAndExample5();
    testFigure17_10();
    testDeletion();
    testRandomized();
    return testing::summary("btree");
}
