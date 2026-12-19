#include "OUSurveyCraft.h"

#include "Logic/OUPhysics.h"
#include "OUSurveyGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AOUSurveyCraft::AOUSurveyCraft()
{
    PrimaryActorTick.bCanEverTick = true;
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = true;
    bUseControllerRotationRoll = false;

    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    SetRootComponent(Collision);
    Collision->InitSphereRadius(90.f);
    Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Collision->SetCollisionObjectType(ECC_Pawn);
    Collision->SetCollisionResponseToAllChannels(ECR_Block);
    Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

    Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
    Movement->UpdatedComponent = Collision;
    // SI craft integration owns motion; FloatingPawnMovement stays as the sweep helper.
    Movement->PrimaryComponentTick.bCanEverTick = false;
    Movement->MaxSpeed = OUPhysics::MetersToCm(18.f);
    Movement->Acceleration = OUPhysics::MetersToCm(
        OUPhysics::StandardGravityMetersPerSecond2 * OUPhysics::CraftMaxThrustToWeight);
    Movement->Deceleration = OUPhysics::MetersToCm(OUPhysics::WalkBrakeMps2);

    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(Collision);
    SpringArm->TargetArmLength = 520.f;
    SpringArm->SetRelativeLocation(FVector(0.f, 0.f, 40.f));
    SpringArm->bUsePawnControlRotation = true;
    SpringArm->bEnableCameraLag = true;
    SpringArm->CameraLagSpeed = 10.f;
    SpringArm->bDoCollisionTest = false;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;
    Camera->PostProcessBlendWeight = 1.f;
    Camera->PostProcessSettings.bOverride_AutoExposureMethod = true;
    Camera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
    Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->PostProcessSettings.AutoExposureBias = 10.5f;
    Camera->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    Camera->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;

    HullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HullMesh"));
    HullMesh->SetupAttachment(Collision);
    HullMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HullMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
    HullMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.15f));

    NoseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NoseMesh"));
    NoseMesh->SetupAttachment(Collision);
    NoseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NoseMesh->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
    NoseMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
    NoseMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.7f));

    Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
    Lamp->SetupAttachment(Collision);
    Lamp->SetRelativeLocation(FVector(30.f, 0.f, 20.f));
    Lamp->SetIntensity(18000.f);
    Lamp->SetAttenuationRadius(4200.f);
    Lamp->SetCastShadows(false);
    Lamp->SetLightColor(FLinearColor(0.72f, 0.88f, 1.f));

    Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
    Label->SetupAttachment(Collision);
    Label->SetRelativeLocation(FVector(0.f, 0.f, 140.f));
    Label->SetHorizontalAlignment(EHTA_Center);
    Label->SetVerticalAlignment(EVRTA_TextCenter);
    Label->SetWorldSize(24.f);
    Label->SetTextRenderColor(FColor(170, 210, 230));
    Label->SetText(FText::FromString(TEXT("Survey craft\nSI VTOL transit\nNot a space sim")));
}

void AOUSurveyCraft::BeginPlay()
{
    Super::BeginPlay();
    if (UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
    {
        HullMesh->SetStaticMesh(Cylinder);
    }
    if (UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone")))
    {
        NoseMesh->SetStaticMesh(Cone);
    }
    ApplyCraftMaterials();
    PreviousLocationCm = GetActorLocation();
    if (PadLocationCm.IsNearlyZero())
    {
        PadLocationCm = GetActorLocation();
    }
}

void AOUSurveyCraft::ApplyCraftMaterials()
{
    if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this))
        {
            const FLinearColor Hull(0.22f, 0.32f, 0.4f);
            Material->SetVectorParameterValue(TEXT("Color"), Hull);
            Material->SetVectorParameterValue(TEXT("BaseColor"), Hull);
            HullMesh->SetMaterial(0, Material);
            NoseMesh->SetMaterial(0, Material);
        }
    }
}

