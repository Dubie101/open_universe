#include "OUSurveyGameMode.h"

#include "Logic/OUFlight.h"
#include "Logic/OUHealth.h"
#include "Logic/OUInteract.h"
#include "Logic/OUSampling.h"
#include "Logic/OUScanLayers.h"
#include "Logic/OUSimCore.h"
#include "Logic/OUTwinSim.h"
#include "Logic/OUInterest.h"
#include "Logic/OUFieldModel.h"
#include "Logic/OUSimPerf.h"
#include "Logic/OUPhysics.h"
#include "Logic/OUWorldTwin.h"
#include "OUAvatarAssistant.h"
#include "OUBuilderPawn.h"
#include "OUExplorerPawn.h"
#include "OUExplorerPlayerController.h"
#include "OUPhysicsProbe.h"
#include "OUSurveyBridge.h"
#include "OUSurveyCraft.h"
#include "OUSurveyHUD.h"
#include "OUSurveyWorld.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFile.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "TimerManager.h"

namespace
{

FString Utf8ToFString(const std::string& Text)
{
    return FString(UTF8_TO_TCHAR(Text.c_str()));
}

std::string FStringToUtf8(const FString& Text)
{
    return std::string(TCHAR_TO_UTF8(*Text));
}

class FUEClock final : public OULogic::IClock
{
public:
    std::string Now() override
    {
        return FStringToUtf8(FDateTime::UtcNow().ToIso8601());
    }
};

TArray<FOUSpeechLine> ToSpeech(const std::vector<OULogic::Line>& Lines)
{
    TArray<FOUSpeechLine> Out;
    Out.Reserve(static_cast<int32>(Lines.size()));
    for (const OULogic::Line& Line : Lines)
    {
        FOUSpeechLine Item;
        Item.Kind = UTF8_TO_TCHAR(OULogic::ToString(Line.Kind));
        Item.Text = Utf8ToFString(Line.Text);
        Out.Add(Item);
    }
    return Out;
}

} // namespace

struct FOUSurveySessionState
{
    explicit FOUSurveySessionState(const std::string& InSessionId)
        : Session(&Clock, InSessionId)
    {
    }

    FUEClock Clock;
    OULogic::SurveySession Session;
    int32 FlushedAudit = 0;
    FString AuditPath;
};

AOUSurveyGameMode::AOUSurveyGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = AOUExplorerPawn::StaticClass();
    PlayerControllerClass = AOUExplorerPlayerController::StaticClass();
    HUDClass = AOUSurveyHUD::StaticClass();
}

void AOUSurveyGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    EnsureSession();
    if (!SurveyWorld && GetWorld())
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        SurveyWorld = GetWorld()->SpawnActor<AOUSurveyWorld>(AOUSurveyWorld::StaticClass(), FTransform::Identity, Params);
    }
    if (SurveyWorld)
    {
        SurveyWorld->EnsureBuilt();
    }
}

void AOUSurveyGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(SpeechTimer);
        World->GetTimerManager().ClearTimer(ObserveTimer);
        World->GetTimerManager().ClearTimer(FeedbackTimer);
    }
    bSimCoreReady = false;
    Super::EndPlay(EndPlayReason);
}

void AOUSurveyGameMode::BeginDestroy()
{
    delete SessionState;
    SessionState = nullptr;
    Super::BeginDestroy();
}

void AOUSurveyGameMode::EnsureSession()
{
    if (SessionState == nullptr)
    {
        const std::string SessionId = FStringToUtf8(FGuid::NewGuid().ToString(EGuidFormats::Digits));
        SessionState = new FOUSurveySessionState(SessionId);
    }
}

void AOUSurveyGameMode::StartPlay()
{
    EnsureSession();
    EnqueueSpeech(ToSpeech(SessionState->Session.Start()), false);
    EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem("Map note: the far corner tile is a labeled calibration spike. It is a harness artifact, not a field measurement and not a discovery. Terrain samples come from local drop-in files when present, otherwise the procedural ingest fallback. Neither is a validated sensor. The visible mesh is the heightfield extract, shifted so the lowest sample sits near the ground. Spoken heights stay in the original sample meters.")), false);
    EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem("World twin note: the surveyed heightfield cooks complex collision for walking and for an authorized Chaos physics probe. Measured tiles also record a coarse base-layer map; Iona may later propose a higher-quality scan detail overlay that does not delete the base. Observed samples stay separate from simulated contact predictions. Unreal Chaos here is game physics, not a physical experiment.")), false);
    EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem("Research note: after a facility decision, Iona may propose filing a research hypothesis, committing a Prototype modular part, establishing that part, recording a replication note, mounting the part on the facility, and running experiment recipes. Hypotheses and recipe runs are interpretations/method records linked to observations. They are not discoveries, tech unlocks, or independent lab replication. Press J for the field journal. Catalog persistence writes under Saved/Sessions and Saved/Parts.")), false);
    EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem("Builder note: press H to dispatch an AI-controlled Field Tech pawn that walks to the current tile, assembles a PartBuilder Prototype draft, and queues CommitModularPart for your E/X authorization. Press K for the builder status panel. The agent is a local rules FSM, not an LLM, and never auto-authorizes.")), false);
    EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem("Vitals note: basin and low-relief tiles are labeled contaminant-candidate zones. Entering them applies a one-shot chemical exposure cost; remaining there (or surveying away from an Established facility) applies a passive readiness drain. Field vitals are simulation readiness — not chemistry, toxicology, or medical truth. Press Y for a field kit.")), false);
    EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem("Flight note: a survey craft parks near the start pad. Press L to board for a thin aerial / transit / survey-orbit skim over the field. Altitude bands and propellant are playable labels, not orbital mechanics or chemistry. Descend near the surface and press L to disembark. This is not a space sim.")), false);
    EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem("Sim core note: STEP 1–6 portable sim core — fixed-timestep scheduler, twin fingerprints, spatial interest LOD, Independent lane batches, inspectable field models, and packaged telemetry + stress envelopes (3×3 play; 5×5/7×7 under soft budget). Procedural fixtures only. Not a finished simulation game and not a physical experiment. See docs/sim_engine_steps.md and docs/packaging.md.")), false);
    IntroSpeechCount = Speech.Num();
    SpeechIndex = 0;
    Super::StartPlay();
    EnsureSimCore();

    FString RestorePath;
    FString RestoreResult;
    if (RestoreSessionCatalog(RestorePath, RestoreResult))
    {
        EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem(FStringToUtf8(RestoreResult))), false);
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(SpeechTimer, this, &AOUSurveyGameMode::AdvanceSpeech, 5.5f, true);
        World->GetTimerManager().SetTimer(ObserveTimer, this, &AOUSurveyGameMode::ObserveCurrentTile, 0.6f, false);
    }
}

void AOUSurveyGameMode::EnsureSimCore()
{
    if (bSimCoreReady)
    {
        return;
    }

    OUSimCore::Config Cfg;
    Cfg.FixedDtSeconds = OUSimCore::DefaultFixedDtSeconds;
    Cfg.MaxSubstepsPerPump = OUSimCore::DefaultMaxSubsteps;
    Cfg.SoftBudgetMicros = OUSimCore::DefaultSoftBudgetMicros;
    Cfg.Seed = 0x4F55ull; // "OU"
    SimEngine.SetConfig(Cfg);
    SimEngine.ClearSystems();
    SimEngine.Reset(Cfg.Seed);

    // 0.5 s env cadence at 60 Hz fixed step → every 30 steps (Independent env lane).
    OUSimCore::SystemDesc EnvDesc;
    EnvDesc.Id = "env.passive";
    EnvDesc.PriorityBand = OUSimCore::Priority::High;
    EnvDesc.PeriodSteps = 30;
    EnvDesc.bRespectBudget = false;
    EnvDesc.AffinityBand = OUSimCore::Affinity::Independent;
    EnvDesc.Lane = OUSimCore::LaneEnv;
    SimEngine.Register(EnvDesc, &AOUSurveyGameMode::SimEnvThunk, this);

    // 0.25 s builder cadence at 60 Hz → every 15 steps; budget-aware Independent lane.
    OUSimCore::SystemDesc BuilderDesc;
    BuilderDesc.Id = "builder.agent";
    BuilderDesc.PriorityBand = OUSimCore::Priority::Normal;
    BuilderDesc.PeriodSteps = 15;
    BuilderDesc.bRespectBudget = true;
    BuilderDesc.AffinityBand = OUSimCore::Affinity::Independent;
    BuilderDesc.Lane = OUSimCore::LaneBuilder;
    SimEngine.Register(BuilderDesc, &AOUSurveyGameMode::SimBuilderThunk, this);

    // Twin contact sample ~1 Hz — GameThread (audit / twin labels stay serial).
    OUSimCore::SystemDesc TwinDesc;
    TwinDesc.Id = "twin.contact";
    TwinDesc.PriorityBand = OUSimCore::Priority::High;
    TwinDesc.PeriodSteps = 60;
    TwinDesc.bRespectBudget = false;
    TwinDesc.AffinityBand = OUSimCore::Affinity::GameThread;
    TwinDesc.Lane = OUSimCore::LaneSerial;
    SimEngine.Register(TwinDesc, &AOUSurveyGameMode::SimTwinThunk, this);

    // Docked craft pad regen every fixed step under the sim clock (STEP 2) — GameThread.
    OUSimCore::SystemDesc FlightDockDesc;
    FlightDockDesc.Id = "flight.dock_regen";
    FlightDockDesc.PriorityBand = OUSimCore::Priority::Normal;
    FlightDockDesc.PeriodSteps = 1;
    FlightDockDesc.bRespectBudget = true;
    FlightDockDesc.AffinityBand = OUSimCore::Affinity::GameThread;
    FlightDockDesc.Lane = OUSimCore::LaneSerial;
    SimEngine.Register(FlightDockDesc, &AOUSurveyGameMode::SimFlightDockThunk, this);

    // STEP 3: interest snapshot ~4 Hz — GameThread (feeds stream/mesh labels).
    OUSimCore::SystemDesc InterestDesc;
    InterestDesc.Id = "spatial.interest";
    InterestDesc.PriorityBand = OUSimCore::Priority::High;
    InterestDesc.PeriodSteps = 15;
    InterestDesc.bRespectBudget = false;
    InterestDesc.AffinityBand = OUSimCore::Affinity::GameThread;
    InterestDesc.Lane = OUSimCore::LaneSerial;
    SimEngine.Register(InterestDesc, &AOUSurveyGameMode::SimInterestThunk, this);

    // STEP 3/4: stream one interest-band tile (Independent stream lane).
    OUSimCore::SystemDesc VoxelDesc;
    VoxelDesc.Id = "voxel.stream";
    VoxelDesc.PriorityBand = OUSimCore::Priority::Background;
    VoxelDesc.PeriodSteps = 30;
    VoxelDesc.bRespectBudget = true;
    VoxelDesc.AffinityBand = OUSimCore::Affinity::Independent;
    VoxelDesc.Lane = OUSimCore::LaneStream;
    SimEngine.Register(VoxelDesc, &AOUSurveyGameMode::SimVoxelStreamThunk, this);

    // STEP 3/4: mesh mode job counts (Independent mesh lane; may wave with stream).
    OUSimCore::SystemDesc MeshDesc;
    MeshDesc.Id = "mesh.budget";
    MeshDesc.PriorityBand = OUSimCore::Priority::Background;
    MeshDesc.PeriodSteps = 60;
    MeshDesc.bRespectBudget = true;
    MeshDesc.AffinityBand = OUSimCore::Affinity::Independent;
    MeshDesc.Lane = OUSimCore::LaneMesh;
    SimEngine.Register(MeshDesc, &AOUSurveyGameMode::SimMeshBudgetThunk, this);

    bSimCoreReady = true;
}

