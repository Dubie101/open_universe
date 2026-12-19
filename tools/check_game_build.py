#!/usr/bin/env python3
"""Check the survey game build without requiring Unreal Engine."""

from __future__ import annotations

import pathlib
import subprocess
import sys

REPO_ROOT = pathlib.Path(__file__).resolve().parents[1]

REQUIRED = [
    "Source/open_universe/Logic/OULogic.h",
    "Source/open_universe/Logic/OULogic.cpp",
    "Source/open_universe/Logic/OUWorldTwin.h",
    "Source/open_universe/Logic/OUWorldTwin.cpp",
    "Source/open_universe/Logic/OULifecycle.h",
    "Source/open_universe/Logic/OULifecycle.cpp",
    "Source/open_universe/Logic/OUResearch.h",
    "Source/open_universe/Logic/OUResearch.cpp",
    "Source/open_universe/Logic/OUPartRegistry.h",
    "Source/open_universe/Logic/OUPartRegistry.cpp",
    "Source/open_universe/Logic/OUPartBuilder.h",
    "Source/open_universe/Logic/OUPartBuilder.cpp",
    "Source/open_universe/Logic/OUBuilderAgent.h",
    "Source/open_universe/Logic/OUBuilderAgent.cpp",
    "Source/open_universe/Logic/OUSessionPersist.h",
    "Source/open_universe/Logic/OUSessionPersist.cpp",
    "Source/open_universe/Logic/OUExperiment.h",
    "Source/open_universe/Logic/OUExperiment.cpp",
    "Source/open_universe/Logic/OUScanLayers.h",
    "Source/open_universe/Logic/OUScanLayers.cpp",
    "Source/open_universe/Logic/OUCommunityPack.h",
    "Source/open_universe/Logic/OUCommunityPack.cpp",
    "Source/open_universe/Logic/OUInteract.h",
    "Source/open_universe/Logic/OUInteract.cpp",
    "Source/open_universe/Logic/OUHealth.h",
    "Source/open_universe/Logic/OUHealth.cpp",
    "Source/open_universe/Logic/OUFlight.h",
    "Source/open_universe/Logic/OUFlight.cpp",
    "Source/open_universe/Logic/OUSampling.h",
    "Source/open_universe/Logic/OUSampling.cpp",
    "Source/open_universe/Logic/OUSimCore.h",
    "Source/open_universe/Logic/OUSimCore.cpp",
    "Source/open_universe/Logic/OUTwinSim.h",
    "Source/open_universe/Logic/OUTwinSim.cpp",
    "Source/open_universe/Logic/OUInterest.h",
    "Source/open_universe/Logic/OUInterest.cpp",
    "Source/open_universe/Logic/OUSimBatch.h",
    "Source/open_universe/Logic/OUSimBatch.cpp",
    "Source/open_universe/Logic/OUFieldModel.h",
    "Source/open_universe/Logic/OUFieldModel.cpp",
    "Source/open_universe/Logic/OUSimPerf.h",
    "Source/open_universe/Logic/OUSimPerf.cpp",
    "Source/open_universe/Logic/OUPhysics.h",
    "Source/open_universe/Logic/OUPhysics.cpp",
    "Source/open_universe/Logic/OULocalIngest.h",
    "Source/open_universe/Logic/OULocalIngest.cpp",
    "Source/open_universe/Logic/OUCadMesh.h",
    "Source/open_universe/Logic/OUCadMesh.cpp",
    "Source/open_universe/Asset/PartBuilder.h",
    "Source/open_universe/Asset/PartBuilder.cpp",
    "Source/open_universe/Asset/PartDefinition.h",
    "docs/phased_roadmap.md",
    "docs/sim_engine_steps.md",
    "Source/open_universe/OUSurveyGameMode.h",
    "Source/open_universe/OUSurveyGameMode.cpp",
    "Source/open_universe/OUSurveyWorld.h",
    "Source/open_universe/OUSurveyWorld.cpp",
    "Source/open_universe/OUPhysicsProbe.h",
    "Source/open_universe/OUPhysicsProbe.cpp",
    "Source/open_universe/OUExplorerPawn.h",
    "Source/open_universe/OUExplorerPawn.cpp",
    "Source/open_universe/OUSurveyCraft.h",
    "Source/open_universe/OUSurveyCraft.cpp",
    "Source/open_universe/OUBuilderPawn.h",
    "Source/open_universe/OUBuilderPawn.cpp",
    "Source/open_universe/OUExplorerPlayerController.h",
    "Source/open_universe/OUExplorerPlayerController.cpp",
    "Source/open_universe/OUSurveyHUD.h",
    "Source/open_universe/OUSurveyHUD.cpp",
    "Source/open_universe/OUAvatarAssistant.h",
    "Source/open_universe/OUAvatarAssistant.cpp",
    "Source/open_universe/OUSurveyConsole.cpp",
    "Source/open_universe/OUSurveyBridge.h",
    "Source/open_universe/OUSurveyBridge.cpp",
    "tools/test_survey_session.cpp",
    "Config/DefaultEngine.ini",
    "Config/DefaultInput.ini",
    "Config/DefaultGame.ini",
    "docs/game_avatar_assistant.md",
]


