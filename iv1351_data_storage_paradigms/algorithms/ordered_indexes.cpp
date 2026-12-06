// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 17 "Indexing Structures for Files and Physical Database Design".
//
// Single-level and multilevel ordered indexes. Algorithms / results implemented here:
//   - Index sizing used by Examples 1-4 (pp. 605, 606, 609-611, 613-614):
//       blocking factor, number of blocks, binary-search cost, entry size Ri = V + P,
//       index blocking factor bfri = floor(B/Ri), number of index blocks bi,
//       fan-out fo, number of levels t = ceil(log_fo r1), blocks per level.      -> IndexSizing
//   - Primary index, sparse one entry per data block on the block anchor (17.1.1, p. 603-606).
//       Search rule K(i) <= K < K(i+1); overflow list + deletion markers.         -> PrimaryIndex
//   - Clustering index, one entry per distinct value of a nonkey ordering field,
//       plus the reserved block-cluster variant (17.1.2, p. 606-608).             -> ClusteringIndex
//   - Secondary index: dense on a key field, and option 3 on a nonkey field with
//       one entry per value pointing to a pool of record pointers; range by union
//       of the pools (17.1.3, p. 609-611).                                        -> SecondaryIndex
//   - Multilevel index built until the top fits in one block, and Algorithm 17.1
//       searching a nondense multilevel primary index with t levels (17.2, p. 613-616). -> MultilevelIndex
//
// Include-only module: no header file, only standard headers, no main().
#pragma once

#include <algorithm>
#include <cstddef>
#include <set>
#include <utility>
#include <vector>

namespace dbbook {
namespace ordered_index {

// ---------------------------------------------------------------------------
// Index sizing calculator (Examples 1-4, pp. 605-614).
// All members are static integer helpers using floor/ceil exactly as the book.
// ---------------------------------------------------------------------------
class IndexSizing {
public:
    static std::size_t floor_div(std::size_t a, std::size_t b) { return a / b; }
    static std::size_t ceil_div(std::size_t a, std::size_t b) { return (a + b - 1) / b; }

    // Smallest k with 2^k >= n, i.e. ceil(log2 n). ceil(log2 1) = 0.
    static std::size_t ceil_log2(std::size_t n) {
        if (n <= 1) return 0;
        std::size_t k = 0, v = 1;
        while (v < n) { v <<= 1; ++k; }
        return k;
    }

    // Data file: bfr = floor(B/R); b = ceil(r/bfr) (p. 605).
    static std::size_t blocking_factor(std::size_t block_size, std::size_t record_size) {
        return floor_div(block_size, record_size);
    }
    static std::size_t num_blocks(std::size_t records, std::size_t bfr) {
        return ceil_div(records, bfr);
    }
    // Binary search on an ordered file of `blocks` blocks: ceil(log2 blocks) (p. 605).
    static std::size_t binary_search_cost(std::size_t blocks) { return ceil_log2(blocks); }

    // Index entry size Ri = V + P (key width + pointer width) (p. 605).
    static std::size_t entry_size(std::size_t key_width, std::size_t pointer_width) {
        return key_width + pointer_width;
    }
    // Index blocking factor bfri = floor(B/Ri) (p. 605).
    static std::size_t index_blocking_factor(std::size_t block_size, std::size_t entry_width) {
        return floor_div(block_size, entry_width);
    }
    // Number of index blocks bi = ceil(ri/bfri) (p. 605).
    static std::size_t num_index_blocks(std::size_t entries, std::size_t bfri) {
        return ceil_div(entries, bfri);
    }
    // Searching through an index then one data block: ceil(log2 bi) + 1 (p. 605).
    static std::size_t index_search_cost(std::size_t index_blocks) {
        return ceil_log2(index_blocks) + 1;
    }

    // Slotted-page record capacity: floor((B - header) / (record + slot)) records/page.
    // Used by the course Quiz 5 cases. Deterministic choice: one slot entry per record.
    static std::size_t records_per_slotted_page(std::size_t block_size, std::size_t header,
                                                std::size_t record_size, std::size_t slot_size) {
        return floor_div(block_size - header, record_size + slot_size);
    }

    // Multilevel index (17.2, p. 613-614): fan-out fo = bfri.
    static std::size_t fan_out(std::size_t bfri) { return bfri; }

    // Number of levels t: build levels until one block remains (p. 614).
    // r1 = number of first-level index entries; each level has ceil(prev/fo) blocks.
    static std::size_t num_levels(std::size_t first_level_entries, std::size_t fo) {
        std::size_t entries = first_level_entries;
        std::size_t t = 0;
        std::size_t blocks = 0;
        do {
            blocks = ceil_div(entries, fo);
            ++t;
            entries = blocks;  // next level has one entry per block of this level
        } while (blocks > 1);
        return t;
    }

