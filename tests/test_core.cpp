#include "TestHelper.h"
#include "core/BranchInfo.h"
#include "core/ChangeType.h"
#include "core/Commit.h"
#include "core/HeadRef.h"
#include "core/MergeState.h"
#include "core/StagedEntry.h"
#include "core/UserConfig.h"
using namespace std;

void testChangeType() {
    CHECK(changeTypeToString(ChangeType::ADDED) == "ADDED");
    CHECK(changeTypeToString(ChangeType::MODIFIED) == "MODIFIED");
    CHECK(changeTypeToString(ChangeType::DELETED) == "DELETED");
    CHECK(changeTypeFromString("MODIFIED") == ChangeType::MODIFIED);
    CHECK(changeTypeFromString("DELETED") == ChangeType::DELETED);
    CHECK_THROWS(changeTypeFromString("nope"), StorageException);
}

void testHeadRef() {
    HeadRef normal = HeadRef::onBranch("main");
    CHECK(!normal.isDetached() && normal.value() == "main");
    CHECK(normal.serialize() == "ref: main");
    HeadRef detached = HeadRef::detachedAt("abc123");
    CHECK(detached.isDetached() && detached.serialize() == "abc123");

    HeadRef parsed = HeadRef::parse("ref: dev-1\n");
    CHECK(!parsed.isDetached() && parsed.value() == "dev-1");
    HeadRef parsedDetached = HeadRef::parse("0123abcd\r\n");
    CHECK(parsedDetached.isDetached() && parsedDetached.value() == "0123abcd");
    CHECK_THROWS(HeadRef::parse(""), StorageException);
    CHECK_THROWS(HeadRef::parse("\n"), StorageException);
    CHECK_THROWS(HeadRef::parse("ref: "), StorageException);
    HeadRef defaultHead;
    CHECK(!defaultHead.isDetached() && defaultHead.value() == "main");
}

void testCommit() {
    AVLTree<string, TrackedFile> files;
    files.put("a.txt", TrackedFile("a.txt", "h1", "c1"));
    Commit commit("c2", "c1", "Ali", "ali@x.com", 12345, "msg", files);
    CHECK(commit.hash() == "c2" && commit.parentHash() == "c1");
    CHECK(commit.authorName() == "Ali" && commit.authorEmail() == "ali@x.com");
    CHECK(commit.timestamp() == 12345 && commit.message() == "msg");
    CHECK(!commit.isRoot());
    CHECK(commit.files().size() == 1 && commit.files().contains("a.txt"));
    files.put("b.txt", TrackedFile("b.txt", "h2", "c2"));
    CHECK(commit.files().size() == 1);

    Commit root("c1", "", "Ali", "ali@x.com", 1, "first", AVLTree<string, TrackedFile>());
    CHECK(root.isRoot() && root.files().isEmpty());
    Commit copy = commit;
    CHECK(copy.hash() == "c2" && copy.files().size() == 1);
    Commit empty;
    CHECK(empty.timestamp() == 0 && empty.hash().empty() && empty.isRoot());
}

void testSmallTypes() {
    UserConfig config;
    CHECK(!config.isRegistered() && !config.hasRemote());
    config.name = "Ali";
    CHECK(!config.isRegistered());
    config.email = "ali@x.com";
    CHECK(config.isRegistered());
    config.remotePath = "../remote";
    CHECK(config.hasRemote());

    StagedEntry entry;
    CHECK(entry.type == ChangeType::ADDED && entry.hash.empty());
    StagedEntry deleted(ChangeType::DELETED, "h");
    CHECK(deleted.type == ChangeType::DELETED && deleted.hash == "h");

    BranchInfo info("tip", "main", "c1");
    CHECK(info.tip == "tip" && info.parentBranch == "main" && info.forkCommitId == "c1");

    MergeState state;
    CHECK(state.conflictedFiles.isEmpty());
    state.conflictedFiles.add("a.txt");
    CHECK(state.conflictedFiles.size() == 1);
}

int main() {
    testChangeType();
    testHeadRef();
    testCommit();
    testSmallTypes();
    return TEST_SUMMARY();
}
