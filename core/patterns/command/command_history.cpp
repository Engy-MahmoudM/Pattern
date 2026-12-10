#include "patterns/command/command_history.h"
#include "common/errors.h"

void CommandHistory::run(const std::shared_ptr<Command>& command) {
    command->execute();          // if this throws, nothing is pushed
    done_.push_back(command);
}

void CommandHistory::undoLast() {
    if (done_.empty()) {
        throw InvalidActionError("Nothing to undo");
    }
    std::shared_ptr<Command> last = done_.back();
    // Removed before undo(): if the undo is refused (for example the post was picked up),
    // it can never become possible again, so keeping it would block every older undo.
    done_.pop_back();
    last->undo();
}

int CommandHistory::size() const {
    return static_cast<int>(done_.size());
}
