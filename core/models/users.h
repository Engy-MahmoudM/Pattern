#pragma once
#include <string>
#include <vector>

enum class ReceiverType { CHARITY, INDIVIDUAL };

// "CHARITY" or "INDIVIDUAL", used by the protocol and in messages.
std::string receiverTypeName(ReceiverType type);

// Base class for everyone who uses the system. Holds identity, location and an inbox.
class User {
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

// A restaurant, bakery, hotel or shop that gives away food.
class Donor : public User {
public:
    Donor(int id, const std::string& name, const std::string& businessName,
          const std::string& area, int x, int y, bool verified);

    const std::string& businessName() const { return businessName_; }
    bool isVerified() const { return verified_; }

private:
    std::string businessName_;
    bool verified_;
};

// A charity or a person who wants food in some areas and of some types.
class Receiver : public User {
public:
    Receiver(int id, const std::string& name, ReceiverType type, const std::string& area, int x, int y,
             const std::vector<std::string>& wantedAreas, const std::vector<std::string>& wantedTypes);

    ReceiverType type() const { return type_; }
    // An empty wish list means "anything is fine".
    bool wantsArea(const std::string& area) const;
    bool wantsType(const std::string& postType) const;

private:
    ReceiverType type_;
    std::vector<std::string> wantedAreas_;
    std::vector<std::string> wantedTypes_;
};
