
#pragma once

#include <string>
#include <filesystem>
#include <system_error>

#include "core/IRepositoryStorage.h"
#include "storage/RepositoryStorage.h"
#include "storage/FileManager.h"
#include "service/RepositoryContext.h"

using namespace std;

class RemoteService {
public:
    RemoteService(IRepositoryStorage& storage, RepositoryContext& context)
        : storage_(storage), context_(context) {}

    string setRemote(const string& path) {
        if (path.empty()) {
            throw InvalidRemoteException("Remote path must not be empty");
        }

        string normalized = FileManager::absolutePath(path);

        if (!FileManager::isDirectory(normalized)) {
            throw InvalidRemoteException(
                "Remote directory does not exist: " + normalized);
        }

        if (normalized == repositoryRoot()) {
            throw InvalidRemoteException(
                "A repository cannot be its own remote");
        }

        RepositoryStorage remote(normalized);

        if (!remote.isInitialized()) {
            throw InvalidRemoteException(
                "Remote directory is not a mygit repository");
        }

        UserConfig config = storage_.readConfig();
        config.remotePath = normalized;
        storage_.writeConfig(config);

        return "Remote set to " + normalized;
    }

    string showRemote() const {
        UserConfig config = storage_.readConfig();

        if (!config.hasRemote()) {
            throw RemoteNotSetException();
        }

        return config.remotePath;
    }

    string clone(const string& source, const string& destination) {
        if (source.empty() || destination.empty()) {
            throw InvalidSyntaxException(
                "Usage: git clone <source> <destination>");
        }

        string sourcePath = FileManager::absolutePath(source);
        string destinationPath = FileManager::absolutePath(destination);

        if (!FileManager::isDirectory(sourcePath)) {
            throw InvalidRemoteException(
                "Source directory does not exist: " + sourcePath);
        }

        if (sourcePath == destinationPath) {
            throw InvalidRemoteException(
                "Source and destination must be different");
        }

        if (FileManager::exists(destinationPath)) {
            MyArrayList<string> entries =
                FileManager::listDirectory(destinationPath);

            if (!entries.isEmpty()) {
                throw DestinationNotEmptyException(
                    "Clone destination must be empty");
            }
        } else {
            FileManager::createDirectories(destinationPath);
        }

        RepositoryStorage sourceStorage(sourcePath);

        if (!sourceStorage.isInitialized()) {
            throw InvalidRemoteException(
                "Source is not an initialized mygit repository");
        }

        copyDirectory(sourcePath, destinationPath);

        RepositoryStorage clonedStorage(destinationPath);

        UserConfig config = clonedStorage.readConfig();
        config.remotePath = sourcePath;
        clonedStorage.writeConfig(config);

        return "Cloned repository from " + sourcePath +
               " to " + destinationPath;
    }

    string push() {
        string remotePath = configuredRemote();

        RepositoryStorage remote(remotePath);

        if (!remote.isInitialized()) {
            throw InvalidRemoteException(
                "Remote repository is not initialized");
        }

        HeadRef localHead = storage_.readHead();

        if (localHead.isDetached()) {
            throw DetachedHeadException(
                "Cannot push from detached HEAD");
        }

        if (storage_.hasMergeState()) {
            throw MergeInProgressException(
                "Cannot push while a merge is in progress");
        }

        if (remote.hasMergeState()) {
            throw MergeInProgressException(
                "Remote has a merge in progress");
        }

        string branch = localHead.value();

        if (!storage_.branchExists(branch)) {
            throw BranchNotFoundException(
                "Local branch not found: " + branch);
        }

        BranchInfo localBranch = storage_.readBranch(branch);

        if (localBranch.tip.empty()) {
            throw NoCommitsException(
                "There are no commits to push");
        }

        if (remote.branchExists(branch)) {
            BranchInfo remoteBranch = remote.readBranch(branch);

            if (remoteBranch.tip != localBranch.tip &&
                !isAncestor(storage_, remoteBranch.tip, localBranch.tip)) {
                throw PushRejectedException(
                    "Remote contains changes not present locally; pull first");
            }
        }

        copyRepositoryData(storage_, remote);

        BranchInfo updatedBranch = storage_.readBranch(branch);
        remote.writeBranch(branch, updatedBranch);

        UserConfig remoteConfig = remote.readConfig();
        remoteConfig.remotePath = storage_.repositoryLocation();
        remote.writeConfig(remoteConfig);

        return "Pushed branch '" + branch + "' to " + remotePath;
    }

