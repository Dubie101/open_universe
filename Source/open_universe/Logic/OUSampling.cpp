#include "OUSampling.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace OUSampling
{
namespace
{

float Clamp(float Value, float Lo, float Hi)
{
    if (Value < Lo)
    {
        return Lo;
    }
    if (Value > Hi)
    {
        return Hi;
    }
    return Value;
}

float FormatFixedValue(float Value, int Precision)
{
    // Keep a rounded display value for text without dragging iostream precision into math.
    const float Scale = std::pow(10.f, static_cast<float>(Precision));
    return std::round(Value * Scale) / Scale;
}

std::string FormatFixed(float Value, int Precision)
{
    std::ostringstream Stream;
    Stream.setf(std::ios::fixed);
    Stream.precision(Precision);
    Stream << Value;
    return Stream.str();
}

} // namespace

const char* ToString(Platform Value)
{
    switch (Value)
    {
    case Platform::GroundWalk:
        return "GroundWalk";
    case Platform::AerialSkim:
        return "AerialSkim";
    }
    return "GroundWalk";
}

const char* ToString(Weather Value)
{
    switch (Value)
    {
    case Weather::Clear:
        return "Clear";
    case Weather::Overcast:
        return "Overcast";
    case Weather::Gusty:
        return "Gusty";
    }
    return "Clear";
}

Weather ClassifyWeatherFromFile(float WindMps, bool bHasWind, const std::string& Label)
{
    std::string Lower = Label;
    for (char& C : Lower)
    {
        if (C >= 'A' && C <= 'Z')
        {
            C = static_cast<char>(C - 'A' + 'a');
        }
    }
    if (Lower.find("gust") != std::string::npos)
    {
        return Weather::Gusty;
    }
    if (Lower.find("overcast") != std::string::npos || Lower.find("cloud") != std::string::npos)
    {
        return Weather::Overcast;
    }
    if (Lower.find("clear") != std::string::npos)
    {
        return Weather::Clear;
    }
    if (bHasWind && WindMps >= 8.f)
    {
        return Weather::Gusty;
    }
    return Weather::Clear;
}

Weather ClassifyWeather(int TileX, int TileY, float SessionSeconds)
{
    // Deterministic fixture: tile hash + slow session phase. Labeled procedural weather, not GRIB.
    const int Phase = static_cast<int>(std::floor(std::max(0.f, SessionSeconds) / 45.f));
    const int Hash = ((TileX * 73856093) ^ (TileY * 19349663) ^ (Phase * 83492791)) & 0x7fffffff;
    const int Bucket = Hash % 10;
    if (Bucket <= 5)
    {
        return Weather::Clear;
    }
    if (Bucket <= 7)
    {
        return Weather::Overcast;
    }
    return Weather::Gusty;
}

Platform ClassifyPlatform(bool bPiloting, float AltitudeMeters)
{
    if (bPiloting && AltitudeMeters >= 50.f)
    {
        return Platform::AerialSkim;
    }
    return Platform::GroundWalk;
}

bool IsSoftGroundTile(int TileX, int TileY)
{
    // Matches OUHealth chemical-hazard fixtures: basin (0,1) and low-relief (0,2).
    return (TileX == 0 && TileY == 1) || (TileX == 0 && TileY == 2);
}

float SoftGroundSettleForTile(int TileX, int TileY)
{
    return IsSoftGroundTile(TileX, TileY) ? SoftGroundSettleMeters : 0.f;
}

Quality Evaluate(const Context& Ctx)
{
    Quality Out;
    Out.PlatformKind = Ctx.PlatformKind;
    Out.WeatherKind = Ctx.bHasFileWeather ? Ctx.FileWeather : ClassifyWeather(Ctx.TileX, Ctx.TileY, Ctx.SessionSeconds);
    // Visit count only — aerial mode bonus must not compound into stored PassCount.
    Out.PassCount = std::max(1, Ctx.PriorPassCount + 1);
    Out.bSoftGround = IsSoftGroundTile(Ctx.TileX, Ctx.TileY);

    const bool bAerial = Ctx.PlatformKind == Platform::AerialSkim;
    Out.NoiseFloorMeters = bAerial ? AerialNoiseFloorMeters : GroundNoiseFloorMeters;
    Out.FootprintMeters = bAerial
        ? Clamp(8.f + Ctx.AltitudeMeters * 0.012f, 8.f, 40.f)
        : 2.f;

    float Uncertainty = Out.NoiseFloorMeters;
    if (bAerial)
    {
        Uncertainty += (std::max(0.f, Ctx.AltitudeMeters) / 100.f) * AerialAltitudeNoisePer100m;
        if (Out.WeatherKind == Weather::Gusty)
        {
            Uncertainty += GustyAerialNoiseExtraMeters;
        }
    }
    // Steeper / wilder relief increases sampling uncertainty (slope proxy from range + stddev).
    const float Relief = std::max(Ctx.ReliefRangeMeters, Ctx.StdDevMeters * 2.f);
    Uncertainty += Clamp(Relief * 0.04f, 0.f, 2.5f);
    if (Out.bSoftGround && !bAerial)
    {
        Uncertainty += SoftGroundSettleMeters * 0.5f;
    }

    // Multi-pass reduces uncertainty roughly with sqrt(n), capped. AerialPassBonus is a
    // one-shot field-model credit for this evaluation only.
    const int EffectivePasses = Out.PassCount + std::max(0, Ctx.AerialPassBonus);
    const float PassFactor = 1.f / std::sqrt(std::min(static_cast<float>(EffectivePasses), MultiPassSqrtCap));
    Uncertainty *= PassFactor;
    if (Ctx.bHasDetailLayer)
    {
        Uncertainty *= 0.82f;
    }
    Out.UncertaintyMeters = std::max(0.05f, Uncertainty);

    float Scale = 1.f;
    // Map uncertainty into a confidence multiplier: ~0.35 m ground → ~1.0; several meters → lower.
    const float Nominal = bAerial ? 2.0f : 0.8f;
    Scale = Clamp(1.f - (Out.UncertaintyMeters - Out.NoiseFloorMeters) / (Nominal * 3.f), MinConfidenceScale, MaxConfidenceScale);
    if (Out.WeatherKind == Weather::Overcast)
    {
        Scale = Clamp(Scale - OvercastConfidencePenalty, MinConfidenceScale, MaxConfidenceScale);
    }
    else if (Out.WeatherKind == Weather::Gusty)
    {
        Scale = Clamp(Scale - GustyConfidencePenalty, MinConfidenceScale, MaxConfidenceScale);
    }
    if (Ctx.bHasDetailLayer)
    {
        Scale = Clamp(Scale + DetailLayerConfidenceBonus, MinConfidenceScale, MaxConfidenceScale);
    }
    if (bAerial)
    {
        Scale = Clamp(Scale * 0.92f, MinConfidenceScale, MaxConfidenceScale);
    }
    Out.ConfidenceScale = Scale;

    std::ostringstream Summary;
    Summary << "Sampling " << ToString(Out.PlatformKind)
            << " / weather " << ToString(Out.WeatherKind)
            << " / pass " << Out.PassCount
            << " / uncertainty ~" << FormatFixed(Out.UncertaintyMeters, 2) << " m"
            << " / confidence scale " << FormatFixed(Out.ConfidenceScale, 2)
            << " / footprint ~" << FormatFixed(Out.FootprintMeters, 1) << " m";
    if (Out.bSoftGround)
    {
        Summary << " / soft-ground candidate";
    }
    Out.Summary = Summary.str();
    Out.LimitText = ClaimLimit();
    (void)FormatFixedValue;
    return Out;
}

std::string FormatHudLine(const Quality& Item)
{
    std::ostringstream Stream;
    Stream << "SAMPLE " << ToString(Item.PlatformKind)
           << "  " << ToString(Item.WeatherKind)
           << "  u~" << FormatFixed(Item.UncertaintyMeters, 2) << "m"
           << "  x" << FormatFixed(Item.ConfidenceScale, 2)
           << "  p" << Item.PassCount;
    return Stream.str();
}

std::string FormatStatusText(const Quality& Item)
{
    std::ostringstream Stream;
    Stream << "SURVEY SAMPLING\n"
           << "Platform: " << ToString(Item.PlatformKind) << "\n"
           << "Weather label: " << ToString(Item.WeatherKind) << "\n"
           << "Pass: " << Item.PassCount << "\n"
           << "Noise floor: " << FormatFixed(Item.NoiseFloorMeters, 2) << " m\n"
           << "Uncertainty: ~" << FormatFixed(Item.UncertaintyMeters, 2) << " m\n"
           << "Confidence scale: " << FormatFixed(Item.ConfidenceScale, 2) << "\n"
           << "Footprint: ~" << FormatFixed(Item.FootprintMeters, 1) << " m\n"
           << "Soft ground: " << (Item.bSoftGround ? "yes (settle label)" : "no") << "\n"
           << Item.Summary << "\n"
           << ClaimLimit();
    return Stream.str();
}

std::string ClaimLimit()
{
    return "Sampling quality is a labeled simulation model for field-survey fidelity. "
           "Weather labels are procedural fixtures unless a local weather CSV sample is present; neither is GRIB or a forecast. "
           "Uncertainty and confidence scales are not a validated sensor product "
           "and not a physical experiment.";
}

} // namespace OUSampling
