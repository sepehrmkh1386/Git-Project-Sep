#pragma once
#include <exception>
#include <string>
using namespace std;

class VcsException : public exception {
public:
    explicit VcsException(const string& message) : message_(message) {}
    const char* what() const noexcept override { return message_.c_str(); }
private:
    string message_;
};

#define VCS_DEFINE_EXCEPTION(Name, DefaultMessage)                       \
    class Name : public VcsException {                                   \
    public:                                                              \
        Name() : VcsException(DefaultMessage) {}                         \
        explicit Name(const string& message) : VcsException(message) {}  \
    };

VCS_DEFINE_EXCEPTION(IndexOutOfBoundsException, "Index out of bounds")
VCS_DEFINE_EXCEPTION(EmptyContainerException, "Container is empty")
VCS_DEFINE_EXCEPTION(KeyNotFoundException, "Key not found")
VCS_DEFINE_EXCEPTION(DuplicateKeyException, "Key already exists")

VCS_DEFINE_EXCEPTION(NotInitializedException, "Repository is not initialized")
VCS_DEFINE_EXCEPTION(AlreadyInitializedException, "Repository is already initialized")
VCS_DEFINE_EXCEPTION(InvalidSyntaxException, "Invalid command syntax")
VCS_DEFINE_EXCEPTION(PathOutsideRootException, "Path is outside of the repository root")
VCS_DEFINE_EXCEPTION(PathNotFoundException, "Path not found")
VCS_DEFINE_EXCEPTION(StorageException, "Storage error")

VCS_DEFINE_EXCEPTION(InvalidEmailException, "Invalid email address")
VCS_DEFINE_EXCEPTION(NotRegisteredException, "User is not registered")
VCS_DEFINE_EXCEPTION(NothingToCommitException, "Nothing to commit")
VCS_DEFINE_EXCEPTION(NoCommitsException, "No commits yet")
VCS_DEFINE_EXCEPTION(CommitNotFoundException, "Commit not found")
VCS_DEFINE_EXCEPTION(DetachedHeadException, "Operation is not allowed in detached HEAD state")
VCS_DEFINE_EXCEPTION(DirtyWorkingTreeException, "Working tree is not clean")

VCS_DEFINE_EXCEPTION(InvalidBranchNameException, "Invalid branch name")
VCS_DEFINE_EXCEPTION(BranchExistsException, "Branch already exists")
VCS_DEFINE_EXCEPTION(BranchNotFoundException, "Branch not found")
VCS_DEFINE_EXCEPTION(SameBranchException, "Source and destination are the same branch")

VCS_DEFINE_EXCEPTION(MergeInProgressException, "A merge is in progress")
VCS_DEFINE_EXCEPTION(NoMergeInProgressException, "No merge is in progress")
VCS_DEFINE_EXCEPTION(MergeConflictException, "Merge conflict")
VCS_DEFINE_EXCEPTION(NotConflictedException, "File is not in conflict")
VCS_DEFINE_EXCEPTION(ConflictMarkersException, "Conflict markers remain in the file")
VCS_DEFINE_EXCEPTION(NotAncestorException, "Commit is not an ancestor of HEAD")
VCS_DEFINE_EXCEPTION(RevertNotAllowedException, "Revert is not allowed")

VCS_DEFINE_EXCEPTION(RemoteNotSetException, "Remote is not set")
VCS_DEFINE_EXCEPTION(InvalidRemoteException, "Invalid remote repository")
VCS_DEFINE_EXCEPTION(PushRejectedException, "Push rejected")
VCS_DEFINE_EXCEPTION(UnpushedCommitsException, "There are unpushed commits")
VCS_DEFINE_EXCEPTION(DestinationNotEmptyException, "Destination is not empty")
VCS_DEFINE_EXCEPTION(PullRequestException, "Pull request error")