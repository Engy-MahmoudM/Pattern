// The program the GUI starts. A short loop: read one line, let the router answer it,
// print the answer, flush. It talks to the core only through the router and the Facade.
#include <iostream>
#include <string>
#include <vector>
#include "patterns/facade/surplus_service.h"
#include "protocol/command_router.h"

int main() {
    SurplusService service;
    CommandRouter router(service);
    std::string line;
    while (std::getline(std::cin, line)) {
        std::vector<std::string> response = router.handleLine(line);
        for (const std::string& responseLine : response) {
            std::cout << responseLine << "\n";
        }
        // Without this flush the answer can sit in a buffer and the GUI waits forever for END.
        std::cout.flush();
        if (router.quitRequested()) {
            break;
        }
    }
    return 0;
}
