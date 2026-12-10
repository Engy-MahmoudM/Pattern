#pragma once
#include <memory>
#include <string>
#include <vector>
#include "common/clock.h"
#include "models/post_data.h"
#include "models/users.h"

// The subsystems are only forward-declared, so code that includes this header
// (the protocol layer and the demo) never sees the factory, chain, board or strategies.
class FoodPost;
class PostFactory;
class Validator;
class PostRepository;
class PostBoard;
class PickupStrategy;
class CommandHistory;
class FakeSmsApi;
class FakeWhatsAppApi;
class FakeEmailApi;

// Result of postFood. A safety rejection is a normal result (ok = false), not an exception.
struct PostResult {
    bool ok;
    int postId;
    std::string reason;
};

// Filters for listPosts. An empty field means "any".
struct PostFilter {
    std::string state;
    std::string area;
    std::string type;
};

// Read-only copy of one post, with exactly the fields the GUI shows.
struct PostSummary {
    int id;
    std::string title;
    std::string type;
    std::string state;
    std::string donorName;
    std::string area;
    int minutesLeft;
    std::string winnerName;   // "-" when nobody has won the post
    bool urgent;
};

// Read-only copy of one user. role is "DONOR" or "RECEIVER".
struct UserSummary {
    std::string role;
    int id;
    std::string name;
    std::string business;       // donors only
    std::string receiverType;   // receivers only: CHARITY or INDIVIDUAL
    std::string area;
    bool verified;              // donors only
};

// One line of the impact summary, e.g. {"mealsSaved", 20}.
struct SummaryStat {
    std::string name;
    int value;
};

// Facade: the one entry point to the core. It wires the subsystems together
// (factory, safety chain, repository, board, pickup strategy, clock) and hides them.
class SurplusService {
public:
    SurplusService();

    int registerDonor(const std::string& name, const std::string& businessName,
                      const std::string& area, int x, int y, bool verified);
    int registerReceiver(const std::string& name, ReceiverType type, const std::string& area, int x, int y,
                         const std::vector<std::string>& wantedAreas, const std::vector<std::string>& wantedTypes);

    PostResult postFood(int donorId, const PostData& data);
    void requestClaim(int postId, int receiverId);
    int resolveClaims(int postId);
    void cancelClaim(int postId);
    void confirmPickup(int postId);
    void advanceTime(int minutes);
    void setStrategy(const std::string& name);
    // Tier 2 (Decorator): wraps the post's pickup service in DELIVERY or REFRIGERATED.
    void addOption(int postId, const std::string& optionName);
    // Tier 2 (Command): undoes the newest resolve or cancel.
    void undo();
    // Tier 2 (Adapter): SMS, WHATSAPP or EMAIL for one receiver's alerts.
    void setChannel(int receiverId, const std::string& channelName);

    // Read-only getters (defined in surplus_service_queries.cpp).
    // Tier 2 methods above (addOption, undo, setChannel) are in surplus_service_tier2.cpp.
    std::vector<PostSummary> listPosts(const PostFilter& filter) const;
    std::vector<UserSummary> listUsers() const;
    std::vector<std::string> getInbox(int userId) const;
    std::vector<std::string> getHistory(int postId) const;
    std::vector<SummaryStat> getSummary() const;
    int getClock() const;
    std::string getStrategyName() const;

private:
    // F13: a Live post with this many minutes (or fewer) left becomes urgent.
    static const int URGENT_MINUTES = 30;

    std::shared_ptr<Donor> findDonor(int id) const;
    std::shared_ptr<Receiver> findReceiver(int id) const;
    std::shared_ptr<User> findUser(int id) const;
    std::shared_ptr<FoodPost> findPost(int id) const;
    PostSummary summarize(const FoodPost& post) const;
    void addDonorStats(std::vector<SummaryStat>& stats) const;
    void addChannelStats(std::vector<SummaryStat>& stats) const;

    Clock clock_;
    std::shared_ptr<PostFactory> factory_;
    std::shared_ptr<Validator> safetyChain_;
    std::shared_ptr<PostRepository> repository_;
    std::shared_ptr<PostBoard> board_;
    std::shared_ptr<PickupStrategy> strategy_;
    std::shared_ptr<PickupStrategy> urgentStrategy_;   // F13: always ClosestFirst
    std::shared_ptr<CommandHistory> history_;          // Tier 2: resolve/cancel for undo
    std::shared_ptr<FakeSmsApi> smsApi_;               // Tier 2: the fake services behind
    std::shared_ptr<FakeWhatsAppApi> whatsAppApi_;     // the channel adapters
    std::shared_ptr<FakeEmailApi> emailApi_;
    std::vector<std::shared_ptr<Donor>> donors_;
    std::vector<std::shared_ptr<Receiver>> receivers_;
    int nextUserId_;
    int nextPostId_;
};
