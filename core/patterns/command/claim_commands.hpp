#pragma once
#include <memory>
#include <vector>
#include "models/claim_request.hpp"
#include "patterns/command/command.hpp"
using namespace std;

class FoodPost;
class PostBoard;
class PickupStrategy;
class Receiver;

// Concrete Command: resolves a post's claims with a strategy; undo puts the post back to Live.
class ResolveClaimsCommand : public Command {
public:
    ResolveClaimsCommand(const shared_ptr<FoodPost>& post, const shared_ptr<PickupStrategy>& strategy,
                         const shared_ptr<PostBoard>& board);
    void execute() override;
    void undo() override;
    int winnerId() const;

private:
    shared_ptr<FoodPost> post_;
    shared_ptr<PickupStrategy> strategy_;
    shared_ptr<PostBoard> board_;
};

// Concrete Command: the winner cancels; undo gives the post back to that same winner.
class CancelClaimCommand : public Command {
public:
    CancelClaimCommand(const shared_ptr<FoodPost>& post, const shared_ptr<PostBoard>& board);
    void execute() override;
    void undo() override;

private:
    shared_ptr<FoodPost> post_;
    shared_ptr<PostBoard> board_;
    shared_ptr<Receiver> previousWinner_;
    vector<ClaimRequest> previousRequests_;
};
