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
#include "UIs/PlayerHUDWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "ActorComponents/HealthComponent.h"
#include "UIs/ItemUseWidget.h"
#include "TimerManager.h"
#include "Engine/Engine.h"
#include "PUBGInventory.h"
#include "Widgets/Input/SVirtualJoystick.h"

void APUBGInventoryPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// HUD: nearby items and notifications
	if (IsLocalPlayerController() && HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UPlayerHUDWidget>(this, HUDWidgetClass);
		if (HUDWidget)
		{
			// Above the inventory screen (so notifications stay visible while it is open), below the bag item menu.
			// The HUD is not hit-testable, so it never blocks clicks on the inventory.
			HUDWidget->AddToViewport(50);
			InitHUDForPawn(GetPawn());
		}
	}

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

			// Pickup (F)
			if (PickupAction)
			{
				EnhancedInput->BindAction(PickupAction, ETriggerEvent::Started, this, &APUBGInventoryPlayerController::PickupClosestItem);
			}
			else
			{
				UE_LOG(LogPUBGInventory, Warning, TEXT("Pickup Action is not set on %s"), *GetName());
			}

			// Throw (G)
			if (ThrowAction)
			{
				EnhancedInput->BindAction(ThrowAction, ETriggerEvent::Started, this, &APUBGInventoryPlayerController::ThrowItem);
			}
			else
			{
				UE_LOG(LogPUBGInventory, Warning, TEXT("Throw Action is not set on %s (map G to throw)"), *GetName());
			}

			// Quick use (4 use heal, 5 next heal, 6 next throwable)
			if (UseHealAction) EnhancedInput->BindAction(UseHealAction, ETriggerEvent::Started, this, &APUBGInventoryPlayerController::UseQuickHeal);
			if (NextHealAction) EnhancedInput->BindAction(NextHealAction, ETriggerEvent::Started, this, &APUBGInventoryPlayerController::NextQuickHeal);
			if (NextThrowableAction) EnhancedInput->BindAction(NextThrowableAction, ETriggerEvent::Started, this, &APUBGInventoryPlayerController::NextThrowable);
			if (!UseHealAction || !NextHealAction || !NextThrowableAction)
			{
				UE_LOG(LogPUBGInventory, Warning, TEXT("Quick use actions are not all set on %s (run Scripts/setup_quick_use.py)"), *GetName());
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
	if (HUDWidget) HUDWidget->SetInventoryOpen(true);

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
		InventoryUI->CloseMenus();
		InventoryUI->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (HUDWidget) HUDWidget->SetInventoryOpen(false);
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	ResetIgnoreLookInput();
}

void APUBGInventoryPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	InitHUDForPawn(InPawn);
}

void APUBGInventoryPlayerController::InitHUDForPawn(APawn* InPawn)
{
	if (HUDWidget && InPawn)
	{
		HUDWidget->InitHUD(InPawn->FindComponentByClass<UInventoryComponent>());
		HUDWidget->InitHealth(InPawn->FindComponentByClass<UHealthComponent>());
	}
}

namespace
{
	/** Test commands confirm what they did, on screen and in the Output Log */
	void LogHealth(const UHealthComponent* Health, const TCHAR* What)
	{
		const FString Message = FString::Printf(TEXT("%s: health %.0f / %.0f, boost %.0f"), What,
			Health->GetHealth(), Health->GetMaxHealth(), Health->GetBoost());
		UE_LOG(LogPUBGInventory, Log, TEXT("%s"), *Message);
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, Message);
	}
}

void APUBGInventoryPlayerController::PUBGDamage(float Amount)
{
	if (UHealthComponent* Health = GetPawn() ? GetPawn()->FindComponentByClass<UHealthComponent>() : nullptr)
	{
		// The console passes 0 for a missing number, so 0 means "use the default"
		Health->ApplyDamage(Amount > 0.f ? Amount : 20.f);
		LogHealth(Health, TEXT("Damage"));
	}
}

void APUBGInventoryPlayerController::PUBGHeadshot(float Amount)
{
	if (UHealthComponent* Health = GetPawn() ? GetPawn()->FindComponentByClass<UHealthComponent>() : nullptr)
	{
		Health->ApplyDamage(Amount > 0.f ? Amount : 40.f, EPUBGDamageType::Head);
		LogHealth(Health, TEXT("Headshot"));
	}
}

void APUBGInventoryPlayerController::PUBGThrow()
{
	ThrowItem();
}

void APUBGInventoryPlayerController::ThrowItem()
{
	if (IsInventoryOpen()) return;
	if (APawn* ControlledPawn = GetPawn())
	{
		if (UInventoryComponent* Inventory = ControlledPawn->FindComponentByClass<UInventoryComponent>())
		{
			Inventory->ThrowReadyThrowable();
		}
	}
}

UInventoryComponent* APUBGInventoryPlayerController::GetInventory() const
{
	const APawn* ControlledPawn = GetPawn();
	return ControlledPawn ? ControlledPawn->FindComponentByClass<UInventoryComponent>() : nullptr;
}

void APUBGInventoryPlayerController::UseQuickHeal()
{
	if (UInventoryComponent* Inventory = GetInventory()) Inventory->UseQuickHeal();
}

void APUBGInventoryPlayerController::NextQuickHeal()
{
	if (UInventoryComponent* Inventory = GetInventory()) Inventory->CycleQuickHeal(1);
}

void APUBGInventoryPlayerController::NextThrowable()
{
	if (UInventoryComponent* Inventory = GetInventory()) Inventory->CycleReadyThrowable(1);
}

void APUBGInventoryPlayerController::PUBGHeal(float Amount, float Cap)
{
	if (UHealthComponent* Health = GetPawn() ? GetPawn()->FindComponentByClass<UHealthComponent>() : nullptr)
	{
		Health->Heal(Amount > 0.f ? Amount : 20.f, Cap);
		LogHealth(Health, TEXT("Heal"));
	}
}

void APUBGInventoryPlayerController::PUBGBoost(float Amount)
{
	if (UHealthComponent* Health = GetPawn() ? GetPawn()->FindComponentByClass<UHealthComponent>() : nullptr)
	{
		Health->AddBoost(Amount > 0.f ? Amount : 40.f);
		LogHealth(Health, TEXT("Boost"));
	}
}

void APUBGInventoryPlayerController::PUBGTestUseBar(float Seconds)
{
	UItemUseWidget* UseBar = HUDWidget ? HUDWidget->GetItemUsePanel() : nullptr;
	if (!UseBar)
	{
		UE_LOG(LogPUBGInventory, Warning, TEXT("The HUD has no ItemUsePanel"));
		return;
	}

	if (Seconds <= 0.f) Seconds = 4.f;
	UseBar->ShowUse(INVTEXT("Bandage"), Seconds);
	TWeakObjectPtr<UItemUseWidget> WeakBar = UseBar;
	GetWorldTimerManager().SetTimer(TestUseBarTimer, [WeakBar]()
	{
		if (WeakBar.IsValid()) WeakBar->HideUse();
	}, FMath::Max(Seconds, 0.1f), false);
}

void APUBGInventoryPlayerController::PickupClosestItem()
{
	if (APawn* ControlledPawn = GetPawn())
	{
		if (UInventoryComponent* Inventory = ControlledPawn->FindComponentByClass<UInventoryComponent>())
		{
			Inventory->PickupAimedItem();
		}
	}
}
