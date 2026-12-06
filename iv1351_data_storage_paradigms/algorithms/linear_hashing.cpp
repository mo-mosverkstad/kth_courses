// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 16: Disk Storage, Basic File Structures, Hashing, and Modern Storage Architectures
// Section 16.8.3 Hashing Techniques That Allow Dynamic File Expansion: linear hashing
// (Litwin 1980), pp. 580-582.
//
// Implemented algorithms:
//   - Sequence of hash functions h_j(K) = K mod (2^j * M), j = 0, 1, 2, ... (p. 582)
//                                       -> LinearHashFile::h
//   - Split of bucket n into n and 2^j*M + n using h_{j+1}, triggered by an overflow
//     record in any bucket (pp. 580-581); n reset to 0 and j incremented after a full
//     round (p. 582)                    -> LinearHashFile::insert / split
//   - Splitting controlled by monitoring the file load factor l = r / (bfr * N), with
//     linear recombination of buckets when l falls below a threshold (p. 582)
//                                       -> LinearHashFile::load_factor / split / combine
//   - Overflow chains per bucket (p. 580)
//   - Algorithm 16.3 The Search Procedure for Linear Hashing (p. 582)
//                                       -> LinearHashFile::search_address / search
// Deletion details are deferred by the book to Litwin (1980) (footnote 15, p. 582); the
// simplest option is used: remove the record and move an overflow record into the bucket.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace dbbook {
namespace linear {

class LinearHashFile {
public:
    using Key = std::uint64_t;
    enum class SplitPolicy { OnOverflow, LoadFactor };

    // M initial buckets, bfr records per bucket (and per overflow block).
    // OnOverflow: split bucket n whenever an insertion creates an overflow record.
    // LoadFactor: split when l > split_threshold after an insertion, combine when
    // l < combine_threshold after a deletion (book example thresholds 0.9 and 0.7). One
    // split or combination per operation (simplest deterministic option).
    LinearHashFile(std::size_t M, std::size_t bfr, SplitPolicy policy = SplitPolicy::OnOverflow,
                   double split_threshold = 0.9, double combine_threshold = 0.7)
        : M_(M == 0 ? 1 : M), bfr_(bfr == 0 ? 1 : bfr), policy_(policy),
          split_threshold_(split_threshold), combine_threshold_(combine_threshold), buckets_(M_) {}

    // h_j(K) = K mod (2^j * M) (p. 582).
    std::size_t h(unsigned j, Key K) const {
        return static_cast<std::size_t>(K % (static_cast<std::uint64_t>(M_) << j));
    }

    // Algorithm 16.3 (p. 582):
    //   if n = 0 then m <- h_j(K)
    //   else begin m <- h_j(K); if m < n then m <- h_{j+1}(K) end;
    std::size_t search_address(Key K) const {
        std::size_t m;
        if (n_ == 0) {
            m = h(j_, K);  // m is the hash value of record with hash key K
        } else {
            m = h(j_, K);
            if (m < n_) m = h(j_ + 1, K);
        }
        return m;
    }

    // Algorithm 16.3, last line: search the bucket whose hash value is m (and its overflow,
    // if any). Block accesses: 1 for the bucket plus 1 per overflow block read.
    bool search(Key K) {
        const Bucket& b = buckets_[search_address(K)];
        accesses_ = 1;
        if (std::find(b.records.begin(), b.records.end(), K) != b.records.end()) return true;
        for (std::size_t i = 0; i < b.overflow.size(); ++i) {
            if (i % bfr_ == 0) ++accesses_;
            if (b.overflow[i] == K) return true;
        }
        return false;
    }

    // Insertion: place in bucket m = search_address(K), or in its overflow chain when the
    // bucket is full. An overflow record triggers a split of bucket n (OnOverflow), or
    // the load factor is checked (LoadFactor). Returns false on a duplicate key.
    bool insert(Key K) {
        if (search(K)) return false;
        const bool overflowed = place(search_address(K), K);
        ++records_;
        if (policy_ == SplitPolicy::OnOverflow) {
            if (overflowed) split();
        } else if (load_factor() > split_threshold_) {
            split();
        }
        return true;
    }

