#include "OUPhysicsProbe.h"

#include "Logic/OUPhysics.h"
#include "OUSurveyGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/BodyInstance.h"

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
    // Quadratic drag is applied in Tick; Chaos linear damping stays near zero.
    Body->SetLinearDamping(0.02f);
    Body->SetAngularDamping(0.08f);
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
    const OUPhysics::SoilProfile Soil = OUPhysics::CompactedSoilProfile();
    if (UPhysicalMaterial* Contact = NewObject<UPhysicalMaterial>(this))
    {
        Contact->Friction = Soil.StaticFriction;
        Contact->Restitution = OUPhysics::ProbeRestitution;
        Body->SetPhysMaterialOverride(Contact);
    }
    // Chaos sphere inertia is 2/5 m r^2. Scale it to the aluminium thick-shell tensor.
    const float SolidI = 0.4f * FMath::Max(0.1f, MassKg) * FMath::Square(RadiusCm * 0.01f);
    const OUPhysics::InertiaTensor ShellI = OUPhysics::ProbeInertia();
    if (SolidI > KINDA_SMALL_NUMBER)
    {
        const float ScaleI = ShellI.Ixx / SolidI;
        Body->BodyInstance.InertiaTensorScale = FVector(ScaleI);
        Body->BodyInstance.UpdateMassProperties();
    }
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
    FVector Velocity = Body->GetPhysicsLinearVelocity();
    if (Body->IsSimulatingPhysics() && DeltaSeconds > KINDA_SMALL_NUMBER)
    {
        const OUPhysics::Vec3 VelMps{
            OUPhysics::CmToMeters(Velocity.X),
            OUPhysics::CmToMeters(Velocity.Y),
            OUPhysics::CmToMeters(Velocity.Z)};
        const float AltitudeM = FMath::Max(0.f, OUPhysics::CmToMeters(GetActorLocation().Z));
        OUPhysics::LocalWeatherSample FileWeather;
        const OUPhysics::LocalWeatherSample* WeatherPtr = nullptr;
        if (AOUSurveyGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr)
        {
            if (Mode->FillLocalWeatherSample(FileWeather))
            {
                WeatherPtr = &FileWeather;
            }
        }
        const OUPhysics::AtmosphereSample Air = OUPhysics::SampleSurveyAtmosphere(AltitudeM, WeatherPtr);
        const OUPhysics::Vec3 DragN = OUPhysics::QuadraticDragForce(
            VelMps,
            Air.DensityKgPerM3,
            OUPhysics::ProbeDragCoefficient,
            OUPhysics::SphereReferenceAreaM2(OUPhysics::ProbeRadiusM));
        // Unreal force units are kg*cm/s^2, so 1 N = 100 UU.
        Body->AddForce(FVector(DragN.X, DragN.Y, DragN.Z) * 100.f);
        // Chaos applies standard g. Add the inverse-square / Bouguer residual.
        const float LocalG = OUPhysics::LocalGravityMps2(AltitudeM, 0.f);
        const float ResidualG = LocalG - OUPhysics::StandardGravityMetersPerSecond2;
        const float ProbeMassKg = FMath::Max(0.1f, Body->GetMass());
        Body->AddForce(FVector(0.f, 0.f, -ProbeMassKg * ResidualG * 100.f));
        Velocity = Body->GetPhysicsLinearVelocity();
    }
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
