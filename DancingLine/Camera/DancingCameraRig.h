#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ResttableInterface.h"
#include "DancingCameraRig.generated.h"

class ALinePawn;
class UCameraComponent;

UENUM(BlueprintType)
enum class ECameraRigMode : uint8
{
    FollowLine,
    DetachedCinematic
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
    void BindTargetLine(ALinePawn* TargetLine);

    // 脱离线，平滑移向指定的世界坐标与角度（固定特写/横移扫镜）
    UFUNCTION(BlueprintCallable, Category = "Camera|Rig")
    void EnterDetachedTransform(const FTransform& TargetWorldTransform, const float NewBlendSpeed = 4.0f);

    // 脱离线，交权给外部摄像机 Actor（例如 Sequencer 驱动的 CineCameraActor）
    UFUNCTION(BlueprintCallable, Category = "Camera|Rig")
    void BlendToExternalCamera(AActor* ExternalCamera, const float BlendTime = 0.8f);

    // 回归以线为中心的滞后跟随
    UFUNCTION(BlueprintCallable, Category = "Camera|Rig")
    void ReturnToFollowLine(const float BlendTime = 0.8f, const float NewBlendSpeed = 4.0f);

    // 瞬移回线头基准位置（重开防拖影）
    UFUNCTION(BlueprintCallable, Category = "Camera|Rig")
    void SnapToLineImmediately();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera|Components")
    TObjectPtr<UCameraComponent> MainCameraComponent;

    // 跟随模式相对线头焦点的偏移向量（决定机位角度与距离）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Follow")
    FVector FollowLocalOffset = FVector(-750.0f, -750.0f, 820.0f);

    // 跟随模式固定视角（常用斜 45° 俯视）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Follow")
    FRotator FollowRotation = FRotator(-38.0f, 45.0f, 0.0f);

    // 水平转弯滞后速度：数值越小滞后感越明显、弧线越丝滑（建议 3.0 ~ 7.0）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Follow")
    float HorizontalLagSpeed = 4.5f;

    // 垂直跳跃滞后速度：通常略低于水平或稍高以保持画面稳定
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Follow")
    float VerticalLagSpeed = 3.0f;

    // 是否跟随目标的当前前进朝向做额外视角偏转
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Follow")
    bool bAlignOffsetWithLineDirection = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Follow", meta = (EditCondition = "bAlignOffsetWithLineDirection"))
    float DirectionLagSpeed = 3.0f;

private:
    FTransform ComputeFollowCameraTransform(const float DeltaTime);

    UPROPERTY(Transient)
    TWeakObjectPtr<ALinePawn> TargetLinePawn;

    ECameraRigMode CurrentMode = ECameraRigMode::FollowLine;

    FVector LaggedFocusLocation = FVector::ZeroVector;
    FRotator LaggedFollowYawRotation = FRotator::ZeroRotator;

    FTransform DetachedTargetTransform = FTransform::Identity;
    float CinematicBlendSpeed = 4.0f;
    bool bUsingExternalCamera = false;
};
