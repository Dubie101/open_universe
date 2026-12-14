#include "OUAvatarAssistant.h"

#include "OUSurveyGameMode.h"
#include "Logic/OULogic.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{

FLinearColor ColorForVisual(EOUAssistantVisual Visual)
{
    switch (Visual)
    {
    case EOUAssistantVisual::Observation:
        return FLinearColor(0.42f, 0.72f, 0.84f);
    case EOUAssistantVisual::Interpretation:
        return FLinearColor(0.9f, 0.72f, 0.34f);
    case EOUAssistantVisual::Uncertainty:
        return FLinearColor(0.72f, 0.58f, 0.86f);
    case EOUAssistantVisual::Proposal:
        return FLinearColor(0.95f, 0.78f, 0.28f);
    case EOUAssistantVisual::Limit:
        return FLinearColor(0.86f, 0.42f, 0.34f);
    case EOUAssistantVisual::Dismissed:
        return FLinearColor(0.2f, 0.2f, 0.2f);
    case EOUAssistantVisual::Idle:
    default:
        return FLinearColor(0.45f, 0.78f, 0.7f);
    }
}

void Paint(UMaterialInstanceDynamic* Material, UStaticMeshComponent* Mesh, const FLinearColor& Color)
{
    if (!Mesh)
    {
        return;
    }
    if (Material)
    {
        Material->SetVectorParameterValue(TEXT("Color"), Color);
        Material->SetVectorParameterValue(TEXT("BaseColor"), Color);
        Mesh->SetMaterial(0, Material);
    }
}

} // namespace

AOUAvatarAssistant::AOUAvatarAssistant()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Root);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeScale3D(FVector(0.55f));

    Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
    Head->SetupAttachment(Root);
    Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Head->SetRelativeLocation(FVector(0.f, 0.f, 42.f));
    Head->SetRelativeScale3D(FVector(0.32f));

    EyeLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EyeLeft"));
    EyeLeft->SetupAttachment(Root);
    EyeLeft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    EyeLeft->SetRelativeLocation(FVector(16.f, -7.f, 46.f));
    EyeLeft->SetRelativeScale3D(FVector(0.06f));

    EyeRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EyeRight"));
    EyeRight->SetupAttachment(Root);
    EyeRight->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    EyeRight->SetRelativeLocation(FVector(16.f, 7.f, 46.f));
    EyeRight->SetRelativeScale3D(FVector(0.06f));

    Halo = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Halo"));
    Halo->SetupAttachment(Root);
    Halo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Halo->SetRelativeLocation(FVector(0.f, 0.f, 78.f));
    Halo->SetRelativeScale3D(FVector(0.72f, 0.72f, 0.04f));

    Glyph = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glyph"));
    Glyph->SetupAttachment(Root);
    Glyph->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Glyph->SetRelativeLocation(FVector(34.f, 0.f, 8.f));
    Glyph->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.28f));

    Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
    Lamp->SetupAttachment(Root);
    Lamp->SetRelativeLocation(FVector(0.f, 0.f, 48.f));
    Lamp->SetIntensity(2200.f);
    Lamp->SetAttenuationRadius(700.f);
    Lamp->SetCastShadows(false);

    NameText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NameText"));
    NameText->SetupAttachment(Root);
    NameText->SetRelativeLocation(FVector(0.f, 0.f, 108.f));
    NameText->SetHorizontalAlignment(EHTA_Center);
    NameText->SetText(FText::FromString(TEXT("Iona\nnot an authority")));
    NameText->SetWorldSize(16.f);
    NameText->SetTextRenderColor(FColor(236, 232, 214));

    SpeechText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SpeechText"));
    SpeechText->SetupAttachment(Root);
    SpeechText->SetRelativeLocation(FVector(0.f, 0.f, 146.f));
    SpeechText->SetHorizontalAlignment(EHTA_Center);
    SpeechText->SetWorldSize(11.f);
    SpeechText->SetTextRenderColor(FColor(230, 236, 232));
}

