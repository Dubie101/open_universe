#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Logic/OUFlight.h"
#include "Logic/OUHealth.h"
#include "Logic/OUSampling.h"
#include "Logic/OUSimCore.h"
#include "Logic/OUTwinSim.h"
#include "Logic/OUInterest.h"
#include "Logic/OUFieldModel.h"
#include "Logic/OUPhysics.h"
#include "OUSurveyTypes.h"
#include "OUSurveyGameMode.generated.h"

class AOUSurveyWorld;
class AOUAvatarAssistant;
class AOUBuilderPawn;
class AOUSurveyCraft;
class APawn;
struct FOUSurveySessionState;

UCLASS()
class OPEN_UNIVERSE_API AOUSurveyGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AOUSurveyGameMode();

    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void BeginDestroy() override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void NotifyExplorerReady(APawn* InExplorer);

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void NotifyExplorerMoved(const FVector& WorldCm);

    /** Fall below the field: apply fall damage, rescue teleport, respawn if downed. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void NotifyFallHazard(APawn* InExplorer);

    /** Apply a field-kit heal (Y). Bonus when standing on an Established facility tile. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ApplyFieldKitFromInput();

    /** Board or disembark the survey craft (L). Thin flight slice — not a space sim. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ToggleSurveyCraftFromInput();

    /** Craft pawn reports motion each tick while spawned. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void NotifyCraftMoved(AOUSurveyCraft* InCraft, const FVector& WorldCm);

    AOUSurveyWorld* GetSurveyWorldActor() const { return SurveyWorld; }
    bool FillLocalWeatherSample(OUPhysics::LocalWeatherSample& OutSample) const;

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void AuthorizePending();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void DenyPending();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ChallengeCurrent(const FString& Reason);

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ToggleAvatar();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ToggleAudit();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void AskAssistant();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void RequestFieldReport();

    /** Persist the portable catalog from player input (P). */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void PersistSessionFromInput();

    /** Write the portable session catalog + committed parts under Saved/. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    bool PersistSessionCatalog(FString& OutPath, FString& OutResult);

    /** Restore the newest portable catalog under Saved/Sessions into this session. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    bool RestoreSessionCatalog(FString& OutPath, FString& OutResult);

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ToggleJournal();

    /** Toggle the in-game PartBuilder assemble panel (B). */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void TogglePartBuilder();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void BeginPartBuilderDraft();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void CyclePartBuilderMesh();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void AddPartBuilderSocket();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ClearPartBuilderDraft();

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ProposePartBuilderCommit();

    /** Toggle the AI builder status panel (K). */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void ToggleBuilderAgent();

    /** Spawn/dispatch an AI builder pawn to the current tile (H). */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void DispatchBuilderAgentToCurrentTile();

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetPartsSummary() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetPartBuilderPanelText() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetBuilderAgentStatusText() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetExperimentSummary() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetScanLayerSummary() const;

    /** Write a community scan-detail pack under Saved/CommunityPacks. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    bool ExportCommunityPackFile(FString& OutPath, FString& OutResult);

    /** Stage the newest community pack under Saved/CommunityPacks for authorize-gated merge. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    bool ImportCommunityPackFile(FString& OutPath, FString& OutResult);

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetFieldJournalText() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    bool IsAuditVisible() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    bool IsJournalVisible() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    bool IsPartBuilderVisible() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    bool IsBuilderAgentVisible() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    bool IsAssistantPresent() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetCurrentSpeechKind() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetCurrentSpeechText() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetSpeechProgress() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetProposalPrompt() const;

    /** Context-sensitive interaction prompt + optional feedback toast for the HUD. */
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void GetInteractionPrompt(FOUInteractionPrompt& OutPrompt) const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetInteractionPromptText() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetStatusText() const;

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void GetVitalsSnapshot(FOUVitalsSnapshot& OutVitals) const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetVitalsStatusText() const;

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void GetFlightSnapshot(FOUFlightSnapshot& OutFlight) const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetFlightStatusText() const;

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void GetSamplingSnapshot(FOUSamplingSnapshot& OutSampling) const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetSamplingStatusText() const;

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void GetSimSnapshot(FOUSimSnapshot& OutSim) const;
    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    FString GetSimPerfStatusText() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetSimStatusText() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetPhysicsHudLine() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FString GetPhysicsStatusText() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    bool IsPilotingSurveyCraft() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    EOUAssistantVisual GetAssistantVisual() const;

    UFUNCTION(BlueprintPure, Category = "Open Universe|Survey")
    FVector GetRescueLocation() const;

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void GetMinimapTiles(TArray<FOUMinimapTile>& OutTiles) const;

    UFUNCTION(BlueprintCallable, Category = "Open Universe|Survey")
    void GetAuditTail(TArray<FString>& OutLines) const;

