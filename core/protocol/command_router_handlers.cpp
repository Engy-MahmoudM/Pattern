// CommandRouter (Client of the Facade), part 2: the commands that need more than one
// line of field parsing or formatting. Kept in its own file so each file stays short.
#include "protocol/command_router.h"
#include "common/errors.h"
#include "patterns/facade/surplus_service.h"
#include "protocol/protocol_text.h"

static ReceiverType parseReceiverType(const std::string& field) {
    if (field == "CHARITY") {
        return ReceiverType::CHARITY;
    }
    if (field == "INDIVIDUAL") {
        return ReceiverType::INDIVIDUAL;
    }
    throw ValidationError("Unknown receiver type: " + field);
}

// REGISTER_DONOR|name|business|area|x|y|verified
int CommandRouter::registerDonor(const std::vector<std::string>& fields) {
    expectArgs(fields, 6);
    return service_.registerDonor(fields[1], fields[2], fields[3], parseNumber(fields[4]),
                                  parseNumber(fields[5]), parseFlag(fields[6]));
}

// REGISTER_RECEIVER|name|type|area|x|y|areas|foodTypes
int CommandRouter::registerReceiver(const std::vector<std::string>& fields) {
    expectArgs(fields, 7);
    return service_.registerReceiver(fields[1], parseReceiverType(fields[2]), fields[3], parseNumber(fields[4]),
                                     parseNumber(fields[5]), parseList(fields[6]), parseList(fields[7]));
}

// POST_FOOD|donorId|type|title|quantity|unit|minutesUntilExpiry|allergens|requiresFridge
void CommandRouter::postFood(const std::vector<std::string>& fields, std::vector<std::string>& out) {
    expectArgs(fields, 8);
    PostData data;
    data.postType = fields[2];
    data.title = fields[3];
    data.quantity = parseNumber(fields[4]);
    data.unit = fields[5];
    data.minutesUntilExpiry = parseNumber(fields[6]);
    data.allergens = parseList(fields[7]);
    data.requiresFridge = parseFlag(fields[8]);
    PostResult result = service_.postFood(parseNumber(fields[1]), data);
    if (result.ok) {
        out.push_back("OK|" + std::to_string(result.postId));
    } else {
        out.push_back("ERROR|" + result.reason);   // a safety rejection is a normal answer
    }
}

// LIST_POSTS|state|area|type -> POST|id|title|type|state|donorName|area|minutesLeft|winnerName|urgent
void CommandRouter::listPosts(const std::vector<std::string>& fields, std::vector<std::string>& out) {
    expectArgs(fields, 3);
    PostFilter filter;
    filter.state = fields[1];
    filter.area = fields[2];
    filter.type = fields[3];
    std::vector<PostSummary> posts = service_.listPosts(filter);
    out.push_back("OK");
    for (const PostSummary& post : posts) {
        out.push_back("POST|" + std::to_string(post.id) + "|" + post.title + "|" + post.type + "|" + post.state +
                      "|" + post.donorName + "|" + post.area + "|" + std::to_string(post.minutesLeft) + "|" +
                      post.winnerName + "|" + flagText(post.urgent));
    }
}

// LIST_USERS -> DONOR|id|name|business|area|verified and RECEIVER|id|name|type|area
void CommandRouter::listUsers(std::vector<std::string>& out) {
    std::vector<UserSummary> users = service_.listUsers();
    out.push_back("OK");
    for (const UserSummary& user : users) {
        std::string start = user.role + "|" + std::to_string(user.id) + "|" + user.name + "|";
        if (user.role == "DONOR") {
            out.push_back(start + user.business + "|" + user.area + "|" + flagText(user.verified));
        } else {
            out.push_back(start + user.receiverType + "|" + user.area);
        }
    }
}