def fail(message: str) -> int:
    print(message)
    return 1


def require_text(path: pathlib.Path, needles: list[str]) -> list[str]:
    text = path.read_text(encoding="utf-8")
    return [needle for needle in needles if needle not in text]


def compile_rules() -> int:
    binary = pathlib.Path("/tmp/ou_survey_session_test")
    command = [
        "g++",
        "-std=c++17",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-I",
        str(REPO_ROOT / "Source" / "open_universe"),
        "-I",
        str(REPO_ROOT / "Source" / "open_universe" / "Logic"),
        str(REPO_ROOT / "tools" / "test_survey_session.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OULogic.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUWorldTwin.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OULifecycle.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUResearch.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUPartRegistry.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUPartBuilder.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUBuilderAgent.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUSessionPersist.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUExperiment.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUScanLayers.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUCommunityPack.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUInteract.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUHealth.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUFlight.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUSampling.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUSimCore.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUTwinSim.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUInterest.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUSimBatch.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUFieldModel.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUSimPerf.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUPhysics.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OULocalIngest.cpp"),
        str(REPO_ROOT / "Source" / "open_universe" / "Logic" / "OUCadMesh.cpp"),
        "-o",
        str(binary),
    ]
    compiled = subprocess.run(command, capture_output=True, text=True)
    if compiled.returncode != 0:
        print(compiled.stdout)
        print(compiled.stderr)
        return fail("portable rules tests failed to compile")
    ran = subprocess.run([str(binary)], capture_output=True, text=True)
    if ran.returncode != 0:
        print(ran.stdout)
        print(ran.stderr)
        return fail("portable rules tests failed")
    demo = subprocess.run([str(binary), "--demo"], capture_output=True, text=True)
    if demo.returncode != 0:
        print(demo.stdout)
        print(demo.stderr)
        return fail("scripted rules demo failed")
    print(ran.stdout.strip() or "survey session tests passed")
    print("scripted demo passed")
    return 0


