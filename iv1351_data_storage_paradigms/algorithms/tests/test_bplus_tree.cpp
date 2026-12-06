#include "../bplus_tree.cpp"
#include "testing.cpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <random>
#include <string>
#include <vector>

using Tree = dbbook::bplus::BPlusTree<int, int>;

static int pr(const int& k) { return 100 + k; }  // data pointer used throughout: Pr = 100 + K

// Example 6 (p. 624) and Example 7 (p. 625).
static void testExamples6And7() {
    // Example 6: V = 9, B = 512, Pr = 7, P = 6.
    // (p * 6) + ((p - 1) * 9) <= 512  =>  p = 34
    CHECK_EQ(dbbook::bplus::internalOrder(512, 6, 9), std::size_t{34});
    // (p_leaf * (7 + 9)) + 6 <= 512, i.e. 16 * p_leaf <= 506  =>  p_leaf = 31
    CHECK_EQ(dbbook::bplus::leafOrder(512, 7, 9, 6), std::size_t{31});

    // Example 7: 69% full -> about 23 pointers (22 values) per internal node and about
    // 21 data record pointers per leaf.
    CHECK_EQ(dbbook::bplus::averageTreePointers(34, 0.69), std::size_t{23});
    CHECK_EQ(dbbook::bplus::averageTreePointers(31, 0.69), std::size_t{21});
    const auto rows = dbbook::bplus::capacityByLevel(34, 31, 0.69, 3);
    CHECK_EQ(rows.size(), std::size_t{4});
    // Root: 1 node, 22 key entries, 23 pointers
    CHECK_EQ(rows[0].nodes, std::size_t{1});
    CHECK_EQ(rows[0].keyEntries, std::size_t{22});
    CHECK_EQ(rows[0].treePointers, std::size_t{23});
    // Level 1: 23 nodes, 506 key entries, 529 pointers
    CHECK_EQ(rows[1].nodes, std::size_t{23});
    CHECK_EQ(rows[1].keyEntries, std::size_t{506});
    CHECK_EQ(rows[1].treePointers, std::size_t{529});
    // Level 2: 529 nodes, 11,638 key entries, 12,167 pointers
    CHECK_EQ(rows[2].nodes, std::size_t{529});
    CHECK_EQ(rows[2].keyEntries, std::size_t{11638});
    CHECK_EQ(rows[2].treePointers, std::size_t{12167});
    // Leaf level: 12,167 nodes, 255,507 data record pointers (12,167 * 21)
    CHECK_EQ(rows[3].nodes, std::size_t{12167});
    CHECK_EQ(rows[3].dataPointers, std::size_t{255507});
    // "a three-level B+-tree holds up to 255,507 record pointers" vs 65,535 for the B-tree.
    CHECK_EQ(dbbook::bplus::averageRecordPointers(34, 31, 0.69, 3), std::size_t{255507});
}

// Figure 17.12 (p. 628): insertion in a B+-tree with p = 3 and p_leaf = 2,
// insertion sequence 8, 5, 1, 7, 3, 12, 9, 6 (Algorithm 17.3).
static Tree figure17_12() {
    Tree t(3, 2);
    for (int k : {8, 5, 1, 7, 3, 12, 9, 6}) t.insert(k, pr(k));
    return t;
}

