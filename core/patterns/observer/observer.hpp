#pragma once
#include "common/event_type.hpp"
using namespace std;

class FoodPost;

// Observer (abstract): anything that wants to hear about post events.
// wants() holds the observer's own filter, so the board can stay generic.
class Observer {
public:
    virtual ~Observer() {}
    virtual bool wants(EventType event, const FoodPost& post) const = 0;
    virtual void update(EventType event, const FoodPost& post) = 0;
};
