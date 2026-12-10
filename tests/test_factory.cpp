// Step 4 test: the Factory builds every food type with the right shelf life,
// and rejects an unknown type with a clear message.
#include <memory>
#include <string>
#include "test_helper.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/factory/post_factory.h"

static PostData makeData(const std::string& type) {
    PostData data;
    data.postType = type;
    data.title = "test food";
    data.quantity = 10;
    data.minutesUntilExpiry = 120;
    return data;
}

static void checkType(const PostFactory& factory, const std::shared_ptr<Donor>& donor,
                      const std::string& type, int expectedShelf, const std::string& expectedUnit) {
    std::shared_ptr<FoodPost> post = factory.createPost(1, donor, makeData(type), 0);
    check(post->typeName() == type, type + ": typeName() matches");
    check(post->maxShelfMinutes() == expectedShelf, type + ": shelf life is " + std::to_string(expectedShelf));
    check(post->unit() == expectedUnit, type + ": default unit is " + expectedUnit);
}

int main() {
    PostFactory factory;
    std::shared_ptr<Donor> donor = std::make_shared<Donor>(1, "Mona", "Cairo Bakery", "Maadi", 2, 3, true);

    checkType(factory, donor, "cooked", 360, "portions");
    checkType(factory, donor, "bakery", 1440, "pieces");
    checkType(factory, donor, "packaged", 4320, "packs");
    checkType(factory, donor, "produce", 2880, "kg");

    std::shared_ptr<FoodPost> produce = factory.createPost(2, donor, makeData("produce"), 0);
    check(!produce->needsAllergenList(), "produce does not need an allergen list");
    check(produce->describe() == "Produce 'test food' (10 kg)", "describe() comes from the product class");

    std::string message;
    try {
        factory.createPost(3, donor, makeData("soup"), 0);
    } catch (const ValidationError& error) {
        message = error.what();
    }
    check(message == "Unknown post type: soup", "unknown type throws ValidationError with a clear message");
    return testResult();
}
