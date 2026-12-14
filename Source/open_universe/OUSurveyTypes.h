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
