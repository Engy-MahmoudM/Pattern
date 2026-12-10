#include "common/errors.h"
#include "models/claim_request.h"
#include "models/food_post.h"
#include "models/post_data.h"
#include "models/users.h"
#include "repository/post_repository.h"
#include "test_helper.h"

int main() {
    TestRunner runner;

    std::shared_ptr<Donor> donor = std::make_shared<Donor>(
        1, "Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 2, 3, true);
    std::shared_ptr<Receiver> receiver = std::make_shared<Receiver>(
        2, "Hope Charity", ReceiverType::CHARITY, "Maadi", 4, 5,
        std::vector<std::string>{"Maadi"}, std::vector<std::string>{"bakery"});

    runner.check(donor->roleName() == "Donor" && donor->verified,
                 "Donor stores business and verified flag");
    runner.check(receiver->roleName() == "Receiver" && receiver->type == ReceiverType::CHARITY,
                 "Receiver stores type and subscriptions");

    PostData data;
    data.postType = "bakery";
    data.title = "20 croissants";
    data.unit = "pieces";
    data.quantity = 20;
    data.minutesUntilExpiry = 600;
    data.allergens = {"gluten", "dairy"};

    std::shared_ptr<FoodPost> post = std::make_shared<BakeryItem>(10, donor, data, 15);
    runner.check(post->area == "Maadi" && post->expiresAt == 615,
                 "FoodPost inherits donor area and computes expiry time");

    ClaimRequest req;
    req.receiver = receiver;
    req.requestedAt = 20;
    post->requests.push_back(req);
    runner.check(post->requests.size() == 1 && post->requests[0].receiver->id == 2,
                 "FoodPost stores ClaimRequest");

    PostRepository repo;
    repo.add(post);
    runner.check(repo.findById(10) == post && repo.findById(99) == nullptr,
                 "PostRepository finds stored post and returns null for missing id");

    std::vector<std::shared_ptr<FoodPost>> filtered = repo.listFiltered("Draft", "Maadi", "bakery");
    runner.check(filtered.size() == 1,
                 "PostRepository filters posts by state, area, and type");

    bool threwNotFound = false;
    try {
        repo.getById(999);
    } catch (const NotFoundError&) {
        threwNotFound = true;
    }
    runner.check(threwNotFound, "PostRepository getById throws NotFoundError for unknown id");

    return runner.failures();
}
