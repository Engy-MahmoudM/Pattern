#include "models/users.h"

std::string receiverTypeName(ReceiverType type) {
    if (type == ReceiverType::CHARITY) {
        return "CHARITY";
    }
    return "INDIVIDUAL";
}

// True when the list is empty (no preference) or contains the value.
static bool listAllows(const std::vector<std::string>& list, const std::string& value) {
    if (list.empty()) {
        return true;
    }
    for (const std::string& item : list) {
        if (item == value) {
            return true;
        }
    }
    return false;
}

User::User(int id, const std::string& name, const std::string& area, int x, int y)
    : id_(id), name_(name), area_(area), x_(x), y_(y) {}

void User::addMessage(const std::string& message) {
    inbox_.push_back(message);
}

Donor::Donor(int id, const std::string& name, const std::string& businessName,
             const std::string& area, int x, int y, bool verified)
    : User(id, name, area, x, y), businessName_(businessName), verified_(verified) {}

Receiver::Receiver(int id, const std::string& name, ReceiverType type, const std::string& area, int x, int y,
                   const std::vector<std::string>& wantedAreas, const std::vector<std::string>& wantedTypes)
    : User(id, name, area, x, y), type_(type), wantedAreas_(wantedAreas), wantedTypes_(wantedTypes) {}

bool Receiver::wantsArea(const std::string& area) const {
    return listAllows(wantedAreas_, area);
}

bool Receiver::wantsType(const std::string& postType) const {
    return listAllows(wantedTypes_, postType);
}
