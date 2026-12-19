#include "Logic/OULogic.h"
#include "Logic/OUExperiment.h"
#include "Logic/OUFlight.h"
#include "Logic/OUHealth.h"
#include "Logic/OUSampling.h"
#include "Logic/OUSimCore.h"
#include "Logic/OUTwinSim.h"
#include "Logic/OUInterest.h"
#include "Logic/OUSimBatch.h"
#include "Logic/OUFieldModel.h"
#include "Logic/OUSimPerf.h"
#include "Logic/OUPhysics.h"
#include "Logic/OUInteract.h"
#include "Logic/OUBuilderAgent.h"
#include "Logic/OUPartBuilder.h"
#include "Logic/OULifecycle.h"
#include "Logic/OUPartRegistry.h"
#include "Logic/OUResearch.h"
#include "Logic/OUScanLayers.h"
#include "Logic/OUCommunityPack.h"
#include "Logic/OUSessionPersist.h"
#include "Logic/OUWorldTwin.h"
#include "Logic/OULocalIngest.h"
#include "Logic/OUCadMesh.h"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{

int Failures = 0;

void Expect(bool bCondition, const std::string& Message)
{
    if (!bCondition)
    {
        std::cerr << "FAIL: " << Message << "\n";
        ++Failures;
    }
}

class FixedClock final : public OULogic::IClock
{
public:
    std::string Now() override
    {
        return "2026-01-01T00:00:00Z";
    }
};

OULogic::Observation Measured(int X, int Y, float MinHeight, float MaxHeight, float Mean, float StdDev, float Disagreement)
{
    OULogic::Observation Obs;
    Obs.TileX = X;
    Obs.TileY = Y;
    Obs.SampleCount = 4;
    Obs.MinHeight = MinHeight;
    Obs.MaxHeight = MaxHeight;
    Obs.MeanHeight = Mean;
    Obs.StdDev = StdDev;
    Obs.SourceDisagreement = Disagreement;
    Obs.SourceLabels.push_back("Elevation fixture");
    Obs.MeasurementNotes = "unit fixture";
    return Obs;
}

void TestStats()
{
    const OULogic::HeightStats Stats = OULogic::ComputeHeightStats({1.f, 3.f});
    Expect(Stats.bValid && Stats.Count == 2, "stats count");
    Expect(std::fabs(Stats.MeanHeight - 2.f) < 0.001f, "stats mean");
    Expect(std::fabs(Stats.StdDev - 1.f) < 0.001f, "population stddev");

    const OULogic::HeightStats Empty = OULogic::ComputeHeightStats({});
    Expect(!Empty.bValid && Empty.Count == 0, "empty stats are not a fake zero measurement");

    const OULogic::HeightStats NonFinite = OULogic::ComputeHeightStats({1.f, std::nanf("")});
    Expect(NonFinite.Count == 1 && NonFinite.NonFinite == 1, "non-finite samples are excluded");

    Expect(OULogic::NormalizedMeanAbsoluteDifference({0.f, 1.f, 0.f, 1.f}, {0.f, 1.f, 0.f, 1.f}) == 0.f, "identical series agree");
    const float Opposite = OULogic::NormalizedMeanAbsoluteDifference({0.f, 1.f, 0.f, 1.f}, {1.f, 0.f, 1.f, 0.f});
    Expect(std::fabs(Opposite - 1.f) < 0.001f, "opposite series fully disagree");
    Expect(OULogic::NormalizedMeanAbsoluteDifference({1.f}, {1.f, 2.f}) < 0.f, "mismatched series are not computed");
}

void TestSeparationAndCaps()
{
    OULogic::Observation Missing;
    Missing.TileX = 3;
    Missing.TileY = 1;
    Missing.MeasurementNotes = "source returned no samples";
    const OULogic::Interpretation MissingRead = OULogic::Interpret(Missing);
    Expect(!MissingRead.bAnomalyCandidate, "missing data is not an anomaly");
    Expect(MissingRead.Text.find("No interpretation") != std::string::npos, "missing data has no interpretation");
    Expect(OULogic::DescribeObservation(Missing).find("No height samples") != std::string::npos, "missing data does not invent heights");
    Expect(OULogic::DescribeObservation(Missing).find("height samples. Min") == std::string::npos, "missing data does not print a range");

    OULogic::Observation Plain = Measured(0, 0, 10.f, 11.f, 10.4f, 0.2f, 0.05f);
    const OULogic::Interpretation PlainRead = OULogic::Interpret(Plain);
    Expect(!PlainRead.bAnomalyCandidate, "plain tile is not an anomaly");
    Expect(PlainRead.Confidence <= OULogic::SurveySession::ConfidenceCapUnvalidated, "unvalidated confidence is capped");
    Expect(PlainRead.Text.find("not a measurement") != std::string::npos, "interpretation is labeled");
    Expect(PlainRead.Uncertainty.find("not a validated result") != std::string::npos, "uncertainty is visible");

    OULogic::Observation Anomaly = Measured(1, 1, 4.f, 40.f, 16.f, 11.f, 0.62f);
    const OULogic::Interpretation AnomalyRead = OULogic::Interpret(Anomaly);
    Expect(AnomalyRead.bAnomalyCandidate, "disagreement is an anomaly candidate");
    Expect(AnomalyRead.Text.find("not a discovery") != std::string::npos, "anomaly is not called a discovery");
    Expect(AnomalyRead.Text.find("Unresolved anomaly candidate") != std::string::npos, "anomaly stays unresolved");

    OULogic::Observation Harness = Measured(2, 2, 12.f, 48.f, 20.f, 9.f, 0.2f);
    Harness.bHarnessArtifact = true;
    const OULogic::Interpretation HarnessRead = OULogic::Interpret(Harness);
    Expect(!HarnessRead.bAnomalyCandidate, "labeled harness spike is not an unresolved anomaly");
    Expect(HarnessRead.Text.find("Unresolved anomaly candidate") == std::string::npos, "harness text does not use the anomaly claim");
    Expect(HarnessRead.Text.find("not a discovery") != std::string::npos, "harness spike is not a discovery");
}

void TestAuthorizationGates()
{
    FixedClock Clock;
    OULogic::SurveySession Session(&Clock, "unit");
    Expect(Session.Authorize().Token.bValid == false, "authorize with nothing pending does not invent a token");
    Expect(Session.Challenge("too early")[0].Text.find("no interpretation") != std::string::npos, "challenge before observation is refused");

    const std::vector<OULogic::Line> Spoken = Session.Observe(Measured(0, 0, 10.f, 11.f, 10.4f, 0.2f, 0.04f));
    bool bSawObservation = false;
    bool bSawInterpretation = false;
    bool bSawProposal = false;
    for (const OULogic::Line& Line : Spoken)
    {
        bSawObservation = bSawObservation || Line.Kind == OULogic::LineKind::Observation;
        bSawInterpretation = bSawInterpretation || Line.Kind == OULogic::LineKind::Interpretation;
        bSawProposal = bSawProposal || (Line.Kind == OULogic::LineKind::Proposal && Line.Text.find(OULogic::AuthorizationPhrase()) != std::string::npos);
    }
    Expect(bSawObservation && bSawInterpretation && bSawProposal, "first tile separates observation, interpretation, and proposal");
    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::DeployPhysicsProbe, "first proposal deploys the physics probe onto the world twin");

    OULogic::ActionToken Bogus;
    Bogus.bValid = true;
    Bogus.Nonce = 99;
    Bogus.Kind = OULogic::ProposalKind::ExportMesh;
    Expect(Session.NoteExecuted(Bogus, "nope", true)[0].Text.find("does not match") != std::string::npos, "mismatched token is refused");

    const OULogic::DecisionResult ProbeDecision = Session.Authorize();
    Expect(ProbeDecision.Token.bValid && ProbeDecision.Token.Kind == OULogic::ProposalKind::DeployPhysicsProbe, "authorize returns the physics probe token");
    Expect(Session.HasOpenToken(), "token stays open until execution");
    Expect(!Session.Authorize().Token.bValid, "second authorize does not stack tokens");
    Expect(Session.Deny()[0].Text.find("already open") != std::string::npos, "deny cannot cancel an open authorization");
    Expect(Session.GetProgress().bPhysicsProbeAuthorized, "physics probe authorization is recorded before execution");
    Expect(!Session.GetProgress().bPhysicsProbeDeployed, "authorization alone does not deploy the probe");

    Session.NoteExecuted(ProbeDecision.Token, "chaos probe spawned on surveyed collision mesh", true);
    Expect(!Session.HasOpenToken(), "execution consumes the token");
    Expect(Session.GetProgress().bPhysicsProbeDeployed, "execution marks the probe deploy");
    Expect(Session.NoteExecuted(ProbeDecision.Token, "again", true)[0].Text.find("does not match") != std::string::npos, "token is single use");
    Expect(!Session.ScanLayers().empty(), "observing a measured tile records a base scan layer");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::ContributeScanDetail, "after the probe, the next proposal contributes scan detail");
    const OULogic::DecisionResult ScanDetailDecision = Session.Authorize();
    Expect(ScanDetailDecision.Token.bValid && ScanDetailDecision.Token.Kind == OULogic::ProposalKind::ContributeScanDetail, "authorize returns the scan detail token");
    Session.NoteExecuted(ScanDetailDecision.Token, "scan detail marker placed", true);
    Expect(Session.GetProgress().bScanDetailExecuted, "execution marks scan detail");
    Expect(Session.GetProgress().ScanDetailTiles == 1, "progress counts detail overlays");
    Expect(Session.GetProgress().bScanDetailGoalMet, "scan detail goal is met after decision");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::EstablishFieldFacility, "after scan detail, the next proposal establishes a field facility");
    const OULogic::DecisionResult FacilityDecision = Session.Authorize();
    Expect(FacilityDecision.Token.bValid && FacilityDecision.Token.Kind == OULogic::ProposalKind::EstablishFieldFacility, "authorize returns the facility token");
    Expect(Session.GetProgress().bFacilityEstablishAuthorized, "facility authorization is recorded before execution");
    Expect(Session.Facilities().size() == 1 && Session.Facilities()[0].Status == OULifecycle::EstablishmentStatus::Prototype, "authorize creates a Prototype facility record");
    Expect(!Session.GetProgress().bFacilityEstablishExecuted, "authorization alone does not establish");

    Session.NoteExecuted(FacilityDecision.Token, "facility marker placed", true);
    Expect(Session.GetProgress().bFacilityEstablishExecuted, "execution marks facility establish");
    Expect(Session.Facilities().size() == 1 && Session.Facilities()[0].Status == OULifecycle::EstablishmentStatus::Established, "execution promotes Prototype to Established");
    Expect(Session.GetProgress().FacilitiesEstablished == 1, "progress counts established facilities");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::FileResearchHypothesis, "after facility establish, the next proposal files a research hypothesis");
    const OULogic::DecisionResult ResearchDecision = Session.Authorize();
    Expect(ResearchDecision.Token.bValid && ResearchDecision.Token.Kind == OULogic::ProposalKind::FileResearchHypothesis, "authorize returns the research hypothesis token");
    Expect(Session.GetProgress().bResearchHypothesisAuthorized, "research authorization is recorded before execution");
    Expect(Session.Hypotheses().size() == 1 && Session.Hypotheses()[0].Status == OUResearch::HypothesisStatus::Open, "authorize creates an Open hypothesis");
    Expect(!Session.GetProgress().bResearchHypothesisExecuted, "authorization alone does not file the hypothesis");

    Session.NoteExecuted(ResearchDecision.Token, "hypothesis marker placed", true);
    Expect(Session.GetProgress().bResearchHypothesisExecuted, "execution marks research hypothesis filed");
    Expect(Session.Hypotheses()[0].bFiledExecuted, "hypothesis record marks filed executed");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::CommitModularPart, "after research, the next proposal commits a modular part");
    const OULogic::DecisionResult PartDecision = Session.Authorize();
    Expect(PartDecision.Token.bValid && PartDecision.Token.Kind == OULogic::ProposalKind::CommitModularPart, "authorize returns the modular part token");
    Expect(Session.GetProgress().bPartCommitAuthorized, "part authorization is recorded before execution");
    Expect(Session.CommittedParts().empty(), "authorization alone does not commit the part");

    Session.NoteExecuted(PartDecision.Token, "part marker placed", true);
    Expect(Session.GetProgress().bPartCommitExecuted, "execution marks part commit");
    Expect(Session.CommittedParts().size() == 1, "execution commits one Prototype part");
    Expect(Session.CommittedParts()[0].Lifecycle.Status == OULifecycle::EstablishmentStatus::Prototype, "committed part stays Prototype");
    Expect(Session.GetProgress().PartsPrototype == 1, "progress counts Prototype parts");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::EstablishModularPart, "after part commit, the next proposal establishes the part");
    const OULogic::DecisionResult EstablishPartDecision = Session.Authorize();
    Expect(EstablishPartDecision.Token.bValid && EstablishPartDecision.Token.Kind == OULogic::ProposalKind::EstablishModularPart, "authorize returns the establish-part token");
    Session.NoteExecuted(EstablishPartDecision.Token, "part establish marker placed", true);
    Expect(Session.GetProgress().bPartEstablishExecuted, "execution marks part establish");
    Expect(Session.CommittedParts()[0].Lifecycle.Status == OULifecycle::EstablishmentStatus::Established, "part promote reaches Established");
    Expect(Session.GetProgress().PartsEstablished == 1, "progress counts Established parts");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::RecordReplicationNote, "after part establish, the next proposal records a replication note");
    const OULogic::DecisionResult ReplicationDecision = Session.Authorize();
    Expect(ReplicationDecision.Token.bValid && ReplicationDecision.Token.Kind == OULogic::ProposalKind::RecordReplicationNote, "authorize returns the replication note token");
    Session.NoteExecuted(ReplicationDecision.Token, "replication marker placed", true);
    Expect(Session.GetProgress().bReplicationNoteExecuted, "execution marks replication note");
    Expect(Session.Hypotheses()[0].Status == OUResearch::HypothesisStatus::ReplicationNoted, "replication note updates hypothesis status");
    Expect(Session.GetProgress().bResearchGoalMet, "research goal is met after replication note");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::MountPartOnFacility, "after replication, the next proposal mounts the part on the facility");
    const OULogic::DecisionResult MountDecision = Session.Authorize();
    Expect(MountDecision.Token.bValid && MountDecision.Token.Kind == OULogic::ProposalKind::MountPartOnFacility, "authorize returns the mount token");
    Session.NoteExecuted(MountDecision.Token, "mount marker placed", true);
    Expect(Session.GetProgress().bPartMountExecuted, "execution marks part mount");
    Expect(Session.MountedParts().size() == 1, "execution records one socket mount");
    Expect(Session.GetProgress().bPartGoalMet, "part goal is met after mount decision");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::RunExperimentRecipe, "after mount, the next proposal runs an experiment recipe");
    const OULogic::DecisionResult ExperimentDecision = Session.Authorize();
    Expect(ExperimentDecision.Token.bValid && ExperimentDecision.Token.Kind == OULogic::ProposalKind::RunExperimentRecipe, "authorize returns the experiment recipe token");
    Session.NoteExecuted(ExperimentDecision.Token, "experiment marker placed", true);
    Expect(Session.GetProgress().bExperimentRunExecuted, "execution marks experiment recipe run");
    Expect(Session.ExperimentRuns().size() == 1, "execution records one experiment run");
    Expect(Session.MethodCapabilities().size() == 1, "execution awards one method capability");
    Expect(Session.MethodCapabilities()[0] == "method.instrument_baseline", "capability is instrument baseline");
    Expect(Session.GetProgress().bExperimentGoalMet, "experiment goal is met after recipe decision");
    Expect(Session.ExperimentCatalogText().find("recipe.field_instrument_check") != std::string::npos, "catalog text names the field instrument recipe");
    Expect(Session.FieldJournalText().find("FIELD JOURNAL") != std::string::npos, "field journal header is present");
    Expect(Session.FieldJournalText().find("hypothesis.survey_followup") != std::string::npos, "field journal lists the hypothesis");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::RunExperimentRecipe, "after baseline recipe, site consistency is proposed");
    const OULogic::DecisionResult ConsistencyDecision = Session.Authorize();
    Expect(ConsistencyDecision.Token.bValid && ConsistencyDecision.Token.Kind == OULogic::ProposalKind::RunExperimentRecipe, "authorize returns the site-consistency recipe token");
    Session.NoteExecuted(ConsistencyDecision.Token, "site consistency marker placed", true);
    Expect(Session.ExperimentRuns().size() == 2, "second recipe run is recorded");
    Expect(Session.MethodCapabilities().size() == 2, "site consistency capability is awarded");
    Expect(OUExperiment::HasCapability(Session.MethodCapabilities(), "method.site_consistency"), "site consistency method is on record");

    const std::string CatalogJson = Session.ExportCatalogJson("2026-01-01T00:00:00Z");
    Expect(CatalogJson.find("ou_session_catalog_v1") != std::string::npos, "catalog json names the format");
    Expect(CatalogJson.find("part.instrument_mount") != std::string::npos, "catalog json includes the committed part");
    Expect(CatalogJson.find("recipe.field_instrument_check") != std::string::npos, "catalog json includes the experiment run");
    Expect(CatalogJson.find("method.instrument_baseline") != std::string::npos, "catalog json includes the method capability");
    OULogic::SurveySession Restored(&Clock, "gates-restored");
    std::string ImportError;
    Expect(Restored.ImportCatalogJson(CatalogJson, ImportError), "catalog json imports into a fresh session");
    Expect(Restored.CommittedParts().size() == 1, "import restores committed parts");
    Expect(Restored.MountedParts().size() == 1, "import restores mounts");
    Expect(Restored.Facilities().size() == 1, "import restores facilities");
    Expect(Restored.Hypotheses().size() == 1, "import restores hypotheses");
    Expect(Restored.ExperimentRuns().size() == 2, "import restores experiment runs");
    Expect(Restored.MethodCapabilities().size() == 2, "import restores method capabilities");
    Expect(Restored.FieldJournalText().find("method.site_consistency") != std::string::npos, "restored journal names site consistency");

    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::LoadRegion, "after research/part/mount/experiment chain, the next proposal loads the region");
    const OULogic::DecisionResult Decision = Session.Authorize();
    Expect(Decision.Token.bValid && Decision.Token.Kind == OULogic::ProposalKind::LoadRegion, "authorize returns the load token");
    Expect(Session.GetProgress().LoadsAuthorized == 1, "load authorization is recorded before execution");
    Expect(!Session.FindTile(0, 0)->bLoadExecuted, "authorization alone does not execute the load");

    Session.NoteExecuted(Decision.Token, "volume request accepted", true);
    Expect(Session.FindTile(0, 0)->bLoadExecuted, "execution marks the load");

    const OULogic::Observation Anomaly = Measured(4, 4, 0.f, 30.f, 10.f, 12.f, 0.8f);
    Session.Observe(Anomaly);
    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::PreserveAnomaly, "anomaly preservation outranks the next load");
    Session.Deny();
    Expect(Session.FindTile(4, 4)->bPreserveDecided && !Session.FindTile(4, 4)->bPreserveAuthorized, "denial is recorded and not executed");
    Expect(Session.GetProgress().bAnomalyGoalMet, "an explicit denial closes the anomaly goal");
    Expect(Session.GetProgress().AnomaliesPreserved == 0, "a denial does not count as preservation");

    const std::string Before = Session.FindTile(0, 0)->InterpretationData.Text;
    const float SamplesBefore = Session.FindTile(0, 0)->ObservationData.MeanHeight;
    Session.Observe(Measured(0, 0, 10.f, 11.f, 10.4f, 0.2f, 0.04f));
    const std::vector<OULogic::Line> Challenge = Session.Challenge("I disagree with the plain reading");
    Expect(Challenge[0].Text.find("original interpretation remains on record") != std::string::npos, "challenge keeps the original");
    Expect(Session.FindTile(0, 0)->InterpretationData.Text == Before, "challenge does not rewrite the interpretation");
    Expect(Session.FindTile(0, 0)->ObservationData.MeanHeight == SamplesBefore, "challenge does not rewrite the observation");
    Expect(Session.FindTile(0, 0)->DisplayConfidence < Session.FindTile(0, 0)->InterpretationData.Confidence, "challenge lowers display confidence only");

    OULogic::Observation First = Measured(0, 0, 10.f, 11.f, 10.4f, 0.2f, 0.04f);
    OULogic::Observation Second = First;
    Second.MeasurementNotes = "different notes";
    Expect(OULogic::FingerprintOf(OULogic::CanonicalObservation(First)) != OULogic::FingerprintOf(OULogic::CanonicalObservation(Second)), "fingerprint tracks note changes");

    bool bSawJson = false;
    for (const std::string& Line : Session.AuditJsonLines())
    {
        if (Line.find("\"action\":\"authorize\"") != std::string::npos && Line.find("\"authorized\":true") != std::string::npos)
        {
            bSawJson = true;
        }
        Expect(Line.find('\n') == std::string::npos, "audit json stays on one line");
    }
    Expect(bSawJson, "audit json records authorization");
}

