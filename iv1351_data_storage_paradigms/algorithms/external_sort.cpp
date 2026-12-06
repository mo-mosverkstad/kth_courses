// ============================================================================
// external_sort.cpp
//
// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 18 - Strategies for Query Processing.
//
// Algorithms / behaviour implemented here:
//   - Section 18.2, Figure 18.2 (pp. 661-662) Sort-merge algorithm for external
//         sorting: sorting phase producing nR = ceil(b/nB) runs of nB blocks,
//         merging phase with degree of merging dM = min(nB - 1, nR), merge passes
//         until only one run remains (q = ceil(j/(k-1)) subfiles per pass).
//   - Section 18.2 (p. 662) Cost formula 2b + 2b * ceil(log_dM nR), and
//         (p. 663) the minimum nB = 3 worst case 2b + 2b * ceil(log_2 nR).
//   - SortMergePlanner: per-pass trace (runs, run size, last run size) + cost.
//   - ExternalSorter: real implementation over fixed-size blocks with nB
//         buffers, dM-way merge through a min-heap, counting block reads/writes.
//   - IV1351 course (Quiz 5 Q5) trace: runs of nB pages, each merge pass
//         merges nB - 1 runs; the planner reproduces the graded trace.
// ============================================================================
#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <queue>
#include <stdexcept>
#include <vector>

namespace dbbook {
namespace external_sort {

// ceil(a / b) for b > 0.
inline std::size_t ceilDiv(std::size_t a, std::size_t b) { return (a + b - 1) / b; }

// ceil(log_base n): the smallest p >= 0 with base^p >= n. Computed with integers so
// that exact powers (e.g. log_4 1024 = 5) do not suffer from floating-point error.
inline std::size_t ceilLog(std::size_t base, std::size_t n) {
  if (n <= 1) return 0;
  if (base < 2) throw std::invalid_argument("ceilLog: base must be >= 2");
  std::size_t p = 0;
  std::size_t reach = 1;
  while (reach < n) {
    reach *= base;
    ++p;
  }
  return p;
}

// One line of the trace: the state of the file after a phase or merge pass.
struct PassTrace {
  std::size_t pass = 0;             // 0 = sorting phase, 1, 2, ... = merge pass i
  std::size_t runs = 0;             // number of sorted runs (subfiles) on disk
  std::size_t run_blocks = 0;       // size of a full (largest) run in blocks
  std::size_t last_run_blocks = 0;  // size of the last run (may be smaller)
};

// Result of the planner (Section 18.2, pp. 661-662).
struct SortPlan {
  std::size_t b = 0;             // file size in blocks
  std::size_t nB = 0;            // available buffers
  std::size_t nR = 0;            // initial runs = ceil(b/nB)
  std::size_t dM = 0;            // degree of merging = min(nB - 1, nR)
  std::size_t merge_passes = 0;  // ceil(log_dM nR)
  std::vector<PassTrace> trace;  // trace[0] = sorting phase, trace[i] = merge pass i
  std::size_t cost = 0;          // 2b + 2b * merge_passes
};

// Figure 18.2 (p. 662) evaluated on block counts only (no data): the planner.
class SortMergePlanner {
 public:
  static SortPlan plan(std::size_t b, std::size_t nB) {
    // The book's minimum is nB = 3 (p. 663): two input buffers + one output.
    if (nB < 3) throw std::invalid_argument("external sort needs nB >= 3");
    SortPlan p;
    p.b = b;
    p.nB = nB;
    if (b == 0) {  // empty file: no runs, nothing to do
      p.trace.push_back(PassTrace{0, 0, 0, 0});
      return p;
    }
    // {Sorting Phase} m <- ceil(j/k): runs of k = nB blocks, last one possibly smaller.
    p.nR = ceilDiv(b, nB);
    std::size_t run = std::min(nB, b);
    p.trace.push_back(PassTrace{0, p.nR, run, b - (p.nR - 1) * nB});
    // {Merging Phase} dM = min(nB - 1, nR) (p. 661); p <- ceil(log_{k-1} m).
    p.dM = std::min(nB - 1, p.nR);
    p.merge_passes = (p.nR <= 1) ? 0 : ceilLog(p.dM, p.nR);
    std::size_t j = p.nR;
    for (std::size_t i = 1; i <= p.merge_passes; ++i) {
      std::size_t q = ceilDiv(j, p.dM);  // q <- ceil(j/(k-1)): subfiles written this pass
      run = std::min(run * p.dM, b);     // dM full runs merged into one
      p.trace.push_back(PassTrace{i, q, run, b - (q - 1) * run});
      j = q;
    }
    p.cost = cost(b, nB);
    return p;
  }

