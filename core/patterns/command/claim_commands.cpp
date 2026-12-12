#include "patterns/command/claim_commands.hpp"
#include "models/food_post.hpp"
#include "models/users.hpp"
#include "patterns/observer/post_board.hpp"
#include "patterns/strategy/pickup_strategy.hpp"
using namespace std;

ResolveClaimsCommand::ResolveClaimsCommand(const shared_ptr<FoodPost>& post,
                                           const shared_ptr<PickupStrategy>& strategy,
                                           const shared_ptr<PostBoard>& board)
    : post_(post), strategy_(strategy), board_(board) {}

void ResolveClaimsCommand::execute() {
    post_->resolveClaims(*strategy_);
    board_->publishEvent(EventType::PostReserved, *post_);
}

void ResolveClaimsCommand::undo() {
    post_->undoResolve();
}

int ResolveClaimsCommand::winnerId() const {
    return post_->claimedBy()->id();
}

CancelClaimCommand::CancelClaimCommand(const shared_ptr<FoodPost>& post, const shared_ptr<PostBoard>& board)
    : post_(post), board_(board) {}

void CancelClaimCommand::execute() {
    previousWinner_ = post_->claimedBy();
    previousRequests_ = post_->requests();
    post_->cancelClaim();
    board_->publishEvent(EventType::ClaimCancelled, *post_);
}

void CancelClaimCommand::undo() {
    post_->undoCancel(previousWinner_, previousRequests_);
}
