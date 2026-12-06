#include "../file_organizations.cpp"

#include "testing.cpp"

#include <cstddef>
#include <vector>

using namespace dbbook::files;

int main() {
  // --- Section 16.2 (p. 552): disk access cost model -----------------------
  // Average rotational delay is half a revolution: 15,000 rpm -> 2 ms,
  // 10,000 rpm -> 3 ms (p. 552).
  CHECK_NEAR(DiskAccessCost::averageRotationalDelayMs(15000.0), 2.0, 1e-9);
  CHECK_NEAR(DiskAccessCost::averageRotationalDelayMs(10000.0), 3.0, 1e-9);

  // One random block = seek + rotational delay + transfer.
  DiskAccessCost disk(5.0, 2.0, 0.5);  // seek 5 ms, rot 2 ms, transfer 0.5 ms
  CHECK_NEAR(disk.randomBlockAccessMs(), 7.5, 1e-9);
  // 10 consecutive blocks pay seek + rotation once, then 10 transfers.
  CHECK_NEAR(disk.consecutiveBlocksAccessMs(10), 5.0 + 2.0 + 10 * 0.5, 1e-9);
  // Consecutive access is far cheaper per block than 10 random accesses.
  CHECK(disk.consecutiveBlocksAccessMs(10) < 10 * disk.randomBlockAccessMs());

  // --- Section 16.4.3 (pp. 563-564): blocking, worked EMPLOYEE example ------
  // Book's 71-byte EMPLOYEE record with B = 512: bfr = floor(512/71) = 7,
  // unused = 512 - 7*71 = 15 bytes; 30,000 records -> ceil(30000/7) = 4286.
  CHECK_EQ(RecordBlocking::blockingFactor(512, 71), std::size_t{7});
  CHECK_EQ(RecordBlocking::unusedSpacePerBlock(512, 71), std::size_t{15});
  CHECK_EQ(RecordBlocking::numberOfBlocks(30000, 7), std::size_t{4286});

  // Relative/direct file (p. 568): record i in block floor(i/bfr), slot i%bfr.
  CHECK_EQ(RecordBlocking::relativeBlockOf(16, 7), std::size_t{2});
  CHECK_EQ(RecordBlocking::relativeSlotOf(16, 7), std::size_t{2});

  // Spanned (p. 563): with a 4-byte pointer reserved per 512-byte block, large
  // records waste less space; blocks needed is ceil(total / usable).
  CHECK_EQ(RecordBlocking::spannedNumberOfBlocks(100, 300, 512, 4),
           std::size_t{60});  // ceil(30000 / 508) = 60

  // --- IV1351 slotted-page convention (course notes, not the book) ----------
  // Graded Quiz 3: page 16000, header 11, slot 3, record 59 -> 257.
  CHECK_EQ(RecordBlocking::slottedPageRecordsPerPage(16000, 11, 59, 3),
           std::size_t{257});
  // Non-graded Quiz 3: page 10000, header 8, slot 2, record 54 -> 178.
  CHECK_EQ(RecordBlocking::slottedPageRecordsPerPage(10000, 8, 54, 2),
           std::size_t{178});

  // --- Table 16.3 (p. 572): average block accesses --------------------------
  // b = 4096: heap linear b/2 = 2048; ordered binary search log2 b = 12.
  CHECK_NEAR(FileAccessCost::heapLinearSearchAverage(4096), 2048.0, 1e-9);
  CHECK_NEAR(FileAccessCost::heapLinearSearchNotFound(4096), 4096.0, 1e-9);
  CHECK_NEAR(FileAccessCost::orderedSequentialScanAverage(4096), 2048.0, 1e-9);
  CHECK_NEAR(FileAccessCost::orderedBinarySearchAverage(4096), 12.0, 1e-9);

  // --- Section 16.6 (pp. 567-568): heap (unordered) file --------------------
  HeapFile heap(3);  // blocking factor 3
  for (long long k = 1; k <= 13; ++k) heap.insert(k * 10);
  // 13 records, bfr 3 -> ceil(13/3) = 5 blocks.
  CHECK_EQ(heap.blockCount(), std::size_t{5});
  CHECK_EQ(heap.recordCount(), std::size_t{13});

  // Linear search: found record, and not-found scans all b blocks.
  CHECK(heap.linearSearch(70));
  CHECK(!heap.linearSearch(999));
  CHECK_EQ(heap.lastSearchAccesses(), std::size_t{5});  // b blocks when absent

  // Deletion marker (p. 568): record no longer found, block count unchanged.
  CHECK(heap.deleteRecord(70));
  CHECK(!heap.linearSearch(70));
  CHECK_EQ(heap.blockCount(), std::size_t{5});
  CHECK_EQ(heap.recordCount(), std::size_t{12});

  // Reorganization reclaims space: 12 records -> ceil(12/3) = 4 blocks.
  heap.reorganize();
  CHECK_EQ(heap.blockCount(), std::size_t{4});
  CHECK_EQ(heap.recordCount(), std::size_t{12});

  // --- Section 16.7 / Algorithm 16.1 (p. 570): ordered file binary search ---
  // 16 single-record blocks so binary search runs purely on blocks.
  SortedFile sorted(1);
  std::vector<long long> keys;
  for (long long k = 0; k < 16; ++k) keys.push_back(k * 5);  // 0,5,...,75
  sorted.bulkLoad(keys);
  CHECK_EQ(sorted.blockCount(), std::size_t{16});

  // Found and not-found both take about log2(b) = 4 block reads (<= 5).
  CHECK(sorted.binarySearchMain(35));
  CHECK(sorted.lastSearchAccesses() <= std::size_t{5});
  CHECK(sorted.lastSearchAccesses() >= std::size_t{1});
  CHECK(!sorted.binarySearchMain(36));  // not present
  CHECK(sorted.lastSearchAccesses() <= std::size_t{5});
  CHECK(!sorted.binarySearchMain(1000));  // above the last key

  // --- Section 16.7 (p. 571): overflow (transaction) file + merge -----------
  sorted.insert(36);                      // goes to the overflow file
  CHECK_EQ(sorted.overflowCount(), std::size_t{1});
  CHECK(!sorted.binarySearchMain(36));     // not in the master yet
  CHECK(sorted.search(36));                // found via the overflow scan
  sorted.reorganize();                     // merge overflow into the master
  CHECK_EQ(sorted.overflowCount(), std::size_t{0});
  CHECK_EQ(sorted.blockCount(), std::size_t{17});
  CHECK(sorted.binarySearchMain(36));      // now in the ordered master file

  // Deletion with marker + reorganization removes the record.
  CHECK(sorted.deleteRecord(36));
  sorted.reorganize();
  CHECK_EQ(sorted.blockCount(), std::size_t{16});
  CHECK(!sorted.search(36));

  return testing::summary("file_organizations");
}
