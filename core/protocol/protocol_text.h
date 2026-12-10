#pragma once
#include <cstddef>
#include <string>
#include <vector>

// Small text helpers for the line protocol (no pattern; plain functions).
// Kept apart from the router so command_router.cpp stays short and only maps commands.

// Splits on one separator and KEEPS empty fields: "A||" -> {"A", "", ""}.
std::vector<std::string> splitFields(const std::string& line, char separator);

// Comma list inside one field. An empty field gives an empty list.
std::vector<std::string> parseList(const std::string& field);

// Whole number such as "12" or "-30". Throws ValidationError for anything else.
int parseNumber(const std::string& field);

// "1" or "0". Throws ValidationError for anything else.
bool parseFlag(const std::string& field);

// Throws ValidationError("Wrong number of arguments for X") unless the line has
// exactly `count` fields after the command name.
void expectArgs(const std::vector<std::string>& fields, std::size_t count);

// Turns a bool into the protocol's "1" or "0".
std::string flagText(bool value);
