#pragma once
#include <string>
using namespace std;

struct TrackedFile {
    string path;
    string hash;
    string sourceCommitId;

    TrackedFile() {}
    TrackedFile(const string& p, const string& h, const string& source)
        : path(p), hash(h), sourceCommitId(source) {}
};
