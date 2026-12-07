// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CameraOptimizer.generated.h"

class ACameraMountPoint;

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

	bool CollectMountPoints();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
