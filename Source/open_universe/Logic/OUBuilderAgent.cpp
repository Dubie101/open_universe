#include "OUBuilderAgent.h"

#include <sstream>

namespace OUBuilderAgent
{

const char* ToString(Step Value)
{
    switch (Value)
    {
    case Step::Idle:
        return "Idle";
    case Step::Assigned:
        return "Assigned";
    case Step::Traveling:
        return "Traveling";
    case Step::Assembling:
        return "Assembling";
    case Step::Proposing:
        return "Proposing";
    case Step::WaitingAuth:
        return "WaitingAuth";
    case Step::Complete:
        return "Complete";
    case Step::Blocked:
        return "Blocked";
    }
    return "Idle";
}

void Assign(Agent& OutAgent, const std::string& AgentId, const std::string& DisplayName, int TileX, int TileY, int Zoom)
{
    OutAgent.bActive = true;
    OutAgent.AgentId = AgentId.empty() ? DefaultAgentId() : AgentId;
    OutAgent.DisplayName = DisplayName.empty() ? DefaultDisplayName() : DisplayName;
    OutAgent.CurrentStep = Step::Assigned;
    OutAgent.TileX = TileX;
    OutAgent.TileY = TileY;
    OutAgent.Zoom = Zoom;
    OutAgent.LastBlockReason.clear();
    std::ostringstream Stream;
    Stream << OutAgent.DisplayName << " assigned to build at z" << Zoom << "/x" << TileX << "/y" << TileY
           << ". Travel, then assemble a Prototype draft for authorize-gated commit.";
    OutAgent.Status = Stream.str();
}

bool MarkArrived(Agent& OutAgent, std::string& OutLimit)
{
    if (!OutAgent.bActive)
    {
        OutLimit = "No active builder agent to mark arrived.";
        return false;
    }
    if (OutAgent.CurrentStep != Step::Assigned && OutAgent.CurrentStep != Step::Traveling)
    {
        OutLimit = "Builder agent is not traveling to a tile.";
        return false;
    }
    OutAgent.CurrentStep = Step::Assembling;
    OutAgent.Status = OutAgent.DisplayName + " arrived and is assembling a PartBuilder Prototype draft.";
    OutLimit = ClaimLimit();
    return true;
}

bool MarkAssembled(Agent& OutAgent, std::string& OutLimit)
{
    if (!OutAgent.bActive)
    {
        OutLimit = "No active builder agent to mark assembled.";
        return false;
    }
    if (OutAgent.CurrentStep != Step::Assembling && OutAgent.CurrentStep != Step::Assigned
        && OutAgent.CurrentStep != Step::Traveling)
    {
        OutLimit = "Builder agent is not ready to mark an assembled draft.";
        return false;
    }
    OutAgent.CurrentStep = Step::Proposing;
    OutAgent.Status = OutAgent.DisplayName + " assembled a ready Prototype draft and will propose commit.";
    OutLimit = ClaimLimit();
    return true;
}

bool MarkProposed(Agent& OutAgent, std::string& OutLimit)
{
    if (!OutAgent.bActive)
    {
        OutLimit = "No active builder agent to mark proposed.";
        return false;
    }
    if (OutAgent.CurrentStep != Step::Proposing
        && OutAgent.CurrentStep != Step::Assembling
        && OutAgent.CurrentStep != Step::Blocked)
    {
        OutLimit = "Builder agent is not ready to mark a proposed commit.";
        return false;
    }
    OutAgent.CurrentStep = Step::WaitingAuth;
    OutAgent.LastBlockReason.clear();
    OutAgent.Status = OutAgent.DisplayName
        + " queued CommitModularPart. Waiting for human authorization (E) or deny (X).";
    OutLimit = ClaimLimit();
    return true;
}

bool MarkWaitingAuth(Agent& OutAgent, std::string& OutLimit)
{
    return MarkProposed(OutAgent, OutLimit);
}

bool MarkComplete(Agent& OutAgent, std::string& OutLimit)
{
    if (!OutAgent.bActive)
    {
        OutLimit = "No active builder agent to mark complete.";
        return false;
    }
    OutAgent.CurrentStep = Step::Complete;
    OutAgent.Status = OutAgent.DisplayName
        + " finished an authorize-gated Prototype commit contribution. Not engineering validation.";
    OutLimit = ClaimLimit();
    return true;
}

bool MarkBlocked(Agent& OutAgent, const std::string& Reason)
{
    if (!OutAgent.bActive)
    {
        return false;
    }
    OutAgent.CurrentStep = Step::Blocked;
    OutAgent.LastBlockReason = Reason;
    OutAgent.Status = OutAgent.DisplayName + " blocked: " + Reason;
    return true;
}

void Clear(Agent& OutAgent)
{
    OutAgent = Agent{};
}

PanelFrame BuildPanel(const Agent& InAgent)
{
    PanelFrame Frame;
    Frame.CurrentStep = InAgent.bActive ? InAgent.CurrentStep : Step::Idle;
    Frame.Banner = "AI BUILDER";
    Frame.Limit = ClaimLimit();

    if (!InAgent.bActive)
    {
        Frame.Status = "Step: idle — no AI builder character is assigned.";
        Frame.Detail = "Press H to dispatch a builder pawn to the current tile, or use ou.SpawnBuilder.";
        Frame.Hints = "H dispatch   K panel";
        return Frame;
    }

    std::ostringstream Detail;
    Detail << "Agent: " << InAgent.DisplayName << " (" << InAgent.AgentId << ")\n";
    Detail << "Tile z" << InAgent.Zoom << "/x" << InAgent.TileX << "/y" << InAgent.TileY << "\n";
    Detail << InAgent.Status;
    if (!InAgent.LastBlockReason.empty())
    {
        Detail << "\nBlock: " << InAgent.LastBlockReason;
    }
    Frame.Detail = Detail.str();

    switch (InAgent.CurrentStep)
    {
    case Step::Idle:
        Frame.Status = "Step: idle.";
        Frame.Hints = "H dispatch   K close";
        break;
    case Step::Assigned:
        Frame.Status = "Step: assigned — builder will travel to the target tile.";
        Frame.Hints = "K panel   E/X only when a proposal waits";
        break;
    case Step::Traveling:
        Frame.Status = "Step: traveling — AI-controlled pawn moving to the build tile.";
        Frame.Hints = "K panel";
        break;
    case Step::Assembling:
        Frame.Status = "Step: assembling — using portable PartBuilder presets.";
        Frame.Hints = "K panel";
        break;
    case Step::Proposing:
        Frame.Status = "Step: proposing — queuing authorize-gated CommitModularPart.";
        Frame.Hints = "K panel";
        break;
    case Step::WaitingAuth:
        Frame.Status = "Step: waiting — human must authorize or deny the commit.";
        Frame.Hints = "E authorize   X deny   K panel";
        break;
    case Step::Complete:
        Frame.Status = "Step: complete — Prototype commit is on the session record.";
        Frame.Hints = "J journal   H re-dispatch   K close";
        break;
    case Step::Blocked:
        Frame.Status = "Step: blocked — see detail. Agent does not auto-authorize.";
        Frame.Hints = "H re-dispatch   K close";
        break;
    }
    return Frame;
}

std::string FormatPanelText(const PanelFrame& Frame)
{
    std::ostringstream Stream;
    Stream << Frame.Banner << "\n";
    Stream << "Mode: " << ToString(Frame.CurrentStep) << "\n";
    Stream << Frame.Status << "\n";
    Stream << Frame.Detail << "\n";
    Stream << "Keys: " << Frame.Hints << "\n";
    Stream << Frame.Limit << "\n";
    return Stream.str();
}

const char* DefaultAgentId()
{
    return "builder.field_tech";
}

const char* DefaultDisplayName()
{
    return "Field Tech";
}

const char* DefaultPartId()
{
    return "part.agent_mount";
}

const char* DefaultPartDisplayName()
{
    return "AI builder instrument mount";
}

std::string ClaimLimit()
{
    return "AI builder characters are a local rules FSM that assemble PartBuilder drafts and queue "
           "authorize-gated commits. They are not an LLM, not scientific authority, and never auto-authorize "
           "consequential acts. Construction is a survey-twin Prototype record + world marker, not a cooked "
           "asset pack and not engineering validation. A simulation is not a physical experiment.";
}

} // namespace OUBuilderAgent
