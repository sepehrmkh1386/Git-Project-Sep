#include "TestHelper.h"
#include "storage/FieldCodec.h"
#include "storage/FileManager.h"
using namespace std;

const string kDir = "tmp_fm_test";

void resetDir() {
    FileManager::removeRecursively(kDir);
    FileManager::createDirectories(kDir);
}

void testPathHelpers() {
    CHECK(FileManager::normalize("") == ".");
    CHECK(FileManager::normalize("a/b/") == "a/b");
    CHECK(FileManager::normalize("./a//b") == "a/b");
    CHECK(FileManager::normalize("a/../b") == "b");
    CHECK(FileManager::join("a", "b/c") == "a/b/c");
    CHECK(FileManager::join("a/", "b") == "a/b");
    CHECK(FileManager::join(".", "b") == "b");

    CHECK(FileManager::isSafeRelativePath("a.txt"));
    CHECK(FileManager::isSafeRelativePath("dir/sub/a b.txt"));
    CHECK(!FileManager::isSafeRelativePath(""));
    CHECK(!FileManager::isSafeRelativePath("/abs"));
    CHECK(!FileManager::isSafeRelativePath("C:/x"));
    CHECK(!FileManager::isSafeRelativePath("../x"));
    CHECK(!FileManager::isSafeRelativePath("a/../x"));
    CHECK(!FileManager::isSafeRelativePath("a//b"));
    CHECK(!FileManager::isSafeRelativePath("./a"));
    CHECK(!FileManager::isSafeRelativePath("a\\b"));
    CHECK(!FileManager::isSafeRelativePath(".mygit/HEAD"));
    CHECK(FileManager::isSafeRelativePath(".mygitignore"));
}

void testReadWrite() {
    resetDir();
    string path = kDir + "/nested/deeper/file.bin";
    string content("line1\r\nline2\n\0binary\xff end", 25);
    FileManager::writeFile(path, content);
    CHECK(FileManager::exists(path) && FileManager::isFile(path));
    CHECK(FileManager::isDirectory(kDir + "/nested"));
    CHECK(FileManager::readFile(path) == content);

    FileManager::writeFile(path, "short");
    CHECK(FileManager::readFile(path) == "short");

    FileManager::writeFile(kDir + "/empty.txt", "");
    CHECK(FileManager::readFile(kDir + "/empty.txt").empty());

    string persian = kDir + "/\xd9\xbe\xd9\x88\xd8\xb4\xd9\x87/\xd9\x81\xd8\xa7\xdb\x8c\xd9\x84.txt";
    FileManager::writeFile(persian, "salam");
    CHECK(FileManager::readFile(persian) == "salam");

    CHECK_THROWS(FileManager::readFile(kDir + "/missing.txt"), StorageException);
    CHECK(!FileManager::exists(kDir + "/missing.txt"));
    CHECK(!FileManager::isFile(kDir + "/nested"));
}

void testRemove() {
    resetDir();
    FileManager::writeFile(kDir + "/a.txt", "a");
    FileManager::removeFile(kDir + "/a.txt");
    CHECK(!FileManager::exists(kDir + "/a.txt"));
    FileManager::removeFile(kDir + "/a.txt");
    FileManager::writeFile(kDir + "/d/x/y.txt", "y");
    FileManager::removeRecursively(kDir + "/d");
    CHECK(!FileManager::exists(kDir + "/d"));
}

void testListing() {
    resetDir();
    FileManager::writeFile(kDir + "/b.txt", "1");
    FileManager::writeFile(kDir + "/a.txt", "2");
    FileManager::writeFile(kDir + "/dir/c.txt", "3");
    FileManager::writeFile(kDir + "/dir/sub/d.txt", "4");
    FileManager::writeFile(kDir + "/.mygit/HEAD", "5");
    FileManager::writeFile(kDir + "/.mygit/commits/x/commit", "6");
    FileManager::createDirectories(kDir + "/emptydir");

    MyArrayList<string> top = FileManager::listDirectory(kDir);
    CHECK(top.size() == 5);
    CHECK(top[0] == ".mygit" && top[1] == "a.txt" && top[2] == "b.txt");

    MyArrayList<string> files = FileManager::listFilesRecursive(kDir, ".mygit");
    CHECK(files.size() == 4);
    CHECK(files[0] == "a.txt" && files[1] == "b.txt" && files[2] == "dir/c.txt" && files[3] == "dir/sub/d.txt");

    MyArrayList<string> all = FileManager::listFilesRecursive(kDir, "");
    CHECK(all.size() == 6);
    CHECK_THROWS(FileManager::listDirectory(kDir + "/nope"), StorageException);
}

void testRemoveEmptyDirectories() {
    resetDir();
    FileManager::writeFile(kDir + "/keep/file.txt", "k");
    FileManager::createDirectories(kDir + "/gone/inner/deep");
    FileManager::createDirectories(kDir + "/.mygit/staging/files");
    FileManager::createDirectories(kDir + "/keep/emptychild");
    FileManager::removeEmptyDirectories(kDir, ".mygit");
    CHECK(!FileManager::exists(kDir + "/gone"));
    CHECK(!FileManager::exists(kDir + "/keep/emptychild"));
    CHECK(FileManager::exists(kDir + "/keep/file.txt"));
    CHECK(FileManager::isDirectory(kDir + "/.mygit/staging/files"));
    CHECK(FileManager::isDirectory(kDir));
}

void testFieldCodec() {
    string tricky = "a\\b\tc\nd\re=f";
    string encoded = FieldCodec::encode(tricky);
    CHECK(encoded.find('\n') == string::npos && encoded.find('\t') == string::npos);
    CHECK(FieldCodec::decode(encoded) == tricky);
    CHECK(FieldCodec::decode(FieldCodec::encode("")) == "");
    CHECK(FieldCodec::decode(FieldCodec::encode("\\n")) == "\\n");

    MyArrayList<string> parts = FieldCodec::split("a\t\tb", '\t');
    CHECK(parts.size() == 3 && parts[1].empty() && parts[2] == "b");

    MyArrayList<string> lines = FieldCodec::splitLines("one\r\ntwo\n\nthree\n");
    CHECK(lines.size() == 4 && lines[0] == "one" && lines[2].empty() && lines[3] == "three");
    CHECK(FieldCodec::splitLines("").size() == 0);

    string key, value;
    CHECK(FieldCodec::splitKeyValue("name=a=b", key, value) && key == "name" && value == "a=b");
    CHECK(!FieldCodec::splitKeyValue("novalue", key, value));

    CHECK(FieldCodec::toLongLong("1700000000123") == 1700000000123LL);
    CHECK(FieldCodec::toLongLong("-5") == -5);
    CHECK_THROWS(FieldCodec::toLongLong(""), StorageException);
    CHECK_THROWS(FieldCodec::toLongLong("12x"), StorageException);
    CHECK_THROWS(FieldCodec::toLongLong("-"), StorageException);
}

int main() {
    testPathHelpers();
    testReadWrite();
    testRemove();
    testListing();
    testRemoveEmptyDirectories();
    testFieldCodec();
    FileManager::removeRecursively(kDir);
    return TEST_SUMMARY();
}
