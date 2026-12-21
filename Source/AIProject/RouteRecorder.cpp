// Fill out your copyright notice in the Description page of Project Settings.


#include "RouteRecorder.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "RouteSaveGame.h"
#include "SecurityCamera.h"

// Sets default values
ARouteRecorder::ARouteRecorder()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));

}

// Called when the game starts or when spawned
void ARouteRecorder::BeginPlay()
{
	Super::BeginPlay();

	LoadRoute();
	RecordingStartTime = GetWorld()->GetTimeSeconds();
	RecordPosition();
}

// Called every frame
void ARouteRecorder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TimeSinceLastSample += DeltaTime;

	if (TimeSinceLastSample >= SampleInterval)
	{
		RecordPosition();
		TimeSinceLastSample = 0.f;
	}
}

void ARouteRecorder::RecordPosition()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);

	if (Player == nullptr)
	{
		return;
	}

	FVector CurrentLocation = Player->GetActorLocation();

	if (RoutePoints.Num() > 0)
	{
		FVector LastLocation = RoutePoints.Last().Location;
		float Distance = FVector::Dist(CurrentLocation, LastLocation);

		if (Distance < 5.f)
		{
			return;
		}
	}

	FRoutePoint NewPoint;
	NewPoint.Location = CurrentLocation;
	NewPoint.Time = GetWorld()->GetTimeSeconds() - RecordingStartTime;

	RoutePoints.Add(NewPoint);

	if (bShowRoute)
	{
		DrawDebugPoint(
			GetWorld(),
			NewPoint.Location,
			10.f,
			FColor::Cyan,
			true,
			-1.f
		);

		if (RoutePoints.Num() > 1)
		{
			FVector PreviousLocation =
				RoutePoints[RoutePoints.Num() - 2].Location;

			DrawDebugLine(
				GetWorld(),
				PreviousLocation,
				NewPoint.Location,
				FColor::Cyan,
				true,
				-1.f,
				0,
				2.f
			);
		}
	}
}

bool ARouteRecorder::SaveRoute()
{
	if (RoutePoints.Num() < 2)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Not enough route points to save."));
		return false;
	}

	URouteSaveGame* SaveData = Cast<URouteSaveGame>(
		UGameplayStatics::CreateSaveGameObject(
			URouteSaveGame::StaticClass())
	);

	if (SaveData == nullptr)
	{
		return false;
	}

	SaveData->SavedRoutePoints = RoutePoints;

	bool bSaved = UGameplayStatics::SaveGameToSlot(
		SaveData, SaveSlotName, 0
	);

	if (bSaved)
	{
		UE_LOG(LogTemp, Display,
			TEXT("Saved route: %d points."), RoutePoints.Num());
	}
	else
	{
		UE_LOG(LogTemp, Error,
			TEXT("Route could not be saved."));
	}

	return bSaved;
}

void ARouteRecorder::LoadRoute()
{
	PreviousRoute.Empty();

	if (!UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		return;
	}

	URouteSaveGame* SaveData = Cast<URouteSaveGame>(
		UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0)
	);

	if (SaveData == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Route could not be loaded."));
		return;
	}

	PreviousRoute = SaveData->SavedRoutePoints;

	UE_LOG(LogTemp, Display,
		TEXT("Loaded route: %d points."), PreviousRoute.Num());
}

void ARouteRecorder::EndPlay(
	const EEndPlayReason::Type EndPlayReason)
{
	if (bAutoSaveRoute &&
		(EndPlayReason == EEndPlayReason::EndPlayInEditor ||
			(EndPlayReason == EEndPlayReason::LevelTransition &&
				!bSkipAutoSaveOnLevelTransition) ||
			EndPlayReason == EEndPlayReason::Quit))
	{
		SaveRoute();
	}

	Super::EndPlay(EndPlayReason);
}

void ARouteRecorder::EvaluatePreviousRoute()
{
	VisibleRoutePoints = 0;
	RouteCoverage = 0.f;
	bHasEvaluation = false;

	if (PreviousRoute.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No previous route to check."));
		return;
	}

	TArray<AActor*> Cameras;
	UGameplayStatics::GetAllActorsOfClass(
		this, ASecurityCamera::StaticClass(), Cameras
	);

	if (Cameras.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No cameras found."));
		return;
	}

	// check each point
	for (int32 PointIndex = 0; PointIndex < PreviousRoute.Num(); PointIndex++)
	{
		bool bVisible = false;

		for (int32 CameraIndex = 0; CameraIndex < Cameras.Num(); CameraIndex++)
		{
			ASecurityCamera* Camera =
				Cast<ASecurityCamera>(Cameras[CameraIndex]);

			if (Camera != nullptr)
			{
				if (Camera->CanSeePoint(PreviousRoute[PointIndex].Location))
				{
					bVisible = true;
					break;
				}
			}
		}

		if (bVisible)
		{
			VisibleRoutePoints++;
		}
	}

	RouteCoverage = 100.f * VisibleRoutePoints / PreviousRoute.Num();
	bHasEvaluation = true;

	UE_LOG(LogTemp, Display,
		TEXT("Previous route: %d/%d points visible (%.1f%%)."),
		VisibleRoutePoints,
		PreviousRoute.Num(),
		RouteCoverage
	);
}

float ARouteRecorder::GetRouteCoverage() const
{
	if (!bHasEvaluation)
	{
		return -1.f;
	}

	return RouteCoverage;
}

bool ARouteRecorder::HasPreviousRoute() const
{
	return PreviousRoute.Num() >= 2;
}