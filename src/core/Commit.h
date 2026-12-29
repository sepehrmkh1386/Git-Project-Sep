
#pragma once

#include <string>
#include "core/TrackedFile.h"
#include "datastructures/AVLTree.h"

using namespace std;

class Commit {
public:
    Commit() : timestamp_(0) {}

    // Regular commit with one parent
    Commit(const string& hash,
           const string& parentHash,
           const string& authorName,
           const string& authorEmail,
           long long timestamp,
           const string& message,
           const AVLTree<string, TrackedFile>& files)
        : hash_(hash),
          parentHash_(parentHash),
          secondParentHash_(""),
          authorName_(authorName),
          authorEmail_(authorEmail),
          timestamp_(timestamp),
          message_(message),
          files_(files) {}

    // Merge commit with two parents
    Commit(const string& hash,
           const string& parentHash,
           const string& secondParentHash,
           const string& authorName,
           const string& authorEmail,
           long long timestamp,
           const string& message,
           const AVLTree<string, TrackedFile>& files)
        : hash_(hash),
          parentHash_(parentHash),
          secondParentHash_(secondParentHash),
          authorName_(authorName),
          authorEmail_(authorEmail),
          timestamp_(timestamp),
          message_(message),
          files_(files) {}

    const string& hash() const {
        return hash_;
    }

    const string& parentHash() const {
        return parentHash_;
    }

    const string& secondParentHash() const {
        return secondParentHash_;
    }

    const string& authorName() const {
        return authorName_;
    }

    const string& authorEmail() const {
        return authorEmail_;
    }

    long long timestamp() const {
        return timestamp_;
    }

    const string& message() const {
        return message_;
    }

    const AVLTree<string, TrackedFile>& files() const {
        return files_;
    }

    bool isRoot() const {
        return parentHash_.empty();
    }

    bool isMergeCommit() const {
        return !parentHash_.empty() &&
               !secondParentHash_.empty();
    }

private:
    string hash_;
    string parentHash_;
    string secondParentHash_;
    string authorName_;
    string authorEmail_;
    long long timestamp_;
    string message_;
    AVLTree<string, TrackedFile> files_;
};
