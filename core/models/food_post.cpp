#include "models/food_post.h"
#include "models/users.h"
#include "patterns/state/states.h"

FoodPost::FoodPost(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now)
    : id_(id), donor_(donor), title_(data.title), quantity_(data.quantity), unit_(data.unit),
      area_(data.area), x_(data.x), y_(data.y), createdAt_(now),
      expiresAt_(now + data.minutesUntilExpiry), allergens_(data.allergens),
      requiresFridge_(data.requiresFridge), urgent_(false),
      state_(std::make_shared<DraftState>()) {}

// Each action copies state_ into a local pointer first. The state may replace
// itself (setState) while its own method is running; the local copy keeps the
// old state object alive until that method has finished.
void FoodPost::publish() {
    std::shared_ptr<PostState> current = state_;
    current->publish(*this);
}

void FoodPost::requestClaim(const ClaimRequest& request) {
    std::shared_ptr<PostState> current = state_;
    current->requestClaim(*this, request);
}

void FoodPost::resolveClaims(const PickupStrategy& strategy) {
    std::shared_ptr<PostState> current = state_;
    current->resolveClaims(*this, strategy);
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

void FoodPost::undoResolve() {
    std::shared_ptr<PostState> current = state_;
    current->undoResolve(*this);
}

void FoodPost::undoCancel(const std::shared_ptr<Receiver>& winner, const std::vector<ClaimRequest>& requests) {
    std::shared_ptr<PostState> current = state_;
    current->undoCancel(*this, winner, requests);
}

std::string FoodPost::stateName() const { return state_->name(); }
bool FoodPost::isOpen() const { return state_->isOpen(); }
bool FoodPost::acceptsClaims() const { return state_->acceptsClaims(); }

void FoodPost::setState(const std::shared_ptr<PostState>& state) {
    state_ = state;
}

std::string FoodPost::unit() const {
    // An empty unit falls back to the food type's own default.
    if (unit_.empty()) {
        return defaultUnit();
    }
    return unit_;
}

void FoodPost::addRequest(const ClaimRequest& request) {
    requests_.push_back(request);
}

void FoodPost::setRequests(const std::vector<ClaimRequest>& requests) {
    requests_ = requests;
}

void FoodPost::setClaimedBy(const std::shared_ptr<Receiver>& receiver) {
    claimedBy_ = receiver;
}

void FoodPost::addHistory(const std::string& line) {
    history_.push_back(line);
}

std::string FoodPost::amountText() const {
    return "'" + title_ + "' (" + std::to_string(quantity_) + " " + unit() + ")";
}

// ---- Concrete Products: each answers the questions for its own food type ----

CookedMeal::CookedMeal(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now)
    : FoodPost(id, donor, data, now) {}
std::string CookedMeal::typeName() const { return "cooked"; }
int CookedMeal::maxShelfMinutes() const { return 360; }
bool CookedMeal::needsAllergenList() const { return true; }
std::string CookedMeal::defaultUnit() const { return "portions"; }
std::string CookedMeal::describe() const { return "Cooked meal " + amountText(); }

BakeryItem::BakeryItem(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now)
    : FoodPost(id, donor, data, now) {}
std::string BakeryItem::typeName() const { return "bakery"; }
int BakeryItem::maxShelfMinutes() const { return 1440; }
bool BakeryItem::needsAllergenList() const { return true; }
std::string BakeryItem::defaultUnit() const { return "pieces"; }
std::string BakeryItem::describe() const { return "Bakery item " + amountText(); }

PackagedFood::PackagedFood(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now)
    : FoodPost(id, donor, data, now) {}
std::string PackagedFood::typeName() const { return "packaged"; }
int PackagedFood::maxShelfMinutes() const { return 4320; }
bool PackagedFood::needsAllergenList() const { return true; }
std::string PackagedFood::defaultUnit() const { return "packs"; }
std::string PackagedFood::describe() const { return "Packaged food " + amountText(); }

Produce::Produce(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now)
    : FoodPost(id, donor, data, now) {}
std::string Produce::typeName() const { return "produce"; }
int Produce::maxShelfMinutes() const { return 2880; }
bool Produce::needsAllergenList() const { return false; }
std::string Produce::defaultUnit() const { return "kg"; }
std::string Produce::describe() const { return "Produce " + amountText(); }
