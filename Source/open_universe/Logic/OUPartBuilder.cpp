#include "OUPartBuilder.h"

#include <sstream>

namespace OUPartBuilder
{
namespace
{

const std::vector<MeshPreset>& BuiltInMeshes()
{
    static const std::vector<MeshPreset> Presets = {
        {"engine.basic_cylinder", "Basic cylinder (instrument body)"},
        {"engine.basic_cube", "Basic cube (housing)"},
        {"engine.basic_sphere", "Basic sphere (sensor head)"},
        {"engine.basic_cone", "Basic cone (antenna stub)"},
    };
    return Presets;
}

const std::vector<SocketPreset>& BuiltInSockets()
{
    static const std::vector<SocketPreset> Presets = {
        {"mount", "instrument", "Observation: primary mount socket for a future instrument attachment."},
        {"power", "utility", "Observation: utility socket reserved for a labeled power feed stub."},
        {"data", "signal", "Observation: signal socket reserved for a survey data link stub."},
        {"ground", "anchor", "Observation: ground/anchor socket for pad attachment."},
    };
    return Presets;
}

int WrapIndex(int Index, int Count)
{
    if (Count <= 0)
    {
        return 0;
    }
    int Wrapped = Index % Count;
    if (Wrapped < 0)
    {
        Wrapped += Count;
    }
    return Wrapped;
}

std::string DescribeDraft(const OUPartRegistry::PartDraft& Draft, int MeshPresetIndex)
{
    if (!Draft.bActive)
    {
        return "No active draft. Press N to begin a Prototype part at the current tile.";
    }
    std::ostringstream Stream;
    Stream << "Draft: " << Draft.DisplayName << " (" << Draft.PartId << ")\n";
    Stream << "Tile z" << Draft.Zoom << "/x" << Draft.TileX << "/y" << Draft.TileY << "\n";
    if (Draft.MeshLabel.empty())
    {
        Stream << "Mesh: (none — press M to apply a preset label)\n";
    }
    else
    {
        Stream << "Mesh: " << Draft.MeshLabel;
        const std::vector<MeshPreset>& Meshes = BuiltInMeshes();
        if (MeshPresetIndex >= 0 && MeshPresetIndex < static_cast<int>(Meshes.size())
            && Meshes[static_cast<size_t>(MeshPresetIndex)].Id == Draft.MeshLabel)
        {
            Stream << " — " << Meshes[static_cast<size_t>(MeshPresetIndex)].Label;
        }
        Stream << "\n";
    }
    Stream << "Sockets: " << Draft.Sockets.size();
    if (!Draft.Sockets.empty())
    {
        Stream << " [";
        for (size_t i = 0; i < Draft.Sockets.size(); ++i)
        {
            if (i > 0)
            {
                Stream << ", ";
            }
            Stream << Draft.Sockets[i].Name;
            if (!Draft.Sockets[i].CompatibleTag.empty())
            {
                Stream << ":" << Draft.Sockets[i].CompatibleTag;
            }
        }
        Stream << "]";
    }
    return Stream.str();
}

std::string DescribeValidation(const OUPartRegistry::ValidationReport& Report)
{
    std::ostringstream Stream;
    Stream << (Report.bReady ? "Validation: ready for authorize-gated Prototype commit." : "Validation: not ready.");
    for (const std::string& Error : Report.Errors)
    {
        Stream << "\nError: " << Error;
    }
    for (const std::string& Warning : Report.Warnings)
    {
        Stream << "\nWarn: " << Warning;
    }
    return Stream.str();
}

} // namespace

const char* ToString(Step Value)
{
    switch (Value)
    {
    case Step::Idle:
        return "Idle";
    case Step::Drafting:
        return "Drafting";
    case Step::Ready:
        return "Ready";
    case Step::PendingCommit:
        return "PendingCommit";
    case Step::Committed:
        return "Committed";
    }
    return "Idle";
}

const std::vector<MeshPreset>& MeshPresets()
{
    return BuiltInMeshes();
}

const std::vector<SocketPreset>& SocketPresets()
{
    return BuiltInSockets();
}

void BeginDraft(
    OUPartRegistry::Registry& Parts,
    const std::string& PartId,
    const std::string& DisplayName,
    int TileX,
    int TileY,
    int Zoom)
{
    Parts.Clear();
    Parts.BeginPart(PartId, DisplayName, TileX, TileY, Zoom);
    Parts.SetObservationNotes(
        "In-game PartBuilder draft. Mesh label is a placeholder geometry tag, not a cooked asset.");
    Parts.SetInterpretationNotes(
        "Draft readiness is not Established status and not engineering validation.");
}

int ApplyMeshPreset(OUPartRegistry::Registry& Parts, int Index)
{
    if (!Parts.Current().bActive)
    {
        return -1;
    }
    const std::vector<MeshPreset>& Presets = BuiltInMeshes();
    if (Presets.empty())
    {
        return -1;
    }
    const int Applied = WrapIndex(Index, static_cast<int>(Presets.size()));
    Parts.SetMeshLabel(Presets[static_cast<size_t>(Applied)].Id);
    return Applied;
}

int CycleMeshPreset(OUPartRegistry::Registry& Parts, int CurrentIndex)
{
    if (!Parts.Current().bActive)
    {
        return -1;
    }
    const int Next = CurrentIndex < 0 ? 0 : CurrentIndex + 1;
    return ApplyMeshPreset(Parts, Next);
}

int AddSocketPreset(OUPartRegistry::Registry& Parts, int NextIndex)
{
    if (!Parts.Current().bActive)
    {
        return -1;
    }
    const std::vector<SocketPreset>& Presets = BuiltInSockets();
    if (Presets.empty())
    {
        return -1;
    }
    const int Applied = WrapIndex(NextIndex, static_cast<int>(Presets.size()));
    const SocketPreset& Preset = Presets[static_cast<size_t>(Applied)];
    Parts.AddSocket(Preset.Name, Preset.CompatibleTag, Preset.Notes);
    return Applied;
}

void ClearDraft(OUPartRegistry::Registry& Parts)
{
    Parts.DenyCommit();
    Parts.Clear();
}

Step Classify(
    const OUPartRegistry::Registry& Parts,
    bool bCommitDecided,
    bool bHasPendingCommitProposal)
{
    if (bCommitDecided || !Parts.AllCommitted().empty())
    {
        return Step::Committed;
    }
    if (bHasPendingCommitProposal)
    {
        return Step::PendingCommit;
    }
    if (!Parts.Current().bActive)
    {
        return Step::Idle;
    }
    if (Parts.Validate().bReady)
    {
        return Step::Ready;
    }
    return Step::Drafting;
}

PanelFrame BuildPanel(
    const OUPartRegistry::Registry& Parts,
    int MeshPresetIndex,
    int NextSocketPresetIndex,
    bool bCommitDecided,
    bool bHasPendingCommitProposal)
{
    PanelFrame Frame;
    Frame.CurrentStep = Classify(Parts, bCommitDecided, bHasPendingCommitProposal);
    Frame.Banner = "PART BUILDER";
    Frame.Limit = ClaimLimit();

    switch (Frame.CurrentStep)
    {
    case Step::Idle:
        Frame.Status = "Step: idle — assemble a Prototype part draft in-session.";
        Frame.Hints = "N begin draft   B close";
        break;
    case Step::Drafting:
        Frame.Status = "Step: drafting — set a mesh label and optional sockets.";
        Frame.Hints = "M mesh   O socket   U clear   B close";
        break;
    case Step::Ready:
        Frame.Status = "Step: ready — propose an authorize-gated Prototype commit.";
        Frame.Hints = "G propose commit   M mesh   O socket   U clear   B close";
        break;
    case Step::PendingCommit:
        Frame.Status = "Step: commit proposal waiting — E authorize or X deny.";
        Frame.Hints = "E authorize   X deny   B close";
        break;
    case Step::Committed:
        Frame.Status = "Step: committed — Prototype part is on the session record.";
        Frame.Hints = "J journal   B close";
        break;
    }

    Frame.Draft = DescribeDraft(Parts.Current(), MeshPresetIndex);
    if (Parts.Current().bActive)
    {
        Frame.Validation = DescribeValidation(Parts.Validate());
        const std::vector<SocketPreset>& Sockets = BuiltInSockets();
        if (!Sockets.empty())
        {
            const int Preview = WrapIndex(NextSocketPresetIndex, static_cast<int>(Sockets.size()));
            Frame.Draft += "\nNext socket preset: " + Sockets[static_cast<size_t>(Preview)].Name
                + " (" + Sockets[static_cast<size_t>(Preview)].CompatibleTag + ")";
        }
    }
    else if (Frame.CurrentStep == Step::Committed && !Parts.AllCommitted().empty())
    {
        const OUPartRegistry::CommittedPart& Part = Parts.AllCommitted().front();
        std::ostringstream Stream;
        Stream << "Committed: " << Part.Definition.DisplayName << " (" << Part.Definition.PartId << ")\n";
        Stream << "Lifecycle: "
               << (Part.Lifecycle.Status == OULifecycle::EstablishmentStatus::Established ? "Established" : "Prototype");
        Frame.Draft = Stream.str();
        Frame.Validation = "Validation: commit already on record.";
    }
    else
    {
        Frame.Validation = "Validation: no draft.";
    }
    return Frame;
}

std::string FormatPanelText(const PanelFrame& Frame)
{
    std::ostringstream Stream;
    Stream << Frame.Banner << "\n";
    Stream << "Mode: " << ToString(Frame.CurrentStep) << "\n";
    Stream << Frame.Status << "\n";
    Stream << Frame.Draft << "\n";
    Stream << Frame.Validation << "\n";
    Stream << "Keys: " << Frame.Hints << "\n";
    Stream << Frame.Limit << "\n";
    return Stream.str();
}

std::string ClaimLimit()
{
    return "PartBuilder assembles a survey-twin Prototype draft and queues an authorize-gated commit. "
           "It is not a cooked asset pack, not CAD import, and not engineering validation. "
           "A simulation is not a physical experiment.";
}

} // namespace OUPartBuilder
