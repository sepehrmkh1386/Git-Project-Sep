#pragma once
#include <string>
#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
using namespace std;

class FieldCodec {
public:
    static string encode(const string& text) {
        string out;
        for (char c : text) {
            if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else if (c == '\t') out += "\\t";
            else out.push_back(c);
        }
        return out;
    }

    static string decode(const string& text) {
        string out;
        for (size_t i = 0; i < text.size(); i++) {
            if (text[i] == '\\' && i + 1 < text.size()) {
                i++;
                if (text[i] == 'n') out.push_back('\n');
                else if (text[i] == 'r') out.push_back('\r');
                else if (text[i] == 't') out.push_back('\t');
                else out.push_back(text[i]);
            } else {
                out.push_back(text[i]);
            }
        }
        return out;
    }

    static MyArrayList<string> split(const string& text, char separator) {
        MyArrayList<string> parts;
        string current;
        for (char c : text) {
            if (c == separator) {
                parts.add(current);
                current.clear();
            } else {
                current.push_back(c);
            }
        }
        parts.add(current);
        return parts;
    }

    static MyArrayList<string> splitLines(const string& text) {
        MyArrayList<string> lines = split(text, '\n');
        if (lines.size() > 0 && lines.get(lines.size() - 1).empty()) {
            lines.removeAt(lines.size() - 1);
        }
        for (int i = 0; i < lines.size(); i++) {
            string& line = lines.get(i);
            if (!line.empty() && line.back() == '\r') line.pop_back();
        }
        return lines;
    }

    static bool splitKeyValue(const string& line, string& key, string& value) {
        size_t pos = line.find('=');
        if (pos == string::npos) return false;
        key = line.substr(0, pos);
        value = line.substr(pos + 1);
        return true;
    }

    static long long toLongLong(const string& text) {
        if (text.empty()) throw StorageException("Invalid number in repository data");
        size_t i = 0;
        bool negative = false;
        if (text[0] == '-') {
            negative = true;
            i = 1;
        }
        if (i >= text.size()) throw StorageException("Invalid number in repository data");
        long long value = 0;
        for (; i < text.size(); i++) {
            if (text[i] < '0' || text[i] > '9') {
                throw StorageException("Invalid number in repository data");
            }
            value = value * 10 + (text[i] - '0');
        }
        return negative ? -value : value;
    }
};
