#include "TestHelper.h"
#include "algorithms/Hasher.h"
#include "storage/RepositoryStorage.h"
using namespace std;

const string kRoot = "tmp_storage_test";

void resetRoot() {
    FileManager::removeRecursively(kRoot);
    FileManager::createDirectories(kRoot);
}

Commit makeCommit(const string& parent, const string& message, long long time,
                  const string& path, const string& content) {
    string blob = Hasher::hashBlob(content);
    AVLTree<string, TrackedFile> files;
    files.put(path, TrackedFile(path, blob, "SELF"));
    string hash = Hasher::hashCommit(parent, files, "Ali Rezaei", "ali@x.com", time, message);
    AVLTree<string, TrackedFile> fixed;
    fixed.put(path, TrackedFile(path, blob, hash));
    return Commit(hash, parent, "Ali Rezaei", "ali@x.com", time, message, fixed);
}

void testNotInitialized() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    CHECK(!storage.isInitialized());
    CHECK_THROWS(storage.readHead(), NotInitializedException);
    CHECK_THROWS(storage.readConfig(), NotInitializedException);
    CHECK_THROWS(storage.listCommitIds(), NotInitializedException);
    CHECK_THROWS(storage.listBranches(), NotInitializedException);
    CHECK_THROWS(storage.readStagingIndex(), NotInitializedException);
    CHECK_THROWS(storage.hasMergeState(), NotInitializedException);
    CHECK_THROWS(storage.writeHead(HeadRef::onBranch("main")), NotInitializedException);
}

void testInitialize() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.initialize();
    CHECK(storage.isInitialized());
    CHECK_THROWS(storage.initialize(), AlreadyInitializedException);
    CHECK(FileManager::isDirectory(kRoot + "/.mygit/staging"));
    CHECK(FileManager::isDirectory(kRoot + "/.mygit/commits"));
    CHECK(FileManager::isDirectory(kRoot + "/.mygit/refs/heads"));
    HeadRef head = storage.readHead();
    CHECK(!head.isDetached() && head.value() == "main");
    CHECK(!storage.readConfig().isRegistered());
    CHECK(storage.listCommitIds().isEmpty() && storage.listBranches().isEmpty());
    CHECK(storage.readStagingIndex().isEmpty());
    CHECK(!storage.hasMergeState());
}

void testHeadAndConfig() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.initialize();
    storage.writeHead(HeadRef::detachedAt("0123abcd"));
    CHECK(storage.readHead().isDetached() && storage.readHead().value() == "0123abcd");
    storage.writeHead(HeadRef::onBranch("dev"));
    CHECK(!storage.readHead().isDetached() && storage.readHead().value() == "dev");

    UserConfig config;
    config.name = "Ali Rezaei";
    config.email = "ali@x.com";
    config.remotePath = "../remote repo";
    storage.writeConfig(config);
    UserConfig loaded = storage.readConfig();
    CHECK(loaded.name == "Ali Rezaei" && loaded.email == "ali@x.com");
    CHECK(loaded.remotePath == "../remote repo" && loaded.isRegistered() && loaded.hasRemote());
}

void testCommitRoundTrip() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.initialize();

    string trickyMessage = "fix: a\tb\nline2 \\ end = ok";
    string persianPath = "\xd9\xbe\xd9\x88\xd8\xb4\xd9\x87/\xd9\x81\xd8\xa7\xdb\x8c\xd9\x84 \xd8\xa7.txt";
    Commit first = makeCommit("", "first", 1700000000123LL, "dir/a b.txt", "hello");
    Commit second = makeCommit(first.hash(), trickyMessage, 1700000000999LL, persianPath, "salam");

    CHECK(!storage.commitExists(first.hash()));
    storage.writeCommitMetadata(first);
    storage.writeCommitFile(first.hash(), "dir/a b.txt", "hello");
    storage.writeCommitMetadata(second);
    storage.writeCommitFile(second.hash(), persianPath, "salam");
    CHECK(storage.commitExists(first.hash()) && storage.commitExists(second.hash()));
    CHECK(!storage.commitExists("deadbeef") && !storage.commitExists("../x") && !storage.commitExists(""));

    Commit loaded = storage.readCommit(second.hash());
    CHECK(loaded.hash() == second.hash() && loaded.parentHash() == first.hash());
    CHECK(loaded.authorName() == "Ali Rezaei" && loaded.authorEmail() == "ali@x.com");
    CHECK(loaded.timestamp() == 1700000000999LL);
    CHECK(loaded.message() == trickyMessage);
    CHECK(loaded.files().size() == 1);
    const TrackedFile* file = loaded.files().find(persianPath);
    CHECK(file != nullptr && file->hash == Hasher::hashBlob("salam") && file->sourceCommitId == second.hash());

    Commit loadedRoot = storage.readCommit(first.hash());
    CHECK(loadedRoot.isRoot() && loadedRoot.message() == "first");
    CHECK(storage.readCommitFile(first.hash(), "dir/a b.txt") == "hello");
    CHECK(storage.readCommitFile(second.hash(), persianPath) == "salam");
    CHECK_THROWS(storage.readCommitFile(first.hash(), "nope.txt"), PathNotFoundException);
    CHECK_THROWS(storage.readCommitFile(first.hash(), "../x"), PathOutsideRootException);
    CHECK_THROWS(storage.readCommit(string(40, 'a')), CommitNotFoundException);

    MyArrayList<string> ids = storage.listCommitIds();
    CHECK(ids.size() == 2 && ids.contains(first.hash()) && ids.contains(second.hash()));

    Commit empty("abc123", "", "n", "e", 5, "empty", AVLTree<string, TrackedFile>());
    storage.writeCommitMetadata(empty);
    CHECK(storage.readCommit("abc123").files().isEmpty());
    CHECK_THROWS(storage.writeCommitMetadata(Commit("../evil", "", "n", "e", 1, "m", AVLTree<string, TrackedFile>())),
                 StorageException);
}

