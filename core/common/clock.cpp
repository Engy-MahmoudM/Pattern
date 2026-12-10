#include "common/clock.h"
#include "common/errors.h"

Clock::Clock() : nowMinutes_(0) {}

int Clock::now() const {
    return nowMinutes_;
}

void Clock::advance(int minutes) {
    // Time only moves forward; going back would break expiry rules.
    if (minutes < 0) {
        throw ValidationError("Cannot move the clock backwards");
    }
    nowMinutes_ = nowMinutes_ + minutes;
}
