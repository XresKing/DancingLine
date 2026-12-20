// Fill out your copyright notice in the Description page of Project Settings.


#include "LinePawn.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Core/RhythmDirectorSubsystem.h"
#include "NiagaraComponent.h"
#include "InputMappingContext.h"
#include "NiagaraFunctionLibrary.h"
#include "Camera/DancingCameraRig.h"
#include "Core/UnifiedEventBox.h"
#include "Kismet/GameplayStatics.h"

//#include "EnhancedInputSubsystems.h"

class UEnhancedInputLocalPlayerSubsystem;
// Sets default values
ALinePawn::ALinePawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	SceneRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRootComponent"));
	SetRootComponent(SceneRootComponent);
	
	LinePrivotComponent = CreateDefaultSubobject<USceneComponent>(TEXT("LinePrivotComponent"));
	LinePrivotComponent -> SetupAttachment(SceneRootComponent);
	
	LineHeadComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LineHeadComponent"));
	LineHeadComponent -> SetupAttachment(LinePrivotComponent);
	LineHeadComponent -> SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LineHeadComponent -> SetSimulatePhysics(false);
	
	LineHeadDecoration = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LineHeadDecoration"));
	LineHeadDecoration -> SetupAttachment(LinePrivotComponent);
	LineHeadDecoration -> SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LineHeadDecoration -> SetSimulatePhysics(false);
	
	CollisionComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionComponent"));
	CollisionComponent -> SetupAttachment(SceneRootComponent);
	CollisionComponent -> SetBoxExtent(FVector(38.0f, 38.0f, 38.0f));
	CollisionComponent -> SetGenerateOverlapEvents(true);
	CollisionComponent -> SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionComponent -> SetCollisionResponseToAllChannels(ECR_Overlap);
	
	AirTrialComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AirTrialComponent"));
	AirTrialComponent->SetupAttachment(SceneRootComponent);
	AirTrialComponent->SetAutoActivate(false);
}

void ALinePawn::OnLevelReset_Implementation()
{
	ActiveIntroWindowBoxes.Empty();

	SetActorLocation(StartWorldLocation);
	CurrentGroundZ = StartWorldLocation.Z;
	TurnAnchorLocation = StartWorldLocation;
	TurnAnchorClockTime = 0.0f;
	IntroLocalTime = 0.0f;

	bUsePrimaryDirection = true;
	bUseCustomForwardDirection = false;
	bIsAirborne = false;
	ActiveJumpCurve = nullptr;

	LineHeadComponent -> SetVisibility(true);
	LineHeadDecoration -> SetVisibility(true);
	LinePrivotComponent -> SetWorldRotation(GetCurrentForwardLocation().Rotation());
	AirTrialComponent -> Deactivate();

	if(bAutoStartIntroRun)
	{
		CurrentLineState = ELineState::IntroMoving;
	}
	else
	{
		CurrentLineState = ELineState::Idle;
	}
}

// Called when the game starts or when spawned
void ALinePawn::BeginPlay()
{
	Super::BeginPlay();
	//RegisterInputMappingContext();
	
	//AALineTrail LineTrail = GetWorld() -> SpawnActor<AALineTrail>(LineTrail, GetActorLocation(), GetActorRotation());
	StartWorldLocation = GetActorLocation();
	CurrentGroundZ = StartWorldLocation.Z;
	TurnAnchorLocation = StartWorldLocation;
	
	CollisionComponent -> OnComponentBeginOverlap.AddDynamic(this,&ALinePawn::HandleCollisionBeginOverlap);
	CollisionComponent -> OnComponentEndOverlap.AddDynamic(this, &ALinePawn::HandleCollisionEndOverlap);
	
	if (URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>())
	{
		RhythmDirector -> RegisterResettableObject(this);
	}
	
	if (!LinkedCameraRig.IsValid())
	{
		if (ADancingCameraRig* FoundRig = Cast<ADancingCameraRig>(UGameplayStatics::GetActorOfClass(GetWorld(), ADancingCameraRig::StaticClass())))
		{
			SetCameraRig(FoundRig);
		}
	}
	
	LinePrivotComponent -> SetWorldRotation(GetCurrentForwardLocation().Rotation());
	
	StartIntroRun();
}

void ALinePawn::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if(const UWorld* World = GetWorld())
	{
		if(URhythmDirectorSubsystem* RhythmDirector = World -> GetSubsystem<URhythmDirectorSubsystem>())
		{
			RhythmDirector -> UnregisterResettableObject(this);
		}
	}
	
	Super::EndPlay(EndPlayReason);
}

