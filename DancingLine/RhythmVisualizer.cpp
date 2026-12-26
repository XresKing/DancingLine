// Fill out your copyright notice in the Description page of Project Settings.

#include "RhythmVisualizer.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/DefaultValueHelper.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

ARhythmVisualizer::ARhythmVisualizer()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    
    MarkerMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("MarkerMeshes"));
    LeftTurnMarkerMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("LeftTurnMarkerMeshes"));
    RightTurnMarkerMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("RightTurnMarkerMeshes"));
    LeftTurnArrowMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("LeftTurnArrowMeshes"));
    RightTurnArrowMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("RightTurnArrowMeshes"));
    
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMeshFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

    ConfigureNoCollisionMeshComponent(MarkerMeshes, CubeMeshFinder.Succeeded() ? CubeMeshFinder.Object : nullptr);
    ConfigureNoCollisionMeshComponent(LeftTurnMarkerMeshes, CylinderMeshFinder.Succeeded() ? CylinderMeshFinder.Object : nullptr);
    ConfigureNoCollisionMeshComponent(RightTurnMarkerMeshes, CylinderMeshFinder.Succeeded() ? CylinderMeshFinder.Object : nullptr);
    ConfigureNoCollisionMeshComponent(LeftTurnArrowMeshes, ConeMeshFinder.Succeeded() ? ConeMeshFinder.Object : nullptr);
    ConfigureNoCollisionMeshComponent(RightTurnArrowMeshes, ConeMeshFinder.Succeeded() ? ConeMeshFinder.Object : nullptr);

    if (BasicMaterialFinder.Succeeded())
    {
        DefaultShapeMaterial = BasicMaterialFinder.Object;
    }
}

void ARhythmVisualizer::ConfigureNoCollisionMeshComponent(
    UInstancedStaticMeshComponent* MeshComponent,
    UStaticMesh* StaticMeshAsset)
{
    if (MeshComponent == nullptr)
    {
        return;
    }

    MeshComponent -> SetupAttachment(RootComponent);
    MeshComponent -> SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MeshComponent -> SetGenerateOverlapEvents(false);
    MeshComponent -> SetCastShadow(false);

    if (StaticMeshAsset != nullptr)
    {
        MeshComponent -> SetStaticMesh(StaticMeshAsset);
    }
}

void ARhythmVisualizer::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    ApplyVisibilitySettings();
    ApplyTurnMaterials();

    if (!TryLoadLatestTxtAndRebuild(false))
    {
        RebuildMarkerInstances();
    }
}

bool ARhythmVisualizer::ShouldTickIfViewportsOnly() const
{
    return true;
}

void ARhythmVisualizer::BeginPlay()
{
    Super::BeginPlay();

    ApplyVisibilitySettings();
    ApplyTurnMaterials();
    TryLoadLatestTxtAndRebuild(true);
}

void ARhythmVisualizer::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bAutoUpdateFromFolder)
    {
        return;
    }

    TimeSinceLastCheck += DeltaTime;
    if (TimeSinceLastCheck < CheckIntervalSeconds)
    {
        return;
    }

    TimeSinceLastCheck = 0.0f;
    TryLoadLatestTxtAndRebuild(false);
}

void ARhythmVisualizer::BuildTrackMarkers()
{
    ApplyVisibilitySettings();
    ApplyTurnMaterials();
    TryLoadLatestTxtAndRebuild(true);
}

void ARhythmVisualizer::ApplyVisibilitySettings()
{
    UInstancedStaticMeshComponent* AllComponents[] =
    {
        MarkerMeshes,
        LeftTurnMarkerMeshes,
        RightTurnMarkerMeshes,
        LeftTurnArrowMeshes,
        RightTurnArrowMeshes
    };

    for (UInstancedStaticMeshComponent* MeshComponent : AllComponents)
    {
        if (MeshComponent != nullptr)
        {
            MeshComponent -> SetHiddenInGame(bHideInGame);
        }
    }
}

