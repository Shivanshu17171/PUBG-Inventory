// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/InventorySlotWidget.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "UIs/InventoryUIStyle.h"
#include "ItemData/CoreItemData.h"

void UInventorySlotWidget::SetItemData(const UCoreItemData* ItemData)
{
	if (!ItemData || !ItemData->ItemIcon)
	{
		ClearSlot();
		return;
	}

	ItemImage->SetBrushFromTexture(ItemData->ItemIcon);
	ItemImage->SetVisibility(ESlateVisibility::HitTestInvisible);

	bHasItem = true;
	RefreshSlotBackground();
}

void UInventorySlotWidget::ClearSlot()
{
	ItemImage->SetVisibility(ESlateVisibility::Collapsed);

	bHasItem = false;
	RefreshSlotBackground();
}

void UInventorySlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// No "SlotBackground"? Use the first Border of the layout, so existing slots need no renaming
	if (!SlotBackground) SlotBackground = InventoryUIStyle::FindFirstBorder(this);

	RefreshSlotBackground();
}

void UInventorySlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (!ShouldHighlightOnHover()) return;
	bHovered = true;
	RefreshSlotBackground();
}

void UInventorySlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (!bHovered) return;
	bHovered = false;
	RefreshSlotBackground();
}

void UInventorySlotWidget::RefreshSlotBackground()
{
	InventoryUIStyle::StyleSlot(SlotBackground, bHasItem, bHovered && bHasItem);
}
