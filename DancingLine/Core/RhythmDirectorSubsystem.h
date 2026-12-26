// Fill out your copyright notice in the Description page of Project Settings.
//
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

#include "RhythmDirectorSubsystem.generated.h"

/**
 * 
 */

class UAudioComponent;
class USoundBase;
class USoundWave;

UENUM(BlueprintType)
enum  class ERhythmPlaybackState : uint8
{
	Idle,
	IntroWaiting,
	Playing,
	Paused,
	Dead,
	Finished
};

// 与音乐强相关的场景编排
USTRUCT(BlueprintType)
struct FRhythmCueEvent
{
	GENERATED_BODY()
	
	// 触发时间点
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rhythm|Cue")
	float TriggerTimeSeconds = 0.0f;
	
	// 事件标签，供场景的actor监听
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rhythm|Cue")
	FName CueTag = NAME_None;
	
	// 重开时统一归零
	bool bHasTriggered = false;
};

// 操他妈的踩中开头音符多播代理
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnIntroNoteTriggered, int32, StepIndex, int32, TotalSteps);
// 操他妈的没继续开头音符多播代理
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnIntroFadedOut);
// 操他妈的开头音符踩完多播代理
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnIntroCompleted);
// 操他妈的大事件多播代理
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRhythmCueTriggered, FName, CueTag, float, TriggerTimeSeconds);
// 操他妈的音乐状态改变多播代理
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRhythmStateChanged, ERhythmPlaybackState, NewState);
// 操他妈的重置关卡多播代理
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRhythmLevelReset);

UCLASS()
class DANCINGLINE_API URhythmDirectorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;
	
	int32 GetCurrentIntroNoteIndex() const;
	
	// 配置关卡音乐、开场的音符、事件表
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Setup")
	void ConfigureLevelTrack(USoundBase* NewMainSoundTrack,
							 const TArray<USoundBase*>& NewIntroNoteSounds,
							 const TArray<FRhythmCueEvent>& NewCueEvents,
							 float NewIntroNoteTimeoutSeconds = 2.0f);
	
	// 操他妈进入开场音符
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Control")
	void BeginIntroWaiting();
	
	// 走完了开场的所有音符
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Control")
	bool TriggerIntroStep();
	
	// 开始主音乐
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Control")
	void StartMainTrack(const float StartTimeSeconds = 0.0f);
	
	// 暂停音乐
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Control")
	void PauseTrack();
	
	// 恢复音乐
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Control")
	void ResumeTrack();
	
	// 触发死亡
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Control")
	void TriggerDeath();
	
	// 重新开始关卡
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Control")
	void RestartLevel(const bool bRestartFromIntro = true);
	
	// 注册可重置的物件
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Reset")
	void RegisterResettableObject(UObject* TargetObject);
	
	// 注销可重置的物件
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Reset")
	void UnregisterResettableObject(UObject* TargetObject);
	
	// 获得全局音乐时间
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Clock")
	float GetCurrentAudioTime() const;
	
	// 获得全局音乐状态
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Clock")
	ERhythmPlaybackState GetCurrentAudioState() const;
	
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Clock")
	float GetMainTrackDuration() const;
	
	// 开始计时（从 0 开始）
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Clock")
	void StartCustomTimer();

	// 停止计时
	UFUNCTION(BlueprintCallable, Category = "Rhythm|Clock")
	void StopCustomTimer();

	// 获取当前已流逝的精确时间（秒）
	UFUNCTION(BlueprintPure, Category = "Rhythm|Clock")
	double GetElapsedTimerSeconds() const;

	// 是否正在计时
	UFUNCTION(BlueprintPure, Category = "Rhythm|Clock")
	bool IsTimerRunning() const { return bIsTimerRunning; }
	
	// ---多播代理的可绑定函数们---
	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Event")
	FOnIntroNoteTriggered OnIntroNoteTriggeredDelegate;
	
	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Event")
	FOnIntroFadedOut OnIntroFadedOutDelegate;
	
	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Event")
	FOnIntroCompleted OnIntroCompletedDelegate;
	
	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Event")
	FOnRhythmCueTriggered OnRhythmCueTriggeredDelegate;
	
	UPROPERTY(BlueprintAssignable, Category = "Rhtyhm|Event")
	FOnRhythmLevelReset OnRhythmLevelResetDelegate;
	
	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Event")
	FOnRhythmStateChanged OnRhythmStateChangedDelegate;
	
private:
	bool EnsureMainAudioComponent();
	void SetPlaybackState(const ERhythmPlaybackState NewState);
	void UpdateAudioClock(const float DeltaTime);
	void ProcessCueEvent();
	void UpdateIntroTimeOut(const float DeltaTime);
	void StopAllAudioPlayback();
	
	UFUNCTION()
	void HandleAudioPlaybackPercent(const USoundWave* PlayingSoundWave, const float PlaybackPercent);
	
	UFUNCTION()
	void HandleAudioFinished();
	
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> MainTrack = nullptr;
	
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundBase>> IntroNoteSounds;
	
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MainAudioComponent = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveIntroAudioComponent = nullptr;
	
	TArray<FRhythmCueEvent> CueEvents;
	TArray<TWeakObjectPtr<UObject>> RegisteredResettableObjects;
	ERhythmPlaybackState CurrentState = ERhythmPlaybackState::Idle;
	
	float CurrentAudioTime = 0.0f;
	float MainTrackDuration = 0.0f;
	float LastReportedAudioTime = 0.0f;
	double LastReportedRealAudioTime = 0.0;
	bool bHasValidAudioReport = false;
	
	// 误差大于 0.15s 时硬对齐，否则平滑吸收微漂移
	float HardSnapDriftThreshold = 0.15f;
	float DriftCorrectionSpeed = 8.0f;

	// 开场单音推进与超时参数
	int32 CurrentIntroStepIndex = 0;
	float IntroIdleElapsedSeconds = 0.0f;
	float IntroNoteTimeoutSeconds = 2.0f;
	bool bIsIntroSequenceActive = false;

	// 下一个待触发的 Cue 索引
	int32 NextCueEventIndex = 0;
	
	// Intro时的计时器参数
	double TimerStartTime = 0.0;
	double StoppedElapsedTime = 0.0;
	bool bIsTimerRunning = false;
};

