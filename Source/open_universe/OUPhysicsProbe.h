#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OUPhysicsProbe.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Rigid-body probe that uses Unreal Chaos simulation against the surveyed terrain mesh.
 * Labeled as a simulation twin interaction, not a physical experiment.
 */
UCLASS()
class OPEN_UNIVERSE_API AOUPhysicsProbe : public AActor
{
    GENERATED_BODY()

public:
    AOUPhysicsProbe();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void Configure(const FVector& DropLocationCm, float RadiusCm, float MassKg);
    bool HasSettled() const { return bSettled; }
    FVector GetSettledLocationCm() const { return SettledLocationCm; }
    float GetSettledZCm() const { return SettledLocationCm.Z; }
    /** Overlay a sim-core settle label (Chaos Z stays; step/fp are simulation labels). */
    void ApplySimSettleLabel(const FString& LabelText);

protected:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY()
    TObjectPtr<UTextRenderComponent> Label;

    FVector SettledLocationCm = FVector::ZeroVector;
    float SettleSpeedCm = 12.f;
    float SettleHoldSeconds = 0.35f;
    float SettledTimer = 0.f;
    bool bSettled = false;
    bool bArmed = false;
};
