#include "OUExplorerPlayerController.h"

#include "OUSurveyGameMode.h"

void AOUExplorerPlayerController::BeginPlay()
{
    Super::BeginPlay();
    bShowMouseCursor = false;
    SetInputMode(FInputModeGameOnly());
}

void AOUExplorerPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!InputComponent)
    {
        return;
    }
    InputComponent->BindAction(TEXT("Authorize"), IE_Pressed, this, &AOUExplorerPlayerController::Authorize);
    InputComponent->BindAction(TEXT("Deny"), IE_Pressed, this, &AOUExplorerPlayerController::Deny);
    InputComponent->BindAction(TEXT("Query"), IE_Pressed, this, &AOUExplorerPlayerController::QueryAssistant);
    InputComponent->BindAction(TEXT("Challenge"), IE_Pressed, this, &AOUExplorerPlayerController::Challenge);
    InputComponent->BindAction(TEXT("ToggleAvatar"), IE_Pressed, this, &AOUExplorerPlayerController::ToggleAvatar);
    InputComponent->BindAction(TEXT("ToggleAudit"), IE_Pressed, this, &AOUExplorerPlayerController::ToggleAudit);
    InputComponent->BindAction(TEXT("ToggleJournal"), IE_Pressed, this, &AOUExplorerPlayerController::ToggleJournal);
    InputComponent->BindAction(TEXT("RequestReport"), IE_Pressed, this, &AOUExplorerPlayerController::RequestReport);
    InputComponent->BindAction(TEXT("PersistSession"), IE_Pressed, this, &AOUExplorerPlayerController::PersistSession);
}

AOUSurveyGameMode* AOUExplorerPlayerController::GetSurveyMode() const
{
    return GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr;
}

void AOUExplorerPlayerController::Authorize()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->AuthorizePending();
    }
}

void AOUExplorerPlayerController::Deny()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->DenyPending();
    }
}

void AOUExplorerPlayerController::QueryAssistant()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->AskAssistant();
    }
}

void AOUExplorerPlayerController::Challenge()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ChallengeCurrent(TEXT("Field dissent: I do not accept this interpretation. The samples stay as recorded."));
    }
}

void AOUExplorerPlayerController::ToggleAvatar()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ToggleAvatar();
    }
}

void AOUExplorerPlayerController::ToggleAudit()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ToggleAudit();
    }
}

void AOUExplorerPlayerController::ToggleJournal()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ToggleJournal();
    }
}

void AOUExplorerPlayerController::RequestReport()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->RequestFieldReport();
    }
}

void AOUExplorerPlayerController::PersistSession()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->PersistSessionFromInput();
    }
}
