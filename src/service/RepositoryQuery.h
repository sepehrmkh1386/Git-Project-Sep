#pragma once
#include <string>
#include "core/IRepositoryStorage.h"
using namespace std;

class RepositoryQuery {
public:
    static string headCommitId(const IRepositoryStorage& storage) {
        HeadRef head = storage.readHead();
        if (head.isDetached()) return head.value();
        if (!storage.branchExists(head.value())) return "";
        return storage.readBranch(head.value()).tip;
    }

    static AVLTree<string, TrackedFile> headFiles(const IRepositoryStorage& storage) {
        string id = headCommitId(storage);
        if (id.empty()) return AVLTree<string, TrackedFile>();
        return storage.readCommit(id).files();
    }

    static AVLTree<string, string> referenceHashes(const AVLTree<string, TrackedFile>& head,
                                                   const AVLTree<string, StagedEntry>& index) {
        AVLTree<string, string> reference;
        head.forEach([&reference](const string& path, const TrackedFile& file) {
            reference.put(path, file.hash);
        });
        index.forEach([&reference](const string& path, const StagedEntry& entry) {
            if (entry.type == ChangeType::DELETED) reference.remove(path);
            else reference.put(path, entry.hash);
        });
        return reference;
    }

    static string shortId(const string& id) { return id.size() > 7 ? id.substr(0, 7) : id; }
};