// Tests for external_sort.cpp (Elmasri & Navathe 7th ed., Section 18.2, Figure 18.2).
#include "../external_sort.cpp"
#include "testing.cpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

using dbbook::external_sort::ExternalSorter;
using dbbook::external_sort::PassTrace;
using dbbook::external_sort::SortMergePlanner;
using dbbook::external_sort::SortPlan;

namespace {

using Sorter = ExternalSorter<long long>;

// Packed file of b blocks with bfr pseudo-random keys each (deterministic LCG).
Sorter::File makeFile(std::size_t b, std::size_t bfr, std::uint64_t seed, std::size_t last_fill = 0) {
  Sorter::File f(b);
  std::uint64_t x = seed;
  for (std::size_t i = 0; i < b; ++i) {
    std::size_t n = (i + 1 == b && last_fill != 0) ? last_fill : bfr;
    for (std::size_t k = 0; k < n; ++k) {
      x = x * 6364136223846793005ULL + 1442695040888963407ULL;
      f[i].push_back(static_cast<long long>((x >> 33) % 100000));
    }
  }
  return f;
}

std::vector<long long> flatten(const Sorter::File& f) {
  std::vector<long long> v;
  for (const auto& blk : f) v.insert(v.end(), blk.begin(), blk.end());
  return v;
}

bool sameTrace(const std::vector<PassTrace>& a, const std::vector<PassTrace>& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i].pass != b[i].pass || a[i].runs != b[i].runs || a[i].run_blocks != b[i].run_blocks ||
        a[i].last_run_blocks != b[i].last_run_blocks) {
      return false;
    }
  }
  return true;
}

void checkRealSort(std::size_t b, std::size_t nB, std::size_t bfr, std::size_t last_fill) {
  Sorter::File input = makeFile(b, bfr, 12345 + b + nB, last_fill);
  Sorter sorter(nB, bfr);
  Sorter::Result r = sorter.sort(input);
  std::vector<long long> got = flatten(r.output);
  std::vector<long long> expected = flatten(input);
  std::sort(expected.begin(), expected.end());
  CHECK(got == expected);                              // sorted, same multiset
  CHECK(std::is_sorted(got.begin(), got.end()));
  CHECK_EQ(r.output.size(), b);                        // still b blocks
  SortPlan p = SortMergePlanner::plan(b, nB);
  CHECK_EQ(r.total(), p.cost);                         // counted I/O == 2b + 2b*ceil(log_dM nR)
  CHECK_EQ(r.block_reads, r.block_writes);
  CHECK(sameTrace(r.trace, p.trace));                  // real passes == planner passes
  CHECK(r.peak_buffers <= nB);                         // never more than nB buffers
}

}  // namespace

