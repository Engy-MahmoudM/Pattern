#include <iostream>
#include <string>
#include <vector>
#include "patterns/facade/surplus_service.h"
#include "protocol/command_router.h"
using namespace std;

int main() {
    SurplusService service;
    CommandRouter router(service);
    string line;
    while (getline(cin, line)) {
        vector<string> response = router.handleLine(line);
        for (const string& responseLine : response) {
            cout << responseLine << "\n";
        }
        cout.flush();
        if (router.quitRequested()) {
            break;
        }
    }
    return 0;
}