    // Blocks held at each level, base level first, top level (one block) last.
    static std::vector<std::size_t> blocks_per_level(std::size_t first_level_entries,
                                                     std::size_t fo) {
        std::vector<std::size_t> levels;
        std::size_t entries = first_level_entries;
        std::size_t blocks = 0;
        do {
            blocks = ceil_div(entries, fo);
            levels.push_back(blocks);
            entries = blocks;
        } while (blocks > 1);
        return levels;
    }

    // A multilevel search reads one block per level plus one data block: t + 1 (p. 614).
    static std::size_t multilevel_search_cost(std::size_t first_level_entries, std::size_t fo) {
        return num_levels(first_level_entries, fo) + 1;
    }
};

// ---------------------------------------------------------------------------
// Primary index (17.1.1, pp. 603-606).
// Sparse: one entry <K(i), P(i)> per data block, keyed on the block anchor
// (the first record of the block). Search rule: record with key K is in block
// P(i) where K(i) <= K < K(i+1).
// ---------------------------------------------------------------------------
template <class Key = long long>
class PrimaryIndex {
public:
    struct Entry {
        Key anchor;             // key of the block's first (anchor) record
        std::size_t block_ptr;  // block address
    };

    // Build over an ordered data file: a vector of blocks, each a sorted vector of keys.
    void build(std::vector<std::vector<Key>> ordered_blocks) {
        blocks_ = std::move(ordered_blocks);
        overflow_.assign(blocks_.size(), {});
        deleted_.clear();
        rebuild_entries();
    }

    std::size_t block_count() const { return blocks_.size(); }
    // One entry per block -> sparse / nondense index.
    std::size_t entry_count() const { return entries_.size(); }
    const std::vector<Entry>& entries() const { return entries_; }

    // Binary search for the largest i with K(i) <= K, then one data-block access.
    // Returns the block pointer; sets index_probes to the binary-search step count
    // and block_accesses to that plus the single data block (book counts accesses
    // against bi, but the small in-memory index here uses the probe count).
    std::size_t search_block(const Key& key, std::size_t& block_accesses) const {
        std::size_t lo = 0, hi = entries_.size();  // find first entry > key
        std::size_t probes = 0;
        while (lo < hi) {
            ++probes;
            std::size_t mid = lo + (hi - lo) / 2;
            if (entries_[mid].anchor <= key)
                lo = mid + 1;
            else
                hi = mid;
        }
        // lo is first entry with anchor > key; the containing block is lo-1.
        std::size_t idx = (lo == 0) ? 0 : lo - 1;
        block_accesses = probes + 1;  // + one data block access
        return entries_[idx].block_ptr;
    }

    // True if the record with `key` exists (not an overflow-only or deleted key).
    bool contains(const Key& key, std::size_t& block_accesses) const {
        std::size_t block = search_block(key, block_accesses);
        if (deleted_.count(key)) return false;
        const auto& b = blocks_[block];
        if (std::binary_search(b.begin(), b.end(), key)) return true;
        const auto& ov = overflow_[block];
        return std::find(ov.begin(), ov.end(), key) != ov.end();
    }

    // Insertion (p. 606): new records go into a per-block unordered overflow list so
    // that existing anchors do not move. If the key sorts before the block anchor it
    // becomes the new anchor and the index entry is updated (anchors change).
    void insert(const Key& key) {
        std::size_t dummy = 0;
        std::size_t block = search_block(key, dummy);
        deleted_.erase(key);
        if (key < blocks_[block].front()) {
            // New anchor: place at front of main block and refresh the index entry.
            blocks_[block].insert(blocks_[block].begin(), key);
            entries_[block].anchor = key;
        } else {
            overflow_[block].push_back(key);
        }
    }

    // Deletion (p. 606): handled with a deletion marker rather than moving records.
    void remove(const Key& key) { deleted_.insert(key); }
    bool is_deleted(const Key& key) const { return deleted_.count(key) != 0; }

private:
    std::vector<Entry> entries_;
    std::vector<std::vector<Key>> blocks_;
    std::vector<std::vector<Key>> overflow_;
    std::set<Key> deleted_;

    void rebuild_entries() {
        entries_.clear();
        for (std::size_t i = 0; i < blocks_.size(); ++i)
            entries_.push_back(Entry{blocks_[i].front(), i});
    }
};

// ---------------------------------------------------------------------------
// Clustering index (17.1.2, pp. 606-608).
// Nonkey ordering field: one entry per distinct value, pointing to the first
// data block that holds that value. Reserved-cluster variant gives each value
// its own block (or chain of blocks).
// ---------------------------------------------------------------------------
template <class Key = long long>
class ClusteringIndex {
public:
    struct Entry {
        Key value;
        std::size_t first_block;  // first data block holding this clustering value
    };

