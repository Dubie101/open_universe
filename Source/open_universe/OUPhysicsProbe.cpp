#include "OUPhysicsProbe.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

AOUPhysicsProbe::AOUPhysicsProbe()
{
    PrimaryActorTick.bCanEverTick = true;

    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    SetRootComponent(Body);
    Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Body->SetCollisionObjectType(ECC_PhysicsBody);
    Body->SetCollisionResponseToAllChannels(ECR_Block);
    Body->SetNotifyRigidBodyCollision(true);
    Body->SetSimulatePhysics(false);
    Body->SetEnableGravity(true);
    Body->SetLinearDamping(0.15f);
    Body->SetAngularDamping(0.4f);
    Body->SetMobility(EComponentMobility::Movable);

    Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
    Label->SetupAttachment(Body);
    Label->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
    Label->SetHorizontalAlignment(EHTA_Center);
    Label->SetVerticalAlignment(EVRTA_TextCenter);
    Label->SetWorldSize(22.f);
    Label->SetTextRenderColor(FColor(220, 200, 120));
    Label->SetText(FText::FromString(TEXT("Physics probe\nChaos simulation\nNot a physical experiment")));
}

void AOUPhysicsProbe::Configure(const FVector& DropLocationCm, float RadiusCm, float MassKg)
{
    if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
    {
        Body->SetStaticMesh(Sphere);
    }
    const float Scale = FMath::Max(0.05f, RadiusCm / 50.f); // default sphere radius is 50 cm
    Body->SetWorldScale3D(FVector(Scale));
    SetActorLocation(DropLocationCm);
    Body->SetMassOverrideInKg(NAME_None, FMath::Max(0.1f, MassKg), true);
    Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Body->SetSimulatePhysics(true);
    Body->SetEnableGravity(true);
    Body->WakeRigidBody();
    bArmed = true;
    bSettled = false;
    SettledTimer = 0.f;

    if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this))
        {
            const FLinearColor ProbeColor(0.82f, 0.55f, 0.18f);
            Material->SetVectorParameterValue(TEXT("Color"), ProbeColor);
            Material->SetVectorParameterValue(TEXT("BaseColor"), ProbeColor);
            Body->SetMaterial(0, Material);
        }
    }
}

void AOUPhysicsProbe::BeginPlay()
{
    Super::BeginPlay();
}

void AOUPhysicsProbe::ApplySimSettleLabel(const FString& LabelText)
{
    if (Label && !LabelText.IsEmpty())
    {
        Label->SetText(FText::FromString(LabelText));
    }
}

void AOUPhysicsProbe::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bArmed || bSettled || !Body)
    {
        return;
    }
    const FVector Velocity = Body->GetPhysicsLinearVelocity();
    if (Velocity.Size() <= SettleSpeedCm)
    {
        SettledTimer += DeltaSeconds;
        if (SettledTimer >= SettleHoldSeconds)
        {
            bSettled = true;
            SettledLocationCm = GetActorLocation();
            if (Label)
            {
                Label->SetText(FText::FromString(FString::Printf(
                    TEXT("Physics probe settled\nChaos Z %.0f cm\nSimulated twin contact"),
                    SettledLocationCm.Z)));
            }
        }
    }
    else
    {
        SettledTimer = 0.f;
    }
}