// Called every frame
void ALinePawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ALinePawn::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	RegisterInputMappingContext();
}

void ALinePawn::StartIntroRun()
{
	IntroLocalTime = 0.0f;
	TurnAnchorLocation = GetActorLocation();
	CurrentGroundZ = TurnAnchorLocation.Z;
	TurnAnchorClockTime = 0.0f;
	bUsePrimaryDirection = true;
	bUseCustomForwardDirection = false;
	bIsAirborne = false;
	ActiveJumpCurve = nullptr;
	CurrentLineState = ELineState::IntroMoving;

	if(URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>())
	{
		RhythmDirector -> BeginIntroWaiting();
	}
}

void ALinePawn::SetCameraRig(ADancingCameraRig* NewCameraRig)
{
	LinkedCameraRig = NewCameraRig;
	if (LinkedCameraRig.IsValid())
	{
		LinkedCameraRig -> BindTargetLine(this);
	}
}

FVector ALinePawn::GetCurrentForwardLocation() const
{
	if (bUseCustomForwardDirection)
	{
		return CustomForwardDirection.GetSafeNormal2D();
	}
	// 你就是秋生万！
	const FVector ChosenDirection = bUsePrimaryDirection ? PrimaryForwardDirection : SecondaryForwardDirection;
	return ChosenDirection.GetSafeNormal2D();
}

ELineState ALinePawn::GetLineState() const
{
	return CurrentLineState;
}

void ALinePawn::RegisterInputMappingContext()
{
	if (DefaultInputMappingContext == nullptr) return;
	
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController == nullptr) return;
	
	const ULocalPlayer* LocalPlayer = PlayerController -> GetLocalPlayer();
	if (LocalPlayer == nullptr) return;
	
	 UEnhancedInputLocalPlayerSubsystem* EnhancedInputLocalPlayerSubsystem = 
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (EnhancedInputLocalPlayerSubsystem == nullptr) return;
	
	EnhancedInputLocalPlayerSubsystem -> ClearAllMappings();
	EnhancedInputLocalPlayerSubsystem -> AddMappingContext(DefaultInputMappingContext, InputMappingPriority);
}

// Called to bind functionality to input
void ALinePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInputComponent == nullptr) return;
	
	if (TurnInputAction != nullptr)
	{
		EnhancedInputComponent -> BindAction(TurnInputAction, ETriggerEvent::Started, this, &ALinePawn::OnTurnInputStarted);
	}
	if (RestartInputAction != nullptr)
	{
		EnhancedInputComponent -> BindAction(RestartInputAction, ETriggerEvent::Started, this, &ALinePawn::OnRestartInputStarted);
	}
	// you'll know when you know
}

void ALinePawn::OnTurnInputStarted(const FInputActionValue& InputActionValue)
{
	(void)InputActionValue;
	UE_LOG(LogTemp, Log, TEXT("LinePawn: Turn input started."));
	// TODO: 处理转弯逻辑
	URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>();
	if (RhythmDirector == nullptr)
	{
		return;
	}

	const ERhythmPlaybackState CurrentPlaybackState = RhythmDirector -> GetCurrentAudioState();
	if (CurrentPlaybackState == ERhythmPlaybackState::Idle ||
		CurrentPlaybackState == ERhythmPlaybackState::IntroWaiting)
	{
		const bool bEnteredMainTrack = RhythmDirector->TriggerIntroStep();
		UE_LOG(LogTemp, Log, TEXT("LinePawn: 触发开场音符，是否进入正片=%s"), bEnteredMainTrack ? TEXT("true") : TEXT("false"));
		return;
	}

	if (CurrentPlaybackState == ERhythmPlaybackState::Playing)
	{
		const float CurrentAudioTime = RhythmDirector->GetCurrentAudioTime();
		UE_LOG(LogTemp, Log, TEXT("LinePawn: 正片转向，AudioTime=%.3f"), CurrentAudioTime);
		// TODO:下一步在此更新 TurnAnchorLocation / TurnAnchorAudioTime 与拖尾冻结
	}
	
	const FVector TurnWorldLocation = GetActorLocation();
	const FVector NewDirection = GetCurrentForwardLocation();
	SpawnTurnNoteBurst(TurnWorldLocation, NewDirection.Rotation());
}

void ALinePawn::SpawnTurnNoteBurst(const FVector& SpawnLocation, const FRotator& SpawnRotation) const
{
	if(TurnNoteBurstEffect == nullptr)
	{
		return;
	}

	// 在世界空间独立生成，音符原地浮出且不会随线体拖拽
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		TurnNoteBurstEffect,
		SpawnLocation,
		SpawnRotation
	);
}

