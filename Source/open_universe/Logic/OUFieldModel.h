#pragma once

// STEP 5 — higher-fidelity labeled field models (inspectable parameters).
// Bundles sampling / atmosphere / soft-ground knobs and multi-pass aerial survey
// modes keyed to sim time + craft band. Procedural fixtures only unless real
// ingest lands. Unreal-free. Not weather science, not soil science, not a
// physical experiment, and not a finished product.

#include "OUFlight.h"
#include "OUSampling.h"

#include <string>
#include <vector>

namespace OUFieldModel
{

enum class AerialSurveyMode
{
    None = 0,           // Ground / docked — no aerial pass
    ReconSkim = 1,      // Surface→Ascent: coarse first pass
    DetailGrid = 2,     // Transit: denser multi-pass grid
    OrbitStack = 3      // SurveyOrbit: stacked orbit passes
};

const char* ToString(AerialSurveyMode Value);

struct SoftGroundParams
{
    float SettleMeters = OUSampling::SoftGroundSettleMeters;
    float MoistureLabel = 0.55f;   // 0..1 fixture label
    float ComplianceLabel = 0.40f; // 0..1 fixture label
    bool bContaminantCandidate = false;
};

struct AtmosphereParams
{
    float ScaleHeightMeters = OUFlight::AtmosphereScaleHeightMeters;
    float MinDensityRatio = OUFlight::MinAtmosphereDensityRatio;
    float MinThrustEffectiveness = OUFlight::MinThrustEffectiveness;
    float DensityRatio = 1.f;
    float ThrustEffectiveness = 1.f;
};

struct SamplingParams
{
    float GroundNoiseFloorMeters = OUSampling::GroundNoiseFloorMeters;
    float AerialNoiseFloorMeters = OUSampling::AerialNoiseFloorMeters;
    float AerialAltitudeNoisePer100m = OUSampling::AerialAltitudeNoisePer100m;
    float GustyAerialNoiseExtraMeters = OUSampling::GustyAerialNoiseExtraMeters;
    float OvercastConfidencePenalty = OUSampling::OvercastConfidencePenalty;
    float GustyConfidencePenalty = OUSampling::GustyConfidencePenalty;
    float DetailLayerConfidenceBonus = OUSampling::DetailLayerConfidenceBonus;
    float MultiPassSqrtCap = OUSampling::MultiPassSqrtCap;
};

struct Snapshot
{
    SamplingParams Sampling;
    AtmosphereParams Atmosphere;
    SoftGroundParams SoftGround;
    AerialSurveyMode SurveyMode = AerialSurveyMode::None;
    int EffectivePassBonus = 0;
    float SimTimeSeconds = 0.f;
    OUFlight::Band CraftBand = OUFlight::Band::Surface;
    bool bPiloting = false;
    int TileX = 0;
    int TileY = 0;
    std::string Summary;
};

// Default inspectable knobs (matches OUSampling / OUFlight constants).
SamplingParams DefaultSamplingParams();
AtmosphereParams MakeAtmosphereParams(float AltitudeMeters);
SoftGroundParams MakeSoftGroundParams(int TileX, int TileY);

AerialSurveyMode ClassifyAerialSurveyMode(bool bPiloting, OUFlight::Band CraftBand, float SimTimeSeconds);
// Extra prior-pass credit from aerial survey mode (multi-pass stack).
int PassBonusForMode(AerialSurveyMode Mode, float SimTimeSeconds);

Snapshot BuildSnapshot(
    int TileX,
    int TileY,
    bool bPiloting,
    float AltitudeMeters,
    OUFlight::Band CraftBand,
    float SimTimeSeconds);

// Apply STEP 5 pass bonus into a sampling context before Evaluate.
void EnrichSamplingContext(OUSampling::Context& Ctx, const Snapshot& Field);

std::string FormatHudLine(const Snapshot& Value);
std::string FormatStatusText(const Snapshot& Value);
std::string FormatParamsTable(const Snapshot& Value);
std::string ClaimLimit();

// Portable harness fixtures for check_game_build / tests.
struct Fixture
{
    const char* Id = "";
    int TileX = 0;
    int TileY = 0;
    bool bPiloting = false;
    float AltitudeMeters = 0.f;
    OUFlight::Band CraftBand = OUFlight::Band::Surface;
    float SimTimeSeconds = 0.f;
};

std::vector<Fixture> DefaultFixtures();

} // namespace OUFieldModel
