#pragma once
#include <string>
#include "core/IRepositoryStorage.h"
using namespace std;

class InitService {
public:
    explicit InitService(IRepositoryStorage& storage) : storage_(storage) {}

    string init() {
        storage_.initialize();
        return "Initialized empty repository in " + storage_.repositoryLocation();
    }

    string registerUser(const string& name, const string& email) {
        if (name.empty()) throw InvalidSyntaxException("Name must not be empty");
        if (!isValidEmail(email)) throw InvalidEmailException("Invalid email address: " + email);
        UserConfig config = storage_.readConfig();
        config.name = name;
        config.email = email;
        storage_.writeConfig(config);
        return "Author set to " + name + " <" + email + ">";
    }

private:
    IRepositoryStorage& storage_;

    static bool isValidEmail(const string& email) {
        size_t at = email.find('@');
        if (at == string::npos || at == 0 || at + 1 >= email.size()) return false;
        for (char c : email) {
            if (c == ' ' || c == '\t') return false;
        }
        return true;
    }
};