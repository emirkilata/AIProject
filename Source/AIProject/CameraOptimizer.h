// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "CameraCoverageModel.h"
#include "CameraOptimizer.generated.h"

class ACameraMountPoint;
class ASecurityCamera;
class ARouteRecorder;

UENUM(BlueprintType)
enum class ECrossoverMethod : uint8
{
	Uniform UMETA(DisplayName = "Uniform"),
	SinglePoint UMETA(DisplayName = "Single Point"),
	UniformThenSinglePoint UMETA(DisplayName = "Uniform Then Single Point")
};

USTRUCT(BlueprintType)
struct FCameraLayout
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Layout")
	TArray<int32> MountIndices;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Layout")
	TArray<int32> YawSteps;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Layout")
	float Fitness = -1.f;
};

struct FCameraTrainingSample
{
	TArray<float> Features;
	float TargetCoverage = 0.f;
};

UCLASS()
class AIPROJECT_API ACameraOptimizer : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ACameraOptimizer();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// camera locations
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	TArray<ACameraMountPoint*> MountPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimizer",
		meta = (ClampMin = "1"))
	int32 CameraCount = 3;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	bool bMountPointsReady = false;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Optimizer")
	TSubclassOf<ASecurityCamera> CameraClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	TArray<ASecurityCamera*> SpawnedCameras;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimizer")
	int32 RandomSeed = 12345;

	int32 NextRandomSeed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimizer")
	ECrossoverMethod CrossoverMethod = ECrossoverMethod::Uniform;

	ECrossoverMethod NextCrossoverMethod = ECrossoverMethod::Uniform;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	FCameraLayout CurrentLayout;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimizer",
		meta = (ClampMin = "2"))
	int32 PopulationSize = 20;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	TArray<FCameraLayout> Population;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	FCameraLayout BestLayout;

	UPROPERTY()
	ARouteRecorder* Recorder = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimizer",
		meta = (ClampMin = "0"))
	int32 GenerationCount = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimizer")
	bool bTrainModelDuringOptimization = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimizer",
		meta = (EditCondition = "bTrainModelDuringOptimization"))
	bool bUseModelForSelection = false;

	bool bNextUseModelForSelection = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiments")
	bool bRunExactBenchmark = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimizer",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MutationRate = 0.15f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	int32 CurrentGeneration = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	int32 ExactEvaluationCount = 0;

	int32 ModelSelectionCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	double OptimizationTimeMs = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	float InitialBestFitness = -1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Optimizer")
	TArray<float> BestFitnessHistory;

	FCameraLayout SelectParent();

	FCameraLayout Crossover(
		const FCameraLayout& ParentA,
		const FCameraLayout& ParentB
	);

	FCameraLayout CrossoverOnce(
		const FCameraLayout& ParentA,
		const FCameraLayout& ParentB,
		ECrossoverMethod Method
	);

	void Mutate(FCameraLayout& Layout);

	bool RunOptimization();

	void SaveExperimentResult() const;

	void CreateInitialPopulation();

	float EvaluateLayout(const FCameraLayout& Layout);

	TArray<float> EncodeLayout(const FCameraLayout& Layout) const;

	TArray<FCameraTrainingSample> TrainingSamples;

	TArray<int32> TrainIndices;
	TArray<int32> ValidationIndices;
	TArray<int32> TestIndices;

	void RecordTrainingSample(const FCameraLayout& Layout, float Coverage);

	float EvaluateCoverageBaseline() const;

	void LogModelTestError() const;

	FCameraCoverageModel CoverageModel;

	float TrainCoverageModel();

	FRandomStream RandomStream;

	FCameraLayout CreateRandomLayout();

	void ApplyLayout(const FCameraLayout& Layout);

	int32 CountVisibleForBenchmark(const FCameraLayout& Layout);

	void RunExactBenchmark();

	void CreateCameras();

	bool CollectMountPoints();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	float GetInitialBestFitness() const
	{
		return InitialBestFitness;
	}

	float GetBestFitness() const
	{
		return BestLayout.Fitness;
	}

	FString GetCrossoverLabel(bool bForNextRound = false) const
	{
		switch (bForNextRound ? NextCrossoverMethod : CrossoverMethod)
		{
		case ECrossoverMethod::Uniform:
			return TEXT("Uniform");

		case ECrossoverMethod::SinglePoint:
			return TEXT("Single Point");

		case ECrossoverMethod::UniformThenSinglePoint:
			return TEXT("Uniform Then Single Point");

		default:
			return TEXT("Unknown");
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Experiments")
	void CycleNextCrossover();

	UFUNCTION(BlueprintCallable, Category = "Experiments")
	void ToggleNextMLSelection();

	UFUNCTION(BlueprintCallable, Category = "Experiments")
	void CycleNextSeed();

	int32 GetRandomSeed(bool bForNextRound = false) const
	{
		return bForNextRound ? NextRandomSeed : RandomSeed;
	}

	bool IsModelSelectionEnabled(bool bForNextRound = false) const
	{
		const bool bSelectionEnabled =
			bForNextRound ? bNextUseModelForSelection : bUseModelForSelection;

		return bTrainModelDuringOptimization && bSelectionEnabled;
	}

};
