#pragma once

// Domain events raised by the Facade and delivered by PostBoard to observers.
enum class EventType {
    PostLive,
    PostUrgent,
    PostReserved,
    ClaimCancelled,
    PostPickedUp,
    PostExpired
};

