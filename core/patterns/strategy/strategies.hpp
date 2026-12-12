#pragma once
#include <string>
#include <vector>
#include "patterns/strategy/pickup_strategy.hpp"
using namespace std;

// Concrete Strategy: picks the earliest request (smallest requestedAt).
class FirstComeFirstServed : public PickupStrategy {
public:
    int choose(const vector<ClaimRequest>& requests, const FoodPost& post) const override;
    string name() const override { return "FIRST_COME"; }
};

// Concrete Strategy: picks the earliest request from a charity; if there is none, the earliest overall.
class CharityFirst : public PickupStrategy {
public:
    int choose(const vector<ClaimRequest>& requests, const FoodPost& post) const override;
    string name() const override { return "CHARITY_FIRST"; }
};

// Concrete Strategy: picks the receiver closest to the post; ties go to the earliest request.
class ClosestFirst : public PickupStrategy {
public:
    int choose(const vector<ClaimRequest>& requests, const FoodPost& post) const override;
    string name() const override { return "CLOSEST_FIRST"; }
};
