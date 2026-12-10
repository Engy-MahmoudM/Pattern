#pragma once
#include <memory>

class Receiver;

// Data record: one receiver asking for one post at a given minute.
struct ClaimRequest {
    std::shared_ptr<Receiver> receiver;
    int requestedAt;
};
