
#pragma once

#include <string>

#include "service/StatusService.h"

using namespace std;

class ConsoleView {
public:
    static string formatStatus(const StatusReport& report) {
        string out = report.detached
            ? "HEAD detached at " + report.headLabel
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
               "  git init                           create a repository\n"
               "  git register <name> <email>        set the author\n"
               "  git add <path | .>                 stage file changes\n"
               "  git rm <file_path>                 remove and stage a file\n"
               "  git ls-files                       list tracked files\n"
               "  git status                         show working tree status\n"
               "  git restore <file_path>            restore a file\n"
               "  git restore --staged <file_path>   unstage a file\n"
               "  git commit -m \"<message>\"          create a commit\n"
               "  git log                            show commit history\n"
               "  git show <commit_id>               show commit details\n"
               "  git search <keyword>               search commit messages\n"
               "  git branch                         list branches\n"
               "  git branch <branch_name>           create a branch\n"
               "  git checkout <branch | commit_id>  switch branch or commit\n"
               "  git revert <commit_id>             reverse a commit\n"
               "  help                               show this list\n"
               "  exit                               quit the program";
    }

private:
    static void appendSection(
        string& out,
        const string& title,
        const MyArrayList<string>& lines) {

        if (lines.isEmpty()) {
            return;
        }

        out += "\n" + title;

        for (int i = 0; i < lines.size(); i++) {
            out += "\n    " + lines.get(i);
        }
    }
};
