// Fill out your copyright notice in the Description page of Project Settings.


#include "RouteRecorder.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "RouteSaveGame.h"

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

	FRoutePoint NewPoint;
	NewPoint.Location = Player->GetActorLocation();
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

void ARouteRecorder::SaveRoute()
{
	// need at least 2 points to save
	if (RoutePoints.Num() < 2)
	{
		return;
	}

	URouteSaveGame* SaveData = Cast<URouteSaveGame>(
		UGameplayStatics::CreateSaveGameObject(
			URouteSaveGame::StaticClass())
	);

	if (SaveData == nullptr)
	{
		return;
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
		UE_LOG(LogTemp, Error, TEXT("Route could not be saved."));
	}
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
	if (EndPlayReason == EEndPlayReason::EndPlayInEditor ||
		EndPlayReason == EEndPlayReason::LevelTransition ||
		EndPlayReason == EEndPlayReason::Quit)
	{
		SaveRoute();
	}

	Super::EndPlay(EndPlayReason);
}