protected:
    void EnsureSession();
    void EnqueueSpeech(const TArray<FOUSpeechLine>& Lines, bool bJumpToNew);
    void AdvanceSpeech();
    void ObserveCurrentTile();
    void PushFeedback(const FString& Kind, const FString& Text, bool bPositive);
    void ClearFeedback();
    void EnsureBuilderPawn();
    void EnsureSimCore();
    void TickBuilderAgent();
    void TickEnvironmentEffects();
    void SyncBuilderPawnVisual();

    static void SimEnvThunk(void* UserData, const OUSimCore::StepContext& Ctx);
    static void SimBuilderThunk(void* UserData, const OUSimCore::StepContext& Ctx);
    static void SimTwinThunk(void* UserData, const OUSimCore::StepContext& Ctx);
    static void SimFlightDockThunk(void* UserData, const OUSimCore::StepContext& Ctx);
    static void SimInterestThunk(void* UserData, const OUSimCore::StepContext& Ctx);
    static void SimVoxelStreamThunk(void* UserData, const OUSimCore::StepContext& Ctx);
    static void SimMeshBudgetThunk(void* UserData, const OUSimCore::StepContext& Ctx);
    void TickTwinSimIntegration();
    void TickDockedFlightRegen(float FixedDtSeconds);
    void TickSpatialInterest();
    void TickVoxelInterestStream();
    void TickMeshBudgetWork();
    void MaybeApplyAnomalyExposure(int32 TileX, int32 TileY, bool bAnomaly);
    void MaybeApplyChemicalExposure(int32 TileX, int32 TileY);
    void HandleHazardOutcome(const FString& Kind, const std::string& Message, bool bDowned);
    bool IsAtEstablishedFacilityTile() const;
    void RescueExplorerPawn(APawn* InExplorer);
    void EnsureSurveyCraft();
    bool TryBoardSurveyCraft(FString& OutResult);
    bool TryDisembarkSurveyCraft(FString& OutResult);
    float GetCraftAltitudeMeters(const FVector& WorldCm) const;
    bool IsNearSurveyCraft(const FVector& WorldCm) const;

    UPROPERTY()
    TObjectPtr<AOUSurveyWorld> SurveyWorld;

    UPROPERTY()
    TObjectPtr<AOUAvatarAssistant> Avatar;

    UPROPERTY()
    TObjectPtr<AOUBuilderPawn> BuilderPawn;

    UPROPERTY()
    TObjectPtr<AOUSurveyCraft> SurveyCraft;

    UPROPERTY()
    TObjectPtr<APawn> Explorer;

    UPROPERTY()
    TArray<FOUSpeechLine> Speech;

    int32 SpeechIndex = 0;
    int32 IntroSpeechCount = 0;
    int32 ObserveAttempts = 0;
    bool bAuditVisible = false;
    bool bJournalVisible = false;
    bool bPartBuilderVisible = false;
    bool bBuilderAgentVisible = false;
    bool bHasCurrentTile = false;
    bool bOutsideNoted = false;
    int32 CurrentTileX = 0;
    int32 CurrentTileY = 0;
    bool bHasFeedback = false;
    bool bFeedbackPositive = true;
    FString FeedbackKind;
    FString FeedbackText;
    FTimerHandle SpeechTimer;
    FTimerHandle ObserveTimer;
    FTimerHandle FeedbackTimer;

    FOUSurveySessionState* SessionState = nullptr;
    OUSimCore::Engine SimEngine;
    bool bSimCoreReady = false;
    OUTwinSim::TaggedContact LastTwinContact;
    bool bHasTwinContact = false;
    int32 LastTwinAuditTileX = 0;
    int32 LastTwinAuditTileY = 0;
    bool bHasTwinAuditTile = false;
    bool bProbeSimLabelApplied = false;
    OUInterest::Snapshot InterestSnap;
    bool bHasInterestSnap = false;
    int32 NextStreamPlanIndex = 0;
    int32 DeferredMeshJobs = 0;
    FString LastMeshBudgetNote;
    OUFieldModel::Snapshot FieldSnap;
    bool bHasFieldSnap = false;
    OUHealth::Vitals ExplorerVitals = OUHealth::MakeDefault();
    OUFlight::CraftState FlightState = OUFlight::MakeDefault();
    OUSampling::Quality LastSampleQuality;
    bool bHasSampleQuality = false;
    float FlightGroundRefZCm = 0.f;
    bool bHasExposureTile = false;
    int32 LastExposureTileX = 0;
    int32 LastExposureTileY = 0;
    bool bHasChemicalTile = false;
    int32 LastChemicalTileX = 0;
    int32 LastChemicalTileY = 0;
};
