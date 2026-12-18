#include "OULogic.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace OULogic
{
namespace
{

std::string JsonEscape(const std::string& Value)
{
    std::string Out;
    Out.reserve(Value.size() + 8);
    for (const char Char : Value)
    {
        switch (Char)
        {
        case '\\':
            Out += "\\\\";
            break;
        case '"':
            Out += "\\\"";
            break;
        case '\n':
            Out += "\\n";
            break;
        case '\r':
            Out += "\\r";
            break;
        case '\t':
            Out += "\\t";
            break;
        default:
            Out += Char;
            break;
        }
    }
    return Out;
}

std::string JoinLabels(const std::vector<std::string>& Labels)
{
    if (Labels.empty())
    {
        return "none recorded";
    }
    std::ostringstream Stream;
    for (std::size_t Index = 0; Index < Labels.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ", ";
        }
        Stream << (Labels[Index].empty() ? "unnamed source" : Labels[Index]);
    }
    return Stream.str();
}

std::string FormatFixed(double Value, int Precision)
{
    std::ostringstream Stream;
    Stream << std::fixed << std::setprecision(Precision) << Value;
    return Stream.str();
}

std::string TileLabel(int X, int Y, int Zoom)
{
    std::ostringstream Stream;
    Stream << "z" << Zoom << "/x" << X << "/y" << Y;
    return Stream.str();
}

bool SameTile(const TileRecord& Tile, int X, int Y, int Zoom)
{
    return Tile.ObservationData.TileX == X && Tile.ObservationData.TileY == Y && Tile.ObservationData.Zoom == Zoom;
}

std::string TranscriptOf(const std::vector<Line>& Lines)
{
    std::ostringstream Stream;
    for (const Line& Item : Lines)
    {
        Stream << "[" << ToString(Item.Kind) << "] " << Item.Text << "\n";
    }
    return Stream.str();
}

class StepClock final : public IClock
{
public:
    std::string Now() override
    {
        ++Step;
        return "sim-" + std::to_string(Step);
    }

private:
    int Step = 0;
};

} // namespace

const char* ToString(LineKind Kind)
{
    switch (Kind)
    {
    case LineKind::Observation:
        return "Observation";
    case LineKind::Interpretation:
        return "Interpretation";
    case LineKind::Uncertainty:
        return "Uncertainty";
    case LineKind::Proposal:
        return "Proposal";
    case LineKind::Limit:
        return "Limit";
    case LineKind::Acknowledgement:
        return "Acknowledgement";
    case LineKind::System:
        return "System";
    }
    return "System";
}

const char* ToString(ProposalKind Kind)
{
    switch (Kind)
    {
    case ProposalKind::None:
        return "None";
    case ProposalKind::LoadRegion:
        return "LoadRegion";
    case ProposalKind::PreserveAnomaly:
        return "PreserveAnomaly";
    case ProposalKind::DeployPhysicsProbe:
        return "DeployPhysicsProbe";
    case ProposalKind::EstablishFieldFacility:
        return "EstablishFieldFacility";
    case ProposalKind::FileResearchHypothesis:
        return "FileResearchHypothesis";
    case ProposalKind::CommitModularPart:
        return "CommitModularPart";
    case ProposalKind::EstablishModularPart:
        return "EstablishModularPart";
    case ProposalKind::RecordReplicationNote:
        return "RecordReplicationNote";
    case ProposalKind::MountPartOnFacility:
        return "MountPartOnFacility";
    case ProposalKind::RunExperimentRecipe:
        return "RunExperimentRecipe";
    case ProposalKind::ContributeScanDetail:
        return "ContributeScanDetail";
    case ProposalKind::MergeCommunityPack:
        return "MergeCommunityPack";
    case ProposalKind::ExportMesh:
        return "ExportMesh";
    case ProposalKind::RebuildVolume:
        return "RebuildVolume";
    case ProposalKind::FileFieldReport:
        return "FileFieldReport";
    }
    return "None";
}

const char* AssistantName()
{
    return "Iona";
}

const char* AuthorizationPhrase()
{
    return "This will not run unless you authorize it.";
}

bool IsConsequential(ProposalKind Kind)
{
    return Kind != ProposalKind::None;
}

std::string AuditRecord::ToJson() const
{
    std::ostringstream Stream;
    Stream << "{\"sequence\":" << Sequence
           << ",\"time\":\"" << JsonEscape(TimeUtc) << "\""
           << ",\"session\":\"" << JsonEscape(SessionId) << "\""
           << ",\"actor\":\"" << JsonEscape(Actor) << "\""
           << ",\"action\":\"" << JsonEscape(Action) << "\""
           << ",\"subject\":\"" << JsonEscape(Subject) << "\""
           << ",\"detail\":\"" << JsonEscape(Detail) << "\""
           << ",\"consequential\":" << (bConsequential ? "true" : "false")
           << ",\"authorized\":" << (bAuthorized ? "true" : "false")
           << ",\"fingerprint\":\"" << JsonEscape(Fingerprint) << "\"}";
    return Stream.str();
}

HeightStats ComputeHeightStats(const std::vector<float>& Values)
{
    HeightStats Stats;
    double Sum = 0.0;
    for (const float Value : Values)
    {
        if (!std::isfinite(Value))
        {
            ++Stats.NonFinite;
            continue;
        }
        if (Stats.Count == 0)
        {
            Stats.MinHeight = Value;
            Stats.MaxHeight = Value;
        }
        else
        {
            Stats.MinHeight = Value < Stats.MinHeight ? Value : Stats.MinHeight;
            Stats.MaxHeight = Value > Stats.MaxHeight ? Value : Stats.MaxHeight;
        }
        Sum += static_cast<double>(Value);
        ++Stats.Count;
    }
    if (Stats.Count <= 0)
    {
        return Stats;
    }
    const double Mean = Sum / static_cast<double>(Stats.Count);
    double SquareSum = 0.0;
    for (const float Value : Values)
    {
        if (!std::isfinite(Value))
        {
            continue;
        }
        const double Delta = static_cast<double>(Value) - Mean;
        SquareSum += Delta * Delta;
    }
    Stats.MeanHeight = static_cast<float>(Mean);
    Stats.StdDev = static_cast<float>(std::sqrt(SquareSum / static_cast<double>(Stats.Count)));
    Stats.bValid = true;
    return Stats;
}

float NormalizedMeanAbsoluteDifference(const std::vector<float>& Left, const std::vector<float>& Right)
{
    if (Left.empty() || Left.size() != Right.size())
    {
        return -1.f;
    }
    const HeightStats LeftStats = ComputeHeightStats(Left);
    const HeightStats RightStats = ComputeHeightStats(Right);
    if (!LeftStats.bValid || !RightStats.bValid || LeftStats.Count != static_cast<int>(Left.size()))
    {
        return -1.f;
    }
    const float LeftSpan = LeftStats.MaxHeight - LeftStats.MinHeight;
    const float RightSpan = RightStats.MaxHeight - RightStats.MinHeight;
    const float LeftRange = LeftSpan > 0.001f ? LeftSpan : 0.001f;
    const float RightRange = RightSpan > 0.001f ? RightSpan : 0.001f;
    double Sum = 0.0;
    for (std::size_t Index = 0; Index < Left.size(); ++Index)
    {
        if (!std::isfinite(Left[Index]) || !std::isfinite(Right[Index]))
        {
            return -1.f;
        }
        const float LeftNorm = (Left[Index] - LeftStats.MinHeight) / LeftRange;
        const float RightNorm = (Right[Index] - RightStats.MinHeight) / RightRange;
        const float Delta = LeftNorm - RightNorm;
        Sum += Delta < 0.f ? -static_cast<double>(Delta) : static_cast<double>(Delta);
    }
    return static_cast<float>(Sum / static_cast<double>(Left.size()));
}

std::string FingerprintOf(const std::string& Text)
{
    std::uint32_t Hash = 2166136261u;
    for (const unsigned char Char : Text)
    {
        Hash ^= static_cast<std::uint32_t>(Char);
        Hash *= 16777619u;
    }
    std::ostringstream Stream;
    Stream << std::hex << std::setw(8) << std::setfill('0') << Hash;
    return Stream.str();
}

std::string CanonicalObservation(const Observation& Obs)
{
    std::ostringstream Stream;
    Stream << std::fixed << std::setprecision(3);
    Stream << "tile=" << Obs.TileX << "," << Obs.TileY << "," << Obs.Zoom
           << ";samples=" << Obs.SampleCount
           << ";min=" << Obs.MinHeight
           << ";max=" << Obs.MaxHeight
           << ";mean=" << Obs.MeanHeight
           << ";std=" << Obs.StdDev
           << ";disagreement=" << Obs.SourceDisagreement
           << ";validated=" << (Obs.bValidatedSensor ? 1 : 0)
           << ";harness=" << (Obs.bHarnessArtifact ? 1 : 0)
           << ";platform=" << Obs.PlatformLabel
           << ";weather=" << Obs.WeatherLabel
           << ";uncertainty=" << Obs.EstimatedUncertaintyMeters
           << ";sample_scale=" << Obs.SamplingConfidenceScale
           << ";pass=" << Obs.PassCount
           << ";footprint=" << Obs.FootprintMeters
           << ";sources=" << JoinLabels(Obs.SourceLabels)
           << ";notes=" << Obs.MeasurementNotes;
    return Stream.str();
}

std::string DescribeObservation(const Observation& Obs)
{
    std::ostringstream Stream;
    Stream << std::fixed << std::setprecision(2);
    Stream << "Observation: tile " << TileLabel(Obs.TileX, Obs.TileY, Obs.Zoom)
           << " CRS " << (Obs.Crs.empty() ? "unspecified" : Obs.Crs) << ". ";
    if (Obs.SampleCount <= 0)
    {
        Stream << "No height samples. I will not invent a mean or a range. ";
    }
    else
    {
        Stream << Obs.SampleCount << " height samples. Min " << Obs.MinHeight
               << " m, max " << Obs.MaxHeight
               << " m, mean " << Obs.MeanHeight
               << " m, population stddev " << Obs.StdDev << " m. ";
    }
    Stream << "Sources: " << JoinLabels(Obs.SourceLabels) << ". ";
    if (Obs.SourceDisagreement < 0.f)
    {
        Stream << "Source disagreement not computed. ";
    }
    else
    {
        Stream << "Normalized source disagreement " << Obs.SourceDisagreement << ". ";
    }
    Stream << "Load " << std::setprecision(3) << Obs.LoadSeconds << " s. ";
    if (!Obs.PlatformLabel.empty() || Obs.EstimatedUncertaintyMeters >= 0.f)
    {
        Stream << "Sampling platform " << (Obs.PlatformLabel.empty() ? "unspecified" : Obs.PlatformLabel)
               << ", weather label " << (Obs.WeatherLabel.empty() ? "unspecified" : Obs.WeatherLabel)
               << ", pass " << Obs.PassCount;
        if (Obs.EstimatedUncertaintyMeters >= 0.f)
        {
            Stream << ", estimated uncertainty " << std::setprecision(2) << Obs.EstimatedUncertaintyMeters << " m"
                   << ", confidence scale " << Obs.SamplingConfidenceScale;
        }
        Stream << ". ";
    }
    if (!Obs.MeasurementNotes.empty())
    {
        Stream << "Notes: " << Obs.MeasurementNotes << " ";
    }
    if (Obs.bHarnessArtifact)
    {
        Stream << "Harness artifact flag is set.";
    }
    return Stream.str();
}

Interpretation Interpret(const Observation& Obs)
{
    Interpretation Out;
    if (Obs.SampleCount <= 0)
    {
        Out.TerrainClass = "unmeasured";
        Out.Confidence = 0.f;
        Out.bAnomalyCandidate = false;
        Out.Text = "No interpretation. There is no measurement to interpret.";
        Out.Uncertainty = "Missing samples are not zeros. I will not invent heights.";
        return Out;
    }

    if (Obs.bHarnessArtifact)
    {
        Out.TerrainClass = "labeled calibration spike";
        Out.Confidence = Obs.bValidatedSensor ? 0.9f : SurveySession::ConfidenceCapUnvalidated;
        Out.bAnomalyCandidate = false;
        Out.Text = "Interpretation: labeled harness artifact. The calibration spike flag is set, so this is not a field anomaly and not a discovery.";
        Out.Uncertainty = "Uncertainty: the spike is explained by the harness flag. The height numbers are still only as good as the samples.";
        if (!Obs.bValidatedSensor)
        {
            Out.Uncertainty += " These samples are not marked as a validated sensor read. Confidence is capped.";
        }
        return Out;
    }

    const float Range = Obs.MaxHeight - Obs.MinHeight;
    const bool bDisagreement = Obs.SourceDisagreement >= SurveySession::DisagreementAnomaly;
    const bool bWild = Obs.StdDev >= SurveySession::StdDevAnomaly && Range >= SurveySession::RangeAnomaly;
    Out.bAnomalyCandidate = bDisagreement || bWild;

    if (Range < 3.f)
    {
        Out.TerrainClass = "plain";
        Out.Confidence = 0.70f;
    }
    else if (Range < 12.f)
    {
        Out.TerrainClass = "slope";
        Out.Confidence = 0.55f;
    }
    else if (Obs.MeanHeight > 25.f && Range < 20.f)
    {
        Out.TerrainClass = "ridge";
        Out.Confidence = 0.50f;
    }
    else
    {
        Out.TerrainClass = "varied relief";
        Out.Confidence = 0.40f;
    }
    if (Out.bAnomalyCandidate)
    {
        Out.Confidence = Out.Confidence < 0.35f ? Out.Confidence : 0.35f;
    }
    if (!Obs.bValidatedSensor && Out.Confidence > SurveySession::ConfidenceCapUnvalidated)
    {
        Out.Confidence = SurveySession::ConfidenceCapUnvalidated;
    }
    if (Obs.EstimatedUncertaintyMeters >= 0.f && Obs.SamplingConfidenceScale > 0.f)
    {
        Out.Confidence = Out.Confidence * std::clamp(Obs.SamplingConfidenceScale, 0.35f, 1.f);
        if (!Obs.bValidatedSensor && Out.Confidence > SurveySession::ConfidenceCapUnvalidated)
        {
            Out.Confidence = SurveySession::ConfidenceCapUnvalidated;
        }
    }

    std::ostringstream Text;
    Text << std::fixed << std::setprecision(2);
    Text << "Interpretation: I read this as " << Out.TerrainClass
         << ". Confidence " << Out.Confidence
         << ". This is an interpretation, not a measurement.";
    if (Out.bAnomalyCandidate)
    {
        Text << " Unresolved anomaly candidate. This is not a discovery. Preserve the disagreement rather than smoothing it away.";
    }
    Out.Text = Text.str();

    std::ostringstream Uncertainty;
    Uncertainty << std::fixed << std::setprecision(2);
    Uncertainty << "Uncertainty: confidence is " << Out.Confidence << ".";
    if (!Obs.bValidatedSensor)
    {
        Uncertainty << " These samples are not marked as a validated sensor read. Confidence is capped. A precise-looking number is not a validated result.";
    }
    if (Obs.EstimatedUncertaintyMeters >= 0.f)
    {
        Uncertainty << " Sampling model estimates ~" << Obs.EstimatedUncertaintyMeters
                    << " m uncertainty (" << (Obs.PlatformLabel.empty() ? "platform unspecified" : Obs.PlatformLabel)
                    << ", weather " << (Obs.WeatherLabel.empty() ? "unspecified" : Obs.WeatherLabel)
                    << ", pass " << Obs.PassCount
                    << ", scale " << Obs.SamplingConfidenceScale << ").";
    }
    if (Obs.SourceDisagreement < 0.f)
    {
        Uncertainty << " Source disagreement was not computed.";
    }
    else
    {
        Uncertainty << " Normalized source disagreement is " << Obs.SourceDisagreement << ".";
    }
    Out.Uncertainty = Uncertainty.str();
    return Out;
}

