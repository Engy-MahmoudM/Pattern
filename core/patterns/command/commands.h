#pragma once

#include <memory>
#include <vector>

#include "models/claim_request.h"
#include "patterns/command/command.h"

class Receiver;
class SurplusService;

// Concrete Command: resolves claims for a post and can undo back to Live.
class ResolveClaimsCommand : public Command {
public:
    ResolveClaimsCommand(SurplusService& service, int postId);

    void execute() override;
    void undo() override;
    int winnerId() const;

private:
    SurplusService& service_;
    int postId_;
    int winnerId_ = 0;
};

// Concrete Command: cancels a reservation and can undo while post stays Live.
class CancelClaimCommand : public Command {
public:
    CancelClaimCommand(SurplusService& service, int postId);

    void execute() override;
    void undo() override;
    int winnerId() const;

private:
    SurplusService& service_;
    int postId_;
    std::shared_ptr<Receiver> previousWinner_;
    std::vector<ClaimRequest> previousRequests_;
};
