// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventorySlotWidget.generated.h"

class UImage;
class UBorder;
class UCoreItemData;

/**
 * A slot that shows one item's icon. Empty slots hide the icon.
 * Blueprint layout must contain an Image named "ItemImage".
 * Background: a Border named "SlotBackground", or else the first Border in the layout, is styled from the theme
 * (Project Settings > PUBG Inventory UI): lighter with an item, darker when empty.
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

protected:
	/** Applies the theme (runs in the designer too) */
	virtual void NativePreConstruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	/** Rows that react to the mouse (the bag list) return true to light up on hover */
	virtual bool ShouldHighlightOnHover() const { return false; }

	/** Restyles the background for the current state (item / empty / hovered) */
	void RefreshSlotBackground();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ItemImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> SlotBackground;

private:
	bool bHasItem = false;
	bool bHovered = false;
};
