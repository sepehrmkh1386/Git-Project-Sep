#pragma once
#include <string>
#include "service/RepositoryContext.h"
#include "service/RepositoryQuery.h"
#include "service/StatusService.h"
using namespace std;

class BranchService {
public:
    BranchService(IRepositoryStorage& storage, RepositoryContext& context)
        : storage_(storage), context_(context), status_(storage) {}

    string list() const {
        HeadRef head = storage_.readHead();
        MyArrayList<string> names = context_.tree().names();
        names.sort();
        string out;
        for (int i = 0; i < names.size(); i++) {
            if (i > 0) out += "\n";
            bool current = !head.isDetached() && head.value() == names.get(i);
            out += (current ? "* " : "  ") + names.get(i);
        }
        return out;
    }

    string create(const string& name) {
        if (!isValidName(name)) {
            throw InvalidBranchNameException("Invalid branch name (letters, digits, '-' and '_' only): " + name);
        }
        if (context_.tree().contains(name)) throw BranchExistsException("Branch already exists: " + name);

        HeadRef head = storage_.readHead();
        if (head.isDetached()) throw DetachedHeadException("Cannot create a branch in detached HEAD state");
        string tip = context_.tipOf(head.value());
        if (tip.empty()) throw NoCommitsException("Cannot create a branch before the first commit");

        storage_.writeBranch(name, BranchInfo(tip, head.value(), tip));
        context_.registerBranch(name, head.value(), tip);
        return "Created branch '" + name + "'";
    }

    string checkout(const string& target) {
        HeadRef head = storage_.readHead();
        bool isBranch = context_.tree().contains(target);
        if (isBranch && !head.isDetached() && head.value() == target) {
            return "Already on '" + target + "'";
        }

        const Commit* targetCommit = nullptr;
        if (!isBranch) {
            targetCommit = context_.findByPrefix(target);
            if (targetCommit == nullptr) {
                throw CommitNotFoundException("No branch or commit named: " + target);
            }
        }

        if (storage_.hasMergeState()) {
            throw MergeInProgressException("Cannot checkout while a merge is in progress");
        }
        if (status_.compute().hasChanges()) {
            throw DirtyWorkingTreeException("Working tree is not clean; commit or discard your changes first");
        }

        string targetId = isBranch ? context_.tipOf(target) : targetCommit->hash();
        AVLTree<string, TrackedFile> current = RepositoryQuery::headFiles(storage_);
        AVLTree<string, TrackedFile> wanted;
        if (!targetId.empty()) wanted = context_.commits().get(targetId).files();

        current.forEach([this](const string& path, const TrackedFile&) {
            if (storage_.workingFileExists(path)) storage_.deleteWorkingFile(path);
        });
        storage_.removeEmptyWorkingDirectories();
        wanted.forEach([this](const string& path, const TrackedFile& file) {
            storage_.writeWorkingFile(path, storage_.readCommitFile(file.sourceCommitId, path));
        });

        if (isBranch) {
            storage_.writeHead(HeadRef::onBranch(target));
            return "Switched to branch '" + target + "'";
        }
        storage_.writeHead(HeadRef::detachedAt(targetId));
        return "HEAD is now at " + RepositoryQuery::shortId(targetId) + " " + targetCommit->message() +
               " (detached HEAD)";
    }

private:
    IRepositoryStorage& storage_;
    RepositoryContext& context_;
    StatusService status_;

    static bool isValidName(const string& name) {
        if (name.empty()) return false;
        for (char c : name) {
            bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                      c == '-' || c == '_';
            if (!ok) return false;
        }
        return true;
    }
};