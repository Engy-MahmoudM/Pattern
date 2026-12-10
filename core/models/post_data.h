#pragma once
#include <string>
#include <vector>

// Plain input data for the Factory: everything needed to build one post.
// area, x and y are filled in by the Facade from the donor's own location.
struct PostData {
    std::string postType;          // "cooked", "bakery", "packaged" or "produce"
    std::string title;
    std::string unit;              // may be empty: the post type then gives a default unit
    std::string area;
    int quantity;
    int minutesUntilExpiry;        // may be negative (already expired) so the chain can reject it
    int x;
    int y;
    std::vector<std::string> allergens;
    bool requiresFridge;

    PostData() : quantity(0), minutesUntilExpiry(0), x(0), y(0), requiresFridge(false) {}
};
