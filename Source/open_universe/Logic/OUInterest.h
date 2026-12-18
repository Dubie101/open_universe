#pragma once

// STEP 3 — spatial interest + streaming LOD helpers.
// Classifies survey tiles by Chebyshev distance from a focus (explorer / craft)
// into Near / Mid / Far bands that map to sim-core period, priority, voxel
// target resolution, and budget-aware mesh mode labels.
// Unreal-free. Labeled streaming policy — not GIS tiling science and not a
// finished product.

#include "OUSimCore.h"

#include <string>
#include <vector>

namespace OUInterest
{

constexpr int NearRadiusTiles = 1;
constexpr int MidRadiusTiles = 2;
constexpr float NearResolutionScale = 1.f;
constexpr float MidResolutionScale = 2.f;
constexpr float FarResolutionScale = 4.f;

enum class Band
{
    Near = 0,
    Mid = 1,
    Far = 2
};

enum class MeshMode
{
    DualContouring = 0, // Near — higher-fidelity label
    SurfaceNets = 1,    // Mid — cheaper extraction label
    Deferred = 2        // Far — skip / background defer
};

const char* ToString(Band Value);
const char* ToString(MeshMode Value);

struct Focus
{
    int TileX = 0;
    int TileY = 0;
    bool bValid = false;
};

struct TilePlan
{
    int TileX = 0;
    int TileY = 0;
    Band InterestBand = Band::Far;
    int ChebyshevDistance = 0;
    OUSimCore::Priority PriorityBand = OUSimCore::Priority::Background;
    int PeriodSteps = 60;
    float ResolutionScale = FarResolutionScale;
    MeshMode Mesh = MeshMode::Deferred;
    bool bStream = false;
};

struct Snapshot
{
    Focus Primary;
    int GridDim = 3;
    int NearCount = 0;
    int MidCount = 0;
    int FarCount = 0;
    int StreamCandidates = 0;
    std::vector<TilePlan> Plans;
    std::string Summary;
};

Focus MakeFocus(int TileX, int TileY, bool bValid = true);

// Chebyshev distance on the survey grid.
int TileDistance(int Ax, int Ay, int Bx, int By);

Band ClassifyDistance(int ChebyshevDistance);
OUSimCore::Priority PriorityForBand(Band Value);
int PeriodStepsForBand(Band Value);
float ResolutionScaleForBand(Band Value);
MeshMode MeshModeForBand(Band Value);

TilePlan PlanTile(int TileX, int TileY, const Focus& FocusPoint);
Snapshot BuildSnapshot(const Focus& FocusPoint, int GridDim);

std::string FormatHudLine(const Snapshot& Snap);
std::string FormatStatusText(const Snapshot& Snap);
std::string ClaimLimit();

} // namespace OUInterest
