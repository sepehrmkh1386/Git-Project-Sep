#pragma once
#include <string>
#include "core/ChangeType.h"
using namespace std;

struct StagedEntry {
    ChangeType type;
    string hash;

    StagedEntry() : type(ChangeType::ADDED) {}
    StagedEntry(ChangeType t, const string& h) : type(t), hash(h) {}
};
