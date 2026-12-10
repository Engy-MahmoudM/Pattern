#include "patterns/state/states.h"
#include "common/errors.h"
#include "models/claim_request.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/strategy/pickup_strategy.h"

void PostState::publish(FoodPost&) {
    throw InvalidActionError("Cannot publish: post is " + name());
}

void PostState::requestClaim(FoodPost&, std::shared_ptr<Receiver>, int) {
    throw InvalidActionError("Cannot claim: post is " + name());
}

int PostState::resolveClaims(FoodPost&, const PickupStrategy&) {
    throw InvalidActionError("Cannot resolve claims: post is " + name());
}

void PostState::cancelClaim(FoodPost&) {
    throw InvalidActionError("Cannot cancel claim: post is " + name());
}

void PostState::confirmPickup(FoodPost&) {
    throw InvalidActionError("Cannot confirm pickup: post is " + name());
}

void PostState::expire(FoodPost&) {
    throw InvalidActionError("Cannot expire: post is " + name());
}

void PostState::revertToLive(FoodPost&) {
    throw InvalidActionError("Cannot undo resolve: post is " + name());
}

void PostState::restoreReserved(FoodPost&,
                                std::shared_ptr<Receiver>,
                                const std::vector<ClaimRequest>&) {
    throw InvalidActionError("Cannot undo cancel: post is " + name());
}

std::shared_ptr<PostState> createInitialState() {
    return std::make_shared<DraftState>();
}

std::string DraftState::name() const {
    return "Draft";
}

void DraftState::publish(FoodPost& post) {
    post.setState(std::make_shared<LiveState>());
    post.addHistory("Published");
}

std::string LiveState::name() const {
    return "Live";
}

void LiveState::requestClaim(FoodPost& post,
                             std::shared_ptr<Receiver> receiver,
                             int now) {
    if (!receiver) {
        throw InvalidActionError("Cannot claim: receiver not found");
    }
    for (std::size_t i = 0; i < post.requests.size(); ++i) {
        if (post.requests[i].receiver && post.requests[i].receiver->id == receiver->id) {
            throw InvalidActionError("Receiver already requested this post");
        }
    }
    ClaimRequest req;
    req.receiver = receiver;
    req.requestedAt = now;
    post.requests.push_back(req);
    post.addHistory("Claim requested by " + receiver->name);
}

int LiveState::resolveClaims(FoodPost& post, const PickupStrategy& strategy) {
    int winnerIndex = strategy.choose(post.requests, post);
    if (winnerIndex < 0 || winnerIndex >= static_cast<int>(post.requests.size())) {
        throw InvalidActionError("Cannot resolve claims: no claim requests");
    }
    post.claimedBy = post.requests[winnerIndex].receiver;
    int winnerId = post.claimedBy->id;
    post.setState(std::make_shared<ReservedState>());
    post.addHistory("Reserved for " + post.claimedBy->name);
    return winnerId;
}

void LiveState::expire(FoodPost& post) {
    post.setState(std::make_shared<ExpiredState>());
    post.addHistory("Expired");
}

void LiveState::restoreReserved(FoodPost& post,
                                std::shared_ptr<Receiver> winner,
                                const std::vector<ClaimRequest>& requests) {
    if (post.claimedBy) {
        throw InvalidActionError("Cannot undo cancel: post already has a new winner");
    }
    post.claimedBy = winner;
    post.requests = requests;
    post.setState(std::make_shared<ReservedState>());
    post.addHistory("Undo cancel: restored reservation for " +
                    (winner ? winner->name : "unknown"));
}

std::string ReservedState::name() const {
    return "Reserved";
}

void ReservedState::cancelClaim(FoodPost& post) {
    std::string oldWinner = post.claimedBy ? post.claimedBy->name : "unknown";
    post.claimedBy = nullptr;
    post.requests.clear();
    post.setState(std::make_shared<LiveState>());
    post.addHistory("Claim cancelled by " + oldWinner);
}

void ReservedState::confirmPickup(FoodPost& post) {
    std::string winner = post.claimedBy ? post.claimedBy->name : "unknown";
    post.setState(std::make_shared<PickedUpState>());
    post.addHistory("Picked up by " + winner);
}

void ReservedState::expire(FoodPost& post) {
    post.setState(std::make_shared<ExpiredState>());
    post.addHistory("Expired");
}

void ReservedState::revertToLive(FoodPost& post) {
    post.claimedBy = nullptr;
    post.setState(std::make_shared<LiveState>());
    post.addHistory("Undo resolve: returned to Live");
}

std::string PickedUpState::name() const {
    return "PickedUp";
}

std::string ExpiredState::name() const {
    return "Expired";
}
