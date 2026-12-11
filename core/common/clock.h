#pragma once

// Simulated clock in whole minutes. Owned by the Facade (not a Singleton),
// so every test can create its own clock and fast-forward it.
class Clock {
public:
    Clock();
    int now() const;
    void advance(int minutes);

private:
    int nowMinutes_;
};
