#pragma once

// Command (abstract): one user action as an object, so it can be stored and undone later.
class Command {
public:
    virtual ~Command() {}
    virtual void execute() = 0;
    // Reverses execute(). Throws InvalidActionError when the post has moved on too far.
    virtual void undo() = 0;
};
