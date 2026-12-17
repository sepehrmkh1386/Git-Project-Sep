#pragma once
#include "common/VcsException.h"
using namespace std;

template <typename T>
class MyLinkedList {
public:
    struct Node {
        T value;
        Node* prev;
        Node* next;
        explicit Node(const T& v) : value(v), prev(nullptr), next(nullptr) {}
    };

    MyLinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

    MyLinkedList(const MyLinkedList& other)
        : head_(nullptr), tail_(nullptr), size_(0) {
        copyFrom(other);
    }

    MyLinkedList& operator=(const MyLinkedList& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    MyLinkedList(MyLinkedList&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

    MyLinkedList& operator=(MyLinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~MyLinkedList() { clear(); }

    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }

    Node* head() const { return head_; }
    Node* tail() const { return tail_; }

    void add(const T& value) {
        Node* node = new Node(value);
        if (tail_ == nullptr) {
            head_ = tail_ = node;
        } else {
            node->prev = tail_;
            tail_->next = node;
            tail_ = node;
        }
        size_++;
    }

    void addFirst(const T& value) {
        Node* node = new Node(value);
        if (head_ == nullptr) {
            head_ = tail_ = node;
        } else {
            node->next = head_;
            head_->prev = node;
            head_ = node;
        }
        size_++;
    }

    T& getFirst() {
        if (head_ == nullptr) throw EmptyContainerException();
        return head_->value;
    }

    T& getLast() {
        if (tail_ == nullptr) throw EmptyContainerException();
        return tail_->value;
    }

    T& get(int index) {
        return nodeAt(index)->value;
    }

    const T& get(int index) const {
        return nodeAt(index)->value;
    }

    T removeFirst() {
        if (head_ == nullptr) throw EmptyContainerException();
        return unlink(head_);
    }

    T removeLast() {
        if (tail_ == nullptr) throw EmptyContainerException();
        return unlink(tail_);
    }

    T removeAt(int index) {
        return unlink(nodeAt(index));
    }

    bool remove(const T& value) {
        for (Node* cur = head_; cur != nullptr; cur = cur->next) {
            if (cur->value == value) {
                unlink(cur);
                return true;
            }
        }
        return false;
    }

    int indexOf(const T& value) const {
        int i = 0;
        for (Node* cur = head_; cur != nullptr; cur = cur->next, i++) {
            if (cur->value == value) return i;
        }
        return -1;
    }

    bool contains(const T& value) const { return indexOf(value) != -1; }

    void clear() {
        Node* cur = head_;
        while (cur != nullptr) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* cur = head_; cur != nullptr; cur = cur->next) fn(cur->value);
    }

    template <typename Fn>
    void forEachReverse(Fn fn) const {
        for (Node* cur = tail_; cur != nullptr; cur = cur->prev) fn(cur->value);
    }

private:
    Node* head_;
    Node* tail_;
    int size_;

    Node* nodeAt(int index) const {
        if (index < 0 || index >= size_) throw IndexOutOfBoundsException();
        if (index < size_ / 2) {
            Node* cur = head_;
            for (int i = 0; i < index; i++) cur = cur->next;
            return cur;
        }
        Node* cur = tail_;
        for (int i = size_ - 1; i > index; i--) cur = cur->prev;
        return cur;
    }

    T unlink(Node* node) {
        T value = node->value;
        if (node->prev != nullptr) node->prev->next = node->next;
        else head_ = node->next;
        if (node->next != nullptr) node->next->prev = node->prev;
        else tail_ = node->prev;
        delete node;
        size_--;
        return value;
    }

    void copyFrom(const MyLinkedList& other) {
        for (Node* cur = other.head_; cur != nullptr; cur = cur->next) add(cur->value);
    }
};