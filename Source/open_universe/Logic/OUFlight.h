#pragma once

// Portable survey-craft flight state for a thin spaceflight slice.
// Modes are altitude-band labels for field-survey transit (ascent / transit /
// survey-orbit skim), not orbital mechanics. Propellant is a playable budget,
// not chemistry. Unreal-free so tools/test_survey_session.cpp exercises the same
// rules. This is not a space sim and not a physical experiment.

#include "OUPhysics.h"

#include <string>

namespace OUFlight
{

constexpr float DefaultMaxPropellant = 100.f;
constexpr float SurfaceBandMeters = 50.f;
constexpr float AscentBandMeters = 400.f;
constexpr float TransitBandMeters = 1200.f;
constexpr float ThrustBurnPerSecond = 8.f;
constexpr float BoostBurnMultiplier = 2.2f;
constexpr float CoastRegenPerSecond = 4.f;
constexpr float DockRegenPerSecond = 12.f;
constexpr float MinThrustForBurn = 0.05f;
constexpr float BoardRangeCm = 700.f;
constexpr float DisembarkMaxAltitudeMeters = 80.f;
// Field-model table still exposes a scale-height label; density itself comes from ISA.
constexpr float AtmosphereScaleHeightMeters = 8500.f;
constexpr float MinAtmosphereDensityRatio = 0.05f;
constexpr float MinThrustEffectiveness = 0.05f;

enum class Mode
{
    Docked,
    Ascent,
    Transit,
    SurveyOrbit,
    Descent
};

enum class Band
{
    Surface,
    Ascent,
    Transit,
    SurveyOrbit
};

const char* ToString(Mode Value);
const char* ToString(Band Value);

struct CraftState
{
    Mode CurrentMode = Mode::Docked;
    Band AltitudeBand = Band::Surface;
    float MaxPropellant = DefaultMaxPropellant;
    float Propellant = DefaultMaxPropellant;
    float AltitudeMeters = 0.f;
    float ThrustInput = 0.f;
    float AtmosphereDensityRatio = 1.f;
    float ThrustEffectiveness = 1.f;
    bool bBoosting = false;
    bool bPiloting = false;
    int BoardCount = 0;
    int OrbitPassCount = 0;
    std::string LastEvent;
};

CraftState MakeDefault();

Band ClassifyBand(float AltitudeMeters);
Mode DeriveMode(bool bPiloting, Band AltitudeBand, float VerticalVelocityMetersPerSecond);

// ISA density ratio vs sea-level pad. Labeled atmosphere, not a certified ISA product.
float AtmosphereDensityRatio(float AltitudeMeters);
// Rotor thrust tracks air density. Rockets are not modeled here.
float ThrustEffectivenessFromDensity(float DensityRatio);

// Apply one simulation tick. ThrustInput in [0,1]; VerticalVelocity for ascent/descent labeling.
// Returns true when mode/band/propellant changed enough to warrant a short HUD note.
bool TickFlight(
    CraftState& State,
    float DeltaSeconds,
    float AltitudeMeters,
    float ThrustInput,
    bool bBoosting,
    float VerticalVelocityMetersPerSecond,
    std::string& OutMessage);

// Board the survey craft from the field. Returns false if already piloting.
bool Board(CraftState& State, std::string& OutMessage);

// Disembark when near the surface band. Returns false if too high or not piloting.
bool Disembark(CraftState& State, std::string& OutMessage);

// Compact single-line for HUD / console.
std::string FormatHudLine(const CraftState& State);

// Multi-line flight panel for SESSION / ou.ShowFlight.
std::string FormatStatusText(const CraftState& State);

std::string ClaimLimit();
std::string AtmosphereClaimLimit();

} // namespace OUFlight
