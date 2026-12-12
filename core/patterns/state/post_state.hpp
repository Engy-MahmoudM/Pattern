#pragma once
#include <memory>
#include <string>
#include <vector>
#include "models/claim_request.hpp"
using namespace std;

class FoodPost;
class PickupStrategy;
class Receiver;

// State (abstract): one step of a post's life. By default every action is refused
// with InvalidActionError; each concrete state overrides only the actions it allows.
// States never print and never raise events (the Facade does that after success).
class PostState {
public:
    virtual ~PostState() {}

    virtual void publish(FoodPost& post);
    virtual void requestClaim(FoodPost& post, const ClaimRequest& request);
    virtual void resolveClaims(FoodPost& post, const PickupStrategy& strategy);
    virtual void cancelClaim(FoodPost& post);
    virtual void confirmPickup(FoodPost& post);
    virtual void expire(FoodPost& post);
    virtual void undoResolve(FoodPost& post);
    virtual void undoCancel(FoodPost& post, const shared_ptr<Receiver>& winner,
                            const vector<ClaimRequest>& requests);

    virtual bool isOpen() const;
    virtual bool acceptsClaims() const;

    virtual string name() const = 0;

protected:
    void refuse(const string& action) const;
};