def main() -> int:
    missing = [path for path in REQUIRED if not (REPO_ROOT / path).exists()]
    if missing:
        print("Missing survey game files:")
        for path in missing:
            print(f" - {path}")
        return 1

    checks = {
        "open_universe.uproject": ["ProceduralMeshComponent", "\"Enabled\": true"],
        "Source/open_universe/open_universe.Build.cs": ["ProceduralMeshComponent", "InputCore"],
        "Config/DefaultEngine.ini": ["/Engine/Maps/Entry", "/Script/open_universe.OUSurveyGameMode", "r.DefaultFeature.AutoExposure=0", "DefaultGravityZ=-980.665"],
        "Config/DefaultInput.ini": ["DefaultPlayerInputClass=/Script/Engine.PlayerInput", "Authorize", "MoveForward", "Boost"],
        "Source/open_universe/Logic/OULogic.h": ["AssistantName", "AuthorizationPhrase", "DeployPhysicsProbe", "EstablishFieldFacility", "FileResearchHypothesis", "CommitModularPart", "EstablishModularPart", "RecordReplicationNote", "MountPartOnFacility", "RunExperimentRecipe", "ContributeScanDetail", "MergeCommunityPack", "ExportCommunityPackJson", "StageCommunityPack", "ExportCatalogJson", "FieldJournalText", "ProposePartCommit", "PartBuilderPanelText", "BeginPartDraft", "DispatchBuilderAgent", "BuilderAgentStatusText", "AdvanceBuilderAgent", "NoteTwinSimContact"],
        "Source/open_universe/Logic/OULogic.cpp": ["I am Iona", "This will not run unless you authorize it.", "DeployPhysicsProbe", "EstablishFieldFacility", "FileResearchHypothesis", "CommitModularPart", "EstablishModularPart", "RecordReplicationNote", "MountPartOnFacility", "RunExperimentRecipe", "ContributeScanDetail", "MergeCommunityPack", "FIELD JOURNAL", "ProposePartCommit", "PartBuilder", "part.player_mount", "DefaultPartId", "DispatchBuilderAgent", "AI builder PartBuilder draft", "NoteTwinSimContact", "twin_sim"],
        "Source/open_universe/Logic/OULifecycle.h": ["EstablishmentStatus", "Prototype", "Established", "PromoteToEstablished", "MakePrototypePart"],
        "Source/open_universe/Logic/OULifecycle.cpp": ["not a physical experiment", "Only a Prototype record", "MakePrototypePart"],
        "Source/open_universe/Logic/OUResearch.h": ["HypothesisStatus", "MakeOpenHypothesis", "AddReplicationNote", "ClaimLimit"],
        "Source/open_universe/Logic/OUResearch.cpp": ["not a physical experiment", "ReplicationNoted", "not a discovery"],
        "Source/open_universe/Logic/OUPartRegistry.h": ["CommitToken", "AuthorizeAndCommit", "RequestCommit", "PromoteCommitted", "MountOnFacility"],
        "Source/open_universe/Logic/OUPartRegistry.cpp": ["not a physical experiment", "Prototype", "not a cooked asset pack", "MountClaimLimit"],
        "Source/open_universe/Logic/OUPartBuilder.h": ["BuildPanel", "BeginDraft", "CycleMeshPreset", "AddSocketPreset", "PanelFrame", "ClaimLimit"],
        "Source/open_universe/Logic/OUPartBuilder.cpp": ["PART BUILDER", "not a cooked asset pack", "engine.basic_cylinder", "not a physical experiment"],
        "Source/open_universe/Logic/OUBuilderAgent.h": ["Assign", "MarkArrived", "MarkProposed", "MarkComplete", "PanelFrame", "ClaimLimit", "DefaultPartId"],
        "Source/open_universe/Logic/OUBuilderAgent.cpp": ["AI BUILDER", "not an LLM", "not a physical experiment", "part.agent_mount"],
        "Source/open_universe/Logic/OUSessionPersist.h": ["SerializeCatalog", "ParseCatalog", "ClaimLimit"],
        "Source/open_universe/Logic/OUSessionPersist.cpp": ["ou_session_catalog_v1", "not a physical experiment", "SerializeCatalog", "experiment_runs"],
        "Source/open_universe/Logic/OUExperiment.h": ["RecipeDefinition", "AuthorizeAndRecordRun", "DefaultRecipes", "ClaimLimit"],
        "Source/open_universe/Logic/OUExperiment.cpp": ["not a physical experiment", "recipe.field_instrument_check", "method.instrument_baseline", "not a tech unlock"],
        "Source/open_universe/Logic/OUScanLayers.h": ["LayerKind", "EnsureBaseLayer", "ContributeDetail", "ClaimLimit"],
        "Source/open_universe/Logic/OUScanLayers.cpp": ["not a physical experiment", "Base", "Detail", "foundation map"],
        "Source/open_universe/Logic/OUCommunityPack.h": ["ou_community_pack_v1", "BuildFromLayers", "SerializePack", "ParsePack", "MergePack", "ClaimLimit"],
        "Source/open_universe/Logic/OUCommunityPack.cpp": ["not an online workshop", "not a physical experiment", "ou_community_pack_v1", "MergePack"],
        "Source/open_universe/Logic/OUInteract.h": ["BuildPrompt", "PromptFrame", "SessionHints", "FocusTile", "FeedbackEvent", "ClaimLimit", "bVitalsImpaired", "bNearSurveyCraft", "bPilotingCraft"],
        "Source/open_universe/Logic/OUInteract.cpp": ["INTERACTION PROMPT", "authorize", "not a score", "Interaction prompts guide player input", "field kit", "contaminant-candidate", "board craft", "survey craft"],
        "Source/open_universe/Logic/OUHealth.h": ["ApplyDamage", "ApplyHeal", "ApplyFieldKit", "RespawnFromDowned", "FormatHudLine", "ClaimLimit", "Downed", "ApplyChemicalExposure", "ApplyPassiveEffects", "IsChemicalHazardTile", "ClassifyEnvironment", "ChemicalZone", "FieldFatigue"],
        "Source/open_universe/Logic/OUHealth.cpp": ["not medical", "not a physical experiment", "Field vitals", "Rescued to survey start", "not chemistry", "ChemicalExposure", "PassiveEnv", "Contaminant-candidate"],
        "Source/open_universe/Logic/OUFlight.h": ["CraftState", "TickFlight", "Board", "Disembark", "ClassifyBand", "SurveyOrbit", "FormatHudLine", "ClaimLimit", "AtmosphereDensityRatio", "ThrustEffectiveness"],
        "Source/open_universe/Logic/OUFlight.cpp": ["not a space sim", "not orbital mechanics", "SurveyOrbit", "Propellant", "Boarded survey craft", "Atmosphere density", "not weather science", "OUPhysics::AtmosphereDensityRatio"],
        "Source/open_universe/Logic/OUSampling.h": ["Platform", "Weather", "Evaluate", "ClassifyPlatform", "ClassifyWeather", "SoftGroundSettleForTile", "AerialPassBonus", "FormatHudLine", "ClaimLimit"],
        "Source/open_universe/Logic/OUSampling.cpp": ["not a validated sensor", "not a physical experiment", "GroundWalk", "AerialSkim", "soft-ground", "EffectivePasses", "AerialPassBonus"],
        "Source/open_universe/Logic/OUSimCore.h": ["Engine", "Pump", "Step", "Priority", "PeriodSteps", "SoftBudgetMicros", "FakeSystemCostMicros", "Fingerprint", "FormatHudLine", "ClaimLimit", "Affinity", "Independent", "LaneEnv", "LaneBuilder"],
        "Source/open_universe/Logic/OUSimCore.cpp": ["not a finished simulation game", "not a physical experiment", "fixed-timestep", "MixFingerprint", "FakeSystemCostMicros", "OUSimBatch::BuildPlan", "LastBatchWaves", "LastBatchStatus.clear"],
        "Source/open_universe/Logic/OUSimBatch.h": ["BuildPlan", "Affinity", "FormatInsightsMarker", "ParallelBudgetChargeMicros", "ClaimLimit"],
        "Source/open_universe/Logic/OUSimBatch.cpp": ["not a physical experiment", "not a multithreaded runtime", "OUSim/Parallel", "GameThread", "Independent"],
        "Source/open_universe/Logic/OUFieldModel.h": ["AerialSurveyMode", "BuildSnapshot", "EnrichSamplingContext", "FormatParamsTable", "DefaultFixtures", "ClaimLimit"],
        "Source/open_universe/Logic/OUFieldModel.cpp": ["not a physical experiment", "OrbitStack", "DetailGrid", "ReconSkim", "not weather science", "sampling.groundNoise=", "AerialPassBonus", "SoftGroundSettleForTile", "AerialSkim", "GroundWalk"],
        "Source/open_universe/Logic/OUSimPerf.h": ["StressGrid", "BuildDefaultReport", "FormatPackagedTelemetry", "StressGridDimA", "StressGridDimB", "ClaimLimit"],
        "Source/open_universe/Logic/OUSimPerf.cpp": ["not a physical experiment", "PACKAGED SIM TELEMETRY", "SIM PERF ENVELOPES", "not a platform benchmark"],
        "Source/open_universe/Logic/OUPhysics.h": ["StandardGravityMetersPerSecond2", "SampleIsa", "StepRigidBody", "StepCraft", "PreferredWalkSpeedMps", "ProbeMassKg", "ClaimLimit", "SolveSoilColumn", "SolveSoilContinuum3d", "SampleLocalGravity", "SampleOrbit", "SampleReentry", "FlyReentryDiagnostic", "SampleThirdBodyGravity", "SampleFallHazard", "ConsumePawnFixedSteps", "ProbeInertia", "CraftInertia"],
        "Source/open_universe/Logic/OUPhysics.cpp": ["not a physical experiment", "ISA", "QuadraticDragForce", "SI PHYSICS KERNEL", "not a certified ISA product", "finite-element", "hex8", "Sutton-Graves", "inverse-square", "third-body", "60 Hz", "SoilProfileFromFileOrLabels", "SampleSurveyAtmosphere"],
        "Source/open_universe/Logic/OULocalIngest.cpp": ["ESRI ASCII Grid", "uncompressed TIFF", "does not link GDAL", "not a physical experiment"],
        "Source/open_universe/Logic/OUCadMesh.cpp": ["ASCII STL", "binary STL", "OBJ", "Not a cooked StaticMesh"],
        "Source/open_universe/Asset/PartBuilder.cpp": ["ImportFromFile", "HasImportedTriangles", "Not a cooked StaticMesh"],
        "Source/VoxelDataIngest/ElevationDataSource.cpp": ["TryBuildPacketFromLocalRaster", "Does not link GDAL"],
        "Source/VoxelDataIngest/WeatherDataSource.cpp": ["LoadWeatherFile", "GRIB2/NetCDF/HDF5 are not decoded here"],
        "Source/VoxelDataIngest/SoilDataSource.cpp": ["LoadSoilFile", "labeled procedural fallback"],
        "Source/open_universe/Logic/OUTwinSim.h": ["TagContact", "FormatAuditDetail", "FormatProbeSettleLabel", "FingerprintHex", "ClaimLimit"],
        "Source/open_universe/Logic/OUTwinSim.cpp": ["not a physical experiment", "simStep", "softSettle", "FormatProbeSettleLabel"],
        "Source/open_universe/Logic/OUInterest.h": ["Band", "MeshMode", "BuildSnapshot", "PlanTile", "FormatHudLine", "ClaimLimit", "DualContouring", "SurfaceNets", "Deferred"],
        "Source/open_universe/Logic/OUInterest.cpp": ["not a physical experiment", "Near", "Mid", "Far", "DualContouring", "SurfaceNets", "not GIS tiling science"],
        "Source/open_universe/Logic/OUWorldTwin.h": ["ClaimKind", "PredictContact", "SimulatedGravityMetersPerSecond2", "SoftGroundSettleMeters", "SoilFeSettleMeters"],
        "Source/open_universe/Logic/OUWorldTwin.cpp": ["Simulated Chaos contact", "cannot invent a contact height", "not a physical experiment", "soft-ground settle", "FE soil settle"],
        "docs/sim_engine_steps.md": ["STEP 1", "OUSimCore", "STEP 2", "OUTwinSim", "STEP 3", "OUInterest", "STEP 4", "OUSimBatch", "STEP 5", "OUFieldModel", "STEP 6", "OUSimPerf", "not a finished product"],
        "docs/phased_roadmap.md": ["World twin + real physics", "EstablishFieldFacility", "authorize-before-act", "FileResearchHypothesis", "CommitModularPart", "EstablishModularPart", "MountPartOnFacility", "RunExperimentRecipe", "ContributeScanDetail", "MergeCommunityPack", "ou.ExportCommunityPack", "OUInteract", "Player interactivity", "OUPartBuilder", "in-game PartBuilder", "OUBuilderAgent", "AI builder", "OUHealth", "Field vitals", "chemical", "passive", "OUFlight", "Survey flight", "AOUSurveyCraft", "OUSampling", "Survey sampling", "OUSimCore", "Advanced sim core", "OUTwinSim", "Deterministic twin", "OUInterest", "Spatial interest", "OUSimBatch", "Parallel subsystem", "OUFieldModel", "Higher-fidelity field", "OUSimPerf", "Playable presentation", "OUPhysics", "SI physics", "finite-element soil", "inertia", "3-D continuum", "flown reentry", "OULocalIngest"],
        "docs/packaging.md": ["PACKAGED SIM TELEMETRY", "ou.ShowSimPerf", "7×7", "soft budget"],
        "Source/open_universe/OUSurveyGameMode.cpp": ["NoteExecuted", "iona_", "DeployPhysicsProbe", "EstablishFieldFacility", "FileResearchHypothesis", "CommitModularPart", "EstablishModularPart", "RecordReplicationNote", "MountPartOnFacility", "RunExperimentRecipe", "ContributeScanDetail", "MergeCommunityPack", "ExportCommunityPackFile", "ImportCommunityPackFile", "PersistSessionCatalog", "RestoreSessionCatalog", "ToggleJournal", "GetInteractionPrompt", "PersistSessionFromInput", "PushFeedback", "TogglePartBuilder", "ProposePartBuilderCommit", "GetPartBuilderPanelText", "DispatchBuilderAgentToCurrentTile", "TickBuilderAgent", "GetBuilderAgentStatusText", "NotifyFallHazard", "ApplyFieldKitFromInput", "GetVitalsSnapshot", "GetVitalsStatusText", "TickEnvironmentEffects", "MaybeApplyChemicalExposure", "ApplyChemicalExposure", "ApplyPassiveEffects", "ToggleSurveyCraftFromInput", "NotifyCraftMoved", "GetFlightSnapshot", "EnsureSurveyCraft", "GetSamplingSnapshot", "OUSampling::Evaluate", "SetThrustEffectiveness", "EnsureSimCore", "SimEngine.Pump", "GetSimSnapshot", "env.passive", "builder.agent", "twin.contact", "flight.dock_regen", "NoteTwinSimContact", "TickTwinSimIntegration", "spatial.interest", "voxel.stream", "mesh.budget", "TickSpatialInterest", "TickVoxelInterestStream", "TickMeshBudgetWork", "StreamTileForInterest", "Affinity::Independent", "LaneEnv", "LaneBuilder", "LaneStream", "LaneMesh", "OUFieldModel::BuildSnapshot", "EnrichSamplingContext", "FormatHudLine(FieldSnap)", "OUSimPerf::FormatPackagedTelemetry", "GetSimPerfStatusText", "GetPhysicsHudLine", "SetPropellantAvailable", "OUPhysics::SampleSurveyAtmosphere", "On foot the SI PHYSICS", "SampleFallHazard"],
        "Source/open_universe/OUSurveyWorld.cpp": ["Rebuilt visible survey mesh from heightfield extract.", "labeled calibration spike", "DeployPhysicsProbe", "complex-as-simple", "EstablishFieldFacility", "PlaceResearchHypothesisMarker", "PlaceModularPartMarker", "EstablishModularPartMarker", "PlacePartMountMarker", "PlaceExperimentRecipeMarker", "PlaceScanDetailMarker", "PlaceCommunityPackMergeMarker", "SoftGroundSettleForTile", "StreamTileForInterest", "RequestRegion", "InterestStreamScales", "bNeedsForce", "bQueued", "ForcedKey", "WorldToChunkKey", "OUPhysics::ProbeMassKg", "OUPhysics::ProbeRadiusM", "SolveSoilContact", "SoilProfileFromFileOrLabels", "FindSurveyDropIn", "ExtractTileSurface", "procedural://survey/elevation"],
        "Source/open_universe/OUPhysicsProbe.cpp": ["Chaos simulation", "Not a physical experiment", "ApplySimSettleLabel", "QuadraticDragForce", "ProbeRestitution", "ProbeInertia", "LocalGravityMps2"],
        "Source/open_universe/OUSurveyCraft.cpp": ["Survey craft", "Not a space sim", "FloatingPawnMovement", "SetThrustEffectiveness", "OUPhysics::StepCraft", "SafeMoveUpdatedComponent", "ApplyKineticFriction", "CraftBurnFraction", "Full descend is collective 0", "ConsumePawnFixedSteps", "PawnFixedDtSeconds", "skip frames"],
        "Source/open_universe/OUSurveyConsole.cpp": ["ou.RunRulesDemo", "ou.Challenge", "ou.SaveSession", "ou.ShowProgress", "ou.ShowInteract", "ou.ListParts", "ou.ListRecipes", "ou.ShowJournal", "ou.ShowPartBuilder", "ou.ShowBuilderAgent", "ou.SpawnBuilder", "ou.ListScanLayers", "ou.ExportCommunityPack", "ou.ImportCommunityPack", "ou.LoadSession", "ou.ShowVitals", "ou.ApplyFieldKit", "ou.ShowFlight", "ou.ToggleFlight", "ou.ShowSampling", "ou.ShowSim", "ou.ShowSimPerf", "ou.ShowPhysics"],
        "Source/open_universe/OUSurveyHUD.cpp": ["FIELD JOURNAL", "INTERACT", "authorize", "DrawKeyChip", "PART BUILDER", "AI BUILDER", "FIELD VITALS", "ENV", "SURVEY FLIGHT", "PROP", "SURVEY SAMPLING", "ATM", "SIM CORE", "SI PHYSICS", "InteractY", "packaged telemetry", "Shift jog"],
        "Config/DefaultInput.ini": ["ToggleJournal", "Key=J", "PersistSession", "Key=P", "TogglePartBuilder", "Key=B", "PartBuilderPropose", "Key=G", "ToggleBuilderAgent", "Key=K", "DispatchBuilderAgent", "Key=H", "UseFieldKit", "Key=Y", "ToggleSurveyCraft", "Key=L"],
        "Source/open_universe/OUExplorerPlayerController.cpp": ["ToggleJournal", "PersistSession", "TogglePartBuilder", "ProposePartBuilderCommit", "ToggleBuilderAgent", "DispatchBuilderAgent", "UseFieldKit", "ApplyFieldKitFromInput", "ToggleSurveyCraft", "ToggleSurveyCraftFromInput"],
        "Source/open_universe/OUExplorerPawn.cpp": ["NotifyFallHazard", "PreferredWalkSpeedMps", "RecreationalJogSpeedMps", "JumpTakeoffSpeedMps"],
        "Source/open_universe/OUBuilderPawn.h": ["AOUBuilderPawn", "SetMoveTarget", "HasReachedMoveTarget"],
        "docs/game_avatar_assistant.md": ["interaction prompt", "ou.ShowInteract", "P | Save", "PartBuilder", "ou.ShowPartBuilder", "AI builder", "ou.SpawnBuilder", "ou.ShowBuilderAgent", "ou.ShowVitals", "field-kit", "FIELD VITALS", "contaminant-candidate", "passive", "survey craft", "ou.ShowFlight", "L | Board", "ou.ShowSampling", "SURVEY SAMPLING", "atmosphere", "ou.ShowSim", "SIM CORE", "sim_engine_steps", "OUTwinSim", "OUInterest", "OUSimBatch", "OUFieldModel", "OUSimPerf", "ou.ShowSimPerf", "ou.ShowPhysics", "OUPhysics", "Shift jog", "finite-element", "inertia", "3-D continuum", "flown reentry", "OULocalIngest", "Data/survey"],
    }

    for relative, needles in checks.items():
        absent = require_text(REPO_ROOT / relative, needles)
        if absent:
            print(f"{relative} is missing: {', '.join(absent)}")
            return 1

    logic = (REPO_ROOT / "Source" / "open_universe" / "Logic" / "OULogic.cpp").read_text(encoding="utf-8")
    if 'Audit("lumen"' in logic:
        return fail("survey audit actor must be Iona, not lumen")

    result = compile_rules()
    if result != 0:
        return result
    print("Survey game structure is present. No Unreal cook was run.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
