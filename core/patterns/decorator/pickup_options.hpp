#pragma once
#include <memory>
#include <string>
#include "patterns/decorator/pickup_service.hpp"
using namespace std;

// Concrete Decorator: a driver brings the food to the receiver (+3 points).
class DeliveryOption : public PickupOption {
public:
    explicit DeliveryOption(const shared_ptr<PickupService>& inner);
    string describe() const override;
    int effortPoints() const override;
};

// Concrete Decorator: the food must stay cold on the way (+2 points).
class RefrigeratedOption : public PickupOption {
public:
    explicit RefrigeratedOption(const shared_ptr<PickupService>& inner);
    string describe() const override;
    int effortPoints() const override;
};
