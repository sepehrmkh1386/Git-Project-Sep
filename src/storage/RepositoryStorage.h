#pragma once
#include <string>
#include "core/IRepositoryStorage.h"
#include "storage/FieldCodec.h"
#include "storage/FileManager.h"

using namespace std;

class RepositoryStorage : public IRepositoryStorage {
public:
    explicit RepositoryStorage(const string& rootPath)
        : root_(FileManager::normalize(rootPath)) {}

    const string& rootPath() const {
        return root_;
    }

    bool isInitialized() const override {
        return FileManager::isDirectory(metaDir());
    }

    void initialize() override {
        if (isInitialized()) throw AlreadyInitializedException();

        FileManager::createDirectories(FileManager::join(metaDir(), "staging/files"));
        FileManager::createDirectories(FileManager::join(metaDir(), "commits"));
        FileManager::createDirectories(FileManager::join(metaDir(), "refs/heads"));

        writeHead(HeadRef::onBranch("main"));
        writeConfig(UserConfig());
    }

    HeadRef readHead() const override {
        requireInitialized();
        return HeadRef::parse(FileManager::readFile(metaPath("HEAD")));
    }

    void writeHead(const HeadRef& head) override {
        requireInitialized();
        FileManager::writeFile(metaPath("HEAD"), head.serialize() + "\n");
    }

    UserConfig readConfig() const override {
        requireInitialized();

        UserConfig config;
        if (!FileManager::isFile(metaPath("config"))) return config;

        MyArrayList<string> lines =
            FieldCodec::splitLines(FileManager::readFile(metaPath("config")));

        for (int i = 0; i < lines.size(); i++) {
            string key, value;
            if (!FieldCodec::splitKeyValue(lines.get(i), key, value)) continue;

            if (key == "name") config.name = FieldCodec::decode(value);
            else if (key == "email") config.email = FieldCodec::decode(value);
            else if (key == "remote") config.remotePath = FieldCodec::decode(value);
        }

        return config;
    }

    void writeConfig(const UserConfig& config) override {
        requireInitialized();

        string text =
            "name=" + FieldCodec::encode(config.name) + "\n" +
            "email=" + FieldCodec::encode(config.email) + "\n" +
            "remote=" + FieldCodec::encode(config.remotePath) + "\n";

        FileManager::writeFile(metaPath("config"), text);
    }

    bool commitExists(const string& commitId) const override {
        requireInitialized();

        if (!isValidCommitId(commitId)) return false;

        return FileManager::isFile(
            FileManager::join(commitDir(commitId), "commit")
        );
    }

    MyArrayList<string> listCommitIds() const override {
        requireInitialized();

        MyArrayList<string> ids;
        MyArrayList<string> names =
            FileManager::listDirectory(metaPath("commits"));

        for (int i = 0; i < names.size(); i++) {
            if (commitExists(names.get(i))) {
                ids.add(names.get(i));
            }
        }

        return ids;
    }

