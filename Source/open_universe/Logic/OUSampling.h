#pragma once

// Portable field-survey sampling fidelity helpers.
// Models platform (ground vs aerial), procedural weather labels, slope/relief noise,
// multi-pass uncertainty reduction, and confidence scaling for interpretations.
// Unreal-free so tools/test_survey_session.cpp exercises the same math.
// This is labeled simulation sampling quality — not a validated sensor product,
// not weather science, and not a physical experiment.

#include <string>

namespace OUSampling
{

constexpr float GroundNoiseFloorMeters = 0.35f;
constexpr float AerialNoiseFloorMeters = 1.25f;
constexpr float AerialAltitudeNoisePer100m = 0.18f;
constexpr float GustyAerialNoiseExtraMeters = 0.85f;
constexpr float OvercastConfidencePenalty = 0.08f;
constexpr float GustyConfidencePenalty = 0.12f;
constexpr float DetailLayerConfidenceBonus = 0.06f;
constexpr float SoftGroundSettleMeters = 0.18f;
constexpr float MinConfidenceScale = 0.35f;
constexpr float MaxConfidenceScale = 1.0f;
constexpr float MultiPassSqrtCap = 4.f; // passes beyond this stop helping much

enum class Platform
{
    GroundWalk,
    AerialSkim
};

enum class Weather
{
    Clear,
    Overcast,
    Gusty
};

const char* ToString(Platform Value);
const char* ToString(Weather Value);

struct Context
{
    Platform PlatformKind = Platform::GroundWalk;
    float AltitudeMeters = 0.f;
    float ReliefRangeMeters = 0.f;
    float StdDevMeters = 0.f;
    int PriorPassCount = 0;
    // One-shot aerial survey mode credit for multipass quality math only; not persisted.
    int AerialPassBonus = 0;
    bool bHasDetailLayer = false;
    int TileX = 0;
    int TileY = 0;
    float SessionSeconds = 0.f;
    bool bHasFileWeather = false;
    Weather FileWeather = Weather::Clear;
};

struct Quality
{
    Platform PlatformKind = Platform::GroundWalk;
    Weather WeatherKind = Weather::Clear;
    float NoiseFloorMeters = GroundNoiseFloorMeters;
    float UncertaintyMeters = GroundNoiseFloorMeters;
    float ConfidenceScale = 1.f;
    float FootprintMeters = 2.f;
    int PassCount = 1;
    bool bSoftGround = false;
    std::string Summary;
    std::string LimitText;
};

// Deterministic procedural weather label from tile + session time. Not a forecast product.
Weather ClassifyWeather(int TileX, int TileY, float SessionSeconds);
// Map a local weather CSV sample onto the survey weather labels. Not GRIB.
Weather ClassifyWeatherFromFile(float WindMps, bool bHasWind, const std::string& Label);

// Ground walk when not piloting; aerial skim while piloting above the surface band.
Platform ClassifyPlatform(bool bPiloting, float AltitudeMeters);

// Soft-ground settle for twin contact on labeled contaminant-candidate tiles.
bool IsSoftGroundTile(int TileX, int TileY);
float SoftGroundSettleForTile(int TileX, int TileY);

Quality Evaluate(const Context& Ctx);

// Compact HUD / console line.
std::string FormatHudLine(const Quality& Item);

// Multi-line panel for SESSION / ou.ShowSampling.
std::string FormatStatusText(const Quality& Item);

std::string ClaimLimit();

} // namespace OUSampling
