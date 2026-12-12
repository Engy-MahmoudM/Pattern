#include "patterns/strategy/strategies.hpp"
#include <cstddef>
#include "models/food_post.hpp"
#include "models/users.hpp"
using namespace std;

static bool isEarlier(const ClaimRequest& a, const ClaimRequest& b) {
    return a.requestedAt < b.requestedAt;
}

static int squaredDistance(const ClaimRequest& request, const FoodPost& post) {
    int dx = request.receiver->x() - post.x();
    int dy = request.receiver->y() - post.y();
    return dx * dx + dy * dy;
}

int FirstComeFirstServed::choose(const vector<ClaimRequest>& requests, const FoodPost&) const {
    int best = -1;
    for (size_t i = 0; i < requests.size(); i++) {
        if (best == -1 || isEarlier(requests[i], requests[static_cast<size_t>(best)])) {
            best = static_cast<int>(i);
        }
    }
    return best;
}

int CharityFirst::choose(const vector<ClaimRequest>& requests, const FoodPost& post) const {
    int best = -1;
    for (size_t i = 0; i < requests.size(); i++) {
        if (requests[i].receiver->type() != ReceiverType::CHARITY) {
            continue;
        }
        if (best == -1 || isEarlier(requests[i], requests[static_cast<size_t>(best)])) {
            best = static_cast<int>(i);
        }
    }
    if (best != -1) {
        return best;
    }
    FirstComeFirstServed fallback;
    return fallback.choose(requests, post);
}

int ClosestFirst::choose(const vector<ClaimRequest>& requests, const FoodPost& post) const {
    int best = -1;
    int bestDistance = 0;
    for (size_t i = 0; i < requests.size(); i++) {
        int distance = squaredDistance(requests[i], post);
        bool closer = (best == -1 || distance < bestDistance);
        bool tieButEarlier = (best != -1 && distance == bestDistance &&
                              isEarlier(requests[i], requests[static_cast<size_t>(best)]));
        if (closer || tieButEarlier) {
            best = static_cast<int>(i);
            bestDistance = distance;
        }
    }
    return best;
}
