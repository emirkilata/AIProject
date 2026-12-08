// Fill out your copyright notice in the Description page of Project Settings.


#include "CameraOptimizer.h"
#include "CameraMountPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"
#include "SecurityCamera.h"
#include "RouteRecorder.h"
#include "Engine/World.h"
#include "TimerManager.h"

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

		// let the route load first
		GetWorld()->GetTimerManager().SetTimerForNextTick(
			this, &ACameraOptimizer::CreateCameras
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

void ACameraOptimizer::CreateCameras()
{
	if (CameraClass == nullptr)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Choose a CameraClass on CameraOptimizer."));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// use the first points for now
	for (int32 i = 0; i < CameraCount; i++)
	{
		FVector Location = MountPoints[i]->GetActorLocation();
		FRotator Rotation = MountPoints[i]->GetActorRotation();

		ASecurityCamera* NewCamera =
			GetWorld()->SpawnActor<ASecurityCamera>(
				CameraClass,
				Location,
				Rotation,
				SpawnParams
			);

		if (NewCamera == nullptr)
		{
			UE_LOG(LogTemp, Error,
				TEXT("Camera %d could not be created."), i);

			// remove the others if one fails
			for (int32 j = 0; j < SpawnedCameras.Num(); j++)
			{
				SpawnedCameras[j]->Destroy();
			}

			SpawnedCameras.Empty();
			return;
		}

		SpawnedCameras.Add(NewCamera);
	}

	UE_LOG(LogTemp, Display,
		TEXT("Created %d cameras."), SpawnedCameras.Num());

	RandomStream.Initialize(RandomSeed);

	Recorder = Cast<ARouteRecorder>(
		UGameplayStatics::GetActorOfClass(
			this, ARouteRecorder::StaticClass()
		)
	);

	if (Recorder == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("No RouteRecorder found."));
		return;
	}

	CreateInitialPopulation();
}

FCameraLayout ACameraOptimizer::CreateRandomLayout()
{
	FCameraLayout Layout;
	TArray<int32> AvailablePoints;

	for (int32 i = 0; i < MountPoints.Num(); i++)
	{
		AvailablePoints.Add(i);
	}

	for (int32 i = 0; i < CameraCount; i++)
	{
		int32 Pick = RandomStream.RandRange(
			0, AvailablePoints.Num() - 1
		);

		Layout.MountIndices.Add(AvailablePoints[Pick]);

		// don't use the same point twice
		AvailablePoints.RemoveAt(Pick);

		int32 YawStep = RandomStream.RandRange(-1, 1);
		Layout.YawSteps.Add(YawStep);
	}

	return Layout;
}

void ACameraOptimizer::ApplyLayout(const FCameraLayout& Layout)
{
	for (int32 i = 0; i < SpawnedCameras.Num(); i++)
	{
		int32 PointIndex = Layout.MountIndices[i];
		ACameraMountPoint* Point = MountPoints[PointIndex];

		FRotator Rotation = Point->GetActorRotation();
		Rotation.Yaw += Layout.YawSteps[i] * 45.f;

		SpawnedCameras[i]->SetActorLocationAndRotation(
			Point->GetActorLocation(),
			Rotation
		);

		UE_LOG(LogTemp, Display,
			TEXT("Camera %d: MountID %d, yaw step %d"),
			i,
			Point->MountID,
			Layout.YawSteps[i]
		);
	}
}

float ACameraOptimizer::EvaluateLayout(const FCameraLayout& Layout)
{
	if (Recorder == nullptr)
	{
		return -1.f;
	}

	ApplyLayout(Layout);
	Recorder->EvaluatePreviousRoute();

	return Recorder->GetRouteCoverage();
}

void ACameraOptimizer::CreateInitialPopulation()
{
	Population.Empty();
	BestLayout = FCameraLayout();

	if (PopulationSize < 2)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Population size must be at least 2."));
		return;
	}

	// try some layouts
	for (int32 i = 0; i < PopulationSize; i++)
	{
		FCameraLayout Layout = CreateRandomLayout();
		Layout.Fitness = EvaluateLayout(Layout);

		if (Layout.Fitness < 0.f)
		{
			UE_LOG(LogTemp, Error,
				TEXT("Starting population could not be evaluated."));
			Population.Empty();
			return;
		}

		Population.Add(Layout);

		if (Layout.Fitness > BestLayout.Fitness)
		{
			BestLayout = Layout;
		}

		UE_LOG(LogTemp, Display,
			TEXT("Layout %d: %.1f%%"),
			i + 1,
			Layout.Fitness
		);
	}

	// show the best one
	CurrentLayout = BestLayout;
	ApplyLayout(CurrentLayout);
	Recorder->EvaluatePreviousRoute();

	UE_LOG(LogTemp, Display,
		TEXT("Best starting layout: %.1f%%"),
		BestLayout.Fitness
	);
}