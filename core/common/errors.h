#pragma once
#include <stdexcept>
#include <string>
using namespace std;

// Thrown when input data breaks a rule (bad type name, bad number, ...).
class ValidationError : public runtime_error {
public:
    explicit ValidationError(const string& message) : runtime_error(message) {}
};

// Thrown when an action is not allowed right now (for example claiming an expired post).
class InvalidActionError : public runtime_error {
public:
    explicit InvalidActionError(const string& message) : runtime_error(message) {}
};

// Thrown when an id does not belong to any known user or post.
class NotFoundError : public runtime_error {
public:
    explicit NotFoundError(const string& message) : runtime_error(message) {}
};
