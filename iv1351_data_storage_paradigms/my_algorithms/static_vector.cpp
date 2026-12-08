#include <algorithm>
#include <cstddef>
#include <functional>
#include <iostream>
#include <iterator>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T, std::size_t Capacity>
class StaticVector {
private:
    alignas(T) std::byte storage_[sizeof(T) * Capacity];
    std::size_t size_ = 0;

    // Pointer to slot `index` for *live* elements (launder is only valid on constructed objects).
    T* ptr(std::size_t index) noexcept {
        return std::launder(reinterpret_cast<T*>(storage_) + index);
    }
    const T* ptr(std::size_t index) const noexcept {
        return std::launder(reinterpret_cast<const T*>(storage_) + index);
    }

    // Pointer to an *uninitialized* slot, used as the target of placement new.
    void* raw(std::size_t index) noexcept {
        return reinterpret_cast<T*>(storage_) + index;
    }

    // Destroy elements [new_size, size_) and shrink. Compiles to nothing for trivial T.
    void truncate(std::size_t new_size) noexcept {
        if constexpr (!std::is_trivially_destructible_v<T>) {
            std::destroy(ptr(new_size), ptr(size_));
        }
        size_ = new_size;
    }

    // True if p points at one of our live elements.
    bool owns(const T* p) const noexcept {
        return std::less_equal<const T*>{}(begin(), p) && std::less<const T*>{}(p, end());
    }

public:
    using value_type = T;
    using iterator = T*;
    using const_iterator = const T*;

    StaticVector() = default;
    ~StaticVector() { clear(); }

    StaticVector(const StaticVector& other) {
        std::uninitialized_copy(other.begin(), other.end(), begin());
        size_ = other.size_;
    }

    // Without this, a user-declared copy ctor makes "moves" silently fall back to copies.
    StaticVector(StaticVector&& other) noexcept(std::is_nothrow_move_constructible_v<T>) {
        std::uninitialized_move(other.begin(), other.end(), begin());
        size_ = other.size_;
        other.clear();
    }

    StaticVector& operator=(const StaticVector& other) {
        if (this != &other) assign(other.begin(), other.end());
        return *this;
    }

    StaticVector& operator=(StaticVector&& other) noexcept(std::is_nothrow_move_assignable_v<T> &&
                                                           std::is_nothrow_move_constructible_v<T>) {
        if (this != &other) {
            assign(std::make_move_iterator(other.begin()), std::make_move_iterator(other.end()));
            other.clear();
        }
        return *this;
    }

    std::size_t size() const noexcept { return size_; }
    static constexpr std::size_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size_ == 0; }
    bool full() const noexcept { return size_ == Capacity; }

    T& operator[](std::size_t index) noexcept { return *ptr(index); }
    const T& operator[](std::size_t index) const noexcept { return *ptr(index); }

    T* data() noexcept { return ptr(0); }
    const T* data() const noexcept { return ptr(0); }

    iterator begin() noexcept { return ptr(0); }
    iterator end() noexcept { return ptr(size_); }
    const_iterator begin() const noexcept { return ptr(0); }
    const_iterator end() const noexcept { return ptr(size_); }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (full()) throw std::out_of_range("StaticVector full");
        T* p = ::new (raw(size_)) T(std::forward<Args>(args)...);
        ++size_;
        return *p;
    }

    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    void pop_back() noexcept {
        if (size_ == 0) return;
        truncate(size_ - 1);
    }

    void clear() noexcept { truncate(0); }

    // Replace the contents with the range [first, last).
    // `first`/`last` may be raw pointers (an address range), including a sub-range of
    // this vector itself, e.g. v.assign(v.begin() + 2, v.end()).
    template <class It>
    void assign(It first, It last) {
        const auto signed_n = std::distance(first, last);
        if (signed_n < 0) throw std::invalid_argument("StaticVector::assign: last < first");
        const auto n = static_cast<std::size_t>(signed_n);
        if (n > Capacity) throw std::length_error("StaticVector::assign: range exceeds capacity");

        // Self-assignment from our own storage: slide the sub-range down to index 0.
        if constexpr (std::is_pointer_v<It>) {
            if (n > 0 && owns(first)) {
                const auto offset = static_cast<std::size_t>(first - begin());
                if (offset > 0) std::move(begin() + offset, begin() + offset + n, begin());
                truncate(n);
                return;
            }
        }

        // Reuse already-constructed slots via assignment, construct the rest, destroy any excess.
        const std::size_t overlap = std::min(n, size_);
        It mid = std::next(first, static_cast<std::ptrdiff_t>(overlap));
        std::copy(first, mid, begin());
        if (n > size_) {
            std::uninitialized_copy(mid, last, end());
            size_ = n;
        } else {
            truncate(n);
        }
    }

    template <class... Args>
    iterator emplace(std::size_t idx, Args&&... args) {
        if (full()) throw std::out_of_range("StaticVector full");
        if (idx > size_) throw std::out_of_range("StaticVector::emplace: index out of range");
        if (idx == size_) return &emplace_back(std::forward<Args>(args)...);

        // Build the value first: args may reference an element that is about to be shifted.
        T tmp(std::forward<Args>(args)...);
        ::new (raw(size_)) T(std::move(*ptr(size_ - 1)));
        ++size_;
        // Shift [idx, old_size - 1) one slot right. memmove for trivially copyable T.
        std::move_backward(ptr(idx), ptr(size_ - 2), ptr(size_ - 1));
        *ptr(idx) = std::move(tmp);
        return ptr(idx);
    }

    iterator insert(std::size_t idx, const T& value) { return emplace(idx, value); }
    iterator insert(std::size_t idx, T&& value) { return emplace(idx, std::move(value)); }

    iterator insert_pos(const_iterator pos, const T& value) {
        return insert(static_cast<std::size_t>(pos - begin()), value);
    }

    iterator erase(const_iterator pos) {
        return erase(pos, pos + 1);
    }

    // Erase [first, last), shifting the tail left in one pass.
    iterator erase(const_iterator first, const_iterator last) {
        const auto idx = static_cast<std::size_t>(first - begin());
        const auto count = static_cast<std::size_t>(last - first);
        if (count == 0) return ptr(idx);
        std::move(ptr(idx + count), end(), ptr(idx));
        truncate(size_ - count);
        return ptr(idx);
    }

    friend std::ostream& operator<<(std::ostream& os, const StaticVector& vec) {
        os << "[";
        for (std::size_t i = 0; i < vec.size_; ++i) {
            if (i > 0) os << ", ";
            os << vec[i];
        }
        os << "]";
        return os;
    }
};
