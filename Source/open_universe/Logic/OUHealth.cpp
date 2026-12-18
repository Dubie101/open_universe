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
    case HazardKind::Other:
        return "Other";
    }
    return "Other";
}

Vitals MakeDefault()
{
    Vitals Out;
    Out.MaxHp = DefaultMaxHp;
    Out.Hp = DefaultMaxHp;
    Out.State = Status::Nominal;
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
    return Stream.str();
}

std::string FormatStatusText(const Vitals& VitalsState)
{
    std::ostringstream Stream;
    Stream << "FIELD VITALS\n"
           << "HP: " << static_cast<int>(std::lround(VitalsState.Hp)) << " / "
           << static_cast<int>(std::lround(VitalsState.MaxHp))
           << "  (" << ToString(VitalsState.State) << ")\n"
           << "Falls: " << VitalsState.FallCount
           << "  Exposures: " << VitalsState.ExposureCount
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
           "They are not medical measurements, not combat scores, and not a physical experiment.";
}

} // namespace OUHealth
