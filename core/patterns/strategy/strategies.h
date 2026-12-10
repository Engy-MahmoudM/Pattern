#pragma once

#include "patterns/strategy/pickup_strategy.h"

// Concrete Strategy: picks the request with the earliest timestamp.
class FirstComeFirstServed : public PickupStrategy {
public:
    int choose(const std::vector<ClaimRequest>& requests,
               const FoodPost& post) const override;
    std::string name() const override;
};

// Concrete Strategy: prefers the earliest CHARITY request, else earliest overall.
class CharityFirst : public PickupStrategy {
public:
    int choose(const std::vector<ClaimRequest>& requests,
               const FoodPost& post) const override;
    std::string name() const override;
};

// Concrete Strategy: picks the receiver closest to the post (squared distance).
class ClosestFirst : public PickupStrategy {
public:
    int choose(const std::vector<ClaimRequest>& requests,
               const FoodPost& post) const override;
    std::string name() const override;
};
