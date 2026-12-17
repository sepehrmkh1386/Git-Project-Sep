#pragma once
#include <string>
#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
#include "datastructures/MyLinkedList.h"
#include "datastructures/MyHashMap.h"
using namespace std;

struct BranchNode {
    string name;
    string forkCommitId;
    BranchNode* parent;
    MyArrayList<BranchNode*> children;
    MyLinkedList<string> commits;

    BranchNode(const string& n, const string& fork, BranchNode* p)
        : name(n), forkCommitId(fork), parent(p) {}
};

class BranchTree {
public:
    BranchTree() : root_(nullptr) {}
    BranchTree(const BranchTree&) = delete;
    BranchTree& operator=(const BranchTree&) = delete;
    ~BranchTree() { clear(); }

    int size() const { return index_.size(); }
    bool isEmpty() const { return root_ == nullptr; }
    BranchNode* root() const { return root_; }

    void createRoot(const string& name) {
        if (root_ != nullptr) throw DuplicateKeyException();
        root_ = new BranchNode(name, "", nullptr);
        index_.put(name, root_);
    }

    void addBranch(const string& name, const string& parentName, const string& forkCommitId) {
        if (index_.containsKey(name)) throw DuplicateKeyException();
        BranchNode* parent = find(parentName);
        if (parent == nullptr) throw KeyNotFoundException();
        BranchNode* node = new BranchNode(name, forkCommitId, parent);
        parent->children.add(node);
        index_.put(name, node);
    }

    BranchNode* find(const string& name) const {
        BranchNode* const* slot = index_.find(name);
        return slot == nullptr ? nullptr : *slot;
    }

    bool contains(const string& name) const { return index_.containsKey(name); }

    void addCommit(const string& branchName, const string& commitId) {
        BranchNode* node = find(branchName);
        if (node == nullptr) throw KeyNotFoundException();
        node->commits.add(commitId);
    }

    MyArrayList<BranchNode*> pathToRoot(const string& name) const {
        BranchNode* node = find(name);
        if (node == nullptr) throw KeyNotFoundException();
        MyArrayList<BranchNode*> path;
        while (node != nullptr) {
            path.add(node);
            node = node->parent;
        }
        return path;
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        if (root_ == nullptr) return;
        MyArrayList<BranchNode*> stack;
        stack.add(root_);
        while (!stack.isEmpty()) {
            BranchNode* node = stack.removeAt(stack.size() - 1);
            fn(*node);
            for (int i = node->children.size() - 1; i >= 0; i--) stack.add(node->children.get(i));
        }
    }

    MyArrayList<string> names() const {
        MyArrayList<string> result;
        forEach([&result](const BranchNode& node) { result.add(node.name); });
        return result;
    }

    void clear() {
        index_.forEach([](const string&, BranchNode* const& node) { delete node; });
        index_.clear();
        root_ = nullptr;
    }

private:
    BranchNode* root_;
    MyHashMap<string, BranchNode*> index_;
};