#include "common/errors.h"
#include "models/food_post.h"
#include "patterns/facade/surplus_service.h"
#include "test_helper.h"

int main() {
    TestRunner runner;
    SurplusService service;

    int donorId = service.registerDonor(
        "Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 0, 0, true);
    int r1 = service.registerReceiver(
        "Hope Charity", ReceiverType::CHARITY, "Maadi", 10, 10,
        {"Maadi"}, {"bakery"});
    int r2 = service.registerReceiver(
        "Sara", ReceiverType::INDIVIDUAL, "Maadi", 1, 1,
        {"Maadi"}, {"bakery"});

    // Safety rejection returns PostResult{ok=false} rather than throwing.
    PostData badData;
    badData.postType = "bakery";
    badData.title = "Old bread";
    badData.unit = "loaves";
    badData.quantity = 10;
    badData.minutesUntilExpiry = 10;
    badData.allergens = {"gluten"};
    PostResult rejected = service.postFood(donorId, badData);
    runner.check(!rejected.ok && !rejected.reason.empty(),
                 "Facade returns safety rejection as PostResult without throwing");

    // Valid post flow: publish -> claim -> resolve -> cancel -> re-claim -> pickup.
    PostData goodData = badData;
    goodData.title = "20 croissants";
    goodData.quantity = 20;
    goodData.minutesUntilExpiry = 600;
    PostResult created = service.postFood(donorId, goodData);
    runner.check(created.ok && created.postId == 1,
                 "Facade creates, validates, publishes, and stores valid post");
    runner.check(service.getInbox(r1).size() == 1 && service.getInbox(r2).size() == 1,
                 "Matching receivers alerted when post goes Live");

    service.requestClaim(created.postId, r1);
    service.requestClaim(created.postId, r2);
    service.setStrategy("CLOSEST_FIRST");
    int winner = service.resolveClaims(created.postId);
    runner.check(winner == r2, "ClosestFirst picks closer receiver via Facade");

    service.cancelClaim(created.postId);
    runner.check(service.listPosts(PostFilter{"Live", "", ""}).size() == 1,
                 "Cancel returns post to Live");

    service.requestClaim(created.postId, r1);
    service.resolveClaims(created.postId);
    service.confirmPickup(created.postId);
    runner.check(service.listPosts(PostFilter{"PickedUp", "", ""}).size() == 1,
                 "Confirm pickup transitions post to PickedUp");

    // Expiration and NotFoundError check.
    PostResult expPost = service.postFood(donorId, goodData);
    service.advanceTime(600);
    runner.check(service.listPosts(PostFilter{"Expired", "", ""}).size() == 1,
                 "advanceTime expires posts past expiry");

    bool threwNotFound = false;
    try {
        service.getHistory(999);
    } catch (const NotFoundError&) {
        threwNotFound = true;
    }
    runner.check(threwNotFound, "Unknown id throws NotFoundError");

    return runner.failures();
}
