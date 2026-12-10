#pragma once

#include <memory>
#include <string>
#include <vector>

class FoodPost;

// Repository: stores and queries FoodPost objects in memory.
class PostRepository {
public:
    void add(std::shared_ptr<FoodPost> post);
    std::shared_ptr<FoodPost> findById(int postId) const;
    std::shared_ptr<FoodPost> getById(int postId) const;
    std::vector<std::shared_ptr<FoodPost>> listAll() const;
    std::vector<std::shared_ptr<FoodPost>> listFiltered(
        const std::string& stateFilter,
        const std::string& areaFilter,
        const std::string& typeFilter) const;

private:
    std::vector<std::shared_ptr<FoodPost>> posts_;
};