std::vector<Observation> BuildScriptedSurveyTiles()
{
    std::vector<Observation> Tiles;
    auto Add = [&Tiles](int X, int Y, int Samples, float MinHeight, float MaxHeight, float Mean, float StdDev, float Disagreement, bool bHarness, const char* Notes) {
        Observation Obs;
        Obs.TileX = X;
        Obs.TileY = Y;
        Obs.Zoom = 0;
        Obs.Crs = "EPSG:3857";
        Obs.SourceLabels.push_back("Elevation fixture");
        Obs.SourceLabels.push_back("Satellite fixture");
        Obs.SampleCount = Samples;
        Obs.MinHeight = MinHeight;
        Obs.MaxHeight = MaxHeight;
        Obs.MeanHeight = Mean;
        Obs.StdDev = StdDev;
        Obs.SourceDisagreement = Disagreement;
        Obs.bValidatedSensor = false;
        Obs.bHarnessArtifact = bHarness;
        Obs.LoadSeconds = 0.01;
        Obs.MeasurementNotes = Notes;
        Tiles.push_back(Obs);
    };

    Add(0, 0, 256, 10.0f, 11.2f, 10.5f, 0.3f, 0.05f, false, "synthetic session fixture, plain");
    Add(1, 1, 256, 4.0f, 40.0f, 16.0f, 11.0f, 0.62f, false, "synthetic session fixture, sources disagree, no harness flag");
    Add(2, 1, 0, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, false, "synthetic session fixture, source returned no samples");
    Add(1, 0, 256, 8.0f, 18.0f, 13.0f, 3.0f, 0.12f, false, "synthetic session fixture, slope");
    Add(2, 0, 256, 22.0f, 28.0f, 26.0f, 1.5f, 0.10f, false, "synthetic session fixture, ridge");
    Add(0, 1, 256, 1.0f, 6.0f, 2.5f, 1.0f, 0.08f, false, "synthetic session fixture, basin");
    Add(0, 2, 256, 9.0f, 12.0f, 10.2f, 0.6f, 0.07f, false, "synthetic session fixture, low relief");
    Add(2, 2, 256, 12.0f, 48.0f, 20.0f, 9.0f, 0.20f, true, "synthetic session fixture, labeled calibration spike, not a field measurement");
    Add(1, 2, 256, 7.0f, 15.0f, 11.0f, 2.2f, 0.11f, false, "synthetic session fixture, gentle slope");
    return Tiles;
}

SurveySession::SurveySession(IClock* InClock, std::string InSessionId)
    : Clock(InClock)
    , SessionId(InSessionId.empty() ? "survey" : std::move(InSessionId))
    , Recipes(OUExperiment::DefaultRecipes())
{
}

std::string SurveySession::Now() const
{
    if (Clock == nullptr)
    {
        return "unspecified-time";
    }
    return Clock->Now();
}

const std::string& SurveySession::GetSessionId() const
{
    return SessionId;
}

bool SurveySession::IsPresent() const
{
    return bPresent;
}

int SurveySession::MissedWhileDismissed() const
{
    return MissedObservations;
}

const std::vector<OULifecycle::LifecycleRecord>& SurveySession::Facilities() const
{
    return FacilityRecords;
}

const std::vector<OUResearch::Hypothesis>& SurveySession::Hypotheses() const
{
    return HypothesisRecords;
}

const std::vector<OUPartRegistry::CommittedPart>& SurveySession::CommittedParts() const
{
    return Parts.AllCommitted();
}

const std::vector<OUPartRegistry::MountRecord>& SurveySession::MountedParts() const
{
    return Parts.AllMounts();
}

const std::vector<OUExperiment::RecipeDefinition>& SurveySession::ExperimentRecipes() const
{
    return Recipes;
}

const std::vector<OUExperiment::RecipeRun>& SurveySession::ExperimentRuns() const
{
    return ExperimentRunRecords;
}

const std::vector<std::string>& SurveySession::MethodCapabilities() const
{
    return CapabilityRecords;
}

const std::vector<OUScanLayers::LayerRecord>& SurveySession::ScanLayers() const
{
    return ScanLayerRecords;
}

OUExperiment::SurveyContext SurveySession::BuildExperimentContext() const
{
    OUExperiment::SurveyContext Context;
    Context.bHasEstablishedFacility = bFacilityEstablishAuthorized && bFacilityEstablishExecuted;
    Context.bHasMountedPart = bPartMountAuthorized && bPartMountExecuted && !Parts.AllMounts().empty();
    Context.bHasFiledHypothesis = bResearchHypothesisAuthorized && bResearchHypothesisExecuted;
    Context.bHasReplicationNote = bReplicationNoteAuthorized && bReplicationNoteExecuted;
    Context.Capabilities = CapabilityRecords;
    return Context;
}

const OUExperiment::RecipeDefinition* SurveySession::NextAvailableRecipe() const
{
    const OUExperiment::SurveyContext Context = BuildExperimentContext();
    for (const OUExperiment::RecipeDefinition& Recipe : Recipes)
    {
        if (OUExperiment::EvaluateRecipe(Recipe, Context, ExperimentRunRecords) == OUExperiment::RecipeAvailability::Available)
        {
            return &Recipe;
        }
    }
    return nullptr;
}

std::string SurveySession::ExperimentCatalogText() const
{
    std::ostringstream Stream;
    const OUExperiment::SurveyContext Context = BuildExperimentContext();
    Stream << "Experiment recipes: " << Recipes.size() << "\n";
    for (const OUExperiment::RecipeDefinition& Recipe : Recipes)
    {
        const OUExperiment::RecipeAvailability Status =
            OUExperiment::EvaluateRecipe(Recipe, Context, ExperimentRunRecords);
        Stream << "- " << Recipe.Id << " [" << OUExperiment::ToString(Status) << "] " << Recipe.Title << "\n";
    }
    Stream << "Runs: " << ExperimentRunRecords.size() << "\n";
    for (const OUExperiment::RecipeRun& Run : ExperimentRunRecords)
    {
        Stream << "- " << Run.RunId << " recipe=" << Run.RecipeId
               << " capability=" << (Run.CapabilityAwarded.empty() ? "none" : Run.CapabilityAwarded) << "\n";
    }
    Stream << OUExperiment::DescribeCapabilities(CapabilityRecords) << "\n";
    Stream << OUExperiment::ClaimLimit();
    return Stream.str();
}

std::string SurveySession::ScanLayerCatalogText() const
{
    std::ostringstream Stream;
    const OUScanLayers::Coverage Coverage = OUScanLayers::Summarize(ScanLayerRecords);
    Stream << OUScanLayers::DescribeCoverage(Coverage) << "\n";
    for (const OUScanLayers::LayerRecord& Layer : ScanLayerRecords)
    {
        Stream << "- " << OUScanLayers::DescribeLayer(Layer) << "\n";
    }
    Stream << OUScanLayers::ClaimLimit();
    return Stream.str();
}

OUCommunityPack::Pack SurveySession::ExportCommunityPack(
    const std::string& PackId,
    const std::string& Title,
    const std::string& AuthorLabel,
    const std::string& CreatedAtUtc,
    const std::string& Notes) const
{
    return OUCommunityPack::BuildFromLayers(
        ScanLayerRecords,
        PackId.empty() ? ("pack." + SessionId) : PackId,
        Title,
        AuthorLabel.empty() ? ("session:" + SessionId) : AuthorLabel,
        CreatedAtUtc,
        Notes);
}

std::string SurveySession::ExportCommunityPackJson(
    const std::string& PackId,
    const std::string& Title,
    const std::string& AuthorLabel,
    const std::string& CreatedAtUtc,
    const std::string& Notes) const
{
    return OUCommunityPack::SerializePack(ExportCommunityPack(PackId, Title, AuthorLabel, CreatedAtUtc, Notes));
}

bool SurveySession::StageCommunityPack(const OUCommunityPack::Pack& Pack, std::string& OutError)
{
    if (Pack.Layers.empty())
    {
        OutError = "Community pack has no layers to stage.";
        return false;
    }
    StagedPack = Pack;
    bHasStagedPack = true;
    // Each newly staged pack gets a fresh authorize-gated merge decision.
    bCommunityPackMergeDecided = false;
    bCommunityPackMergeAuthorized = false;
    bCommunityPackMergeExecuted = false;
    OutError.clear();
    Audit("investigator", "stage", "community_pack", OUCommunityPack::DescribePack(Pack), true, false, "");
    return true;
}

bool SurveySession::StageCommunityPackJson(const std::string& Json, std::string& OutError)
{
    OUCommunityPack::Pack Pack;
    if (!OUCommunityPack::ParsePack(Json, Pack, OutError))
    {
        return false;
    }
    return StageCommunityPack(Pack, OutError);
}

bool SurveySession::HasStagedCommunityPack() const
{
    return bHasStagedPack;
}

const OUCommunityPack::Pack* SurveySession::StagedCommunityPack() const
{
    return bHasStagedPack ? &StagedPack : nullptr;
}

void SurveySession::ClearStagedCommunityPack()
{
    StagedPack = OUCommunityPack::Pack();
    bHasStagedPack = false;
}

std::string SurveySession::FieldJournalText() const
{
    std::ostringstream Stream;
    Stream << "FIELD JOURNAL (record, not a score)\n";
    Stream << "Session " << SessionId << "\n";
    Stream << "Facilities: " << FacilityRecords.size();
    int EstablishedFacilities = 0;
    for (const OULifecycle::LifecycleRecord& Facility : FacilityRecords)
    {
        if (Facility.Kind == OULifecycle::RecordKind::Facility
            && Facility.Status == OULifecycle::EstablishmentStatus::Established)
        {
            ++EstablishedFacilities;
        }
    }
    Stream << " (established " << EstablishedFacilities << ")\n";
    for (const OULifecycle::LifecycleRecord& Facility : FacilityRecords)
    {
        if (Facility.Kind == OULifecycle::RecordKind::Facility)
        {
            Stream << "  - " << Facility.Id << " " << OULifecycle::ToString(Facility.Status)
                   << " @ z" << Facility.Zoom << "/x" << Facility.TileX << "/y" << Facility.TileY << "\n";
        }
    }
    Stream << "Hypotheses: " << HypothesisRecords.size() << "\n";
    for (const OUResearch::Hypothesis& Item : HypothesisRecords)
    {
        Stream << "  - " << Item.Id << " [" << OUResearch::ToString(Item.Status) << "] "
               << Item.Statement << "\n";
    }
    Stream << "Parts: " << Parts.AllCommitted().size()
           << " mounts " << Parts.AllMounts().size() << "\n";
    for (const OUPartRegistry::CommittedPart& Part : Parts.AllCommitted())
    {
        Stream << "  - " << Part.Definition.PartId << " "
               << OULifecycle::ToString(Part.Lifecycle.Status)
               << " sockets " << Part.Definition.Sockets.size() << "\n";
    }
    for (const OUPartRegistry::MountRecord& Mount : Parts.AllMounts())
    {
        Stream << "  - mount " << Mount.MountId << " " << Mount.PartId
               << " -> " << Mount.FacilityId << ":" << Mount.SocketName << "\n";
    }
    const OUExperiment::SurveyContext Context = BuildExperimentContext();
    Stream << "Recipes:\n";
    for (const OUExperiment::RecipeDefinition& Recipe : Recipes)
    {
        const OUExperiment::RecipeAvailability Status =
            OUExperiment::EvaluateRecipe(Recipe, Context, ExperimentRunRecords);
        Stream << "  - " << Recipe.Id << " [" << OUExperiment::ToString(Status) << "] "
               << Recipe.Title << "\n";
    }
    Stream << "Runs: " << ExperimentRunRecords.size()
           << " | " << OUExperiment::DescribeCapabilities(CapabilityRecords) << "\n";
    const OUScanLayers::Coverage Coverage = OUScanLayers::Summarize(ScanLayerRecords);
    Stream << OUScanLayers::DescribeCoverage(Coverage) << "\n";
    for (const OUScanLayers::LayerRecord& Layer : ScanLayerRecords)
    {
        Stream << "  - " << OUScanLayers::ToString(Layer.Kind) << " " << Layer.Id
               << " res " << Layer.Resolution << "\n";
    }
    Stream << "Community pack staged: " << (bHasStagedPack ? StagedPack.PackId : "none")
           << " | merges " << CommunityPackMergeCount << "\n";
    Stream << "Claims stay proportional: authorized survey records are not discoveries, "
              "not tech unlocks, and not independent physical replication.";
    return Stream.str();
}

std::string SurveySession::PartBuilderPanelText() const
{
    const bool bPendingCommit =
        PendingProposal.Kind == ProposalKind::CommitModularPart;
    const OUPartBuilder::PanelFrame Frame = OUPartBuilder::BuildPanel(
        Parts,
        PartMeshPresetIndex,
        PartNextSocketPresetIndex,
        bPartCommitDecided,
        bPendingCommit);
    return OUPartBuilder::FormatPanelText(Frame);
}

std::string SurveySession::BuilderAgentStatusText() const
{
    return OUBuilderAgent::FormatPanelText(OUBuilderAgent::BuildPanel(Builder));
}

const OUPartRegistry::PartDraft& SurveySession::CurrentPartDraft() const
{
    return Parts.Current();
}

OUPartRegistry::ValidationReport SurveySession::ValidatePartDraft() const
{
    return Parts.Validate();
}

bool SurveySession::HasActivePartDraft() const
{
    return Parts.Current().bActive;
}

int SurveySession::PartBuilderMeshPresetIndex() const
{
    return PartMeshPresetIndex;
}

int SurveySession::PartBuilderNextSocketPresetIndex() const
{
    return PartNextSocketPresetIndex;
}

bool SurveySession::HasBuilderAgent() const
{
    return Builder.bActive;
}

const OUBuilderAgent::Agent& SurveySession::CurrentBuilderAgent() const
{
    return Builder;
}

bool SurveySession::IsBuilderAgentTraveling() const
{
    return Builder.bActive
        && (Builder.CurrentStep == OUBuilderAgent::Step::Assigned
            || Builder.CurrentStep == OUBuilderAgent::Step::Traveling);
}

bool SurveySession::IsBuilderAgentWaitingAuth() const
{
    return Builder.bActive && Builder.CurrentStep == OUBuilderAgent::Step::WaitingAuth;
}

OUSessionPersist::Catalog SurveySession::ExportCatalog(const std::string& SavedAtUtc) const
{
    OUSessionPersist::Catalog Catalog;
    Catalog.SessionId = SessionId;
    Catalog.SavedAtUtc = SavedAtUtc;
    Catalog.Facilities = FacilityRecords;
    Catalog.Hypotheses = HypothesisRecords;
    Catalog.Parts = Parts.AllCommitted();
    Catalog.Mounts = Parts.AllMounts();
    Catalog.bFacilityEstablishDecided = bFacilityEstablishDecided;
    Catalog.bFacilityEstablishAuthorized = bFacilityEstablishAuthorized;
    Catalog.bFacilityEstablishExecuted = bFacilityEstablishExecuted;
    Catalog.bResearchHypothesisDecided = bResearchHypothesisDecided;
    Catalog.bResearchHypothesisAuthorized = bResearchHypothesisAuthorized;
    Catalog.bResearchHypothesisExecuted = bResearchHypothesisExecuted;
    Catalog.bPartCommitDecided = bPartCommitDecided;
    Catalog.bPartCommitAuthorized = bPartCommitAuthorized;
    Catalog.bPartCommitExecuted = bPartCommitExecuted;
    Catalog.bPartEstablishDecided = bPartEstablishDecided;
    Catalog.bPartEstablishAuthorized = bPartEstablishAuthorized;
    Catalog.bPartEstablishExecuted = bPartEstablishExecuted;
    Catalog.bReplicationNoteDecided = bReplicationNoteDecided;
    Catalog.bReplicationNoteAuthorized = bReplicationNoteAuthorized;
    Catalog.bReplicationNoteExecuted = bReplicationNoteExecuted;
    Catalog.bPartMountDecided = bPartMountDecided;
    Catalog.bPartMountAuthorized = bPartMountAuthorized;
    Catalog.bPartMountExecuted = bPartMountExecuted;
    Catalog.bExperimentRunDecided = bExperimentRunDecided;
    Catalog.bExperimentRunAuthorized = bExperimentRunAuthorized;
    Catalog.bExperimentRunExecuted = bExperimentRunExecuted;
    Catalog.bScanDetailDecided = bScanDetailDecided;
    Catalog.bScanDetailAuthorized = bScanDetailAuthorized;
    Catalog.bScanDetailExecuted = bScanDetailExecuted;
    Catalog.ExperimentRuns = ExperimentRunRecords;
    Catalog.Capabilities = CapabilityRecords;
    Catalog.ScanLayers = ScanLayerRecords;
    return Catalog;
}

std::string SurveySession::ExportCatalogJson(const std::string& SavedAtUtc) const
{
    return OUSessionPersist::SerializeCatalog(ExportCatalog(SavedAtUtc));
}

