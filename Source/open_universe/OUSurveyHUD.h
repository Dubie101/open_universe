#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"

class UFont;

#include "OUSurveyHUD.generated.h"

UCLASS()
class OPEN_UNIVERSE_API AOUSurveyHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void DrawPanel(float X, float Y, float Width, float Height, const FLinearColor& Color);
    void DrawKeyChip(float X, float Y, const FString& Key, const FString& Label, const FLinearColor& Color);
    float DrawWrapped(UFont* Font, const FString& Text, float X, float Y, float MaxWidth, const FLinearColor& Color, float Scale, int32 MaxLines);
    FLinearColor ColorForKind(const FString& Kind) const;
};
