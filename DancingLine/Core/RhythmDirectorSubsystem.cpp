// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/RhythmDirectorSubsystem.h"
#include "Core/ResttableInterface.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"

bool URhythmDirectorSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	const UWorld* World = Cast<UWorld>(Outer);
	return World != nullptr && World -> IsGameWorld();
}

void URhythmDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	CurrentState = ERhythmPlaybackState::Idle;
	CurrentAudioTime = 0.0f;
	MainTrackDuration = 0.0f;
	LastReportedAudioTime = 0.0f;
	LastReportedRealAudioTime = 0.0;
	bHasValidAudioReport = false;
	CurrentIntroStepIndex = 0;
	IntroIdleElapsedSeconds = 0.0f;
	bIsIntroSequenceActive = false;
	NextCueEventIndex = 0;
}

void URhythmDirectorSubsystem::Deinitialize()
{
	StopAllAudioPlayback();
	if (MainAudioComponent != nullptr)
	{
		MainAudioComponent -> OnAudioPlaybackPercent.RemoveAll(this);
		MainAudioComponent -> OnAudioFinished.RemoveAll(this);
		MainAudioComponent = nullptr;
	}
	
	RegisteredResettableObjects.Empty();
	CueEvents.Empty();
	IntroNoteSounds.Empty();
	MainTrack = nullptr;
	
	
	Super::Deinitialize();
}

void URhythmDirectorSubsystem::Tick(float DeltaTime)
{
	if (CurrentState == ERhythmPlaybackState::Playing)
	{
		UpdateAudioClock(DeltaTime);
		ProcessCueEvent();
	}
	else if (CurrentState == ERhythmPlaybackState::IntroWaiting)
	{
		UpdateIntroTimeOut(DeltaTime);
	}
}

TStatId URhythmDirectorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(URhythmDirectorSubsystem, STATGROUP_Tickables);
}

bool URhythmDirectorSubsystem::IsTickable() const
{
	// 有点脱裤子放屁的意味在里面
	const UWorld* World = GetWorld();
	return !IsTemplate() && World != nullptr && World -> IsGameWorld();
}

void URhythmDirectorSubsystem::ConfigureLevelTrack(USoundBase* NewMainSoundTrack, const TArray<USoundBase*>& NewIntroNoteSounds, const TArray<FRhythmCueEvent>& NewCueEvents, float NewIntroNoteTimeoutSeconds)
{
	StopAllAudioPlayback();
	
	MainTrack = NewMainSoundTrack;
	IntroNoteSounds = NewIntroNoteSounds;
	MainTrackDuration = (MainTrack != nullptr) ? MainTrack -> GetDuration() : 0.0f;
	IntroNoteTimeoutSeconds = FMath::Max(0.5f, NewIntroNoteTimeoutSeconds);
	
	CueEvents = NewCueEvents;
	for (FRhythmCueEvent& CueEvent : CueEvents)
	{
		CueEvent.bHasTriggered = false;
	}
	CueEvents.Sort([](const FRhythmCueEvent& LeftEvent, const FRhythmCueEvent& RightEvent)
	{
		return LeftEvent.TriggerTimeSeconds < RightEvent.TriggerTimeSeconds;
	});
	
	NextCueEventIndex = 0;
	CurrentAudioTime = 0.0f;
	CurrentIntroStepIndex = 0;
	IntroIdleElapsedSeconds = 0.0f;
	bIsIntroSequenceActive = false;
	bHasValidAudioReport = false;
	
	EnsureMainAudioComponent();
	if (MainAudioComponent != nullptr && MainTrack != nullptr)
	{
		MainAudioComponent -> SetSound(MainTrack);
	}
	
	SetPlaybackState(ERhythmPlaybackState::Idle);
}

void URhythmDirectorSubsystem::BeginIntroWaiting()
{
	StopAllAudioPlayback();
	
	CurrentAudioTime = 0.0f;
	CurrentIntroStepIndex = 0;
	IntroIdleElapsedSeconds = 0.0f;
	bIsIntroSequenceActive = false;
	NextCueEventIndex = 0;
	bHasValidAudioReport = false;
	
	if (IntroNoteSounds.Num() > 0)
	{
		SetPlaybackState(ERhythmPlaybackState::IntroWaiting);
	}
	else
	{
		SetPlaybackState(ERhythmPlaybackState::Idle);
	}
	
}

