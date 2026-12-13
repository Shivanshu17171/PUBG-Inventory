// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PUBGInventoryPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class UUserWidget;
class UInventoryUI;
class UPlayerHUDWidget;

/**
 *  Basic PlayerController class for a third person game
 *  Manages input mappings
 */
UCLASS(abstract)
class APUBGInventoryPlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** Opens and closes the inventory. Map it to Tab in an Input Mapping Context. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ToggleInventoryAction;

	/** Picks up the closest nearby item. Map it to F in an Input Mapping Context. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> PickupAction;

	/** Throws the ready throwable (frag, smoke, stun, molotov). Map it to G in an Input Mapping Context. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ThrowAction;

	/** Uses the quick heal shown on the HUD. Map it to 4. */
	UPROPERTY(EditAnywhere, Category = "Input|Quick Use")
	TObjectPtr<UInputAction> UseHealAction;

	/** Picks the next heal for the quick heal slot. Map it to 5. */
	UPROPERTY(EditAnywhere, Category = "Input|Quick Use")
	TObjectPtr<UInputAction> NextHealAction;

	/** Picks the next throwable for G. Map it to 6. */
	UPROPERTY(EditAnywhere, Category = "Input|Quick Use")
	TObjectPtr<UInputAction> NextThrowableAction;

	void UseQuickHeal();
	void NextQuickHeal();
	void NextThrowable();

	/** The controlled pawn's inventory, or null */
	class UInventoryComponent* GetInventory() const;

	/** Always-on HUD with the nearby items list and notifications (a Widget Blueprint whose parent is PlayerHUDWidget) */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	TSubclassOf<UPlayerHUDWidget> HUDWidgetClass;

	UPROPERTY()
	TObjectPtr<UPlayerHUDWidget> HUDWidget;

	/** F key: picks up the item under the crosshair (nothing aimed at: nothing happens) */
	void PickupClosestItem();

	/** G key: throws the ready throwable (not while the inventory is open) */
	void ThrowItem();

	/** Gives the HUD the controlled pawn's inventory */
	void InitHUDForPawn(APawn* InPawn);

	virtual void OnPossess(APawn* InPawn) override;

	/** Inventory widget to show (a Widget Blueprint whose parent class is InventoryUI) */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	TSubclassOf<UInventoryUI> InventoryUIClass;

	/** Created on the first open, then only shown and hidden */
	UPROPERTY()
	TObjectPtr<UInventoryUI> InventoryUI;

	FTimerHandle TestUseBarTimer;

	void ToggleInventory();
	void OpenInventory();
	void CloseInventory();

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

public:
	UFUNCTION(BlueprintPure, Category = "Inventory UI")
	bool IsInventoryOpen() const;

	// Test console commands (press ~ in play): until there is real damage and item use

	/** Body hit, e.g. "PUBGDamage 30": the vest absorbs part of it */
	UFUNCTION(Exec)
	void PUBGDamage(float Amount = 20.f);

	/** Head hit, e.g. "PUBGHeadshot 40": the helmet absorbs part of it */
	UFUNCTION(Exec)
	void PUBGHeadshot(float Amount = 40.f);

	/** Throws the ready throwable, same as G */
	UFUNCTION(Exec)
	void PUBGThrow();

	/** Heals, optionally up to a cap, e.g. "PUBGHeal 50 75" */
	UFUNCTION(Exec)
	void PUBGHeal(float Amount = 20.f, float Cap = 0.f);

	/** Adds boost, e.g. "PUBGBoost 40" */
	UFUNCTION(Exec)
	void PUBGBoost(float Amount = 40.f);

	/** Shows the item use bar for a few seconds, e.g. "PUBGTestUseBar 6" */
	UFUNCTION(Exec)
	void PUBGTestUseBar(float Seconds = 4.f);
};
