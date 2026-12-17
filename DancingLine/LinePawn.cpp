// Fill out your copyright notice in the Description page of Project Settings.


#include "LinePawn.h"

// Sets default values
ALinePawn::ALinePawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ALinePawn::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ALinePawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ALinePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