void ALinePawn::OnRestartInputStarted(const FInputActionValue& InputActionValue)
{
	(void)InputActionValue;
	UE_LOG(LogTemp, Log, TEXT("LinePawn: Restart input started."));
	// TODO: 重开
	URhythmDirectorSubsystem* RhythmDirector = GetWorld()->GetSubsystem<URhythmDirectorSubsystem>();
	if (RhythmDirector != nullptr)
	{
		RhythmDirector -> RestartLevel(true);
	}
}

void ALinePawn::HandleCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	(void)OverlappedComponent;
	(void)OtherComp;
	(void)OtherBodyIndex;
	(void)bFromSweep;
	(void)SweepResult;
	AUnifiedEventBox* EventBox = Cast<AUnifiedEventBox>(OtherActor);
	if(EventBox == nullptr || !EventBox -> IsTriggerable())
	{
		return;
	}

	DispatchUnifiedEventEnter(EventBox);
}

void ALinePawn::HandleCollisionEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	(void)OverlappedComponent;
	(void)OtherComp;
	(void)OtherBodyIndex;

	AUnifiedEventBox* EventBox = Cast<AUnifiedEventBox>(OtherActor);
	if(EventBox == nullptr)
	{
		return;
	}

	if(EventBox -> EventType == EUnifiedEventType::IntroNoteWindow)
	{
		ActiveIntroWindowBoxes.RemoveAll([EventBox](const TWeakObjectPtr<AUnifiedEventBox>& BoxPtr)
		{
			return !BoxPtr.IsValid() || BoxPtr.Get() == EventBox;
		});

		// 穿过 Spline 节点窗口却未命中：应该继续fadeout
		// 也就是说，这里应该换成处理渐出的代码，
		if(CurrentLineState == ELineState::IntroMoving && EventBox -> IsTriggerable())
		{
			EventBox -> MarkTriggered();
			URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>();
			RhythmDirector -> NotifyIntroNoteTriggered(EventBox->IntroNoteIndex);
		}
	}
}
void ALinePawn::DispatchUnifiedEventEnter(AUnifiedEventBox* EventBox)
{
	switch(EventBox -> EventType)
	{
	case EUnifiedEventType::IntroNoteWindow:
		ActiveIntroWindowBoxes.AddUnique(EventBox);
		break;

	case EUnifiedEventType::JumpTriggered:
		EventBox -> MarkTriggered();
		StartJumpFromBox(EventBox);
		EventBox -> DispatchCustomEvent(this);
		break;

	case EUnifiedEventType::DeathZoneTriggered:
		EventBox -> MarkTriggered();
		EventBox -> DispatchCustomEvent(this);
		TriggerLineDeath();
		break;

	case EUnifiedEventType::CameraDetachTriggered:
		EventBox -> MarkTriggered();
		if(LinkedCameraRig.IsValid())
		{
			if(EventBox -> ExternalCameraActor != nullptr)
			{
				LinkedCameraRig -> BlendToExternalCamera(EventBox -> ExternalCameraActor, EventBox -> CameraBlendTime);
			}
			else
			{
				LinkedCameraRig -> EnterDetachedTransform(EventBox -> DetachedTargetTransform, EventBox -> CameraBlendSpeed);
			}
		}
		EventBox -> DispatchCustomEvent(this);
		break;

	case EUnifiedEventType::CameraFollowTriggered:
		EventBox -> MarkTriggered();
		if(LinkedCameraRig.IsValid())
		{
			LinkedCameraRig -> ReturnToFollowLine(EventBox -> CameraBlendTime, EventBox -> CameraBlendSpeed);
		}
		EventBox -> DispatchCustomEvent(this);
		break;

	case EUnifiedEventType::LevelCueTriggered:
		EventBox -> MarkTriggered();
		EventBox -> DispatchCustomEvent(this);
		break;

	case EUnifiedEventType::Finished:
		EventBox -> MarkTriggered();
		CurrentLineState = ELineState::Finished;
		EventBox -> DispatchCustomEvent(this);
		break;

	default:
		break;
	}
}

