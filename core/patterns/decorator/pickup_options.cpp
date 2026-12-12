#include "patterns/decorator/pickup_options.hpp"
using namespace std;

string BasicPickup::describe() const {
    return "Receiver collects from donor";
}

int BasicPickup::effortPoints() const {
    return 1;
}

PickupOption::PickupOption(const shared_ptr<PickupService>& inner) : inner_(inner) {}

DeliveryOption::DeliveryOption(const shared_ptr<PickupService>& inner) : PickupOption(inner) {}

string DeliveryOption::describe() const {
    return inner_->describe() + " + Driver delivers";
}

int DeliveryOption::effortPoints() const {
    return inner_->effortPoints() + 3;
}

RefrigeratedOption::RefrigeratedOption(const shared_ptr<PickupService>& inner) : PickupOption(inner) {}

string RefrigeratedOption::describe() const {
    return inner_->describe() + " + Keep cold";
}

int RefrigeratedOption::effortPoints() const {
    return inner_->effortPoints() + 2;
}
