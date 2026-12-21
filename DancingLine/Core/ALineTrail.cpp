// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ALineTrail.h"

// Sets default values
AALineTrail::AALineTrail()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AALineTrail::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AALineTrail::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AALineTrail::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

