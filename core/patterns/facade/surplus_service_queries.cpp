// Read-only part of the Facade (SurplusService): lookups, lists and the summary.
// Kept in its own file so each file stays short; nothing here changes any data.
#include <string>
#include "patterns/facade/surplus_service.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "patterns/adapter/fake_services.h"
#include "patterns/strategy/pickup_strategy.h"
#include "repository/post_repository.h"

// ---- Lookups: unknown ids always become NotFoundError ----

std::shared_ptr<Donor> SurplusService::findDonor(int id) const {
    for (const std::shared_ptr<Donor>& donor : donors_) {
        if (donor->id() == id) {
            return donor;
        }
    }
    throw NotFoundError("No donor with id " + std::to_string(id));
}

std::shared_ptr<Receiver> SurplusService::findReceiver(int id) const {
    for (const std::shared_ptr<Receiver>& receiver : receivers_) {
        if (receiver->id() == id) {
            return receiver;
        }
    }
    throw NotFoundError("No receiver with id " + std::to_string(id));
}

std::shared_ptr<User> SurplusService::findUser(int id) const {
    for (const std::shared_ptr<Donor>& donor : donors_) {
        if (donor->id() == id) {
            return donor;
        }
    }
    return findReceiver(id);   // throws NotFoundError if nobody has this id
}

std::shared_ptr<FoodPost> SurplusService::findPost(int id) const {
    return repository_->findById(id);
}

// ---- Lists ----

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
        summary.minutesLeft = 0;   // finished posts have no time left
    }
    summary.winnerName = "-";
    if (post.claimedBy()) {
        summary.winnerName = post.claimedBy()->name();
    }
    summary.urgent = post.isUrgent();
    return summary;
}

std::vector<PostSummary> SurplusService::listPosts(const PostFilter& filter) const {
    std::vector<PostSummary> result;
    for (const std::shared_ptr<FoodPost>& post : repository_->all()) {
        bool stateOk = filter.state.empty() || filter.state == post->stateName();
        bool areaOk = filter.area.empty() || filter.area == post->area();
        bool typeOk = filter.type.empty() || filter.type == post->typeName();
        if (stateOk && areaOk && typeOk) {
            result.push_back(summarize(*post));
        }
    }
    return result;
}

std::vector<UserSummary> SurplusService::listUsers() const {
    std::vector<UserSummary> result;
    for (const std::shared_ptr<Donor>& donor : donors_) {
        result.push_back(UserSummary{"DONOR", donor->id(), donor->name(), donor->businessName(), "",
                                     donor->area(), donor->isVerified()});
    }
    for (const std::shared_ptr<Receiver>& receiver : receivers_) {
        result.push_back(UserSummary{"RECEIVER", receiver->id(), receiver->name(), "",
                                     receiverTypeName(receiver->type()), receiver->area(), false});
    }
    return result;
}

std::vector<std::string> SurplusService::getInbox(int userId) const {
    return findUser(userId)->inbox();
}

std::vector<std::string> SurplusService::getHistory(int postId) const {
    return findPost(postId)->history();
}

// F17 impact summary: posts per state, food saved overall, then the same per donor.
std::vector<SummaryStat> SurplusService::getSummary() const {
    int live = 0;
    int reserved = 0;
    int pickedUp = 0;
    int expired = 0;
    int mealsSaved = 0;
    for (const std::shared_ptr<FoodPost>& post : repository_->all()) {
        std::string state = post->stateName();
        if (state == "Live") { live = live + 1; }
        if (state == "Reserved") { reserved = reserved + 1; }
        if (state == "Expired") { expired = expired + 1; }
        if (state == "PickedUp") {
            pickedUp = pickedUp + 1;
            mealsSaved = mealsSaved + post->quantity();
        }
    }
    std::vector<SummaryStat> stats;
    stats.push_back(SummaryStat{"posts", repository_->count()});
    stats.push_back(SummaryStat{"live", live});
    stats.push_back(SummaryStat{"reserved", reserved});
    stats.push_back(SummaryStat{"pickedUp", pickedUp});
    stats.push_back(SummaryStat{"expired", expired});
    stats.push_back(SummaryStat{"mealsSaved", mealsSaved});
    stats.push_back(SummaryStat{"sentBySms", static_cast<int>(smsApi_->sent().size())});
    stats.push_back(SummaryStat{"sentByWhatsApp", static_cast<int>(whatsAppApi_->sent().size())});
    stats.push_back(SummaryStat{"sentByEmail", static_cast<int>(emailApi_->sent().size())});
    addDonorStats(stats);
    return stats;
}

// Two lines per donor: how much of their food was saved and how many posts expired.
void SurplusService::addDonorStats(std::vector<SummaryStat>& stats) const {
    for (const std::shared_ptr<Donor>& donor : donors_) {
        int saved = 0;
        int expired = 0;
        for (const std::shared_ptr<FoodPost>& post : repository_->all()) {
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

std::string SurplusService::getStrategyName() const {
    return strategy_->name();
}