bool SurveySession::ImportCatalog(const OUSessionPersist::Catalog& Catalog, std::string& OutError)
{
    for (const OUPartRegistry::CommittedPart& Part : Catalog.Parts)
    {
        std::string Limit;
        if (!Parts.RestoreCommitted(Part, Limit) && Limit.find("already present") == std::string::npos)
        {
            OutError = Limit;
            return false;
        }
    }
    Parts.ReplaceMounts(Catalog.Mounts);
    for (const OULifecycle::LifecycleRecord& Facility : Catalog.Facilities)
    {
        bool bExists = false;
        for (const OULifecycle::LifecycleRecord& Existing : FacilityRecords)
        {
            if (Existing.Id == Facility.Id && Existing.TileX == Facility.TileX && Existing.TileY == Facility.TileY
                && Existing.Zoom == Facility.Zoom)
            {
                bExists = true;
                break;
            }
        }
        if (!bExists)
        {
            FacilityRecords.push_back(Facility);
        }
    }
    for (const OUResearch::Hypothesis& Hypothesis : Catalog.Hypotheses)
    {
        bool bExists = false;
        for (const OUResearch::Hypothesis& Existing : HypothesisRecords)
        {
            if (Existing.Id == Hypothesis.Id)
            {
                bExists = true;
                break;
            }
        }
        if (!bExists)
        {
            HypothesisRecords.push_back(Hypothesis);
        }
    }
    bFacilityEstablishDecided = Catalog.bFacilityEstablishDecided;
    bFacilityEstablishAuthorized = Catalog.bFacilityEstablishAuthorized;
    bFacilityEstablishExecuted = Catalog.bFacilityEstablishExecuted;
    bResearchHypothesisDecided = Catalog.bResearchHypothesisDecided;
    bResearchHypothesisAuthorized = Catalog.bResearchHypothesisAuthorized;
    bResearchHypothesisExecuted = Catalog.bResearchHypothesisExecuted;
    bPartCommitDecided = Catalog.bPartCommitDecided;
    bPartCommitAuthorized = Catalog.bPartCommitAuthorized;
    bPartCommitExecuted = Catalog.bPartCommitExecuted;
    bPartEstablishDecided = Catalog.bPartEstablishDecided;
    bPartEstablishAuthorized = Catalog.bPartEstablishAuthorized;
    bPartEstablishExecuted = Catalog.bPartEstablishExecuted;
    bReplicationNoteDecided = Catalog.bReplicationNoteDecided;
    bReplicationNoteAuthorized = Catalog.bReplicationNoteAuthorized;
    bReplicationNoteExecuted = Catalog.bReplicationNoteExecuted;
    bPartMountDecided = Catalog.bPartMountDecided;
    bPartMountAuthorized = Catalog.bPartMountAuthorized;
    bPartMountExecuted = Catalog.bPartMountExecuted;
    bExperimentRunDecided = Catalog.bExperimentRunDecided;
    bExperimentRunAuthorized = Catalog.bExperimentRunAuthorized;
    bExperimentRunExecuted = Catalog.bExperimentRunExecuted;
    for (const OUExperiment::RecipeRun& Run : Catalog.ExperimentRuns)
    {
        bool bExists = false;
        for (const OUExperiment::RecipeRun& Existing : ExperimentRunRecords)
        {
            if (Existing.RunId == Run.RunId && Existing.RecipeId == Run.RecipeId)
            {
                bExists = true;
                break;
            }
        }
        if (!bExists)
        {
            ExperimentRunRecords.push_back(Run);
        }
    }
    for (const std::string& Capability : Catalog.Capabilities)
    {
        if (!OUExperiment::HasCapability(CapabilityRecords, Capability))
        {
            CapabilityRecords.push_back(Capability);
        }
    }
    for (const OUScanLayers::LayerRecord& Layer : Catalog.ScanLayers)
    {
        bool bExists = false;
        for (const OUScanLayers::LayerRecord& Existing : ScanLayerRecords)
        {
            if (Existing.Id == Layer.Id && Existing.Kind == Layer.Kind
                && Existing.TileX == Layer.TileX && Existing.TileY == Layer.TileY
                && Existing.Zoom == Layer.Zoom)
            {
                bExists = true;
                break;
            }
        }
        if (!bExists)
        {
            ScanLayerRecords.push_back(Layer);
        }
    }
    bScanDetailDecided = Catalog.bScanDetailDecided;
    bScanDetailAuthorized = Catalog.bScanDetailAuthorized;
    bScanDetailExecuted = Catalog.bScanDetailExecuted;
    bCatalogPersisted = true;
    OutError.clear();
    Audit("survey", "import", "catalog", "Imported persisted survey catalog. " + OUSessionPersist::ClaimLimit(), true, true, "");
    return true;
}

bool SurveySession::ImportCatalogJson(const std::string& Json, std::string& OutError)
{
    OUSessionPersist::Catalog Catalog;
    if (!OUSessionPersist::ParseCatalog(Json, Catalog, OutError))
    {
        return false;
    }
    return ImportCatalog(Catalog, OutError);
}

void SurveySession::MarkCatalogPersisted(bool bSucceeded)
{
    bCatalogPersisted = bSucceeded;
    Audit(
        "survey",
        bSucceeded ? "persist" : "persist_failed",
        "catalog",
        bSucceeded ? ("Wrote survey catalog. " + OUSessionPersist::ClaimLimit()) : "Catalog write failed.",
        true,
        bSucceeded,
        "");
}

const Proposal* SurveySession::Pending() const
{
    if (PendingProposal.Kind == ProposalKind::None)
    {
        return nullptr;
    }
    return &PendingProposal;
}

bool SurveySession::HasOpenToken() const
{
    return OpenToken.bValid;
}

const std::vector<AuditRecord>& SurveySession::Audit() const
{
    return Records;
}

std::vector<std::string> SurveySession::AuditJsonLines() const
{
    std::vector<std::string> Lines;
    Lines.reserve(Records.size());
    for (const AuditRecord& Record : Records)
    {
        Lines.push_back(Record.ToJson());
    }
    return Lines;
}

const TileRecord* SurveySession::FindTile(int X, int Y, int Zoom) const
{
    for (const TileRecord& Tile : Tiles)
    {
        if (SameTile(Tile, X, Y, Zoom))
        {
            return &Tile;
        }
    }
    return nullptr;
}

TileRecord* SurveySession::FindMutable(int X, int Y, int Zoom)
{
    for (TileRecord& Tile : Tiles)
    {
        if (SameTile(Tile, X, Y, Zoom))
        {
            return &Tile;
        }
    }
    return nullptr;
}

const TileRecord* SurveySession::FindLast() const
{
    if (!bHasLastTile)
    {
        return nullptr;
    }
    return FindTile(LastX, LastY, LastZoom);
}

TileRecord* SurveySession::FindLastMutable()
{
    if (!bHasLastTile)
    {
        return nullptr;
    }
    return FindMutable(LastX, LastY, LastZoom);
}

void SurveySession::Audit(const std::string& Actor, const std::string& Action, const std::string& Subject, const std::string& Detail, bool bConsequential, bool bAuthorized, const std::string& Fingerprint)
{
    AuditRecord Record;
    Record.Sequence = NextSequence++;
    Record.TimeUtc = Now();
    Record.SessionId = SessionId;
    Record.Actor = Actor;
    Record.Action = Action;
    Record.Subject = Subject;
    Record.Detail = Detail;
    Record.bConsequential = bConsequential;
    Record.bAuthorized = bAuthorized;
    Record.Fingerprint = Fingerprint;
    Records.push_back(Record);
}

Line SurveySession::Speak(LineKind Kind, const std::string& Text) const
{
    Line Item;
    Item.Kind = Kind;
    Item.Text = Text;
    return Item;
}

std::vector<Line> SurveySession::Feedback(LineKind Kind, const std::string& Text) const
{
    std::vector<Line> Lines;
    if (!bPresent && Kind != LineKind::System && Kind != LineKind::Limit)
    {
        Lines.push_back(Speak(LineKind::System, Text));
        return Lines;
    }
    Lines.push_back(Speak(Kind, Text));
    return Lines;
}

std::vector<Line> SurveySession::Start()
{
    std::vector<Line> Lines;
    if (bStarted)
    {
        Lines.push_back(Speak(LineKind::System, "The survey session is already open."));
        return Lines;
    }
    bStarted = true;
    Audit("survey", "start", SessionId, "Session opened. Iona may observe, explain, and propose only.", false, false, "");
    Lines.push_back(Speak(LineKind::Acknowledgement, "I am Iona, a local field assistant. I observe, explain, and propose."));
    Lines.push_back(Speak(LineKind::Limit, "I am not an authority on what is true. Consequential actions will not run unless you authorize them."));
    Lines.push_back(Speak(LineKind::Limit, "Observations stay separate from interpretations. You can challenge an interpretation without deleting the observation."));
    Lines.push_back(Speak(LineKind::Limit, "You can dismiss me. The survey record stays, and I stop speaking and stop proposing until you recall me."));
    return Lines;
}

Progress SurveySession::GetProgress() const
{
    Progress State;
    State.TargetMeasuredTiles = TargetMeasuredTiles;
    State.ExportThreshold = ExportThreshold;
    State.bAvatarPresent = bPresent;
    State.bExportDecided = bExportDecided;
    State.bExportAuthorized = bExportAuthorized;
    State.bExportWriteSucceeded = bExportWriteSucceeded;
    State.bRebuildDecided = bRebuildDecided;
    State.bRebuildAuthorized = bRebuildAuthorized;
    State.bPhysicsProbeDecided = bPhysicsProbeDecided;
    State.bPhysicsProbeAuthorized = bPhysicsProbeAuthorized;
    State.bPhysicsProbeDeployed = bPhysicsProbeDeployed;
    State.bFacilityEstablishDecided = bFacilityEstablishDecided;
    State.bFacilityEstablishAuthorized = bFacilityEstablishAuthorized;
    State.bFacilityEstablishExecuted = bFacilityEstablishExecuted;
    State.bResearchHypothesisDecided = bResearchHypothesisDecided;
    State.bResearchHypothesisAuthorized = bResearchHypothesisAuthorized;
    State.bResearchHypothesisExecuted = bResearchHypothesisExecuted;
    State.bPartCommitDecided = bPartCommitDecided;
    State.bPartCommitAuthorized = bPartCommitAuthorized;
    State.bPartCommitExecuted = bPartCommitExecuted;
    State.bPartEstablishDecided = bPartEstablishDecided;
    State.bPartEstablishAuthorized = bPartEstablishAuthorized;
    State.bPartEstablishExecuted = bPartEstablishExecuted;
    State.bReplicationNoteDecided = bReplicationNoteDecided;
    State.bReplicationNoteAuthorized = bReplicationNoteAuthorized;
    State.bReplicationNoteExecuted = bReplicationNoteExecuted;
    State.bPartMountDecided = bPartMountDecided;
    State.bPartMountAuthorized = bPartMountAuthorized;
    State.bPartMountExecuted = bPartMountExecuted;
    State.bExperimentRunDecided = bExperimentRunDecided;
    State.bExperimentRunAuthorized = bExperimentRunAuthorized;
    State.bExperimentRunExecuted = bExperimentRunExecuted;
    State.ExperimentRuns = static_cast<int>(ExperimentRunRecords.size());
    State.MethodCapabilities = static_cast<int>(CapabilityRecords.size());
    State.bScanDetailDecided = bScanDetailDecided;
    State.bScanDetailAuthorized = bScanDetailAuthorized;
    State.bScanDetailExecuted = bScanDetailExecuted;
    {
        const OUScanLayers::Coverage Coverage = OUScanLayers::Summarize(ScanLayerRecords);
        State.ScanBaseTiles = Coverage.BaseTiles;
        State.ScanDetailTiles = Coverage.DetailTiles;
        State.ScanTilesWithBoth = Coverage.TilesWithBoth;
    }
    State.bCommunityPackMergeDecided = bCommunityPackMergeDecided;
    State.bCommunityPackMergeAuthorized = bCommunityPackMergeAuthorized;
    State.bCommunityPackMergeExecuted = bCommunityPackMergeExecuted;
    State.CommunityPackMerges = CommunityPackMergeCount;
    State.bCommunityPackStaged = bHasStagedPack;
    State.bCatalogPersisted = bCatalogPersisted;
    for (const OULifecycle::LifecycleRecord& Facility : FacilityRecords)
    {
        if (Facility.Kind == OULifecycle::RecordKind::Part)
        {
            continue;
        }
        if (Facility.Status == OULifecycle::EstablishmentStatus::Prototype)
        {
            ++State.FacilitiesPrototype;
        }
        else if (Facility.Status == OULifecycle::EstablishmentStatus::Established)
        {
            ++State.FacilitiesEstablished;
        }
    }
    for (const OUResearch::Hypothesis& Item : HypothesisRecords)
    {
        if (Item.Status == OUResearch::HypothesisStatus::Open)
        {
            ++State.HypothesesOpen;
        }
        else if (Item.Status == OUResearch::HypothesisStatus::Challenged)
        {
            ++State.HypothesesChallenged;
        }
        else if (Item.Status == OUResearch::HypothesisStatus::ReplicationNoted)
        {
            ++State.HypothesesReplicationNoted;
        }
    }
    State.PartsCommitted = static_cast<int>(Parts.AllCommitted().size());
    State.PartsMounted = static_cast<int>(Parts.AllMounts().size());
    for (const OUPartRegistry::CommittedPart& Part : Parts.AllCommitted())
    {
        if (Part.Lifecycle.Status == OULifecycle::EstablishmentStatus::Prototype)
        {
            ++State.PartsPrototype;
        }
        else if (Part.Lifecycle.Status == OULifecycle::EstablishmentStatus::Established)
        {
            ++State.PartsEstablished;
        }
    }
    State.bReportFiled = bReportFiled;
    State.TilesObserved = static_cast<int>(Tiles.size());
    for (const TileRecord& Tile : Tiles)
    {
        if (Tile.ObservationData.SampleCount > 0)
        {
            ++State.TilesMeasured;
        }
        if (Tile.InterpretationData.bAnomalyCandidate)
        {
            ++State.AnomalyCandidates;
            if (!Tile.bPreserveDecided)
            {
                ++State.UndecidedAnomalies;
            }
        }
        if (Tile.bPreserveAuthorized && Tile.bPreserveExecuted)
        {
            ++State.AnomaliesPreserved;
        }
        if (Tile.bPreserveDecided && !Tile.bPreserveAuthorized)
        {
            ++State.AnomaliesDenied;
        }
        State.Challenges += static_cast<int>(Tile.Dissents.size());
        if (Tile.bLoadAuthorized)
        {
            ++State.LoadsAuthorized;
        }
        if (Tile.bLoadDecided && !Tile.bLoadAuthorized)
        {
            ++State.LoadsDenied;
        }
    }
    State.bAnomalyGoalMet = State.UndecidedAnomalies == 0;
    State.bSurveyCountMet = State.TilesMeasured >= TargetMeasuredTiles;
    State.bResearchGoalMet = bResearchHypothesisDecided
        && (!bResearchHypothesisAuthorized || bReplicationNoteDecided);
    State.bPartGoalMet = bPartCommitDecided
        && (!bPartCommitAuthorized || bPartEstablishDecided)
        && (!(bPartEstablishAuthorized && bFacilityEstablishAuthorized) || bPartMountDecided);
    State.bExperimentGoalMet = !bPartMountAuthorized || bExperimentRunDecided;
    State.bScanDetailGoalMet = bScanDetailDecided;
    const bool bRebuildSatisfied = State.LoadsAuthorized == 0 || bRebuildDecided;
    State.bReadyForReport = State.bSurveyCountMet && State.bAnomalyGoalMet && State.bResearchGoalMet
        && State.bPartGoalMet && State.bExperimentGoalMet && State.bScanDetailGoalMet
        && bExportDecided && bRebuildSatisfied && !bReportFiled;
    return State;
}

std::string SurveySession::MissingGoalsText() const
{
    const Progress State = GetProgress();
    std::ostringstream Stream;
    bool bAny = false;
    auto Add = [&Stream, &bAny](const std::string& Item) {
        if (bAny)
        {
            Stream << " ";
        }
        Stream << Item;
        bAny = true;
    };
    if (!State.bSurveyCountMet)
    {
        Add("Measured tiles " + std::to_string(State.TilesMeasured) + "/" + std::to_string(State.TargetMeasuredTiles) + ".");
    }
    if (!State.bAnomalyGoalMet)
    {
        Add("An anomaly candidate still needs a preserve or deny decision.");
    }
    if (!State.bResearchHypothesisDecided)
    {
        Add("A research hypothesis has not been authorized or denied.");
    }
    else if (State.bResearchHypothesisAuthorized && !State.bReplicationNoteDecided)
    {
        Add("A replication note has not been authorized or denied for the filed hypothesis.");
    }
    if (!State.bPartCommitDecided)
    {
        Add("A modular part commit has not been authorized or denied.");
    }
    else if (State.bPartCommitAuthorized && !State.bPartEstablishDecided)
    {
        Add("A modular part establish has not been authorized or denied.");
    }
    else if (State.bPartEstablishAuthorized && State.bFacilityEstablishAuthorized && !State.bPartMountDecided)
    {
        Add("A modular part mount on the field facility has not been authorized or denied.");
    }
    if (State.bPartMountAuthorized && !State.bExperimentRunDecided)
    {
        Add("An experiment recipe run has not been authorized or denied.");
    }
    if (!State.bScanDetailDecided)
    {
        Add("A higher-quality scan detail contribution has not been authorized or denied.");
    }
    if (!State.bExportDecided)
    {
        Add("Mesh export has not been authorized or denied.");
    }
    if (State.LoadsAuthorized > 0 && !State.bRebuildDecided)
    {
        Add("Volume rebuild has not been authorized or denied.");
    }
    if (State.bReportFiled)
    {
        Add("The field report is already filed.");
    }
    return Stream.str();
}

