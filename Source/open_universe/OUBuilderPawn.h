#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "OUBuilderPawn.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

/**
 * AI-controlled interactive builder character.
 * Driven by AOUSurveyGameMode + portable OUBuilderAgent — no player possession.
 * Assembles PartBuilder drafts and queues authorize-gated commits; does not auto-authorize.
 */
UCLASS()
class OPEN_UNIVERSE_API AOUBuilderPawn : public ACharacter
{
    GENERATED_BODY()

public:
    AOUBuilderPawn();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void SetDisplayLabel(const FString& InLabel);
    void SetStatusLine(const FString& InStatus);
    void SetMoveTarget(const FVector& WorldCm);
    void ClearMoveTarget();
    bool HasMoveTarget() const { return bHasMoveTarget; }
    bool HasReachedMoveTarget(float ToleranceCm = 120.f) const;
    FVector GetMoveTarget() const { return MoveTargetCm; }

private:
    UPROPERTY(VisibleAnywhere, Category = "Builder")
    TObjectPtr<UStaticMeshComponent> BodyMesh;

    UPROPERTY(VisibleAnywhere, Category = "Builder")
    TObjectPtr<UStaticMeshComponent> HeadMesh;

    UPROPERTY(VisibleAnywhere, Category = "Builder")
    TObjectPtr<UPointLightComponent> Lamp;

    UPROPERTY(VisibleAnywhere, Category = "Builder")
    TObjectPtr<UTextRenderComponent> NameText;

    UPROPERTY(VisibleAnywhere, Category = "Builder")
    TObjectPtr<UTextRenderComponent> StatusText;

    bool bHasMoveTarget = false;
    FVector MoveTargetCm = FVector::ZeroVector;
};
