#pragma once
#include <memory>
#include <string>
#include <vector>
#include "patterns/observer/observer.h"

class NotificationChannel;

enum class ReceiverType { CHARITY, INDIVIDUAL };

// "CHARITY" or "INDIVIDUAL", used by the protocol and in messages.
std::string receiverTypeName(ReceiverType type);

// Abstract base for everyone who uses the system. Holds identity, location and an inbox.
// Every user is an Observer; Donor and Receiver decide which events they want.
class User : public Observer {
public:
    User(int id, const std::string& name, const std::string& area, int x, int y);
    virtual ~User() {}

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& area() const { return area_; }
    int x() const { return x_; }
    int y() const { return y_; }

    // Simulated notifications land here instead of a real SMS.
    const std::vector<std::string>& inbox() const { return inbox_; }
    void addMessage(const std::string& message);

private:
    int id_;
    std::string name_;
    std::string area_;
    int x_;
    int y_;
    std::vector<std::string> inbox_;
};

// Concrete Observer: a restaurant, bakery, hotel or shop that gives away food.
// Told when one of ITS OWN posts is reserved, picked up or expired.
class Donor : public User {
public:
    Donor(int id, const std::string& name, const std::string& businessName,
          const std::string& area, int x, int y, bool verified);

    bool wants(EventType event, const FoodPost& post) const override;
    void update(EventType event, const FoodPost& post) override;

    const std::string& businessName() const { return businessName_; }
    bool isVerified() const { return verified_; }

private:
    std::string businessName_;
    bool verified_;
};

// Concrete Observer: a charity or a person who wants food in some areas and of some types.
// Gets alerts for matching new posts, urgent posts, re-opened posts and its own wins.
class Receiver : public User {
public:
    Receiver(int id, const std::string& name, ReceiverType type, const std::string& area, int x, int y,
             const std::vector<std::string>& wantedAreas, const std::vector<std::string>& wantedTypes);

    bool wants(EventType event, const FoodPost& post) const override;
    void update(EventType event, const FoodPost& post) override;

    ReceiverType type() const { return type_; }
    // An empty wish list means "anything is fine".
    bool wantsArea(const std::string& area) const;
    bool wantsType(const std::string& postType) const;
    // Tier 2 (Adapter): where alerts go besides the inbox. Empty = inbox only.
    void setChannel(const std::shared_ptr<NotificationChannel>& channel) { channel_ = channel; }

private:
    ReceiverType type_;
    std::vector<std::string> wantedAreas_;
    std::vector<std::string> wantedTypes_;
    std::shared_ptr<NotificationChannel> channel_;
};
