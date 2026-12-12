#include "protocol/command_router.hpp"
#include <stdexcept>
#include "common/errors.hpp"
#include "patterns/facade/surplus_service.hpp"
#include "protocol/protocol_text.hpp"
using namespace std;

static void addLines(const string& prefix, const vector<string>& texts,
                     vector<string>& out) {
    out.push_back("OK");
    for (const string& text : texts) {
        out.push_back(prefix + text);
    }
}

CommandRouter::CommandRouter(SurplusService& service) : service_(service), quitRequested_(false) {}

vector<string> CommandRouter::handleLine(const string& line) {
    string clean = line;
    if (!clean.empty() && clean[clean.size() - 1] == '\r') {
        clean = clean.substr(0, clean.size() - 1);
    }
    vector<string> fields = splitFields(clean, '|');
    vector<string> out;
    try {
        bool known = runSetupCommand(fields, out) || runClaimCommand(fields, out) ||
                     runQueryCommand(fields, out) || runTier2Command(fields, out);
        if (!known) {
            out.push_back("ERROR|Unknown command: " + fields[0]);
        }
    } catch (const runtime_error& error) {
        out.clear();
        out.push_back(string("ERROR|") + error.what());
    }
    out.push_back("END");
    return out;
}

bool CommandRouter::runSetupCommand(const vector<string>& fields, vector<string>& out) {
    const string& name = fields[0];
    if (name == "REGISTER_DONOR") {
        out.push_back("OK|" + to_string(registerDonor(fields)));
    } else if (name == "REGISTER_RECEIVER") {
        out.push_back("OK|" + to_string(registerReceiver(fields)));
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

bool CommandRouter::runClaimCommand(const vector<string>& fields, vector<string>& out) {
    const string& name = fields[0];
    if (name == "REQUEST_CLAIM") {
        expectArgs(fields, 2);
        service_.requestClaim(parseNumber(fields[1]), parseNumber(fields[2]));
        out.push_back("OK");
    } else if (name == "RESOLVE_CLAIMS") {
        expectArgs(fields, 1);
        out.push_back("OK|" + to_string(service_.resolveClaims(parseNumber(fields[1]))));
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
        out.push_back("OK|" + to_string(service_.getClock()));
    } else {
        return false;
    }
    return true;
}

bool CommandRouter::runQueryCommand(const vector<string>& fields, vector<string>& out) {
    const string& name = fields[0];
    if (name == "GET_CLOCK") {
        expectArgs(fields, 0);
        out.push_back("OK|" + to_string(service_.getClock()));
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
            out.push_back("STAT|" + stat.name + "|" + to_string(stat.value));
        }
    } else {
        return false;
    }
    return true;
}

bool CommandRouter::runTier2Command(const vector<string>& fields, vector<string>& out) {
    const string& name = fields[0];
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