std::string SurveySession::ProgressText() const
{
    const Progress State = GetProgress();
    std::ostringstream Stream;
    Stream << "Record, not a score.\n";
    Stream << "Session " << SessionId << "\n";
    Stream << "Measured tiles " << State.TilesMeasured << "/" << State.TargetMeasuredTiles << "\n";
    Stream << "Observed tiles " << State.TilesObserved << "\n";
    Stream << "Anomaly candidates " << State.AnomalyCandidates;
    if (State.bAnomalyGoalMet)
    {
        Stream << " (decided)";
    }
    else
    {
        Stream << " (" << State.UndecidedAnomalies << " waiting)";
    }
    Stream << "\nPreserved " << State.AnomaliesPreserved << " denied " << State.AnomaliesDenied << "\n";
    Stream << "Challenges " << State.Challenges << "\n";
    Stream << "Loads authorized " << State.LoadsAuthorized << " denied " << State.LoadsDenied << "\n";
    Stream << "Physics probe " << (State.bPhysicsProbeDecided
        ? (State.bPhysicsProbeAuthorized
            ? (State.bPhysicsProbeDeployed ? "deployed (Chaos simulation)" : "authorized, awaiting deploy")
            : "denied")
        : "not decided") << "\n";
    Stream << "Field facility " << (State.bFacilityEstablishDecided
        ? (State.bFacilityEstablishAuthorized
            ? (State.bFacilityEstablishExecuted ? "established (authorized lifecycle label)" : "authorized, awaiting execute")
            : "denied")
        : "not decided")
           << " | prototypes " << State.FacilitiesPrototype
           << " established " << State.FacilitiesEstablished << "\n";
    Stream << "Research hypothesis " << (State.bResearchHypothesisDecided
        ? (State.bResearchHypothesisAuthorized
            ? (State.bResearchHypothesisExecuted ? "filed" : "authorized, awaiting execute")
            : "denied")
        : "not decided")
           << " | open " << State.HypothesesOpen
           << " challenged " << State.HypothesesChallenged
           << " replication-noted " << State.HypothesesReplicationNoted << "\n";
    Stream << "Modular part " << (State.bPartCommitDecided
        ? (State.bPartCommitAuthorized
            ? (State.bPartCommitExecuted ? "committed (Prototype)" : "authorized, awaiting execute")
            : "denied")
        : "not decided")
           << " | committed " << State.PartsCommitted
           << " prototypes " << State.PartsPrototype
           << " established " << State.PartsEstablished
           << " mounted " << State.PartsMounted << "\n";
    Stream << "Part establish " << (State.bPartEstablishDecided
        ? (State.bPartEstablishAuthorized
            ? (State.bPartEstablishExecuted ? "established (authorized lifecycle label)" : "authorized, awaiting execute")
            : "denied")
        : (State.bPartCommitAuthorized ? "not decided" : "not required"))
           << "\n";
    Stream << "Replication note " << (State.bReplicationNoteDecided
        ? (State.bReplicationNoteAuthorized
            ? (State.bReplicationNoteExecuted ? "recorded" : "authorized, awaiting execute")
            : "denied")
        : (State.bResearchHypothesisAuthorized ? "not decided" : "not required"))
           << "\n";
    Stream << "Part mount " << (State.bPartMountDecided
        ? (State.bPartMountAuthorized
            ? (State.bPartMountExecuted ? "mounted on facility" : "authorized, awaiting execute")
            : "denied")
        : (State.bPartEstablishAuthorized && State.bFacilityEstablishAuthorized ? "not decided" : "not required"))
           << "\n";
    Stream << "Experiment recipe " << (State.bExperimentRunDecided
        ? (State.bExperimentRunAuthorized
            ? (State.bExperimentRunExecuted ? "run recorded" : "authorized, awaiting execute")
            : "denied")
        : (State.bPartMountAuthorized ? "not decided" : "not required"))
           << " | runs " << State.ExperimentRuns
           << " method capabilities " << State.MethodCapabilities << "\n";
    Stream << "Scan detail " << (State.bScanDetailDecided
        ? (State.bScanDetailAuthorized
            ? (State.bScanDetailExecuted ? "detail overlay recorded" : "authorized, awaiting execute")
            : "denied")
        : "not decided")
           << " | base " << State.ScanBaseTiles
           << " detail " << State.ScanDetailTiles
           << " both " << State.ScanTilesWithBoth << "\n";
    Stream << "Community pack " << (State.bCommunityPackStaged ? "staged" : "not staged")
           << " | merge " << (State.bCommunityPackMergeDecided
               ? (State.bCommunityPackMergeAuthorized
                   ? (State.bCommunityPackMergeExecuted ? "merged" : "authorized, awaiting execute")
                   : "denied")
               : (State.bCommunityPackStaged ? "not decided" : "not required"))
           << " | merges " << State.CommunityPackMerges << "\n";
    Stream << "Catalog " << (State.bCatalogPersisted ? "persisted" : "not persisted") << "\n";
    Stream << "Export " << (State.bExportDecided ? (State.bExportAuthorized ? "authorized" : "denied") : "not decided") << "\n";
    Stream << "Rebuild " << (State.bRebuildDecided ? (State.bRebuildAuthorized ? "authorized" : "denied") : "not decided") << "\n";
    Stream << "Report " << (State.bReportFiled ? "filed" : (State.bReadyForReport ? "ready for decision" : "not ready")) << "\n";
    Stream << "Iona " << (State.bAvatarPresent ? "present" : "dismissed");
    return Stream.str();
}

std::string SurveySession::BuildReport() const
{
    std::ostringstream Stream;
    Stream << "OPEN UNIVERSE FIELD REPORT\n";
    Stream << "Session: " << SessionId << "\n";
    Stream << "Assistant: Iona, a local rule assistant, not a scientific authority.\n";
    Stream << "Status: authorized by the investigator. Filing is complete only after the write is executed.\n\n";
    Stream << "OBSERVATIONS\n";
    if (Tiles.empty())
    {
        Stream << "- none recorded\n";
    }
    for (const TileRecord& Tile : Tiles)
    {
        Stream << "- " << DescribeObservation(Tile.ObservationData) << "\n";
        Stream << "  fingerprint " << FingerprintOf(CanonicalObservation(Tile.ObservationData)) << "\n";
    }
    Stream << "\nINTERPRETATIONS\n";
    Stream << "Interpretations are not measurements.\n";
    for (const TileRecord& Tile : Tiles)
    {
        Stream << "- tile " << TileLabel(Tile.ObservationData.TileX, Tile.ObservationData.TileY, Tile.ObservationData.Zoom)
               << " " << Tile.InterpretationData.Text
               << " Display confidence " << FormatFixed(Tile.DisplayConfidence, 2) << ".\n";
        for (const Dissent& Item : Tile.Dissents)
        {
            Stream << "  Challenge: " << Item.Reason
                   << ". Confidence before " << FormatFixed(Item.ConfidenceBefore, 2)
                   << ", after " << FormatFixed(Item.ConfidenceAfter, 2)
                   << ". Original interpretation remains on record.\n";
        }
    }
    Stream << "\nDECISIONS\n";
    for (const AuditRecord& Record : Records)
    {
        if (Record.Action == "authorize" || Record.Action == "deny" || Record.Action == "execute" || Record.Action == "refuse" || Record.Action == "challenge")
        {
            Stream << "- " << Record.TimeUtc << " " << Record.Actor << " " << Record.Action << " " << Record.Subject;
            if (!Record.Detail.empty())
            {
                Stream << " | " << Record.Detail;
            }
            Stream << "\n";
        }
    }
    Stream << "\nWORLD TWIN / PHYSICS\n";
    Stream << "Physics probe decision: " << (bPhysicsProbeDecided
        ? (bPhysicsProbeAuthorized
            ? (bPhysicsProbeDeployed ? "authorized and deployed" : "authorized, deploy pending/failed")
            : "denied")
        : "not decided") << "\n";
    Stream << "Chaos contact against the surveyed mesh is a simulation twin interaction, not a physical experiment.\n";
    Stream << "\nFIELD FACILITIES (lifecycle)\n";
    if (FacilityRecords.empty())
    {
        Stream << "- none recorded\n";
    }
    for (const OULifecycle::LifecycleRecord& Facility : FacilityRecords)
    {
        Stream << "- " << OULifecycle::DescribeRecord(Facility) << "\n";
    }
    Stream << OULifecycle::StatusClaimLimit() << "\n";
    Stream << "\nRESEARCH HYPOTHESES\n";
    Stream << "Hypotheses are interpretations linked to observation fingerprints. They are not discoveries.\n";
    if (HypothesisRecords.empty())
    {
        Stream << "- none recorded\n";
    }
    for (const OUResearch::Hypothesis& Item : HypothesisRecords)
    {
        Stream << "- " << OUResearch::DescribeHypothesis(Item) << "\n";
        for (const std::string& Challenge : Item.Challenges)
        {
            Stream << "  Challenge: " << Challenge << "\n";
        }
        for (const std::string& Note : Item.ReplicationNotes)
        {
            Stream << "  Replication note: " << Note << "\n";
        }
    }
    Stream << OUResearch::ClaimLimit() << "\n";
    Stream << "\nMODULAR PARTS (PartBuilder registry)\n";
    if (Parts.AllCommitted().empty())
    {
        Stream << "- none recorded\n";
    }
    for (const OUPartRegistry::CommittedPart& Part : Parts.AllCommitted())
    {
        Stream << "- " << OULifecycle::DescribeRecord(Part.Lifecycle)
               << " mesh_label=" << (Part.Definition.MeshLabel.empty() ? "none" : Part.Definition.MeshLabel)
               << " sockets=" << Part.Definition.Sockets.size()
               << " fingerprint=" << Part.CommitFingerprint << "\n";
    }
    Stream << OUPartRegistry::ClaimLimit() << "\n";
    Stream << "\nPART MOUNTS\n";
    if (Parts.AllMounts().empty())
    {
        Stream << "- none recorded\n";
    }
    for (const OUPartRegistry::MountRecord& Mount : Parts.AllMounts())
    {
        Stream << "- mount " << Mount.MountId << " part=" << Mount.PartId << " facility=" << Mount.FacilityId
               << " socket=" << Mount.SocketName
               << " at z" << Mount.Zoom << "/x" << Mount.TileX << "/y" << Mount.TileY << "\n"
               << "  Observation: " << Mount.ObservationNotes << "\n"
               << "  Interpretation: " << Mount.InterpretationNotes << "\n";
    }
    Stream << OUPartRegistry::MountClaimLimit() << "\n";
    Stream << "\nEXPERIMENT RECIPES\n";
    if (ExperimentRunRecords.empty())
    {
        Stream << "- none recorded\n";
    }
    for (const OUExperiment::RecipeRun& Run : ExperimentRunRecords)
    {
        Stream << "- " << OUExperiment::DescribeRun(Run) << "\n";
    }
    Stream << OUExperiment::DescribeCapabilities(CapabilityRecords) << "\n";
    Stream << OUExperiment::ClaimLimit() << "\n";
    Stream << "\nSCAN LAYERS (base + detail)\n";
    if (ScanLayerRecords.empty())
    {
        Stream << "- none recorded\n";
    }
    for (const OUScanLayers::LayerRecord& Layer : ScanLayerRecords)
    {
        Stream << "- " << OUScanLayers::DescribeLayer(Layer) << "\n";
    }
    Stream << OUScanLayers::DescribeCoverage(OUScanLayers::Summarize(ScanLayerRecords)) << "\n";
    Stream << OUScanLayers::ClaimLimit() << "\n";
    Stream << "\nCOMMUNITY PACKS\n";
    Stream << "Staged pack: " << (bHasStagedPack ? OUCommunityPack::DescribePack(StagedPack) : "none") << "\n";
    Stream << "Authorized merges this session: " << CommunityPackMergeCount << "\n";
    Stream << OUCommunityPack::ClaimLimit() << "\n";
    Stream << "\nPERSISTENCE\n";
    Stream << "Catalog persisted: " << (bCatalogPersisted ? "yes" : "no") << "\n";
    Stream << OUSessionPersist::ClaimLimit() << "\n";
    Stream << "\nLIMITS\n";
    Stream << "This report records the session. It is not an independently replicated result.\n";
    Stream << "Procedural or synthetic inputs, if noted above, are not validated sensor reads.\n";
    Stream << "Iona is not an authority on what is true.\n";
    return Stream.str();
}

Proposal SurveySession::MakeProposal(ProposalKind Kind, const TileRecord* Tile) const
{
    Proposal Item;
    Item.Kind = Kind;
    if (Tile != nullptr)
    {
        Item.TileX = Tile->ObservationData.TileX;
        Item.TileY = Tile->ObservationData.TileY;
        Item.Zoom = Tile->ObservationData.Zoom;
    }
    switch (Kind)
    {
    case ProposalKind::LoadRegion:
        Item.Summary = "Load tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + " into the voxel volume.";
        Item.Consequence = "This requests a voxel volume load for the tile. It does not export a mesh and does not delete samples.";
        break;
    case ProposalKind::PreserveAnomaly:
        Item.Summary = "Preserve the unresolved anomaly candidate at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + ".";
        Item.Consequence = "This writes an unresolved-anomaly record. It does not declare a discovery and does not change the samples.";
        break;
    case ProposalKind::DeployPhysicsProbe:
        Item.Summary = "Deploy a Chaos physics probe onto the surveyed world twin at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + ".";
        Item.Consequence = "This drops a rigid-body probe onto the collision mesh built from observed elevation samples. Unreal Chaos simulates contact under labeled Earth gravity. This is a simulation twin interaction, not a physical experiment.";
        break;
    case ProposalKind::EstablishFieldFacility:
        Item.Summary = "Establish a survey staging pad at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + " (Prototype to Established).";
        Item.Consequence = "This creates a Prototype facility record and, if execution succeeds, promotes it to Established under human authorization. It places a labeled world marker only. It does not validate engineering, unlock a tech tree, or run PartBuilder.";
        break;
    case ProposalKind::FileResearchHypothesis:
        Item.Summary = "File a research hypothesis linked to the observation at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + ".";
        Item.Consequence = "This records an inspectable hypothesis (interpretation) with an observation fingerprint. It does not unlock capabilities, declare a discovery, or claim independent replication.";
        break;
    case ProposalKind::CommitModularPart:
        if (Parts.Current().bActive)
        {
            Item.Summary = "Commit Prototype modular part '" + Parts.Current().DisplayName + "' (" + Parts.Current().PartId
                + ") at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + " from the in-game PartBuilder draft.";
            Item.Consequence =
                "This authorize-commits the assembled PartBuilder draft (player or AI builder) as a Prototype part record. "
                "It does not cook assets, import CAD, or promote the part to Established.";
        }
        else
        {
            Item.Summary = "Commit a Prototype modular part (instrument mount) at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom)
                + " via the portable PartBuilder registry.";
            Item.Consequence =
                "This authorize-commits a Prototype part record with sockets and a mesh label. "
                "It does not cook assets or promote the part to Established. Open PartBuilder (B) or dispatch an AI builder (H) first.";
        }
        break;
    case ProposalKind::EstablishModularPart:
        Item.Summary = "Establish the committed Prototype modular part at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + " (Prototype to Established).";
        Item.Consequence = "This promotes the committed part lifecycle to Established under human authorization. It does not cook assets, validate engineering, or claim physical fitness.";
        break;
    case ProposalKind::RecordReplicationNote:
        Item.Summary = "Record a replication note against the filed research hypothesis at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + ".";
        Item.Consequence = "This appends a replication attempt note to the hypothesis. It is not independent physical replication and does not rewrite the linked observation.";
        break;
    case ProposalKind::MountPartOnFacility:
        Item.Summary = "Mount the Established modular part onto the Established field facility at tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + ".";
        Item.Consequence = "This records an authorized socket mount linking the part to the facility. It places a world marker only. It is not a cooked asset pack and not engineering validation.";
        break;
    case ProposalKind::RunExperimentRecipe:
    {
        const OUExperiment::RecipeDefinition* Recipe = NextAvailableRecipe();
        const std::string RecipeTitle = Recipe != nullptr ? Recipe->Title : "field experiment recipe";
        const std::string RecipeId = Recipe != nullptr ? Recipe->Id : "recipe.unavailable";
        Item.Summary = "Run experiment recipe '" + RecipeId + "' (" + RecipeTitle + ") at tile "
            + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + ".";
        Item.Consequence =
            "This records an authorized method recipe run with observation protocol and interpretation kept separate. "
            "It may award a method capability label. It is not a tech-tree unlock and not a physical experiment.";
        break;
    }
    case ProposalKind::ContributeScanDetail:
        Item.Summary = "Contribute a higher-quality scan detail overlay on the base layer at tile "
            + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + ".";
        Item.Consequence =
            "This records an authorized detail layer over the coarse base map for this tile. "
            "The base layer stays on record. This is not GIS ground truth and not a physical experiment.";
        break;
    case ProposalKind::MergeCommunityPack:
        Item.Summary = bHasStagedPack
            ? ("Merge staged community pack '" + StagedPack.PackId + "' (" + StagedPack.Title + ") into local scan layers.")
            : "Merge a staged community scan-detail pack into local scan layers.";
        Item.Consequence =
            "This authorize-merges shareable detail overlays onto the local foundation map. "
            "Existing local detail is not overwritten. This is not an online workshop sync and not a physical experiment.";
        break;
    case ProposalKind::ExportMesh:
        Item.Summary = "Export a RealityScan mesh for tile " + TileLabel(Item.TileX, Item.TileY, Item.Zoom) + ".";
        Item.Consequence = "This writes a mesh and metadata file for the tile. It does not claim the mesh is a validated sensor product.";
        break;
    case ProposalKind::RebuildVolume:
        Item.Summary = "Rebuild dirty chunks in the loaded voxel volume.";
        Item.Consequence = "This asks the volume to rebuild dirty chunks. It does not by itself prove a surface was extracted.";
        break;
    case ProposalKind::FileFieldReport:
        Item.Summary = "File the field report for this session.";
        Item.Consequence = "This files the session report. It does not make the report an independently replicated result.";
        break;
    case ProposalKind::None:
        break;
    }
    return Item;
}