void ARhythmVisualizer::ApplyTurnMaterials()
{
    auto ApplyColorOrOverride = [this](
        UInstancedStaticMeshComponent* PillarMesh,
        UInstancedStaticMeshComponent* ArrowMesh,
        UMaterialInterface* OverrideMaterial,
        UMaterialInstanceDynamic*& CachedDynamicMaterial,
        const FLinearColor& TargetColor)
    {
        if (PillarMesh == nullptr || ArrowMesh == nullptr)
        {
            return;
        }

        UMaterialInterface* FinalMaterial = OverrideMaterial;
        if (FinalMaterial == nullptr && DefaultShapeMaterial != nullptr)
        {
            if (CachedDynamicMaterial == nullptr)
            {
                CachedDynamicMaterial = UMaterialInstanceDynamic::Create(DefaultShapeMaterial, this);
            }

            if (CachedDynamicMaterial != nullptr)
            {
                CachedDynamicMaterial -> SetVectorParameterValue(TEXT("Color"), TargetColor);
                FinalMaterial = CachedDynamicMaterial;
            }
        }

        if (FinalMaterial != nullptr)
        {
            PillarMesh -> SetMaterial(0, FinalMaterial);
            ArrowMesh -> SetMaterial(0, FinalMaterial);
        }
    };

    ApplyColorOrOverride(
        LeftTurnMarkerMeshes,
        LeftTurnArrowMeshes,
        LeftTurnMaterialOverride,
        LeftTurnDynamicMaterial,
        LeftTurnColor
    );

    ApplyColorOrOverride(
        RightTurnMarkerMeshes,
        RightTurnArrowMeshes,
        RightTurnMaterialOverride,
        RightTurnDynamicMaterial,
        RightTurnColor
    );
}

FString ARhythmVisualizer::ResolveWatchDirectory() const
{
    FString DirectoryPath = WatchDirectory.Path.TrimStartAndEnd();
    if (DirectoryPath.IsEmpty())
    {
        DirectoryPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("RhythmData"));
    }

    if (FPaths::IsRelative(DirectoryPath))
    {
        DirectoryPath = FPaths::ConvertRelativePathToFull(DirectoryPath);
    }

    FPaths::NormalizeDirectoryName(DirectoryPath);
    return DirectoryPath;
}

bool ARhythmVisualizer::TryLoadLatestTxtAndRebuild(const bool bForceReload)
{
    const FString ResolvedDirectory = ResolveWatchDirectory();
    if (!IFileManager::Get().DirectoryExists(*ResolvedDirectory))
    {
        if (!bHasLoggedMissingDirectory)
        {
            UE_LOG(LogTemp, Warning, TEXT("RhythmVisualizer: 监听目录不存在 -> %s"), *ResolvedDirectory);
            bHasLoggedMissingDirectory = true;
        }
        return false;
    }
    bHasLoggedMissingDirectory = false;

    TArray<FString> FoundFileNames;
    const FString SearchPattern = FPaths::Combine(ResolvedDirectory, TEXT("*.txt"));
    IFileManager::Get().FindFiles(FoundFileNames, *SearchPattern, true, false);

    if (FoundFileNames.Num() == 0)
    {
        if (!bHasLoggedEmptyDirectory)
        {
            UE_LOG(LogTemp, Warning, TEXT("RhythmVisualizer: 目录下没有找到任何 txt 文件 -> %s"), *ResolvedDirectory);
            bHasLoggedEmptyDirectory = true;
        }
        return false;
    }
    bHasLoggedEmptyDirectory = false;

    FString NewestFilePath;
    FFileStatData NewestStatData;
    bool bFoundValidStat = false;

    for (const FString& FileName : FoundFileNames)
    {
        const FString CandidatePath = FPaths::Combine(ResolvedDirectory, FileName);
        const FFileStatData CandidateStatData = IFileManager::Get().GetStatData(*CandidatePath);
        if (!CandidateStatData.bIsValid || CandidateStatData.bIsDirectory)
        {
            continue;
        }

        if (!bFoundValidStat || CandidateStatData.ModificationTime > NewestStatData.ModificationTime)
        {
            NewestFilePath = CandidatePath;
            NewestStatData = CandidateStatData;
            bFoundValidStat = true;
        }
    }

    if (!bFoundValidStat)
    {
        return false;
    }

    const bool bIsSameFile =
        NewestFilePath == LoadedFilePath &&
        NewestStatData.ModificationTime == LastLoadedModificationTime &&
        NewestStatData.FileSize == LastLoadedFileSize;

    if (!bForceReload && bIsSameFile)
    {
        return false;
    }

    FString FileContent;
    if (!FFileHelper::LoadFileToString(FileContent, *NewestFilePath))
    {
        UE_LOG(LogTemp, Warning, TEXT("RhythmVisualizer: 读取文件失败（可能正在被占用写入） -> %s"), *NewestFilePath);
        return false;
    }

    TArray<float> ParsedTimeStamps;
    if (!ParseTimeStampsFromContent(FileContent, ParsedTimeStamps))
    {
        UE_LOG(LogTemp, Warning, TEXT("RhythmVisualizer: 文件中未解析到有效时间戳 -> %s"), *NewestFilePath);
        return false;
    }

    LoadedFilePath = NewestFilePath;
    LastLoadedModificationTime = NewestStatData.ModificationTime;
    LastLoadedFileSize = NewestStatData.FileSize;
    CachedTimeStamps = MoveTemp(ParsedTimeStamps);
    LoadedTurnCount = CachedTimeStamps.Num();

    UE_LOG(LogTemp, Log, TEXT("RhythmVisualizer: 已自动加载最新 txt -> %s（共 %d 个转弯点）"), *LoadedFilePath, LoadedTurnCount);

    RebuildMarkerInstances();
    return true;
}

