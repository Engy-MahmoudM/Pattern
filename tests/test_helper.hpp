#pragma once
#include <iostream>
#include <string>
using namespace std;

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

inline void check(bool condition, const string& message) {
    if (condition) {
        cout << "PASS: " << message << "\n";
    } else {
        cout << "FAIL: " << message << "\n";
        failureCount() = failureCount() + 1;
    }
}

inline int testResult() {
    cout << "Failures: " << failureCount() << "\n";
    return failureCount();
}
