#pragma once

#include <string>
#include "common/VcsException.h"
#include "service/RepositoryContext.h"

using namespace std;

class LcaFinder {
public:
    static const Commit* find(const RepositoryContext& context,
                              const string& firstId,
                              const string& secondId) {
        if (firstId.empty() || secondId.empty()) {
            return nullptr;
        }

        string current = firstId;

        while (!current.empty()) {
            const Commit* candidate = context.findCommit(current);

            if (candidate == nullptr) {
                throw StorageException("Commit is missing: " + current);
            }

            string other = secondId;

            while (!other.empty()) {
                if (current == other) {
                    return candidate;
                }

                const Commit* next = context.findCommit(other);

                if (next == nullptr) {
                    throw StorageException("Commit is missing: " + other);
                }

                other = next->parentHash();
            }

            current = candidate->parentHash();
        }

        return nullptr;
    }
};