static void testFigure17_12() {
    Tree t(3, 2);
    CHECK_EQ(t.toString(), std::string("[]"));
    const int seq[] = {8, 5, 1, 7, 3, 12, 9, 6};
    const char* expected[] = {
        "[8]",
        "[5 8]",                                       // drawn first in the figure
        // Insert 1: overflow (new level). temp = 1 5 8, j = ceil(3/2) = 2: [1 5] keeps two
        // entries, [8] gets the rest, K2 = 5 is copied up into a new root.
        "[5] | [1 5] [8]",
        // Insert 7
        "[5] | [1 5] [7 8]",
        // Insert 3: overflow (split). [1 3] [5], K = 3 inserted into the root, not full.
        "[3 5] | [1 3] [5] [7 8]",
        // Insert 12: overflow (split, propagates, new level). Leaf [7 8 12] -> [7 8] [12],
        // K = 8 goes to the full root [3 5]; temp = <P1 3 P2 5 P3 8 P4>, j = floor(4/2) = 2:
        // n = <P1 3 P2>, new = <P3 8 P4>, K2 = 5 moves up into a new root.
        "[5] | [3] [8] | [1 3] [5] [7 8] [12]",
        // Insert 9
        "[5] | [3] [8] | [1 3] [5] [7 8] [9 12]",
        // Insert 6: overflow (split, propagates). Leaf [6 7 8] -> [6 7] [8]; K = 7 is
        // propagated to the parent [8], which has room, so no further split. (The caption
        // says "propagates" because the new value is passed up to the parent; by
        // Algorithm 17.3 the parent with 2 < p pointers is not full, and the drawn final
        // tree has internal node "7 8", agreeing with this.)
        "[5] | [3] [7 8] | [1 3] [5] [6 7] [8] [9 12]",
    };
    for (std::size_t s = 0; s < 8; ++s) {
        CHECK(t.insert(seq[s], pr(seq[s])));
        CHECK_EQ(t.toString(), std::string(expected[s]));
        CHECK(t.checkInvariants());
    }
    CHECK(!t.insert(5, 0));  // Algorithm 17.3: "record already in file; cannot insert"
    CHECK_EQ(t.size(), std::size_t{8});
    CHECK_EQ(t.height(), std::size_t{3});

    // p. 627: every key exists at the leaf level; the leaf chain gives them in order.
    CHECK(t.leafChainKeys() == std::vector<int>({1, 3, 5, 6, 7, 8, 9, 12}));

    // Algorithm 17.2: every search reads one block per level.
    for (int k : {1, 3, 5, 6, 7, 8, 9, 12}) {
        const auto r = t.search(k);
        CHECK(r.found);
        CHECK_EQ(r.dataPointer, pr(k));
        // Course convention: the cost of a point lookup on disk equals the tree height.
        CHECK_EQ(r.blockAccesses, t.height());
    }
    const auto miss = t.search(4);
    CHECK(!miss.found);
    CHECK_EQ(miss.blockAccesses, std::size_t{3});

    // Range search 3..8 using Pnext: root, [3], leaf [1 3], then leaves [5] [6 7] [8].
    const auto range = t.rangeSearch(3, 8);
    CHECK_EQ(range.entries.size(), std::size_t{5});
    std::string got;
    for (const auto& e : range.entries) got += std::to_string(e.first) + ":" + std::to_string(e.second) + " ";
    CHECK_EQ(got, std::string("3:103 5:105 6:106 7:107 8:108 "));
    CHECK_EQ(range.blockAccesses, std::size_t{6});
    CHECK_EQ(t.rangeSearch(10, 11).entries.size(), std::size_t{0});
    CHECK_EQ(t.rangeSearch(0, 100).entries.size(), std::size_t{8});
}

