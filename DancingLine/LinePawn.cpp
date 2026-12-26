// Fill out your copyright notice in the Description page of Project Settings.


#include "LinePawn.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Core/RhythmDirectorSubsystem.h"
#include "InputMappingContext.h"
#include "NiagaraComponent.h"

//#include "EnhancedInputSubsystems.h"
//
class UEnhancedInputLocalPlayerSubsystem;
// Sets default values
ALinePawn::ALinePawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	SceneRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRootComponent"));
	SetRootComponent(SceneRootComponent);
	
	LineHeadPivotComponent = CreateDefaultSubobject<USceneComponent>(TEXT("LineHeadPivotComponent"));
	LineHeadPivotComponent -> SetupAttachment(SceneRootComponent);
	
	LineHeadComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LineHeadComponent"));
	LineHeadComponent -> SetupAttachment(LineHeadPivotComponent);
	LineHeadComponent -> SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LineHeadComponent -> SetSimulatePhysics(false);
	
	LineHeadDecorationComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LineHeadDecorationComponent"));
	LineHeadDecorationComponent -> SetupAttachment(LineHeadPivotComponent);
	LineHeadDecorationComponent -> SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LineHeadDecorationComponent -> SetSimulatePhysics(false);
	
	LineTurnEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("LineTurnEffect"));
	LineTurnEffect -> SetupAttachment(SceneRootComponent);
	LineTurnEffect -> bAutoActivate = false;
	
	CollisionComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionComponent"));
	CollisionComponent -> SetupAttachment(SceneRootComponent);
	CollisionComponent -> SetBoxExtent(FVector(38.0f, 38.0f, 38.0f));
	CollisionComponent -> SetGenerateOverlapEvents(true);
	CollisionComponent -> SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionComponent -> SetCollisionResponseToAllChannels(ECR_Overlap);
	CollisionComponent -> SetCollisionObjectType(ECC_Pawn);

	
	//AirTrialComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AirTrialComponent"));
	//AirTrialComponent->SetupAttachment(SceneRootComponent);
	//AirTrialComponent->SetAutoActivate(false);
}

// Called when the game starts or when spawned
void ALinePawn::BeginPlay()
{
	Super::BeginPlay();
	//RegisterInputMappingContext();
	
	InitialTransform = GetActorTransform();
	bInitialTurnLeft = bTurnLeft;
	LastTurnLocation = InitialTransform.GetLocation();
	
	if (CollisionComponent != nullptr)
	{
		CollisionComponent -> OnComponentBeginOverlap.AddUniqueDynamic(this, &ALinePawn::HandleBeginOverlap);
		CollisionComponent -> OnComponentEndOverlap.AddUniqueDynamic(this, &ALinePawn::HandleEndOverlap);
	}
}

// Called every frame
void ALinePawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	//UpdateHorizontalMovement(DeltaTime);
	const UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	if (URhythmDirectorSubsystem* RhythmDirector = World -> GetSubsystem<URhythmDirectorSubsystem>())
	{
		//RhythmDirector -> GetCurrentAudioState() == ERhythmPlaybackState::IntroWaiting 
		//	? UpdateHorizontalMovement(DeltaTime) 
		//	: UpdateHorizontalMovement(RhythmDirector -> GetCurrentAudioTime());
		const ERhythmPlaybackState CurrentAudioState = RhythmDirector -> GetCurrentAudioState();
		// UE_LOG(LogTemp, Log, TEXT("CurrentAudioState is %f"), DeltaTime);
		if (CurrentAudioState == ERhythmPlaybackState::IntroWaiting)
		{
			if (!RhythmDirector -> IsTimerRunning())
			{
				if (CurrentState == ELineState::IntroMoving)
				{
					RhythmDirector -> StartCustomTimer();
				}
			}
			UpdateHorizontalMovement(RhythmDirector -> GetElapsedTimerSeconds());
		}
		else if (CurrentAudioState == ERhythmPlaybackState::Playing || CurrentState == ELineState::IntroWaiting)
		{
			if (RhythmDirector -> IsTimerRunning())
			{
				RhythmDirector -> StopCustomTimer();
			}
			UpdateHorizontalMovement(RhythmDirector -> GetCurrentAudioTime() + IntroOffsetTime);
		}
		
	}
}