bool ARhythmVisualizer::ParseTimeStampsFromContent(const FString& FileContent, TArray<float>& OutTimeStamps) const
{
    OutTimeStamps.Reset();
    if (FileContent.IsEmpty())
    {
        return false;
    }

    TArray<FString> Lines;
    FileContent.ParseIntoArrayLines(Lines, true);

    const TCHAR BomCharacter = static_cast<TCHAR>(0xFEFF);
    for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
    {
        FString CleanLine = Lines[LineIndex];
        if (LineIndex == 0 && !CleanLine.IsEmpty() && CleanLine[0] == BomCharacter)
        {
            CleanLine.RemoveAt(0);
        }

        CleanLine = CleanLine.TrimStartAndEnd();
        if (CleanLine.IsEmpty() || CleanLine.StartsWith(TEXT("#")) || CleanLine.StartsWith(TEXT("//")))
        {
            continue;
        }

        FString TimeToken;
        FString RemainingPart;
        if (!CleanLine.Split(TEXT("\t"), &TimeToken, &RemainingPart) && !CleanLine.Split(TEXT(" "), &TimeToken, &RemainingPart))
        {
            TimeToken = CleanLine;
        }

        TimeToken = TimeToken.TrimStartAndEnd();

        float ParsedTime = 0.0f;
        if (!FDefaultValueHelper::ParseFloat(TimeToken, ParsedTime))
        {
            continue;
        }

        const float AdjustedTime = ParsedTime + TimeOffsetSeconds;
        if (AdjustedTime > 0.0f)
        {
            OutTimeStamps.Add(AdjustedTime);
        }
    }

    OutTimeStamps.Sort();
    return OutTimeStamps.Num() > 0;
}

