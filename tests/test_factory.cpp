#include <memory>
#include <string>
#include "test_helper.hpp"
#include "common/errors.hpp"
#include "models/food_post.hpp"
#include "models/users.hpp"
#include "patterns/factory/post_factory.hpp"
using namespace std;

static PostData makeData(const string& type) {
    PostData data;
    data.postType = type;
    data.title = "test food";
    data.quantity = 10;
    data.minutesUntilExpiry = 120;
    return data;
}

static void checkType(const PostFactory& factory, const shared_ptr<Donor>& donor,
                      const string& type, int expectedShelf, const string& expectedUnit) {
    shared_ptr<FoodPost> post = factory.createPost(1, donor, makeData(type), 0);
    check(post->typeName() == type, type + ": typeName() matches");
    check(post->maxShelfMinutes() == expectedShelf, type + ": shelf life is " + to_string(expectedShelf));
    check(post->unit() == expectedUnit, type + ": default unit is " + expectedUnit);
}

int main() {
    PostFactory factory;
    shared_ptr<Donor> donor = make_shared<Donor>(1, "Mona", "Cairo Bakery", "Maadi", 2, 3, true);

    checkType(factory, donor, "cooked", 360, "portions");
    checkType(factory, donor, "bakery", 1440, "pieces");
    checkType(factory, donor, "packaged", 4320, "packs");
    checkType(factory, donor, "produce", 2880, "kg");

    shared_ptr<FoodPost> produce = factory.createPost(2, donor, makeData("produce"), 0);
    check(!produce->needsAllergenList(), "produce does not need an allergen list");
    check(produce->describe() == "Produce 'test food' (10 kg)", "describe() comes from the product class");

    string message;
    try {
        factory.createPost(3, donor, makeData("soup"), 0);
    } catch (const ValidationError& error) {
        message = error.what();
    }
    check(message == "Unknown post type: soup", "unknown type throws ValidationError with a clear message");
    return testResult();
}
