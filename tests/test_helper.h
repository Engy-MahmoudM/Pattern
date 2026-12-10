#pragma once

#include <iostream>
#include <string>

// Test helper: prints PASS/FAIL and counts failures without global state.
class TestRunner {
public:
    void check(bool condition, const std::string& message) {
        if (condition) {
            std::cout << "PASS: " << message << "\n";
        } else {
            std::cout << "FAIL: " << message << "\n";
            failures_ = failures_ + 1;
        }
    }

    int failures() const {
        return failures_;
    }

private:
    int failures_ = 0;
};

