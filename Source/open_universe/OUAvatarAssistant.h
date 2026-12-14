#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OUSurveyTypes.h"
#include "OUAvatarAssistant.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;
class APawn;

UCLASS()
class OPEN_UNIVERSE_API AOUAvatarAssistant : public AActor
{
    GENERATED_BODY()

public:
    AOUAvatarAssistant();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void SetLeader(APawn* InLeader);

private:
    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UStaticMeshComponent> Head;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UStaticMeshComponent> EyeLeft;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UStaticMeshComponent> EyeRight;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UStaticMeshComponent> Halo;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UStaticMeshComponent> Glyph;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UPointLightComponent> Lamp;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UTextRenderComponent> NameText;

    UPROPERTY(VisibleAnywhere, Category = "Avatar")
    TObjectPtr<UTextRenderComponent> SpeechText;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> BodyMaterial;

    TWeakObjectPtr<APawn> Leader;
    float AnimTime = 0.f;

    void ApplyVisual(EOUAssistantVisual Visual);
    void FaceCamera();
};
