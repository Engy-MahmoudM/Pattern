#include "patterns/strategy/strategies.h"
#include <cstddef>
#include "models/food_post.h"
#include "models/users.h"

// Shared helper: true when request a should win a tie-break against request b.
// "Earlier" means a smaller requestedAt; equal times keep the earlier list position,
// because we only replace the current best on a strictly smaller time.
static bool isEarlier(const ClaimRequest& a, const ClaimRequest& b) {
    return a.requestedAt < b.requestedAt;
}

// Squared distance: comparing squares gives the same order as real distances,
// so no square root (and no floating point) is needed.
static int squaredDistance(const ClaimRequest& request, const FoodPost& post) {
    int dx = request.receiver->x() - post.x();
    int dy = request.receiver->y() - post.y();
    return dx * dx + dy * dy;
}

// ---- FirstComeFirstServed ----

int FirstComeFirstServed::choose(const std::vector<ClaimRequest>& requests, const FoodPost&) const {
    int best = -1;
    for (std::size_t i = 0; i < requests.size(); i++) {
        if (best == -1 || isEarlier(requests[i], requests[static_cast<std::size_t>(best)])) {
            best = static_cast<int>(i);
        }
    }
    return best;
}

// ---- CharityFirst ----

int CharityFirst::choose(const std::vector<ClaimRequest>& requests, const FoodPost& post) const {
    int best = -1;
    for (std::size_t i = 0; i < requests.size(); i++) {
        if (requests[i].receiver->type() != ReceiverType::CHARITY) {
            continue;
        }
        if (best == -1 || isEarlier(requests[i], requests[static_cast<std::size_t>(best)])) {
            best = static_cast<int>(i);
        }
    }
    if (best != -1) {
        return best;
    }
    // No charity asked: fall back to plain first come, first served.
    FirstComeFirstServed fallback;
    return fallback.choose(requests, post);
}

// ---- ClosestFirst ----

int ClosestFirst::choose(const std::vector<ClaimRequest>& requests, const FoodPost& post) const {
    int best = -1;
    int bestDistance = 0;
    for (std::size_t i = 0; i < requests.size(); i++) {
        int distance = squaredDistance(requests[i], post);
        bool closer = (best == -1 || distance < bestDistance);
        bool tieButEarlier = (best != -1 && distance == bestDistance &&
                              isEarlier(requests[i], requests[static_cast<std::size_t>(best)]));
        if (closer || tieButEarlier) {
            best = static_cast<int>(i);
            bestDistance = distance;
        }
    }
    return best;
}
