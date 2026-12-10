#pragma once

#include <memory>
#include <string>

class FoodPost;

// Result returned by the validation chain (a safety rejection is not an exception).
struct ValidationResult {
    bool ok = true;
    std::string reason;
};

// Handler (abstract): checks one safety rule and forwards valid posts to next_.
class Validator {
public:
    virtual ~Validator() {}

    void setNext(std::shared_ptr<Validator> next);
    void addToEnd(std::shared_ptr<Validator> handler);
    ValidationResult check(const FoodPost& post, int now) const;

protected:
    virtual ValidationResult checkOwnRule(const FoodPost& post, int now) const = 0;

private:
    std::shared_ptr<Validator> next_;
};

// Builds the default 5-rule safety validation chain.
std::shared_ptr<Validator> buildDefaultChain();
