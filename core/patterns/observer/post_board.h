#pragma once

#include <memory>
#include <vector>

#include "common/event_type.h"

class FoodPost;
class Observer;

// Subject: manages subscribers and delivers matching FoodPost events.
class PostBoard {
public:
    void subscribe(std::shared_ptr<Observer> observer);
    void unsubscribe(std::shared_ptr<Observer> observer);
    void publishEvent(EventType event, const FoodPost& post);

private:
    std::vector<std::shared_ptr<Observer>> observers_;
};
