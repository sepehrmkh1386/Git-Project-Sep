
#pragma once

#include <string>

#include "common/VcsException.h"
#include "datastructures/MyHashMap.h"
#include "service/RepositoryFacade.h"
#include "view/CommandParser.h"
#include "view/ConsoleView.h"

using namespace std;

class CommandDispatcher {
private:
    typedef string (CommandDispatcher::*Handler)(
        const MyArrayList<string>& args);

public:
    explicit CommandDispatcher(RepositoryFacade& facade)
        : facade_(facade) {
        handlers_.put("init", &CommandDispatcher::handleInit);
        handlers_.put("register", &CommandDispatcher::handleRegister);
        handlers_.put("add", &CommandDispatcher::handleAdd);
        handlers_.put("rm", &CommandDispatcher::handleRemove);
        handlers_.put("ls-files", &CommandDispatcher::handleListFiles);
        handlers_.put("status", &CommandDispatcher::handleStatus);
        handlers_.put("restore", &CommandDispatcher::handleRestore);
        handlers_.put("commit", &CommandDispatcher::handleCommit);
        handlers_.put("log", &CommandDispatcher::handleLog);
        handlers_.put("show", &CommandDispatcher::handleShow);
        handlers_.put("search", &CommandDispatcher::handleSearch);
        handlers_.put("branch", &CommandDispatcher::handleBranch);
        handlers_.put("checkout", &CommandDispatcher::handleCheckout);
        handlers_.put("revert", &CommandDispatcher::handleRevert);
        handlers_.put("merge", &CommandDispatcher::handleMerge);

        handlers_.put("remote", &CommandDispatcher::handleRemote);
        handlers_.put("clone", &CommandDispatcher::handleClone);
        handlers_.put("push", &CommandDispatcher::handlePush);
        handlers_.put("pull", &CommandDispatcher::handlePull);
    }

    string execute(const string& line) {
        return execute(CommandParser::tokenize(line));
    }

    string execute(const MyArrayList<string>& tokens) {
        if (tokens.isEmpty()) {
            return "";
        }

        if (tokens.get(0) != "git") {
            throw InvalidSyntaxException(
                "Unknown command: " + tokens.get(0) +
                ". Type 'help' for the list of commands");
        }

        if (tokens.size() < 2) {
            throw InvalidSyntaxException(
                "Usage: git <command>. Type 'help' for the list of commands");
        }

        const string& name = tokens.get(1);
        Handler* handler = handlers_.find(name);

        if (handler == nullptr) {
            throw InvalidSyntaxException(
                "Unknown command: git " + name +
                ". Type 'help' for the list of commands");
        }

        // init and clone can be executed outside an initialized repository.
        if (name != "init" && name != "clone" &&
            !facade_.isInitialized()) {
            throw NotInitializedException(
                "Repository is not initialized. Run 'git init' first");
        }

        MyArrayList<string> args;
        for (int i = 2; i < tokens.size(); i++) {
            args.add(tokens.get(i));
        }

        return (this->*(*handler))(args);
    }

private:
    RepositoryFacade& facade_;
    MyHashMap<string, Handler> handlers_;

    static void requireArgs(
        const MyArrayList<string>& args,
        int count,
        const string& usage) {
        if (args.size() != count) {
            throw InvalidSyntaxException("Usage: " + usage);
        }
    }

    static string joinLines(const MyArrayList<string>& lines) {
        string out;

        for (int i = 0; i < lines.size(); i++) {
            if (i > 0) {
                out += "\n";
            }

            out += lines.get(i);
        }

        return out;
    }

    string handleInit(const MyArrayList<string>& args) {
        requireArgs(args, 0, "git init");
        return facade_.init();
    }

    string handleRegister(const MyArrayList<string>& args) {
        requireArgs(args, 2, "git register <name> <email>");
        return facade_.registerUser(args.get(0), args.get(1));
    }

    string handleAdd(const MyArrayList<string>& args) {
        requireArgs(args, 1, "git add <path | .>");
        facade_.add(args.get(0));
        return "";
    }

    string handleRemove(const MyArrayList<string>& args) {
        requireArgs(args, 1, "git rm <file_path>");
        return facade_.remove(args.get(0));
    }

    string handleListFiles(const MyArrayList<string>& args) {
        requireArgs(args, 0, "git ls-files");
        return joinLines(facade_.listFiles());
    }

    string handleStatus(const MyArrayList<string>& args) {
        requireArgs(args, 0, "git status");
        return ConsoleView::formatStatus(facade_.status());
    }

    string handleRestore(const MyArrayList<string>& args) {
        if (args.size() == 2 && args.get(0) == "--staged") {
            return facade_.unstage(args.get(1));
        }

        if (args.size() == 1) {
            return facade_.restore(args.get(0));
        }

        throw InvalidSyntaxException(
            "Usage: git restore [--staged] <file_path>");
    }

    string handleCommit(const MyArrayList<string>& args) {
        if (args.size() != 2 || args.get(0) != "-m") {
            throw InvalidSyntaxException(
                "Usage: git commit -m \"<message>\"");
        }

        return facade_.commit(args.get(1));
    }

    string handleLog(const MyArrayList<string>& args) {
        requireArgs(args, 0, "git log");
        return facade_.log();
    }

    string handleShow(const MyArrayList<string>& args) {
        requireArgs(args, 1, "git show <commit_id>");
        return facade_.show(args.get(0));
    }

    string handleSearch(const MyArrayList<string>& args) {
        requireArgs(args, 1, "git search <keyword>");
        return facade_.search(args.get(0));
    }

    string handleBranch(const MyArrayList<string>& args) {
        if (args.isEmpty()) {
            return facade_.listBranches();
        }

        requireArgs(args, 1, "git branch [<branch_name>]");
        return facade_.createBranch(args.get(0));
    }

    string handleCheckout(const MyArrayList<string>& args) {
        requireArgs(args, 1, "git checkout <branch_name | commit_id>");
        return facade_.checkout(args.get(0));
    }

    string handleRevert(const MyArrayList<string>& args) {
        requireArgs(args, 1, "git revert <commit_id>");
        return facade_.revert(args.get(0));
    }

    string handleMerge(const MyArrayList<string>& args) {
        requireArgs(args, 1, "git merge <branch_name>");
        return facade_.merge(args.get(0));
    }

    string handleRemote(const MyArrayList<string>& args) {
        if (args.isEmpty()) {
            return facade_.showRemote();
        }

        requireArgs(args, 1, "git remote [<path>]");
        return facade_.setRemote(args.get(0));
    }

    string handleClone(const MyArrayList<string>& args) {
        requireArgs(args, 2, "git clone <source> <destination>");
        return facade_.clone(args.get(0), args.get(1));
    }

    string handlePush(const MyArrayList<string>& args) {
        requireArgs(args, 0, "git push");
        return facade_.push();
    }

    string handlePull(const MyArrayList<string>& args) {
        requireArgs(args, 0, "git pull");
        return facade_.pull();
    }
};