// Figure 17.13 (p. 630): deletion sequence 5, 12, 9 with p = 3, p_leaf = 2.
// The tree the figure starts from is not the result of Figure 17.12: it holds 1 5 6 7 8 9 12
// (no 3) and its root is 7. Reconstructed from the flattened figure and the rule "every
// value appearing in an internal node also appears as the rightmost value in the leaf
// level of the subtree pointed at by the tree pointer to the left of the value" (p. 627):
//   root [7]; internal [1 6] and [9]; leaves [1] [5 6] [7] [8 9] [12].
// The book does not say how it was built (its leftmost leaf [1] holds one entry, which no
// insertion sequence alone produces since a leaf split keeps 2 entries on the left), so it
// is loaded with fromLevels.
static void testFigure17_13() {
    Tree t = Tree::fromLevels(3, 2, {{{7}}, {{1, 6}, {9}}, {{1}, {5, 6}, {7}, {8, 9}, {12}}}, pr);
    CHECK_EQ(t.toString(), std::string("[7] | [1 6] [9] | [1] [5 6] [7] [8 9] [12]"));
    CHECK(t.checkInvariants());
    CHECK_EQ(t.size(), std::size_t{7});

    // Delete 5: the leaf keeps 6, no underflow, 5 is not in an internal node.
    CHECK(t.remove(5));
    CHECK_EQ(t.toString(), std::string("[7] | [1 6] [9] | [1] [6] [7] [8 9] [12]"));
    CHECK(t.checkInvariants());

    // Delete 12: underflow (redistribute). The left sibling [8 9] gives 9; the separator
    // becomes 8, the new rightmost value of the left leaf.
    CHECK(t.remove(12));
    CHECK_EQ(t.toString(), std::string("[7] | [1 6] [8] | [1] [6] [7] [8] [9]"));
    CHECK(t.checkInvariants());

    // Delete 9: underflow (merge with left, redistribute). The empty leaf is merged with
    // its left sibling [8]; the parent is left with one pointer and takes the leaf [7]
    // from its left sibling [1 6]: 7 comes down from the root and 6 goes up.
    CHECK(t.remove(9));
    CHECK_EQ(t.toString(), std::string("[6] | [1] [7] | [1] [6] [7] [8]"));
    CHECK(t.checkInvariants());
    CHECK(t.leafChainKeys() == std::vector<int>({1, 6, 7, 8}));
    CHECK(!t.remove(9));

    // Beyond the figure: deleting 8 makes both internal nodes merge, the root is left with
    // one pointer and the tree loses a level (p. 629: "This can propagate and reduce the
    // tree levels").
    CHECK(t.remove(8));
    CHECK_EQ(t.toString(), std::string("[1 6] | [1] [6] [7]"));
    CHECK_EQ(t.height(), std::size_t{2});
    CHECK(t.checkInvariants());
    CHECK(t.remove(1));  // leftmost leaf empties; right sibling [6] has no spare: merge
    CHECK_EQ(t.toString(), std::string("[6] | [6] [7]"));
    CHECK(t.remove(6));  // internal copy of 6 has no value to its left; merge removes it
    CHECK_EQ(t.toString(), std::string("[7]"));
    CHECK_EQ(t.height(), std::size_t{1});
    CHECK(t.remove(7));
    CHECK_EQ(t.toString(), std::string("[]"));
    CHECK(t.empty());
    CHECK(t.checkInvariants());
}

// The same deletion sequence 5, 12, 9 applied to the Figure 17.12 result. The book does not
// draw these trees; they follow the rules of p. 629 as implemented.
static void testDeleteFromFigure17_12() {
    Tree t = figure17_12();
    // Delete 5: leaf [5] empties; 5 is also in the root and is replaced by the value to its
    // left, 3; the left sibling [1 3] gives 3, separator becomes 1.
    CHECK(t.remove(5));
    CHECK_EQ(t.toString(), std::string("[3] | [1] [7 8] | [1] [3] [6 7] [8] [9 12]"));
    CHECK(t.checkInvariants());
    CHECK(t.remove(12));
    CHECK_EQ(t.toString(), std::string("[3] | [1] [7 8] | [1] [3] [6 7] [8] [9]"));
    CHECK(t.checkInvariants());
    // Delete 9: the left sibling [8] has no spare entry and there is no right sibling: merge.
    CHECK(t.remove(9));
    CHECK_EQ(t.toString(), std::string("[3] | [1] [7] | [1] [3] [6 7] [8]"));
    CHECK(t.checkInvariants());
}