bool URhythmDirectorSubsystem::TriggerIntroStep()
{
	// 刚开始游戏时，第一次点击就进入状态
	if (CurrentState == ERhythmPlaybackState::Idle && IntroNoteSounds.Num() > 0)
	{
		SetPlaybackState(ERhythmPlaybackState::IntroWaiting);
	}
	
	if (CurrentState != ERhythmPlaybackState::IntroWaiting)
	{
		return false;
	}
	
	if (IntroNoteSounds.Num() == 0)
	{
		StartMainTrack(0.0f);
		OnIntroCompletedDelegate.Broadcast();
		return true;
	}
	
	if (ActiveIntroAudioComponent != nullptr && ActiveIntroAudioComponent->IsPlaying())
	{
		ActiveIntroAudioComponent -> FadeOut(0.15f, 0.0f, EAudioFaderCurve::SCurve);
	}
	UWorld* World = GetWorld();
	
	USoundBase* CurrentNoteSound = IntroNoteSounds.IsValidIndex(CurrentIntroStepIndex) ? IntroNoteSounds[CurrentIntroStepIndex].Get() : nullptr;
	if (World != nullptr && CurrentNoteSound != nullptr)
	{
		ActiveIntroAudioComponent = UGameplayStatics::SpawnSound2D(World, CurrentNoteSound, 1.0f, 1.0f, 0.0f, nullptr, false, true);
	}
	const int32 PlayedStepIndex = CurrentIntroStepIndex;
	const int32 TotalSteps = IntroNoteSounds.Num();
	
	CurrentIntroStepIndex++;
	IntroIdleElapsedSeconds = 0.0f;
	bIsIntroSequenceActive = true;
	OnIntroNoteTriggeredDelegate.Broadcast(PlayedStepIndex, TotalSteps);
	
	// 开场触发完成后广播
	if (CurrentIntroStepIndex >= TotalSteps)
	{
		bIsIntroSequenceActive = false;
		StartMainTrack(0.0f);
		OnIntroCompletedDelegate.Broadcast();
		return true;
	}
	
	return false;
}

void URhythmDirectorSubsystem::StartMainTrack(const float StartTimeSeconds)
{
	if (MainTrack == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("RhythmDirectorSubsystem: MainTrackSound 为空，无法启动主曲目。"));
		return;
	}
	if (!EnsureMainAudioComponent())
	{
		UE_LOG(LogTemp, Warning, TEXT("RhythmDirectorSubsystem: 创建 MainAudioComponent 失败。"));
		return;
	}
	
	const float ClampedStartTime = FMath::Max(0.0f, StartTimeSeconds);
	CurrentAudioTime = ClampedStartTime;
	LastReportedAudioTime = ClampedStartTime;
	LastReportedRealAudioTime = FPlatformTime::Seconds();
	bHasValidAudioReport = false;
	bIsIntroSequenceActive = false;
	IntroIdleElapsedSeconds = 0.0f;
	
	// 此处的写法可以使得从中间插入调试的话，能直接跳过前面的事件！
	// ATTENTION: 后续的复活机制可以复用这里的逻辑
	NextCueEventIndex = 0;
	for (int32 EventIndex = 0; EventIndex < CueEvents.Num(); ++EventIndex)
	{
		if (CueEvents[EventIndex].TriggerTimeSeconds < ClampedStartTime)
		{
			CueEvents[EventIndex].bHasTriggered = true;
			NextCueEventIndex = EventIndex + 1;
		}
		else
		{
			CueEvents[EventIndex].bHasTriggered = false;
		}
	}
	
	MainAudioComponent -> SetSound(MainTrack);
	MainAudioComponent -> SetPaused(false);
	MainAudioComponent -> Play(ClampedStartTime);
	
	SetPlaybackState(ERhythmPlaybackState::Playing);
}

void URhythmDirectorSubsystem::PauseTrack()
{
	if (CurrentState != ERhythmPlaybackState::Playing)
	{
		return;
	}
	
	if (MainAudioComponent != nullptr)
	{
		MainAudioComponent -> SetPaused(true);
	}
	
	bHasValidAudioReport = false;
	SetPlaybackState(ERhythmPlaybackState::Paused);
}

void URhythmDirectorSubsystem::ResumeTrack()
{
	if (CurrentState != ERhythmPlaybackState::Paused)
	{
		return;
	}
	if (MainAudioComponent != nullptr)
	{
		MainAudioComponent -> SetPaused(false);
	}
	
	bHasValidAudioReport = false;
	SetPlaybackState(ERhythmPlaybackState::Playing);
}

void URhythmDirectorSubsystem::TriggerDeath()
{
	if (CurrentState == ERhythmPlaybackState::Dead)
	{
		return;
	}
	SetPlaybackState(ERhythmPlaybackState::Dead);
	StopAllAudioPlayback();
}

