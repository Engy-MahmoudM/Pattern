#include "repository/post_repository.h"
#include "common/errors.h"
#include "models/food_post.h"

void PostRepository::add(std::shared_ptr<FoodPost> post) {
    posts_.push_back(post);
}

std::shared_ptr<FoodPost> PostRepository::findById(int postId) const {
    for (std::size_t i = 0; i < posts_.size(); ++i) {
        if (posts_[i]->id == postId) {
            return posts_[i];
        }
    }
    return nullptr;
}

std::shared_ptr<FoodPost> PostRepository::getById(int postId) const {
    std::shared_ptr<FoodPost> post = findById(postId);
    if (!post) {
        throw NotFoundError("Post not found: " + std::to_string(postId));
    }
    return post;
}

std::vector<std::shared_ptr<FoodPost>> PostRepository::listAll() const {
    return posts_;
}

std::vector<std::shared_ptr<FoodPost>> PostRepository::listFiltered(
    const std::string& stateFilter,
    const std::string& areaFilter,
    const std::string& typeFilter) const {
    std::vector<std::shared_ptr<FoodPost>> result;
    for (std::size_t i = 0; i < posts_.size(); ++i) {
        std::shared_ptr<FoodPost> post = posts_[i];
        if (!stateFilter.empty() && post->stateName() != stateFilter) {
            continue;
        }
        if (!areaFilter.empty() && post->area != areaFilter) {
            continue;
        }
        if (!typeFilter.empty() && post->postType() != typeFilter) {
            continue;
        }
        result.push_back(post);
    }
    return result;
}
