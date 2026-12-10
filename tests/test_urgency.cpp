// Step 15 test: urgency mode (F13) and the per-donor impact summary (F17), through the Facade only.
#include <string>
#include <vector>
#include "test_helper.h"
#include "patterns/facade/surplus_service.h"

static std::vector<std::string> listOf(const std::string& value) {
    std::vector<std::string> list;
    list.push_back(value);
    return list;
}

static PostData cooked(const std::string& title, int minutesUntilExpiry) {
    PostData data;
    data.postType = "cooked";
    data.title = title;
    data.quantity = 12;
    data.minutesUntilExpiry = minutesUntilExpiry;
    data.allergens.push_back("none");
    return data;
}

static int countMessages(const SurplusService& service, int userId, const std::string& text) {
    int count = 0;
    for (const std::string& message : service.getInbox(userId)) {
        if (message.find(text) != std::string::npos) {
            count = count + 1;
        }
    }
    return count;
}

static int statValue(const SurplusService& service, const std::string& name) {
    for (const SummaryStat& stat : service.getSummary()) {
        if (stat.name == name) {
            return stat.value;
        }
    }
    return -1;
}

int main() {
    SurplusService service;
    int hotel = service.registerDonor("Nile Hotel", "Nile Hotel Group", "Zamalek", 10, 10, true);
    int bakery = service.registerDonor("Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 2, 3, true);
    int sara = service.registerReceiver("Sara", ReceiverType::INDIVIDUAL, "Zamalek", 11, 10,
                                        listOf("Zamalek"), listOf("cooked"));
    int omar = service.registerReceiver("Omar", ReceiverType::INDIVIDUAL, "Dokki", 6, 6,
                                        listOf("Dokki"), listOf("cooked"));

    int soup = service.postFood(hotel, cooked("soup", 90)).postId;     // expires at 90
    int rice = service.postFood(hotel, cooked("rice", 300)).postId;    // expires at 300
    service.advanceTime(59);                                           // 31 minutes left
    PostFilter all;
    check(!service.listPosts(all)[0].urgent, "31 minutes left is not urgent yet");
    service.advanceTime(1);                                            // 30 minutes left
    check(service.listPosts(all)[0].urgent, "30 minutes left marks the post urgent");
    check(countMessages(service, omar, "[PostUrgent]") == 1, "urgent alert reaches a receiver in another area");
    check(countMessages(service, hotel, "[PostUrgent]") == 0, "donors do not get the urgent alert");
    check(service.getHistory(soup).back() == "Marked urgent: 30 minutes left", "urgency is written in the history");
    service.advanceTime(5);
    check(countMessages(service, omar, "[PostUrgent]") == 1, "the urgent alert is sent only once");

    // FIRST_COME is the chosen rule, but an urgent post goes to the closest receiver.
    service.requestClaim(soup, omar);
    service.advanceTime(1);
    service.requestClaim(soup, sara);
    check(service.resolveClaims(soup) == sara, "urgent post uses CLOSEST_FIRST (Sara), not first come (Omar)");
    check(service.getHistory(soup).back() == "Reserved for Sara (rule CLOSEST_FIRST)", "history names the urgent rule");
    service.requestClaim(rice, omar);
    service.requestClaim(rice, sara);
    check(service.resolveClaims(rice) == omar, "a normal post still uses FIRST_COME (Omar)");

    // Reserved posts are not marked urgent; they cannot be claimed anyway.
    service.advanceTime(200);                                          // clock 266: rice has 34 left
    service.advanceTime(10);                                           // 24 left, but Reserved
    check(!service.listPosts(all)[1].urgent, "a Reserved post is not marked urgent");

    // F17: per-donor impact summary.
    service.confirmPickup(rice);
    service.postFood(bakery, cooked("bread", 60));
    service.advanceTime(100);
    check(statValue(service, "mealsSaved: Nile Hotel") == 12, "meals saved per donor");
    check(statValue(service, "postsExpired: Nile Hotel") == 1, "expired posts per donor (the reserved soup)");
    check(statValue(service, "postsExpired: Cairo Bakery") == 1 && statValue(service, "mealsSaved: Cairo Bakery") == 0,
          "each donor gets their own numbers");
    check(statValue(service, "mealsSaved") == 12 && statValue(service, "expired") == 2, "overall numbers still add up");
    return testResult();
}
