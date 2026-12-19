#pragma once
#include <string>
#include "core/BranchInfo.h"
#include "core/Commit.h"
#include "core/HeadRef.h"
#include "core/MergeState.h"
#include "core/StagedEntry.h"
#include "core/UserConfig.h"
#include "datastructures/AVLTree.h"
#include "datastructures/MyArrayList.h"
using namespace std;

class IRepositoryStorage {
public:
    virtual ~IRepositoryStorage() {}

    virtual bool isInitialized() const = 0;
    virtual void initialize() = 0;

    virtual HeadRef readHead() const = 0;
    virtual void writeHead(const HeadRef& head) = 0;

    virtual UserConfig readConfig() const = 0;
    virtual void writeConfig(const UserConfig& config) = 0;

    virtual bool commitExists(const string& commitId) const = 0;
    virtual MyArrayList<string> listCommitIds() const = 0;
    virtual Commit readCommit(const string& commitId) const = 0;
    virtual void writeCommitMetadata(const Commit& commit) = 0;
    virtual void writeCommitFile(const string& commitId, const string& path, const string& content) = 0;
    virtual string readCommitFile(const string& commitId, const string& path) const = 0;

    virtual bool branchExists(const string& name) const = 0;
    virtual MyArrayList<string> listBranches() const = 0;
    virtual BranchInfo readBranch(const string& name) const = 0;
    virtual void writeBranch(const string& name, const BranchInfo& info) = 0;

    virtual AVLTree<string, StagedEntry> readStagingIndex() const = 0;
    virtual void writeStagingIndex(const AVLTree<string, StagedEntry>& index) = 0;
    virtual void writeStagedFile(const string& path, const string& content) = 0;
    virtual string readStagedFile(const string& path) const = 0;
    virtual void clearStaging() = 0;

    virtual bool hasMergeState() const = 0;
    virtual MergeState readMergeState() const = 0;
    virtual void writeMergeState(const MergeState& state) = 0;
    virtual void clearMergeState() = 0;

    virtual bool workingFileExists(const string& path) const = 0;
    virtual string readWorkingFile(const string& path) const = 0;
    virtual void writeWorkingFile(const string& path, const string& content) = 0;
    virtual void deleteWorkingFile(const string& path) = 0;
    virtual MyArrayList<string> listWorkingFiles() const = 0;
    virtual void removeEmptyWorkingDirectories() = 0;

    virtual string repositoryLocation() const = 0;
    virtual void removeStagedFile(const string& path) = 0;
};
