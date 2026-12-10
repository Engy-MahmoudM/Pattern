#include "patterns/facade/surplus_service.h"
#include "common/errors.h"
#include "common/event_type.h"
#include "models/food_post.h"
#include "patterns/adapter/channels.h"
#include "patterns/chain/validator.h"
#include "patterns/command/commands.h"
#include "patterns/decorator/pickup_options.h"
#include "patterns/factory/post_factory.h"
#include "patterns/observer/post_board.h"
#include "patterns/strategy/strategies.h"
#include "repository/post_repository.h"

SurplusService::SurplusService()
    : factory_(std::make_shared<PostFactory>()),
      chain_(buildDefaultChain()),
      repository_(std::make_shared<PostRepository>()),
      board_(std::make_shared<PostBoard>()),
      commandHistory_(std::make_shared<CommandHistory>()),
      smsApi_(std::make_shared<FakeSmsApi>()),
      whatsappApi_(std::make_shared<FakeWhatsAppApi>()),
      emailApi_(std::make_shared<FakeEmailApi>()) {
    strategies_["FIRST_COME"] = std::make_shared<FirstComeFirstServed>();
    strategies_["CHARITY_FIRST"] = std::make_shared<CharityFirst>();
    strategies_["CLOSEST_FIRST"] = std::make_shared<ClosestFirst>();
    currentStrategy_ = strategies_["FIRST_COME"];
}

int SurplusService::registerDonor(const std::string& name,
                                  const std::string& businessName,
                                  const std::string& area,
                                  int x,
                                  int y,
                                  bool verified) {
    if (name.empty() || area.empty()) {
        throw ValidationError("Donor name and area cannot be empty");
    }
    int id = nextUserId_;
    nextUserId_ = nextUserId_ + 1;
    std::shared_ptr<Donor> donor = std::make_shared<Donor>(
        id, name, businessName, area, x, y, verified);
    donors_.push_back(donor);
    board_->subscribe(donor);
    return id;
}

int SurplusService::registerReceiver(const std::string& name,
                                     ReceiverType type,
                                     const std::string& area,
                                     int x,
                                     int y,
                                     const std::vector<std::string>& wantedAreas,
                                     const std::vector<std::string>& wantedTypes) {
    if (name.empty() || area.empty()) {
        throw ValidationError("Receiver name and area cannot be empty");
    }
    int id = nextUserId_;
    nextUserId_ = nextUserId_ + 1;
    std::shared_ptr<Receiver> receiver = std::make_shared<Receiver>(
        id, name, type, area, x, y, wantedAreas, wantedTypes);
    receiver->setChannel(std::make_shared<SmsChannel>(smsApi_));
    receivers_.push_back(receiver);
    board_->subscribe(receiver);
    return id;
}

PostResult SurplusService::postFood(int donorId, const PostData& data) {
    std::shared_ptr<Donor> donor = findDonorOrThrow(donorId);
    int now = clock_.now();
    std::shared_ptr<FoodPost> post = factory_->createPost(nextPostId_, donor, data, now);
    ValidationResult check = chain_->check(*post, now);
    if (!check.ok) {
        return PostResult{false, 0, check.reason};
    }
    nextPostId_ = nextPostId_ + 1;
    post->publish();
    repository_->add(post);
    board_->publishEvent(EventType::PostLive, *post);
    return PostResult{true, post->id, ""};
}

void SurplusService::requestClaim(int postId, int receiverId) {
    std::shared_ptr<FoodPost> post = findPostOrThrow(postId);
    std::shared_ptr<Receiver> receiver = findReceiverOrThrow(receiverId);
    post->requestClaim(receiver, clock_.now());
}

int SurplusService::resolveClaims(int postId) {
    std::shared_ptr<ResolveClaimsCommand> cmd =
        std::make_shared<ResolveClaimsCommand>(*this, postId);
    commandHistory_->run(cmd);
    return cmd->winnerId();
}

void SurplusService::cancelClaim(int postId) {
    std::shared_ptr<CancelClaimCommand> cmd =
        std::make_shared<CancelClaimCommand>(*this, postId);
    commandHistory_->run(cmd);
}

void SurplusService::undo() {
    commandHistory_->undoLast();
}

std::shared_ptr<FoodPost> SurplusService::findPost(int postId) const {
    return findPostOrThrow(postId);
}

