#pragma once

#include <string>
#include <vector>

#include "patterns/observer/observer.h"

// Identifies whether a receiver is a charity organization or an individual.
enum class ReceiverType {
    CHARITY,
    INDIVIDUAL
};

// Domain Model (abstract) and Observer: shared user fields and event hook.
class User : public Observer {
public:
    User(int userId,
         const std::string& userName,
         const std::string& userArea,
         int posX,
         int posY);
    virtual ~User() {}

    virtual std::string roleName() const = 0;

    int id;
    std::string name;
    std::string area;
    int x;
    int y;
};

// Concrete Observer and Donor: notified when its own post is reserved, picked up, or expires.
class Donor : public User {
public:
    Donor(int userId,
          const std::string& userName,
          const std::string& business,
          const std::string& userArea,
          int posX,
          int posY,
          bool isVerified);

    std::string roleName() const override;
    bool wants(EventType event, const FoodPost& post) const override;
    void update(EventType event, const FoodPost& post) override;

    std::string businessName;
    bool verified;
    std::vector<std::string> inbox;
};

// Concrete Observer and Receiver: notified of matching live, urgent, or cancelled posts.
class Receiver : public User {
public:
    Receiver(int userId,
             const std::string& userName,
             ReceiverType receiverType,
             const std::string& userArea,
             int posX,
             int posY,
             const std::vector<std::string>& areas,
             const std::vector<std::string>& types);

    std::string roleName() const override;
    bool wants(EventType event, const FoodPost& post) const override;
    void update(EventType event, const FoodPost& post) override;

    ReceiverType type;
    std::vector<std::string> wantedAreas;
    std::vector<std::string> wantedTypes;
    std::vector<std::string> inbox;
};
