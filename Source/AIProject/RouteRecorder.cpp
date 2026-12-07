// Fill out your copyright notice in the Description page of Project Settings.


#include "RouteRecorder.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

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

