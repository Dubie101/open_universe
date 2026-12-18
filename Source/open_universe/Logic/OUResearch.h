#pragma once

// Portable research records for the survey loop.
// Hypotheses are interpretations linked to observation fingerprints — not unlocks or tech-tree nodes.
// Unreal-free so rules tests exercise the same records without the engine.

#include <string>
#include <vector>

namespace OUResearch
{

enum class HypothesisStatus
{
    Open,
    Challenged,
    ReplicationNoted,
    Withdrawn
};

const char* ToString(HypothesisStatus Status);

struct Hypothesis
{
    std::string Id;
    std::string Statement;
    std::string ObservationFingerprint;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    HypothesisStatus Status = HypothesisStatus::Open;
    std::vector<std::string> Challenges;
    std::vector<std::string> ReplicationNotes;
    bool bFiledDecided = false;
    bool bFiledAuthorized = false;
    bool bFiledExecuted = false;
    bool bReplicationDecided = false;
    bool bReplicationAuthorized = false;
    bool bReplicationExecuted = false;
};

// Builds an Open hypothesis from a measured tile. Statement is an interpretation claim.
Hypothesis MakeOpenHypothesis(
    const std::string& Id,
    const std::string& Statement,
    const std::string& ObservationFingerprint,
    int TileX,
    int TileY,
    int Zoom = 0);

bool ChallengeHypothesis(Hypothesis& Item, const std::string& Reason, std::string& OutLimit);
bool AddReplicationNote(Hypothesis& Item, const std::string& Note, std::string& OutLimit);
bool WithdrawHypothesis(Hypothesis& Item, const std::string& Reason, std::string& OutLimit);

std::string DescribeHypothesis(const Hypothesis& Item);
std::string ClaimLimit();

} // namespace OUResearch
