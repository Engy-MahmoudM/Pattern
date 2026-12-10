#pragma once

#include <memory>
#include <string>

#include "patterns/decorator/pickup_service.h"

// Concrete Component: default self-pickup by the receiver.
class BasicPickup : public PickupService {
public:
    std::string describe() const override;
    int effortPoints() const override;
};

// Decorator (abstract): wraps a PickupService to add handling options.
class PickupOption : public PickupService {
public:
    explicit PickupOption(std::shared_ptr<PickupService> inner);

protected:
    std::shared_ptr<PickupService> inner_;
};

// Concrete Decorator: adds volunteer driver delivery (+3 effort points).
class DeliveryOption : public PickupOption {
public:
    explicit DeliveryOption(std::shared_ptr<PickupService> inner);

    std::string describe() const override;
    int effortPoints() const override;
};

// Concrete Decorator: adds refrigerated transport (+2 effort points).
class RefrigeratedOption : public PickupOption {
public:
    explicit RefrigeratedOption(std::shared_ptr<PickupService> inner);

    std::string describe() const override;
    int effortPoints() const override;
};
