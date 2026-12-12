#include "patterns/factory/post_factory.hpp"
#include "common/errors.hpp"
#include "models/food_post.hpp"
#include "models/post_data.hpp"
using namespace std;

shared_ptr<FoodPost> PostFactory::createPost(int id, const shared_ptr<Donor>& donor,
                                                  const PostData& data, int now) const {
    if (data.postType == "cooked") {
        return make_shared<CookedMeal>(id, donor, data, now);
    }
    if (data.postType == "bakery") {
        return make_shared<BakeryItem>(id, donor, data, now);
    }
    if (data.postType == "packaged") {
        return make_shared<PackagedFood>(id, donor, data, now);
    }
    if (data.postType == "produce") {
        return make_shared<Produce>(id, donor, data, now);
    }
    throw ValidationError("Unknown post type: " + data.postType);
}
