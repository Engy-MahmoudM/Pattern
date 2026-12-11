#pragma once
#include <memory>
#include <vector>
using namespace std;

class FoodPost;

// Repository: only stores and finds posts. It never validates, notifies or changes them.
class PostRepository {
public:
    void add(const shared_ptr<FoodPost>& post);
    shared_ptr<FoodPost> findById(int id) const;
    const vector<shared_ptr<FoodPost>>& all() const;
    int count() const;

private:
    vector<shared_ptr<FoodPost>> posts_;
};
