// Step 8 test: one fixed set of requests where each strategy picks a different winner,
// an empty list returns -1, the tie-break rules hold, and FoodPost can be resolved with
// any strategy through the abstract PickupStrategy (swapped at run time).
#include <memory>
#include <string>
#include <vector>
#include "test_helper.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/strategy/strategies.h"

static std::shared_ptr<Receiver> makeReceiver(int id, const std::string& name, ReceiverType type,
                                              int x, int y) {
    std::vector<std::string> anything;   // empty wish list = anything
    return std::make_shared<Receiver>(id, name, type, "Maadi", x, y, anything, anything);
}

static ClaimRequest makeRequest(const std::shared_ptr<Receiver>& receiver, int requestedAt) {
    ClaimRequest request;
    request.receiver = receiver;
    request.requestedAt = requestedAt;
    return request;
}

static std::shared_ptr<FoodPost> makePost(const std::shared_ptr<Donor>& donor) {
    PostData data;
    data.title = "rice and chicken";
    data.quantity = 10;
    data.minutesUntilExpiry = 120;
    data.area = "Maadi";
    data.x = 2;
    data.y = 3;
    data.allergens.push_back("none");
    return std::make_shared<CookedMeal>(1, donor, data, 0);
}

int main() {
    std::shared_ptr<Donor> donor = std::make_shared<Donor>(1, "Mona", "Cairo Kitchen", "Maadi", 2, 3, true);
    std::shared_ptr<FoodPost> post = makePost(donor);   // the post sits at (2, 3)

    // Sara is closest, Omar asked first, Hope is the earliest charity.
    std::shared_ptr<Receiver> sara = makeReceiver(2, "Sara", ReceiverType::INDIVIDUAL, 2, 4);
    std::shared_ptr<Receiver> omar = makeReceiver(3, "Omar", ReceiverType::INDIVIDUAL, 9, 9);
    std::shared_ptr<Receiver> hope = makeReceiver(4, "Hope Kitchen", ReceiverType::CHARITY, 8, 8);
    std::shared_ptr<Receiver> nour = makeReceiver(5, "Nour Charity", ReceiverType::CHARITY, 5, 5);
    std::vector<ClaimRequest> requests;
    requests.push_back(makeRequest(sara, 20));   // index 0: distance^2 = 1
    requests.push_back(makeRequest(omar, 10));   // index 1: earliest overall
    requests.push_back(makeRequest(hope, 30));   // index 2: earliest charity
    requests.push_back(makeRequest(nour, 40));   // index 3: later charity

    FirstComeFirstServed firstCome;
    CharityFirst charityFirst;
    ClosestFirst closestFirst;
    check(firstCome.choose(requests, *post) == 1, "FIRST_COME picks the smallest requestedAt (Omar)");
    check(charityFirst.choose(requests, *post) == 2, "CHARITY_FIRST picks the earliest charity (Hope)");
    check(closestFirst.choose(requests, *post) == 0, "CLOSEST_FIRST picks the nearest receiver (Sara)");

    std::vector<ClaimRequest> none;
    check(firstCome.choose(none, *post) == -1, "FIRST_COME returns -1 for no requests");
    check(charityFirst.choose(none, *post) == -1, "CHARITY_FIRST returns -1 for no requests");
    check(closestFirst.choose(none, *post) == -1, "CLOSEST_FIRST returns -1 for no requests");

    std::vector<ClaimRequest> noCharity;
    noCharity.push_back(makeRequest(sara, 20));
    noCharity.push_back(makeRequest(omar, 10));
    check(charityFirst.choose(noCharity, *post) == 1, "CHARITY_FIRST without charities falls back to earliest");

    std::vector<ClaimRequest> sameTime;
    sameTime.push_back(makeRequest(hope, 50));
    sameTime.push_back(makeRequest(omar, 50));
    check(firstCome.choose(sameTime, *post) == 0, "FIRST_COME tie goes to the earlier list position");

    std::shared_ptr<Receiver> twin = makeReceiver(6, "Twin", ReceiverType::INDIVIDUAL, 2, 2);
    std::vector<ClaimRequest> sameDistance;
    sameDistance.push_back(makeRequest(sara, 70));   // (2, 4): distance^2 = 1
    sameDistance.push_back(makeRequest(twin, 60));   // (2, 2): distance^2 = 1, asked earlier
    check(closestFirst.choose(sameDistance, *post) == 1, "CLOSEST_FIRST tie goes to the earliest request");

    check(firstCome.name() == "FIRST_COME" && charityFirst.name() == "CHARITY_FIRST" &&
              closestFirst.name() == "CLOSEST_FIRST", "names match the protocol words");

    // The Context only knows the abstract PickupStrategy: swap the rule without changing FoodPost.
    std::shared_ptr<PickupStrategy> current = std::make_shared<CharityFirst>();
    post->publish();
    post->requestClaim(makeRequest(sara, 20));
    post->requestClaim(makeRequest(omar, 10));
    post->requestClaim(makeRequest(hope, 30));
    post->resolveClaims(*current);
    check(post->stateName() == "Reserved" && post->claimedBy() == hope, "FoodPost resolved with CHARITY_FIRST gives Hope");
    return testResult();
}
