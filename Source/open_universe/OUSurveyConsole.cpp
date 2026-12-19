#include "OUSurveyGameMode.h"
#include "Logic/OULogic.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogOUSurvey, Log, All);

namespace OUSurveyConsolePrivate
{

AOUSurveyGameMode* FindSurveyMode()
{
    if (!GEngine)
    {
        return nullptr;
    }
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (!World)
        {
            continue;
        }
        if (World->WorldType != EWorldType::Game && World->WorldType != EWorldType::PIE && World->WorldType != EWorldType::GamePreview)
        {
            continue;
        }
        if (AOUSurveyGameMode* Mode = World->GetAuthGameMode<AOUSurveyGameMode>())
        {
            return Mode;
        }
    }
    return nullptr;
}

void RunRulesDemo()
{
    const OULogic::DemoResult Demo = OULogic::RunScriptedDemo();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), UTF8_TO_TCHAR(Demo.Transcript.c_str()));
    if (!Demo.bPassed)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("%s"), UTF8_TO_TCHAR(Demo.Failure.c_str()));
    }
    if (GEngine)
    {
        const FString Message = Demo.bPassed
            ? TEXT("Iona rules demo passed. Transcript is in the log. The live survey was not changed.")
            : FString(UTF8_TO_TCHAR(Demo.Failure.c_str()));
        GEngine->AddOnScreenDebugMessage(-1, 12.f, Demo.bPassed ? FColor(180, 220, 170) : FColor(220, 120, 90), Message);
    }
}

void ChallengeCommand(const TArray<FString>& Args)
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.Challenge needs a running survey game."));
        return;
    }
    const FString Reason = Args.Num() > 0 ? FString::Join(Args, TEXT(" ")) : TEXT("Field dissent recorded from the console.");
    Mode->ChallengeCurrent(Reason);
}

void SaveSessionCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.SaveSession needs a running survey game."));
        return;
    }
    FString Path;
    FString Result;
    const bool bOk = Mode->PersistSessionCatalog(Path, Result);
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Result);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 10.f, bOk ? FColor(180, 220, 170) : FColor(220, 120, 90), Result);
    }
}

void ShowProgressCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowProgress needs a running survey game."));
        return;
    }
    const FString Status = Mode->GetStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Status);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(170, 200, 230), Status.Left(240));
    }
}

void ShowInteractCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowInteract needs a running survey game."));
        return;
    }
    const FString Prompt = Mode->GetInteractionPromptText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Prompt);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(210, 200, 140), Prompt.Left(240));
    }
}

void ListPartsCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ListParts needs a running survey game."));
        return;
    }
    const FString Summary = Mode->GetPartsSummary();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Summary);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(180, 210, 170), Summary.Left(240));
    }
}

void ListRecipesCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ListRecipes needs a running survey game."));
        return;
    }
    const FString Summary = Mode->GetExperimentSummary();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Summary);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(190, 200, 160), Summary.Left(240));
    }
}

void ShowJournalCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowJournal needs a running survey game."));
        return;
    }
    const FString Journal = Mode->GetFieldJournalText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Journal);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(170, 190, 210), Journal.Left(240));
    }
}

void ShowPartBuilderCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowPartBuilder needs a running survey game."));
        return;
    }
    Mode->TogglePartBuilder();
    const FString Panel = Mode->GetPartBuilderPanelText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Panel);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(210, 190, 140), Panel.Left(240));
    }
}

void ShowBuilderAgentCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowBuilderAgent needs a running survey game."));
        return;
    }
    Mode->ToggleBuilderAgent();
    const FString Panel = Mode->GetBuilderAgentStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Panel);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(210, 180, 120), Panel.Left(240));
    }
}

void SpawnBuilderCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.SpawnBuilder needs a running survey game."));
        return;
    }
    Mode->DispatchBuilderAgentToCurrentTile();
    const FString Panel = Mode->GetBuilderAgentStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Panel);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(200, 190, 130), Panel.Left(240));
    }
}

void ListScanLayersCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ListScanLayers needs a running survey game."));
        return;
    }
    const FString Summary = Mode->GetScanLayerSummary();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Summary);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(160, 200, 190), Summary.Left(240));
    }
}

void ExportCommunityPackCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ExportCommunityPack needs a running survey game."));
        return;
    }
    FString Path;
    FString Result;
    const bool bOk = Mode->ExportCommunityPackFile(Path, Result);
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Result);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, bOk ? FColor(180, 220, 170) : FColor(220, 120, 90), Result.Left(240));
    }
}

void ImportCommunityPackCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ImportCommunityPack needs a running survey game."));
        return;
    }
    FString Path;
    FString Result;
    const bool bOk = Mode->ImportCommunityPackFile(Path, Result);
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Result);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, bOk ? FColor(180, 220, 170) : FColor(220, 120, 90), Result.Left(240));
    }
}

void LoadSessionCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.LoadSession needs a running survey game."));
        return;
    }
    FString Path;
    FString Result;
    const bool bOk = Mode->RestoreSessionCatalog(Path, Result);
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Result);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 10.f, bOk ? FColor(180, 220, 170) : FColor(220, 120, 90), Result);
    }
}

void ShowVitalsCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowVitals needs a running survey game."));
        return;
    }
    const FString Text = Mode->GetVitalsStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Text);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(210, 180, 140), Text.Left(240));
    }
}

void ApplyFieldKitCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ApplyFieldKit needs a running survey game."));
        return;
    }
    Mode->ApplyFieldKitFromInput();
    const FString Text = Mode->GetVitalsStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Text);
}

void ShowFlightCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowFlight needs a running survey game."));
        return;
    }
    const FString Text = Mode->GetFlightStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Text);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(150, 190, 220), Text.Left(240));
    }
}

void ToggleFlightCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ToggleFlight needs a running survey game."));
        return;
    }
    Mode->ToggleSurveyCraftFromInput();
    const FString Text = Mode->GetFlightStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Text);
}

void ShowSamplingCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowSampling needs a running survey game."));
        return;
    }
    const FString Text = Mode->GetSamplingStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Text);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(180, 200, 140), Text.Left(240));
    }
}

void ShowSimCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowSim needs a running survey game."));
        return;
    }
    const FString Text = Mode->GetSimStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Text);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(150, 190, 210), Text.Left(240));
    }
}

void ShowPhysicsCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowPhysics needs a running survey game."));
        return;
    }
    const FString Text = Mode->GetPhysicsStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Text);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(210, 190, 140), Text.Left(240));
    }
}

void ShowSimPerfCommand()
{
    AOUSurveyGameMode* Mode = FindSurveyMode();
    if (!Mode)
    {
        UE_LOG(LogOUSurvey, Warning, TEXT("ou.ShowSimPerf needs a running survey game."));
        return;
    }
    const FString Text = Mode->GetSimPerfStatusText();
    UE_LOG(LogOUSurvey, Display, TEXT("%s"), *Text);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(160, 180, 200), Text.Left(240));
    }
}

