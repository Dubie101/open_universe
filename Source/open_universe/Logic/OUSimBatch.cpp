#include "OUSimBatch.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <sstream>

namespace OUSimBatch
{

namespace
{

int PriorityRank(OUSimCore::Priority Value)
{
    return static_cast<int>(Value);
}

bool CadenceEligible(const DescView& Desc, uint64_t StepIndex)
{
    const int Period = Desc.PeriodSteps < 1 ? 1 : Desc.PeriodSteps;
    return (StepIndex % static_cast<uint64_t>(Period)) == 0ull;
}

const char* SafeLane(const char* Lane)
{
    return (Lane != nullptr && Lane[0] != '\0') ? Lane : OUSimCore::LaneSerial;
}

const char* SafeId(const char* Id)
{
    return (Id != nullptr && Id[0] != '\0') ? Id : "(unnamed)";
}

} // namespace

Plan BuildPlan(const std::vector<DescView>& Systems, uint64_t StepIndex)
{
    Plan Out;
    Out.StepIndex = StepIndex;

    struct Indexed
    {
        int Index = 0;
        DescView Desc;
    };
    std::vector<Indexed> Eligible;
    Eligible.reserve(Systems.size());
    for (int I = 0; I < static_cast<int>(Systems.size()); ++I)
    {
        if (!CadenceEligible(Systems[static_cast<std::size_t>(I)], StepIndex))
        {
            continue;
        }
        Indexed Row;
        Row.Index = I;
        Row.Desc = Systems[static_cast<std::size_t>(I)];
        if (Row.Desc.AffinityBand == Affinity::Independent)
        {
            ++Out.IndependentEligible;
        }
        else
        {
            ++Out.SerialEligible;
        }
        Eligible.push_back(Row);
    }

    std::stable_sort(Eligible.begin(), Eligible.end(), [](const Indexed& A, const Indexed& B) {
        const int PA = PriorityRank(A.Desc.PriorityBand);
        const int PB = PriorityRank(B.Desc.PriorityBand);
        if (PA != PB)
        {
            return PA < PB;
        }
        // GameThread before Independent within a priority band.
        const int AA = static_cast<int>(A.Desc.AffinityBand);
        const int AB = static_cast<int>(B.Desc.AffinityBand);
        if (AA != AB)
        {
            return AA < AB;
        }
        const int Cmp = std::strcmp(SafeId(A.Desc.Id), SafeId(B.Desc.Id));
        if (Cmp != 0)
        {
            return Cmp < 0;
        }
        return A.Index < B.Index;
    });

    auto PushMember = [](Wave& Target, const Indexed& Row) {
        MemberRef Member;
        Member.SystemIndex = Row.Index;
        Member.Id = SafeId(Row.Desc.Id);
        Member.PriorityBand = Row.Desc.PriorityBand;
        Member.AffinityBand = Row.Desc.AffinityBand;
        Member.Lane = SafeLane(Row.Desc.Lane);
        Member.bRespectBudget = Row.Desc.bRespectBudget;
        Member.bCadenceEligible = true;
        Target.Members.push_back(Member);
    };

    std::size_t Cursor = 0;
    while (Cursor < Eligible.size())
    {
        const OUSimCore::Priority Band = Eligible[Cursor].Desc.PriorityBand;

        Wave SerialWave;
        SerialWave.bParallel = false;
        SerialWave.ParallelWidth = 1;
        while (Cursor < Eligible.size()
            && Eligible[Cursor].Desc.PriorityBand == Band
            && Eligible[Cursor].Desc.AffinityBand == Affinity::GameThread)
        {
            PushMember(SerialWave, Eligible[Cursor]);
            ++Cursor;
        }
        if (!SerialWave.Members.empty())
        {
            SerialWave.InsightsLabel = FormatInsightsMarker(SerialWave);
            Out.Waves.push_back(SerialWave);
        }

        // One Independent wave per priority band: distinct lanes are parallel width.
        Wave ParallelWave;
        ParallelWave.bParallel = true;
        std::map<std::string, int> LaneCounts;
        while (Cursor < Eligible.size()
            && Eligible[Cursor].Desc.PriorityBand == Band
            && Eligible[Cursor].Desc.AffinityBand == Affinity::Independent)
        {
            PushMember(ParallelWave, Eligible[Cursor]);
            ++LaneCounts[SafeLane(Eligible[Cursor].Desc.Lane)];
            ++Cursor;
        }
        if (!ParallelWave.Members.empty())
        {
            ParallelWave.ParallelWidth = static_cast<int>(LaneCounts.size());
            if (ParallelWave.ParallelWidth < 1)
            {
                ParallelWave.ParallelWidth = 1;
            }
            ParallelWave.InsightsLabel = FormatInsightsMarker(ParallelWave);
            if (ParallelWave.ParallelWidth > Out.MaxParallelWidth)
            {
                Out.MaxParallelWidth = ParallelWave.ParallelWidth;
            }
            Out.Waves.push_back(ParallelWave);
        }
    }

    Out.WaveCount = static_cast<int>(Out.Waves.size());
    std::ostringstream Oss;
    Oss << "batches step=" << StepIndex
        << " waves=" << Out.WaveCount
        << " serial=" << Out.SerialEligible
        << " independent=" << Out.IndependentEligible
        << " width=" << Out.MaxParallelWidth;
    Out.Summary = Oss.str();
    return Out;
}

std::string FormatHudLine(const Plan& Value)
{
    std::ostringstream Oss;
    Oss << "BATCH waves=" << Value.WaveCount
        << " width=" << Value.MaxParallelWidth
        << " ind=" << Value.IndependentEligible
        << " serial=" << Value.SerialEligible;
    return Oss.str();
}

std::string FormatStatusText(const Plan& Value)
{
    std::ostringstream Oss;
    Oss << "SIM BATCHES (STEP 4)\n"
        << "  " << Value.Summary << "\n"
        << "  GameThread stays serial (authorize/audit). Independent lanes share a wave.\n"
        << "  " << ClaimLimit() << "\n";
    int Listed = 0;
    for (const Wave& W : Value.Waves)
    {
        Oss << "    wave " << (W.bParallel ? "parallel" : "serial")
            << " width=" << W.ParallelWidth
            << " members=" << W.Members.size()
            << " marker=" << W.InsightsLabel << "\n";
        for (const MemberRef& M : W.Members)
        {
            Oss << "      - " << M.Id
                << " [" << OUSimCore::ToString(M.PriorityBand) << "]"
                << " " << OUSimCore::ToString(M.AffinityBand)
                << " lane=" << M.Lane
                << (M.bRespectBudget ? " budget-aware" : "")
                << "\n";
            ++Listed;
            if (Listed >= 16)
            {
                break;
            }
        }
        if (Listed >= 16)
        {
            break;
        }
    }
    return Oss.str();
}

std::string FormatInsightsMarker(const Wave& Value)
{
    // Literal prefixes keep claim-check needles and UE Insights filters aligned.
    static constexpr const char* kParallelPrefix = "OUSim/Parallel";
    static constexpr const char* kSerialPrefix = "OUSim/Serial";
    std::ostringstream Oss;
    Oss << (Value.bParallel ? kParallelPrefix : kSerialPrefix)
        << "/w" << Value.ParallelWidth
        << "/n" << Value.Members.size();
    if (!Value.Members.empty())
    {
        Oss << "/" << Value.Members.front().Id;
    }
    return Oss.str();
}

std::string ClaimLimit()
{
    return "Sim batch claims: worker-friendly Independent lane partitions with serial GameThread "
           "for authorize-before-act and audit. Execution order stays deterministic for fingerprints; "
           "parallel width charges soft budget as a modeled wave. not a multithreaded runtime, "
           "not a finished product, not a physical experiment.";
}

double ParallelBudgetChargeMicros(int ParallelWidth, double PerSystemMicros)
{
    (void)ParallelWidth;
    if (!(PerSystemMicros > 0.0))
    {
        return 0.0;
    }
    // Modeled wall time for an Independent wave = max lane cost.
    // With one system per lane and uniform FakeSystemCost, that is one charge.
    return PerSystemMicros;
}

} // namespace OUSimBatch
