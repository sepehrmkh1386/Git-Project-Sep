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
        if (message.empty()) throw InvalidSyntaxException("Commit message must not be empty");

        AVLTree<string, StagedEntry> index = storage_.readStagingIndex();
        if (index.isEmpty()) throw NothingToCommitException("Nothing to commit: staging area is empty");

        UserConfig config = storage_.readConfig();
        if (!config.isRegistered()) {
            throw NotRegisteredException("Author is not set. Run 'git register <name> <email>' first");
        }

        HeadRef head = storage_.readHead();
        if (head.isDetached()) throw DetachedHeadException("Cannot commit in detached HEAD state");
        if (storage_.hasMergeState()) {
            throw MergeInProgressException("Cannot commit while a merge is in progress");
        }

        string branch = head.value();
        string parent = context_.tipOf(branch);
        AVLTree<string, TrackedFile> files;
        if (!parent.empty()) files = context_.commits().get(parent).files();

        index.forEach([&files](const string& path, const StagedEntry& entry) {
            if (entry.type == ChangeType::DELETED) files.remove(path);
            else files.put(path, TrackedFile(path, entry.hash, ""));
        });

        long long timestamp = TimeUtil::now();
        string id = Hasher::hashCommit(parent, files, config.name, config.email, timestamp, message);
        if (storage_.commitExists(id)) throw StorageException("Commit already exists: " + id);

        index.forEach([&files, &id](const string& path, const StagedEntry& entry) {
            if (entry.type != ChangeType::DELETED) files.put(path, TrackedFile(path, entry.hash, id));
        });

        index.forEach([this, &id](const string& path, const StagedEntry& entry) {
            if (entry.type != ChangeType::DELETED) {
                storage_.writeCommitFile(id, path, storage_.readStagedFile(path));
            }
        });

        Commit commit(id, parent, config.name, config.email, timestamp, message, files);
        storage_.writeCommitMetadata(commit);

        BranchInfo info;
        if (storage_.branchExists(branch)) info = storage_.readBranch(branch);
        info.tip = id;
        storage_.writeBranch(branch, info);
        storage_.clearStaging();

        context_.registerCommit(commit, branch);
        return "[" + branch + " " + RepositoryQuery::shortId(id) + "] " + message;
    }

private:
    IRepositoryStorage& storage_;
    RepositoryContext& context_;
};