#include "TestHelper.h"
#include "datastructures/MyLinkedList.h"
using namespace std;

void testEmpty() {
    MyLinkedList<int> list;
    CHECK(list.size() == 0);
    CHECK(list.isEmpty());
    CHECK(list.head() == nullptr && list.tail() == nullptr);
    CHECK_THROWS(list.getFirst(), EmptyContainerException);
    CHECK_THROWS(list.getLast(), EmptyContainerException);
    CHECK_THROWS(list.removeFirst(), EmptyContainerException);
    CHECK_THROWS(list.removeLast(), EmptyContainerException);
    CHECK_THROWS(list.get(0), IndexOutOfBoundsException);
}

void testAddAndGet() {
    MyLinkedList<int> list;
    for (int i = 0; i < 100; i++) list.add(i);
    CHECK(list.size() == 100);
    CHECK(list.getFirst() == 0 && list.getLast() == 99);
    bool ok = true;
    for (int i = 0; i < 100; i++) {
        if (list.get(i) != i) ok = false;
    }
    CHECK(ok);
    list.addFirst(-1);
    CHECK(list.getFirst() == -1 && list.size() == 101);
    CHECK_THROWS(list.get(101), IndexOutOfBoundsException);
    CHECK_THROWS(list.get(-1), IndexOutOfBoundsException);
}

void testRemove() {
    MyLinkedList<int> list;
    for (int i = 0; i < 5; i++) list.add(i);
    CHECK(list.removeFirst() == 0);
    CHECK(list.removeLast() == 4);
    CHECK(list.removeAt(1) == 2);
    CHECK(list.size() == 2);
    CHECK(list.get(0) == 1 && list.get(1) == 3);
    CHECK(list.remove(3));
    CHECK(!list.remove(42));
    CHECK(list.size() == 1 && list.getFirst() == 1 && list.getLast() == 1);
    CHECK(list.removeAt(0) == 1);
    CHECK(list.isEmpty());
    CHECK(list.head() == nullptr && list.tail() == nullptr);
    list.add(7);
    CHECK(list.size() == 1 && list.getLast() == 7);
}

void testSearch() {
    MyLinkedList<string> list;
    list.add("a");
    list.add("b");
    list.add("c");
    CHECK(list.indexOf("c") == 2);
    CHECK(list.indexOf("z") == -1);
    CHECK(list.contains("a"));
}

void testTraversal() {
    MyLinkedList<int> list;
    for (int i = 1; i <= 5; i++) list.add(i);
    int forward = 0;
    list.forEach([&](const int& v) { forward = forward * 10 + v; });
    CHECK(forward == 12345);
    int backward = 0;
    list.forEachReverse([&](const int& v) { backward = backward * 10 + v; });
    CHECK(backward == 54321);
    int viaNodes = 0;
    for (MyLinkedList<int>::Node* n = list.tail(); n != nullptr; n = n->prev) {
        viaNodes = viaNodes * 10 + n->value;
    }
    CHECK(viaNodes == 54321);
}

void testCopyAndMove() {
    MyLinkedList<int> a;
    for (int i = 0; i < 10; i++) a.add(i);
    MyLinkedList<int> b(a);
    b.removeFirst();
    CHECK(a.size() == 10 && b.size() == 9);
    MyLinkedList<int> c;
    c.add(100);
    c = a;
    CHECK(c.size() == 10 && c.getFirst() == 0 && c.getLast() == 9);
    c = c;
    CHECK(c.size() == 10);
    MyLinkedList<int> d(static_cast<MyLinkedList<int>&&>(a));
    CHECK(d.size() == 10 && a.size() == 0 && a.head() == nullptr);
    MyLinkedList<int> e;
    e = static_cast<MyLinkedList<int>&&>(d);
    CHECK(e.size() == 10 && d.size() == 0);
    e.clear();
    CHECK(e.isEmpty());
}

int main() {
    testEmpty();
    testAddAndGet();
    testRemove();
    testSearch();
    testTraversal();
    testCopyAndMove();
    return TEST_SUMMARY();
}
