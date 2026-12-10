#include "protocol/protocol_text.h"
#include <cstddef>
#include "common/errors.h"

std::vector<std::string> splitFields(const std::string& line, char separator) {
    std::vector<std::string> fields;
    std::string current;
    for (std::size_t i = 0; i < line.size(); i++) {
        if (line[i] == separator) {
            fields.push_back(current);   // pushed even when empty, so "||" keeps its fields
            current = "";
        } else {
            current = current + line[i];
        }
    }
    fields.push_back(current);
    return fields;
}

std::vector<std::string> parseList(const std::string& field) {
    if (field.empty()) {
        return std::vector<std::string>();
    }
    return splitFields(field, ',');
}

// Checked by hand instead of std::stoi, because stoi accepts "12abc" and
// throws std::invalid_argument, which is not one of our error types.
int parseNumber(const std::string& field) {
    std::size_t start = 0;
    if (!field.empty() && field[0] == '-') {
        start = 1;
    }
    if (field.size() == start || field.size() > start + 9) {
        throw ValidationError("Not a whole number: '" + field + "'");
    }
    int value = 0;
    for (std::size_t i = start; i < field.size(); i++) {
        if (field[i] < '0' || field[i] > '9') {
            throw ValidationError("Not a whole number: '" + field + "'");
        }
        value = value * 10 + (field[i] - '0');
    }
    if (start == 1) {
        value = -value;
    }
    return value;
}

bool parseFlag(const std::string& field) {
    if (field == "1") {
        return true;
    }
    if (field == "0") {
        return false;
    }
    throw ValidationError("Expected 1 or 0 but got '" + field + "'");
}

void expectArgs(const std::vector<std::string>& fields, std::size_t count) {
    if (fields.size() != count + 1) {
        throw ValidationError("Wrong number of arguments for " + fields[0]);
    }
}

std::string flagText(bool value) {
    if (value) {
        return "1";
    }
    return "0";
}