void AOUSurveyGameMode::SimEnvThunk(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    if (AOUSurveyGameMode* Mode = static_cast<AOUSurveyGameMode*>(UserData))
    {
        Mode->TickEnvironmentEffects();
    }
}

void AOUSurveyGameMode::SimBuilderThunk(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    if (AOUSurveyGameMode* Mode = static_cast<AOUSurveyGameMode*>(UserData))
    {
        Mode->TickBuilderAgent();
    }
}

void AOUSurveyGameMode::SimTwinThunk(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    if (AOUSurveyGameMode* Mode = static_cast<AOUSurveyGameMode*>(UserData))
    {
        Mode->TickTwinSimIntegration();
    }
}

void AOUSurveyGameMode::SimFlightDockThunk(void* UserData, const OUSimCore::StepContext& Ctx)
{
    if (AOUSurveyGameMode* Mode = static_cast<AOUSurveyGameMode*>(UserData))
    {
        Mode->TickDockedFlightRegen(Ctx.FixedDtSeconds);
    }
}

void AOUSurveyGameMode::SimInterestThunk(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    if (AOUSurveyGameMode* Mode = static_cast<AOUSurveyGameMode*>(UserData))
    {
        Mode->TickSpatialInterest();
    }
}

void AOUSurveyGameMode::SimVoxelStreamThunk(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    if (AOUSurveyGameMode* Mode = static_cast<AOUSurveyGameMode*>(UserData))
    {
        Mode->TickVoxelInterestStream();
    }
}

void AOUSurveyGameMode::SimMeshBudgetThunk(void* UserData, const OUSimCore::StepContext& Ctx)
{
    (void)Ctx;
    if (AOUSurveyGameMode* Mode = static_cast<AOUSurveyGameMode*>(UserData))
    {
        Mode->TickMeshBudgetWork();
    }
}

void AOUSurveyGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bSimCoreReady)
    {
        EnsureSimCore();
    }
    SimEngine.Pump(DeltaSeconds);
}

void AOUSurveyGameMode::TickTwinSimIntegration()
{
    if (!SurveyWorld || !bHasCurrentTile || SessionState == nullptr)
    {
        return;
    }

    float PredictedZCm = 0.f;
    FString Observation;
    FString Simulation;
    FString Limit;
    const bool bPredicted = SurveyWorld->GetTwinContactPrediction(
        CurrentTileX, CurrentTileY, PredictedZCm, Observation, Simulation, Limit);

    OUWorldTwin::ContactPrediction Contact;
    Contact.bValid = bPredicted;
    Contact.SimulatedContactZCm = PredictedZCm;
    Contact.SimulatedContactZMeters = PredictedZCm * 0.01f;
    Contact.ObservationText = FStringToUtf8(Observation);
    Contact.SimulationText = FStringToUtf8(Simulation);
    Contact.LimitText = FStringToUtf8(Limit);
    Contact.SoftGroundSettleMeters = OUSampling::SoftGroundSettleForTile(CurrentTileX, CurrentTileY);

    const bool bSoft = OUSampling::IsSoftGroundTile(CurrentTileX, CurrentTileY);
    LastTwinContact = OUTwinSim::TagContact(
        Contact, CurrentTileX, CurrentTileY, bSoft, SimEngine.GetTelemetry());
    bHasTwinContact = true;

    const bool bNewTile = !bHasTwinAuditTile
        || LastTwinAuditTileX != CurrentTileX
        || LastTwinAuditTileY != CurrentTileY;
    if (bPredicted && bNewTile)
    {
        bHasTwinAuditTile = true;
        LastTwinAuditTileX = CurrentTileX;
        LastTwinAuditTileY = CurrentTileY;
        const std::string Detail = OUTwinSim::FormatAuditDetail(LastTwinContact);
        const std::string FpHex = OUTwinSim::FingerprintHex(LastTwinContact.SimFingerprint);
        EnqueueSpeech(ToSpeech(SessionState->Session.NoteTwinSimContact(Detail, FpHex)), false);
    }

    if (AOUPhysicsProbe* Probe = SurveyWorld->GetActivePhysicsProbe())
    {
        if (Probe->HasSettled() && !bProbeSimLabelApplied)
        {
            const FString LabelText = Utf8ToFString(
                OUTwinSim::FormatProbeSettleLabel(Probe->GetSettledZCm(), SimEngine.GetTelemetry()));
            Probe->ApplySimSettleLabel(LabelText);
            bProbeSimLabelApplied = true;
            const std::string Detail = "Probe settle ChaosZ="
                + std::to_string(static_cast<int>(Probe->GetSettledZCm()))
                + " cm at simStep=" + std::to_string(SimEngine.GetTelemetry().StepIndex)
                + " fp=" + OUTwinSim::FingerprintHex(SimEngine.GetTelemetry().Fingerprint)
                + ". " + OUTwinSim::ClaimLimit();
            EnqueueSpeech(
                ToSpeech(SessionState->Session.NoteTwinSimContact(
                    Detail, OUTwinSim::FingerprintHex(SimEngine.GetTelemetry().Fingerprint))),
                false);
        }
        else if (!Probe->HasSettled())
        {
            bProbeSimLabelApplied = false;
        }
    }
}

void AOUSurveyGameMode::TickDockedFlightRegen(float FixedDtSeconds)
{
    if (FlightState.bPiloting)
    {
        return;
    }
    std::string Message;
    const float Altitude = SurveyCraft ? GetCraftAltitudeMeters(SurveyCraft->GetActorLocation()) : 0.f;
    OUFlight::TickFlight(FlightState, FixedDtSeconds, Altitude, 0.f, false, 0.f, Message);
}

void AOUSurveyGameMode::TickSpatialInterest()
{
    const int32 GridDim = SurveyWorld ? SurveyWorld->GetGridDim() : 3;
    OUInterest::Focus FocusPoint = OUInterest::MakeFocus(0, 0, false);
    if (FlightState.bPiloting && SurveyCraft && SurveyWorld)
    {
        int32 TX = 0;
        int32 TY = 0;
        if (SurveyWorld->GetTileIndex(SurveyCraft->GetActorLocation(), TX, TY))
        {
            FocusPoint = OUInterest::MakeFocus(TX, TY, true);
        }
    }
    else if (bHasCurrentTile)
    {
        FocusPoint = OUInterest::MakeFocus(CurrentTileX, CurrentTileY, true);
    }
    InterestSnap = OUInterest::BuildSnapshot(FocusPoint, GridDim);
    bHasInterestSnap = true;
}

void AOUSurveyGameMode::TickVoxelInterestStream()
{
    if (!SurveyWorld || !bHasInterestSnap || InterestSnap.Plans.empty())
    {
        return;
    }
    const int32 Count = static_cast<int32>(InterestSnap.Plans.size());
    for (int32 Attempt = 0; Attempt < Count; ++Attempt)
    {
        const int32 Index = (NextStreamPlanIndex + Attempt) % Count;
        const OUInterest::TilePlan& Plan = InterestSnap.Plans[static_cast<std::size_t>(Index)];
        if (!Plan.bStream)
        {
            continue;
        }
        NextStreamPlanIndex = (Index + 1) % Count;
        FString Result;
        SurveyWorld->StreamTileForInterest(Plan.TileX, Plan.TileY, Plan.ResolutionScale, false, Result);
        return;
    }
}

void AOUSurveyGameMode::TickMeshBudgetWork()
{
    if (!bHasInterestSnap)
    {
        return;
    }
    int32 Deferred = 0;
    int32 NearJobs = 0;
    int32 MidJobs = 0;
    for (const OUInterest::TilePlan& Plan : InterestSnap.Plans)
    {
        if (Plan.Mesh == OUInterest::MeshMode::Deferred)
        {
            ++Deferred;
        }
        else if (Plan.Mesh == OUInterest::MeshMode::DualContouring)
        {
            ++NearJobs;
        }
        else if (Plan.Mesh == OUInterest::MeshMode::SurfaceNets)
        {
            ++MidJobs;
        }
    }
    DeferredMeshJobs = Deferred;
    LastMeshBudgetNote = FString::Printf(
        TEXT("Mesh budget labels: DualContouring=%d SurfaceNets=%d Deferred=%d (Background). Visible walk mesh is the heightfield extract; DualContouring is recorded when it produces triangles."),
        NearJobs,
        MidJobs,
        Deferred);
}

AActor* AOUSurveyGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    if (SurveyWorld)
    {
        SurveyWorld->EnsureBuilt();
        if (SurveyWorld->GetPlayerStartAnchor())
        {
            return SurveyWorld->GetPlayerStartAnchor();
        }
    }
    return Super::ChoosePlayerStart_Implementation(Player);
}

void AOUSurveyGameMode::EnqueueSpeech(const TArray<FOUSpeechLine>& Lines, bool bJumpToNew)
{
    if (SessionState != nullptr)
    {
        const std::vector<std::string> AuditLines = SessionState->Session.AuditJsonLines();
        if (SessionState->FlushedAudit < static_cast<int32>(AuditLines.size()))
        {
            FString Chunk;
            for (int32 Index = SessionState->FlushedAudit; Index < static_cast<int32>(AuditLines.size()); ++Index)
            {
                Chunk += Utf8ToFString(AuditLines[static_cast<std::size_t>(Index)]);
                Chunk += TEXT("\n");
            }
            SessionState->FlushedAudit = static_cast<int32>(AuditLines.size());
            const FString Directory = FPaths::ProjectSavedDir() / TEXT("Audit");
            IFileManager::Get().MakeDirectory(*Directory, true);
            if (SessionState->AuditPath.IsEmpty())
            {
                SessionState->AuditPath = Directory / FString::Printf(TEXT("iona_%s.jsonl"), *Utf8ToFString(SessionState->Session.GetSessionId()));
            }
            FFileHelper::SaveStringToFile(Chunk, *SessionState->AuditPath, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append);
        }
    }
    if (Lines.Num() == 0)
    {
        return;
    }
    const int32 FirstNew = Speech.Num();
    Speech.Append(Lines);
    if (bJumpToNew && IntroSpeechCount > 0 && SpeechIndex >= IntroSpeechCount && FirstNew > SpeechIndex)
    {
        SpeechIndex = FirstNew;
    }
}

