// Step 5 test: every row of the transition table (spec 10.2) plus illegal actions.
#include <memory>
#include <string>
#include <vector>
#include "test_helper.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/strategy/pickup_strategy.h"

// Test-only strategy: always picks the first request (real strategies come in step 8).
class PickFirst : public PickupStrategy {
public:
    int choose(const std::vector<ClaimRequest>& requests, const FoodPost&) const override {
        if (requests.empty()) {
            return -1;
        }
        return 0;
    }
    std::string name() const override { return "TEST_FIRST"; }
};

static std::shared_ptr<FoodPost> newPost() {
    std::shared_ptr<Donor> donor = std::make_shared<Donor>(1, "Mona", "Cairo Bakery", "Maadi", 2, 3, true);
    PostData data;
    data.title = "bread";
    data.quantity = 5;
    data.minutesUntilExpiry = 300;
    return std::make_shared<BakeryItem>(1, donor, data, 0);
}

static std::shared_ptr<Receiver> newReceiver(int id, const std::string& name) {
    std::vector<std::string> none;
    return std::make_shared<Receiver>(id, name, ReceiverType::INDIVIDUAL, "Maadi", 0, 0, none, none);
}

// Runs one named action and returns the error text ("" when it was allowed).
static std::string tryAction(FoodPost& post, const std::string& action) {
    PickFirst strategy;
    try {
        if (action == "publish") { post.publish(); }
        else if (action == "claim") { post.requestClaim(ClaimRequest{newReceiver(9, "Late"), 0}); }
        else if (action == "resolve") { post.resolveClaims(strategy); }
        else if (action == "cancel") { post.cancelClaim(); }
        else if (action == "pickup") { post.confirmPickup(); }
        else if (action == "expire") { post.expire(); }
    } catch (const InvalidActionError& error) {
        return error.what();
    }
    return "";
}

// Brings a fresh post to Reserved (Draft -> Live -> claim -> Reserved).
static std::shared_ptr<FoodPost> reservedPost() {
    std::shared_ptr<FoodPost> post = newPost();
    PickFirst strategy;
    post->publish();
    post->requestClaim(ClaimRequest{newReceiver(2, "Sara"), 1});
    post->resolveClaims(strategy);
    return post;
}

int main() {
    std::shared_ptr<FoodPost> post = newPost();
    check(post->stateName() == "Draft", "new post starts in Draft");
    post->publish();
    check(post->stateName() == "Live", "Draft + publish -> Live");
    post->requestClaim(ClaimRequest{newReceiver(2, "Sara"), 1});
    check(post->stateName() == "Live" && post->requests().size() == 1, "Live + requestClaim stays Live, request stored");

    post = reservedPost();
    check(post->stateName() == "Reserved" && post->claimedBy()->name() == "Sara", "Live + resolveClaims -> Reserved");
    post->cancelClaim();
    check(post->stateName() == "Live" && !post->claimedBy() && post->requests().empty(),
          "Reserved + cancelClaim -> Live, claimedBy and requests cleared");

    post = reservedPost();
    post->confirmPickup();
    check(post->stateName() == "PickedUp", "Reserved + confirmPickup -> PickedUp");

    post = reservedPost();
    post->expire();
    check(post->stateName() == "Expired", "Reserved + expire -> Expired");

    post = newPost();
    post->publish();
    post->expire();
    check(post->stateName() == "Expired", "Live + expire -> Expired");
    check(tryAction(*post, "claim") == "Cannot claim: post is Expired", "Expired refuses claim");
    check(tryAction(*post, "publish") == "Cannot publish: post is Expired", "Expired refuses publish");

    post = reservedPost();
    post->confirmPickup();
    check(tryAction(*post, "cancel") == "Cannot cancel claim: post is PickedUp", "PickedUp refuses cancel");
    check(tryAction(*post, "expire") == "Cannot expire: post is PickedUp", "PickedUp refuses expire");

    post = newPost();
    check(tryAction(*post, "claim") == "Cannot claim: post is Draft", "Draft refuses claim");
    post->publish();
    check(tryAction(*post, "cancel") == "Cannot cancel claim: post is Live", "Live refuses cancel");
    check(tryAction(*post, "pickup") == "Cannot confirm pickup: post is Live", "Live refuses pickup");
    check(tryAction(*post, "resolve") == "Cannot resolve claims: no claim requests", "resolve with no requests refused");
    post->requestClaim(ClaimRequest{newReceiver(2, "Sara"), 1});
    check(tryAction(*post, "claim") == "", "a second receiver may claim");
    post->requestClaim(ClaimRequest{newReceiver(3, "Omar"), 2});
    std::string duplicate;
    try {
        post->requestClaim(ClaimRequest{newReceiver(2, "Sara"), 3});
    } catch (const InvalidActionError& error) {
        duplicate = error.what();
    }
    check(duplicate == "Sara already requested this post", "same receiver cannot claim twice");
    check(post->history().front() == "Published", "history records the transitions");
    return testResult();
}