    Commit readCommit(const string& commitId) const override {
        if (!commitExists(commitId)) {
            throw CommitNotFoundException("Commit not found: " + commitId);
        }

        MyArrayList<string> lines = FieldCodec::splitLines(
            FileManager::readFile(
                FileManager::join(commitDir(commitId), "commit")
            )
        );

        string hash, parent, secondParent;
        string authorName, authorEmail, message;

        long long timestamp = 0;
        long long fileCount = -1;
        int index = 0;

        for (; index < lines.size(); index++) {
            string key, value;

            if (!FieldCodec::splitKeyValue(lines.get(index), key, value)) {
                throw corrupt(commitId);
            }

            if (key == "files") {
                fileCount = FieldCodec::toLongLong(value);
                index++;
                break;
            }

            if (key == "hash") {
                hash = FieldCodec::decode(value);
            } else if (key == "parent") {
                parent = FieldCodec::decode(value);
            } else if (key == "parent2") {
                secondParent = FieldCodec::decode(value);
            } else if (key == "authorName") {
                authorName = FieldCodec::decode(value);
            } else if (key == "authorEmail") {
                authorEmail = FieldCodec::decode(value);
            } else if (key == "timestamp") {
                timestamp = FieldCodec::toLongLong(value);
            } else if (key == "message") {
                message = FieldCodec::decode(value);
            }
        }

        if (fileCount < 0 || hash != commitId) {
            throw corrupt(commitId);
        }

        AVLTree<string, TrackedFile> files;

        for (long long i = 0; i < fileCount; i++, index++) {
            if (index >= lines.size()) {
                throw corrupt(commitId);
            }

            MyArrayList<string> parts =
                FieldCodec::split(lines.get(index), '\t');

            if (parts.size() != 3) {
                throw corrupt(commitId);
            }

            TrackedFile file(
                FieldCodec::decode(parts.get(0)),
                FieldCodec::decode(parts.get(1)),
                FieldCodec::decode(parts.get(2))
            );

            files.put(file.path, file);
        }

        return Commit(
            hash,
            parent,
            secondParent,
            authorName,
            authorEmail,
            timestamp,
            message,
            files
        );
    }

    void writeCommitMetadata(const Commit& commit) override {
        requireInitialized();

        if (!isValidCommitId(commit.hash())) {
            throw StorageException("Invalid commit id: " + commit.hash());
        }

        string text =
            "hash=" + FieldCodec::encode(commit.hash()) + "\n" +
            "parent=" + FieldCodec::encode(commit.parentHash()) + "\n";

        if (!commit.secondParentHash().empty()) {
            text +=
                "parent2=" +
                FieldCodec::encode(commit.secondParentHash()) + "\n";
        }

        text +=
            "authorName=" + FieldCodec::encode(commit.authorName()) + "\n" +
            "authorEmail=" + FieldCodec::encode(commit.authorEmail()) + "\n" +
            "timestamp=" + to_string(commit.timestamp()) + "\n" +
            "message=" + FieldCodec::encode(commit.message()) + "\n" +
            "files=" + to_string(commit.files().size()) + "\n";

        commit.files().forEach(
            [&text](const string&, const TrackedFile& file) {
                text +=
                    FieldCodec::encode(file.path) + "\t" +
                    FieldCodec::encode(file.hash) + "\t" +
                    FieldCodec::encode(file.sourceCommitId) + "\n";
            }
        );

        FileManager::writeFile(
            FileManager::join(commitDir(commit.hash()), "commit"),
            text
        );
    }

    void writeCommitFile(
        const string& commitId,
        const string& path,
        const string& content
    ) override {
        requireInitialized();
        checkRelativePath(path);

        if (!isValidCommitId(commitId)) {
            throw CommitNotFoundException("Commit not found: " + commitId);
        }

        FileManager::writeFile(commitFilePath(commitId, path), content);
    }

    string readCommitFile(
        const string& commitId,
        const string& path
    ) const override {
        requireInitialized();
        checkRelativePath(path);

        if (!isValidCommitId(commitId)) {
            throw CommitNotFoundException("Commit not found: " + commitId);
        }

        string file = commitFilePath(commitId, path);

        if (!FileManager::isFile(file)) {
            throw PathNotFoundException("File not found in commit: " + path);
        }

        return FileManager::readFile(file);
    }

    bool branchExists(const string& name) const override {
        requireInitialized();
        return isValidBranchName(name) && FileManager::isFile(branchPath(name));
    }

    MyArrayList<string> listBranches() const override {
        requireInitialized();

        MyArrayList<string> branches;
        MyArrayList<string> names =
            FileManager::listDirectory(metaPath("refs/heads"));

        for (int i = 0; i < names.size(); i++) {
            if (FileManager::isFile(branchPath(names.get(i)))) {
                branches.add(names.get(i));
            }
        }

        return branches;
    }

