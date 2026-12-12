#include "protocol/protocol_text.hpp"
#include <cstddef>
#include "common/errors.hpp"
using namespace std;

vector<string> splitFields(const string& line, char separator) {
    vector<string> fields;
    string current;
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == separator) {
            fields.push_back(current);
            current = "";
        } else {
            current = current + line[i];
        }
    }
    fields.push_back(current);
    return fields;
}

vector<string> parseList(const string& field) {
    if (field.empty()) {
        return vector<string>();
    }
    return splitFields(field, ',');
}

int parseNumber(const string& field) {
    size_t start = 0;
    if (!field.empty() && field[0] == '-') {
        start = 1;
    }
    if (field.size() == start || field.size() > start + 9) {
        throw ValidationError("Not a whole number: '" + field + "'");
    }
    int value = 0;
    for (size_t i = start; i < field.size(); i++) {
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

bool parseFlag(const string& field) {
    if (field == "1") {
        return true;
    }
    if (field == "0") {
        return false;
    }
    throw ValidationError("Expected 1 or 0 but got '" + field + "'");
}

void expectArgs(const vector<string>& fields, size_t count) {
    if (fields.size() != count + 1) {
        throw ValidationError("Wrong number of arguments for " + fields[0]);
    }
}

string flagText(bool value) {
    if (value) {
        return "1";
    }
    return "0";
}
