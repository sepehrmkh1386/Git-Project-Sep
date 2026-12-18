#pragma once
#include <string>
using namespace std;

struct UserConfig {
    string name;
    string email;
    string remotePath;

    bool isRegistered() const { return !name.empty() && !email.empty(); }
    bool hasRemote() const { return !remotePath.empty(); }
};
