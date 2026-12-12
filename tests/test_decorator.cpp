#include <memory>
#include <string>
#include "test_helper.hpp"
#include "common/errors.hpp"
#include "patterns/decorator/pickup_options.hpp"
#include "patterns/facade/surplus_service.hpp"
#include "protocol/command_router.hpp"
using namespace std;

int main() {
    shared_ptr<PickupService> pickup = make_shared<BasicPickup>();
    check(pickup->describe() == "Receiver collects from donor" && pickup->effortPoints() == 1, "basic pickup");
    pickup = make_shared<DeliveryOption>(pickup);
    pickup = make_shared<RefrigeratedOption>(pickup);
    check(pickup->describe() == "Receiver collects from donor + Driver delivers + Keep cold",
          "both options add their text in wrapping order");
    check(pickup->effortPoints() == 6, "1 + 3 + 2 = 6 effort points");
    shared_ptr<PickupService> other = make_shared<DeliveryOption>(
        make_shared<RefrigeratedOption>(make_shared<BasicPickup>()));
    check(other->effortPoints() == 6 && other->describe() == "Receiver collects from donor + Keep cold + Driver delivers",
          "options combine in any order without new subclasses");

    SurplusService service;
    CommandRouter router(service);
    router.handleLine("REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1");
    router.handleLine("POST_FOOD|1|bakery|20 croissants|20|pieces|600|gluten|0");
    check(router.handleLine("ADD_OPTION|1|DELIVERY")[0] == "OK", "ADD_OPTION DELIVERY");
    check(service.getHistory(1).back() == "Pickup: Receiver collects from donor + Driver delivers (4 effort points)",
          "the history shows the decorated pickup");
    router.handleLine("ADD_OPTION|1|REFRIGERATED");
    check(service.getHistory(1).back().find("(6 effort points)") != string::npos, "second option stacks on the first");
    check(router.handleLine("ADD_OPTION|1|HELICOPTER")[0] == "ERROR|Unknown option: HELICOPTER", "unknown option");
    service.advanceTime(700);
    check(router.handleLine("ADD_OPTION|1|DELIVERY")[0] == "ERROR|Cannot add option: post is Expired",
          "options cannot be added to a finished post");
    return testResult();
}
