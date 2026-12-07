// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CameraMountPoint.generated.h"

class UArrowComponent;

UCLASS()
class AIPROJECT_API ACameraMountPoint : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ACameraMountPoint();

	// point number
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Mount Point",
		meta = (ClampMin = "0"))
	int32 MountID = 0;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// camera direction
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mount Point")
	UArrowComponent* DirectionArrow;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
