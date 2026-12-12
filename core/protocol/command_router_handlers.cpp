#include "protocol/command_router.hpp"
#include "common/errors.hpp"
#include "patterns/facade/surplus_service.hpp"
#include "protocol/protocol_text.hpp"
using namespace std;

static ReceiverType parseReceiverType(const string& field) {
    if (field == "CHARITY") {
        return ReceiverType::CHARITY;
    }
    if (field == "INDIVIDUAL") {
        return ReceiverType::INDIVIDUAL;
    }
    throw ValidationError("Unknown receiver type: " + field);
}

int CommandRouter::registerDonor(const vector<string>& fields) {
    expectArgs(fields, 6);
    return service_.registerDonor(fields[1], fields[2], fields[3], parseNumber(fields[4]),
                                  parseNumber(fields[5]), parseFlag(fields[6]));
}

int CommandRouter::registerReceiver(const vector<string>& fields) {
    expectArgs(fields, 7);
    return service_.registerReceiver(fields[1], parseReceiverType(fields[2]), fields[3], parseNumber(fields[4]),
                                     parseNumber(fields[5]), parseList(fields[6]), parseList(fields[7]));
}

void CommandRouter::postFood(const vector<string>& fields, vector<string>& out) {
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
        out.push_back("OK|" + to_string(result.postId));
    } else {
        out.push_back("ERROR|" + result.reason);
    }
}

void CommandRouter::listPosts(const vector<string>& fields, vector<string>& out) {
    expectArgs(fields, 3);
    PostFilter filter;
    filter.state = fields[1];
    filter.area = fields[2];
    filter.type = fields[3];
    vector<PostSummary> posts = service_.listPosts(filter);
    out.push_back("OK");
    for (const PostSummary& post : posts) {
        out.push_back("POST|" + to_string(post.id) + "|" + post.title + "|" + post.type + "|" + post.state +
                      "|" + post.donorName + "|" + post.area + "|" + to_string(post.minutesLeft) + "|" +
                      post.winnerName + "|" + flagText(post.urgent));
    }
}

void CommandRouter::listUsers(vector<string>& out) {
    vector<UserSummary> users = service_.listUsers();
    out.push_back("OK");
    for (const UserSummary& user : users) {
        string start = user.role + "|" + to_string(user.id) + "|" + user.name + "|";
        if (user.role == "DONOR") {
            out.push_back(start + user.business + "|" + user.area + "|" + flagText(user.verified));
        } else {
            out.push_back(start + user.receiverType + "|" + user.area);
        }
    }
}
