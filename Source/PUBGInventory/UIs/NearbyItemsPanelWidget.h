// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventoryPanelWidget.h"
#include "NearbyItemsPanelWidget.generated.h"

class UInventoryComponent;
class UNearbyItemRowWidget;
class UPanelWidget;

/**
 * List of the items on the ground around the player, closest first (PUBG Mobile style).
 * Used twice: on the HUD (F picks up the top item) and in the inventory screen (click any item).
 * Blueprint layout must contain a panel named "NearbyItemList" (a Scroll Box, so long lists scroll).
 * Set "Row Widget Class" in Class Defaults (e.g. WBP_NearbyItemRow).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UNearbyItemsPanelWidget : public UInventoryPanelWidget
{
	GENERATED_BODY()

public:
	/** Binds to the inventory's nearby items event and fills the list */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitPanel(UInventoryComponent* InInventoryComponent);

	/** Rebuilds the rows from the inventory's current nearby items (hides the panel if there are none) */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void RefreshList();

protected:
	virtual FText GetDefaultTitle() const override { return INVTEXT("Nearby"); }

	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> NearbyItemList;

	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	TSubclassOf<UNearbyItemRowWidget> RowWidgetClass;

	/** Hide the whole panel when nothing is in range */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	bool bHideWhenEmpty = true;

private:
	void UnbindEvents();

	UPROPERTY(Transient)
	TObjectPtr<UInventoryComponent> InventoryComponent;

	/** Rows created so far; reused so the list doesn't create widgets on every change */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNearbyItemRowWidget>> Rows;
};
