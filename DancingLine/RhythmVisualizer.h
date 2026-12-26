// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RhythmVisualizer.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class DANCINGLINE_API ARhythmVisualizer : public AActor
{
    GENERATED_BODY()

public:
    ARhythmVisualizer();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual bool ShouldTickIfViewportsOnly() const override;
    virtual void Tick(float DeltaTime) override;

protected:
    virtual void BeginPlay() override;

public:
    // 方块移动速度
    UPROPERTY(EditAnywhere, Category = "Config")
    float MoveSpeed = 600.0f;

    // 路径条宽度
    UPROPERTY(EditAnywhere, Category = "Config")
    float LineWidth = 80.0f;

    // 路径条厚度
    UPROPERTY(EditAnywhere, Category = "Config")
    float LineHeight = 16.0f;

    // 转弯点圆柱直径
    UPROPERTY(EditAnywhere, Category = "Config")
    float TurnMarkerDiameter = 60.0f;

    // 转弯点圆柱高度
    UPROPERTY(EditAnywhere, Category = "Config")
    float TurnMarkerHeight = 140.0f;

    // 是否显示指向下一段方向的锥形箭头
    UPROPERTY(EditAnywhere, Category = "Config")
    bool bShowTurnArrows = true;

    // 箭头圆锥底面直径
    UPROPERTY(EditAnywhere, Category = "Config", meta = (EditCondition = "bShowTurnArrows"))
    float ArrowDiameter = 70.0f;

    // 箭头圆锥长度
    UPROPERTY(EditAnywhere, Category = "Config", meta = (EditCondition = "bShowTurnArrows"))
    float ArrowLength = 90.0f;

    // 箭头底面与转弯点圆柱外缘之间的间距
    UPROPERTY(EditAnywhere, Category = "Config", meta = (EditCondition = "bShowTurnArrows"))
    float ArrowGapFromPillar = 12.0f;

    // 箭头悬浮高度占圆柱高度的比例
    UPROPERTY(EditAnywhere, Category = "Config", meta = (EditCondition = "bShowTurnArrows", ClampMin = "0.0", ClampMax = "2.0"))
    float ArrowHeightRatio = 0.75f;

    // 最后一个转弯点后的方向预览短尾长度
    UPROPERTY(EditAnywhere, Category = "Config")
    float FinalDirectionStubLength = 200.0f;

    // 统一时间偏移
    UPROPERTY(EditAnywhere, Category = "Config")
    float TimeOffsetSeconds = 0.0f;

    // 是否按之字形自动交替转向
    UPROPERTY(EditAnywhere, Category = "Config")
    bool bZigZagPath = true;

    // 第一次转向是否左转
    UPROPERTY(EditAnywhere, Category = "Config")
    bool bFirstTurnLeft = true;

    // 左转点颜色
    UPROPERTY(EditAnywhere, Category = "Appearance")
    FLinearColor LeftTurnColor = FLinearColor(0.08f, 0.48f, 1.0f, 1.0f);

    // 右转点颜色
    UPROPERTY(EditAnywhere, Category = "Appearance")
    FLinearColor RightTurnColor = FLinearColor(1.0f, 0.25f, 0.08f, 1.0f);

    // 手动覆盖左转点材质
    UPROPERTY(EditAnywhere, Category = "Appearance")
    UMaterialInterface* LeftTurnMaterialOverride = nullptr;

    //手动覆盖右转点材质
    UPROPERTY(EditAnywhere, Category = "Appearance")
    UMaterialInterface* RightTurnMaterialOverride = nullptr;

    // 监听的 txt 文件夹路
    UPROPERTY(EditAnywhere, Category = "DataSource")
    FDirectoryPath WatchDirectory;

    UPROPERTY(EditAnywhere, Category = "DataSource")
    bool bAutoUpdateFromFolder = true;

    // 轮询间隔
    UPROPERTY(EditAnywhere, Category = "DataSource", meta = (ClampMin = "0.1"))
    float CheckIntervalSeconds = 9.5f;

    // 游戏运行时是否隐藏指路器
    UPROPERTY(EditAnywhere, Category = "DataSource")
    bool bHideInGame = false;
    
    UPROPERTY(VisibleAnywhere, Category = "Status")
    FString LoadedFilePath;

    // 当前解析出的有效转弯点数量
    UPROPERTY(VisibleAnywhere, Category = "Status")
    int32 LoadedTurnCount = 0;

    // 路径条实例化网格体组
    UPROPERTY(VisibleAnywhere, Category = "Components")
    UInstancedStaticMeshComponent* MarkerMeshes = nullptr;

    // 左转点竖柱组件
    UPROPERTY(VisibleAnywhere, Category = "Components")
    UInstancedStaticMeshComponent* LeftTurnMarkerMeshes = nullptr;

    // 右转点竖柱组件
    UPROPERTY(VisibleAnywhere, Category = "Components")
    UInstancedStaticMeshComponent* RightTurnMarkerMeshes = nullptr;

    // 左转方向指示箭头组件
    UPROPERTY(VisibleAnywhere, Category = "Components")
    UInstancedStaticMeshComponent* LeftTurnArrowMeshes = nullptr;

    // 右转方向指示箭头组件
    UPROPERTY(VisibleAnywhere, Category = "Components")
    UInstancedStaticMeshComponent* RightTurnArrowMeshes = nullptr;

    // 手动重新读取最新 txt 并重建路线
    UFUNCTION(CallInEditor, Category = "Action")
    void BuildTrackMarkers();

private:
    void ConfigureNoCollisionMeshComponent(UInstancedStaticMeshComponent* MeshComponent, UStaticMesh* StaticMeshAsset);
    void ApplyVisibilitySettings();
    void ApplyTurnMaterials();
    FString ResolveWatchDirectory() const;
    bool TryLoadLatestTxtAndRebuild(bool bForceReload);
    bool ParseTimeStampsFromContent(const FString& FileContent, TArray<float>& OutTimeStamps) const;
    void RebuildMarkerInstances();

    UPROPERTY()
    UMaterialInterface* DefaultShapeMaterial = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* LeftTurnDynamicMaterial = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* RightTurnDynamicMaterial = nullptr;

    TArray<float> CachedTimeStamps;

    FDateTime LastLoadedModificationTime = FDateTime::MinValue();
    int64 LastLoadedFileSize = -1;

    float TimeSinceLastCheck = 0.0f;
    bool bHasLoggedMissingDirectory = false;
    bool bHasLoggedEmptyDirectory = false;
};
