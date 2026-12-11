// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventorySlotWidget.h"
#include "NearbyItemRowWidget.generated.h"

class AItemDefinition;
class UInventoryComponent;
class UButton;
class UTextBlock;
class UWidget;

/**
 * One item on the ground near the player. Clicking it picks it up (with all the normal pickup rules).
 * Blueprint layout must contain "ItemImage" (Image), "ItemName" (Text) and "PickupButton" (Button, e.g. as the row's root
 * with the rest inside it). Optional: "ItemQuantity" (Text, shown for piles of more than 1) and "KeyHint"
 * (any widget, e.g. a text "F", shown only on the aimed item's row, the one the F key picks up).
 * The aimed item's row gets an amber outline.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UNearbyItemRowWidget : public UInventorySlotWidget
{
	GENERATED_BODY()

public:
	/** bIsFKeyTarget: F picks this one up (shows KeyHint). bIsAimed: under the crosshair (amber outline). */
	void SetItem(AItemDefinition* InItem, UInventoryComponent* InInventoryComponent, bool bIsFKeyTarget, bool bIsAimed = false);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> PickupButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemQuantity;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> KeyHint;

private:
	UFUNCTION()
	void HandlePickupClicked();

	TWeakObjectPtr<AItemDefinition> Item;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryComponent> InventoryComponent;
};
