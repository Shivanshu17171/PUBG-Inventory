// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventorySlotWidget.generated.h"

class UImage;
class UBorder;
class UTextBlock;
class UCoreItemData;

/**
 * A slot that shows one item's icon. Empty slots hide the icon.
 * Blueprint layout must contain an Image named "ItemImage".
 * Background: a Border named "SlotBackground", or else the first Border in the layout, is styled from the theme
 * (Project Settings > PUBG Inventory UI): lighter with an item, darker when empty.
 * Hovering a slot that holds an item shows its details (name, description, effect, weight). The details box is
 * built in C++, so no layout change is needed.
 * Equipment slots (helmet, vest, bag, weapons) can be dropped: the panel binds OnDropRequested, then a right-click
 * opens the item menu with "Drop", and dragging the slot out of its panel drops it.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Shows the item's icon, or clears the slot if ItemData is null */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetItemData(const UCoreItemData* ItemData);

	/** Hides everything the slot shows */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	virtual void ClearSlot();

	/** Bound by the equipment panels: drops what this slot holds. Unbound (bag rows, nearby rows) = no drop from here. */
	FSimpleDelegate OnDropRequested;

	/** Turns on right-click "Drop" and drag-to-drop for this slot, calling DropAction */
	void SetDropAction(FSimpleDelegate DropAction);

	/** True if the slot shows an item that can be dropped from it */
	bool CanDropFromSlot() const { return bHasItem && OnDropRequested.IsBound(); }

	/** Puts the slot back to normal after a drag (it is faded while dragged) */
	void EndSlotDrag();

	/** Tag of the drag operation started from an equipment slot (Payload: the slot) */
	static const FName EquipmentDragTag;

protected:
	/** Applies the theme (runs in the designer too) */
	virtual void NativePreConstruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** Rows that react to the mouse (the bag list) return true to light up on hover */
	virtual bool ShouldHighlightOnHover() const { return false; }

	/** Restyles the background for the current state (item / empty / hovered) */
	void RefreshSlotBackground();

	/** Fills the hover details for this item (Count > 1 also shows the stack's total weight). Null hides them. */
	void SetDetails(const UCoreItemData* ItemData, int32 Count = 1);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ItemImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> SlotBackground;

private:
	/** Builds the details box the first time it is needed */
	void BuildDetailsTooltip();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> DetailsTooltip;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailsName;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailsDescription;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailsStats;

	/** Name shown on the drag visual */
	FText SlotItemName;

	bool bHasItem = false;
	bool bHovered = false;
};