void TestDismissAndReportGate()
{
    FixedClock Clock;
    OULogic::SurveySession Session(&Clock, "dismiss");
    Session.Start();
    Session.Dismiss();
    const std::vector<OULogic::Line> Silent = Session.Observe(Measured(1, 0, 8.f, 18.f, 13.f, 3.f, 0.1f));
    Expect(Silent.empty(), "dismissed assistant does not speak or propose");
    Expect(Session.FindTile(1, 0) != nullptr, "observations still record while dismissed");
    Expect(Session.Pending() == nullptr, "dismissed assistant does not queue a proposal");
    const std::vector<OULogic::Line> Recalled = Session.Recall();
    Expect(!Recalled.empty() && Recalled[0].Text.find("You recalled me") != std::string::npos, "recall is explicit");
    Expect(Session.Pending() != nullptr, "recall can surface a proposal that was held");

    const std::vector<OULogic::Line> EarlyReport = Session.RequestReport();
    Expect(EarlyReport[0].Text.find("not ready") != std::string::npos || EarlyReport[0].Text.find("Finish the open decision") != std::string::npos, "report cannot skip open goals");
}

void TestScriptedDemo()
{
    const OULogic::DemoResult Demo = OULogic::RunScriptedDemo();
    if (!Demo.bPassed)
    {
        std::cerr << Demo.Transcript << "\n";
        Expect(false, Demo.Failure.empty() ? "scripted demo failed" : Demo.Failure);
        return;
    }
    Expect(Demo.Transcript.find("OBSERVATIONS") == std::string::npos || Demo.Transcript.find("not an independently replicated result") != std::string::npos, "demo transcript stays bounded");
    Expect(Demo.Transcript.find("Iona") != std::string::npos, "demo names Iona");
}

void TestLifecyclePromotion()
{
    OULifecycle::LifecycleRecord Facility = OULifecycle::MakePrototypeFacility("facility.test", "Test pad", 1, 2);
    Expect(Facility.Status == OULifecycle::EstablishmentStatus::Prototype, "new facility starts as Prototype");
    Expect(OULifecycle::DescribeRecord(Facility).find("Prototype") != std::string::npos, "describe names Prototype");

    std::string Limit;
    Expect(OULifecycle::PromoteToEstablished(Facility, Limit), "prototype promotes");
    Expect(Facility.Status == OULifecycle::EstablishmentStatus::Established, "status becomes Established");
    Expect(Limit.find("not a physical experiment") != std::string::npos, "promotion limit stays proportional");
    Expect(!OULifecycle::PromoteToEstablished(Facility, Limit), "second promotion refuses");

    OULifecycle::LifecycleRecord Blank;
    Expect(!OULifecycle::PromoteToEstablished(Blank, Limit), "unspecified status is not auto-promoted");

    OULifecycle::LifecycleRecord Part = OULifecycle::MakePrototypePart("part.test", "Test mount", 2, 3);
    Expect(Part.Kind == OULifecycle::RecordKind::Part, "part record kind is Part");
    Expect(Part.Status == OULifecycle::EstablishmentStatus::Prototype, "new part starts as Prototype");
}

void TestResearchAndPartRegistry()
{
    OUResearch::Hypothesis Hypothesis = OUResearch::MakeOpenHypothesis(
        "hypothesis.test",
        "Follow-up measurement is warranted.",
        "fingerprint-abc",
        1,
        1);
    Expect(Hypothesis.Status == OUResearch::HypothesisStatus::Open, "new hypothesis starts Open");
    Expect(OUResearch::DescribeHypothesis(Hypothesis).find("Follow-up") != std::string::npos, "describe includes statement");

    std::string Limit;
    Expect(!OUResearch::AddReplicationNote(Hypothesis, "too early", Limit), "replication before filed authorize is refused");
    Hypothesis.bFiledAuthorized = true;
    Hypothesis.bFiledExecuted = true;
    Expect(OUResearch::AddReplicationNote(Hypothesis, "re-inspected fingerprint", Limit), "replication note accepted after filed");
    Expect(Hypothesis.Status == OUResearch::HypothesisStatus::ReplicationNoted, "status becomes ReplicationNoted");
    Expect(Limit.find("not a physical experiment") != std::string::npos, "research claim limit stays proportional");

    Expect(OUResearch::ChallengeHypothesis(Hypothesis, "range may be sampling noise", Limit), "challenge accepted");
    Expect(Hypothesis.Status == OUResearch::HypothesisStatus::Challenged, "challenge updates status");
    Expect(Hypothesis.Challenges.size() == 1, "challenge text is preserved");

    OUPartRegistry::Registry Parts;
    Parts.BeginPart("part.mount", "Mount", 0, 0);
    Parts.SetMeshLabel("engine.basic_cylinder");
    Parts.AddSocket("mount", "instrument", "socket note");
    const OUPartRegistry::ValidationReport Ready = Parts.Validate();
    Expect(Ready.bReady, "valid draft is ready");

    OUPartRegistry::CommitToken Token;
    Expect(Parts.RequestCommit("unit commit", Token) && Token.bValid, "request commit yields a token");
    OUPartRegistry::CommittedPart Committed;
    Expect(Parts.AuthorizeAndCommit(Token, Committed, Limit), "authorize commits the part");
    Expect(Committed.Lifecycle.Status == OULifecycle::EstablishmentStatus::Prototype, "committed part stays Prototype");
    Expect(Parts.HasCommittedPart("part.mount"), "registry retains the committed part");
    Expect(Limit.find("not a physical experiment") != std::string::npos, "part claim limit stays proportional");

    Expect(Parts.PromoteCommitted("part.mount", Limit), "promote committed part");
    Expect(Parts.FindCommitted("part.mount")->Lifecycle.Status == OULifecycle::EstablishmentStatus::Established, "promoted part is Established");
    OUPartRegistry::MountRecord Mount;
    Expect(Parts.MountOnFacility("part.mount", "facility.test", "mount", 0, 0, 0, Mount, Limit), "mount established part");
    Expect(Parts.AllMounts().size() == 1, "registry retains the mount");
    Expect(Limit.find("not a physical experiment") != std::string::npos, "mount claim limit stays proportional");

    const std::string PartJson = OUSessionPersist::SerializePart(*Parts.FindCommitted("part.mount"));
    OUPartRegistry::CommittedPart RoundTrip;
    std::string PersistError;
    Expect(OUSessionPersist::ParsePart(PartJson, RoundTrip, PersistError), "part json round-trips");
    Expect(RoundTrip.Definition.PartId == "part.mount", "round-trip keeps part id");
    Expect(RoundTrip.Lifecycle.Status == OULifecycle::EstablishmentStatus::Established, "round-trip keeps Established");

    OUPartRegistry::CommitToken Bogus = Token;
    Expect(!Parts.AuthorizeAndCommit(Bogus, Committed, Limit), "spent token cannot commit again");
}

void TestScanLayers()
{
    std::vector<OUScanLayers::LayerRecord> Layers;
    std::string Limit;
    Expect(!OUScanLayers::EnsureBaseLayer(Layers, 0, 0, 0, 16, 0, "base", Limit), "base refuses empty samples");
    Expect(OUScanLayers::EnsureBaseLayer(Layers, 0, 0, 0, 16, 4, "base", Limit), "base accepts samples");
    Expect(Layers.size() == 1 && Layers[0].Kind == OUScanLayers::LayerKind::Base, "base layer recorded");
    Expect(Limit.find("not a physical experiment") != std::string::npos, "scan claim limit stays proportional");

    OUScanLayers::LayerRecord Detail;
    Expect(!OUScanLayers::ContributeDetail(Layers, 0, 0, 0, 16, 8, "detail", Detail, Limit), "detail must exceed base resolution");
    Expect(OUScanLayers::ContributeDetail(Layers, 0, 0, 0, 32, 16, "detail", Detail, Limit), "detail accepted at higher resolution");
    Expect(OUScanLayers::HasDetail(Layers, 0, 0, 0), "detail is findable");
    Expect(!OUScanLayers::ContributeDetail(Layers, 0, 0, 0, 64, 16, "detail", Detail, Limit), "second detail on same tile refused");
    const OUScanLayers::Coverage Coverage = OUScanLayers::Summarize(Layers);
    Expect(Coverage.BaseTiles == 1 && Coverage.DetailTiles == 1 && Coverage.TilesWithBoth == 1, "coverage counts both layers");
}

