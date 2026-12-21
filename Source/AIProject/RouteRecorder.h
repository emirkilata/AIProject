// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RouteRecorder.generated.h"

USTRUCT(BlueprintType)
struct FRoutePoint
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Route")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Route")
	float Time = 0.f;
};

UCLASS()
class AIPROJECT_API ARouteRecorder : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ARouteRecorder();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// time between samples
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route",
		meta = (ClampMin = "0.05"))
	float SampleInterval = 0.25f;

	// points from this turn
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Route")
	TArray<FRoutePoint> RoutePoints;

	// route from lats run
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Route")
	TArray<FRoutePoint> PreviousRoute;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Evaluation")
	int32 VisibleRoutePoints = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Evaluation")
	float RouteCoverage = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Evaluation")
	bool bHasEvaluation = false;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Route")
	FString SaveSlotName = TEXT("LastPlayerRoute");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	bool bShowRoute = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	bool bAutoSaveRoute = true;

	bool bSkipAutoSaveOnLevelTransition = false;

	float TimeSinceLastSample = 0.f;
	float RecordingStartTime = 0.f;

	void RecordPosition();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Route")
	bool SaveRoute();

	void SkipAutoSaveOnLevelTransition()
	{
		bSkipAutoSaveOnLevelTransition = true;
	}

	void LoadRoute();

	UFUNCTION(BlueprintCallable, Category = "Evaluation")
	void EvaluatePreviousRoute();

	float GetRouteCoverage() const;

	bool HasPreviousRoute() const;

	int32 GetRecordedPointCount() const
	{
		return RoutePoints.Num();
	}

	int32 GetPreviousPointCount() const
	{
		return PreviousRoute.Num();
	}

	int32 GetVisiblePointCount() const
	{
		return VisibleRoutePoints;
	}

};
