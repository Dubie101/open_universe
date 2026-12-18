#pragma once

// STEP 4 — worker-friendly parallel batch planner for OUSimCore systems.
// Partitions Independent systems into lanes that may share a wave; GameThread
// systems stay serial (authorize-before-act / audit stay off workers).
// Portable / Unreal-free. Execution remains ordered for fingerprints; parallel
// width is used for soft-budget charging and Insights-style labels only.
// Not a multithreaded runtime claim and not a finished product.

#include "OUSimCore.h"

#include <string>
#include <vector>

namespace OUSimBatch
{

using Affinity = OUSimCore::Affinity;

struct MemberRef
{
    int SystemIndex = -1;
    const char* Id = "";
    OUSimCore::Priority PriorityBand = OUSimCore::Priority::Normal;
    Affinity AffinityBand = Affinity::GameThread;
    const char* Lane = OUSimCore::LaneSerial;
    bool bRespectBudget = false;
    bool bCadenceEligible = false;
};

struct Wave
{
    // Independent wave: members share a parallel budget charge (max lane cost).
    // Serial wave: members run one-by-one (GameThread / authorize / audit).
    bool bParallel = false;
    std::vector<MemberRef> Members;
    int ParallelWidth = 1;
    std::string InsightsLabel;
};

struct Plan
{
    uint64_t StepIndex = 0;
    std::vector<Wave> Waves;
    int SerialEligible = 0;
    int IndependentEligible = 0;
    int MaxParallelWidth = 1;
    int WaveCount = 0;
    std::string Summary;
};

struct DescView
{
    const char* Id = "";
    OUSimCore::Priority PriorityBand = OUSimCore::Priority::Normal;
    int PeriodSteps = 1;
    bool bRespectBudget = false;
    Affinity AffinityBand = Affinity::GameThread;
    const char* Lane = OUSimCore::LaneSerial;
};

// Build an ordered plan for one fixed step. Cadence-ineligible systems are omitted.
// Within each priority band: GameThread serial wave first, then Independent waves
// grouped by lane (stable Id order). Fingerprint-safe when consumers run members
// in the returned order.
Plan BuildPlan(const std::vector<DescView>& Systems, uint64_t StepIndex);

std::string FormatHudLine(const Plan& Value);
std::string FormatStatusText(const Plan& Value);
std::string FormatInsightsMarker(const Wave& Value);
std::string ClaimLimit();

// Harness helper: charge soft budget as if Independent lanes in a wave ran together.
double ParallelBudgetChargeMicros(int ParallelWidth, double PerSystemMicros);

} // namespace OUSimBatch