void AOUSurveyGameMode::AdvanceSpeech()
{
    if (SpeechIndex < Speech.Num() - 1)
    {
        ++SpeechIndex;
    }
}

void AOUSurveyGameMode::NotifyExplorerReady(APawn* InExplorer)
{
    Explorer = InExplorer;
    if (InExplorer && SurveyWorld)
    {
        const FVector Spawn = SurveyWorld->GetSpawnLocationCm();
        if (InExplorer->GetActorLocation().Z < 100.f && FVector::DistSquared(InExplorer->GetActorLocation(), Spawn) > FMath::Square(300.f))
        {
            InExplorer->SetActorLocation(Spawn);
        }
    }
    if (!Avatar && InExplorer && GetWorld())
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Avatar = GetWorld()->SpawnActor<AOUAvatarAssistant>(AOUAvatarAssistant::StaticClass(), InExplorer->GetActorLocation() + FVector(90.f, 70.f, 20.f), FRotator::ZeroRotator, Params);
        if (Avatar)
        {
            Avatar->SetLeader(InExplorer);
        }
    }
    EnsureSurveyCraft();
}

void AOUSurveyGameMode::NotifyExplorerMoved(const FVector& WorldCm)
{
    if (!SurveyWorld || !SessionState)
    {
        return;
    }
    int32 X = 0;
    int32 Y = 0;
    if (!SurveyWorld->GetTileIndex(WorldCm, X, Y))
    {
        if (!bOutsideNoted)
        {
            bOutsideNoted = true;
            bHasCurrentTile = false;
            EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem("You are outside the surveyed grid. I have no samples here. This is a boundary, not a measurement.")), true);
        }
        return;
    }
    bOutsideNoted = false;
    if (bHasCurrentTile && X == CurrentTileX && Y == CurrentTileY)
    {
        return;
    }
    bHasCurrentTile = true;
    CurrentTileX = X;
    CurrentTileY = Y;
    SurveyWorld->SetCurrentTile(X, Y);
    FGeneratedTile Elevation;
    FGeneratedTile Satellite;
    bool bHasSatellite = false;
    if (!SurveyWorld->GetTilePair(X, Y, Elevation, bHasSatellite, Satellite))
    {
        return;
    }
    const bool bCalibration = SurveyWorld->IsCalibrationTile(X, Y);
    OULogic::Observation Obs = OUSurveyBridge::BuildObservationFromTiles(Elevation, bHasSatellite ? &Satellite : nullptr, bCalibration);

    // Sampling fidelity: platform / weather / multi-pass / uncertainty → confidence scale.
    // STEP 5: enrich with inspectable field-model pass bonuses keyed to sim time + craft band.
    const OULogic::TileRecord* Prior = SessionState->Session.FindTile(X, Y, 0);
    const float SimTime = static_cast<float>(SimEngine.GetTelemetry().SimTimeSeconds);
    FieldSnap = OUFieldModel::BuildSnapshot(
        X,
        Y,
        FlightState.bPiloting,
        FlightState.bPiloting ? FlightState.AltitudeMeters : 0.f,
        FlightState.AltitudeBand,
        SimTime);
    bHasFieldSnap = true;

    OUSampling::Context SampleCtx;
    SampleCtx.PlatformKind = OUSampling::ClassifyPlatform(FlightState.bPiloting, FlightState.AltitudeMeters);
    SampleCtx.AltitudeMeters = FlightState.bPiloting ? FlightState.AltitudeMeters : 0.f;
    SampleCtx.ReliefRangeMeters = Obs.MaxHeight - Obs.MinHeight;
    SampleCtx.StdDevMeters = Obs.StdDev;
    SampleCtx.PriorPassCount = Prior ? std::max(0, Prior->ObservationData.PassCount) : 0;
    SampleCtx.bHasDetailLayer = OUScanLayers::HasDetail(SessionState->Session.ScanLayerRecords, X, Y, 0);
    SampleCtx.TileX = X;
    SampleCtx.TileY = Y;
    SampleCtx.SessionSeconds = SimTime;
    if (SurveyWorld && SurveyWorld->HasWeatherFileSample())
    {
        SampleCtx.bHasFileWeather = true;
        SampleCtx.FileWeather = OUSampling::ClassifyWeatherFromFile(
            SurveyWorld->WeatherWindMps(),
            SurveyWorld->WeatherWindMps() > 0.f,
            TCHAR_TO_UTF8(*SurveyWorld->WeatherLabel()));
    }
    OUFieldModel::EnrichSamplingContext(SampleCtx, FieldSnap);
    const OUSampling::Quality SampleQuality = OUSampling::Evaluate(SampleCtx);
    LastSampleQuality = SampleQuality;
    bHasSampleQuality = true;
    Obs.PlatformLabel = OUSampling::ToString(SampleQuality.PlatformKind);
    Obs.WeatherLabel = OUSampling::ToString(SampleQuality.WeatherKind);
    Obs.EstimatedUncertaintyMeters = SampleQuality.UncertaintyMeters;
    Obs.SamplingConfidenceScale = SampleQuality.ConfidenceScale;
    Obs.PassCount = SampleQuality.PassCount;
    Obs.FootprintMeters = SampleQuality.FootprintMeters;
    if (!Obs.MeasurementNotes.empty())
    {
        Obs.MeasurementNotes += " ";
    }
    Obs.MeasurementNotes += SampleQuality.Summary + " " + SampleQuality.LimitText;

    EnqueueSpeech(ToSpeech(SessionState->Session.Observe(Obs)), true);
    const OULogic::TileRecord* Record = SessionState->Session.FindTile(X, Y, 0);
    const bool bAnomaly = Record && Record->InterpretationData.bAnomalyCandidate;
    SurveyWorld->NotifyTileObserved(X, Y, Obs.SampleCount > 0, bAnomaly, bCalibration);
    if (Obs.SampleCount > 0)
    {
        PushFeedback(
            TEXT("Observed"),
            FString::Printf(
                TEXT("Tile x%d/y%d recorded (%s, u~%.2fm). Samples stay separate from interpretations."),
                X,
                Y,
                UTF8_TO_TCHAR(Obs.PlatformLabel.c_str()),
                Obs.EstimatedUncertaintyMeters),
            true);
    }
    else
    {
        PushFeedback(
            TEXT("Observed"),
            FString::Printf(TEXT("Tile x%d/y%d noted with missing samples — not turned into a zero."), X, Y),
            false);
    }
    MaybeApplyAnomalyExposure(X, Y, bAnomaly);
    MaybeApplyChemicalExposure(X, Y);
}

void AOUSurveyGameMode::HandleHazardOutcome(const FString& Kind, const std::string& Message, bool bDowned)
{
    PushFeedback(
        bDowned ? TEXT("Downed") : Kind,
        Utf8ToFString(Message).Left(160),
        false);
    if (SessionState)
    {
        EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem(Message)), Kind == TEXT("Fall"));
    }
    if (bDowned)
    {
        std::string RescueMessage;
        if (OUHealth::RespawnFromDowned(ExplorerVitals, RescueMessage))
        {
            PushFeedback(TEXT("Rescued"), Utf8ToFString(RescueMessage).Left(160), true);
            if (SessionState)
            {
                EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem(RescueMessage)), false);
            }
        }
        RescueExplorerPawn(Explorer.Get());
    }
}

void AOUSurveyGameMode::NotifyFallHazard(APawn* InExplorer)
{
    std::string Message;
    const float SurveyDropSpeed = OUPhysics::FallImpactSpeedMps(OUPhysics::SurveyFallHeightM);
    float ImpactSpeedMps = SurveyDropSpeed;
    if (InExplorer)
    {
        ImpactSpeedMps = FMath::Max(
            SurveyDropSpeed,
            FMath::Abs(OUPhysics::CmToMeters(InExplorer->GetVelocity().Z)));
    }
    const OUPhysics::FallHazardSample Fall = OUPhysics::SampleFallHazard(
        OUPhysics::SurveyFallHeightM, ImpactSpeedMps);
    const bool bDamaged = OUHealth::ApplyDamage(
        ExplorerVitals,
        Fall.ReadinessDamage,
        OUHealth::HazardKind::Fall,
        Message);
    if (bDamaged)
    {
        HandleHazardOutcome(TEXT("Fall"), Message, ExplorerVitals.State == OUHealth::Status::Downed);
    }
    RescueExplorerPawn(InExplorer ? InExplorer : Explorer.Get());
}

void AOUSurveyGameMode::ApplyFieldKitFromInput()
{
    std::string Message;
    const bool bOk = OUHealth::ApplyFieldKit(ExplorerVitals, IsAtEstablishedFacilityTile(), Message);
    PushFeedback(
        bOk ? TEXT("Field kit") : TEXT("Field kit"),
        Utf8ToFString(Message).Left(160),
        bOk);
    if (SessionState && bOk)
    {
        EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem(Message)), true);
    }
}

void AOUSurveyGameMode::EnsureSurveyCraft()
{
    if (SurveyCraft || !GetWorld())
    {
        return;
    }
    const FVector Pad = GetRescueLocation() + FVector(280.f, -220.f, 160.f);
    FlightGroundRefZCm = GetRescueLocation().Z;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    SurveyCraft = GetWorld()->SpawnActor<AOUSurveyCraft>(AOUSurveyCraft::StaticClass(), Pad, FRotator::ZeroRotator, Params);
    if (SurveyCraft)
    {
        SurveyCraft->SetPadLocation(Pad);
        SurveyCraft->SetStatusLabel(TEXT("Survey craft\nPress L to board\nNot a space sim"));
    }
}

float AOUSurveyGameMode::GetCraftAltitudeMeters(const FVector& WorldCm) const
{
    return FMath::Max(0.f, (WorldCm.Z - FlightGroundRefZCm) * 0.01f);
}

bool AOUSurveyGameMode::IsNearSurveyCraft(const FVector& WorldCm) const
{
    if (!SurveyCraft)
    {
        return false;
    }
    return FVector::DistSquared(WorldCm, SurveyCraft->GetActorLocation()) <= FMath::Square(OUFlight::BoardRangeCm);
}

bool AOUSurveyGameMode::IsPilotingSurveyCraft() const
{
    return FlightState.bPiloting;
}

void AOUSurveyGameMode::ToggleSurveyCraftFromInput()
{
    FString Result;
    const bool bOk = FlightState.bPiloting ? TryDisembarkSurveyCraft(Result) : TryBoardSurveyCraft(Result);
    PushFeedback(TEXT("Flight"), Result.Left(160), bOk);
    if (SessionState)
    {
        EnqueueSpeech(ToSpeech(SessionState->Session.NoteSystem(FStringToUtf8(Result))), true);
    }
}

