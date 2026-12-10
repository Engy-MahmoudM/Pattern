#pragma once
#include <string>
#include <vector>
#include "models/claim_request.h"

class FoodPost;

// Strategy (abstract): one rule for choosing who gets a post among several requests.
class PickupStrategy {
public:
    virtual ~PickupStrategy() {}
    // Returns the index of the winning request, or -1 when there are no requests.
    virtual int choose(const std::vector<ClaimRequest>& requests, const FoodPost& post) const = 0;
    // FIRST_COME, CHARITY_FIRST or CLOSEST_FIRST
    virtual std::string name() const = 0;
};