void TestCommunityPacks()
{
    std::vector<OUScanLayers::LayerRecord> SourceLayers;
    std::string Limit;
    Expect(OUScanLayers::EnsureBaseLayer(SourceLayers, 1, 2, 0, 16, 4, "exporter.base", Limit), "exporter base");
    OUScanLayers::LayerRecord Detail;
    Expect(OUScanLayers::ContributeDetail(SourceLayers, 1, 2, 0, 32, 16, "exporter.detail", Detail, Limit), "exporter detail");

    const OUCommunityPack::Pack Built = OUCommunityPack::BuildFromLayers(
        SourceLayers,
        "pack.test.detail",
        "Test pack",
        "tester",
        "2026-04-01T00:00:00Z",
        "unit fixture");
    Expect(Built.Format == "ou_community_pack_v1", "pack format tag");
    Expect(Built.Layers.size() == 2, "pack includes detail plus matching base context");
    Expect(OUCommunityPack::DescribePack(Built).find("pack.test.detail") != std::string::npos, "describe names pack id");
    Expect(OUCommunityPack::ClaimLimit().find("not an online workshop") != std::string::npos, "pack claim limit");

    const std::string Json = OUCommunityPack::SerializePack(Built);
    Expect(Json.find("\"format\":\"ou_community_pack_v1\"") != std::string::npos, "serialized format");
    Expect(Json.find("\"pack_id\":\"pack.test.detail\"") != std::string::npos, "serialized pack id");

    OUCommunityPack::Pack Parsed;
    std::string ParseError;
    Expect(OUCommunityPack::ParsePack(Json, Parsed, ParseError), "parse round-trip");
    Expect(Parsed.PackId == "pack.test.detail" && Parsed.Layers.size() == 2, "parsed pack fields");

    OUCommunityPack::Pack Bogus;
    Expect(!OUCommunityPack::ParsePack("{\"format\":\"wrong\"}", Bogus, ParseError), "rejects wrong format");

    // Recipient has base only — merge should add detail, not replace base.
    std::vector<OUScanLayers::LayerRecord> Recipient;
    Expect(OUScanLayers::EnsureBaseLayer(Recipient, 1, 2, 0, 16, 4, "local.base", Limit), "recipient base");
    OUCommunityPack::MergeResult Merge;
    Expect(OUCommunityPack::MergePack(Parsed, Recipient, Merge, Limit), "merge detail onto local base");
    Expect(Merge.DetailsAdded == 1 && Merge.BasesAdded == 0, "detail added, local base kept");
    Expect(OUScanLayers::HasDetail(Recipient, 1, 2, 0), "recipient has detail after merge");
    Expect(OUScanLayers::FindBase(Recipient, 1, 2, 0)->SourceLabel == "local.base", "local base not replaced");

    // Second merge of the same detail must skip.
    OUCommunityPack::MergeResult Second;
    Expect(!OUCommunityPack::MergePack(Parsed, Recipient, Second, Limit), "second merge refuses when nothing new");
    Expect(Second.Skipped >= 1, "second merge reports skips");

    // Empty-grid recipient can accept pack base context + detail.
    std::vector<OUScanLayers::LayerRecord> EmptyRecipient;
    OUCommunityPack::MergeResult EmptyMerge;
    Expect(OUCommunityPack::MergePack(Parsed, EmptyRecipient, EmptyMerge, Limit), "merge onto empty session");
    Expect(EmptyMerge.BasesAdded == 1 && EmptyMerge.DetailsAdded == 1, "base context and detail imported");

    FixedClock Clock;
    OULogic::SurveySession Session(&Clock, "community-pack-session");
    std::string StageError;
    Expect(Session.StageCommunityPack(Parsed, StageError), "session stages pack");
    Expect(Session.HasStagedCommunityPack(), "staged flag");
    const std::vector<OULogic::Line> AskLines = Session.Ask();
    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::MergeCommunityPack,
        "Ask proposes MergeCommunityPack while staged");
    const OULogic::DecisionResult Decision = Session.Authorize();
    Expect(Decision.Token.bValid && Decision.Token.Kind == OULogic::ProposalKind::MergeCommunityPack, "authorize merge token");
    const std::vector<OULogic::Line> Executed = Session.NoteExecuted(Decision.Token, "marker placed", true);
    Expect(Session.GetProgress().bCommunityPackMergeExecuted, "merge executed on session");
    Expect(!Session.HasStagedCommunityPack(), "staging cleared after successful merge");
    Expect(OUScanLayers::HasDetail(Session.ScanLayers(), 1, 2, 0), "session scan layers gained detail");
    (void)AskLines;
    (void)Executed;
}

void TestExperimentRecipes()
{
    const std::vector<OUExperiment::RecipeDefinition> Recipes = OUExperiment::DefaultRecipes();
    Expect(Recipes.size() >= 2, "default recipes include baseline and site consistency");
    Expect(Recipes[0].Id == "recipe.field_instrument_check", "first recipe is instrument check");

    OUExperiment::SurveyContext Context;
    std::vector<OUExperiment::RecipeRun> Runs;
    Expect(OUExperiment::EvaluateRecipe(Recipes[0], Context, Runs) == OUExperiment::RecipeAvailability::Locked, "recipe locks without prerequisites");

    Context.bHasEstablishedFacility = true;
    Context.bHasMountedPart = true;
    Context.bHasFiledHypothesis = true;
    Expect(OUExperiment::EvaluateRecipe(Recipes[0], Context, Runs) == OUExperiment::RecipeAvailability::Available, "recipe unlocks with prerequisites");

    std::vector<std::string> Capabilities;
    OUExperiment::RecipeRun Run;
    std::string Limit;
    Expect(OUExperiment::AuthorizeAndRecordRun(Recipes[0], Context, 1, 2, 0, Runs, Capabilities, Run, Limit), "authorize records a recipe run");
    Expect(Runs.size() == 1 && Runs[0].bExecuted, "run is executed");
    Expect(Capabilities.size() == 1 && Capabilities[0] == "method.instrument_baseline", "capability awarded");
    Expect(Limit.find("not a physical experiment") != std::string::npos, "experiment claim limit stays proportional");
    Expect(OUExperiment::EvaluateRecipe(Recipes[0], Context, Runs) == OUExperiment::RecipeAvailability::Completed, "completed recipe is marked");

    Context.bHasReplicationNote = true;
    Context.Capabilities = Capabilities;
    Expect(OUExperiment::EvaluateRecipe(Recipes[1], Context, Runs) == OUExperiment::RecipeAvailability::Available, "site consistency unlocks after baseline");
    Expect(OUExperiment::DescribeCapabilities(Capabilities).find("not tech-tree") != std::string::npos, "capability description rejects tech-tree framing");
}

void TestInteractionPrompts()
{
    OUInteract::SessionHints Hints;
    OUInteract::FocusTile Focus;
    Focus.bValid = true;
    Focus.X = 1;
    Focus.Y = 2;

    OUInteract::PromptFrame Explore = OUInteract::BuildPrompt(Hints, Focus, nullptr);
    Expect(Explore.CurrentMode == OUInteract::Mode::Explore, "idle mode is explore");
    Expect(Explore.Banner.find("INTERACT") != std::string::npos, "explore banner names interact");
    Expect(Explore.Focus.find("x1/y2") != std::string::npos, "focus names underfoot tile");
    Expect(Explore.Hints.find("F ask") != std::string::npos, "explore hints include ask");
    Expect(Explore.Hints.find("B PartBuilder") != std::string::npos, "explore hints include PartBuilder");
    Expect(Explore.Hints.find("H dispatch") != std::string::npos, "explore hints include builder dispatch");
    Expect(Explore.Hints.find("L survey craft") != std::string::npos, "explore hints include survey craft");
    Expect(!Explore.bShowAuthorizeKeys, "explore does not show authorize chips");

    Hints.bNearSurveyCraft = true;
    OUInteract::PromptFrame NearCraft = OUInteract::BuildPrompt(Hints, Focus, nullptr);
    Expect(NearCraft.Primary.find("board") != std::string::npos, "near craft prompts boarding");
    Expect(NearCraft.Hints.find("L board") != std::string::npos, "near craft hints board");
    Hints.bNearSurveyCraft = false;
    Hints.bPilotingCraft = true;
    OUInteract::PromptFrame Piloting = OUInteract::BuildPrompt(Hints, Focus, nullptr);
    Expect(Piloting.Primary.find("Piloting") != std::string::npos, "piloting prompt names piloting");
    Expect(Piloting.Hints.find("L disembark") != std::string::npos, "piloting hints disembark");
    Hints.bPilotingCraft = false;

    Hints.bHasPendingProposal = true;
    Hints.PendingKind = "DeployPhysicsProbe";
    Hints.PendingSummary = "Drop a Chaos probe onto the twin mesh.";
    OUInteract::PromptFrame Proposal = OUInteract::BuildPrompt(Hints, Focus, nullptr);
    Expect(Proposal.CurrentMode == OUInteract::Mode::Proposal, "pending proposal switches mode");
    Expect(Proposal.bShowAuthorizeKeys, "proposal shows authorize keys");
    Expect(Proposal.Primary.find("DeployPhysicsProbe") != std::string::npos, "proposal primary names kind");
    Expect(Proposal.Hints.find("E authorize") != std::string::npos, "proposal hints include E");
    Expect(Proposal.Hints.find("X deny") != std::string::npos, "proposal hints include X");

    Hints.bHasPendingProposal = false;
    Hints.bAssistantPresent = false;
    OUInteract::PromptFrame Dismissed = OUInteract::BuildPrompt(Hints, Focus, nullptr);
    Expect(Dismissed.CurrentMode == OUInteract::Mode::Dismissed, "dismissed mode");
    Expect(Dismissed.Hints.find("V recall") != std::string::npos, "dismissed hints recall");

    OUInteract::FeedbackEvent Feedback;
    Feedback.Kind = "Authorized";
    Feedback.Text = "Probe deploy recorded.";
    Feedback.bPositive = true;
    Hints.bAssistantPresent = true;
    OUInteract::PromptFrame WithFeedback = OUInteract::BuildPrompt(Hints, Focus, &Feedback);
    Expect(WithFeedback.bHasFeedback, "feedback attaches to frame");
    const std::string Text = OUInteract::FormatPromptText(WithFeedback);
    Expect(Text.find("INTERACTION PROMPT") != std::string::npos, "formatted prompt has header");
    Expect(Text.find("Authorized") != std::string::npos, "formatted prompt includes feedback kind");
    Expect(OUInteract::ClaimLimit().find("not a score") != std::string::npos, "claim limit rejects score framing");
}

void TestPartBuilderLoop()
{
    FixedClock Clock;
    OULogic::SurveySession Session(&Clock);
    Session.Start();
    Expect(!Session.HasActivePartDraft(), "session starts with no PartBuilder draft");

    // Survey a tile (opens DeployPhysicsProbe). Assemble the draft while that proposal waits.
    Session.Observe(Measured(0, 0, 8.f, 12.f, 10.f, 1.f, 0.1f));
    Expect(Session.Pending() != nullptr, "observe queues an early proposal");

    const std::vector<OULogic::Line> BeginLines = Session.BeginPartDraft(0, 0, 0);
    Expect(!BeginLines.empty(), "begin draft returns speech");
    Expect(Session.HasActivePartDraft(), "begin draft activates PartBuilder draft");
    Expect(Session.CurrentPartDraft().PartId == "part.player_mount", "draft uses player part id");
    Expect(!Session.CurrentPartDraft().MeshLabel.empty(), "begin applies a mesh preset");

    Session.CyclePartDraftMesh();
    Expect(Session.PartBuilderMeshPresetIndex() == 1, "mesh cycle advances preset index");
    Session.AddPartDraftSocket();
    Expect(Session.CurrentPartDraft().Sockets.size() == 1, "socket preset is recorded");
    Session.AddPartDraftSocket();
    Expect(Session.CurrentPartDraft().Sockets.size() == 2, "second socket preset is recorded");

    const OUPartRegistry::ValidationReport Ready = Session.ValidatePartDraft();
    Expect(Ready.bReady, "assembled draft is ready to propose");

    const std::string Panel = Session.PartBuilderPanelText();
    Expect(Panel.find("PART BUILDER") != std::string::npos, "panel text names PartBuilder");
    Expect(Panel.find("Ready") != std::string::npos || Panel.find("ready") != std::string::npos, "panel reflects ready step");

    // Clear earlier loop proposals. Denying CommitModularPart with an active draft keeps the part goal open.
    while (Session.Pending() != nullptr
        && Session.Pending()->Kind != OULogic::ProposalKind::CommitModularPart)
    {
        Session.Deny();
        Session.Ask();
    }
    if (Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::CommitModularPart)
    {
        Session.Deny();
    }
    Expect(Session.HasActivePartDraft(), "deny keeps the player draft for iteration");
    Expect(!Session.GetProgress().bPartCommitDecided, "deny of player draft does not close the part goal");

    const std::vector<OULogic::Line> ProposeLines = Session.ProposePartCommit();
    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::CommitModularPart,
        "propose queues CommitModularPart");
    Expect(!ProposeLines.empty() && ProposeLines[0].Kind == OULogic::LineKind::Proposal, "propose speaks a proposal line");

    const OULogic::DecisionResult Authorized = Session.Authorize();
    Expect(Authorized.Token.bValid && Authorized.Token.Kind == OULogic::ProposalKind::CommitModularPart,
        "authorize returns CommitModularPart token");
    Session.NoteExecuted(Authorized.Token, "unit PartBuilder commit marker placed", true);
    Expect(!Session.HasActivePartDraft(), "successful commit clears the draft");
    Expect(Session.CommittedParts().size() == 1, "commit lands in the registry");
    Expect(Session.CommittedParts().front().Definition.PartId == "part.player_mount", "committed part keeps player id");
    Expect(Session.CommittedParts().front().Definition.Sockets.size() == 2, "committed part keeps sockets");
    Expect(OUPartBuilder::ClaimLimit().find("not a cooked asset") != std::string::npos, "PartBuilder claim limit stays proportional");
}

void TestAiBuilderAgent()
{
    FixedClock Clock;
    OULogic::SurveySession Session(&Clock);
    Session.Start();
    Expect(!Session.HasBuilderAgent(), "session starts without a builder agent");

    Session.Observe(Measured(0, 0, 8.f, 12.f, 10.f, 1.f, 0.1f));
    Expect(Session.Pending() != nullptr, "observe queues an early proposal");

    const std::vector<OULogic::Line> DispatchLines =
        Session.DispatchBuilderAgent(OUBuilderAgent::DefaultAgentId(), 0, 0, 0);
    Expect(!DispatchLines.empty(), "dispatch returns speech");
    Expect(Session.HasBuilderAgent(), "dispatch activates builder agent");
    Expect(Session.CurrentBuilderAgent().CurrentStep == OUBuilderAgent::Step::Traveling, "dispatch starts traveling");
    Expect(Session.IsBuilderAgentTraveling(), "traveling helper is true");

    const std::vector<OULogic::Line> ArriveLines = Session.NotifyBuilderAgentArrived();
    Expect(!ArriveLines.empty(), "arrive advances the agent");
    Expect(Session.HasActivePartDraft(), "arrive assembles a PartBuilder draft even if another proposal is open");
    Expect(Session.CurrentPartDraft().PartId == OUBuilderAgent::DefaultPartId(), "agent draft uses agent part id");
    Expect(!Session.CurrentPartDraft().MeshLabel.empty(), "agent draft has a mesh preset");
    Expect(!Session.CurrentPartDraft().Sockets.empty(), "agent draft has a mount socket");

    // Walk the authorize-gated chain (Deny marks decisions) until the agent can wait on CommitModularPart.
    int Guard = 0;
    while (!Session.IsBuilderAgentWaitingAuth() && Guard++ < 48)
    {
        if (Session.Pending() != nullptr
            && Session.Pending()->Kind != OULogic::ProposalKind::CommitModularPart)
        {
            Session.Deny();
        }
        Session.AdvanceBuilderAgent();
    }
    Expect(Session.IsBuilderAgentWaitingAuth(), "agent reaches WaitingAuth for human E/X");
    Expect(Session.Pending() != nullptr && Session.Pending()->Kind == OULogic::ProposalKind::CommitModularPart,
        "CommitModularPart is pending for the agent draft");

    const std::string Panel = Session.BuilderAgentStatusText();
    Expect(Panel.find("AI BUILDER") != std::string::npos, "builder panel names AI BUILDER");
    Expect(Panel.find("WaitingAuth") != std::string::npos || Panel.find("waiting") != std::string::npos,
        "builder panel reflects waiting step");

    const OULogic::DecisionResult Authorized = Session.Authorize();
    Expect(Authorized.Token.bValid && Authorized.Token.Kind == OULogic::ProposalKind::CommitModularPart,
        "authorize returns CommitModularPart token for agent draft");
    Session.NoteExecuted(Authorized.Token, "unit AI builder commit marker placed", true);
    Expect(Session.CommittedParts().size() == 1, "agent commit lands in the registry");
    Expect(Session.CommittedParts().front().Definition.PartId == OUBuilderAgent::DefaultPartId(),
        "committed part keeps agent id");
    Expect(Session.CurrentBuilderAgent().CurrentStep == OUBuilderAgent::Step::Complete, "agent marks complete");
    Expect(OUBuilderAgent::ClaimLimit().find("not an LLM") != std::string::npos, "builder claim limit rejects LLM framing");
}

