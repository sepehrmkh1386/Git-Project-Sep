#pragma once
#include <string>
#include "datastructures/MyHashMap.h"
#include "datastructures/MyPriorityQueue.h"
#include "service/RepositoryContext.h"
#include "service/RepositoryQuery.h"
#include "service/TimeUtil.h"
using namespace std;

struct SearchHit {
    int score;
    long long timestamp;
    int depth;
    string id;
    string message;
};

struct SearchHitLess {
    bool operator()(const SearchHit& a, const SearchHit& b) const {
        if (a.score != b.score) return a.score < b.score;
        if (a.timestamp != b.timestamp) return a.timestamp < b.timestamp;
        if (a.depth != b.depth) return a.depth < b.depth;
        return a.id > b.id;
    }
};

class HistoryService {
public:
    HistoryService(IRepositoryStorage& storage, RepositoryContext& context)
        : storage_(storage), context_(context) {}

    string log() const {
        HeadRef head = storage_.readHead();
        string out;
        if (head.isDetached()) {
            string current = head.value();
            while (!current.empty()) {
                const Commit& commit = requireCommit(current);
                appendEntry(out, commit);
                current = commit.parentHash();
            }
            return out.empty() ? "No commits yet" : out;
        }

        if (context_.tipOf(head.value()).empty()) return "No commits yet";

        BranchNode* node = context_.tree().find(head.value());
        if (node == nullptr) throw BranchNotFoundException("Branch not found: " + head.value());

        for (MyLinkedList<string>::Node* it = node->commits.tail(); it != nullptr; it = it->prev) {
            appendEntry(out, requireCommit(it->value));
        }

        string fork = node->forkCommitId;
        BranchNode* ancestor = node->parent;
        while (ancestor != nullptr && !fork.empty()) {
            MyLinkedList<string>::Node* found = ancestor->commits.head();
            while (found != nullptr && found->value != fork) found = found->next;
            if (found != nullptr) {
                for (MyLinkedList<string>::Node* it = found; it != nullptr; it = it->prev) {
                    appendEntry(out, requireCommit(it->value));
                }
                fork = ancestor->forkCommitId;
            }
            ancestor = ancestor->parent;
        }
        return out;
    }

    string show(const string& idText) const {
        const Commit* found = context_.findByPrefix(idText);
        if (found == nullptr) throw CommitNotFoundException("Commit not found: " + idText);
        const Commit& commit = *found;

        string out = "commit " + commit.hash() + "\n";
        out += "Author: " + commit.authorName() + " <" + commit.authorEmail() + ">\n";
        out += "Date:   " + TimeUtil::format(commit.timestamp()) + "\n";
        out += "Parent: " + (commit.isRoot() ? string("none") : RepositoryQuery::shortId(commit.parentHash())) + "\n\n";
        out += "    " + indent(commit.message()) + "\n\n";

        const Commit* parent = commit.isRoot() ? nullptr : context_.findCommit(commit.parentHash());
        string changes;
        commit.files().forEach([&](const string& path, const TrackedFile& file) {
            if (file.sourceCommitId != commit.hash()) return;
            const TrackedFile* before = parent == nullptr ? nullptr : parent->files().find(path);
            if (before == nullptr) changes += "\n  added: " + path;
            else if (before->hash != file.hash) changes += "\n  modified: " + path;
        });
        if (parent != nullptr) {
            parent->files().forEach([&](const string& path, const TrackedFile&) {
                if (!commit.files().contains(path)) changes += "\n  deleted: " + path;
            });
        }
        out += "Changes:";
        out += changes.empty() ? "\n  (no file changes)" : changes;
        return out;
    }

    string search(const string& keyword) const {
        if (keyword.empty()) throw InvalidSyntaxException("Search keyword must not be empty");
        string needle = toUpper(keyword);

        MyHashMap<string, int> depthCache;
        MyPriorityQueue<SearchHit, SearchHitLess> heap;
        context_.commits().forEach([&](const string& id, const Commit& commit) {
            int score = countOccurrences(toUpper(commit.message()), needle);
            if (score == 0) return;
            SearchHit hit;
            hit.score = score;
            hit.timestamp = commit.timestamp();
            hit.depth = depthOf(id, depthCache);
            hit.id = id;
            hit.message = commit.message();
            heap.push(hit);
        });

        if (heap.isEmpty()) return "No matching commits";
        string out;
        while (!heap.isEmpty()) {
            SearchHit hit = heap.pop();
            if (!out.empty()) out += "\n";
            out += RepositoryQuery::shortId(hit.id) + "  " + to_string(hit.score) +
                   (hit.score == 1 ? " match  " : " matches  ") + hit.message;
        }
        return out;
    }

private:
    IRepositoryStorage& storage_;
    RepositoryContext& context_;

    const Commit& requireCommit(const string& id) const {
        const Commit* commit = context_.findCommit(id);
        if (commit == nullptr) throw StorageException("Commit is missing: " + id);
        return *commit;
    }

    static string indent(const string& text) {
        string out;
        for (char c : text) {
            out.push_back(c);
            if (c == '\n') out += "    ";
        }
        return out;
    }

    static void appendEntry(string& out, const Commit& commit) {
        if (!out.empty()) out += "\n\n";
        out += "commit " + RepositoryQuery::shortId(commit.hash()) + "  " + commit.authorName() +
               " <" + commit.authorEmail() + ">  " + TimeUtil::format(commit.timestamp()) +
               "\n    " + indent(commit.message());
    }

    static string toUpper(const string& text) {
        string out = text;
        for (char& c : out) {
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
        }
        return out;
    }

    static int countOccurrences(const string& text, const string& needle) {
        int count = 0;
        size_t pos = 0;
        while ((pos = text.find(needle, pos)) != string::npos) {
            count++;
            pos += needle.size();
        }
        return count;
    }

    int depthOf(const string& id, MyHashMap<string, int>& cache) const {
        MyArrayList<string> chain;
        string current = id;
        int base = 0;
        while (!current.empty()) {
            const int* known = cache.find(current);
            if (known != nullptr) {
                base = *known;
                break;
            }
            chain.add(current);
            const Commit* commit = context_.findCommit(current);
            if (commit == nullptr) break;
            current = commit->parentHash();
        }
        for (int i = chain.size() - 1; i >= 0; i--) {
            base++;
            cache.put(chain.get(i), base);
        }
        return cache.get(id);
    }
};