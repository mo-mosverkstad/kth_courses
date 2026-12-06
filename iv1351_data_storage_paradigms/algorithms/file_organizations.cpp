// ============================================================================
// file_organizations.cpp
//
// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 16 - Disk Storage, Basic File Structures, Hashing.
//
// Algorithms / formulas implemented here:
//   - Section 16.2    (p. 552) Disk block access cost model (seek + rotational
//                              delay + block transfer; random vs consecutive).
//   - Section 16.4.3  (p. 563) Blocking factor bfr = floor(B/R), unused space,
//                              and spanned organisation.
//   - Section 16.4.3  (p. 564) Number of blocks b = ceil(r/bfr).
//   - Section 16.6    (p. 568) Relative/direct file record position.
//   - IV1351 course   (notes)  Slotted-page records-per-page (course convention,
//                              NOT the book) - Graded/Non-graded Quiz 3.
//   - Section 16.6    (pp. 567-568) Heap (unordered) file: append insert,
//                              linear search (b/2 found, b not found), deletion
//                              markers, periodic reorganization.
//   - Section 16.7    (p. 570) Ordered (sorted) file, ordering field/key.
//   - Algorithm 16.1  (p. 570) Binary search on an ordering key of a disk file.
//   - Section 16.7    (p. 571) Insertion via overflow (transaction) file and
//                              merge, deletion with markers.
//   - Table 16.3      (p. 572) Average block accesses: heap b/2, ordered b/2,
//                              ordered binary search log2(b).
// ============================================================================
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace dbbook {
namespace files {

// ----------------------------------------------------------------------------
// Section 16.2 (p. 552): cost of locating and transferring disk blocks.
// Access time of one random block = seek time + rotational delay + transfer.
// Consecutive blocks on one track/cylinder pay seek + rotational delay only
// once; every further block costs just a block transfer.
// ----------------------------------------------------------------------------
class DiskAccessCost {
 public:
  // All times are in milliseconds.
  double seek_time_ms;
  double rotational_delay_ms;
  double block_transfer_ms;

  DiskAccessCost(double seek_ms, double rotational_ms, double transfer_ms)
      : seek_time_ms(seek_ms),
        rotational_delay_ms(rotational_ms),
        block_transfer_ms(transfer_ms) {}

  // Average rotational delay is the time for half a revolution (p. 552):
  // one revolution = 60/rpm seconds = 60000/rpm ms; average delay is half.
  static double averageRotationalDelayMs(double rpm) {
    return (60000.0 / rpm) / 2.0;
  }

  // One arbitrary (random) block: seek + rotational delay + transfer (p. 552).
  double randomBlockAccessMs() const {
    return seek_time_ms + rotational_delay_ms + block_transfer_ms;
  }

  // n consecutive blocks: seek and rotational delay are paid once, then each
  // block (including the first) is transferred (p. 552).
  double consecutiveBlocksAccessMs(std::size_t n) const {
    if (n == 0) return 0.0;
    return seek_time_ms + rotational_delay_ms +
           static_cast<double>(n) * block_transfer_ms;
  }
};

// ----------------------------------------------------------------------------
// Section 16.4.3 (pp. 563-564): record blocking and spanned/unspanned records,
// plus the IV1351 slotted-page convention.
// ----------------------------------------------------------------------------
class RecordBlocking {
 public:
  // bfr = floor(B / R), records per block for fixed-length unspanned records,
  // B >= R (p. 563).
  static std::size_t blockingFactor(std::size_t block_size_B,
                                    std::size_t record_size_R) {
    return block_size_B / record_size_R;  // integer division = floor
  }

  // Unused space per block = B - (bfr * R) bytes (p. 563).
  static std::size_t unusedSpacePerBlock(std::size_t block_size_B,
                                         std::size_t record_size_R) {
    const std::size_t bfr = blockingFactor(block_size_B, record_size_R);
    return block_size_B - bfr * record_size_R;
  }

  // b = ceil(r / bfr) blocks for r records (p. 564).
  static std::size_t numberOfBlocks(std::size_t num_records_r,
                                    std::size_t bfr) {
    if (bfr == 0) return 0;
    return (num_records_r + bfr - 1) / bfr;  // ceiling division
  }

  // Spanned organisation (p. 563): records may cross block boundaries, with a
  // block pointer at the end of a block. Simplest deterministic model: records
  // are packed contiguously into the data area of each block, with pointer_size
  // bytes reserved per block for the "rest-of-record" pointer. Blocks needed is
  // ceil(total record bytes / usable bytes per block). (The book leaves the
  // exact accounting open; this is the simplest consistent choice.)
  static std::size_t spannedNumberOfBlocks(std::size_t num_records_r,
                                           std::size_t record_size_R,
                                           std::size_t block_size_B,
                                           std::size_t pointer_size_P) {
    const std::size_t usable = block_size_B - pointer_size_P;
    const std::size_t total_bytes = num_records_r * record_size_R;
    if (usable == 0) return 0;
    return (total_bytes + usable - 1) / usable;  // ceiling division
  }

  // Relative/direct file (p. 568): record i lives in block floor(i / bfr) and
  // is the (i mod bfr)-th record in that block.
  static std::size_t relativeBlockOf(std::size_t record_index_i,
                                     std::size_t bfr) {
    return record_index_i / bfr;
  }
  static std::size_t relativeSlotOf(std::size_t record_index_i,
                                    std::size_t bfr) {
    return record_index_i % bfr;
  }

  // IV1351 course convention (NOT in the book): slotted pages charge each
  // record its size plus a slot reference and subtract a page header; records
  // are unspanned, so take the floor (see course notes / Graded Quiz 3):
  //   records per page = floor((page - header) / (record + slot_ref))
  static std::size_t slottedPageRecordsPerPage(std::size_t page_size,
                                               std::size_t header_size,
                                               std::size_t record_size,
                                               std::size_t slot_ref_size) {
    return (page_size - header_size) / (record_size + slot_ref_size);
  }
};

// ----------------------------------------------------------------------------
// Table 16.3 (p. 572): average block accesses to find a specific record in a
// file of b blocks under the basic organisations.
// ----------------------------------------------------------------------------
class FileAccessCost {
 public:
  // Heap (unordered), sequential/linear search: b/2 on average when found,
  // b when not found (Section 16.6, p. 568).
  static double heapLinearSearchAverage(std::size_t b) {
    return static_cast<double>(b) / 2.0;
  }
  static double heapLinearSearchNotFound(std::size_t b) {
    return static_cast<double>(b);
  }

  // Ordered file, sequential scan: b/2 (Table 16.3, p. 572).
  static double orderedSequentialScanAverage(std::size_t b) {
    return static_cast<double>(b) / 2.0;
  }

  // Ordered file, binary search: about log2(b) blocks (Table 16.3, p. 572).
  static double orderedBinarySearchAverage(std::size_t b) {
    return std::log2(static_cast<double>(b));
  }
};

// ----------------------------------------------------------------------------
// Section 16.6 (pp. 567-568): Heap (unordered / pile) file.
// Records (integer keys here) are appended at the end. Search is a linear scan
// of blocks. Deletion sets a deletion marker; reorganization reclaims space.
// A block access is counted for every block read or (re)written to disk.
// ----------------------------------------------------------------------------
class HeapFile {
 public:
  explicit HeapFile(std::size_t blocking_factor)
      : bfr_(blocking_factor == 0 ? 1 : blocking_factor) {}

  std::size_t blockCount() const { return blocks_.size(); }
  std::size_t blockingFactor() const { return bfr_; }
  std::size_t blockAccesses() const { return accesses_; }
  std::size_t lastSearchAccesses() const { return last_search_accesses_; }
  void resetAccesses() { accesses_ = 0; }

  // Insertion (p. 567): copy the last block into a buffer, add the record, and
  // rewrite that block to disk. A new block is started when the last is full.
  void insert(long long key) {
    if (blocks_.empty() || blocks_.back().size() == bfr_) {
      blocks_.push_back({});
      deleted_.push_back({});
    }
    blocks_.back().push_back(key);
    deleted_.back().push_back(false);
    ++accesses_;  // rewrite the (new) last block
  }

  // Linear search (p. 567): read and scan blocks until the valid record is
  // found; counts the blocks actually read.
  bool linearSearch(long long key) {
    last_search_accesses_ = 0;
    for (std::size_t bi = 0; bi < blocks_.size(); ++bi) {
      ++accesses_;
      ++last_search_accesses_;
      const std::vector<long long>& block = blocks_[bi];
      for (std::size_t j = 0; j < block.size(); ++j) {
        if (!deleted_[bi][j] && block[j] == key) return true;
      }
    }
    return false;
  }

  // Deletion with a deletion marker (p. 568): locate the record and mark it;
  // space is reclaimed later by reorganize().
  bool deleteRecord(long long key) {
    for (std::size_t bi = 0; bi < blocks_.size(); ++bi) {
      ++accesses_;
      std::vector<long long>& block = blocks_[bi];
      for (std::size_t j = 0; j < block.size(); ++j) {
        if (!deleted_[bi][j] && block[j] == key) {
          deleted_[bi][j] = true;
          return true;
        }
      }
    }
    return false;
  }

  // Periodic reorganization (p. 568): pack valid records, dropping marked ones,
  // so blocks are filled to capacity again.
  void reorganize() {
    std::vector<long long> live;
    for (std::size_t bi = 0; bi < blocks_.size(); ++bi) {
      ++accesses_;  // read each block consecutively
      for (std::size_t j = 0; j < blocks_[bi].size(); ++j) {
        if (!deleted_[bi][j]) live.push_back(blocks_[bi][j]);
      }
    }
    blocks_.clear();
    deleted_.clear();
    for (std::size_t i = 0; i < live.size(); ++i) {
      if (blocks_.empty() || blocks_.back().size() == bfr_) {
        blocks_.push_back({});
        deleted_.push_back({});
        ++accesses_;  // write the freshly packed block
      }
      blocks_.back().push_back(live[i]);
      deleted_.back().push_back(false);
    }
  }

  // Count of valid (non-deleted) records.
  std::size_t recordCount() const {
    std::size_t n = 0;
    for (std::size_t bi = 0; bi < blocks_.size(); ++bi) {
      for (std::size_t j = 0; j < deleted_[bi].size(); ++j) {
        if (!deleted_[bi][j]) ++n;
      }
    }
    return n;
  }

 private:
  std::size_t bfr_;
  std::vector<std::vector<long long>> blocks_;
  std::vector<std::vector<bool>> deleted_;
  std::size_t accesses_ = 0;
  std::size_t last_search_accesses_ = 0;
};

// ----------------------------------------------------------------------------
// Section 16.7 (pp. 568-571): Ordered (sorted) file on an ordering key.
// Supports Algorithm 16.1 binary search on blocks, insertion into an unordered
// overflow (transaction) file, merge during reorganization, and deletion with
// markers.
// ----------------------------------------------------------------------------
class SortedFile {
 public:
  explicit SortedFile(std::size_t blocking_factor)
      : bfr_(blocking_factor == 0 ? 1 : blocking_factor) {}

  std::size_t blockCount() const { return blocks_.size(); }
  std::size_t overflowCount() const { return overflow_.size(); }
  std::size_t blockAccesses() const { return accesses_; }
  std::size_t lastSearchAccesses() const { return last_search_accesses_; }
  void resetAccesses() { accesses_ = 0; }

  // Bulk-load a sorted master file from arbitrary keys: sort (ordering key),
  // then pack into blocks of bfr records each.
  void bulkLoad(std::vector<long long> keys) {
    std::sort(keys.begin(), keys.end());
    blocks_.clear();
    for (std::size_t i = 0; i < keys.size(); ++i) {
      if (blocks_.empty() || blocks_.back().size() == bfr_) {
        blocks_.push_back({});
      }
      blocks_.back().push_back(keys[i]);
    }
  }

  // Algorithm 16.1 (p. 570): Binary search on an ordering key of a disk file.
  // Blocks are numbered 1..b. Returns true if found; counts blocks read.
  bool binarySearchMain(long long K) {
    last_search_accesses_ = 0;
    long long l = 1;
    long long u = static_cast<long long>(blocks_.size());
    while (u >= l) {
      long long i = (l + u) / 2;  // i <- (l + u) div 2
      ++accesses_;                // read block i of the file into the buffer
      ++last_search_accesses_;
      const std::vector<long long>& block =
          blocks_[static_cast<std::size_t>(i - 1)];
      if (K < block.front()) {
        u = i - 1;
      } else if (K > block.back()) {
        l = i + 1;
      } else {
        // The record, if present, is in this buffer.
        for (std::size_t j = 0; j < block.size(); ++j) {
          if (block[j] == K) return true;  // goto found
        }
        return false;  // goto notfound
      }
    }
    return false;  // goto notfound
  }

  // Full search (p. 571): binary search the master file, then linear search the
  // overflow file if the record was not found in the master.
  bool search(long long K) {
    if (binarySearchMain(K)) return true;
    for (std::size_t i = 0; i < overflow_.size(); ++i) {
      ++accesses_;
      ++last_search_accesses_;
      if (overflow_[i] == K) return true;
    }
    return false;
  }

  // Insertion (p. 571): append to the unordered overflow (transaction) file so
  // inserts stay cheap; merged into the master during reorganization.
  void insert(long long key) {
    overflow_.push_back(key);
    ++accesses_;  // append to the end of the overflow file
  }

  // Deletion with a deletion marker (p. 571): mark the record; reclaimed at
  // reorganization. Searches main then overflow.
  bool deleteRecord(long long key) {
    for (std::size_t bi = 0; bi < blocks_.size(); ++bi) {
      std::vector<long long>& block = blocks_[bi];
      for (std::size_t j = 0; j < block.size(); ++j) {
        if (block[j] == key) {
          deleted_.push_back(key);
          return true;
        }
      }
    }
    for (std::size_t i = 0; i < overflow_.size(); ++i) {
      if (overflow_[i] == key) {
        overflow_.erase(overflow_.begin() + static_cast<std::ptrdiff_t>(i));
        return true;
      }
    }
    return false;
  }

  // Reorganization (p. 571): sort the overflow file and merge it with the
  // master, dropping records marked for deletion, then re-block.
  void reorganize() {
    std::vector<long long> merged;
    for (std::size_t bi = 0; bi < blocks_.size(); ++bi) {
      ++accesses_;  // read master blocks sequentially
      for (long long v : blocks_[bi]) {
        if (!isDeleted(v)) merged.push_back(v);
      }
    }
    for (long long v : overflow_) {
      if (!isDeleted(v)) merged.push_back(v);
    }
    overflow_.clear();
    deleted_.clear();
    bulkLoad(std::move(merged));
  }

 private:
  bool isDeleted(long long key) const {
    for (long long d : deleted_)
      if (d == key) return true;
    return false;
  }

  std::size_t bfr_;
  std::vector<std::vector<long long>> blocks_;  // ordered master file
  std::vector<long long> overflow_;             // unordered transaction file
  std::vector<long long> deleted_;              // deletion markers
  std::size_t accesses_ = 0;
  std::size_t last_search_accesses_ = 0;
};

}  // namespace files
}  // namespace dbbook
