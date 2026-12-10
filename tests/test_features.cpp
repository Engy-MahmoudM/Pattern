#include "models/food_post.h"
#include "patterns/facade/surplus_service.h"
#include "test_helper.h"

static std::string findStat(const std::vector<SummaryStat>& stats,
                            const std::string& name) {
    for (std::size_t i = 0; i < stats.size(); ++i) {
        if (stats[i].name == name) {
            return stats[i].value;
        }
    }
    return "";
}

int main() {
    TestRunner runner;
    SurplusService service;

    int d1 = service.registerDonor("Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 0, 0, true);
    int d2 = service.registerDonor("Nile Hotel", "Nile Hotel Cairo", "Zamalek", 20, 20, true);
    int maadiR = service.registerReceiver(
        "Maadi Charity", ReceiverType::CHARITY, "Maadi", 1, 1, {"Maadi"}, {"bakery"});
    int zamalekR = service.registerReceiver(
        "Zamalek User", ReceiverType::INDIVIDUAL, "Zamalek", 20, 20, {"Zamalek"}, {"bakery"});

    PostData p1Data{"bakery", "Croissants", "pieces", "", 15, 60, 0, 0, {"gluten"}, false};
    PostResult p1 = service.postFood(d1, p1Data);
    runner.check(service.getInbox(maadiR).size() == 1 && service.getInbox(zamalekR).empty(),
                 "Before urgency, only Maadi subscriber receives PostLive");

    // Advance 35 min -> 25 min left -> triggers F13 urgency.
    service.setStrategy("FIRST_COME");
    service.advanceTime(35);
    std::vector<std::shared_ptr<FoodPost>> posts = service.listPosts(PostFilter{"", "", ""});
    runner.check(posts[0]->urgent, "F13 marks post urgent when <= 30 minutes remain");
    runner.check(service.getInbox(zamalekR).size() == 1,
                 "F13 urgent alert reaches Zamalek subscriber ignoring area filter");
    runner.check(service.getStrategyName() == "CLOSEST_FIRST",
                 "F13 switches active pickup rule to CLOSEST_FIRST");

    // Pick up p1, expire a second post from d2, check F17 summary including per-donor stats.
    service.requestClaim(p1.postId, maadiR);
    service.resolveClaims(p1.postId);
    service.confirmPickup(p1.postId);

    PostData p2Data{"bakery", "Rolls", "pieces", "", 10, 40, 0, 0, {"gluten"}, false};
    service.postFood(d2, p2Data);
    service.advanceTime(45);

    std::vector<SummaryStat> stats = service.getSummary();
    runner.check(findStat(stats, "meals_saved") == "15" &&
                     findStat(stats, "posts_expired") == "1",
                 "F17 reports total meals saved and expired posts");
    runner.check(findStat(stats, "donor_Cairo Bakery") == "meals_saved=15,expired=0" &&
                     findStat(stats, "donor_Nile Hotel") == "meals_saved=0,expired=1",
                 "F17 reports per-donor impact summary");

    return runner.failures();
}
