#pragma once
#include <memory>
#include <string>

// Component (abstract): how a post's food gets from the donor to the receiver.
class PickupService {
public:
    virtual ~PickupService() {}
    virtual std::string describe() const = 0;
    // Rough effort: how much work this pickup takes (used to compare options).
    virtual int effortPoints() const = 0;
};

// Concrete Component: the plain pickup every post starts with.
class BasicPickup : public PickupService {
public:
    std::string describe() const override;
    int effortPoints() const override;
};

// Decorator (abstract): wraps another PickupService and adds one extra on top of it.
// Because it IS a PickupService too, options can be wrapped around each other in any order.
class PickupOption : public PickupService {
public:
    explicit PickupOption(const std::shared_ptr<PickupService>& inner);

protected:
    std::shared_ptr<PickupService> inner_;
};
