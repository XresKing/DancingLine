// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

#include "LinePawn.generated.h"

struct FInputActionValue;
class UInputAction;
class UInputMappingContext;
class UNiagaraSystem;
class UNiagaraComponent;

// 超绝
UENUM(BlueprintType)
enum class ELineState : uint8
{
	IntroWaiting,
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
	TObjectPtr<UStaticMeshComponent> LineHeadComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UStaticMeshComponent> LineHeadDecoration;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UBoxComponent> CollisionComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UNiagaraComponent> AirTrialComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Line|Components")
	TObjectPtr<UNiagaraSystem> DeathBurstEffect;
	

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
	int32 InputMappingPriority = 10;
	
private:
	ELineState CurrentState;	
	
	// 注册本地玩家上下文
	void RegisterInputMappingContext();
	
	// 转向瞬间回调
	void OnTurnInputStarted(const FInputActionValue& InputActionValue);
	
	// 重开瞬间回调
	void OnRestartInputStarted(const FInputActionValue& InputActionValue);
};
