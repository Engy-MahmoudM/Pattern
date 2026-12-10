#include "patterns/command/commands.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "patterns/facade/surplus_service.h"

void CommandHistory::run(std::shared_ptr<Command> command) {
    command->execute();
    stack_.push_back(command);
}

void CommandHistory::undoLast() {
    if (stack_.empty()) {
        throw InvalidActionError("Nothing to undo");
    }
    std::shared_ptr<Command> last = stack_.back();
    last->undo();
    stack_.pop_back();
}

bool CommandHistory::empty() const {
    return stack_.empty();
}

ResolveClaimsCommand::ResolveClaimsCommand(SurplusService& service, int postId)
    : service_(service), postId_(postId) {}

void ResolveClaimsCommand::execute() {
    winnerId_ = service_.executeResolveClaims(postId_);
}

void ResolveClaimsCommand::undo() {
    service_.undoResolveClaims(postId_);
}

int ResolveClaimsCommand::winnerId() const {
    return winnerId_;
}

CancelClaimCommand::CancelClaimCommand(SurplusService& service, int postId)
    : service_(service), postId_(postId) {}

void CancelClaimCommand::execute() {
    std::shared_ptr<FoodPost> post = service_.findPost(postId_);
    previousWinner_ = post->claimedBy;
    previousRequests_ = post->requests;
    service_.executeCancelClaim(postId_);
}

void CancelClaimCommand::undo() {
    service_.undoCancelClaim(postId_, previousWinner_, previousRequests_);
}
