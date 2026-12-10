#pragma once

#include <stdexcept>
#include <string>

// Exception: thrown when input data or a post type is invalid.
class ValidationError : public std::runtime_error {
public:
    explicit ValidationError(const std::string& message)
        : std::runtime_error(message) {}
};

// Exception: thrown when an action is illegal for the current state or arguments.
class InvalidActionError : public std::runtime_error {
public:
    explicit InvalidActionError(const std::string& message)
        : std::runtime_error(message) {}
};

// Exception: thrown when a requested user or post ID does not exist.
class NotFoundError : public std::runtime_error {
public:
    explicit NotFoundError(const std::string& message)
        : std::runtime_error(message) {}
};

