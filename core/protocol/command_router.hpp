#pragma once
#include <string>
#include <vector>
using namespace std;

class SurplusService;

// Client of the Facade: turns one protocol line into one SurplusService call
// and returns the response lines (first OK... or ERROR|..., then data, then END).
// It reads and prints nothing itself, so test_protocol.cpp can call handleLine directly.
class CommandRouter {
public:
    explicit CommandRouter(SurplusService& service);

    vector<string> handleLine(const string& line);
    bool quitRequested() const { return quitRequested_; }

private:
    bool runSetupCommand(const vector<string>& fields, vector<string>& out);
    bool runClaimCommand(const vector<string>& fields, vector<string>& out);
    bool runQueryCommand(const vector<string>& fields, vector<string>& out);
    bool runTier2Command(const vector<string>& fields, vector<string>& out);

    int registerDonor(const vector<string>& fields);
    int registerReceiver(const vector<string>& fields);
    void postFood(const vector<string>& fields, vector<string>& out);
    void listPosts(const vector<string>& fields, vector<string>& out);
    void listUsers(vector<string>& out);

    SurplusService& service_;
    bool quitRequested_;
};
