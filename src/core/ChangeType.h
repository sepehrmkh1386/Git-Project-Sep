#pragma once
#include <string>
#include "common/VcsException.h"
using namespace std;

enum class ChangeType { ADDED, MODIFIED, DELETED };

inline string changeTypeToString(ChangeType type) {
    switch (type) {
        case ChangeType::ADDED: return "ADDED";
        case ChangeType::MODIFIED: return "MODIFIED";
        case ChangeType::DELETED: return "DELETED";
    }
    return "ADDED";
}

inline ChangeType changeTypeFromString(const string& text) {
    if (text == "ADDED") return ChangeType::ADDED;
    if (text == "MODIFIED") return ChangeType::MODIFIED;
    if (text == "DELETED") return ChangeType::DELETED;
    throw StorageException("Unknown change type: " + text);
}
