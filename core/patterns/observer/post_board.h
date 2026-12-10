#pragma once
#include <memory>
#include <vector>
#include "patterns/observer/observer.h"

// Subject (Observer pattern): keeps a list of observers and sends them events.
// It only knows the abstract Observer, never Receiver or Donor.
class PostBoard {
public:
    void subscribe(const std::shared_ptr<Observer>& observer);
    void unsubscribe(const std::shared_ptr<Observer>& observer);
    void publishEvent(EventType event, const FoodPost& post);
    int observerCount() const;

private:
    std::vector<std::shared_ptr<Observer>> observers_;
};
