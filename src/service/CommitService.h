
#pragma once

#include <string>

#include "algorithms/Hasher.h"
#include "service/RepositoryContext.h"
#include "service/RepositoryQuery.h"
#include "service/TimeUtil.h"

using namespace std;

class CommitService {
public:
    CommitService(IRepositoryStorage& storage, RepositoryContext& context)
        : storage_(storage), context_(context) {}

    string commit(const string& message) {
        if (message.empty()) {
            throw InvalidSyntaxException("Commit message must not be empty");
        }

        const bool merging = storage_.hasMergeState();
        MergeState mergeState;

        if (merging) {
            mergeState = storage_.readMergeState();
        }

        AVLTree<string, StagedEntry> index = storage_.readStagingIndex();

        if (index.isEmpty() && !merging) {
            throw NothingToCommitException(
                "Nothing to commit: staging area is empty");
        }

        UserConfig config = storage_.readConfig();

        if (!config.isRegistered()) {
            throw NotRegisteredException(
                "Author is not set. Run 'git register <name> <email>' first");
        }

        HeadRef head = storage_.readHead();

        if (head.isDetached()) {
            throw DetachedHeadException(
                "Cannot commit in detached HEAD state");
        }

        const string branch = head.value();
        const string parent = context_.tipOf(branch);

        if (merging) {
            if (parent.empty()) {
                throw NoCommitsException(
                    "Cannot finish a merge without a current-branch commit");
            }

            if (mergeState.sourceTipCommitId.empty()) {
                throw StorageException(
                    "Merge state does not contain a source commit");
            }

            if (!storage_.commitExists(mergeState.sourceTipCommitId)) {
                throw StorageException(
                    "Merge source commit is missing: " +
                    mergeState.sourceTipCommitId);
            }

            validateMergeResolutions(mergeState, index);
        }

        const string secondParent =
            merging ? mergeState.sourceTipCommitId : "";

        AVLTree<string, TrackedFile> files;

        if (!parent.empty()) {
            const Commit* parentCommit = context_.findCommit(parent);

            if (parentCommit == nullptr) {
                throw StorageException(
                    "Parent commit is missing: " + parent);
            }

            files = parentCommit->files();
        }

        index.forEach(
            [&files](const string& path, const StagedEntry& entry) {
                if (entry.type == ChangeType::DELETED) {
                    files.remove(path);
                } else {
                    files.put(path, TrackedFile(path, entry.hash, ""));
                }
            });

        const long long timestamp = TimeUtil::now();

        const string id = Hasher::hashCommit(
            parent,
            secondParent,
            files,
            config.name,
            config.email,
            timestamp,
            message);

        if (storage_.commitExists(id)) {
            throw StorageException("Commit already exists: " + id);
        }

        index.forEach(
            [&files, &id](const string& path, const StagedEntry& entry) {
                if (entry.type != ChangeType::DELETED) {
                    files.put(path, TrackedFile(path, entry.hash, id));
                }
            });

        index.forEach(
            [this, &id](const string& path, const StagedEntry& entry) {
                if (entry.type != ChangeType::DELETED) {
                    storage_.writeCommitFile(
                        id, path, storage_.readStagedFile(path));
                }
            });

        Commit newCommit(
            id,
            parent,
            secondParent,
            config.name,
            config.email,
            timestamp,
            message,
            files);

        storage_.writeCommitMetadata(newCommit);

        BranchInfo info;

    if (storage_.branchExists(branch)) {
        info = storage_.readBranch(branch);
    }

        info.tip = id;
        storage_.writeBranch(branch, info);

        storage_.clearStaging();

        if (merging) {
            storage_.clearMergeState();
        }

        context_.registerCommit(newCommit, branch);

        return "[" + branch + " " +
               RepositoryQuery::shortId(id) + "] " + message;
    }

private:
    IRepositoryStorage& storage_;
    RepositoryContext& context_;

    void validateMergeResolutions(
        const MergeState& state,
        const AVLTree<string, StagedEntry>& index) const {

        for (int i = 0; i < state.conflictedFiles.size(); i++) {
            const string& path = state.conflictedFiles.get(i);
            const StagedEntry* entry = index.find(path);

            if (entry != nullptr &&
                entry->type == ChangeType::DELETED) {
                continue;
            }

            if (entry != nullptr) {
                const string content = storage_.readStagedFile(path);

                if (containsConflictMarker(content)) {
                    throw MergeInProgressException(
                        "Conflict markers remain in " + path +
                        ". Resolve them and run 'git add " + path + "'");
                }

                continue;
            }

            if (storage_.workingFileExists(path)) {
                const string content = storage_.readWorkingFile(path);

                if (!containsConflictMarker(content)) {
                    continue;
                }
            }

            throw MergeInProgressException(
                "Unresolved merge conflict: " + path +
                ". Resolve the file and run 'git add " + path + "'");
        }
    }

    static bool containsConflictMarker(const string& content) {
        return content.find("<<<<<<<") != string::npos ||
               content.find("=======") != string::npos ||
               content.find(">>>>>>>") != string::npos;
    }
};
