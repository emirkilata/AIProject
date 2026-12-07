// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "RouteRecorder.h"
#include "RouteSaveGame.generated.h"

/**
 * 
 */
UCLASS()
class AIPROJECT_API URouteSaveGame : public USaveGame
{
	GENERATED_BODY()

	public:
		UPROPERTY(SaveGame)
		TArray<FRoutePoint> SavedRoutePoints;
	
};
