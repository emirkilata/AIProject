// Fill out your copyright notice in the Description page of Project Settings.


#include "CameraMountPoint.h"
#include "Components/ArrowComponent.h"

// Sets default values
ACameraMountPoint::ACameraMountPoint()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	DirectionArrow = CreateDefaultSubobject<UArrowComponent>(
		TEXT("DirectionArrow")
	);

	RootComponent = DirectionArrow;

	DirectionArrow->SetArrowFColor(FColor::Yellow);
	DirectionArrow->SetArrowSize(1.5f);
	DirectionArrow->SetHiddenInGame(true);
}


// Called when the game starts or when spawned
void ACameraMountPoint::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ACameraMountPoint::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