    // Build from an ordered (clustered) data file: blocks sorted on the clustering
    // field, values may repeat across records and blocks.
    void build(const std::vector<std::vector<Key>>& ordered_blocks) {
        entries_.clear();
        for (std::size_t i = 0; i < ordered_blocks.size(); ++i) {
            for (const Key& v : ordered_blocks[i]) {
                if (entries_.empty() || !(entries_.back().value == v))
                    entries_.push_back(Entry{v, i});
            }
        }
    }

    // One entry per distinct clustering value -> nondense.
    std::size_t entry_count() const { return entries_.size(); }
    const std::vector<Entry>& entries() const { return entries_; }

    // Binary search for the value, then one data-block access to the first block.
    // Returns the first block; sets found=false if the value is absent.
    std::size_t search_first_block(const Key& value, bool& found,
                                   std::size_t& block_accesses) const {
        std::size_t lo = 0, hi = entries_.size(), probes = 0;
        while (lo < hi) {
            ++probes;
            std::size_t mid = lo + (hi - lo) / 2;
            if (entries_[mid].value < value)
                lo = mid + 1;
            else
                hi = mid;
        }
        block_accesses = probes + 1;
        if (lo < entries_.size() && entries_[lo].value == value) {
            found = true;
            return entries_[lo].first_block;
        }
        found = false;
        return 0;
    }

    // Reserved-cluster variant (Figure 17.3): each distinct value gets a contiguous
    // cluster of blocks sized to hold all its records; clusters are laid out in order
    // and linked. Returns, per entry, the starting block of its cluster.
    void build_reserved(const std::vector<std::pair<Key, std::size_t>>& value_counts,
                         std::size_t records_per_block) {
        entries_.clear();
        cluster_blocks_.clear();
        std::size_t next_block = 0;
        for (const auto& vc : value_counts) {
            std::size_t blocks = IndexSizing::ceil_div(vc.second, records_per_block);
            if (blocks == 0) blocks = 1;  // always reserve at least one block
            entries_.push_back(Entry{vc.first, next_block});
            cluster_blocks_.push_back(blocks);
            next_block += blocks;
        }
    }
    // Number of blocks reserved for the i-th distinct value.
    std::size_t reserved_blocks(std::size_t entry_index) const {
        return cluster_blocks_[entry_index];
    }

private:
    std::vector<Entry> entries_;
    std::vector<std::size_t> cluster_blocks_;  // reserved blocks per entry (reserved variant)
};

// ---------------------------------------------------------------------------
// Secondary index (17.1.3, pp. 609-611).
// Dense on a key field: one entry <K, Pr> per record (block anchors cannot be
// used because the file is not ordered on this field). Option 3 on a nonkey
// field: one fixed-length entry per distinct value pointing to a pool of record
// pointers (a level of indirection); range queries union the pools.
// ---------------------------------------------------------------------------
template <class Key = long long>
class SecondaryIndex {
public:
    struct KeyEntry {
        Key key;
        std::size_t rec_ptr;
    };
    struct ValueEntry {
        Key value;
        std::vector<std::size_t> pointer_pool;  // indirection block of record pointers
    };

