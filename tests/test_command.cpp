#include "common/errors.h"
#include "models/food_post.h"
#include "patterns/facade/surplus_service.h"
#include "protocol/command_router.h"
#include "test_helper.h"

int main() {
    TestRunner runner;
    SurplusService service;

    int donorId = service.registerDonor("Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 0, 0, true);
    int r1 = service.registerReceiver(
        "Hope Charity", ReceiverType::CHARITY, "Maadi", 2, 2, {"Maadi"}, {"bakery"});
    int r2 = service.registerReceiver(
        "Sara", ReceiverType::INDIVIDUAL, "Maadi", 3, 3, {"Maadi"}, {"bakery"});

    PostData data{"bakery", "Croissants", "pieces", "", 10, 200, 0, 0, {"gluten"}, false};
    PostResult post = service.postFood(donorId, data);

    // 1. Run resolveClaims then undo it (returns to Live without raising alert).
    service.requestClaim(post.postId, r1);
    std::size_t inboxBefore = service.getInbox(r1).size();
    service.resolveClaims(post.postId);
    runner.check(service.listPosts(PostFilter{"Reserved", "", ""}).size() == 1,
                 "resolveClaims moves post to Reserved");
    service.undo();
    runner.check(service.listPosts(PostFilter{"Live", "", ""}).size() == 1,
                 "Undo resolve returns post to Live");
    runner.check(service.getInbox(r1).size() == inboxBefore + 1,
                 "Undo resolve raises no extra alert beyond the original reserve");

    // 2. Re-resolve, cancelClaim, then undo cancel (restores Reserved).
    service.resolveClaims(post.postId);
    service.cancelClaim(post.postId);
    runner.check(service.listPosts(PostFilter{"Live", "", ""}).size() == 1,
                 "cancelClaim moves post back to Live");
    service.undo();
    std::shared_ptr<FoodPost> restored = service.listPosts(PostFilter{"", "", ""})[0];
    runner.check(restored->stateName() == "Reserved" && restored->claimedBy &&
                     restored->claimedBy->id == r1,
                 "Undo cancel restores Reserved state and previous winner");

    // 3. Refuse undo cancel when post is no longer Live without a new winner.
    PostResult post2 = service.postFood(donorId, data);
    service.requestClaim(post2.postId, r1);
    service.resolveClaims(post2.postId);
    service.cancelClaim(post2.postId);
    service.requestClaim(post2.postId, r2);
    service.resolveClaims(post2.postId); // post2 now has a new winner
    service.undo(); // undoes second resolve -> post2 is Live again, top of stack is now CancelClaim
    // Wait: re-claim & resolve puts Reserved again, so undo cancel must be refused!
    service.resolveClaims(post2.postId);
    // Cancel another post, let it expire, then verify undo cancel is refused.
    PostResult post3 = service.postFood(donorId, data);
    service.requestClaim(post3.postId, r1);
    service.resolveClaims(post3.postId);
    service.cancelClaim(post3.postId);
    service.advanceTime(250);
    bool threwRefused = false;
    try {
        service.undo();
    } catch (const InvalidActionError&) {
        threwRefused = true;
    }
    runner.check(threwRefused, "Undo cancel is refused after post expires");

    // 4. Protocol UNDO command works cleanly.
    CommandRouter router;
    router.handleLine("REGISTER_DONOR|D|D|Maadi|0|0|1");
    router.handleLine("REGISTER_RECEIVER|R|CHARITY|Maadi|1|1|Maadi|bakery");
    router.handleLine("POST_FOOD|1|bakery|Bread|5|loaves|120|gluten|0");
    router.handleLine("REQUEST_CLAIM|1|2");
    router.handleLine("RESOLVE_CLAIMS|1");
    std::vector<std::string> undoRes = router.handleLine("UNDO");
    runner.check(undoRes[0] == "OK" && undoRes[1] == "END", "Protocol UNDO returns OK and END");

    return runner.failures();
}