void URhythmDirectorSubsystem::RestartLevel(const bool bRestartFromIntro)
{
	StopAllAudioPlayback();
	
	CurrentAudioTime = 0.0f;
	LastReportedAudioTime = 0.0f;
	LastReportedRealAudioTime = 0.0;
	bHasValidAudioReport = false;
	CurrentIntroStepIndex = 0;
	IntroIdleElapsedSeconds = 0.0f;
	bIsIntroSequenceActive = false;
	NextCueEventIndex = 0;
	TimerStartTime = 0.0;
	StoppedElapsedTime = 0.0;
	bIsTimerRunning = false;

	
	for (FRhythmCueEvent& CueEvent : CueEvents)
	{
		CueEvent.bHasTriggered = false;
	}
	for (int32 ObjectIndex = RegisteredResettableObjects.Num() - 1; ObjectIndex >= 0; --ObjectIndex)
	{
		UObject* TargetObject = RegisteredResettableObjects[ObjectIndex].Get();
		if (!IsValid(TargetObject))
		{
			RegisteredResettableObjects.RemoveAtSwap(ObjectIndex);
			continue;
		}
		if (TargetObject -> Implements<UResettableInterface>())
		{
			IResettableInterface::Execute_OnLevelReset(TargetObject);
		}
	}
	
	OnRhythmLevelResetDelegate.Broadcast();
	
	if (bRestartFromIntro && IntroNoteSounds.Num() > 0)
	{
		SetPlaybackState(ERhythmPlaybackState::IntroWaiting);
	}
	else
	{
		SetPlaybackState(ERhythmPlaybackState::Idle);
	}
}

void URhythmDirectorSubsystem::RegisterResettableObject(UObject* TargetObject)
{
	if (!IsValid(TargetObject) || !TargetObject->Implements<UResettableInterface>())
	{
		return;
	}
	for (const TWeakObjectPtr<UObject>& ExistingObject : RegisteredResettableObjects)
	{
		if (ExistingObject.Get() == TargetObject)
		{
			return;
		}
		
	}
	RegisteredResettableObjects.Add(TargetObject);
}

void URhythmDirectorSubsystem::UnregisterResettableObject(UObject* TargetObject)
{
	RegisteredResettableObjects.RemoveAll([TargetObject](const TWeakObjectPtr<UObject>& ExistingObject)
	{
		return !ExistingObject.IsValid() || ExistingObject.Get() == TargetObject;
	});
}

float URhythmDirectorSubsystem::GetCurrentAudioTime() const
{
	return CurrentAudioTime;
}

ERhythmPlaybackState URhythmDirectorSubsystem::GetCurrentAudioState() const
{
	return CurrentState;
}

float URhythmDirectorSubsystem::GetMainTrackDuration() const
{
	return MainTrackDuration;
}

void URhythmDirectorSubsystem::StartCustomTimer()
{
	if (const UWorld* World = GetWorld())
	{
		// 记录当前世界时间作为“零点”
		TimerStartTime = World->GetTimeSeconds();
		StoppedElapsedTime = 0.0;
		bIsTimerRunning = true;
	}
}

void URhythmDirectorSubsystem::StopCustomTimer()
{
	if (bIsTimerRunning)
	{
		StoppedElapsedTime = GetElapsedTimerSeconds();
		bIsTimerRunning = false;
	}
}

double URhythmDirectorSubsystem::GetElapsedTimerSeconds() const
{
	if (!bIsTimerRunning)
	{
		return StoppedElapsedTime;
	}

	if (const UWorld* World = GetWorld())
	{
		return World->GetTimeSeconds() - TimerStartTime;
	}

	return 0.0;
}

bool URhythmDirectorSubsystem::EnsureMainAudioComponent()
{
	if (IsValid(MainAudioComponent))
	{
		return true;
	}
	
	UWorld* World = GetWorld();
	if (World == nullptr || MainTrack == nullptr)
	{
		return false;
	}
	MainAudioComponent = UGameplayStatics::CreateSound2D(
		World,
		MainTrack,
		1.0f,
		1.0f,
		0.0f,
		nullptr,
		false,
		false
	);
	if (!IsValid(MainAudioComponent))
	{
		return false;
	}
	MainAudioComponent->OnAudioPlaybackPercent.AddDynamic(this, &URhythmDirectorSubsystem::HandleAudioPlaybackPercent);
	MainAudioComponent->OnAudioFinished.AddDynamic(this, &URhythmDirectorSubsystem::HandleAudioFinished);
	return true;
}

void URhythmDirectorSubsystem::SetPlaybackState(const ERhythmPlaybackState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}
	CurrentState = NewState;
	OnRhythmStateChangedDelegate.Broadcast(CurrentState);
}

