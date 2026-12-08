// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Enums/InventorySlotChange.h"
#include "ActorComponents/InventoryComponent.h"
#include "BagItemPanelWidget.generated.h"

class UInventoryComponent;
class UBagItemSlotWidget;
class UPanelWidget;

/**
 * Lists the items in the bag. Builds the list once, then adds, updates or removes single rows by SlotId.
 * Blueprint layout must contain a panel (e.g. Vertical Box) named "BagItemContainer".
 * Set "Slot Widget Class" in Class Defaults to the row widget (e.g. WBP_BagItemSlot).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UBagItemPanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Binds to the inventory's bag item event and builds the list once from what is in the bag now */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitPanel(UInventoryComponent* InInventoryComponent);

protected:
	virtual void NativeDestruct() override;

	/** Row widget created for each bag slot */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	TSubclassOf<UBagItemSlotWidget> SlotWidgetClass;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory UI")
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> BagItemContainer;

private:
	UFUNCTION()
	void HandleBagItemChanged(int32 SlotId, EInventorySlotChange Change, const FInventoryItem& Item);

	/** Clears the list and creates one row per bag slot */
	void RebuildList();

	/** Creates the row for a slot, or updates it if it already exists */
	void AddOrUpdateRow(const FInventoryItem& Item);

	void RemoveRow(int32 SlotId);

	void UnbindEvents();

	/** SlotId -> row widget, so single rows can be updated without rebuilding the list */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UBagItemSlotWidget>> RowsBySlotId;
};
