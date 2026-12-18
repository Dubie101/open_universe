#include "OUSimPerf.h"

#include <sstream>

namespace OUSimPerf
{

namespace
{

void NoopTick(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)UserData;
    (void)Ctx;
}

} // namespace

Envelope StressGrid(int GridDim, double SoftBudgetMicros, double FakeCostMicros)
{
    Envelope Out;
    Out.GridDim = GridDim < 1 ? 1 : GridDim;
    Out.TileCount = Out.GridDim * Out.GridDim;
    Out.SoftBudgetMicros = SoftBudgetMicros;

    const OUInterest::Focus Focus = OUInterest::MakeFocus(Out.GridDim / 2, Out.GridDim / 2, true);
    const OUInterest::Snapshot Interest = OUInterest::BuildSnapshot(Focus, Out.GridDim);
    Out.NearCount = Interest.NearCount;
    Out.MidCount = Interest.MidCount;
    Out.FarCount = Interest.FarCount;
    Out.StreamCandidates = Interest.StreamCandidates;

    OUSimCore::Config Cfg;
    Cfg.FixedDtSeconds = OUSimCore::DefaultFixedDtSeconds;
    Cfg.SoftBudgetMicros = SoftBudgetMicros;
    Cfg.FakeSystemCostMicros = FakeCostMicros;
    Cfg.Seed = 0x53544550ull + static_cast<uint64_t>(Out.GridDim); // "STEP" + dim
    OUSimCore::Engine Engine(Cfg);

    OUSimCore::SystemDesc Twin;
    Twin.Id = "twin.contact";
    Twin.PriorityBand = OUSimCore::Priority::High;
    Twin.PeriodSteps = 1;
    Twin.AffinityBand = OUSimCore::Affinity::GameThread;

    OUSimCore::SystemDesc Env;
    Env.Id = "env.passive";
    Env.PriorityBand = OUSimCore::Priority::High;
    Env.PeriodSteps = 1;
    Env.AffinityBand = OUSimCore::Affinity::Independent;
    Env.Lane = OUSimCore::LaneEnv;

    OUSimCore::SystemDesc Builder;
    Builder.Id = "builder.agent";
    Builder.PriorityBand = OUSimCore::Priority::Normal;
    Builder.PeriodSteps = 1;
    Builder.bRespectBudget = true;
    Builder.AffinityBand = OUSimCore::Affinity::Independent;
    Builder.Lane = OUSimCore::LaneBuilder;

    OUSimCore::SystemDesc Stream;
    Stream.Id = "voxel.stream";
    Stream.PriorityBand = OUSimCore::Priority::Background;
    Stream.PeriodSteps = 1;
    Stream.bRespectBudget = true;
    Stream.AffinityBand = OUSimCore::Affinity::Independent;
    Stream.Lane = OUSimCore::LaneStream;

    OUSimCore::SystemDesc Mesh;
    Mesh.Id = "mesh.budget";
    Mesh.PriorityBand = OUSimCore::Priority::Background;
    Mesh.PeriodSteps = 1;
    Mesh.bRespectBudget = true;
    Mesh.AffinityBand = OUSimCore::Affinity::Independent;
    Mesh.Lane = OUSimCore::LaneMesh;

    Engine.Register(Twin, &NoopTick, nullptr);
    Engine.Register(Env, &NoopTick, nullptr);
    Engine.Register(Builder, &NoopTick, nullptr);
    Engine.Register(Stream, &NoopTick, nullptr);
    Engine.Register(Mesh, &NoopTick, nullptr);
    Engine.Step(1);

    const OUSimCore::Telemetry& Tele = Engine.GetTelemetry();
    Out.BatchWaves = Tele.LastBatchWaves;
    Out.MaxParallelWidth = Tele.LastMaxParallelWidth;
    Out.SystemsRun = Tele.SystemsRun;
    Out.SystemsSkippedBudget = Tele.SystemsSkippedBudget;
    Out.BudgetOverruns = Tele.BudgetOverruns;
    Out.Fingerprint = Tele.Fingerprint;
    Out.bWithinBudget = Tele.SystemsSkippedBudget == 0ull;

    std::ostringstream Oss;
    Oss << "grid=" << Out.GridDim << "x" << Out.GridDim
        << " tiles=" << Out.TileCount
        << " stream=" << Out.StreamCandidates
        << " waves=" << Out.BatchWaves
        << " width=" << Out.MaxParallelWidth
        << " run=" << Out.SystemsRun
        << " skipBudget=" << Out.SystemsSkippedBudget
        << (Out.bWithinBudget ? " OK" : " OVER");
    Out.Summary = Oss.str();
    return Out;
}

