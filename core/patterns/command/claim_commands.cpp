#include "patterns/command/claim_commands.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/observer/post_board.h"
#include "patterns/strategy/pickup_strategy.h"

// The receivers of these commands are the post (its State decides if the step is legal)
// and the board (alerts). Events are raised only on execute: an undo is silent.

// ---- ResolveClaimsCommand ----

ResolveClaimsCommand::ResolveClaimsCommand(const std::shared_ptr<FoodPost>& post,
                                           const std::shared_ptr<PickupStrategy>& strategy,
                                           const std::shared_ptr<PostBoard>& board)
    : post_(post), strategy_(strategy), board_(board) {}

void ResolveClaimsCommand::execute() {
    post_->resolveClaims(*strategy_);
    board_->publishEvent(EventType::PostReserved, *post_);
}

void ResolveClaimsCommand::undo() {
    post_->undoResolve();   // back to Live with the same requests, no alert
}

int ResolveClaimsCommand::winnerId() const {
    return post_->claimedBy()->id();
}

// ---- CancelClaimCommand ----

CancelClaimCommand::CancelClaimCommand(const std::shared_ptr<FoodPost>& post, const std::shared_ptr<PostBoard>& board)
    : post_(post), board_(board) {}

void CancelClaimCommand::execute() {
    // Remember who had the post before the state clears it.
    previousWinner_ = post_->claimedBy();
    previousRequests_ = post_->requests();
    post_->cancelClaim();
    board_->publishEvent(EventType::ClaimCancelled, *post_);
}

void CancelClaimCommand::undo() {
    post_->undoCancel(previousWinner_, previousRequests_);   // refused unless the post is still Live
}
