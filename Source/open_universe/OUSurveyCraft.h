#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "OUSurveyCraft.generated.h"

class UCameraComponent;
class UFloatingPawnMovement;
class UPointLightComponent;
class USphereComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Thin survey-craft vehicle for aerial / transit / survey-orbit skim.
 * Playable field-transit slice — not orbital mechanics and not a space sim.
 */
UCLASS()
class OPEN_UNIVERSE_API AOUSurveyCraft : public APawn
{
    GENERATED_BODY()

public:
    AOUSurveyCraft();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void PossessedBy(AController* NewController) override;
    virtual void UnPossessed() override;

    void SetPadLocation(const FVector& WorldCm);
    FVector GetPadLocation() const { return PadLocationCm; }
    bool IsPiloted() const { return bPiloted; }
    float GetThrustMagnitude() const;
    bool IsBoosting() const { return bBoost; }
    float GetVerticalSpeedCmPerSec() const { return VerticalSpeedCmPerSec; }
    void SetStatusLabel(const FString& InLabel);
    /** Atmosphere-scaled thrust effectiveness from OUFlight (1 = sea-level pad). */
    void SetThrustEffectiveness(float InEffectiveness);
    float GetThrustEffectiveness() const { return ThrustEffectiveness; }
    float GetSpeedMetersPerSecond() const { return SpeedMetersPerSecond; }
    bool HasPropellant() const { return bPropellantAvailable; }
    void SetPropellantAvailable(bool bAvailable) { bPropellantAvailable = bAvailable; }

private:
    UPROPERTY(VisibleAnywhere, Category = "SurveyCraft")
    TObjectPtr<USphereComponent> Collision;

    UPROPERTY(VisibleAnywhere, Category = "SurveyCraft")
    TObjectPtr<UFloatingPawnMovement> Movement;

    UPROPERTY(VisibleAnywhere, Category = "SurveyCraft")
    TObjectPtr<USpringArmComponent> SpringArm;

    UPROPERTY(VisibleAnywhere, Category = "SurveyCraft")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(VisibleAnywhere, Category = "SurveyCraft")
    TObjectPtr<UStaticMeshComponent> HullMesh;

    UPROPERTY(VisibleAnywhere, Category = "SurveyCraft")
    TObjectPtr<UStaticMeshComponent> NoseMesh;

    UPROPERTY(VisibleAnywhere, Category = "SurveyCraft")
    TObjectPtr<UPointLightComponent> Lamp;

    UPROPERTY(VisibleAnywhere, Category = "SurveyCraft")
    TObjectPtr<UTextRenderComponent> Label;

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
    void ApplyCraftMaterials();

    bool bPiloted = false;
    bool bBoost = false;
    bool bAscend = false;
    bool bDescend = false;
    float ForwardAxis = 0.f;
    float RightAxis = 0.f;
    float VerticalSpeedCmPerSec = 0.f;
    float ThrustEffectiveness = 1.f;
    float SpeedMetersPerSecond = 0.f;
    float LastThrustCommand = 0.f;
    float PhysicsAccumulatorS = 0.f;
    bool bPropellantAvailable = true;
    FVector VelocityMps = FVector::ZeroVector;
    FVector PreviousLocationCm = FVector::ZeroVector;
    FVector PadLocationCm = FVector::ZeroVector;
};