void testCorruptCommit() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.initialize();
    Commit commit = makeCommit("", "msg", 5, "a.txt", "x");
    storage.writeCommitMetadata(commit);
    string metaFile = kRoot + "/.mygit/commits/" + commit.hash() + "/commit";
    FileManager::writeFile(metaFile, "garbage without equals\n");
    CHECK_THROWS(storage.readCommit(commit.hash()), StorageException);
    FileManager::writeFile(metaFile, "hash=" + commit.hash() + "\nfiles=3\n");
    CHECK_THROWS(storage.readCommit(commit.hash()), StorageException);
    FileManager::writeFile(metaFile, "hash=other\nfiles=0\n");
    CHECK_THROWS(storage.readCommit(commit.hash()), StorageException);
    FileManager::writeFile(metaFile, "hash=" + commit.hash() + "\ntimestamp=abc\nfiles=0\n");
    CHECK_THROWS(storage.readCommit(commit.hash()), StorageException);
}

void testBranches() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.initialize();
    CHECK(!storage.branchExists("main"));
    storage.writeBranch("main", BranchInfo("tip1", "", ""));
    storage.writeBranch("feature_1-x", BranchInfo("tip2", "main", "c1"));
    CHECK(storage.branchExists("main") && storage.branchExists("feature_1-x"));
    BranchInfo info = storage.readBranch("feature_1-x");
    CHECK(info.tip == "tip2" && info.parentBranch == "main" && info.forkCommitId == "c1");
    CHECK(storage.readBranch("main").parentBranch.empty());
    MyArrayList<string> names = storage.listBranches();
    CHECK(names.size() == 2 && names[0] == "feature_1-x" && names[1] == "main");
    CHECK_THROWS(storage.readBranch("nope"), BranchNotFoundException);
    CHECK_THROWS(storage.writeBranch("bad name", BranchInfo()), InvalidBranchNameException);
    CHECK_THROWS(storage.writeBranch("../x", BranchInfo()), InvalidBranchNameException);
    CHECK_THROWS(storage.writeBranch("", BranchInfo()), InvalidBranchNameException);
    CHECK(!storage.branchExists("a/b"));
    storage.writeBranch("main", BranchInfo("tip9", "", ""));
    CHECK(storage.readBranch("main").tip == "tip9");
}

void testStaging() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.initialize();
    AVLTree<string, StagedEntry> index;
    index.put("a.txt", StagedEntry(ChangeType::ADDED, "h1"));
    index.put("dir/b c.txt", StagedEntry(ChangeType::MODIFIED, "h2"));
    index.put("gone.txt", StagedEntry(ChangeType::DELETED, "h3"));
    storage.writeStagingIndex(index);
    string binary("x\0y\r\nz\xff", 7);
    storage.writeStagedFile("a.txt", binary);
    storage.writeStagedFile("dir/b c.txt", "bbb");

    AVLTree<string, StagedEntry> loaded = storage.readStagingIndex();
    CHECK(loaded.size() == 3);
    CHECK(loaded.get("a.txt").type == ChangeType::ADDED && loaded.get("a.txt").hash == "h1");
    CHECK(loaded.get("dir/b c.txt").type == ChangeType::MODIFIED);
    CHECK(loaded.get("gone.txt").type == ChangeType::DELETED && loaded.get("gone.txt").hash == "h3");
    CHECK(storage.readStagedFile("a.txt") == binary);
    CHECK(storage.readStagedFile("dir/b c.txt") == "bbb");
    CHECK_THROWS(storage.readStagedFile("missing.txt"), PathNotFoundException);
    CHECK_THROWS(storage.writeStagedFile("../x", "1"), PathOutsideRootException);

    storage.clearStaging();
    CHECK(storage.readStagingIndex().isEmpty());
    CHECK_THROWS(storage.readStagedFile("a.txt"), PathNotFoundException);
    storage.writeStagedFile("again.txt", "1");
    CHECK(storage.readStagedFile("again.txt") == "1");

    FileManager::writeFile(kRoot + "/.mygit/staging/index", "only\ttwo\n");
    CHECK_THROWS(storage.readStagingIndex(), StorageException);
    FileManager::writeFile(kRoot + "/.mygit/staging/index", "a.txt\tWRONG\th\n");
    CHECK_THROWS(storage.readStagingIndex(), StorageException);
}

