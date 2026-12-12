#pragma once
#include <memory>
#include <vector>
#include "patterns/command/command.hpp"
using namespace std;

// Invoker: runs commands and keeps the successful ones on a stack for undo.
class CommandHistory {
public:
    void run(const shared_ptr<Command>& command);
    void undoLast();
    int size() const;

private:
    vector<shared_ptr<Command>> done_;
};
