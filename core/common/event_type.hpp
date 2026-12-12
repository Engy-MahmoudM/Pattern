#pragma once
#include <string>
using namespace std;

enum class EventType {
    PostLive,
    PostUrgent,
    PostReserved,
    ClaimCancelled,
    PostPickedUp,
    PostExpired
};

string eventName(EventType event);
