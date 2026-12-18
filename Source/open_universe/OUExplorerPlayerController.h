#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "OUExplorerPlayerController.generated.h"

class AOUSurveyGameMode;

UCLASS()
class OPEN_UNIVERSE_API AOUExplorerPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;

private:
    AOUSurveyGameMode* GetSurveyMode() const;
    void Authorize();
    void Deny();
    void QueryAssistant();
    void Challenge();
    void ToggleAvatar();
    void ToggleAudit();
    void ToggleJournal();
    void TogglePartBuilder();
    void BeginPartBuilderDraft();
    void CyclePartBuilderMesh();
    void AddPartBuilderSocket();
    void ClearPartBuilderDraft();
    void ProposePartBuilderCommit();
    void ToggleBuilderAgent();
    void DispatchBuilderAgent();
    void RequestReport();
    void PersistSession();
    void UseFieldKit();
    void ToggleSurveyCraft();
};