  // (2 * b) + (2 * b * ceil(log_dM nR)) (p. 662): 2b for the sorting phase, 2b per merge pass.
  static std::size_t cost(std::size_t b, std::size_t nB) {
    if (nB < 3) throw std::invalid_argument("external sort needs nB >= 3");
    if (b == 0) return 0;
    std::size_t nR = ceilDiv(b, nB);
    std::size_t dM = std::min(nB - 1, nR);
    std::size_t passes = (nR <= 1) ? 0 : ceilLog(dM, nR);
    return 2 * b + 2 * b * passes;
  }

  // Worst case with the minimum nB = 3, dM = 2 (p. 663): 2b + 2b * ceil(log_2 nR).
  static std::size_t worstCaseCost(std::size_t b) { return cost(b, 3); }
};

// Real external sort-merge (Figure 18.2) over a file of fixed-size blocks.
// Records of type T are compared with Compare. The file is a vector of blocks; a
// block holds at most bfr records. Detail left open by the book: the input must be
// packed (every block full except possibly the last), which is how a file of
// fixed-length unspanned records is stored; runs are written packed the same way,
// so every pass writes exactly b blocks and the counted I/O equals the formula.
template <class T, class Compare = std::less<T>>
class ExternalSorter {
 public:
  using Block = std::vector<T>;
  using File = std::vector<Block>;  // also used for one run (temporary subfile)

  struct Result {
    File output;                    // the fully sorted file (one run)
    std::size_t block_reads = 0;
    std::size_t block_writes = 0;
    std::size_t peak_buffers = 0;   // most main-memory buffers in use at once
    std::vector<PassTrace> trace;   // same layout as SortPlan::trace
    std::size_t total() const { return block_reads + block_writes; }
  };

  ExternalSorter(std::size_t nB, std::size_t bfr, Compare comp = Compare())
      : nB_(nB), bfr_(bfr), comp_(comp) {
    if (nB_ < 3) throw std::invalid_argument("external sort needs nB >= 3");
    if (bfr_ == 0) throw std::invalid_argument("bfr must be positive");
  }

  std::size_t buffers() const { return nB_; }
  std::size_t blockingFactor() const { return bfr_; }

  Result sort(const File& input) const {
    checkPacked(input);
    Result res;
    const std::size_t b = input.size();
    if (b == 0) {
      res.trace.push_back(PassTrace{0, 0, 0, 0});
      return res;
    }

    // ---- Sorting phase (Figure 18.2): read k = nB blocks, sort, write a run. ----
    std::vector<File> runs;
    for (std::size_t first = 0; first < b; first += nB_) {
      std::size_t last = std::min(first + nB_, b);
      std::vector<T> buffer;
      for (std::size_t blk = first; blk < last; ++blk) {
        ++res.block_reads;  // read one block into a buffer
        buffer.insert(buffer.end(), input[blk].begin(), input[blk].end());
      }
      res.peak_buffers = std::max(res.peak_buffers, last - first);
      // Internal sort of the records in the buffer (footnote 6: any in-memory sort).
      std::stable_sort(buffer.begin(), buffer.end(), comp_);
      runs.push_back(writeRun(buffer, res));
    }
    res.trace.push_back(describe(0, runs));

    // ---- Merging phase: merge dM = min(nB - 1, nR) subfiles at a time. ----
    const std::size_t dM = std::min(nB_ - 1, runs.size());
    std::size_t pass = 0;
    while (runs.size() > 1) {
      ++pass;
      std::vector<File> next;
      for (std::size_t g = 0; g < runs.size(); g += dM) {
        std::size_t gend = std::min(g + dM, runs.size());
        // "read next k-1 subfiles or remaining subfiles one block at a time;
        //  merge and write as new subfile one block at a time" (Figure 18.2).
        next.push_back(mergeRuns(runs, g, gend, res));
      }
      runs.swap(next);
      res.trace.push_back(describe(pass, runs));
    }
    res.output = std::move(runs.front());
    return res;
  }

