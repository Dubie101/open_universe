#include "OUInterest.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace OUInterest
{

const char* ToString(Band Value)
{
    switch (Value)
    {
    case Band::Near:
        return "Near";
    case Band::Mid:
        return "Mid";
    case Band::Far:
        return "Far";
    }
    return "Far";
}

const char* ToString(MeshMode Value)
{
    switch (Value)
    {
    case MeshMode::DualContouring:
        return "DualContouring";
    case MeshMode::SurfaceNets:
        return "SurfaceNets";
    case MeshMode::Deferred:
        return "Deferred";
    }
    return "Deferred";
}

Focus MakeFocus(int TileX, int TileY, bool bValid)
{
    Focus Out;
    Out.TileX = TileX;
    Out.TileY = TileY;
    Out.bValid = bValid;
    return Out;
}

int TileDistance(int Ax, int Ay, int Bx, int By)
{
    return std::max(std::abs(Ax - Bx), std::abs(Ay - By));
}

Band ClassifyDistance(int ChebyshevDistance)
{
    if (ChebyshevDistance <= NearRadiusTiles)
    {
        return Band::Near;
    }
    if (ChebyshevDistance <= MidRadiusTiles)
    {
        return Band::Mid;
    }
    return Band::Far;
}

OUSimCore::Priority PriorityForBand(Band Value)
{
    switch (Value)
    {
    case Band::Near:
        return OUSimCore::Priority::High;
    case Band::Mid:
        return OUSimCore::Priority::Normal;
    case Band::Far:
        return OUSimCore::Priority::Background;
    }
    return OUSimCore::Priority::Background;
}

int PeriodStepsForBand(Band Value)
{
    switch (Value)
    {
    case Band::Near:
        return 15; // ~4 Hz at 60 Hz fixed
    case Band::Mid:
        return 30; // ~2 Hz
    case Band::Far:
        return 120; // 0.5 Hz
    }
    return 120;
}

float ResolutionScaleForBand(Band Value)
{
    switch (Value)
    {
    case Band::Near:
        return NearResolutionScale;
    case Band::Mid:
        return MidResolutionScale;
    case Band::Far:
        return FarResolutionScale;
    }
    return FarResolutionScale;
}

MeshMode MeshModeForBand(Band Value)
{
    switch (Value)
    {
    case Band::Near:
        return MeshMode::DualContouring;
    case Band::Mid:
        return MeshMode::SurfaceNets;
    case Band::Far:
        return MeshMode::Deferred;
    }
    return MeshMode::Deferred;
}

TilePlan PlanTile(int TileX, int TileY, const Focus& FocusPoint)
{
    TilePlan Plan;
    Plan.TileX = TileX;
    Plan.TileY = TileY;
    if (!FocusPoint.bValid)
    {
        Plan.InterestBand = Band::Far;
        Plan.ChebyshevDistance = 999;
        Plan.PriorityBand = PriorityForBand(Band::Far);
        Plan.PeriodSteps = PeriodStepsForBand(Band::Far);
        Plan.ResolutionScale = ResolutionScaleForBand(Band::Far);
        Plan.Mesh = MeshModeForBand(Band::Far);
        Plan.bStream = false;
        return Plan;
    }
    Plan.ChebyshevDistance = TileDistance(TileX, TileY, FocusPoint.TileX, FocusPoint.TileY);
    Plan.InterestBand = ClassifyDistance(Plan.ChebyshevDistance);
    Plan.PriorityBand = PriorityForBand(Plan.InterestBand);
    Plan.PeriodSteps = PeriodStepsForBand(Plan.InterestBand);
    Plan.ResolutionScale = ResolutionScaleForBand(Plan.InterestBand);
    Plan.Mesh = MeshModeForBand(Plan.InterestBand);
    Plan.bStream = Plan.InterestBand != Band::Far;
    return Plan;
}

Snapshot BuildSnapshot(const Focus& FocusPoint, int GridDim)
{
    Snapshot Snap;
    Snap.Primary = FocusPoint;
    Snap.GridDim = GridDim < 1 ? 1 : GridDim;
    Snap.Plans.reserve(static_cast<std::size_t>(Snap.GridDim * Snap.GridDim));
    for (int Y = 0; Y < Snap.GridDim; ++Y)
    {
        for (int X = 0; X < Snap.GridDim; ++X)
        {
            const TilePlan Plan = PlanTile(X, Y, FocusPoint);
            switch (Plan.InterestBand)
            {
            case Band::Near:
                ++Snap.NearCount;
                break;
            case Band::Mid:
                ++Snap.MidCount;
                break;
            case Band::Far:
                ++Snap.FarCount;
                break;
            }
            if (Plan.bStream)
            {
                ++Snap.StreamCandidates;
            }
            Snap.Plans.push_back(Plan);
        }
    }
    std::ostringstream Oss;
    Oss << "Interest focus "
        << (FocusPoint.bValid ? (std::to_string(FocusPoint.TileX) + "," + std::to_string(FocusPoint.TileY)) : std::string("none"))
        << " near=" << Snap.NearCount
        << " mid=" << Snap.MidCount
        << " far=" << Snap.FarCount
        << " stream=" << Snap.StreamCandidates;
    Snap.Summary = Oss.str();
    return Snap;
}

std::string FormatHudLine(const Snapshot& Snap)
{
    std::ostringstream Oss;
    Oss << "LOD N" << Snap.NearCount << "/M" << Snap.MidCount << "/F" << Snap.FarCount
        << " stream=" << Snap.StreamCandidates;
    if (Snap.Primary.bValid)
    {
        Oss << " focus=" << Snap.Primary.TileX << "," << Snap.Primary.TileY;
    }
    return Oss.str();
}

std::string FormatStatusText(const Snapshot& Snap)
{
    std::ostringstream Oss;
    Oss << "SPATIAL INTEREST (STEP 3)\n"
        << "  " << Snap.Summary << "\n"
        << "  Near→DualContouring High; Mid→SurfaceNets Normal; Far→Deferred Background.\n"
        << "  " << ClaimLimit() << "\n";
    int Listed = 0;
    for (const TilePlan& Plan : Snap.Plans)
    {
        if (Plan.InterestBand == Band::Far && Listed >= 6)
        {
            continue;
        }
        Oss << "    tile " << Plan.TileX << "," << Plan.TileY
            << " " << ToString(Plan.InterestBand)
            << " d=" << Plan.ChebyshevDistance
            << " res×" << Plan.ResolutionScale
            << " mesh=" << ToString(Plan.Mesh)
            << (Plan.bStream ? " stream" : "")
            << "\n";
        ++Listed;
        if (Listed >= 12)
        {
            break;
        }
    }
    return Oss.str();
}

std::string ClaimLimit()
{
    return "Interest LOD claims: tile distance bands drive stream/mesh cadence labels. "
           "not GIS tiling science, not a finished product, not a physical experiment.";
}

} // namespace OUInterest
