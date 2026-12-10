#include "protocol/command_router.h"
#include <stdexcept>
#include "common/errors.h"
#include "patterns/facade/surplus_service.h"
#include "protocol/protocol_text.h"

// "OK" followed by one data line per text, each starting with the given prefix.
static void addLines(const std::string& prefix, const std::vector<std::string>& texts,
                     std::vector<std::string>& out) {
    out.push_back("OK");
    for (const std::string& text : texts) {
        out.push_back(prefix + text);
    }
}

CommandRouter::CommandRouter(SurplusService& service) : service_(service), quitRequested_(false) {}

// Every line gets exactly one answer ending in END, even when something goes wrong.
std::vector<std::string> CommandRouter::handleLine(const std::string& line) {
    std::string clean = line;
    if (!clean.empty() && clean[clean.size() - 1] == '\r') {
        clean = clean.substr(0, clean.size() - 1);   // Windows pipes may add "\r"
    }
    std::vector<std::string> fields = splitFields(clean, '|');
    std::vector<std::string> out;
    try {
        bool known = runSetupCommand(fields, out) || runClaimCommand(fields, out) ||
                     runQueryCommand(fields, out) || runTier2Command(fields, out);
        if (!known) {
            out.push_back("ERROR|Unknown command: " + fields[0]);
        }
    } catch (const std::runtime_error& error) {
        out.clear();   // drop any half-built answer; only the error is sent
        out.push_back(std::string("ERROR|") + error.what());
    }
    out.push_back("END");
    return out;
}

bool CommandRouter::runSetupCommand(const std::vector<std::string>& fields, std::vector<std::string>& out) {
    const std::string& name = fields[0];
    if (name == "REGISTER_DONOR") {
        out.push_back("OK|" + std::to_string(registerDonor(fields)));
    } else if (name == "REGISTER_RECEIVER") {
        out.push_back("OK|" + std::to_string(registerReceiver(fields)));
    } else if (name == "POST_FOOD") {
        postFood(fields, out);
    } else if (name == "SET_STRATEGY") {
        expectArgs(fields, 1);
        service_.setStrategy(fields[1]);
        out.push_back("OK");
    } else if (name == "QUIT") {
        expectArgs(fields, 0);
        quitRequested_ = true;
        out.push_back("OK");
    } else {
        return false;
    }
    return true;
}

bool CommandRouter::runClaimCommand(const std::vector<std::string>& fields, std::vector<std::string>& out) {
    const std::string& name = fields[0];
    if (name == "REQUEST_CLAIM") {
        expectArgs(fields, 2);
        service_.requestClaim(parseNumber(fields[1]), parseNumber(fields[2]));
        out.push_back("OK");
    } else if (name == "RESOLVE_CLAIMS") {
        expectArgs(fields, 1);
        out.push_back("OK|" + std::to_string(service_.resolveClaims(parseNumber(fields[1]))));
    } else if (name == "CANCEL_CLAIM") {
        expectArgs(fields, 1);
        service_.cancelClaim(parseNumber(fields[1]));
        out.push_back("OK");
    } else if (name == "CONFIRM_PICKUP") {
        expectArgs(fields, 1);
        service_.confirmPickup(parseNumber(fields[1]));
        out.push_back("OK");
    } else if (name == "ADVANCE_TIME") {
        expectArgs(fields, 1);
        service_.advanceTime(parseNumber(fields[1]));
        out.push_back("OK|" + std::to_string(service_.getClock()));
    } else {
        return false;
    }
    return true;
}

bool CommandRouter::runQueryCommand(const std::vector<std::string>& fields, std::vector<std::string>& out) {
    const std::string& name = fields[0];
    if (name == "GET_CLOCK") {
        expectArgs(fields, 0);
        out.push_back("OK|" + std::to_string(service_.getClock()));
    } else if (name == "LIST_POSTS") {
        listPosts(fields, out);
    } else if (name == "LIST_USERS") {
        expectArgs(fields, 0);
        listUsers(out);
    } else if (name == "GET_INBOX") {
        expectArgs(fields, 1);
        addLines("MSG|", service_.getInbox(parseNumber(fields[1])), out);
    } else if (name == "GET_HISTORY") {
        expectArgs(fields, 1);
        addLines("LINE|", service_.getHistory(parseNumber(fields[1])), out);
    } else if (name == "GET_SUMMARY") {
        expectArgs(fields, 0);
        out.push_back("OK");
        for (const SummaryStat& stat : service_.getSummary()) {
            out.push_back("STAT|" + stat.name + "|" + std::to_string(stat.value));
        }
    } else {
        return false;
    }
    return true;
}

// Tier 2 commands (Decorator, Command, Adapter).
bool CommandRouter::runTier2Command(const std::vector<std::string>& fields, std::vector<std::string>& out) {
    const std::string& name = fields[0];
    if (name == "ADD_OPTION") {
        expectArgs(fields, 2);
        service_.addOption(parseNumber(fields[1]), fields[2]);
        out.push_back("OK");
    } else if (name == "SET_CHANNEL") {
        expectArgs(fields, 2);
        service_.setChannel(parseNumber(fields[1]), fields[2]);
        out.push_back("OK");
    } else if (name == "UNDO") {
        expectArgs(fields, 0);
        service_.undo();
        out.push_back("OK");
    } else {
        return false;
    }
    return true;
}
