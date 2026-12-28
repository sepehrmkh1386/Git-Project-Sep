#pragma once

#include <string>
#include "algorithms/DiffEngine.h"
#include "algorithms/LcaFinder.h"
#include "algorithms/Hasher.h"
#include "service/RepositoryContext.h"
#include "service/RepositoryQuery.h"
#include "service/StatusService.h"

using namespace std;

class MergeService {
public:
    MergeService(IRepositoryStorage& storage, RepositoryContext& context)
        : storage_(storage), context_(context), status_(storage) {}

    string merge(const string& sourceBranch) {
        if (sourceBranch.empty()) {
            throw InvalidSyntaxException("Usage: git merge <branch_name>");
        }

        if (storage_.hasMergeState()) {
            throw MergeInProgressException(
                "A merge is already in progress");
        }

        HeadRef head = storage_.readHead();

        if (head.isDetached()) {
            throw DetachedHeadException(
                "Cannot merge in detached HEAD state");
        }

        if (sourceBranch == head.value()) {
            throw SameBranchException(
                "Cannot merge a branch into itself");
        }

        if (!storage_.branchExists(sourceBranch)) {
            throw BranchNotFoundException(
                "Branch not found: " + sourceBranch);
        }

        if (status_.compute().hasChanges()) {
            throw DirtyWorkingTreeException(
                "Working tree is not clean. Commit or discard changes first");
        }

        string oursId = context_.tipOf(head.value());
        string theirsId = context_.tipOf(sourceBranch);

        if (theirsId.empty()) {
            throw NoCommitsException(
                "The source branch has no commits");
        }

        if (oursId.empty()) {
            throw NoCommitsException(
                "The current branch has no commits; use checkout first");
        }

        if (oursId == theirsId) {
            return "Already up to date.";
        }

        const Commit* ours = context_.findCommit(oursId);
        const Commit* theirs = context_.findCommit(theirsId);

        if (ours == nullptr || theirs == nullptr) {
            throw StorageException("A branch tip commit is missing");
        }

        const Commit* base =
            LcaFinder::find(context_, oursId, theirsId);

        if (base == nullptr) {
            throw NotAncestorException(
                "The branches have no common ancestor");
        }

        if (base->hash() == theirsId) {
            return "Already up to date.";
        }

        if (base->hash() == oursId) {
            return fastForward(head.value(), sourceBranch, *theirs);
        }

        AVLTree<string, int> allPaths;
        base->files().forEach(
            [&allPaths](const string& path, const TrackedFile&) {
                allPaths.put(path, 1);
            });
        ours->files().forEach(
            [&allPaths](const string& path, const TrackedFile&) {
                allPaths.put(path, 1);
            });
        theirs->files().forEach(
            [&allPaths](const string& path, const TrackedFile&) {
                allPaths.put(path, 1);
            });

        MergeState state;
        state.sourceBranch = sourceBranch;
        state.baseCommitId = base->hash();
        state.sourceTipCommitId = theirsId;

        AVLTree<string, StagedEntry> index =
            storage_.readStagingIndex();

        allPaths.forEach(
            [this, base, ours, theirs, &state, &index]
            (const string& path, const int&) {
                MergeFileResult result =
                    DiffEngine::compare(storage_, path,
                                        base, ours, theirs);

                if (result.status == MergeFileStatus::UNCHANGED ||
                    result.status == MergeFileStatus::OURS_ONLY) {
                    return;
                }

                if (result.status == MergeFileStatus::CONFLICT) {
                    state.conflictedFiles.add(path);

                    string oursContent = readFileFromCommit(ours, path);
                    string theirsContent = readFileFromCommit(theirs, path);

                    string conflictContent =
                        "<<<<<<< HEAD\n" + oursContent;

                    if (!oursContent.empty() &&
                        oursContent.back() != '\n') {
                        conflictContent += "\n";
                    }

                    conflictContent += "=======\n" + theirsContent;

                    if (!theirsContent.empty() &&
                        theirsContent.back() != '\n') {
                        conflictContent += "\n";
                    }

                    conflictContent +=
                        ">>>>>>> " + state.sourceBranch + "\n";

                    storage_.writeWorkingFile(path, conflictContent);
                    storage_.writeStagedFile(path, conflictContent);
                    index.remove(path);
                    return;
                }

                if (!result.exists) {
                    if (storage_.workingFileExists(path)) {
                        storage_.deleteWorkingFile(path);
                    }

                    storage_.removeStagedFile(path);
                    index.put(path, StagedEntry(
                        ChangeType::DELETED, ""));
                    return;
                }

                storage_.writeWorkingFile(path, result.content);
                storage_.writeStagedFile(path, result.content);

                const TrackedFile* oldFile = ours->files().find(path);
                ChangeType type = oldFile == nullptr
                    ? ChangeType::ADDED : ChangeType::MODIFIED;

                index.put(path, StagedEntry(
                    type, Hasher::hashBlob(result.content)));
            });

        storage_.removeEmptyWorkingDirectories();
        storage_.writeStagingIndex(index);
        storage_.writeMergeState(state);

        if (!state.conflictedFiles.isEmpty()) {
            return "Merge stopped due to conflicts. Resolve the files listed by git status, then stage them with git add.";
        }

        return "Merge prepared. Run git commit -m \"Merge " +
               sourceBranch + "\" to finish.";
    }

private:
    IRepositoryStorage& storage_;
    RepositoryContext& context_;
    StatusService status_;

    string readFileFromCommit(const Commit* commit,
                              const string& path) const {
        if (commit == nullptr) {
            return "";
        }

        const TrackedFile* file = commit->files().find(path);

        if (file == nullptr) {
            return "";
        }

        return storage_.readCommitFile(file->sourceCommitId, path);
    }

    string fastForward(const string& currentBranch,
                       const string& sourceBranch,
                       const Commit& target) {
        AVLTree<string, TrackedFile> currentFiles =
            RepositoryQuery::headFiles(storage_);

        currentFiles.forEach(
            [this](const string& path, const TrackedFile&) {
                if (storage_.workingFileExists(path)) {
                    storage_.deleteWorkingFile(path);
                }
            });

        storage_.removeEmptyWorkingDirectories();

        target.files().forEach(
            [this](const string& path, const TrackedFile& file) {
                storage_.writeWorkingFile(
                    path,
                    storage_.readCommitFile(file.sourceCommitId, path));
            });

        BranchInfo info = storage_.readBranch(currentBranch);
        info.tip = target.hash();
        storage_.writeBranch(currentBranch, info);

        context_.load();

        return "Fast-forward: " + currentBranch + " -> " +
               sourceBranch;
    }
};