#include "patterns/chain/validators.h"
#include "models/food_post.h"
#include "models/users.h"

void Validator::setNext(std::shared_ptr<Validator> next) {
    next_ = next;
}

void Validator::addToEnd(std::shared_ptr<Validator> handler) {
    if (!next_) {
        next_ = handler;
        return;
    }
    std::shared_ptr<Validator> cursor = next_;
    while (cursor->next_) {
        cursor = cursor->next_;
    }
    cursor->next_ = handler;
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
    if (!post.donor || !post.donor->verified) {
        return ValidationResult{false, "Donor is not verified"};
    }
    return ValidationResult{true, ""};
}

ValidationResult QuantityCheck::checkOwnRule(const FoodPost& post, int) const {
    if (post.quantity <= 0 || post.quantity > 500) {
        return ValidationResult{false, "Quantity must be between 1 and 500"};
    }
    return ValidationResult{true, ""};
}

ValidationResult ExpiryTimeCheck::checkOwnRule(const FoodPost& post, int now) const {
    int remaining = post.expiresAt - now;
    if (remaining <= 0) {
        return ValidationResult{false, "Expiry time is already past"};
    }
    if (remaining < 30) {
        return ValidationResult{false, "Expiry time must be at least 30 minutes away"};
    }
    return ValidationResult{true, ""};
}

ValidationResult ShelfLifeCheck::checkOwnRule(const FoodPost& post, int now) const {
    int remaining = post.expiresAt - now;
    if (remaining > post.maxShelfMinutes()) {
        return ValidationResult{
            false,
            "Time until expiry exceeds max shelf life (" +
                std::to_string(post.maxShelfMinutes()) + " minutes)"};
    }
    return ValidationResult{true, ""};
}

ValidationResult AllergenCheck::checkOwnRule(const FoodPost& post, int) const {
    std::string type = post.postType();
    bool needsAllergens = (type == "cooked" || type == "bakery" || type == "packaged");
    if (needsAllergens && post.allergens.empty()) {
        return ValidationResult{
            false,
            "Allergens must be listed for " + type + " food (use 'none' if none)"};
    }
    return ValidationResult{true, ""};
}

std::shared_ptr<Validator> buildDefaultChain() {
    std::shared_ptr<Validator> head = std::make_shared<DonorVerifiedCheck>();
    head->addToEnd(std::make_shared<QuantityCheck>());
    head->addToEnd(std::make_shared<ExpiryTimeCheck>());
    head->addToEnd(std::make_shared<ShelfLifeCheck>());
    head->addToEnd(std::make_shared<AllergenCheck>());
    return head;
}
