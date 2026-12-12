#include "common/event_type.hpp"
using namespace std;

string eventName(EventType event) {
    switch (event) {
    case EventType::PostLive:
        return "PostLive";
    case EventType::PostUrgent:
        return "PostUrgent";
    case EventType::PostReserved:
        return "PostReserved";
    case EventType::ClaimCancelled:
        return "ClaimCancelled";
    case EventType::PostPickedUp:
        return "PostPickedUp";
    case EventType::PostExpired:
        return "PostExpired";
    }
    return "Unknown";
}
