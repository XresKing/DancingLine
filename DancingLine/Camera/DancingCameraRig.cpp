#include "Camera/DancingCameraRig.h"
#include "Camera/CameraComponent.h"
#include "Core/RhythmDirectorSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "LinePawn.h"

ADancingCameraRig::ADancingCameraRig()
{
    PrimaryActorTick.bCanEverTick = true;
    
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    
    // 初始化摄像机臂
    SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComp"));
    SpringArmComp->SetupAttachment(RootComponent);
    SpringArmComp->TargetArmLength = 800.0f;
    SpringArmComp->SetRelativeRotation(FRotator(-25.0f, 0.0f, 0.0f));
    SpringArmComp->bEnableCameraLag = true; 
    SpringArmComp->CameraLagSpeed = 3.0f;
    SpringArmComp->bInheritYaw = false; 
    SpringArmComp->bDoCollisionTest = false;
    
    CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
    CameraComponent -> SetupAttachment(SpringArmComp);
}

void ADancingCameraRig::BeginPlay()
{
    Super::BeginPlay();
    
    CurrentCameraState = ECameraState::Follow;

    if(URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>())
    {
        RhythmDirector -> RegisterResettableObject(this);
    }

    if(APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        PlayerController -> bAutoManageActiveCameraTarget = false;
        PlayerController -> SetViewTarget(this);
    }
    
    if (AActor* RawTarget = TargetActor.Get())
    {
        TargetRoot = RawTarget->GetRootComponent();
        AddTickPrerequisiteActor(RawTarget);
    }
    
    if (SpringArmComp)
    {
        DefaultArmLength = SpringArmComp->TargetArmLength;
        DefaultCameraRotation = SpringArmComp->GetRelativeRotation();
        
        // 存起初始值
        InitialSpringArmLength = DefaultArmLength;
        InitialCameraRotation = DefaultCameraRotation;

        // 初始目标 = 当前值
        TargetArmLength = DefaultArmLength;
        TargetCameraRotation = DefaultCameraRotation;
    }
    
    if (CurrentCameraState == ECameraState::Follow)
    {
        if (const USceneComponent* TargetRootComponent = TargetRoot.Get())
        {
            const FVector TargetLocation = TargetRootComponent -> GetComponentLocation();
            InitialCameraLocation = TargetLocation;
            SetActorLocation(TargetLocation);
        }
    }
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

void ADancingCameraRig::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    
    if (SpringArmComp)
    {
        // 平滑改变臂长
        float CurrentLen = SpringArmComp->TargetArmLength;
        float NewLen = FMath::FInterpTo(CurrentLen, TargetArmLength, DeltaTime, CameraInterpSpeed);
        SpringArmComp->TargetArmLength = NewLen;

        // 平滑改变旋转 
        FRotator CurrentRot = SpringArmComp->GetRelativeRotation();
        FRotator NewRot = FMath::RInterpTo(CurrentRot, TargetCameraRotation, DeltaTime, CameraInterpSpeed);
        SpringArmComp->SetRelativeRotation(NewRot);
    }
    
    if (CurrentCameraState == ECameraState::Follow)
    {
        if (const USceneComponent* TargetRootComponent = TargetRoot.Get())
        {
            const FVector TargetLocation = TargetRootComponent -> GetComponentLocation();
            SetActorLocation(TargetLocation);
        }
    }
}

void ADancingCameraRig::OnLevelReset_Implementation()
{
    if(APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        PlayerController -> bAutoManageActiveCameraTarget = false;
        PlayerController -> SetViewTarget(this);
    }
    SetActorLocation(InitialCameraLocation);
    SetCameraTarget(InitialSpringArmLength, InitialCameraRotation, CameraInterpSpeed);
}

void ADancingCameraRig::SetCameraTarget(const float NewArmLength, const FRotator NewRotation, const float Speed)
{
    TargetArmLength = NewArmLength;
    TargetCameraRotation = NewRotation;
    CameraInterpSpeed = Speed;
}

void ADancingCameraRig::SetCameraFollowTarget(AActor* Target)
{
    if (AActor* OldTarget = TargetActor.Get())
    {
        RemoveTickPrerequisiteActor(OldTarget);
    }

    TargetActor = Target;
    TargetRoot = (Target != nullptr) ? Target->GetRootComponent() : nullptr;

    if (Target != nullptr)
    {
        AddTickPrerequisiteActor(Target);
    }
}

void ADancingCameraRig::SetCameraState(ECameraState State)
{
    CurrentCameraState = State;
}