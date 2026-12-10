#pragma once
#include <memory>
#include <string>

class FoodPost;

// Result of a safety check: ok, or not ok with a plain-English reason.
struct ValidationResult {
    bool ok;
    std::string reason;
};

// Handler (abstract) in the Chain of Responsibility. Each handler checks ONE rule;
// if the rule passes it hands the post to the next handler in the chain.
class Validator {
public:
    virtual ~Validator() {}

    void setNext(const std::shared_ptr<Validator>& next);
    // Walks to the last handler and links the new one there (no existing class is edited).
    void addToEnd(const std::shared_ptr<Validator>& handler);
    // Runs this handler's rule, then the rest of the chain. The first failure wins.
    ValidationResult check(const FoodPost& post, int now) const;

protected:
    virtual ValidationResult checkOwnRule(const FoodPost& post, int now) const = 0;

private:
    std::shared_ptr<Validator> next_;
};
