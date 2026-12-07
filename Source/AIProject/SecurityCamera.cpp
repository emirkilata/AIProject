// Fill out your copyright notice in the Description page of Project Settings.


#include "SecurityCamera.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/ArrowComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"

// Sets default values
ASecurityCamera::ASecurityCamera()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));

	CameraBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CameraBody"));
	CameraBody->SetupAttachment(RootComponent);

	ViewDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("ViewDirection"));
	ViewDirection->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void ASecurityCamera::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ASecurityCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	bPlayerDetected = CanSeePlayer();

	if (bShowDebug)
	{
		FColor DebugColor;

		if (bPlayerDetected)
		{
			DebugColor = FColor::Red;
		}
		else
		{
			DebugColor = FColor::Green;
		}
		float HalfAngle = FMath::DegreesToRadians(ViewAngle * 0.5f);

		DrawDebugCone(
			GetWorld(),
			ViewDirection->GetComponentLocation(),
			ViewDirection->GetForwardVector(),
			ViewDistance,
			HalfAngle,
			HalfAngle,
			16,
			DebugColor,
			false,
			-1.f,
			0,
			1.f
		);

		if (GEngine)
		{
			FString Message;

			if (bPlayerDetected)
			{
				Message = TEXT("Camera: PLAYER DETECTED");
			}
			else
			{
				Message = TEXT("Camera: No player detected");
			}

			GEngine->AddOnScreenDebugMessage(
				static_cast<uint64>(GetUniqueID()),
				0.1f,
				DebugColor,
				Message
			);
		}
	}
}

bool ASecurityCamera::CanSeePlayer()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);

	if (Player == nullptr)
	{
		return false;
	}

	return CanSeePoint(Player->GetActorLocation());
}

bool ASecurityCamera::CanSeePoint(FVector PointLocation)
{
	FVector CameraLocation = ViewDirection->GetComponentLocation();
	FVector ToPoint = PointLocation - CameraLocation;

	float Distance = ToPoint.Size();

	// check distance
	if (Distance > ViewDistance)
	{
		return false;
	}

	if (Distance <= KINDA_SMALL_NUMBER)
	{
		return true;
	}

	// check angle
	FVector PointDirection = ToPoint.GetSafeNormal();
	FVector CameraForward = ViewDirection->GetForwardVector();

	float Dot = FVector::DotProduct(CameraForward, PointDirection);
	float HalfAngle = FMath::DegreesToRadians(ViewAngle * 0.5f);

	if (Dot < FMath::Cos(HalfAngle))
	{
		return false;
	}

	// check for obstacles
	FHitResult Hit;
	FCollisionQueryParams QueryParams;

	QueryParams.AddIgnoredActor(this);

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);

	if (Player != nullptr)
	{
		QueryParams.AddIgnoredActor(Player);
	}

	bool bBlocked = GetWorld()->LineTraceSingleByChannel(
		Hit,
		CameraLocation,
		PointLocation,
		ECC_Visibility,
		QueryParams
	);

	return !bBlocked;
}