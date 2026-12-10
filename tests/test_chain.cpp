// Step 6 test: one failing case per handler, one valid post, and a new
// PhotoCheck (defined only here) added with addToEnd without editing any validator.
#include <memory>
#include <string>
#include "test_helper.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/chain/validators.h"

// Test-only Concrete Handler: pretends a photo is missing when the title says so.
class PhotoCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int) const override {
        if (post.title() == "no photo") {
            return ValidationResult{false, "A photo is required"};
        }
        return ValidationResult{true, ""};
    }
};

static PostData validData() {
    PostData data;
    data.title = "rice trays";
    data.quantity = 20;
    data.minutesUntilExpiry = 240;
    data.allergens.push_back("none");
    return data;
}

static std::shared_ptr<Donor> donor(bool verified) {
    return std::make_shared<Donor>(1, "Mona", "Nile Hotel", "Zamalek", 10, 10, verified);
}

static std::string reasonFor(const PostData& data, bool verified) {
    std::shared_ptr<Validator> chain = buildDefaultChain();
    CookedMeal post(1, donor(verified), data, 0);
    return chain->check(post, 0).reason;
}

int main() {
    PostData data = validData();
    std::shared_ptr<Validator> chain = buildDefaultChain();
    CookedMeal good(1, donor(true), data, 0);
    check(chain->check(good, 0).ok, "fully valid post passes the whole chain");

    check(reasonFor(data, false) == "Donor is not verified", "DonorVerifiedCheck rejects unverified donor");

    data = validData();
    data.quantity = 0;
    check(reasonFor(data, true) == "Quantity must be between 1 and 500", "QuantityCheck rejects 0");
    data.quantity = 501;
    check(reasonFor(data, true) == "Quantity must be between 1 and 500", "QuantityCheck rejects 501");

    data = validData();
    data.minutesUntilExpiry = -10;
    check(reasonFor(data, true) == "Expiry time is already past", "ExpiryTimeCheck rejects a past expiry");
    data.minutesUntilExpiry = 20;
    check(reasonFor(data, true) == "Expiry time is less than 30 minutes away", "ExpiryTimeCheck rejects < 30 min");

    data = validData();
    data.minutesUntilExpiry = 400;
    check(reasonFor(data, true) == "Expiry is longer than the shelf life of cooked food (360 minutes)",
          "ShelfLifeCheck rejects 400 minutes for cooked food");

    data = validData();
    data.allergens.clear();
    check(reasonFor(data, true) == "Allergen list is required for cooked food (write 'none' if there are none)",
          "AllergenCheck rejects an empty allergen list");
    Produce apples(2, donor(true), data, 0);
    check(chain->check(apples, 0).ok, "produce passes without an allergen list");

    data = validData();
    data.quantity = 0;
    check(reasonFor(data, false) == "Donor is not verified", "two failures: the first handler in the chain wins");

    std::shared_ptr<Validator> extended = buildDefaultChain();
    extended->addToEnd(std::make_shared<PhotoCheck>());
    data = validData();
    data.title = "no photo";
    CookedMeal noPhoto(3, donor(true), data, 0);
    check(extended->check(noPhoto, 0).reason == "A photo is required", "new PhotoCheck added with addToEnd works");
    check(extended->check(good, 0).ok, "valid post still passes the extended chain");
    return testResult();
}
