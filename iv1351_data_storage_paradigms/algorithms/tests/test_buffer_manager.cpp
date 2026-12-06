#include "../buffer_manager.cpp"

#include "testing.cpp"

#include <cstddef>

using namespace dbbook::buffer;

// Load the course's worked buffer table (IV1351 notes) into a pool so a policy
// can be checked. Pages (id, pin-count, dirty, last-accessed, first-loaded):
//   (1,0,1,94,12) (2,2,1,23,15) (3,0,0,101,46)
//   (4,0,1,44,32) (5,0,0,23,19)  (6,3,0,64,2)
static void loadCourseTable(BufferManager& bm) {
  bm.preload(0, 1, 0, true, 94, 12);
  bm.preload(1, 2, 2, true, 23, 15);
  bm.preload(2, 3, 0, false, 101, 46);
  bm.preload(3, 4, 0, true, 44, 32);
  bm.preload(4, 5, 0, false, 23, 19);
  bm.preload(5, 6, 3, false, 64, 2);
}

int main() {
  // --- Section 16.3.2 (pp. 559-560) + IV1351 notes: victim selection --------
  // FIFO evicts the page loaded longest ago -> smallest first-loaded = page 1.
  {
    BufferManager bm(6, Policy::FIFO);
    loadCourseTable(bm);
    CHECK_EQ(bm.chooseVictimPage(), 1);
  }
  // LRU evicts the least recently accessed -> smallest last-accessed = page 5
  // (page 2 also has 23 but is pinned, so it is skipped).
  {
    BufferManager bm(6, Policy::LRU);
    loadCourseTable(bm);
    CHECK_EQ(bm.chooseVictimPage(), 5);
  }
  // MRU and toss-immediate evict the most recently accessed -> largest
  // last-accessed = page 3.
  {
    BufferManager bm(6, Policy::MRU);
    loadCourseTable(bm);
    CHECK_EQ(bm.chooseVictimPage(), 3);
  }
  {
    BufferManager bm(6, Policy::TossImmediate);
    loadCourseTable(bm);
    CHECK_EQ(bm.chooseVictimPage(), 3);
  }

  // Pinned pages 2 and 6 are never chosen by any policy (pin-count > 0, p. 558).
  for (Policy p : {Policy::FIFO, Policy::LRU, Policy::MRU, Policy::TossImmediate,
                   Policy::Clock}) {
    BufferManager bm(6, p);
    loadCourseTable(bm);
    const int victim = bm.chooseVictimPage();
    CHECK(victim != 2);
    CHECK(victim != 6);
  }

  // --- Section 16.3.1 (p. 558): dirty victim is written back before reuse ----
  // FIFO victim is page 1, which is dirty -> exactly one disk write, one read.
  {
    BufferManager bm(6, Policy::FIFO);
    loadCourseTable(bm);
    const int fi = bm.fetch(99);  // miss: evict page 1, bring in page 99
    CHECK(fi >= 0);
    CHECK_EQ(bm.diskWrites(), std::size_t{1});  // page 1 was dirty
    CHECK_EQ(bm.diskReads(), std::size_t{1});
    CHECK_EQ(bm.frameOf(1), -1);                // page 1 evicted
    CHECK(bm.frameOf(99) >= 0);                 // page 99 resident
  }

  // A clean victim needs no write-back. LRU victim is page 5 (clean).
  {
    BufferManager bm(6, Policy::LRU);
    loadCourseTable(bm);
    bm.fetch(99);
    CHECK_EQ(bm.diskWrites(), std::size_t{0});  // page 5 was clean
    CHECK_EQ(bm.diskReads(), std::size_t{1});
    CHECK_EQ(bm.frameOf(5), -1);
  }

  // --- Section 16.3.1 (p. 558): hit / pin / unpin / markDirty ---------------
  {
    BufferManager bm(2, Policy::LRU);
    const int fi = bm.fetch(10);  // miss into empty frame, pin-count 1
    CHECK(fi >= 0);
    CHECK_EQ(bm.diskReads(), std::size_t{1});
    CHECK_EQ(bm.frame(static_cast<std::size_t>(fi)).pin_count, 1);

    bm.fetch(10);  // hit: no extra disk read, pin-count rises to 2
    CHECK_EQ(bm.diskReads(), std::size_t{1});
    CHECK_EQ(bm.frame(static_cast<std::size_t>(fi)).pin_count, 2);

    bm.markDirty(10);
    CHECK(bm.frame(static_cast<std::size_t>(fi)).dirty);

    bm.unpin(10);
    bm.unpin(10);  // back to 0 users -> unpinned
    CHECK_EQ(bm.frame(static_cast<std::size_t>(fi)).pin_count, 0);
  }

  // All frames pinned -> no victim, fetch of a new page fails (p. 558).
  {
    BufferManager bm(2, Policy::LRU);
    bm.preload(0, 1, 1, false, 5, 1);
    bm.preload(1, 2, 1, false, 6, 2);
    CHECK_EQ(bm.chooseVictimPage(), -1);
    CHECK_EQ(bm.fetch(3), -1);
  }

  // --- Section 16.3.2 (p. 559): clock policy --------------------------------
  // Hand starts at frame 0; all flags set. First rotation clears flags; the
  // second rotation reaches frame 0 (now 0) and evicts page 1.
  {
    BufferManager bm(3, Policy::Clock);
    bm.preload(0, 1, 0, false, 10, 1);
    bm.preload(1, 2, 0, false, 11, 2);
    bm.preload(2, 3, 0, false, 12, 3);
    CHECK_EQ(bm.chooseVictimPage(), 1);
  }

  return testing::summary("buffer_manager");
}
