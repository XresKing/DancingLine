// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ResttableInterface.h"
#include "UnifiedEventBox.generated.h"

class ALinePawn;
class UBoxComponent;
class UCurveFloat;

UENUM(BlueprintType)
enum class EUnifiedEventType : uint8
{
	IntroNoteWindow,
	IntroNoteTriggered,
	DeathZoneTriggered,
	CameraDetachTriggered,
	CameraFollowTriggered,
	LevelCueTriggered,
	Finished,
	JumpTriggered
};

// 出事的时候，各大场景机关都监听这玩意儿，当然线也监听这个
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnUnifiedEventTriggered, AUnifiedEventBox*, EventBox, ALinePawn*, TriggeringLine);

UCLASS()
class DANCINGLINE_API AUnifiedEventBox : public AActor, public IResettableInterface
{
	GENERATED_BODY()

public:
	AUnifiedEventBox();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void OnLevelReset_Implementation() override;

	bool IsTriggerable() const;
	void MarkTriggered();
	void DispatchCustomEvent(ALinePawn* TriggeringLine);

	// 供 AIntroSplineRig 在瞬移对齐和淡出期间开关碰撞，避免误触发 Overlap
	UFUNCTION(BlueprintCallable, Category = "EventBox|General")
	void SetBoxCollisionActive(bool bActive);

	// 碰撞箱组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EventBox|Component")
	TObjectPtr<UBoxComponent> EventBoxComponent;

	// 触发事件类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|General")
	EUnifiedEventType EventType = EUnifiedEventType::LevelCueTriggered;

	// 是否是一次性，默认 True
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|General")
	bool bOneShot = true;

	// 开场 Spline 节点索引（1 ~ N-1，由 AIntroSplineRig 自动写入或手动配置）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Intro",
		meta = (EditCondition = "EventType == EUnifiedEventType::IntroNoteWindow", EditConditionHides))
	int32 IntroNoteIndex = 0;

	// 是否使用自定义转向方向（勾选后优先按 NextTurnDirection 转向）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|General")
	bool bIsFlipTurnDirection = false;

	// 命中此箱后的自定义前进方向（水平 2D 归一化使用）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|General")
	FVector NextTurnDirection = FVector(0.0f, 1.0f, 0.0f);

	// --- Jump 专属参数 ---
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Jump",
	//	meta = (EditCondition = "EventType == EUnifiedEventType::JumpTriggered", EditConditionHides))
	//TObjectPtr<UCurveFloat> JumpCurve = nullptr;
//
	//// 勾选后落地强行对齐 OverrideLandingZ；不勾则用“起跳 Z + 曲线终值”
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Jump",
	//	meta = (EditCondition = "EventType == EUnifiedEventType::JumpTriggered", EditConditionHides))
	//bool bOverrideLandingZ = false;
//
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Jump",
	//	meta = (EditCondition = "EventType == EUnifiedEventType::JumpTriggered && bOverrideLandingZ", EditConditionHides))
	//float OverrideLandingZ = 0.0f;

	// 代理：场景机关/路灯/蓝图可直接监听
	UPROPERTY(BlueprintAssignable, Category = "EventBox|Events")
	FOnUnifiedEventTriggered OnUnifiedEventTriggeredDelegate;

	// --- Camera 专属参数 ---
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Camera",
	//	meta = (EditCondition = "EventType == EUnifiedEventType::CameraDetachTriggered", EditConditionHides))
	//TObjectPtr<AActor> ExternalCameraActor = nullptr;
//
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Camera",
	//	meta = (EditCondition = "EventType == EUnifiedEventType::CameraDetachTriggered && ExternalCameraActor == nullptr", EditConditionHides))
	//FTransform DetachedTargetTransform = FTransform::Identity;
//
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Camera",
	//	meta = (EditCondition = "EventType == EUnifiedEventType::CameraDetachTriggered || EventType == EUnifiedEventType::CameraFollowTriggered", EditConditionHides))
	//float CameraBlendTime = 0.8f;
//
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Camera",
	//	meta = (EditCondition = "EventType == EUnifiedEventType::CameraDetachTriggered || EventType == EUnifiedEventType::CameraFollowTriggered", EditConditionHides))
	//float CameraBlendSpeed = 4.0f;

	// --- LevelCue 专属参数 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EventBox|Cue",
		meta = (EditCondition = "EventType == EUnifiedEventType::LevelCueTriggered", EditConditionHides))
	FName EventTag = NAME_None;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool bHasTriggered = false;
};