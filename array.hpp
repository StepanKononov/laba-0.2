#pragma once

#include <cstddef>
#include <cstdlib>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

template <typename T>
class Array final {
public:
    Array() : Array(8) {}

    explicit Array(int capacity) : capacity_(capacity) {
        if (capacity == 0) {
            return;
        }
        const auto padding = alignof(T) - 1;
        const auto maxCapacity = (std::numeric_limits<std::size_t>::max() - padding) / sizeof(T);
        if (capacity < 0 || static_cast<std::size_t>(capacity) > maxCapacity) {
            throw std::bad_array_new_length();
        }
        const auto bytes = static_cast<std::size_t>(capacity) * sizeof(T);
        auto space = bytes + padding;
        storage_ = std::malloc(space);
        if (!storage_) {
            throw std::bad_alloc();
        }
        void* start = storage_;
        data_ = static_cast<T*>(std::align(alignof(T), bytes, start, space));
    }

    ~Array() {
        destroyRange(0, size_);
        std::free(storage_);
    }

    Array(const Array& other) : Array(other.capacity_) {
        for (const T& value : other) {
            append(value);
        }
    }

    Array(Array&& other) noexcept {
        swap(other);
    }

    Array& operator=(Array other) noexcept {
        swap(other);
        return *this;
    }

    int size() const { return size_; }
    T& operator[](int index) { return data_[index]; }
    const T& operator[](int index) const { return data_[index]; }

    int insert(const T& value) {
        return insert(size_, value);
    }

    int insert(int index, const T& value) {
        if (index == size_ && size_ < capacity_) {
            append(value);
            return index;
        }

        T saved(value);
        if (size_ == capacity_) {
            Array larger(nextCapacity());
            moveRangeTo(larger, 0, index);
            larger.append(moveOrCopy(saved));
            moveRangeTo(larger, index, size_);
            swap(larger);
            return index;
        }

        for (int i = size_; i > index; --i) {
            fillHole(i, data_[i - 1], size_ + 1);
            data_[i - 1].~T();
        }
        fillHole(index, saved, size_ + 1);
        ++size_;
        return index;
    }

    void remove(int index) {
        data_[index].~T();
        for (int i = index; i < size_ - 1; ++i) {
            fillHole(i, data_[i + 1], size_);
            data_[i + 1].~T();
        }
        --size_;
    }

    template <typename Owner>
    class BasicIterator {
        friend class Array;
        Owner* owner_;
        int index_;
        int step_;

        BasicIterator(Owner* owner, int index, int step)
            : owner_(owner), index_(index), step_(step) {}

    public:
        bool hasNext() const { return index_ >= 0 && index_ < owner_->size(); }
        void next() { index_ += step_; }
        const T& get() const { return (*owner_)[index_]; }

        template <typename U = Owner, std::enable_if_t<!std::is_const_v<U>, int> = 0>
        void set(const T& value) { (*owner_)[index_] = value; }

        auto& operator*() const { return (*owner_)[index_]; }
        BasicIterator& operator++() {
            next();
            return *this;
        }
        BasicIterator operator++(int) {
            auto previous = *this;
            next();
            return previous;
        }
        bool operator==(const BasicIterator& other) const {
            return owner_ == other.owner_ && index_ == other.index_ && step_ == other.step_;
        }
        bool operator!=(const BasicIterator& other) const { return !(*this == other); }
    };

    using Iterator = BasicIterator<Array>;
    using ConstIterator = BasicIterator<const Array>;

    Iterator iterator() { return {this, 0, 1}; }
    ConstIterator iterator() const { return {this, 0, 1}; }
    Iterator reverseIterator() { return {this, size_ - 1, -1}; }
    ConstIterator reverseIterator() const { return {this, size_ - 1, -1}; }

    Iterator begin() { return iterator(); }
    ConstIterator begin() const { return iterator(); }
    Iterator end() { return {this, size_, 1}; }
    ConstIterator end() const { return {this, size_, 1}; }
    ConstIterator cbegin() const { return begin(); }
    ConstIterator cend() const { return end(); }

private:
    void* storage_ = nullptr;
    T* data_ = nullptr;
    int size_ = 0;
    int capacity_ = 0;

    void swap(Array& other) noexcept {
        std::swap(storage_, other.storage_);
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    int nextCapacity() const {
        if (capacity_ == 0) {
            return 1;
        }
        if (capacity_ > std::numeric_limits<int>::max() / 2) {
            throw std::bad_array_new_length();
        }
        return capacity_ * 2;
    }

    static decltype(auto) moveOrCopy(T& value) {
        if constexpr (std::is_move_constructible_v<T>) {
            return std::move(value);
        } else {
            return std::as_const(value);
        }
    }

    template <typename U>
    void append(U&& value) {
        ::new (static_cast<void*>(data_ + size_)) T(std::forward<U>(value));
        ++size_;
    }

    void moveRangeTo(Array& destination, int first, int end) {
        for (int i = first; i < end; ++i) {
            destination.append(moveOrCopy(data_[i]));
        }
    }

    void destroyRange(int first, int end) {
        while (end > first) {
            data_[--end].~T();
        }
    }

    void fillHole(int index, T& value, int liveEnd) {
        try {
            ::new (static_cast<void*>(data_ + index)) T(moveOrCopy(value));
        } catch (...) {
            destroyRange(index + 1, liveEnd);
            size_ = index;
            throw;
        }
    }
};
