// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Core/ALineTrail.h"
#include "Core/UnifiedEventBox.h"
#include "GameFramework/Pawn.h"

#include "LinePawn.generated.h"

struct FInputActionValue;
class UInputAction;
class UInputMappingContext;
class UNiagaraSystem;
class UNiagaraComponent;

UENUM(BlueprintType)
enum class ELineState : uint8
{
	IntroWaiting,
	IntroMoving,
	Moving,
	Airborn,
	Dead,
	Finished
};

UCLASS()
class DANCINGLINE_API ALinePawn : public APawn
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	ALinePawn();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
///////////////////////////////////////////////////////////////////////////////////////////
public:
	// update current line movement
	void UpdateHorizontalMovement(const float CurrentAudioTime);
	// 默认映射上下文
	virtual void NotifyControllerChanged() override;
protected:	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<USceneComponent> SceneRootComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<USceneComponent> LineHeadPivotComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UStaticMeshComponent> LineHeadComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UStaticMeshComponent> LineHeadDecorationComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UBoxComponent> CollisionComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UNiagaraComponent> AirTrialComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UNiagaraSystem> DeathBurstEffect;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UNiagaraComponent> LineTurnEffect;
	
	// 配置：生成的尾巴用哪个类
	UPROPERTY(EditDefaultsOnly, Category = "Line|Components")
	TSubclassOf<AALineTrail> TailClass;

	// 尾巴的宽
	UPROPERTY(EditAnywhere, Category = "Line|Components")
	float TailWidth = 100.0f;

	// 尾巴的高
	UPROPERTY(EditAnywhere, Category = "Line|Components")
	float TailHeight = 100.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line|Components")
	float MoveSpeed = 600.0f;
	

	// 绑定输入动作回调
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	
	// 默认上下文资产
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Input")
	TObjectPtr<UInputMappingContext> DefaultInputMappingContext;
	
	// 转向/开场触发音符资产
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Input")
	TObjectPtr<UInputAction> TurnInputAction;
	
	// 快速重开
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Input")
	TObjectPtr<UInputAction> RestartInputAction;
	
	// 上下文优先级
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Input")
	int32 InputMappingPriority = 0;
	
private:
	// 初始值
	ELineState InitialState;
	FTransform InitialTransform;
	bool bInitialTurnLeft = true;
	
	// 记录所有已生成的拖尾段
	TArray<TWeakObjectPtr<AALineTrail>> SpawnedTailSegments;
	
	ELineState CurrentState;
	
	void StartNewTailSegment();
	void UpdateCurrentTail();
	
	// 注册本地玩家上下文
	void RegisterInputMappingContext();
	
	// 转向瞬间回调
	void OnTurnInputStarted(const FInputActionValue& InputActionValue);
	
	// 重开瞬间回调
	void OnRestartInputStarted(const FInputActionValue& InputActionValue);
	
	// 碰撞瞬间回调
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);
	
	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	);
	
	// 场景中触发的box
	UPROPERTY()
	TWeakObjectPtr<AUnifiedEventBox> Hitbox;
	
	UPROPERTY()
	AALineTrail* CurrentTailSegment;
	
	// 当前这一段的起始位置（即上一次转弯的位置）
	FVector LastTurnLocation;
	
	// 用来记录下一次是左转还是右转 (true=左, false=右)
	bool bTurnLeft = true;
	
	// 用来记录现在是否在按键窗口内
	bool bCanTriggerIntroNote = false;
	
	float MusicStartTime = 0.0f;
	float TurnStartMusicTime = 0.0f;
	float IntroOffsetTime = 0.0f;
};
