#pragma once

#include "CoreMinimal.h"
#include "OUSurveyTypes.generated.h"

UENUM(BlueprintType)
enum class EOUAssistantVisual : uint8
{
    Idle,
    Observation,
    Interpretation,
    Uncertainty,
    Proposal,
    Limit,
    Dismissed
};

USTRUCT(BlueprintType)
struct FOUSpeechLine
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Kind;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Text;
};

USTRUCT(BlueprintType)
struct FOUMinimapTile
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    int32 X = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    int32 Y = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bObserved = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bMeasured = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bAnomaly = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bHarnessArtifact = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bLoaded = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bPreserved = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bCurrent = false;
};

/** Context-sensitive interaction prompt for the survey HUD (record guidance, not a score). */
USTRUCT(BlueprintType)
struct FOUInteractionPrompt
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Mode;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Banner;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Primary;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Focus;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Hints;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bShowAuthorizeKeys = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bHasFeedback = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString FeedbackKind;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString FeedbackText;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bFeedbackPositive = true;
};

/** Explorer field-vitals snapshot for the survey HUD (simulation readiness, not medical truth). */
USTRUCT(BlueprintType)
struct FOUVitalsSnapshot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float Hp = 100.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float MaxHp = 100.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float Fraction = 1.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Status;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString HudLine;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Environment;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bDowned = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bHazardActive = false;
};

/** Survey-craft flight snapshot for the HUD (transit labels, not orbital mechanics). */
USTRUCT(BlueprintType)
struct FOUFlightSnapshot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Mode;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Band;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float AltitudeMeters = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float Propellant = 100.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float MaxPropellant = 100.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float PropellantFraction = 1.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float ThrustFraction = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float AtmosphereDensityRatio = 1.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float ThrustEffectiveness = 1.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString HudLine;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bPiloting = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bBoosting = false;
};

USTRUCT(BlueprintType)
struct FOUSamplingSnapshot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Platform;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString Weather;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float UncertaintyMeters = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float ConfidenceScale = 1.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    int32 PassCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float FootprintMeters = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString HudLine;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bSoftGround = false;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bValid = false;
};

/** Portable sim-core telemetry for HUD / console (scheduler, not a finished sim game). */
USTRUCT(BlueprintType)
struct FOUSimSnapshot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    int64 StepIndex = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float SimTimeSeconds = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    float FixedDtSeconds = 0.016667f;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    int32 LastSubsteps = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    int32 SystemsRegistered = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString FingerprintHex;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    FString HudLine;

    UPROPERTY(BlueprintReadOnly, Category = "Survey")
    bool bValid = false;
};
