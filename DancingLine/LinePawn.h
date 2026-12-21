// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Core/ALineTrail.h"
#include "Core/ResttableInterface.h"
#include "GameFramework/Pawn.h"

#include "LinePawn.generated.h"

class ADancingCameraRig;
class URhythmDirectorSubsystem;
class AUnifiedEventBox;
struct FInputActionValue;
class UInputAction;
class UInputMappingContext;
class UNiagaraSystem;
class UNiagaraComponent;

// 超绝
UENUM(BlueprintType)
enum class ELineState : uint8
{
	Idle,
	IntroWaiting,
	IntroMoving,
	Moving,
	Airborn,
	Dead,
	Finished
};

UCLASS()
class DANCINGLINE_API ALinePawn : public APawn, public IResettableInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	ALinePawn();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	virtual void OnLevelReset_Implementation() override;
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLineTurned, FVector, TurnDirection, FVector, NextTurnDirection);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnJumpStateChanged, bool, bNowAirborn);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLineDead, FVector, DeathLocation);

	
	UPROPERTY(BlueprintAssignable, Category = "Line|Events")
	FOnLineTurned OnLineTurnedDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Line|Events")
	FOnJumpStateChanged OnJumpStateChangedDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Line|Events")
	FOnLineDead OnLineDeadDelegate;

public:
	// update current line movement
	void UpdateHorizontalMovement(const float CurrentAudioTime);
	// 默认映射上下文
	virtual void NotifyControllerChanged() override;
	
	UFUNCTION(BlueprintCallable, Category = "Line|Control")
	void StartIntroRun();
	
	UFUNCTION(BlueprintCallable, Category = "Line|Control")
	void SetCameraRig(ADancingCameraRig* NewCameraRig);
	
	UFUNCTION(BlueprintCallable, Category = "Line|Movement")
	FVector GetCurrentForwardLocation() const;
	
	UFUNCTION(BlueprintCallable, Category = "Line|State")
	ELineState GetLineState() const;
protected:	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<USceneComponent> SceneRootComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<USceneComponent> LinePrivotComponent;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UStaticMeshComponent> LineHeadComponent;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line|Components")
	TObjectPtr<UStaticMeshComponent> LineHeadDecoration;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UNiagaraSystem> TurnNoteBurstEffect;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UStaticMeshComponent> LineHeadDecoration;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UBoxComponent> CollisionComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UNiagaraComponent> AirTrialComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UNiagaraSystem> DeathBurstEffect;
	
	UPROPERTY(EditDefaultsOnly, Category = "Line|Trails")
	TSubclassOf<AALineTrail> LineTrail;  
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Line|Movement")
	float Speed = 400.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line|Movement")
	FVector PrimaryForwardDirection = FVector(1.0f, 0.0f, 0.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line|Movement")
	FVector SecondaryForwardDirection = FVector(0.0f, 1.0f, 0.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line|Components")
	float DecorationInterpSpeed = 45.0f;

	// 绑定输入动作回调
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	
	// 默认上下文资产
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Input")
	TObjectPtr<UInputMappingContext> DefaultInputMappingContext;
	
	// 转向/开场触发音符资产
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Input")
	TObjectPtr<UInputAction> TurnInputAction;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Movement")
	bool bAutoStartIntroRun = false;
	
	// 快速重开
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Input")
	TObjectPtr<UInputAction> RestartInputAction;
	
	// 上下文优先级
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Input")
	int32 InputMappingPriority = 10;
	
private:
	ELineState CurrentState;	
	
	// 注册本地玩家上下文
	void RegisterInputMappingContext();
	
	// 转向瞬间回调
	void OnTurnInputStarted(const FInputActionValue& InputActionValue);
	
	// 重开瞬间回调
	void OnRestartInputStarted(const FInputActionValue& InputActionValue);
	
	UFUNCTION()
	void HandleCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
	UFUNCTION()
	void HandleCollisionEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
	
	void DispatchUnifiedEventEnter(AUnifiedEventBox* EventBox);
	void HandleIntroTurnInput(URhythmDirectorSubsystem* RhythmDirector);
	void HandleMainTurnInput(URhythmDirectorSubsystem* RhythmDirector);
	void SpawnTurnNoteBurst(const FVector& SpawnLocation, const FRotator& SpawnRotation) const;
	void StartJumpFromBox(const AUnifiedEventBox* JumpBox);
	void UpdateHorizontalAndJumpMovement(const float ClockTime);
	void UpdateHeadRotation(const float DeltaTime);
	void TriggerLineDeath();
	float GetCurrentClockTime(const URhythmDirectorSubsystem* RhythmDirector) const;
	AUnifiedEventBox* FindActiveIntroWindowBox() const;
	
	UPROPERTY(Transient)
	TWeakObjectPtr<ADancingCameraRig> LinkedCameraRig;
	
	// 当前线处在哪些箱子里
	TArray<TWeakObjectPtr<AUnifiedEventBox>> ActiveIntroWindowBoxes;
	
	ELineState CurrentLineState = ELineState::Idle;
	FVector StartWorldLocation = FVector::ZeroVector;
	FVector TurnAnchorLocation = FVector::ZeroVector;
	FVector CustomForwardDirection = FVector(1.0f, 0.0f, 0.0f);

	float CurrentGroundZ = 0.0f;
	float TurnAnchorClockTime = 0.0f;
	float IntroLocalTime = 0.0f;

	bool bUsePrimaryDirection = true;
	bool bUseCustomForwardDirection = false;

	// 跳跃状态（Z 轴唯一写入源）
	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> ActiveJumpCurve = nullptr;

	float JumpStartZ = 0.0f;
	float JumpStartClockTime = 0.0f;
	float ActiveJumpDuration = 0.0f;
	float OverrideJumpLandingZ = 0.0f;
	bool bOverrideJumpLandingZ = false;
	bool bIsAirborne = false;
};