Proposal SurveySession::NextProposal() const
{
    // Staged community packs surface immediately so import → Ask → authorize works
    // without waiting out the facility / recipe chain.
    if (bHasStagedPack && !bCommunityPackMergeDecided)
    {
        return MakeProposal(ProposalKind::MergeCommunityPack, FindLast());
    }
    for (const TileRecord& Tile : Tiles)
    {
        if (Tile.InterpretationData.bAnomalyCandidate && !Tile.bPreserveDecided)
        {
            return MakeProposal(ProposalKind::PreserveAnomaly, &Tile);
        }
    }
    if (!bPhysicsProbeDecided)
    {
        const TileRecord* ProbeTile = FindLast();
        if (ProbeTile == nullptr || ProbeTile->ObservationData.SampleCount <= 0)
        {
            for (const TileRecord& Candidate : Tiles)
            {
                if (Candidate.ObservationData.SampleCount > 0)
                {
                    ProbeTile = &Candidate;
                    break;
                }
            }
        }
        if (ProbeTile != nullptr && ProbeTile->ObservationData.SampleCount > 0)
        {
            return MakeProposal(ProposalKind::DeployPhysicsProbe, ProbeTile);
        }
    }
    if (bPhysicsProbeDecided && !bScanDetailDecided)
    {
        const TileRecord* DetailTile = nullptr;
        for (const TileRecord& Candidate : Tiles)
        {
            if (Candidate.ObservationData.SampleCount > 0
                && OUScanLayers::FindBase(
                       ScanLayerRecords,
                       Candidate.ObservationData.TileX,
                       Candidate.ObservationData.TileY,
                       Candidate.ObservationData.Zoom)
                && !OUScanLayers::HasDetail(
                       ScanLayerRecords,
                       Candidate.ObservationData.TileX,
                       Candidate.ObservationData.TileY,
                       Candidate.ObservationData.Zoom))
            {
                DetailTile = &Candidate;
                break;
            }
        }
        if (DetailTile == nullptr)
        {
            DetailTile = FindLast();
        }
        if (DetailTile != nullptr && DetailTile->ObservationData.SampleCount > 0)
        {
            return MakeProposal(ProposalKind::ContributeScanDetail, DetailTile);
        }
    }
    if (bPhysicsProbeDecided && bScanDetailDecided && !bFacilityEstablishDecided)
    {
        const TileRecord* FacilityTile = FindLast();
        if (FacilityTile == nullptr || FacilityTile->ObservationData.SampleCount <= 0)
        {
            for (const TileRecord& Candidate : Tiles)
            {
                if (Candidate.ObservationData.SampleCount > 0)
                {
                    FacilityTile = &Candidate;
                    break;
                }
            }
        }
        if (FacilityTile != nullptr && FacilityTile->ObservationData.SampleCount > 0)
        {
            return MakeProposal(ProposalKind::EstablishFieldFacility, FacilityTile);
        }
    }
    if (bFacilityEstablishDecided && !bResearchHypothesisDecided)
    {
        const TileRecord* ResearchTile = FindLast();
        if (ResearchTile == nullptr || ResearchTile->ObservationData.SampleCount <= 0)
        {
            for (const TileRecord& Candidate : Tiles)
            {
                if (Candidate.ObservationData.SampleCount > 0)
                {
                    ResearchTile = &Candidate;
                    break;
                }
            }
        }
        if (ResearchTile != nullptr && ResearchTile->ObservationData.SampleCount > 0)
        {
            return MakeProposal(ProposalKind::FileResearchHypothesis, ResearchTile);
        }
    }
    if (bResearchHypothesisDecided && !bPartCommitDecided)
    {
        const TileRecord* PartTile = FindLast();
        if (PartTile == nullptr || PartTile->ObservationData.SampleCount <= 0)
        {
            for (const TileRecord& Candidate : Tiles)
            {
                if (Candidate.ObservationData.SampleCount > 0)
                {
                    PartTile = &Candidate;
                    break;
                }
            }
        }
        if (PartTile != nullptr && PartTile->ObservationData.SampleCount > 0)
        {
            return MakeProposal(ProposalKind::CommitModularPart, PartTile);
        }
    }
    if (bPartCommitAuthorized && bPartCommitExecuted && !bPartEstablishDecided)
    {
        const TileRecord* EstablishTile = FindLast();
        if (!Parts.AllCommitted().empty())
        {
            const OUPartRegistry::CommittedPart& Part = Parts.AllCommitted().front();
            for (const TileRecord& Candidate : Tiles)
            {
                if (Candidate.ObservationData.TileX == Part.Definition.TileX
                    && Candidate.ObservationData.TileY == Part.Definition.TileY
                    && Candidate.ObservationData.Zoom == Part.Definition.Zoom)
                {
                    EstablishTile = &Candidate;
                    break;
                }
            }
        }
        if (EstablishTile != nullptr && EstablishTile->ObservationData.SampleCount > 0)
        {
            return MakeProposal(ProposalKind::EstablishModularPart, EstablishTile);
        }
    }
    if (bResearchHypothesisAuthorized && bResearchHypothesisExecuted && !bReplicationNoteDecided)
    {
        const TileRecord* ReplicationTile = nullptr;
        if (!HypothesisRecords.empty())
        {
            for (const TileRecord& Candidate : Tiles)
            {
                if (Candidate.ObservationData.TileX == HypothesisRecords.front().TileX
                    && Candidate.ObservationData.TileY == HypothesisRecords.front().TileY
                    && Candidate.ObservationData.Zoom == HypothesisRecords.front().Zoom)
                {
                    ReplicationTile = &Candidate;
                    break;
                }
            }
        }
        if (ReplicationTile == nullptr)
        {
            ReplicationTile = FindLast();
        }
        if (ReplicationTile != nullptr && ReplicationTile->ObservationData.SampleCount > 0)
        {
            return MakeProposal(ProposalKind::RecordReplicationNote, ReplicationTile);
        }
    }
    if (bPartEstablishAuthorized && bPartEstablishExecuted && bFacilityEstablishAuthorized && bFacilityEstablishExecuted
        && !bPartMountDecided)
    {
        const TileRecord* MountTile = FindLast();
        if (!FacilityRecords.empty())
        {
            const OULifecycle::LifecycleRecord& Facility = FacilityRecords.front();
            for (const TileRecord& Candidate : Tiles)
            {
                if (Candidate.ObservationData.TileX == Facility.TileX
                    && Candidate.ObservationData.TileY == Facility.TileY
                    && Candidate.ObservationData.Zoom == Facility.Zoom)
                {
                    MountTile = &Candidate;
                    break;
                }
            }
        }
        if (MountTile != nullptr && MountTile->ObservationData.SampleCount > 0)
        {
            return MakeProposal(ProposalKind::MountPartOnFacility, MountTile);
        }
    }
    // Chain available recipes after a successful mount. A denial stops further recipe proposals;
    // a completed authorize+execute frees the next Available recipe (e.g. site consistency).
    const bool bExperimentChainOpen = !bExperimentRunDecided
        || (bExperimentRunAuthorized && bExperimentRunExecuted);
    if (bPartMountAuthorized && bPartMountExecuted && bExperimentChainOpen)
    {
        const OUExperiment::RecipeDefinition* Recipe = NextAvailableRecipe();
        if (Recipe != nullptr)
        {
            const TileRecord* ExperimentTile = FindLast();
            if (!FacilityRecords.empty())
            {
                const OULifecycle::LifecycleRecord& Facility = FacilityRecords.front();
                for (const TileRecord& Candidate : Tiles)
                {
                    if (Candidate.ObservationData.TileX == Facility.TileX
                        && Candidate.ObservationData.TileY == Facility.TileY
                        && Candidate.ObservationData.Zoom == Facility.Zoom)
                    {
                        ExperimentTile = &Candidate;
                        break;
                    }
                }
            }
            if (ExperimentTile != nullptr && ExperimentTile->ObservationData.SampleCount > 0)
            {
                return MakeProposal(ProposalKind::RunExperimentRecipe, ExperimentTile);
            }
        }
    }
    for (const TileRecord& Tile : Tiles)
    {
        if (Tile.ObservationData.SampleCount > 0 && !Tile.bLoadDecided)
        {
            return MakeProposal(ProposalKind::LoadRegion, &Tile);
        }
    }
    const Progress State = GetProgress();
    if (State.TilesMeasured >= ExportThreshold && !bExportDecided)
    {
        const TileRecord* Tile = FindLast();
        if (Tile == nullptr || Tile->ObservationData.SampleCount <= 0)
        {
            for (const TileRecord& Candidate : Tiles)
            {
                if (Candidate.ObservationData.SampleCount > 0)
                {
                    Tile = &Candidate;
                    break;
                }
            }
        }
        return MakeProposal(ProposalKind::ExportMesh, Tile);
    }
    if (State.LoadsAuthorized > 0 && !bRebuildDecided && bExportDecided)
    {
        return MakeProposal(ProposalKind::RebuildVolume, nullptr);
    }
    if (State.bReadyForReport)
    {
        return MakeProposal(ProposalKind::FileFieldReport, nullptr);
    }
    return Proposal();
}

void SurveySession::ConsiderProposal(std::vector<Line>& Lines)
{
    if (!bPresent || PendingProposal.Kind != ProposalKind::None || OpenToken.bValid)
    {
        return;
    }
    Proposal Next = NextProposal();
    if (Next.Kind == ProposalKind::None)
    {
        return;
    }
    Next.Id = NextProposalId++;
    PendingProposal = Next;
    std::ostringstream Text;
    Text << "Proposal: " << Next.Summary << " " << Next.Consequence << " " << AuthorizationPhrase();
    Lines.push_back(Speak(LineKind::Proposal, Text.str()));
    Audit("Iona", "propose", ToString(Next.Kind), Next.Summary + " " + Next.Consequence, true, false, "");
}

std::vector<Line> SurveySession::Observe(const Observation& Obs)
{
    std::vector<Line> Lines;
    const bool bRepeat = FindTile(Obs.TileX, Obs.TileY, Obs.Zoom) != nullptr;
    TileRecord* Tile = FindMutable(Obs.TileX, Obs.TileY, Obs.Zoom);
    if (Tile == nullptr)
    {
        Tiles.push_back(TileRecord());
        Tile = &Tiles.back();
    }
    Tile->ObservationData = Obs;
    Tile->InterpretationData = Interpret(Obs);
    if (Tile->Dissents.empty())
    {
        Tile->DisplayConfidence = Tile->InterpretationData.Confidence;
    }
    LastX = Obs.TileX;
    LastY = Obs.TileY;
    LastZoom = Obs.Zoom;
    bHasLastTile = true;

    const std::string Fingerprint = FingerprintOf(CanonicalObservation(Obs));
    Audit("investigator", "observe", TileLabel(Obs.TileX, Obs.TileY, Obs.Zoom), DescribeObservation(Obs), false, false, Fingerprint);
    Audit("Iona", "interpret", TileLabel(Obs.TileX, Obs.TileY, Obs.Zoom), Tile->InterpretationData.Text, false, false, Fingerprint);

    if (!bPresent)
    {
        ++MissedObservations;
        return Lines;
    }

    if (bRepeat)
    {
        Lines.push_back(Speak(LineKind::System, "Repeat observation of tile " + TileLabel(Obs.TileX, Obs.TileY, Obs.Zoom) + ". Decisions already on this tile stay on record."));
    }
    Lines.push_back(Speak(LineKind::Observation, DescribeObservation(Obs)));
    Lines.push_back(Speak(LineKind::Interpretation, Tile->InterpretationData.Text));
    Lines.push_back(Speak(LineKind::Uncertainty, Tile->InterpretationData.Uncertainty));
    if (Obs.SampleCount > 0)
    {
        std::string LayerLimit;
        const std::string Source = Obs.SourceLabels.empty() ? "survey.base" : Obs.SourceLabels.front();
        if (OUScanLayers::EnsureBaseLayer(
                ScanLayerRecords,
                Obs.TileX,
                Obs.TileY,
                Obs.Zoom,
                16,
                Obs.SampleCount,
                Source,
                LayerLimit))
        {
            Lines.push_back(Speak(
                LineKind::System,
                "Base-layer map sample recorded for this tile (coarse foundation). Higher-quality detail scans can overlay it later. "
                    + LayerLimit));
        }
    }
    ConsiderProposal(Lines);
    return Lines;
}

std::vector<Line> SurveySession::Ask()
{
    std::vector<Line> Lines;
    Audit("investigator", "ask", bHasLastTile ? TileLabel(LastX, LastY, LastZoom) : "none", "Asked Iona about the current record.", false, false, "");
    if (!bPresent)
    {
        Lines.push_back(Speak(LineKind::System, "Iona is dismissed. The survey record is still available. Recall Iona to hear an explanation."));
        return Lines;
    }
    if (!bHasLastTile)
    {
        Lines.push_back(Speak(LineKind::Limit, "I have no tile on record yet. Walk onto a surveyed tile and I will separate the observation from any interpretation."));
        Lines.push_back(Speak(LineKind::Limit, "I am not an authority on what is true."));
        if (bHasStagedPack)
        {
            Lines.push_back(Speak(LineKind::System, "A community scan-detail pack is staged: " + OUCommunityPack::DescribePack(StagedPack)));
            ConsiderProposal(Lines);
        }
        return Lines;
    }
    const TileRecord* Tile = FindLast();
    if (Tile == nullptr)
    {
        Lines.push_back(Speak(LineKind::Limit, "The last tile is missing from the record. I will not invent it."));
        return Lines;
    }
    Lines.push_back(Speak(LineKind::Observation, DescribeObservation(Tile->ObservationData)));
    Lines.push_back(Speak(LineKind::Interpretation, Tile->InterpretationData.Text));
    Lines.push_back(Speak(LineKind::Uncertainty, Tile->InterpretationData.Uncertainty));
    if (Tile->DisplayConfidence + 0.001f < Tile->InterpretationData.Confidence)
    {
        Lines.push_back(Speak(LineKind::Acknowledgement, "Display confidence is " + FormatFixed(Tile->DisplayConfidence, 2) + " after a challenge. The original interpretation remains on record."));
    }
    if (PendingProposal.Kind != ProposalKind::None)
    {
        Lines.push_back(Speak(LineKind::Proposal, "Proposal still waiting: " + PendingProposal.Summary + " " + AuthorizationPhrase()));
    }
    else if (!GetProgress().bReadyForReport)
    {
        const std::string Missing = MissingGoalsText();
        if (!Missing.empty())
        {
            Lines.push_back(Speak(LineKind::System, "Still open: " + Missing));
        }
    }
    if (!HypothesisRecords.empty() || !Parts.AllCommitted().empty() || !ExperimentRunRecords.empty())
    {
        Lines.push_back(Speak(LineKind::System, "Field journal is available (J in play, or ou.ShowJournal). It lists facilities, hypotheses, parts, mounts, and recipes as records, not scores."));
    }
    if (bHasStagedPack)
    {
        Lines.push_back(Speak(LineKind::System, "A community scan-detail pack is staged: " + OUCommunityPack::DescribePack(StagedPack)));
    }
    ConsiderProposal(Lines);
    return Lines;
}

