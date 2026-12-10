#pragma once
#include <memory>
#include "patterns/chain/validator.h"

// Concrete Handler: rejects posts from donors that are not verified.
class DonorVerifiedCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Concrete Handler: rejects a quantity of 0 or less, or above 500.
class QuantityCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Concrete Handler: rejects an expiry time that is past or less than 30 minutes away.
class ExpiryTimeCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Concrete Handler: rejects an expiry later than the food type's shelf life allows.
class ShelfLifeCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Concrete Handler: rejects an empty allergen list for types that need one ("none" is allowed).
class AllergenCheck : public Validator {
protected:
    ValidationResult checkOwnRule(const FoodPost& post, int now) const override;
};

// Links the five handlers above in order and returns the first one.
std::shared_ptr<Validator> buildDefaultChain();