bool AOUSurveyGameMode::TryBoardSurveyCraft(FString& OutResult)
{
    EnsureSurveyCraft();
    if (!SurveyCraft || !Explorer)
    {
        OutResult = TEXT("Survey craft is not available.");
        return false;
    }
    if (FlightState.bPiloting)
    {
        OutResult = TEXT("Already piloting the survey craft.");
        return false;
    }
    if (!IsNearSurveyCraft(Explorer->GetActorLocation()))
    {
        OutResult = TEXT("Move closer to the survey craft pad to board (L).");
        return false;
    }

    APlayerController* PC = Cast<APlayerController>(Explorer->GetController());
    if (!PC)
    {
        OutResult = TEXT("No player controller available to board.");
        return false;
    }

    std::string Message;
    if (!OUFlight::Board(FlightState, Message))
    {
        OutResult = Utf8ToFString(Message);
        return false;
    }

    FlightGroundRefZCm = GetRescueLocation().Z;
    const FVector BoardAt = SurveyCraft->GetPadLocation();
    SurveyCraft->SetActorLocation(BoardAt);
    Explorer->SetActorHiddenInGame(true);
    Explorer->SetActorEnableCollision(false);
    if (ACharacter* Character = Cast<ACharacter>(Explorer))
    {
        if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
        {
            Move->StopMovementImmediately();
            Move->DisableMovement();
        }
    }
    PC->Possess(SurveyCraft);
    SurveyCraft->SetStatusLabel(TEXT("Survey craft\nPiloting\nNot a space sim"));
    if (Avatar)
    {
        Avatar->SetLeader(SurveyCraft);
    }
    OutResult = Utf8ToFString(Message);
    return true;
}

bool AOUSurveyGameMode::TryDisembarkSurveyCraft(FString& OutResult)
{
    if (!SurveyCraft || !Explorer)
    {
        OutResult = TEXT("Survey craft is not available.");
        return false;
    }
    std::string Message;
    FlightState.AltitudeMeters = GetCraftAltitudeMeters(SurveyCraft->GetActorLocation());
    if (!OUFlight::Disembark(FlightState, Message))
    {
        OutResult = Utf8ToFString(Message);
        return false;
    }

    APlayerController* PC = Cast<APlayerController>(SurveyCraft->GetController());
    const FVector CraftLoc = SurveyCraft->GetActorLocation();
    const FVector LandLoc(CraftLoc.X, CraftLoc.Y, FlightGroundRefZCm + 120.f);
    SurveyCraft->SetActorLocation(SurveyCraft->GetPadLocation());
    SurveyCraft->SetStatusLabel(TEXT("Survey craft\nPress L to board\nNot a space sim"));
    Explorer->SetActorLocation(LandLoc);
    Explorer->SetActorHiddenInGame(false);
    Explorer->SetActorEnableCollision(true);
    if (ACharacter* Character = Cast<ACharacter>(Explorer))
    {
        if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
        {
            Move->SetMovementMode(MOVE_Walking);
        }
    }
    if (PC)
    {
        PC->Possess(Explorer);
    }
    if (Avatar)
    {
        Avatar->SetLeader(Explorer);
    }
    OutResult = Utf8ToFString(Message);
    return true;
}

void AOUSurveyGameMode::NotifyCraftMoved(AOUSurveyCraft* InCraft, const FVector& WorldCm)
{
    if (!InCraft || InCraft != SurveyCraft)
    {
        return;
    }

    const float Altitude = GetCraftAltitudeMeters(WorldCm);
    // Docked pad regen is owned by sim-core flight.dock_regen (STEP 2 fixed steps).
    if (!InCraft->IsPiloted())
    {
        InCraft->SetThrustEffectiveness(1.f);
        InCraft->SetPropellantAvailable(true);
        return;
    }
    InCraft->SetPropellantAvailable(FlightState.Propellant > 0.f);
    const float Thrust = InCraft->GetThrustMagnitude();
    const float VerticalMps = InCraft->GetVerticalSpeedCmPerSec() * 0.01f;
    std::string Message;
    const bool bChanged = OUFlight::TickFlight(
        FlightState,
        GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f,
        Altitude,
        Thrust,
        InCraft->IsBoosting(),
        VerticalMps,
        Message);
    InCraft->SetThrustEffectiveness(FlightState.ThrustEffectiveness);
    if (InCraft->IsPiloted())
    {
        InCraft->SetStatusLabel(FString::Printf(
            TEXT("Survey craft\n%s / %s\n%.0f m  PROP %.0f\nATM %.0f%%"),
            UTF8_TO_TCHAR(OUFlight::ToString(FlightState.CurrentMode)),
            UTF8_TO_TCHAR(OUFlight::ToString(FlightState.AltitudeBand)),
            FlightState.AltitudeMeters,
            FlightState.Propellant,
            FlightState.AtmosphereDensityRatio * 100.f));
        NotifyExplorerMoved(WorldCm);
        if (bChanged && !Message.empty())
        {
            PushFeedback(TEXT("Flight"), Utf8ToFString(Message).Left(160), true);
        }
    }
}

void AOUSurveyGameMode::MaybeApplyAnomalyExposure(int32 TileX, int32 TileY, bool bAnomaly)
{
    if (!bAnomaly)
    {
        return;
    }
    if (bHasExposureTile && LastExposureTileX == TileX && LastExposureTileY == TileY)
    {
        return;
    }
    bHasExposureTile = true;
    LastExposureTileX = TileX;
    LastExposureTileY = TileY;

    std::string Message;
    if (!OUHealth::ApplyDamage(
            ExplorerVitals,
            OUHealth::AnomalyExposureDamage,
            OUHealth::HazardKind::AnomalyExposure,
            Message))
    {
        return;
    }

    HandleHazardOutcome(TEXT("Exposure"), Message, ExplorerVitals.State == OUHealth::Status::Downed);
}

void AOUSurveyGameMode::MaybeApplyChemicalExposure(int32 TileX, int32 TileY)
{
    if (!OUHealth::IsChemicalHazardTile(TileX, TileY))
    {
        return;
    }
    if (bHasChemicalTile && LastChemicalTileX == TileX && LastChemicalTileY == TileY)
    {
        return;
    }
    bHasChemicalTile = true;
    LastChemicalTileX = TileX;
    LastChemicalTileY = TileY;

    std::string Message;
    if (!OUHealth::ApplyChemicalExposure(ExplorerVitals, Message))
    {
        return;
    }

    HandleHazardOutcome(TEXT("Chemical"), Message, ExplorerVitals.State == OUHealth::Status::Downed);
}

void AOUSurveyGameMode::TickEnvironmentEffects()
{
    if (ExplorerVitals.State == OUHealth::Status::Downed)
    {
        return;
    }

    const bool bOnGrid = bHasCurrentTile;
    const bool bChemical = bOnGrid && OUHealth::IsChemicalHazardTile(CurrentTileX, CurrentTileY);
    const bool bFacility = IsAtEstablishedFacilityTile();
    const OUHealth::EnvironmentKind Environment =
        OUHealth::ClassifyEnvironment(bChemical, bFacility, bOnGrid);

    std::string Message;
    // Match prior 0.5 s timer: PeriodSteps=30 at 60 Hz fixed dt.
    const float TickSeconds = SimEngine.GetConfig().FixedDtSeconds * 30.f;
    if (!OUHealth::ApplyPassiveEffects(ExplorerVitals, Environment, TickSeconds, Message))
    {
        return;
    }
    if (Message.empty())
    {
        return;
    }

    HandleHazardOutcome(
        Environment == OUHealth::EnvironmentKind::ChemicalZone ? TEXT("Chemical") : TEXT("Fatigue"),
        Message,
        ExplorerVitals.State == OUHealth::Status::Downed);
}

bool AOUSurveyGameMode::IsAtEstablishedFacilityTile() const
{
    if (!SessionState || !bHasCurrentTile)
    {
        return false;
    }
    for (const OULifecycle::LifecycleRecord& Facility : SessionState->Session.Facilities())
    {
        if (Facility.Kind == OULifecycle::RecordKind::Facility
            && Facility.Status == OULifecycle::EstablishmentStatus::Established
            && Facility.TileX == CurrentTileX
            && Facility.TileY == CurrentTileY)
        {
            return true;
        }
    }
    return false;
}

void AOUSurveyGameMode::RescueExplorerPawn(APawn* InExplorer)
{
    if (!InExplorer)
    {
        return;
    }
    InExplorer->SetActorLocation(GetRescueLocation());
    if (ACharacter* AsCharacter = Cast<ACharacter>(InExplorer))
    {
        if (UCharacterMovementComponent* Move = AsCharacter->GetCharacterMovement())
        {
            Move->StopMovementImmediately();
        }
    }
}

void AOUSurveyGameMode::ObserveCurrentTile()
{
    if (!Explorer)
    {
        if (ObserveAttempts < 20 && GetWorld())
        {
            ++ObserveAttempts;
            GetWorld()->GetTimerManager().SetTimer(ObserveTimer, this, &AOUSurveyGameMode::ObserveCurrentTile, 0.4f, false);
        }
        return;
    }
    NotifyExplorerMoved(Explorer->GetActorLocation());
}

