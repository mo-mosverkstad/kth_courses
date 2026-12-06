// ============================================================================
// buffer_manager.cpp
//
// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 16 - Disk Storage, Basic File Structures, Hashing.
//
// Algorithms / behaviour implemented here:
//   - Section 16.3.1 (p. 558) Buffer pool with per-page pin-count and dirty
//                             bit; request handling (hit -> pin; miss -> pick a
//                             victim, write back only if dirty, read new page).
//   - Section 16.3.2 (pp. 559-560) Replacement strategies: LRU, Clock, FIFO,
//                             MRU, and toss-immediate (the course variant).
//   - IV1351 course  (notes)  FIFO -> smallest first-loaded, LRU -> smallest
//                             last-accessed, MRU/toss-immediate -> largest
//                             last-accessed; pinned pages are never chosen; the
//                             dirty bit only decides whether to write back.
// ============================================================================
#pragma once

#include <cstddef>
#include <vector>

namespace dbbook {
namespace buffer {

// Replacement strategies described by the book (Section 16.3.2, pp. 559-560),
// plus the toss-immediate variant used by the course.
enum class Policy { LRU, Clock, FIFO, MRU, TossImmediate };

// One page frame in the buffer pool (Section 16.3.1, p. 558).
struct Frame {
  int page_id = -1;            // id of the page currently held (-1 = empty)
  int pin_count = 0;           // number of current users; 0 = unpinned
  bool dirty = false;          // set when the page is updated
  long long last_accessed = 0; // logical time of last read/write (for LRU/MRU)
  long long first_loaded = 0;  // logical time the page was loaded (for FIFO)
  bool clock_flag = false;     // reference flag for the clock policy
  bool valid = false;          // whether this frame holds a page
};

class BufferManager {
 public:
  BufferManager(std::size_t pool_size, Policy policy)
      : frames_(pool_size), policy_(policy) {}

  Policy policy() const { return policy_; }
  std::size_t poolSize() const { return frames_.size(); }
  std::size_t diskReads() const { return disk_reads_; }
  std::size_t diskWrites() const { return disk_writes_; }
  const Frame& frame(std::size_t i) const { return frames_[i]; }

  // Preload a frame with explicit bookkeeping values. This lets tests set up a
  // known buffer table (pin-count, dirty bit, timestamps) and then check which
  // page a policy evicts.
  void preload(std::size_t frame_index, int page_id, int pin_count, bool dirty,
               long long last_accessed, long long first_loaded) {
    Frame& f = frames_[frame_index];
    f.page_id = page_id;
    f.pin_count = pin_count;
    f.dirty = dirty;
    f.last_accessed = last_accessed;
    f.first_loaded = first_loaded;
    f.clock_flag = true;  // freshly loaded pages have the reference flag set
    f.valid = true;
    if (first_loaded >= clock_) clock_ = first_loaded;
    if (last_accessed >= clock_) clock_ = last_accessed;
  }

  // Find the frame index of a resident page, or -1 if it is not in the pool.
  int frameOf(int page_id) const {
    for (std::size_t i = 0; i < frames_.size(); ++i) {
      if (frames_[i].valid && frames_[i].page_id == page_id) {
        return static_cast<int>(i);
      }
    }
    return -1;
  }

  // Choose the victim frame per the policy, skipping pinned frames. Returns the
  // frame index, or -1 if every valid frame is pinned (no replacement possible,
  // p. 558). An empty (invalid) frame is preferred over any eviction.
  int chooseVictimFrame() {
    for (std::size_t i = 0; i < frames_.size(); ++i) {
      if (!frames_[i].valid) return static_cast<int>(i);
    }
    if (policy_ == Policy::Clock) return chooseClockVictim();

    int best = -1;
    for (std::size_t i = 0; i < frames_.size(); ++i) {
      const Frame& f = frames_[i];
      if (!f.valid || f.pin_count > 0) continue;  // pinned pages never chosen
      if (best < 0) {
        best = static_cast<int>(i);
        continue;
      }
      const Frame& b = frames_[static_cast<std::size_t>(best)];
      switch (policy_) {
        case Policy::FIFO:  // evict the page loaded longest ago (smallest)
          if (f.first_loaded < b.first_loaded) best = static_cast<int>(i);
          break;
        case Policy::LRU:  // evict the least recently accessed (smallest)
          if (f.last_accessed < b.last_accessed) best = static_cast<int>(i);
          break;
        case Policy::MRU:            // evict the most recently accessed
        case Policy::TossImmediate:  // course: toss the most recent page
          if (f.last_accessed > b.last_accessed) best = static_cast<int>(i);
          break;
        case Policy::Clock:
          break;  // handled above
      }
    }
    return best;
  }

  // Convenience for tests: the page id that would be evicted next.
  int chooseVictimPage() {
    const int fi = chooseVictimFrame();
    return fi < 0 ? -1 : frames_[static_cast<std::size_t>(fi)].page_id;
  }

  // Request a page (Section 16.3.1, p. 558). On a hit, increment the pin-count
  // and update the access time. On a miss, choose a victim, write it back if
  // dirty, read the requested page into the freed frame, and pin it. Returns
  // the frame index, or -1 if no unpinned frame is available.
  int fetch(int page_id) {
    const int hit = frameOf(page_id);
    if (hit >= 0) {
      Frame& f = frames_[static_cast<std::size_t>(hit)];
      ++f.pin_count;
      f.last_accessed = ++clock_;
      f.clock_flag = true;
      return hit;
    }
    const int vi = chooseVictimFrame();
    if (vi < 0) return -1;  // all pinned: requester must wait (p. 558)
    Frame& v = frames_[static_cast<std::size_t>(vi)];
    if (v.valid && v.dirty) {
      ++disk_writes_;  // write the dirty victim back before reuse (p. 558)
    }
    ++disk_reads_;  // read the requested page into the freed space
    v.page_id = page_id;
    v.pin_count = 1;
    v.dirty = false;
    v.first_loaded = ++clock_;
    v.last_accessed = clock_;
    v.clock_flag = true;
    v.valid = true;
    return vi;
  }

  // Decrement the pin-count of a resident page (release a user).
  void unpin(int page_id) {
    const int fi = frameOf(page_id);
    if (fi >= 0) {
      Frame& f = frames_[static_cast<std::size_t>(fi)];
      if (f.pin_count > 0) --f.pin_count;
    }
  }

  // Mark a resident page dirty (it was updated, p. 558).
  void markDirty(int page_id) {
    const int fi = frameOf(page_id);
    if (fi >= 0) frames_[static_cast<std::size_t>(fi)].dirty = true;
  }

 private:
  // Clock policy (p. 559): rotate the hand; reset reference flags of 1 to 0;
  // replace the first unpinned frame whose flag is already 0.
  int chooseClockVictim() {
    const std::size_t n = frames_.size();
    for (std::size_t steps = 0; steps < 2 * n; ++steps) {
      const std::size_t i = hand_;
      hand_ = (hand_ + 1) % n;
      Frame& f = frames_[i];
      if (!f.valid || f.pin_count > 0) continue;  // keep pinned frames
      if (f.clock_flag) {
        f.clock_flag = false;  // give it a second chance
      } else {
        return static_cast<int>(i);
      }
    }
    return -1;
  }

  std::vector<Frame> frames_;
  Policy policy_;
  std::size_t disk_reads_ = 0;
  std::size_t disk_writes_ = 0;
  long long clock_ = 0;   // logical clock for access/load timestamps
  std::size_t hand_ = 0;  // clock policy hand position
};

}  // namespace buffer
}  // namespace dbbook
