#include "patterns/state/states.hpp"
#include <memory>
#include <vector>
#include "common/errors.hpp"
#include "models/food_post.hpp"
#include "models/users.hpp"
#include "patterns/strategy/pickup_strategy.hpp"
using namespace std;

void PostState::publish(FoodPost&) { refuse("publish"); }
void PostState::requestClaim(FoodPost&, const ClaimRequest&) { refuse("claim"); }
void PostState::resolveClaims(FoodPost&, const PickupStrategy&) { refuse("resolve claims"); }
void PostState::cancelClaim(FoodPost&) { refuse("cancel claim"); }
void PostState::confirmPickup(FoodPost&) { refuse("confirm pickup"); }
void PostState::expire(FoodPost&) { refuse("expire"); }
void PostState::undoResolve(FoodPost&) { refuse("undo resolve"); }
void PostState::undoCancel(FoodPost&, const shared_ptr<Receiver>&, const vector<ClaimRequest>&) {
    refuse("undo cancel");
}
bool PostState::isOpen() const { return false; }
bool PostState::acceptsClaims() const { return false; }

void PostState::refuse(const string& action) const {
    throw InvalidActionError("Cannot " + action + ": post is " + name());
}

void DraftState::publish(FoodPost& post) {
    post.setState(make_shared<LiveState>());
    post.addHistory("Published");
}
string DraftState::name() const { return "Draft"; }

void LiveState::requestClaim(FoodPost& post, const ClaimRequest& request) {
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
    shared_ptr<Receiver> winner = post.requests()[static_cast<size_t>(index)].receiver;
    post.setClaimedBy(winner);
    post.setState(make_shared<ReservedState>());
    post.addHistory("Reserved for " + winner->name() + " (rule " + strategy.name() + ")");
}

void LiveState::expire(FoodPost& post) {
    post.setState(make_shared<ExpiredState>());
    post.addHistory("Expired");
}
void LiveState::undoCancel(FoodPost& post, const shared_ptr<Receiver>& winner,
                           const vector<ClaimRequest>& requests) {
    post.setRequests(requests);
    post.setClaimedBy(winner);
    post.setState(make_shared<ReservedState>());
    post.addHistory("Undo: cancel reversed, reserved for " + winner->name() + " again");
}

bool LiveState::isOpen() const { return true; }
bool LiveState::acceptsClaims() const { return true; }
string LiveState::name() const { return "Live"; }

void ReservedState::cancelClaim(FoodPost& post) {
    string winnerName = post.claimedBy()->name();
    post.setClaimedBy(nullptr);
    post.setRequests(vector<ClaimRequest>());
    post.setState(make_shared<LiveState>());
    post.addHistory("Claim cancelled by " + winnerName + "; post is Live again");
}

void ReservedState::confirmPickup(FoodPost& post) {
    post.setState(make_shared<PickedUpState>());
    post.addHistory("Picked up by " + post.claimedBy()->name());
}

void ReservedState::expire(FoodPost& post) {
    post.setState(make_shared<ExpiredState>());
    post.addHistory("Expired while reserved for " + post.claimedBy()->name());
}
void ReservedState::undoResolve(FoodPost& post) {
    string winnerName = post.claimedBy()->name();
    post.setClaimedBy(nullptr);
    post.setState(make_shared<LiveState>());
    post.addHistory("Undo: reservation for " + winnerName + " removed; post is Live again");
}

bool ReservedState::isOpen() const { return true; }
string ReservedState::name() const { return "Reserved"; }

string PickedUpState::name() const { return "PickedUp"; }
string ExpiredState::name() const { return "Expired"; }
