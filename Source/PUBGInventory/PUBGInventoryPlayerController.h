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

	/** Always-on HUD with the nearby items list and notifications (a Widget Blueprint whose parent is PlayerHUDWidget) */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	TSubclassOf<UPlayerHUDWidget> HUDWidgetClass;

	UPROPERTY()
	TObjectPtr<UPlayerHUDWidget> HUDWidget;

	/** F key: picks up the closest nearby item */
	void PickupClosestItem();

	/** Gives the HUD the controlled pawn's inventory */
	void InitHUDForPawn(APawn* InPawn);

	virtual void OnPossess(APawn* InPawn) override;

	/** Inventory widget to show (a Widget Blueprint whose parent class is InventoryUI) */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	TSubclassOf<UInventoryUI> InventoryUIClass;

	/** Created on the first open, then only shown and hidden */
	UPROPERTY()
	TObjectPtr<UInventoryUI> InventoryUI;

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
};
