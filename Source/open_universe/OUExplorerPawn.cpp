#include "OUExplorerPawn.h"

#include "OUSurveyGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AOUExplorerPawn::AOUExplorerPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCapsuleComponent()->InitCapsuleSize(42.f, 88.f);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCapsuleComponent()->SetCollisionObjectType(ECC_Pawn);
    GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Block);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(GetCapsuleComponent());
    SpringArm->TargetArmLength = 380.f;
    SpringArm->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
    SpringArm->bUsePawnControlRotation = true;
    SpringArm->bEnableCameraLag = true;
    SpringArm->CameraLagSpeed = 8.f;
    SpringArm->bDoCollisionTest = true;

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

    Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
    Lamp->SetupAttachment(GetCapsuleComponent());
    Lamp->SetRelativeLocation(FVector(20.f, 0.f, 48.f));
    Lamp->SetIntensity(14000.f);
    Lamp->SetAttenuationRadius(3200.f);
    Lamp->SetCastShadows(false);
    Lamp->SetLightColor(FLinearColor(1.f, 0.95f, 0.82f));

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(GetCapsuleComponent());
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
    BodyMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.95f));

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(GetCapsuleComponent());
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 62.f));
    HeadMesh->SetRelativeScale3D(FVector(0.32f));

    if (UCharacterMovementComponent* Move = GetCharacterMovement())
    {
        Move->bOrientRotationToMovement = true;
        Move->RotationRate = FRotator(0.f, 540.f, 0.f);
        Move->JumpZVelocity = 560.f;
        Move->AirControl = 0.85f;
        Move->MaxWalkSpeed = 700.f;
        Move->MaxFlySpeed = 3800.f;
        Move->MaxAcceleration = 4096.f;
        Move->BrakingDecelerationFlying = 2400.f;
        Move->BrakingDecelerationWalking = 1800.f;
        Move->GravityScale = 1.f;
        Move->NavAgentProps.bCanJump = true;
    }
}

void AOUExplorerPawn::BeginPlay()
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
            const FLinearColor Suit(0.18f, 0.28f, 0.34f);
            Material->SetVectorParameterValue(TEXT("Color"), Suit);
            Material->SetVectorParameterValue(TEXT("BaseColor"), Suit);
            BodyMesh->SetMaterial(0, Material);
            HeadMesh->SetMaterial(0, Material);
        }
    }
    if (AOUSurveyGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr)
    {
        Mode->NotifyExplorerReady(this);
    }
}

void AOUExplorerPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bSurveyBoost && GetCharacterMovement() && GetCharacterMovement()->MovementMode != MOVE_Flying)
    {
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    }
    if (bSurveyBoost)
    {
        float Vertical = 0.f;
        if (bAscend)
        {
            Vertical += 1.f;
        }
        if (bDescend)
        {
            Vertical -= 1.f;
        }
        if (!FMath::IsNearlyZero(Vertical))
        {
            AddMovementInput(FVector::UpVector, Vertical);
        }
    }

    AOUSurveyGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr;
    if (!Mode)
    {
        return;
    }
    if (GetActorLocation().Z < -2000.f)
    {
        SetActorLocation(Mode->GetRescueLocation());
        if (UCharacterMovementComponent* Move = GetCharacterMovement())
        {
            Move->StopMovementImmediately();
        }
    }
    Mode->NotifyExplorerMoved(GetActorLocation());
}

void AOUExplorerPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    if (!PlayerInputComponent)
    {
        return;
    }
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AOUExplorerPawn::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AOUExplorerPawn::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AOUExplorerPawn::Turn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AOUExplorerPawn::LookUp);
    PlayerInputComponent->BindAction(TEXT("Boost"), IE_Pressed, this, &AOUExplorerPawn::StartBoost);
    PlayerInputComponent->BindAction(TEXT("Boost"), IE_Released, this, &AOUExplorerPawn::StopBoost);
    PlayerInputComponent->BindAction(TEXT("Ascend"), IE_Pressed, this, &AOUExplorerPawn::AscendPressed);
    PlayerInputComponent->BindAction(TEXT("Ascend"), IE_Released, this, &AOUExplorerPawn::AscendReleased);
    PlayerInputComponent->BindAction(TEXT("Descend"), IE_Pressed, this, &AOUExplorerPawn::DescendPressed);
    PlayerInputComponent->BindAction(TEXT("Descend"), IE_Released, this, &AOUExplorerPawn::DescendReleased);
}

void AOUExplorerPawn::MoveForward(float Value)
{
    if (FMath::IsNearlyZero(Value))
    {
        return;
    }
    const FRotator Control = GetControlRotation();
    const FVector Direction = bSurveyBoost ? Control.Vector() : FRotationMatrix(FRotator(0.f, Control.Yaw, 0.f)).GetUnitAxis(EAxis::X);
    AddMovementInput(Direction, Value);
}

void AOUExplorerPawn::MoveRight(float Value)
{
    if (FMath::IsNearlyZero(Value))
    {
        return;
    }
    const FRotator YawOnly(0.f, GetControlRotation().Yaw, 0.f);
    AddMovementInput(FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y), Value);
}

void AOUExplorerPawn::Turn(float Value)
{
    AddControllerYawInput(Value);
}

void AOUExplorerPawn::LookUp(float Value)
{
    AddControllerPitchInput(Value);
}

void AOUExplorerPawn::StartBoost()
{
    bSurveyBoost = true;
    bUseControllerRotationYaw = true;
    if (UCharacterMovementComponent* Move = GetCharacterMovement())
    {
        Move->bOrientRotationToMovement = false;
        Move->SetMovementMode(MOVE_Flying);
    }
}

void AOUExplorerPawn::StopBoost()
{
    bSurveyBoost = false;
    bUseControllerRotationYaw = false;
    if (UCharacterMovementComponent* Move = GetCharacterMovement())
    {
        Move->bOrientRotationToMovement = true;
        Move->SetMovementMode(MOVE_Falling);
    }
}

void AOUExplorerPawn::AscendPressed()
{
    bAscend = true;
    if (!bSurveyBoost)
    {
        Jump();
    }
}

void AOUExplorerPawn::AscendReleased()
{
    bAscend = false;
    StopJumping();
}

void AOUExplorerPawn::DescendPressed()
{
    bDescend = true;
}

void AOUExplorerPawn::DescendReleased()
{
    bDescend = false;
}
