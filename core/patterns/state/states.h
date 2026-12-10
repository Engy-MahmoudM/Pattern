#pragma once

#include "patterns/state/post_state.h"

// Concrete State: initial unvalidated post before publishing.
class DraftState : public PostState {
public:
    std::string name() const override;
    void publish(FoodPost& post) override;
};

// Concrete State: published post open to receiver claim requests.
class LiveState : public PostState {
public:
    std::string name() const override;
    void requestClaim(FoodPost& post,
                      std::shared_ptr<Receiver> receiver,
                      int now) override;
    int resolveClaims(FoodPost& post, const PickupStrategy& strategy) override;
    void expire(FoodPost& post) override;
    void restoreReserved(FoodPost& post,
                         std::shared_ptr<Receiver> winner,
                         const std::vector<ClaimRequest>& requests) override;
};

// Concrete State: post assigned to a winning receiver awaiting pickup.
class ReservedState : public PostState {
public:
    std::string name() const override;
    void cancelClaim(FoodPost& post) override;
    void confirmPickup(FoodPost& post) override;
    void expire(FoodPost& post) override;
    void revertToLive(FoodPost& post) override;
};

// Concrete State: terminal state after the donor confirms pickup.
class PickedUpState : public PostState {
public:
    std::string name() const override;
};

// Concrete State: terminal state after the clock passes expiry.
class ExpiredState : public PostState {
public:
    std::string name() const override;
};
