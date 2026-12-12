#include <string>
#include "patterns/facade/surplus_service.hpp"
#include "common/errors.hpp"
#include "models/food_post.hpp"
#include "patterns/strategy/pickup_strategy.hpp"
#include "repository/post_repository.hpp"
using namespace std;

shared_ptr<Donor> SurplusService::findDonor(int id) const {
    for (const shared_ptr<Donor>& donor : donors_) {
        if (donor->id() == id) {
            return donor;
        }
    }
    throw NotFoundError("No donor with id " + to_string(id));
}

shared_ptr<Receiver> SurplusService::findReceiver(int id) const {
    for (const shared_ptr<Receiver>& receiver : receivers_) {
        if (receiver->id() == id) {
            return receiver;
        }
    }
    throw NotFoundError("No receiver with id " + to_string(id));
}

shared_ptr<User> SurplusService::findUser(int id) const {
    for (const shared_ptr<Donor>& donor : donors_) {
        if (donor->id() == id) {
            return donor;
        }
    }
    return findReceiver(id);
}

shared_ptr<FoodPost> SurplusService::findPost(int id) const {
    return repository_->findById(id);
}

PostSummary SurplusService::summarize(const FoodPost& post) const {
    PostSummary summary;
    summary.id = post.id();
    summary.title = post.title();
    summary.type = post.typeName();
    summary.state = post.stateName();
    summary.donorName = post.donor()->name();
    summary.area = post.area();
    summary.minutesLeft = post.expiresAt() - clock_.now();
    if (summary.minutesLeft < 0 || !post.isOpen()) {
        summary.minutesLeft = 0;
    }
    summary.winnerName = "-";
    if (post.claimedBy()) {
        summary.winnerName = post.claimedBy()->name();
    }
    summary.urgent = post.isUrgent();
    return summary;
}

vector<PostSummary> SurplusService::listPosts(const PostFilter& filter) const {
    vector<PostSummary> result;
    for (const shared_ptr<FoodPost>& post : repository_->all()) {
        bool stateOk = filter.state.empty() || filter.state == post->stateName();
        bool areaOk = filter.area.empty() || filter.area == post->area();
        bool typeOk = filter.type.empty() || filter.type == post->typeName();
        if (stateOk && areaOk && typeOk) {
            result.push_back(summarize(*post));
        }
    }
    return result;
}

vector<UserSummary> SurplusService::listUsers() const {
    vector<UserSummary> result;
    for (const shared_ptr<Donor>& donor : donors_) {
        result.push_back(UserSummary{"DONOR", donor->id(), donor->name(), donor->businessName(), "",
                                     donor->area(), donor->isVerified()});
    }
    for (const shared_ptr<Receiver>& receiver : receivers_) {
        result.push_back(UserSummary{"RECEIVER", receiver->id(), receiver->name(), "",
                                     receiverTypeName(receiver->type()), receiver->area(), false});
    }
    return result;
}

vector<string> SurplusService::getInbox(int userId) const {
    return findUser(userId)->inbox();
}

vector<string> SurplusService::getHistory(int postId) const {
    return findPost(postId)->history();
}

vector<SummaryStat> SurplusService::getSummary() const {
    int live = 0;
    int reserved = 0;
    int pickedUp = 0;
    int expired = 0;
    int mealsSaved = 0;
    for (const shared_ptr<FoodPost>& post : repository_->all()) {
        string state = post->stateName();
        if (state == "Live") { live = live + 1; }
        if (state == "Reserved") { reserved = reserved + 1; }
        if (state == "Expired") { expired = expired + 1; }
        if (state == "PickedUp") {
            pickedUp = pickedUp + 1;
            mealsSaved = mealsSaved + post->quantity();
        }
    }
    vector<SummaryStat> stats;
    stats.push_back(SummaryStat{"posts", repository_->count()});
    stats.push_back(SummaryStat{"live", live});
    stats.push_back(SummaryStat{"reserved", reserved});
    stats.push_back(SummaryStat{"pickedUp", pickedUp});
    stats.push_back(SummaryStat{"expired", expired});
    stats.push_back(SummaryStat{"mealsSaved", mealsSaved});
    addChannelStats(stats);
    addDonorStats(stats);
    return stats;
}

void SurplusService::addDonorStats(vector<SummaryStat>& stats) const {
    for (const shared_ptr<Donor>& donor : donors_) {
        int saved = 0;
        int expired = 0;
        for (const shared_ptr<FoodPost>& post : repository_->all()) {
            if (post->donor() != donor) {
                continue;
            }
            if (post->stateName() == "PickedUp") {
                saved = saved + post->quantity();
            } else if (post->stateName() == "Expired") {
                expired = expired + 1;
            }
        }
        stats.push_back(SummaryStat{"mealsSaved: " + donor->name(), saved});
        stats.push_back(SummaryStat{"postsExpired: " + donor->name(), expired});
    }
}

int SurplusService::getClock() const {
    return clock_.now();
}

string SurplusService::getStrategyName() const {
    return strategy_->name();
}