void ARhythmVisualizer::RebuildMarkerInstances()
{
    if (MarkerMeshes == nullptr ||
        LeftTurnMarkerMeshes == nullptr ||
        RightTurnMarkerMeshes == nullptr ||
        LeftTurnArrowMeshes == nullptr ||
        RightTurnArrowMeshes == nullptr)
    {
        return;
    }

    MarkerMeshes -> ClearInstances();
    LeftTurnMarkerMeshes -> ClearInstances();
    RightTurnMarkerMeshes -> ClearInstances();
    LeftTurnArrowMeshes -> ClearInstances();
    RightTurnArrowMeshes -> ClearInstances();

    if (CachedTimeStamps.Num() == 0)
    {
        return;
    }

    FVector CurrentStartLocation = FVector::ZeroVector;
    FRotator CurrentRotation = FRotator::ZeroRotator;
    float LastTime = 0.0f;
    bool bNextTurnIsLeft = bFirstTurnLeft;

    const float SegmentScaleY = LineWidth / 100.0f;
    const float SegmentScaleZ = LineHeight / 100.0f;
    const float TurnScaleXY = TurnMarkerDiameter / 100.0f;
    const float TurnScaleZ = TurnMarkerHeight / 100.0f;
    const float ArrowScaleXY = ArrowDiameter / 100.0f;
    const float ArrowScaleZ = ArrowLength / 100.0f;
    const float ArrowOffsetFromCenter = (TurnMarkerDiameter * 0.5f) + (ArrowLength * 0.5f) + ArrowGapFromPillar;
    const float ArrowHeightZ = FMath::Max(TurnMarkerHeight * ArrowHeightRatio, (LineHeight * 0.5f) + (ArrowDiameter * 0.5f));

    for (const float CurrentTime : CachedTimeStamps)
    {
        const float Duration = CurrentTime - LastTime;
        if (Duration <= 0.0001f)
        {
            continue;
        }

        const float SegmentLength = Duration * MoveSpeed;
        const FVector ForwardDirection = CurrentRotation.Vector();

        // 生成当前直线路段
        const FVector SegmentCenter = CurrentStartLocation + (ForwardDirection * (SegmentLength * 0.5f));
        FTransform SegmentTransform;
        SegmentTransform.SetLocation(SegmentCenter);
        SegmentTransform.SetRotation(CurrentRotation.Quaternion());
        SegmentTransform.SetScale3D(FVector(SegmentLength / 100.0f, SegmentScaleY, SegmentScaleZ));
        MarkerMeshes -> AddInstance(SegmentTransform);

        // 推进到精确转弯点
        CurrentStartLocation += (ForwardDirection * SegmentLength);
        LastTime = CurrentTime;

        // 这一拐之后的新朝向
        const bool bIsLeftTurn = bNextTurnIsLeft;
        FRotator NextRotation = CurrentRotation;
        if (bZigZagPath)
        {
            const float TurnAngle = bIsLeftTurn ? -90.0f : 90.0f;
            NextRotation.Yaw += TurnAngle;
        }
        const FVector NextForwardDirection = NextRotation.Vector();

        UInstancedStaticMeshComponent* TargetPillarMeshes = bIsLeftTurn ? LeftTurnMarkerMeshes : RightTurnMarkerMeshes;
        UInstancedStaticMeshComponent* TargetArrowMeshes = bIsLeftTurn ? LeftTurnArrowMeshes : RightTurnArrowMeshes;

        FTransform TurnTransform;
        TurnTransform.SetLocation(CurrentStartLocation + FVector(0.0f, 0.0f, TurnMarkerHeight * 0.5f));
        TurnTransform.SetRotation(FQuat::Identity);
        TurnTransform.SetScale3D(FVector(TurnScaleXY, TurnScaleXY, TurnScaleZ));
        TargetPillarMeshes -> AddInstance(TurnTransform);

        if (bShowTurnArrows)
        {
            const FQuat ArrowRotation = FQuat::FindBetweenNormals(FVector::UpVector, NextForwardDirection);
            const FVector ArrowLocation =
                CurrentStartLocation +
                (NextForwardDirection * ArrowOffsetFromCenter) +
                FVector(0.0f, 0.0f, ArrowHeightZ);

            FTransform ArrowTransform;
            ArrowTransform.SetLocation(ArrowLocation);
            ArrowTransform.SetRotation(ArrowRotation);
            ArrowTransform.SetScale3D(FVector(ArrowScaleXY, ArrowScaleXY, ArrowScaleZ));
            TargetArrowMeshes -> AddInstance(ArrowTransform);
        }

        if (bZigZagPath)
        {
            CurrentRotation = NextRotation;
            bNextTurnIsLeft = !bNextTurnIsLeft;
        }
    }


    if (bZigZagPath && FinalDirectionStubLength > 0.0f)
    {
        const FVector FinalForwardDirection = CurrentRotation.Vector();
        const FVector StubCenter = CurrentStartLocation + (FinalForwardDirection * (FinalDirectionStubLength * 0.5f));
        FTransform StubTransform;
        StubTransform.SetLocation(StubCenter);
        StubTransform.SetRotation(CurrentRotation.Quaternion());
        StubTransform.SetScale3D(FVector(FinalDirectionStubLength / 100.0f, SegmentScaleY, SegmentScaleZ));
        MarkerMeshes -> AddInstance(StubTransform);
    }
}
