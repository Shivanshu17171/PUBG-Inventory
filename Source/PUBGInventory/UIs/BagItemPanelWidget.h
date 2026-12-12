// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventoryPanelWidget.h"
#include "Enums/InventorySlotChange.h"
#include "ActorComponents/InventoryComponent.h"
#include "BagItemPanelWidget.generated.h"

class UInventoryComponent;
class UBagItemSlotWidget;
class UInventorySlotWidget;
class UPanelWidget;
class UBagItemActionMenu;
class UProgressBar;
class UTextBlock;
class ABag;

/**
 * Lists the items in the bag. Builds the list once, then adds, updates or removes single rows by SlotId.
 * Blueprint layout must contain a panel (e.g. Vertical Box) named "BagItemContainer".
 * Set "Slot Widget Class" in Class Defaults to the row widget (e.g. WBP_BagItemSlot).
 * Set "Action Menu Class" to the right-click menu (e.g. WBP_BagItemActionMenu).
 * Optional: "WeightBar" (Progress Bar) and "WeightText" (Text) show the bag's weight / capacity;
 * "EmptyText" (Text) says "No backpack" or "Backpack is empty" when there is nothing to list.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UBagItemPanelWidget : public UInventoryPanelWidget
{
	GENERATED_BODY()

public:
	/** Binds to the inventory's bag item event and builds the list once from what is in the bag now */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitPanel(UInventoryComponent* InInventoryComponent);

	/**
	 * A bag row was dragged out of the bag and dropped on the inventory screen: the whole slot drops
	 * (every item of a stack). Right-click > Drop still offers the slider to drop part of a stack.
	 */
	void HandleRowDroppedOutside(UBagItemSlotWidget* Row);

	/**
	 * Opens the item menu with only "Drop" under an equipment slot (the bag panel owns the one menu of the screen).
	 * "Drop" calls the slot's OnDropRequested.
	 */
	void OpenDropMenuForSlot(UInventorySlotWidget* SlotWidget);

	/** Hides the right-click menu (e.g. when the inventory closes) */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void CloseActionMenu();

protected:
	virtual FText GetDefaultTitle() const override { return INVTEXT("Backpack"); }
	virtual void NativePreConstruct() override;
	virtual void NativeDestruct() override;

	/** A bag row dropped back on the bag panel: nothing happens */
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** Row widget created for each bag slot */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	TSubclassOf<UBagItemSlotWidget> SlotWidgetClass;

	/** Menu shown when a row is right-clicked (Use / Drop) */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	TSubclassOf<UBagItemActionMenu> ActionMenuClass;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory UI")
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> BagItemContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> WeightBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WeightText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EmptyText;

private:
	UFUNCTION()
	void HandleBagItemChanged(int32 SlotId, EInventorySlotChange Change, const FInventoryItem& Item);

	/** Clears the list and creates one row per bag slot */
	void RebuildList();

	/** Creates the row for a slot, or updates it if it already exists */
	void AddOrUpdateRow(const FInventoryItem& Item);

	void RemoveRow(int32 SlotId);

	void UnbindEvents();

	UFUNCTION()
	void HandleBagWeightChanged(float CurrentWeight, float MaxWeight);

	UFUNCTION()
	void HandleBagChanged(ABag* NewBag);

	/** Updates the weight bar, weight text and empty text from the inventory */
	void RefreshSummary();

	/** Opens the item menu for the row at the mouse position */
	void HandleRowRightClicked(int32 SlotId);

	/** Creates the action menu the first time. False if Action Menu Class is not set. */
	bool EnsureActionMenu();

	/** Created on the first right-click, then only shown and hidden */
	UPROPERTY(Transient)
	TObjectPtr<UBagItemActionMenu> ActionMenu;

	/** SlotId -> row widget, so single rows can be updated without rebuilding the list */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UBagItemSlotWidget>> RowsBySlotId;
};
