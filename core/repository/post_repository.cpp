#include "repository/post_repository.h"
#include "common/errors.h"
#include "models/food_post.h"
using namespace std;

void PostRepository::add(const shared_ptr<FoodPost>& post) {
    posts_.push_back(post);
}

shared_ptr<FoodPost> PostRepository::findById(int id) const {
    for (const shared_ptr<FoodPost>& post : posts_) {
        if (post->id() == id) {
            return post;
        }
    }
    throw NotFoundError("No post with id " + to_string(id));
}

const vector<shared_ptr<FoodPost>>& PostRepository::all() const {
    return posts_;
}

int PostRepository::count() const {
    return static_cast<int>(posts_.size());
}
