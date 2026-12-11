// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventorySlotWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "BagItemSlotWidget.generated.h"

class UTextBlock;

/** Sent when the row is right-clicked, with the row's bag SlotId */
DECLARE_DELEGATE_OneParam(FOnBagRowRightClicked, int32 /*SlotId*/);

/**
 * One row in the bag: icon, name and quantity.
 * Drag a row out of the bag panel to drop the whole slot on the ground (all of a stack). The drag carries a UDragDropOperation tagged DragTag with this row as its Payload.
 * Blueprint layout must contain "ItemImage" (Image), "ItemName" (Text) and "ItemQuantity" (Text).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UBagItemSlotWidget : public UInventorySlotWidget
{
	GENERATED_BODY()

public:
	/** Shows the slot's item and count */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetBagItem(const FInventoryItem& Item);

	virtual void ClearSlot() override;

	/** Bag SlotId this row shows (INDEX_NONE when empty) */
	int32 GetSlotId() const { return SlotId; }

	/** The bag panel binds this to open the item menu */
	FOnBagRowRightClicked OnRightClicked;

	/** Tag of the drag operation started from a bag row */
	static const FName DragTag;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual bool ShouldHighlightOnHover() const override { return true; }
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

public:
	/** Puts the row back to normal after a drag (it is faded while dragged) */
	void EndDrag();

protected:

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemQuantity;

private:
	int32 SlotId = INDEX_NONE;

	/** Name and count, shown on the drag visual */
	FText DragLabel;
};
