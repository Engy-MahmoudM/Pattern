#pragma once
#include <stdexcept>
#include <string>

// All errors in the core are exceptions derived from std::runtime_error,
// so callers can catch one base type and read what() for a plain message.

// Thrown when input data breaks a rule (bad type name, bad number, ...).
class ValidationError : public std::runtime_error {
public:
    explicit ValidationError(const std::string& message) : std::runtime_error(message) {}
};

// Thrown when an action is not allowed right now (for example claiming an expired post).
class InvalidActionError : public std::runtime_error {
public:
    explicit InvalidActionError(const std::string& message) : std::runtime_error(message) {}
};

// Thrown when an id does not belong to any known user or post.
class NotFoundError : public std::runtime_error {
public:
    explicit NotFoundError(const std::string& message) : std::runtime_error(message) {}
};
