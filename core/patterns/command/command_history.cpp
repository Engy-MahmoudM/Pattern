#include "patterns/command/command_history.hpp"
#include "common/errors.hpp"
using namespace std;

void CommandHistory::run(const shared_ptr<Command>& command) {
    command->execute();
    done_.push_back(command);
}

void CommandHistory::undoLast() {
    if (done_.empty()) {
        throw InvalidActionError("Nothing to undo");
    }
    shared_ptr<Command> last = done_.back();
    done_.pop_back();
    last->undo();
}

int CommandHistory::size() const {
    return static_cast<int>(done_.size());
}
