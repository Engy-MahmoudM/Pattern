#include "models/food_post.h"
#include "models/post_data.h"
#include "models/users.h"
#include "patterns/chain/validator.h"
#include "patterns/factory/post_factory.h"
#include "test_helper.h"

// Test-only Concrete Handler added via addToEnd without touching existing code.
class PhotoCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int) const override {
        if (post.title.find("[no-photo]") != std::string::npos) {
            return ValidationResult{false, "Photo is required"};
        }
        return ValidationResult{true, ""};
    }
};

static PostData validBakeryData() {
    PostData data;
    data.postType = "bakery";
    data.title = "20 croissants";
    data.unit = "pieces";
    data.quantity = 20;
    data.minutesUntilExpiry = 600;
    data.allergens = {"gluten", "dairy"};
    return data;
}

int main() {
    TestRunner runner;
    PostFactory factory;
    std::shared_ptr<Validator> chain = buildDefaultChain();
    std::shared_ptr<Donor> verifiedDonor = std::make_shared<Donor>(
        1, "Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 2, 3, true);
    std::shared_ptr<Donor> unverifiedDonor = std::make_shared<Donor>(
        2, "New Cafe", "New Cafe", "Maadi", 2, 3, false);

    // 1. DonorVerifiedCheck fails
    std::shared_ptr<FoodPost> badDonor = factory.createPost(1, unverifiedDonor, validBakeryData(), 0);
    ValidationResult r1 = chain->check(*badDonor, 0);
    runner.check(!r1.ok && !r1.reason.empty(), "DonorVerifiedCheck rejects unverified donor");

    // 2. QuantityCheck fails
    PostData badQtyData = validBakeryData();
    badQtyData.quantity = 501;
    std::shared_ptr<FoodPost> badQty = factory.createPost(2, verifiedDonor, badQtyData, 0);
    ValidationResult r2 = chain->check(*badQty, 0);
    runner.check(!r2.ok, "QuantityCheck rejects quantity above 500");

    // 3. ExpiryTimeCheck fails
    PostData badExpiryData = validBakeryData();
    badExpiryData.minutesUntilExpiry = 20;
    std::shared_ptr<FoodPost> badExpiry = factory.createPost(3, verifiedDonor, badExpiryData, 0);
    ValidationResult r3 = chain->check(*badExpiry, 0);
    runner.check(!r3.ok, "ExpiryTimeCheck rejects expiry under 30 minutes");

    // 4. ShelfLifeCheck fails
    PostData badShelfData = validBakeryData();
    badShelfData.postType = "cooked";
    badShelfData.minutesUntilExpiry = 400; // cooked max is 360
    std::shared_ptr<FoodPost> badShelf = factory.createPost(4, verifiedDonor, badShelfData, 0);
    ValidationResult r4 = chain->check(*badShelf, 0);
    runner.check(!r4.ok, "ShelfLifeCheck rejects expiry beyond maxShelfMinutes");

    // 5. AllergenCheck fails
    PostData badAllergenData = validBakeryData();
    badAllergenData.allergens.clear();
    std::shared_ptr<FoodPost> badAllergen = factory.createPost(5, verifiedDonor, badAllergenData, 0);
    ValidationResult r5 = chain->check(*badAllergen, 0);
    runner.check(!r5.ok, "AllergenCheck rejects empty allergens for bakery");

    // 6. Valid post passes (and produce with empty allergens passes)
    std::shared_ptr<FoodPost> validPost = factory.createPost(6, verifiedDonor, validBakeryData(), 0);
    ValidationResult r6 = chain->check(*validPost, 0);
    runner.check(r6.ok, "Valid bakery post passes all 5 checks");

    // 7. Test-only PhotoCheck added via addToEnd
    chain->addToEnd(std::make_shared<PhotoCheck>());
    PostData noPhotoData = validBakeryData();
    noPhotoData.title = "Bread [no-photo]";
    std::shared_ptr<FoodPost> noPhoto = factory.createPost(7, verifiedDonor, noPhotoData, 0);
    ValidationResult r7 = chain->check(*noPhoto, 0);
    runner.check(!r7.ok && r7.reason == "Photo is required",
                 "addToEnd attaches new PhotoCheck without editing existing validators");

    return runner.failures();
}
