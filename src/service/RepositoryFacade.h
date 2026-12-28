
#pragma once

#include <string>

#include "core/IRepositoryStorage.h"
#include "service/BranchService.h"
#include "service/CommitService.h"
#include "service/HistoryService.h"
#include "service/InitService.h"
#include "service/MergeService.h"
#include "service/RemoteService.h"
#include "service/RepositoryContext.h"
#include "service/RevertService.h"
#include "service/StagingService.h"
#include "service/StatusService.h"

using namespace std;

class RepositoryFacade {
public:
    explicit RepositoryFacade(IRepositoryStorage& storage)
        : storage_(storage),
          context_(storage),
          initService_(storage),
          stagingService_(storage),
          statusService_(storage),
          commitService_(storage, context_),
          historyService_(storage, context_),
          branchService_(storage, context_),
          revertService_(storage, context_, commitService_),
          mergeService_(storage, context_),
          remoteService_(storage, context_) {
        if (storage_.isInitialized()) {
            context_.load();
        }
    }

    bool isInitialized() const {
        return storage_.isInitialized();
    }

    string init() {
        string result = initService_.init();
        context_.load();
        return result;
    }

    string registerUser(const string& name, const string& email) {
        return initService_.registerUser(name, email);
    }

    void add(const string& path) {
        stagingService_.add(path);
    }

    string remove(const string& path) {
        return stagingService_.remove(path);
    }

    MyArrayList<string> listFiles() const {
        return stagingService_.listFiles();
    }

    string restore(const string& path) {
        return stagingService_.restore(path);
    }

    string unstage(const string& path) {
        return stagingService_.unstage(path);
    }

    StatusReport status() const {
        return statusService_.compute();
    }

    string commit(const string& message) {
        return commitService_.commit(message);
    }

    string log() const {
        return historyService_.log();
    }

    string show(const string& id) const {
        return historyService_.show(id);
    }

    string search(const string& keyword) const {
        return historyService_.search(keyword);
    }

    string listBranches() const {
        return branchService_.list();
    }

    string createBranch(const string& name) {
        return branchService_.create(name);
    }

    string checkout(const string& target) {
        return branchService_.checkout(target);
    }

    string revert(const string& commitId) {
        return revertService_.revert(commitId);
    }

    string merge(const string& branchName) {
        return mergeService_.merge(branchName);
    }

    string setRemote(const string& path) {
        return remoteService_.setRemote(path);
    }

    string showRemote() const {
        return remoteService_.showRemote();
    }

    string clone(const string& source, const string& destination) {
        return remoteService_.clone(source, destination);
    }

    string push() {
        return remoteService_.push();
    }

    string pull() {
        return remoteService_.pull();
    }

private:
    IRepositoryStorage& storage_;
    RepositoryContext context_;

    InitService initService_;
    StagingService stagingService_;
    StatusService statusService_;
    CommitService commitService_;
    HistoryService historyService_;
    BranchService branchService_;
    RevertService revertService_;
    MergeService mergeService_;
    RemoteService remoteService_;
};