Report BuildDefaultReport()
{
    Report Out;
    Out.Envelopes.push_back(StressGrid(DefaultPlayGridDim));
    Out.Envelopes.push_back(StressGrid(StressGridDimA));
    Out.Envelopes.push_back(StressGrid(StressGridDimB));
    Out.StatusText = FormatStatusText(Out);
    return Out;
}

std::string FormatPackagedTelemetry(
    const OUSimCore::Telemetry& Tele,
    const OUInterest::Snapshot* Interest,
    const OUSimBatch::Plan* BatchHint)
{
    std::ostringstream Oss;
    Oss << "PACKAGED SIM TELEMETRY\n"
        << "  step=" << Tele.StepIndex
        << " t=" << Tele.SimTimeSeconds << "s"
        << " fp=" << std::hex << Tele.Fingerprint << std::dec << "\n"
        << "  run=" << Tele.SystemsRun
        << " skipCadence=" << Tele.SystemsSkippedCadence
        << " skipBudget=" << Tele.SystemsSkippedBudget
        << " overruns=" << Tele.BudgetOverruns << "\n"
        << "  batches waves=" << Tele.LastBatchWaves
        << " width=" << Tele.LastMaxParallelWidth
        << " marker=" << (Tele.LastInsightsMarker.empty() ? "(none)" : Tele.LastInsightsMarker) << "\n";
    if (Interest != nullptr)
    {
        Oss << "  " << OUInterest::FormatHudLine(*Interest) << "\n";
    }
    if (BatchHint != nullptr)
    {
        Oss << "  " << OUSimBatch::FormatHudLine(*BatchHint) << "\n";
    }
    Oss << "  " << ClaimLimit() << "\n";
    return Oss.str();
}

std::string FormatHudLine(const Envelope& Value)
{
    std::ostringstream Oss;
    Oss << "PERF " << Value.GridDim << "x" << Value.GridDim
        << (Value.bWithinBudget ? " OK" : " OVER")
        << " stream=" << Value.StreamCandidates
        << " w=" << Value.MaxParallelWidth;
    return Oss.str();
}

std::string FormatStatusText(const Report& Value)
{
    std::ostringstream Oss;
    Oss << "SIM PERF ENVELOPES (STEP 6)\n"
        << "  Soft budget " << StressSoftBudgetMicros << " us; FakeSystemCost "
        << StressFakeCostMicros << " us/system (portable harness).\n"
        << "  Play default " << DefaultPlayGridDim << "x" << DefaultPlayGridDim
        << "; stress " << StressGridDimA << "x" << StressGridDimA
        << " and " << StressGridDimB << "x" << StressGridDimB << ".\n";
    for (const Envelope& Env : Value.Envelopes)
    {
        Oss << "    - " << Env.Summary << "\n";
    }
    Oss << "  " << ClaimLimit() << "\n";
    return Oss.str();
}

std::string ClaimLimit()
{
    return "Sim perf claims: portable stress envelopes and packaged telemetry labels. "
           "not a finished product, not a platform benchmark guarantee, not a physical experiment.";
}

} // namespace OUSimPerf
