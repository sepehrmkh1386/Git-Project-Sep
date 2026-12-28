#pragma once

#include <string>
#include "core/Commit.h"
#include "core/IRepositoryStorage.h"
#include "algorithms/Hasher.h"

using namespace std;

enum class MergeFileStatus {
    UNCHANGED,
    OURS_ONLY,
    THEIRS_ONLY,
    SAME_CHANGE,
    CONFLICT
};

struct MergeFileResult {
    string path;
    MergeFileStatus status;
    string content;
    bool exists;

    MergeFileResult()
        : status(MergeFileStatus::UNCHANGED), exists(false) {}

    MergeFileResult(const string& p, MergeFileStatus s,
                    const string& c, bool e)
        : path(p), status(s), content(c), exists(e) {}
};

class DiffEngine {
public:
    static MergeFileResult compare(
        IRepositoryStorage& storage,
        const string& path,
        const Commit* base,
        const Commit* ours,
        const Commit* theirs) {

        const TrackedFile* b = base == nullptr
            ? nullptr : base->files().find(path);
        const TrackedFile* o = ours == nullptr
            ? nullptr : ours->files().find(path);
        const TrackedFile* t = theirs == nullptr
            ? nullptr : theirs->files().find(path);

        bool baseExists = b != nullptr;
        bool oursExists = o != nullptr;
        bool theirsExists = t != nullptr;

        string baseHash = baseExists ? b->hash : "";
        string oursHash = oursExists ? o->hash : "";
        string theirsHash = theirsExists ? t->hash : "";

        bool oursChanged =
            baseExists != oursExists || baseHash != oursHash;
        bool theirsChanged =
            baseExists != theirsExists || baseHash != theirsHash;

        if (!oursChanged && !theirsChanged) {
            return MergeFileResult(path, MergeFileStatus::UNCHANGED,
                                   "", oursExists);
        }

        if (oursChanged && !theirsChanged) {
            string content = oursExists
                ? storage.readCommitFile(o->sourceCommitId, path) : "";
            return MergeFileResult(path, MergeFileStatus::OURS_ONLY,
                                   content, oursExists);
        }

        if (!oursChanged && theirsChanged) {
            string content = theirsExists
                ? storage.readCommitFile(t->sourceCommitId, path) : "";
            return MergeFileResult(path, MergeFileStatus::THEIRS_ONLY,
                                   content, theirsExists);
        }

        if (oursExists == theirsExists && oursHash == theirsHash) {
            string content = oursExists
                ? storage.readCommitFile(o->sourceCommitId, path) : "";
            return MergeFileResult(path, MergeFileStatus::SAME_CHANGE,
                                   content, oursExists);
        }

        return MergeFileResult(path, MergeFileStatus::CONFLICT, "", true);
    }
};