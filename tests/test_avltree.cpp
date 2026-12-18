#include "TestHelper.h"
#include "datastructures/AVLTree.h"
using namespace std;

bool inorderSorted(const AVLTree<int, int>& tree, int expectedCount) {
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

void testRotations() {
    AVLTree<int, int> ll;
    ll.put(3, 3); ll.put(2, 2); ll.put(1, 1);
    CHECK(ll.height() == 2 && ll.isBalanced());
    AVLTree<int, int> rr;
    rr.put(1, 1); rr.put(2, 2); rr.put(3, 3);
    CHECK(rr.height() == 2 && rr.isBalanced());
    AVLTree<int, int> lr;
    lr.put(3, 3); lr.put(1, 1); lr.put(2, 2);
    CHECK(lr.height() == 2 && lr.isBalanced());
    AVLTree<int, int> rl;
    rl.put(1, 1); rl.put(3, 3); rl.put(2, 2);
    CHECK(rl.height() == 2 && rl.isBalanced());
}

void testBasic() {
    AVLTree<string, int> tree;
    CHECK(tree.isEmpty() && tree.height() == 0 && tree.isBalanced());
    CHECK(tree.put("src/a.txt", 1));
    CHECK(tree.put("src/b.txt", 2));
    CHECK(!tree.put("src/a.txt", 10));
    CHECK(tree.size() == 2);
    CHECK(tree.get("src/a.txt") == 10);
    CHECK(tree.contains("src/b.txt") && !tree.contains("x"));
    CHECK(tree.find("x") == nullptr);
    CHECK_THROWS(tree.get("x"), KeyNotFoundException);
    CHECK(!tree.remove("x"));
    CHECK(tree.remove("src/a.txt"));
    CHECK(tree.size() == 1 && !tree.contains("src/a.txt"));
}

void testSequentialStaysBalanced() {
    AVLTree<int, int> tree;
    for (int i = 0; i < 10000; i++) tree.put(i, i);
    CHECK(tree.size() == 10000);
    CHECK(tree.isBalanced());
    CHECK(tree.height() <= 20);
    CHECK(inorderSorted(tree, 10000));
    for (int i = 0; i < 10000; i += 2) tree.remove(i);
    CHECK(tree.size() == 5000 && tree.isBalanced());
    CHECK(inorderSorted(tree, 5000));
    CHECK(tree.height() <= 20);
}

void testRandomAgainstModel() {
    const int N = 500;
    bool present[N];
    for (int i = 0; i < N; i++) present[i] = false;
    AVLTree<int, int> tree;
    int count = 0;
    unsigned int seed = 4242;
    bool alwaysBalanced = true;
    for (int step = 0; step < 6000; step++) {
        seed = seed * 1103515245u + 12345u;
        int key = static_cast<int>((seed >> 8) % N);
        if ((seed >> 4) % 3 == 0) {
            bool removed = tree.remove(key);
            CHECK(removed == present[key]);
            if (present[key]) count--;
            present[key] = false;
        } else {
            bool added = tree.put(key, key * 2);
            CHECK(added == !present[key]);
            if (!present[key]) count++;
            present[key] = true;
        }
        if (!tree.isBalanced()) alwaysBalanced = false;
    }
    CHECK(alwaysBalanced);
    CHECK(tree.size() == count);
    CHECK(inorderSorted(tree, count));
    bool ok = true;
    for (int i = 0; i < N; i++) {
        if (tree.contains(i) != present[i]) ok = false;
        if (present[i] && tree.get(i) != i * 2) ok = false;
    }
    CHECK(ok);
}

void testCopyAndMove() {
    AVLTree<int, int> a;
    for (int i = 0; i < 100; i++) a.put(i, i);
    AVLTree<int, int> b(a);
    b.remove(50);
    b.put(1000, 1);
    CHECK(a.size() == 100 && a.contains(50) && !a.contains(1000));
    CHECK(b.size() == 100 && b.isBalanced());
    AVLTree<int, int> c;
    c.put(500, 5);
    c = a;
    CHECK(c.size() == 100 && !c.contains(500) && c.isBalanced());
    c = c;
    CHECK(c.size() == 100);
    AVLTree<int, int> d(static_cast<AVLTree<int, int>&&>(a));
    CHECK(d.size() == 100 && a.size() == 0 && !a.contains(1));
    a.put(1, 1);
    CHECK(a.size() == 1);
    AVLTree<int, int> e;
    e = static_cast<AVLTree<int, int>&&>(d);
    CHECK(e.size() == 100 && d.size() == 0);
    e.clear();
    CHECK(e.isEmpty() && e.height() == 0);
}

int main() {
    testRotations();
    testBasic();
    testSequentialStaysBalanced();
    testRandomAgainstModel();
    testCopyAndMove();
    return TEST_SUMMARY();
}
