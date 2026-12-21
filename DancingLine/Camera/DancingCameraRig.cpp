#include "Camera/DancingCameraRig.h"
#include "Camera/CameraComponent.h"
#include "Core/RhythmDirectorSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "LinePawn.h"

ADancingCameraRig::ADancingCameraRig()
{
    PrimaryActorTick.bCanEverTick = true;

    MainCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("MainCameraComponent"));
    SetRootComponent(MainCameraComponent);
}

void ADancingCameraRig::BeginPlay()
{
    Super::BeginPlay();

    if(URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>())
    {
        RhythmDirector -> RegisterResettableObject(this);
    }

    if(APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        // 避免 UE 默认把视角强制抢回 Pawn 身上
        PlayerController -> bAutoManageActiveCameraTarget = false;
        PlayerController -> SetViewTarget(this);
    }

    SnapToLineImmediately();
}

void ADancingCameraRig::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(UWorld* World = GetWorld())
    {
        if(URhythmDirectorSubsystem* RhythmDirector = World -> GetSubsystem<URhythmDirectorSubsystem>())
        {
            RhythmDirector -> UnregisterResettableObject(this);
        }
    }

    Super::EndPlay(EndPlayReason);
}

void ADancingCameraRig::BindTargetLine(ALinePawn* TargetLine)
{
    TargetLinePawn = TargetLine;
    SnapToLineImmediately();
}

void ADancingCameraRig::OnLevelReset_Implementation()
{
    bUsingExternalCamera = false;
    CurrentMode = ECameraRigMode::FollowLine;

    if(APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        PlayerController -> SetViewTarget(this);
    }

    SnapToLineImmediately();
}

void ADancingCameraRig::EnterDetachedTransform(const FTransform& TargetWorldTransform, const float NewBlendSpeed)
{
    CurrentMode = ECameraRigMode::DetachedCinematic;
    DetachedTargetTransform = TargetWorldTransform;
    CinematicBlendSpeed = FMath::Max(0.1f, NewBlendSpeed);
    bUsingExternalCamera = false;

    if(APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        PlayerController -> SetViewTarget(this);
    }
}

void ADancingCameraRig::BlendToExternalCamera(AActor* ExternalCamera, const float BlendTime)
{
    if(ExternalCamera == nullptr)
    {
        return;
    }

    CurrentMode = ECameraRigMode::DetachedCinematic;
    bUsingExternalCamera = true;

    if(APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        PlayerController -> SetViewTargetWithBlend(ExternalCamera, FMath::Max(0.0f, BlendTime), VTBlend_Cubic);
    }
}

void ADancingCameraRig::ReturnToFollowLine(const float BlendTime, const float NewBlendSpeed)
{
    CurrentMode = ECameraRigMode::FollowLine;
    CinematicBlendSpeed = FMath::Max(0.1f, NewBlendSpeed);

    if(bUsingExternalCamera)
    {
        bUsingExternalCamera = false;
        if(APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
        {
            PlayerController -> SetViewTargetWithBlend(this, FMath::Max(0.0f, BlendTime), VTBlend_Cubic);
        }
    }
}

void ADancingCameraRig::SnapToLineImmediately()
{
    if(!TargetLinePawn.IsValid())
    {
        return;
    }

    LaggedFocusLocation = TargetLinePawn -> GetActorLocation();
    //LaggedFollowYawRotation = TargetLinePawn -> GetCurrentForwardLocation().Rotation();

    const FTransform DesiredTransform = bAlignOffsetWithLineDirection
        ? FTransform(LaggedFollowYawRotation + FollowRotation, LaggedFocusLocation + LaggedFollowYawRotation.RotateVector(FollowLocalOffset))
        : FTransform(FollowRotation, LaggedFocusLocation + FollowLocalOffset);

    SetActorTransform(DesiredTransform);
}

void ADancingCameraRig::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if(bUsingExternalCamera)
    {
        return;
    }

    if(CurrentMode == ECameraRigMode::DetachedCinematic)
    {
        const FVector NextLoc = FMath::VInterpTo(GetActorLocation(), DetachedTargetTransform.GetLocation(), DeltaTime, CinematicBlendSpeed);
        const FRotator NextRot = FMath::RInterpTo(GetActorRotation(), DetachedTargetTransform.Rotator(), DeltaTime, CinematicBlendSpeed);
        SetActorLocationAndRotation(NextLoc, NextRot);
        return;
    }

    if(!TargetLinePawn.IsValid())
    {
        return;
    }

    const FTransform DesiredTransform = ComputeFollowCameraTransform(DeltaTime);
    const FVector NextLoc = FMath::VInterpTo(GetActorLocation(), DesiredTransform.GetLocation(), DeltaTime, CinematicBlendSpeed);
    const FRotator NextRot = FMath::RInterpTo(GetActorRotation(), DesiredTransform.Rotator(), DeltaTime, CinematicBlendSpeed);
    SetActorLocationAndRotation(NextLoc, NextRot);
}

FTransform ADancingCameraRig::ComputeFollowCameraTransform(const float DeltaTime)
{
    const FVector TargetLocation = TargetLinePawn -> GetActorLocation();

    // 水平滞后与垂直滞后拆开算：转弯自然划弧线，跳跃稳得住
    const FVector2D CurrentXY(LaggedFocusLocation.X, LaggedFocusLocation.Y);
    const FVector2D TargetXY(TargetLocation.X, TargetLocation.Y);
    const FVector2D NextXY = FMath::Vector2DInterpTo(CurrentXY, TargetXY, DeltaTime, HorizontalLagSpeed);

    LaggedFocusLocation.X = NextXY.X;
    LaggedFocusLocation.Y = NextXY.Y;
    LaggedFocusLocation.Z = FMath::FInterpTo(LaggedFocusLocation.Z, TargetLocation.Z, DeltaTime, VerticalLagSpeed);

    if(bAlignOffsetWithLineDirection)
    {
        //const FRotator TargetYaw = TargetLinePawn -> GetCurrentForwardLocation().Rotation();
        //LaggedFollowYawRotation = FMath::RInterpTo(LaggedFollowYawRotation, TargetYaw, DeltaTime, DirectionLagSpeed);
        const FVector DesiredLocation = LaggedFocusLocation + LaggedFollowYawRotation.RotateVector(FollowLocalOffset);
        return FTransform(LaggedFollowYawRotation + FollowRotation, DesiredLocation);
    }

    return FTransform(FollowRotation, LaggedFocusLocation + FollowLocalOffset);
}
