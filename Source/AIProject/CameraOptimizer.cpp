// Fill out your copyright notice in the Description page of Project Settings.


#include "CameraOptimizer.h"
#include "CameraMountPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"

// Sets default values
ACameraOptimizer::ACameraOptimizer()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(
		TEXT("SceneRoot")
	);
}

// Called when the game starts or when spawned
void ACameraOptimizer::BeginPlay()
{
	Super::BeginPlay();

	bMountPointsReady = CollectMountPoints();

	if (bMountPointsReady)
	{
		UE_LOG(LogTemp, Display,
			TEXT("Found %d mount points. Ready for %d cameras."),
			MountPoints.Num(),
			CameraCount
		);
	}
}

// Called every frame
void ACameraOptimizer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

bool ACameraOptimizer::CollectMountPoints()
{
	MountPoints.Empty();

	TArray<AActor*> FoundPoints;
	UGameplayStatics::GetAllActorsOfClass(
		this, ACameraMountPoint::StaticClass(), FoundPoints
	);

	for (int32 i = 0; i < FoundPoints.Num(); i++)
	{
		ACameraMountPoint* Point =
			Cast<ACameraMountPoint>(FoundPoints[i]);

		if (Point != nullptr)
		{
			if (Point->MountID < 0)
			{
				UE_LOG(LogTemp, Error,
					TEXT("MountID cannot be negative."));
				MountPoints.Empty();
				return false;
			}

			MountPoints.Add(Point);
		}
	}

	if (CameraCount < 1 || MountPoints.Num() < CameraCount)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Not enough mount points for the camera count."));
		MountPoints.Empty();
		return false;
	}

	// sort by ID
	for (int32 i = 0; i < MountPoints.Num() - 1; i++)
	{
		for (int32 j = i + 1; j < MountPoints.Num(); j++)
		{
			if (MountPoints[j]->MountID < MountPoints[i]->MountID)
			{
				ACameraMountPoint* Temp = MountPoints[i];
				MountPoints[i] = MountPoints[j];
				MountPoints[j] = Temp;
			}
		}
	}

	// check for repeated IDs
	for (int32 i = 1; i < MountPoints.Num(); i++)
	{
		if (MountPoints[i]->MountID == MountPoints[i - 1]->MountID)
		{
			UE_LOG(LogTemp, Error,
				TEXT("Duplicate MountID: %d"),
				MountPoints[i]->MountID
			);

			MountPoints.Empty();
			return false;
		}
	}

	return true;
}

