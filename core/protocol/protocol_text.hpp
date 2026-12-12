#pragma once
#include <cstddef>
#include <string>
#include <vector>
using namespace std;

vector<string> splitFields(const string& line, char separator);

vector<string> parseList(const string& field);

int parseNumber(const string& field);

bool parseFlag(const string& field);

void expectArgs(const vector<string>& fields, size_t count);

string flagText(bool value);
