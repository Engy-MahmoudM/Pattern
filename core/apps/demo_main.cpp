// Scripted console demo (F12): runs the full flow of spec section 16 through the Facade only.
// Like the protocol layer, it includes no factory, chain, state, observer or strategy header.
#include <iostream>
#include <string>
#include <vector>
#include "common/errors.h"
#include "patterns/facade/surplus_service.h"

// Ids of the sample users, so each demo step can refer to them by name.
struct DemoUsers {
    int bakery;
    int hotel;
    int hope;
    int foodBank;
    int sara;
    int omar;
};

static std::vector<std::string> splitList(const std::string& a, const std::string& b) {
    std::vector<std::string> list;
    list.push_back(a);
    if (!b.empty()) {
        list.push_back(b);
    }
    return list;
}

static PostData cooked(const std::string& title, int quantity, int minutesUntilExpiry) {
    PostData data;
    data.postType = "cooked";
    data.title = title;
    data.quantity = quantity;
    data.minutesUntilExpiry = minutesUntilExpiry;
    data.allergens.push_back("none");
    return data;
}

static void heading(const std::string& text) {
    std::cout << "\n=== " << text << " ===\n";
}

static void printInbox(const SurplusService& service, int userId, const std::string& name) {
    std::vector<std::string> inbox = service.getInbox(userId);
    std::cout << "  " << name << " inbox (" << inbox.size() << "):\n";
    for (const std::string& message : inbox) {
        std::cout << "    " << message << "\n";
    }
}

// Step 1: same sample data as the GUI's "Load demo data" button. Registering also subscribes.
static DemoUsers registerSampleUsers(SurplusService& service) {
    DemoUsers users;
    users.bakery = service.registerDonor("Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 2, 3, true);
    users.hotel = service.registerDonor("Nile Hotel", "Nile Hotel Group", "Zamalek", 10, 10, true);
    users.hope = service.registerReceiver("Hope Kitchen", ReceiverType::CHARITY, "Zamalek", 9, 9,
                                          splitList("Zamalek", "Maadi"), splitList("cooked", "bakery"));
    users.foodBank = service.registerReceiver("Maadi Food Bank", ReceiverType::CHARITY, "Maadi", 3, 3,
                                              splitList("Maadi", ""), splitList("bakery", "packaged"));
    users.sara = service.registerReceiver("Sara", ReceiverType::INDIVIDUAL, "Zamalek", 11, 10,
                                          splitList("Zamalek", ""), splitList("cooked", ""));
    users.omar = service.registerReceiver("Omar", ReceiverType::INDIVIDUAL, "Dokki", 6, 6,
                                          splitList("Dokki", ""), splitList("cooked", "bakery"));
    std::cout << "Registered " << service.listUsers().size() << " users (2 donors, 4 receivers)\n";
    return users;
}

// Three receivers ask one minute apart, so first-come and closest-first differ.
static void threeClaims(SurplusService& service, int postId, const DemoUsers& users) {
    service.requestClaim(postId, users.omar);
    service.advanceTime(1);
    service.requestClaim(postId, users.sara);
    service.advanceTime(1);
    service.requestClaim(postId, users.hope);
    std::cout << "  Omar, then Sara, then Hope Kitchen requested post #" << postId << "\n";
}

static void printWinner(const SurplusService& service, int postId) {
    PostFilter all;
    for (const PostSummary& post : service.listPosts(all)) {
        if (post.id == postId) {
            std::cout << "  Rule " << service.getStrategyName() << " -> post #" << postId << " is " << post.state;
            if (post.winnerName != "-") {
                std::cout << " for " << post.winnerName;
            }
            std::cout << "\n";
        }
    }
}

// Steps 2-3: one rejected and one accepted post. Returns the accepted post's id.
static int demoPosting(SurplusService& service, const DemoUsers& users) {
    heading("2. Unsafe post is rejected by the safety chain");
    PostResult rejected = service.postFood(users.hotel, cooked("Yesterday's soup", 5, -30));
    std::cout << "  Rejected: " << rejected.reason << "\n";

    heading("3. Valid post: only matching receivers are alerted");
    int first = service.postFood(users.hotel, cooked("Rice and chicken", 20, 300)).postId;
    printInbox(service, users.hope, "Hope Kitchen");
    printInbox(service, users.sara, "Sara");
    printInbox(service, users.omar, "Omar (Dokki, not alerted)");
    return first;
}

// Steps 4-6: two strategies give two different winners, then the winner cancels.
// Returns the id of the second post (Live again after the cancel).
static int demoClaims(SurplusService& service, const DemoUsers& users, int first) {
    heading("4. Three claims, resolved FIRST_COME");
    threeClaims(service, first, users);
    service.resolveClaims(first);
    printWinner(service, first);

    heading("5. Same claims on a second post, resolved CLOSEST_FIRST");
    int second = service.postFood(users.hotel, cooked("Lentil soup", 8, 120)).postId;
    service.setStrategy("CLOSEST_FIRST");
    threeClaims(service, second, users);
    service.resolveClaims(second);
    printWinner(service, second);

    heading("6. The winner cancels: post is Live again, receivers alerted");
    service.cancelClaim(second);
    printWinner(service, second);
    printInbox(service, users.sara, "Sara");
    return second;
}

// Step 7: the clock passes the second post's expiry; a late claim is refused.
static void demoExpiry(SurplusService& service, const DemoUsers& users, int second) {
    heading("7. Clock passes the expiry time");
    service.advanceTime(150);
    std::cout << "  Clock is now " << service.getClock() << " minutes\n";
    printWinner(service, second);
    printInbox(service, users.hotel, "Nile Hotel (donor)");
    try {
        service.requestClaim(second, users.hope);
    } catch (const InvalidActionError& error) {
        std::cout << "  Late claim refused: " << error.what() << "\n";
    }
}

static void printHistory(const SurplusService& service, int postId) {
    for (const std::string& line : service.getHistory(postId)) {
        std::cout << "  " << line << "\n";
    }
}

// Step 9 (Tier 2): Decorator adds delivery; Command undoes a cancel.
static void demoTier2(SurplusService& service, const DemoUsers& users) {
    heading("9. (Tier 2) Add delivery, then undo a cancel");
    int third = service.postFood(users.bakery, cooked("Spinach pies", 15, 200)).postId;
    service.requestClaim(third, users.foodBank);
    service.resolveClaims(third);
    service.addOption(third, "DELIVERY");
    service.cancelClaim(third);
    service.undo();
    printHistory(service, third);
}

// Steps 8 and 10: pickup with its history, then the impact summary.
static void demoPickupAndSummary(SurplusService& service, const DemoUsers& users, int first) {
    heading("8. Pickup confirmed on the first post");
    service.confirmPickup(first);
    printHistory(service, first);
    demoTier2(service, users);
    heading("10. Impact summary");
    for (const SummaryStat& stat : service.getSummary()) {
        std::cout << "  " << stat.name << ": " << stat.value << "\n";
    }
}

static void runDemo(SurplusService& service) {
    heading("1. Register donors and receivers");
    DemoUsers users = registerSampleUsers(service);
    int first = demoPosting(service, users);
    int second = demoClaims(service, users, first);
    demoExpiry(service, users, second);
    demoPickupAndSummary(service, users, first);
}

int main() {
    SurplusService service;
    try {
        runDemo(service);
        return 0;
    } catch (const std::runtime_error& error) {
        std::cout << "Demo stopped with an error: " << error.what() << "\n";
        return 1;
    }
}
