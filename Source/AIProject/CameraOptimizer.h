// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "CameraOptimizer.generated.h"

class ACameraMountPoint;
class ASecurityCamera;
class ARouteRecorder;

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

	void CreateInitialPopulation();

	float EvaluateLayout(const FCameraLayout& Layout);

	FRandomStream RandomStream;

	FCameraLayout CreateRandomLayout();

	void ApplyLayout(const FCameraLayout& Layout);

	void CreateCameras();

	bool CollectMountPoints();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
