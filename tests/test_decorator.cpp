#include "common/errors.h"
#include "patterns/decorator/pickup_options.h"
#include "patterns/facade/surplus_service.h"
#include "protocol/command_router.h"
#include "test_helper.h"

int main() {
    TestRunner runner;

    std::shared_ptr<PickupService> service = std::make_shared<BasicPickup>();
    runner.check(service->describe() == "Receiver collects from donor" &&
                     service->effortPoints() == 1,
                 "BasicPickup starts with 1 point and base description");

    service = std::make_shared<DeliveryOption>(service);
    service = std::make_shared<RefrigeratedOption>(service);
    runner.check(service->describe() ==
                     "Receiver collects from donor + Driver delivers + Keep cold",
                 "Decorators chain description cleanly");
    runner.check(service->effortPoints() == 6,
                 "Delivery (+3) + Refrigerated (+2) + Basic (1) equals 6 effort points");

    SurplusService facade;
    int donorId = facade.registerDonor("Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 0, 0, true);
    PostData data{"bakery", "Croissants", "pieces", "", 10, 120, 0, 0, {"gluten"}, false};
    PostResult post = facade.postFood(donorId, data);
    facade.addPickupOption(post.postId, "DELIVERY");
    facade.addPickupOption(post.postId, "REFRIGERATED");
    runner.check(facade.getPickupEffort(post.postId) == 6,
                 "Facade wraps FoodPost pickupService_ with options");

    CommandRouter router;
    router.handleLine("REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|0|0|1");
    router.handleLine("POST_FOOD|1|bakery|Croissants|10|pieces|120|gluten|0");
    std::vector<std::string> res = router.handleLine("ADD_OPTION|1|DELIVERY");
    runner.check(res[0] == "OK" && res[1] == "END", "Protocol ADD_OPTION returns OK and END");

    bool threwInvalid = false;
    try {
        facade.addPickupOption(post.postId, "DRONE");
    } catch (const ValidationError&) {
        threwInvalid = true;
    }
    runner.check(threwInvalid, "Unknown pickup option throws ValidationError");

    return runner.failures();
}
