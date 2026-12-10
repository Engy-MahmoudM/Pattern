#pragma once

#include <string>
#include <vector>

// Data Transfer Struct: input values used by PostFactory to build a FoodPost.
struct PostData {
    std::string postType;
    std::string title;
    std::string unit;
    std::string area;
    int quantity = 0;
    int minutesUntilExpiry = 0;
    int x = 0;
    int y = 0;
    std::vector<std::string> allergens;
    bool requiresFridge = false;
};
