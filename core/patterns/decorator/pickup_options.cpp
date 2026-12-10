#include "patterns/decorator/pickup_options.h"

// ---- BasicPickup and PickupOption (from pickup_service.h) ----

std::string BasicPickup::describe() const {
    return "Receiver collects from donor";
}

int BasicPickup::effortPoints() const {
    return 1;
}

PickupOption::PickupOption(const std::shared_ptr<PickupService>& inner) : inner_(inner) {}

// ---- Concrete decorators: ask the wrapped service first, then add their own part ----

DeliveryOption::DeliveryOption(const std::shared_ptr<PickupService>& inner) : PickupOption(inner) {}

std::string DeliveryOption::describe() const {
    return inner_->describe() + " + Driver delivers";
}

int DeliveryOption::effortPoints() const {
    return inner_->effortPoints() + 3;
}

RefrigeratedOption::RefrigeratedOption(const std::shared_ptr<PickupService>& inner) : PickupOption(inner) {}

std::string RefrigeratedOption::describe() const {
    return inner_->describe() + " + Keep cold";
}

int RefrigeratedOption::effortPoints() const {
    return inner_->effortPoints() + 2;
}
