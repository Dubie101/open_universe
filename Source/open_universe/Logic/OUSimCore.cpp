#include "OUSimCore.h"
#include "OUSimBatch.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <sstream>

namespace OUSimCore
{

namespace
{

bool ValidId(const char* Id)
{
    return Id != nullptr && Id[0] != '\0';
}

int PriorityRank(Priority Value)
{
    return static_cast<int>(Value);
}

} // namespace

const char* ToString(Priority Value)
{
    switch (Value)
    {
    case Priority::Critical:
        return "Critical";
    case Priority::High:
        return "High";
    case Priority::Normal:
        return "Normal";
    case Priority::Background:
        return "Background";
    }
    return "Unknown";
}

const char* ToString(Affinity Value)
{
    switch (Value)
    {
    case Affinity::GameThread:
        return "GameThread";
    case Affinity::Independent:
        return "Independent";
    }
    return "GameThread";
}

uint64_t MixFingerprint(uint64_t State, uint64_t Value)
{
    // SplitMix64-style mix: stable across platforms for identical inputs.
    uint64_t Z = State + Value + 0x9E3779B97F4A7C15ull;
    Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ull;
    Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBull;
    return Z ^ (Z >> 31);
}

Engine::Engine()
    : Engine(Config{})
{
}

Engine::Engine(const Config& InConfig)
{
    SetConfig(InConfig);
    Reset(Cfg.Seed);
}

void Engine::SetConfig(const Config& InConfig)
{
    Cfg = InConfig;
    if (!(Cfg.FixedDtSeconds > 0.f) || !std::isfinite(Cfg.FixedDtSeconds))
    {
        Cfg.FixedDtSeconds = DefaultFixedDtSeconds;
    }
    if (Cfg.MaxSubstepsPerPump < 1)
    {
        Cfg.MaxSubstepsPerPump = 1;
    }
    if (!(Cfg.SoftBudgetMicros > 0.0) || !std::isfinite(Cfg.SoftBudgetMicros))
    {
        Cfg.SoftBudgetMicros = DefaultSoftBudgetMicros;
    }
    Tele.FixedDtSeconds = Cfg.FixedDtSeconds;
    Tele.Seed = Cfg.Seed;
}

void Engine::Reset(uint64_t Seed)
{
    Cfg.Seed = Seed;
    Tele = Telemetry{};
    Tele.FixedDtSeconds = Cfg.FixedDtSeconds;
    Tele.Seed = Cfg.Seed;
    Tele.Fingerprint = MixFingerprint(0, Seed);
    LastBatchStatus.clear();
    for (Registered& Sys : Systems)
    {
        Sys.RunCount = 0;
        Sys.SkipCount = 0;
    }
}

bool Engine::Register(const SystemDesc& Desc, TickFn Fn, void* UserData)
{
    if (!ValidId(Desc.Id) || Fn == nullptr)
    {
        return false;
    }
    if (Desc.PeriodSteps < 1)
    {
        return false;
    }
    for (const Registered& Existing : Systems)
    {
        if (Existing.Desc.Id != nullptr && std::string(Existing.Desc.Id) == Desc.Id)
        {
            return false;
        }
    }

    Registered Entry;
    Entry.Desc = Desc;
    Entry.Fn = Fn;
    Entry.UserData = UserData;
    Systems.push_back(Entry);
    bNeedsSort = true;
    Tele.Fingerprint = MixFingerprint(Tele.Fingerprint, MixFingerprint(static_cast<uint64_t>(Desc.PeriodSteps), static_cast<uint64_t>(PriorityRank(Desc.PriorityBand))));
    return true;
}

bool Engine::Unregister(const char* Id)
{
    if (!ValidId(Id))
    {
        return false;
    }
    const auto It = std::remove_if(Systems.begin(), Systems.end(), [Id](const Registered& Entry) {
        return Entry.Desc.Id != nullptr && std::string(Entry.Desc.Id) == Id;
    });
    if (It == Systems.end())
    {
        return false;
    }
    Systems.erase(It, Systems.end());
    return true;
}

void Engine::ClearSystems()
{
    Systems.clear();
    bNeedsSort = false;
}

void Engine::SortSystems()
{
    std::stable_sort(Systems.begin(), Systems.end(), [](const Registered& A, const Registered& B) {
        const int RankA = PriorityRank(A.Desc.PriorityBand);
        const int RankB = PriorityRank(B.Desc.PriorityBand);
        if (RankA != RankB)
        {
            return RankA < RankB;
        }
        return std::string(A.Desc.Id ? A.Desc.Id : "") < std::string(B.Desc.Id ? B.Desc.Id : "");
    });
    bNeedsSort = false;
}

int Engine::Pump(float DeltaSeconds)
{
    if (!(DeltaSeconds > 0.f) || !std::isfinite(DeltaSeconds))
    {
        Tele.LastSubsteps = 0;
        return 0;
    }

    Tele.AccumulatorSeconds += static_cast<double>(DeltaSeconds);
    int Executed = 0;
    int Clamped = 0;
    while (Tele.AccumulatorSeconds + 1e-12 >= static_cast<double>(Cfg.FixedDtSeconds))
    {
        if (Executed >= Cfg.MaxSubstepsPerPump)
        {
            // Spill remaining accumulator so the next pump can catch up gradually.
            // Cap spill to one max-substeps window to avoid unbounded debt after a stall.
            const double MaxDebt = static_cast<double>(Cfg.FixedDtSeconds) * static_cast<double>(Cfg.MaxSubstepsPerPump);
            if (Tele.AccumulatorSeconds > MaxDebt)
            {
                Tele.AccumulatorSeconds = MaxDebt;
            }
            ++Clamped;
            break;
        }
        Tele.AccumulatorSeconds -= static_cast<double>(Cfg.FixedDtSeconds);
        AdvanceOneStep();
        ++Executed;
    }
    Tele.LastSubsteps = Executed;
    Tele.ClampedSubsteps += Clamped;
    return Executed;
}

void Engine::Step(int Count)
{
    if (Count < 1)
    {
        Tele.LastSubsteps = 0;
        return;
    }
    for (int I = 0; I < Count; ++I)
    {
        AdvanceOneStep();
    }
    Tele.LastSubsteps = Count;
}

void Engine::AdvanceOneStep()
{
    if (bNeedsSort)
    {
        SortSystems();
    }

    ++Tele.StepIndex;
    Tele.SimTimeSeconds = static_cast<double>(Tele.StepIndex) * static_cast<double>(Cfg.FixedDtSeconds);
    Tele.Fingerprint = MixFingerprint(Tele.Fingerprint, Tele.StepIndex);

    StepContext Ctx;
    Ctx.StepIndex = Tele.StepIndex;
    Ctx.SimTimeSeconds = Tele.SimTimeSeconds;
    Ctx.FixedDtSeconds = Cfg.FixedDtSeconds;
    Ctx.Seed = Cfg.Seed;

    // Cadence skips for systems omitted from the batch plan.
    for (Registered& Sys : Systems)
    {
        const int Period = Sys.Desc.PeriodSteps < 1 ? 1 : Sys.Desc.PeriodSteps;
        if ((Tele.StepIndex % static_cast<uint64_t>(Period)) != 0ull)
        {
            ++Sys.SkipCount;
            ++Tele.SystemsSkippedCadence;
        }
    }

    std::vector<OUSimBatch::DescView> Views;
    Views.reserve(Systems.size());
    for (const Registered& Sys : Systems)
    {
        OUSimBatch::DescView View;
        View.Id = Sys.Desc.Id;
        View.PriorityBand = Sys.Desc.PriorityBand;
        View.PeriodSteps = Sys.Desc.PeriodSteps;
        View.bRespectBudget = Sys.Desc.bRespectBudget;
        View.AffinityBand = Sys.Desc.AffinityBand;
        View.Lane = Sys.Desc.Lane;
        Views.push_back(View);
    }

    const OUSimBatch::Plan Plan = OUSimBatch::BuildPlan(Views, Tele.StepIndex);
    Tele.LastBatchWaves = Plan.WaveCount;
    Tele.LastMaxParallelWidth = Plan.MaxParallelWidth;
    Tele.BatchWavesTotal += static_cast<uint64_t>(Plan.WaveCount);
    Tele.LastInsightsMarker = Plan.Waves.empty() ? std::string() : Plan.Waves.front().InsightsLabel;
    LastBatchStatus = OUSimBatch::FormatStatusText(Plan);

    const auto BudgetStart = std::chrono::steady_clock::now();
    double SpentMicros = 0.0;
    bool bOverBudget = false;
    const bool bFakeBudget = Cfg.FakeSystemCostMicros > 0.0;

    for (const OUSimBatch::Wave& Wave : Plan.Waves)
    {
        // Schedule fingerprint is cadence-based (eligible systems), not wall-clock skips.
        for (const OUSimBatch::MemberRef& Member : Wave.Members)
        {
            const uint64_t IdLen = Member.Id != nullptr ? static_cast<uint64_t>(std::char_traits<char>::length(Member.Id)) : 0ull;
            Tele.Fingerprint = MixFingerprint(Tele.Fingerprint, IdLen);
        }

        Tele.LastInsightsMarker = Wave.InsightsLabel;

        if (Wave.bParallel)
        {
            // Modeled parallel wave: charge once (max lane), then run all members
            // that are not individually blocked by a prior overrun when budget-aware.
            if (bFakeBudget)
            {
                SpentMicros += OUSimBatch::ParallelBudgetChargeMicros(Wave.ParallelWidth, Cfg.FakeSystemCostMicros);
            }
            else
            {
                // Wall-clock path still measures sequentially; Insights label records intent.
                (void)BudgetStart;
            }

            for (const OUSimBatch::MemberRef& Member : Wave.Members)
            {
                if (Member.SystemIndex < 0 || Member.SystemIndex >= static_cast<int>(Systems.size()))
                {
                    continue;
                }
                Registered& Sys = Systems[static_cast<std::size_t>(Member.SystemIndex)];
                if (Sys.Desc.bRespectBudget && bOverBudget)
                {
                    ++Sys.SkipCount;
                    ++Tele.SystemsSkippedBudget;
                    continue;
                }
                if (Sys.Fn != nullptr)
                {
                    Sys.Fn(Sys.UserData, Ctx);
                }
                ++Sys.RunCount;
                ++Tele.SystemsRun;
            }

            if (!bFakeBudget)
            {
                SpentMicros = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - BudgetStart).count();
            }
            if (SpentMicros > Cfg.SoftBudgetMicros)
            {
                if (!bOverBudget)
                {
                    ++Tele.BudgetOverruns;
                }
                bOverBudget = true;
            }
            continue;
        }

        // Serial GameThread wave — authorize / audit / twin stay ordered.
        for (const OUSimBatch::MemberRef& Member : Wave.Members)
        {
            if (Member.SystemIndex < 0 || Member.SystemIndex >= static_cast<int>(Systems.size()))
            {
                continue;
            }
            Registered& Sys = Systems[static_cast<std::size_t>(Member.SystemIndex)];
            if (Sys.Desc.bRespectBudget && bOverBudget)
            {
                ++Sys.SkipCount;
                ++Tele.SystemsSkippedBudget;
                continue;
            }
            if (Sys.Fn != nullptr)
            {
                Sys.Fn(Sys.UserData, Ctx);
            }
            ++Sys.RunCount;
            ++Tele.SystemsRun;

            if (bFakeBudget)
            {
                SpentMicros += Cfg.FakeSystemCostMicros;
            }
            else
            {
                SpentMicros = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - BudgetStart).count();
            }
            if (SpentMicros > Cfg.SoftBudgetMicros)
            {
                if (!bOverBudget)
                {
                    ++Tele.BudgetOverruns;
                }
                bOverBudget = true;
            }
        }
    }
}