int SurplusService::executeResolveClaims(int postId) {
    std::shared_ptr<FoodPost> post = findPostOrThrow(postId);
    int winnerId = post->resolveClaims(*currentStrategy_);
    board_->publishEvent(EventType::PostReserved, *post);
    return winnerId;
}

void SurplusService::undoResolveClaims(int postId) {
    std::shared_ptr<FoodPost> post = findPostOrThrow(postId);
    // Undoing a resolve returns to Live without raising an alert.
    post->revertResolveToLive();
}

void SurplusService::executeCancelClaim(int postId) {
    std::shared_ptr<FoodPost> post = findPostOrThrow(postId);
    post->cancelClaim();
    board_->publishEvent(EventType::ClaimCancelled, *post);
}

void SurplusService::undoCancelClaim(int postId,
                                     std::shared_ptr<Receiver> winner,
                                     const std::vector<ClaimRequest>& requests) {
    std::shared_ptr<FoodPost> post = findPostOrThrow(postId);
    post->restoreCancelledClaim(winner, requests);
}

void SurplusService::confirmPickup(int postId) {
    std::shared_ptr<FoodPost> post = findPostOrThrow(postId);
    post->confirmPickup();
    board_->publishEvent(EventType::PostPickedUp, *post);
}

void SurplusService::advanceTime(int minutes) {
    clock_.advance(minutes);
    int now = clock_.now();
    std::vector<std::shared_ptr<FoodPost>> posts = repository_->listAll();
    for (std::size_t i = 0; i < posts.size(); ++i) {
        std::shared_ptr<FoodPost> post = posts[i];
        std::string state = post->stateName();
        if ((state == "Live" || state == "Reserved") && now >= post->expiresAt) {
            post->expire();
            board_->publishEvent(EventType::PostExpired, *post);
        } else if (state == "Live" && !post->urgent && (post->expiresAt - now) <= 30) {
            post->urgent = true;
            post->addHistory("Marked urgent");
            setStrategy("CLOSEST_FIRST");
            board_->publishEvent(EventType::PostUrgent, *post);
        }
    }
}

void SurplusService::setStrategy(const std::string& name) {
    std::map<std::string, std::shared_ptr<PickupStrategy>>::const_iterator it =
        strategies_.find(name);
    if (it == strategies_.end()) {
        throw InvalidActionError("Unknown pickup strategy: " + name);
    }
    currentStrategy_ = it->second;
}

void SurplusService::addPickupOption(int postId, const std::string& optionName) {
    std::shared_ptr<FoodPost> post = findPostOrThrow(postId);
    std::shared_ptr<PickupService> current = post->pickupService();
    if (optionName == "DELIVERY") {
        post->setPickupService(std::make_shared<DeliveryOption>(current));
    } else if (optionName == "REFRIGERATED") {
        post->setPickupService(std::make_shared<RefrigeratedOption>(current));
    } else {
        throw ValidationError("Unknown pickup option: " + optionName);
    }
    post->addHistory("Added pickup option: " + optionName + " (" +
                     post->pickupService()->describe() + ")");
}

void SurplusService::setReceiverChannel(int receiverId,
                                        const std::string& channelName) {
    std::shared_ptr<Receiver> receiver = findReceiverOrThrow(receiverId);
    if (channelName == "SMS") {
        receiver->setChannel(std::make_shared<SmsChannel>(smsApi_));
    } else if (channelName == "WHATSAPP") {
        receiver->setChannel(std::make_shared<WhatsAppChannel>(whatsappApi_));
    } else if (channelName == "EMAIL") {
        receiver->setChannel(std::make_shared<EmailChannel>(emailApi_));
    } else {
        throw ValidationError("Unknown notification channel: " + channelName);
    }
}

std::vector<std::shared_ptr<FoodPost>> SurplusService::listPosts(
    const PostFilter& filter) const {
    return repository_->listFiltered(filter.state, filter.area, filter.type);
}

std::vector<std::shared_ptr<User>> SurplusService::listUsers() const {
    std::vector<std::shared_ptr<User>> users;
    for (std::size_t i = 0; i < donors_.size(); ++i) {
        users.push_back(donors_[i]);
    }
    for (std::size_t i = 0; i < receivers_.size(); ++i) {
        users.push_back(receivers_[i]);
    }
    return users;
}

