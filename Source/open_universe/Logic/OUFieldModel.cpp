#include "OUFieldModel.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace OUFieldModel
{

const char* ToString(AerialSurveyMode Value)
{
    switch (Value)
    {
    case AerialSurveyMode::None:
        return "None";
    case AerialSurveyMode::ReconSkim:
        return "ReconSkim";
    case AerialSurveyMode::DetailGrid:
        return "DetailGrid";
    case AerialSurveyMode::OrbitStack:
        return "OrbitStack";
    }
    return "None";
}

SamplingParams DefaultSamplingParams()
{
    return SamplingParams{};
}

AtmosphereParams MakeAtmosphereParams(float AltitudeMeters)
{
    AtmosphereParams Out;
    Out.DensityRatio = OUFlight::AtmosphereDensityRatio(AltitudeMeters);
    Out.ThrustEffectiveness = OUFlight::ThrustEffectivenessFromDensity(Out.DensityRatio);
    return Out;
}

SoftGroundParams MakeSoftGroundParams(int TileX, int TileY)
{
    SoftGroundParams Out;
    Out.bContaminantCandidate = OUSampling::IsSoftGroundTile(TileX, TileY);
    // Settle matches SoftGroundSettleForTile / twin contact — moisture/compliance are display labels only.
    Out.SettleMeters = OUSampling::SoftGroundSettleForTile(TileX, TileY);
    if (!Out.bContaminantCandidate)
    {
        Out.MoistureLabel = 0.18f;
        Out.ComplianceLabel = 0.12f;
        return Out;
    }
    // Fixture labels: basin (0,1) softer feel than low-relief (0,2); settle stays uniform with twin.
    if (TileX == 0 && TileY == 1)
    {
        Out.MoistureLabel = 0.72f;
        Out.ComplianceLabel = 0.58f;
    }
    else
    {
        Out.MoistureLabel = 0.55f;
        Out.ComplianceLabel = 0.40f;
    }
    return Out;
}

AerialSurveyMode ClassifyAerialSurveyMode(bool bPiloting, OUFlight::Band CraftBand, float SimTimeSeconds)
{
    (void)SimTimeSeconds;
    if (!bPiloting)
    {
        return AerialSurveyMode::None;
    }
    switch (CraftBand)
    {
    case OUFlight::Band::Surface:
    case OUFlight::Band::Ascent:
        return AerialSurveyMode::ReconSkim;
    case OUFlight::Band::Transit:
        return AerialSurveyMode::DetailGrid;
    case OUFlight::Band::SurveyOrbit:
        return AerialSurveyMode::OrbitStack;
    }
    return AerialSurveyMode::None;
}

int PassBonusForMode(AerialSurveyMode Mode, float SimTimeSeconds)
{
    const float T = std::max(0.f, SimTimeSeconds);
    // Slow sim-time stacks: every ~30 s of survey time adds a labeled pass credit.
    const int TimeStacks = static_cast<int>(std::floor(T / 30.f));
    switch (Mode)
    {
    case AerialSurveyMode::None:
        return 0;
    case AerialSurveyMode::ReconSkim:
        return std::min(1, TimeStacks);
    case AerialSurveyMode::DetailGrid:
        return std::min(2, 1 + TimeStacks);
    case AerialSurveyMode::OrbitStack:
        return std::min(3, 2 + TimeStacks);
    }
    return 0;
}

Snapshot BuildSnapshot(
    int TileX,
    int TileY,
    bool bPiloting,
    float AltitudeMeters,
    OUFlight::Band CraftBand,
    float SimTimeSeconds)
{
    Snapshot Out;
    Out.Sampling = DefaultSamplingParams();
    Out.Atmosphere = MakeAtmosphereParams(AltitudeMeters);
    Out.SoftGround = MakeSoftGroundParams(TileX, TileY);
    Out.SurveyMode = ClassifyAerialSurveyMode(bPiloting, CraftBand, SimTimeSeconds);
    Out.EffectivePassBonus = PassBonusForMode(Out.SurveyMode, SimTimeSeconds);
    Out.SimTimeSeconds = SimTimeSeconds;
    Out.CraftBand = CraftBand;
    Out.bPiloting = bPiloting;
    Out.TileX = TileX;
    Out.TileY = TileY;
    std::ostringstream Oss;
    Oss << "FieldModel mode=" << ToString(Out.SurveyMode)
        << " passBonus=" << Out.EffectivePassBonus
        << " dens=" << Out.Atmosphere.DensityRatio
        << " settle=" << Out.SoftGround.SettleMeters
        << "m tile=" << TileX << "," << TileY;
    Out.Summary = Oss.str();
    return Out;
}

void EnrichSamplingContext(OUSampling::Context& Ctx, const Snapshot& Field)
{
    // One-shot quality credit only — do not fold into PriorPassCount (that value is persisted).
    // Gate on AerialSkim: Surface/Ascent still label ReconSkim in FIELD HUD, but low hover
    // (<50 m) is GroundWalk and must not receive multipass uncertainty reduction.
    if (Ctx.PlatformKind == OUSampling::Platform::AerialSkim)
    {
        Ctx.AerialPassBonus = std::max(0, Field.EffectivePassBonus);
    }
    else
    {
        Ctx.AerialPassBonus = 0;
    }
    if (Field.SurveyMode == AerialSurveyMode::DetailGrid || Field.SurveyMode == AerialSurveyMode::OrbitStack)
    {
        Ctx.bHasDetailLayer = true;
    }
}

std::string FormatHudLine(const Snapshot& Value)
{
    std::ostringstream Oss;
    Oss << "FIELD " << ToString(Value.SurveyMode)
        << " +p" << Value.EffectivePassBonus
        << " dens=" << Value.Atmosphere.DensityRatio
        << " settle=" << Value.SoftGround.SettleMeters << "m";
    return Oss.str();
}

std::string FormatParamsTable(const Snapshot& Value)
{
    std::ostringstream Oss;
    Oss.setf(std::ios::fixed);
    Oss.precision(3);
    Oss << "  sampling.groundNoise=" << Value.Sampling.GroundNoiseFloorMeters << " m\n"
        << "  sampling.aerialNoise=" << Value.Sampling.AerialNoiseFloorMeters << " m\n"
        << "  sampling.altNoisePer100m=" << Value.Sampling.AerialAltitudeNoisePer100m << " m\n"
        << "  sampling.multipassCap=" << Value.Sampling.MultiPassSqrtCap << "\n"
        << "  atmosphere.scaleHeight=" << Value.Atmosphere.ScaleHeightMeters << " m\n"
        << "  atmosphere.densityRatio=" << Value.Atmosphere.DensityRatio << "\n"
        << "  atmosphere.thrustEff=" << Value.Atmosphere.ThrustEffectiveness << "\n"
        << "  softGround.settle=" << Value.SoftGround.SettleMeters << " m\n"
        << "  softGround.moisture=" << Value.SoftGround.MoistureLabel << "\n"
        << "  softGround.compliance=" << Value.SoftGround.ComplianceLabel << "\n"
        << "  softGround.contaminantCandidate=" << (Value.SoftGround.bContaminantCandidate ? "yes" : "no") << "\n";
    return Oss.str();
}

std::string FormatStatusText(const Snapshot& Value)
{
    std::ostringstream Oss;
    Oss << "FIELD MODELS (STEP 5)\n"
        << "  " << Value.Summary << "\n"
        << "  Aerial mode keyed to sim time + craft band; params are inspectable fixtures.\n"
        << FormatParamsTable(Value)
        << "  " << ClaimLimit() << "\n";
    return Oss.str();
}

std::string ClaimLimit()
{
    return "Field model claims: inspectable procedural sampling/atmosphere/soft-ground knobs and "
           "multi-pass aerial survey mode labels. not weather science, not soil science, "
           "not a validated sensor product, not a finished product, not a physical experiment.";
}

std::vector<Fixture> DefaultFixtures()
{
    return {
        {"ground.clear", 1, 1, false, 0.f, OUFlight::Band::Surface, 0.f},
        {"soft.basin", 0, 1, false, 0.f, OUFlight::Band::Surface, 10.f},
        {"aerial.recon", 1, 1, true, 120.f, OUFlight::Band::Ascent, 5.f},
        {"aerial.detail", 1, 1, true, 800.f, OUFlight::Band::Transit, 35.f},
        {"aerial.orbit", 1, 1, true, 1500.f, OUFlight::Band::SurveyOrbit, 65.f},
    };
}

} // namespace OUFieldModel
