// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ALineTrail.generated.h"


UCLASS()
class DANCINGLINE_API AALineTrail : public AActor
{
	GENERATED_BODY()
    
public:	
	AALineTrail();

	// 更新这一段尾巴的形状
	// Start: 这一段的起点（转弯处）
	// End: 这一段的终点（目前方块的位置）
	void UpdateTailGeometry(const FVector& Start, const FVector& End, const float Width, const float Height);
	FORCEINLINE UStaticMeshComponent* GetStaticMeshComponent() const { return MeshComp; }
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* MeshComp;
};