void RegisterSurveyConsole()
{
    static FAutoConsoleCommand RunRulesDemoCommand(
        TEXT("ou.RunRulesDemo"),
        TEXT("Run the portable Iona rules demo. Prints the transcript to the log and does not change the live survey."),
        FConsoleCommandDelegate::CreateStatic(&RunRulesDemo));
    static FAutoConsoleCommand ChallengeConsoleCommand(
        TEXT("ou.Challenge"),
        TEXT("Record a dissent against the current interpretation. Usage: ou.Challenge <reason>"),
        FConsoleCommandWithArgsDelegate::CreateStatic(&ChallengeCommand));
    static FAutoConsoleCommand SaveSessionConsoleCommand(
        TEXT("ou.SaveSession"),
        TEXT("Write the portable survey catalog and committed parts under Saved/Sessions and Saved/Parts."),
        FConsoleCommandDelegate::CreateStatic(&SaveSessionCommand));
    static FAutoConsoleCommand ShowProgressConsoleCommand(
        TEXT("ou.ShowProgress"),
        TEXT("Print the current survey progress / lifecycle status to the log."),
        FConsoleCommandDelegate::CreateStatic(&ShowProgressCommand));
    static FAutoConsoleCommand ShowInteractConsoleCommand(
        TEXT("ou.ShowInteract"),
        TEXT("Print the context-sensitive interaction prompt (focus tile, keys, feedback) to the log."),
        FConsoleCommandDelegate::CreateStatic(&ShowInteractCommand));
    static FAutoConsoleCommand ListPartsConsoleCommand(
        TEXT("ou.ListParts"),
        TEXT("List committed modular parts and socket mounts for the live survey session."),
        FConsoleCommandDelegate::CreateStatic(&ListPartsCommand));
    static FAutoConsoleCommand ListRecipesConsoleCommand(
        TEXT("ou.ListRecipes"),
        TEXT("List experiment recipes, runs, and method capabilities for the live survey session."),
        FConsoleCommandDelegate::CreateStatic(&ListRecipesCommand));
    static FAutoConsoleCommand ShowJournalConsoleCommand(
        TEXT("ou.ShowJournal"),
        TEXT("Print the field journal (facilities, hypotheses, parts, mounts, recipes) to the log."),
        FConsoleCommandDelegate::CreateStatic(&ShowJournalCommand));
    static FAutoConsoleCommand ShowPartBuilderConsoleCommand(
        TEXT("ou.ShowPartBuilder"),
        TEXT("Toggle the in-game PartBuilder panel and print the draft assemble status to the log."),
        FConsoleCommandDelegate::CreateStatic(&ShowPartBuilderCommand));
    static FAutoConsoleCommand ShowBuilderAgentConsoleCommand(
        TEXT("ou.ShowBuilderAgent"),
        TEXT("Toggle the AI builder status panel and print agent FSM status to the log."),
        FConsoleCommandDelegate::CreateStatic(&ShowBuilderAgentCommand));
    static FAutoConsoleCommand SpawnBuilderConsoleCommand(
        TEXT("ou.SpawnBuilder"),
        TEXT("Spawn/dispatch an AI builder pawn to the current tile to assemble and propose a PartBuilder commit."),
        FConsoleCommandDelegate::CreateStatic(&SpawnBuilderCommand));
    static FAutoConsoleCommand ListScanLayersConsoleCommand(
        TEXT("ou.ListScanLayers"),
        TEXT("List base-layer and higher-quality scan-detail overlays for the live survey session."),
        FConsoleCommandDelegate::CreateStatic(&ListScanLayersCommand));
    static FAutoConsoleCommand ExportCommunityPackConsoleCommand(
        TEXT("ou.ExportCommunityPack"),
        TEXT("Write a shareable community scan-detail pack under Saved/CommunityPacks from local detail overlays."),
        FConsoleCommandDelegate::CreateStatic(&ExportCommunityPackCommand));
    static FAutoConsoleCommand ImportCommunityPackConsoleCommand(
        TEXT("ou.ImportCommunityPack"),
        TEXT("Stage the newest Saved/CommunityPacks pack for authorize-gated local merge (E to apply)."),
        FConsoleCommandDelegate::CreateStatic(&ImportCommunityPackCommand));
    static FAutoConsoleCommand LoadSessionConsoleCommand(
        TEXT("ou.LoadSession"),
        TEXT("Restore the newest portable survey catalog under Saved/Sessions into the live session."),
        FConsoleCommandDelegate::CreateStatic(&LoadSessionCommand));
    static FAutoConsoleCommand ShowVitalsConsoleCommand(
        TEXT("ou.ShowVitals"),
        TEXT("Print explorer field-vitals (HP / status / last hazard) to the log. Simulation readiness, not medical truth."),
        FConsoleCommandDelegate::CreateStatic(&ShowVitalsCommand));
    static FAutoConsoleCommand ApplyFieldKitConsoleCommand(
        TEXT("ou.ApplyFieldKit"),
        TEXT("Apply a field-kit heal (same as Y). Bonus when on an Established facility tile."),
        FConsoleCommandDelegate::CreateStatic(&ApplyFieldKitCommand));
    static FAutoConsoleCommand ShowFlightConsoleCommand(
        TEXT("ou.ShowFlight"),
        TEXT("Print survey-craft flight status (mode / band / propellant). Transit labels, not orbital mechanics."),
        FConsoleCommandDelegate::CreateStatic(&ShowFlightCommand));
    static FAutoConsoleCommand ToggleFlightConsoleCommand(
        TEXT("ou.ToggleFlight"),
        TEXT("Board or disembark the survey craft (same as L). Thin flight slice, not a space sim."),
        FConsoleCommandDelegate::CreateStatic(&ToggleFlightCommand));
    static FAutoConsoleCommand ShowSamplingConsoleCommand(
        TEXT("ou.ShowSampling"),
        TEXT("Print survey sampling fidelity (platform / weather / uncertainty). Labeled model, not a validated sensor."),
        FConsoleCommandDelegate::CreateStatic(&ShowSamplingCommand));
    static FAutoConsoleCommand ShowSimConsoleCommand(
        TEXT("ou.ShowSim"),
        TEXT("Print portable sim-core status (fixed step / cadence / fingerprint / packaged telemetry). Not a finished sim game."),
        FConsoleCommandDelegate::CreateStatic(&ShowSimCommand));
    static FAutoConsoleCommand ShowPhysicsConsoleCommand(
        TEXT("ou.ShowPhysics"),
        TEXT("Print SI physics kernel status (standard gravity, ISA density, locomotion, probe, craft). Simulation parameters, not a laboratory measurement."),
        FConsoleCommandDelegate::CreateStatic(&ShowPhysicsCommand));
    static FAutoConsoleCommand ShowSimPerfConsoleCommand(
        TEXT("ou.ShowSimPerf"),
        TEXT("Print STEP 6 stress envelopes (3×3 / 5×5 / 7×7 under soft budget). Portable labels, not a platform benchmark."),
        FConsoleCommandDelegate::CreateStatic(&ShowSimPerfCommand));
    (void)RunRulesDemoCommand;
    (void)ChallengeConsoleCommand;
    (void)SaveSessionConsoleCommand;
    (void)ShowProgressConsoleCommand;
    (void)ShowInteractConsoleCommand;
    (void)ListPartsConsoleCommand;
    (void)ListRecipesConsoleCommand;
    (void)ShowJournalConsoleCommand;
    (void)ShowPartBuilderConsoleCommand;
    (void)ShowBuilderAgentConsoleCommand;
    (void)SpawnBuilderConsoleCommand;
    (void)ListScanLayersConsoleCommand;
    (void)ExportCommunityPackConsoleCommand;
    (void)ImportCommunityPackConsoleCommand;
    (void)LoadSessionConsoleCommand;
    (void)ShowVitalsConsoleCommand;
    (void)ApplyFieldKitConsoleCommand;
    (void)ShowFlightConsoleCommand;
    (void)ToggleFlightConsoleCommand;
    (void)ShowSamplingConsoleCommand;
    (void)ShowSimConsoleCommand;
    (void)ShowPhysicsConsoleCommand;
    (void)ShowSimPerfConsoleCommand;
}

} // namespace OUSurveyConsolePrivate

void OUSurveyTouchConsole()
{
    OUSurveyConsolePrivate::RegisterSurveyConsole();
}
