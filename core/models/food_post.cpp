#include "models/food_post.h"
#include "models/users.h"
#include "patterns/decorator/pickup_service.h"
#include "patterns/state/post_state.h"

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
      state_(createInitialState()),
      pickupService_(createBasicPickup()) {
    // Inherit donor area/location when the input leaves them unset.
    if (area.empty() && donor) {
        area = donor->area;
        x = donor->x;
        y = donor->y;
    }
    history.push_back("Created as Draft");
}

void FoodPost::publish() {
    // Copy state_ first so the state object stays alive while replacing post.state_.
    std::shared_ptr<PostState> current = state_;
    current->publish(*this);
}

void FoodPost::requestClaim(std::shared_ptr<Receiver> receiver, int now) {
    std::shared_ptr<PostState> current = state_;
    current->requestClaim(*this, receiver, now);
}

int FoodPost::resolveClaims(const PickupStrategy& strategy) {
    std::shared_ptr<PostState> current = state_;
    return current->resolveClaims(*this, strategy);
}

void FoodPost::cancelClaim() {
    std::shared_ptr<PostState> current = state_;
    current->cancelClaim(*this);
}

void FoodPost::confirmPickup() {
    std::shared_ptr<PostState> current = state_;
    current->confirmPickup(*this);
}

void FoodPost::expire() {
    std::shared_ptr<PostState> current = state_;
    current->expire(*this);
}

void FoodPost::revertResolveToLive() {
    std::shared_ptr<PostState> current = state_;
    current->revertToLive(*this);
}

void FoodPost::restoreCancelledClaim(std::shared_ptr<Receiver> winner,
                                     const std::vector<ClaimRequest>& prevRequests) {
    std::shared_ptr<PostState> current = state_;
    current->restoreReserved(*this, winner, prevRequests);
}

void FoodPost::setState(std::shared_ptr<PostState> nextState) {
    state_ = nextState;
}

std::string FoodPost::stateName() const {
    return state_->name();
}

void FoodPost::addHistory(const std::string& entry) {
    history.push_back(entry);
}

std::shared_ptr<PickupService> FoodPost::pickupService() const {
    return pickupService_;
}

void FoodPost::setPickupService(std::shared_ptr<PickupService> service) {
    pickupService_ = service;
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
