// Copyright Epic Games, Inc. All Rights Reserved.


#include "AIProjectPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "AIProject.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "EnhancedInputComponent.h"
#include "Kismet/GameplayStatics.h"
#include "RouteRecorder.h"

void AAIProjectPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// only spawn touch controls on local player controllers
	if (ShouldUseTouchControls() && IsLocalPlayerController())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogAIProject, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void AAIProjectPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInput =
		Cast<UEnhancedInputComponent>(InputComponent);

	if (EnhancedInput != nullptr && NextRoundAction != nullptr)
	{
		EnhancedInput->BindAction(
			NextRoundAction,
			ETriggerEvent::Started,
			this,
			&AAIProjectPlayerController::StartNextRound
		);
	}

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
}

bool AAIProjectPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

void AAIProjectPlayerController::StartNextRound()
{
	if (bStartingNextRound)
	{
		return;
	}

	ARouteRecorder* Recorder = Cast<ARouteRecorder>(
		UGameplayStatics::GetActorOfClass(
			this, ARouteRecorder::StaticClass()
		)
	);

	if (Recorder == nullptr)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("No RouteRecorder found."));
		return;
	}

	bool bSaved = Recorder->SaveRoute();

	if (!bSaved)
	{
		return;
	}

	bStartingNextRound = true;

	UE_LOG(LogTemp, Display, TEXT("Starting next round."));

	FString LevelName =
		UGameplayStatics::GetCurrentLevelName(this, true);

	UGameplayStatics::OpenLevel(this, FName(*LevelName));
}