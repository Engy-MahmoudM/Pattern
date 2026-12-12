#include "models/food_post.hpp"
#include "models/users.hpp"
#include "patterns/state/states.hpp"
using namespace std;

FoodPost::FoodPost(int id, const shared_ptr<Donor>& donor, const PostData& data, int now)
    : id_(id), donor_(donor), title_(data.title), quantity_(data.quantity), unit_(data.unit),
      area_(data.area), x_(data.x), y_(data.y), createdAt_(now),
      expiresAt_(now + data.minutesUntilExpiry), allergens_(data.allergens),
      requiresFridge_(data.requiresFridge), urgent_(false),
      state_(make_shared<DraftState>()) {}

void FoodPost::publish() {
    shared_ptr<PostState> current = state_;
    current->publish(*this);
}

void FoodPost::requestClaim(const ClaimRequest& request) {
    shared_ptr<PostState> current = state_;
    current->requestClaim(*this, request);
}

void FoodPost::resolveClaims(const PickupStrategy& strategy) {
    shared_ptr<PostState> current = state_;
    current->resolveClaims(*this, strategy);
}

void FoodPost::cancelClaim() {
    shared_ptr<PostState> current = state_;
    current->cancelClaim(*this);
}

void FoodPost::confirmPickup() {
    shared_ptr<PostState> current = state_;
    current->confirmPickup(*this);
}

void FoodPost::expire() {
    shared_ptr<PostState> current = state_;
    current->expire(*this);
}

void FoodPost::undoResolve() {
    shared_ptr<PostState> current = state_;
    current->undoResolve(*this);
}

void FoodPost::undoCancel(const shared_ptr<Receiver>& winner, const vector<ClaimRequest>& requests) {
    shared_ptr<PostState> current = state_;
    current->undoCancel(*this, winner, requests);
}

string FoodPost::stateName() const { return state_->name(); }
bool FoodPost::isOpen() const { return state_->isOpen(); }
bool FoodPost::acceptsClaims() const { return state_->acceptsClaims(); }

void FoodPost::setState(const shared_ptr<PostState>& state) {
    state_ = state;
}

string FoodPost::unit() const {
    if (unit_.empty()) {
        return defaultUnit();
    }
    return unit_;
}

void FoodPost::addRequest(const ClaimRequest& request) {
    requests_.push_back(request);
}

void FoodPost::setRequests(const vector<ClaimRequest>& requests) {
    requests_ = requests;
}

void FoodPost::setClaimedBy(const shared_ptr<Receiver>& receiver) {
    claimedBy_ = receiver;
}

void FoodPost::addHistory(const string& line) {
    history_.push_back(line);
}

string FoodPost::amountText() const {
    return "'" + title_ + "' (" + to_string(quantity_) + " " + unit() + ")";
}

CookedMeal::CookedMeal(int id, const shared_ptr<Donor>& donor, const PostData& data, int now)
    : FoodPost(id, donor, data, now) {}
string CookedMeal::typeName() const { return "cooked"; }
int CookedMeal::maxShelfMinutes() const { return 360; }
bool CookedMeal::needsAllergenList() const { return true; }
string CookedMeal::defaultUnit() const { return "portions"; }
string CookedMeal::describe() const { return "Cooked meal " + amountText(); }

BakeryItem::BakeryItem(int id, const shared_ptr<Donor>& donor, const PostData& data, int now)
    : FoodPost(id, donor, data, now) {}
string BakeryItem::typeName() const { return "bakery"; }
int BakeryItem::maxShelfMinutes() const { return 1440; }
bool BakeryItem::needsAllergenList() const { return true; }
string BakeryItem::defaultUnit() const { return "pieces"; }
string BakeryItem::describe() const { return "Bakery item " + amountText(); }

PackagedFood::PackagedFood(int id, const shared_ptr<Donor>& donor, const PostData& data, int now)
    : FoodPost(id, donor, data, now) {}
string PackagedFood::typeName() const { return "packaged"; }
int PackagedFood::maxShelfMinutes() const { return 4320; }
bool PackagedFood::needsAllergenList() const { return true; }
string PackagedFood::defaultUnit() const { return "packs"; }
string PackagedFood::describe() const { return "Packaged food " + amountText(); }

Produce::Produce(int id, const shared_ptr<Donor>& donor, const PostData& data, int now)
    : FoodPost(id, donor, data, now) {}
string Produce::typeName() const { return "produce"; }
int Produce::maxShelfMinutes() const { return 2880; }
bool Produce::needsAllergenList() const { return false; }
string Produce::defaultUnit() const { return "kg"; }
string Produce::describe() const { return "Produce " + amountText(); }
