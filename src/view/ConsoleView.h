#pragma once
#include <string>
#include "service/StatusService.h"
using namespace std;

class ConsoleView {
public:
    static string formatStatus(const StatusReport& report) {
        string out = report.detached ? "HEAD detached at " + report.headLabel
                                     : "On branch " + report.headLabel;
        if (report.mergeInProgress) {
            out += "\nMerge in progress: " + report.mergeSource;
            appendSection(out, "Conflicts:", report.conflictedFiles);
        }
        appendSection(out, "Staged:", report.staged);
        appendSection(out, "Modified:", report.modified);
        appendSection(out, "Deleted:", report.deleted);
        appendSection(out, "Untracked:", report.untracked);
        if (!report.hasChanges() && !report.mergeInProgress) {
            out += "\nnothing to commit, working tree clean";
        }
        return out;
    }

    static string helpText() {
        return "Commands:\n"
               "  git init                           create an empty repository\n"
               "  git register <name> <email>        set the author (quote names with spaces)\n"
               "  git add <path | .>                 stage new, modified and deleted files\n"
               "  git rm <file_path>                 delete a file and stage the deletion\n"
               "  git ls-files                       list tracked files\n"
               "  git status                         show staged, modified, deleted, untracked files\n"
               "  git restore [--staged] <file_path> discard local changes or unstage a file\n"
               "  help                               show this list\n"
               "  exit                               quit the program";
    }

private:
    static void appendSection(string& out, const string& title, const MyArrayList<string>& lines) {
        if (lines.isEmpty()) return;
        out += "\n" + title;
        for (int i = 0; i < lines.size(); i++) out += "\n    " + lines.get(i);
    }
};