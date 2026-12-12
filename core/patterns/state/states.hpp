#pragma once
#include "patterns/state/post_state.hpp"
using namespace std;

// Concrete State: created but not yet checked and published.
class DraftState : public PostState {
public:
    void publish(FoodPost& post) override;
    string name() const override;
};

// Concrete State: visible to receivers, collecting claim requests.
class LiveState : public PostState {
public:
    void requestClaim(FoodPost& post, const ClaimRequest& request) override;
    void resolveClaims(FoodPost& post, const PickupStrategy& strategy) override;
    void expire(FoodPost& post) override;
    void undoCancel(FoodPost& post, const shared_ptr<Receiver>& winner,
                    const vector<ClaimRequest>& requests) override;
    bool isOpen() const override;
    bool acceptsClaims() const override;
    string name() const override;
};

// Concrete State: a winner was chosen and is expected to pick up.
class ReservedState : public PostState {
public:
    void cancelClaim(FoodPost& post) override;
    void confirmPickup(FoodPost& post) override;
    void expire(FoodPost& post) override;
    void undoResolve(FoodPost& post) override;
    bool isOpen() const override;
    string name() const override;
};

// Concrete State: final, the food was collected. Every action is refused.
class PickedUpState : public PostState {
public:
    string name() const override;
};

// Concrete State: final, the time ran out. Every action is refused.
class ExpiredState : public PostState {
public:
    string name() const override;
};
