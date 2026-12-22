#pragma once
#include <string>
#include "core/IRepositoryStorage.h"
#include "datastructures/BST.h"
#include "datastructures/BranchTree.h"
#include "datastructures/MyHashMap.h"
using namespace std;

class RepositoryContext {
public:
    explicit RepositoryContext(IRepositoryStorage& storage) : storage_(storage) {}

    void load() {
        commits_.clear();
        tree_.clear();
        refs_.clear();

        MyArrayList<string> ids = storage_.listCommitIds();
        for (int i = 0; i < ids.size(); i++) {
            Commit commit = storage_.readCommit(ids.get(i));
            commits_.insert(ids.get(i), commit);
        }

        tree_.createRoot("main");
        MyArrayList<string> pending;
        MyArrayList<string> names = storage_.listBranches();
        for (int i = 0; i < names.size(); i++) {
            BranchInfo info = storage_.readBranch(names.get(i));
            refs_.put(names.get(i), info.tip);
            if (names.get(i) != "main") pending.add(names.get(i));
        }

        while (!pending.isEmpty()) {
            MyArrayList<string> remaining;
            for (int i = 0; i < pending.size(); i++) {
                BranchInfo info = storage_.readBranch(pending.get(i));
                if (tree_.contains(info.parentBranch)) {
                    tree_.addBranch(pending.get(i), info.parentBranch, info.forkCommitId);
                } else {
                    remaining.add(pending.get(i));
                }
            }
            if (remaining.size() == pending.size()) {
                throw StorageException("Branch hierarchy is corrupt");
            }
            pending = remaining;
        }

        tree_.forEach([this](const BranchNode& node) { fillBranchCommits(node.name); });
    }

    const BST<string, Commit>& commits() const { return commits_; }
    const BranchTree& tree() const { return tree_; }

    string tipOf(const string& branch) const {
        const string* tip = refs_.find(branch);
        return tip == nullptr ? "" : *tip;
    }

    const Commit* findCommit(const string& id) const { return commits_.find(id); }

    const Commit* findByPrefix(const string& text) const {
        string prefix;
        for (char c : text) prefix.push_back(c >= 'A' && c <= 'F' ? static_cast<char>(c + 32) : c);
        if (prefix.empty()) return nullptr;
        for (char c : prefix) {
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return nullptr;
        }
        const Commit* exact = commits_.find(prefix);
        if (exact != nullptr) return exact;

        const Commit* match = nullptr;
        int count = 0;
        commits_.forEach([&](const string& id, const Commit& commit) {
            if (id.compare(0, prefix.size(), prefix) == 0) {
                match = &commit;
                count++;
            }
        });
        if (count > 1) throw CommitNotFoundException("Ambiguous commit id: " + text);
        return count == 1 ? match : nullptr;
    }

    void registerCommit(const Commit& commit, const string& branch) {
        commits_.insert(commit.hash(), commit);
        tree_.addCommit(branch, commit.hash());
        refs_.put(branch, commit.hash());
    }

    void registerBranch(const string& name, const string& parent, const string& fork) {
        tree_.addBranch(name, parent, fork);
        refs_.put(name, fork);
    }

private:
    IRepositoryStorage& storage_;
    BST<string, Commit> commits_;
    BranchTree tree_;
    MyHashMap<string, string> refs_;

    void fillBranchCommits(const string& name) {
        BranchNode* node = tree_.find(name);
        string current = tipOf(name);
        MyArrayList<string> chain;
        while (!current.empty() && current != node->forkCommitId) {
            const Commit* commit = commits_.find(current);
            if (commit == nullptr) throw StorageException("Commit is missing: " + current);
            chain.add(current);
            current = commit->parentHash();
        }
        for (int i = chain.size() - 1; i >= 0; i--) node->commits.add(chain.get(i));
    }
};