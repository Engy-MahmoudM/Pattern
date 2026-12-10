#include "patterns/facade/surplus_service.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "patterns/adapter/channels.h"
#include "patterns/adapter/fake_services.h"
#include "patterns/chain/validators.h"
#include "patterns/command/claim_commands.h"
#include "patterns/command/command_history.h"
#include "patterns/decorator/pickup_options.h"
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
      urgentStrategy_(std::make_shared<ClosestFirst>()),
      history_(std::make_shared<CommandHistory>()),
      smsApi_(std::make_shared<FakeSmsApi>()),
      whatsAppApi_(std::make_shared<FakeWhatsAppApi>()),
      emailApi_(std::make_shared<FakeEmailApi>()),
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
    post->setPickupService(std::make_shared<BasicPickup>());   // options can be wrapped around it later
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
    // F13: when time is almost up, the nearest receiver wins whatever rule is chosen,
    // because they can collect the food fastest.
    std::shared_ptr<PickupStrategy> rule = strategy_;
    if (post->isUrgent()) {
        rule = urgentStrategy_;
    }
    // Run as a Command so it can be undone; the command also raises PostReserved.
    std::shared_ptr<ResolveClaimsCommand> command = std::make_shared<ResolveClaimsCommand>(post, rule, board_);
    history_->run(command);
    return command->winnerId();
}

void SurplusService::cancelClaim(int postId) {
    std::shared_ptr<FoodPost> post = findPost(postId);
    history_->run(std::make_shared<CancelClaimCommand>(post, board_));   // raises ClaimCancelled
}

void SurplusService::undo() {
    history_->undoLast();
}

void SurplusService::confirmPickup(int postId) {
    std::shared_ptr<FoodPost> post = findPost(postId);
    post->confirmPickup();
    board_->publishEvent(EventType::PostPickedUp, *post);
}

// ---- Time: moving the clock expires old posts and marks almost-expired ones urgent ----

void SurplusService::advanceTime(int minutes) {
    clock_.advance(minutes);
    for (const std::shared_ptr<FoodPost>& post : repository_->all()) {
        int minutesLeft = post->expiresAt() - clock_.now();
        if (post->isOpen() && minutesLeft <= 0) {
            post->expire();
            board_->publishEvent(EventType::PostExpired, *post);
        } else if (post->acceptsClaims() && !post->isUrgent() && minutesLeft <= URGENT_MINUTES) {
            // F13: only once per post, and only while it can still be claimed.
            post->markUrgent();
            post->addHistory("Marked urgent: " + std::to_string(minutesLeft) + " minutes left");
            board_->publishEvent(EventType::PostUrgent, *post);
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

// Decorator: each option wraps the current pickup service, so options stack in any order.
void SurplusService::addOption(int postId, const std::string& optionName) {
    std::shared_ptr<FoodPost> post = findPost(postId);
    if (!post->isOpen()) {
        throw InvalidActionError("Cannot add option: post is " + post->stateName());
    }
    std::shared_ptr<PickupService> current = post->pickupService();
    if (optionName == "DELIVERY") {
        post->setPickupService(std::make_shared<DeliveryOption>(current));
    } else if (optionName == "REFRIGERATED") {
        post->setPickupService(std::make_shared<RefrigeratedOption>(current));
    } else {
        throw ValidationError("Unknown option: " + optionName);
    }
    post->addHistory("Pickup: " + post->pickupService()->describe() + " (" +
                     std::to_string(post->pickupService()->effortPoints()) + " effort points)");
}

// Adapter: the receiver only ever sees NotificationChannel; the adapter picks the service.
void SurplusService::setChannel(int receiverId, const std::string& channelName) {
    std::shared_ptr<Receiver> receiver = findReceiver(receiverId);
    if (channelName == "SMS") {
        receiver->setChannel(std::make_shared<SmsChannel>(smsApi_));
    } else if (channelName == "WHATSAPP") {
        receiver->setChannel(std::make_shared<WhatsAppChannel>(whatsAppApi_));
    } else if (channelName == "EMAIL") {
        receiver->setChannel(std::make_shared<EmailChannel>(emailApi_));
    } else {
        throw ValidationError("Unknown channel: " + channelName);
    }
}