void TestFieldVitals()
{
    OUHealth::Vitals Vitals = OUHealth::MakeDefault();
    Expect(Vitals.Hp == OUHealth::DefaultMaxHp, "default vitals start at max HP");
    Expect(Vitals.State == OUHealth::Status::Nominal, "default status is Nominal");
    Expect(OUHealth::FormatHudLine(Vitals).find("VITALS") != std::string::npos, "HUD line names VITALS");
    Expect(OUHealth::ClaimLimit().find("not medical") != std::string::npos, "claim limit rejects medical framing");
    Expect(OUHealth::ClaimLimit().find("not chemistry") != std::string::npos, "claim limit rejects chemistry framing");

    Expect(OUHealth::IsChemicalHazardTile(0, 1), "basin tile is a chemical hazard zone");
    Expect(OUHealth::IsChemicalHazardTile(0, 2), "low-relief tile is a chemical hazard zone");
    Expect(!OUHealth::IsChemicalHazardTile(1, 1), "anomaly tile is not a chemical zone by coords");
    Expect(OUHealth::ClassifyEnvironment(true, false, true) == OUHealth::EnvironmentKind::ChemicalZone,
        "chemical zone outranks fatigue");
    Expect(OUHealth::ClassifyEnvironment(true, true, true) == OUHealth::EnvironmentKind::Clear,
        "Established facility clears chemical passive drain");
    Expect(OUHealth::ClassifyEnvironment(false, false, true) == OUHealth::EnvironmentKind::FieldFatigue,
        "surveying away from facility applies field fatigue");
    Expect(OUHealth::ClassifyEnvironment(false, false, false) == OUHealth::EnvironmentKind::Clear,
        "off-grid clears passive drain");

    std::string Message;
    Expect(OUHealth::ApplyDamage(Vitals, OUHealth::FallDamage, OUHealth::HazardKind::Fall, Message), "fall damage applies");
    Expect(Vitals.FallCount == 1, "fall count increments");
    Expect(Vitals.Hp == OUHealth::DefaultMaxHp - OUHealth::FallDamage, "HP reduced by fall damage");
    Expect(Vitals.State == OUHealth::Status::Nominal, "one fall of 35 stays Nominal above 50%");
    Expect(Message.find("Fall") != std::string::npos, "fall message names hazard");

    Expect(OUHealth::ApplyDamage(Vitals, OUHealth::AnomalyExposureDamage, OUHealth::HazardKind::AnomalyExposure, Message),
        "anomaly exposure applies");
    Expect(Vitals.ExposureCount == 1, "exposure count increments");

    Expect(OUHealth::ApplyChemicalExposure(Vitals, Message), "chemical exposure applies");
    Expect(Vitals.ChemicalCount == 1, "chemical count increments");
    Expect(Message.find("ChemicalExposure") != std::string::npos, "chemical message names hazard");
    Expect(Message.find("not chemistry") != std::string::npos, "chemical message keeps claim limit");

    // Passive chemical-zone ticks: 1s at 2.5 dps → at least 2 damage + report.
    const float HpBeforePassive = Vitals.Hp;
    Expect(OUHealth::ApplyPassiveEffects(Vitals, OUHealth::EnvironmentKind::ChemicalZone, 1.f, Message),
        "chemical passive tick applies");
    Expect(Vitals.PassiveTickCount >= 1, "passive tick count increments");
    Expect(Vitals.Hp <= HpBeforePassive - 2.f + 0.01f, "chemical passive reduces HP");
    Expect(Vitals.ActiveEnvironment == OUHealth::EnvironmentKind::ChemicalZone, "active env is ChemicalZone");
    Expect(OUHealth::FormatHudLine(Vitals).find("ChemicalZone") != std::string::npos, "HUD line shows chemical env");
    Expect(!Message.empty() && Message.find("Passive") != std::string::npos, "passive report names Passive");

    // Clear environment stops further passive drain.
    Expect(!OUHealth::ApplyPassiveEffects(Vitals, OUHealth::EnvironmentKind::Clear, 2.f, Message),
        "clear environment applies no passive damage");
    Expect(Vitals.ActiveEnvironment == OUHealth::EnvironmentKind::Clear, "clear env is recorded");

    // Field fatigue is slower: need enough seconds to bank 1 whole point.
    const float HpBeforeFatigue = Vitals.Hp;
    Expect(OUHealth::ApplyPassiveEffects(Vitals, OUHealth::EnvironmentKind::FieldFatigue, 3.f, Message),
        "field fatigue eventually applies");
    Expect(Vitals.Hp < HpBeforeFatigue, "field fatigue reduces HP");
    Expect(Vitals.State == OUHealth::Status::Impaired || Vitals.State == OUHealth::Status::Critical,
        "chemical + passive load leaves explorer below Nominal");

    Expect(OUHealth::ApplyFieldKit(Vitals, false, Message), "field kit heals when impaired");
    Expect(Vitals.HealCount == 1, "heal count increments");
    Expect(Vitals.Hp > HpBeforeFatigue, "field kit restores readiness after hazard load");

    // Drain to downed.
    while (Vitals.State != OUHealth::Status::Downed)
    {
        Expect(OUHealth::ApplyDamage(Vitals, 40.f, OUHealth::HazardKind::Other, Message), "drain damage applies");
    }
    Expect(Vitals.Hp <= 0.f, "downed HP is depleted");
    Expect(!OUHealth::ApplyHeal(Vitals, 10.f, Message), "heal refuses while downed");
    Expect(!OUHealth::ApplyDamage(Vitals, 5.f, OUHealth::HazardKind::Fall, Message), "damage refuses while already downed");
    Expect(!OUHealth::ApplyChemicalExposure(Vitals, Message), "chemical refuses while downed");
    Expect(!OUHealth::ApplyPassiveEffects(Vitals, OUHealth::EnvironmentKind::ChemicalZone, 1.f, Message),
        "passive refuses while downed");

    Expect(OUHealth::RespawnFromDowned(Vitals, Message), "respawn recovers from downed");
    Expect(Vitals.RespawnCount == 1, "respawn count increments");
    Expect(Vitals.State != OUHealth::Status::Downed, "respawn clears Downed");
    Expect(std::fabs(Vitals.Hp - OUHealth::DefaultMaxHp * OUHealth::RespawnHpFraction) < 0.01f,
        "respawn restores fraction of max HP");
    Expect(Message.find("Rescued") != std::string::npos, "respawn message mentions rescue");
    Expect(Vitals.ActiveEnvironment == OUHealth::EnvironmentKind::Clear, "respawn clears active environment");

    Expect(OUHealth::ApplyFieldKit(Vitals, true, Message), "facility rest kit applies");
    Expect(Message.find("Established facility") != std::string::npos, "facility bonus is labeled");
    Expect(OUHealth::FormatStatusText(Vitals).find("FIELD VITALS") != std::string::npos, "status text has header");
    Expect(OUHealth::FormatStatusText(Vitals).find("Chemical:") != std::string::npos, "status text tracks chemical hits");
    Expect(OUHealth::FormatStatusText(Vitals).find("Passive:") != std::string::npos, "status text tracks passive ticks");

    OUInteract::SessionHints Hints;
    Hints.bVitalsImpaired = true;
    OUInteract::FocusTile Focus;
    Focus.bValid = true;
    Focus.bChemicalHazard = true;
    const OUInteract::PromptFrame Impaired = OUInteract::BuildPrompt(Hints, Focus, nullptr);
    Expect(Impaired.Hints.find("Y field kit") != std::string::npos, "impaired vitals surface field-kit affordance");
    Expect(Impaired.Focus.find("contaminant-candidate") != std::string::npos, "chemical focus is labeled");
}

void TestSurveyFlight()
{
    OUFlight::CraftState State = OUFlight::MakeDefault();
    Expect(State.CurrentMode == OUFlight::Mode::Docked, "default flight starts Docked");
    Expect(State.Propellant == OUFlight::DefaultMaxPropellant, "default propellant is full");
    Expect(OUFlight::ClassifyBand(10.f) == OUFlight::Band::Surface, "low altitude is Surface");
    Expect(OUFlight::ClassifyBand(100.f) == OUFlight::Band::Ascent, "mid altitude is Ascent");
    Expect(OUFlight::ClassifyBand(500.f) == OUFlight::Band::Transit, "high altitude is Transit");
    Expect(OUFlight::ClassifyBand(1500.f) == OUFlight::Band::SurveyOrbit, "orbit band is SurveyOrbit");
    Expect(OUFlight::ClaimLimit().find("not a space sim") != std::string::npos, "claim limit rejects space-sim framing");
    Expect(OUFlight::ClaimLimit().find("not orbital mechanics") != std::string::npos, "claim limit rejects orbital framing");
    Expect(OUFlight::AtmosphereClaimLimit().find("not weather science") != std::string::npos, "atmosphere claim limit rejects weather framing");
    Expect(std::fabs(OUFlight::AtmosphereDensityRatio(0.f) - 1.f) < 0.001f, "sea-level density is 1");
    Expect(OUFlight::AtmosphereDensityRatio(1500.f) < 1.f, "high altitude density drops");
    Expect(OUFlight::ThrustEffectivenessFromDensity(0.5f) == 0.5f, "thrust effectiveness tracks density");

    std::string Message;
    Expect(OUFlight::Board(State, Message), "board succeeds from docked");
    Expect(State.bPiloting, "board sets piloting");
    Expect(State.BoardCount == 1, "board increments count");
    Expect(Message.find("Boarded") != std::string::npos, "board message names boarded");
    Expect(!OUFlight::Board(State, Message), "double board refuses");

    Expect(OUFlight::TickFlight(State, 1.f, 100.f, 1.f, false, 5.f, Message), "ascent tick reports mode change");
    Expect(State.AltitudeBand == OUFlight::Band::Ascent, "100 m is Ascent band");
    Expect(State.CurrentMode == OUFlight::Mode::Ascent, "ascent mode while climbing");
    Expect(State.Propellant < OUFlight::DefaultMaxPropellant, "thrust burns propellant");
    Expect(State.AtmosphereDensityRatio <= 1.f, "density ratio is set");
    Expect(State.ThrustEffectiveness <= 1.f, "thrust effectiveness is set while piloting");
    const float LowBurn = OUFlight::DefaultMaxPropellant - State.Propellant;

    const float PropBeforeHigh = State.Propellant;
    Expect(OUFlight::TickFlight(State, 1.f, 1500.f, 1.f, false, 1.f, Message), "orbit entry reports");
    Expect(State.AltitudeBand == OUFlight::Band::SurveyOrbit, "1500 m is SurveyOrbit");
    Expect(State.CurrentMode == OUFlight::Mode::SurveyOrbit, "orbit mode while in band");
    Expect(State.OrbitPassCount == 1, "orbit pass counted once on entry");
    Expect(State.AtmosphereDensityRatio < OUFlight::AtmosphereDensityRatio(100.f), "orbit density below ascent density");
    const float HighBurn = PropBeforeHigh - State.Propellant;
    Expect(HighBurn > LowBurn, "thin-air burn costs more propellant than denser air");
    Expect(OUFlight::FormatHudLine(State).find("FLIGHT") != std::string::npos, "HUD line names FLIGHT");
    Expect(OUFlight::FormatHudLine(State).find("ATM") != std::string::npos, "HUD line shows ATM");
    Expect(OUFlight::FormatStatusText(State).find("SURVEY FLIGHT") != std::string::npos, "status text has header");
    Expect(OUFlight::FormatStatusText(State).find("Atmosphere density") != std::string::npos, "status text reports atmosphere");

    Expect(!OUFlight::Disembark(State, Message), "disembark refuses while high");
    Expect(Message.find("Too high") != std::string::npos, "high disembark explains altitude");
    Expect(OUFlight::TickFlight(State, 0.2f, 20.f, 0.f, false, -8.f, Message), "descent toward surface reports");
    State.Propellant = 0.f;
    OUFlight::TickFlight(State, 1.f, 20.f, 0.f, false, -2.f, Message);
    Expect(State.Propellant <= 0.f, "piloted flameout does not coast-regen on the surface band");
    Expect(OUFlight::Disembark(State, Message), "disembark succeeds near surface");
    Expect(!State.bPiloting, "disembark clears piloting");
    Expect(State.CurrentMode == OUFlight::Mode::Docked, "disembark returns Docked");
}

void TestSurveySampling()
{
    Expect(OUSampling::ClassifyPlatform(false, 0.f) == OUSampling::Platform::GroundWalk, "on foot is GroundWalk");
    Expect(OUSampling::ClassifyPlatform(true, 20.f) == OUSampling::Platform::GroundWalk, "low hover stays GroundWalk");
    Expect(OUSampling::ClassifyPlatform(true, 200.f) == OUSampling::Platform::AerialSkim, "piloting high is AerialSkim");
    Expect(OUSampling::IsSoftGroundTile(0, 1), "basin is soft ground");
    Expect(OUSampling::IsSoftGroundTile(0, 2), "low-relief is soft ground");
    Expect(!OUSampling::IsSoftGroundTile(1, 1), "anomaly tile is not soft ground");
    Expect(OUSampling::SoftGroundSettleForTile(0, 1) > 0.f, "soft settle is positive on basin");
    Expect(OUSampling::ClaimLimit().find("not a validated sensor") != std::string::npos, "claim limit rejects sensor framing");

    OUSampling::Context Ground;
    Ground.PlatformKind = OUSampling::Platform::GroundWalk;
    Ground.ReliefRangeMeters = 2.f;
    Ground.StdDevMeters = 0.4f;
    Ground.TileX = 1;
    Ground.TileY = 0;
    Ground.SessionSeconds = 0.f;
    const OUSampling::Quality GroundQ = OUSampling::Evaluate(Ground);
    Expect(GroundQ.PassCount == 1, "first pass is 1");
    Expect(GroundQ.UncertaintyMeters > 0.f, "ground uncertainty is positive");
    Expect(GroundQ.ConfidenceScale > 0.3f && GroundQ.ConfidenceScale <= 1.f, "confidence scale in range");
    Expect(OUSampling::FormatHudLine(GroundQ).find("SAMPLE") != std::string::npos, "HUD line names SAMPLE");

    OUSampling::Context Aerial = Ground;
    Aerial.PlatformKind = OUSampling::Platform::AerialSkim;
    Aerial.AltitudeMeters = 1200.f;
    Aerial.PriorPassCount = 0;
    const OUSampling::Quality AerialQ = OUSampling::Evaluate(Aerial);
    Expect(AerialQ.UncertaintyMeters > GroundQ.UncertaintyMeters, "aerial uncertainty exceeds ground");
    Expect(AerialQ.FootprintMeters > GroundQ.FootprintMeters, "aerial footprint is larger");

    OUSampling::Context Multi = Ground;
    Multi.PriorPassCount = 3;
    const OUSampling::Quality MultiQ = OUSampling::Evaluate(Multi);
    Expect(MultiQ.PassCount == 4, "prior passes increment");
    Expect(MultiQ.UncertaintyMeters < GroundQ.UncertaintyMeters, "multi-pass reduces uncertainty");

    OULogic::Observation Obs;
    Obs.TileX = 1;
    Obs.TileY = 0;
    Obs.Zoom = 0;
    Obs.SampleCount = 64;
    Obs.MinHeight = 8.f;
    Obs.MaxHeight = 18.f;
    Obs.MeanHeight = 13.f;
    Obs.StdDev = 3.f;
    Obs.SourceDisagreement = 0.12f;
    Obs.SourceLabels.push_back("Elevation fixture");
    Obs.PlatformLabel = OUSampling::ToString(GroundQ.PlatformKind);
    Obs.WeatherLabel = OUSampling::ToString(GroundQ.WeatherKind);
    Obs.EstimatedUncertaintyMeters = GroundQ.UncertaintyMeters;
    Obs.SamplingConfidenceScale = 0.7f;
    Obs.PassCount = GroundQ.PassCount;
    Obs.FootprintMeters = GroundQ.FootprintMeters;
    FixedClock Clock;
    OULogic::SurveySession Session(&Clock, "sampling-test");
    Session.Observe(Obs);
    const OULogic::TileRecord* Tile = Session.FindTile(1, 0, 0);
    Expect(Tile != nullptr, "sampled tile is on record");
    Expect(Tile->InterpretationData.Uncertainty.find("Sampling model") != std::string::npos
               || Tile->InterpretationData.Uncertainty.find("sampling") != std::string::npos
               || Tile->InterpretationData.Uncertainty.find("uncertainty") != std::string::npos,
           "uncertainty text mentions sampling model");
    Expect(Tile->ObservationData.PlatformLabel == "GroundWalk", "observation keeps platform label");
}

