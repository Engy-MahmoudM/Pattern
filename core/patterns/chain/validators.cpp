#include "patterns/chain/validators.h"
#include <string>
#include "models/food_post.h"
#include "models/users.h"

// ---- Validator (shared chain logic) ----

void Validator::setNext(const std::shared_ptr<Validator>& next) {
    next_ = next;
}

void Validator::addToEnd(const std::shared_ptr<Validator>& handler) {
    // A plain pointer is fine here: it only walks the chain, it owns nothing.
    Validator* current = this;
    while (current->next_) {
        current = current->next_.get();
    }
    current->next_ = handler;
}

ValidationResult Validator::check(const FoodPost& post, int now) const {
    ValidationResult mine = checkOwnRule(post, now);
    if (!mine.ok) {
        return mine;                        // stop here with a clear reason
    }
    if (next_) {
        return next_->check(post, now);     // pass to the next handler
    }
    return ValidationResult{true, ""};
}

// ---- Concrete handlers: one rule each ----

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
    // The post type answers its own shelf life, so no if/else on the type here.
    if (post.expiresAt() - now > post.maxShelfMinutes()) {
        return ValidationResult{false, "Expiry is longer than the shelf life of " + post.typeName() +
                                           " food (" + std::to_string(post.maxShelfMinutes()) + " minutes)"};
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

std::shared_ptr<Validator> buildDefaultChain() {
    std::shared_ptr<Validator> first = std::make_shared<DonorVerifiedCheck>();
    // To add a safety rule: write a new Validator subclass and add ONE line here.
    first->addToEnd(std::make_shared<QuantityCheck>());
    first->addToEnd(std::make_shared<ExpiryTimeCheck>());
    first->addToEnd(std::make_shared<ShelfLifeCheck>());
    first->addToEnd(std::make_shared<AllergenCheck>());
    return first;
}
