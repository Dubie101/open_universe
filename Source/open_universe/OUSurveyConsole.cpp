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
    (void)RunRulesDemoCommand;
    (void)ChallengeConsoleCommand;
}

} // namespace OUSurveyConsolePrivate

void OUSurveyTouchConsole()
{
    OUSurveyConsolePrivate::RegisterSurveyConsole();
}
