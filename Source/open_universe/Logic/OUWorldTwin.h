#pragma once

// Portable world-twin helpers for the survey field.
// Observed surface samples stay separate from simulated contact predictions.
// This header is Unreal-free so the same twin math can be tested without the engine.

#include <cstdint>
#include <string>
#include <vector>

namespace OUWorldTwin
{

// Claim labels stay explicit: a twin prediction is not a field measurement.
enum class ClaimKind
{
    Observed,
    Simulated,
    Limit
};

const char* ToString(ClaimKind Kind);

// Standard gravity used by the twin and Chaos. Simulation parameter, not a measured local g.
constexpr float SimulatedGravityMetersPerSecond2 = 9.80665f;
constexpr float SimulatedGravityCmPerSecond2 = 980.665f;

struct HeightSample
{
    float XMeters = 0.f;
    float YMeters = 0.f;
    float HeightMeters = 0.f;
    bool bFinite = false;
};

struct Heightfield
{
    int TileX = 0;
    int TileY = 0;
    int Resolution = 0;
    float OriginXMeters = 0.f;
    float OriginYMeters = 0.f;
    float SizeXMeters = 1.f;
    float SizeYMeters = 1.f;
    // Display lift applied to the visible mesh so the lowest sample sits near ground.
    // Spoken/observed heights remain in sample meters; twin contact predictions use lifted Z for physics alignment.
    float DisplayLiftMeters = 0.f;
    std::vector<float> HeightsMeters;
    bool bHasObservedSamples = false;
};

struct ContactPrediction
{
    bool bValid = false;
    float QueryXMeters = 0.f;
    float QueryYMeters = 0.f;
    float ObservedSurfaceMeters = 0.f;
    float SimulatedContactZMeters = 0.f;
    float SimulatedContactZCm = 0.f;
    float SlopeDegrees = 0.f;
    float SoftGroundSettleMeters = 0.f;
    float SoilFeSettleMeters = 0.f;
    std::string ObservationText;
    std::string SimulationText;
    std::string LimitText;
};

struct TwinStatus
{
    bool bBuilt = false;
    int TileCount = 0;
    int SampleCount = 0;
    float MinObservedMeters = 0.f;
    float MaxObservedMeters = 0.f;
    float DisplayLiftMeters = 0.f;
    float GravityMetersPerSecond2 = SimulatedGravityMetersPerSecond2;
    std::string Summary;
    std::string LimitText;
};

Heightfield MakeHeightfield(
    int TileX,
    int TileY,
    int Resolution,
    float OriginXMeters,
    float OriginYMeters,
    float SizeXMeters,
    float SizeYMeters,
    float DisplayLiftMeters,
    const std::vector<float>& HeightsMeters);

bool SampleHeightMeters(const Heightfield& Field, float XMeters, float YMeters, float& OutHeightMeters, float& OutSlopeDegrees);
// SoftGroundSettleMeters lowers simulated contact Z for labeled soft/basin ground (sampling label).
// SoilFeSettleMeters is the 3-D continuum FE settlement under the probe load,
// with the 1-D column as the inspectable fallback.
ContactPrediction PredictContact(
    const Heightfield& Field,
    float XMeters,
    float YMeters,
    float ProbeRadiusMeters = 0.2f,
    float SoftGroundSettleMeters = 0.f,
    float SoilFeSettleMeters = 0.f);
TwinStatus Summarize(const std::vector<Heightfield>& Fields, float DisplayLiftMeters);
std::string FormatClaim(ClaimKind Kind, const std::string& Text);

} // namespace OUWorldTwin
