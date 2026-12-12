#include <memory>
#include <string>
#include <vector>
#include "test_helper.hpp"
#include "models/food_post.hpp"
#include "models/users.hpp"
#include "patterns/observer/post_board.hpp"
using namespace std;

// Test-only Concrete Observer: counts every event it receives.
class CountingObserver : public Observer {
public:
    CountingObserver() : count(0) {}
    bool wants(EventType, const FoodPost&) const override { return true; }
    void update(EventType, const FoodPost&) override { count = count + 1; }
    int count;
};

static vector<string> listOf(const string& value) {
    vector<string> list;
    list.push_back(value);
    return list;
}

static shared_ptr<FoodPost> bakeryPost(int id, const shared_ptr<Donor>& donor) {
    PostData data;
    data.title = "croissants";
    data.quantity = 20;
    data.minutesUntilExpiry = 600;
    data.area = "Maadi";
    return make_shared<BakeryItem>(id, donor, data, 0);
}

int main() {
    shared_ptr<Donor> bakery = make_shared<Donor>(1, "Mona", "Cairo Bakery", "Maadi", 2, 3, true);
    shared_ptr<Donor> hotel = make_shared<Donor>(2, "Adel", "Nile Hotel", "Zamalek", 10, 10, true);
    shared_ptr<Receiver> sara = make_shared<Receiver>(
        3, "Sara", ReceiverType::INDIVIDUAL, "Maadi", 2, 4, listOf("Maadi"), listOf("bakery"));
    shared_ptr<Receiver> omar = make_shared<Receiver>(
        4, "Omar", ReceiverType::INDIVIDUAL, "Dokki", 6, 6, listOf("Dokki"), listOf("bakery"));
    shared_ptr<Receiver> hope = make_shared<Receiver>(
        5, "Hope Kitchen", ReceiverType::CHARITY, "Maadi", 8, 8, listOf("Maadi"), listOf("cooked"));

    PostBoard board;
    board.subscribe(bakery);
    board.subscribe(hotel);
    board.subscribe(sara);
    board.subscribe(omar);
    board.subscribe(hope);
    board.subscribe(sara);
    check(board.observerCount() == 5, "subscribing twice does not add a duplicate");

    shared_ptr<FoodPost> post = bakeryPost(1, bakery);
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

    shared_ptr<CountingObserver> counter = make_shared<CountingObserver>();
    board.subscribe(counter);
    board.publishEvent(EventType::PostLive, *post);
    board.publishEvent(EventType::PostPickedUp, *post);
    check(counter->count == 2, "CountingObserver works without changing PostBoard");
    return testResult();
}
