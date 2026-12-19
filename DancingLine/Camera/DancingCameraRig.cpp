// Fill out your copyright notice in the Description page of Project Settings.


#include "Camera/DancingCameraRig.h"

// Sets default values
ADancingCameraRig::ADancingCameraRig()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ADancingCameraRig::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ADancingCameraRig::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ADancingCameraRig::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

