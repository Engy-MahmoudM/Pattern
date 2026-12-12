#include "models/users.hpp"
#include "models/food_post.hpp"
#include "patterns/adapter/notification_channel.hpp"
using namespace std;

string receiverTypeName(ReceiverType type) {
    if (type == ReceiverType::CHARITY) {
        return "CHARITY";
    }
    return "INDIVIDUAL";
}

static bool listAllows(const vector<string>& list, const string& value) {
    if (list.empty()) {
        return true;
    }
    for (const string& item : list) {
        if (item == value) {
            return true;
        }
    }
    return false;
}

User::User(int id, const string& name, const string& area, int x, int y)
    : id_(id), name_(name), area_(area), x_(x), y_(y) {}

void User::addMessage(const string& message) {
    inbox_.push_back(message);
}

Donor::Donor(int id, const string& name, const string& businessName,
             const string& area, int x, int y, bool verified)
    : User(id, name, area, x, y), businessName_(businessName), verified_(verified) {}

Receiver::Receiver(int id, const string& name, ReceiverType type, const string& area, int x, int y,
                   const vector<string>& wantedAreas, const vector<string>& wantedTypes)
    : User(id, name, area, x, y), type_(type), wantedAreas_(wantedAreas), wantedTypes_(wantedTypes) {}

bool Receiver::wantsArea(const string& area) const {
    return listAllows(wantedAreas_, area);
}

bool Receiver::wantsType(const string& postType) const {
    return listAllows(wantedTypes_, postType);
}

bool Donor::wants(EventType event, const FoodPost& post) const {
    if (!post.donor() || post.donor()->id() != id()) {
        return false;
    }
    return event == EventType::PostReserved || event == EventType::PostPickedUp ||
           event == EventType::PostExpired;
}

void Donor::update(EventType event, const FoodPost& post) {
    addMessage("[" + eventName(event) + "] Your post #" + to_string(post.id()) + ": " + post.describe());
}

bool Receiver::wants(EventType event, const FoodPost& post) const {
    if (event == EventType::PostLive || event == EventType::ClaimCancelled) {
        return wantsArea(post.area()) && wantsType(post.typeName());
    }
    if (event == EventType::PostUrgent) {
        return wantsType(post.typeName());
    }
    if (event == EventType::PostReserved) {
        return post.claimedBy() && post.claimedBy()->id() == id();
    }
    return false;
}

void Receiver::update(EventType event, const FoodPost& post) {
    string from = "unknown donor";
    if (post.donor()) {
        from = post.donor()->businessName();
    }
    string message = "[" + eventName(event) + "] Post #" + to_string(post.id()) + ": " +
                          post.describe() + " from " + from + " in " + post.area();
    addMessage(message);
    if (channel_) {
        channel_->send(name(), message);
    }
}
