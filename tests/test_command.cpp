// Step 16b test (Tier 2, Command): run, undo, and an undo that is correctly refused,
// through the Facade (Invoker = CommandHistory inside it) and through the protocol's UNDO.
#include <memory>
#include <string>
#include <vector>
#include "test_helper.h"
#include "common/errors.h"
#include "patterns/command/command_history.h"
#include "patterns/facade/surplus_service.h"
#include "protocol/command_router.h"

static std::vector<std::string> anything() {
    return std::vector<std::string>();
}

static PostData bread() {
    PostData data;
    data.postType = "bakery";
    data.title = "bread";
    data.quantity = 30;
    data.minutesUntilExpiry = 600;
    data.allergens.push_back("gluten");
    return data;
}

static std::string state(const SurplusService& service) {
    return service.listPosts(PostFilter())[0].state;
}

int main() {
    CommandHistory empty;
    try {
        empty.undoLast();
        check(false, "undo with no history should throw");
    } catch (const InvalidActionError& error) {
        check(std::string(error.what()) == "Nothing to undo", "undo with an empty history is refused");
    }

    SurplusService service;
    int bakery = service.registerDonor("Cairo Bakery", "Cairo Bakery Ltd", "Maadi", 2, 3, true);
    int bank = service.registerReceiver("Food Bank", ReceiverType::CHARITY, "Maadi", 3, 3, anything(), anything());
    int sara = service.registerReceiver("Sara", ReceiverType::INDIVIDUAL, "Maadi", 2, 4, anything(), anything());
    int post = service.postFood(bakery, bread()).postId;
    service.requestClaim(post, sara);
    service.requestClaim(post, bank);

    check(service.resolveClaims(post) == sara && state(service) == "Reserved", "run: resolve reserves for Sara");
    std::size_t saraMessages = service.getInbox(sara).size();
    service.undo();
    check(state(service) == "Live" && service.listPosts(PostFilter())[0].winnerName == "-", "undo resolve: Live again");
    check(service.getInbox(sara).size() == saraMessages, "undoing a resolve sends no alert");
    service.setStrategy("CHARITY_FIRST");
    check(service.resolveClaims(post) == bank, "requests were kept, so the post can be resolved again");

    service.cancelClaim(post);
    check(state(service) == "Live", "run: cancel makes the post Live");
    service.undo();
    check(state(service) == "Reserved" && service.listPosts(PostFilter())[0].winnerName == "Food Bank",
          "undo cancel: reserved for the same winner again");
    check(service.getHistory(post).back() == "Undo: cancel reversed, reserved for Food Bank again", "undo is in the history");

    service.confirmPickup(post);   // the newest command is the CHARITY_FIRST resolve
    try {
        service.undo();
        check(false, "undo after pickup should throw");
    } catch (const InvalidActionError& error) {
        check(std::string(error.what()) == "Cannot undo resolve: post is PickedUp", "undo after pickup is refused");
    }

    CommandRouter router(service);
    // The refused command was removed, and the earlier ones were already undone, so the stack is empty.
    check(router.handleLine("UNDO")[0] == "ERROR|Nothing to undo", "UNDO over the protocol when the stack is empty");
    return testResult();
}
