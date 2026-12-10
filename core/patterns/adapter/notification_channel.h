#pragma once
#include <string>

// Target (abstract): the ONE way the rest of the code sends an alert, whatever service is behind it.
class NotificationChannel {
public:
    virtual ~NotificationChannel() {}
    virtual void send(const std::string& contact, const std::string& message) = 0;
};
