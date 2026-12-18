#pragma once

// Portable fixed-timestep simulation core (STEP 1 of the advanced sim engine).
// Unifies cadence, soft frame budgets, deterministic step indexing, and a
// fingerprint for inspectable replay. Unreal-free so tools/test_survey_session.cpp
// exercises the same scheduler the game mode pumps.
// This is an optimized sim scheduler — not a finished simulation game,
// not validated multi-physics, and not a physical experiment.

#include <cstdint>
#include <string>
#include <vector>

namespace OUSimCore
{

constexpr float DefaultFixedDtSeconds = 1.f / 60.f;
constexpr int DefaultMaxSubsteps = 8;
// Soft budget for Background systems only (Critical/High always run).
constexpr double DefaultSoftBudgetMicros = 2500.0;
constexpr uint64_t DefaultSeed = 1ull;

enum class Priority
{
    Critical = 0,
    High = 1,
    Normal = 2,
    Background = 3
};

// STEP 4 thread affinity for worker-friendly batching.
enum class Affinity
{
    GameThread = 0,  // Must run serially (authorize / audit / twin)
    Independent = 1  // May share a parallel wave with other Independent systems
};

// Named lanes for Independent systems (distinct lanes → parallel width).
constexpr const char* LaneSerial = "serial";
constexpr const char* LaneEnv = "env";
constexpr const char* LaneBuilder = "builder";
constexpr const char* LaneStream = "stream";
constexpr const char* LaneMesh = "mesh";

const char* ToString(Priority Value);
const char* ToString(Affinity Value);

struct StepContext
{
    uint64_t StepIndex = 0;
    double SimTimeSeconds = 0.0;
    float FixedDtSeconds = DefaultFixedDtSeconds;
    uint64_t Seed = DefaultSeed;
};

using TickFn = void (*)(void* UserData, const StepContext& Ctx);

struct SystemDesc
{
    const char* Id = "";
    Priority PriorityBand = Priority::Normal;
    // Run every N fixed steps (1 = every step). Cadence is the primary LOD lever.
    int PeriodSteps = 1;
    // When true, the system may be skipped if the soft budget is already spent.
    bool bRespectBudget = false;
    // STEP 4: GameThread stays serial; Independent systems share parallel waves.
    Affinity AffinityBand = Affinity::GameThread;
    // Lane name for Independent systems (distinct lanes → parallel width).
    const char* Lane = LaneSerial;
};

struct SystemStats
{
    const char* Id = "";
    Priority PriorityBand = Priority::Normal;
    int PeriodSteps = 1;
    uint64_t RunCount = 0;
    uint64_t SkipCount = 0;
};

struct Telemetry
{
    uint64_t StepIndex = 0;
    double SimTimeSeconds = 0.0;
    double AccumulatorSeconds = 0.0;
    int LastSubsteps = 0;
    int ClampedSubsteps = 0;
    uint64_t SystemsRun = 0;
    uint64_t SystemsSkippedBudget = 0;
    uint64_t SystemsSkippedCadence = 0;
    uint64_t BudgetOverruns = 0;
    uint64_t Fingerprint = 0;
    float FixedDtSeconds = DefaultFixedDtSeconds;
    uint64_t Seed = DefaultSeed;
    // STEP 4 batch planner telemetry (last completed fixed step).
    int LastBatchWaves = 0;
    int LastMaxParallelWidth = 1;
    uint64_t BatchWavesTotal = 0;
    std::string LastInsightsMarker;
};

struct Config
{
    float FixedDtSeconds = DefaultFixedDtSeconds;
    int MaxSubstepsPerPump = DefaultMaxSubsteps;
    double SoftBudgetMicros = DefaultSoftBudgetMicros;
    uint64_t Seed = DefaultSeed;
    // When > 0, budget accounting charges this fixed cost per system run instead of
    // wall-clock time. Keeps tests and replay fingerprints machine-independent.
    double FakeSystemCostMicros = 0.0;
};

// Deterministic mix for step fingerprints (inspectable, not a crypto claim).
uint64_t MixFingerprint(uint64_t State, uint64_t Value);

class Engine
{
public:
    Engine();
    explicit Engine(const Config& InConfig);

    void Reset(uint64_t Seed = DefaultSeed);
    void SetConfig(const Config& InConfig);
    const Config& GetConfig() const { return Cfg; }

    // Registers a subsystem. Ids must be unique. Returns false on duplicate/invalid.
    bool Register(const SystemDesc& Desc, TickFn Fn, void* UserData);
    bool Unregister(const char* Id);
    void ClearSystems();

    // Pump wall/render delta into zero-or-more fixed steps. Returns substeps executed.
    int Pump(float DeltaSeconds);

    // Advance exactly Count fixed steps (tests / deterministic replay).
    void Step(int Count = 1);

    const Telemetry& GetTelemetry() const { return Tele; }
    std::vector<SystemStats> GetSystemStats() const;

    std::string FormatHudLine() const;
    std::string FormatStatusText() const;
    // STEP 4: last batch plan status / Insights marker text.
    std::string FormatBatchStatusText() const;
    std::string GetLastInsightsMarker() const { return Tele.LastInsightsMarker; }

private:
    struct Registered
    {
        SystemDesc Desc;
        TickFn Fn = nullptr;
        void* UserData = nullptr;
        uint64_t RunCount = 0;
        uint64_t SkipCount = 0;
    };

    void AdvanceOneStep();
    void SortSystems();

    Config Cfg;
    Telemetry Tele;
    std::vector<Registered> Systems;
    bool bNeedsSort = false;
    std::string LastBatchStatus;
};

std::string ClaimLimit();

} // namespace OUSimCore