struct SimCounters
{
    int CriticalRuns = 0;
    int BackgroundRuns = 0;
    int LastCriticalStep = -1;
};

void SimCriticalTick(void* UserData, const OUSimCore::StepContext& Ctx)
{
    SimCounters* Counters = static_cast<SimCounters*>(UserData);
    ++Counters->CriticalRuns;
    Counters->LastCriticalStep = static_cast<int>(Ctx.StepIndex);
}

void SimBackgroundTick(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    SimCounters* Counters = static_cast<SimCounters*>(UserData);
    ++Counters->BackgroundRuns;
}

void TestSimCore()
{
    // Cadence + fingerprint path: generous budget, no wall-clock dependency.
    OUSimCore::Config Cfg;
    Cfg.FixedDtSeconds = 0.1f;
    Cfg.MaxSubstepsPerPump = 4;
    Cfg.SoftBudgetMicros = 1.0e9;
    Cfg.FakeSystemCostMicros = 0.0;
    Cfg.Seed = 42;

    OUSimCore::Engine EngineA(Cfg);
    OUSimCore::Engine EngineB(Cfg);
    SimCounters CountersA;
    SimCounters CountersB;

    OUSimCore::SystemDesc Critical;
    Critical.Id = "test.critical";
    Critical.PriorityBand = OUSimCore::Priority::Critical;
    Critical.PeriodSteps = 1;
    Critical.bRespectBudget = false;

    OUSimCore::SystemDesc Background;
    Background.Id = "test.background";
    Background.PriorityBand = OUSimCore::Priority::Background;
    Background.PeriodSteps = 2;
    Background.bRespectBudget = true;

    Expect(EngineA.Register(Critical, &SimCriticalTick, &CountersA), "register critical A");
    Expect(EngineA.Register(Background, &SimBackgroundTick, &CountersA), "register background A");
    Expect(!EngineA.Register(Critical, &SimCriticalTick, &CountersA), "duplicate id rejected");
    Expect(EngineB.Register(Critical, &SimCriticalTick, &CountersB), "register critical B");
    Expect(EngineB.Register(Background, &SimBackgroundTick, &CountersB), "register background B");

    EngineA.Step(4);
    EngineB.Step(4);
    Expect(CountersA.CriticalRuns == 4, "critical runs every step");
    Expect(CountersA.BackgroundRuns == 2, "background period=2 runs on steps 2 and 4");
    Expect(CountersB.BackgroundRuns == 2, "engine B matches cadence");
    Expect(EngineA.GetTelemetry().StepIndex == 4, "step index advances");
    Expect(std::fabs(EngineA.GetTelemetry().SimTimeSeconds - 0.4) < 1e-6, "sim time is step*dt");
    Expect(EngineA.GetTelemetry().Fingerprint == EngineB.GetTelemetry().Fingerprint, "identical schedules share fingerprint");
    Expect(EngineA.FormatHudLine().find("SIM step") != std::string::npos, "hud line names SIM");
    Expect(EngineA.FormatStatusText().find("not a finished simulation game") != std::string::npos, "status keeps claim limit");
    Expect(OUSimCore::ClaimLimit().find("not a physical experiment") != std::string::npos, "claim limit is bounded");

    // Pump with large dt should clamp substeps.
    OUSimCore::Engine PumpEngine(Cfg);
    SimCounters PumpCounters;
    Expect(PumpEngine.Register(Critical, &SimCriticalTick, &PumpCounters), "register pump critical");
    const int Substeps = PumpEngine.Pump(1.0f); // 10 steps of debt, clamp to 4
    Expect(Substeps == 4, "pump clamps to MaxSubstepsPerPump");
    Expect(PumpCounters.CriticalRuns == 4, "clamped pump still runs critical");
    Expect(PumpEngine.GetTelemetry().ClampedSubsteps >= 1, "clamp is recorded");

    // Deterministic budget skip via FakeSystemCostMicros (no wall clock).
    OUSimCore::Config BudgetCfg = Cfg;
    BudgetCfg.SoftBudgetMicros = 5.0;
    BudgetCfg.FakeSystemCostMicros = 10.0; // critical spends 10 → over budget; background skips
    OUSimCore::Engine BudgetEngine(BudgetCfg);
    SimCounters BudgetCounters;
    Expect(BudgetEngine.Register(Critical, &SimCriticalTick, &BudgetCounters), "register budget critical");
    Expect(BudgetEngine.Register(Background, &SimBackgroundTick, &BudgetCounters), "register budget background");
    BudgetEngine.Step(4);
    Expect(BudgetCounters.CriticalRuns == 4, "budget path still runs critical");
    Expect(BudgetCounters.BackgroundRuns == 0, "budget-aware background is skipped deterministically");
    Expect(BudgetEngine.GetTelemetry().SystemsSkippedBudget >= 2, "budget skips are counted");
    Expect(BudgetEngine.GetTelemetry().BudgetOverruns >= 1, "budget overrun is recorded");
    // Fingerprint stays cadence-based even when budget skips execution.
    Expect(BudgetEngine.GetTelemetry().Fingerprint == EngineA.GetTelemetry().Fingerprint,
           "budget skips do not change schedule fingerprint");

    const auto Stats = EngineA.GetSystemStats();
    Expect(Stats.size() == 2, "system stats lists both registrations");
}

struct BatchCounters
{
    int EnvRuns = 0;
    int BuilderRuns = 0;
    int TwinRuns = 0;
};

void SimEnvLaneTick(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    ++static_cast<BatchCounters*>(UserData)->EnvRuns;
}

void SimBuilderLaneTick(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    ++static_cast<BatchCounters*>(UserData)->BuilderRuns;
}

void SimTwinLaneTick(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    ++static_cast<BatchCounters*>(UserData)->TwinRuns;
}

void TestSimBatches()
{
    std::vector<OUSimBatch::DescView> Views;
    OUSimBatch::DescView Twin;
    Twin.Id = "twin.contact";
    Twin.PriorityBand = OUSimCore::Priority::High;
    Twin.PeriodSteps = 1;
    Twin.AffinityBand = OUSimCore::Affinity::GameThread;
    Twin.Lane = OUSimCore::LaneSerial;
    Views.push_back(Twin);

    OUSimBatch::DescView Env;
    Env.Id = "env.passive";
    Env.PriorityBand = OUSimCore::Priority::High;
    Env.PeriodSteps = 1;
    Env.AffinityBand = OUSimCore::Affinity::Independent;
    Env.Lane = OUSimCore::LaneEnv;
    Views.push_back(Env);

    OUSimBatch::DescView Builder;
    Builder.Id = "builder.agent";
    Builder.PriorityBand = OUSimCore::Priority::High;
    Builder.PeriodSteps = 1;
    Builder.AffinityBand = OUSimCore::Affinity::Independent;
    Builder.Lane = OUSimCore::LaneBuilder;
    Views.push_back(Builder);

    const OUSimBatch::Plan Plan = OUSimBatch::BuildPlan(Views, 1);
    Expect(Plan.WaveCount == 2, "serial wave then independent wave");
    Expect(Plan.SerialEligible == 1, "twin is serial eligible");
    Expect(Plan.IndependentEligible == 2, "env+builder independent");
    Expect(Plan.MaxParallelWidth == 2, "two distinct lanes → width 2");
    Expect(Plan.Waves[0].bParallel == false, "first wave is GameThread serial");
    Expect(Plan.Waves[0].Members.size() == 1 && std::string(Plan.Waves[0].Members[0].Id) == "twin.contact",
           "serial wave is twin");
    Expect(Plan.Waves[1].bParallel == true && Plan.Waves[1].ParallelWidth == 2, "independent wave is parallel");
    Expect(OUSimBatch::FormatInsightsMarker(Plan.Waves[1]).find("OUSim/Parallel") != std::string::npos,
           "insights marker names Parallel");
    Expect(OUSimBatch::ClaimLimit().find("not a physical experiment") != std::string::npos, "batch claim limit");
    Expect(OUSimBatch::ParallelBudgetChargeMicros(2, 10.0) == 10.0, "parallel wave charges max-lane once");

    // Engine path: Independent lanes share a budget wave so both run under a tight budget.
    OUSimCore::Config Cfg;
    Cfg.FixedDtSeconds = 0.1f;
    Cfg.SoftBudgetMicros = 15.0;
    Cfg.FakeSystemCostMicros = 10.0;
    Cfg.Seed = 7;
    OUSimCore::Engine Engine(Cfg);
    BatchCounters Counters;

    OUSimCore::SystemDesc TwinDesc;
    TwinDesc.Id = "twin.contact";
    TwinDesc.PriorityBand = OUSimCore::Priority::High;
    TwinDesc.PeriodSteps = 1;
    TwinDesc.bRespectBudget = false;
    TwinDesc.AffinityBand = OUSimCore::Affinity::GameThread;

    OUSimCore::SystemDesc EnvDesc;
    EnvDesc.Id = "env.passive";
    EnvDesc.PriorityBand = OUSimCore::Priority::Normal;
    EnvDesc.PeriodSteps = 1;
    EnvDesc.bRespectBudget = true;
    EnvDesc.AffinityBand = OUSimCore::Affinity::Independent;
    EnvDesc.Lane = OUSimCore::LaneEnv;

    OUSimCore::SystemDesc BuilderDesc;
    BuilderDesc.Id = "builder.agent";
    BuilderDesc.PriorityBand = OUSimCore::Priority::Normal;
    BuilderDesc.PeriodSteps = 1;
    BuilderDesc.bRespectBudget = true;
    BuilderDesc.AffinityBand = OUSimCore::Affinity::Independent;
    BuilderDesc.Lane = OUSimCore::LaneBuilder;

    Expect(Engine.Register(TwinDesc, &SimTwinLaneTick, &Counters), "register twin");
    Expect(Engine.Register(EnvDesc, &SimEnvLaneTick, &Counters), "register env");
    Expect(Engine.Register(BuilderDesc, &SimBuilderLaneTick, &Counters), "register builder");
    Engine.Step(1);
    Expect(Counters.TwinRuns == 1, "GameThread twin runs");
    Expect(Counters.EnvRuns == 1 && Counters.BuilderRuns == 1, "Independent lanes both run in one budget wave");
    Expect(Engine.GetTelemetry().LastMaxParallelWidth == 2, "telemetry records parallel width");
    Expect(Engine.FormatHudLine().find("batch=") != std::string::npos, "hud includes batch");
    Expect(Engine.FormatBatchStatusText().find("SIM BATCHES") != std::string::npos, "batch status text");
}

void TestSimPerf()
{
    const OUSimPerf::Envelope Play = OUSimPerf::StressGrid(OUSimPerf::DefaultPlayGridDim);
    Expect(Play.TileCount == 9, "3x3 play grid has 9 tiles");
    Expect(Play.StreamCandidates >= 1, "play grid has stream candidates");
    Expect(Play.BatchWaves >= 1, "stress registers batch waves");

    const OUSimPerf::Envelope StressA = OUSimPerf::StressGrid(OUSimPerf::StressGridDimA);
    Expect(StressA.TileCount == 25, "5x5 stress has 25 tiles");
    Expect(StressA.StreamCandidates > Play.StreamCandidates, "larger grid streams more near/mid tiles");

    const OUSimPerf::Envelope StressB = OUSimPerf::StressGrid(OUSimPerf::StressGridDimB);
    Expect(StressB.TileCount == 49, "7x7 stress has 49 tiles");
    Expect(StressB.FarCount >= 1, "7x7 has Far tiles from center focus");

    const OUSimPerf::Report Report = OUSimPerf::BuildDefaultReport();
    Expect(Report.Envelopes.size() == 3, "default report has 3 envelopes");
    Expect(Report.StatusText.find("SIM PERF ENVELOPES") != std::string::npos, "status names envelopes");
    Expect(OUSimPerf::FormatHudLine(Play).find("PERF") != std::string::npos, "perf hud line");
    Expect(OUSimPerf::ClaimLimit().find("not a physical experiment") != std::string::npos, "perf claim limit");

    OUSimCore::Telemetry Tele;
    Tele.StepIndex = 12;
    Tele.Fingerprint = 0xabcull;
    Tele.LastBatchWaves = 2;
    Tele.LastMaxParallelWidth = 2;
    Tele.LastInsightsMarker = "OUSim/Parallel/w2/n2";
    const std::string Packaged = OUSimPerf::FormatPackagedTelemetry(Tele, nullptr, nullptr);
    Expect(Packaged.find("PACKAGED SIM TELEMETRY") != std::string::npos, "packaged telemetry header");
    Expect(Packaged.find("marker=OUSim/Parallel") != std::string::npos, "packaged telemetry keeps insights marker");
}

