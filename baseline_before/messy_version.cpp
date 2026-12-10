#include <iostream>
#include <string>
#include <vector>

// Intentionally messy "before" baseline used to compare against the pattern-based design.
class MessyFoodPost {
public:
    int id = 0;
    std::string donorName;
    bool donorVerified = false;
    std::string postType;   // "cooked", "bakery", "packaged" (plain string)
    std::string status;     // "Draft", "Live", "Reserved", "PickedUp", "Expired"
    std::string title;
    int quantity = 0;
    int expiresAt = 0;
    std::vector<std::string> allergens;
    bool requiresFridge = false;
    std::string claimedBy;
    std::vector<std::string> claimQueue;

    // Place 1: if/else on postType for shelf life
    int maxShelfMinutes() const {
        if (postType == "cooked") {
            return 360;
        } else if (postType == "bakery") {
            return 1440;
        } else if (postType == "packaged") {
            return 4320;
        }
        return 0;
    }

    // Place 2: if/else on postType for default storage advice
    std::string storageRule() const {
        if (postType == "cooked") {
            return "Keep hot or refrigerated";
        } else if (postType == "bakery") {
            return "Store dry at room temp";
        } else if (postType == "packaged") {
            return "Check seal before pickup";
        }
        return "Unknown";
    }

    // Place 3: if/else on postType for display label
    std::string label() const {
        if (postType == "cooked") {
            return "[Cooked Meal] " + title;
        } else if (postType == "bakery") {
            return "[Bakery] " + title;
        } else if (postType == "packaged") {
            return "[Packaged] " + title;
        }
        return title;
    }

    // One ~40-line validate() mixing donor, quantity, time, shelf life, and Place 4 on postType
    bool validate(int now, std::string& reason) const {
        if (!donorVerified) {
            reason = "Donor is not verified";
            return false;
        } else {
            if (quantity <= 0 || quantity > 500) {
                reason = "Quantity must be between 1 and 500";
                return false;
            } else {
                int remaining = expiresAt - now;
                if (remaining < 30) {
                    reason = "Expiry must be at least 30 minutes away";
                    return false;
                } else {
                    if (postType == "cooked") {
                        if (remaining > 360) {
                            reason = "Cooked meal shelf life cannot exceed 360 minutes";
                            return false;
                        }
                        if (allergens.empty()) {
                            reason = "Cooked meal must list allergens";
                            return false;
                        }
                    } else if (postType == "bakery") {
                        if (remaining > 1440) {
                            reason = "Bakery shelf life cannot exceed 1440 minutes";
                            return false;
                        }
                        if (allergens.empty()) {
                            reason = "Bakery item must list allergens";
                            return false;
                        }
                    } else if (postType == "packaged") {
                        if (remaining > 4320) {
                            reason = "Packaged food shelf life cannot exceed 4320 minutes";
                            return false;
                        }
                        if (allergens.empty()) {
                            reason = "Packaged food must list allergens";
                            return false;
                        }
                    } else {
                        reason = "Unknown post type";
                        return false;
                    }
                }
            }
        }
        return true;
    }

    bool publish(int now) {
        if (status == "Draft") {
            std::string reason;
            if (!validate(now, reason)) {
                std::cout << "Rejected: " << reason << "\n";
                return false;
            }
            status = "Live";
            std::cout << "SMS sent to Maadi receivers: new post " << label() << "\n";
            return true;
        } else if (status == "Live" || status == "Reserved" || status == "PickedUp" || status == "Expired") {
            std::cout << "Cannot publish from status " << status << "\n";
            return false;
        }
        return false;
    }

    // Hard-coded first-come-first-served claim + hard-coded SMS printing
    bool claim(const std::string& receiverName) {
        if (status == "Live") {
            claimQueue.push_back(receiverName);
            claimedBy = claimQueue[0]; // hard-coded first-come-first-served
            status = "Reserved";
            std::cout << "SMS sent to " << donorName << ": reserved by " << claimedBy << "\n";
            std::cout << "SMS sent to " << claimedBy << ": you won " << title << "\n";
            return true;
        } else if (status == "Draft" || status == "Reserved" || status == "PickedUp" || status == "Expired") {
            std::cout << "Cannot claim: post is " << status << "\n";
            return false;
        }
        return false;
    }

    bool cancel() {
        if (status == "Reserved") {
            std::string oldWinner = claimedBy;
            claimedBy = "";
            claimQueue.clear();
            status = "Live";
            std::cout << "SMS sent to Maadi receivers: " << title << " is Live again (cancelled by " << oldWinner << ")\n";
            return true;
        } else if (status == "Draft" || status == "Live" || status == "PickedUp" || status == "Expired") {
            std::cout << "Cannot cancel: post is " << status << "\n";
            return false;
        }
        return false;
    }

    bool pickup() {
        if (status == "Reserved") {
            status = "PickedUp";
            std::cout << "SMS sent to " << donorName << ": pickup confirmed for " << title << "\n";
            return true;
        } else if (status == "Draft" || status == "Live" || status == "PickedUp" || status == "Expired") {
            std::cout << "Cannot pickup: post is " << status << "\n";
            return false;
        }
        return false;
    }
};

int main() {
    MessyFoodPost badPost;
    badPost.id = 1;
    badPost.donorName = "Cairo Bakery";
    badPost.donorVerified = true;
    badPost.postType = "bakery";
    badPost.status = "Draft";
    badPost.title = "20 croissants";
    badPost.quantity = 20;
    badPost.expiresAt = 10; // too close
    badPost.allergens = {"gluten", "dairy"};

    std::cout << "--- Step 1: Invalid post ---\n";
    badPost.publish(0);

    MessyFoodPost post;
    post.id = 2;
    post.donorName = "Cairo Bakery";
    post.donorVerified = true;
    post.postType = "bakery";
    post.status = "Draft";
    post.title = "20 croissants";
    post.quantity = 20;
    post.expiresAt = 600;
    post.allergens = {"gluten", "dairy"};

    std::cout << "--- Step 2: Publish (" << post.storageRule() << ") ---\n";
    post.publish(0);

    std::cout << "--- Step 3: Claim and cancel ---\n";
    post.claim("Hope Charity");
    post.cancel();

    std::cout << "--- Step 4: Re-claim and pickup ---\n";
    post.claim("Nile Shelter");
    post.pickup();
    return 0;
}
