#pragma once
#include <memory>
#include <string>
#include <vector>
#include "models/claim_request.h"
#include "models/post_data.h"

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
    FoodPost(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now);
    virtual ~FoodPost() {}

    // Answers that differ per food type.
    virtual std::string typeName() const = 0;
    virtual int maxShelfMinutes() const = 0;
    virtual bool needsAllergenList() const = 0;
    virtual std::string defaultUnit() const = 0;
    virtual std::string describe() const = 0;

    // Lifecycle actions (State pattern): forwarded to state_.
    void publish();
    void requestClaim(const ClaimRequest& request);
    void resolveClaims(const PickupStrategy& strategy);
    void cancelClaim();
    void confirmPickup();
    void expire();
    // Tier 2 (Command): undo steps, also checked by the current state.
    void undoResolve();
    void undoCancel(const std::shared_ptr<Receiver>& winner, const std::vector<ClaimRequest>& requests);
    std::string stateName() const;
    bool isOpen() const;
    bool acceptsClaims() const;
    // Called by the state objects to move to the next state.
    void setState(const std::shared_ptr<PostState>& state);

    int id() const { return id_; }
    std::shared_ptr<Donor> donor() const { return donor_; }
    const std::string& title() const { return title_; }
    int quantity() const { return quantity_; }
    std::string unit() const;
    const std::string& area() const { return area_; }
    int x() const { return x_; }
    int y() const { return y_; }
    int createdAt() const { return createdAt_; }
    int expiresAt() const { return expiresAt_; }
    const std::vector<std::string>& allergens() const { return allergens_; }
    bool requiresFridge() const { return requiresFridge_; }
    bool isUrgent() const { return urgent_; }
    void markUrgent() { urgent_ = true; }

    // Claim data. Only the state objects change these.
    const std::vector<ClaimRequest>& requests() const { return requests_; }
    void addRequest(const ClaimRequest& request);
    void setRequests(const std::vector<ClaimRequest>& requests);
    std::shared_ptr<Receiver> claimedBy() const { return claimedBy_; }
    void setClaimedBy(const std::shared_ptr<Receiver>& receiver);

    // Decorator (Tier 2): how the food is handed over. Set and wrapped by the Facade;
    // FoodPost only holds it, so new options never change this class.
    std::shared_ptr<PickupService> pickupService() const { return pickupService_; }
    void setPickupService(const std::shared_ptr<PickupService>& service) { pickupService_ = service; }

    const std::vector<std::string>& history() const { return history_; }
    void addHistory(const std::string& line);

protected:
    // Shared text for describe(), e.g. "'20 croissants' (20 pieces)".
    std::string amountText() const;

private:
    int id_;
    std::shared_ptr<Donor> donor_;
    std::string title_;
    int quantity_;
    std::string unit_;
    std::string area_;
    int x_;
    int y_;
    int createdAt_;
    int expiresAt_;
    std::vector<std::string> allergens_;
    bool requiresFridge_;
    bool urgent_;
    std::shared_ptr<PostState> state_;
    std::vector<ClaimRequest> requests_;
    std::shared_ptr<Receiver> claimedBy_;
    std::vector<std::string> history_;
    std::shared_ptr<PickupService> pickupService_;
};

// Concrete Product: hot food, shortest shelf life (6 hours).
class CookedMeal : public FoodPost {
public:
    CookedMeal(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now);
    std::string typeName() const override;
    int maxShelfMinutes() const override;
    bool needsAllergenList() const override;
    std::string defaultUnit() const override;
    std::string describe() const override;
};

// Concrete Product: bread and pastries (24 hours).
class BakeryItem : public FoodPost {
public:
    BakeryItem(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now);
    std::string typeName() const override;
    int maxShelfMinutes() const override;
    bool needsAllergenList() const override;
    std::string defaultUnit() const override;
    std::string describe() const override;
};

// Concrete Product: sealed packs (3 days).
class PackagedFood : public FoodPost {
public:
    PackagedFood(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now);
    std::string typeName() const override;
    int maxShelfMinutes() const override;
    bool needsAllergenList() const override;
    std::string defaultUnit() const override;
    std::string describe() const override;
};

// Concrete Product: fruit and vegetables (2 days, no allergen list needed).
class Produce : public FoodPost {
public:
    Produce(int id, const std::shared_ptr<Donor>& donor, const PostData& data, int now);
    std::string typeName() const override;
    int maxShelfMinutes() const override;
    bool needsAllergenList() const override;
    std::string defaultUnit() const override;
    std::string describe() const override;
};
