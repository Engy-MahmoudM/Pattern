#pragma once
#include <memory>
#include <vector>
#include "patterns/observer/observer.hpp"
using namespace std;

// Subject (Observer pattern): keeps a list of observers and sends them events.
// It only knows the abstract Observer, never Receiver or Donor.
class PostBoard {
public:
    void subscribe(const shared_ptr<Observer>& observer);
    void unsubscribe(const shared_ptr<Observer>& observer);
    void publishEvent(EventType event, const FoodPost& post);
    int observerCount() const;

private:
    vector<shared_ptr<Observer>> observers_;
};
