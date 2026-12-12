#pragma once
#include <memory>
using namespace std;

class FoodPost;
class Donor;
struct PostData;

// Creator (Factory): the ONLY place in the project with an if/else on the post type.
// Everyone else asks the created post itself (maxShelfMinutes(), describe(), ...).
class PostFactory {
public:
    shared_ptr<FoodPost> createPost(int id, const shared_ptr<Donor>& donor,
                                         const PostData& data, int now) const;
};
