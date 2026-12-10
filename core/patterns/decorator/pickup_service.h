#pragma once

#include <memory>
#include <string>

// Component (abstract): describes pickup handling and its effort score.
class PickupService {
public:
    virtual ~PickupService() {}

    virtual std::string describe() const = 0;
    virtual int effortPoints() const = 0;
};

// Creates the default BasicPickup without exposing concrete decorators to models.
std::shared_ptr<PickupService> createBasicPickup();
