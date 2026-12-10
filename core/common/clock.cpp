#include "common/clock.h"
#include "common/errors.h"

Clock::Clock() : nowMinutes_(0) {}

Clock::Clock(int startMinutes) : nowMinutes_(startMinutes) {
    if (startMinutes < 0) {
        throw InvalidActionError("Initial clock minutes cannot be negative");
    }
}

int Clock::now() const {
    return nowMinutes_;
}

void Clock::advance(int minutes) {
    if (minutes < 0) {
        throw InvalidActionError("Cannot advance clock by negative minutes");
    }
    nowMinutes_ = nowMinutes_ + minutes;
}

