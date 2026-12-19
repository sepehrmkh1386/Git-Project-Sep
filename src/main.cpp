#include <iostream>
#include "service/RepositoryFacade.h"
#include "storage/FileManager.h"
#include "storage/RepositoryStorage.h"
#include "view/Application.h"
using namespace std;

int main(int argc, char* argv[]) {
    string root = argc > 1 ? argv[1] : ".";
    try {
        if (!FileManager::isDirectory(root)) {
            cout << "Error: not a directory: " << root << endl;
            return 1;
        }
        RepositoryStorage storage(root);
        RepositoryFacade facade(storage);
        Application app(facade);
        app.run(cin, cout);
    } catch (const exception& e) {
        cout << "Fatal error: " << e.what() << endl;
        return 1;
    }
    return 0;
}