std::vector<Line> SurveySession::RequestReport()
{
    std::vector<Line> Lines;
    if (bReportFiled)
    {
        Lines.push_back(Speak(LineKind::System, "The field report is already filed. I will not rewrite it."));
        return Lines;
    }
    if (OpenToken.bValid)
    {
        Lines.push_back(Speak(LineKind::System, "An authorization is already open and has not been executed."));
        return Lines;
    }
    if (PendingProposal.Kind == ProposalKind::FileFieldReport)
    {
        Lines.push_back(Speak(LineKind::Proposal, "Proposal still waiting: " + PendingProposal.Summary + " " + AuthorizationPhrase()));
        return Lines;
    }
    if (PendingProposal.Kind != ProposalKind::None)
    {
        Lines.push_back(Speak(LineKind::System, "Finish the open decision before filing. Waiting on " + std::string(ToString(PendingProposal.Kind)) + "."));
        return Lines;
    }
    if (!GetProgress().bReadyForReport)
    {
        Lines.push_back(Speak(LineKind::Limit, "The report is not ready. " + MissingGoalsText()));
        return Lines;
    }
    ConsiderProposal(Lines);
    if (Lines.empty())
    {
        Lines.push_back(Speak(LineKind::System, "No report proposal was queued."));
    }
    return Lines;
}

std::vector<Line> SurveySession::BeginPartDraft(int TileX, int TileY, int Zoom)
{
    std::vector<Line> Lines;
    if (bPartCommitDecided || !Parts.AllCommitted().empty())
    {
        Lines.push_back(Speak(
            LineKind::System,
            "A modular part commit is already decided or on record. Clear is unavailable; use the field journal to inspect it."));
        return Lines;
    }
    if (PendingProposal.Kind == ProposalKind::CommitModularPart || OpenToken.bValid)
    {
        Lines.push_back(Speak(
            LineKind::System,
            "Finish the open CommitModularPart decision before starting a new PartBuilder draft."));
        return Lines;
    }
    OUPartBuilder::BeginDraft(
        Parts,
        "part.player_mount",
        "Player instrument mount",
        TileX,
        TileY,
        Zoom);
    PartMeshPresetIndex = OUPartBuilder::ApplyMeshPreset(Parts, 0);
    PartNextSocketPresetIndex = 0;
    Audit(
        "investigator",
        "part_builder_begin",
        TileLabel(TileX, TileY, Zoom),
        "Opened an in-game PartBuilder draft.",
        false,
        false,
        "");
    Lines.push_back(Speak(
        LineKind::Observation,
        "PartBuilder draft opened: " + Parts.Current().DisplayName + " (" + Parts.Current().PartId
            + ") at " + TileLabel(TileX, TileY, Zoom) + ". Mesh preset applied: " + Parts.Current().MeshLabel + "."));
    Lines.push_back(Speak(LineKind::Limit, OUPartBuilder::ClaimLimit()));
    return Lines;
}

std::vector<Line> SurveySession::CyclePartDraftMesh()
{
    std::vector<Line> Lines;
    if (!Parts.Current().bActive)
    {
        Lines.push_back(Speak(LineKind::Limit, "No active PartBuilder draft. Press N in PartBuilder to begin one."));
        return Lines;
    }
    PartMeshPresetIndex = OUPartBuilder::CycleMeshPreset(Parts, PartMeshPresetIndex);
    Lines.push_back(Speak(
        LineKind::Observation,
        "PartBuilder mesh label set to " + Parts.Current().MeshLabel + " (placeholder geometry tag, not a cooked asset)."));
    return Lines;
}

std::vector<Line> SurveySession::AddPartDraftSocket()
{
    std::vector<Line> Lines;
    if (!Parts.Current().bActive)
    {
        Lines.push_back(Speak(LineKind::Limit, "No active PartBuilder draft. Press N in PartBuilder to begin one."));
        return Lines;
    }
    const int Added = OUPartBuilder::AddSocketPreset(Parts, PartNextSocketPresetIndex);
    if (Added < 0)
    {
        Lines.push_back(Speak(LineKind::Limit, "PartBuilder could not add a socket preset."));
        return Lines;
    }
    PartNextSocketPresetIndex = Added + 1;
    const OUPartRegistry::Socket& Socket = Parts.Current().Sockets.back();
    Lines.push_back(Speak(
        LineKind::Observation,
        "PartBuilder socket recorded: " + Socket.Name + " (tag " + Socket.CompatibleTag + "). Sockets on draft: "
            + std::to_string(Parts.Current().Sockets.size()) + "."));
    return Lines;
}

std::vector<Line> SurveySession::ClearPartDraft()
{
    std::vector<Line> Lines;
    if (PendingProposal.Kind == ProposalKind::CommitModularPart || (OpenToken.bValid && OpenToken.Kind == ProposalKind::CommitModularPart))
    {
        Lines.push_back(Speak(
            LineKind::System,
            "A CommitModularPart decision is open. Authorize or deny it before clearing the PartBuilder draft."));
        return Lines;
    }
    if (!Parts.Current().bActive)
    {
        Lines.push_back(Speak(LineKind::System, "No active PartBuilder draft to clear."));
        return Lines;
    }
    OUPartBuilder::ClearDraft(Parts);
    PartMeshPresetIndex = 0;
    PartNextSocketPresetIndex = 0;
    Audit("investigator", "part_builder_clear", "draft", "Cleared the in-game PartBuilder draft.", false, false, "");
    Lines.push_back(Speak(LineKind::System, "PartBuilder draft cleared. Press N to begin again."));
    return Lines;
}

std::vector<Line> SurveySession::ProposePartCommit()
{
    std::vector<Line> Lines;
    if (bPartCommitDecided)
    {
        Lines.push_back(Speak(LineKind::System, "A modular part commit is already decided for this session."));
        return Lines;
    }
    if (OpenToken.bValid)
    {
        Lines.push_back(Speak(LineKind::System, "An authorization is already open and has not been executed."));
        return Lines;
    }
    if (PendingProposal.Kind == ProposalKind::CommitModularPart)
    {
        Lines.push_back(Speak(LineKind::Proposal, "Proposal still waiting: " + PendingProposal.Summary + " " + AuthorizationPhrase()));
        return Lines;
    }
    if (PendingProposal.Kind != ProposalKind::None)
    {
        Lines.push_back(Speak(
            LineKind::System,
            "Finish the open decision before proposing a PartBuilder commit. Waiting on "
                + std::string(ToString(PendingProposal.Kind)) + "."));
        return Lines;
    }
    const OUPartRegistry::ValidationReport Report = Parts.Validate();
    if (!Parts.Current().bActive || !Report.bReady)
    {
        Lines.push_back(Speak(
            LineKind::Limit,
            "PartBuilder draft is not ready to propose. " + Report.Summary + " " + OUPartBuilder::ClaimLimit()));
        return Lines;
    }

    const TileRecord* Tile = FindTile(Parts.Current().TileX, Parts.Current().TileY, Parts.Current().Zoom);
    if (Tile == nullptr)
    {
        Tile = FindLast();
    }
    if (Tile == nullptr)
    {
        Lines.push_back(Speak(
            LineKind::Limit,
            "No surveyed tile is available for the PartBuilder commit proposal. Walk a measured tile, then begin a draft."));
        return Lines;
    }

    PendingProposal = MakeProposal(ProposalKind::CommitModularPart, Tile);
    Audit(
        "investigator",
        "propose",
        ToString(PendingProposal.Kind),
        PendingProposal.Summary,
        true,
        false,
        "");
    Lines.push_back(Speak(LineKind::Proposal, PendingProposal.Summary + " " + AuthorizationPhrase()));
    Lines.push_back(Speak(LineKind::Limit, PendingProposal.Consequence));
    Lines.push_back(Speak(LineKind::Limit, OUPartBuilder::ClaimLimit()));
    return Lines;
}

std::vector<Line> SurveySession::DispatchBuilderAgent(const std::string& AgentId, int TileX, int TileY, int Zoom)
{
    std::vector<Line> Lines;
    if (bPartCommitDecided || !Parts.AllCommitted().empty())
    {
        OUBuilderAgent::Assign(
            Builder,
            AgentId.empty() ? OUBuilderAgent::DefaultAgentId() : AgentId,
            OUBuilderAgent::DefaultDisplayName(),
            TileX,
            TileY,
            Zoom);
        OUBuilderAgent::MarkBlocked(
            Builder,
            "A modular part commit is already decided or on record for this session.");
        Lines.push_back(Speak(LineKind::System, Builder.Status));
        Lines.push_back(Speak(LineKind::Limit, OUBuilderAgent::ClaimLimit()));
        return Lines;
    }
    if (OpenToken.bValid || PendingProposal.Kind == ProposalKind::CommitModularPart)
    {
        OUBuilderAgent::Assign(
            Builder,
            AgentId.empty() ? OUBuilderAgent::DefaultAgentId() : AgentId,
            OUBuilderAgent::DefaultDisplayName(),
            TileX,
            TileY,
            Zoom);
        OUBuilderAgent::MarkBlocked(
            Builder,
            "Finish the open CommitModularPart decision before dispatching a builder.");
        Lines.push_back(Speak(LineKind::System, Builder.Status));
        Lines.push_back(Speak(LineKind::Limit, OUBuilderAgent::ClaimLimit()));
        return Lines;
    }

    OUBuilderAgent::Assign(
        Builder,
        AgentId.empty() ? OUBuilderAgent::DefaultAgentId() : AgentId,
        OUBuilderAgent::DefaultDisplayName(),
        TileX,
        TileY,
        Zoom);
    Builder.CurrentStep = OUBuilderAgent::Step::Traveling;
    Builder.Status = Builder.DisplayName + " traveling to z" + std::to_string(Zoom) + "/x"
        + std::to_string(TileX) + "/y" + std::to_string(TileY)
        + " to assemble a Prototype PartBuilder draft.";
    Audit(
        "builder",
        "dispatch",
        Builder.AgentId,
        Builder.Status,
        false,
        false,
        "");
    Lines.push_back(Speak(LineKind::Observation, Builder.Status));
    Lines.push_back(Speak(LineKind::Limit, OUBuilderAgent::ClaimLimit()));
    return Lines;
}

std::vector<Line> SurveySession::NotifyBuilderAgentTraveling()
{
    std::vector<Line> Lines;
    if (!Builder.bActive)
    {
        Lines.push_back(Speak(LineKind::Limit, "No AI builder agent is active."));
        return Lines;
    }
    if (Builder.CurrentStep == OUBuilderAgent::Step::Assigned)
    {
        Builder.CurrentStep = OUBuilderAgent::Step::Traveling;
        Builder.Status = Builder.DisplayName + " is traveling to the assigned build tile.";
    }
    Lines.push_back(Speak(LineKind::Observation, Builder.Status));
    return Lines;
}

std::vector<Line> SurveySession::NotifyBuilderAgentArrived()
{
    std::vector<Line> Lines;
    std::string Limit;
    if (!OUBuilderAgent::MarkArrived(Builder, Limit))
    {
        Lines.push_back(Speak(LineKind::Limit, Limit));
        return Lines;
    }
    Audit(
        "builder",
        "arrive",
        Builder.AgentId,
        Builder.Status,
        false,
        false,
        "");
    Lines.push_back(Speak(LineKind::Observation, Builder.Status));
    // Immediately assemble + propose so the playable loop does not stall without a Tick driver.
    const std::vector<Line> Advanced = AdvanceBuilderAgent();
    Lines.insert(Lines.end(), Advanced.begin(), Advanced.end());
    return Lines;
}

std::vector<Line> SurveySession::AdvanceBuilderAgent()
{
    std::vector<Line> Lines;
    if (!Builder.bActive)
    {
        Lines.push_back(Speak(LineKind::Limit, "No AI builder agent is active."));
        return Lines;
    }

    if (Builder.CurrentStep == OUBuilderAgent::Step::Assembling
        || Builder.CurrentStep == OUBuilderAgent::Step::Assigned
        || Builder.CurrentStep == OUBuilderAgent::Step::Traveling)
    {
        if (Builder.CurrentStep == OUBuilderAgent::Step::Assigned
            || Builder.CurrentStep == OUBuilderAgent::Step::Traveling)
        {
            std::string ArriveLimit;
            OUBuilderAgent::MarkArrived(Builder, ArriveLimit);
        }

        if (bPartCommitDecided || !Parts.AllCommitted().empty())
        {
            OUBuilderAgent::MarkBlocked(Builder, "A modular part is already committed for this session.");
            Lines.push_back(Speak(LineKind::System, Builder.Status));
            return Lines;
        }
        if (OpenToken.bValid || (PendingProposal.Kind != ProposalKind::None
                && PendingProposal.Kind != ProposalKind::CommitModularPart))
        {
            // Keep the assembled draft ready, but do not steal another open decision.
            if (!Parts.Current().bActive || Parts.Current().PartId != OUBuilderAgent::DefaultPartId())
            {
                OUPartBuilder::BeginDraft(
                    Parts,
                    OUBuilderAgent::DefaultPartId(),
                    OUBuilderAgent::DefaultPartDisplayName(),
                    Builder.TileX,
                    Builder.TileY,
                    Builder.Zoom);
                PartMeshPresetIndex = OUPartBuilder::ApplyMeshPreset(Parts, 0);
                PartNextSocketPresetIndex = 0;
                OUPartBuilder::AddSocketPreset(Parts, 0);
                PartNextSocketPresetIndex = 1;
                Parts.SetObservationNotes(
                    "AI builder PartBuilder draft. Mesh label is a placeholder geometry tag, not a cooked asset.");
                Parts.SetInterpretationNotes(
                    "Assembled by a local builder FSM. Draft readiness is not Established status and not engineering validation.");
            }
            std::string AssembledLimit;
            OUBuilderAgent::MarkAssembled(Builder, AssembledLimit);
            OUBuilderAgent::MarkBlocked(
                Builder,
                "Waiting for the open non-commit decision to finish before proposing CommitModularPart.");
            Lines.push_back(Speak(LineKind::System, Builder.Status));
            Lines.push_back(Speak(LineKind::Limit, OUBuilderAgent::ClaimLimit()));
            return Lines;
        }

        OUPartBuilder::BeginDraft(
            Parts,
            OUBuilderAgent::DefaultPartId(),
            OUBuilderAgent::DefaultPartDisplayName(),
            Builder.TileX,
            Builder.TileY,
            Builder.Zoom);
        PartMeshPresetIndex = OUPartBuilder::ApplyMeshPreset(Parts, 0);
        PartNextSocketPresetIndex = 0;
        OUPartBuilder::AddSocketPreset(Parts, 0);
        PartNextSocketPresetIndex = 1;
        Parts.SetObservationNotes(
            "AI builder PartBuilder draft. Mesh label is a placeholder geometry tag, not a cooked asset.");
        Parts.SetInterpretationNotes(
            "Assembled by a local builder FSM. Draft readiness is not Established status and not engineering validation.");

        std::string AssembledLimit;
        OUBuilderAgent::MarkAssembled(Builder, AssembledLimit);
        Audit(
            "builder",
            "assemble",
            Builder.AgentId,
            "Assembled PartBuilder draft " + Parts.Current().PartId + " with mesh " + Parts.Current().MeshLabel
                + " and " + std::to_string(Parts.Current().Sockets.size()) + " socket(s).",
            false,
            false,
            "");
        Lines.push_back(Speak(
            LineKind::Observation,
            Builder.DisplayName + " assembled draft " + Parts.Current().DisplayName + " (" + Parts.Current().PartId
                + ") mesh " + Parts.Current().MeshLabel + "."));
    }

    if (Builder.CurrentStep == OUBuilderAgent::Step::Proposing
        || Builder.CurrentStep == OUBuilderAgent::Step::Blocked)
    {
        if (PendingProposal.Kind == ProposalKind::CommitModularPart)
        {
            std::string ProposedLimit;
            OUBuilderAgent::MarkProposed(Builder, ProposedLimit);
            Audit(
                "builder",
                "propose",
                Builder.AgentId,
                "Attached to authorize-gated CommitModularPart for the AI builder draft.",
                true,
                false,
                "");
            Lines.push_back(Speak(
                LineKind::Proposal,
                Builder.DisplayName + " is waiting on CommitModularPart. " + AuthorizationPhrase()));
            Lines.push_back(Speak(LineKind::Limit, OUBuilderAgent::ClaimLimit()));
            return Lines;
        }
        if (PendingProposal.Kind != ProposalKind::None || OpenToken.bValid)
        {
            OUBuilderAgent::MarkBlocked(
                Builder,
                "Waiting for the open decision (" + std::string(ToString(PendingProposal.Kind))
                    + ") to finish before proposing CommitModularPart.");
            Lines.push_back(Speak(LineKind::System, Builder.Status));
            Lines.push_back(Speak(LineKind::Limit, OUBuilderAgent::ClaimLimit()));
            return Lines;
        }

        const std::vector<Line> ProposeLines = ProposePartCommit();
        Lines.insert(Lines.end(), ProposeLines.begin(), ProposeLines.end());
        if (PendingProposal.Kind == ProposalKind::CommitModularPart)
        {
            std::string ProposedLimit;
            OUBuilderAgent::MarkProposed(Builder, ProposedLimit);
            Audit(
                "builder",
                "propose",
                Builder.AgentId,
                "Queued authorize-gated CommitModularPart from AI builder draft.",
                true,
                false,
                "");
        }
        else
        {
            OUBuilderAgent::MarkBlocked(
                Builder,
                "Could not queue CommitModularPart. Draft may be incomplete or another decision is open.");
            Lines.push_back(Speak(LineKind::System, Builder.Status));
        }
        Lines.push_back(Speak(LineKind::Limit, OUBuilderAgent::ClaimLimit()));
        return Lines;
    }

    if (Builder.CurrentStep == OUBuilderAgent::Step::WaitingAuth)
    {
        Lines.push_back(Speak(
            LineKind::Proposal,
            Builder.DisplayName + " is waiting for human authorization of CommitModularPart. "
                + AuthorizationPhrase()));
        Lines.push_back(Speak(LineKind::Limit, OUBuilderAgent::ClaimLimit()));
        return Lines;
    }

    if (Builder.CurrentStep == OUBuilderAgent::Step::Complete)
    {
        Lines.push_back(Speak(LineKind::System, Builder.Status));
        return Lines;
    }

    Lines.push_back(Speak(LineKind::System, Builder.Status.empty() ? "Builder agent has no step to advance." : Builder.Status));
    return Lines;
}