void ALinePawn::StartJumpFromBox(const AUnifiedEventBox* JumpBox)
{
	if(JumpBox == nullptr || JumpBox -> JumpCurve == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("LinePawn: Jump 事件箱未配置 JumpCurve。"));
		return;
	}

	const URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>();
	const float CurrentClock = GetCurrentClockTime(RhythmDirector);

	float MinTime = 0.0f;
	float MaxTime = 0.0f;
	JumpBox -> JumpCurve -> GetTimeRange(MinTime, MaxTime);
	if(MaxTime <= 0.0f)
	{
		return;
	}

	ActiveJumpCurve = JumpBox -> JumpCurve;
	ActiveJumpDuration = MaxTime;
	JumpStartZ = GetActorLocation().Z;
	JumpStartClockTime = CurrentClock;
	bOverrideJumpLandingZ = JumpBox -> bOverrideLandingZ;
	OverrideJumpLandingZ = JumpBox -> OverrideLandingZ;
	bIsAirborne = true;

	AirTrialComponent -> Activate(true);
	OnJumpStateChangedDelegate.Broadcast(true);
}


void ALinePawn::UpdateHorizontalMovement(const float CurrentAudioTime)
{
	if (CurrentState != ELineState::Moving)
	{
		return;
	}
}

void ALinePawn::UpdateHorizontalAndJumpMovement(const float ClockTime)
{
    const float ElapsedSinceTurn = FMath::Max(0.0f, ClockTime - TurnAnchorClockTime);
    const FVector ForwardDirection = GetCurrentForwardLocation();

    FVector NextWorldLocation = TurnAnchorLocation + ForwardDirection * (ElapsedSinceTurn * Speed);

    // Z 轴唯一修改入口：非跳跃状态严格锁死 CurrentGroundZ，不做任何爬坡检测
    if(bIsAirborne && ActiveJumpCurve != nullptr)
    {
        const float JumpElapsed = ClockTime - JumpStartClockTime;
        if(JumpElapsed >= ActiveJumpDuration)
        {
            const float FinalDeltaZ = ActiveJumpCurve -> GetFloatValue(ActiveJumpDuration);
            CurrentGroundZ = bOverrideJumpLandingZ ? OverrideJumpLandingZ : (JumpStartZ + FinalDeltaZ);

            NextWorldLocation.Z = CurrentGroundZ;
            TurnAnchorLocation.Z = CurrentGroundZ;

            bIsAirborne = false;
            ActiveJumpCurve = nullptr;

            AirTrialComponent -> Deactivate();
            OnJumpStateChangedDelegate.Broadcast(false);
        }
        else
        {
            NextWorldLocation.Z = JumpStartZ + ActiveJumpCurve -> GetFloatValue(JumpElapsed);
        }
    }
    else
    {
        NextWorldLocation.Z = CurrentGroundZ;
    }

    SetActorLocation(NextWorldLocation);
}

void ALinePawn::UpdateHeadRotation(const float DeltaTime)
{
    const FRotator CurrentRot = LinePrivotComponent -> GetComponentRotation();
    const FRotator TargetRot = GetCurrentForwardLocation().Rotation();
    const FRotator SmoothedRot = FMath::RInterpTo(CurrentRot, TargetRot, DeltaTime, DecorationInterpSpeed);
    LinePrivotComponent -> SetWorldRotation(SmoothedRot);
}

void ALinePawn::TriggerLineDeath()
{
    if(CurrentLineState == ELineState::Dead)
    {
        return;
    }

    CurrentLineState = ELineState::Dead;
    const FVector DeathLocation = GetActorLocation();

    LineHeadComponent -> SetVisibility(false);
    LineHeadDecoration -> SetVisibility(false);
    AirTrialComponent -> Deactivate();

    if(DeathBurstEffect != nullptr)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), DeathBurstEffect, DeathLocation, FRotator::ZeroRotator);
    }

    if(URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>())
    {
        RhythmDirector -> TriggerDeath();
    }

    OnLineDeadDelegate.Broadcast(DeathLocation);
}

float ALinePawn::GetCurrentClockTime(const URhythmDirectorSubsystem* RhythmDirector) const
{
    if(CurrentLineState == ELineState::IntroMoving)
    {
        return IntroLocalTime;
    }

    return (RhythmDirector != nullptr) ? RhythmDirector -> GetCurrentAudioTime() : IntroLocalTime;
}

AUnifiedEventBox* ALinePawn::FindActiveIntroWindowBox() const
{
    for(int32 Index = ActiveIntroWindowBoxes.Num() - 1; Index >= 0; --Index)
    {
        AUnifiedEventBox* Candidate = ActiveIntroWindowBoxes[Index].Get();
        if(Candidate != nullptr && Candidate -> IsTriggerable())
        {
            return Candidate;
        }
    }

    return nullptr;
}