void testMergeState() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.initialize();
    CHECK(!storage.hasMergeState());
    CHECK_THROWS(storage.readMergeState(), NoMergeInProgressException);
    MergeState state;
    state.sourceBranch = "feature";
    state.baseCommitId = "base1";
    state.sourceTipCommitId = "tip1";
    state.conflictedFiles.add("a.txt");
    state.conflictedFiles.add("dir/b c.txt");
    storage.writeMergeState(state);
    CHECK(storage.hasMergeState());
    MergeState loaded = storage.readMergeState();
    CHECK(loaded.sourceBranch == "feature" && loaded.baseCommitId == "base1" && loaded.sourceTipCommitId == "tip1");
    CHECK(loaded.conflictedFiles.size() == 2 && loaded.conflictedFiles[1] == "dir/b c.txt");
    storage.clearMergeState();
    CHECK(!storage.hasMergeState());
    storage.clearMergeState();
}

void testWorkingArea() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.initialize();
    storage.writeWorkingFile("a.txt", "A");
    storage.writeWorkingFile("dir/sub/b.txt", "B");
    storage.writeWorkingFile("\xd9\xbe\xd9\x88\xd8\xb4\xd9\x87/c.txt", "C");
    CHECK(storage.workingFileExists("a.txt") && !storage.workingFileExists("zzz.txt"));
    CHECK(storage.readWorkingFile("dir/sub/b.txt") == "B");
    CHECK_THROWS(storage.readWorkingFile("zzz.txt"), PathNotFoundException);
    CHECK_THROWS(storage.deleteWorkingFile("zzz.txt"), PathNotFoundException);

    MyArrayList<string> files = storage.listWorkingFiles();
    CHECK(files.size() == 3);
    CHECK(files.contains("a.txt") && files.contains("dir/sub/b.txt"));
    bool hidden = true;
    for (int i = 0; i < files.size(); i++) {
        if (files[i].compare(0, 6, ".mygit") == 0) hidden = false;
    }
    CHECK(hidden);

    storage.deleteWorkingFile("dir/sub/b.txt");
    CHECK(!storage.workingFileExists("dir/sub/b.txt"));
    CHECK(FileManager::isDirectory(kRoot + "/dir/sub"));
    storage.removeEmptyWorkingDirectories();
    CHECK(!FileManager::exists(kRoot + "/dir"));
    CHECK(FileManager::isDirectory(kRoot + "/.mygit/staging/files"));
    CHECK(storage.workingFileExists("a.txt"));

    CHECK_THROWS(storage.readWorkingFile("../secret"), PathOutsideRootException);
    CHECK_THROWS(storage.writeWorkingFile("/abs.txt", "x"), PathOutsideRootException);
    CHECK_THROWS(storage.writeWorkingFile(".mygit/HEAD", "x"), PathOutsideRootException);
    CHECK_THROWS(storage.deleteWorkingFile("a/../../b"), PathOutsideRootException);
    CHECK_THROWS(storage.workingFileExists(""), PathOutsideRootException);
}

void testWorkingAreaWithoutRepository() {
    resetRoot();
    RepositoryStorage storage(kRoot);
    storage.writeWorkingFile("a.txt", "A");
    CHECK(storage.listWorkingFiles().size() == 1);
    CHECK(!storage.isInitialized());
}

void testSurvivesRestart() {
    resetRoot();
    {
        RepositoryStorage storage(kRoot);
        storage.initialize();
        UserConfig config;
        config.name = "Ali";
        config.email = "a@b.c";
        storage.writeConfig(config);
        Commit commit = makeCommit("", "persisted", 42, "f.txt", "data");
        storage.writeCommitMetadata(commit);
        storage.writeCommitFile(commit.hash(), "f.txt", "data");
        storage.writeBranch("main", BranchInfo(commit.hash(), "", ""));
        storage.writeHead(HeadRef::onBranch("main"));
        AVLTree<string, StagedEntry> index;
        index.put("n.txt", StagedEntry(ChangeType::ADDED, "hh"));
        storage.writeStagingIndex(index);
    }
    RepositoryStorage again(kRoot + "/");
    CHECK(again.isInitialized());
    CHECK(again.readConfig().name == "Ali");
    MyArrayList<string> ids = again.listCommitIds();
    CHECK(ids.size() == 1);
    CHECK(again.readCommit(ids[0]).message() == "persisted");
    CHECK(again.readBranch("main").tip == ids[0]);
    CHECK(again.readHead().value() == "main");
    CHECK(again.readStagingIndex().contains("n.txt"));
    CHECK(again.rootPath() == kRoot);
}

int main() {
    testNotInitialized();
    testInitialize();
    testHeadAndConfig();
    testCommitRoundTrip();
    testCorruptCommit();
    testBranches();
    testStaging();
    testMergeState();
    testWorkingArea();
    testWorkingAreaWithoutRepository();
    testSurvivesRestart();
    FileManager::removeRecursively(kRoot);
    return TEST_SUMMARY();
}
