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

class IndexOutOfBoundsException : public VcsException {
public:
    IndexOutOfBoundsException() : VcsException("Index out of bounds") {}
};

class EmptyContainerException : public VcsException {
public:
    EmptyContainerException() : VcsException("Container is empty") {}
};

class KeyNotFoundException : public VcsException {
public:
    KeyNotFoundException() : VcsException("Key not found") {}
};

class DuplicateKeyException : public VcsException {
public:
    DuplicateKeyException() : VcsException("Key already exists") {}
};