#pragma once
#include <string>
#include "algorithms/Hasher.h"
#include "core/IRepositoryStorage.h"
#include "service/RepositoryQuery.h"
using namespace std;

struct StatusReport {
    bool detached = false;
    string headLabel;
    bool mergeInProgress = false;
    string mergeSource;
    MyArrayList<string> conflictedFiles;
    MyArrayList<string> staged;
    MyArrayList<string> modified;
    MyArrayList<string> deleted;
    MyArrayList<string> untracked;

    bool hasChanges() const {
        return !staged.isEmpty() || !modified.isEmpty() || !deleted.isEmpty() || !untracked.isEmpty();
    }
};

class StatusService {
public:
    explicit StatusService(IRepositoryStorage& storage) : storage_(storage) {}

    StatusReport compute() const {
        StatusReport report;
        HeadRef head = storage_.readHead();
        report.detached = head.isDetached();
        report.headLabel = head.isDetached() ? RepositoryQuery::shortId(head.value()) : head.value();

        if (storage_.hasMergeState()) {
            MergeState state = storage_.readMergeState();
            report.mergeInProgress = true;
            report.mergeSource = state.sourceBranch;
            report.conflictedFiles = state.conflictedFiles;
        }

        AVLTree<string, TrackedFile> headFiles = RepositoryQuery::headFiles(storage_);
        AVLTree<string, StagedEntry> index = storage_.readStagingIndex();
        AVLTree<string, string> reference = RepositoryQuery::referenceHashes(headFiles, index);

        index.forEach([&report](const string& path, const StagedEntry& entry) {
            string label = entry.type == ChangeType::ADDED ? "new"
                         : entry.type == ChangeType::MODIFIED ? "modified" : "deleted";
            report.staged.add(label + ": " + path);
        });

        MyArrayList<string> workingFiles = storage_.listWorkingFiles();
        for (int i = 0; i < workingFiles.size(); i++) {
            const string& path = workingFiles.get(i);
            const string* expected = reference.find(path);
            if (expected == nullptr) {
                report.untracked.add(path);
            } else if (Hasher::hashBlob(storage_.readWorkingFile(path)) != *expected) {
                report.modified.add(path);
            }
        }

        reference.forEach([this, &report](const string& path, const string&) {
            if (!storage_.workingFileExists(path)) report.deleted.add(path);
        });
        return report;
    }

private:
    IRepositoryStorage& storage_;
};