#include "TestHelper.h"
#include "algorithms/Hasher.h"
using namespace std;

void testKnownVectors() {
    CHECK(Hasher::sha1("") == "da39a3ee5e6b4b0d3255bfef95601890afd80709");
    CHECK(Hasher::sha1("abc") == "a9993e364706816aba3e25717850c26c9cd0d89d");
    CHECK(Hasher::sha1("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
          "84983e441c3bd26ebaae4aa1f95129e5e54670f1");
    CHECK(Hasher::sha1(string(1000000, 'a')) == "34aa973cd4c4daa4f61eeb2bdbad27316534016f");
}

void testPaddingBoundaries() {
    CHECK(Hasher::sha1(string(1, 'x')) == "11f6ad8ec52a2984abaafd7c3b516503785c2072");
    CHECK(Hasher::sha1(string(55, 'x')) == "cef734ba81a024479e09eb5a75b6ddae62e6abf1");
    CHECK(Hasher::sha1(string(56, 'x')) == "901305367c259952f4e7af8323f480d59f81335b");
    CHECK(Hasher::sha1(string(57, 'x')) == "025ecbd5d70f8fb3c5457cd96bab13fda305dc59");
    CHECK(Hasher::sha1(string(63, 'x')) == "0ddc4e0cccd9a12850deb5abb0853a4425559fec");
    CHECK(Hasher::sha1(string(64, 'x')) == "bb2fa3ee7afb9f54c6dfb5d021f14b1ffe40c163");
    CHECK(Hasher::sha1(string(65, 'x')) == "78c741ddc482e4cdf8c474a0876347a0905b6233");
    CHECK(Hasher::sha1(string(119, 'x')) == "4300320394f7ee239bcdce7d3b8bcee173a0cd5c");
    CHECK(Hasher::sha1(string(120, 'x')) == "ceb2821639c4b6dcb10bce0e522ca2e608ce056d");
    CHECK(Hasher::sha1(string(128, 'x')) == "150fa3fbdc899bd0b8f95a9fb6027f564d953762");
}

void testBlobMatchesGit() {
    CHECK(Hasher::hashBlob("test content\n") == "d670460b4b4aece5915caf5c68d12f560a9fe3e4");
    CHECK(Hasher::hashBlob("") == "e69de29bb2d1d6434b8b29ae775ad8c2e48c5391");
    CHECK(Hasher::hashBlob("line1\r\nline2\r\n") == "8561d5d6dca37a4e5d7a60b130242f748fcfec84");
    CHECK(Hasher::hashBlob("\xd8\xb3\xd9\x84\xd8\xa7\xd9\x85\n") ==
          "0f4b5c292f605520c58ea19b77b4218d61f18138");
}

void testBinaryContent() {
    string withNul("a\0b", 3);
    string other("a\0c", 3);
    CHECK(Hasher::hashBlob(withNul) != Hasher::hashBlob(other));
    CHECK(Hasher::hashBlob(withNul) != Hasher::hashBlob("a"));
    CHECK(Hasher::hashBlob(withNul).size() == 40);
}

AVLTree<string, TrackedFile> makeFiles() {
    AVLTree<string, TrackedFile> files;
    files.put("b.txt", TrackedFile("b.txt", "hashb", "c1"));
    files.put("a.txt", TrackedFile("a.txt", "hasha", "c1"));
    files.put("dir/c.txt", TrackedFile("dir/c.txt", "hashc", "c2"));
    return files;
}

void testCommitHash() {
    AVLTree<string, TrackedFile> files = makeFiles();
    string base = Hasher::hashCommit("", files, "Ali", "ali@x.com", 1000, "first");
    CHECK(base.size() == 40);
    bool lowerHex = true;
    for (char c : base) {
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) lowerHex = false;
    }
    CHECK(lowerHex);
    CHECK(base == Hasher::hashCommit("", files, "Ali", "ali@x.com", 1000, "first"));
    CHECK(base != Hasher::hashCommit("p", files, "Ali", "ali@x.com", 1000, "first"));
    CHECK(base != Hasher::hashCommit("", files, "Ali2", "ali@x.com", 1000, "first"));
    CHECK(base != Hasher::hashCommit("", files, "Ali", "ali@y.com", 1000, "first"));
    CHECK(base != Hasher::hashCommit("", files, "Ali", "ali@x.com", 1001, "first"));
    CHECK(base != Hasher::hashCommit("", files, "Ali", "ali@x.com", 1000, "second"));

    AVLTree<string, TrackedFile> changed = makeFiles();
    changed.put("a.txt", TrackedFile("a.txt", "hashA", "c1"));
    CHECK(base != Hasher::hashCommit("", changed, "Ali", "ali@x.com", 1000, "first"));

    AVLTree<string, TrackedFile> fewer = makeFiles();
    fewer.remove("b.txt");
    CHECK(base != Hasher::hashCommit("", fewer, "Ali", "ali@x.com", 1000, "first"));
}

void testCommitHashIgnoresInsertionOrder() {
    AVLTree<string, TrackedFile> first;
    first.put("a", TrackedFile("a", "1", "c"));
    first.put("b", TrackedFile("b", "2", "c"));
    first.put("c", TrackedFile("c", "3", "c"));
    AVLTree<string, TrackedFile> second;
    second.put("c", TrackedFile("c", "3", "c"));
    second.put("a", TrackedFile("a", "1", "c"));
    second.put("b", TrackedFile("b", "2", "c"));
    CHECK(Hasher::hashCommit("", first, "n", "e", 1, "m") == Hasher::hashCommit("", second, "n", "e", 1, "m"));
}

int main() {
    testKnownVectors();
    testPaddingBoundaries();
    testBlobMatchesGit();
    testBinaryContent();
    testCommitHash();
    testCommitHashIgnoresInsertionOrder();
    return TEST_SUMMARY();
}
