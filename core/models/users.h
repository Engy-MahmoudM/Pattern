#pragma once

#include <string>
#include <vector>

// Identifies whether a receiver is a charity organization or an individual.
enum class ReceiverType {
    CHARITY,
    INDIVIDUAL
};

// Domain Model (abstract): shared identity and location fields for all users.
class User {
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

// Domain Model: food donor (restaurant, bakery, hotel, or supermarket).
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

    std::string businessName;
    bool verified;
    std::vector<std::string> inbox;
};

// Domain Model: surplus food receiver subscribing by area and food type.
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

    ReceiverType type;
    std::vector<std::string> wantedAreas;
    std::vector<std::string> wantedTypes;
    std::vector<std::string> inbox;
};
