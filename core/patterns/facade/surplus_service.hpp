#pragma once
#include <memory>
#include <string>
#include <vector>
#include "common/clock.hpp"
#include "models/post_data.hpp"
#include "models/users.hpp"
using namespace std;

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
    string reason;
};

// Filters for listPosts. An empty field means "any".
struct PostFilter {
    string state;
    string area;
    string type;
};

// Read-only copy of one post, with exactly the fields the GUI shows.
struct PostSummary {
    int id;
    string title;
    string type;
    string state;
    string donorName;
    string area;
    int minutesLeft;
    string winnerName;
    bool urgent;
};

// Read-only copy of one user. role is "DONOR" or "RECEIVER".
struct UserSummary {
    string role;
    int id;
    string name;
    string business;
    string receiverType;
    string area;
    bool verified;
};

// One line of the impact summary, e.g. {"mealsSaved", 20}.
struct SummaryStat {
    string name;
    int value;
};

// Facade: the one entry point to the core. It wires the subsystems together
// (factory, safety chain, repository, board, pickup strategy, clock) and hides them.
class SurplusService {
public:
    SurplusService();

    int registerDonor(const string& name, const string& businessName,
                      const string& area, int x, int y, bool verified);
    int registerReceiver(const string& name, ReceiverType type, const string& area, int x, int y,
                         const vector<string>& wantedAreas, const vector<string>& wantedTypes);

    PostResult postFood(int donorId, const PostData& data);
    void requestClaim(int postId, int receiverId);
    int resolveClaims(int postId);
    void cancelClaim(int postId);
    void confirmPickup(int postId);
    void advanceTime(int minutes);
    void setStrategy(const string& name);
    void addOption(int postId, const string& optionName);
    void undo();
    void setChannel(int receiverId, const string& channelName);

    vector<PostSummary> listPosts(const PostFilter& filter) const;
    vector<UserSummary> listUsers() const;
    vector<string> getInbox(int userId) const;
    vector<string> getHistory(int postId) const;
    vector<SummaryStat> getSummary() const;
    int getClock() const;
    string getStrategyName() const;

private:
    static const int URGENT_MINUTES = 30;

    shared_ptr<Donor> findDonor(int id) const;
    shared_ptr<Receiver> findReceiver(int id) const;
    shared_ptr<User> findUser(int id) const;
    shared_ptr<FoodPost> findPost(int id) const;
    PostSummary summarize(const FoodPost& post) const;
    void addDonorStats(vector<SummaryStat>& stats) const;
    void addChannelStats(vector<SummaryStat>& stats) const;

    Clock clock_;
    shared_ptr<PostFactory> factory_;
    shared_ptr<Validator> safetyChain_;
    shared_ptr<PostRepository> repository_;
    shared_ptr<PostBoard> board_;
    shared_ptr<PickupStrategy> strategy_;
    shared_ptr<PickupStrategy> urgentStrategy_;
    shared_ptr<CommandHistory> history_;
    shared_ptr<FakeSmsApi> smsApi_;
    shared_ptr<FakeWhatsAppApi> whatsAppApi_;
    shared_ptr<FakeEmailApi> emailApi_;
    vector<shared_ptr<Donor>> donors_;
    vector<shared_ptr<Receiver>> receivers_;
    int nextUserId_;
    int nextPostId_;
};
