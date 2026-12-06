// ============================================================================
// raid.cpp
//
// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 16 - Disk Storage, Basic File Structures, Hashing, and Modern
// Storage Architectures.
//
// Algorithms / formulas implemented here:
//   - Section 16.10   (p. 584) Data striping: bit-level (bit n -> disk n mod m)
//                              and block-level (block j -> disk j mod m).
//   - Section 16.10.1 (p. 585) Mirroring (RAID 1): redundant copies on two
//                              disks; reliability arithmetic.
//   - Section 16.10.1 (p. 585) MTBF of an array of n disks = MTBF / n, and the
//                              mean time to data loss of a mirrored system.
//   - Section 16.10.3 (p. 587) Parity-based reconstruction via XOR (RAID 4/5),
//                              with RAID 5 distributing parity blocks across
//                              all disks (Figure 16.14).
// ============================================================================
#pragma once

#include <cstddef>
#include <vector>

namespace dbbook {
namespace raid {

// ----------------------------------------------------------------------------
// Section 16.10 (pp. 584-586): data striping.
// ----------------------------------------------------------------------------
class Striping {
 public:
  // Block-level striping (p. 584): in an m-disk array, block j goes to disk
  // (j mod m).
  static std::size_t blockToDisk(std::size_t block_j, std::size_t m) {
    return block_j % m;
  }

  // Bit-level striping (p. 586): bit n goes to disk (n mod m).
  static std::size_t bitToDisk(std::size_t bit_n, std::size_t m) {
    return bit_n % m;
  }
};

// ----------------------------------------------------------------------------
// Section 16.10.1 (p. 585): mirroring (RAID 1). Data is written redundantly to
// two identical disks treated as one logical disk; if one fails, the other
// serves until it is repaired.
// ----------------------------------------------------------------------------
class Mirror {
 public:
  explicit Mirror(std::size_t capacity_blocks)
      : disk_a_(capacity_blocks, 0), disk_b_(capacity_blocks, 0) {}

  // Writes go to both physical disks.
  void write(std::size_t block, int value) {
    disk_a_[block] = value;
    disk_b_[block] = value;
  }

  // A read can be served by either disk; both hold the same value.
  int readFromA(std::size_t block) const { return disk_a_[block]; }
  int readFromB(std::size_t block) const { return disk_b_[block]; }

  // After one disk fails, recover a block from the surviving mirror.
  int recoverFromA(std::size_t block) const { return disk_a_[block]; }
  int recoverFromB(std::size_t block) const { return disk_b_[block]; }

  bool consistent() const { return disk_a_ == disk_b_; }

 private:
  std::vector<int> disk_a_;
  std::vector<int> disk_b_;
};

// ----------------------------------------------------------------------------
// Section 16.10.3 (p. 587, Figure 16.14): parity-based redundancy for RAID 4
// and RAID 5. The parity "disk" holds the XOR (a parity sum) of the data
// blocks in a stripe; a lost block is reconstructed by XOR-ing the survivors,
// the "subtraction" the book describes (p. 586).
// ----------------------------------------------------------------------------
class ParityArray {
 public:
  // Parity block for a stripe = XOR of all data blocks (p. 586).
  static int parity(const std::vector<int>& data_blocks) {
    int p = 0;
    for (int v : data_blocks) p ^= v;
    return p;
  }

  // Reconstruct the single lost block from every surviving block in the stripe
  // (the remaining data blocks together with the parity block). Because
  // parity = XOR(data), XOR-ing all survivors yields the missing block.
  static int reconstructLostBlock(const std::vector<int>& survivors) {
    int r = 0;
    for (int v : survivors) r ^= v;
    return r;
  }

  // RAID 4 (p. 587): a single dedicated parity disk; with m disks the parity
  // disk is the last one, index m - 1.
  static std::size_t raid4ParityDisk(std::size_t m) { return m - 1; }

  // RAID 5 (p. 587, Figure 16.14): parity is distributed across all disks. For
  // stripe s in an m-disk array the parity block sits on disk
  // (m - 1) - (s mod m), matching the book's figure:
  //   stripe 0 -> disk m-1, stripe 1 -> disk m-2, ...
  static std::size_t raid5ParityDisk(std::size_t stripe_s, std::size_t m) {
    return (m - 1) - (stripe_s % m);
  }
};

// ----------------------------------------------------------------------------
// Section 16.10.1 (p. 585): reliability arithmetic.
// ----------------------------------------------------------------------------
class Reliability {
 public:
  // The MTBF of an array of n disks falls in proportion to n (p. 585):
  //   MTBF(array) = MTBF(disk) / n
  static double arrayMtbfHours(double disk_mtbf_hours, std::size_t n) {
    return disk_mtbf_hours / static_cast<double>(n);
  }

  // Mean time to data loss of a mirrored system, as the book gives it (p. 585):
  //   (MTBF)^2 / (2 * mean_time_to_repair)
  static double meanTimeToDataLossMirroredHours(double disk_mtbf_hours,
                                                double mean_time_to_repair_h) {
    return (disk_mtbf_hours * disk_mtbf_hours) / (2.0 * mean_time_to_repair_h);
  }
};

}  // namespace raid
}  // namespace dbbook