void SurveySession::MarkAuthorized(const Proposal& Item)
{
    switch (Item.Kind)
    {
    case ProposalKind::LoadRegion:
        if (TileRecord* Tile = FindMutable(Item.TileX, Item.TileY, Item.Zoom))
        {
            Tile->bLoadDecided = true;
            Tile->bLoadAuthorized = true;
        }
        break;
    case ProposalKind::PreserveAnomaly:
        if (TileRecord* Tile = FindMutable(Item.TileX, Item.TileY, Item.Zoom))
        {
            Tile->bPreserveDecided = true;
            Tile->bPreserveAuthorized = true;
        }
        break;
    case ProposalKind::DeployPhysicsProbe:
        bPhysicsProbeDecided = true;
        bPhysicsProbeAuthorized = true;
        break;
    case ProposalKind::EstablishFieldFacility:
    {
        bFacilityEstablishDecided = true;
        bFacilityEstablishAuthorized = true;
        OULifecycle::LifecycleRecord Prototype = OULifecycle::MakePrototypeFacility(
            "facility.survey_staging_pad",
            "Survey staging pad",
            Item.TileX,
            Item.TileY,
            Item.Zoom);
        Prototype.bEstablishDecided = true;
        Prototype.bEstablishAuthorized = true;
        FacilityRecords.push_back(Prototype);
        break;
    }
    case ProposalKind::FileResearchHypothesis:
    {
        bResearchHypothesisDecided = true;
        bResearchHypothesisAuthorized = true;
        const TileRecord* Tile = FindTile(Item.TileX, Item.TileY, Item.Zoom);
        std::string Fingerprint;
        std::string Statement = "Terrain and source agreement at this tile are consistent enough to warrant a follow-up measurement plan.";
        if (Tile != nullptr)
        {
            Fingerprint = FingerprintOf(CanonicalObservation(Tile->ObservationData));
            if (Tile->InterpretationData.bAnomalyCandidate)
            {
                Statement = "The unresolved anomaly candidate at this tile warrants a follow-up measurement plan under controlled conditions.";
            }
            else if (Tile->ObservationData.bHarnessArtifact)
            {
                Statement = "The labeled harness artifact at this tile should be treated as calibration context, not as a field discovery claim.";
            }
        }
        OUResearch::Hypothesis Hypothesis = OUResearch::MakeOpenHypothesis(
            "hypothesis.survey_followup",
            Statement,
            Fingerprint,
            Item.TileX,
            Item.TileY,
            Item.Zoom);
        Hypothesis.bFiledDecided = true;
        Hypothesis.bFiledAuthorized = true;
        HypothesisRecords.push_back(Hypothesis);
        break;
    }
    case ProposalKind::CommitModularPart:
        bPartCommitDecided = true;
        bPartCommitAuthorized = true;
        break;
    case ProposalKind::EstablishModularPart:
        bPartEstablishDecided = true;
        bPartEstablishAuthorized = true;
        break;
    case ProposalKind::RecordReplicationNote:
        bReplicationNoteDecided = true;
        bReplicationNoteAuthorized = true;
        break;
    case ProposalKind::MountPartOnFacility:
        bPartMountDecided = true;
        bPartMountAuthorized = true;
        break;
    case ProposalKind::RunExperimentRecipe:
        bExperimentRunDecided = true;
        bExperimentRunAuthorized = true;
        break;
    case ProposalKind::ContributeScanDetail:
        bScanDetailDecided = true;
        bScanDetailAuthorized = true;
        break;
    case ProposalKind::MergeCommunityPack:
        bCommunityPackMergeDecided = true;
        bCommunityPackMergeAuthorized = true;
        break;
    case ProposalKind::ExportMesh:
        bExportDecided = true;
        bExportAuthorized = true;
        break;
    case ProposalKind::RebuildVolume:
        bRebuildDecided = true;
        bRebuildAuthorized = true;
        break;
    case ProposalKind::FileFieldReport:
    case ProposalKind::None:
        break;
    }
}

void SurveySession::MarkDenied(const Proposal& Item)
{
    switch (Item.Kind)
    {
    case ProposalKind::LoadRegion:
        if (TileRecord* Tile = FindMutable(Item.TileX, Item.TileY, Item.Zoom))
        {
            Tile->bLoadDecided = true;
            Tile->bLoadAuthorized = false;
        }
        break;
    case ProposalKind::PreserveAnomaly:
        if (TileRecord* Tile = FindMutable(Item.TileX, Item.TileY, Item.Zoom))
        {
            Tile->bPreserveDecided = true;
            Tile->bPreserveAuthorized = false;
        }
        break;
    case ProposalKind::DeployPhysicsProbe:
        bPhysicsProbeDecided = true;
        bPhysicsProbeAuthorized = false;
        break;
    case ProposalKind::EstablishFieldFacility:
        bFacilityEstablishDecided = true;
        bFacilityEstablishAuthorized = false;
        break;
    case ProposalKind::FileResearchHypothesis:
        bResearchHypothesisDecided = true;
        bResearchHypothesisAuthorized = false;
        break;
    case ProposalKind::CommitModularPart:
        Parts.DenyCommit();
        if (Parts.Current().bActive)
        {
            // Player cancelled a PartBuilder proposal; keep the draft and allow assemble → propose again.
            bPartCommitDecided = false;
            bPartCommitAuthorized = false;
            if (Builder.bActive
                && (Builder.CurrentStep == OUBuilderAgent::Step::WaitingAuth
                    || Builder.CurrentStep == OUBuilderAgent::Step::Proposing))
            {
                Builder.CurrentStep = OUBuilderAgent::Step::Proposing;
                Builder.Status = Builder.DisplayName
                    + " commit was denied. Draft kept — re-advance to propose again, or clear and re-dispatch.";
            }
        }
        else
        {
            bPartCommitDecided = true;
            bPartCommitAuthorized = false;
            if (Builder.bActive)
            {
                OUBuilderAgent::MarkBlocked(Builder, "CommitModularPart was denied without an active draft.");
            }
        }
        break;
    case ProposalKind::EstablishModularPart:
        bPartEstablishDecided = true;
        bPartEstablishAuthorized = false;
        break;
    case ProposalKind::RecordReplicationNote:
        bReplicationNoteDecided = true;
        bReplicationNoteAuthorized = false;
        break;
    case ProposalKind::MountPartOnFacility:
        bPartMountDecided = true;
        bPartMountAuthorized = false;
        break;
    case ProposalKind::RunExperimentRecipe:
        bExperimentRunDecided = true;
        bExperimentRunAuthorized = false;
        break;
    case ProposalKind::ContributeScanDetail:
        bScanDetailDecided = true;
        bScanDetailAuthorized = false;
        break;
    case ProposalKind::MergeCommunityPack:
        bCommunityPackMergeDecided = true;
        bCommunityPackMergeAuthorized = false;
        ClearStagedCommunityPack();
        break;
    case ProposalKind::ExportMesh:
        bExportDecided = true;
        bExportAuthorized = false;
        break;
    case ProposalKind::RebuildVolume:
        bRebuildDecided = true;
        bRebuildAuthorized = false;
        break;
    case ProposalKind::FileFieldReport:
    case ProposalKind::None:
        break;
    }
}

DecisionResult SurveySession::Authorize()
{
    DecisionResult Result;
    if (OpenToken.bValid)
    {
        Result.Lines = Feedback(LineKind::System, "An authorization is already open and has not been executed.");
        return Result;
    }
    if (PendingProposal.Kind == ProposalKind::None)
    {
        Result.Lines = Feedback(LineKind::System, "Nothing is waiting for authorization.");
        return Result;
    }

    const Proposal Item = PendingProposal;
    PendingProposal = Proposal();
    MarkAuthorized(Item);

    ActionToken Token;
    Token.bValid = true;
    Token.Nonce = NextNonce++;
    Token.ProposalId = Item.Id;
    Token.Kind = Item.Kind;
    Token.TileX = Item.TileX;
    Token.TileY = Item.TileY;
    Token.Zoom = Item.Zoom;
    OpenToken = Token;

    Audit("investigator", "authorize", ToString(Item.Kind), Item.Summary, true, true, "");
    if (Item.Kind == ProposalKind::FileFieldReport)
    {
        OpenToken.Payload = BuildReport();
        Token.Payload = OpenToken.Payload;
    }
    Result.Token = OpenToken;
    Result.Lines = Feedback(LineKind::Acknowledgement, std::string("Authorized. ") + Item.Summary + " I will not treat authorization as proof that the action succeeded.");
    return Result;
}

std::vector<Line> SurveySession::Deny()
{
    if (OpenToken.bValid)
    {
        return Feedback(LineKind::System, "An authorization is already open and has not been executed.");
    }
    if (PendingProposal.Kind == ProposalKind::None)
    {
        return Feedback(LineKind::System, "Nothing is waiting for a denial.");
    }
    const Proposal Item = PendingProposal;
    PendingProposal = Proposal();
    MarkDenied(Item);
    Audit("investigator", "deny", ToString(Item.Kind), Item.Summary, true, false, "");
    std::vector<Line> Lines = Feedback(LineKind::Acknowledgement, std::string("Denied. I will not do that. ") + Item.Summary);
    ConsiderProposal(Lines);
    return Lines;
}

std::vector<Line> SurveySession::Challenge(const std::string& Reason)
{
    const std::string CleanReason = Reason.empty() ? "No reason given." : Reason;
    TileRecord* Tile = FindLastMutable();
    if (Tile == nullptr)
    {
        return Feedback(LineKind::Limit, "There is no interpretation on record to challenge.");
    }
    if (Tile->ObservationData.SampleCount <= 0)
    {
        return Feedback(LineKind::Limit, "There is no interpretation on record to challenge. That tile has no measurement.");
    }
    Dissent Item;
    Item.Reason = CleanReason;
    Item.ConfidenceBefore = Tile->DisplayConfidence;
    Item.OriginalInterpretation = Tile->InterpretationData.Text;
    Tile->DisplayConfidence = Tile->DisplayConfidence - 0.15f;
    if (Tile->DisplayConfidence < 0.05f)
    {
        Tile->DisplayConfidence = 0.05f;
    }
    Item.ConfidenceAfter = Tile->DisplayConfidence;
    Tile->Dissents.push_back(Item);
    Audit("investigator", "challenge", TileLabel(Tile->ObservationData.TileX, Tile->ObservationData.TileY, Tile->ObservationData.Zoom), CleanReason + " | original: " + Item.OriginalInterpretation, false, false, FingerprintOf(CanonicalObservation(Tile->ObservationData)));
    return Feedback(LineKind::Acknowledgement, "Challenge recorded: " + CleanReason + ". Display confidence is now " + FormatFixed(Tile->DisplayConfidence, 2) + ". The original interpretation remains on record. The observation was not changed.");
}

std::vector<Line> SurveySession::Dismiss()
{
    if (!bPresent)
    {
        return Feedback(LineKind::System, "Iona is already dismissed.");
    }
    bPresent = false;
    Audit("investigator", "dismiss", "Iona", "Assistant dismissed. Proposals and speech stop. The record stays.", false, false, "");
    std::vector<Line> Lines;
    Lines.push_back(Speak(LineKind::Limit, "I will stop speaking and stop proposing. The survey record stays. Recall me if you want me back."));
    return Lines;
}

std::vector<Line> SurveySession::Recall()
{
    if (bPresent)
    {
        return Feedback(LineKind::System, "Iona is already present.");
    }
    bPresent = true;
    const int Missed = MissedObservations;
    MissedObservations = 0;
    Audit("investigator", "recall", "Iona", "Recalled after " + std::to_string(Missed) + " observation(s) while dismissed.", false, false, "");
    std::vector<Line> Lines;
    Lines.push_back(Speak(LineKind::Acknowledgement, "You recalled me. Observations recorded while I was away: " + std::to_string(Missed) + ". I did not propose while dismissed."));
    ConsiderProposal(Lines);
    return Lines;
}

