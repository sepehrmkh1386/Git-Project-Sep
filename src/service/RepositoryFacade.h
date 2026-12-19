#pragma once
#include <string>
#include "core/IRepositoryStorage.h"
#include "service/InitService.h"
#include "service/StagingService.h"
#include "service/StatusService.h"
using namespace std;

class RepositoryFacade {
public:
    explicit RepositoryFacade(IRepositoryStorage& storage)
        : storage_(storage), initService_(storage), stagingService_(storage), statusService_(storage) {}

    bool isInitialized() const { return storage_.isInitialized(); }

    string init() { return initService_.init(); }
    string registerUser(const string& name, const string& email) {
        return initService_.registerUser(name, email);
    }

    void add(const string& path) { stagingService_.add(path); }
    string remove(const string& path) { return stagingService_.remove(path); }
    MyArrayList<string> listFiles() const { return stagingService_.listFiles(); }
    string restore(const string& path) { return stagingService_.restore(path); }
    string unstage(const string& path) { return stagingService_.unstage(path); }

    StatusReport status() const { return statusService_.compute(); }

private:
    IRepositoryStorage& storage_;
    InitService initService_;
    StagingService stagingService_;
    StatusService statusService_;
};