    // Deletion: remove K; if it was in the bucket proper and the bucket has overflow
    // records, move the first one in. In LoadFactor mode, combine when l is too low.
    bool remove(Key K) {
        Bucket& b = buckets_[search_address(K)];
        auto it = std::find(b.records.begin(), b.records.end(), K);
        if (it != b.records.end()) {
            b.records.erase(it);
            if (!b.overflow.empty()) {
                b.records.push_back(b.overflow.front());
                b.overflow.erase(b.overflow.begin());
            }
        } else {
            auto ot = std::find(b.overflow.begin(), b.overflow.end(), K);
            if (ot == b.overflow.end()) return false;
            b.overflow.erase(ot);
        }
        --records_;
        if (policy_ == SplitPolicy::LoadFactor && load_factor() < combine_threshold_) combine();
        return true;
    }

    // Split bucket n into bucket n and new bucket 2^j*M + n using h_{j+1} (pp. 580-581);
    // n <- n + 1; when n = 2^j*M all buckets use h_{j+1}: n <- 0, j <- j + 1 (p. 582).
    void split() {
        std::vector<Key> old = buckets_[n_].records;
        old.insert(old.end(), buckets_[n_].overflow.begin(), buckets_[n_].overflow.end());
        buckets_[n_] = Bucket{};
        buckets_.push_back(Bucket{});
        for (Key K : old) place(h(j_ + 1, K), K);
        ++n_;
        if (n_ == (M_ << j_)) {
            n_ = 0;
            ++j_;
        }
    }

    // Combination (p. 582): blocks are combined linearly, the reverse of split; the last
    // bucket N-1 is merged into its split partner and N is decremented. Never below M.
    bool combine() {
        if (buckets_.size() <= M_) return false;
        if (n_ == 0) {
            --j_;
            n_ = (M_ << j_) - 1;
        } else {
            --n_;
        }
        Bucket last = buckets_.back();
        buckets_.pop_back();
        for (Key K : last.records) place(n_, K);
        for (Key K : last.overflow) place(n_, K);
        return true;
    }

    // l = r / (bfr * N) (p. 582).
    double load_factor() const {
        return static_cast<double>(records_) / static_cast<double>(bfr_ * buckets_.size());
    }

    std::size_t split_pointer() const { return n_; }      // n
    unsigned level() const { return j_; }                  // j of h_j
    std::size_t num_buckets() const { return buckets_.size(); }  // N = 2^j*M + n
    std::size_t record_count() const { return records_; }
    std::size_t block_accesses() const { return accesses_; }
    std::size_t overflow_count(std::size_t b) const { return buckets_.at(b).overflow.size(); }

    // Keys in bucket b (main part), sorted, as "{a,b}"; overflow_to_string for its chain.
    std::string bucket_to_string(std::size_t b) const { return format(buckets_.at(b).records); }
    std::string overflow_to_string(std::size_t b) const { return format(buckets_.at(b).overflow); }

private:
    struct Bucket {
        std::vector<Key> records;   // at most bfr records
        std::vector<Key> overflow;  // overflow chain, bfr records per overflow block
    };

    // Returns true if the record went to the overflow chain.
    bool place(std::size_t b, Key K) {
        Bucket& bk = buckets_[b];
        if (bk.records.size() < bfr_) {
            bk.records.push_back(K);
            return false;
        }
        bk.overflow.push_back(K);
        return true;
    }

    static std::string format(std::vector<Key> v) {
        std::sort(v.begin(), v.end());
        std::ostringstream os;
        os << "{";
        for (std::size_t i = 0; i < v.size(); ++i) os << (i ? "," : "") << v[i];
        os << "}";
        return os.str();
    }

    std::size_t M_;
    std::size_t bfr_;
    SplitPolicy policy_;
    double split_threshold_;
    double combine_threshold_;
    std::vector<Bucket> buckets_;
    std::size_t n_ = 0;   // split pointer
    unsigned j_ = 0;      // current hash function h_j
    std::size_t records_ = 0;
    std::size_t accesses_ = 0;
};

}  // namespace linear
}  // namespace dbbook
