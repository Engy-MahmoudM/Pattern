#include "models/food_post.h"
#include "models/post_data.h"
#include "models/users.h"
#include "patterns/factory/post_factory.h"
#include "patterns/observer/observer.h"
#include "patterns/observer/post_board.h"
#include "test_helper.h"

// Test-only Concrete Observer verifying PostBoard works with any new Observer.
class CountingObserver : public Observer {
public:
    bool wants(EventType event, const FoodPost&) const override {
        return event == EventType::PostLive;
    }

    void update(EventType, const FoodPost&) override {
        count = count + 1;
    }

    int count = 0;
};

int main() {
    TestRunner runner;
    PostFactory factory;
    PostBoard board;

    std::shared_ptr<Donor> donor = std::make_shared<Donor>(
        1, "Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 2, 3, true);
    std::shared_ptr<Receiver> matching = std::make_shared<Receiver>(
        2, "Maadi Charity", ReceiverType::CHARITY, "Maadi", 3, 4,
        std::vector<std::string>{"Maadi"}, std::vector<std::string>{"bakery"});
    std::shared_ptr<Receiver> otherArea = std::make_shared<Receiver>(
        3, "Zamalek User", ReceiverType::INDIVIDUAL, "Zamalek", 8, 9,
        std::vector<std::string>{"Zamalek"}, std::vector<std::string>{"bakery"});
    std::shared_ptr<CountingObserver> counter = std::make_shared<CountingObserver>();

    board.subscribe(donor);
    board.subscribe(matching);
    board.subscribe(otherArea);
    board.subscribe(counter);

    PostData data;
    data.postType = "bakery";
    data.title = "20 croissants";
    data.unit = "pieces";
    data.quantity = 20;
    data.minutesUntilExpiry = 600;
    std::shared_ptr<FoodPost> post = factory.createPost(10, donor, data, 0);

    board.publishEvent(EventType::PostLive, *post);
    runner.check(matching->inbox.size() == 1 && otherArea->inbox.empty(),
                 "Only matching receiver receives PostLive");
    runner.check(counter->count == 1,
                 "Custom CountingObserver works without changing PostBoard");

    board.publishEvent(EventType::PostUrgent, *post);
    runner.check(otherArea->inbox.size() == 1,
                 "PostUrgent ignores area filter for matching food type");

    post->claimedBy = matching;
    board.publishEvent(EventType::PostReserved, *post);
    runner.check(donor->inbox.size() == 1,
                 "Donor receives notification when own post is reserved");

    std::size_t beforeUnsub = matching->inbox.size();
    board.unsubscribe(matching);
    board.publishEvent(EventType::PostLive, *post);
    runner.check(matching->inbox.size() == beforeUnsub && counter->count == 2,
                 "Unsubscribed observer stops receiving events");

    return runner.failures();
}
