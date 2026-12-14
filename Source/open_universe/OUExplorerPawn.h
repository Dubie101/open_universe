#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "OUExplorerPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class OPEN_UNIVERSE_API AOUExplorerPawn : public ACharacter
{
    GENERATED_BODY()

public:
    AOUExplorerPawn();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "Survey")
    TObjectPtr<USpringArmComponent> SpringArm;

    UPROPERTY(VisibleAnywhere, Category = "Survey")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(VisibleAnywhere, Category = "Survey")
    TObjectPtr<UPointLightComponent> Lamp;

    UPROPERTY(VisibleAnywhere, Category = "Survey")
    TObjectPtr<UStaticMeshComponent> BodyMesh;

    UPROPERTY(VisibleAnywhere, Category = "Survey")
    TObjectPtr<UStaticMeshComponent> HeadMesh;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void StartBoost();
    void StopBoost();
    void AscendPressed();
    void AscendReleased();
    void DescendPressed();
    void DescendReleased();

    bool bSurveyBoost = false;
    bool bAscend = false;
    bool bDescend = false;
};
