#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CameraOptimizer.h"
#include "ExperimentSettingsSubsystem.generated.h"

UCLASS()
class AIPROJECT_API UExperimentSettingsSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    TOptional<ECrossoverMethod> SelectedCrossover;
    TOptional<bool> SelectedMLSelection;
    TOptional<int32> SelectedSeed;
};