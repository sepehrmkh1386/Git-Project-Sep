#pragma once
#include <iostream>
#include <string>
#include "view/CommandDispatcher.h"
using namespace std;

class Application {
public:
    explicit Application(RepositoryFacade& facade) : dispatcher_(facade) {}

    void run(istream& in, ostream& out) {
        out << "mygit interactive shell. Type 'help' for the list of commands." << endl;
        string line;
        while (true) {
            out << "> " << flush;
            if (!getline(in, line)) break;
            if (!handleLine(line, out)) break;
        }
    }

    bool handleLine(const string& line, ostream& out) {
        try {
            MyArrayList<string> tokens = CommandParser::tokenize(line);
            if (tokens.isEmpty()) return true;
            if (tokens.size() == 1 && tokens.get(0) == "exit") return false;
            if (tokens.size() == 1 && tokens.get(0) == "help") {
                out << ConsoleView::helpText() << endl;
                return true;
            }
            string result = dispatcher_.execute(tokens);
            if (!result.empty()) out << result << endl;
        } catch (const VcsException& e) {
            out << "Error: " << e.what() << endl;
        } catch (const exception& e) {
            out << "Error: unexpected failure: " << e.what() << endl;
        } catch (...) {
            out << "Error: unexpected failure" << endl;
        }
        return true;
    }

private:
    CommandDispatcher dispatcher_;
};