int main() {
  // ---- Book example, Section 18.2 (p. 661): b = 1024, nB = 5. ----
  {
    SortPlan p = SortMergePlanner::plan(1024, 5);
    CHECK_EQ(p.nR, std::size_t{205});                  // 205 initial runs
    CHECK_EQ(p.trace[0].run_blocks, std::size_t{5});   // each of 5 blocks
    CHECK_EQ(p.trace[0].last_run_blocks, std::size_t{4});  // the last run has only 4 blocks
    CHECK_EQ(p.dM, std::size_t{4});                    // four-way merging
    CHECK_EQ(p.merge_passes, std::size_t{4});          // four passes are needed
    CHECK_EQ(p.trace.size(), std::size_t{5});
    CHECK_EQ(p.trace[1].runs, std::size_t{52});        // 205 -> 52
    CHECK_EQ(p.trace[2].runs, std::size_t{13});        // 52 -> 13
    CHECK_EQ(p.trace[3].runs, std::size_t{4});         // 13 -> 4
    CHECK_EQ(p.trace[4].runs, std::size_t{1});         // 4 -> 1 fully sorted file
    CHECK_EQ(p.trace[4].run_blocks, std::size_t{1024});
    // Cost formula (p. 662): 2*1024 + 2*1024*4 = 10,240 (not computed in the book).
    CHECK_EQ(p.cost, std::size_t{10240});
    CHECK_EQ(SortMergePlanner::cost(1024, 5), std::size_t{10240});
  }
  // The same example on real data: 1024 blocks of 4 records, 5 buffers.
  checkRealSort(1024, 5, 4, 0);

  // ---- Worst case nB = 3 (p. 663): dM = 2, nR = ceil(b/3). ----
  {
    SortPlan p = SortMergePlanner::plan(10, 3);
    CHECK_EQ(p.nR, std::size_t{4});
    CHECK_EQ(p.dM, std::size_t{2});
    CHECK_EQ(p.merge_passes, std::size_t{2});
    CHECK_EQ(p.cost, std::size_t{2 * 10 + 2 * 10 * 2});
    CHECK_EQ(SortMergePlanner::worstCaseCost(10), std::size_t{60});
    CHECK_EQ(SortMergePlanner::worstCaseCost(1024), std::size_t{2 * 1024 + 2 * 1024 * 9});  // ceil(log2 342) = 9
  }
  checkRealSort(10, 3, 3, 2);

  // ---- dM = min(nB - 1, nR) when nR < nB - 1 (p. 661). ----
  {
    SortPlan p = SortMergePlanner::plan(10, 8);
    CHECK_EQ(p.nR, std::size_t{2});
    CHECK_EQ(p.dM, std::size_t{2});
    CHECK_EQ(p.merge_passes, std::size_t{1});
    CHECK_EQ(p.cost, std::size_t{40});
  }
  checkRealSort(10, 8, 5, 1);
  // File fits in the buffers: one run, no merge pass, cost 2b.
  {
    SortPlan p = SortMergePlanner::plan(4, 5);
    CHECK_EQ(p.nR, std::size_t{1});
    CHECK_EQ(p.merge_passes, std::size_t{0});
    CHECK_EQ(p.cost, std::size_t{8});
  }
  checkRealSort(4, 5, 7, 3);
  checkRealSort(1, 3, 1, 0);
  checkRealSort(97, 6, 3, 1);

  // Empty file.
  {
    Sorter sorter(5, 4);
    Sorter::Result r = sorter.sort(Sorter::File{});
    CHECK_EQ(r.total(), std::size_t{0});
    CHECK_EQ(SortMergePlanner::cost(0, 5), std::size_t{0});
  }

  // Integer ceil(log): exact powers and the book's values.
  CHECK_EQ(dbbook::external_sort::ceilLog(4, 205), std::size_t{4});
  CHECK_EQ(dbbook::external_sort::ceilLog(4, 1024), std::size_t{5});
  CHECK_EQ(dbbook::external_sort::ceilLog(4, 1025), std::size_t{6});
  CHECK_EQ(dbbook::external_sort::ceilLog(2, 1), std::size_t{0});

  // A custom comparator (descending order) is honoured.
  {
    ExternalSorter<long long, std::greater<long long>> desc(4, 3);
    auto r = desc.sort(makeFile(20, 3, 99, 0));
    std::vector<long long> v = flatten(r.output);
    CHECK(std::is_sorted(v.begin(), v.end(), std::greater<long long>()));
    CHECK_EQ(r.total(), SortMergePlanner::cost(20, 4));
  }

  // Unpacked input is rejected (detail chosen by this implementation).
  {
    bool threw = false;
    try {
      Sorter s(5, 4);
      Sorter::File bad{{1, 2}, {3, 4, 5, 6}};
      s.sort(bad);
    } catch (const std::invalid_argument&) {
      threw = true;
    }
    CHECK(threw);
  }

  // ---- IV1351 course convention: Graded Quiz 5 Q5, b = 5322, nB = 5. ----
  {
    SortPlan p = SortMergePlanner::plan(5322, 5);
    CHECK_EQ(p.trace[0].runs, std::size_t{1065});         // sort phase: 1065 runs of 5 pages
    CHECK_EQ(p.trace[0].run_blocks, std::size_t{5});
    CHECK_EQ(p.trace[1].runs, std::size_t{267});          // merge 1 -> 267 runs of 20
    CHECK_EQ(p.trace[1].run_blocks, std::size_t{20});
    CHECK_EQ(p.trace[2].runs, std::size_t{67});           // merge 2 -> 67 runs of 80
    CHECK_EQ(p.trace[2].run_blocks, std::size_t{80});
    CHECK_EQ(p.trace[3].runs, std::size_t{17});           // merge 3 -> 17 runs of 320
    CHECK_EQ(p.trace[3].run_blocks, std::size_t{320});
    CHECK_EQ(p.trace[4].runs, std::size_t{5});            // merge 4 -> 5 runs of 1280
    CHECK_EQ(p.trace[4].run_blocks, std::size_t{1280});
    CHECK_EQ(p.trace[4].last_run_blocks, std::size_t{202});  // the last run 202 pages
    // Derived continuation (not graded): 5 -> 2 -> 1, ceil(log4 1065) = 6 passes.
    CHECK_EQ(p.merge_passes, std::size_t{6});
    CHECK_EQ(p.trace[5].runs, std::size_t{2});
    CHECK_EQ(p.trace[6].runs, std::size_t{1});
    CHECK_EQ(p.cost, std::size_t{2 * 5322 + 2 * 5322 * 6});
  }
  // The same quiz case on real data (2 records per block).
  checkRealSort(5322, 5, 2, 1);

  // nB < 3 is not allowed (p. 663: the minimum is 3).
  {
    bool threw = false;
    try {
      SortMergePlanner::plan(10, 2);
    } catch (const std::invalid_argument&) {
      threw = true;
    }
    CHECK(threw);
  }

  return testing::summary("external_sort");
}
