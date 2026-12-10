// messy_version.cpp: the "BEFORE" version of SecondServing.
// It works, but it is messy ON PURPOSE so the report can show the pain
// that each design pattern removes. Do not copy this style into core/.
//
// Pain points (each one is fixed by a pattern in core/):
//   1. postType is a string checked with if/else in many places      -> Factory
//   2. status is a string; every action starts with if/else on it     -> State
//   3. one long validate() with nested if/else                        -> Chain of Responsibility
//   4. "SMS sent to ..." printed directly inside claim()              -> Observer (+ Adapter)
//   5. first-come-first-served is hard-coded inside resolve()         -> Strategy
//   6. main() repeats the same create/validate/publish/store steps    -> Facade
#include <iostream>
#include <string>
#include <vector>

struct MessyReceiver {
    std::string name;
    std::string phone;
    std::string area;
};

class FoodPost {
public:
    int id = 0;
    std::string postType;   // "cooked", "bakery", "packaged" (adding "produce" = edit 6 places)
    std::string status;     // "Draft", "Live", "Reserved", "PickedUp", "Expired"
    std::string title;
    std::string unit;
    std::string area;
    int quantity = 0;
    int expiresAt = 0;
    bool verifiedDonor = false;
    std::vector<std::string> allergens;
    std::vector<MessyReceiver> requests;
    std::string claimedBy;

    // if/else on postType, place 1: shelf life
    int maxShelfMinutes() {
        if (postType == "cooked") {
            return 360;
        } else if (postType == "bakery") {
            return 1440;
        } else if (postType == "packaged") {
            return 4320;
        }
        return 0;
    }

    // if/else on postType, place 2: default unit
    std::string defaultUnit() {
        if (postType == "cooked") {
            return "portions";
        } else if (postType == "bakery") {
            return "pieces";
        } else {
            return "packs";
        }
    }

    // if/else on postType, place 3: display text
    std::string describe() {
        std::string label;
        if (postType == "cooked") {
            label = "Cooked meal";
        } else if (postType == "bakery") {
            label = "Bakery item";
        } else if (postType == "packaged") {
            label = "Packaged food";
        } else {
            label = "Unknown food";
        }
        return label + " '" + title + "' (" + std::to_string(quantity) + " " + unit + ")";
    }

    // One long function with nested if/else; every new rule means editing it.
    std::string validate(int now) {
        if (!verifiedDonor) {
            return "Donor is not verified";
        } else {
            if (quantity <= 0 || quantity > 500) {
                return "Quantity must be between 1 and 500";
            } else {
                if (expiresAt <= now) {
                    return "Expiry time is already past";
                } else if (expiresAt - now < 30) {
                    return "Expiry time is less than 30 minutes away";
                } else {
                    // if/else on postType, place 4: shelf life check
                    if (postType == "cooked" && expiresAt - now > 360) {
                        return "Expiry is longer than the shelf life of cooked food";
                    } else if (postType == "bakery" && expiresAt - now > 1440) {
                        return "Expiry is longer than the shelf life of bakery food";
                    } else if (postType == "packaged" && expiresAt - now > 4320) {
                        return "Expiry is longer than the shelf life of packaged food";
                    }
                    // if/else on postType, place 5: allergen rule
                    if (postType == "cooked" || postType == "bakery" || postType == "packaged") {
                        if (allergens.empty()) {
                            return "Allergen list is required for this food type";
                        }
                    }
                }
            }
        }
        return "";
    }

    void publish() {
        if (status == "Draft") {
            status = "Live";
        } else {
            std::cout << "ERROR: cannot publish, post is " << status << "\n";
        }
    }

    void claim(const MessyReceiver& receiver) {
        if (status == "Live") {
            requests.push_back(receiver);
            // Hard-coded notification: adding WhatsApp means editing this method.
            std::cout << "SMS sent to " << receiver.phone << ": you requested " << title << "\n";
        } else if (status == "Expired") {
            std::cout << "ERROR: cannot claim, post is Expired\n";
        } else {
            std::cout << "ERROR: cannot claim, post is " << status << "\n";
        }
    }

    void resolve() {
        if (status == "Live" && !requests.empty()) {
            // Hard-coded rule: first come, first served. A new rule = rewrite this.
            claimedBy = requests[0].name;
            status = "Reserved";
            std::cout << "SMS sent to " << requests[0].phone << ": you won " << title << "\n";
        } else {
            std::cout << "ERROR: cannot resolve, post is " << status << "\n";
        }
    }

    void cancel() {
        if (status == "Reserved") {
            claimedBy = "";
            requests.clear();
            status = "Live";
            std::cout << "SMS sent to everyone in " << area << ": " << title << " is available again\n";
        } else {
            std::cout << "ERROR: cannot cancel, post is " << status << "\n";
        }
    }

    void pickup() {
        if (status == "Reserved") {
            status = "PickedUp";
        } else {
            std::cout << "ERROR: cannot pick up, post is " << status << "\n";
        }
    }
};

// if/else on postType, place 6: the menu builds posts itself, repeating defaults.
FoodPost makePost(int id, const std::string& type, const std::string& title, int quantity, int now) {
    FoodPost post;
    post.id = id;
    post.postType = type;
    post.title = title;
    post.quantity = quantity;
    post.status = "Draft";
    post.verifiedDonor = true;
    post.area = "Maadi";
    if (type == "cooked") {
        post.expiresAt = now + 240;
        post.allergens.push_back("none");
    } else if (type == "bakery") {
        post.expiresAt = now + 600;
        post.allergens.push_back("gluten");
    } else {
        post.expiresAt = now + 2000;
    }
    post.unit = post.defaultUnit();
    return post;
}

int main() {
    int now = 0;
    MessyReceiver sara{"Sara", "+00-000-0001", "Maadi"};
    MessyReceiver omar{"Omar", "+00-000-0002", "Dokki"};

    // The same create / validate / publish steps are repeated for every post.
    FoodPost bread = makePost(1, "bakery", "20 croissants", 20, now);
    std::string problem = bread.validate(now);
    if (problem.empty()) {
        bread.publish();
        std::cout << "Posted: " << bread.describe() << " [" << bread.status << "]\n";
    } else {
        std::cout << "Rejected: " << problem << "\n";
    }

    FoodPost juice = makePost(2, "packaged", "Juice boxes", 30, now);
    problem = juice.validate(now);
    if (problem.empty()) {
        juice.publish();
    } else {
        std::cout << "Rejected: " << problem << "\n";
    }

    std::cout << "\n-- claim --\n";
    bread.claim(sara);
    bread.claim(omar);
    bread.resolve();
    std::cout << "Winner: " << bread.claimedBy << " [" << bread.status << "]\n";

    std::cout << "\n-- cancel --\n";
    bread.cancel();
    std::cout << "Status after cancel: " << bread.status << "\n";

    std::cout << "\n-- claim again and pick up --\n";
    bread.claim(omar);
    bread.resolve();
    bread.pickup();
    std::cout << "Status after pickup: " << bread.status << "\n";
    bread.claim(sara);   // illegal: already picked up
    return 0;
}
