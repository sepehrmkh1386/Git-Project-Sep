#include "TestHelper.h"
#include "service/RepositoryFacade.h"
#include "storage/RepositoryStorage.h"
#include "storage/FileManager.h"

using namespace std;

void resetRoot(const string& root) {
    FileManager::removeRecursively(root);
    FileManager::createDirectories(root);
}

void prepareRepository(
    const string& root,
    RepositoryStorage*& storage,
    RepositoryFacade*& repo
) {
    resetRoot(root);

    storage = new RepositoryStorage(root);
    repo = new RepositoryFacade(*storage);

    repo->init();
    repo->registerUser("Test User", "test@example.com");
}

void cleanupRepository(
    const string& root,
    RepositoryStorage* storage,
    RepositoryFacade* repo
) {
    delete repo;
    delete storage;
    FileManager::removeRecursively(root);
}

void testMergeDifferentFiles() {
    const string root = "tmp_merge_different_files";

    RepositoryStorage* storage = nullptr;
    RepositoryFacade* repo = nullptr;

    prepareRepository(root, storage, repo);

    storage->writeWorkingFile("base.txt", "base\n");
    repo->add("base.txt");
    repo->commit("Initial commit");

    repo->createBranch("feature");

    storage->writeWorkingFile("main.txt", "main change\n");
    repo->add("main.txt");
    repo->commit("Main change");

    repo->checkout("feature");

    storage->writeWorkingFile("feature.txt", "feature change\n");
    repo->add("feature.txt");
    repo->commit("Feature change");

    repo->checkout("main");

    string result = repo->merge("feature");

    CHECK(storage->hasMergeState());
    CHECK(storage->workingFileExists("main.txt"));
    CHECK(storage->workingFileExists("feature.txt"));
    CHECK(storage->readWorkingFile("main.txt") == "main change\n");
    CHECK(storage->readWorkingFile("feature.txt") == "feature change\n");

    MergeState state = storage->readMergeState();
    CHECK(state.sourceBranch == "feature");
    CHECK(state.conflictedFiles.isEmpty());

    CHECK(result.find("Merge prepared") != string::npos);

    cleanupRepository(root, storage, repo);
}

void testMergeConflictingFile() {
    const string root = "tmp_merge_conflicting_file";

    RepositoryStorage* storage = nullptr;
    RepositoryFacade* repo = nullptr;

    prepareRepository(root, storage, repo);

    storage->writeWorkingFile("shared.txt", "original\n");
    repo->add("shared.txt");
    repo->commit("Initial commit");

    repo->createBranch("feature");

    storage->writeWorkingFile("shared.txt", "main version\n");
    repo->add("shared.txt");
    repo->commit("Change on main");

    repo->checkout("feature");

    storage->writeWorkingFile("shared.txt", "feature version\n");
    repo->add("shared.txt");
    repo->commit("Change on feature");

    repo->checkout("main");

    string result = repo->merge("feature");

    CHECK(storage->hasMergeState());

    MergeState state = storage->readMergeState();
    CHECK(state.sourceBranch == "feature");
    CHECK(state.conflictedFiles.size() == 1);
    CHECK(state.conflictedFiles.get(0) == "shared.txt");

    string content = storage->readWorkingFile("shared.txt");
    CHECK(content.find("<<<<<<< HEAD") != string::npos);
    CHECK(content.find("main version") != string::npos);
    CHECK(content.find("feature version") != string::npos);
    CHECK(content.find(">>>>>>> feature") != string::npos);

    CHECK(result.find("conflicts") != string::npos);

    StatusReport status = repo->status();
    CHECK(status.mergeInProgress);
    CHECK(status.mergeSource == "feature");
    CHECK(status.conflictedFiles.size() == 1);

    cleanupRepository(root, storage, repo);
}

void testMergeCommitParentPersistence() {
    const string root = "tmp_merge_parent_persistence";

    RepositoryStorage* storage = nullptr;
    RepositoryFacade* repo = nullptr;

    prepareRepository(root, storage, repo);

    AVLTree<string, TrackedFile> files;

    const string mergeId =
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";

    const string firstParent =
        "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";

    const string secondParent =
        "cccccccccccccccccccccccccccccccccccccccc";

    Commit mergeCommit(
        mergeId,
        firstParent,
        secondParent,
        "Test User",
        "test@example.com",
        123456789,
        "Merge commit",
        files
    );

    storage->writeCommitMetadata(mergeCommit);

    CHECK(storage->commitExists(mergeId));

    Commit loaded = storage->readCommit(mergeId);

    CHECK(loaded.hash() == mergeId);
    CHECK(loaded.parentHash() == firstParent);
    CHECK(loaded.secondParentHash() == secondParent);
    CHECK(loaded.isMergeCommit());

    cleanupRepository(root, storage, repo);
}

int main() {
    testMergeDifferentFiles();
    testMergeConflictingFile();
    testMergeCommitParentPersistence();

    return TEST_SUMMARY();
}