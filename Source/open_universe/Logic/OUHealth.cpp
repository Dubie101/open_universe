#include "OUHealth.h"

#include <cmath>
#include <sstream>

namespace OUHealth
{

namespace
{

float ClampHp(float Hp, float MaxHp)
{
    if (MaxHp < 1.f)
    {
        MaxHp = 1.f;
    }
    if (Hp < 0.f)
    {
        return 0.f;
    }
    if (Hp > MaxHp)
    {
        return MaxHp;
    }
    return Hp;
}

void RefreshState(Vitals& VitalsState)
{
    VitalsState.Hp = ClampHp(VitalsState.Hp, VitalsState.MaxHp);
    VitalsState.State = DeriveStatus(VitalsState.Hp, VitalsState.MaxHp);
}

float PassiveDamagePerSecond(EnvironmentKind Environment)
{
    switch (Environment)
    {
    case EnvironmentKind::ChemicalZone:
        return ChemicalPassiveDamagePerSecond;
    case EnvironmentKind::FieldFatigue:
        return FieldFatigueDamagePerSecond;
    case EnvironmentKind::Clear:
        break;
    }
    return 0.f;
}

} // namespace

const char* ToString(Status Value)
{
    switch (Value)
    {
    case Status::Nominal:
        return "Nominal";
    case Status::Impaired:
        return "Impaired";
    case Status::Critical:
        return "Critical";
    case Status::Downed:
        return "Downed";
    }
    return "Nominal";
}

const char* ToString(HazardKind Value)
{
    switch (Value)
    {
    case HazardKind::Fall:
        return "Fall";
    case HazardKind::AnomalyExposure:
        return "AnomalyExposure";
    case HazardKind::ChemicalExposure:
        return "ChemicalExposure";
    case HazardKind::PassiveEnv:
        return "PassiveEnv";
    case HazardKind::Other:
        return "Other";
    }
    return "Other";
}

const char* ToString(EnvironmentKind Value)
{
    switch (Value)
    {
    case EnvironmentKind::Clear:
        return "Clear";
    case EnvironmentKind::ChemicalZone:
        return "ChemicalZone";
    case EnvironmentKind::FieldFatigue:
        return "FieldFatigue";
    }
    return "Clear";
}

Vitals MakeDefault()
{
    Vitals Out;
    Out.MaxHp = DefaultMaxHp;
    Out.Hp = DefaultMaxHp;
    Out.State = Status::Nominal;
    Out.ActiveEnvironment = EnvironmentKind::Clear;
    Out.LastEvent = "Field vitals nominal at survey start.";
    return Out;
}

Status DeriveStatus(float Hp, float MaxHp)
{
    if (MaxHp < 1.f)
    {
        MaxHp = 1.f;
    }
    if (Hp <= 0.f)
    {
        return Status::Downed;
    }
    const float Fraction = Hp / MaxHp;
    if (Fraction <= CriticalThresholdFraction)
    {
        return Status::Critical;
    }
    if (Fraction <= ImpairedThresholdFraction)
    {
        return Status::Impaired;
    }
    return Status::Nominal;
}

bool IsChemicalHazardTile(int TileX, int TileY)
{
    // Procedural/scripted 3×3: basin (0,1) and low-relief (0,2).
    return (TileX == 0 && TileY == 1) || (TileX == 0 && TileY == 2);
}

EnvironmentKind ClassifyEnvironment(bool bChemicalZone, bool bAtEstablishedFacility, bool bOnSurveyGrid)
{
    if (bAtEstablishedFacility || !bOnSurveyGrid)
    {
        return EnvironmentKind::Clear;
    }
    if (bChemicalZone)
    {
        return EnvironmentKind::ChemicalZone;
    }
    return EnvironmentKind::FieldFatigue;
}

bool ApplyDamage(Vitals& VitalsState, float Amount, HazardKind Kind, std::string& OutMessage)
{
    if (Amount <= 0.f)
    {
        OutMessage = "Damage amount must be positive.";
        return false;
    }
    if (VitalsState.State == Status::Downed || VitalsState.Hp <= 0.f)
    {
        OutMessage = "Explorer is already downed — rescue/respawn before further hazards.";
        return false;
    }

    VitalsState.Hp = ClampHp(VitalsState.Hp - Amount, VitalsState.MaxHp);
    if (Kind == HazardKind::Fall)
    {
        ++VitalsState.FallCount;
    }
    else if (Kind == HazardKind::AnomalyExposure)
    {
        ++VitalsState.ExposureCount;
    }
    else if (Kind == HazardKind::ChemicalExposure)
    {
        ++VitalsState.ChemicalCount;
    }
    else if (Kind == HazardKind::PassiveEnv)
    {
        ++VitalsState.PassiveTickCount;
    }

    RefreshState(VitalsState);

    std::ostringstream Stream;
    Stream << "Hazard " << ToString(Kind) << " applied " << static_cast<int>(std::lround(Amount))
           << " damage. Vitals " << static_cast<int>(std::lround(VitalsState.Hp)) << "/"
           << static_cast<int>(std::lround(VitalsState.MaxHp)) << " (" << ToString(VitalsState.State) << ").";
    if (VitalsState.State == Status::Downed)
    {
        Stream << " Explorer is downed — rescue to the survey start.";
    }
    OutMessage = Stream.str();
    VitalsState.LastEvent = OutMessage;
    return true;
}

bool ApplyChemicalExposure(Vitals& VitalsState, std::string& OutMessage)
{
    if (!ApplyDamage(VitalsState, ChemicalExposureDamage, HazardKind::ChemicalExposure, OutMessage))
    {
        return false;
    }
    OutMessage += " Contaminant-candidate zone entry (simulation readiness, not chemistry).";
    VitalsState.LastEvent = OutMessage;
    return true;
}

bool ApplyPassiveEffects(Vitals& VitalsState, EnvironmentKind Environment, float DeltaSeconds, std::string& OutMessage)
{
    OutMessage.clear();
    VitalsState.ActiveEnvironment = Environment;

    if (DeltaSeconds <= 0.f)
    {
        return false;
    }
    if (VitalsState.State == Status::Downed || VitalsState.Hp <= 0.f)
    {
        OutMessage = "Explorer is already downed — rescue/respawn before further hazards.";
        return false;
    }

    const float Rate = PassiveDamagePerSecond(Environment);
    if (Rate <= 0.f)
    {
        VitalsState.PassiveDamageAccumulator = 0.f;
        VitalsState.PassiveReportTimer = 0.f;
        return false;
    }

    VitalsState.PassiveDamageAccumulator += Rate * DeltaSeconds;
    VitalsState.PassiveReportTimer += DeltaSeconds;

    const float Whole = std::floor(VitalsState.PassiveDamageAccumulator);
    if (Whole < 1.f)
    {
        return false;
    }

    VitalsState.PassiveDamageAccumulator -= Whole;
    std::string DamageMessage;
    if (!ApplyDamage(VitalsState, Whole, HazardKind::PassiveEnv, DamageMessage))
    {
        OutMessage = DamageMessage;
        return false;
    }

    const bool bShouldReport = VitalsState.PassiveReportTimer >= PassiveReportIntervalSeconds
        || VitalsState.State == Status::Downed;
    if (bShouldReport)
    {
        VitalsState.PassiveReportTimer = 0.f;
        std::ostringstream Stream;
        Stream << "Passive " << ToString(Environment) << ": " << DamageMessage
               << " Ongoing environmental load — not weather science and not toxicology.";
        OutMessage = Stream.str();
        VitalsState.LastEvent = OutMessage;
    }
    else
    {
        // Still record last event without forcing HUD spam every sub-second tick.
        VitalsState.LastEvent = DamageMessage;
    }
    return true;
}

bool ApplyHeal(Vitals& VitalsState, float Amount, std::string& OutMessage)
{
    if (Amount <= 0.f)
    {
        OutMessage = "Heal amount must be positive.";
        return false;
    }
    if (VitalsState.State == Status::Downed || VitalsState.Hp <= 0.f)
    {
        OutMessage = "Cannot apply a field kit while downed — rescue/respawn first.";
        return false;
    }
    if (VitalsState.Hp >= VitalsState.MaxHp)
    {
        OutMessage = "Field vitals are already at maximum readiness.";
        return false;
    }

    const float Before = VitalsState.Hp;
    VitalsState.Hp = ClampHp(VitalsState.Hp + Amount, VitalsState.MaxHp);
    ++VitalsState.HealCount;
    RefreshState(VitalsState);

    std::ostringstream Stream;
    Stream << "Field kit restored " << static_cast<int>(std::lround(VitalsState.Hp - Before))
           << " readiness. Vitals " << static_cast<int>(std::lround(VitalsState.Hp)) << "/"
           << static_cast<int>(std::lround(VitalsState.MaxHp)) << " (" << ToString(VitalsState.State) << ").";
    OutMessage = Stream.str();
    VitalsState.LastEvent = OutMessage;
    return true;
}

bool ApplyFieldKit(Vitals& VitalsState, bool bAtEstablishedFacility, std::string& OutMessage)
{
    float Amount = FieldKitHeal;
    if (bAtEstablishedFacility)
    {
        Amount += FacilityRestBonus;
    }
    if (!ApplyHeal(VitalsState, Amount, OutMessage))
    {
        return false;
    }
    if (bAtEstablishedFacility)
    {
        OutMessage += " Rest bonus applied at an Established facility marker (session claim, not medical care).";
        VitalsState.LastEvent = OutMessage;
    }
    return true;
}

bool RespawnFromDowned(Vitals& VitalsState, std::string& OutMessage)
{
    if (VitalsState.State != Status::Downed && VitalsState.Hp > 0.f)
    {
        OutMessage = "Respawn requires a Downed explorer.";
        return false;
    }

    VitalsState.Hp = ClampHp(VitalsState.MaxHp * RespawnHpFraction, VitalsState.MaxHp);
    ++VitalsState.RespawnCount;
    VitalsState.PassiveDamageAccumulator = 0.f;
    VitalsState.PassiveReportTimer = 0.f;
    VitalsState.ActiveEnvironment = EnvironmentKind::Clear;
    RefreshState(VitalsState);

    std::ostringstream Stream;
    Stream << "Rescued to survey start. Vitals restored to "
           << static_cast<int>(std::lround(VitalsState.Hp)) << "/"
           << static_cast<int>(std::lround(VitalsState.MaxHp))
           << " (" << ToString(VitalsState.State) << "). Simulation readiness only.";
    OutMessage = Stream.str();
    VitalsState.LastEvent = OutMessage;
    return true;
}

std::string FormatHudLine(const Vitals& VitalsState)
{
    std::ostringstream Stream;
    Stream << "VITALS " << static_cast<int>(std::lround(VitalsState.Hp)) << "/"
           << static_cast<int>(std::lround(VitalsState.MaxHp))
           << "  " << ToString(VitalsState.State);
    if (VitalsState.ActiveEnvironment != EnvironmentKind::Clear)
    {
        Stream << "  ENV " << ToString(VitalsState.ActiveEnvironment);
    }
    return Stream.str();
}

std::string FormatStatusText(const Vitals& VitalsState)
{
    std::ostringstream Stream;
    Stream << "FIELD VITALS\n"
           << "HP: " << static_cast<int>(std::lround(VitalsState.Hp)) << " / "
           << static_cast<int>(std::lround(VitalsState.MaxHp))
           << "  (" << ToString(VitalsState.State) << ")\n"
           << "Environment: " << ToString(VitalsState.ActiveEnvironment) << "\n"
           << "Falls: " << VitalsState.FallCount
           << "  Exposures: " << VitalsState.ExposureCount
           << "  Chemical: " << VitalsState.ChemicalCount
           << "  Passive: " << VitalsState.PassiveTickCount
           << "  Kits: " << VitalsState.HealCount
           << "  Rescues: " << VitalsState.RespawnCount << "\n";
    if (!VitalsState.LastEvent.empty())
    {
        Stream << "Last: " << VitalsState.LastEvent << "\n";
    }
    Stream << ClaimLimit();
    return Stream.str();
}

std::string ClaimLimit()
{
    return "Field vitals are a playable simulation of survey readiness. "
           "They are not medical measurements, not combat scores, not chemistry or toxicology, "
           "and not a physical experiment.";
}

} // namespace OUHealth
