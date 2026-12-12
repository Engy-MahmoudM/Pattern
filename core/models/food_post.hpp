#pragma once
#include <memory>
#include <string>
#include <vector>
#include "models/claim_request.hpp"
#include "models/post_data.hpp"
using namespace std;

class Donor;
class Receiver;
class PostState;
class PickupStrategy;
class PickupService;

// Abstract Product (Factory) and Context (State): one surplus food post.
// Each food type is a subclass that answers its own questions (shelf life, unit, ...).
// Each lifecycle action is forwarded to the current state object.
class FoodPost {
public:
    FoodPost(int id, const shared_ptr<Donor>& donor, const PostData& data, int now);
    virtual ~FoodPost() {}

    virtual string typeName() const = 0;
    virtual int maxShelfMinutes() const = 0;
    virtual bool needsAllergenList() const = 0;
    virtual string defaultUnit() const = 0;
    virtual string describe() const = 0;

    void publish();
    void requestClaim(const ClaimRequest& request);
    void resolveClaims(const PickupStrategy& strategy);
    void cancelClaim();
    void confirmPickup();
    void expire();
    void undoResolve();
    void undoCancel(const shared_ptr<Receiver>& winner, const vector<ClaimRequest>& requests);
    string stateName() const;
    bool isOpen() const;
    bool acceptsClaims() const;
    void setState(const shared_ptr<PostState>& state);

    int id() const { return id_; }
    shared_ptr<Donor> donor() const { return donor_; }
    const string& title() const { return title_; }
    int quantity() const { return quantity_; }
    string unit() const;
    const string& area() const { return area_; }
    int x() const { return x_; }
    int y() const { return y_; }
    int createdAt() const { return createdAt_; }
    int expiresAt() const { return expiresAt_; }
    const vector<string>& allergens() const { return allergens_; }
    bool requiresFridge() const { return requiresFridge_; }
    bool isUrgent() const { return urgent_; }
    void markUrgent() { urgent_ = true; }

    const vector<ClaimRequest>& requests() const { return requests_; }
    void addRequest(const ClaimRequest& request);
    void setRequests(const vector<ClaimRequest>& requests);
    shared_ptr<Receiver> claimedBy() const { return claimedBy_; }
    void setClaimedBy(const shared_ptr<Receiver>& receiver);

    shared_ptr<PickupService> pickupService() const { return pickupService_; }
    void setPickupService(const shared_ptr<PickupService>& service) { pickupService_ = service; }

    const vector<string>& history() const { return history_; }
    void addHistory(const string& line);

protected:
    string amountText() const;

private:
    int id_;
    shared_ptr<Donor> donor_;
    string title_;
    int quantity_;
    string unit_;
    string area_;
    int x_;
    int y_;
    int createdAt_;
    int expiresAt_;
    vector<string> allergens_;
    bool requiresFridge_;
    bool urgent_;
    shared_ptr<PostState> state_;
    vector<ClaimRequest> requests_;
    shared_ptr<Receiver> claimedBy_;
    vector<string> history_;
    shared_ptr<PickupService> pickupService_;
};

// Concrete Product: hot food, shortest shelf life (6 hours).
class CookedMeal : public FoodPost {
public:
    CookedMeal(int id, const shared_ptr<Donor>& donor, const PostData& data, int now);
    string typeName() const override;
    int maxShelfMinutes() const override;
    bool needsAllergenList() const override;
    string defaultUnit() const override;
    string describe() const override;
};

// Concrete Product: bread and pastries (24 hours).
class BakeryItem : public FoodPost {
public:
    BakeryItem(int id, const shared_ptr<Donor>& donor, const PostData& data, int now);
    string typeName() const override;
    int maxShelfMinutes() const override;
    bool needsAllergenList() const override;
    string defaultUnit() const override;
    string describe() const override;
};

// Concrete Product: sealed packs (3 days).
class PackagedFood : public FoodPost {
public:
    PackagedFood(int id, const shared_ptr<Donor>& donor, const PostData& data, int now);
    string typeName() const override;
    int maxShelfMinutes() const override;
    bool needsAllergenList() const override;
    string defaultUnit() const override;
    string describe() const override;
};

// Concrete Product: fruit and vegetables (2 days, no allergen list needed).
class Produce : public FoodPost {
public:
    Produce(int id, const shared_ptr<Donor>& donor, const PostData& data, int now);
    string typeName() const override;
    int maxShelfMinutes() const override;
    bool needsAllergenList() const override;
    string defaultUnit() const override;
    string describe() const override;
};
