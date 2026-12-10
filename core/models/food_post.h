#pragma once

#include <memory>
#include <string>
#include <vector>

#include "models/claim_request.h"
#include "models/post_data.h"

class Donor;
class PickupService;
class PickupStrategy;
class PostState;
class Receiver;

// Product (abstract) and Context: holds surplus food data and its lifecycle state.
class FoodPost {
public:
    FoodPost(int postId,
             std::shared_ptr<Donor> postDonor,
             const PostData& data,
             int nowMinutes);
    virtual ~FoodPost() {}

    virtual std::string postType() const = 0;
    virtual int maxShelfMinutes() const = 0;
    virtual std::string describe() const = 0;

    void publish();
    void requestClaim(std::shared_ptr<Receiver> receiver, int now);
    int resolveClaims(const PickupStrategy& strategy);
    void cancelClaim();
    void confirmPickup();
    void expire();
    void revertResolveToLive();
    void restoreCancelledClaim(std::shared_ptr<Receiver> winner,
                               const std::vector<ClaimRequest>& prevRequests);

    void setState(std::shared_ptr<PostState> nextState);
    std::string stateName() const;
    void addHistory(const std::string& entry);
    std::shared_ptr<PickupService> pickupService() const;
    void setPickupService(std::shared_ptr<PickupService> service);

    int id;
    std::shared_ptr<Donor> donor;
    std::string title;
    int quantity;
    std::string unit;
    std::string area;
    int x;
    int y;
    int expiresAt;
    std::vector<std::string> allergens;
    bool requiresFridge;
    bool urgent;
    std::vector<ClaimRequest> requests;
    std::shared_ptr<Receiver> claimedBy;
    std::vector<std::string> history;

private:
    std::shared_ptr<PostState> state_;
    std::shared_ptr<PickupService> pickupService_;
};

// Concrete Product: prepared cooked meal with a 6-hour max shelf life.
class CookedMeal : public FoodPost {
public:
    CookedMeal(int postId,
               std::shared_ptr<Donor> postDonor,
               const PostData& data,
               int nowMinutes);

    std::string postType() const override;
    int maxShelfMinutes() const override;
    std::string describe() const override;
};

// Concrete Product: bakery goods with a 24-hour max shelf life.
class BakeryItem : public FoodPost {
public:
    BakeryItem(int postId,
               std::shared_ptr<Donor> postDonor,
               const PostData& data,
               int nowMinutes);

    std::string postType() const override;
    int maxShelfMinutes() const override;
    std::string describe() const override;
};

// Concrete Product: sealed packaged food with a 72-hour max shelf life.
class PackagedFood : public FoodPost {
public:
    PackagedFood(int postId,
                 std::shared_ptr<Donor> postDonor,
                 const PostData& data,
                 int nowMinutes);

    std::string postType() const override;
    int maxShelfMinutes() const override;
    std::string describe() const override;
};

// Concrete Product: fresh produce with a 48-hour max shelf life.
class Produce : public FoodPost {
public:
    Produce(int postId,
            std::shared_ptr<Donor> postDonor,
            const PostData& data,
            int nowMinutes);

    std::string postType() const override;
    int maxShelfMinutes() const override;
    std::string describe() const override;
};