void ALinePawn::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	RegisterInputMappingContext();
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
	URhythmDirectorSubsystem* RhythmDirector = GetWorld() -> GetSubsystem<URhythmDirectorSubsystem>();
	if (RhythmDirector == nullptr)
	{
		return;
	}

	const ERhythmPlaybackState CurrentPlaybackState = RhythmDirector -> GetCurrentAudioState();

	if (CurrentPlaybackState == ERhythmPlaybackState::Playing)
	{
		const float CurrentAudioTime = RhythmDirector->GetCurrentAudioTime();
		UE_LOG(LogTemp, Log, TEXT("LinePawn: 正片转向，AudioTime=%.3f"), CurrentAudioTime);
	}
	
	// 如果还在等待，则第一击直接触发一次intronotehit,如果已经在Intro行进，则只有在正确的hitbox内按下才能触发triggerintrostep，否则就转向
	float TurnAngle = bTurnLeft ? -90.0f : 90.0f;
	switch (CurrentState)
	{
	case ELineState::IntroWaiting:
		if (CurrentPlaybackState == ERhythmPlaybackState::Idle)
		{
			const bool bEnteredMainTrack = RhythmDirector->TriggerIntroStep();
			if (GEngine != nullptr)
			{
				const FString DebugMessage = 
					FString::Printf(TEXT("LinePawn: 触发第%d个开场音符，是否进入正片=%s"),
						RhythmDirector -> GetCurrentIntroNoteIndex(),bEnteredMainTrack ? TEXT("true") : TEXT("false"));
				GEngine -> AddOnScreenDebugMessage(1, 3.0f, FColor::Cyan, DebugMessage);
			}

			UE_LOG(LogTemp, Log, TEXT("LinePawn: 触发第%d个开场音符，是否进入正片=%s"), RhythmDirector -> GetCurrentIntroNoteIndex(),bEnteredMainTrack ? TEXT("true") : TEXT("false"));
		}
		CurrentState = ELineState::IntroMoving;
		TurnStartMusicTime = RhythmDirector -> GetElapsedTimerSeconds();
		LastTurnLocation = InitialTransform.GetLocation();
		StartNewTailSegment();
		break;
		
	case ELineState::IntroMoving:
		LastTurnLocation = GetActorLocation();
		TurnStartMusicTime = RhythmDirector -> GetElapsedTimerSeconds();
		
		// 处理转弯逻辑
		AddActorLocalRotation(FRotator(.0f, TurnAngle, 0.0f));
		bTurnLeft = !bTurnLeft;
		LineTurnEffect -> Activate(true);
		StartNewTailSegment();
		UpdateCurrentTail();
		
		if (CurrentPlaybackState == ERhythmPlaybackState::IntroWaiting)
		{
			if (bCanTriggerIntroNote)
			{
				const bool bEnteredMainTrack = RhythmDirector->TriggerIntroStep();
				
				if (GEngine != nullptr)
				{
					const FString DebugMessage = 
						FString::Printf(TEXT("LinePawn: 触发第%d个开场音符，是否进入正片=%s"),
							RhythmDirector -> GetCurrentIntroNoteIndex(),bEnteredMainTrack ? TEXT("true") : TEXT("false"));
					GEngine -> AddOnScreenDebugMessage(1, 3.0f, FColor::Cyan, DebugMessage);
				}
				UE_LOG(LogTemp, Log, TEXT("LinePawn: 触发第%d个开场音符，是否进入正片=%s"), RhythmDirector -> GetCurrentIntroNoteIndex(),bEnteredMainTrack ? TEXT("true") : TEXT("false"));
				if (bEnteredMainTrack)
				{
					CurrentState = ELineState::Moving;
					IntroOffsetTime = RhythmDirector -> GetElapsedTimerSeconds();
				}
			}
		}
		break;
	case ELineState::Moving:
		LastTurnLocation = GetActorLocation();
		TurnStartMusicTime = RhythmDirector -> GetCurrentAudioTime() + IntroOffsetTime;
		
		//UpdateCurrentTail();
		AddActorLocalRotation(FRotator(.0f, TurnAngle, 0.0f));
		bTurnLeft = !bTurnLeft;
		LineTurnEffect -> Activate(true);
		StartNewTailSegment();
		UpdateCurrentTail();
		break;
	case ELineState::Airborn:
		break;
	case ELineState::Dead:
		break;
	case ELineState::Finished:
		break;
	}
}
// 辅助函数：拖尾函数
void ALinePawn::StartNewTailSegment()
{
	if (!TailClass) return;

	// 生成参数
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 在当前位置生成
	CurrentTailSegment = GetWorld()->SpawnActor<AALineTrail>(
		TailClass,
		LastTurnLocation,
		GetActorRotation(),
		SpawnParams
	);

	if (CurrentTailSegment)
	{
		UStaticMeshComponent* SegMesh = CurrentTailSegment->GetStaticMeshComponent();
		if (SegMesh)
		{
			SegMesh->SetSimulatePhysics(false); // 拉伸时不要物理模拟，否则会乱飞
			SegMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			SegMesh->SetRenderCustomDepth(true);
		}
		SpawnedTailSegments.Add(CurrentTailSegment);
	}
}

