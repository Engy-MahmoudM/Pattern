#include "models/users.h"

User::User(int userId,
           const std::string& userName,
           const std::string& userArea,
           int posX,
           int posY)
    : id(userId), name(userName), area(userArea), x(posX), y(posY) {}

Donor::Donor(int userId,
             const std::string& userName,
             const std::string& business,
             const std::string& userArea,
             int posX,
             int posY,
             bool isVerified)
    : User(userId, userName, userArea, posX, posY),
      businessName(business),
      verified(isVerified) {}

std::string Donor::roleName() const {
    return "Donor";
}

Receiver::Receiver(int userId,
                   const std::string& userName,
                   ReceiverType receiverType,
                   const std::string& userArea,
                   int posX,
                   int posY,
                   const std::vector<std::string>& areas,
                   const std::vector<std::string>& types)
    : User(userId, userName, userArea, posX, posY),
      type(receiverType),
      wantedAreas(areas),
      wantedTypes(types) {}

std::string Receiver::roleName() const {
    return "Receiver";
}
