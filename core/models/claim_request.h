#pragma once

#include <memory>

class Receiver;

// Domain Model: records one receiver's claim request and timestamp.
struct ClaimRequest {
    std::shared_ptr<Receiver> receiver;
    int requestedAt = 0;
};
