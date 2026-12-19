#pragma once
#include <string>
#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
using namespace std;

class CommandParser {
public:
    static MyArrayList<string> tokenize(const string& line) {
        MyArrayList<string> tokens;
        string current;
        bool inQuotes = false;
        bool hasToken = false;
        for (char c : line) {
            if (c == '"') {
                inQuotes = !inQuotes;
                hasToken = true;
            } else if (!inQuotes && (c == ' ' || c == '\t' || c == '\r' || c == '\n')) {
                if (hasToken) {
                    tokens.add(current);
                    current.clear();
                    hasToken = false;
                }
            } else {
                current.push_back(c);
                hasToken = true;
            }
        }
        if (inQuotes) throw InvalidSyntaxException("Unterminated quote in command");
        if (hasToken) tokens.add(current);
        return tokens;
    }
};