std::vector<std::shared_ptr<Donor>> SurplusService::listDonors() const {
    return donors_;
}

std::vector<std::shared_ptr<Receiver>> SurplusService::listReceivers() const {
    return receivers_;
}

std::vector<std::string> SurplusService::getInbox(int userId) const {
    for (std::size_t i = 0; i < receivers_.size(); ++i) {
        if (receivers_[i]->id == userId) {
            return receivers_[i]->inbox;
        }
    }
    for (std::size_t i = 0; i < donors_.size(); ++i) {
        if (donors_[i]->id == userId) {
            return donors_[i]->inbox;
        }
    }
    throw NotFoundError("User not found: " + std::to_string(userId));
}

std::vector<std::string> SurplusService::getHistory(int postId) const {
    return findPostOrThrow(postId)->history;
}

SummaryStat SurplusService::buildDonorStat(
    const Donor& donor,
    const std::vector<std::shared_ptr<FoodPost>>& posts) const {
    int meals = 0;
    int expired = 0;
    for (std::size_t i = 0; i < posts.size(); ++i) {
        if (posts[i]->donor && posts[i]->donor->id == donor.id) {
            if (posts[i]->stateName() == "PickedUp") {
                meals = meals + posts[i]->quantity;
            } else if (posts[i]->stateName() == "Expired") {
                expired = expired + 1;
            }
        }
    }
    return SummaryStat{
        "donor_" + donor.name,
        "meals_saved=" + std::to_string(meals) + ",expired=" + std::to_string(expired)};
}

std::vector<SummaryStat> SurplusService::getSummary() const {
    std::vector<std::shared_ptr<FoodPost>> posts = repository_->listAll();
    int mealsSaved = 0;
    int pickedUpCount = 0;
    int expiredCount = 0;
    int liveCount = 0;
    int reservedCount = 0;
    for (std::size_t i = 0; i < posts.size(); ++i) {
        std::string s = posts[i]->stateName();
        if (s == "PickedUp") {
            pickedUpCount = pickedUpCount + 1;
            mealsSaved = mealsSaved + posts[i]->quantity;
        } else if (s == "Expired") {
            expiredCount = expiredCount + 1;
        } else if (s == "Live") {
            liveCount = liveCount + 1;
        } else if (s == "Reserved") {
            reservedCount = reservedCount + 1;
        }
    }
    std::vector<SummaryStat> stats = {
        SummaryStat{"total_posts", std::to_string(posts.size())},
        SummaryStat{"meals_saved", std::to_string(mealsSaved)},
        SummaryStat{"posts_picked_up", std::to_string(pickedUpCount)},
        SummaryStat{"posts_expired", std::to_string(expiredCount)},
        SummaryStat{"posts_live", std::to_string(liveCount)},
        SummaryStat{"posts_reserved", std::to_string(reservedCount)}
    };
    for (std::size_t d = 0; d < donors_.size(); ++d) {
        stats.push_back(buildDonorStat(*donors_[d], posts));
    }
    return stats;
}

int SurplusService::getClock() const {
    return clock_.now();
}

std::string SurplusService::getStrategyName() const {
    return currentStrategy_->name();
}

std::string SurplusService::getPickupDescription(int postId) const {
    return findPostOrThrow(postId)->pickupService()->describe();
}

int SurplusService::getPickupEffort(int postId) const {
    return findPostOrThrow(postId)->pickupService()->effortPoints();
}

std::shared_ptr<Donor> SurplusService::findDonorOrThrow(int donorId) const {
    for (std::size_t i = 0; i < donors_.size(); ++i) {
        if (donors_[i]->id == donorId) {
            return donors_[i];
        }
    }
    throw NotFoundError("Donor not found: " + std::to_string(donorId));
}

std::shared_ptr<Receiver> SurplusService::findReceiverOrThrow(int receiverId) const {
    for (std::size_t i = 0; i < receivers_.size(); ++i) {
        if (receivers_[i]->id == receiverId) {
            return receivers_[i];
        }
    }
    throw NotFoundError("Receiver not found: " + std::to_string(receiverId));
}

std::shared_ptr<FoodPost> SurplusService::findPostOrThrow(int postId) const {
    return repository_->getById(postId);
}
