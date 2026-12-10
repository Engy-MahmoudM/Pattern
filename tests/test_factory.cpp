#include "common/errors.h"
#include "models/food_post.h"
#include "models/post_data.h"
#include "models/users.h"
#include "patterns/factory/post_factory.h"
#include "test_helper.h"

int main() {
    TestRunner runner;
    PostFactory factory;
    std::shared_ptr<Donor> donor = std::make_shared<Donor>(
        1, "Nile Hotel", "Nile Hotel Cairo", "Zamalek", 10, 12, true);

    PostData cookedData;
    cookedData.postType = "cooked";
    cookedData.title = "Chicken trays";
    cookedData.unit = "trays";
    cookedData.quantity = 10;
    cookedData.minutesUntilExpiry = 180;
    std::shared_ptr<FoodPost> cooked = factory.createPost(1, donor, cookedData, 0);
    runner.check(cooked->maxShelfMinutes() == 360 && !cooked->describe().empty(),
                 "Factory creates CookedMeal with 360 min shelf life");

    PostData bakeryData = cookedData;
    bakeryData.postType = "bakery";
    bakeryData.title = "Croissants";
    std::shared_ptr<FoodPost> bakery = factory.createPost(2, donor, bakeryData, 0);
    runner.check(bakery->maxShelfMinutes() == 1440 && !bakery->describe().empty(),
                 "Factory creates BakeryItem with 1440 min shelf life");

    PostData packagedData = cookedData;
    packagedData.postType = "packaged";
    packagedData.title = "Juice boxes";
    std::shared_ptr<FoodPost> packaged = factory.createPost(3, donor, packagedData, 0);
    runner.check(packaged->maxShelfMinutes() == 4320 && !packaged->describe().empty(),
                 "Factory creates PackagedFood with 4320 min shelf life");

    PostData produceData = cookedData;
    produceData.postType = "produce";
    produceData.title = "Apples";
    std::shared_ptr<FoodPost> produce = factory.createPost(4, donor, produceData, 0);
    runner.check(produce->maxShelfMinutes() == 2880 && !produce->describe().empty(),
                 "Factory creates Produce with 2880 min shelf life");

    PostData badData = cookedData;
    badData.postType = "frozen";
    bool threwValidation = false;
    std::string errorMessage;
    try {
        factory.createPost(5, donor, badData, 0);
    } catch (const ValidationError& ex) {
        threwValidation = true;
        errorMessage = ex.what();
    }
    runner.check(threwValidation && errorMessage.find("frozen") != std::string::npos,
                 "Factory throws ValidationError with clear message for unknown type");

    return runner.failures();
}
