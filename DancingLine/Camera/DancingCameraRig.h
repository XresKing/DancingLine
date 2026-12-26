#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ResttableInterface.h"
#include "DancingCameraRig.generated.h"

class ALinePawn;
class UCameraComponent;

UENUM(BlueprintType)
enum class ECameraState : uint8
{
    Follow,
    Cinematic
};

UCLASS()
class DANCINGLINE_API ADancingCameraRig : public AActor, public IResettableInterface
{
    GENERATED_BODY()

public:
    ADancingCameraRig();

    virtual void Tick(float DeltaTime) override;
    virtual void OnLevelReset_Implementation() override;
    
    UFUNCTION(BlueprintCallable, Category = "Camera|Rig")
    void SetCameraTarget(const float NewArmLength, const FRotator NewRotation, const float Speed);
    
    UFUNCTION(BlueprintCallable, Category = "Camera|Rig")
    void SetCameraFollowTarget(AActor* Target);
    
    UFUNCTION(BlueprintCallable, Category = "Camera|Rig")
    void SetCameraState(ECameraState State);
    
    // 目标臂长
    float TargetArmLength;

    // 目标旋转 (相对)
    FRotator TargetCameraRotation;

    // 运镜的插值速度
    float CameraInterpSpeed = 2.0f;

    // 初始值 (用于复位)
    float DefaultArmLength;
    FRotator DefaultCameraRotation;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // 根组件
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera|Rig")
    TObjectPtr<USceneComponent> SceneRoot;

    // 摄像头本体
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera|Rig")
    TObjectPtr<UCameraComponent> CameraComponent;
    
    // 摄像机臂 
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera|Rig")
    class USpringArmComponent* SpringArmComp;

    // 缓存的线头的位置，在跟踪时用
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Camera|Rig")
    TWeakObjectPtr<AActor> TargetActor;

    TWeakObjectPtr<USceneComponent> TargetRoot;

    
    // 滞后感
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Rig", meta = (ClampMin = "0.0"))
    float LocationLagSpeed = 6.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Rig", meta = (ClampMin = "0.0"))
    float RotationLagSpeed = 6.0f;

private:
    // 初始值们
    ECameraState InitialCameraState = ECameraState::Follow;
    float InitialSpringArmLength = .0f;
    FRotator InitialCameraRotation = FRotator(.0,.0,.0);
    FVector InitialCameraLocation = FVector(.0,.0,.0);
    
    ECameraState CurrentCameraState = ECameraState::Cinematic;
};