std::vector<SystemStats> Engine::GetSystemStats() const
{
    std::vector<SystemStats> Out;
    Out.reserve(Systems.size());
    for (const Registered& Sys : Systems)
    {
        SystemStats Row;
        Row.Id = Sys.Desc.Id;
        Row.PriorityBand = Sys.Desc.PriorityBand;
        Row.PeriodSteps = Sys.Desc.PeriodSteps;
        Row.RunCount = Sys.RunCount;
        Row.SkipCount = Sys.SkipCount;
        Out.push_back(Row);
    }
    return Out;
}

std::string Engine::FormatHudLine() const
{
    std::ostringstream Oss;
    Oss << "SIM step " << Tele.StepIndex
        << " t=" << Tele.SimTimeSeconds
        << "s dt=" << Cfg.FixedDtSeconds
        << "s sub=" << Tele.LastSubsteps
        << " batch=" << Tele.LastBatchWaves
        << "x" << Tele.LastMaxParallelWidth
        << " fp=" << std::hex << Tele.Fingerprint << std::dec;
    return Oss.str();
}

std::string Engine::FormatBatchStatusText() const
{
    if (!LastBatchStatus.empty())
    {
        return LastBatchStatus;
    }
    return std::string("SIM BATCHES (STEP 4)\n  (no step yet)\n  ") + OUSimBatch::ClaimLimit() + "\n";
}

