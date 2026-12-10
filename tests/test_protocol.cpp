#include "protocol/command_router.h"
#include "test_helper.h"

int main() {
    TestRunner runner;
    CommandRouter router;

    std::vector<std::string> r1 = router.handleLine(
        "REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1");
    runner.check(r1.size() == 2 && r1[0] == "OK|1" && r1[1] == "END",
                 "REGISTER_DONOR returns OK|1 and END");

    std::vector<std::string> r2 = router.handleLine(
        "REGISTER_RECEIVER|Hope Charity|CHARITY|Maadi|4|5|Maadi|bakery");
    runner.check(r2.size() == 2 && r2[0] == "OK|2" && r2[1] == "END",
                 "REGISTER_RECEIVER returns OK|2 and END");

    std::vector<std::string> r3 = router.handleLine(
        "POST_FOOD|1|bakery|20 croissants|20|pieces|600|gluten,dairy|0");
    runner.check(r3.size() == 2 && r3[0] == "OK|1" && r3[1] == "END",
                 "POST_FOOD returns OK|1 and END");

    std::vector<std::string> r4 = router.handleLine("LIST_POSTS|||");
    runner.check(r4.size() == 3 && r4[0] == "OK" &&
                     r4[1] == "POST|1|20 croissants|bakery|Live|Cairo Bakery|Maadi|600|-|0" &&
                     r4[2] == "END",
                 "LIST_POSTS||| returns formatted POST line and END");

    std::vector<std::string> r5 = router.handleLine("CANCEL_CLAIM|1");
    runner.check(r5.size() == 2 && r5[0] == "ERROR|Cannot cancel claim: post is Live" &&
                     r5[1] == "END",
                 "Illegal CANCEL_CLAIM returns ERROR and END");

    std::vector<std::string> r6 = router.handleLine("UNKNOWN_CMD|1");
    runner.check(r6[0] == "ERROR|Unknown command: UNKNOWN_CMD" && r6.back() == "END",
                 "Unknown command returns ERROR|Unknown command: ...");

    std::vector<std::string> r7 = router.handleLine("REQUEST_CLAIM|1");
    runner.check(r7[0] == "ERROR|Wrong number of arguments for REQUEST_CLAIM" &&
                     r7.back() == "END",
                 "Wrong arg count returns ERROR|Wrong number of arguments for ...");

    std::vector<std::string> r8 = router.handleLine("POST_FOOD|1|bakery|bad|title|20|pieces|600|gluten|0");
    runner.check(r8[0].rfind("ERROR|", 0) == 0 && r8.back() == "END",
                 "Extra pipe in text field is rejected");

    std::vector<std::string> r9 = router.handleLine("QUIT");
    runner.check(r9[0] == "OK" && r9.back() == "END" && router.shouldQuit(),
                 "QUIT returns OK, END and sets shouldQuit");

    return runner.failures();
}
