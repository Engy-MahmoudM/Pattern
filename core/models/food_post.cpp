#include "models/food_post.h"
#include "models/users.h"

FoodPost::FoodPost(int postId,
                   std::shared_ptr<Donor> postDonor,
                   const PostData& data,
                   int nowMinutes)
    : id(postId),
      donor(postDonor),
      title(data.title),
      quantity(data.quantity),
      unit(data.unit),
      area(data.area),
      x(data.x),
      y(data.y),
      expiresAt(nowMinutes + data.minutesUntilExpiry),
      allergens(data.allergens),
      requiresFridge(data.requiresFridge),
      urgent(false),
      claimedBy(nullptr),
      state_(nullptr) {
    // Inherit donor area/location when the input leaves them unset.
    if (area.empty() && donor) {
        area = donor->area;
        x = donor->x;
        y = donor->y;
    }
    history.push_back("Created as Draft");
}

void FoodPost::setState(std::shared_ptr<PostState> nextState) {
    state_ = nextState;
}

std::string FoodPost::stateName() const {
    if (!state_) {
        return "Draft";
    }
    return "Initialized";
}

void FoodPost::addHistory(const std::string& entry) {
    history.push_back(entry);
}

CookedMeal::CookedMeal(int postId,
                       std::shared_ptr<Donor> postDonor,
                       const PostData& data,
                       int nowMinutes)
    : FoodPost(postId, postDonor, data, nowMinutes) {}

std::string CookedMeal::postType() const {
    return "cooked";
}

int CookedMeal::maxShelfMinutes() const {
    return 360;
}

std::string CookedMeal::describe() const {
    return "[Cooked Meal] " + title + " (" + std::to_string(quantity) + " " + unit + ")";
}

BakeryItem::BakeryItem(int postId,
                       std::shared_ptr<Donor> postDonor,
                       const PostData& data,
                       int nowMinutes)
    : FoodPost(postId, postDonor, data, nowMinutes) {}

std::string BakeryItem::postType() const {
    return "bakery";
}

int BakeryItem::maxShelfMinutes() const {
    return 1440;
}

std::string BakeryItem::describe() const {
    return "[Bakery] " + title + " (" + std::to_string(quantity) + " " + unit + ")";
}

PackagedFood::PackagedFood(int postId,
                           std::shared_ptr<Donor> postDonor,
                           const PostData& data,
                           int nowMinutes)
    : FoodPost(postId, postDonor, data, nowMinutes) {}

std::string PackagedFood::postType() const {
    return "packaged";
}

int PackagedFood::maxShelfMinutes() const {
    return 4320;
}

std::string PackagedFood::describe() const {
    return "[Packaged] " + title + " (" + std::to_string(quantity) + " " + unit + ")";
}

Produce::Produce(int postId,
                 std::shared_ptr<Donor> postDonor,
                 const PostData& data,
                 int nowMinutes)
    : FoodPost(postId, postDonor, data, nowMinutes) {}

std::string Produce::postType() const {
    return "produce";
}

int Produce::maxShelfMinutes() const {
    return 2880;
}

std::string Produce::describe() const {
    return "[Produce] " + title + " (" + std::to_string(quantity) + " " + unit + ")";
}
