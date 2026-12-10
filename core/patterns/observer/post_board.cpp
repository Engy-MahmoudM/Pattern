#include "patterns/observer/post_board.h"

void PostBoard::subscribe(const std::shared_ptr<Observer>& observer) {
    // Subscribing twice would deliver every message twice, so ignore repeats.
    for (const std::shared_ptr<Observer>& existing : observers_) {
        if (existing == observer) {
            return;
        }
    }
    observers_.push_back(observer);
}

void PostBoard::unsubscribe(const std::shared_ptr<Observer>& observer) {
    std::vector<std::shared_ptr<Observer>> kept;
    for (const std::shared_ptr<Observer>& existing : observers_) {
        if (existing != observer) {
            kept.push_back(existing);
        }
    }
    observers_ = kept;
}

void PostBoard::publishEvent(EventType event, const FoodPost& post) {
    for (const std::shared_ptr<Observer>& observer : observers_) {
        if (observer->wants(event, post)) {
            observer->update(event, post);
        }
    }
}

int PostBoard::observerCount() const {
    return static_cast<int>(observers_.size());
}
