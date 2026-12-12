#pragma once
#include <memory>
#include <string>
using namespace std;

// Component (abstract): how a post's food gets from the donor to the receiver.
class PickupService {
public:
    virtual ~PickupService() {}
    virtual string describe() const = 0;
    virtual int effortPoints() const = 0;
};

// Concrete Component: the plain pickup every post starts with.
class BasicPickup : public PickupService {
public:
    string describe() const override;
    int effortPoints() const override;
};

// Decorator (abstract): wraps another PickupService and adds one extra on top of it.
// Because it IS a PickupService too, options can be wrapped around each other in any order.
class PickupOption : public PickupService {
public:
    explicit PickupOption(const shared_ptr<PickupService>& inner);

protected:
    shared_ptr<PickupService> inner_;
};