// fromLevels rejects drawings that violate the definition.
static void testFromLevelsValidation() {
    bool threw = false;
    try {
        Tree::fromLevels(3, 2, {{{5}}, {{1, 5}, {8}}}, pr);  // valid: tree after "Insert 1"
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(!threw);
    threw = false;
    try {
        Tree::fromLevels(3, 2, {{{4}}, {{1, 5}, {8}}}, pr);  // 5 lies right of separator 4
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    threw = false;
    try {
        Tree::fromLevels(3, 2, {{{5}}, {{1, 5}, {8}, {9}}}, pr);  // too many leaves
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

// Randomized: many inserts and deletes for several (p, p_leaf); after every operation check
// the definition (sorted leaves, all leaves at one level, occupancy bounds, leaf chain covers
// all keys, internal values are rightmost leaf values of their left subtrees), and that
// search finds exactly the inserted keys at a cost equal to the height.
static void testRandomized() {
    std::mt19937 rng(1351);
    bool invariantsOk = true, searchOk = true, chainOk = true, costOk = true, rangeOk = true;
    for (std::size_t p = 3; p <= 7; ++p) {
        for (std::size_t pLeaf = 2; pLeaf <= 6; ++pLeaf) {
            Tree t(p, pLeaf);
            std::map<int, int> ref;
            std::vector<int> keys(300);
            for (int i = 0; i < 300; ++i) keys[static_cast<std::size_t>(i)] = i * 2;
            std::shuffle(keys.begin(), keys.end(), rng);
            for (int k : keys) {
                const int v = static_cast<int>(rng() % 100000);
                if (t.insert(k, v) != ref.emplace(k, v).second) searchOk = false;
                if (!t.checkInvariants()) invariantsOk = false;
            }
            std::shuffle(keys.begin(), keys.end(), rng);
            for (std::size_t i = 0; i < keys.size(); ++i) {
                if (i % 4 == 3) continue;  // keep a quarter
                if (!t.remove(keys[i])) searchOk = false;
                ref.erase(keys[i]);
                if (t.remove(keys[i] + 1)) searchOk = false;  // odd keys were never inserted
                if (!t.checkInvariants()) invariantsOk = false;
            }
            // Reinsert some, mixing growth and shrinkage.
            for (std::size_t i = 0; i < keys.size(); i += 5) {
                const int v = static_cast<int>(rng() % 100000);
                if (t.insert(keys[i], v) != ref.emplace(keys[i], v).second) searchOk = false;
                if (!t.checkInvariants()) invariantsOk = false;
            }
            if (t.size() != ref.size()) searchOk = false;
            for (int k = -1; k <= 601; ++k) {
                const auto r = t.search(k);
                const auto it = ref.find(k);
                if (r.found != (it != ref.end())) searchOk = false;
                if (r.found && r.dataPointer != it->second) searchOk = false;
                if (r.blockAccesses != t.height()) costOk = false;  // course convention
            }
            std::vector<int> expected;
            for (const auto& e : ref) expected.push_back(e.first);
            if (t.leafChainKeys() != expected) chainOk = false;
            for (int lo = 0; lo < 600; lo += 37) {
                const int hi = lo + 50;
                std::size_t n = 0;
                for (const auto& e : ref)
                    if (e.first >= lo && e.first <= hi) ++n;
                const auto rr = t.rangeSearch(lo, hi);
                if (rr.entries.size() != n) rangeOk = false;
                for (const auto& e : rr.entries)
                    if (ref.count(e.first) == 0 || ref.at(e.first) != e.second) rangeOk = false;
            }
            for (const auto& e : ref) t.remove(e.first);
            if (!t.empty() || t.height() != 1 || !t.checkInvariants()) invariantsOk = false;
        }
    }
    CHECK(invariantsOk);
    CHECK(searchOk);
    CHECK(chainOk);
    CHECK(costOk);
    CHECK(rangeOk);
}

int main() {
    testExamples6And7();
    testFigure17_12();
    testFigure17_13();
    testDeleteFromFigure17_12();
    testFromLevelsValidation();
    testRandomized();
    return testing::summary("bplus_tree");
}