std::string Engine::FormatStatusText() const
{
    std::ostringstream Oss;
    Oss << "SIM CORE (STEP 1+4)\n"
        << "  Fixed dt: " << Cfg.FixedDtSeconds << " s\n"
        << "  Step: " << Tele.StepIndex << "  sim time: " << Tele.SimTimeSeconds << " s\n"
        << "  Last substeps: " << Tele.LastSubsteps
        << "  clamped pumps: " << Tele.ClampedSubsteps << "\n"
        << "  Systems run: " << Tele.SystemsRun
        << "  skipped cadence: " << Tele.SystemsSkippedCadence
        << "  skipped budget: " << Tele.SystemsSkippedBudget << "\n"
        << "  Budget overruns: " << Tele.BudgetOverruns
        << "  soft budget: " << Cfg.SoftBudgetMicros << " us\n"
        << "  Batches: waves=" << Tele.LastBatchWaves
        << " width=" << Tele.LastMaxParallelWidth
        << " totalWaves=" << Tele.BatchWavesTotal << "\n"
        << "  Insights: " << (Tele.LastInsightsMarker.empty() ? "(none)" : Tele.LastInsightsMarker) << "\n"
        << "  Seed: " << Tele.Seed
        << "  fingerprint: " << std::hex << Tele.Fingerprint << std::dec << "\n"
        << "  Systems:\n";
    for (const Registered& Sys : Systems)
    {
        Oss << "    - " << (Sys.Desc.Id ? Sys.Desc.Id : "(unnamed)")
            << " [" << ToString(Sys.Desc.PriorityBand) << "]"
            << " " << ToString(Sys.Desc.AffinityBand)
            << " lane=" << (Sys.Desc.Lane ? Sys.Desc.Lane : LaneSerial)
            << " period=" << Sys.Desc.PeriodSteps
            << " run=" << Sys.RunCount
            << " skip=" << Sys.SkipCount
            << (Sys.Desc.bRespectBudget ? " budget-aware" : "")
            << "\n";
    }
    Oss << ClaimLimit() << "\n"
        << OUSimBatch::ClaimLimit();
    return Oss.str();
}

std::string ClaimLimit()
{
    return "Sim core claims: fixed-timestep scheduler with cadence LOD and soft budgets. "
           "not a finished simulation game, not validated multi-physics, not a physical experiment.";
}

} // namespace OUSimCore
