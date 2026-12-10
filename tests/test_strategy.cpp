#include "models/claim_request.h"
#include "models/food_post.h"
#include "models/post_data.h"
#include "models/users.h"
#include "patterns/factory/post_factory.h"
#include "patterns/strategy/strategies.h"
#include "test_helper.h"

int main() {
    TestRunner runner;
    PostFactory factory;

    std::shared_ptr<Donor> donor = std::make_shared<Donor>(
        1, "Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 0, 0, true);
    PostData data;
    data.postType = "bakery";
    data.title = "Bread";
    data.unit = "loaves";
    data.quantity = 10;
    data.minutesUntilExpiry = 300;
    std::shared_ptr<FoodPost> post = factory.createPost(1, donor, data, 0);

    std::shared_ptr<Receiver> farEarly = std::make_shared<Receiver>(
        10, "Ali", ReceiverType::INDIVIDUAL, "Maadi", 10, 10,
        std::vector<std::string>{"Maadi"}, std::vector<std::string>{"bakery"});
    std::shared_ptr<Receiver> closeMiddle = std::make_shared<Receiver>(
        11, "Sara", ReceiverType::INDIVIDUAL, "Maadi", 1, 1,
        std::vector<std::string>{"Maadi"}, std::vector<std::string>{"bakery"});
    std::shared_ptr<Receiver> charityLate = std::make_shared<Receiver>(
        12, "Hope Charity", ReceiverType::CHARITY, "Maadi", 5, 5,
        std::vector<std::string>{"Maadi"}, std::vector<std::string>{"bakery"});

    std::vector<ClaimRequest> requests = {
        ClaimRequest{farEarly, 5},
        ClaimRequest{closeMiddle, 10},
        ClaimRequest{charityLate, 15}
    };

    FirstComeFirstServed firstCome;
    CharityFirst charityFirst;
    ClosestFirst closestFirst;

    runner.check(firstCome.choose(requests, *post) == 0,
                 "FirstComeFirstServed picks earliest request (index 0)");
    runner.check(closestFirst.choose(requests, *post) == 1,
                 "ClosestFirst picks nearest receiver (index 1)");
    runner.check(charityFirst.choose(requests, *post) == 2,
                 "CharityFirst picks charity request (index 2)");

    std::vector<ClaimRequest> emptyRequests;
    runner.check(firstCome.choose(emptyRequests, *post) == -1 &&
                     charityFirst.choose(emptyRequests, *post) == -1 &&
                     closestFirst.choose(emptyRequests, *post) == -1,
                 "All strategies return -1 on empty request list");

    std::vector<ClaimRequest> noCharities = {
        ClaimRequest{farEarly, 5},
        ClaimRequest{closeMiddle, 10}
    };
    runner.check(charityFirst.choose(noCharities, *post) == 0,
                 "CharityFirst falls back to earliest request when no charity applied");

    return runner.failures();
}
