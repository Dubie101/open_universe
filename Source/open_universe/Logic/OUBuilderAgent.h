#pragma once

// Portable AI builder-agent FSM helpers for survey-twin construction contribution.
// Agents assemble PartBuilder drafts and queue authorize-gated commits.
// Unreal-free for rules tests. Local rules FSM only — not an LLM, not authority.

#include <string>

namespace OUBuilderAgent
{

enum class Step
{
    Idle,
    Assigned,
    Traveling,
    Assembling,
    Proposing,
    WaitingAuth,
    Complete,
    Blocked
};

const char* ToString(Step Value);

struct Agent
{
    bool bActive = false;
    std::string AgentId;
    std::string DisplayName;
    Step CurrentStep = Step::Idle;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    std::string Status;
    std::string LastBlockReason;
};

struct PanelFrame
{
    Step CurrentStep = Step::Idle;
    std::string Banner;
    std::string Status;
    std::string Detail;
    std::string Hints;
    std::string Limit;
};

// Reset and assign a build job at a surveyed tile.
void Assign(Agent& OutAgent, const std::string& AgentId, const std::string& DisplayName, int TileX, int TileY, int Zoom = 0);

// Mark that the character reached the target tile (GameMode or portable tests).
bool MarkArrived(Agent& OutAgent, std::string& OutLimit);

// Advance assemble / propose bookkeeping once the draft is ready or a proposal waits.
bool MarkAssembled(Agent& OutAgent, std::string& OutLimit);
bool MarkProposed(Agent& OutAgent, std::string& OutLimit);
bool MarkWaitingAuth(Agent& OutAgent, std::string& OutLimit);
bool MarkComplete(Agent& OutAgent, std::string& OutLimit);
bool MarkBlocked(Agent& OutAgent, const std::string& Reason);

void Clear(Agent& OutAgent);

PanelFrame BuildPanel(const Agent& InAgent);
std::string FormatPanelText(const PanelFrame& Frame);

// Default agent identity for the first playable builder pawn.
const char* DefaultAgentId();
const char* DefaultDisplayName();
const char* DefaultPartId();
const char* DefaultPartDisplayName();

std::string ClaimLimit();

} // namespace OUBuilderAgent
