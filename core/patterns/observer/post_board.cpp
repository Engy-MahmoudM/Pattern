#include "patterns/observer/post_board.hpp"
using namespace std;

void PostBoard::subscribe(const shared_ptr<Observer>& observer) {
    for (const shared_ptr<Observer>& existing : observers_) {
        if (existing == observer) {
            return;
        }
    }
    observers_.push_back(observer);
}

void PostBoard::unsubscribe(const shared_ptr<Observer>& observer) {
    vector<shared_ptr<Observer>> kept;
    for (const shared_ptr<Observer>& existing : observers_) {
        if (existing != observer) {
            kept.push_back(existing);
        }
    }
    observers_ = kept;
}

void PostBoard::publishEvent(EventType event, const FoodPost& post) {
    for (const shared_ptr<Observer>& observer : observers_) {
        if (observer->wants(event, post)) {
            observer->update(event, post);
        }
    }
}

int PostBoard::observerCount() const {
    return static_cast<int>(observers_.size());
}
