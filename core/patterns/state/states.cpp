#include "patterns/state/states.h"
#include <memory>
#include <vector>
#include "common/errors.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/strategy/pickup_strategy.h"

// Rule for every method below: after post.setState(...) this state object may
// already be replaced, so we only use `post` from then on, never members of `this`.

// ---- PostState: default behaviour is "not allowed in this state" ----
void PostState::publish(FoodPost&) { refuse("publish"); }
void PostState::requestClaim(FoodPost&, const ClaimRequest&) { refuse("claim"); }
void PostState::resolveClaims(FoodPost&, const PickupStrategy&) { refuse("resolve claims"); }
void PostState::cancelClaim(FoodPost&) { refuse("cancel claim"); }
void PostState::confirmPickup(FoodPost&) { refuse("confirm pickup"); }
void PostState::expire(FoodPost&) { refuse("expire"); }
void PostState::undoResolve(FoodPost&) { refuse("undo resolve"); }
void PostState::undoCancel(FoodPost&, const std::shared_ptr<Receiver>&, const std::vector<ClaimRequest>&) {
    refuse("undo cancel");
}
bool PostState::isOpen() const { return false; }
bool PostState::acceptsClaims() const { return false; }

void PostState::refuse(const std::string& action) const {
    throw InvalidActionError("Cannot " + action + ": post is " + name());
}

// ---- Draft ----
void DraftState::publish(FoodPost& post) {
    post.setState(std::make_shared<LiveState>());
    post.addHistory("Published");
}
std::string DraftState::name() const { return "Draft"; }

// ---- Live ----
void LiveState::requestClaim(FoodPost& post, const ClaimRequest& request) {
    // One request per receiver, otherwise first-come could be gamed by clicking twice.
    for (const ClaimRequest& existing : post.requests()) {
        if (existing.receiver->id() == request.receiver->id()) {
            throw InvalidActionError(request.receiver->name() + " already requested this post");
        }
    }
    post.addRequest(request);
    post.addHistory("Claim requested by " + request.receiver->name());
}

void LiveState::resolveClaims(FoodPost& post, const PickupStrategy& strategy) {
    int index = strategy.choose(post.requests(), post);
    if (index < 0) {
        throw InvalidActionError("Cannot resolve claims: no claim requests");
    }
    std::shared_ptr<Receiver> winner = post.requests()[static_cast<std::size_t>(index)].receiver;
    post.setClaimedBy(winner);
    post.setState(std::make_shared<ReservedState>());
    post.addHistory("Reserved for " + winner->name() + " (rule " + strategy.name() + ")");
}

void LiveState::expire(FoodPost& post) {
    post.setState(std::make_shared<ExpiredState>());
    post.addHistory("Expired");
}
// Undo of a cancel: only while the post is still Live, i.e. nobody new has won it.
void LiveState::undoCancel(FoodPost& post, const std::shared_ptr<Receiver>& winner,
                           const std::vector<ClaimRequest>& requests) {
    post.setRequests(requests);
    post.setClaimedBy(winner);
    post.setState(std::make_shared<ReservedState>());
    post.addHistory("Undo: cancel reversed, reserved for " + winner->name() + " again");
}

bool LiveState::isOpen() const { return true; }
bool LiveState::acceptsClaims() const { return true; }
std::string LiveState::name() const { return "Live"; }

// ---- Reserved ----
void ReservedState::cancelClaim(FoodPost& post) {
    std::string winnerName = post.claimedBy()->name();
    post.setClaimedBy(nullptr);
    post.setRequests(std::vector<ClaimRequest>());
    post.setState(std::make_shared<LiveState>());
    post.addHistory("Claim cancelled by " + winnerName + "; post is Live again");
}

void ReservedState::confirmPickup(FoodPost& post) {
    post.setState(std::make_shared<PickedUpState>());
    post.addHistory("Picked up by " + post.claimedBy()->name());
}

void ReservedState::expire(FoodPost& post) {
    post.setState(std::make_shared<ExpiredState>());
    post.addHistory("Expired while reserved for " + post.claimedBy()->name());
}
// Undo of a resolve: the requests were kept, so the post can simply be resolved again later.
void ReservedState::undoResolve(FoodPost& post) {
    std::string winnerName = post.claimedBy()->name();
    post.setClaimedBy(nullptr);
    post.setState(std::make_shared<LiveState>());
    post.addHistory("Undo: reservation for " + winnerName + " removed; post is Live again");
}

bool ReservedState::isOpen() const { return true; }
std::string ReservedState::name() const { return "Reserved"; }

// ---- Final states ----
std::string PickedUpState::name() const { return "PickedUp"; }
std::string ExpiredState::name() const { return "Expired"; }