void URhythmDirectorSubsystem::UpdateAudioClock(const float DeltaTime)
{
	CurrentAudioTime += DeltaTime;

	if (bHasValidAudioReport)
	{
		const float ElapsedSinceReport = static_cast<float>(FPlatformTime::Seconds() - LastReportedRealAudioTime);
		const float EstimatedAudioTime = LastReportedAudioTime + ElapsedSinceReport;
		const float ClockDrift = EstimatedAudioTime - CurrentAudioTime;

		if (FMath::Abs(ClockDrift) > HardSnapDriftThreshold)
		{
			CurrentAudioTime = EstimatedAudioTime;
		}
		else
		{
			const float BlendAlpha = FMath::Clamp(DeltaTime * DriftCorrectionSpeed, 0.0f, 1.0f);
			CurrentAudioTime += ClockDrift * BlendAlpha;
		}
	}

	if (MainTrackDuration > 0.0f)
	{
		CurrentAudioTime = FMath::Clamp(CurrentAudioTime, 0.0f, MainTrackDuration);
	}
	else
	{
		CurrentAudioTime = FMath::Max(0.0f, CurrentAudioTime);
	}
}

void URhythmDirectorSubsystem::ProcessCueEvent()
{
	while (CueEvents.IsValidIndex(NextCueEventIndex))
	{
		FRhythmCueEvent& NextCueEvent = CueEvents[NextCueEventIndex];
		if (NextCueEvent.TriggerTimeSeconds > CurrentAudioTime)
		{
			break;
		}

		if (!NextCueEvent.bHasTriggered)
		{
			NextCueEvent.bHasTriggered = true;
			OnRhythmCueTriggeredDelegate.Broadcast(NextCueEvent.CueTag, NextCueEvent.TriggerTimeSeconds);
		}

		NextCueEventIndex++;
	}
}

void URhythmDirectorSubsystem::UpdateIntroTimeOut(const float DeltaTime)
{
	if (!bIsIntroSequenceActive)
	{
		return;
	}

	IntroIdleElapsedSeconds += DeltaTime;
	if (IntroIdleElapsedSeconds < IntroNoteTimeoutSeconds)
	{
		return;
	}

	// 中途停下未继续按键：渐弱当前音符并重置开场进度
	if (ActiveIntroAudioComponent != nullptr && ActiveIntroAudioComponent->IsPlaying())
	{
		ActiveIntroAudioComponent->FadeOut(0.5f, 0.0f);
	}

	CurrentIntroStepIndex = 0;
	IntroIdleElapsedSeconds = 0.0f;
	bIsIntroSequenceActive = false;
	OnIntroFadedOutDelegate.Broadcast();
}

void URhythmDirectorSubsystem::StopAllAudioPlayback()
{
	if (MainAudioComponent != nullptr)
	{
		MainAudioComponent->SetPaused(false);
		MainAudioComponent->Stop();
	}

	if (ActiveIntroAudioComponent != nullptr && ActiveIntroAudioComponent->IsPlaying())
	{
		ActiveIntroAudioComponent->Stop();
	}
	ActiveIntroAudioComponent = nullptr;
}

void URhythmDirectorSubsystem::HandleAudioPlaybackPercent(
	const USoundWave* PlayingSoundWave,
	const float PlaybackPercent)
{
	if (CurrentState != ERhythmPlaybackState::Playing)
	{
		return;
	}

	const float ReferenceDuration = (PlayingSoundWave != nullptr && PlayingSoundWave->GetDuration() > 0.0f)
		? PlayingSoundWave->GetDuration()
		: MainTrackDuration;
	
	if (ReferenceDuration <= 0.0f)
	{
		return;
	}

	const float ReportedTime = FMath::Clamp(PlaybackPercent, 0.0f, 1.0f) * ReferenceDuration;

	if (!bHasValidAudioReport && CurrentAudioTime < 0.5f && ReportedTime > 0.5f)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("RhythmDirector: ReportedTime=%.3f (Percent=%.4f, Duration=%.3f)"),
			ReportedTime,
			PlaybackPercent,
			ReferenceDuration
		);
		return;
	}
	if (bHasValidAudioReport && FMath::Abs(ReportedTime - CurrentAudioTime) > 1.0f)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("RhythmDirector: ReportedTime=%.3f, CurrentAudioTime=%.3f"),
			ReportedTime,
			CurrentAudioTime
		);
		return;
	}

	LastReportedAudioTime = ReportedTime;
	LastReportedRealAudioTime = FPlatformTime::Seconds();
	bHasValidAudioReport = true;
}

void URhythmDirectorSubsystem::HandleAudioFinished()
{
	if (CurrentState != ERhythmPlaybackState::Playing)
	{
		return;
	}

	SetPlaybackState(ERhythmPlaybackState::Finished);
}//

int32 URhythmDirectorSubsystem::GetCurrentIntroNoteIndex() const
{
	return CurrentIntroStepIndex;
}