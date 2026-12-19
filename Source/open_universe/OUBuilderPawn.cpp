#include "OUBuilderPawn.h"

#include "Logic/OUPhysics.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AOUBuilderPawn::AOUBuilderPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    AutoPossessAI = EAutoPossessAI::Disabled;
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCapsuleComponent()->InitCapsuleSize(40.f, 86.f);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCapsuleComponent()->SetCollisionObjectType(ECC_Pawn);
    GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Block);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(GetCapsuleComponent());
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -18.f));
    BodyMesh->SetRelativeScale3D(FVector(0.4f, 0.4f, 0.9f));

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(GetCapsuleComponent());
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 58.f));
    HeadMesh->SetRelativeScale3D(FVector(0.3f));

    Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
    Lamp->SetupAttachment(GetCapsuleComponent());
    Lamp->SetRelativeLocation(FVector(16.f, 0.f, 44.f));
    Lamp->SetIntensity(9000.f);
    Lamp->SetAttenuationRadius(1800.f);
    Lamp->SetCastShadows(false);
    Lamp->SetLightColor(FLinearColor(0.85f, 0.72f, 0.35f));

    NameText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NameText"));
    NameText->SetupAttachment(GetCapsuleComponent());
    NameText->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
    NameText->SetHorizontalAlignment(EHTA_Center);
    NameText->SetVerticalAlignment(EVRTA_TextCenter);
    NameText->SetWorldSize(28.f);
    NameText->SetTextRenderColor(FColor(230, 200, 120));
    NameText->SetText(FText::FromString(TEXT("Field Tech")));

    StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
    StatusText->SetupAttachment(GetCapsuleComponent());
    StatusText->SetRelativeLocation(FVector(0.f, 0.f, 98.f));
    StatusText->SetHorizontalAlignment(EHTA_Center);
    StatusText->SetVerticalAlignment(EVRTA_TextCenter);
    StatusText->SetWorldSize(18.f);
    StatusText->SetTextRenderColor(FColor(200, 190, 160));
    StatusText->SetText(FText::FromString(TEXT("idle")));

    if (UCharacterMovementComponent* Move = GetCharacterMovement())
    {
        Move->bOrientRotationToMovement = true;
        Move->RotationRate = FRotator(0.f, 480.f, 0.f);
        Move->MaxWalkSpeed = OUPhysics::MetersToCm(OUPhysics::BuilderWalkSpeedMps);
        Move->MaxAcceleration = OUPhysics::MetersToCm(OUPhysics::WalkAccelMps2);
        Move->BrakingDecelerationWalking = OUPhysics::MetersToCm(OUPhysics::WalkBrakeMps2);
        Move->GroundFriction = OUPhysics::CompactedSoilStaticFriction * 8.f;
        Move->GravityScale = 1.f;
        Move->NavAgentProps.bCanJump = false;
    }
}

void AOUBuilderPawn::BeginPlay()
{
    Super::BeginPlay();
    if (UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
    {
        BodyMesh->SetStaticMesh(Cylinder);
    }
    if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
    {
        HeadMesh->SetStaticMesh(Sphere);
    }
    if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this))
        {
            const FLinearColor Suit(0.42f, 0.34f, 0.16f);
            Material->SetVectorParameterValue(TEXT("Color"), Suit);
            Material->SetVectorParameterValue(TEXT("BaseColor"), Suit);
            BodyMesh->SetMaterial(0, Material);
            HeadMesh->SetMaterial(0, Material);
        }
    }
}

void AOUBuilderPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bHasMoveTarget)
    {
        return;
    }
    const FVector Loc = GetActorLocation();
    FVector Delta = MoveTargetCm - Loc;
    Delta.Z = 0.f;
    const float DistSq = Delta.SizeSquared();
    if (DistSq <= FMath::Square(80.f))
    {
        AddMovementInput(FVector::ZeroVector, 0.f);
        return;
    }
    const FVector Dir = Delta.GetSafeNormal();
    AddMovementInput(Dir, 1.f);
}

void AOUBuilderPawn::SetDisplayLabel(const FString& InLabel)
{
    if (NameText)
    {
        NameText->SetText(FText::FromString(InLabel));
    }
}

void AOUBuilderPawn::SetStatusLine(const FString& InStatus)
{
    if (StatusText)
    {
        StatusText->SetText(FText::FromString(InStatus.Left(48)));
    }
}

void AOUBuilderPawn::SetMoveTarget(const FVector& WorldCm)
{
    bHasMoveTarget = true;
    MoveTargetCm = WorldCm;
}

void AOUBuilderPawn::ClearMoveTarget()
{
    bHasMoveTarget = false;
}

bool AOUBuilderPawn::HasReachedMoveTarget(float ToleranceCm) const
{
    if (!bHasMoveTarget)
    {
        return false;
    }
    FVector Delta = MoveTargetCm - GetActorLocation();
    Delta.Z = 0.f;
    return Delta.SizeSquared() <= FMath::Square(ToleranceCm);
}