void AOUSurveyCraft::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bPiloted && Movement && DeltaSeconds > KINDA_SMALL_NUMBER)
    {
        if (AOUSurveyGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr)
        {
            FOUFlightSnapshot Flight;
            Mode->GetFlightSnapshot(Flight);
            bPropellantAvailable = Flight.Propellant > 0.f;
        }

        OUPhysics::CraftBody Craft = OUPhysics::MakeDefaultCraft();
        const FVector LocationM = GetActorLocation() * 0.01f;
        Craft.Body.PositionM = OUPhysics::Vec3{LocationM.X, LocationM.Y, LocationM.Z};
        Craft.Body.VelocityMps = OUPhysics::Vec3{VelocityMps.X, VelocityMps.Y, VelocityMps.Z};

        OUPhysics::CraftCommand Command;
        Command.Forward = ForwardAxis;
        Command.Right = RightAxis;
        Command.Vertical = (bAscend ? 1.f : 0.f) + (bDescend ? -1.f : 0.f);
        Command.bBoost = bBoost;
        Command.bAltitudeHold = FMath::Abs(Command.Vertical) <= 0.05f;
        Command.bPropellantAvailable = bPropellantAvailable;
        Command.YawDegrees = GetControlRotation().Yaw;
        Command.PitchDegrees = GetControlRotation().Pitch;

        const float AltitudeM = FMath::Max(0.f, (GetActorLocation().Z - PadLocationCm.Z) * 0.01f);
        const int Substeps = OUPhysics::ConsumePawnFixedSteps(PhysicsAccumulatorS, DeltaSeconds);
        float IntegratedSeconds = 0.f;
        for (int Step = 0; Step < Substeps; ++Step)
        {
            OUPhysics::LocalWeatherSample FileWeather;
            const OUPhysics::LocalWeatherSample* WeatherPtr = nullptr;
            if (AOUSurveyGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr)
            {
                if (Mode->FillLocalWeatherSample(FileWeather))
                {
                    WeatherPtr = &FileWeather;
                }
            }
            OUPhysics::StepCraft(Craft, Command, AltitudeM, OUPhysics::PawnFixedDtSeconds, WeatherPtr);
            IntegratedSeconds += OUPhysics::PawnFixedDtSeconds;
        }
        if (Substeps > 0)
        {
            LastThrustCommand = OUPhysics::CraftBurnFraction(Craft, Command);
        }

        if (Substeps > 0)
        {
            const FVector TargetCm(
                OUPhysics::MetersToCm(Craft.Body.PositionM.X),
                OUPhysics::MetersToCm(Craft.Body.PositionM.Y),
                OUPhysics::MetersToCm(Craft.Body.PositionM.Z));
            const FVector DeltaCm = TargetCm - GetActorLocation();
            FHitResult Hit;
            Movement->SafeMoveUpdatedComponent(DeltaCm, GetActorRotation(), true, Hit);
            VelocityMps = FVector(Craft.Body.VelocityMps.X, Craft.Body.VelocityMps.Y, Craft.Body.VelocityMps.Z);
            if (Hit.bBlockingHit)
            {
                Movement->SlideAlongSurface(DeltaCm, 1.f - Hit.Time, Hit.Normal, Hit, true);
                const float IntoSurface = FVector::DotProduct(VelocityMps, Hit.Normal);
                if (IntoSurface < 0.f)
                {
                    VelocityMps -= Hit.Normal * IntoSurface;
                }
                if (Hit.Normal.Z > 0.40f)
                {
                    OUPhysics::Vec3 Vel{VelocityMps.X, VelocityMps.Y, VelocityMps.Z};
                    const OUPhysics::SoilProfile Soil = OUPhysics::CompactedSoilProfile();
                    OUPhysics::ApplyKineticFriction(Vel, IntegratedSeconds, Soil.KineticFriction);
                    VelocityMps = FVector(Vel.X, Vel.Y, Vel.Z);
                }
            }
            SpeedMetersPerSecond = VelocityMps.Size();
            Movement->Velocity = VelocityMps * 100.f;
            ThrustEffectiveness = Craft.LastDensityRatio;
        }
    }
    else if (!bPiloted)
    {
        VelocityMps = FVector::ZeroVector;
        SpeedMetersPerSecond = 0.f;
        LastThrustCommand = 0.f;
        PhysicsAccumulatorS = 0.f;
    }

    const FVector Location = GetActorLocation();
    if (bPiloted)
    {
        // 60 Hz skip frames do not move the actor. Report SI vertical speed so
        // OUFlight Descent/Ascent does not flicker to ~0 above 60 FPS.
        VerticalSpeedCmPerSec = VelocityMps.Z * 100.f;
    }
    else if (DeltaSeconds > KINDA_SMALL_NUMBER)
    {
        VerticalSpeedCmPerSec = (Location.Z - PreviousLocationCm.Z) / DeltaSeconds;
    }
    PreviousLocationCm = Location;

    if (AOUSurveyGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr)
    {
        Mode->NotifyCraftMoved(this, Location);
        if (Location.Z < -2000.f)
        {
            SetActorLocation(Mode->GetRescueLocation() + FVector(0.f, 0.f, 220.f));
            VelocityMps = FVector::ZeroVector;
            if (Movement)
            {
                Movement->StopMovementImmediately();
            }
        }
    }
}

