#pragma once
#include <string>
using namespace std;

// Target (abstract): the ONE way the rest of the code sends an alert, whatever service is behind it.
class NotificationChannel {
public:
    virtual ~NotificationChannel() {}
    virtual void send(const string& contact, const string& message) = 0;
};
