#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "StealthHUD.generated.h"

class ARouteRecorder;
class ACameraOptimizer;

UCLASS()
class AIPROJECT_API AStealthHUD : public AHUD
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;

    UPROPERTY()
    ARouteRecorder* Recorder = nullptr;

    UPROPERTY()
    ACameraOptimizer* Optimizer = nullptr;

public:
    virtual void DrawHUD() override;
};