void TestFieldModels()
{
    const auto Fixtures = OUFieldModel::DefaultFixtures();
    Expect(Fixtures.size() >= 5, "default field fixtures present");

    const OUFieldModel::Snapshot Soft = OUFieldModel::BuildSnapshot(
        0, 1, false, 0.f, OUFlight::Band::Surface, 10.f);
    Expect(Soft.SoftGround.bContaminantCandidate, "basin tile is soft-ground fixture");
    Expect(Soft.SoftGround.SettleMeters > 0.f, "soft settle meters > 0");
    Expect(Soft.SurveyMode == OUFieldModel::AerialSurveyMode::None, "ground has no aerial mode");

    const OUFieldModel::Snapshot Orbit = OUFieldModel::BuildSnapshot(
        1, 1, true, 1500.f, OUFlight::Band::SurveyOrbit, 65.f);
    Expect(Orbit.SurveyMode == OUFieldModel::AerialSurveyMode::OrbitStack, "orbit band → OrbitStack");
    Expect(Orbit.EffectivePassBonus >= 2, "orbit stacks pass bonus");
    Expect(Orbit.Atmosphere.DensityRatio < 1.f, "altitude lowers density label");
    Expect(OUFieldModel::FormatParamsTable(Orbit).find("sampling.groundNoise=") != std::string::npos,
           "params table lists sampling knobs");
    Expect(OUFieldModel::FormatHudLine(Orbit).find("FIELD") != std::string::npos, "hud names FIELD");
    Expect(OUFieldModel::ClaimLimit().find("not a physical experiment") != std::string::npos, "field claim limit");

    OUSampling::Context Ctx;
    Ctx.PlatformKind = OUSampling::Platform::AerialSkim;
    Ctx.AltitudeMeters = 1500.f;
    Ctx.PriorPassCount = 0;
    Ctx.TileX = 1;
    Ctx.TileY = 1;
    Ctx.SessionSeconds = 65.f;
    OUFieldModel::EnrichSamplingContext(Ctx, Orbit);
    Expect(Ctx.PriorPassCount == 0, "enrich leaves PriorPassCount for persistence");
    Expect(Ctx.AerialPassBonus == Orbit.EffectivePassBonus, "enrich sets one-shot AerialPassBonus");
    Expect(Ctx.bHasDetailLayer, "orbit/detail modes mark detail layer");
    const OUSampling::Quality Q = OUSampling::Evaluate(Ctx);
    Expect(Q.PassCount == 1, "evaluate PassCount is visit count only");

    // Soft settle in FIELD params matches twin SoftGroundSettleForTile.
    Expect(std::fabs(Soft.SoftGround.SettleMeters - OUSampling::SoftGroundSettleForTile(0, 1)) < 0.001f,
           "field soft settle matches SoftGroundSettleForTile");
    const OUFieldModel::Snapshot SoftLow = OUFieldModel::BuildSnapshot(
        0, 2, false, 0.f, OUFlight::Band::Surface, 10.f);
    Expect(std::fabs(SoftLow.SoftGround.SettleMeters - OUSampling::SoftGroundSettleForTile(0, 2)) < 0.001f,
           "low-relief soft settle matches twin");

    // Surface band can label ReconSkim, but GroundWalk (<50 m) must not get aerial pass credit.
    const OUFieldModel::Snapshot Hover = OUFieldModel::BuildSnapshot(
        1, 1, true, 20.f, OUFlight::Band::Surface, 65.f);
    Expect(Hover.SurveyMode == OUFieldModel::AerialSurveyMode::ReconSkim, "surface piloting labels ReconSkim");
    Expect(Hover.EffectivePassBonus >= 1, "recon skim still reports pass bonus in FIELD");
    OUSampling::Context HoverCtx;
    HoverCtx.PlatformKind = OUSampling::ClassifyPlatform(true, 20.f);
    Expect(HoverCtx.PlatformKind == OUSampling::Platform::GroundWalk, "hover below 50 m is GroundWalk");
    HoverCtx.PriorPassCount = 0;
    HoverCtx.AltitudeMeters = 20.f;
    HoverCtx.TileX = 1;
    HoverCtx.TileY = 1;
    HoverCtx.SessionSeconds = 65.f;
    OUFieldModel::EnrichSamplingContext(HoverCtx, Hover);
    Expect(HoverCtx.AerialPassBonus == 0, "GroundWalk does not receive AerialPassBonus");
}

void TestSpatialInterest()
{
    const OUInterest::Focus Focus = OUInterest::MakeFocus(1, 1, true);
    Expect(OUInterest::TileDistance(0, 0, 2, 1) == 2, "chebyshev distance");
    Expect(OUInterest::ClassifyDistance(0) == OUInterest::Band::Near, "d0 is Near");
    Expect(OUInterest::ClassifyDistance(1) == OUInterest::Band::Near, "d1 is Near");
    Expect(OUInterest::ClassifyDistance(2) == OUInterest::Band::Mid, "d2 is Mid");
    Expect(OUInterest::ClassifyDistance(3) == OUInterest::Band::Far, "d3 is Far");
    Expect(OUInterest::MeshModeForBand(OUInterest::Band::Near) == OUInterest::MeshMode::DualContouring, "near mesh DualContouring");
    Expect(OUInterest::MeshModeForBand(OUInterest::Band::Mid) == OUInterest::MeshMode::SurfaceNets, "mid mesh SurfaceNets");
    Expect(OUInterest::MeshModeForBand(OUInterest::Band::Far) == OUInterest::MeshMode::Deferred, "far mesh Deferred");

    const OUInterest::Snapshot Snap = OUInterest::BuildSnapshot(Focus, 3);
    Expect(Snap.Plans.size() == 9, "3x3 grid plans");
    Expect(Snap.NearCount >= 1, "focus neighborhood has Near tiles");
    Expect(Snap.StreamCandidates == Snap.NearCount + Snap.MidCount, "stream = near+mid");
    Expect(OUInterest::FormatHudLine(Snap).find("LOD") != std::string::npos, "hud names LOD");
    Expect(OUInterest::ClaimLimit().find("not a physical experiment") != std::string::npos, "interest claim limit");

    const OUInterest::TilePlan NearCorner = OUInterest::PlanTile(0, 0, Focus);
    // Focus 1,1 → tile 0,0 distance 1 → Near on 3x3
    Expect(NearCorner.InterestBand == OUInterest::Band::Near, "corner adjacent to center focus is Near");
    const OUInterest::TilePlan MidPlan = OUInterest::PlanTile(0, 0, OUInterest::MakeFocus(2, 2, true));
    Expect(MidPlan.InterestBand == OUInterest::Band::Mid, "d2 from opposite focus is Mid");
    Expect(MidPlan.bStream, "mid tiles stream");
    const OUInterest::TilePlan FarPlan = OUInterest::PlanTile(0, 0, OUInterest::MakeFocus(4, 4, true));
    Expect(FarPlan.InterestBand == OUInterest::Band::Far, "d4 is Far");
    Expect(!FarPlan.bStream, "far tiles do not stream");
}

void TestTwinSimIntegration()
{
    const std::vector<float> Heights = {10.f, 12.f, 14.f, 16.f};
    const OUWorldTwin::Heightfield Field =
        OUWorldTwin::MakeHeightfield(0, 0, 2, 0.f, 0.f, 10.f, 10.f, 2.f, Heights);
    const OUWorldTwin::ContactPrediction Contact =
        OUWorldTwin::PredictContact(Field, 5.f, 5.f, 0.25f, 0.18f);
    Expect(Contact.bValid, "soft contact is valid for twin-sim tag");

    OUSimCore::Telemetry Tele;
    Tele.StepIndex = 120;
    Tele.SimTimeSeconds = 2.0;
    Tele.Fingerprint = 0xabcdu;
    const OUTwinSim::TaggedContact Tagged =
        OUTwinSim::TagContact(Contact, 1, 2, true, Tele);
    Expect(Tagged.SimStep == 120, "tag keeps sim step");
    Expect(Tagged.bSoftGround, "tag keeps soft-ground flag");
    Expect(Tagged.SimFingerprint == 0xabcdu, "tag keeps fingerprint");
    Expect(OUTwinSim::FormatAuditDetail(Tagged).find("simStep=120") != std::string::npos, "audit detail names sim step");
    Expect(OUTwinSim::FormatAuditDetail(Tagged).find("fp=") != std::string::npos, "audit detail names fingerprint");
    Expect(OUTwinSim::FormatProbeSettleLabel(123.f, Tele).find("sim step 120") != std::string::npos, "probe label names sim step");
    Expect(OUTwinSim::ClaimLimit().find("not a physical experiment") != std::string::npos, "twin-sim claim limit");

    FixedClock Clock;
    OULogic::SurveySession Session(&Clock, "twin-sim-test");
    const std::vector<OULogic::Line> Lines =
        Session.NoteTwinSimContact(OUTwinSim::FormatAuditDetail(Tagged), OUTwinSim::FingerprintHex(Tagged.SimFingerprint));
    Expect(!Lines.empty(), "NoteTwinSimContact speaks");
    Expect(Session.Audit().size() >= 1, "twin sim writes audit");
    Expect(Session.Audit().back().Action == "twin_sim", "audit action is twin_sim");
    Expect(Session.Audit().back().Fingerprint == OUTwinSim::FingerprintHex(Tagged.SimFingerprint), "audit stores fingerprint");

    // Docked craft regen under fixed sim dt (STEP 2 optional coast/pad regen).
    OUFlight::CraftState Craft = OUFlight::MakeDefault();
    Craft.bPiloting = false;
    Craft.Propellant = 10.f;
    std::string Message;
    const float Before = Craft.Propellant;
    OUFlight::TickFlight(Craft, 1.f, 0.f, 0.f, false, 0.f, Message);
    Expect(Craft.Propellant > Before, "docked fixed-step regen increases propellant");
}

