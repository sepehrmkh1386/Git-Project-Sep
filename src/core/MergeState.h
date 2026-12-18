#pragma once
#include <string>
#include "datastructures/MyArrayList.h"
using namespace std;

struct MergeState {
    string sourceBranch;
    string baseCommitId;
    string sourceTipCommitId;
    MyArrayList<string> conflictedFiles;
};
