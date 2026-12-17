#pragma once
#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
using namespace std;

template <typename T>
struct DefaultLess {
    bool operator()(const T& a, const T& b) const { return a < b; }
};

template <typename T, typename Less = DefaultLess<T>>
class MyPriorityQueue {
public:
    MyPriorityQueue() {}
    explicit MyPriorityQueue(Less less) : less_(less) {}

    int size() const { return heap_.size(); }
    bool isEmpty() const { return heap_.isEmpty(); }

    void push(const T& value) {
        heap_.add(value);
        siftUp(heap_.size() - 1);
    }

    const T& top() const {
        if (heap_.isEmpty()) throw EmptyContainerException();
        return heap_.get(0);
    }

    T pop() {
        if (heap_.isEmpty()) throw EmptyContainerException();
        T result = heap_.get(0);
        int last = heap_.size() - 1;
        if (last > 0) heap_.set(0, heap_.get(last));
        heap_.removeAt(last);
        if (!heap_.isEmpty()) siftDown(0);
        return result;
    }

    void clear() { heap_.clear(); }

private:
    MyArrayList<T> heap_;
    Less less_;

    void swapAt(int a, int b) {
        T tmp = heap_.get(a);
        heap_.set(a, heap_.get(b));
        heap_.set(b, tmp);
    }

    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!less_(heap_.get(parent), heap_.get(index))) break;
            swapAt(parent, index);
            index = parent;
        }
    }

    void siftDown(int index) {
        int n = heap_.size();
        while (true) {
            int left = 2 * index + 1;
            int right = left + 1;
            int largest = index;
            if (left < n && less_(heap_.get(largest), heap_.get(left))) largest = left;
            if (right < n && less_(heap_.get(largest), heap_.get(right))) largest = right;
            if (largest == index) break;
            swapAt(index, largest);
            index = largest;
        }
    }
};