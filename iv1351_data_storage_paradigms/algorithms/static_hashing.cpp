// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 16: Disk Storage, Basic File Structures, Hashing, and Modern Storage Architectures
// Section 16.8 Hashing Techniques (static hashing).
//
// Implemented algorithms:
//   - Algorithm 16.2(a) mod hash function applied to a character string K (p. 574)
//                                       -> InternalHashFile::mod_hash_string
//   - Algorithm 16.2(b) collision resolution by open addressing (p. 574)
//                                       -> InternalHashFile::open_addressing
//   - Folding hash function, example (235+964) mod 1000 = 199 (p. 574)
//                                       -> InternalHashFile::fold_hash
//   - Digit-picking hash function, example 301-67-8923 -> 172 (p. 574)
//                                       -> InternalHashFile::digit_extraction_hash
//   - Section 16.8.1 internal hashing, h(K) = K mod M (pp. 572-575), with the three
//     collision-resolution methods (pp. 574-575): open addressing, chaining
//     (Figure 16.8(b), p. 573) and multiple hashing
//                                       -> InternalHashFile::insert / search / remove
//   - Section 16.8.2 external hashing for disk files (pp. 575-577): M buckets of m
//     records, bucket number -> block address table (Figure 16.9, p. 576), overflow
//     chaining with record pointers (Figure 16.10, p. 576), search, insert, delete
//     with move-up of an overflow record and a list of unused overflow locations,
//     modification of a non-hash field and of the hash field (p. 577), block-access
//     counting                          -> ExternalHashFile
#pragma once

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace static_hashing {

// ---------------------------------------------------------------------------
// Internal hashing (Section 16.8.1): an array of M record positions (Figure 16.8(a)).
// ---------------------------------------------------------------------------
class InternalHashFile {
public:
    enum class Method { OpenAddressing, Chaining, MultipleHashing };
    using Key = std::uint64_t;
    using SecondHash = std::function<std::size_t(Key)>;

    // M = size of the address space. For Chaining, overflow_positions is the size of
    // the overflow space M .. M+O-1 (Figure 16.8(b)). For MultipleHashing, h2 is the
    // second hash function; the book does not fix one, so the default is the simple
    // deterministic h2(K) = (K div M) mod M.
    InternalHashFile(std::size_t M, Method method, std::size_t overflow_positions = 0,
                     SecondHash h2 = nullptr)
        : M_(M == 0 ? 1 : M), method_(method),
          slots_(M_ + (method == Method::Chaining ? overflow_positions : 0)), h2_(std::move(h2)) {
        if (!h2_) {
            const std::size_t m = M_;
            h2_ = [m](Key K) { return static_cast<std::size_t>((K / m) % m); };
        }
    }

    // Algorithm 16.2(a) (p. 574): temp <- 1; for i <- 1 to 20 do temp <- temp * code(K[i]) mod M;
    // hash_address <- temp mod M. The book fixes the key length at 20 characters; here
    // every character of K is used (pad K yourself to reproduce a fixed-length field).
    static std::size_t mod_hash_string(const std::string& K, std::size_t M) {
        if (M == 0) return 0;
        std::uint64_t temp = 1;
        for (char c : K) {
            const std::uint64_t code = static_cast<unsigned char>(c);  // code(K[i])
            temp = (temp * code) % M;
        }
        return static_cast<std::size_t>(temp % M);
    }

    // Folding (p. 574): split the decimal digits of K into groups of `group` digits from
    // the left, reverse every second group (as in the book's 235469 -> 235 + 964), add the
    // groups and take the result mod M.
    static std::uint64_t fold_hash(std::uint64_t K, std::size_t group, std::uint64_t M) {
        const std::string digits = std::to_string(K);
        if (group == 0) group = 1;
        std::uint64_t sum = 0;
        std::size_t part = 0;
        for (std::size_t pos = 0; pos < digits.size(); pos += group, ++part) {
            std::string g = digits.substr(pos, group);
            if (part % 2 == 1) g = std::string(g.rbegin(), g.rend());
            sum += std::stoull(g);
        }
        return M == 0 ? sum : sum % M;
    }

    // Digit picking (p. 574): concatenate the digits of K at the given 1-based positions
    // (non-digit characters such as '-' are skipped), e.g. 3rd, 5th, 8th of 301-67-8923 -> 172.
    static std::uint64_t digit_extraction_hash(const std::string& K,
                                               const std::vector<std::size_t>& positions) {
        std::string digits;
        for (char c : K)
            if (std::isdigit(static_cast<unsigned char>(c))) digits.push_back(c);
        std::uint64_t value = 0;
        for (std::size_t p : positions)
            if (p >= 1 && p <= digits.size()) value = value * 10 + static_cast<std::uint64_t>(digits[p - 1] - '0');
        return value;
    }

    // h(K) = K mod M (p. 572).
    std::size_t hash_address(Key K) const { return static_cast<std::size_t>(K % M_); }

    // Algorithm 16.2(b) (p. 574): starting at the hash address, check the subsequent
    // positions in order until an unused position is found. Returns new_hash_address,
    // or nothing when "all positions are full". A deleted position counts as unused.
    std::optional<std::size_t> open_addressing(std::size_t hash_address) const {
        std::size_t i = hash_address % M_;
        const std::size_t a = i;
        if (occupied(i)) {
            i = (i + 1) % M_;
            while (i != a && occupied(i)) i = (i + 1) % M_;
            if (i == a) return std::nullopt;  // all positions are full
        }
        return i;  // new_hash_address
    }

    // Insert a record <K, data>; returns false if K already exists or there is no room.
    bool insert(Key K, const std::string& data) {
        if (find_position(K) >= 0) return false;
        const std::size_t h = hash_address(K);
        switch (method_) {
        case Method::OpenAddressing: {
            const auto pos = open_addressing(h);
            if (!pos) return false;
            put(*pos, K, data);
            return true;
        }
        case Method::MultipleHashing: {
            // Apply h1; on a collision apply h2; on a further collision use open
            // addressing from h2 (p. 575).
            if (!occupied(h)) { put(h, K, data); return true; }
            const std::size_t h2 = h2_(K) % M_;
            const auto pos = open_addressing(h2);
            if (!pos) return false;
            put(*pos, K, data);
            return true;
        }
        case Method::Chaining: {
            if (!occupied(h)) { put(h, K, data); return true; }
            // Place the record in an unused overflow location (lowest-numbered, a
            // deterministic choice) and link it into the list of h. It is appended at
            // the end of the list, so for the first overflow record this is exactly
            // "set the pointer of the occupied hash address location" (p. 574).
            long long free_pos = -1;
            for (std::size_t p = M_; p < slots_.size(); ++p)
                if (!occupied(p)) { free_pos = static_cast<long long>(p); break; }
            if (free_pos < 0) return false;  // overflow space full
            std::size_t last = h;
            while (slots_[last].next != -1) last = static_cast<std::size_t>(slots_[last].next);
            put(static_cast<std::size_t>(free_pos), K, data);
            slots_[last].next = free_pos;
            return true;
        }
        }
        return false;
    }

    std::optional<std::string> search(Key K) const {
        const long long p = find_position(K);
        if (p < 0) return std::nullopt;
        return slots_[static_cast<std::size_t>(p)].data;
    }

    // Deletion. Open addressing / multiple hashing: the position is marked "deleted" so
    // that later searches keep probing past it (the book calls this deletion "rather
    // tricky", p. 575; tombstones are the simplest correct option). Chaining: if the
    // record is at its hash address, the first overflow record is moved into it;
    // otherwise the record is unlinked and its overflow location becomes unused.
    bool remove(Key K) {
        const long long p = find_position(K);
        if (p < 0) return false;
        const std::size_t pos = static_cast<std::size_t>(p);
        if (method_ != Method::Chaining) {
            slots_[pos].state = State::Deleted;
            return true;
        }
        if (pos < M_) {
            const long long nxt = slots_[pos].next;
            if (nxt == -1) {
                slots_[pos] = Slot{};
            } else {
                Slot& ov = slots_[static_cast<std::size_t>(nxt)];
                slots_[pos].key = ov.key;
                slots_[pos].data = ov.data;
                slots_[pos].next = ov.next;
                ov = Slot{};
            }
            return true;
        }
        // In overflow: unlink from the list starting at its hash address.
        std::size_t prev = hash_address(K);
        while (slots_[prev].next != p) prev = static_cast<std::size_t>(slots_[prev].next);
        slots_[prev].next = slots_[pos].next;
        slots_[pos] = Slot{};
        return true;
    }

    // Position (array index) holding K, or -1.
    long long position_of(Key K) const { return find_position(K); }
    // Overflow pointer of a position (chaining), -1 = null pointer (Figure 16.8(b)).
    long long overflow_pointer(std::size_t position) const { return slots_.at(position).next; }
    bool is_occupied(std::size_t position) const { return occupied(position); }
    std::size_t address_space_size() const { return M_; }
    std::size_t total_positions() const { return slots_.size(); }

private:
    enum class State { Empty, Occupied, Deleted };
    struct Slot {
        State state = State::Empty;
        Key key = 0;
        std::string data;
        long long next = -1;  // overflow pointer (chaining)
    };

    bool occupied(std::size_t i) const { return slots_[i].state == State::Occupied; }

    void put(std::size_t i, Key K, const std::string& data) {
        slots_[i].state = State::Occupied;
        slots_[i].key = K;
        slots_[i].data = data;
        slots_[i].next = -1;
    }

    bool holds(std::size_t i, Key K) const { return occupied(i) && slots_[i].key == K; }

    // Probe sequentially from `start` until K, an empty (never used) position, or wrap-around.
    long long probe_from(std::size_t start, Key K) const {
        std::size_t i = start % M_;
        for (std::size_t n = 0; n < M_; ++n, i = (i + 1) % M_) {
            if (slots_[i].state == State::Empty) return -1;
            if (holds(i, K)) return static_cast<long long>(i);
        }
        return -1;
    }

    // Retrieval uses the same sequence as insertion (p. 575).
    long long find_position(Key K) const {
        const std::size_t h = hash_address(K);
        switch (method_) {
        case Method::OpenAddressing:
            return probe_from(h, K);
        case Method::MultipleHashing:
            if (holds(h, K)) return static_cast<long long>(h);
            if (slots_[h].state == State::Empty) return -1;
            return probe_from(h2_(K) % M_, K);
        case Method::Chaining: {
            if (!occupied(h)) return -1;
            long long i = static_cast<long long>(h);
            while (i != -1) {
                if (holds(static_cast<std::size_t>(i), K)) return i;
                i = slots_[static_cast<std::size_t>(i)].next;
            }
            return -1;
        }
        }
        return -1;
    }

    std::size_t M_;
    Method method_;
    std::vector<Slot> slots_;  // positions 0..M-1 = address space, M.. = overflow space
    SecondHash h2_;
};

// ---------------------------------------------------------------------------
// External hashing for disk files (Section 16.8.2): M buckets of m records each,
// overflow records chained per bucket via record pointers (Figure 16.10).
// ---------------------------------------------------------------------------
class ExternalHashFile {
public:
    using Key = std::uint64_t;

    // A record pointer: block address plus relative record position in the block (p. 575).
    struct RecordPointer {
        std::size_t block = 0;
        std::size_t position = 0;
        bool null = true;
    };

    // M buckets, m = records per bucket, overflow_bfr = records per overflow block.
    // Block addresses (Figure 16.9): main bucket b lives at block b; overflow block j at
    // block M + j (a simple deterministic layout; the book keeps this table in the header).
    ExternalHashFile(std::size_t M, std::size_t m, std::size_t overflow_bfr)
        : M_(M == 0 ? 1 : M), m_(m == 0 ? 1 : m), obfr_(overflow_bfr == 0 ? 1 : overflow_bfr),
          buckets_(M_) {
        for (std::size_t b = 0; b < M_; ++b) bucket_table_.push_back(b);
    }

    // h(K) = K mod M gives the relative bucket number (p. 575).
    std::size_t hash(Key K) const { return static_cast<std::size_t>(K % M_); }
    // Figure 16.9: bucket number -> disk block address.
    std::size_t block_address(std::size_t bucket) const { return bucket_table_.at(bucket); }

    // Search on the hash field: read the bucket, then follow its overflow chain.
    std::optional<std::string> search(Key K) {
        accesses_ = 0;
        const Location loc = locate(K);
        if (!loc.found) return std::nullopt;
        return loc.in_bucket ? buckets_[loc.bucket].records[loc.index].data
                             : slot(loc.ptr).record.data;
    }

    // Insert: into the bucket if it has room, else into an unused overflow location
    // appended to the end of the bucket's overflow chain. Returns false on a duplicate key.
    bool insert(Key K, const std::string& data) {
        accesses_ = 0;
        if (locate(K).found) return false;
        place(Record{K, data});
        return true;
    }

    // Deletion (p. 577): remove the record from its bucket and move the first overflow
    // record into the bucket to replace it; a deleted overflow record is unlinked and its
    // location is put on the list of unused overflow locations.
    bool remove(Key K) {
        accesses_ = 0;
        const Location loc = locate(K);
        if (!loc.found) return false;
        Bucket& bk = buckets_[loc.bucket];
        if (loc.in_bucket) {
            if (bk.overflow.null) {
                bk.records.erase(bk.records.begin() + static_cast<std::ptrdiff_t>(loc.index));
            } else {
                const RecordPointer first = bk.overflow;
                bk.records[loc.index] = slot(first).record;
                bk.overflow = slot(first).next;
                free_location(first);
            }
            return true;
        }
        if (loc.prev.null) bk.overflow = slot(loc.ptr).next;
        else slot(loc.prev).next = slot(loc.ptr).next;
        free_location(loc.ptr);
        return true;
    }

    // Modify a non-hash field: rewrite the record in the same bucket (p. 577).
    bool modify_field(Key K, const std::string& data) {
        accesses_ = 0;
        const Location loc = locate(K);
        if (!loc.found) return false;
        if (loc.in_bucket) buckets_[loc.bucket].records[loc.index].data = data;
        else slot(loc.ptr).record.data = data;
        return true;
    }

    // Modify the hash field: delete the old record, insert the modified one (p. 577).
    bool modify_hash_field(Key old_K, Key new_K) {
        if (old_K == new_K) return search(old_K).has_value();
        const auto data = search(old_K);
        if (!data || search(new_K)) return false;
        remove(old_K);
        return insert(new_K, *data);
    }

    // Block (bucket) accesses (reads) of the last search/insert/remove/modify operation:
    // one for the main bucket plus one each time the overflow chain moves to another block.
    std::size_t block_accesses() const { return accesses_; }

    // Keys stored in the main bucket b, separated by spaces.
    std::string bucket_to_string(std::size_t b) const {
        std::ostringstream os;
        const auto& recs = buckets_.at(b).records;
        for (std::size_t i = 0; i < recs.size(); ++i) os << (i ? " " : "") << recs[i].key;
        return os.str();
    }
    // Keys on the overflow chain of bucket b, in chain order.
    std::string overflow_chain_to_string(std::size_t b) const {
        std::ostringstream os;
        RecordPointer p = buckets_.at(b).overflow;
        bool first = true;
        while (!p.null) {
            os << (first ? "" : " ") << slot(p).record.key;
            first = false;
            p = slot(p).next;
        }
        return os.str();
    }
    // Record pointer of an overflow record as "(block address,position)", "" otherwise.
    std::string record_pointer_of(Key K) const {
        const std::size_t b = hash(K);
        RecordPointer p = buckets_[b].overflow;
        while (!p.null) {
            if (slot(p).record.key == K) {
                std::ostringstream os;
                os << "(" << M_ + p.block << "," << p.position << ")";
                return os.str();
            }
            p = slot(p).next;
        }
        return "";
    }
    std::size_t overflow_block_count() const { return overflow_.size(); }
    std::size_t bucket_count() const { return M_; }
    std::size_t records_per_bucket() const { return m_; }

private:
    struct Record {
        Key key = 0;
        std::string data;
    };
    struct OverflowSlot {
        bool used = false;
        Record record;
        RecordPointer next;  // next record on the same bucket's chain
    };
    struct Bucket {
        std::vector<Record> records;  // at most m records
        RecordPointer overflow;       // first overflow record
    };
    struct Location {
        bool found = false;
        std::size_t bucket = 0;
        bool in_bucket = false;
        std::size_t index = 0;   // in bucket
        RecordPointer ptr;       // in overflow
        RecordPointer prev;      // predecessor on the chain (null = bucket header)
    };

    OverflowSlot& slot(const RecordPointer& p) { return overflow_[p.block][p.position]; }
    const OverflowSlot& slot(const RecordPointer& p) const { return overflow_[p.block][p.position]; }

    // Locate K, counting block reads.
    Location locate(Key K) {
        Location loc;
        loc.bucket = hash(K);
        const Bucket& bk = buckets_[loc.bucket];
        ++accesses_;  // read the main bucket
        for (std::size_t i = 0; i < bk.records.size(); ++i)
            if (bk.records[i].key == K) {
                loc.found = true;
                loc.in_bucket = true;
                loc.index = i;
                return loc;
            }
        bool have_block = false;
        std::size_t current_block = 0;
        RecordPointer prev;
        RecordPointer p = bk.overflow;
        while (!p.null) {
            if (!have_block || p.block != current_block) {
                ++accesses_;  // read another overflow block
                current_block = p.block;
                have_block = true;
            }
            if (slot(p).record.key == K) {
                loc.found = true;
                loc.ptr = p;
                loc.prev = prev;
                return loc;
            }
            prev = p;
            p = slot(p).next;
        }
        return loc;
    }

    void place(const Record& r) {
        Bucket& bk = buckets_[hash(r.key)];
        if (bk.records.size() < m_) {
            bk.records.push_back(r);
            return;
        }
        const RecordPointer loc = allocate_location();
        slot(loc).used = true;
        slot(loc).record = r;
        slot(loc).next = RecordPointer{};
        if (bk.overflow.null) {
            bk.overflow = loc;
        } else {
            RecordPointer last = bk.overflow;
            while (!slot(last).next.null) last = slot(last).next;
            slot(last).next = loc;
        }
    }

    // List of unused overflow locations (p. 577): take the head; when it is empty a new
    // overflow block is added and its positions are appended in order.
    RecordPointer allocate_location() {
        if (free_.empty()) {
            overflow_.emplace_back(obfr_);
            for (std::size_t i = 0; i < obfr_; ++i)
                free_.push_back(RecordPointer{overflow_.size() - 1, i, false});
        }
        const RecordPointer p = free_.front();
        free_.pop_front();
        return p;
    }

    // A freed location goes to the head of the unused list (reused first).
    void free_location(const RecordPointer& p) {
        slot(p) = OverflowSlot{};
        free_.push_front(p);
    }

    std::size_t M_;
    std::size_t m_;
    std::size_t obfr_;
    std::vector<Bucket> buckets_;
    std::vector<std::size_t> bucket_table_;               // Figure 16.9
    std::vector<std::vector<OverflowSlot>> overflow_;     // overflow blocks
    std::deque<RecordPointer> free_;                      // unused overflow locations
    std::size_t accesses_ = 0;
};

}  // namespace static_hashing
}  // namespace dbbook
