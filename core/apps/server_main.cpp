#include <iostream>
#include <string>
#include <vector>

#include "protocol/command_router.h"

int main() {
    CommandRouter router;
    std::string line;
    while (std::getline(std::cin, line)) {
        std::vector<std::string> response = router.handleLine(line);
        for (std::size_t i = 0; i < response.size(); ++i) {
            std::cout << response[i] << "\n";
        }
        // Flush after END so the Python GUI reading stdout line-by-line never hangs.
        std::cout.flush();
        if (router.shouldQuit()) {
            break;
        }
    }
    return 0;
}
