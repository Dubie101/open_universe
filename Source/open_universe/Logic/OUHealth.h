#pragma once

// Portable explorer field-vitals (HP / damage / heal / downed / rescue).
// Framed as simulated survey readiness for the field loop — not medical truth,
// not combat scoring, and not a physical experiment. Unreal-free so the same
// rules are exercised by tools/test_survey_session.cpp.

#include <string>

namespace OUHealth
{

constexpr float DefaultMaxHp = 100.f;
constexpr float FallDamage = 35.f;
constexpr float AnomalyExposureDamage = 8.f;
constexpr float FieldKitHeal = 25.f;
constexpr float FacilityRestBonus = 15.f;
constexpr float RespawnHpFraction = 0.55f;
constexpr float ImpairedThresholdFraction = 0.5f;
constexpr float CriticalThresholdFraction = 0.2f;

enum class Status
{
    Nominal,
    Impaired,
    Critical,
    Downed
};

enum class HazardKind
{
    Fall,
    AnomalyExposure,
    Other
};

const char* ToString(Status Value);
const char* ToString(HazardKind Value);

struct Vitals
{
    float MaxHp = DefaultMaxHp;
    float Hp = DefaultMaxHp;
    Status State = Status::Nominal;
    int FallCount = 0;
    int ExposureCount = 0;
    int HealCount = 0;
    int RespawnCount = 0;
    std::string LastEvent;
};

Vitals MakeDefault();

Status DeriveStatus(float Hp, float MaxHp);

// Applies damage. Clamps to zero and marks Downed when depleted.
// Returns false if Amount <= 0 or already Downed (no double-down).
bool ApplyDamage(Vitals& VitalsState, float Amount, HazardKind Kind, std::string& OutMessage);

// Applies a field-kit heal. Refuses when Downed (must rescue/respawn first) or full.
bool ApplyHeal(Vitals& VitalsState, float Amount, std::string& OutMessage);

// Convenience: FieldKitHeal, plus FacilityRestBonus when bAtEstablishedFacility.
bool ApplyFieldKit(Vitals& VitalsState, bool bAtEstablishedFacility, std::string& OutMessage);

// Rescue after Downed: restores RespawnHpFraction of MaxHp and clears Downed.
// Returns false if not currently Downed.
bool RespawnFromDowned(Vitals& VitalsState, std::string& OutMessage);

// Compact single-line for HUD / console.
std::string FormatHudLine(const Vitals& VitalsState);

// Multi-line vitals panel for SESSION / ou.ShowVitals.
std::string FormatStatusText(const Vitals& VitalsState);

std::string ClaimLimit();

} // namespace OUHealth
