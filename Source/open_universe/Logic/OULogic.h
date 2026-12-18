#pragma once

// Portable survey rules for Iona, the local field assistant.
// Observations stay separate from interpretations. Consequential actions require authorization.
// This header is Unreal-free so the same rules can be tested without the engine.

#include "OUBuilderAgent.h"
#include "OUCommunityPack.h"
#include "OUExperiment.h"
#include "OULifecycle.h"
#include "OUPartBuilder.h"
#include "OUPartRegistry.h"
#include "OUResearch.h"
#include "OUScanLayers.h"
#include "OUSessionPersist.h"

#include <cstdint>
#include <string>
#include <vector>

namespace OULogic
{

enum class LineKind
{
    Observation,
    Interpretation,
    Uncertainty,
    Proposal,
    Limit,
    Acknowledgement,
    System
};

enum class ProposalKind
{
    None,
    LoadRegion,
    PreserveAnomaly,
    DeployPhysicsProbe,
    EstablishFieldFacility,
    FileResearchHypothesis,
    CommitModularPart,
    EstablishModularPart,
    RecordReplicationNote,
    MountPartOnFacility,
    RunExperimentRecipe,
    ContributeScanDetail,
    MergeCommunityPack,
    ExportMesh,
    RebuildVolume,
    FileFieldReport
};

const char* ToString(LineKind Kind);
const char* ToString(ProposalKind Kind);
const char* AssistantName();
const char* AuthorizationPhrase();
bool IsConsequential(ProposalKind Kind);

struct Line
{
    LineKind Kind = LineKind::System;
    std::string Text;
};

struct Observation
{
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    std::string Crs = "EPSG:3857";
    std::vector<std::string> SourceLabels;
    int SampleCount = 0;
    float MinHeight = 0.f;
    float MaxHeight = 0.f;
    float MeanHeight = 0.f;
    float StdDev = 0.f;
    // Negative means the comparison was not computed. Zero is real agreement.
    float SourceDisagreement = -1.f;
    bool bValidatedSensor = false;
    bool bHarnessArtifact = false;
    double LoadSeconds = 0.0;
    std::string MeasurementNotes;
    // Sampling fidelity metadata (OUSampling). Empty / negative means not evaluated.
    std::string PlatformLabel;
    std::string WeatherLabel;
    float EstimatedUncertaintyMeters = -1.f;
    float SamplingConfidenceScale = 1.f;
    int PassCount = 0;
    float FootprintMeters = 0.f;
};

struct HeightStats
{
    int Count = 0;
    int NonFinite = 0;
    float MinHeight = 0.f;
    float MaxHeight = 0.f;
    float MeanHeight = 0.f;
    float StdDev = 0.f;
    bool bValid = false;
};

struct Interpretation
{
    std::string TerrainClass;
    float Confidence = 0.f;
    bool bAnomalyCandidate = false;
    std::string Text;
    std::string Uncertainty;
};

struct Proposal
{
    int Id = 0;
    ProposalKind Kind = ProposalKind::None;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    std::string Summary;
    std::string Consequence;
};

struct ActionToken
{
    bool bValid = false;
    int Nonce = 0;
    int ProposalId = 0;
    ProposalKind Kind = ProposalKind::None;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    std::string Payload;
};

struct Dissent
{
    std::string Reason;
    float ConfidenceBefore = 0.f;
    float ConfidenceAfter = 0.f;
    std::string OriginalInterpretation;
};

struct TileRecord
{
    Observation ObservationData;
    Interpretation InterpretationData;
    std::vector<Dissent> Dissents;
    bool bLoadDecided = false;
    bool bLoadAuthorized = false;
    bool bLoadExecuted = false;
    bool bPreserveDecided = false;
    bool bPreserveAuthorized = false;
    bool bPreserveExecuted = false;
    float DisplayConfidence = 0.f;
};

struct AuditRecord
{
    int Sequence = 0;
    std::string TimeUtc;
    std::string SessionId;
    std::string Actor;
    std::string Action;
    std::string Subject;
    std::string Detail;
    bool bConsequential = false;
    bool bAuthorized = false;
    std::string Fingerprint;
    std::string ToJson() const;
};

struct Progress
{
    int TilesObserved = 0;
    int TilesMeasured = 0;
    int AnomalyCandidates = 0;
    int AnomaliesPreserved = 0;
    int AnomaliesDenied = 0;
    int UndecidedAnomalies = 0;
    int Challenges = 0;
    int LoadsAuthorized = 0;
    int LoadsDenied = 0;
    bool bExportDecided = false;
    bool bExportAuthorized = false;
    bool bExportWriteSucceeded = false;
    bool bRebuildDecided = false;
    bool bRebuildAuthorized = false;
    bool bPhysicsProbeDecided = false;
    bool bPhysicsProbeAuthorized = false;
    bool bPhysicsProbeDeployed = false;
    bool bFacilityEstablishDecided = false;
    bool bFacilityEstablishAuthorized = false;
    bool bFacilityEstablishExecuted = false;
    int FacilitiesPrototype = 0;
    int FacilitiesEstablished = 0;
    bool bResearchHypothesisDecided = false;
    bool bResearchHypothesisAuthorized = false;
    bool bResearchHypothesisExecuted = false;
    int HypothesesOpen = 0;
    int HypothesesChallenged = 0;
    int HypothesesReplicationNoted = 0;
    bool bPartCommitDecided = false;
    bool bPartCommitAuthorized = false;
    bool bPartCommitExecuted = false;
    bool bPartEstablishDecided = false;
    bool bPartEstablishAuthorized = false;
    bool bPartEstablishExecuted = false;
    int PartsPrototype = 0;
    int PartsEstablished = 0;
    int PartsCommitted = 0;
    int PartsMounted = 0;
    bool bReplicationNoteDecided = false;
    bool bReplicationNoteAuthorized = false;
    bool bReplicationNoteExecuted = false;
    bool bPartMountDecided = false;
    bool bPartMountAuthorized = false;
    bool bPartMountExecuted = false;
    bool bExperimentRunDecided = false;
    bool bExperimentRunAuthorized = false;
    bool bExperimentRunExecuted = false;
    int ExperimentRuns = 0;
    int MethodCapabilities = 0;
    bool bScanDetailDecided = false;
    bool bScanDetailAuthorized = false;
    bool bScanDetailExecuted = false;
    int ScanBaseTiles = 0;
    int ScanDetailTiles = 0;
    int ScanTilesWithBoth = 0;
    bool bCommunityPackMergeDecided = false;
    bool bCommunityPackMergeAuthorized = false;
    bool bCommunityPackMergeExecuted = false;
    int CommunityPackMerges = 0;
    bool bCommunityPackStaged = false;
    bool bCatalogPersisted = false;
    bool bReportFiled = false;
    bool bAvatarPresent = true;
    int TargetMeasuredTiles = 6;
    int ExportThreshold = 4;
    bool bAnomalyGoalMet = false;
    bool bSurveyCountMet = false;
    bool bResearchGoalMet = false;
    bool bPartGoalMet = false;
    bool bExperimentGoalMet = false;
    bool bScanDetailGoalMet = false;
    bool bReadyForReport = false;
};

struct DecisionResult
{
    ActionToken Token;
    std::vector<Line> Lines;
};

struct DemoResult
{
    bool bPassed = false;
    std::string Failure;
    std::string Transcript;
};

class IClock
{
public:
    virtual ~IClock() = default;
    virtual std::string Now() = 0;
};

HeightStats ComputeHeightStats(const std::vector<float>& Values);
float NormalizedMeanAbsoluteDifference(const std::vector<float>& Left, const std::vector<float>& Right);
Interpretation Interpret(const Observation& Obs);
std::string DescribeObservation(const Observation& Obs);
std::string FingerprintOf(const std::string& Text);
std::string CanonicalObservation(const Observation& Obs);
std::vector<Observation> BuildScriptedSurveyTiles();

class SurveySession
{
public:
    static constexpr int TargetMeasuredTiles = 6;
    static constexpr int ExportThreshold = 4;
    static constexpr float ConfidenceCapUnvalidated = 0.74f;
    static constexpr float DisagreementAnomaly = 0.45f;
    static constexpr float StdDevAnomaly = 8.f;
    static constexpr float RangeAnomaly = 20.f;

