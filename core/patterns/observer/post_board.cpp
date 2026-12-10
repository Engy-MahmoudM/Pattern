#include "patterns/observer/post_board.h"
#include "patterns/observer/observer.h"

void PostBoard::subscribe(std::shared_ptr<Observer> observer) {
    if (!observer) {
        return;
    }
    for (std::size_t i = 0; i < observers_.size(); ++i) {
        if (observers_[i] == observer) {
            return;
        }
    }
    observers_.push_back(observer);
}

void PostBoard::unsubscribe(std::shared_ptr<Observer> observer) {
    for (std::size_t i = 0; i < observers_.size(); ++i) {
        if (observers_[i] == observer) {
            observers_.erase(observers_.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
}

void PostBoard::publishEvent(EventType event, const FoodPost& post) {
    for (std::size_t i = 0; i < observers_.size(); ++i) {
        if (observers_[i]->wants(event, post)) {
            observers_[i]->update(event, post);
        }
    }
}
