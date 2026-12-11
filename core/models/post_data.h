#pragma once
#include <string>
#include <vector>
using namespace std;

// Plain input data for the Factory: everything needed to build one post.
// area, x and y are filled in by the Facade from the donor's own location.
struct PostData {
    string postType;
    string title;
    string unit;
    string area;
    int quantity;
    int minutesUntilExpiry;
    int x;
    int y;
    vector<string> allergens;
    bool requiresFridge;

    PostData() : quantity(0), minutesUntilExpiry(0), x(0), y(0), requiresFridge(false) {}
};