    explicit SurveySession(IClock* InClock = nullptr, std::string InSessionId = "survey");

    SurveySession(const SurveySession&) = delete;
    SurveySession& operator=(const SurveySession&) = delete;
    SurveySession(SurveySession&&) = default;
    SurveySession& operator=(SurveySession&&) = default;

    std::vector<Line> Start();
    std::vector<Line> Observe(const Observation& Obs);
    std::vector<Line> Ask();
    std::vector<Line> RequestReport();
    // In-game PartBuilder: assemble a draft, then queue authorize-gated CommitModularPart.
    std::vector<Line> BeginPartDraft(int TileX, int TileY, int Zoom = 0);
    std::vector<Line> CyclePartDraftMesh();
    std::vector<Line> AddPartDraftSocket();
    std::vector<Line> ClearPartDraft();
    std::vector<Line> ProposePartCommit();
    // AI builder character: dispatch to a tile, assemble a draft, queue authorize-gated commit.
    std::vector<Line> DispatchBuilderAgent(const std::string& AgentId, int TileX, int TileY, int Zoom = 0);
    std::vector<Line> NotifyBuilderAgentTraveling();
    std::vector<Line> NotifyBuilderAgentArrived();
    std::vector<Line> AdvanceBuilderAgent();
    DecisionResult Authorize();
    std::vector<Line> Deny();
    std::vector<Line> Challenge(const std::string& Reason);
    std::vector<Line> Dismiss();
    std::vector<Line> Recall();
    std::vector<Line> NoteExecuted(const ActionToken& Token, const std::string& Outcome, bool bSucceeded);
    std::vector<Line> RefuseUnauthenticated(ProposalKind Kind);
    std::vector<Line> NoteSystem(const std::string& Text);
    // Record a sim-tagged twin contact / settle label (non-consequential observation note).
    std::vector<Line> NoteTwinSimContact(const std::string& Detail, const std::string& FingerprintHex);

