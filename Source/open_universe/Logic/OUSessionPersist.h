#pragma once

// Portable session catalog persistence for facilities, research, parts, and mounts.
// JSON text only — Unreal-free so rules tests can round-trip without the engine.
// A saved catalog is a survey twin record. It is not a cooked asset pack or a physical experiment.

#include "OUExperiment.h"
#include "OULifecycle.h"
#include "OUPartRegistry.h"
#include "OUResearch.h"
#include "OUScanLayers.h"

#include <string>
#include <vector>

namespace OUSessionPersist
{

struct Catalog
{
    std::string SessionId;
    std::string SavedAtUtc;
    std::vector<OULifecycle::LifecycleRecord> Facilities;
    std::vector<OUResearch::Hypothesis> Hypotheses;
    std::vector<OUPartRegistry::CommittedPart> Parts;
    std::vector<OUPartRegistry::MountRecord> Mounts;
    std::vector<OUExperiment::RecipeRun> ExperimentRuns;
    std::vector<std::string> Capabilities;
    std::vector<OUScanLayers::LayerRecord> ScanLayers;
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
};

std::string SerializeCatalog(const Catalog& Item);
bool ParseCatalog(const std::string& Json, Catalog& Out, std::string& OutError);
std::string SerializePart(const OUPartRegistry::CommittedPart& Part);
bool ParsePart(const std::string& Json, OUPartRegistry::CommittedPart& Out, std::string& OutError);
std::string ClaimLimit();

} // namespace OUSessionPersist
