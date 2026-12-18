#include "TestHelper.h"
#include "datastructures/BST.h"
using namespace std;

bool inorderSorted(const BST<int, int>& tree, int expectedCount) {
    int previous = -1;
    int count = 0;
    bool ok = true;
    tree.forEach([&](const int& key, const int&) {
        if (count > 0 && key <= previous) ok = false;
        previous = key;
        count++;
    });
    return ok && count == expectedCount;
}

void testBasic() {
    BST<int, int> tree;
    CHECK(tree.isEmpty());
    CHECK(tree.height() == 0);
    CHECK(tree.insert(5, 50));
    CHECK(tree.insert(3, 30));
    CHECK(tree.insert(8, 80));
    CHECK(!tree.insert(5, 99));
    CHECK(tree.size() == 3);
    CHECK(tree.get(5) == 50);
    CHECK(tree.contains(8) && !tree.contains(7));
    CHECK(tree.find(7) == nullptr);
    CHECK_THROWS(tree.get(7), KeyNotFoundException);
    CHECK(tree.height() == 2);
    CHECK(!tree.remove(42));
}

void testRemoveCases() {
    BST<int, int> tree;
    int keys[] = {50, 30, 70, 20, 40, 60, 80, 35, 45, 65};
    for (int k : keys) tree.insert(k, k * 10);
    CHECK(tree.remove(20));
    CHECK(tree.size() == 9 && inorderSorted(tree, 9));
    CHECK(tree.remove(30));
    CHECK(tree.size() == 8 && inorderSorted(tree, 8));
    CHECK(tree.get(40) == 400 && tree.get(35) == 350);
    CHECK(tree.remove(50));
    CHECK(tree.size() == 7 && inorderSorted(tree, 7));
    CHECK(tree.get(60) == 600 && tree.get(65) == 650 && tree.get(70) == 700);
    CHECK(!tree.contains(50) && !tree.contains(30) && !tree.contains(20));
    for (int k : keys) tree.remove(k);
    CHECK(tree.isEmpty() && tree.height() == 0);
    CHECK(tree.insert(1, 1));
    CHECK(tree.size() == 1);
}

void testDegenerateChain() {
    BST<int, int> tree;
    for (int i = 0; i < 3000; i++) tree.insert(i, i);
    CHECK(tree.size() == 3000);
    CHECK(tree.height() == 3000);
    CHECK(tree.get(2999) == 2999);
    CHECK(inorderSorted(tree, 3000));
    tree.clear();
    CHECK(tree.isEmpty());
}

void testRandomAgainstModel() {
    const int N = 400;
    bool present[N];
    for (int i = 0; i < N; i++) present[i] = false;
    BST<int, int> tree;
    int count = 0;
    unsigned int seed = 777;
    for (int step = 0; step < 4000; step++) {
        seed = seed * 1103515245u + 12345u;
        int key = static_cast<int>((seed >> 8) % N);
        if ((seed >> 4) % 3 == 0) {
            bool removed = tree.remove(key);
            CHECK(removed == present[key]);
            if (present[key]) count--;
            present[key] = false;
        } else {
            bool added = tree.insert(key, key);
            CHECK(added == !present[key]);
            if (!present[key]) count++;
            present[key] = true;
        }
    }
    CHECK(tree.size() == count);
    CHECK(inorderSorted(tree, count));
    bool ok = true;
    for (int i = 0; i < N; i++) {
        if (tree.contains(i) != present[i]) ok = false;
    }
    CHECK(ok);
}

void testStringKeys() {
    BST<string, int> tree;
    tree.insert("b", 2);
    tree.insert("a", 1);
    tree.insert("c", 3);
    string order;
    tree.forEach([&order](const string& k, const int&) { order += k; });
    CHECK(order == "abc");
}

void testCopyAndMove() {
    BST<int, int> a;
    for (int k : {5, 2, 8, 1, 3, 9}) a.insert(k, k);
    BST<int, int> b(a);
    b.remove(5);
    CHECK(a.size() == 6 && b.size() == 5 && a.contains(5) && !b.contains(5));
    CHECK(a.height() == 3);
    BST<int, int> c;
    c.insert(100, 100);
    c = a;
    CHECK(c.size() == 6 && !c.contains(100));
    c = c;
    CHECK(c.size() == 6);
    BST<int, int> d(static_cast<BST<int, int>&&>(a));
    CHECK(d.size() == 6 && a.size() == 0 && !a.contains(5));
    a.insert(1, 1);
    CHECK(a.size() == 1);
    BST<int, int> e;
    e = static_cast<BST<int, int>&&>(d);
    CHECK(e.size() == 6 && d.size() == 0);
}

int main() {
    testBasic();
    testRemoveCases();
    testDegenerateChain();
    testRandomAgainstModel();
    testStringKeys();
    testCopyAndMove();
    return TEST_SUMMARY();
}