void AOUSurveyGameMode::AuthorizePending()
{
    EnsureSession();
    const OULogic::DecisionResult Decision = SessionState->Session.Authorize();
    EnqueueSpeech(ToSpeech(Decision.Lines), true);
    if (!Decision.Token.bValid)
    {
        PushFeedback(TEXT("Authorize"), TEXT("Nothing waiting to authorize."), false);
        return;
    }
    PushFeedback(
        TEXT("Authorized"),
        FString::Printf(TEXT("%s — executing with a single-use token."), UTF8_TO_TCHAR(OULogic::ToString(Decision.Token.Kind))),
        true);

    FString Outcome = TEXT("No survey world is available.");
    bool bSucceeded = false;
    if (SurveyWorld)
    {
        switch (Decision.Token.Kind)
        {
        case OULogic::ProposalKind::LoadRegion:
            bSucceeded = SurveyWorld->LoadTileIntoVolume(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::PreserveAnomaly:
            SurveyWorld->NotifyAnomalyPreserved(Decision.Token.TileX, Decision.Token.TileY);
            Outcome = TEXT("Unresolved anomaly preserved in the session record and marked in the world. This is not a discovery.");
            bSucceeded = true;
            break;
        case OULogic::ProposalKind::DeployPhysicsProbe:
            bSucceeded = SurveyWorld->DeployPhysicsProbe(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::EstablishFieldFacility:
            bSucceeded = SurveyWorld->EstablishFieldFacility(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::FileResearchHypothesis:
            bSucceeded = SurveyWorld->PlaceResearchHypothesisMarker(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::CommitModularPart:
            bSucceeded = SurveyWorld->PlaceModularPartMarker(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::EstablishModularPart:
            bSucceeded = SurveyWorld->EstablishModularPartMarker(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::RecordReplicationNote:
            bSucceeded = SurveyWorld->PlaceReplicationNoteMarker(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::MountPartOnFacility:
            bSucceeded = SurveyWorld->PlacePartMountMarker(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::RunExperimentRecipe:
            bSucceeded = SurveyWorld->PlaceExperimentRecipeMarker(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::ContributeScanDetail:
            bSucceeded = SurveyWorld->PlaceScanDetailMarker(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::MergeCommunityPack:
            bSucceeded = SurveyWorld->PlaceCommunityPackMergeMarker(Decision.Token.TileX, Decision.Token.TileY, Outcome);
            break;
        case OULogic::ProposalKind::ExportMesh:
        {
            FString MeshPath;
            bSucceeded = SurveyWorld->ExportTile(Decision.Token.TileX, Decision.Token.TileY, MeshPath, Outcome);
            break;
        }
        case OULogic::ProposalKind::RebuildVolume:
            Outcome = SurveyWorld->RebuildVolume();
            bSucceeded = Outcome.StartsWith(TEXT("Rebuilt visible survey mesh from heightfield extract."));
            break;
        case OULogic::ProposalKind::FileFieldReport:
        {
            const FString Directory = FPaths::ProjectSavedDir() / TEXT("Reports");
            IFileManager::Get().MakeDirectory(*Directory, true);
            const FString Path = Directory / FString::Printf(TEXT("field_report_%s.txt"), *Utf8ToFString(SessionState->Session.GetSessionId()));
            bSucceeded = FFileHelper::SaveStringToFile(Utf8ToFString(Decision.Token.Payload), *Path);
            Outcome = bSucceeded ? FString::Printf(TEXT("Field report written to %s"), *Path) : TEXT("Field report write failed.");
            break;
        }
        case OULogic::ProposalKind::None:
            Outcome = TEXT("No executable action for this token.");
            break;
        }
    }
    EnqueueSpeech(ToSpeech(SessionState->Session.NoteExecuted(Decision.Token, FStringToUtf8(Outcome), bSucceeded)), true);
    PushFeedback(
        bSucceeded ? TEXT("Executed") : TEXT("Execute failed"),
        Outcome.Left(160),
        bSucceeded);

    if (bSucceeded
        && (Decision.Token.Kind == OULogic::ProposalKind::EstablishFieldFacility
            || Decision.Token.Kind == OULogic::ProposalKind::FileResearchHypothesis
            || Decision.Token.Kind == OULogic::ProposalKind::CommitModularPart
            || Decision.Token.Kind == OULogic::ProposalKind::EstablishModularPart
            || Decision.Token.Kind == OULogic::ProposalKind::RecordReplicationNote
            || Decision.Token.Kind == OULogic::ProposalKind::MountPartOnFacility
            || Decision.Token.Kind == OULogic::ProposalKind::RunExperimentRecipe
            || Decision.Token.Kind == OULogic::ProposalKind::ContributeScanDetail
            || Decision.Token.Kind == OULogic::ProposalKind::MergeCommunityPack
            || Decision.Token.Kind == OULogic::ProposalKind::FileFieldReport))
    {
        FString PersistPath;
        FString PersistResult;
        PersistSessionCatalog(PersistPath, PersistResult);
    }
}

void AOUSurveyGameMode::DenyPending()
{
    EnsureSession();
    if (SessionState->Session.Pending() == nullptr)
    {
        PushFeedback(TEXT("Deny"), TEXT("Nothing waiting to deny."), false);
        return;
    }
    const FString DeniedKind = Utf8ToFString(OULogic::ToString(SessionState->Session.Pending()->Kind));
    EnqueueSpeech(ToSpeech(SessionState->Session.Deny()), true);
    PushFeedback(TEXT("Denied"), FString::Printf(TEXT("%s will not run."), *DeniedKind), false);
}

void AOUSurveyGameMode::ChallengeCurrent(const FString& Reason)
{
    EnsureSession();
    EnqueueSpeech(ToSpeech(SessionState->Session.Challenge(FStringToUtf8(Reason))), true);
    PushFeedback(TEXT("Challenge"), TEXT("Dissent recorded. Samples and the original interpretation stay."), true);
}

void AOUSurveyGameMode::ToggleAvatar()
{
    EnsureSession();
    if (SessionState->Session.IsPresent())
    {
        EnqueueSpeech(ToSpeech(SessionState->Session.Dismiss()), true);
    }
    else
    {
        EnqueueSpeech(ToSpeech(SessionState->Session.Recall()), true);
    }
}

void AOUSurveyGameMode::ToggleAudit()
{
    bAuditVisible = !bAuditVisible;
}

void AOUSurveyGameMode::ToggleJournal()
{
    bJournalVisible = !bJournalVisible;
    if (bJournalVisible)
    {
        bPartBuilderVisible = false;
        bBuilderAgentVisible = false;
    }
}

void AOUSurveyGameMode::TogglePartBuilder()
{
    bPartBuilderVisible = !bPartBuilderVisible;
    if (bPartBuilderVisible)
    {
        bJournalVisible = false;
        bAuditVisible = false;
        bBuilderAgentVisible = false;
    }
}

void AOUSurveyGameMode::ToggleBuilderAgent()
{
    bBuilderAgentVisible = !bBuilderAgentVisible;
    if (bBuilderAgentVisible)
    {
        bJournalVisible = false;
        bAuditVisible = false;
        bPartBuilderVisible = false;
    }
}

void AOUSurveyGameMode::EnsureBuilderPawn()
{
    if (BuilderPawn || !GetWorld())
    {
        return;
    }
    const FVector SpawnAt = Explorer
        ? Explorer->GetActorLocation() + FVector(-110.f, 90.f, 20.f)
        : (SurveyWorld ? SurveyWorld->GetSpawnLocationCm() + FVector(-110.f, 90.f, 0.f) : FVector(0.f, 0.f, 200.f));
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    BuilderPawn = GetWorld()->SpawnActor<AOUBuilderPawn>(AOUBuilderPawn::StaticClass(), SpawnAt, FRotator::ZeroRotator, Params);
    if (BuilderPawn)
    {
        BuilderPawn->SetDisplayLabel(TEXT("Field Tech"));
        BuilderPawn->SetStatusLine(TEXT("ready"));
    }
}

void AOUSurveyGameMode::SyncBuilderPawnVisual()
{
    if (!BuilderPawn || !SessionState)
    {
        return;
    }
    if (!SessionState->Session.HasBuilderAgent())
    {
        BuilderPawn->SetStatusLine(TEXT("idle"));
        return;
    }
    const OUBuilderAgent::Agent& Agent = SessionState->Session.CurrentBuilderAgent();
    BuilderPawn->SetDisplayLabel(Utf8ToFString(Agent.DisplayName));
    BuilderPawn->SetStatusLine(Utf8ToFString(OUBuilderAgent::ToString(Agent.CurrentStep)));
}

void AOUSurveyGameMode::DispatchBuilderAgentToCurrentTile()
{
    EnsureSession();
    EnsureBuilderPawn();
    bBuilderAgentVisible = true;
    bPartBuilderVisible = false;
    bJournalVisible = false;
    bAuditVisible = false;

    const int32 TileX = bHasCurrentTile ? CurrentTileX : 0;
    const int32 TileY = bHasCurrentTile ? CurrentTileY : 0;
    EnqueueSpeech(
        ToSpeech(SessionState->Session.DispatchBuilderAgent(OUBuilderAgent::DefaultAgentId(), TileX, TileY, 0)),
        true);

    if (BuilderPawn && SurveyWorld)
    {
        const FVector Target = SurveyWorld->GetTileCenterCm(TileX, TileY, 140.f);
        BuilderPawn->SetMoveTarget(Target);
    }
    SyncBuilderPawnVisual();
    PushFeedback(TEXT("Builder"), TEXT("Field Tech dispatched — walks, assembles, then waits for E/X."), true);
}

void AOUSurveyGameMode::TickBuilderAgent()
{
    if (!SessionState || !SessionState->Session.HasBuilderAgent())
    {
        return;
    }

    const OUBuilderAgent::Agent& Agent = SessionState->Session.CurrentBuilderAgent();
    if (BuilderPawn && SurveyWorld
        && (Agent.CurrentStep == OUBuilderAgent::Step::Assigned
            || Agent.CurrentStep == OUBuilderAgent::Step::Traveling))
    {
        if (!BuilderPawn->HasMoveTarget())
        {
            BuilderPawn->SetMoveTarget(SurveyWorld->GetTileCenterCm(Agent.TileX, Agent.TileY, 140.f));
        }
        if (BuilderPawn->HasReachedMoveTarget(140.f))
        {
            BuilderPawn->ClearMoveTarget();
            EnqueueSpeech(ToSpeech(SessionState->Session.NotifyBuilderAgentArrived()), true);
            SyncBuilderPawnVisual();
            if (SessionState->Session.Pending() != nullptr
                && SessionState->Session.Pending()->Kind == OULogic::ProposalKind::CommitModularPart)
            {
                PushFeedback(TEXT("Builder"), TEXT("Commit proposal waiting — E authorize or X deny."), true);
            }
            return;
        }
    }

    // If the agent assembled while blocked on another proposal, retry once the path is clear.
    if (Agent.CurrentStep == OUBuilderAgent::Step::Blocked
        || Agent.CurrentStep == OUBuilderAgent::Step::Proposing)
    {
        if (SessionState->Session.Pending() == nullptr && !SessionState->Session.HasOpenToken())
        {
            EnqueueSpeech(ToSpeech(SessionState->Session.AdvanceBuilderAgent()), true);
            SyncBuilderPawnVisual();
            if (SessionState->Session.Pending() != nullptr
                && SessionState->Session.Pending()->Kind == OULogic::ProposalKind::CommitModularPart)
            {
                PushFeedback(TEXT("Builder"), TEXT("Commit proposal waiting — E authorize or X deny."), true);
            }
        }
    }

    SyncBuilderPawnVisual();
}

void AOUSurveyGameMode::BeginPartBuilderDraft()
{
    EnsureSession();
    if (!bPartBuilderVisible)
    {
        bPartBuilderVisible = true;
        bJournalVisible = false;
        bAuditVisible = false;
    }
    const int32 TileX = bHasCurrentTile ? CurrentTileX : 0;
    const int32 TileY = bHasCurrentTile ? CurrentTileY : 0;
    EnqueueSpeech(ToSpeech(SessionState->Session.BeginPartDraft(TileX, TileY, 0)), true);
    PushFeedback(TEXT("PartBuilder"), TEXT("Draft opened — M mesh, O socket, G propose when ready."), true);
}

void AOUSurveyGameMode::CyclePartBuilderMesh()
{
    EnsureSession();
    if (!bPartBuilderVisible)
    {
        return;
    }
    EnqueueSpeech(ToSpeech(SessionState->Session.CyclePartDraftMesh()), true);
}

void AOUSurveyGameMode::AddPartBuilderSocket()
{
    EnsureSession();
    if (!bPartBuilderVisible)
    {
        return;
    }
    EnqueueSpeech(ToSpeech(SessionState->Session.AddPartDraftSocket()), true);
}

void AOUSurveyGameMode::ClearPartBuilderDraft()
{
    EnsureSession();
    if (!bPartBuilderVisible)
    {
        return;
    }
    EnqueueSpeech(ToSpeech(SessionState->Session.ClearPartDraft()), true);
    PushFeedback(TEXT("PartBuilder"), TEXT("Draft cleared."), true);
}

void AOUSurveyGameMode::ProposePartBuilderCommit()
{
    EnsureSession();
    if (!bPartBuilderVisible)
    {
        bPartBuilderVisible = true;
        bJournalVisible = false;
        bAuditVisible = false;
    }
    EnqueueSpeech(ToSpeech(SessionState->Session.ProposePartCommit()), true);
    if (SessionState->Session.Pending() != nullptr
        && SessionState->Session.Pending()->Kind == OULogic::ProposalKind::CommitModularPart)
    {
        PushFeedback(TEXT("PartBuilder"), TEXT("Commit proposal waiting — E authorize or X deny."), true);
    }
}

void AOUSurveyGameMode::AskAssistant()
{
    EnsureSession();
    EnqueueSpeech(ToSpeech(SessionState->Session.Ask()), true);
}

void AOUSurveyGameMode::RequestFieldReport()
{
    EnsureSession();
    EnqueueSpeech(ToSpeech(SessionState->Session.RequestReport()), true);
    if (SessionState->Session.Pending() != nullptr
        && SessionState->Session.Pending()->Kind == OULogic::ProposalKind::FileFieldReport)
    {
        PushFeedback(TEXT("Report"), TEXT("Field-report proposal waiting — E authorize or X deny."), true);
    }
}

void AOUSurveyGameMode::PersistSessionFromInput()
{
    FString Path;
    FString Result;
    const bool bOk = PersistSessionCatalog(Path, Result);
    PushFeedback(bOk ? TEXT("Saved") : TEXT("Save failed"), Result.Left(160), bOk);
}

void AOUSurveyGameMode::PushFeedback(const FString& Kind, const FString& Text, bool bPositive)
{
    bHasFeedback = true;
    bFeedbackPositive = bPositive;
    FeedbackKind = Kind;
    FeedbackText = Text;
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(
            FeedbackTimer,
            this,
            &AOUSurveyGameMode::ClearFeedback,
            4.0f,
            false);
    }
}

void AOUSurveyGameMode::ClearFeedback()
{
    bHasFeedback = false;
    FeedbackKind.Empty();
    FeedbackText.Empty();
}

bool AOUSurveyGameMode::PersistSessionCatalog(FString& OutPath, FString& OutResult)
{
    EnsureSession();
    const FString SessionDirectory = FPaths::ProjectSavedDir() / TEXT("Sessions");
    const FString PartsDirectory = FPaths::ProjectSavedDir() / TEXT("Parts");
    IFileManager::Get().MakeDirectory(*SessionDirectory, true);
    IFileManager::Get().MakeDirectory(*PartsDirectory, true);

    const FString SessionId = Utf8ToFString(SessionState->Session.GetSessionId());
    OutPath = SessionDirectory / FString::Printf(TEXT("catalog_%s.json"), *SessionId);
    const std::string Json = SessionState->Session.ExportCatalogJson(FStringToUtf8(FDateTime::UtcNow().ToIso8601()));
    const bool bCatalogOk = FFileHelper::SaveStringToFile(Utf8ToFString(Json), *OutPath);

    int32 PartsWritten = 0;
    for (const OUPartRegistry::CommittedPart& Part : SessionState->Session.CommittedParts())
    {
        const FString PartPath = PartsDirectory / FString::Printf(TEXT("%s.json"), *Utf8ToFString(Part.Definition.PartId));
        const FString PartJson = Utf8ToFString(OUSessionPersist::SerializePart(Part));
        if (FFileHelper::SaveStringToFile(PartJson, *PartPath))
        {
            ++PartsWritten;
        }
    }

    SessionState->Session.MarkCatalogPersisted(bCatalogOk);
    if (!bCatalogOk)
    {
        OutResult = TEXT("Failed to write the survey catalog under Saved/Sessions.");
        return false;
    }
    OutResult = FString::Printf(
        TEXT("Wrote survey catalog to %s and %d committed part file(s) under Saved/Parts. %s"),
        *OutPath,
        PartsWritten,
        UTF8_TO_TCHAR(OUSessionPersist::ClaimLimit().c_str()));
    return true;
}

bool AOUSurveyGameMode::RestoreSessionCatalog(FString& OutPath, FString& OutResult)
{
    EnsureSession();
    const FString SessionDirectory = FPaths::ProjectSavedDir() / TEXT("Sessions");
    TArray<FString> CatalogFiles;
    IFileManager::Get().FindFiles(CatalogFiles, *(SessionDirectory / TEXT("catalog_*.json")), true, false);
    if (CatalogFiles.Num() == 0)
    {
        OutPath.Empty();
        OutResult = TEXT("No saved survey catalog was found under Saved/Sessions.");
        return false;
    }

    FString NewestPath;
    FDateTime NewestTime = FDateTime::MinValue();
    for (const FString& FileName : CatalogFiles)
    {
        const FString FullPath = SessionDirectory / FileName;
        const FDateTime Stamp = IFileManager::Get().GetTimeStamp(*FullPath);
        if (Stamp > NewestTime)
        {
            NewestTime = Stamp;
            NewestPath = FullPath;
        }
    }

    FString Json;
    if (!FFileHelper::LoadFileToString(Json, *NewestPath))
    {
        OutPath = NewestPath;
        OutResult = FString::Printf(TEXT("Failed to read survey catalog at %s."), *NewestPath);
        return false;
    }

    std::string ImportError;
    if (!SessionState->Session.ImportCatalogJson(FStringToUtf8(Json), ImportError))
    {
        OutPath = NewestPath;
        OutResult = FString::Printf(
            TEXT("Failed to import survey catalog at %s: %s"),
            *NewestPath,
            *Utf8ToFString(ImportError));
        return false;
    }

    OutPath = NewestPath;
    OutResult = FString::Printf(
        TEXT("Restored survey catalog from %s into this session. Tile observations still need a live walk of the grid. %s"),
        *NewestPath,
        UTF8_TO_TCHAR(OUSessionPersist::ClaimLimit().c_str()));
    return true;
}

FString AOUSurveyGameMode::GetPartsSummary() const
{
    if (SessionState == nullptr)
    {
        return TEXT("Session not open.");
    }
    FString Summary = FString::Printf(TEXT("Committed parts: %d\n"), SessionState->Session.CommittedParts().size());
    for (const OUPartRegistry::CommittedPart& Part : SessionState->Session.CommittedParts())
    {
        Summary += FString::Printf(
            TEXT("- %s (%s) status %s sockets %d fingerprint %s\n"),
            *Utf8ToFString(Part.Definition.PartId),
            *Utf8ToFString(Part.Definition.DisplayName),
            UTF8_TO_TCHAR(OULifecycle::ToString(Part.Lifecycle.Status)),
            Part.Definition.Sockets.size(),
            *Utf8ToFString(Part.CommitFingerprint));
    }
    Summary += FString::Printf(TEXT("Mounts: %d\n"), SessionState->Session.MountedParts().size());
    for (const OUPartRegistry::MountRecord& Mount : SessionState->Session.MountedParts())
    {
        Summary += FString::Printf(
            TEXT("- %s part=%s facility=%s socket=%s\n"),
            *Utf8ToFString(Mount.MountId),
            *Utf8ToFString(Mount.PartId),
            *Utf8ToFString(Mount.FacilityId),
            *Utf8ToFString(Mount.SocketName));
    }
    Summary += UTF8_TO_TCHAR(OUPartRegistry::ClaimLimit().c_str());
    return Summary;
}

FString AOUSurveyGameMode::GetExperimentSummary() const
{
    if (SessionState == nullptr)
    {
        return TEXT("Session not open.");
    }
    return Utf8ToFString(SessionState->Session.ExperimentCatalogText());
}

FString AOUSurveyGameMode::GetScanLayerSummary() const
{
    if (SessionState == nullptr)
    {
        return TEXT("Session not open.");
    }
    return Utf8ToFString(SessionState->Session.ScanLayerCatalogText());
}

bool AOUSurveyGameMode::ExportCommunityPackFile(FString& OutPath, FString& OutResult)
{
    EnsureSession();
    const FString Directory = FPaths::ProjectSavedDir() / TEXT("CommunityPacks");
    IFileManager::Get().MakeDirectory(*Directory, true);
    const FString SessionId = Utf8ToFString(SessionState->Session.GetSessionId());
    OutPath = Directory / FString::Printf(TEXT("pack_%s.json"), *SessionId);
    const std::string Json = SessionState->Session.ExportCommunityPackJson(
        FStringToUtf8(FString::Printf(TEXT("pack.%s"), *SessionId)),
        "Survey scan detail pack",
        FStringToUtf8(FString::Printf(TEXT("session:%s"), *SessionId)),
        FStringToUtf8(FDateTime::UtcNow().ToIso8601()),
        "Exported local higher-quality scan detail overlays with base context.");
    if (Json.find("\"layers\":[]") != std::string::npos)
    {
        OutResult = TEXT("No detail overlays are available to export into a community pack yet.");
        return false;
    }
    const bool bOk = FFileHelper::SaveStringToFile(Utf8ToFString(Json), *OutPath);
    if (!bOk)
    {
        OutResult = TEXT("Failed to write the community pack under Saved/CommunityPacks.");
        return false;
    }
    OutResult = FString::Printf(
        TEXT("Wrote community scan-detail pack to %s. %s"),
        *OutPath,
        UTF8_TO_TCHAR(OUCommunityPack::ClaimLimit().c_str()));
    return true;
}

bool AOUSurveyGameMode::ImportCommunityPackFile(FString& OutPath, FString& OutResult)
{
    EnsureSession();
    const FString Directory = FPaths::ProjectSavedDir() / TEXT("CommunityPacks");
    TArray<FString> PackFiles;
    IFileManager::Get().FindFiles(PackFiles, *(Directory / TEXT("pack_*.json")), true, false);
    if (PackFiles.Num() == 0)
    {
        OutPath.Empty();
        OutResult = TEXT("No community packs were found under Saved/CommunityPacks.");
        return false;
    }

    FString NewestPath;
    FDateTime NewestTime = FDateTime::MinValue();
    for (const FString& FileName : PackFiles)
    {
        const FString FullPath = Directory / FileName;
        const FDateTime Stamp = IFileManager::Get().GetTimeStamp(*FullPath);
        if (Stamp > NewestTime)
        {
            NewestTime = Stamp;
            NewestPath = FullPath;
        }
    }

    FString Json;
    if (!FFileHelper::LoadFileToString(Json, *NewestPath))
    {
        OutPath = NewestPath;
        OutResult = FString::Printf(TEXT("Failed to read community pack at %s."), *NewestPath);
        return false;
    }

    std::string StageError;
    if (!SessionState->Session.StageCommunityPackJson(FStringToUtf8(Json), StageError))
    {
        OutPath = NewestPath;
        OutResult = FString::Printf(
            TEXT("Failed to stage community pack at %s: %s"),
            *NewestPath,
            *Utf8ToFString(StageError));
        return false;
    }

    OutPath = NewestPath;
    OutResult = FString::Printf(
        TEXT("Staged community pack from %s. Authorize Iona's merge proposal (E) to apply overlays locally. %s"),
        *NewestPath,
        UTF8_TO_TCHAR(OUCommunityPack::ClaimLimit().c_str()));
    EnqueueSpeech(ToSpeech(SessionState->Session.Ask()), true);
    return true;
}

FString AOUSurveyGameMode::GetFieldJournalText() const
{
    if (SessionState == nullptr)
    {
        return TEXT("Session not open.");
    }
    return Utf8ToFString(SessionState->Session.FieldJournalText());
}

FString AOUSurveyGameMode::GetPartBuilderPanelText() const
{
    if (SessionState == nullptr)
    {
        return TEXT("Session not open.");
    }
    return Utf8ToFString(SessionState->Session.PartBuilderPanelText());
}

FString AOUSurveyGameMode::GetBuilderAgentStatusText() const
{
    if (SessionState == nullptr)
    {
        return TEXT("Session not open.");
    }
    return Utf8ToFString(SessionState->Session.BuilderAgentStatusText());
}

bool AOUSurveyGameMode::IsAuditVisible() const
{
    return bAuditVisible;
}

bool AOUSurveyGameMode::IsJournalVisible() const
{
    return bJournalVisible;
}

bool AOUSurveyGameMode::IsPartBuilderVisible() const
{
    return bPartBuilderVisible;
}

bool AOUSurveyGameMode::IsBuilderAgentVisible() const
{
    return bBuilderAgentVisible;
}

bool AOUSurveyGameMode::IsAssistantPresent() const
{
    return SessionState == nullptr || SessionState->Session.IsPresent();
}

FString AOUSurveyGameMode::GetCurrentSpeechKind() const
{
    return Speech.IsValidIndex(SpeechIndex) ? Speech[SpeechIndex].Kind : FString();
}

FString AOUSurveyGameMode::GetCurrentSpeechText() const
{
    return Speech.IsValidIndex(SpeechIndex) ? Speech[SpeechIndex].Text : FString();
}

FString AOUSurveyGameMode::GetSpeechProgress() const
{
    if (Speech.Num() == 0)
    {
        return FString();
    }
    return FString::Printf(TEXT("%d/%d"), SpeechIndex + 1, Speech.Num());
}

FString AOUSurveyGameMode::GetProposalPrompt() const
{
    FOUInteractionPrompt Prompt;
    GetInteractionPrompt(Prompt);
    if (Prompt.bShowAuthorizeKeys)
    {
        return FString::Printf(TEXT("%s  E authorize    X deny"), *Prompt.Primary);
    }
    return Prompt.Primary;
}

void AOUSurveyGameMode::GetInteractionPrompt(FOUInteractionPrompt& OutPrompt) const
{
    OutPrompt = FOUInteractionPrompt();
    OUInteract::SessionHints Hints;
    OUInteract::FocusTile Focus;
    if (SessionState)
    {
        const OULogic::Progress Progress = SessionState->Session.GetProgress();
        Hints.bAssistantPresent = SessionState->Session.IsPresent();
        Hints.bHasOpenToken = SessionState->Session.HasOpenToken();
        Hints.MeasuredTiles = Progress.TilesMeasured;
        Hints.TargetMeasuredTiles = OULogic::SurveySession::TargetMeasuredTiles;
        Hints.bCanRequestReport = Progress.bReadyForReport;
        Hints.bJournalHasRecords =
            !SessionState->Session.Facilities().empty()
            || !SessionState->Session.Hypotheses().empty()
            || !SessionState->Session.CommittedParts().empty()
            || !SessionState->Session.ExperimentRuns().empty()
            || !SessionState->Session.ScanLayers().empty();
        Hints.bCatalogDirty = Progress.TilesMeasured > 0 || Hints.bJournalHasRecords;
        Hints.bVitalsImpaired = ExplorerVitals.Hp < ExplorerVitals.MaxHp;
        Hints.bPilotingCraft = FlightState.bPiloting;
        if (!FlightState.bPiloting && Explorer)
        {
            Hints.bNearSurveyCraft = IsNearSurveyCraft(Explorer->GetActorLocation());
        }
        if (const OULogic::Proposal* Pending = SessionState->Session.Pending())
        {
            Hints.bHasPendingProposal = true;
            Hints.PendingKind = OULogic::ToString(Pending->Kind);
            Hints.PendingSummary = Pending->Summary;
        }
    }
    else
    {
        Hints.bVitalsImpaired = ExplorerVitals.Hp < ExplorerVitals.MaxHp;
        Hints.bPilotingCraft = FlightState.bPiloting;
        if (!FlightState.bPiloting && Explorer)
        {
            Hints.bNearSurveyCraft = IsNearSurveyCraft(Explorer->GetActorLocation());
        }
    }
    if (bHasCurrentTile)
    {
        Focus.bValid = true;
        Focus.X = CurrentTileX;
        Focus.Y = CurrentTileY;
        if (SurveyWorld)
        {
            TArray<FOUMinimapTile> Tiles;
            SurveyWorld->GetMinimapTiles(Tiles);
            for (const FOUMinimapTile& Tile : Tiles)
            {
                if (Tile.X == CurrentTileX && Tile.Y == CurrentTileY)
                {
                    Focus.bObserved = Tile.bObserved;
                    Focus.bMeasured = Tile.bMeasured;
                    Focus.bAnomaly = Tile.bAnomaly;
                    Focus.bHarness = Tile.bHarnessArtifact;
                    break;
                }
            }
        }
        if (SessionState)
        {
            if (const OULogic::TileRecord* Record = SessionState->Session.FindTile(CurrentTileX, CurrentTileY, 0))
            {
                Focus.bObserved = true;
                Focus.bMeasured = Record->ObservationData.SampleCount > 0;
                Focus.bAnomaly = Record->InterpretationData.bAnomalyCandidate;
                Focus.bHarness = Record->ObservationData.bHarnessArtifact;
            }
        }
        Focus.bChemicalHazard = OUHealth::IsChemicalHazardTile(CurrentTileX, CurrentTileY);
    }

    OUInteract::FeedbackEvent Feedback;
    const OUInteract::FeedbackEvent* FeedbackPtr = nullptr;
    if (bHasFeedback)
    {
        Feedback.Kind = FStringToUtf8(FeedbackKind);
        Feedback.Text = FStringToUtf8(FeedbackText);
        Feedback.bPositive = bFeedbackPositive;
        FeedbackPtr = &Feedback;
    }

    const OUInteract::PromptFrame Frame = OUInteract::BuildPrompt(Hints, Focus, FeedbackPtr);
    OutPrompt.Mode = Utf8ToFString(OUInteract::ToString(Frame.CurrentMode));
    OutPrompt.Banner = Utf8ToFString(Frame.Banner);
    OutPrompt.Primary = Utf8ToFString(Frame.Primary);
    OutPrompt.Focus = Utf8ToFString(Frame.Focus);
    OutPrompt.Hints = Utf8ToFString(Frame.Hints);
    OutPrompt.bShowAuthorizeKeys = Frame.bShowAuthorizeKeys;
    OutPrompt.bHasFeedback = Frame.bHasFeedback;
    OutPrompt.FeedbackKind = Utf8ToFString(Frame.Feedback.Kind);
    OutPrompt.FeedbackText = Utf8ToFString(Frame.Feedback.Text);
    OutPrompt.bFeedbackPositive = Frame.Feedback.bPositive;
}

FString AOUSurveyGameMode::GetInteractionPromptText() const
{
    FOUInteractionPrompt Prompt;
    GetInteractionPrompt(Prompt);
    FString Text = FString::Printf(
        TEXT("INTERACTION PROMPT\nMode: %s\n%s\n%s\n%s\nKeys: %s\n"),
        *Prompt.Mode,
        *Prompt.Banner,
        *Prompt.Primary,
        *Prompt.Focus,
        *Prompt.Hints);
    if (Prompt.bHasFeedback)
    {
        Text += FString::Printf(TEXT("Feedback (%s): %s\n"), *Prompt.FeedbackKind, *Prompt.FeedbackText);
    }
    Text += Utf8ToFString(OUInteract::ClaimLimit());
    return Text;
}

FString AOUSurveyGameMode::GetStatusText() const
{
    if (SessionState == nullptr)
    {
        return TEXT("Session not open.");
    }
    FString Status = Utf8ToFString(SessionState->Session.ProgressText());
    Status += TEXT("\n");
    Status += Utf8ToFString(OUHealth::FormatHudLine(ExplorerVitals));
    Status += TEXT("\n");
    Status += Utf8ToFString(OUFlight::FormatHudLine(FlightState));
    Status += TEXT("\n");
    Status += GetPhysicsHudLine();
    Status += TEXT("\n");
    if (bHasSampleQuality)
    {
        Status += Utf8ToFString(OUSampling::FormatHudLine(LastSampleQuality));
    }
    else
    {
        Status += TEXT("SAMPLE pending (walk or fly a tile)");
    }
    Status += TEXT("\n");
    Status += Utf8ToFString(SimEngine.FormatHudLine());
    if (bHasTwinContact)
    {
        Status += TEXT("\n");
        Status += Utf8ToFString(OUTwinSim::FormatHudLine(LastTwinContact));
    }
    if (bHasInterestSnap)
    {
        Status += TEXT("\n");
        Status += Utf8ToFString(OUInterest::FormatHudLine(InterestSnap));
    }
    if (bHasFieldSnap)
    {
        Status += TEXT("\n");
        Status += Utf8ToFString(OUFieldModel::FormatHudLine(FieldSnap));
    }
    if (!LastMeshBudgetNote.IsEmpty())
    {
        Status += TEXT("\n");
        Status += LastMeshBudgetNote;
    }
    if (SurveyWorld)
    {
        Status += TEXT("\n");
        Status += SurveyWorld->GetWorldTwinStatusText();
        if (const AOUPhysicsProbe* Probe = SurveyWorld->GetActivePhysicsProbe())
        {
            Status += Probe->HasSettled()
                ? FString::Printf(TEXT("\nChaos probe settled at Z %.0f cm (simulation observation)."), Probe->GetSettledZCm())
                : TEXT("\nChaos probe is still settling under simulated gravity.");
        }
    }
    return Status;
}

void AOUSurveyGameMode::GetVitalsSnapshot(FOUVitalsSnapshot& OutVitals) const
{
    OutVitals = FOUVitalsSnapshot();
    OutVitals.Hp = ExplorerVitals.Hp;
    OutVitals.MaxHp = ExplorerVitals.MaxHp;
    OutVitals.Fraction = ExplorerVitals.MaxHp > 0.f
        ? FMath::Clamp(ExplorerVitals.Hp / ExplorerVitals.MaxHp, 0.f, 1.f)
        : 0.f;
    OutVitals.Status = UTF8_TO_TCHAR(OUHealth::ToString(ExplorerVitals.State));
    OutVitals.HudLine = Utf8ToFString(OUHealth::FormatHudLine(ExplorerVitals));
    OutVitals.Environment = UTF8_TO_TCHAR(OUHealth::ToString(ExplorerVitals.ActiveEnvironment));
    OutVitals.bDowned = ExplorerVitals.State == OUHealth::Status::Downed;
    OutVitals.bHazardActive = ExplorerVitals.ActiveEnvironment != OUHealth::EnvironmentKind::Clear;
}

FString AOUSurveyGameMode::GetVitalsStatusText() const
{
    return Utf8ToFString(OUHealth::FormatStatusText(ExplorerVitals));
}

void AOUSurveyGameMode::GetFlightSnapshot(FOUFlightSnapshot& OutFlight) const
{
    OutFlight = FOUFlightSnapshot();
    OutFlight.Mode = UTF8_TO_TCHAR(OUFlight::ToString(FlightState.CurrentMode));
    OutFlight.Band = UTF8_TO_TCHAR(OUFlight::ToString(FlightState.AltitudeBand));
    OutFlight.AltitudeMeters = FlightState.AltitudeMeters;
    OutFlight.Propellant = FlightState.Propellant;
    OutFlight.MaxPropellant = FlightState.MaxPropellant;
    OutFlight.PropellantFraction = FlightState.MaxPropellant > 0.f
        ? FMath::Clamp(FlightState.Propellant / FlightState.MaxPropellant, 0.f, 1.f)
        : 0.f;
    OutFlight.ThrustFraction = FMath::Clamp(FlightState.ThrustInput, 0.f, 1.f);
    OutFlight.AtmosphereDensityRatio = FlightState.AtmosphereDensityRatio;
    OutFlight.ThrustEffectiveness = FlightState.ThrustEffectiveness;
    OutFlight.HudLine = Utf8ToFString(OUFlight::FormatHudLine(FlightState));
    OutFlight.bPiloting = FlightState.bPiloting;
    OutFlight.bBoosting = FlightState.bBoosting;
}

FString AOUSurveyGameMode::GetFlightStatusText() const
{
    return Utf8ToFString(OUFlight::FormatStatusText(FlightState));
}

void AOUSurveyGameMode::GetSamplingSnapshot(FOUSamplingSnapshot& OutSampling) const
{
    if (bHasSampleQuality)
    {
        OutSampling.Platform = UTF8_TO_TCHAR(OUSampling::ToString(LastSampleQuality.PlatformKind));
        OutSampling.Weather = UTF8_TO_TCHAR(OUSampling::ToString(LastSampleQuality.WeatherKind));
        OutSampling.UncertaintyMeters = LastSampleQuality.UncertaintyMeters;
        OutSampling.ConfidenceScale = LastSampleQuality.ConfidenceScale;
        OutSampling.PassCount = LastSampleQuality.PassCount;
        OutSampling.FootprintMeters = LastSampleQuality.FootprintMeters;
        OutSampling.bSoftGround = LastSampleQuality.bSoftGround;
        OutSampling.HudLine = Utf8ToFString(OUSampling::FormatHudLine(LastSampleQuality));
        OutSampling.bValid = true;
    }
    else
    {
        OutSampling = FOUSamplingSnapshot();
        OutSampling.HudLine = TEXT("SAMPLE pending (walk or fly a tile)");
    }
}

FString AOUSurveyGameMode::GetSamplingStatusText() const
{
    FString Text;
    if (!bHasSampleQuality)
    {
        Text = TEXT("SURVEY SAMPLING\nNo tile sampled yet.\n") + Utf8ToFString(OUSampling::ClaimLimit());
    }
    else
    {
        Text = Utf8ToFString(OUSampling::FormatStatusText(LastSampleQuality));
    }
    if (bHasFieldSnap)
    {
        Text += TEXT("\n");
        Text += Utf8ToFString(OUFieldModel::FormatStatusText(FieldSnap));
    }
    return Text;
}

void AOUSurveyGameMode::GetSimSnapshot(FOUSimSnapshot& OutSim) const
{
    OutSim = FOUSimSnapshot();
    const OUSimCore::Telemetry& Tele = SimEngine.GetTelemetry();
    OutSim.StepIndex = static_cast<int64>(Tele.StepIndex);
    OutSim.SimTimeSeconds = static_cast<float>(Tele.SimTimeSeconds);
    OutSim.FixedDtSeconds = Tele.FixedDtSeconds;
    OutSim.LastSubsteps = Tele.LastSubsteps;
    OutSim.SystemsRegistered = static_cast<int32>(SimEngine.GetSystemStats().size());
    OutSim.FingerprintHex = FString::Printf(TEXT("%016llX"), static_cast<unsigned long long>(Tele.Fingerprint));
    OutSim.HudLine = Utf8ToFString(SimEngine.FormatHudLine());
    OutSim.bValid = bSimCoreReady;
}

FString AOUSurveyGameMode::GetSimStatusText() const
{
    FString Text = Utf8ToFString(SimEngine.FormatStatusText());
    Text += TEXT("\n");
    Text += Utf8ToFString(OUSimPerf::FormatPackagedTelemetry(
        SimEngine.GetTelemetry(),
        bHasInterestSnap ? &InterestSnap : nullptr,
        nullptr));
    Text += TEXT("\n");
    Text += Utf8ToFString(OUSimPerf::BuildDefaultReport().StatusText);
    return Text;
}

FString AOUSurveyGameMode::GetPhysicsHudLine() const
{
    float AltitudeM = 0.f;
    float CraftSpeed = 0.f;
    const bool bPiloting = FlightState.bPiloting;
    if (bPiloting && SurveyCraft)
    {
        AltitudeM = GetCraftAltitudeMeters(SurveyCraft->GetActorLocation());
        CraftSpeed = SurveyCraft->GetSpeedMetersPerSecond();
    }
    else if (Explorer)
    {
        // On foot the SI PHYSICS rho line is the explorer's ISA sample, not the parked pad craft.
        AltitudeM = GetCraftAltitudeMeters(Explorer->GetActorLocation());
    }
    OUPhysics::LocalWeatherSample FileWeather;
    const bool bFileWeather = FillLocalWeatherSample(FileWeather);
    const OUPhysics::AtmosphereSample Air = OUPhysics::SampleSurveyAtmosphere(AltitudeM, bFileWeather ? &FileWeather : nullptr);
    return Utf8ToFString(OUPhysics::FormatHudLine(Air, CraftSpeed, bPiloting));
}

bool AOUSurveyGameMode::FillLocalWeatherSample(OUPhysics::LocalWeatherSample& OutSample) const
{
    OutSample = OUPhysics::LocalWeatherSample{};
    if (!SurveyWorld || !SurveyWorld->HasWeatherFileSample())
    {
        return false;
    }
    OutSample.bValid = true;
    OutSample.TemperatureK = SurveyWorld->WeatherTemperatureK();
    OutSample.PressurePa = SurveyWorld->WeatherPressurePa();
    OutSample.DensityKgPerM3 = SurveyWorld->WeatherDensityKgPerM3();
    return true;
}

FString AOUSurveyGameMode::GetPhysicsStatusText() const
{
    FString Text = Utf8ToFString(OUPhysics::FormatStatusText());
    Text += TEXT("\n");
    Text += GetPhysicsHudLine();
    if (SurveyWorld)
    {
        Text += TEXT("\n");
        Text += SurveyWorld->GetIngestStatusText();
        Text += TEXT("\nSoil: ");
        Text += UTF8_TO_TCHAR(OUPhysics::SoilSourceLabel(SurveyWorld->HasSoilFileSample()));
        Text += TEXT("\nAtmosphere: ");
        Text += UTF8_TO_TCHAR(OUPhysics::AtmosphereSourceLabel(SurveyWorld->HasWeatherFileSample()));
    }
    return Text;
}

FString AOUSurveyGameMode::GetSimPerfStatusText() const
{
    return Utf8ToFString(OUSimPerf::BuildDefaultReport().StatusText);
}

EOUAssistantVisual AOUSurveyGameMode::GetAssistantVisual() const
{
    if (!IsAssistantPresent())
    {
        return EOUAssistantVisual::Dismissed;
    }
    if (SessionState && SessionState->Session.Pending() != nullptr)
    {
        return EOUAssistantVisual::Proposal;
    }
    const FString Kind = GetCurrentSpeechKind();
    if (Kind == TEXT("Observation"))
    {
        return EOUAssistantVisual::Observation;
    }
    if (Kind == TEXT("Interpretation"))
    {
        return EOUAssistantVisual::Interpretation;
    }
    if (Kind == TEXT("Uncertainty"))
    {
        return EOUAssistantVisual::Uncertainty;
    }
    if (Kind == TEXT("Limit"))
    {
        return EOUAssistantVisual::Limit;
    }
    return EOUAssistantVisual::Idle;
}

FVector AOUSurveyGameMode::GetRescueLocation() const
{
    return SurveyWorld ? SurveyWorld->GetSpawnLocationCm() : FVector(0.f, 0.f, 400.f);
}

void AOUSurveyGameMode::GetMinimapTiles(TArray<FOUMinimapTile>& OutTiles) const
{
    OutTiles.Reset();
    if (SurveyWorld)
    {
        SurveyWorld->GetMinimapTiles(OutTiles);
    }
}

void AOUSurveyGameMode::GetAuditTail(TArray<FString>& OutLines) const
{
    OutLines.Reset();
    if (SessionState == nullptr)
    {
        return;
    }
    const std::vector<OULogic::AuditRecord>& Records = SessionState->Session.Audit();
    const int32 Start = FMath::Max(0, static_cast<int32>(Records.size()) - 8);
    for (int32 Index = Start; Index < static_cast<int32>(Records.size()); ++Index)
    {
        const OULogic::AuditRecord& Record = Records[static_cast<std::size_t>(Index)];
        OutLines.Add(FString::Printf(TEXT("%d %s %s %s"), Record.Sequence, *Utf8ToFString(Record.Action), *Utf8ToFString(Record.Subject), Record.bAuthorized ? TEXT("authorized") : TEXT("not-authorized")));
    }
}
