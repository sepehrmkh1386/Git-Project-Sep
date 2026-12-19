#pragma once
#include <string>
#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
using namespace std;

class PathUtil {
public:
    static string resolve(const string& userPath) {
        if (userPath.empty()) throw InvalidSyntaxException("Path must not be empty");
        string path = userPath;
        for (char& c : path) {
            if (c == '\\') c = '/';
        }
        if (path[0] == '/' || (path.size() >= 2 && path[1] == ':')) {
            throw PathOutsideRootException("Path must be relative to the repository root: " + userPath);
        }

        MyArrayList<string> kept;
        string segment;
        for (size_t i = 0; i <= path.size(); i++) {
            if (i == path.size() || path[i] == '/') {
                if (segment == "..") {
                    if (kept.isEmpty()) {
                        throw PathOutsideRootException("Path is outside of the repository: " + userPath);
                    }
                    kept.removeAt(kept.size() - 1);
                } else if (!segment.empty() && segment != ".") {
                    kept.add(segment);
                }
                segment.clear();
            } else {
                segment.push_back(path[i]);
            }
        }

        if (kept.isEmpty()) return ".";
        if (kept.get(0) == ".mygit") {
            throw PathOutsideRootException("Path is reserved for repository data: " + userPath);
        }
        string result = kept.get(0);
        for (int i = 1; i < kept.size(); i++) result += "/" + kept.get(i);
        return result;
    }

    static bool isInScope(const string& path, const string& scope) {
        if (scope == ".") return true;
        if (path == scope) return true;
        return path.size() > scope.size() && path.compare(0, scope.size(), scope) == 0 &&
               path[scope.size()] == '/';
    }
};