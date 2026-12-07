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

	// Time between position samples, in seconds.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route",
		meta = (ClampMin = "0.05"))
	float SampleInterval = 0.25f;

	// Recorded positions and times.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Route")
	TArray<FRoutePoint> RoutePoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	bool bShowRoute = true;

	float TimeSinceLastSample = 0.f;
	float RecordingStartTime = 0.f;

	void RecordPosition();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
