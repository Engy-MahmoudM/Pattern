#pragma once

#include "patterns/chain/validator.h"

// Concrete Handler: verifies the post's donor account is verified.
class DonorVerifiedCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Concrete Handler: enforces quantity between 1 and 500 inclusive.
class QuantityCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Concrete Handler: requires expiry to be at least 30 minutes in the future.
class ExpiryTimeCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Concrete Handler: ensures time until expiry does not exceed post maxShelfMinutes().
class ShelfLifeCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Concrete Handler: requires non-empty allergens for cooked, bakery, and packaged posts.
class AllergenCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};
