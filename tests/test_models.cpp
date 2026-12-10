// Step 3 test: create users and posts, store posts in the repository and find them.
#include <memory>
#include "test_helper.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "models/users.h"
#include "repository/post_repository.h"

static PostData bakeryData() {
    PostData data;
    data.postType = "bakery";
    data.title = "20 croissants";
    data.quantity = 20;
    data.minutesUntilExpiry = 600;
    data.area = "Maadi";
    data.allergens.push_back("gluten");
    return data;
}

int main() {
    std::shared_ptr<Donor> donor = std::make_shared<Donor>(1, "Mona", "Cairo Bakery", "Maadi", 2, 3, true);
    std::vector<std::string> areas;
    areas.push_back("Maadi");
    std::vector<std::string> types;   // empty = any type
    std::shared_ptr<Receiver> sara =
        std::make_shared<Receiver>(2, "Sara", ReceiverType::INDIVIDUAL, "Maadi", 2, 4, areas, types);

    check(donor->businessName() == "Cairo Bakery" && donor->isVerified(), "donor keeps its data");
    check(sara->wantsArea("Maadi") && !sara->wantsArea("Zamalek"), "receiver area filter works");
    check(sara->wantsType("produce"), "empty type list accepts any type");
    sara->addMessage("hello");
    check(sara->inbox().size() == 1, "inbox stores a message");

    std::shared_ptr<FoodPost> post = std::make_shared<BakeryItem>(1, donor, bakeryData(), 100);
    check(post->expiresAt() == 700, "expiry is now + minutesUntilExpiry");
    check(post->unit() == "pieces", "empty unit falls back to the type's default unit");
    check(post->describe() == "Bakery item '20 croissants' (20 pieces)", "describe() text");

    PostRepository repository;
    repository.add(post);
    check(repository.count() == 1, "repository stores the post");
    check(repository.findById(1) == post, "findById returns the same post");

    bool threw = false;
    try {
        repository.findById(99);
    } catch (const NotFoundError&) {
        threw = true;
    }
    check(threw, "unknown id throws NotFoundError");
    return testResult();
}
