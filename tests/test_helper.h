#pragma once
#include <iostream>
#include <string>

// Tiny test helper: check() prints PASS or FAIL and counts failures.
// Every test program returns testResult() from main, so ctest sees 0 = success.

// The counter lives inside a function (not a global variable) so it starts at 0.
inline int& failureCount() {
    static int failures = 0;
    return failures;
}

inline void check(bool condition, const std::string& message) {
    if (condition) {
        std::cout << "PASS: " << message << "\n";
    } else {
        std::cout << "FAIL: " << message << "\n";
        failureCount() = failureCount() + 1;
    }
}

inline int testResult() {
    std::cout << "Failures: " << failureCount() << "\n";
    return failureCount();
}