void AOUSurveyCraft::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    if (!PlayerInputComponent)
    {
        return;
    }
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AOUSurveyCraft::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AOUSurveyCraft::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AOUSurveyCraft::Turn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AOUSurveyCraft::LookUp);
    PlayerInputComponent->BindAction(TEXT("Boost"), IE_Pressed, this, &AOUSurveyCraft::StartBoost);
    PlayerInputComponent->BindAction(TEXT("Boost"), IE_Released, this, &AOUSurveyCraft::StopBoost);
    PlayerInputComponent->BindAction(TEXT("Ascend"), IE_Pressed, this, &AOUSurveyCraft::AscendPressed);
    PlayerInputComponent->BindAction(TEXT("Ascend"), IE_Released, this, &AOUSurveyCraft::AscendReleased);
    PlayerInputComponent->BindAction(TEXT("Descend"), IE_Pressed, this, &AOUSurveyCraft::DescendPressed);
    PlayerInputComponent->BindAction(TEXT("Descend"), IE_Released, this, &AOUSurveyCraft::DescendReleased);
}

void AOUSurveyCraft::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);
    bPiloted = true;
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);
}

void AOUSurveyCraft::UnPossessed()
{
    Super::UnPossessed();
    bPiloted = false;
    bBoost = false;
    bAscend = false;
    bDescend = false;
    ForwardAxis = 0.f;
    RightAxis = 0.f;
    VelocityMps = FVector::ZeroVector;
    SpeedMetersPerSecond = 0.f;
    LastThrustCommand = 0.f;
    PhysicsAccumulatorS = 0.f;
    if (Movement)
    {
        Movement->StopMovementImmediately();
    }
}

void AOUSurveyCraft::SetPadLocation(const FVector& WorldCm)
{
    PadLocationCm = WorldCm;
}

float AOUSurveyCraft::GetThrustMagnitude() const
{
    if (!bPiloted)
    {
        return 0.f;
    }
    // OUFlight::TickFlight still treats this as a stick command and applies its own
    // boost and density burn labels. Full descend is collective 0, so it must not
    // report a full-thrust command.
    if (bDescend && !bAscend)
    {
        return 0.f;
    }
    float Mag = FMath::Abs(ForwardAxis) + FMath::Abs(RightAxis);
    if (bAscend)
    {
        Mag += 1.f;
    }
    else if (bPropellantAvailable)
    {
        // Hovering still burns: altitude-hold thrust is a real command, not idle.
        Mag += 0.45f;
    }
    return FMath::Clamp(Mag, 0.f, 1.f);
}

void AOUSurveyCraft::SetStatusLabel(const FString& InLabel)
{
    if (Label)
    {
        Label->SetText(FText::FromString(InLabel));
    }
}

void AOUSurveyCraft::SetThrustEffectiveness(float InEffectiveness)
{
    ThrustEffectiveness = FMath::Clamp(InEffectiveness, 0.05f, 1.f);
}

void AOUSurveyCraft::MoveForward(float Value)
{
    ForwardAxis = Value;
    if (FMath::IsNearlyZero(Value))
    {
        return;
    }
    (void)Value;
}

void AOUSurveyCraft::MoveRight(float Value)
{
    RightAxis = Value;
    if (FMath::IsNearlyZero(Value))
    {
        return;
    }
    (void)Value;
}

void AOUSurveyCraft::Turn(float Value)
{
    AddControllerYawInput(Value);
}

void AOUSurveyCraft::LookUp(float Value)
{
    AddControllerPitchInput(Value);
}

void AOUSurveyCraft::StartBoost()
{
    bBoost = true;
}

void AOUSurveyCraft::StopBoost()
{
    bBoost = false;
}

void AOUSurveyCraft::AscendPressed()
{
    bAscend = true;
}

void AOUSurveyCraft::AscendReleased()
{
    bAscend = false;
}

void AOUSurveyCraft::DescendPressed()
{
    bDescend = true;
}

void AOUSurveyCraft::DescendReleased()
{
    bDescend = false;
}