    BranchInfo readBranch(const string& name) const override {
        if (!branchExists(name)) {
            throw BranchNotFoundException("Branch not found: " + name);
        }

        BranchInfo info;
        MyArrayList<string> lines =
            FieldCodec::splitLines(FileManager::readFile(branchPath(name)));

        for (int i = 0; i < lines.size(); i++) {
            string key, value;

            if (!FieldCodec::splitKeyValue(lines.get(i), key, value)) {
                continue;
            }

            if (key == "tip") {
                info.tip = FieldCodec::decode(value);
            } else if (key == "parent") {
                info.parentBranch = FieldCodec::decode(value);
            } else if (key == "fork") {
                info.forkCommitId = FieldCodec::decode(value);
            }
        }

        return info;
    }

    void writeBranch(const string& name, const BranchInfo& info) override {
        requireInitialized();

        if (!isValidBranchName(name)) {
            throw InvalidBranchNameException("Invalid branch name: " + name);
        }

        string text =
            "tip=" + FieldCodec::encode(info.tip) + "\n" +
            "parent=" + FieldCodec::encode(info.parentBranch) + "\n" +
            "fork=" + FieldCodec::encode(info.forkCommitId) + "\n";

        FileManager::writeFile(branchPath(name), text);
    }

    AVLTree<string, StagedEntry> readStagingIndex() const override {
        requireInitialized();

        AVLTree<string, StagedEntry> index;
        string file = metaPath("staging/index");

        if (!FileManager::isFile(file)) return index;

        MyArrayList<string> lines =
            FieldCodec::splitLines(FileManager::readFile(file));

        for (int i = 0; i < lines.size(); i++) {
            MyArrayList<string> parts =
                FieldCodec::split(lines.get(i), '\t');

            if (parts.size() != 3) {
                throw StorageException("Staging index is corrupt");
            }

            index.put(
                FieldCodec::decode(parts.get(0)),
                StagedEntry(
                    changeTypeFromString(parts.get(1)),
                    FieldCodec::decode(parts.get(2))
                )
            );
        }

        return index;
    }

    void writeStagingIndex(
        const AVLTree<string, StagedEntry>& index
    ) override {
        requireInitialized();

        string text;

        index.forEach(
            [&text](const string& path, const StagedEntry& entry) {
                text +=
                    FieldCodec::encode(path) + "\t" +
                    changeTypeToString(entry.type) + "\t" +
                    FieldCodec::encode(entry.hash) + "\n";
            }
        );

        FileManager::writeFile(metaPath("staging/index"), text);
    }

    void writeStagedFile(
        const string& path,
        const string& content
    ) override {
        requireInitialized();
        checkRelativePath(path);

        FileManager::writeFile(metaPath("staging/files/" + path), content);
    }

    string readStagedFile(const string& path) const override {
        requireInitialized();
        checkRelativePath(path);

        string file = metaPath("staging/files/" + path);

        if (!FileManager::isFile(file)) {
            throw PathNotFoundException("File is not staged: " + path);
        }

        return FileManager::readFile(file);
    }

    void clearStaging() override {
        requireInitialized();

        FileManager::removeRecursively(metaPath("staging"));
        FileManager::createDirectories(metaPath("staging/files"));
    }

    bool hasMergeState() const override {
        requireInitialized();
        return FileManager::isFile(metaPath("MERGE_STATE"));
    }

    MergeState readMergeState() const override {
        if (!hasMergeState()) {
            throw NoMergeInProgressException();
        }

        MergeState state;
        MyArrayList<string> lines =
            FieldCodec::splitLines(FileManager::readFile(metaPath("MERGE_STATE")));

        for (int i = 0; i < lines.size(); i++) {
            string key, value;

            if (!FieldCodec::splitKeyValue(lines.get(i), key, value)) {
                continue;
            }

            if (key == "source") {
                state.sourceBranch = FieldCodec::decode(value);
            } else if (key == "base") {
                state.baseCommitId = FieldCodec::decode(value);
            } else if (key == "sourceTip") {
                state.sourceTipCommitId = FieldCodec::decode(value);
            } else if (key == "conflict") {
                state.conflictedFiles.add(FieldCodec::decode(value));
            }
        }

        return state;
    }

