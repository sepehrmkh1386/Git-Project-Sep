
#pragma once

#include <string>

#include "algorithms/Hasher.h"
#include "common/VcsException.h"
#include "service/CommitService.h"
#include "service/RepositoryContext.h"
#include "service/RepositoryQuery.h"
#include "service/StatusService.h"
#include "service/TimeUtil.h"

using namespace std;

class RevertService {
public:
    RevertService(IRepositoryStorage& storage,
                  RepositoryContext& context,
                  CommitService& commitService)
        : storage_(storage),
          context_(context),
          commitService_(commitService),
          status_(storage) {}

    string revert(const string& commitIdText) {
        if (commitIdText.empty()) {
            throw InvalidSyntaxException("Usage: git revert <commit_id>");
        }

        if (storage_.hasMergeState()) {
            throw MergeInProgressException(
                "Cannot revert while a merge is in progress");
        }

        HeadRef head = storage_.readHead();

        if (head.isDetached()) {
            throw DetachedHeadException(
                "Cannot revert in detached HEAD state");
        }

        if (status_.compute().hasChanges()) {
            throw DirtyWorkingTreeException(
                "Working tree is not clean; commit or discard your changes first");
        }

        UserConfig config = storage_.readConfig();

        if (!config.isRegistered()) {
            throw NotRegisteredException(
                "Author is not set. Run 'git register <name> <email>' first");
        }

        const Commit* target = context_.findByPrefix(commitIdText);

        if (target == nullptr) {
            throw CommitNotFoundException(
                "Commit not found: " + commitIdText);
        }

        const string currentTip = RepositoryQuery::headCommitId(storage_);

        if (currentTip.empty()) {
            throw NoCommitsException("No commits yet");
        }

        if (!isAncestor(target->hash(), currentTip)) {
            throw RevertNotAllowedException(
                "The target commit is not an ancestor of the current HEAD");
        }

        const Commit* parent = nullptr;

        if (!target->parentHash().empty()) {
            parent = context_.findCommit(target->parentHash());

            if (parent == nullptr) {
                throw StorageException(
                    "Parent commit is missing: " + target->parentHash());
            }
        }

        AVLTree<string, TrackedFile> currentFiles =
            RepositoryQuery::headFiles(storage_);

        MyArrayList<string> changedPaths;
        collectChangedPaths(*target, parent, changedPaths);

        if (changedPaths.isEmpty()) {
            throw RevertNotAllowedException(
                "The target commit has no changes to revert");
        }

        // Validate every affected path before changing any working files.
        for (int i = 0; i < changedPaths.size(); i++) {
            validateCurrentVersion(
                changedPaths.get(i), *target, currentFiles);
        }

        AVLTree<string, StagedEntry> index =
            storage_.readStagingIndex();

        for (int i = 0; i < changedPaths.size(); i++) {
            const string& path = changedPaths.get(i);

            const TrackedFile* targetFile =
                target->files().find(path);

            const TrackedFile* parentFile =
                parent == nullptr
                    ? nullptr
                    : parent->files().find(path);

            if (parentFile != nullptr) {
                string oldContent = storage_.readCommitFile(
                    parentFile->sourceCommitId, path);

                storage_.writeWorkingFile(path, oldContent);
                storage_.writeStagedFile(path, oldContent);

                ChangeType type = targetFile == nullptr
                    ? ChangeType::ADDED
                    : ChangeType::MODIFIED;

                index.put(
                    path,
                    StagedEntry(type, Hasher::hashBlob(oldContent)));
            } else {
                if (storage_.workingFileExists(path)) {
                    storage_.deleteWorkingFile(path);
                }

                storage_.removeStagedFile(path);

                index.put(
                    path,
                    StagedEntry(ChangeType::DELETED, targetFile->hash));
            }
        }

        storage_.removeEmptyWorkingDirectories();
        storage_.writeStagingIndex(index);

        string message = "Revert \"" + target->message() + "\"";
        return commitService_.commit(message);
    }

private:
    IRepositoryStorage& storage_;
    RepositoryContext& context_;
    CommitService& commitService_;
    StatusService status_;

    bool isAncestor(const string& ancestorId,
                    string currentId) const {
        while (!currentId.empty()) {
            if (currentId == ancestorId) {
                return true;
            }

            const Commit* commit = context_.findCommit(currentId);

            if (commit == nullptr) {
                throw StorageException(
                    "Commit is missing: " + currentId);
            }

            currentId = commit->parentHash();
        }

        return false;
    }

    static void collectChangedPaths(
        const Commit& target,
        const Commit* parent,
        MyArrayList<string>& paths) {

        target.files().forEach(
            [&paths, parent](const string& path,
                             const TrackedFile& targetFile) {
                const TrackedFile* parentFile =
                    parent == nullptr
                        ? nullptr
                        : parent->files().find(path);

                if (parentFile == nullptr ||
                    parentFile->hash != targetFile.hash) {
                    paths.add(path);
                }
            });

        if (parent == nullptr) {
            return;
        }

        parent->files().forEach(
            [&paths, &target](const string& path,
                              const TrackedFile&) {
                if (!target.files().contains(path)) {
                    paths.add(path);
                }
            });
    }

    static void validateCurrentVersion(
        const string& path,
        const Commit& target,
        const AVLTree<string, TrackedFile>& currentFiles) {

        const TrackedFile* targetFile =
            target.files().find(path);

        const TrackedFile* currentFile =
            currentFiles.find(path);

        if (targetFile == nullptr) {
            if (currentFile != nullptr) {
                throw RevertNotAllowedException(
                    "Cannot safely revert because this file was changed later: "
                    + path);
            }

            return;
        }

        if (currentFile == nullptr ||
            currentFile->hash != targetFile->hash) {
            throw RevertNotAllowedException(
                "Cannot safely revert because this file was changed later: "
                + path);
        }
    }
};
