// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SecurityCamera.generated.h"

class UStaticMeshComponent;
class UArrowComponent;


UCLASS()
class AIPROJECT_API ASecurityCamera : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ASecurityCamera();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	// Camera model.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UStaticMeshComponent* CameraBody;

	// Shows which direction the camera is facing.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UArrowComponent* ViewDirection;

	// Maximum detection distance in centimetres.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera",
		meta = (ClampMin = "0.0"))
	float ViewDistance = 1200.f;

	// Full field of view of the vision cone in degrees.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera",
		meta = (ClampMin = "1.0", ClampMax = "179.0"))
	float ViewAngle = 70.f;

	// Current detection result.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	bool bPlayerDetected = false;

	// Display the vision cone while testing.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	bool bShowDebug = true;

	bool CanSeePlayer();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	bool CanSeePoint(FVector PointLocation);

};