void TestSiPhysics()
{
    Expect(std::fabs(OUPhysics::StandardGravityMetersPerSecond2 - 9.80665f) < 1.0e-6f, "standard gravity is 9.80665");
    Expect(std::fabs(OUPhysics::StandardGravityCmPerSecond2 - 980.665f) < 1.0e-3f, "Unreal gravity matches SI");
    Expect(std::fabs(OUPhysics::JumpTakeoffSpeedMps() - std::sqrt(2.f * 9.80665f * 0.40f)) < 1.0e-4f, "jump speed matches 0.40 m hop");
    Expect(OUPhysics::PreferredWalkSpeedMps > 1.3f && OUPhysics::PreferredWalkSpeedMps < 1.5f, "walk speed is preferred gait");
    Expect(OUPhysics::RecreationalJogSpeedMps > OUPhysics::PreferredWalkSpeedMps, "jog is faster than walk");

    const OUPhysics::AtmosphereSample Sea = OUPhysics::SampleIsa(0.f);
    Expect(std::fabs(Sea.TemperatureK - 288.15f) < 0.01f, "ISA sea-level temperature");
    Expect(std::fabs(Sea.PressurePa - 101325.f) < 1.f, "ISA sea-level pressure");
    Expect(std::fabs(Sea.DensityKgPerM3 - 1.225f) < 0.002f, "ISA sea-level density near 1.225");
    Expect(std::fabs(Sea.DensityRatio - 1.f) < 0.002f, "sea-level density ratio is 1");

    const OUPhysics::AtmosphereSample High = OUPhysics::SampleIsa(1500.f);
    Expect(High.TemperatureK < Sea.TemperatureK, "ISA temperature falls with altitude");
    Expect(High.PressurePa < Sea.PressurePa, "ISA pressure falls with altitude");
    Expect(High.DensityRatio < 0.90f && High.DensityRatio > 0.80f, "ISA 1500 m density ratio is about 0.86");
    Expect(OUFlight::AtmosphereDensityRatio(1500.f) < OUFlight::AtmosphereDensityRatio(100.f), "flight density uses ISA");

    OUPhysics::RigidBody Vacuum = OUPhysics::MakeDefaultProbe(10.f);
    Vacuum.DragCoefficient = 0.f;
    Vacuum.ReferenceAreaM2 = 0.f;
    const float Dt = 1.f / 60.f;
    for (int I = 0; I < 60; ++I)
    {
        OUPhysics::StepRigidBody(Vacuum, Dt, OUPhysics::Vec3{}, 0.f);
    }
    const float ExpectedZ = 10.f - 0.5f * OUPhysics::StandardGravityMetersPerSecond2 * 1.f * 1.f;
    // Semi-implicit Euler sits near the continuous 1/2 g t^2 after 1 s.
    Expect(std::fabs(Vacuum.PositionM.Z - ExpectedZ) < 0.15f, "1 s vacuum drop is near 1/2 g t^2");
    Expect(std::fabs(Vacuum.VelocityMps.Z + OUPhysics::StandardGravityMetersPerSecond2) < 0.05f, "1 s free-fall speed is g");

    OUPhysics::RigidBody Probe = OUPhysics::MakeDefaultProbe(40.f);
    const OUPhysics::AtmosphereSample Air = OUPhysics::SampleIsa(40.f);
    for (int I = 0; I < 600; ++I)
    {
        OUPhysics::StepRigidBody(Probe, Dt, OUPhysics::Vec3{}, Air.DensityKgPerM3);
    }
    const float Terminal = OUPhysics::TerminalSpeedMps(
        Probe.MassKg, Air.DensityKgPerM3, Probe.DragCoefficient, Probe.ReferenceAreaM2);
    Expect(Terminal > 20.f, "probe terminal speed is tens of m/s");
    Expect(std::fabs(-Probe.VelocityMps.Z - Terminal) / Terminal < 0.08f, "probe approaches quadratic-drag terminal speed");

    OUPhysics::RigidBody Bounce = OUPhysics::MakeDefaultProbe(0.09f);
    Bounce.VelocityMps.Z = -4.f;
    Bounce.VelocityMps.X = 2.f;
    Expect(OUPhysics::ResolveHorizontalContact(Bounce, 0.f, OUPhysics::ContactMaterial{}), "contact resolves on the plane");
    Expect(Bounce.PositionM.Z >= OUPhysics::ProbeRadiusM - 1.0e-4f, "contact places center at radius");
    Expect(Bounce.VelocityMps.Z > 0.f, "restitution reverses downward speed");
    Expect(Bounce.VelocityMps.Z < 4.f * OUPhysics::ProbeRestitution + 0.05f, "rebound speed follows restitution");
    Expect(Bounce.VelocityMps.X < 2.f, "kinetic friction slows tangential speed");

    OUPhysics::CraftBody Craft = OUPhysics::MakeDefaultCraft();
    Craft.Body.PositionM.Z = 20.f;
    OUPhysics::CraftCommand Hover;
    Hover.bAltitudeHold = true;
    Hover.bPropellantAvailable = true;
    const float StartZ = Craft.Body.PositionM.Z;
    for (int I = 0; I < 60; ++I)
    {
        OUPhysics::StepCraft(Craft, Hover, Craft.Body.PositionM.Z, Dt);
    }
    Expect(std::fabs(Craft.Body.PositionM.Z - StartZ) < 0.20f, "altitude-hold hover stays near start height");
    Expect(std::fabs(Craft.Body.VelocityMps.Z) < 0.15f, "altitude-hold hover does not keep climbing");
    Expect(std::fabs(Craft.LastThrustNewtons - OUPhysics::CraftMassKg * OUPhysics::StandardGravityMetersPerSecond2) < 20.f,
           "hover thrust cancels weight");

    OUPhysics::CraftBody Translate = OUPhysics::MakeDefaultCraft();
    Translate.Body.PositionM.Z = 20.f;
    OUPhysics::CraftCommand Cruise = Hover;
    Cruise.Forward = 1.f;
    const float TranslateStartZ = Translate.Body.PositionM.Z;
    for (int I = 0; I < 60; ++I)
    {
        OUPhysics::StepCraft(Translate, Cruise, Translate.Body.PositionM.Z, Dt);
    }
    Expect(Translate.Body.PositionM.X > 1.f, "forward thrust translates the craft");
    Expect(std::fabs(Translate.Body.PositionM.Z - TranslateStartZ) < 0.35f, "hover collective holds altitude while translating");

    OUPhysics::CraftBody LookDown = OUPhysics::MakeDefaultCraft();
    LookDown.Body.PositionM.Z = 20.f;
    OUPhysics::CraftCommand TerrainLook = Cruise;
    TerrainLook.PitchDegrees = -45.f;
    const float LookStartZ = LookDown.Body.PositionM.Z;
    for (int I = 0; I < 60; ++I)
    {
        OUPhysics::StepCraft(LookDown, TerrainLook, LookDown.Body.PositionM.Z, Dt);
    }
    Expect(LookDown.Body.PositionM.X > 1.f, "looking down still translates in the yaw plane");
    Expect(std::fabs(LookDown.Body.PositionM.Z - LookStartZ) < 0.35f, "camera pitch does not sink altitude-hold");

    OUPhysics::CraftBody Fall = OUPhysics::MakeDefaultCraft();
    Fall.Body.PositionM.Z = 30.f;
    OUPhysics::CraftCommand Dead;
    Dead.bAltitudeHold = false;
    Dead.bPropellantAvailable = false;
    for (int I = 0; I < 30; ++I)
    {
        OUPhysics::StepCraft(Fall, Dead, Fall.Body.PositionM.Z, Dt);
    }
    Expect(Fall.Body.VelocityMps.Z < -3.f, "unpowered craft falls under gravity");
    Expect(Fall.Body.PositionM.Z < 30.f, "unpowered craft loses altitude");

    OUPhysics::CraftBody Descend = OUPhysics::MakeDefaultCraft();
    Descend.Body.PositionM.Z = 25.f;
    OUPhysics::CraftCommand Down;
    Down.bAltitudeHold = false;
    Down.bPropellantAvailable = true;
    Down.Vertical = -1.f;
    for (int I = 0; I < 30; ++I)
    {
        OUPhysics::StepCraft(Descend, Down, Descend.Body.PositionM.Z, Dt);
    }
    Expect(Descend.Body.VelocityMps.Z < -2.f, "full descend loses altitude");
    Expect(Descend.Body.VelocityMps.Z > -8.f, "descend is collective reduction, not inverted 3 g thrust");
    Expect(Descend.LastThrustNewtons < OUPhysics::CraftMassKg * 2.f, "full descend collective is near zero");
    Expect(OUPhysics::CraftBurnFraction(Descend, Down) < 0.05f, "full descend burn fraction follows near-zero collective");
    Expect(OUPhysics::CraftBurnFraction(Craft, Hover) > 0.40f, "hover burn fraction follows weight-canceling thrust");
    Expect(OUPhysics::CraftBurnFraction(Craft, Hover) < 0.60f, "hover burn is about half of max T/W 2.00");

    OUPhysics::Vec3 Slide{4.f, 0.f, 0.f};
    OUPhysics::ApplyKineticFriction(Slide, 0.20f, OUPhysics::CompactedSoilKineticFriction);
    Expect(Slide.X < 4.f, "kinetic friction slows ground slide");
    Expect(Slide.X > 2.5f, "0.20 s of soil friction does not instantly stop 4 m/s");
    Expect(OUPhysics::FormatStatusText().find("hover command T/W 1.00") != std::string::npos,
           "status reports commanded hover T/W");
    Expect(OUPhysics::FormatStatusText().find("hover reserve T/W") != std::string::npos,
           "status reports hover reserve T/W");

    Expect(OUPhysics::FormatHudLine(Sea, 0.f, false).find("PHYS") != std::string::npos, "physics HUD names PHYS");
    Expect(OUPhysics::FormatStatusText().find("SI PHYSICS KERNEL") != std::string::npos, "status names SI kernel");
    Expect(OUPhysics::ClaimLimit().find("not a physical experiment") != std::string::npos, "physics claim stays bounded");

    const OUPhysics::GravitySample PadG = OUPhysics::SampleLocalGravity(0.f, 0.f);
    Expect(std::fabs(PadG.LocalMps2 - 9.80665f) < 1.0e-5f, "pad local g matches standard gravity");
    const OUPhysics::GravitySample HighG = OUPhysics::SampleLocalGravity(1500.f, 0.f);
    Expect(HighG.LocalMps2 < PadG.LocalMps2, "inverse-square g falls with altitude");
    Expect(HighG.LocalMps2 > 9.80f, "1500 m local g stays near Earth surface g");
    const OUPhysics::GravitySample TerrainG = OUPhysics::SampleLocalGravity(0.f, 10.f);
    Expect(TerrainG.BouguerMps2 > 0.f, "Bouguer plate adds attraction for positive terrain height");
    Expect(TerrainG.LocalMps2 > PadG.LocalMps2, "local g rises on a 10 m crust plate");

    const OUPhysics::OrbitalState SurveyOrbit = OUPhysics::SampleOrbit(1500.f, 20.f);
    Expect(SurveyOrbit.CircularSpeedMps > 7800.f && SurveyOrbit.CircularSpeedMps < 7920.f,
           "circular speed near Earth is about 7.9 km/s");
    Expect(!SurveyOrbit.bOrbital, "survey-craft 20 m/s is not orbital");
    const OUPhysics::OrbitalState Leo = OUPhysics::SampleOrbit(400000.f, 7670.f);
    Expect(Leo.bOrbital, "7.67 km/s at 400 km is a bound circular-class orbit");

    const OUPhysics::AtmosphereSample Strat = OUPhysics::SampleIsa(25000.f);
    Expect(Strat.TemperatureK > 216.65f, "ISA temperature rises above 20 km");
    const OUPhysics::ReentrySample SurveyRe = OUPhysics::SampleReentry(1500.f, 20.f, OUPhysics::ProbeRadiusM);
    Expect(!SurveyRe.bInCorridor, "survey altitudes are outside the reentry corridor");
    const float NasaQw = OUPhysics::SuttonGravesHeatFluxWPerM2(3.1459e-4f, 3535.f, 1.f);
    Expect(std::fabs(NasaQw - 136447.f) / 136447.f < 0.01f,
           "Sutton-Graves SI constant matches the NASA TFAWS shuttle example");
    const OUPhysics::ReentrySample Hot = OUPhysics::SampleReentry(80000.f, 7500.f, OUPhysics::ProbeRadiusM);
    Expect(Hot.bInCorridor, "80 km at 7.5 km/s is inside the labeled reentry corridor");
    Expect(Hot.HeatFluxWPerM2 > 1.0e3f && Hot.HeatFluxWPerM2 < 1.0e7f,
           "Sutton-Graves heating at reentry speed is in a physical W/m^2 band");
    Expect(Hot.Mach > 5.f, "reentry diagnostic is hypersonic");

    const OUPhysics::InertiaTensor ProbeI = OUPhysics::ProbeInertia();
    const OUPhysics::InertiaTensor SolidI = OUPhysics::SolidSphereInertia(OUPhysics::ProbeMassKg, OUPhysics::ProbeRadiusM);
    Expect(ProbeI.Ixx > SolidI.Ixx, "aluminium shell inertia exceeds a solid sphere of the same mass and radius");
    Expect(OUPhysics::ProbeInnerRadiusM() > 0.08f && OUPhysics::ProbeInnerRadiusM() < 0.10f,
           "2.50 kg aluminium shell at 0.10 m outer radius is hollow");
    const OUPhysics::InertiaTensor CraftI = OUPhysics::CraftInertia();
    Expect(CraftI.Ixx > CraftI.Izz, "craft pitch inertia exceeds yaw inertia for a slender VTOL cylinder");
    OUPhysics::RigidBody Spinner = OUPhysics::MakeDefaultProbe(1.f);
    OUPhysics::StepAngular(Spinner, OUPhysics::Vec3{0.f, 0.f, ProbeI.Izz}, 0.5f);
    Expect(std::fabs(Spinner.AngularVelocityRadps.Z - 0.5f) < 1.0e-4f, "angular step uses Izz");

    OUPhysics::SoilProfile Uniform = OUPhysics::CompactedSoilProfile();
    Uniform.DepthStiffeningPerM = 0.f;
    const float Area = OUPhysics::SphereReferenceAreaM2(OUPhysics::ProbeRadiusM);
    const float LoadN = OUPhysics::ProbeMassKg * OUPhysics::StandardGravityMetersPerSecond2;
    const OUPhysics::SoilFeResult Analytic = OUPhysics::SolveSoilColumn(Uniform, LoadN, Area);
    const float Moed = OUPhysics::ConstrainedModulusPa(Uniform.YoungsModulusPa, Uniform.PoissonRatio);
    const float ExpectedSettle = LoadN * Uniform.ColumnDepthM / (Area * Moed);
    Expect(std::fabs(Analytic.SettlementM - ExpectedSettle) / ExpectedSettle < 0.02f,
           "uniform 1-D FE column matches F H / (A E_oed)");
    const OUPhysics::SoilFeResult CompactedFe = OUPhysics::SolveSoilColumn(
        OUPhysics::CompactedSoilProfile(), LoadN, Area);
    const OUPhysics::SoilFeResult SoftFe = OUPhysics::SolveSoilColumn(
        OUPhysics::SoftSoilProfile(0.72f, 0.58f), LoadN, Area);
    Expect(SoftFe.SettlementM > CompactedFe.SettlementM, "soft soil settles more than compacted fill");
    Expect(CompactedFe.SettlementM < 0.001f, "probe FE settle on compacted fill is millimetres, not 18 cm");

    OUPhysics::RigidBody SoilHit = OUPhysics::MakeDefaultProbe(0.09f);
    SoilHit.VelocityMps.Z = -3.f;
    Expect(OUPhysics::ResolveSoilContact(SoilHit, 0.f, OUPhysics::CompactedSoilProfile(), 1.f / 60.f),
           "FE soil contact resolves on the column");
    Expect(SoilHit.PositionM.Z < OUPhysics::ProbeRadiusM, "FE settle places the probe slightly below the rigid radius");
    Expect(SoilHit.VelocityMps.Z > 0.f, "soil restitution reverses downward speed");
    Expect(SoilHit.VelocityMps.Z < 3.f * OUPhysics::ProbeRestitution + 0.05f,
           "soil rebound follows restitution, not a spring impulse");

    const OUPhysics::SoilFe3dResult Compacted3d = OUPhysics::SolveSoilContinuum3d(
        OUPhysics::CompactedSoilProfile(), LoadN, Area);
    const OUPhysics::SoilFe3dResult Soft3d = OUPhysics::SolveSoilContinuum3d(
        OUPhysics::SoftSoilProfile(0.72f, 0.58f), LoadN, Area);
    Expect(Compacted3d.bConverged, "3-D hex8 soil CG converges for compacted fill");
    Expect(!Compacted3d.bUsedColumnFallback, "converged 3-D solve does not fall back to the 1-D column");
    Expect(Compacted3d.DofCount == (OUPhysics::SoilMeshNx + 1) * (OUPhysics::SoilMeshNy + 1)
            * (OUPhysics::SoilMeshNz + 1) * 3,
           "3-D mesh DOF count matches the inspectable hex8 grid");
    Expect(Compacted3d.SettlementM > 0.f, "3-D continuum settles under probe weight");
    Expect(Compacted3d.SettlementM < 0.001f, "3-D compacted settle stays millimetre-scale, not 18 cm");
    Expect(Soft3d.bConverged && Soft3d.SettlementM > Compacted3d.SettlementM,
           "soft 3-D soil settles more than compacted fill");
    Expect(OUPhysics::SolveSoilColumn(OUPhysics::CompactedSoilProfile(), LoadN, Area).SettlementM > 0.f,
           "1-D column remains the inspectable fallback");
    const OUPhysics::SoilFe3dResult ContactFe = OUPhysics::SolveSoilContact(
        OUPhysics::CompactedSoilProfile(), LoadN, Area);
    Expect(ContactFe.SettlementM > 0.f, "contact solve publishes a positive FE settlement");

    const OUPhysics::ThirdBodySample Tide = OUPhysics::SampleThirdBodyGravity(0.f);
    Expect(Tide.MoonTideMps2 > 9.0e-7f && Tide.MoonTideMps2 < 1.3e-6f,
           "Moon tide at Earth surface is about 1.1e-6 m/s^2");
    Expect(Tide.SunTideMps2 > 4.0e-7f && Tide.SunTideMps2 < 6.0e-7f,
           "Sun tide at Earth surface is about 5e-7 m/s^2");
    Expect(Tide.SunAccelMps2 > Tide.MoonAccelMps2, "solar pull exceeds lunar pull at Earth");

    const OUPhysics::ReentryFlight Flown = OUPhysics::FlyDefaultProbeReentry();
    Expect(Flown.bReachedSurface, "diagnostic probe reentry reaches the surface");
    Expect(Flown.PeakHeatFluxWPerM2 > 1.0e5f, "flown reentry peak Sutton-Graves heat is hypersonic-class");
    Expect(Flown.PeakMach > 5.f, "flown reentry is hypersonic");
    Expect(Flown.PeakDecelerationMps2 > 20.f, "flown reentry produces a labeled aerodynamic deceleration");
    Expect(Flown.TimeS > 10.f && Flown.TimeS < 900.f, "flown reentry duration stays inside the diagnostic window");

    const OUPhysics::FallHazardSample Drop = OUPhysics::SampleFallHazard(OUPhysics::SurveyFallHeightM);
    Expect(std::fabs(Drop.ReadinessDamage - OUHealth::FallDamage) < 0.05f,
           "20 m survey fall maps to the labeled 35 readiness cost");
    Expect(Drop.KineticEnergyJ > 10000.f, "80 kg explorer at 20 m carries tens of kilojoules");
    const OUPhysics::FallHazardSample Hop = OUPhysics::SampleFallHazard(OUPhysics::RecreationalJumpHeightM);
    Expect(Hop.ReadinessDamage < 2.f, "0.40 m hop kinetic energy is a small readiness cost");

    float Acc = 0.f;
    Expect(OUPhysics::ConsumePawnFixedSteps(Acc, 1.f / 30.f) == 2, "30 fps frame consumes two 60 Hz pawn steps");
    Expect(OUPhysics::ConsumePawnFixedSteps(Acc, 1.f / 144.f) == 0, "144 fps frame can consume zero 60 Hz steps");
    Expect(Acc > 0.f, "unused frame time stays in the 60 Hz accumulator");
    Expect(OUPhysics::FormatStatusText().find("3-D continuum") != std::string::npos, "status names 3-D continuum soil");
    Expect(OUPhysics::FormatStatusText().find("Flown probe reentry") != std::string::npos, "status names flown reentry");
    Expect(OUPhysics::ClaimLimit().find("not laboratory soil cores") != std::string::npos,
           "physics claim still rejects laboratory soil cores");
}

