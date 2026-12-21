// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/UnifiedEventBox.h"

#include "Components/BoxComponent.h"
#include "Core/RhythmDirectorSubsystem.h"
#include "Engine/World.h"

AUnifiedEventBox::AUnifiedEventBox()
{
	PrimaryActorTick.bCanEverTick = false;

	EventBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("EventBoxComponent"));
	SetRootComponent(EventBoxComponent);
	EventBoxComponent->SetBoxExtent(FVector(60.0f, 60.0f, 60.0f));
	EventBoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	EventBoxComponent->SetGenerateOverlapEvents(true);
	EventBoxComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	EventBoxComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AUnifiedEventBox::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	FColor DebugColor = FColor::White;
	switch (EventType)
	{
	case EUnifiedEventType::IntroNoteWindow:
		DebugColor = FColor::Yellow;
		break;
	case EUnifiedEventType::IntroNoteTriggered:
		DebugColor = FColor::Blue;
		break;
	case EUnifiedEventType::DeathZoneTriggered:
		DebugColor = FColor::Red;
		break;
	case EUnifiedEventType::CameraDetachTriggered:
		DebugColor = FColor::Cyan;
		break;
	case EUnifiedEventType::CameraFollowTriggered:
		DebugColor = FColor::Emerald;
		break;
	case EUnifiedEventType::JumpTriggered:
		DebugColor = FColor::Green;
		break;
	case EUnifiedEventType::Finished:
		DebugColor = FColor::Orange;
		break;
	case EUnifiedEventType::LevelCueTriggered:
	default:
		DebugColor = FColor::White;
		break;
	}

	EventBoxComponent->ShapeColor = DebugColor;
	EventBoxComponent->MarkRenderStateDirty();
}

void AUnifiedEventBox::OnLevelReset_Implementation()
{
	bHasTriggered = false;
}

bool AUnifiedEventBox::IsTriggerable() const
{
	return !bHasTriggered || !bOneShot;
}

void AUnifiedEventBox::MarkTriggered()
{
	bHasTriggered = true;
}

void AUnifiedEventBox::DispatchCustomEvent(ALinePawn* TriggeringLine)
{
	OnUnifiedEventTriggeredDelegate.Broadcast(this, TriggeringLine);
}

void AUnifiedEventBox::SetBoxCollisionActive(const bool bActive)
{
	if (EventBoxComponent == nullptr)
	{
		return;
	}

	EventBoxComponent->SetGenerateOverlapEvents(bActive);
	EventBoxComponent->SetCollisionEnabled(bActive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void AUnifiedEventBox::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		if (URhythmDirectorSubsystem* RhythmDirector = World->GetSubsystem<URhythmDirectorSubsystem>())
		{
			RhythmDirector->RegisterResettableObject(this);
		}
	}
}

void AUnifiedEventBox::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (URhythmDirectorSubsystem* RhythmDirector = World->GetSubsystem<URhythmDirectorSubsystem>())
		{
			RhythmDirector->UnregisterResettableObject(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}