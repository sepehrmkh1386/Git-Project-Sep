#pragma once
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
using namespace std;

class FileManager {
public:
    static string normalize(const string& path) {
        if (path.empty()) return ".";
        try {
            string result = toString(toPath(path).lexically_normal());
            while (result.size() > 1 && result.back() == '/') result.pop_back();
            return result.empty() ? "." : result;
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static string join(const string& base, const string& relative) {
        if (base.empty() || base == ".") return relative;
        if (base.back() == '/') return base + relative;
        return base + "/" + relative;
    }

    static bool isSafeRelativePath(const string& path) {
        if (path.empty()) return false;
        if (path[0] == '/' || path[0] == '\\') return false;
        if (path.find('\\') != string::npos) return false;
        if (path.size() >= 2 && path[1] == ':') return false;
        MyArrayList<string> segments = splitPath(path);
        for (int i = 0; i < segments.size(); i++) {
            const string& s = segments.get(i);
            if (s.empty() || s == "." || s == "..") return false;
        }
        return segments.get(0) != ".mygit";
    }

    static string absolutePath(const string& path) {
    try {
        return toString(filesystem::absolute(toPath(path)).lexically_normal());
    } catch (const filesystem::filesystem_error& e) {
        throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static bool exists(const string& path) {
        try {
            return filesystem::exists(toPath(path));
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static bool isDirectory(const string& path) {
        try {
            return filesystem::is_directory(toPath(path));
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static bool isFile(const string& path) {
        try {
            return filesystem::is_regular_file(toPath(path));
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static string readFile(const string& path) {
        ifstream in(toPath(path), ios::binary);
        if (!in) throw StorageException("Cannot open file for reading: " + path);
        string content((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
        if (in.bad()) throw StorageException("Cannot read file: " + path);
        return content;
    }

    static void writeFile(const string& path, const string& content) {
        try {
            filesystem::path target = toPath(path);
            if (target.has_parent_path()) filesystem::create_directories(target.parent_path());
            ofstream out(target, ios::binary | ios::trunc);
            if (!out) throw StorageException("Cannot open file for writing: " + path);
            out.write(content.data(), static_cast<streamsize>(content.size()));
            out.flush();
            if (!out) throw StorageException("Cannot write file: " + path);
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static void createDirectories(const string& path) {
        try {
            filesystem::create_directories(toPath(path));
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static void removeFile(const string& path) {
        try {
            filesystem::remove(toPath(path));
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static void removeRecursively(const string& path) {
        try {
            filesystem::remove_all(toPath(path));
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
    }

    static MyArrayList<string> listDirectory(const string& path) {
        MyArrayList<string> names;
        try {
            for (const auto& entry : filesystem::directory_iterator(toPath(path))) {
                names.add(toString(entry.path().filename()));
            }
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
        names.sort();
        return names;
    }

    static MyArrayList<string> listFilesRecursive(const string& root, const string& skipTopLevel) {
        MyArrayList<string> files;
        try {
            filesystem::path rootPath = toPath(root);
            filesystem::recursive_directory_iterator it(rootPath);
            filesystem::recursive_directory_iterator end;
            while (it != end) {
                string relative = toString(it->path().lexically_relative(rootPath));
                if (it->is_directory()) {
                    if (!skipTopLevel.empty() && relative == skipTopLevel) it.disable_recursion_pending();
                } else if (it->is_regular_file()) {
                    files.add(relative);
                }
                ++it;
            }
        } catch (const filesystem::filesystem_error& e) {
            throw StorageException(string("Storage error: ") + e.what());
        }
        files.sort();
        return files;
    }

    static void removeEmptyDirectories(const string& root, const string& skipTopLevel) {
        MyArrayList<string> children = listDirectory(root);
        for (int i = 0; i < children.size(); i++) {
            const string& name = children.get(i);
            if (name == skipTopLevel) continue;
            string child = join(root, name);
            if (isDirectory(child)) pruneDirectory(child);
        }
    }

private:
    static filesystem::path toPath(const string& text) { return filesystem::u8path(text); }

    static string toString(const filesystem::path& path) { return path.generic_u8string(); }

    static MyArrayList<string> splitPath(const string& path) {
        MyArrayList<string> segments;
        string current;
        for (char c : path) {
            if (c == '/') {
                segments.add(current);
                current.clear();
            } else {
                current.push_back(c);
            }
        }
        segments.add(current);
        return segments;
    }

    static bool pruneDirectory(const string& dir) {
        MyArrayList<string> children = listDirectory(dir);
        int remaining = children.size();
        for (int i = 0; i < children.size(); i++) {
            string child = join(dir, children.get(i));
            if (isDirectory(child) && pruneDirectory(child)) remaining--;
        }
        if (remaining == 0) {
            removeFile(dir);
            return true;
        }
        return false;
    }
};