std::vector<Line> SurveySession::NoteExecuted(const ActionToken& Token, const std::string& Outcome, bool bSucceeded)
{
    if (!Token.bValid || !OpenToken.bValid || Token.Nonce != OpenToken.Nonce || Token.Kind != OpenToken.Kind)
    {
        Audit("Iona", "refuse", ToString(Token.Kind), "Token did not match an open authorization. " + Outcome, true, false, "");
        return Feedback(LineKind::Limit, "Refused. That token does not match an open authorization.");
    }
    const ProposalKind Kind = OpenToken.Kind;
    const int TileX = OpenToken.TileX;
    const int TileY = OpenToken.TileY;
    const int Zoom = OpenToken.Zoom;
    OpenToken = ActionToken();
    bool bEffectiveSucceeded = bSucceeded;
    std::string EffectiveOutcome = Outcome;

    if (Kind == ProposalKind::LoadRegion)
    {
        if (TileRecord* Tile = FindMutable(TileX, TileY, Zoom))
        {
            Tile->bLoadExecuted = bSucceeded;
        }
    }
    else if (Kind == ProposalKind::PreserveAnomaly)
    {
        if (TileRecord* Tile = FindMutable(TileX, TileY, Zoom))
        {
            Tile->bPreserveExecuted = bSucceeded;
        }
    }
    else if (Kind == ProposalKind::DeployPhysicsProbe)
    {
        bPhysicsProbeDeployed = bSucceeded;
    }
    else if (Kind == ProposalKind::EstablishFieldFacility)
    {
        bFacilityEstablishExecuted = bSucceeded;
        if (bSucceeded)
        {
            for (OULifecycle::LifecycleRecord& Facility : FacilityRecords)
            {
                if (Facility.TileX == TileX && Facility.TileY == TileY && Facility.Zoom == Zoom
                    && Facility.Kind == OULifecycle::RecordKind::Facility
                    && Facility.Status == OULifecycle::EstablishmentStatus::Prototype)
                {
                    std::string Limit;
                    if (OULifecycle::PromoteToEstablished(Facility, Limit))
                    {
                        Facility.bEstablishExecuted = true;
                    }
                    break;
                }
            }
        }
    }
    else if (Kind == ProposalKind::FileResearchHypothesis)
    {
        bResearchHypothesisExecuted = bSucceeded;
        if (bSucceeded)
        {
            for (OUResearch::Hypothesis& Item : HypothesisRecords)
            {
                if (Item.TileX == TileX && Item.TileY == TileY && Item.Zoom == Zoom && Item.bFiledAuthorized)
                {
                    Item.bFiledExecuted = true;
                    break;
                }
            }
        }
    }
    else if (Kind == ProposalKind::CommitModularPart)
    {
        bool bPartOk = false;
        std::string PartLimit = OUPartRegistry::ClaimLimit();
        if (bSucceeded)
        {
            const bool bPlayerDraftReady = Parts.Current().bActive && Parts.Validate().bReady;
            if (!bPlayerDraftReady)
            {
                Parts.Clear();
                Parts.BeginPart("part.instrument_mount", "Survey instrument mount", TileX, TileY, Zoom);
                Parts.SetMeshLabel("engine.basic_cylinder");
                Parts.AddSocket("mount", "instrument", "Observation: socket reserved for a future instrument attachment.");
                Parts.SetObservationNotes(
                    "Portable PartBuilder draft for a survey instrument mount. Mesh label is a placeholder, not a cooked asset.");
                Parts.SetInterpretationNotes("Draft readiness for authorize-gated Prototype commit only.");
            }
            else
            {
                Parts.SetObservationNotes(
                    Parts.Current().ObservationNotes.empty()
                        ? "In-game PartBuilder draft authorized for Prototype commit. Mesh label is a placeholder, not a cooked asset."
                        : Parts.Current().ObservationNotes);
                Parts.SetInterpretationNotes(
                    Parts.Current().InterpretationNotes.empty()
                        ? "Draft readiness for authorize-gated Prototype commit only."
                        : Parts.Current().InterpretationNotes);
            }
            OUPartRegistry::CommitToken Fresh;
            OUPartRegistry::CommittedPart Committed;
            const std::string CommitReason = bPlayerDraftReady
                ? "in-game PartBuilder prototype commit"
                : "survey instrument mount prototype";
            bPartOk = Parts.RequestCommit(CommitReason, Fresh)
                && Parts.AuthorizeAndCommit(Fresh, Committed, PartLimit);
            if (bPartOk)
            {
                EffectiveOutcome = Outcome + " " + PartLimit;
                if (Builder.bActive)
                {
                    std::string CompleteLimit;
                    OUBuilderAgent::MarkComplete(Builder, CompleteLimit);
                }
            }
            else
            {
                EffectiveOutcome = "PartBuilder registry refused the commit. " + PartLimit;
                if (Builder.bActive)
                {
                    OUBuilderAgent::MarkBlocked(Builder, PartLimit);
                }
            }
        }
        else
        {
            // Keep a player/agent draft so PartBuilder can revise after a failed execute.
            Parts.DenyCommit();
            if (Builder.bActive)
            {
                Builder.CurrentStep = OUBuilderAgent::Step::Proposing;
                Builder.Status = Builder.DisplayName
                    + " world execute failed; draft kept for another propose attempt.";
            }
        }
        bPartCommitExecuted = bPartOk;
        bEffectiveSucceeded = bPartOk;
    }
    else if (Kind == ProposalKind::EstablishModularPart)
    {
        bool bEstablishOk = false;
        std::string EstablishLimit = OUPartRegistry::ClaimLimit();
        if (bSucceeded && !Parts.AllCommitted().empty())
        {
            bEstablishOk = Parts.PromoteCommitted(Parts.AllCommitted().front().Definition.PartId, EstablishLimit);
            if (bEstablishOk)
            {
                EffectiveOutcome = Outcome + " " + EstablishLimit;
            }
            else
            {
                EffectiveOutcome = "Part establish refused. " + EstablishLimit;
            }
        }
        else if (!bSucceeded)
        {
            EffectiveOutcome = Outcome;
        }
        else
        {
            EffectiveOutcome = "Part establish refused: no committed part is available.";
        }
        bPartEstablishExecuted = bEstablishOk;
        bEffectiveSucceeded = bEstablishOk;
    }
    else if (Kind == ProposalKind::RecordReplicationNote)
    {
        bReplicationNoteExecuted = bSucceeded;
        if (bSucceeded)
        {
            for (OUResearch::Hypothesis& Item : HypothesisRecords)
            {
                if (Item.bFiledAuthorized && Item.bFiledExecuted)
                {
                    std::string Limit;
                    const std::string Note =
                        "Session replication note: re-inspected linked observation fingerprint and confirmed the hypothesis statement remains an interpretation, not a measurement rewrite.";
                    if (OUResearch::AddReplicationNote(Item, Note, Limit))
                    {
                        Item.bReplicationDecided = true;
                        Item.bReplicationAuthorized = true;
                    }
                    break;
                }
            }
        }
    }
    else if (Kind == ProposalKind::MountPartOnFacility)
    {
        bool bMountOk = false;
        std::string MountLimit = OUPartRegistry::MountClaimLimit();
        if (bSucceeded && !Parts.AllCommitted().empty() && !FacilityRecords.empty())
        {
            OUPartRegistry::MountRecord Mount;
            const std::string PartId = Parts.AllCommitted().front().Definition.PartId;
            const std::string FacilityId = FacilityRecords.front().Id;
            bMountOk = Parts.MountOnFacility(PartId, FacilityId, "mount", TileX, TileY, Zoom, Mount, MountLimit);
            if (bMountOk)
            {
                EffectiveOutcome = Outcome + " " + MountLimit;
            }
            else
            {
                EffectiveOutcome = "Part mount refused. " + MountLimit;
            }
        }
        else if (!bSucceeded)
        {
            EffectiveOutcome = Outcome;
        }
        else
        {
            EffectiveOutcome = "Part mount refused: established facility and part are required.";
        }
        bPartMountExecuted = bMountOk;
        bEffectiveSucceeded = bMountOk;
    }
    else if (Kind == ProposalKind::RunExperimentRecipe)
    {
        bool bRecipeOk = false;
        std::string RecipeLimit = OUExperiment::ClaimLimit();
        if (bSucceeded)
        {
            const OUExperiment::RecipeDefinition* Recipe = NextAvailableRecipe();
            if (Recipe != nullptr)
            {
                OUExperiment::RecipeRun Run;
                bRecipeOk = OUExperiment::AuthorizeAndRecordRun(
                    *Recipe,
                    BuildExperimentContext(),
                    TileX,
                    TileY,
                    Zoom,
                    ExperimentRunRecords,
                    CapabilityRecords,
                    Run,
                    RecipeLimit);
                if (bRecipeOk)
                {
                    EffectiveOutcome = Outcome + " " + RecipeLimit + " " + OUExperiment::DescribeRun(Run);
                }
                else
                {
                    EffectiveOutcome = "Experiment recipe refused. " + RecipeLimit;
                }
            }
            else
            {
                EffectiveOutcome = "Experiment recipe refused: no available recipe matches the current survey context.";
            }
        }
        else
        {
            EffectiveOutcome = Outcome;
        }
        bExperimentRunExecuted = bRecipeOk;
        bEffectiveSucceeded = bRecipeOk;
    }
    else if (Kind == ProposalKind::ContributeScanDetail)
    {
        bool bDetailOk = false;
        std::string DetailLimit = OUScanLayers::ClaimLimit();
        if (bSucceeded)
        {
            std::string BaseLimit;
            OUScanLayers::EnsureBaseLayer(
                ScanLayerRecords,
                TileX,
                TileY,
                Zoom,
                16,
                4,
                "survey.base",
                BaseLimit);
            const OUScanLayers::LayerRecord* Base = OUScanLayers::FindBase(ScanLayerRecords, TileX, TileY, Zoom);
            const int BaseRes = Base != nullptr ? Base->Resolution : 16;
            OUScanLayers::LayerRecord Detail;
            bDetailOk = OUScanLayers::ContributeDetail(
                ScanLayerRecords,
                TileX,
                TileY,
                Zoom,
                BaseRes * 2,
                16,
                "survey.detail_scan",
                Detail,
                DetailLimit);
            if (bDetailOk)
            {
                EffectiveOutcome = Outcome + " " + DetailLimit + " " + OUScanLayers::DescribeLayer(Detail);
            }
            else
            {
                EffectiveOutcome = "Scan detail contribution refused. " + DetailLimit;
            }
        }
        else
        {
            EffectiveOutcome = Outcome;
        }
        bScanDetailExecuted = bDetailOk;
        bEffectiveSucceeded = bDetailOk;
    }
    else if (Kind == ProposalKind::MergeCommunityPack)
    {
        bool bMergeOk = false;
        std::string MergeLimit = OUCommunityPack::ClaimLimit();
        if (bSucceeded && bHasStagedPack)
        {
            OUCommunityPack::MergeResult Merge;
            bMergeOk = OUCommunityPack::MergePack(StagedPack, ScanLayerRecords, Merge, MergeLimit);
            if (bMergeOk)
            {
                ++CommunityPackMergeCount;
                EffectiveOutcome = Outcome + " " + MergeLimit
                    + " bases_added=" + std::to_string(Merge.BasesAdded)
                    + " details_added=" + std::to_string(Merge.DetailsAdded)
                    + " skipped=" + std::to_string(Merge.Skipped);
                ClearStagedCommunityPack();
            }
            else
            {
                EffectiveOutcome = "Community pack merge refused. " + MergeLimit;
            }
        }
        else if (!bSucceeded)
        {
            EffectiveOutcome = Outcome;
        }
        else
        {
            EffectiveOutcome = "Community pack merge refused: no staged pack is available.";
        }
        bCommunityPackMergeExecuted = bMergeOk;
        bEffectiveSucceeded = bMergeOk;
    }
    else if (Kind == ProposalKind::ExportMesh)
    {
        bExportWriteSucceeded = bSucceeded;
    }
    else if (Kind == ProposalKind::FileFieldReport && bSucceeded)
    {
        bReportFiled = true;
    }

    const std::string Detail = std::string(bEffectiveSucceeded ? "succeeded: " : "failed: ") + EffectiveOutcome;
    Audit("survey", "execute", ToString(Kind), Detail, true, true, "");
    std::vector<Line> Lines = Feedback(
        LineKind::Acknowledgement,
        std::string(bEffectiveSucceeded ? "Executed. " : "Execution failed. ") + Detail + " This records the outcome. It is not a validated scientific result.");
    ConsiderProposal(Lines);
    return Lines;
}

std::vector<Line> SurveySession::RefuseUnauthenticated(ProposalKind Kind)
{
    Audit("Iona", "refuse", ToString(Kind), "No authorization is on record for this action.", true, false, "");
    return Feedback(LineKind::Limit, "Refused. No authorization is on record for this action.");
}

std::vector<Line> SurveySession::NoteSystem(const std::string& Text)
{
    Audit("survey", "note", "system", Text, false, false, "");
    std::vector<Line> Lines;
    Lines.push_back(Speak(LineKind::System, Text));
    return Lines;
}

std::vector<Line> SurveySession::NoteTwinSimContact(const std::string& Detail, const std::string& FingerprintHex)
{
    Audit("Iona", "twin_sim", "contact", Detail, false, false, FingerprintHex);
    std::vector<Line> Lines;
    Lines.push_back(Speak(
        LineKind::Observation,
        "Twin contact recorded against sim-core step fingerprint "
            + (FingerprintHex.empty() ? std::string("(none)") : FingerprintHex)
            + ". Simulation observation — not a physical experiment."));
    if (!Detail.empty())
    {
        Lines.push_back(Speak(LineKind::Uncertainty, Detail));
    }
    return Lines;
}

DemoResult RunScriptedDemo()
{
    DemoResult Result;
    StepClock Clock;
    SurveySession Session(&Clock, "scripted-demo");
    std::ostringstream Transcript;
    auto Append = [&Transcript](const std::vector<Line>& Lines) {
        Transcript << TranscriptOf(Lines);
    };
    auto Fail = [&Result, &Transcript](const std::string& Reason) {
        Result.bPassed = false;
        Result.Failure = Reason;
        Result.Transcript = Transcript.str();
        return Result;
    };

    Append(Session.Start());
    if (Transcript.str().find("not an authority") == std::string::npos || Transcript.str().find("Iona") == std::string::npos)
    {
        return Fail("intro did not identify Iona or the authority limit");
    }

    const std::vector<Observation> Tiles = BuildScriptedSurveyTiles();
    bool bSawAnomaly = false;
    bool bSawMissing = false;
    bool bSawHarness = false;
    for (const Observation& Obs : Tiles)
    {
        const std::vector<Line> Spoken = Session.Observe(Obs);
        Append(Spoken);
        if (Obs.SampleCount <= 0)
        {
            bSawMissing = true;
            if (Transcript.str().find("No height samples") == std::string::npos)
            {
                return Fail("missing samples were not stated");
            }
        }
        if (Obs.bHarnessArtifact)
        {
            bSawHarness = true;
            const std::string Marker = "Unresolved anomaly candidate";
            for (const Line& LineItem : Spoken)
            {
                if (LineItem.Kind == LineKind::Interpretation && LineItem.Text.find(Marker) != std::string::npos)
                {
                    return Fail("harness artifact was called an unresolved anomaly candidate");
                }
            }
        }
        if (!Obs.bHarnessArtifact && Obs.SourceDisagreement >= SurveySession::DisagreementAnomaly)
        {
            bSawAnomaly = true;
            bool bFound = false;
            for (const Line& LineItem : Spoken)
            {
                if (LineItem.Text.find("not a discovery") != std::string::npos)
                {
                    bFound = true;
                }
            }
            if (!bFound)
            {
                return Fail("anomaly observation did not say it is not a discovery");
            }
        }

        int Guard = 0;
        while (Session.Pending() != nullptr && Guard++ < 56)
        {
            const ProposalKind Kind = Session.Pending()->Kind;
            if (Kind == ProposalKind::FileFieldReport)
            {
                break;
            }
            if (Kind == ProposalKind::RebuildVolume)
            {
                Append(Session.Deny());
                continue;
            }
            const DecisionResult Decision = Session.Authorize();
            Append(Decision.Lines);
            if (!Decision.Token.bValid)
            {
                return Fail("expected a token for " + std::string(ToString(Kind)));
            }
            const std::vector<Line> Unauth = Session.RefuseUnauthenticated(Kind);
            Append(Unauth);
            if (Unauth.empty() || Unauth[0].Text.find("Refused. No authorization is on record") == std::string::npos)
            {
                return Fail("open token did not block a second unauthenticated path");
            }
            Append(Session.NoteExecuted(Decision.Token, std::string("demo executed ") + ToString(Kind), true));
        }
    }

    if (!bSawAnomaly || !bSawMissing || !bSawHarness)
    {
        return Fail("scripted tiles did not cover anomaly, missing data, and harness artifact");
    }

    Append(Session.Challenge("the range could be a sampling artifact"));
    if (Transcript.str().find("original interpretation remains on record") == std::string::npos)
    {
        return Fail("challenge did not keep the original interpretation");
    }

    Append(Session.Dismiss());
    const std::vector<Line> Silent = Session.Observe(Tiles[0]);
    if (!Silent.empty())
    {
        return Fail("dismissed assistant still spoke");
    }
    Append(Session.Recall());
    if (Transcript.str().find("You recalled me") == std::string::npos)
    {
        return Fail("recall did not acknowledge the investigator");
    }

    int Guard = 0;
    while (!Session.GetProgress().bReportFiled && Guard++ < 64)
    {
        if (Session.Pending() == nullptr)
        {
            Append(Session.RequestReport());
        }
        if (Session.Pending() == nullptr)
        {
            return Fail("report was not offered: " + Session.ProgressText());
        }
        if (Session.Pending()->Kind == ProposalKind::RebuildVolume)
        {
            Append(Session.Deny());
            continue;
        }
        const DecisionResult Decision = Session.Authorize();
        Append(Decision.Lines);
        if (Decision.Token.Kind == ProposalKind::FileFieldReport)
        {
            if (Decision.Token.Payload.find("OBSERVATIONS") == std::string::npos ||
                Decision.Token.Payload.find("INTERPRETATIONS") == std::string::npos ||
                Decision.Token.Payload.find("RESEARCH HYPOTHESES") == std::string::npos ||
                Decision.Token.Payload.find("MODULAR PARTS") == std::string::npos ||
                Decision.Token.Payload.find("PART MOUNTS") == std::string::npos ||
                Decision.Token.Payload.find("EXPERIMENT RECIPES") == std::string::npos ||
                Decision.Token.Payload.find("SCAN LAYERS") == std::string::npos ||
                Decision.Token.Payload.find("not an independently replicated result") == std::string::npos ||
                Decision.Token.Payload.find("sampling artifact") == std::string::npos)
            {
                return Fail("field report did not separate observations, interpretations, research, parts, mounts, experiments, scan layers, and the challenge");
            }
        }
        Append(Session.NoteExecuted(Decision.Token, "demo write finished", true));
    }

    if (!Session.GetProgress().bReportFiled)
    {
        return Fail("scripted demo did not file the report");
    }
    const std::vector<Line> Refused = Session.RefuseUnauthenticated(ProposalKind::ExportMesh);
    Append(Refused);
    bool bSawRefuse = false;
    int PreviousSequence = 0;
    for (const AuditRecord& Record : Session.Audit())
    {
        if (Record.Action == "refuse" && Record.bConsequential && !Record.bAuthorized)
        {
            bSawRefuse = true;
        }
        if (Record.Sequence <= PreviousSequence)
        {
            return Fail("audit sequence was not increasing");
        }
        PreviousSequence = Record.Sequence;
    }
    if (!bSawRefuse)
    {
        return Fail("audit is missing an unauthorized refusal");
    }

    const std::string Banned[] = {"confirmed anomaly", "certainly true", "proof of"};
    const std::string Full = Transcript.str();
    for (const std::string& Phrase : Banned)
    {
        if (Full.find(Phrase) != std::string::npos)
        {
            return Fail("transcript used a banned claim: " + Phrase);
        }
    }

    Result.bPassed = true;
    Result.Transcript = Full;
    return Result;
}

} // namespace OULogic
