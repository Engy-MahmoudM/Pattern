#include <iostream>
#include <string>
#include <vector>

#include "common/errors.h"
#include "models/food_post.h"
#include "patterns/facade/surplus_service.h"

static void printInbox(const std::string& label,
                       const std::vector<std::string>& lines) {
    std::cout << "  Inbox[" << label << "] (" << lines.size() << "): ";
    if (lines.empty()) {
        std::cout << "(empty)\n";
    } else {
        std::cout << lines.back() << "\n";
    }
}

int main() {
    SurplusService service;

    std::cout << "=== 1. Register 2 donors and 4 receivers ===\n";
    int d1 = service.registerDonor("Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 0, 0, true);
    int d2 = service.registerDonor("Nile Hotel", "Nile Hotel Cairo", "Zamalek", 10, 10, true);
    int r1 = service.registerReceiver(
        "Hope Charity", ReceiverType::CHARITY, "Maadi", 12, 12,
        {"Maadi"}, {"cooked", "bakery"});
    int r2 = service.registerReceiver(
        "Maadi Shelter", ReceiverType::CHARITY, "Maadi", 2, 1,
        {"Maadi"}, {"cooked", "bakery"});
    int r3 = service.registerReceiver(
        "Omar", ReceiverType::INDIVIDUAL, "Maadi", 5, 5,
        {"Maadi"}, {"cooked"});
    int r4 = service.registerReceiver(
        "Nadia", ReceiverType::INDIVIDUAL, "Zamalek", 11, 11,
        {"Zamalek"}, {"bakery", "produce"});
    std::cout << "Registered donors " << d1 << ", " << d2
              << " and receivers " << r1 << ", " << r2 << ", " << r3 << ", " << r4 << "\n";

    std::cout << "\n=== 2. Post cooked food with past expiry (chain rejection) ===\n";
    PostData expiredCooked{"cooked", "Pasta trays", "trays", "", 8, -10, 0, 0, {"gluten"}, true};
    PostResult badRes = service.postFood(d1, expiredCooked);
    std::cout << "ok=" << badRes.ok << ", reason=" << badRes.reason << "\n";

    std::cout << "\n=== 3. Post valid cooked food (Observer filtering) ===\n";
    PostData validCooked{"cooked", "Hot rice & chicken", "meals", "", 15, 180, 0, 0, {"none"}, true};
    PostResult post1 = service.postFood(d1, validCooked);
    std::cout << "Created post #" << post1.postId << "\n";
    printInbox("Hope Charity (Maadi/cooked)", service.getInbox(r1));
    printInbox("Maadi Shelter (Maadi/cooked)", service.getInbox(r2));
    printInbox("Omar (Maadi/cooked)", service.getInbox(r3));
    printInbox("Nadia (Zamalek/bakery)", service.getInbox(r4));

    std::cout << "\n=== 4. Three claims resolved with FIRST_COME ===\n";
    service.requestClaim(post1.postId, r1);
    service.advanceTime(2);
    service.requestClaim(post1.postId, r2);
    service.advanceTime(2);
    service.requestClaim(post1.postId, r3);
    service.setStrategy("FIRST_COME");
    std::cout << "FIRST_COME winner ID: " << service.resolveClaims(post1.postId) << "\n";

    std::cout << "\n=== 5. Repeat on post #2 with CLOSEST_FIRST ===\n";
    PostResult post2 = service.postFood(d1, validCooked);
    service.requestClaim(post2.postId, r1);
    service.advanceTime(2);
    service.requestClaim(post2.postId, r2);
    service.advanceTime(2);
    service.requestClaim(post2.postId, r3);
    service.setStrategy("CLOSEST_FIRST");
    std::cout << "CLOSEST_FIRST winner ID: " << service.resolveClaims(post2.postId) << "\n";

    std::cout << "\n=== 6. Winner cancels; post returns to Live ===\n";
    service.cancelClaim(post2.postId);
    std::cout << "Post #2 state: " << service.listPosts(PostFilter{"", "", ""})[1]->stateName() << "\n";
    printInbox("Omar after cancel", service.getInbox(r3));

    std::cout << "\n=== 7. Advance clock past expiry; late claim refused ===\n";
    service.advanceTime(200);
    std::cout << "Post #2 state after clock advance: "
              << service.listPosts(PostFilter{"", "", ""})[1]->stateName() << "\n";
    try {
        service.requestClaim(post2.postId, r1);
    } catch (const InvalidActionError& ex) {
        std::cout << "Late claim refused: " << ex.what() << "\n";
    }

    std::cout << "\n=== 8. Confirm pickup on another post and print history ===\n";
    PostData bakeryPost{"bakery", "20 croissants", "pieces", "", 20, 600, 0, 0, {"gluten", "dairy"}, false};
    PostResult post3 = service.postFood(d2, bakeryPost);
    service.requestClaim(post3.postId, r4);
    service.resolveClaims(post3.postId);
    service.confirmPickup(post3.postId);
    std::vector<std::string> history = service.getHistory(post3.postId);
    for (std::size_t i = 0; i < history.size(); ++i) {
        std::cout << "  History: " << history[i] << "\n";
    }

    std::cout << "\n=== 9. (Tier 2) Add delivery, then undo a cancel ===\n";
    PostData tier2Post{"cooked", "Soup pots", "pots", "", 5, 240, 0, 0, {"none"}, true};
    PostResult post4 = service.postFood(d2, tier2Post);
    service.addPickupOption(post4.postId, "DELIVERY");
    std::cout << "Pickup service: " << service.getPickupDescription(post4.postId)
              << " (effort=" << service.getPickupEffort(post4.postId) << ")\n";
    service.requestClaim(post4.postId, r1);
    service.resolveClaims(post4.postId);
    service.cancelClaim(post4.postId);
    service.undo();
    std::cout << "After undo cancel, post #4 state: "
              << service.listPosts(PostFilter{"", "", ""})[3]->stateName() << "\n";

    std::cout << "\n=== 10. Impact summary ===\n";
    std::vector<SummaryStat> stats = service.getSummary();
    for (std::size_t i = 0; i < stats.size(); ++i) {
        std::cout << "  " << stats[i].name << " = " << stats[i].value << "\n";
    }
    return 0;
}