    // Build / restore a portable catalog of facilities, research, parts, and mounts.
    OUSessionPersist::Catalog ExportCatalog(const std::string& SavedAtUtc) const;
    std::string ExportCatalogJson(const std::string& SavedAtUtc) const;
    bool ImportCatalog(const OUSessionPersist::Catalog& Catalog, std::string& OutError);
    bool ImportCatalogJson(const std::string& Json, std::string& OutError);
    void MarkCatalogPersisted(bool bSucceeded);

    const Proposal* Pending() const;
    bool HasOpenToken() const;
    Progress GetProgress() const;
    std::string ProgressText() const;
    std::string BuildReport() const;
    const std::vector<AuditRecord>& Audit() const;
    std::vector<std::string> AuditJsonLines() const;
    bool IsPresent() const;
    const TileRecord* FindTile(int X, int Y, int Zoom = 0) const;
    const std::string& GetSessionId() const;
    int MissedWhileDismissed() const;
    const std::vector<OULifecycle::LifecycleRecord>& Facilities() const;
    const std::vector<OUResearch::Hypothesis>& Hypotheses() const;
    const std::vector<OUPartRegistry::CommittedPart>& CommittedParts() const;
    const std::vector<OUPartRegistry::MountRecord>& MountedParts() const;
    const std::vector<OUExperiment::RecipeDefinition>& ExperimentRecipes() const;
    const std::vector<OUExperiment::RecipeRun>& ExperimentRuns() const;
    const std::vector<std::string>& MethodCapabilities() const;
    const std::vector<OUScanLayers::LayerRecord>& ScanLayers() const;
    std::string ExperimentCatalogText() const;
    std::string ScanLayerCatalogText() const;
    // Compact research/parts/experiment journal for HUD and console (record, not a score).
    std::string FieldJournalText() const;
    // In-game PartBuilder panel text (draft assembly UX, not a score).
    std::string PartBuilderPanelText() const;
    // AI builder agent panel text (local rules FSM status, not a score).
    std::string BuilderAgentStatusText() const;
    const OUPartRegistry::PartDraft& CurrentPartDraft() const;
    OUPartRegistry::ValidationReport ValidatePartDraft() const;
    bool HasActivePartDraft() const;
    int PartBuilderMeshPresetIndex() const;
    int PartBuilderNextSocketPresetIndex() const;
    bool HasBuilderAgent() const;
    const OUBuilderAgent::Agent& CurrentBuilderAgent() const;
    // Convenience accessors used by GameMode movement / HUD.
    bool IsBuilderAgentTraveling() const;
    bool IsBuilderAgentWaitingAuth() const;

