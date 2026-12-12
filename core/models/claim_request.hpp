#pragma once
#include <memory>
using namespace std;

class Receiver;

// Data record: one receiver asking for one post at a given minute.
struct ClaimRequest {
    shared_ptr<Receiver> receiver;
    int requestedAt;
};
