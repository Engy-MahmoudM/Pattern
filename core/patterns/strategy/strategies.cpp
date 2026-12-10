#include "patterns/strategy/strategies.h"
#include "models/food_post.h"
#include "models/users.h"

static int findEarliestIndex(const std::vector<ClaimRequest>& requests) {
    if (requests.empty()) {
        return -1;
    }
    int bestIndex = 0;
    for (std::size_t i = 1; i < requests.size(); ++i) {
        if (requests[i].requestedAt < requests[bestIndex].requestedAt) {
            bestIndex = static_cast<int>(i);
        }
    }
    return bestIndex;
}

static int squaredDistance(const Receiver& receiver, const FoodPost& post) {
    int dx = receiver.x - post.x;
    int dy = receiver.y - post.y;
    return dx * dx + dy * dy;
}

int FirstComeFirstServed::choose(const std::vector<ClaimRequest>& requests,
                                 const FoodPost&) const {
    return findEarliestIndex(requests);
}

std::string FirstComeFirstServed::name() const {
    return "FIRST_COME";
}

int CharityFirst::choose(const std::vector<ClaimRequest>& requests,
                         const FoodPost&) const {
    if (requests.empty()) {
        return -1;
    }
    int bestCharity = -1;
    for (std::size_t i = 0; i < requests.size(); ++i) {
        std::shared_ptr<Receiver> recv = requests[i].receiver;
        if (recv && recv->type == ReceiverType::CHARITY) {
            if (bestCharity == -1 ||
                requests[i].requestedAt < requests[bestCharity].requestedAt) {
                bestCharity = static_cast<int>(i);
            }
        }
    }
    if (bestCharity != -1) {
        return bestCharity;
    }
    return findEarliestIndex(requests);
}

std::string CharityFirst::name() const {
    return "CHARITY_FIRST";
}

int ClosestFirst::choose(const std::vector<ClaimRequest>& requests,
                         const FoodPost& post) const {
    if (requests.empty()) {
        return -1;
    }
    int bestIndex = 0;
    int bestDist = squaredDistance(*requests[0].receiver, post);
    for (std::size_t i = 1; i < requests.size(); ++i) {
        int dist = squaredDistance(*requests[i].receiver, post);
        if (dist < bestDist) {
            bestDist = dist;
            bestIndex = static_cast<int>(i);
        } else if (dist == bestDist &&
                   requests[i].requestedAt < requests[bestIndex].requestedAt) {
            bestIndex = static_cast<int>(i);
        }
    }
    return bestIndex;
}

std::string ClosestFirst::name() const {
    return "CLOSEST_FIRST";
}
