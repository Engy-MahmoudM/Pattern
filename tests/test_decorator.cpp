// Step 16a test (Tier 2, Decorator): one pickup service wrapped with both options gives
// the combined text and 6 points; ADD_OPTION works through the Facade and the protocol.
#include <memory>
#include <string>
#include "test_helper.h"
#include "common/errors.h"
#include "patterns/decorator/pickup_options.h"
#include "patterns/facade/surplus_service.h"
#include "protocol/command_router.h"

int main() {
    std::shared_ptr<PickupService> pickup = std::make_shared<BasicPickup>();
    check(pickup->describe() == "Receiver collects from donor" && pickup->effortPoints() == 1, "basic pickup");
    pickup = std::make_shared<DeliveryOption>(pickup);
    pickup = std::make_shared<RefrigeratedOption>(pickup);
    check(pickup->describe() == "Receiver collects from donor + Driver delivers + Keep cold",
          "both options add their text in wrapping order");
    check(pickup->effortPoints() == 6, "1 + 3 + 2 = 6 effort points");
    std::shared_ptr<PickupService> other = std::make_shared<DeliveryOption>(
        std::make_shared<RefrigeratedOption>(std::make_shared<BasicPickup>()));
    check(other->effortPoints() == 6 && other->describe() == "Receiver collects from donor + Keep cold + Driver delivers",
          "options combine in any order without new subclasses");

    // Through the Facade and the protocol: FoodPost itself did not need new code per option.
    SurplusService service;
    CommandRouter router(service);
    router.handleLine("REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1");
    router.handleLine("POST_FOOD|1|bakery|20 croissants|20|pieces|600|gluten|0");
    check(router.handleLine("ADD_OPTION|1|DELIVERY")[0] == "OK", "ADD_OPTION DELIVERY");
    check(service.getHistory(1).back() == "Pickup: Receiver collects from donor + Driver delivers (4 effort points)",
          "the history shows the decorated pickup");
    router.handleLine("ADD_OPTION|1|REFRIGERATED");
    check(service.getHistory(1).back().find("(6 effort points)") != std::string::npos, "second option stacks on the first");
    check(router.handleLine("ADD_OPTION|1|HELICOPTER")[0] == "ERROR|Unknown option: HELICOPTER", "unknown option");
    service.advanceTime(700);
    check(router.handleLine("ADD_OPTION|1|DELIVERY")[0] == "ERROR|Cannot add option: post is Expired",
          "options cannot be added to a finished post");
    return testResult();
}
