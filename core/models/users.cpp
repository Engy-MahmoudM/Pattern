#include "models/users.h"
#include "models/food_post.h"

static bool containsValue(const std::vector<std::string>& items,
                          const std::string& target) {
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i] == target) {
            return true;
        }
    }
    return false;
}

User::User(int userId,
           const std::string& userName,
           const std::string& userArea,
           int posX,
           int posY)
    : id(userId), name(userName), area(userArea), x(posX), y(posY) {}

Donor::Donor(int userId,
             const std::string& userName,
             const std::string& business,
             const std::string& userArea,
             int posX,
             int posY,
             bool isVerified)
    : User(userId, userName, userArea, posX, posY),
      businessName(business),
      verified(isVerified) {}

std::string Donor::roleName() const {
    return "Donor";
}

bool Donor::wants(EventType event, const FoodPost& post) const {
    if (!post.donor || post.donor->id != id) {
        return false;
    }
    return event == EventType::PostReserved ||
           event == EventType::PostPickedUp ||
           event == EventType::PostExpired;
}

void Donor::update(EventType event, const FoodPost& post) {
    if (event == EventType::PostReserved) {
        std::string winner = post.claimedBy ? post.claimedBy->name : "unknown";
        inbox.push_back("Post #" + std::to_string(post.id) + " (" + post.title +
                        ") reserved by " + winner);
    } else if (event == EventType::PostPickedUp) {
        inbox.push_back("Post #" + std::to_string(post.id) + " (" + post.title +
                        ") picked up");
    } else if (event == EventType::PostExpired) {
        inbox.push_back("Post #" + std::to_string(post.id) + " (" + post.title +
                        ") expired");
    }
}

Receiver::Receiver(int userId,
                   const std::string& userName,
                   ReceiverType receiverType,
                   const std::string& userArea,
                   int posX,
                   int posY,
                   const std::vector<std::string>& areas,
                   const std::vector<std::string>& types)
    : User(userId, userName, userArea, posX, posY),
      type(receiverType),
      wantedAreas(areas),
      wantedTypes(types) {}

std::string Receiver::roleName() const {
    return "Receiver";
}

bool Receiver::wants(EventType event, const FoodPost& post) const {
    bool typeMatch = containsValue(wantedTypes, post.postType());
    bool areaMatch = containsValue(wantedAreas, post.area);

    if (event == EventType::PostLive || event == EventType::ClaimCancelled) {
        return typeMatch && areaMatch;
    }
    if (event == EventType::PostUrgent) {
        // Urgent posts ignore the area filter so nearby/all matching subscribers are reached.
        return typeMatch;
    }
    if (event == EventType::PostReserved || event == EventType::PostExpired) {
        return post.claimedBy && post.claimedBy->id == id;
    }
    return false;
}

void Receiver::update(EventType event, const FoodPost& post) {
    if (event == EventType::PostLive) {
        inbox.push_back("New " + post.postType() + " post #" + std::to_string(post.id) +
                        ": " + post.title + " in " + post.area);
    } else if (event == EventType::PostUrgent) {
        inbox.push_back("URGENT post #" + std::to_string(post.id) + ": " +
                        post.title + " in " + post.area);
    } else if (event == EventType::ClaimCancelled) {
        inbox.push_back("Available again post #" + std::to_string(post.id) + ": " +
                        post.title + " in " + post.area);
    } else if (event == EventType::PostReserved) {
        inbox.push_back("You won claim for post #" + std::to_string(post.id) + ": " +
                        post.title);
    } else if (event == EventType::PostExpired) {
        inbox.push_back("Reserved post #" + std::to_string(post.id) + " expired");
    }
}
