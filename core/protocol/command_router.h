#pragma once
#include <string>
#include <vector>

class SurplusService;

// Client of the Facade: turns one protocol line into one SurplusService call
// and returns the response lines (first OK... or ERROR|..., then data, then END).
// It reads and prints nothing itself, so test_protocol.cpp can call handleLine directly.
class CommandRouter {
public:
    explicit CommandRouter(SurplusService& service);

    std::vector<std::string> handleLine(const std::string& line);
    // True after a QUIT command, so server_main knows when to stop.
    bool quitRequested() const { return quitRequested_; }

private:
    // Each group returns false when the command name is not one of its own.
    bool runSetupCommand(const std::vector<std::string>& fields, std::vector<std::string>& out);
    bool runClaimCommand(const std::vector<std::string>& fields, std::vector<std::string>& out);
    bool runQueryCommand(const std::vector<std::string>& fields, std::vector<std::string>& out);
    bool runTier2Command(const std::vector<std::string>& fields, std::vector<std::string>& out);

    int registerDonor(const std::vector<std::string>& fields);
    int registerReceiver(const std::vector<std::string>& fields);
    void postFood(const std::vector<std::string>& fields, std::vector<std::string>& out);
    void listPosts(const std::vector<std::string>& fields, std::vector<std::string>& out);
    void listUsers(std::vector<std::string>& out);

    SurplusService& service_;
    bool quitRequested_;
};
