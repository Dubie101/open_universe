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
    InputComponent->BindAction(TEXT("TogglePartBuilder"), IE_Pressed, this, &AOUExplorerPlayerController::TogglePartBuilder);
    InputComponent->BindAction(TEXT("PartBuilderBegin"), IE_Pressed, this, &AOUExplorerPlayerController::BeginPartBuilderDraft);
    InputComponent->BindAction(TEXT("PartBuilderMesh"), IE_Pressed, this, &AOUExplorerPlayerController::CyclePartBuilderMesh);
    InputComponent->BindAction(TEXT("PartBuilderSocket"), IE_Pressed, this, &AOUExplorerPlayerController::AddPartBuilderSocket);
    InputComponent->BindAction(TEXT("PartBuilderClear"), IE_Pressed, this, &AOUExplorerPlayerController::ClearPartBuilderDraft);
    InputComponent->BindAction(TEXT("PartBuilderPropose"), IE_Pressed, this, &AOUExplorerPlayerController::ProposePartBuilderCommit);
    InputComponent->BindAction(TEXT("ToggleBuilderAgent"), IE_Pressed, this, &AOUExplorerPlayerController::ToggleBuilderAgent);
    InputComponent->BindAction(TEXT("DispatchBuilderAgent"), IE_Pressed, this, &AOUExplorerPlayerController::DispatchBuilderAgent);
    InputComponent->BindAction(TEXT("RequestReport"), IE_Pressed, this, &AOUExplorerPlayerController::RequestReport);
    InputComponent->BindAction(TEXT("PersistSession"), IE_Pressed, this, &AOUExplorerPlayerController::PersistSession);
    InputComponent->BindAction(TEXT("UseFieldKit"), IE_Pressed, this, &AOUExplorerPlayerController::UseFieldKit);
    InputComponent->BindAction(TEXT("ToggleSurveyCraft"), IE_Pressed, this, &AOUExplorerPlayerController::ToggleSurveyCraft);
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

void AOUExplorerPlayerController::TogglePartBuilder()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->TogglePartBuilder();
    }
}

void AOUExplorerPlayerController::BeginPartBuilderDraft()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->BeginPartBuilderDraft();
    }
}

void AOUExplorerPlayerController::CyclePartBuilderMesh()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->CyclePartBuilderMesh();
    }
}

void AOUExplorerPlayerController::AddPartBuilderSocket()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->AddPartBuilderSocket();
    }
}

void AOUExplorerPlayerController::ClearPartBuilderDraft()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ClearPartBuilderDraft();
    }
}

void AOUExplorerPlayerController::ProposePartBuilderCommit()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ProposePartBuilderCommit();
    }
}

void AOUExplorerPlayerController::ToggleBuilderAgent()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ToggleBuilderAgent();
    }
}

void AOUExplorerPlayerController::DispatchBuilderAgent()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->DispatchBuilderAgentToCurrentTile();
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

void AOUExplorerPlayerController::UseFieldKit()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ApplyFieldKitFromInput();
    }
}

void AOUExplorerPlayerController::ToggleSurveyCraft()
{
    if (AOUSurveyGameMode* Mode = GetSurveyMode())
    {
        Mode->ToggleSurveyCraftFromInput();
    }
}
