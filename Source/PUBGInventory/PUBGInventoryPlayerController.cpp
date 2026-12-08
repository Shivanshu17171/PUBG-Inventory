// Copyright Epic Games, Inc. All Rights Reserved.


#include "PUBGInventoryPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "GameFramework/Pawn.h"
#include "UIs/InventoryUI.h"
#include "ActorComponents/InventoryComponent.h"
#include "PUBGInventory.h"
#include "Widgets/Input/SVirtualJoystick.h"

void APUBGInventoryPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// only spawn touch controls on local player controllers
	if (SVirtualJoystick::ShouldDisplayTouchInterface() && IsLocalPlayerController())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogPUBGInventory, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void APUBGInventoryPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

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
			if (!SVirtualJoystick::ShouldDisplayTouchInterface())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}

		// Inventory toggle (Tab)
		if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
		{
			if (ToggleInventoryAction)
			{
				EnhancedInput->BindAction(ToggleInventoryAction, ETriggerEvent::Started, this, &APUBGInventoryPlayerController::ToggleInventory);
			}
			else
			{
				UE_LOG(LogPUBGInventory, Warning, TEXT("Toggle Inventory Action is not set on %s"), *GetName());
			}
		}
	}
}

bool APUBGInventoryPlayerController::IsInventoryOpen() const
{
	return InventoryUI && InventoryUI->IsInViewport() && InventoryUI->GetVisibility() != ESlateVisibility::Collapsed;
}

void APUBGInventoryPlayerController::ToggleInventory()
{
	if (IsInventoryOpen())
	{
		CloseInventory();
	}
	else
	{
		OpenInventory();
	}
}

void APUBGInventoryPlayerController::OpenInventory()
{
	if (!InventoryUI)
	{
		if (!InventoryUIClass)
		{
			UE_LOG(LogPUBGInventory, Error, TEXT("Inventory UI Class is not set on %s"), *GetName());
			return;
		}

		InventoryUI = CreateWidget<UInventoryUI>(this, InventoryUIClass);
		if (!InventoryUI) return;

		// Give the widget its inventory before it is added, so its Event Construct can use it
		if (APawn* ControlledPawn = GetPawn())
		{
			InventoryUI->InventoryComponent = ControlledPawn->FindComponentByClass<UInventoryComponent>();
		}

		// Added once; afterwards it is only shown and hidden, so Construct (and event binding) runs once
		InventoryUI->AddToViewport();
	}

	InventoryUI->SetVisibility(ESlateVisibility::Visible);

	// Show the cursor and pause camera look, but keep keyboard input in the game so Tab closes it again
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
	SetIgnoreLookInput(true);
}

void APUBGInventoryPlayerController::CloseInventory()
{
	if (InventoryUI)
	{
		InventoryUI->SetVisibility(ESlateVisibility::Collapsed);
	}

	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	ResetIgnoreLookInput();
}
