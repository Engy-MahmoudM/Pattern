#pragma once

#include <string>
#include <vector>

#include "patterns/facade/surplus_service.h"

// Protocol Router: parses pipe-delimited command lines and calls SurplusService.
class CommandRouter {
public:
    std::vector<std::string> handleLine(const std::string& line);
    bool shouldQuit() const;

private:
    std::vector<std::string> dispatch(const std::vector<std::string>& parts);
    std::vector<std::string> handleUserCommands(const std::vector<std::string>& parts);
    std::vector<std::string> handleListUsers() const;
    std::vector<std::string> handlePostCommands(const std::vector<std::string>& parts);
    std::vector<std::string> handlePostFood(const std::vector<std::string>& parts);
    std::vector<std::string> handleQueryCommands(const std::vector<std::string>& parts);
    std::vector<std::string> handleListPosts(const std::vector<std::string>& parts) const;
    std::vector<std::string> handleSummary() const;

    SurplusService service_;
    bool quit_ = false;
};
