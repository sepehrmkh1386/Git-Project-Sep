#include "TestHelper.h"
#include "datastructures/MyHashMap.h"
using namespace std;

struct ConstantHash {
    unsigned int operator()(const int&) const { return 7; }
};

void testBasic() {
    MyHashMap<string, int> map;
    CHECK(map.isEmpty());
    CHECK(map.put("a", 1));
    CHECK(map.put("b", 2));
    CHECK(!map.put("a", 10));
    CHECK(map.size() == 2);
    CHECK(map.get("a") == 10);
    CHECK(map.containsKey("b"));
    CHECK(!map.containsKey("z"));
    CHECK(map.find("z") == nullptr);
    CHECK(map.find("b") != nullptr && *map.find("b") == 2);
    CHECK_THROWS(map.get("z"), KeyNotFoundException);
    CHECK(map.remove("a"));
    CHECK(!map.remove("a"));
    CHECK(map.size() == 1);
    map.get("b") = 5;
    CHECK(map.get("b") == 5);
}

void testRehash() {
    MyHashMap<int, int> map;
    for (int i = 0; i < 5000; i++) map.put(i, i * 3);
    CHECK(map.size() == 5000);
    CHECK(map.capacity() >= 5000 * 4 / 3);
    bool ok = true;
    for (int i = 0; i < 5000; i++) {
        if (!map.containsKey(i) || map.get(i) != i * 3) ok = false;
    }
    CHECK(ok);
    CHECK(map.longestChain() < 20);
    for (int i = 0; i < 5000; i += 2) map.remove(i);
    CHECK(map.size() == 2500);
    CHECK(!map.containsKey(0) && map.containsKey(1));
}

void testCollisions() {
    MyHashMap<int, int, ConstantHash> map;
    for (int i = 0; i < 200; i++) map.put(i, i);
    CHECK(map.size() == 200);
    CHECK(map.longestChain() == 200);
    CHECK(map.remove(100));
    CHECK(map.remove(0));
    CHECK(map.remove(199));
    CHECK(map.size() == 197);
    bool ok = true;
    for (int i = 1; i < 199; i++) {
        if (i == 100) continue;
        if (!map.containsKey(i) || map.get(i) != i) ok = false;
    }
    CHECK(ok);
    CHECK(!map.containsKey(100));
}

void testStablePointers() {
    MyHashMap<int, int> map;
    map.put(1, 11);
    int* p = map.find(1);
    for (int i = 2; i < 1000; i++) map.put(i, i);
    CHECK(p == map.find(1) && *p == 11);
}

void testKeysAndForEach() {
    MyHashMap<string, int> map;
    map.put("x", 1);
    map.put("y", 2);
    map.put("z", 3);
    MyArrayList<string> keys = map.keys();
    CHECK(keys.size() == 3);
    keys.sort();
    CHECK(keys[0] == "x" && keys[1] == "y" && keys[2] == "z");
    int sum = 0;
    map.forEach([&sum](const string&, const int& v) { sum += v; });
    CHECK(sum == 6);
}

void testCopyAndMove() {
    MyHashMap<int, int> a;
    for (int i = 0; i < 100; i++) a.put(i, i);
    MyHashMap<int, int> b(a);
    b.put(0, 999);
    b.remove(1);
    CHECK(a.get(0) == 0 && a.containsKey(1));
    CHECK(b.get(0) == 999 && !b.containsKey(1) && b.size() == 99);
    MyHashMap<int, int> c;
    c.put(500, 5);
    c = a;
    CHECK(c.size() == 100 && !c.containsKey(500));
    c = c;
    CHECK(c.size() == 100);
    MyHashMap<int, int> d(static_cast<MyHashMap<int, int>&&>(a));
    CHECK(d.size() == 100 && a.size() == 0);
    CHECK(!a.containsKey(5));
    CHECK(!a.remove(5));
    a.put(5, 55);
    CHECK(a.size() == 1 && a.get(5) == 55);
    MyHashMap<int, int> e;
    e = static_cast<MyHashMap<int, int>&&>(d);
    CHECK(e.size() == 100 && d.size() == 0);
    e.clear();
    CHECK(e.isEmpty());
}

int main() {
    testBasic();
    testRehash();
    testCollisions();
    testStablePointers();
    testKeysAndForEach();
    testCopyAndMove();
    return TEST_SUMMARY();
}
