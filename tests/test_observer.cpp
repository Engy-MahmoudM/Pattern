// Step 7 test: only matching receivers get PostLive, unsubscribing stops messages,
// urgent posts ignore the area filter, donors hear only about their own posts, and a
// test-only CountingObserver works without any change to PostBoard.
#include <memory>
#include <string>
#include <vector>
#include "test_helper.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/observer/post_board.h"

// Test-only Concrete Observer: counts every event it receives.
class CountingObserver : public Observer {
public:
    CountingObserver() : count(0) {}
    bool wants(EventType, const FoodPost&) const override { return true; }
    void update(EventType, const FoodPost&) override { count = count + 1; }
    int count;
};

static std::vector<std::string> listOf(const std::string& value) {
    std::vector<std::string> list;
    list.push_back(value);
    return list;
}

static std::shared_ptr<FoodPost> bakeryPost(int id, const std::shared_ptr<Donor>& donor) {
    PostData data;
    data.title = "croissants";
    data.quantity = 20;
    data.minutesUntilExpiry = 600;
    data.area = "Maadi";
    return std::make_shared<BakeryItem>(id, donor, data, 0);
}

int main() {
    std::shared_ptr<Donor> bakery = std::make_shared<Donor>(1, "Mona", "Cairo Bakery", "Maadi", 2, 3, true);
    std::shared_ptr<Donor> hotel = std::make_shared<Donor>(2, "Adel", "Nile Hotel", "Zamalek", 10, 10, true);
    std::shared_ptr<Receiver> sara = std::make_shared<Receiver>(
        3, "Sara", ReceiverType::INDIVIDUAL, "Maadi", 2, 4, listOf("Maadi"), listOf("bakery"));
    std::shared_ptr<Receiver> omar = std::make_shared<Receiver>(
        4, "Omar", ReceiverType::INDIVIDUAL, "Dokki", 6, 6, listOf("Dokki"), listOf("bakery"));
    std::shared_ptr<Receiver> hope = std::make_shared<Receiver>(
        5, "Hope Kitchen", ReceiverType::CHARITY, "Maadi", 8, 8, listOf("Maadi"), listOf("cooked"));

    PostBoard board;
    board.subscribe(bakery);
    board.subscribe(hotel);
    board.subscribe(sara);
    board.subscribe(omar);
    board.subscribe(hope);
    board.subscribe(sara);   // repeat is ignored
    check(board.observerCount() == 5, "subscribing twice does not add a duplicate");

    std::shared_ptr<FoodPost> post = bakeryPost(1, bakery);
    board.publishEvent(EventType::PostLive, *post);
    check(sara->inbox().size() == 1, "matching receiver (area + type) gets PostLive");
    check(omar->inbox().empty(), "receiver in another area does not get PostLive");
    check(hope->inbox().empty(), "receiver wanting another food type does not get PostLive");
    check(bakery->inbox().empty(), "donor is not told about its own PostLive");
    check(sara->inbox()[0].find("[PostLive] Post #1") == 0, "message names the event and the post");

    board.publishEvent(EventType::PostUrgent, *post);
    check(omar->inbox().size() == 1, "PostUrgent ignores the area filter");
    check(hope->inbox().empty(), "PostUrgent still respects the food type");

    board.publishEvent(EventType::PostExpired, *post);
    check(bakery->inbox().size() == 1, "donor is told when its own post expires");
    check(hotel->inbox().empty(), "other donors are not told");

    board.unsubscribe(sara);
    board.publishEvent(EventType::PostLive, *post);
    check(sara->inbox().size() == 2, "unsubscribed receiver gets no more messages");

    std::shared_ptr<CountingObserver> counter = std::make_shared<CountingObserver>();
    board.subscribe(counter);
    board.publishEvent(EventType::PostLive, *post);
    board.publishEvent(EventType::PostPickedUp, *post);
    check(counter->count == 2, "CountingObserver works without changing PostBoard");
    return testResult();
}