    // Dense key index: one entry per record, ordered by key.
    void build_dense(std::vector<std::pair<Key, std::size_t>> records) {
        std::sort(records.begin(), records.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        key_entries_.clear();
        for (const auto& r : records) key_entries_.push_back(KeyEntry{r.first, r.second});
    }

    std::size_t entry_count() const { return key_entries_.size(); }
    const std::vector<KeyEntry>& key_entries() const { return key_entries_; }

    // Binary search a unique secondary key; returns the record pointer, found=false if absent.
    std::size_t search_dense(const Key& key, bool& found, std::size_t& block_accesses) const {
        std::size_t lo = 0, hi = key_entries_.size(), probes = 0;
        while (lo < hi) {
            ++probes;
            std::size_t mid = lo + (hi - lo) / 2;
            if (key_entries_[mid].key < key)
                lo = mid + 1;
            else
                hi = mid;
        }
        block_accesses = probes + 1;
        if (lo < key_entries_.size() && key_entries_[lo].key == key) {
            found = true;
            return key_entries_[lo].rec_ptr;
        }
        found = false;
        return 0;
    }

    // Option 3 (nonkey): one fixed-length entry per distinct value; each value points
    // to a pool of record pointers. Nondense in values.
    void build_option3(const std::vector<std::pair<Key, std::size_t>>& records) {
        value_entries_.clear();
        std::vector<std::pair<Key, std::size_t>> sorted(records);
        std::sort(sorted.begin(), sorted.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& r : sorted) {
            if (value_entries_.empty() || !(value_entries_.back().value == r.first))
                value_entries_.push_back(ValueEntry{r.first, {}});
            value_entries_.back().pointer_pool.push_back(r.second);
        }
    }

    std::size_t value_count() const { return value_entries_.size(); }
    const std::vector<ValueEntry>& value_entries() const { return value_entries_; }

    // Equality retrieval on the nonkey value: returns the pool of record pointers.
    std::vector<std::size_t> search_option3(const Key& value, std::size_t& block_accesses) const {
        std::size_t lo = 0, hi = value_entries_.size(), probes = 0;
        while (lo < hi) {
            ++probes;
            std::size_t mid = lo + (hi - lo) / 2;
            if (value_entries_[mid].value < value)
                lo = mid + 1;
            else
                hi = mid;
        }
        block_accesses = probes + 1;  // index search + one indirection block
        if (lo < value_entries_.size() && value_entries_[lo].value == value)
            return value_entries_[lo].pointer_pool;
        return {};
    }

    // Range retrieval V1 <= K <= V2: union of the pointer pools for V1..V2 (p. 611).
    std::vector<std::size_t> range_option3(const Key& lo_val, const Key& hi_val) const {
        std::vector<std::size_t> result;
        for (const auto& e : value_entries_) {
            if (!(e.value < lo_val) && !(hi_val < e.value))
                result.insert(result.end(), e.pointer_pool.begin(), e.pointer_pool.end());
        }
        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

private:
    std::vector<KeyEntry> key_entries_;
    std::vector<ValueEntry> value_entries_;
};

// ---------------------------------------------------------------------------
// Multilevel index (17.2, pp. 613-616).
// Builds levels until the top fits in one block, then searches with Algorithm 17.1
// (searching a nondense multilevel primary index with t levels).
// ---------------------------------------------------------------------------
template <class Key = long long>
class MultilevelIndex {
public:
    struct Entry {
        Key key;                // anchor key (first key of the block it points to)
        std::size_t ptr;        // base level: data block; upper levels: next-lower block
    };
    using Block = std::vector<Entry>;

    // Build from the base (first) level: one entry per data block with distinct keys.
    // Entries are grouped fo per index block; each higher level has one entry per block
    // of the level below, keyed on that block's first (anchor) key.
    void build(std::vector<Entry> first_level, std::size_t fan_out) {
        fo_ = fan_out;
        levels_.clear();
        levels_.push_back(group(first_level, fo_));  // base level = level 0 here
        while (levels_.back().size() > 1) {
            const std::vector<Block>& below = levels_.back();
            std::vector<Entry> up;
            for (std::size_t i = 0; i < below.size(); ++i)
                up.push_back(Entry{below[i].front().key, i});
            levels_.push_back(group(up, fo_));
        }
    }

    std::size_t num_levels() const { return levels_.size(); }
    std::vector<std::size_t> blocks_per_level() const {
        std::vector<std::size_t> v;
        for (const auto& lvl : levels_) v.push_back(lvl.size());
        return v;  // base level first, top (1 block) last
    }

    // Algorithm 17.1 (p. 616): search a nondense multilevel primary index with t levels.
    //   p <- address of top-level block of index
    //   for j <- t step -1 to 1: read block p; find i with Kj(i) <= K < Kj(i+1); p <- Pj(i)
    //   read data block p
    // Returns the data block pointer; block_accesses = t + 1.
    std::size_t search(const Key& key, std::size_t& block_accesses) const {
        std::size_t t = levels_.size();
        std::size_t p = 0;  // start at the single top-level block
        for (std::size_t level = t; level >= 1; --level) {
            const Block& block = levels_[level - 1][p];
            // find entry i such that K(i) <= K < K(i+1); last entry: K(i) <= K suffices
            std::size_t i = 0;
            for (std::size_t j = 0; j < block.size(); ++j) {
                if (block[j].key <= key)
                    i = j;
                else
                    break;
            }
            p = block[i].ptr;  // pointer into the next lower level, or a data block at level 1
        }
        block_accesses = t + 1;  // one block per level + one data block
        return p;
    }

private:
    std::vector<std::vector<Block>> levels_;  // levels_[0] = base, levels_.back() = top
    std::size_t fo_ = 0;

    // Group a flat list of entries into blocks of at most `fo` entries.
    static std::vector<Block> group(const std::vector<Entry>& entries, std::size_t fo) {
        std::vector<Block> blocks;
        Block cur;
        for (const Entry& e : entries) {
            cur.push_back(e);
            if (cur.size() == fo) {
                blocks.push_back(cur);
                cur.clear();
            }
        }
        if (!cur.empty()) blocks.push_back(cur);
        if (blocks.empty()) blocks.push_back(Block{});
        return blocks;
    }
};

}  // namespace ordered_index
}  // namespace dbbook
