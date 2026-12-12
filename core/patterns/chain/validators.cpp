#include "patterns/chain/validators.hpp"
#include <string>
#include "models/food_post.hpp"
#include "models/users.hpp"
using namespace std;

void Validator::setNext(const shared_ptr<Validator>& next) {
    next_ = next;
}

void Validator::addToEnd(const shared_ptr<Validator>& handler) {
    Validator* current = this;
    while (current->next_) {
        current = current->next_.get();
    }
    current->next_ = handler;
}

ValidationResult Validator::check(const FoodPost& post, int now) const {
    ValidationResult mine = checkOwnRule(post, now);
    if (!mine.ok) {
        return mine;
    }
    if (next_) {
        return next_->check(post, now);
    }
    return ValidationResult{true, ""};
}

ValidationResult DonorVerifiedCheck::checkOwnRule(const FoodPost& post, int) const {
    if (!post.donor() || !post.donor()->isVerified()) {
        return ValidationResult{false, "Donor is not verified"};
    }
    return ValidationResult{true, ""};
}

ValidationResult QuantityCheck::checkOwnRule(const FoodPost& post, int) const {
    if (post.quantity() <= 0 || post.quantity() > 500) {
        return ValidationResult{false, "Quantity must be between 1 and 500"};
    }
    return ValidationResult{true, ""};
}

ValidationResult ExpiryTimeCheck::checkOwnRule(const FoodPost& post, int now) const {
    int minutesLeft = post.expiresAt() - now;
    if (minutesLeft <= 0) {
        return ValidationResult{false, "Expiry time is already past"};
    }
    if (minutesLeft < 30) {
        return ValidationResult{false, "Expiry time is less than 30 minutes away"};
    }
    return ValidationResult{true, ""};
}

ValidationResult ShelfLifeCheck::checkOwnRule(const FoodPost& post, int now) const {
    if (post.expiresAt() - now > post.maxShelfMinutes()) {
        return ValidationResult{false, "Expiry is longer than the shelf life of " + post.typeName() +
                                           " food (" + to_string(post.maxShelfMinutes()) + " minutes)"};
    }
    return ValidationResult{true, ""};
}

ValidationResult AllergenCheck::checkOwnRule(const FoodPost& post, int) const {
    if (post.needsAllergenList() && post.allergens().empty()) {
        return ValidationResult{false, "Allergen list is required for " + post.typeName() +
                                           " food (write 'none' if there are none)"};
    }
    return ValidationResult{true, ""};
}

shared_ptr<Validator> buildDefaultChain() {
    shared_ptr<Validator> first = make_shared<DonorVerifiedCheck>();
    first->addToEnd(make_shared<QuantityCheck>());
    first->addToEnd(make_shared<ExpiryTimeCheck>());
    first->addToEnd(make_shared<ShelfLifeCheck>());
    first->addToEnd(make_shared<AllergenCheck>());
    return first;
}
