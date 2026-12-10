#include "common/errors.h"
#include "models/food_post.h"
#include "models/post_data.h"
#include "models/users.h"
#include "patterns/factory/post_factory.h"
#include "patterns/strategy/pickup_strategy.h"
#include "test_helper.h"

// Local stub Strategy used only to test State::resolveClaims before Step 8.
class FirstIndexStub : public PickupStrategy {
public:
    int choose(const std::vector<ClaimRequest>& requests,
               const FoodPost&) const override {
        if (requests.empty()) {
            return -1;
        }
        return 0;
    }

    std::string name() const override {
        return "STUB";
    }
};

static std::shared_ptr<FoodPost> makeSamplePost(int id, std::shared_ptr<Donor> donor) {
    PostFactory factory;
    PostData data;
    data.postType = "bakery";
    data.title = "Bread";
    data.unit = "loaves";
    data.quantity = 10;
    data.minutesUntilExpiry = 300;
    return factory.createPost(id, donor, data, 0);
}

int main() {
    TestRunner runner;
    FirstIndexStub stub;
    std::shared_ptr<Donor> donor = std::make_shared<Donor>(
        1, "Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 0, 0, true);
    std::shared_ptr<Receiver> r1 = std::make_shared<Receiver>(
        2, "Hope Charity", ReceiverType::CHARITY, "Maadi", 1, 1,
        std::vector<std::string>{"Maadi"}, std::vector<std::string>{"bakery"});

    // 1. Draft -> publish -> Live -> requestClaim -> resolveClaims -> Reserved -> cancelClaim -> Live -> confirmPickup -> PickedUp
    std::shared_ptr<FoodPost> p1 = makeSamplePost(1, donor);
    runner.check(p1->stateName() == "Draft", "New post starts in Draft");
    p1->publish();
    runner.check(p1->stateName() == "Live", "Draft publish moves to Live");
    p1->requestClaim(r1, 5);
    runner.check(p1->stateName() == "Live" && p1->requests.size() == 1,
                 "Live requestClaim stores request and stays Live");
    int winner = p1->resolveClaims(stub);
    runner.check(winner == 2 && p1->stateName() == "Reserved" && p1->claimedBy == r1,
                 "Live resolveClaims moves to Reserved with winner");
    p1->cancelClaim();
    runner.check(p1->stateName() == "Live" && !p1->claimedBy && p1->requests.empty(),
                 "Reserved cancelClaim returns to Live and clears winner/requests");
    p1->requestClaim(r1, 10);
    p1->resolveClaims(stub);
    p1->confirmPickup();
    runner.check(p1->stateName() == "PickedUp", "Reserved confirmPickup moves to PickedUp");

    // 2. Live -> expire -> Expired
    std::shared_ptr<FoodPost> p2 = makeSamplePost(2, donor);
    p2->publish();
    p2->expire();
    runner.check(p2->stateName() == "Expired", "Live expire moves to Expired");

    // 3. Reserved -> expire -> Expired
    std::shared_ptr<FoodPost> p3 = makeSamplePost(3, donor);
    p3->publish();
    p3->requestClaim(r1, 5);
    p3->resolveClaims(stub);
    p3->expire();
    runner.check(p3->stateName() == "Expired", "Reserved expire moves to Expired");

    // 4. Illegal actions throw InvalidActionError
    bool threw1 = false;
    try { p1->cancelClaim(); } catch (const InvalidActionError&) { threw1 = true; }
    runner.check(threw1, "Illegal: cancelClaim on PickedUp throws InvalidActionError");

    bool threw2 = false;
    try { p2->requestClaim(r1, 20); } catch (const InvalidActionError&) { threw2 = true; }
    runner.check(threw2, "Illegal: requestClaim on Expired throws InvalidActionError");

    std::shared_ptr<FoodPost> p4 = makeSamplePost(4, donor);
    bool threw3 = false;
    try { p4->requestClaim(r1, 1); } catch (const InvalidActionError&) { threw3 = true; }
    runner.check(threw3, "Illegal: requestClaim on Draft throws InvalidActionError");

    return runner.failures();
}
