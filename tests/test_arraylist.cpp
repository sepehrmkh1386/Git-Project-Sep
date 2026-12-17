#include "TestHelper.h"
#include "datastructures/MyArrayList.h"
using namespace std;

struct Item {  // custom type with a default constructor
    int key = 0;
    int order = 0;
};

void testEmpty() {
    MyArrayList<int> list;
    CHECK(list.size() == 0);
    CHECK(list.isEmpty());
    CHECK_THROWS(list.get(0), IndexOutOfBoundsException);
    CHECK_THROWS(list.removeAt(0), IndexOutOfBoundsException);
    list.sort();  // sorting an empty list must not crash
    CHECK(list.size() == 0);
}

void testAddAndResize() {
    MyArrayList<int> list;
    for (int i = 0; i < 1000; i++) list.add(i * 2);
    CHECK(list.size() == 1000);
    CHECK(list.capacity() >= 1000);
    bool ok = true;
    for (int i = 0; i < 1000; i++) {
        if (list[i] != i * 2) ok = false;
    }
    CHECK(ok);
}

void testInsertRemoveSet() {
    MyArrayList<int> list;
    list.add(1);
    list.add(3);
    list.insertAt(1, 2);    // 1 2 3
    list.insertAt(0, 0);    // 0 1 2 3
    list.insertAt(4, 4);    // 0 1 2 3 4
    CHECK(list.size() == 5);
    CHECK(list[0] == 0 && list[2] == 2 && list[4] == 4);
    CHECK(list.removeAt(0) == 0);   // 1 2 3 4
    CHECK(list.removeAt(3) == 4);   // 1 2 3
    CHECK(list.removeAt(1) == 2);   // 1 3
    CHECK(list.size() == 2 && list[1] == 3);
    list.set(1, 9);
    CHECK(list[1] == 9);
    CHECK_THROWS(list.insertAt(5, 1), IndexOutOfBoundsException);
    CHECK_THROWS(list.set(2, 1), IndexOutOfBoundsException);
    CHECK_THROWS(list.get(-1), IndexOutOfBoundsException);
}

void testSearch() {
    MyArrayList<string> list;
    list.add("a");
    list.add("b");
    CHECK(list.indexOf("b") == 1);
    CHECK(list.indexOf("z") == -1);
    CHECK(list.contains("a"));
}

void testCopyAndMove() {
    MyArrayList<int> a;
    for (int i = 0; i < 10; i++) a.add(i);
    MyArrayList<int> b(a);  // copy constructor
    b.set(0, 99);
    CHECK(a[0] == 0 && b[0] == 99);  // deep copy
    MyArrayList<int> c;
    c = a;                           // copy assignment
    CHECK(c.size() == 10 && c[9] == 9);
    c = c;                           // self assignment
    CHECK(c.size() == 10);
    MyArrayList<int> d(static_cast<MyArrayList<int>&&>(a));  // move
    CHECK(d.size() == 10 && a.size() == 0);
    MyArrayList<int> e;
    e = static_cast<MyArrayList<int>&&>(d);
    CHECK(e.size() == 10 && d.size() == 0);
}

void testSort() {
    MyArrayList<int> list;
    int values[] = {5, 3, 9, 1, 5, 7, 2, 8, 0, 4};
    for (int v : values) list.add(v);
    list.sort();
    bool sorted = true;
    for (int i = 1; i < list.size(); i++) {
        if (list[i - 1] > list[i]) sorted = false;
    }
    CHECK(sorted);

    list.sort([](const int& x, const int& y) { return x > y; });  // descending
    CHECK(list[0] == 9 && list[9] == 0);

    // Stability: equal keys keep their original order
    MyArrayList<Item> items;
    for (int i = 0; i < 20; i++) {
        Item it;
        it.key = i % 3;
        it.order = i;
        items.add(it);
    }
    items.sort([](const Item& x, const Item& y) { return x.key < y.key; });
    bool stable = true;
    for (int i = 1; i < items.size(); i++) {
        if (items[i - 1].key > items[i].key) stable = false;
        if (items[i - 1].key == items[i].key &&
            items[i - 1].order > items[i].order) stable = false;
    }
    CHECK(stable);

    // Larger pseudo-random input
    MyArrayList<int> big;
    unsigned int seed = 12345;
    for (int i = 0; i < 5000; i++) {
        seed = seed * 1103515245u + 12345u;
        big.add(static_cast<int>((seed >> 8) % 10000));
    }
    big.sort();
    bool bigSorted = true;
    for (int i = 1; i < big.size(); i++) {
        if (big[i - 1] > big[i]) bigSorted = false;
    }
    CHECK(bigSorted);
}

int main() {
    testEmpty();
    testAddAndResize();
    testInsertRemoveSet();
    testSearch();
    testCopyAndMove();
    testSort();
    return TEST_SUMMARY();
}
