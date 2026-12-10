#include "patterns/factory/post_factory.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "models/post_data.h"
#include "models/users.h"

std::shared_ptr<FoodPost> PostFactory::createPost(int id,
                                                  std::shared_ptr<Donor> donor,
                                                  const PostData& data,
                                                  int now) const {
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
