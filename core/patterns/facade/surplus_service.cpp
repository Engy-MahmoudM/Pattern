#include "patterns/facade/surplus_service.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "patterns/chain/validators.h"
#include "patterns/factory/post_factory.h"
#include "patterns/observer/post_board.h"
#include "patterns/strategy/strategies.h"
#include "repository/post_repository.h"

// The Facade creates every subsystem once. Ids start at 1 so 0 can mean "none".
SurplusService::SurplusService()
    : factory_(std::make_shared<PostFactory>()),
      safetyChain_(buildDefaultChain()),
      repository_(std::make_shared<PostRepository>()),
      board_(std::make_shared<PostBoard>()),
      strategy_(std::make_shared<FirstComeFirstServed>()),
      nextUserId_(1),
      nextPostId_(1) {}

// ---- Registration: every new user is subscribed to the board straight away ----

int SurplusService::registerDonor(const std::string& name, const std::string& businessName,
                                  const std::string& area, int x, int y, bool verified) {
    std::shared_ptr<Donor> donor = std::make_shared<Donor>(nextUserId_, name, businessName, area, x, y, verified);
    nextUserId_ = nextUserId_ + 1;
    donors_.push_back(donor);
    board_->subscribe(donor);
    return donor->id();
}

int SurplusService::registerReceiver(const std::string& name, ReceiverType type, const std::string& area,
                                     int x, int y, const std::vector<std::string>& wantedAreas,
                                     const std::vector<std::string>& wantedTypes) {
    std::shared_ptr<Receiver> receiver =
        std::make_shared<Receiver>(nextUserId_, name, type, area, x, y, wantedAreas, wantedTypes);
    nextUserId_ = nextUserId_ + 1;
    receivers_.push_back(receiver);
    board_->subscribe(receiver);
    return receiver->id();
}

// ---- Post food: the five steps the baseline repeated by hand ----

PostResult SurplusService::postFood(int donorId, const PostData& data) {
    std::shared_ptr<Donor> donor = findDonor(donorId);
    PostData located = data;               // the post is where the donor is
    located.area = donor->area();
    located.x = donor->x();
    located.y = donor->y();

    std::shared_ptr<FoodPost> post = factory_->createPost(nextPostId_, donor, located, clock_.now());  // 1. create
    ValidationResult safety = safetyChain_->check(*post, clock_.now());                                // 2. validate
    if (!safety.ok) {
        return PostResult{false, 0, safety.reason};   // rejected posts are not stored and use no id
    }
    nextPostId_ = nextPostId_ + 1;
    post->publish();                                   // 3. publish
    repository_->add(post);                            // 4. store
    board_->publishEvent(EventType::PostLive, *post);  // 5. alert
    return PostResult{true, post->id(), ""};
}

// ---- Claim actions: the state object decides if the action is legal; the Facade raises the event ----

void SurplusService::requestClaim(int postId, int receiverId) {
    std::shared_ptr<FoodPost> post = findPost(postId);
    ClaimRequest request;
    request.receiver = findReceiver(receiverId);
    request.requestedAt = clock_.now();
    post->requestClaim(request);
}

int SurplusService::resolveClaims(int postId) {
    std::shared_ptr<FoodPost> post = findPost(postId);
    post->resolveClaims(*strategy_);
    board_->publishEvent(EventType::PostReserved, *post);
    return post->claimedBy()->id();
}

void SurplusService::cancelClaim(int postId) {
    std::shared_ptr<FoodPost> post = findPost(postId);
    post->cancelClaim();
    board_->publishEvent(EventType::ClaimCancelled, *post);
}

void SurplusService::confirmPickup(int postId) {
    std::shared_ptr<FoodPost> post = findPost(postId);
    post->confirmPickup();
    board_->publishEvent(EventType::PostPickedUp, *post);
}

// ---- Time: moving the clock expires every open post whose time is up ----

void SurplusService::advanceTime(int minutes) {
    clock_.advance(minutes);
    for (const std::shared_ptr<FoodPost>& post : repository_->all()) {
        if (post->isOpen() && clock_.now() >= post->expiresAt()) {
            post->expire();
            board_->publishEvent(EventType::PostExpired, *post);
        }
    }
}

// The strategy list: the only place that turns a rule name into a strategy object.
void SurplusService::setStrategy(const std::string& name) {
    if (name == "FIRST_COME") {
        strategy_ = std::make_shared<FirstComeFirstServed>();
    } else if (name == "CHARITY_FIRST") {
        strategy_ = std::make_shared<CharityFirst>();
    } else if (name == "CLOSEST_FIRST") {
        strategy_ = std::make_shared<ClosestFirst>();
    } else {
        throw ValidationError("Unknown strategy: " + name);
    }
}
