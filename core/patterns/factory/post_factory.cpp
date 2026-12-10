#include "patterns/factory/post_factory.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "models/post_data.h"

std::shared_ptr<FoodPost> PostFactory::createPost(int id, const std::shared_ptr<Donor>& donor,
                                                  const PostData& data, int now) const {
    // To add a new food type: write a new FoodPost subclass and add ONE branch here.
    if (data.postType == "cooked") {
        return std::make_shared<CookedMeal>(id, donor, data, now);
    }
    if (data.postType == "bakery") {
        return std::make_shared<BakeryItem>(id, donor, data, now);
    }
    if (data.postType == "packaged") {
        return std::make_shared<PackagedFood>(id, donor, data, now);
    }
    if (data.postType == "produce") {
        return std::make_shared<Produce>(id, donor, data, now);
    }
    throw ValidationError("Unknown post type: " + data.postType);
}
