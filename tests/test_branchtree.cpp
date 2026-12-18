#include "TestHelper.h"
#include "datastructures/BranchTree.h"
using namespace std;

void testEmpty() {
    BranchTree tree;
    CHECK(tree.isEmpty() && tree.size() == 0 && tree.root() == nullptr);
    CHECK(tree.find("main") == nullptr);
    CHECK_THROWS(tree.addBranch("a", "main", "c1"), KeyNotFoundException);
    CHECK_THROWS(tree.addCommit("main", "c1"), KeyNotFoundException);
    CHECK(tree.names().size() == 0);
}

void testStructure() {
    BranchTree tree;
    tree.createRoot("main");
    CHECK_THROWS(tree.createRoot("other"), DuplicateKeyException);
    tree.addBranch("dev", "main", "c1");
    tree.addBranch("feature", "dev", "c3");
    tree.addBranch("hotfix", "main", "c2");
    CHECK(tree.size() == 4);
    CHECK_THROWS(tree.addBranch("dev", "main", "c9"), DuplicateKeyException);
    CHECK_THROWS(tree.addBranch("x", "nope", "c9"), KeyNotFoundException);
    CHECK(tree.contains("feature") && !tree.contains("x"));
    BranchNode* feature = tree.find("feature");
    CHECK(feature != nullptr && feature->parent == tree.find("dev"));
    CHECK(feature->forkCommitId == "c3");
    CHECK(tree.root()->children.size() == 2);
    MyArrayList<string> names = tree.names();
    CHECK(names.size() == 4);
    CHECK(names[0] == "main" && names[1] == "dev" && names[2] == "feature" && names[3] == "hotfix");
}

void testCommitsAndPath() {
    BranchTree tree;
    tree.createRoot("main");
    tree.addBranch("dev", "main", "c1");
    tree.addCommit("main", "c1");
    tree.addCommit("main", "c2");
    tree.addCommit("dev", "c3");
    CHECK(tree.find("main")->commits.size() == 2);
    CHECK(tree.find("main")->commits.getLast() == "c2");
    CHECK(tree.find("dev")->commits.getFirst() == "c3");
    MyArrayList<BranchNode*> path = tree.pathToRoot("dev");
    CHECK(path.size() == 2 && path[0]->name == "dev" && path[1]->name == "main");
    CHECK(tree.pathToRoot("main").size() == 1);
    CHECK_THROWS(tree.pathToRoot("x"), KeyNotFoundException);
}

void testManyAndClear() {
    BranchTree tree;
    tree.createRoot("main");
    string previous = "main";
    for (int i = 0; i < 300; i++) {
        string name = "b" + to_string(i);
        tree.addBranch(name, previous, "c" + to_string(i));
        previous = name;
    }
    CHECK(tree.size() == 301);
    CHECK(tree.pathToRoot("b299").size() == 301);
    int visited = 0;
    tree.forEach([&visited](const BranchNode&) { visited++; });
    CHECK(visited == 301);
    tree.clear();
    CHECK(tree.isEmpty() && tree.size() == 0);
    tree.createRoot("main");
    CHECK(tree.size() == 1);
}

int main() {
    testEmpty();
    testStructure();
    testCommitsAndPath();
    testManyAndClear();
    return TEST_SUMMARY();
}
