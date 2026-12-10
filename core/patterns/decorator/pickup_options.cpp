#include "patterns/decorator/pickup_options.h"

std::shared_ptr<PickupService> createBasicPickup() {
    return std::make_shared<BasicPickup>();
}

std::string BasicPickup::describe() const {
    return "Receiver collects from donor";
}

int BasicPickup::effortPoints() const {
    return 1;
}

PickupOption::PickupOption(std::shared_ptr<PickupService> inner)
    : inner_(inner) {}

DeliveryOption::DeliveryOption(std::shared_ptr<PickupService> inner)
    : PickupOption(inner) {}

std::string DeliveryOption::describe() const {
    return inner_->describe() + " + Driver delivers";
}

int DeliveryOption::effortPoints() const {
    return inner_->effortPoints() + 3;
}

RefrigeratedOption::RefrigeratedOption(std::shared_ptr<PickupService> inner)
    : PickupOption(inner) {}

std::string RefrigeratedOption::describe() const {
    return inner_->describe() + " + Keep cold";
}

int RefrigeratedOption::effortPoints() const {
    return inner_->effortPoints() + 2;
}
