#pragma once
#include <string>
#include "algorithms/Hasher.h"
#include "core/IRepositoryStorage.h"
#include "service/PathUtil.h"
#include "service/RepositoryQuery.h"
using namespace std;

class StagingService {
public:
    explicit StagingService(IRepositoryStorage& storage) : storage_(storage) {}

    void add(const string& userPath) {
        string scope = PathUtil::resolve(userPath);
        AVLTree<string, TrackedFile> head = RepositoryQuery::headFiles(storage_);
        AVLTree<string, StagedEntry> index = storage_.readStagingIndex();
        bool matched = scope == ".";

        MyArrayList<string> workingFiles = storage_.listWorkingFiles();
        for (int i = 0; i < workingFiles.size(); i++) {
            const string& path = workingFiles.get(i);
            if (!PathUtil::isInScope(path, scope)) continue;
            matched = true;
            stageWorkingFile(path, head, index);
        }

        MyArrayList<string> tracked;
        head.forEach([&tracked](const string& path, const TrackedFile&) { tracked.add(path); });
        index.forEach([&tracked, &head](const string& path, const StagedEntry& entry) {
            if (!head.contains(path) && entry.type != ChangeType::DELETED) tracked.add(path);
        });
        for (int i = 0; i < tracked.size(); i++) {
            const string& path = tracked.get(i);
            if (!PathUtil::isInScope(path, scope) || storage_.workingFileExists(path)) continue;
            matched = true;
            stageMissingFile(path, head, index);
        }

        if (!matched) throw PathNotFoundException("Path did not match any files: " + userPath);
        storage_.writeStagingIndex(index);
    }

    string remove(const string& userPath) {
        string path = PathUtil::resolve(userPath);
        if (path == ".") throw InvalidSyntaxException("Usage: git rm <file_path>");
        AVLTree<string, TrackedFile> head = RepositoryQuery::headFiles(storage_);
        AVLTree<string, StagedEntry> index = storage_.readStagingIndex();
        const StagedEntry* staged = index.find(path);
        bool inHead = head.contains(path);
        bool stagedAlive = staged != nullptr && staged->type != ChangeType::DELETED;

        if (!inHead && !stagedAlive) {
            throw PathNotFoundException("File is not tracked: " + userPath);
        }

        if (storage_.workingFileExists(path))
        {
            storage_.deleteWorkingFile(path);
            storage_.removeEmptyWorkingDirectories();
        }
        if (inHead) {
            index.put(path, StagedEntry(ChangeType::DELETED, head.get(path).hash));
        } else {
            index.remove(path);
        }
        storage_.removeStagedFile(path);
        storage_.writeStagingIndex(index);
        return "Removed " + path;
    }

    MyArrayList<string> listFiles() const {
        AVLTree<string, TrackedFile> head = RepositoryQuery::headFiles(storage_);
        AVLTree<string, StagedEntry> index = storage_.readStagingIndex();
        AVLTree<string, string> reference = RepositoryQuery::referenceHashes(head, index);
        MyArrayList<string> paths;
        reference.forEach([&paths](const string& path, const string&) { paths.add(path); });
        return paths;
    }

    string restore(const string& userPath) {
        string path = PathUtil::resolve(userPath);
        if (path == ".") throw InvalidSyntaxException("Usage: git restore [--staged] <file_path>");
        AVLTree<string, TrackedFile> head = RepositoryQuery::headFiles(storage_);
        AVLTree<string, StagedEntry> index = storage_.readStagingIndex();
        const StagedEntry* staged = index.find(path);

        if (staged != nullptr) {
            if (staged->type == ChangeType::DELETED) {
                throw PathNotFoundException("File is staged for deletion, run 'git restore --staged' first: " + path);
            }
            storage_.writeWorkingFile(path, storage_.readStagedFile(path));
        } else if (head.contains(path)) {
            const TrackedFile& file = head.get(path);
            storage_.writeWorkingFile(path, storage_.readCommitFile(file.sourceCommitId, path));
        } else {
            throw PathNotFoundException("File is not tracked: " + userPath);
        }
        return "Restored " + path;
    }

    string unstage(const string& userPath) {
        string path = PathUtil::resolve(userPath);
        if (path == ".") throw InvalidSyntaxException("Usage: git restore --staged <file_path>");
        AVLTree<string, StagedEntry> index = storage_.readStagingIndex();
        if (!index.contains(path)) throw PathNotFoundException("File is not staged: " + userPath);
        index.remove(path);
        storage_.removeStagedFile(path);
        storage_.writeStagingIndex(index);
        return "Unstaged " + path;
    }

private:
    IRepositoryStorage& storage_;

    void stageWorkingFile(const string& path, const AVLTree<string, TrackedFile>& head,
                          AVLTree<string, StagedEntry>& index) {
        string content = storage_.readWorkingFile(path);
        string hash = Hasher::hashBlob(content);
        const TrackedFile* committed = head.find(path);
        if (committed != nullptr && committed->hash == hash) {
            index.remove(path);
            storage_.removeStagedFile(path);
            return;
        }
        ChangeType type = committed != nullptr ? ChangeType::MODIFIED : ChangeType::ADDED;
        storage_.writeStagedFile(path, content);
        index.put(path, StagedEntry(type, hash));
    }

    void stageMissingFile(const string& path, const AVLTree<string, TrackedFile>& head,
                          AVLTree<string, StagedEntry>& index) {
        storage_.removeStagedFile(path);
        const TrackedFile* committed = head.find(path);
        if (committed != nullptr) {
            index.put(path, StagedEntry(ChangeType::DELETED, committed->hash));
        } else {
            index.remove(path);
        }
    }
};