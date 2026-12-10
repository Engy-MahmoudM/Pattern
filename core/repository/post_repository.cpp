#include "repository/post_repository.h"
#include "common/errors.h"
#include "models/food_post.h"

void PostRepository::add(const std::shared_ptr<FoodPost>& post) {
    posts_.push_back(post);
}

std::shared_ptr<FoodPost> PostRepository::findById(int id) const {
    for (const std::shared_ptr<FoodPost>& post : posts_) {
        if (post->id() == id) {
            return post;
        }
    }
    throw NotFoundError("No post with id " + std::to_string(id));
}

const std::vector<std::shared_ptr<FoodPost>>& PostRepository::all() const {
    return posts_;
}

int PostRepository::count() const {
    return static_cast<int>(posts_.size());
}