 private:
  std::size_t nB_;
  std::size_t bfr_;
  Compare comp_;

  void checkPacked(const File& f) const {
    for (std::size_t i = 0; i < f.size(); ++i) {
      if (f[i].empty() || f[i].size() > bfr_ || (i + 1 < f.size() && f[i].size() != bfr_)) {
        throw std::invalid_argument("input file must be packed: full blocks except the last");
      }
    }
  }

  // Write sorted records as a run, one block (bfr records) at a time.
  File writeRun(const std::vector<T>& records, Result& res) const {
    File run;
    for (std::size_t i = 0; i < records.size(); i += bfr_) {
      std::size_t e = std::min(i + bfr_, records.size());
      run.emplace_back(records.begin() + static_cast<std::ptrdiff_t>(i),
                       records.begin() + static_cast<std::ptrdiff_t>(e));
      ++res.block_writes;
    }
    return run;
  }

  // dM-way merge of runs[g, gend) using one input buffer per run (one block each),
  // one output buffer, and a min-heap over the current record of each run.
  File mergeRuns(const std::vector<File>& runs, std::size_t g, std::size_t gend,
                 Result& res) const {
    struct Cursor {
      const File* run;
      std::size_t block = 0;  // block of the run currently in the buffer
      std::size_t pos = 0;    // next record inside that block
    };
    struct Entry {
      T value;
      std::size_t cursor;  // which input run the value came from
    };
    std::vector<Cursor> cur;
    for (std::size_t r = g; r < gend; ++r) cur.push_back(Cursor{&runs[r], 0, 0});
    res.peak_buffers = std::max(res.peak_buffers, cur.size() + 1);  // inputs + output

    // Min-heap; ties broken by run number so the merge is deterministic and stable.
    auto greater = [this](const Entry& x, const Entry& y) {
      if (comp_(y.value, x.value)) return true;
      if (comp_(x.value, y.value)) return false;
      return x.cursor > y.cursor;
    };
    std::priority_queue<Entry, std::vector<Entry>, decltype(greater)> heap(greater);
    for (std::size_t c = 0; c < cur.size(); ++c) {
      ++res.block_reads;  // first block of each run into its input buffer
      heap.push(Entry{(*cur[c].run)[0][0], c});
      cur[c].pos = 1;
    }

    File out;
    Block outbuf;
    while (!heap.empty()) {
      Entry e = heap.top();
      heap.pop();
      outbuf.push_back(e.value);
      if (outbuf.size() == bfr_) {  // output buffer full: write one block
        out.push_back(std::move(outbuf));
        outbuf.clear();
        ++res.block_writes;
      }
      Cursor& c = cur[e.cursor];
      const File& run = *c.run;
      if (c.pos == run[c.block].size()) {  // input buffer exhausted: next block
        ++c.block;
        c.pos = 0;
        if (c.block < run.size()) ++res.block_reads;
      }
      if (c.block < run.size()) {
        heap.push(Entry{run[c.block][c.pos], e.cursor});
        ++c.pos;
      }
    }
    if (!outbuf.empty()) {
      out.push_back(std::move(outbuf));
      ++res.block_writes;
    }
    return out;
  }

  static PassTrace describe(std::size_t pass, const std::vector<File>& runs) {
    PassTrace t;
    t.pass = pass;
    t.runs = runs.size();
    for (const File& r : runs) t.run_blocks = std::max(t.run_blocks, r.size());
    t.last_run_blocks = runs.empty() ? 0 : runs.back().size();
    return t;
  }
};

}  // namespace external_sort
}  // namespace dbbook
