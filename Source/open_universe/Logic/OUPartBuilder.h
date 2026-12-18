#pragma once

// Portable in-game PartBuilder assemble loop helpers.
// Presets + panel text sit on top of OUPartRegistry. Commit still requires
// an authorize-gated OULogic CommitModularPart proposal. Unreal-free for tests.
// This is draft assembly UX, not cooked asset creation and not engineering validation.

#include "OUPartRegistry.h"

#include <string>
#include <vector>

namespace OUPartBuilder
{

struct MeshPreset
{
    std::string Id;
    std::string Label;
};

struct SocketPreset
{
    std::string Name;
    std::string CompatibleTag;
    std::string Notes;
};

enum class Step
{
    Idle,
    Drafting,
    Ready,
    PendingCommit,
    Committed
};

const char* ToString(Step Value);

const std::vector<MeshPreset>& MeshPresets();
const std::vector<SocketPreset>& SocketPresets();

// Open a player draft at a tile. Replaces any prior unfinished draft.
void BeginDraft(
    OUPartRegistry::Registry& Parts,
    const std::string& PartId,
    const std::string& DisplayName,
    int TileX,
    int TileY,
    int Zoom = 0);

// Apply mesh preset by index (wraps). Returns the applied index, or -1 if no draft.
int ApplyMeshPreset(OUPartRegistry::Registry& Parts, int Index);

// Cycle to the next mesh preset. Returns the new index, or -1 if no draft.
int CycleMeshPreset(OUPartRegistry::Registry& Parts, int CurrentIndex);

// Append the next socket preset (wraps). Returns the index that was added, or -1 if no draft.
int AddSocketPreset(OUPartRegistry::Registry& Parts, int NextIndex);

void ClearDraft(OUPartRegistry::Registry& Parts);

Step Classify(
    const OUPartRegistry::Registry& Parts,
    bool bCommitDecided,
    bool bHasPendingCommitProposal);

struct PanelFrame
{
    Step CurrentStep = Step::Idle;
    std::string Banner;
    std::string Status;
    std::string Draft;
    std::string Validation;
    std::string Hints;
    std::string Limit;
};

PanelFrame BuildPanel(
    const OUPartRegistry::Registry& Parts,
    int MeshPresetIndex,
    int NextSocketPresetIndex,
    bool bCommitDecided,
    bool bHasPendingCommitProposal);

std::string FormatPanelText(const PanelFrame& Frame);

std::string ClaimLimit();

} // namespace OUPartBuilder
