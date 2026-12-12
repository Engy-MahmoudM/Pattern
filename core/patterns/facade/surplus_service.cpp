#include "patterns/facade/surplus_service.hpp"
#include "common/errors.hpp"
#include "models/food_post.hpp"
#include "patterns/adapter/fake_services.hpp"
#include "patterns/chain/validators.hpp"
#include "patterns/command/claim_commands.hpp"
#include "patterns/command/command_history.hpp"
#include "patterns/decorator/pickup_service.hpp"
#include "patterns/factory/post_factory.hpp"
#include "patterns/observer/post_board.hpp"
#include "patterns/strategy/strategies.hpp"
#include "repository/post_repository.hpp"
using namespace std;

SurplusService::SurplusService()
    : factory_(make_shared<PostFactory>()),
      safetyChain_(buildDefaultChain()),
      repository_(make_shared<PostRepository>()),
      board_(make_shared<PostBoard>()),
      strategy_(make_shared<FirstComeFirstServed>()),
      urgentStrategy_(make_shared<ClosestFirst>()),
      history_(make_shared<CommandHistory>()),
      smsApi_(make_shared<FakeSmsApi>()),
      whatsAppApi_(make_shared<FakeWhatsAppApi>()),
      emailApi_(make_shared<FakeEmailApi>()),
      nextUserId_(1),
      nextPostId_(1) {}

int SurplusService::registerDonor(const string& name, const string& businessName,
                                  const string& area, int x, int y, bool verified) {
    shared_ptr<Donor> donor = make_shared<Donor>(nextUserId_, name, businessName, area, x, y, verified);
    nextUserId_ = nextUserId_ + 1;
    donors_.push_back(donor);
    board_->subscribe(donor);
    return donor->id();
}

int SurplusService::registerReceiver(const string& name, ReceiverType type, const string& area,
                                     int x, int y, const vector<string>& wantedAreas,
                                     const vector<string>& wantedTypes) {
    shared_ptr<Receiver> receiver =
        make_shared<Receiver>(nextUserId_, name, type, area, x, y, wantedAreas, wantedTypes);
    nextUserId_ = nextUserId_ + 1;
    receivers_.push_back(receiver);
    board_->subscribe(receiver);
    return receiver->id();
}

PostResult SurplusService::postFood(int donorId, const PostData& data) {
    shared_ptr<Donor> donor = findDonor(donorId);
    PostData located = data;
    located.area = donor->area();
    located.x = donor->x();
    located.y = donor->y();

    shared_ptr<FoodPost> post = factory_->createPost(nextPostId_, donor, located, clock_.now());
    ValidationResult safety = safetyChain_->check(*post, clock_.now());
    if (!safety.ok) {
        return PostResult{false, 0, safety.reason};
    }
    nextPostId_ = nextPostId_ + 1;
    post->setPickupService(make_shared<BasicPickup>());
    post->publish();
    repository_->add(post);
    board_->publishEvent(EventType::PostLive, *post);
    return PostResult{true, post->id(), ""};
}

void SurplusService::requestClaim(int postId, int receiverId) {
    shared_ptr<FoodPost> post = findPost(postId);
    ClaimRequest request;
    request.receiver = findReceiver(receiverId);
    request.requestedAt = clock_.now();
    post->requestClaim(request);
}

int SurplusService::resolveClaims(int postId) {
    shared_ptr<FoodPost> post = findPost(postId);
    shared_ptr<PickupStrategy> rule = strategy_;
    if (post->isUrgent()) {
        rule = urgentStrategy_;
    }
    shared_ptr<ResolveClaimsCommand> command = make_shared<ResolveClaimsCommand>(post, rule, board_);
    history_->run(command);
    return command->winnerId();
}

void SurplusService::cancelClaim(int postId) {
    shared_ptr<FoodPost> post = findPost(postId);
    history_->run(make_shared<CancelClaimCommand>(post, board_));
}

void SurplusService::confirmPickup(int postId) {
    shared_ptr<FoodPost> post = findPost(postId);
    post->confirmPickup();
    board_->publishEvent(EventType::PostPickedUp, *post);
}

void SurplusService::advanceTime(int minutes) {
    clock_.advance(minutes);
    for (const shared_ptr<FoodPost>& post : repository_->all()) {
        int minutesLeft = post->expiresAt() - clock_.now();
        if (post->isOpen() && minutesLeft <= 0) {
            post->expire();
            board_->publishEvent(EventType::PostExpired, *post);
        } else if (post->acceptsClaims() && !post->isUrgent() && minutesLeft <= URGENT_MINUTES) {
            post->markUrgent();
            post->addHistory("Marked urgent: " + to_string(minutesLeft) + " minutes left");
            board_->publishEvent(EventType::PostUrgent, *post);
        }
    }
}

void SurplusService::setStrategy(const string& name) {
    if (name == "FIRST_COME") {
        strategy_ = make_shared<FirstComeFirstServed>();
    } else if (name == "CHARITY_FIRST") {
        strategy_ = make_shared<CharityFirst>();
    } else if (name == "CLOSEST_FIRST") {
        strategy_ = make_shared<ClosestFirst>();
    } else {
        throw ValidationError("Unknown strategy: " + name);
    }
}
