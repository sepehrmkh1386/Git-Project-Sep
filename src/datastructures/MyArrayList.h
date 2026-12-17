#pragma once
#include "common/VcsException.h"
using namespace std;

// Hand-written dynamic array (ISSUE-03).
// Complexity: get/set O(1), add (tail) amortized O(1), insertAt/removeAt O(n),
// sort O(n log n) with merge sort. Memory: O(n).
template <typename T>
class MyArrayList {
public:
    MyArrayList() : data_(nullptr), size_(0), capacity_(0) {}

    MyArrayList(const MyArrayList& other)
        : data_(nullptr), size_(0), capacity_(0) {
        copyFrom(other);
    }

    MyArrayList& operator=(const MyArrayList& other) {
        if (this != &other) {
            delete[] data_;
            data_ = nullptr;
            size_ = 0;
            capacity_ = 0;
            copyFrom(other);
        }
        return *this;
    }

    // Move operations steal the buffer (no std::move needed)
    MyArrayList(MyArrayList&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    MyArrayList& operator=(MyArrayList&& other) noexcept {
        if (this != &other) {
            delete[] data_;
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    ~MyArrayList() { delete[] data_; }

    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }
    int capacity() const { return capacity_; }

    void add(const T& value) {
        ensureCapacity(size_ + 1);
        data_[size_++] = value;
    }

    void insertAt(int index, const T& value) {
        if (index < 0 || index > size_) throw IndexOutOfBoundsException();
        ensureCapacity(size_ + 1);
        for (int i = size_; i > index; i--) data_[i] = data_[i - 1];
        data_[index] = value;
        size_++;
    }

    T& get(int index) {
        checkIndex(index);
        return data_[index];
    }

    const T& get(int index) const {
        checkIndex(index);
        return data_[index];
    }

    void set(int index, const T& value) {
        checkIndex(index);
        data_[index] = value;
    }

    T removeAt(int index) {
        checkIndex(index);
        T removed = data_[index];
        for (int i = index; i < size_ - 1; i++) data_[i] = data_[i + 1];
        size_--;
        return removed;
    }

    void clear() { size_ = 0; }

    T& operator[](int index) { return get(index); }
    const T& operator[](int index) const { return get(index); }

    // Linear search with == ; returns -1 when not found
    int indexOf(const T& value) const {
        for (int i = 0; i < size_; i++) {
            if (data_[i] == value) return i;
        }
        return -1;
    }

    bool contains(const T& value) const { return indexOf(value) != -1; }

    // Stable merge sort. less(a, b) must return true when a goes before b.
    template <typename Less>
    void sort(Less less) {
        if (size_ < 2) return;
        T* buffer = new T[size_];
        mergeSort(0, size_ - 1, buffer, less);
        delete[] buffer;
    }

    // Sort with operator<
    void sort() {
        sort([](const T& a, const T& b) { return a < b; });
    }

private:
    T* data_;
    int size_;
    int capacity_;

    void checkIndex(int index) const {
        if (index < 0 || index >= size_) throw IndexOutOfBoundsException();
    }

    void copyFrom(const MyArrayList& other) {
        if (other.size_ == 0) return;
        data_ = new T[other.capacity_];
        capacity_ = other.capacity_;
        size_ = other.size_;
        for (int i = 0; i < size_; i++) data_[i] = other.data_[i];
    }

    void ensureCapacity(int needed) {
        if (needed <= capacity_) return;
        int newCapacity = capacity_ == 0 ? 4 : capacity_ * 2;
        while (newCapacity < needed) newCapacity *= 2;
        T* newData = new T[newCapacity];
        for (int i = 0; i < size_; i++) newData[i] = data_[i];
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
    }

    template <typename Less>
    void mergeSort(int left, int right, T* buffer, Less& less) {
        if (left >= right) return;
        int mid = left + (right - left) / 2;
        mergeSort(left, mid, buffer, less);
        mergeSort(mid + 1, right, buffer, less);
        int i = left, j = mid + 1, k = left;
        while (i <= mid && j <= right) {
            // take from the right only if strictly smaller: keeps it stable
            if (less(data_[j], data_[i])) buffer[k++] = data_[j++];
            else buffer[k++] = data_[i++];
        }
        while (i <= mid) buffer[k++] = data_[i++];
        while (j <= right) buffer[k++] = data_[j++];
        for (int t = left; t <= right; t++) data_[t] = buffer[t];
    }
};
