#pragma once

// STEP 6 — portable sim presentation / stress envelopes for packaged builds.
// Stresses interest + batch planning beyond the default 3×3 survey grid under a
// soft budget, and formats telemetry suitable for Shipping HUD / ou.ShowSim.
// Unreal-free. Not a finished product and not a physical experiment.

#include "OUInterest.h"
#include "OUSimBatch.h"
#include "OUSimCore.h"

#include <string>
#include <vector>

namespace OUSimPerf
{

constexpr int DefaultPlayGridDim = 3;
constexpr int StressGridDimA = 5;
constexpr int StressGridDimB = 7;
constexpr double StressSoftBudgetMicros = 2500.0;
constexpr double StressFakeCostMicros = 40.0;

struct Envelope
{
    int GridDim = DefaultPlayGridDim;
    int TileCount = 0;
    int StreamCandidates = 0;
    int NearCount = 0;
    int MidCount = 0;
    int FarCount = 0;
    int BatchWaves = 0;
    int MaxParallelWidth = 1;
    uint64_t SystemsRun = 0;
    uint64_t SystemsSkippedBudget = 0;
    uint64_t BudgetOverruns = 0;
    uint64_t Fingerprint = 0;
    double SoftBudgetMicros = StressSoftBudgetMicros;
    bool bWithinBudget = true;
    std::string Summary;
};

struct Report
{
    std::vector<Envelope> Envelopes;
    std::string StatusText;
};

// Run a portable stress pass: interest snapshot + registered env/builder/stream/mesh
// systems for GridDim×GridDim under FakeSystemCost soft budget.
Envelope StressGrid(int GridDim, double SoftBudgetMicros = StressSoftBudgetMicros, double FakeCostMicros = StressFakeCostMicros);

// Default envelopes for play (3), stress A (5), stress B (7).
Report BuildDefaultReport();

// Packaged-build telemetry block (safe for Shipping / Development packages).
std::string FormatPackagedTelemetry(const OUSimCore::Telemetry& Tele, const OUInterest::Snapshot* Interest, const OUSimBatch::Plan* BatchHint);

std::string FormatHudLine(const Envelope& Value);
std::string FormatStatusText(const Report& Value);
std::string ClaimLimit();

} // namespace OUSimPerf
