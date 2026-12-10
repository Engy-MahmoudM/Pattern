#include "models/users.h"
#include "models/food_post.h"
#include "patterns/adapter/notification_channel.h"

std::string receiverTypeName(ReceiverType type) {
    if (type == ReceiverType::CHARITY) {
        return "CHARITY";
    }
    return "INDIVIDUAL";
}

// True when the list is empty (no preference) or contains the value.
static bool listAllows(const std::vector<std::string>& list, const std::string& value) {
    if (list.empty()) {
        return true;
    }
    for (const std::string& item : list) {
        if (item == value) {
            return true;
        }
    }
    return false;
}

User::User(int id, const std::string& name, const std::string& area, int x, int y)
    : id_(id), name_(name), area_(area), x_(x), y_(y) {}

void User::addMessage(const std::string& message) {
    inbox_.push_back(message);
}

Donor::Donor(int id, const std::string& name, const std::string& businessName,
             const std::string& area, int x, int y, bool verified)
    : User(id, name, area, x, y), businessName_(businessName), verified_(verified) {}

Receiver::Receiver(int id, const std::string& name, ReceiverType type, const std::string& area, int x, int y,
                   const std::vector<std::string>& wantedAreas, const std::vector<std::string>& wantedTypes)
    : User(id, name, area, x, y), type_(type), wantedAreas_(wantedAreas), wantedTypes_(wantedTypes) {}

bool Receiver::wantsArea(const std::string& area) const {
    return listAllows(wantedAreas_, area);
}

bool Receiver::wantsType(const std::string& postType) const {
    return listAllows(wantedTypes_, postType);
}

// ---- Observer behaviour ----

bool Donor::wants(EventType event, const FoodPost& post) const {
    // Only news about my own posts, and only the events a donor acts on.
    if (!post.donor() || post.donor()->id() != id()) {
        return false;
    }
    return event == EventType::PostReserved || event == EventType::PostPickedUp ||
           event == EventType::PostExpired;
}

void Donor::update(EventType event, const FoodPost& post) {
    addMessage("[" + eventName(event) + "] Your post #" + std::to_string(post.id()) + ": " + post.describe());
}

bool Receiver::wants(EventType event, const FoodPost& post) const {
    if (event == EventType::PostLive || event == EventType::ClaimCancelled) {
        return wantsArea(post.area()) && wantsType(post.typeName());
    }
    if (event == EventType::PostUrgent) {
        // Urgent food goes to everyone who wants this type, whatever the area.
        return wantsType(post.typeName());
    }
    if (event == EventType::PostReserved) {
        // Only the winner hears about the reservation.
        return post.claimedBy() && post.claimedBy()->id() == id();
    }
    return false;
}

void Receiver::update(EventType event, const FoodPost& post) {
    std::string from = "unknown donor";
    if (post.donor()) {
        from = post.donor()->businessName();
    }
    std::string message = "[" + eventName(event) + "] Post #" + std::to_string(post.id()) + ": " +
                          post.describe() + " from " + from + " in " + post.area();
    addMessage(message);
    // Adapter: one call, whatever service is behind the channel (SMS, WhatsApp, e-mail).
    if (channel_) {
        channel_->send(name(), message);
    }
}
