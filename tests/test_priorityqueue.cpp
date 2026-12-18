#include "TestHelper.h"
#include "datastructures/MyPriorityQueue.h"
using namespace std;

struct Result {
    int score;
    long long time;
    int id;
};

struct ResultLess {
    bool operator()(const Result& a, const Result& b) const {
        if (a.score != b.score) return a.score < b.score;
        return a.time < b.time;
    }
};

void testEmpty() {
    MyPriorityQueue<int> pq;
    CHECK(pq.isEmpty() && pq.size() == 0);
    CHECK_THROWS(pq.top(), EmptyContainerException);
    CHECK_THROWS(pq.pop(), EmptyContainerException);
}

void testMaxOrder() {
    MyPriorityQueue<int> pq;
    int values[] = {5, 1, 9, 3, 9, 7, 2, 8, 0, 4, 6};
    for (int v : values) pq.push(v);
    CHECK(pq.size() == 11 && pq.top() == 9);
    int previous = 1000;
    bool ok = true;
    int popped = 0;
    while (!pq.isEmpty()) {
        int v = pq.pop();
        if (v > previous) ok = false;
        previous = v;
        popped++;
    }
    CHECK(ok && popped == 11);
}

void testCustomComparator() {
    MyPriorityQueue<Result, ResultLess> pq;
    pq.push({2, 100, 1});
    pq.push({5, 50, 2});
    pq.push({5, 200, 3});
    pq.push({1, 999, 4});
    pq.push({5, 10, 5});
    CHECK(pq.pop().id == 3);
    CHECK(pq.pop().id == 2);
    CHECK(pq.pop().id == 5);
    CHECK(pq.pop().id == 1);
    CHECK(pq.pop().id == 4);
    CHECK(pq.isEmpty());
}

void testLarge() {
    MyPriorityQueue<int> pq;
    unsigned int seed = 99;
    for (int i = 0; i < 5000; i++) {
        seed = seed * 1103515245u + 12345u;
        pq.push(static_cast<int>((seed >> 8) % 100000));
    }
    int previous = 1000000;
    bool ok = true;
    while (!pq.isEmpty()) {
        int v = pq.pop();
        if (v > previous) ok = false;
        previous = v;
    }
    CHECK(ok);
}

void testCopy() {
    MyPriorityQueue<int> a;
    a.push(1);
    a.push(5);
    MyPriorityQueue<int> b(a);
    b.push(10);
    CHECK(a.size() == 2 && a.top() == 5);
    CHECK(b.size() == 3 && b.top() == 10);
    a.clear();
    CHECK(a.isEmpty() && b.size() == 3);
}

int main() {
    testEmpty();
    testMaxOrder();
    testCustomComparator();
    testLarge();
    testCopy();
    return TEST_SUMMARY();
}
