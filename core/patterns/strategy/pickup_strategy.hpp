#pragma once
#include <string>
#include <vector>
#include "models/claim_request.hpp"
using namespace std;

class FoodPost;

// Strategy (abstract): one rule for choosing who gets a post among several requests.
class PickupStrategy {
public:
    virtual ~PickupStrategy() {}
    virtual int choose(const vector<ClaimRequest>& requests, const FoodPost& post) const = 0;
    virtual string name() const = 0;
};
