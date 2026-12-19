#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ResttableInterface.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UResettableInterface : public UInterface
{
    GENERATED_BODY()
};

class DANCINGLINE_API IResettableInterface
{
    GENERATED_BODY()

public:
    // 关卡死亡重开或回到起点时调用，C++ 子类重写 OnLevelReset_Implementation()
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Rhythm|Reset")
    void OnLevelReset();
};