void ALinePawn::UpdateCurrentTail()
{
	if (CurrentTailSegment)
	{
		FVector CurrentPos = GetActorLocation() + (GetActorForwardVector()*50);

		CurrentTailSegment->UpdateTailGeometry(LastTurnLocation, CurrentPos, TailWidth, TailHeight);
	}
}

void ALinePawn::OnRestartInputStarted(const FInputActionValue& InputActionValue)
{
	(void)InputActionValue;
	if (GEngine != nullptr)
	{
		GEngine -> AddOnScreenDebugMessage(-1, 3.0f, FColor::Green, TEXT("LinePawn: Restart input started."));
	}
	UE_LOG(LogTemp, Log, TEXT("LinePawn: Restart input started."));
	
	CurrentState = ELineState::IntroWaiting;
	bTurnLeft = true;
	bTurnLeft = bInitialTurnLeft;
	bCanTriggerIntroNote = false;
	TurnStartMusicTime = 0.0f;
	IntroOffsetTime = 0.0f;
	LastTurnLocation = InitialTransform.GetLocation();
	Hitbox.Reset();
	SetActorTransform(InitialTransform, false, nullptr, ETeleportType::TeleportPhysics);
	for (TWeakObjectPtr<AALineTrail>& TailSegment : SpawnedTailSegments)
	{
		if (AALineTrail* ValidTail = TailSegment.Get())
		{
			ValidTail -> Destroy();
		}
	}
	SpawnedTailSegments.Empty();
	CurrentTailSegment = nullptr;
	if (LineTurnEffect != nullptr)
	{
		LineTurnEffect -> DeactivateImmediate();
	}
	
	URhythmDirectorSubsystem* RhythmDirector = GetWorld()->GetSubsystem<URhythmDirectorSubsystem>();
	if (RhythmDirector != nullptr)
	{
		RhythmDirector -> RestartLevel(true);
	}
}

void ALinePawn::UpdateHorizontalMovement(const float CurrentAudioTime)
{
	if (CurrentState == ELineState::IntroMoving || CurrentState == ELineState::Moving)
	{
		float CurrentMusicTime = CurrentAudioTime;
		float TimeSinceLastTurn = CurrentAudioTime - TurnStartMusicTime;
		FVector NewLocation = LastTurnLocation + (GetActorForwardVector() * MoveSpeed * TimeSinceLastTurn);
		
		//UE_LOG(LogTemp, Log, TEXT("CurrentAudioTime == %f \n TurnStartMusicTime == %f \n TimeSinceLastTurn == %f"), CurrentAudioTime, TurnStartMusicTime, TimeSinceLastTurn);

		SetActorLocation(NewLocation, true);
	}
	UpdateCurrentTail();
}

void ALinePawn::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	)
{
	if (!IsValid(OtherActor) || OtherActor == this || OtherActor == CurrentTailSegment)
	{
		// 超绝无敌雷霆爆炸返回 
		return;
	}
	if (AUnifiedEventBox* IntroNoteTriggerBox = Cast<AUnifiedEventBox>(OtherActor))
	{
		if (IntroNoteTriggerBox -> EventType == EUnifiedEventType::IntroNoteWindow)
		{
			if (IntroNoteTriggerBox -> IsTriggerable())
			{
				Hitbox = IntroNoteTriggerBox;
				bCanTriggerIntroNote = true;
			}
		}
	}
}

void ALinePawn::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	)
{
	if (!IsValid(OtherActor) || OtherActor == this || OtherActor == CurrentTailSegment)
	{
		// 超绝无敌雷霆爆炸返回 
		return;
	}
	if (AUnifiedEventBox* IntroNoteTriggerBox = Cast<AUnifiedEventBox>(OtherActor))
	{
		if (IntroNoteTriggerBox -> EventType == EUnifiedEventType::IntroNoteWindow)
		{
			if (Hitbox.Get() == IntroNoteTriggerBox)
			{
				bCanTriggerIntroNote = false;
				Hitbox.Reset();	
			}
		}
		//IntroNoteTriggerBox -> MarkTriggered();
	}
}