#include <memory>
#include <string>
#include <vector>
#include "test_helper.hpp"
#include "models/food_post.hpp"
#include "models/users.hpp"
#include "patterns/strategy/strategies.hpp"
using namespace std;

static shared_ptr<Receiver> makeReceiver(int id, const string& name, ReceiverType type,
                                              int x, int y) {
    vector<string> anything;
    return make_shared<Receiver>(id, name, type, "Maadi", x, y, anything, anything);
}

static ClaimRequest makeRequest(const shared_ptr<Receiver>& receiver, int requestedAt) {
    ClaimRequest request;
    request.receiver = receiver;
    request.requestedAt = requestedAt;
    return request;
}

static shared_ptr<FoodPost> makePost(const shared_ptr<Donor>& donor) {
    PostData data;
    data.title = "rice and chicken";
    data.quantity = 10;
    data.minutesUntilExpiry = 120;
    data.area = "Maadi";
    data.x = 2;
    data.y = 3;
    data.allergens.push_back("none");
    return make_shared<CookedMeal>(1, donor, data, 0);
}

int main() {
    shared_ptr<Donor> donor = make_shared<Donor>(1, "Mona", "Cairo Kitchen", "Maadi", 2, 3, true);
    shared_ptr<FoodPost> post = makePost(donor);

    shared_ptr<Receiver> sara = makeReceiver(2, "Sara", ReceiverType::INDIVIDUAL, 2, 4);
    shared_ptr<Receiver> omar = makeReceiver(3, "Omar", ReceiverType::INDIVIDUAL, 9, 9);
    shared_ptr<Receiver> hope = makeReceiver(4, "Hope Kitchen", ReceiverType::CHARITY, 8, 8);
    shared_ptr<Receiver> nour = makeReceiver(5, "Nour Charity", ReceiverType::CHARITY, 5, 5);
    vector<ClaimRequest> requests;
    requests.push_back(makeRequest(sara, 20));
    requests.push_back(makeRequest(omar, 10));
    requests.push_back(makeRequest(hope, 30));
    requests.push_back(makeRequest(nour, 40));

    FirstComeFirstServed firstCome;
    CharityFirst charityFirst;
    ClosestFirst closestFirst;
    check(firstCome.choose(requests, *post) == 1, "FIRST_COME picks the smallest requestedAt (Omar)");
    check(charityFirst.choose(requests, *post) == 2, "CHARITY_FIRST picks the earliest charity (Hope)");
    check(closestFirst.choose(requests, *post) == 0, "CLOSEST_FIRST picks the nearest receiver (Sara)");

    vector<ClaimRequest> none;
    check(firstCome.choose(none, *post) == -1, "FIRST_COME returns -1 for no requests");
    check(charityFirst.choose(none, *post) == -1, "CHARITY_FIRST returns -1 for no requests");
    check(closestFirst.choose(none, *post) == -1, "CLOSEST_FIRST returns -1 for no requests");

    vector<ClaimRequest> noCharity;
    noCharity.push_back(makeRequest(sara, 20));
    noCharity.push_back(makeRequest(omar, 10));
    check(charityFirst.choose(noCharity, *post) == 1, "CHARITY_FIRST without charities falls back to earliest");

    vector<ClaimRequest> sameTime;
    sameTime.push_back(makeRequest(hope, 50));
    sameTime.push_back(makeRequest(omar, 50));
    check(firstCome.choose(sameTime, *post) == 0, "FIRST_COME tie goes to the earlier list position");

    shared_ptr<Receiver> twin = makeReceiver(6, "Twin", ReceiverType::INDIVIDUAL, 2, 2);
    vector<ClaimRequest> sameDistance;
    sameDistance.push_back(makeRequest(sara, 70));
    sameDistance.push_back(makeRequest(twin, 60));
    check(closestFirst.choose(sameDistance, *post) == 1, "CLOSEST_FIRST tie goes to the earliest request");

    check(firstCome.name() == "FIRST_COME" && charityFirst.name() == "CHARITY_FIRST" &&
              closestFirst.name() == "CLOSEST_FIRST", "names match the protocol words");

    shared_ptr<PickupStrategy> current = make_shared<CharityFirst>();
    post->publish();
    post->requestClaim(makeRequest(sara, 20));
    post->requestClaim(makeRequest(omar, 10));
    post->requestClaim(makeRequest(hope, 30));
    post->resolveClaims(*current);
    check(post->stateName() == "Reserved" && post->claimedBy() == hope, "FoodPost resolved with CHARITY_FIRST gives Hope");
    return testResult();
}
