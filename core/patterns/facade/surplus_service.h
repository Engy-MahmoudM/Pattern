#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "common/clock.h"
#include "models/claim_request.h"
#include "models/post_data.h"
#include "models/users.h"

class CommandHistory;
class FakeEmailApi;
class FakeSmsApi;
class FakeWhatsAppApi;
class FoodPost;
class PickupStrategy;
class PostBoard;
class PostFactory;
class PostRepository;
class Validator;

// Result of SurplusService::postFood; safety rejection returns ok=false without throwing.
struct PostResult {
    bool ok = false;
    int postId = 0;
    std::string reason;
};

// Filter criteria for SurplusService::listPosts.
struct PostFilter {
    std::string state;
    std::string area;
    std::string type;
};

// Key/value statistic entry returned by SurplusService::getSummary.
struct SummaryStat {
    std::string name;
    std::string value;
};

// Facade: single high-level entry point coordinating factory, chain, state, board, strategy, and repository.
class SurplusService {
public:
    SurplusService();

    int registerDonor(const std::string& name,
                      const std::string& businessName,
                      const std::string& area,
                      int x,
                      int y,
                      bool verified);
    int registerReceiver(const std::string& name,
                         ReceiverType type,
                         const std::string& area,
                         int x,
                         int y,
                         const std::vector<std::string>& wantedAreas,
                         const std::vector<std::string>& wantedTypes);

    PostResult postFood(int donorId, const PostData& data);
    void requestClaim(int postId, int receiverId);
    int resolveClaims(int postId);
    void cancelClaim(int postId);
    void confirmPickup(int postId);
    void advanceTime(int minutes);
    void setStrategy(const std::string& name);
    void addPickupOption(int postId, const std::string& optionName);
    void setReceiverChannel(int receiverId, const std::string& channelName);
    void undo();

    // Command receiver helpers called by ResolveClaimsCommand and CancelClaimCommand.
    std::shared_ptr<FoodPost> findPost(int postId) const;
    int executeResolveClaims(int postId);
    void undoResolveClaims(int postId);
    void executeCancelClaim(int postId);
    void undoCancelClaim(int postId,
                         std::shared_ptr<Receiver> winner,
                         const std::vector<ClaimRequest>& requests);

    std::vector<std::shared_ptr<FoodPost>> listPosts(const PostFilter& filter) const;
    std::vector<std::shared_ptr<User>> listUsers() const;
    std::vector<std::shared_ptr<Donor>> listDonors() const;
    std::vector<std::shared_ptr<Receiver>> listReceivers() const;
    std::vector<std::string> getInbox(int userId) const;
    std::vector<std::string> getHistory(int postId) const;
    std::vector<SummaryStat> getSummary() const;
    int getClock() const;
    std::string getStrategyName() const;
    std::string getPickupDescription(int postId) const;
    int getPickupEffort(int postId) const;

private:
    std::shared_ptr<Donor> findDonorOrThrow(int donorId) const;
    std::shared_ptr<Receiver> findReceiverOrThrow(int receiverId) const;
    std::shared_ptr<FoodPost> findPostOrThrow(int postId) const;
    SummaryStat buildDonorStat(const Donor& donor,
                               const std::vector<std::shared_ptr<FoodPost>>& posts) const;

    Clock clock_;
    std::shared_ptr<PostFactory> factory_;
    std::shared_ptr<Validator> chain_;
    std::shared_ptr<PostRepository> repository_;
    std::shared_ptr<PostBoard> board_;
    std::shared_ptr<CommandHistory> commandHistory_;
    std::shared_ptr<FakeSmsApi> smsApi_;
    std::shared_ptr<FakeWhatsAppApi> whatsappApi_;
    std::shared_ptr<FakeEmailApi> emailApi_;
    std::map<std::string, std::shared_ptr<PickupStrategy>> strategies_;
    std::shared_ptr<PickupStrategy> currentStrategy_;
    std::vector<std::shared_ptr<Donor>> donors_;
    std::vector<std::shared_ptr<Receiver>> receivers_;
    int nextUserId_ = 1;
    int nextPostId_ = 1;
};