void TestWorldTwinContact()
{
    const std::vector<float> Heights = {
        10.f, 12.f,
        14.f, 16.f
    };
    const OUWorldTwin::Heightfield Field = OUWorldTwin::MakeHeightfield(0, 0, 2, 0.f, 0.f, 10.f, 10.f, 2.f, Heights);
    Expect(Field.bHasObservedSamples, "heightfield records observed samples");

    float Height = 0.f;
    float Slope = 0.f;
    Expect(OUWorldTwin::SampleHeightMeters(Field, 5.f, 5.f, Height, Slope), "center sample succeeds");
    Expect(std::fabs(Height - 13.f) < 0.001f, "bilinear sample at center");
    Expect(Slope > 0.f, "slope is nonzero on a tilted field");

    const OUWorldTwin::ContactPrediction Contact = OUWorldTwin::PredictContact(Field, 5.f, 5.f, 0.25f);
    Expect(Contact.bValid, "contact prediction is valid over samples");
    Expect(std::fabs(Contact.ObservedSurfaceMeters - 13.f) < 0.001f, "observed surface stays in sample meters");
    Expect(std::fabs(Contact.SimulatedContactZMeters - (13.f + 2.f + 0.25f)) < 0.001f, "simulated contact adds lift and radius");
    Expect(Contact.ObservationText.find("Observed") != std::string::npos, "observation claim is labeled");
    Expect(Contact.SimulationText.find("not a physical experiment") != std::string::npos, "simulation claim is bounded");
    Expect(Contact.LimitText.find("not an independently validated") != std::string::npos, "limit text is present");

    const OUWorldTwin::ContactPrediction Soft = OUWorldTwin::PredictContact(Field, 5.f, 5.f, 0.25f, 0.18f);
    Expect(Soft.bValid, "soft-ground contact stays valid");
    Expect(std::fabs(Soft.SimulatedContactZMeters - (13.f + 2.f + 0.25f - 0.18f)) < 0.001f, "soft settle lowers contact Z");
    Expect(Soft.SimulationText.find("soft-ground") != std::string::npos, "soft-ground is labeled in simulation text");

    const OUWorldTwin::ContactPrediction Fe = OUWorldTwin::PredictContact(Field, 5.f, 5.f, 0.25f, 0.f, 0.00012f);
    Expect(Fe.bValid, "FE soil contact stays valid");
    Expect(std::fabs(Fe.SimulatedContactZMeters - (13.f + 2.f + 0.25f - 0.00012f)) < 0.001f, "FE settle lowers contact Z");
    Expect(Fe.SimulationText.find("FE soil settle") != std::string::npos, "FE soil settle is labeled in simulation text");

    const OUWorldTwin::ContactPrediction Outside = OUWorldTwin::PredictContact(Field, 50.f, 50.f, 0.25f);
    Expect(!Outside.bValid, "outside query does not invent a contact");
    Expect(Outside.LimitText.find("cannot invent") != std::string::npos, "missing coverage is stated");

    const OUWorldTwin::TwinStatus Status = OUWorldTwin::Summarize({Field}, 2.f);
    Expect(Status.bBuilt && Status.SampleCount == 4, "twin status counts samples");
    Expect(Status.LimitText.find("not a physical experiment") != std::string::npos, "twin status keeps claims proportional");
    Expect(OUWorldTwin::FormatClaim(OUWorldTwin::ClaimKind::Simulated, "probe").find("Simulated: probe") != std::string::npos, "claim formatter prefixes kind");
}

void WriteTextFile(const std::string& Path, const std::string& Text)
{
    std::ofstream Out(Path);
    Out << Text;
}

void WriteTinyTiff(const std::string& Path)
{
    // Uncompressed 2x2 8-bit grayscale TIFF, little-endian, one strip.
    std::vector<unsigned char> Bytes(8 + 2 + 12 * 8 + 4 + 4, 0);
    Bytes[0] = 'I';
    Bytes[1] = 'I';
    Bytes[2] = 42;
    Bytes[4] = 8;
    auto Put16 = [&Bytes](std::size_t Offset, uint16_t Value)
    {
        Bytes[Offset] = static_cast<unsigned char>(Value & 0xff);
        Bytes[Offset + 1] = static_cast<unsigned char>((Value >> 8) & 0xff);
    };
    auto Put32 = [&Bytes](std::size_t Offset, uint32_t Value)
    {
        Bytes[Offset] = static_cast<unsigned char>(Value & 0xff);
        Bytes[Offset + 1] = static_cast<unsigned char>((Value >> 8) & 0xff);
        Bytes[Offset + 2] = static_cast<unsigned char>((Value >> 16) & 0xff);
        Bytes[Offset + 3] = static_cast<unsigned char>((Value >> 24) & 0xff);
    };
    Put16(8, 8);
    const uint32_t PixelOffset = 8 + 2 + 12 * 8 + 4;
    auto Entry = [&](int Index, uint16_t Id, uint16_t Type, uint32_t Count, uint32_t Value)
    {
        const std::size_t Offset = 10 + static_cast<std::size_t>(Index) * 12;
        Put16(Offset, Id);
        Put16(Offset + 2, Type);
        Put32(Offset + 4, Count);
        Put32(Offset + 8, Value);
    };
    Entry(0, 256, 3, 1, 2);
    Entry(1, 257, 3, 1, 2);
    Entry(2, 258, 3, 1, 8);
    Entry(3, 259, 3, 1, 1);
    Entry(4, 273, 4, 1, PixelOffset);
    Entry(5, 277, 3, 1, 1);
    Entry(6, 278, 3, 1, 2);
    Entry(7, 279, 4, 1, 4);
    Bytes[PixelOffset] = 10;
    Bytes[PixelOffset + 1] = 20;
    Bytes[PixelOffset + 2] = 30;
    Bytes[PixelOffset + 3] = 40;
    std::ofstream Out(Path, std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Bytes.data()), static_cast<std::streamsize>(Bytes.size()));
}

void TestLocalIngestAndCad()
{
    const std::string AscPath = "/tmp/ou_elev.asc";
    WriteTextFile(AscPath,
        "ncols 2\nnrows 2\nxllcorner 0\nyllcorner 0\ncellsize 1\nNODATA_value -9999\n1 2\n3 4\n");
    OULocalIngest::RasterGrid Grid;
    std::string Error;
    Expect(OULocalIngest::LoadRasterFile(AscPath, Grid, Error) && Grid.bValid, "ASCII grid loads");
    Expect(Grid.Cols == 2 && Grid.Rows == 2 && Grid.Values.size() == 4, "ASCII grid dimensions");
    Expect(std::fabs(Grid.Values[0] - 1.f) < 0.001f && std::fabs(Grid.Values[3] - 4.f) < 0.001f, "ASCII grid samples");

    const std::string CsvPath = "/tmp/ou_elev.csv";
    WriteTextFile(CsvPath, "2,2\n5,6\n7,8\n");
    Expect(OULocalIngest::LoadRasterFile(CsvPath, Grid, Error) && Grid.Values.size() == 4, "CSV raster loads");

    const std::string TiffPath = "/tmp/ou_elev.tif";
    WriteTinyTiff(TiffPath);
    Expect(OULocalIngest::LoadRasterFile(TiffPath, Grid, Error) && Grid.bValid, "uncompressed TIFF loads");
    Expect(Grid.Cols == 2 && std::fabs(Grid.Values[0] - 10.f) < 0.001f, "TIFF first sample");

    const std::string GribPath = "/tmp/ou_weather.grib2";
    WriteTextFile(GribPath, "not-grib");
    Expect(!OULocalIngest::LoadRasterFile(GribPath, Grid, Error), "GRIB2 is not claimed as decoded");
    Expect(Error.find("does not decode") != std::string::npos, "unsupported format error is honest");

    const std::string SoilPath = "/tmp/ou_soil.csv";
    WriteTextFile(SoilPath, "youngs_pa,poisson,bulk_density_kg_m3,moisture\n45000000,0.32,1800,0.22\n");
    OULocalIngest::SoilSample Soil;
    Expect(OULocalIngest::LoadSoilFile(SoilPath, Soil, Error) && Soil.bValid, "soil CSV loads");
    const OUPhysics::SoilProfile FromFile = OUPhysics::SoilProfileFromFileOrLabels(
        true, Soil.YoungsModulusPa, Soil.PoissonRatio, Soil.BulkDensityKgPerM3, Soil.Moisture, 0.18f, 0.12f);
    Expect(std::fabs(FromFile.YoungsModulusPa - 45000000.f) < 1.f, "physics uses soil file modulus");
    const OUPhysics::SoilProfile Fixture = OUPhysics::SoilProfileFromFileOrLabels(
        false, 0.f, 0.f, 0.f, 0.f, 0.18f, 0.12f);
    Expect(std::fabs(Fixture.YoungsModulusPa - OUPhysics::CompactedSoilYoungsPa) < 1.f, "missing soil file keeps fixture moduli");

    const std::string WeatherPath = "/tmp/ou_weather.csv";
    WriteTextFile(WeatherPath, "temperature_k,pressure_pa,density_kg_m3,wind_mps,label\n281.15,98000,1.21,9.5,gusty\n");
    OULocalIngest::WeatherSample Weather;
    Expect(OULocalIngest::LoadWeatherFile(WeatherPath, Weather, Error) && Weather.bValid, "weather CSV loads");
    Expect(OUSampling::ClassifyWeatherFromFile(Weather.WindMps, Weather.bHasWind, Weather.Label) == OUSampling::Weather::Gusty, "file weather maps to Gusty");
    OUPhysics::LocalWeatherSample FileAir;
    FileAir.bValid = true;
    FileAir.TemperatureK = Weather.TemperatureK;
    FileAir.PressurePa = Weather.PressurePa;
    FileAir.DensityKgPerM3 = Weather.DensityKgPerM3;
    const OUPhysics::AtmosphereSample SurveyAir = OUPhysics::SampleSurveyAtmosphere(0.f, &FileAir);
    Expect(std::fabs(SurveyAir.TemperatureK - 281.15f) < 0.05f, "survey atmosphere uses file temperature");

    const std::string StlPath = "/tmp/ou_part.stl";
    WriteTextFile(StlPath,
        "solid part\nfacet normal 0 0 1\nouter loop\nvertex 0 0 0\nvertex 1 0 0\nvertex 0 1 0\nendloop\nendfacet\nendsolid part\n");
    OUCadMesh::Mesh Mesh;
    Expect(OUCadMesh::LoadMeshFile(StlPath, Mesh, Error) && Mesh.bValid, "ASCII STL parses");
    Expect(Mesh.Indices.size() == 3, "STL import has a triangle");

    const std::string ObjPath = "/tmp/ou_part.obj";
    WriteTextFile(ObjPath, "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    Expect(OUCadMesh::LoadMeshFile(ObjPath, Mesh, Error) && Mesh.Indices.size() == 3, "OBJ parses a triangle");

    const std::string EmptyStl = "/tmp/ou_empty.stl";
    WriteTextFile(EmptyStl, "solid empty\nendsolid empty\n");
    Expect(!OUCadMesh::LoadMeshFile(EmptyStl, Mesh, Error), "empty STL does not report success");
}

int RunUnitTests()
{
    TestStats();
    TestSeparationAndCaps();
    TestAuthorizationGates();
    TestDismissAndReportGate();
    TestLifecyclePromotion();
    TestResearchAndPartRegistry();
    TestExperimentRecipes();
    TestScanLayers();
    TestCommunityPacks();
    TestInteractionPrompts();
    TestPartBuilderLoop();
    TestAiBuilderAgent();
    TestFieldVitals();
    TestSurveyFlight();
    TestSurveySampling();
    TestSimCore();
    TestSimBatches();
    TestTwinSimIntegration();
    TestFieldModels();
    TestSimPerf();
    TestSpatialInterest();
    TestSiPhysics();
    TestLocalIngestAndCad();
    TestWorldTwinContact();
    TestScriptedDemo();
    if (Failures == 0)
    {
        std::cout << "survey session tests passed\n";
        return 0;
    }
    std::cerr << Failures << " failure(s)\n";
    return 1;
}

void PrintLines(const std::vector<OULogic::Line>& Lines)
{
    for (const OULogic::Line& Line : Lines)
    {
        std::cout << "[" << OULogic::ToString(Line.Kind) << "] " << Line.Text << "\n";
    }
}

int Play()
{
    FixedClock Clock;
    OULogic::SurveySession Session(&Clock, "terminal-survey");
    const std::vector<OULogic::Observation> Tiles = OULogic::BuildScriptedSurveyTiles();
    int CurrentX = 0;
    int CurrentY = 0;
    std::cout << "Open Universe field survey (terminal). Iona cannot act unless you authorize.\n";
    std::cout << "Commands: help, tiles, look, move X Y, ask, yes, no, challenge REASON, dismiss, recall, audit, progress, report, refuse, quit\n";
    PrintLines(Session.Start());
    std::string Line;
    while (std::cout << "> " && std::getline(std::cin, Line))
    {
        if (Line == "quit" || Line == "q")
        {
            break;
        }
        if (Line == "help")
        {
            std::cout << "look observes the current tile. yes authorizes the pending proposal. no denies it.\n";
            std::cout << "challenge records dissent without deleting the observation. dismiss makes Iona stop.\n";
            continue;
        }
        if (Line == "tiles")
        {
            for (const OULogic::Observation& Tile : Tiles)
            {
                std::cout << Tile.TileX << " " << Tile.TileY << " samples=" << Tile.SampleCount
                          << (Tile.bHarnessArtifact ? " harness" : "") << "\n";
            }
            continue;
        }
        if (Line == "look")
        {
            bool bFound = false;
            for (const OULogic::Observation& Tile : Tiles)
            {
                if (Tile.TileX == CurrentX && Tile.TileY == CurrentY)
                {
                    PrintLines(Session.Observe(Tile));
                    bFound = true;
                }
            }
            if (!bFound)
            {
                std::cout << "No fixture tile at " << CurrentX << "," << CurrentY << ".\n";
            }
            continue;
        }
        if (Line.rfind("move ", 0) == 0)
        {
            std::istringstream Parser(Line.substr(5));
            int X = 0;
            int Y = 0;
            if (!(Parser >> X >> Y))
            {
                std::cout << "Usage: move X Y\n";
                continue;
            }
            CurrentX = X;
            CurrentY = Y;
            std::cout << "Moved to " << CurrentX << "," << CurrentY << ". Use look to observe.\n";
            continue;
        }
        if (Line == "ask")
        {
            PrintLines(Session.Ask());
            continue;
        }
        if (Line == "yes" || Line == "authorize")
        {
            const OULogic::DecisionResult Decision = Session.Authorize();
            PrintLines(Decision.Lines);
            if (Decision.Token.bValid)
            {
                if (Decision.Token.Kind == OULogic::ProposalKind::FileFieldReport)
                {
                    std::cout << Decision.Token.Payload << "\n";
                }
                PrintLines(Session.NoteExecuted(Decision.Token, "terminal session recorded the decision", true));
            }
            continue;
        }
        if (Line == "no" || Line == "deny")
        {
            PrintLines(Session.Deny());
            continue;
        }
        if (Line.rfind("challenge", 0) == 0)
        {
            std::string Reason = "No reason given.";
            if (Line.size() > 10)
            {
                Reason = Line.substr(10);
            }
            PrintLines(Session.Challenge(Reason));
            continue;
        }
        if (Line == "dismiss")
        {
            PrintLines(Session.Dismiss());
            continue;
        }
        if (Line == "recall")
        {
            PrintLines(Session.Recall());
            continue;
        }
        if (Line == "audit")
        {
            for (const std::string& Json : Session.AuditJsonLines())
            {
                std::cout << Json << "\n";
            }
            continue;
        }
        if (Line == "progress")
        {
            std::cout << Session.ProgressText() << "\n";
            continue;
        }
        if (Line == "report")
        {
            PrintLines(Session.RequestReport());
            continue;
        }
        if (Line == "refuse")
        {
            const OULogic::ProposalKind Kind = Session.Pending() != nullptr ? Session.Pending()->Kind : OULogic::ProposalKind::ExportMesh;
            PrintLines(Session.RefuseUnauthenticated(Kind));
            continue;
        }
        std::cout << "Unknown command. Type help.\n";
    }
    return 0;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc > 1 && std::string(argv[1]) == "--play")
    {
        return Play();
    }
    if (argc > 1 && std::string(argv[1]) == "--demo")
    {
        const OULogic::DemoResult Demo = OULogic::RunScriptedDemo();
        std::cout << Demo.Transcript;
        if (!Demo.bPassed)
        {
            std::cerr << Demo.Failure << "\n";
            return 1;
        }
        std::cout << "scripted demo passed\n";
        return 0;
    }
    return RunUnitTests();
}
