#pragma once

// Portable explorer field-vitals (HP / damage / heal / downed / rescue).
// Framed as simulated survey readiness for the field loop — not medical truth,
// not combat scoring, and not a physical experiment. Unreal-free so the same
// rules are exercised by tools/test_survey_session.cpp.
//
// Chemical exposure and passive environmental ticks are readiness drains for the
// survey loop (contaminant-candidate zones + ongoing field load). They are not
// chemistry, toxicology, or weather science.

#include <string>

namespace OUHealth
{

constexpr float DefaultMaxHp = 100.f;
// Survey-field fall readiness for a labeled 20 m drop. GameMode scales this from fall kinetic energy.
constexpr float FallDamage = 35.f;
constexpr float AnomalyExposureDamage = 8.f;
constexpr float ChemicalExposureDamage = 12.f;
constexpr float ChemicalPassiveDamagePerSecond = 2.5f;
constexpr float FieldFatigueDamagePerSecond = 0.35f;
constexpr float FieldKitHeal = 25.f;
constexpr float FacilityRestBonus = 15.f;
constexpr float RespawnHpFraction = 0.55f;
constexpr float ImpairedThresholdFraction = 0.5f;
constexpr float CriticalThresholdFraction = 0.2f;
// Passive ticks report at most once per this many seconds (damage still accrues continuously).
constexpr float PassiveReportIntervalSeconds = 1.f;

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
    ChemicalExposure,
    PassiveEnv,
    Other
};

// Underfoot / ambient environment for ongoing (passive) readiness drains.
enum class EnvironmentKind
{
    Clear,
    ChemicalZone,
    FieldFatigue
};

const char* ToString(Status Value);
const char* ToString(HazardKind Value);
const char* ToString(EnvironmentKind Value);

struct Vitals
{
    float MaxHp = DefaultMaxHp;
    float Hp = DefaultMaxHp;
    Status State = Status::Nominal;
    int FallCount = 0;
    int ExposureCount = 0;
    int ChemicalCount = 0;
    int PassiveTickCount = 0;
    int HealCount = 0;
    int RespawnCount = 0;
    EnvironmentKind ActiveEnvironment = EnvironmentKind::Clear;
    float PassiveDamageAccumulator = 0.f;
    float PassiveReportTimer = 0.f;
    std::string LastEvent;
};

Vitals MakeDefault();

Status DeriveStatus(float Hp, float MaxHp);

// Deterministic chemical-hazard tiles for the procedural/scripted 3×3 survey field.
// Basin (0,1) and low-relief (0,2) are labeled contaminant-candidate zones.
// Simulation readiness labels only — not chemistry and not toxicology.
bool IsChemicalHazardTile(int TileX, int TileY);

// Classify the ambient environment from survey context.
// Chemical zones outrank fatigue; Established facility and Clear stop passive drains.
EnvironmentKind ClassifyEnvironment(bool bChemicalZone, bool bAtEstablishedFacility, bool bOnSurveyGrid);

// Applies damage. Clamps to zero and marks Downed when depleted.
// Returns false if Amount <= 0 or already Downed (no double-down).
bool ApplyDamage(Vitals& VitalsState, float Amount, HazardKind Kind, std::string& OutMessage);

// Acute chemical hit when first entering a contaminant-candidate tile (once per visit).
bool ApplyChemicalExposure(Vitals& VitalsState, std::string& OutMessage);

// Ongoing environmental drain. Accumulates fractional damage over DeltaSeconds.
// Returns true when at least 1 readiness point was applied this call (and sets OutMessage
// when the report interval elapsed or the explorer was downed).
bool ApplyPassiveEffects(Vitals& VitalsState, EnvironmentKind Environment, float DeltaSeconds, std::string& OutMessage);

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
