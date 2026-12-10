#pragma once

#include <memory>
#include <vector>

// Command (abstract): encapsulates an action with execute() and undo().
class Command {
public:
    virtual ~Command() {}

    virtual void execute() = 0;
    virtual void undo() = 0;
};

// Invoker: executes commands and stores them on a stack for undoLast().
class CommandHistory {
public:
    void run(std::shared_ptr<Command> command);
    void undoLast();
    bool empty() const;

private:
    std::vector<std::shared_ptr<Command>> stack_;
};
