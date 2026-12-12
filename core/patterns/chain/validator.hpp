#pragma once
#include <memory>
#include <string>
using namespace std;

class FoodPost;

// Result of a safety check: ok, or not ok with a plain-English reason.
struct ValidationResult {
    bool ok;
    string reason;
};

// Handler (abstract) in the Chain of Responsibility. Each handler checks ONE rule;
// if the rule passes it hands the post to the next handler in the chain.
class Validator {
public:
    virtual ~Validator() {}

    void setNext(const shared_ptr<Validator>& next);
    void addToEnd(const shared_ptr<Validator>& handler);
    ValidationResult check(const FoodPost& post, int now) const;

protected:
    virtual ValidationResult checkOwnRule(const FoodPost& post, int now) const = 0;

private:
    shared_ptr<Validator> next_;
};
