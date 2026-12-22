// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ALineTrail.h"

AALineTrail::AALineTrail()
{
	PrimaryActorTick.bCanEverTick = false; // 不需要 Tick，被动更新

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	RootComponent = MeshComp;

	MeshComp->SetSimulatePhysics(true);
	MeshComp->SetEnableGravity(true);

	MeshComp->SetCollisionProfileName(TEXT("PhysicsActor"));
}

void AALineTrail::UpdateTailGeometry(const FVector& Start, const FVector& End, const float Width, const float Height)
{
	FVector CenterLocation = (Start + End) * 0.5f;

	FVector Direction = (End - Start);
	float Length = Direction.Size();

	if (Length < 0.1f) return;

	FRotator Rotation = FRotationMatrix::MakeFromX(Direction).Rotator();

	SetActorLocation(CenterLocation);
	SetActorRotation(Rotation);

	FVector NewScale;
	NewScale.X = Length / 100.0f;
	NewScale.Y = Width / 100.0f;
	NewScale.Z = Height / 100.0f;

	SetActorScale3D(NewScale);
}