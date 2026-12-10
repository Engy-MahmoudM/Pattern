#pragma once
#include <memory>
#include <string>
#include <vector>
#include "models/claim_request.h"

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
    // Tier 2 (Command): reverse a resolve or a cancel. Refused unless the state allows it.
    virtual void undoResolve(FoodPost& post);
    virtual void undoCancel(FoodPost& post, const std::shared_ptr<Receiver>& winner,
                            const std::vector<ClaimRequest>& requests);

    // Questions the Facade asks instead of comparing state names.
    virtual bool isOpen() const;          // can still expire (Live or Reserved)
    virtual bool acceptsClaims() const;   // Live only

    virtual std::string name() const = 0;

protected:
    // Throws InvalidActionError("Cannot <action>: post is <state>").
    void refuse(const std::string& action) const;
};