void AOUAvatarAssistant::BeginPlay()
{
    Super::BeginPlay();
    UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
    if (Sphere)
    {
        Body->SetStaticMesh(Sphere);
        Head->SetStaticMesh(Sphere);
        EyeLeft->SetStaticMesh(Sphere);
        EyeRight->SetStaticMesh(Sphere);
    }
    if (Cylinder)
    {
        Halo->SetStaticMesh(Cylinder);
    }
    if (Cone)
    {
        Glyph->SetStaticMesh(Cone);
    }
    if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        BodyMaterial = UMaterialInstanceDynamic::Create(Base, this);
    }
    NameText->SetText(FText::FromString(FString(UTF8_TO_TCHAR(OULogic::AssistantName())) + TEXT("\nnot an authority")));
    SetActorEnableCollision(false);
}

void AOUAvatarAssistant::SetLeader(APawn* InLeader)
{
    Leader = InLeader;
}

void AOUAvatarAssistant::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AnimTime += DeltaSeconds;

    AOUSurveyGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr;
    const EOUAssistantVisual Visual = Mode ? Mode->GetAssistantVisual() : EOUAssistantVisual::Idle;
    const bool bDismissed = Visual == EOUAssistantVisual::Dismissed;
    SetActorHiddenInGame(bDismissed);
    ApplyVisual(Visual);

    if (APawn* Follow = Leader.Get())
    {
        const FRotator Yaw(0.f, Follow->GetControlRotation().Yaw, 0.f);
        const float Bob = FMath::Sin(AnimTime * 1.6f) * 14.f;
        const FVector Target = Follow->GetActorLocation() + Yaw.RotateVector(FVector(-160.f, 150.f, 70.f)) + FVector(0.f, 0.f, Bob);
        SetActorLocation(FMath::VInterpTo(GetActorLocation(), Target, DeltaSeconds, 5.f));
    }
    FaceCamera();
    if (Halo)
    {
        Halo->AddLocalRotation(FRotator(0.f, 36.f * DeltaSeconds, 0.f));
    }
    if (Glyph)
    {
        const float Wobble = (Visual == EOUAssistantVisual::Uncertainty) ? 80.f : 24.f;
        Glyph->SetRelativeRotation(FRotator(0.f, AnimTime * Wobble, 0.f));
    }

    if (!SpeechText)
    {
        return;
    }
    if (bDismissed || !Mode)
    {
        SpeechText->SetText(FText::GetEmpty());
        return;
    }
    FString Text = Mode->GetCurrentSpeechText();
    if (Text.Len() > 220)
    {
        Text = Text.Left(217) + TEXT("...");
    }
    const FString Kind = Mode->GetCurrentSpeechKind();
    SpeechText->SetText(FText::FromString(Kind.IsEmpty() ? Text : Kind + TEXT(": ") + Text));
}

void AOUAvatarAssistant::ApplyVisual(EOUAssistantVisual Visual)
{
    const FLinearColor Color = ColorForVisual(Visual);
    if (BodyMaterial)
    {
        BodyMaterial->SetVectorParameterValue(TEXT("Color"), Color);
        BodyMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
    }
    Paint(BodyMaterial, Body, Color);
    Paint(BodyMaterial, Head, Color);
    Paint(BodyMaterial, Halo, Color);
    Paint(BodyMaterial, Glyph, Color);
    if (Lamp)
    {
        Lamp->SetLightColor(Color);
        const float Pulse = Visual == EOUAssistantVisual::Proposal ? 1.f + 0.25f * FMath::Sin(AnimTime * 4.f) : 1.f;
        Lamp->SetIntensity((Visual == EOUAssistantVisual::Dismissed ? 0.f : 2200.f) * Pulse);
    }
}

void AOUAvatarAssistant::FaceCamera()
{
    if (!GetWorld())
    {
        return;
    }
    const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
    if (!Controller)
    {
        return;
    }
    const FVector CameraLocation = Controller->PlayerCameraManager ? Controller->PlayerCameraManager->GetCameraLocation() : Controller->GetFocalLocation();
    const FRotator Look = (CameraLocation - GetActorLocation()).Rotation();
    SetActorRotation(FRotator(0.f, Look.Yaw, 0.f));
    if (NameText)
    {
        NameText->SetWorldRotation(FRotator(0.f, Look.Yaw, 0.f));
    }
    if (SpeechText)
    {
        SpeechText->SetWorldRotation(FRotator(0.f, Look.Yaw, 0.f));
    }
}