    // Export a shareable community pack of local detail overlays (+ base context).
    OUCommunityPack::Pack ExportCommunityPack(
        const std::string& PackId,
        const std::string& Title,
        const std::string& AuthorLabel,
        const std::string& CreatedAtUtc,
        const std::string& Notes = "") const;
    std::string ExportCommunityPackJson(
        const std::string& PackId,
        const std::string& Title,
        const std::string& AuthorLabel,
        const std::string& CreatedAtUtc,
        const std::string& Notes = "") const;
    // Stage a parsed pack for authorize-gated merge. Does not mutate layers until execute.
    bool StageCommunityPack(const OUCommunityPack::Pack& Pack, std::string& OutError);
    bool StageCommunityPackJson(const std::string& Json, std::string& OutError);
    bool HasStagedCommunityPack() const;
    const OUCommunityPack::Pack* StagedCommunityPack() const;
    void ClearStagedCommunityPack();

private:
    IClock* Clock = nullptr;
    std::string SessionId;
    std::vector<TileRecord> Tiles;
    std::vector<AuditRecord> Records;
    std::vector<OULifecycle::LifecycleRecord> FacilityRecords;
    std::vector<OUResearch::Hypothesis> HypothesisRecords;
    OUPartRegistry::Registry Parts;
    int PartMeshPresetIndex = 0;
    int PartNextSocketPresetIndex = 0;
    OUBuilderAgent::Agent Builder;
    std::vector<OUExperiment::RecipeDefinition> Recipes;
    std::vector<OUExperiment::RecipeRun> ExperimentRunRecords;
    std::vector<std::string> CapabilityRecords;
    std::vector<OUScanLayers::LayerRecord> ScanLayerRecords;
    OUCommunityPack::Pack StagedPack;
    bool bHasStagedPack = false;
    Proposal PendingProposal;
    ActionToken OpenToken;
    bool bPresent = true;
    bool bStarted = false;
    bool bExportDecided = false;
    bool bExportAuthorized = false;
    bool bExportWriteSucceeded = false;
    bool bRebuildDecided = false;
    bool bRebuildAuthorized = false;
    bool bPhysicsProbeDecided = false;
    bool bPhysicsProbeAuthorized = false;
    bool bPhysicsProbeDeployed = false;
    bool bFacilityEstablishDecided = false;
    bool bFacilityEstablishAuthorized = false;
    bool bFacilityEstablishExecuted = false;
    bool bResearchHypothesisDecided = false;
    bool bResearchHypothesisAuthorized = false;
    bool bResearchHypothesisExecuted = false;
    bool bPartCommitDecided = false;
    bool bPartCommitAuthorized = false;
    bool bPartCommitExecuted = false;
    bool bPartEstablishDecided = false;
    bool bPartEstablishAuthorized = false;
    bool bPartEstablishExecuted = false;
    bool bReplicationNoteDecided = false;
    bool bReplicationNoteAuthorized = false;
    bool bReplicationNoteExecuted = false;
    bool bPartMountDecided = false;
    bool bPartMountAuthorized = false;
    bool bPartMountExecuted = false;
    bool bExperimentRunDecided = false;
    bool bExperimentRunAuthorized = false;
    bool bExperimentRunExecuted = false;
    bool bScanDetailDecided = false;
    bool bScanDetailAuthorized = false;
    bool bScanDetailExecuted = false;
    bool bCommunityPackMergeDecided = false;
    bool bCommunityPackMergeAuthorized = false;
    bool bCommunityPackMergeExecuted = false;
    int CommunityPackMergeCount = 0;
    bool bCatalogPersisted = false;
    bool bReportFiled = false;
    int NextProposalId = 1;
    int NextNonce = 1;
    int NextSequence = 1;
    int LastX = 0;
    int LastY = 0;
    int LastZoom = 0;
    bool bHasLastTile = false;
    int MissedObservations = 0;

    std::string Now() const;
    TileRecord* FindMutable(int X, int Y, int Zoom);
    const TileRecord* FindLast() const;
    TileRecord* FindLastMutable();
    void Audit(const std::string& Actor, const std::string& Action, const std::string& Subject, const std::string& Detail, bool bConsequential, bool bAuthorized, const std::string& Fingerprint);
    Line Speak(LineKind Kind, const std::string& Text) const;
    std::vector<Line> Feedback(LineKind Kind, const std::string& Text) const;
    void ConsiderProposal(std::vector<Line>& Lines);
    Proposal MakeProposal(ProposalKind Kind, const TileRecord* Tile) const;
    Proposal NextProposal() const;
    void MarkAuthorized(const Proposal& Item);
    void MarkDenied(const Proposal& Item);
    std::string MissingGoalsText() const;
    OUExperiment::SurveyContext BuildExperimentContext() const;
    const OUExperiment::RecipeDefinition* NextAvailableRecipe() const;
};

DemoResult RunScriptedDemo();

} // namespace OULogic
