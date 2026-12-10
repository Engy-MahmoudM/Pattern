#pragma once
#include <memory>
#include <vector>
#include "models/claim_request.h"
#include "patterns/command/command.h"

class FoodPost;
class PostBoard;
class PickupStrategy;
class Receiver;

// Concrete Command: resolves a post's claims with a strategy; undo puts the post back to Live.
class ResolveClaimsCommand : public Command {
public:
    ResolveClaimsCommand(const std::shared_ptr<FoodPost>& post, const std::shared_ptr<PickupStrategy>& strategy,
                         const std::shared_ptr<PostBoard>& board);
    void execute() override;
    void undo() override;
    int winnerId() const;

private:
    std::shared_ptr<FoodPost> post_;
    std::shared_ptr<PickupStrategy> strategy_;
    std::shared_ptr<PostBoard> board_;
};

// Concrete Command: the winner cancels; undo gives the post back to that same winner.
class CancelClaimCommand : public Command {
public:
    CancelClaimCommand(const std::shared_ptr<FoodPost>& post, const std::shared_ptr<PostBoard>& board);
    void execute() override;
    void undo() override;

private:
    std::shared_ptr<FoodPost> post_;
    std::shared_ptr<PostBoard> board_;
    // Saved by execute() so undo() can restore them.
    std::shared_ptr<Receiver> previousWinner_;
    std::vector<ClaimRequest> previousRequests_;
};
