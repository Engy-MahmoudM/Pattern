#pragma once
#include <memory>
#include <string>
#include <vector>
#include "patterns/observer/observer.hpp"
using namespace std;

class NotificationChannel;

enum class ReceiverType { CHARITY, INDIVIDUAL };

string receiverTypeName(ReceiverType type);

// Abstract base for everyone who uses the system. Holds identity, location and an inbox.
// Every user is an Observer; Donor and Receiver decide which events they want.
class User : public Observer {
public:
    User(int id, const string& name, const string& area, int x, int y);
    virtual ~User() {}

    int id() const { return id_; }
    const string& name() const { return name_; }
    const string& area() const { return area_; }
    int x() const { return x_; }
    int y() const { return y_; }

    const vector<string>& inbox() const { return inbox_; }
    void addMessage(const string& message);

private:
    int id_;
    string name_;
    string area_;
    int x_;
    int y_;
    vector<string> inbox_;
};

// Concrete Observer: a restaurant, bakery, hotel or shop that gives away food.
// Told when one of ITS OWN posts is reserved, picked up or expired.
class Donor : public User {
public:
    Donor(int id, const string& name, const string& businessName,
          const string& area, int x, int y, bool verified);

    bool wants(EventType event, const FoodPost& post) const override;
    void update(EventType event, const FoodPost& post) override;

    const string& businessName() const { return businessName_; }
    bool isVerified() const { return verified_; }

private:
    string businessName_;
    bool verified_;
};

// Concrete Observer: a charity or a person who wants food in some areas and of some types.
// Gets alerts for matching new posts, urgent posts, re-opened posts and its own wins.
class Receiver : public User {
public:
    Receiver(int id, const string& name, ReceiverType type, const string& area, int x, int y,
             const vector<string>& wantedAreas, const vector<string>& wantedTypes);

    bool wants(EventType event, const FoodPost& post) const override;
    void update(EventType event, const FoodPost& post) override;

    ReceiverType type() const { return type_; }
    bool wantsArea(const string& area) const;
    bool wantsType(const string& postType) const;
    void setChannel(const shared_ptr<NotificationChannel>& channel) { channel_ = channel; }

private:
    ReceiverType type_;
    vector<string> wantedAreas_;
    vector<string> wantedTypes_;
    shared_ptr<NotificationChannel> channel_;
};
