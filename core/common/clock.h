#pragma once

// Utility: simulated clock tracking elapsed whole minutes.
class Clock {
public:
    Clock();
    explicit Clock(int startMinutes);

    int now() const;
    void advance(int minutes);

private:
    int nowMinutes_;
};

