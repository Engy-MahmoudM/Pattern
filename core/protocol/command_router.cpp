#include "protocol/command_router.h"
#include "common/errors.h"
#include "models/food_post.h"

static std::string trimCr(const std::string& raw) {
    if (!raw.empty() && raw.back() == '\r') {
        return raw.substr(0, raw.size() - 1);
    }
    return raw;
}

static std::vector<std::string> splitOnChar(const std::string& text, char delim) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (true) {
        std::size_t pos = text.find(delim, start);
        if (pos == std::string::npos) {
            parts.push_back(text.substr(start));
            break;
        }
        parts.push_back(text.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

static std::vector<std::string> splitCommaList(const std::string& field) {
    std::vector<std::string> result;
    if (field.empty()) {
        return result;
    }
    std::vector<std::string> raw = splitOnChar(field, ',');
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (!raw[i].empty()) {
            result.push_back(raw[i]);
        }
    }
    return result;
}

static int parseIntField(const std::string& text, const std::string& label) {
    if (text.empty()) {
        throw ValidationError("Missing number for " + label);
    }
    std::size_t idx = 0;
    int value = 0;
    try {
        value = std::stoi(text, &idx);
    } catch (const std::exception&) {
        throw ValidationError("Invalid number for " + label + ": " + text);
    }
    if (idx != text.size()) {
        throw ValidationError("Invalid number for " + label + ": " + text);
    }
    return value;
}

static bool parseBoolField(const std::string& text, const std::string& label) {
    if (text == "1") {
        return true;
    }
    if (text == "0") {
        return false;
    }
    throw ValidationError("Invalid boolean (use 1 or 0) for " + label);
}

static ReceiverType parseReceiverType(const std::string& text) {
    if (text == "CHARITY") {
        return ReceiverType::CHARITY;
    }
    if (text == "INDIVIDUAL") {
        return ReceiverType::INDIVIDUAL;
    }
    throw ValidationError("Unknown receiver type: " + text);
}

static void requireArgs(const std::vector<std::string>& parts, std::size_t expected) {
    if (parts.size() != expected) {
        throw ValidationError("Wrong number of arguments for " + parts[0]);
    }
}

std::vector<std::string> CommandRouter::handleLine(const std::string& line) {
    std::string clean = trimCr(line);
    std::vector<std::string> parts = splitOnChar(clean, '|');
    std::vector<std::string> response;
    if (parts.empty() || parts[0].empty()) {
        response.push_back("ERROR|Empty command");
        response.push_back("END");
        return response;
    }
    try {
        response = dispatch(parts);
    } catch (const std::exception& ex) {
        response.clear();
        response.push_back(std::string("ERROR|") + ex.what());
    }
    response.push_back("END");
    return response;
}

bool CommandRouter::shouldQuit() const {
    return quit_;
}

std::vector<std::string> CommandRouter::dispatch(const std::vector<std::string>& parts) {
    const std::string& cmd = parts[0];
    if (cmd == "REGISTER_DONOR" || cmd == "REGISTER_RECEIVER" || cmd == "LIST_USERS") {
        return handleUserCommands(parts);
    }
    if (cmd == "POST_FOOD" || cmd == "REQUEST_CLAIM" || cmd == "RESOLVE_CLAIMS" ||
        cmd == "CANCEL_CLAIM" || cmd == "CONFIRM_PICKUP" || cmd == "ADD_OPTION") {
        return handlePostCommands(parts);
    }
    if (cmd == "ADVANCE_TIME" || cmd == "GET_CLOCK" || cmd == "SET_STRATEGY" ||
        cmd == "LIST_POSTS" || cmd == "GET_INBOX" || cmd == "GET_HISTORY" ||
        cmd == "GET_SUMMARY") {
        return handleQueryCommands(parts);
    }
    if (cmd == "UNDO") {
        requireArgs(parts, 1);
        service_.undo();
        return {"OK"};
    }
    if (cmd == "QUIT") {
        requireArgs(parts, 1);
        quit_ = true;
        return {"OK"};
    }
    return {"ERROR|Unknown command: " + cmd};
}

std::vector<std::string> CommandRouter::handleUserCommands(
    const std::vector<std::string>& parts) {
    const std::string& cmd = parts[0];
    if (cmd == "REGISTER_DONOR") {
        requireArgs(parts, 7);
        int id = service_.registerDonor(
            parts[1], parts[2], parts[3],
            parseIntField(parts[4], "x"), parseIntField(parts[5], "y"),
            parseBoolField(parts[6], "verified"));
        return {"OK|" + std::to_string(id)};
    }
    if (cmd == "REGISTER_RECEIVER") {
        requireArgs(parts, 8);
        int id = service_.registerReceiver(
            parts[1], parseReceiverType(parts[2]), parts[3],
            parseIntField(parts[4], "x"), parseIntField(parts[5], "y"),
            splitCommaList(parts[6]), splitCommaList(parts[7]));
        return {"OK|" + std::to_string(id)};
    }
    requireArgs(parts, 1);
    return handleListUsers();
}

std::vector<std::string> CommandRouter::handleListUsers() const {
    std::vector<std::string> out = {"OK"};
    std::vector<std::shared_ptr<Donor>> donors = service_.listDonors();
    for (std::size_t i = 0; i < donors.size(); ++i) {
        std::shared_ptr<Donor> d = donors[i];
        out.push_back("DONOR|" + std::to_string(d->id) + "|" + d->name + "|" +
                      d->businessName + "|" + d->area + "|" + (d->verified ? "1" : "0"));
    }
    std::vector<std::shared_ptr<Receiver>> receivers = service_.listReceivers();
    for (std::size_t i = 0; i < receivers.size(); ++i) {
        std::shared_ptr<Receiver> r = receivers[i];
        std::string rType = (r->type == ReceiverType::CHARITY) ? "CHARITY" : "INDIVIDUAL";
        out.push_back("RECEIVER|" + std::to_string(r->id) + "|" + r->name + "|" +
                      rType + "|" + r->area);
    }
    return out;
}

std::vector<std::string> CommandRouter::handlePostFood(
    const std::vector<std::string>& parts) {
    requireArgs(parts, 9);
    PostData data{parts[2], parts[3], parts[5], "",
                  parseIntField(parts[4], "quantity"),
                  parseIntField(parts[6], "minutesUntilExpiry"),
                  0, 0, splitCommaList(parts[7]),
                  parseBoolField(parts[8], "requiresFridge")};
    PostResult res = service_.postFood(parseIntField(parts[1], "donorId"), data);
    if (!res.ok) {
        return {"ERROR|" + res.reason};
    }
    return {"OK|" + std::to_string(res.postId)};
}

std::vector<std::string> CommandRouter::handlePostCommands(
    const std::vector<std::string>& parts) {
    const std::string& cmd = parts[0];
    if (cmd == "POST_FOOD") {
        return handlePostFood(parts);
    }
    if (cmd == "REQUEST_CLAIM") {
        requireArgs(parts, 3);
        service_.requestClaim(parseIntField(parts[1], "postId"),
                              parseIntField(parts[2], "receiverId"));
        return {"OK"};
    }
    if (cmd == "RESOLVE_CLAIMS") {
        requireArgs(parts, 2);
        int winnerId = service_.resolveClaims(parseIntField(parts[1], "postId"));
        return {"OK|" + std::to_string(winnerId)};
    }
    if (cmd == "CANCEL_CLAIM") {
        requireArgs(parts, 2);
        service_.cancelClaim(parseIntField(parts[1], "postId"));
        return {"OK"};
    }
    if (cmd == "ADD_OPTION") {
        requireArgs(parts, 3);
        service_.addPickupOption(parseIntField(parts[1], "postId"), parts[2]);
        return {"OK"};
    }
    requireArgs(parts, 2);
    service_.confirmPickup(parseIntField(parts[1], "postId"));
    return {"OK"};
}

std::vector<std::string> CommandRouter::handleListPosts(
    const std::vector<std::string>& parts) const {
    requireArgs(parts, 4);
    std::vector<std::shared_ptr<FoodPost>> posts =
        service_.listPosts(PostFilter{parts[1], parts[2], parts[3]});
    std::vector<std::string> out = {"OK"};
    int now = service_.getClock();
    for (std::size_t i = 0; i < posts.size(); ++i) {
        std::shared_ptr<FoodPost> p = posts[i];
        int left = p->expiresAt > now ? (p->expiresAt - now) : 0;
        std::string winner = p->claimedBy ? p->claimedBy->name : "-";
        std::string donorName = p->donor ? p->donor->name : "-";
        out.push_back("POST|" + std::to_string(p->id) + "|" + p->title + "|" +
                      p->postType() + "|" + p->stateName() + "|" + donorName + "|" +
                      p->area + "|" + std::to_string(left) + "|" + winner + "|" +
                      (p->urgent ? "1" : "0"));
    }
    return out;
}

std::vector<std::string> CommandRouter::handleSummary() const {
    std::vector<SummaryStat> stats = service_.getSummary();
    std::vector<std::string> out = {"OK"};
    for (std::size_t i = 0; i < stats.size(); ++i) {
        out.push_back("STAT|" + stats[i].name + "|" + stats[i].value);
    }
    return out;
}

std::vector<std::string> CommandRouter::handleQueryCommands(
    const std::vector<std::string>& parts) {
    const std::string& cmd = parts[0];
    if (cmd == "ADVANCE_TIME") {
        requireArgs(parts, 2);
        service_.advanceTime(parseIntField(parts[1], "minutes"));
        return {"OK|" + std::to_string(service_.getClock())};
    }
    if (cmd == "GET_CLOCK") {
        requireArgs(parts, 1);
        return {"OK|" + std::to_string(service_.getClock())};
    }
    if (cmd == "SET_STRATEGY") {
        requireArgs(parts, 2);
        service_.setStrategy(parts[1]);
        return {"OK"};
    }
    if (cmd == "LIST_POSTS") {
        return handleListPosts(parts);
    }
    if (cmd == "GET_INBOX") {
        requireArgs(parts, 2);
        std::vector<std::string> msgs = service_.getInbox(parseIntField(parts[1], "receiverId"));
        std::vector<std::string> out = {"OK"};
        for (std::size_t i = 0; i < msgs.size(); ++i) {
            out.push_back("MSG|" + msgs[i]);
        }
        return out;
    }
    if (cmd == "GET_HISTORY") {
        requireArgs(parts, 2);
        std::vector<std::string> lines = service_.getHistory(parseIntField(parts[1], "postId"));
        std::vector<std::string> out = {"OK"};
        for (std::size_t i = 0; i < lines.size(); ++i) {
            out.push_back("LINE|" + lines[i]);
        }
        return out;
    }
    requireArgs(parts, 1);
    return handleSummary();
}
