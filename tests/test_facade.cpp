// Step 9 test: the full flow through the Facade only. This file includes no
// factory, chain, state, observer or strategy header, which proves the Facade hides them.
#include <string>
#include <vector>
#include "test_helper.h"
#include "common/errors.h"
#include "patterns/facade/surplus_service.h"

static std::vector<std::string> listOf(const std::string& value) {
    std::vector<std::string> list;
    list.push_back(value);
    return list;
}

static PostData cookedData(const std::string& title, int minutesUntilExpiry) {
    PostData data;
    data.postType = "cooked";
    data.title = title;
    data.quantity = 10;
    data.minutesUntilExpiry = minutesUntilExpiry;
    data.allergens.push_back("none");
    return data;
}

static bool inboxHas(const SurplusService& service, int userId, const std::string& text) {
    for (const std::string& message : service.getInbox(userId)) {
        if (message.find(text) != std::string::npos) {
            return true;
        }
    }
    return false;
}

int main() {
    SurplusService service;
    int hotel = service.registerDonor("Nile Hotel", "Nile Hotel Group", "Zamalek", 10, 10, true);
    int shady = service.registerDonor("Shady Shop", "Shady Shop", "Dokki", 6, 6, false);
    int hope = service.registerReceiver("Hope Kitchen", ReceiverType::CHARITY, "Zamalek", 9, 9,
                                        listOf("Zamalek"), listOf("cooked"));
    int sara = service.registerReceiver("Sara", ReceiverType::INDIVIDUAL, "Zamalek", 11, 10,
                                        listOf("Zamalek"), listOf("cooked"));
    int omar = service.registerReceiver("Omar", ReceiverType::INDIVIDUAL, "Dokki", 6, 6,
                                        listOf("Dokki"), listOf("cooked"));
    check(hotel == 1 && omar == 5 && service.listUsers().size() == 5, "users get ids 1..5 and are listed");

    PostResult late = service.postFood(hotel, cookedData("old soup", -10));
    check(!late.ok && late.reason.find("past") != std::string::npos, "expired food is rejected with a reason");
    PostResult unverified = service.postFood(shady, cookedData("pasta", 120));
    check(!unverified.ok && unverified.reason == "Donor is not verified", "unverified donor is rejected");
    check(service.listPosts(PostFilter()).empty(), "rejected posts are not stored");

    PostResult first = service.postFood(hotel, cookedData("rice and chicken", 300));
    check(first.ok && first.postId == 1, "valid post is accepted with id 1");
    check(service.getInbox(hope).size() == 1 && service.getInbox(sara).size() == 1, "matching receivers get PostLive");
    check(service.getInbox(omar).empty(), "receiver in another area gets no PostLive");

    service.requestClaim(first.postId, omar);
    service.advanceTime(1);
    service.requestClaim(first.postId, sara);
    service.advanceTime(1);
    service.requestClaim(first.postId, hope);
    check(service.resolveClaims(first.postId) == omar, "FIRST_COME gives the post to Omar (asked first)");
    check(inboxHas(service, omar, "[PostReserved]") && inboxHas(service, hotel, "[PostReserved]"),
          "winner and donor are told about the reservation");

    service.setStrategy("CLOSEST_FIRST");
    check(service.getStrategyName() == "CLOSEST_FIRST", "strategy can be swapped by name");
    PostResult second = service.postFood(hotel, cookedData("lentil soup", 120));
    service.requestClaim(second.postId, omar);
    service.requestClaim(second.postId, sara);
    service.requestClaim(second.postId, hope);
    check(service.resolveClaims(second.postId) == sara, "CLOSEST_FIRST gives the second post to Sara");

    service.cancelClaim(second.postId);
    PostFilter liveOnly;
    liveOnly.state = "Live";
    check(service.listPosts(liveOnly).size() == 1, "after cancel the post is Live again");
    check(inboxHas(service, hope, "[ClaimCancelled]"), "receivers are alerted again after a cancel");

    try {
        service.cancelClaim(second.postId);
        check(false, "cancel on a Live post should throw");
    } catch (const InvalidActionError& error) {
        check(std::string(error.what()) == "Cannot cancel claim: post is Live", "illegal action throws InvalidActionError");
    }
    try {
        service.requestClaim(99, omar);
        check(false, "unknown post should throw");
    } catch (const NotFoundError&) {
        check(true, "unknown post id throws NotFoundError");
    }
    try {
        service.setStrategy("RANDOM");
        check(false, "unknown strategy should throw");
    } catch (const ValidationError&) {
        check(true, "unknown strategy name throws ValidationError");
    }

    service.advanceTime(200);   // clock 202: second post (expires 122) expires, first (301) does not
    check(service.listPosts(liveOnly).empty() && inboxHas(service, hotel, "[PostExpired]"),
          "advancing the clock expires the post and tells the donor");
    try {
        service.requestClaim(second.postId, hope);
        check(false, "late claim should throw");
    } catch (const InvalidActionError& error) {
        check(std::string(error.what()) == "Cannot claim: post is Expired", "a late claim is refused");
    }

    service.confirmPickup(first.postId);
    std::vector<std::string> history = service.getHistory(first.postId);
    check(history.back() == "Picked up by Omar", "pickup is confirmed and written in the history");
    std::vector<SummaryStat> stats = service.getSummary();
    check(stats.back().name == "mealsSaved" && stats.back().value == 10, "summary counts the food picked up");
    check(service.getClock() == 202, "clock shows the simulated time");
    return testResult();
}
