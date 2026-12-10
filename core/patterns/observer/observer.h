#pragma once

#include "common/event_type.h"

class FoodPost;

// Observer (abstract): receives filtered domain event updates from PostBoard.
class Observer {
public:
    virtual ~Observer() {}

    virtual bool wants(EventType event, const FoodPost& post) const = 0;
    virtual void update(EventType event, const FoodPost& post) = 0;
};
