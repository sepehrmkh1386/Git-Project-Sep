#pragma once
#include <string>
using namespace std;

struct BranchInfo {
    string tip;
    string parentBranch;
    string forkCommitId;

    BranchInfo() {}
    BranchInfo(const string& t, const string& parent, const string& fork)
        : tip(t), parentBranch(parent), forkCommitId(fork) {}
};
