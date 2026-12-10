#pragma once
#include <memory>
#include <vector>
#include "patterns/command/command.h"

// Invoker: runs commands and keeps the successful ones on a stack for undo.
class CommandHistory {
public:
    // Runs the command; it is remembered only if execute() did not throw.
    void run(const std::shared_ptr<Command>& command);
    // Undoes the newest command. Throws InvalidActionError if there is nothing to undo
    // or if that command can no longer be undone.
    void undoLast();
    int size() const;

private:
    std::vector<std::shared_ptr<Command>> done_;   // used as a stack: newest at the back
};
