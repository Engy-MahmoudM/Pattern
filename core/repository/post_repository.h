#pragma once
#include <memory>
#include <vector>

class FoodPost;

// Repository: only stores and finds posts. It never validates, notifies or changes them.
class PostRepository {
public:
    void add(const std::shared_ptr<FoodPost>& post);
    // Throws NotFoundError when no post has this id.
    std::shared_ptr<FoodPost> findById(int id) const;
    const std::vector<std::shared_ptr<FoodPost>>& all() const;
    int count() const;

private:
    std::vector<std::shared_ptr<FoodPost>> posts_;
};
