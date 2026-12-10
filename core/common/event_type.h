#pragma once
#include <string>

// The things that can happen to a post. The board sends these to observers.
enum class EventType {
    PostLive,
    PostUrgent,
    PostReserved,
    ClaimCancelled,
    PostPickedUp,
    PostExpired
};

// Turns an event into readable text such as "PostLive" (used in inbox messages).
std::string eventName(EventType event);
