#pragma once

#include <memory>

class Donor;
class FoodPost;
struct PostData;

// Creator: builds the matching concrete FoodPost subclass from PostData.
class PostFactory {
public:
    std::shared_ptr<FoodPost> createPost(int id,
                                         std::shared_ptr<Donor> donor,
                                         const PostData& data,
                                         int now) const;
};