    void writeMergeState(const MergeState& state) override {
        requireInitialized();

        string text =
            "source=" + FieldCodec::encode(state.sourceBranch) + "\n" +
            "base=" + FieldCodec::encode(state.baseCommitId) + "\n" +
            "sourceTip=" + FieldCodec::encode(state.sourceTipCommitId) + "\n";

        for (int i = 0; i < state.conflictedFiles.size(); i++) {
            text +=
                "conflict=" +
                FieldCodec::encode(state.conflictedFiles.get(i)) + "\n";
        }

        FileManager::writeFile(metaPath("MERGE_STATE"), text);
    }

    void clearMergeState() override {
        requireInitialized();
        FileManager::removeFile(metaPath("MERGE_STATE"));
    }

    bool workingFileExists(const string& path) const override {
        return FileManager::isFile(workingPath(path));
    }

    string readWorkingFile(const string& path) const override {
        string file = workingPath(path);

        if (!FileManager::isFile(file)) {
            throw PathNotFoundException("File not found: " + path);
        }

        return FileManager::readFile(file);
    }

    void writeWorkingFile(
        const string& path,
        const string& content
    ) override {
        FileManager::writeFile(workingPath(path), content);
    }

    void deleteWorkingFile(const string& path) override {
        string file = workingPath(path);

        if (!FileManager::isFile(file)) {
            throw PathNotFoundException("File not found: " + path);
        }

        FileManager::removeFile(file);
    }

    MyArrayList<string> listWorkingFiles() const override {
        return FileManager::listFilesRecursive(root_, ".mygit");
    }

    void removeEmptyWorkingDirectories() override {
        FileManager::removeEmptyDirectories(root_, ".mygit");
    }

private:
    string root_;

    string metaDir() const {
        return FileManager::join(root_, ".mygit");
    }

    string metaPath(const string& relative) const {
        return FileManager::join(metaDir(), relative);
    }

    string commitDir(const string& commitId) const {
        return metaPath("commits/" + commitId);
    }

    string commitFilePath(
        const string& commitId,
        const string& path
    ) const {
        return FileManager::join(commitDir(commitId), "files/" + path);
    }

    string repositoryLocation() const override {
        return FileManager::absolutePath(metaDir());
    }

    void removeStagedFile(const string& path) override {
        requireInitialized();
        checkRelativePath(path);

        string file = metaPath("staging/files/" + path);

        if (FileManager::isFile(file)) {
            FileManager::removeFile(file);
        }
    }

    string branchPath(const string& name) const {
        return metaPath("refs/heads/" + name);
    }

    string workingPath(const string& relative) const {
        checkRelativePath(relative);
        return FileManager::join(root_, relative);
    }

    void requireInitialized() const {
        if (!isInitialized()) {
            throw NotInitializedException();
        }
    }

    static void checkRelativePath(const string& path) {
        if (!FileManager::isSafeRelativePath(path)) {
            throw PathOutsideRootException("Invalid path: " + path);
        }
    }

    static bool isValidCommitId(const string& id) {
        if (id.empty()) return false;

        for (char c : id) {
            bool digit = c >= '0' && c <= '9';
            bool lower = c >= 'a' && c <= 'f';

            if (!digit && !lower) return false;
        }

        return true;
    }

    static bool isValidBranchName(const string& name) {
        if (name.empty()) return false;

        for (char c : name) {
            bool letter =
                (c >= 'a' && c <= 'z') ||
                (c >= 'A' && c <= 'Z');

            bool digit = c >= '0' && c <= '9';

            if (!letter && !digit && c != '-' && c != '_') {
                return false;
            }
        }

        return true;
    }

    static StorageException corrupt(const string& commitId) {
        return StorageException("Commit data is corrupt: " + commitId);
    }
};