#include <iostream>
#include <string>
#include <vector>
using namespace std;

struct MessyReceiver {
    string name;
    string phone;
    string area;
};

class FoodPost {
public:
    int id = 0;
    string postType;
    string status;
    string title;
    string unit;
    string area;
    int quantity = 0;
    int expiresAt = 0;
    bool verifiedDonor = false;
    vector<string> allergens;
    vector<MessyReceiver> requests;
    string claimedBy;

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

    string defaultUnit() {
        if (postType == "cooked") {
            return "portions";
        } else if (postType == "bakery") {
            return "pieces";
        } else {
            return "packs";
        }
    }

    string describe() {
        string label;
        if (postType == "cooked") {
            label = "Cooked meal";
        } else if (postType == "bakery") {
            label = "Bakery item";
        } else if (postType == "packaged") {
            label = "Packaged food";
        } else {
            label = "Unknown food";
        }
        return label + " '" + title + "' (" + to_string(quantity) + " " + unit + ")";
    }

    string validate(int now) {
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
                    if (postType == "cooked" && expiresAt - now > 360) {
                        return "Expiry is longer than the shelf life of cooked food";
                    } else if (postType == "bakery" && expiresAt - now > 1440) {
                        return "Expiry is longer than the shelf life of bakery food";
                    } else if (postType == "packaged" && expiresAt - now > 4320) {
                        return "Expiry is longer than the shelf life of packaged food";
                    }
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
            cout << "ERROR: cannot publish, post is " << status << "\n";
        }
    }

    void claim(const MessyReceiver& receiver) {
        if (status == "Live") {
            requests.push_back(receiver);
            cout << "SMS sent to " << receiver.phone << ": you requested " << title << "\n";
        } else if (status == "Expired") {
            cout << "ERROR: cannot claim, post is Expired\n";
        } else {
            cout << "ERROR: cannot claim, post is " << status << "\n";
        }
    }

    void resolve() {
        if (status == "Live" && !requests.empty()) {
            claimedBy = requests[0].name;
            status = "Reserved";
            cout << "SMS sent to " << requests[0].phone << ": you won " << title << "\n";
        } else {
            cout << "ERROR: cannot resolve, post is " << status << "\n";
        }
    }

    void cancel() {
        if (status == "Reserved") {
            claimedBy = "";
            requests.clear();
            status = "Live";
            cout << "SMS sent to everyone in " << area << ": " << title << " is available again\n";
        } else {
            cout << "ERROR: cannot cancel, post is " << status << "\n";
        }
    }

    void pickup() {
        if (status == "Reserved") {
            status = "PickedUp";
        } else {
            cout << "ERROR: cannot pick up, post is " << status << "\n";
        }
    }
};

FoodPost makePost(int id, const string& type, const string& title, int quantity, int now) {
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

    FoodPost bread = makePost(1, "bakery", "20 croissants", 20, now);
    string problem = bread.validate(now);
    if (problem.empty()) {
        bread.publish();
        cout << "Posted: " << bread.describe() << " [" << bread.status << "]\n";
    } else {
        cout << "Rejected: " << problem << "\n";
    }

    FoodPost juice = makePost(2, "packaged", "Juice boxes", 30, now);
    problem = juice.validate(now);
    if (problem.empty()) {
        juice.publish();
    } else {
        cout << "Rejected: " << problem << "\n";
    }

    cout << "\n-- claim --\n";
    bread.claim(sara);
    bread.claim(omar);
    bread.resolve();
    cout << "Winner: " << bread.claimedBy << " [" << bread.status << "]\n";

    cout << "\n-- cancel --\n";
    bread.cancel();
    cout << "Status after cancel: " << bread.status << "\n";

    cout << "\n-- claim again and pick up --\n";
    bread.claim(omar);
    bread.resolve();
    bread.pickup();
    cout << "Status after pickup: " << bread.status << "\n";
    bread.claim(sara);
    return 0;
}
