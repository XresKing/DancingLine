// Fill out your copyright notice in the Description page of Project Settings.


#include "LinePawn.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Core/RhythmDirectorSubsystem.h"
#include "InputMappingContext.h"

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
	
	LineHeadComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LineHeadComponent"));
	LineHeadComponent -> SetupAttachment(SceneRootComponent);
	LineHeadComponent -> SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LineHeadComponent -> SetSimulatePhysics(false);
	
	CollisionComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionComponent"));
	CollisionComponent -> SetupAttachment(SceneRootComponent);
	CollisionComponent -> SetBoxExtent(FVector(38.0f, 38.0f, 38.0f));
	CollisionComponent -> SetGenerateOverlapEvents(true);
	CollisionComponent -> SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionComponent -> SetCollisionResponseToAllChannels(ECR_Overlap);
	
	//AirTrialComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AirTrialComponent"));
	//AirTrialComponent->SetupAttachment(SceneRootComponent);
	//AirTrialComponent->SetAutoActivate(false);
}

// Called when the game starts or when spawned
void ALinePawn::BeginPlay()
{
	Super::BeginPlay();
	//RegisterInputMappingContext();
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
		// 下一步在此更新 TurnAnchorLocation / TurnAnchorAudioTime 与拖尾冻结
	}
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

void ALinePawn::UpdateHorizontalMovement(const float CurrentAudioTime)
{
	if (CurrentState != ELineState::Moving)
	{
		return;
	}
}