    string pull() {
        string remotePath = configuredRemote();

        RepositoryStorage remote(remotePath);

        if (!remote.isInitialized()) {
            throw InvalidRemoteException(
                "Remote repository is not initialized");
        }

        HeadRef head = storage_.readHead();

        if (head.isDetached()) {
            throw DetachedHeadException(
                "Cannot pull in detached HEAD state");
        }

        if (storage_.hasMergeState()) {
            throw MergeInProgressException(
                "Cannot pull while a merge is in progress");
        }

        if (StatusService(storage_).compute().hasChanges()) {
            throw DirtyWorkingTreeException(
                "Working tree is not clean; commit or discard changes first");
        }

        string branch = head.value();

        if (!remote.branchExists(branch)) {
            throw BranchNotFoundException(
                "Remote branch not found: " + branch);
        }

        BranchInfo remoteBranch = remote.readBranch(branch);
        BranchInfo localBranch = storage_.readBranch(branch);

        if (remoteBranch.tip.empty()) {
            return "Remote branch has no commits";
        }

        if (localBranch.tip == remoteBranch.tip) {
            return "Already up to date";
        }

        if (!localBranch.tip.empty() &&
            !isAncestor(remote, localBranch.tip, remoteBranch.tip)) {
            throw PushRejectedException(
                "Local and remote histories diverged; merge is required");
        }

        copyRepositoryData(remote, storage_);
        storage_.writeBranch(branch, remoteBranch);

        context_.load();

        restoreWorkingTree(remoteBranch.tip);

        return "Pulled branch '" + branch + "' from " + remotePath;
    }

private:
    IRepositoryStorage& storage_;
    RepositoryContext& context_;

    string repositoryRoot() const {
        string location = storage_.repositoryLocation();
        filesystem::path meta(location);
        return FileManager::absolutePath(
            meta.parent_path().string());
    }

    string configuredRemote() const {
        UserConfig config = storage_.readConfig();

        if (!config.hasRemote()) {
            throw RemoteNotSetException(
                "Remote is not configured; configure it first");
        }

        if (!FileManager::isDirectory(config.remotePath)) {
            throw InvalidRemoteException(
                "Remote path does not exist: " + config.remotePath);
        }

        if (FileManager::absolutePath(config.remotePath) ==
            repositoryRoot()) {
            throw InvalidRemoteException(
                "Local repository cannot be its own remote");
        }

        return config.remotePath;
    }

    static void copyDirectory(
        const string& source,
        const string& destination) {

        try {
            filesystem::copy(
                filesystem::path(source),
                filesystem::path(destination),
                filesystem::copy_options::recursive |
                filesystem::copy_options::overwrite_existing);
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(
                string("Could not copy repository: ") + e.what());
        }
    }

   
    static bool isAncestor(
        IRepositoryStorage& storage,
        const string& ancestor,
        const string& descendant) {

        if (ancestor.empty()) {
            return true;
        }

        if (descendant.empty()) {
            return false;
        }

        MyArrayList<string> pending;
        MyArrayList<string> visited;
        pending.add(descendant);

        for (int cursor = 0; cursor < pending.size(); cursor++) {
            const string current = pending.get(cursor);

            if (visited.contains(current)) {
                continue;
            }

            if (current == ancestor) {
                return true;
            }

            visited.add(current);

            if (!storage.commitExists(current)) {
                continue;
            }

            const Commit commit = storage.readCommit(current);

            if (!commit.parentHash().empty() &&
                !visited.contains(commit.parentHash())) {
                pending.add(commit.parentHash());
            }

            if (!commit.secondParentHash().empty() &&
                !visited.contains(commit.secondParentHash())) {
                pending.add(commit.secondParentHash());
            }
        }

        return false;
    }


    static void copyRepositoryData(
        IRepositoryStorage& source,
        IRepositoryStorage& destination) {

        MyArrayList<string> ids = source.listCommitIds();

        for (int i = 0; i < ids.size(); i++) {
            const string& id = ids.get(i);

            if (destination.commitExists(id)) continue;

            Commit commit = source.readCommit(id);

            commit.files().forEach(
                [&](const string& path, const TrackedFile& file) {
                    if (!destination.commitExists(id)) {
                        destination.writeCommitFile(
                            id,
                            path,
                            source.readCommitFile(file.sourceCommitId, path));
                    }
                });

            destination.writeCommitMetadata(commit);
        }
    }

    void restoreWorkingTree(const string& commitId) {
        AVLTree<string, TrackedFile> wanted;

        if (!commitId.empty()) {
            const Commit* commit = context_.findCommit(commitId);

            if (commit == nullptr) {
                throw StorageException(
                    "Pulled commit is missing: " + commitId);
            }

            wanted = commit->files();
        }

        AVLTree<string, TrackedFile> current =
            RepositoryQuery::headFiles(storage_);

        current.forEach([&](const string& path, const TrackedFile&) {
            if (storage_.workingFileExists(path)) {
                storage_.deleteWorkingFile(path);
            }
        });

        storage_.removeEmptyWorkingDirectories();

        wanted.forEach([&](const string& path, const TrackedFile& file) {
            storage_.writeWorkingFile(
                path,
                storage_.readCommitFile(file.sourceCommitId, path));
        });
    }
};
