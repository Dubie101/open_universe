#include "OUWorldTwin.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace OUWorldTwin
{
namespace
{

std::string FormatFixed(double Value, int Precision)
{
    std::ostringstream Stream;
    Stream << std::fixed << std::setprecision(Precision) << Value;
    return Stream.str();
}

bool Finite(float Value)
{
    return std::isfinite(Value);
}

float Clamp01(float Value)
{
    if (Value < 0.f)
    {
        return 0.f;
    }
    if (Value > 1.f)
    {
        return 1.f;
    }
    return Value;
}

} // namespace

const char* ToString(ClaimKind Kind)
{
    switch (Kind)
    {
    case ClaimKind::Observed:
        return "Observed";
    case ClaimKind::Simulated:
        return "Simulated";
    case ClaimKind::Limit:
        return "Limit";
    }
    return "Limit";
}

Heightfield MakeHeightfield(
    int TileX,
    int TileY,
    int Resolution,
    float OriginXMeters,
    float OriginYMeters,
    float SizeXMeters,
    float SizeYMeters,
    float DisplayLiftMeters,
    const std::vector<float>& HeightsMeters)
{
    Heightfield Field;
    Field.TileX = TileX;
    Field.TileY = TileY;
    Field.Resolution = std::max(0, Resolution);
    Field.OriginXMeters = OriginXMeters;
    Field.OriginYMeters = OriginYMeters;
    Field.SizeXMeters = std::max(0.001f, SizeXMeters);
    Field.SizeYMeters = std::max(0.001f, SizeYMeters);
    Field.DisplayLiftMeters = DisplayLiftMeters;
    Field.HeightsMeters = HeightsMeters;
    for (const float Height : Field.HeightsMeters)
    {
        if (Finite(Height))
        {
            Field.bHasObservedSamples = true;
            break;
        }
    }
    return Field;
}

bool SampleHeightMeters(const Heightfield& Field, float XMeters, float YMeters, float& OutHeightMeters, float& OutSlopeDegrees)
{
    OutHeightMeters = 0.f;
    OutSlopeDegrees = 0.f;
    if (!Field.bHasObservedSamples || Field.Resolution < 2)
    {
        return false;
    }
    const int Expected = Field.Resolution * Field.Resolution;
    if (static_cast<int>(Field.HeightsMeters.size()) < Expected)
    {
        return false;
    }
    if (XMeters < Field.OriginXMeters || YMeters < Field.OriginYMeters
        || XMeters > Field.OriginXMeters + Field.SizeXMeters
        || YMeters > Field.OriginYMeters + Field.SizeYMeters)
    {
        return false;
    }

    const float U = Clamp01((XMeters - Field.OriginXMeters) / Field.SizeXMeters);
    const float V = Clamp01((YMeters - Field.OriginYMeters) / Field.SizeYMeters);
    const float GridX = U * static_cast<float>(Field.Resolution - 1);
    const float GridY = V * static_cast<float>(Field.Resolution - 1);
    const int X0 = static_cast<int>(std::floor(GridX));
    const int Y0 = static_cast<int>(std::floor(GridY));
    const int X1 = std::min(Field.Resolution - 1, X0 + 1);
    const int Y1 = std::min(Field.Resolution - 1, Y0 + 1);
    const float TX = GridX - static_cast<float>(X0);
    const float TY = GridY - static_cast<float>(Y0);

    const auto At = [&Field](int X, int Y) -> float {
        return Field.HeightsMeters[static_cast<std::size_t>(Y * Field.Resolution + X)];
    };

    const float H00 = At(X0, Y0);
    const float H10 = At(X1, Y0);
    const float H01 = At(X0, Y1);
    const float H11 = At(X1, Y1);
    if (!Finite(H00) || !Finite(H10) || !Finite(H01) || !Finite(H11))
    {
        return false;
    }

    const float H0 = H00 + (H10 - H00) * TX;
    const float H1 = H01 + (H11 - H01) * TX;
    OutHeightMeters = H0 + (H1 - H0) * TY;

    const float CellX = Field.SizeXMeters / static_cast<float>(Field.Resolution - 1);
    const float CellY = Field.SizeYMeters / static_cast<float>(Field.Resolution - 1);
    const float DX = (H10 - H00) / std::max(0.001f, CellX);
    const float DY = (H01 - H00) / std::max(0.001f, CellY);
    OutSlopeDegrees = static_cast<float>(std::atan(std::sqrt(DX * DX + DY * DY)) * (180.0 / 3.14159265358979323846));
    return true;
}

ContactPrediction PredictContact(
    const Heightfield& Field,
    float XMeters,
    float YMeters,
    float ProbeRadiusMeters,
    float SoftGroundSettleMeters,
    float SoilFeSettleMeters)
{
    ContactPrediction Result;
    Result.QueryXMeters = XMeters;
    Result.QueryYMeters = YMeters;
    float Height = 0.f;
    float Slope = 0.f;
    if (!SampleHeightMeters(Field, XMeters, YMeters, Height, Slope))
    {
        Result.LimitText = "No observed height samples cover this query. The twin cannot invent a contact height.";
        return Result;
    }

    Result.bValid = true;
    Result.ObservedSurfaceMeters = Height;
    Result.SlopeDegrees = Slope;
    Result.SoftGroundSettleMeters = std::max(0.f, SoftGroundSettleMeters);
    Result.SoilFeSettleMeters = std::max(0.f, SoilFeSettleMeters);
    // Simulated contact places the probe center above the lifted mesh by the probe radius.
    // Soft-ground settle stays a sampling label. FE soil settlement is the mechanical sink.
    Result.SimulatedContactZMeters = Height + Field.DisplayLiftMeters + std::max(0.f, ProbeRadiusMeters)
        - Result.SoftGroundSettleMeters - Result.SoilFeSettleMeters;
    Result.SimulatedContactZCm = Result.SimulatedContactZMeters * 100.f;

    Result.ObservationText = "Observed surface height at query is " + FormatFixed(Height, 2)
        + " m (sample frame). Local slope estimate " + FormatFixed(Slope, 1) + " deg from neighboring samples.";
    Result.SimulationText = "Simulated Chaos contact Z for a " + FormatFixed(ProbeRadiusMeters, 2)
        + " m radius probe is " + FormatFixed(Result.SimulatedContactZMeters, 2)
        + " m after display lift " + FormatFixed(Field.DisplayLiftMeters, 2)
        + " m";
    if (Result.SoftGroundSettleMeters > 0.f)
    {
        Result.SimulationText += " and soft-ground settle " + FormatFixed(Result.SoftGroundSettleMeters, 2) + " m";
    }
    if (Result.SoilFeSettleMeters > 0.f)
    {
        Result.SimulationText += " and FE soil settle " + FormatFixed(Result.SoilFeSettleMeters, 5) + " m";
    }
    Result.SimulationText += ". Standard gravity " + FormatFixed(SimulatedGravityMetersPerSecond2, 5)
        + " m/s^2. This is Unreal Chaos simulation physics, not a physical experiment.";
    Result.LimitText = "Twin contact is a prediction from the surveyed heightfield mesh. Soft-ground settle is a sampling label. FE soil settle is a 3-D hex8 continuum patch with inspectable fixture moduli and a 1-D column fallback, not laboratory soil cores. It is not an independently validated sensor product.";
    return Result;
}

TwinStatus Summarize(const std::vector<Heightfield>& Fields, float DisplayLiftMeters)
{
    TwinStatus Status;
    Status.DisplayLiftMeters = DisplayLiftMeters;
    Status.GravityMetersPerSecond2 = SimulatedGravityMetersPerSecond2;
    Status.TileCount = static_cast<int>(Fields.size());
    bool bHave = false;
    for (const Heightfield& Field : Fields)
    {
        for (const float Height : Field.HeightsMeters)
        {
            if (!Finite(Height))
            {
                continue;
            }
            ++Status.SampleCount;
            if (!bHave || Height < Status.MinObservedMeters)
            {
                Status.MinObservedMeters = Height;
            }
            if (!bHave || Height > Status.MaxObservedMeters)
            {
                Status.MaxObservedMeters = Height;
            }
            bHave = true;
        }
    }
    Status.bBuilt = bHave;
    if (!Status.bBuilt)
    {
        Status.Summary = "World twin has no observed height samples yet.";
        Status.LimitText = "Without samples the twin cannot claim a physics surface.";
        return Status;
    }
    Status.Summary = "World twin holds " + std::to_string(Status.SampleCount) + " observed height samples across "
        + std::to_string(Status.TileCount) + " tiles. Observed range "
        + FormatFixed(Status.MinObservedMeters, 2) + " to " + FormatFixed(Status.MaxObservedMeters, 2)
        + " m. Display lift " + FormatFixed(DisplayLiftMeters, 2) + " m aligns the walkable mesh.";
    Status.LimitText = "Chaos collision and gravity here are a simulated twin, not a physical experiment. Claims stay proportional to the surveyed heightfield extract.";
    return Status;
}

std::string FormatClaim(ClaimKind Kind, const std::string& Text)
{
    return std::string(ToString(Kind)) + ": " + Text;
}

} // namespace OUWorldTwin
