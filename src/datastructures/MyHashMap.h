#pragma once
#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
#include "datastructures/MyHash.h"
using namespace std;

template <typename K, typename V, typename Hash = MyHash<K>>
class MyHashMap {
private:
    struct Entry {
        K key;
        V value;
        Entry* next;
        Entry(const K& k, const V& v, Entry* n) : key(k), value(v), next(n) {}
    };

public:
    MyHashMap() : buckets_(nullptr), capacity_(0), size_(0) { allocate(16); }

    MyHashMap(const MyHashMap& other)
        : buckets_(nullptr), capacity_(0), size_(0), hash_(other.hash_) {
        allocate(other.capacity_ == 0 ? 16 : other.capacity_);
        other.forEach([this](const K& key, const V& value) { put(key, value); });
    }

    MyHashMap& operator=(const MyHashMap& other) {
        if (this != &other) {
            clear();
            other.forEach([this](const K& key, const V& value) { put(key, value); });
        }
        return *this;
    }

    MyHashMap(MyHashMap&& other) noexcept
        : buckets_(other.buckets_),
          capacity_(other.capacity_),
          size_(other.size_),
          hash_(other.hash_) {
        other.buckets_ = nullptr;
        other.capacity_ = 0;
        other.size_ = 0;
    }

    MyHashMap& operator=(MyHashMap&& other) noexcept {
        if (this != &other) {
            clear();
            delete[] buckets_;
            buckets_ = other.buckets_;
            capacity_ = other.capacity_;
            size_ = other.size_;
            hash_ = other.hash_;
            other.buckets_ = nullptr;
            other.capacity_ = 0;
            other.size_ = 0;
        }
        return *this;
    }

    ~MyHashMap() {
        clear();
        delete[] buckets_;
    }

    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }
    int capacity() const { return capacity_; }

    bool put(const K& key, const V& value) {
        if (capacity_ == 0) allocate(16);
        Entry* existing = findEntry(key);
        if (existing != nullptr) {
            existing->value = value;
            return false;
        }
        if (size_ + 1 > capacity_ * 3 / 4) rehash(capacity_ * 2);
        int index = indexFor(key);
        buckets_[index] = new Entry(key, value, buckets_[index]);
        size_++;
        return true;
    }

    V* find(const K& key) {
        Entry* e = findEntry(key);
        return e == nullptr ? nullptr : &e->value;
    }

    const V* find(const K& key) const {
        Entry* e = findEntry(key);
        return e == nullptr ? nullptr : &e->value;
    }

    V& get(const K& key) {
        Entry* e = findEntry(key);
        if (e == nullptr) throw KeyNotFoundException();
        return e->value;
    }

    const V& get(const K& key) const {
        Entry* e = findEntry(key);
        if (e == nullptr) throw KeyNotFoundException();
        return e->value;
    }

    bool containsKey(const K& key) const { return findEntry(key) != nullptr; }

    bool remove(const K& key) {
        if (capacity_ == 0) return false;
        Entry** link = &buckets_[indexFor(key)];
        while (*link != nullptr) {
            if ((*link)->key == key) {
                Entry* doomed = *link;
                *link = doomed->next;
                delete doomed;
                size_--;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    void clear() {
        for (int i = 0; i < capacity_; i++) {
            Entry* cur = buckets_[i];
            while (cur != nullptr) {
                Entry* next = cur->next;
                delete cur;
                cur = next;
            }
            buckets_[i] = nullptr;
        }
        size_ = 0;
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (int i = 0; i < capacity_; i++) {
            for (Entry* e = buckets_[i]; e != nullptr; e = e->next) fn(e->key, e->value);
        }
    }

    MyArrayList<K> keys() const {
        MyArrayList<K> result;
        forEach([&result](const K& key, const V&) { result.add(key); });
        return result;
    }

    int longestChain() const {
        int longest = 0;
        for (int i = 0; i < capacity_; i++) {
            int length = 0;
            for (Entry* e = buckets_[i]; e != nullptr; e = e->next) length++;
            if (length > longest) longest = length;
        }
        return longest;
    }

private:
    Entry** buckets_;
    int capacity_;
    int size_;
    Hash hash_;

    void allocate(int capacity) {
        buckets_ = new Entry*[capacity];
        for (int i = 0; i < capacity; i++) buckets_[i] = nullptr;
        capacity_ = capacity;
    }

    int indexFor(const K& key) const {
        return static_cast<int>(hash_(key) % static_cast<unsigned int>(capacity_));
    }

    Entry* findEntry(const K& key) const {
        if (capacity_ == 0) return nullptr;
        for (Entry* e = buckets_[indexFor(key)]; e != nullptr; e = e->next) {
            if (e->key == key) return e;
        }
        return nullptr;
    }

    void rehash(int newCapacity) {
        Entry** oldBuckets = buckets_;
        int oldCapacity = capacity_;
        allocate(newCapacity);
        for (int i = 0; i < oldCapacity; i++) {
            Entry* cur = oldBuckets[i];
            while (cur != nullptr) {
                Entry* next = cur->next;
                int index = indexFor(cur->key);
                cur->next = buckets_[index];
                buckets_[index] = cur;
                cur = next;
            }
        }
        delete[] oldBuckets;
    }
};