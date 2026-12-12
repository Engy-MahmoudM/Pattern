#include "common/clock.hpp"
#include "common/errors.hpp"
using namespace std;

Clock::Clock() : nowMinutes_(0) {}

int Clock::now() const {
    return nowMinutes_;
}

void Clock::advance(int minutes) {
    if (minutes < 0) {
        throw ValidationError("Cannot move the clock backwards");
    }
    nowMinutes_ = nowMinutes_ + minutes;
}
