// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 16: Disk Storage, Basic File Structures, Hashing, and Modern Storage Architectures
// Section 16.8.3 Hashing Techniques That Allow Dynamic File Expansion: extendible hashing
// (Fagin 1979), pp. 578-580, Figure 16.11 (p. 579).
//
// Implemented algorithms:
//   - Directory of 2^d bucket addresses indexed by the first (high-order) d bits of the
//     hash value, global depth d, local depth d' per bucket (p. 578)
//                                       -> ExtendibleHashFile::directory_index / search
//   - Insertion with bucket splitting on overflow (p. 578)
//                                       -> ExtendibleHashFile::insert / split_bucket
//   - Directory doubling when the overflowing bucket has d' = d (pp. 578-579)
//                                       -> ExtendibleHashFile::double_directory
//   - Deletion with merging of buddy buckets and directory halving when d > d' for
//     all buckets (p. 578)              -> ExtendibleHashFile::remove / merge_buckets /
//                                          halve_directory
// The bit order is a constructor option: MostSignificant (as in the book) or
// LeastSignificant (used by some course quizzes).
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace extendible {

enum class BitOrder { MostSignificant, LeastSignificant };

class ExtendibleHashFile {
public:
    using Key = std::uint64_t;
    using HashFunction = std::function<std::uint64_t(Key)>;

    // bucket_capacity = records per bucket; hash_bits = k, the number of bits in a hash
    // value (maximum directory size 2^k, p. 580). The default hash function is
    // h(K) = K mod 2^k, so a precomputed k-bit hash value can be inserted directly as K.
    // The file starts with one bucket and global depth d = 0.
    ExtendibleHashFile(std::size_t bucket_capacity, unsigned hash_bits,
                       BitOrder order = BitOrder::MostSignificant, HashFunction h = nullptr)
        : capacity_(bucket_capacity == 0 ? 1 : bucket_capacity),
          k_(hash_bits == 0 ? 1 : (hash_bits > 63 ? 63 : hash_bits)), order_(order), h_(std::move(h)) {
        buckets_.push_back(Bucket{});
        directory_.push_back(0);
    }

    // Parse a bit string such as "10111" into an integer.
    static std::uint64_t parse_bits(const std::string& bits) {
        std::uint64_t v = 0;
        for (char c : bits) {
            if (c != '0' && c != '1') throw std::invalid_argument("parse_bits: not a bit string");
            v = (v << 1) | static_cast<std::uint64_t>(c - '0');
        }
        return v;
    }
    // Format v with `width` bits.
    static std::string to_bits(std::uint64_t v, unsigned width) {
        std::string s;
        for (unsigned i = width; i-- > 0;) s.push_back(((v >> i) & 1u) ? '1' : '0');
        return s;
    }

    // The hash value of a record: a k-bit string (p. 578).
    std::uint64_t hash_value(Key K) const {
        const std::uint64_t h = h_ ? h_(K) : K;
        return h & mask(k_);
    }

    // Directory index: the first d bits of the hash value (high-order, as in the book),
    // or the last d bits for BitOrder::LeastSignificant.
    std::size_t directory_index(std::uint64_t hash) const {
        if (d_ == 0) return 0;
        if (order_ == BitOrder::MostSignificant) return static_cast<std::size_t>(hash >> (k_ - d_));
        return static_cast<std::size_t>(hash & mask(d_));
    }

    // Retrieval: one access to the directory, one to the bucket (p. 578).
    bool search(Key K) const {
        const std::uint64_t h = hash_value(K);
        const Bucket& b = buckets_[directory_[directory_index(h)]];
        return std::find(b.records.begin(), b.records.end(), K) != b.records.end();
    }
    bool search_bits(const std::string& bits) const { return search(parse_bits(bits)); }

    // Insertion (pp. 578-579). If the target bucket is full it is split; if its local depth
    // equals the global depth the directory is doubled first. Repeats until the record fits.
    // If d' already equals k the bucket cannot be split and the record is kept in the bucket
    // beyond its capacity (an overflow the book does not discuss; simplest option).
    bool insert(Key K) {
        if (search(K)) return false;
        const std::uint64_t h = hash_value(K);
        for (;;) {
            const std::size_t b = directory_[directory_index(h)];
            if (buckets_[b].records.size() < capacity_ || buckets_[b].local_depth >= k_) {
                buckets_[b].records.push_back(K);
                ++records_;
                return true;
            }
            if (buckets_[b].local_depth == d_) double_directory();
            split_bucket(b);
        }
    }
    bool insert_bits(const std::string& bits) { return insert(parse_bits(bits)); }

    // Deletion: remove the record, merge the bucket with its buddy while they fit in one
    // bucket, then halve the directory while d > d' for all buckets (p. 578).
    bool remove(Key K) {
        const std::uint64_t h = hash_value(K);
        const std::size_t b = directory_[directory_index(h)];
        auto& recs = buckets_[b].records;
        const auto it = std::find(recs.begin(), recs.end(), K);
        if (it == recs.end()) return false;
        recs.erase(it);
        --records_;
        merge_buckets(b);
        while (d_ > 0 && max_local_depth() < d_) halve_directory();
        return true;
    }
    bool remove_bits(const std::string& bits) { return remove(parse_bits(bits)); }

    // Doubling (p. 578): d increases by one; each old location splits into two locations
    // with the same pointer value as the original.
    void double_directory() {
        if (d_ >= k_) throw std::length_error("extendible hashing: directory already 2^k");
        std::vector<std::size_t> next(directory_.size() * 2);
        for (std::size_t i = 0; i < next.size(); ++i)
            next[i] = order_ == BitOrder::MostSignificant ? directory_[i >> 1]
                                                          : directory_[i & (directory_.size() - 1)];
        directory_.swap(next);
        ++d_;
    }

    // Halving (p. 578): allowed when d > d' for all buckets; d decreases by one.
    void halve_directory() {
        if (d_ == 0 || max_local_depth() >= d_) return;
        std::vector<std::size_t> next(directory_.size() / 2);
        for (std::size_t i = 0; i < next.size(); ++i)
            next[i] = order_ == BitOrder::MostSignificant ? directory_[2 * i] : directory_[i];
        directory_.swap(next);
        --d_;
    }

    // Bucket splitting (p. 578): the records of bucket b (local depth d' < d) are
    // distributed over b and a new bucket on bit d'+1; both get local depth d'+1 and the
    // directory locations that differ in that bit point to the two distinct buckets.
    void split_bucket(std::size_t b) {
        const unsigned ld = buckets_[b].local_depth;
        if (ld >= d_) throw std::logic_error("split_bucket: local depth must be < global depth");
        const std::size_t nb = new_bucket();
        buckets_[b].local_depth = ld + 1;
        buckets_[nb].local_depth = ld + 1;
        const unsigned bit = index_bit(ld + 1);
        for (std::size_t i = 0; i < directory_.size(); ++i)
            if (directory_[i] == b && ((i >> bit) & 1u)) directory_[i] = nb;
        std::vector<Key> old;
        old.swap(buckets_[b].records);
        for (Key K : old) buckets_[directory_[directory_index(hash_value(K))]].records.push_back(K);
    }

    // Merging: while bucket b (local depth d' > 0) and its buddy (same first d'-1 bits,
    // also local depth d') fit in one bucket, combine them into a bucket of depth d'-1.
    void merge_buckets(std::size_t b) {
        while (buckets_[b].local_depth > 0) {
            const unsigned ld = buckets_[b].local_depth;
            std::size_t i = 0;
            while (directory_[i] != b) ++i;
            const std::size_t buddy = directory_[i ^ (std::size_t{1} << index_bit(ld))];
            if (buddy == b || buckets_[buddy].local_depth != ld) return;
            if (buckets_[b].records.size() + buckets_[buddy].records.size() > capacity_) return;
            for (Key K : buckets_[buddy].records) buckets_[b].records.push_back(K);
            for (auto& e : directory_)
                if (e == buddy) e = b;
            buckets_[buddy] = Bucket{};
            buckets_[buddy].alive = false;
            free_.push_back(buddy);
            buckets_[b].local_depth = ld - 1;
        }
    }

    unsigned global_depth() const { return d_; }
    unsigned hash_bits() const { return k_; }
    std::size_t directory_size() const { return directory_.size(); }
    std::size_t record_count() const { return records_; }
    std::size_t bucket_capacity() const { return capacity_; }
    // Number of distinct buckets referenced by the directory.
    std::size_t num_buckets() const {
        return std::set<std::size_t>(directory_.begin(), directory_.end()).size();
    }
    // Bucket identity / local depth for a directory location or for a record.
    std::size_t bucket_id_at(std::size_t index) const { return directory_.at(index); }
    std::size_t bucket_id_at_bits(const std::string& index_bits) const {
        return bucket_id_at(static_cast<std::size_t>(parse_bits(index_bits)));
    }
    unsigned local_depth_at(std::size_t index) const { return buckets_[directory_.at(index)].local_depth; }
    std::size_t bucket_id_of(Key K) const { return directory_[directory_index(hash_value(K))]; }
    unsigned local_depth_of(Key K) const { return buckets_[bucket_id_of(K)].local_depth; }
    unsigned local_depth_of_bits(const std::string& bits) const { return local_depth_of(parse_bits(bits)); }

    // Bucket contents as "{a,b}" sorted ascending, in decimal or as k-bit strings.
    std::string bucket_at_to_string(std::size_t index, bool as_bits = false) const {
        return format(buckets_[directory_.at(index)].records, as_bits);
    }
    std::string bucket_of_to_string(Key K, bool as_bits = false) const {
        return format(buckets_[bucket_id_of(K)].records, as_bits);
    }

private:
    struct Bucket {
        unsigned local_depth = 0;  // d'
        std::vector<Key> records;
        bool alive = true;
    };

    static std::uint64_t mask(unsigned bits) {
        return bits >= 64 ? ~std::uint64_t{0} : ((std::uint64_t{1} << bits) - 1);
    }

    // Position, inside a d-bit directory index, of the j-th hash bit used (1-based).
    unsigned index_bit(unsigned j) const {
        return order_ == BitOrder::MostSignificant ? d_ - j : j - 1;
    }

    unsigned max_local_depth() const {
        unsigned m = 0;
        for (std::size_t b : directory_) m = std::max(m, buckets_[b].local_depth);
        return m;
    }

    std::size_t new_bucket() {
        if (!free_.empty()) {
            const std::size_t id = free_.back();
            free_.pop_back();
            buckets_[id] = Bucket{};
            return id;
        }
        buckets_.push_back(Bucket{});
        return buckets_.size() - 1;
    }

    std::string format(std::vector<Key> recs, bool as_bits) const {
        std::sort(recs.begin(), recs.end());
        std::ostringstream os;
        os << "{";
        for (std::size_t i = 0; i < recs.size(); ++i) {
            if (i) os << ",";
            if (as_bits) os << to_bits(hash_value(recs[i]), k_);
            else os << recs[i];
        }
        os << "}";
        return os.str();
    }

    std::size_t capacity_;
    unsigned k_;
    BitOrder order_;
    HashFunction h_;
    unsigned d_ = 0;                      // global depth
    std::vector<Bucket> buckets_;
    std::vector<std::size_t> directory_;  // 2^d bucket addresses
    std::vector<std::size_t> free_;       // ids of merged-away buckets, reused
    std::size_t records_ = 0;
};

}  // namespace extendible
}  // namespace dbbook
