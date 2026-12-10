#pragma once

#include <memory>
#include <string>
#include <vector>

#include "models/claim_request.h"

class FoodPost;
class PickupStrategy;
class Receiver;

// State (abstract): defines lifecycle actions for a FoodPost.
class PostState {
public:
    virtual ~PostState() {}

    virtual std::string name() const = 0;

    virtual void publish(FoodPost& post);
    virtual void requestClaim(FoodPost& post,
                              std::shared_ptr<Receiver> receiver,
                              int now);
    virtual int resolveClaims(FoodPost& post, const PickupStrategy& strategy);
    virtual void cancelClaim(FoodPost& post);
    virtual void confirmPickup(FoodPost& post);
    virtual void expire(FoodPost& post);
    virtual void revertToLive(FoodPost& post);
    virtual void restoreReserved(FoodPost& post,
                                 std::shared_ptr<Receiver> winner,
                                 const std::vector<ClaimRequest>& requests);
};

// Creates the initial DraftState without exposing concrete state headers to models.
std::shared_ptr<PostState> createInitialState();
