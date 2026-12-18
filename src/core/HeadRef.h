#pragma once
#include <string>
#include "common/VcsException.h"
using namespace std;

class HeadRef {
public:
    HeadRef() : detached_(false), value_("main") {}

    static HeadRef onBranch(const string& branchName) {
        HeadRef head;
        head.detached_ = false;
        head.value_ = branchName;
        return head;
    }

    static HeadRef detachedAt(const string& commitId) {
        HeadRef head;
        head.detached_ = true;
        head.value_ = commitId;
        return head;
    }

    bool isDetached() const { return detached_; }
    const string& value() const { return value_; }

    string serialize() const { return detached_ ? value_ : "ref: " + value_; }

    static HeadRef parse(const string& text) {
        string trimmed = text;
        while (!trimmed.empty() &&
               (trimmed.back() == '\n' || trimmed.back() == '\r')) {
            trimmed.pop_back();
        }
        if (trimmed.empty()) throw StorageException("HEAD file is empty");
        if (trimmed.compare(0, 5, "ref: ") == 0) {
            string branch = trimmed.substr(5);
            if (branch.empty()) throw StorageException("HEAD file is corrupt");
            return onBranch(branch);
        }
        return detachedAt(trimmed);
    }

private:
    bool detached_;
    string value_;
};
