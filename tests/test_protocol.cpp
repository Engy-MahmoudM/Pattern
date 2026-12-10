// Step 10 test: sends protocol lines to CommandRouter::handleLine (no terminal needed)
// and checks the OK / ERROR / END answers, including the example session from spec section 11.
#include <string>
#include <vector>
#include "test_helper.h"
#include "patterns/facade/surplus_service.h"
#include "protocol/command_router.h"

// The whole answer joined with " / ", so one check can compare every line at once.
static std::string ask(CommandRouter& router, const std::string& line) {
    std::vector<std::string> answer = router.handleLine(line);
    std::string joined;
    for (std::size_t i = 0; i < answer.size(); i++) {
        if (i > 0) {
            joined = joined + " / ";
        }
        joined = joined + answer[i];
    }
    return joined;
}

int main() {
    SurplusService service;
    CommandRouter router(service);

    // The example session from section 11, line by line.
    check(ask(router, "REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1") == "OK|1 / END", "register donor");
    check(ask(router, "POST_FOOD|1|bakery|20 croissants|20|pieces|600|gluten,dairy|0") == "OK|1 / END", "post food");
    check(ask(router, "LIST_POSTS|||") == "OK / POST|1|20 croissants|bakery|Live|Cairo Bakery|Maadi|600|-|0 / END",
          "list posts with three empty filters");
    check(ask(router, "CANCEL_CLAIM|1") == "ERROR|Cannot cancel claim: post is Live / END", "illegal cancel");

    // Receivers, claims and the strategy.
    check(ask(router, "REGISTER_RECEIVER|Food Bank|CHARITY|Maadi|3|3|Maadi|bakery,produce") == "OK|2 / END",
          "register receiver with comma lists");
    check(ask(router, "REGISTER_RECEIVER|Sara|INDIVIDUAL|Maadi|2|4||") == "OK|3 / END", "empty lists are allowed");
    check(ask(router, "GET_INBOX|2") == "OK / END", "inbox is empty before any matching post");
    check(ask(router, "REQUEST_CLAIM|1|3") == "OK / END", "request claim");
    check(ask(router, "REQUEST_CLAIM|1|2") == "OK / END", "second request claim");
    check(ask(router, "SET_STRATEGY|CHARITY_FIRST") == "OK / END", "set strategy");
    check(ask(router, "RESOLVE_CLAIMS|1") == "OK|2 / END", "CHARITY_FIRST picks the food bank");
    check(ask(router, "GET_INBOX|2").find("MSG|[PostReserved] Post #1") != std::string::npos, "winner inbox lines");
    check(ask(router, "CONFIRM_PICKUP|1") == "OK / END", "confirm pickup");
    check(ask(router, "GET_HISTORY|1").find("LINE|Picked up by Food Bank / END") != std::string::npos, "history lines");

    // Time, users and summary.
    check(ask(router, "ADVANCE_TIME|30") == "OK|30 / END", "advance time returns the new clock");
    check(ask(router, "GET_CLOCK") == "OK|30 / END", "get clock");
    check(ask(router, "LIST_USERS") ==
              "OK / DONOR|1|Cairo Bakery|Cairo Bakery Ltd|Maadi|1 / RECEIVER|2|Food Bank|CHARITY|Maadi / "
              "RECEIVER|3|Sara|INDIVIDUAL|Maadi / END", "list users");
    check(ask(router, "GET_SUMMARY").find("STAT|mealsSaved|20") != std::string::npos, "summary stat lines");

    // Error rules from section 11.
    check(ask(router, "FLY_AWAY|1") == "ERROR|Unknown command: FLY_AWAY / END", "unknown command");
    check(ask(router, "REQUEST_CLAIM|1") == "ERROR|Wrong number of arguments for REQUEST_CLAIM / END", "wrong arg count");
    check(ask(router, "POST_FOOD|1|bakery|bad|title|5|pieces|600|none|0") ==
              "ERROR|Wrong number of arguments for POST_FOOD / END", "a pipe inside a text field is rejected");
    check(ask(router, "ADVANCE_TIME|ten") == "ERROR|Not a whole number: 'ten' / END", "number check");
    check(ask(router, "GET_HISTORY|42") == "ERROR|No post with id 42 / END", "unknown id becomes ERROR");
    check(ask(router, "POST_FOOD|1|bakery|old bread|5|pieces|-5|gluten|0") ==
              "ERROR|Expiry time is already past / END", "safety rejection is an ERROR line");
    check(ask(router, "GET_CLOCK\r") == "OK|30 / END", "a trailing \\r from Windows is ignored");
    check(!router.quitRequested() && ask(router, "QUIT") == "OK / END" && router.quitRequested(), "QUIT");
    return testResult();
}
